import { z } from 'zod';

export const productoBaseSchema = z.object({
  nombre: z.string()
    .min(1, 'El nombre es obligatorio')
    .max(120, 'El nombre no puede exceder 120 caracteres')
    .trim(),
  precio: z.number()
    .positive('El precio debe ser positivo')
    .max(999999.99, 'Precio demasiado alto')
    .multipleOf(0.01, 'Máximo 2 decimales'),
  descripcion: z.string()
    .max(500, 'La descripción no puede exceder 500 caracteres')
    .trim()
    .optional()
    .nullable(),
  disponible: z.boolean().default(true).optional()
});

export const createProductoSchema = productoBaseSchema.required({
  nombre: true,
  precio: true
});

export const updateProductoSchema = productoBaseSchema.partial()
  .refine(data => Object.keys(data).length > 0, {
    message: 'Al menos un campo debe ser proporcionado para actualizar'
  });

export const listProductosQuerySchema = z.object({
  page: z.coerce.number().int().positive().default(1),
  limit: z.coerce.number().int().positive().max(100).default(10),
  disponible: z.coerce.boolean().optional(),
  nombre: z.string().trim().optional(),
  minPrecio: z.coerce.number().positive().optional(),
  maxPrecio: z.coerce.number().positive().optional(),
  sortBy: z.enum(['nombre', 'precio', 'creadoEn', 'actualizadoEn']).default('creadoEn'),
  sortOrder: z.enum(['asc', 'desc']).default('desc')
});

export const idParamSchema = z.object({
  id: z.coerce.number().int().positive('ID inválido')
});