import prisma from '../prisma/client.js';

export const auditService = {
  async log({ tabla, accion, usuario, ip, datosNuevos, datosViejos }) {
    try {
      await prisma.$executeRawUnsafe(
        `INSERT INTO audit_log ("tabla", "accion", "usuario", "ip", "datos_nuevos", "datos_viejos")
         VALUES ($1, $2, $3, $4, $5, $6)`,
        tabla,
        accion,
        usuario || null,
        ip || null,
        datosNuevos ? JSON.stringify(datosNuevos) : null,
        datosViejos ? JSON.stringify(datosViejos) : null
      );
    } catch (error) {
      // No fallar la operación principal si falla la auditoría
      console.error('[AUDIT] Failed to log:', error.message);
    }
  }
};