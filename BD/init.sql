-- ============================================================
-- API-POSTGRESQL - Database Initialization & Security Hardening
-- Ejecutado automáticamente al crear el contenedor PostgreSQL
-- ============================================================

-- Extensiones útiles
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";
CREATE EXTENSION IF NOT EXISTS "pgcrypto";

-- ============================================================
-- ROLES Y USUARIOS (Principio de menor privilegio)
-- ============================================================

-- Rol solo lectura (para reportes, analytics, backups)
CREATE ROLE api_readonly NOLOGIN;
GRANT CONNECT ON DATABASE mi_api_db TO api_readonly;
GRANT USAGE ON SCHEMA public TO api_readonly;
GRANT SELECT ON ALL TABLES IN SCHEMA public TO api_readonly;
ALTER DEFAULT PRIVILEGES IN SCHEMA public GRANT SELECT ON TABLES TO api_readonly;

-- Usuario de la API (solo permisos necesarios)
CREATE ROLE api_user WITH LOGIN PASSWORD 'CHANGE_ME_IN_PRODUCTION';
GRANT api_readonly TO api_user;

-- Revocar acceso público por defecto
REVOKE ALL ON SCHEMA public FROM PUBLIC;
REVOKE ALL ON DATABASE mi_api_db FROM PUBLIC;
GRANT CONNECT ON DATABASE mi_api_db TO api_user;

-- Los GRANTs específicos en tablas/sequences se harán en el DO block abajo
-- para evitar errores si las tablas no existen aún.

-- ============================================================
-- TABLA PRODUCTOS (Coincide con Prisma schema)
-- Nota: Prisma maneja las migraciones. Esta tabla se crea via `prisma migrate deploy`
-- Aquí solo definimos permisos y configuración de seguridad post-migración
-- ============================================================

-- Los GRANTs en la tabla productos se ejecutarán DESPUÉS de que Prisma la cree
-- via una migración separada o script post-deploy. Aquí solo preparamos los roles.
-- Usamos DO blocks para evitar errores si la tabla no existe aún.

DO $$
BEGIN
    IF EXISTS (SELECT 1 FROM information_schema.tables WHERE table_name = 'productos') THEN
        GRANT INSERT, UPDATE, DELETE ON productos TO api_user;
        GRANT USAGE, SELECT ON SEQUENCE productos_id_seq TO api_user;
        ALTER TABLE productos ENABLE ROW LEVEL SECURITY;
        CREATE POLICY productos_all_access ON productos FOR ALL TO api_user USING (true) WITH CHECK (true);
    END IF;
END $$;

-- ============================================================
-- FUNCIÓN PARA ACTUALIZAR updatedAt AUTOMÁTICAMENTE
-- ============================================================

CREATE OR REPLACE FUNCTION update_updated_at_column()
RETURNS TRIGGER AS $$
BEGIN
    NEW."actualizadoEn" = CURRENT_TIMESTAMP;
    RETURN NEW;
END;
$$ language 'plpgsql';

-- Trigger se crea solo si la tabla existe
DO $$
BEGIN
    IF EXISTS (SELECT 1 FROM information_schema.tables WHERE table_name = 'productos') THEN
        DROP TRIGGER IF EXISTS update_productos_updated_at ON productos;
        CREATE TRIGGER update_productos_updated_at
            BEFORE UPDATE ON productos
            FOR EACH ROW
            EXECUTE FUNCTION update_updated_at_column();
    END IF;
END $$;

-- ============================================================
-- AUDITORÍA BÁSICA (Tabla de logs de cambios sensibles)
-- ============================================================

CREATE TABLE IF NOT EXISTS audit_log (
    id          BIGSERIAL PRIMARY KEY,
    "tabla"     VARCHAR(64) NOT NULL,
    "accion"    VARCHAR(16) NOT NULL, -- INSERT, UPDATE, DELETE
    "usuario"   VARCHAR(64),
    "ip"        INET,
    "datos_nuevos"  JSONB,
    "datos_viejos"  JSONB,
    "creado_en" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS idx_audit_log_tabla ON audit_log("tabla");
CREATE INDEX IF NOT EXISTS idx_audit_log_creado_en ON audit_log("creado_en");

GRANT INSERT ON audit_log TO api_user;
GRANT USAGE, SELECT ON SEQUENCE audit_log_id_seq TO api_user;

-- ============================================================
-- COMENTARIOS DE DOCUMENTACIÓN (solo si tablas existen)
-- ============================================================

DO $$
BEGIN
    IF EXISTS (SELECT 1 FROM information_schema.tables WHERE table_name = 'productos') THEN
        COMMENT ON TABLE productos IS 'Productos gestionados por la API';
        COMMENT ON COLUMN productos.precio IS 'Precio en decimal con 2 decimales, >= 0';
    END IF;
    IF EXISTS (SELECT 1 FROM information_schema.tables WHERE table_name = 'audit_log') THEN
        COMMENT ON TABLE audit_log IS 'Log de auditoría para operaciones sensibles';
    END IF;
END $$;