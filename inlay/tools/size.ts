// Size check of the built page. Run after `npm run build`.
//
// Initial: index.html, every file it references and their static imports,
// the load of the page. Total: every file of dist/.
// Exit code 1 when a budget is exceeded or the build is missing.

import { readFileSync, readdirSync, statSync } from 'node:fs';
import { join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';

// 90kB: the phone layout (sheet, strip, zoom, steppers, hit test) added 19kB and the
// finger holes (polygon union, pane, hash) 7kB to the 56kB of the desktop page.
export const INITIAL_BUDGET = 90_000;
export const TOTAL_BUDGET = 90_000;
const BASE = '/rcbench/inlay/';

const dist = fileURLToPath(new URL('../dist/', import.meta.url));

function files(dir: string): string[] {
  const out: string[] = [];
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    const path = join(dir, entry.name);
    if (entry.isDirectory()) out.push(...files(path));
    else out.push(path);
  }
  return out;
}

let all: string[];
let html: string;
try {
  all = files(dist);
  html = readFileSync(join(dist, 'index.html'), 'utf8');
} catch {
  console.error('dist/index.html is missing. Run `npm run build` first.');
  process.exit(1);
}

const size = (path: string): number => statSync(path).size;
const kb = (bytes: number): string => `${(bytes / 1000).toFixed(1)} kB`;
const referenced = [...html.matchAll(/(?:src|href)="([^"]+)"/g)]
  .map((m) => m[1] as string)
  .filter((ref) => ref.startsWith(BASE))
  .map((ref) => join(dist, ref.slice(BASE.length)));
// A referenced script's static imports load with it: follow them, not the dynamic import()s.
const loaded = new Set<string>(referenced);
const queue = [...referenced];
while (queue.length > 0) {
  const path = queue.pop()!;
  if (!path.endsWith('.js')) continue;
  const code = readFileSync(path, 'utf8');
  for (const m of code.matchAll(/(?:\bfrom|\bimport)\s*["'](\.\/[^"']+)["']/g)) {
    const dep = join(path, '..', m[1] as string);
    if (!loaded.has(dep)) {
      loaded.add(dep);
      queue.push(dep);
    }
  }
}
const initial = size(join(dist, 'index.html')) + [...loaded].reduce((sum, path) => sum + size(path), 0);
const total = all.reduce((sum, path) => sum + size(path), 0);

for (const path of all) console.log(`${kb(size(path)).padStart(10)}  ${relative(dist, path)}`);
console.log(`initial ${kb(initial)} of ${kb(INITIAL_BUDGET)}`);
console.log(`total   ${kb(total)} of ${kb(TOTAL_BUDGET)}`);
if (initial > INITIAL_BUDGET || total > TOTAL_BUDGET) {
  console.error('The build exceeds its size budget.');
  process.exit(1);
}
