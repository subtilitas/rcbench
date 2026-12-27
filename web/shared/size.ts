// The size check of a built page, for the build tools of the four web apps.
// Run after `npm run build`; this file is not part of any page.
//
// Initial: index.html, every file it references and their static imports,
// the load before a click. Total: every file of dist/, less the folders in
// `unbudgeted`. A folder in `unbudgeted` is reported and has no budget. A
// folder in `forbidden` is not part of a build: its presence fails the check.

import { readFileSync, readdirSync, statSync } from 'node:fs';
import { join, relative } from 'node:path';

/**
 * What a build is judged by: the folder of the build, the address the page is served at, the
 * budgets in bytes, the folders outside the total and the folders a build may not hold.
 */
export type SizeOptions = {
  /** The folder of the build. */
  dist: string;
  /** The address the page is served at, such as `/rcbench/logs/`. */
  base: string;
  /** The budget of the initial load, in bytes. */
  initial: number;
  /** The budget of the whole build, in bytes. */
  total: number;
  /** Top folders of dist/ outside the total, with no budget of their own. */
  unbudgeted?: readonly string[];
  /** Top folders that a build does not hold, with the reason. */
  forbidden?: Readonly<Record<string, string>>;
};

/** What the check found: the figures and the failures, in text. */
export type SizeReport = { initial: number; total: number; lines: string[]; errors: string[] };

/** A size in kilobytes, one decimal. */
export const kb = (bytes: number): string => `${(bytes / 1000).toFixed(1)} kB`;

/** Every file under `dir`, with its path. */
function files(dir: string): string[] {
  const out: string[] = [];
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    const path = join(dir, entry.name);
    if (entry.isDirectory()) out.push(...files(path));
    else out.push(path);
  }
  return out;
}

/** The top folder of `path` below `dist`. */
const top = (dist: string, path: string): string => relative(dist, path).split(/[\\/]/)[0] ?? '';

/**
 * The files the page loads at its start: index.html, the files it names
 * under `base` and the static imports of those scripts. A dynamic import()
 * is not followed.
 */
export function initialFiles(dist: string, base: string, html: string): Set<string> {
  const referenced = [...html.matchAll(/(?:src|href)="([^"]+)"/g)]
    .map((m) => m[1] as string)
    .filter((ref) => ref.startsWith(base))
    .map((ref) => join(dist, ref.slice(base.length)));
  const loaded = new Set<string>([join(dist, 'index.html'), ...referenced]);
  const queue = [...referenced];
  while (queue.length > 0) {
    const path = queue.pop() as string;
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
  return loaded;
}

/** Measures the build in `o.dist` and judges it against the budgets. Throws when dist/index.html is missing. */
export function measure(o: SizeOptions): SizeReport {
  const all = files(o.dist);
  const html = readFileSync(join(o.dist, 'index.html'), 'utf8');
  const size = (path: string): number => statSync(path).size;
  const sum = (paths: Iterable<string>): number => [...paths].reduce((n, path) => n + size(path), 0);
  const free = new Set(o.unbudgeted ?? []);
  const initialSet = initialFiles(o.dist, o.base, html);
  const initial = sum(initialSet);
  const total = sum(all.filter((path) => !free.has(top(o.dist, path))));
  const lines = all.map((path) => `${kb(size(path)).padStart(10)}  ${relative(o.dist, path)}`);
  const errors: string[] = [];
  lines.push(`initial ${kb(initial)} of ${kb(o.initial)}`);
  lines.push(`total   ${kb(total)} of ${kb(o.total)}${free.size > 0 ? ', without the folders outside the budget' : ''}`);
  for (const name of free) {
    const inside = all.filter((path) => top(o.dist, path) === name);
    lines.push(`${name} ${kb(sum(inside))} in ${inside.length} files`);
    const named = [...initialSet].filter((path) => top(o.dist, path) === name);
    if (named.length > 0) errors.push(`The first load holds files of ${name}/: ${named.map((p) => relative(o.dist, p)).join(', ')}`);
  }
  for (const [name, why] of Object.entries(o.forbidden ?? {})) {
    if (all.some((path) => top(o.dist, path) === name)) errors.push(`dist/ holds a ${name}/ folder: ${why}`);
  }
  if (initial > o.initial || total > o.total) errors.push('The build exceeds its size budget.');
  return { initial, total, lines, errors };
}

/** The command of a tool: prints the report and exits with 1 on a failure or a missing build. */
export function run(o: SizeOptions): void {
  let report: SizeReport;
  try {
    report = measure(o);
  } catch {
    console.error('dist/index.html is missing. Run `npm run build` first.');
    process.exit(1);
  }
  for (const line of report.lines) console.log(line);
  for (const error of report.errors) console.error(error);
  if (report.errors.length > 0) process.exit(1);
}
