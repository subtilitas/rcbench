// Writes dist-single/index.html: the built page with its script and its
// style sheet inlined, one file that opens from a disk or a mail with no
// server.  Run after `vite build` (`npm run single` does both).  The page
// has one script, one style sheet and no dynamic import, no web worker and
// no fetch, so the file is the whole page.
//
// Exit code 1 when the build is missing or holds anything that is not one
// script and one style sheet.

import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const BASE = '/rcbench/inlay/';
const SITE = 'https://subtilitas.github.io/rcbench/';
const dist = fileURLToPath(new URL('../dist/', import.meta.url));
const out = fileURLToPath(new URL('../dist-single/', import.meta.url));

function fail(why: string): never {
  console.error(`single: ${why}`);
  process.exit(1);
}

/** Text that is safe inside an inline <script> or <style>. */
const inline = (text: string, tag: 'script' | 'style'): string => text.replace(new RegExp(`</${tag}`, 'gi'), `<\\/${tag}`);

let html: string;
try {
  html = readFileSync(join(dist, 'index.html'), 'utf8');
} catch {
  fail('dist/index.html is missing. Run `npm run build` first.');
}
const assets = readdirSync(join(dist, 'assets'));
if (assets.some((a) => !a.endsWith('.js') && !a.endsWith('.css'))) fail(`dist/assets holds a file that is neither script nor style: ${assets.join(', ')}`);
if (assets.filter((a) => a.endsWith('.js')).length !== 1) fail('dist/assets does not hold exactly one script: the build is split');

const read = (ref: string): string => readFileSync(join(dist, ref.slice(BASE.length)), 'utf8');
let scripts = 0;
let styles = 0;
html = html.replace(/<script type="module"[^>]*\ssrc="([^"]+)"[^>]*><\/script>/g, (_all, src: string) => {
  scripts += 1;
  return `<script type="module">${inline(read(src), 'script')}</script>`;
});
html = html.replace(/<link rel="stylesheet"[^>]*\shref="([^"]+)"[^>]*>/g, (_all, href: string) => {
  styles += 1;
  return `<style>${inline(read(href), 'style')}</style>`;
});
if (scripts !== 1 || styles !== 1) fail(`index.html references ${scripts} scripts and ${styles} style sheets; expected 1 and 1`);
// The links to the other pages of the site: the file lies on a disk.
html = html.replaceAll('href="../', `href="${SITE}`);
if (/\s(?:src|href)="\//.test(html)) fail('index.html still points at a file of the site');

mkdirSync(out, { recursive: true });
writeFileSync(join(out, 'index.html'), html);
console.log(`dist-single/index.html: ${(html.length / 1000).toFixed(1)} kB`);
