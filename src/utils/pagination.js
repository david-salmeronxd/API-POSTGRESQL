export const buildPagination = (page, limit, total, baseUrl, queryParams = {}) => {
  const totalPages = Math.ceil(total / limit);
  const hasNext = page < totalPages;
  const hasPrev = page > 1;

  const buildUrl = (p) => {
    const params = new URLSearchParams({ ...queryParams, page: String(p), limit: String(limit) });
    return `${baseUrl}?${params.toString()}`;
  };

  return {
    currentPage: page,
    limit,
    totalItems: total,
    totalPages,
    hasNext,
    hasPrev,
    nextPage: hasNext ? buildUrl(page + 1) : null,
    prevPage: hasPrev ? buildUrl(page - 1) : null
  };
};

export const getPaginationParams = (query, config) => {
  const page = Math.max(1, parseInt(query.page) || 1);
  const limit = Math.min(
    config.pagination.maxLimit,
    Math.max(1, parseInt(query.limit) || config.pagination.defaultLimit)
  );
  return { page, limit };
};