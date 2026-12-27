// Size check of the built page. Run after `npm run build`.
//
// Initial: index.html, every file it references and their static imports,
// the load before a file is opened. Total: every file of dist/. Exit code 1
// when a budget is exceeded or the build is missing. The check itself is in
// web/shared/size.ts.

import { fileURLToPath } from 'node:url';
import { run } from '../../web/shared/size.ts';

/** The budget of the first load of the page, in bytes: 84,000. */
export const INITIAL_BUDGET = 84_000;
/** The budget of the whole build, in bytes: 158,000. */
export const TOTAL_BUDGET = 158_000;

run({
  dist: fileURLToPath(new URL('../dist/', import.meta.url)),
  base: '/rcbench/logs/',
  initial: INITIAL_BUDGET,
  total: TOTAL_BUDGET,
});
