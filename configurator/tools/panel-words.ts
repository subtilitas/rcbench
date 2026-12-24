// Build step: puts the panel's words into the texts that quote them, so the
// built page carries the finished sentences and no table of words by ID.
// Without it the page shows the same texts and is 3 kB larger.

import { DE, EN, FRESH } from '../core/panel_words.ts';

const TABLES: Readonly<Record<string, Readonly<Record<string, string>>>> = { EN, DE, FRESH };
const QUOTE = /\$\{(EN|DE|FRESH)(?:\.(\w+)|\['(\w+\[\d+\])'\])\}/g;

/** The source with `${EN.ID}`, `${DE.ID}` and `${FRESH.ID}` replaced by their words. An ID without a word stays. */
export function inlineWords(code: string): string {
  return code.replace(QUOTE, (quote, table: string, name?: string, option?: string) => {
    const word = TABLES[table]?.[name ?? option ?? ''];
    return word === undefined ? quote : word.replace(/[\\`$]/g, '\\$&');
  });
}

/** The Vite plugin: inlineWords() on every TypeScript source of the page. */
export const panelWords = {
  name: 'panel-words',
  enforce: 'pre' as const,
  transform: (code: string, id: string): { code: string; map: null } | null =>
    (/\.ts$/.test(id) && !id.includes('node_modules') ? { code: inlineWords(code), map: null } : null),
};
