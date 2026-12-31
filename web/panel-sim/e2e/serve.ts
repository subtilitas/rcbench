// Serves out/ at /rcbench/panel-sim/ on 127.0.0.1, for the browser test: the
// four file types of the build with the types GitHub Pages gives them, and
// 404 for everything else. The port is the first argument.

import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { extname } from 'node:path';

const BASE = '/rcbench/panel-sim/';
const OUT = new URL('../out/', import.meta.url);
const TYPES: Readonly<Record<string, string>> = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.wasm': 'application/wasm',
};

const server = createServer(async (request, response) => {
  const path = (request.url ?? '').split('?')[0] ?? '';
  const name = path === BASE ? 'index.html' : path.slice(BASE.length);
  // The build has no folder: a name with a slash is none of its files.
  const type = path.startsWith(BASE) && !name.includes('/') ? TYPES[extname(name)] : undefined;
  try {
    if (type === undefined) throw new Error('no such file');
    const body = await readFile(new URL(name, OUT));
    response.writeHead(200, { 'content-type': type }).end(body);
  } catch {
    response.writeHead(404).end();
  }
});

server.listen(Number(process.argv[2] ?? 4176), '127.0.0.1');
