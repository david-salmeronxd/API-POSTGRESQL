import { createApp } from './app.js';
import { config } from './config/index.js';
import { logger } from './utils/logger.js';
import prisma from './prisma/client.js';

const app = createApp();

const server = app.listen(config.port, () => {
  logger.info(`Servidor iniciado en puerto ${config.port}`);
  logger.info(`Entorno: ${config.nodeEnv}`);
  logger.info(`Health check: http://localhost:${config.port}/health`);
});

const shutdown = async (signal) => {
  logger.info(`${signal} recibido. Cerrando servidor...`);
  server.close(async () => {
    await prisma.$disconnect();
    logger.info('Conexiones cerradas');
    process.exit(0);
  });
  setTimeout(() => {
    logger.error('Cierre forzado');
    process.exit(1);
  }, 10000);
};

process.on('SIGTERM', () => shutdown('SIGTERM'));
process.on('SIGINT', () => shutdown('SIGINT'));

export { app };