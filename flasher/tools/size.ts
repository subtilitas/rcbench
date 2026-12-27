// Size check of the built page. Run after `npm run build`.
//
// Initial: index.html, every file it references and their static imports, the
// load before a click. Total: every file of dist/, esptool-js and its flasher
// stubs included. The firmware images under fw/ are not part of dist/: the
// deploy adds them. Exit code 1 when a budget is exceeded or the build is
// missing. The check itself is in web/shared/size.ts.

import { fileURLToPath } from 'node:url';
import { run } from '../../web/shared/size.ts';

/** The budget of the first load of the page, in bytes: 120,000. */
export const INITIAL_BUDGET = 120_000;
/** The budget of the whole build, in bytes: 600,000. */
export const TOTAL_BUDGET = 600_000;

run({
  dist: fileURLToPath(new URL('../dist/', import.meta.url)),
  base: '/rcbench/flash/',
  initial: INITIAL_BUDGET,
  total: TOTAL_BUDGET,
  forbidden: { fw: 'firmware images come from the deploy, not from the build.' },
});
