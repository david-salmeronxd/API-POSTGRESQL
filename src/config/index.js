import fs from 'fs';
import path from 'path';

const isProduction = process.env.NODE_ENV === 'production';
const defaultJwtSecret = 'dev-secret-change-in-production';

const readSecret = (filePath) => {
  try {
    if (filePath && fs.existsSync(filePath)) {
      return fs.readFileSync(filePath, 'utf8').trim();
    }
  } catch {
    // Ignorar errores de lectura
  }
  return null;
};

const jwtSecret = readSecret(process.env.JWT_SECRET_FILE) || process.env.JWT_SECRET || defaultJwtSecret;
const apiKey = readSecret(process.env.API_KEY_FILE) || process.env.API_KEY;
const corsOrigin = process.env.CORS_ORIGIN || '*';

if (isProduction && (jwtSecret === defaultJwtSecret || !process.env.JWT_SECRET_FILE && !process.env.JWT_SECRET)) {
  throw new Error('JWT_SECRET must be set to a secure random value in production (via JWT_SECRET or JWT_SECRET_FILE)');
}

if (isProduction && !apiKey) {
  throw new Error('API_KEY must be set in production (via API_KEY or API_KEY_FILE)');
}

if (isProduction && (corsOrigin === '*' || !process.env.CORS_ORIGIN)) {
  throw new Error('CORS_ORIGIN must be explicitly set in production (no wildcard)');
}

export const config = {
  port: parseInt(process.env.PORT || '3000', 10),
  nodeEnv: process.env.NODE_ENV || 'development',
  corsOrigin,
  jwtSecret,
  jwtExpiresIn: process.env.JWT_EXPIRES_IN || '24h',
  apiKey,
  rateLimit: {
    windowMs: parseInt(process.env.RATE_LIMIT_WINDOW_MS || '900000', 10),
    maxRequests: parseInt(process.env.RATE_LIMIT_MAX_REQUESTS || (isProduction ? '60' : '100'), 10)
  },
  pagination: {
    defaultLimit: 10,
    maxLimit: 100
  }
};