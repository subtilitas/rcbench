// The selection the browser keeps between visits, in localStorage under one key.
// Format: {"v":1,"setup":"v=1&f=<ids>&p=<ids>&o=<ids>"}
//
// `setup` is a selection in the format of the URL hash without the language
// key, so it holds ids alone and the limits of a link apply to it. It is null
// when it was never stored or does not pass the check. The language the
// visitor chose is not kept here: all web apps keep it under one key
// (web/shared/lang.ts), and that module reads this key's `lang` member of an
// earlier version.
//
// Reading and writing never throw. A browser that blocks storage, a full
// store, a value of another shape or of another version reads as the empty
// state.

import type { Options } from '../contract.ts';
import type { Store } from '../../web/shared/lang.ts';
import { MAX_HASH, parseHash } from './hash.ts';

/** The key the selection is stored under. */
export const STORE_KEY = 'rcbench.configurator';
/** The version of the stored value; another version is not read. */
export const STORE_VERSION = 1;
/** A longer stored value is not parsed. */
export const MAX_STORED = 4096;

/** What is stored: the selection as a hash text, or null. */
export type Stored = {
  /** The selection the visitor made, as a hash without '#' and without the language key, or null. */
  setup: string | null;
};

export type { Store } from '../../web/shared/lang.ts';
export { browserStore } from '../../web/shared/lang.ts';

const empty = (): Stored => ({ setup: null });

/** The stored state. The fields that do not pass the check are null. */
export function readStore(store: Store | null, defaults: Options): Stored {
  const out = empty();
  let data: unknown;
  try {
    const raw = store ? store.getItem(STORE_KEY) : null;
    if (typeof raw !== 'string' || raw.length > MAX_STORED) return out;
    data = JSON.parse(raw);
  } catch {
    return out;
  }
  if (typeof data !== 'object' || data === null || Array.isArray(data)) return out;
  const { v, setup } = data as Record<string, unknown>;
  if (v !== STORE_VERSION) return out;
  if (typeof setup === 'string' && setup !== '' && setup.length <= MAX_HASH && !parseHash(setup, defaults).badVersion) out.setup = setup;
  return out;
}

/** Stores the state. Returns false when the browser did not take it. */
export function writeStore(store: Store | null, stored: Stored): boolean {
  if (!store) return false;
  try {
    store.setItem(STORE_KEY, JSON.stringify({ v: STORE_VERSION, setup: stored.setup }));
    return true;
  } catch {
    return false;
  }
}
