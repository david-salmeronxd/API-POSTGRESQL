import rateLimit from 'express-rate-limit';
import { config } from '../config/index.js';
import { ApiError } from '../utils/ApiError.js';

// Usar keyGenerator por defecto (IP) para rateLimiter general
// Para authRateLimiter, usar keyGenerator que prefija con 'auth:' (válido para express-rate-limit v8+)
export const rateLimiter = rateLimit({
  windowMs: config.rateLimit.windowMs,
  max: config.rateLimit.maxRequests,
  standardHeaders: true,
  legacyHeaders: false,
  skip: (req) => req.path === '/health',
  handler: (req, res, next) => {
    next(ApiError.tooManyRequests());
  }
});

export const authRateLimiter = rateLimit({
  windowMs: 15 * 60 * 1000,
  max: 5,
  standardHeaders: true,
  legacyHeaders: false,
  keyGenerator: (req) => `auth:${req.ip || req.socket.remoteAddress || 'unknown'}`,
  handler: (req, res, next) => {
    next(ApiError.tooManyRequests('Demasiados intentos de autenticación, intente más tarde'));
  },
  // Deshabilitar validación de keyGenerator para authRateLimiter
  validate: false
});