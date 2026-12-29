// Size check of the built page. Run after `npm run build`.
//
// Initial: index.html, every file it references and their static imports. It
// holds no picture. Total: every file of dist/ outside the picture folder.
// The picture folder is reported and has no budget; its figure is in
// README.md. Exit code 1 when a budget is exceeded or the build is missing.
// The check itself is in web/shared/size.ts.

import { fileURLToPath } from 'node:url';
import { run } from '../../web/shared/size.ts';

const INITIAL_BUDGET = 330_000;
const TOTAL_BUDGET = 1_000_000;

run({
  dist: fileURLToPath(new URL('../dist/', import.meta.url)),
  base: '/rcbench/',
  initial: INITIAL_BUDGET,
  total: TOTAL_BUDGET,
  unbudgeted: ['pictures'],
});
