import express from 'express';
import { config } from './config/index.js';
import { securityMiddleware } from './middlewares/security.js';
import { rateLimiter } from './middlewares/rateLimiter.js';
import { requestLogger } from './utils/logger.js';
import { errorHandler, notFoundHandler } from './middlewares/errorHandler.js';
import mainRouter from './routes/index.js';

export const createApp = () => {
  const app = express();

  app.use(express.json({ limit: '10kb' }));
  app.use(express.urlencoded({ extended: true }));
  app.use(requestLogger);
  app.use(rateLimiter);
  securityMiddleware(app);

  app.use('/', mainRouter);

  app.use(notFoundHandler);
  app.use(errorHandler);

  return app;
};