// Size check of the built page. Run after `npm run build`.
//
// Initial: index.html, every file it references and their static imports,
// the load of the page. Total: every file of dist/. Exit code 1 when a
// budget is exceeded or the build is missing. The check itself is in
// web/shared/size.ts.

import { fileURLToPath } from 'node:url';
import { run } from '../../web/shared/size.ts';

// 90kB: the phone layout (sheet, strip, zoom, steppers, hit test) added 19kB and the
// finger holes (polygon union, pane, hash) 7kB to the 56kB of the desktop page.
/** The budget of the first load of the page, in bytes: 90,000. */
export const INITIAL_BUDGET = 90_000;
/**
 * The budget of the whole build, in bytes: 90,000, as the build is one script and one style sheet.
 */
export const TOTAL_BUDGET = 90_000;

run({
  dist: fileURLToPath(new URL('../dist/', import.meta.url)),
  base: '/rcbench/inlay/',
  initial: INITIAL_BUDGET,
  total: TOTAL_BUDGET,
});
