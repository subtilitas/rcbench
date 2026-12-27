// The build step that puts the panel's words into the texts: each language, an unknown ID and the node step.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import { DE, EN } from '../core/panel_words.ts';
import { CATALOGUE } from '../core/index.ts';
import { inlineWords } from '../tools/panel-words.ts';

test('the build puts the words into the texts, in each language', () => {
  assert.equal(inlineWords('t(`a ${EN.WLS_BIND}`, `b ${DE.WLS_BIND} ${FRESH.WLS_BIND}`)'),
    `t(\`a ${EN.WLS_BIND}\`, \`b ${DE.WLS_BIND} ${EN.WLS_BIND}\`)`);
  assert.equal(inlineWords("`${DE['watch[13]']}`"), `\`${DE['watch[13]']}\``);
});

test('another field and an unknown ID stay', () => {
  for (const code of ['`${VERSION}`', '`${EN.NO_SUCH_ID}`', '`${lang.EN}`', 'EN.WLS_BIND']) assert.equal(inlineWords(code), code);
});

test('the step that binds a node names the controls the German panel shows', () => {
  const text = CATALOGUE.checks.find((c) => c.id === 'node-bind')!.text;
  for (const word of [DE.PNODE_ENTRY, DE.SET_I228_SRC, DE.PNODE_ROW_SCAN, DE.WLS_BIND]) assert.ok(text.de.includes(word), word);
  assert.doesNotMatch(text.de, /POWER NODE|SCAN FOR NODE|\bBIND\b|\$\{/);
});
