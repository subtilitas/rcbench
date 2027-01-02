// The technical data of the functions, loaded after the first paint.
//
// Every bubble and every row of the base setup holds a line for it from the
// start. The line is empty and takes no room until the data is there; then its
// text is written into the page without drawing the chooser again, so the focus,
// an open bubble and the scroll position stay. The purpose and the line "You
// need" do not wait for it. A load that fails says so in the same line, and the
// page tries again when the browser comes back online.

import type { FunctionId, Lang, Text } from '../../contract.ts';
import { importFunctionHelp } from '../core.ts';
import { t, tx } from '../i18n.ts';

type Table = Readonly<Partial<Record<FunctionId, Text>>>;

let table: Table | 'waiting' | 'failed' = 'waiting';

/** The line of technical data of function `id`. Empty while the data loads and for a function without any. */
export function dataLine(lang: Lang, id: FunctionId): string {
  if (table === 'waiting') return '';
  if (table === 'failed') return t(lang, 'hData') + t(lang, 'hDataFail');
  const text = table[id];
  return text ? t(lang, 'hData') + tx(lang, text) : '';
}

/** Loads the data. True when it is there, false when the load failed. `load` stands in for the import in a test. */
export async function loadData(load: () => Promise<Table> = importFunctionHelp): Promise<boolean> {
  try {
    table = await load();
    return true;
  } catch (error) {
    console.warn('technical data:', error);
    if (table === 'waiting') table = 'failed';
    return false;
  }
}

/** Writes the line of each function into the markup under `root`. */
export function fillData(root: ParentNode, lang: Lang): void {
  for (const line of root.querySelectorAll<HTMLElement>('[data-d]')) line.textContent = dataLine(lang, line.dataset.d as string);
}
