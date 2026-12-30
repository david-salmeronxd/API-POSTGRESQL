import { Router } from 'express';
import { productosController } from '../controllers/productos.controller.js';
import { authenticate } from '../middlewares/auth.js';
import { validate } from '../middlewares/validation.js';
import {
  createProductoSchema,
  updateProductoSchema,
  listProductosQuerySchema,
  idParamSchema
} from '../schemas/productos.schemas.js';

const router = Router();

router.use(authenticate);

router.get('/', validate(listProductosQuerySchema, 'query'), productosController.list);
router.get('/:id', validate(idParamSchema, 'params'), productosController.getById);
router.post('/', validate(createProductoSchema), productosController.create);
router.put('/:id', validate(idParamSchema, 'params'), validate(updateProductoSchema), productosController.update);
router.patch('/:id', validate(idParamSchema, 'params'), validate(updateProductoSchema), productosController.partialUpdate);
router.delete('/:id', validate(idParamSchema, 'params'), productosController.delete);

export default router;