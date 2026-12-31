// Size check of the built page. Run after build.sh.
//
// Initial: index.html, which brings sim.js and sim.wasm in by its script.
// Total: every file of out/. Exit code 1 when a budget is exceeded or the
// build is missing. The check itself is in web/shared/size.ts.

import { fileURLToPath } from 'node:url';
import { run } from '../../shared/size.ts';

/** The budget of index.html, in bytes: 30,000. */
export const INITIAL_BUDGET = 30_000;
/** The budget of the whole build, in bytes: 3,600,000. */
export const TOTAL_BUDGET = 3_600_000;

run({
  dist: fileURLToPath(new URL('../out/', import.meta.url)),
  base: '/rcbench/panel-sim/',
  initial: INITIAL_BUDGET,
  total: TOTAL_BUDGET,
});
