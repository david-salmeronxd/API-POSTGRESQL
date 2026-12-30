import { ApiError } from '../utils/ApiError.js';

export const validate = (schema, source = 'body') => {
  return (req, res, next) => {
    try {
      const data = req[source];
      const result = schema.safeParse(data);

      if (!result.success) {
        throw ApiError.badRequest('Datos de entrada inválidos', result.error.errors);
      }

      req[source] = result.data;
      next();
    } catch (err) {
      next(err);
    }
  };
};