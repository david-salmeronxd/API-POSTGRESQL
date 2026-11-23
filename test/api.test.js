import { test, before, after, describe } from 'node:test';
import assert from 'node:assert';
import { spawn } from 'node:child_process';

const BASE_URL = process.env.API_BASE_URL || 'http://localhost:3000';

let serverProcess = null;

async function waitForServer(url, maxAttempts = 30) {
  for (let i = 0; i < maxAttempts; i++) {
    try {
      const res = await fetch(`${url}/health`);
      if (res.ok) {
        const data = await res.json();
        if (data.status === 'ok') return true;
      }
    } catch (_) {}
    await new Promise(r => setTimeout(r, 1000));
  }
  throw new Error('Server did not become ready in time');
}

async function startServer() {
  return new Promise((resolve, reject) => {
    serverProcess = spawn('npm', ['run', 'dev'], {
      cwd: '/home/redsuitman/Desktop/API-POSTGRESQL',
      stdio: ['ignore', 'pipe', 'pipe'],
      env: { ...process.env, NODE_ENV: 'test', PORT: '3001' }
    });

    let output = '';
    serverProcess.stdout.on('data', (data) => {
      output += data.toString();
      if (output.includes('Servidor corriendo')) {
        resolve();
      }
    });
    serverProcess.stderr.on('data', (data) => {
      console.error('[SERVER ERR]', data.toString());
    });
    serverProcess.on('error', reject);
    serverProcess.on('exit', (code) => {
      if (code !== 0 && code !== null) {
        console.error(`Server exited with code ${code}`);
      }
    });

    setTimeout(() => reject(new Error('Server start timeout')), 30000);
  });
}

async function stopServer() {
  if (serverProcess) {
    serverProcess.kill('SIGTERM');
    await new Promise(r => setTimeout(r, 1000));
    serverProcess = null;
  }
}

async function apiRequest(path, options = {}) {
  const res = await fetch(`${BASE_URL}${path}`, {
    headers: { 'Content-Type': 'application/json', ...options.headers },
    ...options,
  });
  const text = await res.text();
  let data;
  try { data = JSON.parse(text); } catch { data = text; }
  return { status: res.status, data };
}

describe('API Tests', () => {
  before(async () => {
    await startServer();
    await waitForServer(BASE_URL);
  });

  after(async () => {
    await stopServer();
  });

  test('GET /health returns ok', async () => {
    const { status, data } = await apiRequest('/health');
    assert.strictEqual(status, 200);
    assert.strictEqual(data.status, 'ok');
    assert.ok(data.database === 'connected');
  });

  test('GET / returns API info', async () => {
    const { status, data } = await apiRequest('/');
    assert.strictEqual(status, 200);
    assert.ok(data.message);
    assert.ok(data.endpoints);
  });

  test('GET /api/productos returns array', async () => {
    const { status, data } = await apiRequest('/api/productos');
    assert.strictEqual(status, 200);
    assert.ok(Array.isArray(data));
  });

  test('POST /api/productos creates product', async () => {
    const uniqueName = `Test Product ${Date.now()}`;
    const { status, data } = await apiRequest('/api/productos', {
      method: 'POST',
      body: JSON.stringify({ nombre: uniqueName, precio: 99.99, descripcion: 'Test description' }),
    });
    assert.strictEqual(status, 201);
    assert.ok(data.id);
    assert.strictEqual(data.nombre, uniqueName);
    assert.strictEqual(data.precio, 99.99);
    assert.strictEqual(data.descripcion, 'Test description');
    return data.id;
  });

  test('POST /api/productos validates required fields', async () => {
    let { status, data } = await apiRequest('/api/productos', {
      method: 'POST',
      body: JSON.stringify({ precio: 10 }),
    });
    assert.strictEqual(status, 400);
    assert.ok(data.error);

    ({ status, data } = await apiRequest('/api/productos', {
      method: 'POST',
      body: JSON.stringify({ nombre: 'Test' }),
    }));
    assert.strictEqual(status, 400);
    assert.ok(data.error);

    ({ status, data } = await apiRequest('/api/productos', {
      method: 'POST',
      body: JSON.stringify({ nombre: 'Test', precio: -5 }),
    }));
    assert.strictEqual(status, 400);
    assert.ok(data.error);
  });

  test('DELETE /api/productos/:id deletes product', async () => {
    const createRes = await apiRequest('/api/productos', {
      method: 'POST',
      body: JSON.stringify({ nombre: `To Delete ${Date.now()}`, precio: 10 }),
    });
    assert.strictEqual(createRes.status, 201);
    const id = createRes.data.id;

    const { status, data } = await apiRequest(`/api/productos/${id}`, {
      method: 'DELETE',
    });
    assert.strictEqual(status, 200);
    assert.ok(data.message);
    assert.strictEqual(data.producto.id, id);

    const listRes = await apiRequest('/api/productos');
    const exists = listRes.data.some(p => p.id === id);
    assert.strictEqual(exists, false);
  });

  test('DELETE /api/productos/:id returns 404 for non-existent', async () => {
    const { status, data } = await apiRequest('/api/productos/999999', {
      method: 'DELETE',
    });
    assert.strictEqual(status, 404);
    assert.ok(data.error);
  });

  test('DELETE /api/productos/:id returns 400 for invalid id', async () => {
    const { status, data } = await apiRequest('/api/productos/abc', {
      method: 'DELETE',
    });
    assert.strictEqual(status, 400);
    assert.ok(data.error);
  });
});