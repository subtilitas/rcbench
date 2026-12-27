// The language of the web apps: the two languages, the one stored choice that
// every app reads, the start language, the language switch of the header and
// the text of a string pair. The configurator, the web flasher, the log viewer
// and the inlay creator share the origin, so they share the stored choice.

/** A language of the pages: English or German. */
export type Lang = 'en' | 'de';

/** The key under which the browser keeps the chosen language: the text `en` or `de`. */
export const LANG_KEY = 'rcbench.lang';

/** The part of `Storage` the apps use. */
export type Store = Pick<Storage, 'getItem' | 'setItem'>;

/** A stored text is read up to this many characters. */
const MAX_STORED = 4096;

/**
 * Where an app kept the language before the apps shared it: a key and the
 * way to read the language from its text. The old keys are read, never
 * written again.
 */
const OLD_KEYS = {
  configurator: { key: 'rcbench.configurator', read: (raw: string) => fromJson(raw, 1) },
  flasher: { key: 'rcbench.flasher', read: (raw: string) => fromJson(raw) },
  inlay: { key: 'rcbench-inlay-lang', read: fromText },
} as const;

/** The apps that kept a language before the shared key: the names of OLD_KEYS. */
export type OldApp = keyof typeof OLD_KEYS;

/** The language of a text that is `en` or `de`, else null. */
function fromText(raw: string): Lang | null {
  return raw === 'en' || raw === 'de' ? raw : null;
}

/** The `lang` member of a JSON object, if it is `en` or `de`, else null. With `version`, the member `v` must equal it. */
function fromJson(raw: string, version?: number): Lang | null {
  const data: unknown = JSON.parse(raw);
  if (typeof data !== 'object' || data === null || Array.isArray(data)) return null;
  const { v, lang } = data as Record<string, unknown>;
  if (version !== undefined && v !== version) return null;
  return lang === 'en' || lang === 'de' ? lang : null;
}

/** The text under `key`, or null when it is missing, too long or the store refuses. */
function item(store: Store | null, key: string): string | null {
  try {
    const raw = store ? store.getItem(key) : null;
    return typeof raw === 'string' && raw.length <= MAX_STORED ? raw : null;
  } catch {
    return null;
  }
}

/** The localStorage of the browser, or null where the browser has none or blocks it. */
export function browserStore(): Store | null {
  try {
    return typeof localStorage === 'object' && localStorage !== null ? localStorage : null;
  } catch {
    return null;
  }
}

/** The start language: German for a browser that prefers German, else English. */
export function browserLang(languages: readonly string[]): Lang {
  return languages[0]?.toLowerCase().startsWith('de') ? 'de' : 'en';
}

/**
 * Stores the language of the visitor. Returns false when the browser does not
 * take it; the language then holds until the page closes.
 */
export function writeLang(store: Store | null, lang: Lang): boolean {
  if (!store) return false;
  try {
    store.setItem(LANG_KEY, lang);
    return true;
  } catch {
    return false;
  }
}

/**
 * The language the visitor chose, or null when none is stored. When the
 * shared key holds none, the old key of `own` is read first, then the others;
 * the language found there is stored under the shared key. Reading never
 * throws.
 */
export function readLang(store: Store | null, own?: OldApp): Lang | null {
  const shared = fromText(item(store, LANG_KEY) ?? '');
  if (shared) return shared;
  const order = Object.keys(OLD_KEYS) as OldApp[];
  if (own) order.sort((a, b) => Number(b === own) - Number(a === own));
  for (const app of order) {
    const raw = item(store, OLD_KEYS[app].key);
    let lang: Lang | null = null;
    try {
      lang = raw === null ? null : OLD_KEYS[app].read(raw);
    } catch { /* damaged text: the next key */ }
    if (lang) {
      writeLang(store, lang);
      return lang;
    }
  }
  return null;
}

/** The language of the page at its start: the stored choice, else the browser's. */
export function startLang(store: Store | null, languages: readonly string[] = navigator.languages ?? [navigator.language], own?: OldApp): Lang {
  return readLang(store, own) ?? browserLang(languages);
}

/** The language a button of the header's switch names, or null for another element. */
export function langOf(el: Element | null): Lang | null {
  const lang = (el as HTMLElement | null)?.dataset?.lang;
  return lang === 'en' || lang === 'de' ? lang : null;
}

/** Marks `lang` in the document: the `lang` attribute and the pressed button of the switch. */
export function showLang(lang: Lang, doc: Document = document): void {
  doc.documentElement.lang = lang;
  for (const b of doc.querySelectorAll<HTMLElement>('.lang button')) {
    b.setAttribute('aria-pressed', String(b.dataset.lang === lang));
  }
}

/** Calls `onPick` with the language of each button of the header's switch that is clicked. */
export function bindLang(onPick: (lang: Lang) => void, doc: Document = document): void {
  for (const b of doc.querySelectorAll<HTMLElement>('.lang button')) {
    b.addEventListener('click', () => {
      const lang = langOf(b);
      if (lang) onPick(lang);
    });
  }
}

/** The string of a pair `[English, German]` in `lang`. */
export function pick<T>(pair: readonly [T, T], lang: Lang): T {
  return pair[lang === 'de' ? 1 : 0];
}

/** `template` with each `{name}` replaced by `vars[name]`; a name without a value stays as it is. */
export function fill(template: string, vars: Record<string, string | number> = {}): string {
  return template.replace(/\{(\w+)\}/g, (m, name: string) => String(vars[name] ?? m));
}
