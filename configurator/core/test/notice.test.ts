// The makers of the parts list stand in NOTICE and README.md of the
// repository.  A test of its own: ci.yml runs this file on every pull request,
// because a change of the two files alone starts no run of the web tests.

import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

import { CATALOGUE } from '../catalogue.ts';

test('every maker of the list is named in the trademark notice', () => {
  const notice = readFileSync(new URL('../../../NOTICE', import.meta.url), 'utf8');
  const readme = readFileSync(new URL('../../../README.md', import.meta.url), 'utf8');
  const makers = new Set(CATALOGUE.parts.flatMap((p) => p.buy).map((r) => r.maker).filter((m): m is string => m !== null));
  assert.ok(makers.size >= 5);
  for (const maker of makers) {
    // The notice lists a maker by its first word: "WeAct" for WeAct Studio.
    const name = maker.split(' ')[0] as string;
    assert.match(notice, new RegExp(`\\b${name}\\b`), `NOTICE lacks ${name}`);
    assert.match(readme, new RegExp(`\\b${name}\\b`), `README.md lacks ${name}`);
  }
});
