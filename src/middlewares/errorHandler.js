import { ApiError } from '../utils/ApiError.js';
import { logger } from '../utils/logger.js';
import { Prisma } from '@prisma/client';

export const errorHandler = (err, req, res, next) => {
  logger.error({
    message: err.message,
    stack: err.stack,
    path: req.path,
    method: req.method,
    statusCode: err.statusCode || 500
  }, 'Error capturado');

  if (err instanceof ApiError) {
    return res.status(err.statusCode).json({
      success: false,
      message: err.message,
      errors: err.errors || undefined
    });
  }

  if (err instanceof Prisma.PrismaClientKnownRequestError) {
    switch (err.code) {
      case 'P2002':
        return res.status(409).json({
          success: false,
          message: 'Ya existe un registro con ese valor único',
          field: err.meta?.target
        });
      case 'P2025':
        return res.status(404).json({
          success: false,
          message: 'Registro no encontrado'
        });
      case 'P2003':
        return res.status(400).json({
          success: false,
          message: 'Violación de clave foránea',
          field: err.meta?.field_name
        });
    }
  }

  if (err.name === 'ZodError') {
    return res.status(400).json({
      success: false,
      message: 'Datos de entrada inválidos',
      errors: err.errors.map(e => ({
        field: e.path.join('.'),
        message: e.message
      }))
    });
  }

  const message = process.env.NODE_ENV === 'production'
    ? 'Error interno del servidor'
    : err.message;

  return res.status(500).json({ success: false, message });
};

export const notFoundHandler = (req, res, next) => {
  next(ApiError.notFound(`Ruta ${req.method} ${req.path} no encontrada`));
};