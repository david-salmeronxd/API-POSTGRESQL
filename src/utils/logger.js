import pino from 'pino';

const isDev = process.env.NODE_ENV !== 'production';

let transport;
if (isDev) {
  // Verificar si pino-pretty está disponible
  let hasPretty = false;
  try {
    require.resolve('pino-pretty');
    hasPretty = true;
  } catch {
    hasPretty = false;
  }
  
  if (hasPretty) {
    transport = {
      target: 'pino-pretty',
      options: { colorize: true, translateTime: 'HH:MM:ss Z', ignore: 'pid,hostname' }
    };
  }
}

export const logger = pino({
  level: process.env.LOG_LEVEL || 'info',
  transport,
  base: { service: 'api-productos' }
});

export const requestLogger = (req, res, next) => {
  const start = Date.now();
  res.on('finish', () => {
    const duration = Date.now() - start;
    logger.info({
      method: req.method,
      url: req.originalUrl,
      status: res.statusCode,
      durationMs: duration,
      ip: req.ip,
      userAgent: req.get('user-agent')
    }, 'HTTP Request');
  });
  next();
};