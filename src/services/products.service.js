import prisma from '../prisma/client.js';
import { ApiError } from '../utils/ApiError.js';
import { buildPagination, getPaginationParams } from '../utils/pagination.js';
import { config } from '../config/index.js';
import { auditService } from './audit.service.js';

const serializeProducto = (p) => ({
  ...p,
  precio: Number(p.precio) // Decimal -> number para JSON
});

export const productosService = {
  async findAll(query, baseUrl) {
    const { page, limit } = getPaginationParams(query, config);

    const where = {};
    if (query.disponible !== undefined) where.disponible = query.disponible;
    if (query.nombre) where.nombre = { contains: query.nombre, mode: 'insensitive' };
    if (query.minPrecio || query.maxPrecio) {
      where.precio = {};
      if (query.minPrecio) where.precio.gte = query.minPrecio;
      if (query.maxPrecio) where.precio.lte = query.maxPrecio;
    }

    // Validar sortBy contra lista permitida (defensa en profundidad)
    const allowedSort = ['nombre', 'precio', 'creadoEn', 'actualizadoEn'];
    const sortBy = allowedSort.includes(query.sortBy) ? query.sortBy : 'creadoEn';
    const sortOrder = query.sortOrder === 'asc' ? 'asc' : 'desc';

    const [items, total] = await Promise.all([
      prisma.producto.findMany({
        where,
        skip: (page - 1) * limit,
        take: limit,
        orderBy: { [sortBy]: sortOrder }
      }),
      prisma.producto.count({ where })
    ]);

    return {
      data: items.map(serializeProducto),
      pagination: buildPagination(page, limit, total, baseUrl, query)
    };
  },

  async findById(id) {
    const producto = await prisma.producto.findUnique({ where: { id } });
    if (!producto) throw ApiError.notFound('Producto no encontrado');
    return serializeProducto(producto);
  },

  async create(data, context = {}) {
    try {
      const producto = await prisma.producto.create({ data });
      const serialized = serializeProducto(producto);
      await auditService.log({
        tabla: 'productos',
        accion: 'INSERT',
        usuario: context.usuario,
        ip: context.ip,
        datosNuevos: serialized
      });
      return serialized;
    } catch (error) {
      if (error.code === 'P2002') throw ApiError.conflict('Ya existe un producto con ese nombre');
      throw error;
    }
  },

  async update(id, data, context = {}) {
    try {
      const viejo = await prisma.producto.findUnique({ where: { id } });
      if (!viejo) throw ApiError.notFound('Producto no encontrado');

      const producto = await prisma.producto.update({
        where: { id },
        data
      });
      const serialized = serializeProducto(producto);
      await auditService.log({
        tabla: 'productos',
        accion: 'UPDATE',
        usuario: context.usuario,
        ip: context.ip,
        datosNuevos: serialized,
        datosViejos: serializeProducto(viejo)
      });
      return serialized;
    } catch (error) {
      if (error.code === 'P2025') throw ApiError.notFound('Producto no encontrado');
      if (error.code === 'P2002') throw ApiError.conflict('Ya existe un producto con ese nombre');
      throw error;
    }
  },

  async softDelete(id, context = {}) {
    try {
      const viejo = await prisma.producto.findUnique({ where: { id } });
      if (!viejo) throw ApiError.notFound('Producto no encontrado');

      const producto = await prisma.producto.update({
        where: { id },
        data: { disponible: false, actualizadoEn: new Date() }
      });
      const serialized = serializeProducto(producto);
      await auditService.log({
        tabla: 'productos',
        accion: 'SOFT_DELETE',
        usuario: context.usuario,
        ip: context.ip,
        datosNuevos: serialized,
        datosViejos: serializeProducto(viejo)
      });
      return serialized;
    } catch (error) {
      if (error.code === 'P2025') throw ApiError.notFound('Producto no encontrado');
      throw error;
    }
  },

  async hardDelete(id, context = {}) {
    try {
      const viejo = await prisma.producto.findUnique({ where: { id } });
      if (!viejo) throw ApiError.notFound('Producto no encontrado');

      await prisma.producto.delete({ where: { id } });
      await auditService.log({
        tabla: 'productos',
        accion: 'HARD_DELETE',
        usuario: context.usuario,
        ip: context.ip,
        datosViejos: serializeProducto(viejo)
      });
      return serializeProducto(viejo);
    } catch (error) {
      if (error.code === 'P2025') throw ApiError.notFound('Producto no encontrado');
      throw error;
    }
  }
};