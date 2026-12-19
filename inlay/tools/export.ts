// Writes the STEP and STL file of a design given as the page's hash text,
// for the checks that read the files with another program:
//
//   node tools/export.ts "box=300,200,60&floor=3&wall=3&e=bench,100,70,0,,,," out-dir

import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { faces, layoutIssues, stepFile, stlFile, volume } from '../src/design.ts';
import { decode, fileStem } from '../src/state.ts';

const [text, dir = '.'] = process.argv.slice(2);
const s = decode(text ?? '');
if (s === null) {
  console.error('usage: node tools/export.ts "<hash text>" [out-dir]');
  process.exit(2);
}
const issues = layoutIssues(s);
if (issues.length > 0) {
  console.error(`the layout has ${issues.length} issue(s): ${JSON.stringify(issues)}`);
  process.exit(1);
}
mkdirSync(dir, { recursive: true });
const stem = fileStem(s);
writeFileSync(join(dir, `${stem}.step`), stepFile(s, `${stem}.step`));
writeFileSync(join(dir, `${stem}.stl`), stlFile(s));
console.log(JSON.stringify({ stem, volume: volume(s), faces: faces(s).length }));
