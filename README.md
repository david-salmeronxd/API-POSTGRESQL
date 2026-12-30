# API-POSTGRESQL

REST API with Node.js, Express, Prisma, and PostgreSQL. Includes a Qt6 desktop launcher for container management and database backup/restore.

## Stack

- **API**: Node.js 20 + Express 4 + Prisma 6
- **Database**: PostgreSQL 15 (Docker)
- **Launcher**: C++17 + Qt6 (Widgets, Network)
- **Client**: Python 3 + Tkinter
- **Tests**: Node.js native test runner + Qt test suite

## Quick Start

```bash
# Clone and enter directory
git clone <repo-url>
cd API-POSTGRESQL

# Configure environment
cp .env.example .env
# Edit .env with your values

# Start containers
docker compose up -d --build

# Verify
curl http://localhost:3000/health
```

## Installation Guide

### Prerequisites
- Docker Engine 24+ and Docker Compose v2+
- OpenSSL (for secret generation)
- 2GB+ RAM available for containers

### Step-by-Step Installation

```bash
# 1. Clone repository
git clone <repo-url>
cd API-POSTGRESQL

# 2. Generate secrets (REQUIRED)
mkdir -p secrets
openssl rand -base64 48 > secrets/jwt_secret.txt
openssl rand -hex 32 > secrets/api_key.txt
openssl rand -base64 32 > secrets/db_password.txt

# 4. Build and start containers (first run takes ~3 min)
docker compose up -d --build

# 5. Wait for health checks (~15-30 seconds)
# Watch logs: docker compose logs -f api
# Expected: "Servidor iniciado en puerto 3000"

# 6. Verify API is responding
curl http://localhost:3000/health
# Expected: {"status":"ok","timestamp":"..."}

# 7. Test authentication works
TOKEN=$(node -e "const jwt=require('jsonwebtoken'); const secret=require('fs').readFileSync('secrets/jwt_secret.txt','utf8').trim(); console.log(jwt.sign({sub:1,role:'admin'},secret,{issuer:'api-productos',audience:'api-productos-client',expiresIn:'1h'}))")
curl -H "Authorization: Bearer $TOKEN" http://localhost:3000/api/productos
# Expected: {"success":true,"data":[],"pagination":{...}}

# 7. Run test suite (validates everything works)
npm test
# Expected: 31 passing tests
```

### What to Expect During First Run

| Step | Duration | What Happens |
|------|----------|--------------|
| `docker compose up -d --build` | ~2-3 min | Builds multi-stage Docker image, pulls PostgreSQL 15 |
| Database init | ~5 sec | Runs `BD/init.sql` (creates roles, audit table, RLS) |
| Prisma sync | ~2 sec | `prisma db push --accept-data-loss` creates tables |
| Server start | ~3 sec | Express + Prisma client ready |
| Health checks | ~15 sec | Both containers report `healthy` |

### Post-Install Verification Checklist

- [ ] `curl http://localhost:3000/health` → `{"status":"ok"}`
- [ ] `curl http://localhost:3000/` → API info with endpoints
- [ ] JWT auth works (test with generated token)
- [ ] API Key auth works (test with `X-API-Key` header)
- [ ] `npm test` → 31 passing tests
- [ ] Check logs: `docker compose logs api` → no errors

### Common First-Run Issues

| Issue | Solution |
|-------|----------|
| `curl: (7) Failed to connect` | Wait 15-30s more; check `docker compose logs api` |
| `429 Too Many Requests` | Rate limit hit; increase `RATE_LIMIT_MAX_REQUESTS` in docker-compose.yml |
| `Audit logs 500` | Normal on first run; table created by init.sql but empty |
| `JWT_SECRET validation failed` | Ensure `secrets/jwt_secret.txt` exists and has 32+ chars |
| Port 3000 in use | Change `PORT` in `.env` or stop conflicting service |

## Environment Variables

| Variable | Description | Default | Required in Prod |
|----------|-------------|---------|------------------|
| `DATABASE_URL` | PostgreSQL connection string | `postgresql://postgres:postgres@localhost:5432/mi_api_db?schema=public` | Yes |
| `PORT` | API port | `3000` | No |
| `NODE_ENV` | Environment | `development` | Yes (`production`) |
| `CORS_ORIGIN` | CORS origin (comma-separated) | `*` | **Yes** |
| `JWT_SECRET` | JWT signing secret (min 32 chars) | `dev-secret-change-in-production` | **Yes** |
| `JWT_EXPIRES_IN` | Token expiration | `24h` | No |
| `API_KEY` | Service-to-service API key (min 32 chars) | - | **Yes** |
| `RATE_LIMIT_WINDOW_MS` | Rate limit window | `900000` (15min) | No |
| `RATE_LIMIT_MAX_REQUESTS` | Max requests per window | `100` | No |
| `LOG_LEVEL` | Log level | `info` | No |

### Docker Secrets (Alternative to env vars)

Instead of env vars, use files in `./secrets/`:
- `jwt_secret.txt` → `JWT_SECRET_FILE=/run/secrets/jwt_secret`
- `api_key.txt` → `API_KEY_FILE=/run/secrets/api_key`
- `db_password.txt` → `POSTGRES_PASSWORD_FILE=/run/secrets/db_password`

Generate secrets:
```bash
mkdir -p secrets
openssl rand -base64 48 > secrets/jwt_secret.txt
openssl rand -hex 32 > secrets/api_key.txt
openssl rand -base64 32 > secrets/db_password.txt
```

## API Endpoints

| Method | Endpoint | Auth | Description |
|--------|----------|------|-------------|
| GET | `/health` | No | Health check (status, DB) |
| GET | `/` | No | API info and available endpoints |
| GET | `/api/productos` | **Yes** | List products (pagination, filters) |
| GET | `/api/productos/:id` | **Yes** | Get product by ID |
| POST | `/api/productos` | **Yes** | Create product |
| PUT | `/api/productos/:id` | **Yes** | Full update product |
| PATCH | `/api/productos/:id` | **Yes** | Partial update product |
| DELETE | `/api/productos/:id` | **Yes** | Soft delete (`?hard=true` for hard) |
| GET | `/api/audit/logs` | **Yes** | Audit log entries |

### Examples

```bash
# List products (with JWT)
curl -H "Authorization: Bearer <TOKEN>" http://localhost:3000/api/productos

# List products (with API Key)
curl -H "X-API-Key: <KEY>" http://localhost:3000/api/productos

# Create product
curl -X POST http://localhost:3000/api/productos \
  -H "Authorization: Bearer <TOKEN>" \
  -H "Content-Type: application/json" \
  -d '{"nombre": "Teclado", "precio": 85.50, "descripcion": "Mecanico"}'

# Delete product (soft)
curl -X DELETE -H "Authorization: Bearer <TOKEN>" http://localhost:3000/api/productos/1

# Hard delete
curl -X DELETE -H "Authorization: Bearer <TOKEN>" http://localhost:3000/api/productos/1?hard=true

# Pagination & filters
curl -H "Authorization: Bearer <TOKEN>" "http://localhost:3000/api/productos?page=1&limit=20&disponible=true&minPrecio=10&maxPrecio=100&sortBy=precio&sortOrder=asc"

# Audit logs
curl -H "Authorization: Bearer <TOKEN>" "http://localhost:3000/api/audit/logs?accion=INSERT&page=1&limit=50"
```

## Docker Commands

```bash
# Start (build + up)
docker compose up -d --build

# Stop and remove volumes
docker compose down -v --remove-orphans

# Restart API only
docker compose restart api

# View logs
docker compose logs -f api

# Database shell
docker compose exec postgres psql -U postgres -d mi_api_db
```

## Testing

```bash
# Node.js tests (runs against running Docker containers on port 3000)
npm test

# Qt launcher tests: Run Tests button in Tests tab
```

### Test Suite Details

| Suite | Tests | Coverage |
|-------|-------|----------|
| Health & Info | 2 | Health endpoint, root endpoint |
| Authentication | 6 | JWT validation, API Key, expiration, issuer |
| Products CRUD | 10 | Create, read, update, delete, duplicates |
| Pagination & Filtering | 5 | Page/limit, disponible, nombre, price range, sorting |
| Security | 6 | Rate limit, CORS, headers, XSS, SQLi, timing-safe |
| Audit Logs | 2 | List entries, filter by action |

**Total: 31 tests** — All passing.

> **Note**: Tests run against the Docker containers (port 3000). Ensure `docker compose up -d` is running before `npm test`.

## Qt Launcher (Desktop GUI)

### Build

```bash
cd starter
mkdir -p build && cd build
cmake ..
make -j$(nproc)
```

### Run

```bash
./launcher
```

### Requirements

**Debian/Ubuntu/Mint/Pop!_OS:**
```bash
sudo apt update && sudo apt install -y cmake qt6-base-dev qt6-tools-dev g++ make
```

**Fedora/RHEL/CentOS/AlmaLinux/Rocky:**
```bash
sudo dnf install -y cmake qt6-qtbase-devel qt6-qttools-devel gcc-c++ make
```

**Arch/Manjaro/EndeavourOS:**
```bash
sudo pacman -S cmake qt6-base qt6-tools gcc make
```

**openSUSE:**
```bash
sudo zypper install cmake libqt6-qtbase-devel libqt6-qttools-devel gcc-c++ make
```

**Alpine:**
```bash
apk add cmake qt6-qtbase-dev qt6-qttools-dev g++ make
```

**NixOS:**
```bash
nix-shell -p cmake qt6.qtbase qt6.qttools gcc make
```

### Run

```bash
./launcher
```

### Features

**Docker Tab**
- Service cards: PostgreSQL, API Node.js (status + health)
- Buttons: Start, Stop, Restart, Backup DB, Restore, Refresh, Logs, Exit
- Activity log (Unix-style: `[HH:mm:ss] [INFO/OK/WARN/ERROR] message`)
- Auto-refresh every 2 seconds when running

**Tests Tab**
- 31 automated API tests (Health, Auth, CRUD, Validations, Security, Audit)
- Progress bar and summary
- PASS/FAIL output with details

**Backup / Restore**
- **Backup DB**: Runs `pg_dump` inside postgres container, saves `backup_YYYYMMDD_HHMMSS.sql` in project root
- **Restore**: File dialog to select `.sql`, confirmation prompt, runs `psql` via stdin

## Project Structure

```
API-POSTGRESQL/
├── src/
│   ├── index.js              # Express + Prisma server
│   ├── app.js                # Express factory
│   ├── config/index.js       # Config con validación prod + Docker Secrets
│   ├── controllers/          # Controladores (products, audit)
│   ├── middlewares/          # Auth, security, rate-limit, validation, errors
│   ├── routes/               # Rutas (productos, audit, health, root)
│   ├── schemas/              # Zod schemas (productos, audit)
│   ├── services/             # Lógica de negocio + auditoría
│   ├── prisma/client.js      # Prisma singleton
│   └── utils/                # ApiError, pagination, logger (pino)
├── prisma/
│   ├── schema.prisma         # Product model
│   └── migrations/           # Migraciones Prisma
├── test/
│   └── api.test.js           # Node.js test suite (31 tests)
├── starter/                  # Qt6 launcher (C++17)
│   ├── launcher.cpp
│   ├── CMakeLists.txt
│   └── build/
├── BD/
│   └── init.sql              # DB init (roles, RLS, audit)
├── secrets/                  # Docker Secrets (gitignored)
│   ├── *.txt.example         # Plantillas
│   └── *.txt                 # Secretos reales (no commitear)
├── app.py                    # Python Tkinter client
├── docker-compose.yml        # PostgreSQL + API
├── Dockerfile                # Multi-stage, non-root, read-only
├── .env.example              # Environment template
├── .gitignore
├── package.json
└── README.md
```

## Prisma Schema

```prisma
model Producto {
  id          Int       @id @default(autoincrement())
  nombre      String    @unique @db.VarChar(120)
  precio      Decimal   @db.Decimal(10, 2)
  descripcion String?   @db.VarChar(500)
  disponible  Boolean   @default(true)
  creadoEn    DateTime  @default(now())
  actualizadoEn DateTime @updatedAt

  @@index([disponible])
  @@index([nombre])
}
```

## Database (init.sql)

- Roles: `api_readonly` (SELECT), `api_user` (INSERT/UPDATE/DELETE en `productos`)
- `REVOKE ALL ON SCHEMA public FROM PUBLIC`
- Row Level Security habilitado en `productos`
- Tabla `audit_log` con índice en `tabla` y `creado_en`
- Trigger `update_updated_at_column` para `actualizadoEn`

## Backup / Restore (Manual)

```bash
# Backup
docker compose exec -T postgres pg_dump -U postgres -d mi_api_db > backup_$(date +%Y%m%d_%H%M%S).sql

# Restore (to fresh database)
docker compose exec -T postgres psql -U postgres -d mi_api_db < backup_file.sql
```

## License

GNU General Public License v3.0 (GPL-3.0) - see [LICENSE](LICENSE)