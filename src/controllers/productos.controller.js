import { productosService } from '../services/products.service.js';

const getAuditContext = (req) => ({
  usuario: req.user?.sub || req.user?.type || 'unknown',
  ip: req.ip
});

export const productosController = {
  async list(req, res, next) {
    try {
      const result = await productosService.findAll(req.query, req.originalUrl);
      res.json({ success: true, ...result });
    } catch (err) {
      next(err);
    }
  },

  async getById(req, res, next) {
    try {
      const { id } = req.params;
      const producto = await productosService.findById(id);
      res.json({ success: true, data: producto });
    } catch (err) {
      next(err);
    }
  },

  async create(req, res, next) {
    try {
      const context = getAuditContext(req);
      const producto = await productosService.create(req.body, context);
      res.status(201).json({ success: true, data: producto });
    } catch (err) {
      next(err);
    }
  },

  async update(req, res, next) {
    try {
      const { id } = req.params;
      const context = getAuditContext(req);
      const producto = await productosService.update(id, req.body, context);
      res.json({ success: true, data: producto });
    } catch (err) {
      next(err);
    }
  },

  async partialUpdate(req, res, next) {
    try {
      const { id } = req.params;
      const context = getAuditContext(req);
      const producto = await productosService.update(id, req.body, context);
      res.json({ success: true, data: producto });
    } catch (err) {
      next(err);
    }
  },

  async delete(req, res, next) {
    try {
      const { id } = req.params;
      const hard = req.query.hard === 'true';
      const context = getAuditContext(req);
      const producto = hard
        ? await productosService.hardDelete(id, context)
        : await productosService.softDelete(id, context);
      res.json({
        success: true,
        message: hard ? 'Producto eliminado permanentemente' : 'Producto desactivado',
        data: producto
      });
    } catch (err) {
      next(err);
    }
  }
};