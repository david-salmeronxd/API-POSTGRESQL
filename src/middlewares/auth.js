import jwt from 'jsonwebtoken';
import crypto from 'crypto';
import { config } from '../config/index.js';
import { ApiError } from '../utils/ApiError.js';

const apiKeyBuffer = config.apiKey ? Buffer.from(config.apiKey, 'utf8') : Buffer.alloc(0);

export const authenticate = (req, res, next) => {
  const authHeader = req.headers.authorization;

  if (authHeader?.startsWith('Bearer ')) {
    const token = authHeader.slice(7);
    try {
      const decoded = jwt.verify(token, config.jwtSecret, {
        issuer: 'api-productos',
        audience: 'api-productos-client',
        clockTolerance: 30
      });
      req.user = decoded;
      return next();
    } catch (err) {
      return next(ApiError.unauthorized('Token inválido o expirado'));
    }
  }

  const apiKey = req.headers['x-api-key'];
  if (apiKey && config.apiKey) {
    const providedBuffer = Buffer.from(apiKey, 'utf8');
    if (apiKeyBuffer.length === providedBuffer.length &&
        crypto.timingSafeEqual(apiKeyBuffer, providedBuffer)) {
      req.user = { type: 'api-key' };
      return next();
    }
  }

  next(ApiError.unauthorized('Se requiere autenticación (Bearer token o X-API-Key)'));
};

export const optionalAuth = (req, res, next) => {
  const authHeader = req.headers.authorization;
  if (authHeader?.startsWith('Bearer ')) {
    const token = authHeader.slice(7);
    try {
      req.user = jwt.verify(token, config.jwtSecret);
    } catch (err) {
      // Ignorar token inválido en modo opcional
    }
  }
  next();
};

export const generateToken = (payload, expiresIn = config.jwtExpiresIn) => {
  return jwt.sign(payload, config.jwtSecret, { expiresIn });
};

export const verifyToken = (token) => jwt.verify(token, config.jwtSecret);