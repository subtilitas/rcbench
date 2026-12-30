// The page's state, its types, and the helpers every part of the page uses:
// strings, escaping, the log, the facts the wizard's guards read.

import { boardById } from './boards.ts';
import type { Board } from './boards.ts';
import type { EspSession } from './esp.ts';
import { t } from './i18n.ts';
import type { Key, Lang } from './i18n.ts';
import type { AdvKey } from './i18n_adv.ts';
import type { ImageEntry, Manifest, ReleaseEntry } from './manifest.ts';
import type { Verdict } from './installed.ts';
import type { Picoboot } from './picoboot.ts';
import type { EraseRange } from './rp2350.ts';
import type { SigShown } from './signature.ts';
import type { Source } from './tasks.ts';
import { start } from './wizard.ts';
import type { Facts, Wiz } from './wizard.ts';

/**
 * The image in hand: its bytes, name, release tag, SHA-256, format, manifest entry, the slots a
 * write erases and its signature state.
 */
export interface Img {
  bytes: Uint8Array;
  name: string;
  /** The release of a release image; null for a local file. */
  tag: string | null;
  sha256: string;
  format: 'bin' | 'uf2';
  /** The manifest entry of a release image; null for a local file. */
  entry: ImageEntry | null;
  /**
   * The image slots a write erases: the manifest's for a release image; for
   * a local install UF2 (absolute addresses) on an RP2350 board, the IOmcu
   * slots it leaves as they are (`otherSlots`).
   */
  erase: readonly EraseRange[];
  /**
   * The signature: its shown state and the .sig file it comes from. A local
   * file without a picked .sig file is `unchecked`; `pending` while the
   * check against a newly picked .sig file runs (WRITE disabled).
   */
  sig: { state: SigShown | 'unchecked' | 'pending'; file: string };
}

/** The Advanced code, loaded on the first switch to Advanced (advanced.ts). */
export interface AdvApi {
  /** A string of Advanced mode in the language of the page. */
  ta: (key: AdvKey, vars?: Record<string, string | number>) => string;
  /** Release select, local file and its .sig file: the source part of Check. */
  renderSource: (board: Board) => string;
  /** The "Keep settings" checkbox. */
  keepBox: () => string;
  /** A change of an input of the source part or of the checkbox. */
  onChange: (el: HTMLInputElement) => void;
}

/** The board check's code (installed_read.ts), loaded on the first connect. */
export interface InstApi {
  /** Reads the installed firmware of a connection and holds it to the board; nothing once the connection is gone. */
  run: (conn: Conn, b: Board) => Promise<void>;
  /** The row of Check, inside its list. */
  row: () => string;
  /** The warning under the rows for another device's firmware. */
  note: (b: Board) => string;
}

/** The board check of the connection in hand. */
export type Installed = { state: 'reading' } | { state: 'done'; verdict: Verdict };

/** The connection in hand: an ESP session over Web Serial or a PICOBOOT connection to an RP2350. */
export type Conn = { kind: 'esp'; session: EspSession } | { kind: 'pico'; pb: Picoboot };

/**
 * A note on a screen; `retry` adds RETRY for a download that failed or did not match, `tech` is the
 * technical text that the short path folds below the note.
 */
export interface Note { kind: 'ok' | 'bad' | 'info'; text: string; hint?: string; retry?: boolean; tech?: string }

/** True when the browser has Web Serial. */
export const hasSerial = 'serial' in navigator;
/** True when the browser has WebUSB. */
export const hasUsb = 'usb' in navigator;

/**
 * The state of the page: the language, the wizard, the releases and manifests, the image, the
 * connection, the progress, the notes and the flags that gate the buttons.
 */
export const st = {
  lang: 'en' as Lang,
  wiz: start() as Wiz,
  releases: null as ReleaseEntry[] | null,
  releasesError: null as string | null,
  /** The release of the visit (release.ts `visitRelease`): set once the list is in. */
  visit: null as string | null,
  manifests: new Map<string, Manifest>(),
  /** The release the page writes to the board in hand; null while the list loads or when no release carries the board. */
  tag: null as string | null,
  image: null as Img | null,
  /** A download or a check of the release image runs. */
  loading: false,
  imageNote: null as Note | null,
  conn: null as Conn | null,
  connLabel: '',
  connNote: null as Note | null,
  /** True when the last connect found a chip other than the board's. */
  chipRefused: false,
  bootselNote: null as Note | null,
  /** A connect, the BOOTSEL request or a write runs. */
  busy: false,
  /** A write runs: BACK, CANCEL, the language and the browser's back are inert. */
  writing: false,
  /** "Keep settings": always on in simple mode, the checkbox in Advanced. */
  keep: true,
  /** The image source: the release, or a local file (Advanced only). */
  source: 'release' as Source,
  /** The release picked in Advanced: it wins on every board it carries. */
  chosen: null as string | null,
  /** The .sig file picked beside a local file, checked against each local image. */
  localSig: null as { name: string; bytes: Uint8Array } | null,
  /** The Advanced code once loaded; set before the wizard turns Advanced on. */
  adv: null as AdvApi | null,
  /** The board check's code once loaded. */
  inst: null as InstApi | null,
  /** The board check of the connection in hand; null without one. */
  installed: null as Installed | null,
  /** The running board check: WRITE waits for it, so that its reads never meet the write. */
  installedRun: null as Promise<void> | null,
  /** The end of the last write: ok, failed, or null before one. */
  outcome: null as 'ok' | 'failed' | null,
  result: null as Note | null,
  /** The last write left an nvs partition on the board unwritten; the Dial keeps its bound panel there. */
  keptNvs: false,
  /** The phase that failed, for the phase list on Write. */
  failedStep: null as string | null,
  log: [] as string[],
  /** The last progress of the write in hand: rendered again after a re-render, a language switch for one. */
  progress: null as { step: string; done: number; total: number; t0: number } | null,
};

/** The board of the wizard state; null before a board is chosen. */
export const board = (): Board | null => (st.wiz.board ? boardById(st.wiz.board) ?? null : null);

/** What the wizard's guards read from the page. */
export function facts(): Facts {
  return { links: { serial: hasSerial, usb: hasUsb }, conn: !!st.conn, busy: st.writing, result: st.outcome };
}

/** Hooks main.ts sets: a render of the current step, and the moves an action ends with. */
export const ui = {
  render: (): void => undefined,
  /** A connection whose chip matches the board: on to Check. */
  connected: (): void => undefined,
  /** The end of a write: Done on success, the error on Write otherwise. */
  written: (): void => undefined,
};

export const $ = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
/** Escapes a text for HTML: `&`, `<`, `>`, `"` and `'` as character references. */
export const esc = (s: string): string => s.replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
/** A string of the page in the language of the state, with `{name}` filled from `vars`. */
export const tr = (key: Key, vars?: Record<string, string | number>): string => t(st.lang, key, vars);
/** A number of bytes with the digit grouping of the page's language. */
export const fmtBytes = (n: number): string => n.toLocaleString(st.lang === 'de' ? 'de-DE' : 'en-GB');
/** The message of an error, or the text of any other thrown value. */
export const errText = (e: unknown): string => (e instanceof Error ? e.message : String(e));

/** Adds a line to the log of the page; empty lines are dropped and the log keeps 400 lines. */
export function log(line: string): void {
  const s = line.replace(/\s+$/, '');
  if (!s) return;
  st.log.push(s);
  if (st.log.length > 400) st.log.shift();
  const pre = document.getElementById('log');
  if (pre) pre.textContent = st.log.join('\n');
}
