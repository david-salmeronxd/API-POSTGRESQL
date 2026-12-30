import { Router } from 'express';
import productosRouter from './productos.routes.js';
import { authenticate } from '../middlewares/auth.js';
import { validate } from '../middlewares/validation.js';
import { z } from 'zod';
import prisma from '../prisma/client.js';

const router = Router();

router.get('/health', (req, res) => {
  res.json({ status: 'ok', timestamp: new Date().toISOString() });
});

router.get('/', (req, res) => {
  res.json({
    message: 'API-POSTGRESQL - REST API con Node.js, Express, Prisma y PostgreSQL',
    version: '1.0.0',
    endpoints: {
      health: 'GET /health',
      productos: {
        list: 'GET /api/productos',
        get: 'GET /api/productos/:id',
        create: 'POST /api/productos',
        update: 'PUT /api/productos/:id',
        partialUpdate: 'PATCH /api/productos/:id',
        delete: 'DELETE /api/productos/:id?hard=true'
      },
      audit: 'GET /api/audit/logs (requiere autenticación)'
    }
  });
});

router.use('/api/productos', productosRouter);

// Audit logs endpoint (solo para usuarios autenticados)
const auditQuerySchema = z.object({
  page: z.coerce.number().int().positive().default(1),
  limit: z.coerce.number().int().positive().max(100).default(20),
  tabla: z.string().optional(),
  accion: z.enum(['INSERT', 'UPDATE', 'DELETE', 'SOFT_DELETE', 'HARD_DELETE']).optional(),
  desde: z.string().datetime().optional(),
  hasta: z.string().datetime().optional()
});

router.get('/api/audit/logs', authenticate, validate(auditQuerySchema, 'query'), async (req, res, next) => {
  try {
    const { page, limit, tabla, accion, desde, hasta } = req.query;

    const where = {};
    if (tabla) where.tabla = tabla;
    if (accion) where.accion = accion;
    if (desde || hasta) {
      where.creado_en = {};
      if (desde) where.creado_en.gte = new Date(desde);
      if (hasta) where.creado_en.lte = new Date(hasta);
    }

    const skip = (page - 1) * limit;

    const [items, total] = await Promise.all([
      prisma.$queryRawUnsafe(
        `SELECT * FROM audit_log WHERE ${Object.keys(where).length ? Object.entries(where).map(([k, v], i) => `"${k}" = $${i + 1}`).join(' AND ') : '1=1'} ORDER BY "creado_en" DESC LIMIT $${Object.keys(where).length + 1} OFFSET $${Object.keys(where).length + 2}`,
        ...Object.values(where),
        limit,
        skip
      ),
      prisma.$queryRawUnsafe(
        `SELECT COUNT(*) FROM audit_log WHERE ${Object.keys(where).length ? Object.entries(where).map(([k, v], i) => `"${k}" = $${i + 1}`).join(' AND ') : '1=1'}`,
        ...Object.values(where)
      )
    ]);

    res.json({
      success: true,
      data: items,
      pagination: {
        currentPage: page,
        limit,
        totalItems: Number(total[0]?.count || 0),
        totalPages: Math.ceil(Number(total[0]?.count || 0) / limit),
        hasNext: page < Math.ceil(Number(total[0]?.count || 0) / limit),
        hasPrev: page > 1
      }
    });
  } catch (err) {
    next(err);
  }
});

export default router;