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

## Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| `DATABASE_URL` | PostgreSQL connection string | `postgresql://postgres:postgres@localhost:5432/mi_api_db?schema=public` |
| `PORT` | API port | `3000` |
| `NODE_ENV` | Environment | `development` |
| `CORS_ORIGIN` | CORS origin | `*` |

## API Endpoints

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/health` | Health check (status, DB, uptime, version) |
| GET | `/` | API info and available endpoints |
| GET | `/api/productos` | List all products |
| POST | `/api/productos` | Create product (validates name, price >= 0) |
| DELETE | `/api/productos/:id` | Delete product by ID |

### Examples

```bash
# List products
curl http://localhost:3000/api/productos

# Create product
curl -X POST http://localhost:3000/api/productos \
  -H "Content-Type: application/json" \
  -d '{"nombre": "Teclado", "precio": 85.50, "descripcion": "Mecanico"}'

# Delete product
curl -X DELETE http://localhost:3000/api/productos/1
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

### Features

**Docker Tab**
- Service cards: PostgreSQL, API Node.js (status + health)
- Buttons: Start, Stop, Restart, Backup DB, Restore, Refresh, Logs, Exit
- Activity log (Unix-style: `[HH:mm:ss] [INFO/OK/WARN/ERROR] message`)
- Auto-refresh every 2 seconds when running

**Tests Tab**
- 9 automated API tests (Health, CRUD, validations, errors)
- Progress bar and summary
- PASS/FAIL output with details

**Backup / Restore**
- **Backup DB**: Runs `pg_dump` inside postgres container, saves `backup_YYYYMMDD_HHMMSS.sql` in project root
- **Restore**: File dialog to select `.sql`, confirmation prompt, runs `psql` via stdin

### Requirements (Arch Linux)
```bash
sudo pacman -S cmake qt6-base qt6-tools gcc make
```

## Python Client

```bash
python3 app.py
```
Tkinter GUI for Create/Read/Delete products via API.

## Testing

```bash
# Node.js tests (starts server on port 3001)
npm test

# Qt launcher tests: Run Tests button in Tests tab
```

## Project Structure

```
API-POSTGRESQL/
├── src/
│   └── index.js              # Express + Prisma server
├── prisma/
│   └── schema.prisma         # Product model
├── test/
│   └── api.test.js           # Node.js test suite
├── starter/                  # Qt6 launcher
│   ├── launcher.cpp
│   ├── CMakeLists.txt
│   └── build/
├── app.py                    # Python Tkinter client
├── docker-compose.yml        # PostgreSQL + API
├── Dockerfile                # API image (Node 20 Alpine)
├── .env.example              # Environment template
├── package.json
└── README.md
```

## Prisma Schema

```prisma
model Producto {
  id          Int      @id @default(autoincrement())
  nombre      String   @unique
  precio      Float
  descripcion String?
  disponible  Boolean  @default(true)
  creadoEn    DateTime @default(now())
  actualizadoEn DateTime @updatedAt
}
```

## Backup / Restore (Manual)

```bash
# Backup
docker compose exec -T postgres pg_dump -U postgres -d mi_api_db > backup_$(date +%Y%m%d_%H%M%S).sql

# Restore (to fresh database)
docker compose exec -T postgres psql -U postgres -d mi_api_db < backup_file.sql
```

## License

GNU General Public License v2.0 (GPL-2.0) - see [LICENSE](LICENSE)