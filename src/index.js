import express from 'express';
import cors from 'cors';
import { PrismaClient } from '@prisma/client';
import 'dotenv/config';

const app = express();
const prisma = new PrismaClient({
  log: process.env.NODE_ENV === 'development' ? ['query', 'error', 'warn'] : ['error'],
});
const PORT = process.env.PORT || 3000;

// Middlewares
app.use(cors({
  origin: process.env.CORS_ORIGIN || '*',
  credentials: true,
}));
app.use(express.json());

// Request logging en desarrollo
if (process.env.NODE_ENV === 'development') {
  app.use((req, _res, next) => {
    console.log(`[${new Date().toISOString()}] ${req.method} ${req.path}`);
    next();
  });
}

// Health check endpoint
app.get('/health', async (_req, res) => {
  try {
    await prisma.$queryRaw`SELECT 1`;
    res.json({
      status: 'ok',
      timestamp: new Date().toISOString(),
      uptime: process.uptime(),
      database: 'connected',
      version: process.env.npm_package_version || '1.0.0',
    });
  } catch (error) {
    res.status(503).json({
      status: 'degraded',
      timestamp: new Date().toISOString(),
      uptime: process.uptime(),
      database: 'disconnected',
      error: error.message,
    });
  }
});

// Root endpoint
app.get('/', (_req, res) => {
  res.json({
    message: 'API en ejecución',
    version: process.env.npm_package_version || '1.0.0',
    endpoints: {
      health: 'GET /health',
      productos: {
        list: 'GET /api/productos',
        create: 'POST /api/productos',
        delete: 'DELETE /api/productos/:id',
      },
    },
  });
});

// Validación simple
const validateProducto = (req, res, next) => {
  const { nombre, precio, descripcion } = req.body;
  if (!nombre || typeof nombre !== 'string' || nombre.trim().length === 0) {
    return res.status(400).json({ error: 'El campo "nombre" es obligatorio y debe ser texto' });
  }
  if (precio === undefined || precio === null || isNaN(Number(precio))) {
    return res.status(400).json({ error: 'El campo "precio" es obligatorio y debe ser un número' });
  }
  if (Number(precio) < 0) {
    return res.status(400).json({ error: 'El precio no puede ser negativo' });
  }
  req.body.nombre = nombre.trim();
  req.body.precio = Number(precio);
  if (descripcion !== undefined) req.body.descripcion = String(descripcion).trim();
  next();
};

// GET /api/productos - Listar todos
app.get('/api/productos', async (req, res) => {
  try {
    const productos = await prisma.producto.findMany({
      orderBy: { creadoEn: 'desc' },
    });
    res.json(productos);
  } catch (error) {
    console.error('Error GET /api/productos:', error);
    res.status(500).json({ error: 'Error al obtener productos', details: error.message });
  }
});

// POST /api/productos - Crear
app.post('/api/productos', validateProducto, async (req, res) => {
  try {
    const { nombre, precio, descripcion } = req.body;
    const nuevoProducto = await prisma.producto.create({
      data: {
        nombre,
        precio,
        descripcion: descripcion || null,
      },
    });
    res.status(201).json(nuevoProducto);
  } catch (error) {
    console.error('Error POST /api/productos:', error);
    if (error.code === 'P2002') {
      return res.status(409).json({ error: 'Ya existe un producto con ese nombre' });
    }
    res.status(500).json({ error: 'Error al crear producto', details: error.message });
  }
});

// DELETE /api/productos/:id - Eliminar
app.delete('/api/productos/:id', async (req, res) => {
  try {
    const { id } = req.params;
    const parsedId = parseInt(id, 10);
    if (isNaN(parsedId)) {
      return res.status(400).json({ error: 'ID inválido' });
    }
    const productoEliminado = await prisma.producto.delete({
      where: { id: parsedId },
    });
    res.json({ message: 'Producto eliminado correctamente', producto: productoEliminado });
  } catch (error) {
    console.error('Error DELETE /api/productos/:id:', error);
    if (error.code === 'P2025') {
      return res.status(404).json({ error: 'Producto no encontrado' });
    }
    res.status(500).json({ error: 'Error al eliminar producto', details: error.message });
  }
});

// 404 handler
app.use((_req, res) => {
  res.status(404).json({ error: 'Endpoint no encontrado' });
});

// Global error handler
app.use((err, _req, res, _next) => {
  console.error('Error no manejado:', err);
  res.status(500).json({ error: 'Error interno del servidor' });
});

// Graceful shutdown
const shutdown = async (signal) => {
  console.log(`\n${signal} recibido. Cerrando conexiones...`);
  try {
    await prisma.$disconnect();
    console.log('Prisma desconectado.');
    process.exit(0);
  } catch (error) {
    console.error('Error al cerrar:', error);
    process.exit(1);
  }
};

process.on('SIGTERM', () => shutdown('SIGTERM'));
process.on('SIGINT', () => shutdown('SIGINT'));

// Start server
const server = app.listen(PORT, () => {
  console.log(`🚀 Servidor corriendo en http://localhost:${PORT}`);
  console.log(`📋 Health check: http://localhost:${PORT}/health`);
  console.log(`📦 API Productos: http://localhost:${PORT}/api/productos`);
});

export { app, prisma, server };