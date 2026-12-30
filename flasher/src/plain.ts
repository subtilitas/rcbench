// The short path of simple mode for the two boards of a bench, the panel
// and the IOmcu: what to plug in, what to press, how long it takes, in
// everyday words. The technical text of the same step stands folded in
// "Technical details". Every other board and Advanced mode show the
// technical text itself (views.ts). The gate of WRITE is the same for both.

import type { Board } from './boards.ts';
import type { PlanVerdict } from './partitions.ts';
import { StepError } from './rp2350.ts';
import { board, esc, st } from './state.ts';
import type { Img, Note } from './state.ts';
import { isPlainKey, tPlain } from './i18n_plain.ts';
import type { PlainKey } from './i18n_plain.ts';

const WIKI = 'https://github.com/subtilitas/rcbench/wiki/';
/** Where Done leads after the IOmcu: a page and its section, per language. */
export const NEXT_URL: Readonly<Record<string, { en: string; de: string }>> = {
  iomcu: { en: '../', de: '../' },
  'iomcu-rbmod': { en: `${WIKI}BuildCarrier#first-power`, de: `${WIKI}BuildCarrier-de#erstes-einschalten` },
};

/** The boards of the short path: the panel, and the IOmcu on the carrier or wired by hand. */
export const PLAIN_BOARDS: readonly string[] = ['panel', 'iomcu-rbmod', 'iomcu'];

/** True when the page shows the short path for the board in hand. */
export const isPlain = (b: Board | null = board()): boolean => !st.wiz.advanced && !!b && PLAIN_BOARDS.includes(b.id);

/** A string of the short path in the language of the page. */
export const tp = (key: PlainKey, vars?: Record<string, string | number>): string => tPlain(st.lang, key, vars);

/** The key of a text that differs between the panel and the IOmcu. */
const per = (key: string, b: Board | null): PlainKey => `${key}_${b?.id === 'panel' ? 'panel' : 'iomcu'}` as PlainKey;

/** The title of Board and of Connect on the short path; null where the wizard's own title stands. */
export function plainTitle(): string | null {
  const w = st.wiz;
  if (w.step === 'board' && w.task === 'iomcu' && !w.advanced) return tp('qSits');
  return w.step === 'connect' && isPlain() ? tp(per('tConnect', board())) : null;
}

/** The fold "Technical details" with the element id `id` around the markup `html`. */
export const fold = (id: string, html: string): string =>
  `<details class="tech" id="${id}"><summary>${esc(tp('tech'))}</summary>${html}</details>`;

/**
 * A note of the short path: the sentence of `key` in front, the note's own
 * text and hint folded below it. Off the short path the note stays as it is.
 */
export function plainNote(n: Note, key: PlainKey): Note {
  if (!isPlain()) return n;
  return { kind: n.kind, text: tp(key), tech: [n.text, n.hint].filter(Boolean).join(' '), ...(n.retry ? { retry: true } : {}) };
}

/** The sentence for a write or a connect that failed, by the step that failed. */
export function failKey(e: unknown): PlainKey {
  const step = e instanceof StepError ? e.step : 'connect';
  if (step === 'connect') return per('badConnect', board());
  if (step === 'verify') return 'badVerify';
  if (step === 'flash') return 'badBoard';
  return step === 'exclusive' || step === 'partition' ? 'badRom' : 'badTransfer';
}

/** The three lines above the tasks. */
export const renderIntro = (): string =>
  `<div id="intro">${(['intro1', 'intro2', 'intro3'] as const).map((k) => `<p>${esc(tp(k))}</p>`).join('')}</div>`;

/** The notice for a browser without Web Serial and WebUSB, its reason folded. */
export const renderNotice = (reason: string): string => `<p>${esc(tp('noBrowser'))}</p>${fold('notice-tech', `<p>${esc(reason)}</p>`)}`;

/** The line under a board of the IOmcu task, the carrier's marked as recommended; empty for any other board. */
export function boardSub(b: Board): { badge: string; sub: string } {
  const key = `bsub_${b.id}`;
  if (st.wiz.task !== 'iomcu' || st.wiz.advanced || !isPlainKey(key)) return { badge: '', sub: '' };
  return { badge: b.id === 'iomcu-rbmod' ? `<em class="badge">${esc(tp('recommended'))}</em>` : '', sub: tp(key) };
}

/**
 * Connect before a connection: the steps, the picture of the BOOT button for
 * the IOmcu, the button `connect`, what to do when the browser lists nothing,
 * and the fold with the technical text `tech`.
 */
export function renderConnectPlain(b: Board, connect: string, note: string, tech: string): string {
  const panel = b.id === 'panel';
  const keys: PlainKey[] = panel ? ['panel1', 'panel2', 'panel3'] : [`power_${b.id}` as PlainKey, 'iomcu1', 'iomcu2', 'iomcu3'];
  const steps = `<ol class="prep" id="conn-lines">${keys.map((k) => `<li>${esc(tp(k))}</li>`).join('')}</ol>`;
  const img = panel ? '' : `<img class="bootpic" id="boot-pic" src="${import.meta.env.BASE_URL}boot-${st.lang}.webp" width="760" height="600" alt="${esc(tp('bootAlt'))}">`;
  const wait = st.busy ? `<p id="connecting" role="status">${esc(tp('connecting'))}</p>` : '';
  return `${steps}${img}${connect}${wait}${note}<p class="muted" id="conn-empty">${esc(tp(panel ? 'panelEmpty' : 'iomcuEmpty'))} ${esc(tp('linux'))}</p>`
    + fold('conn-tech', tech + (panel ? `<p>${esc(tp('techLinuxSerial'))}</p>` : ''));
}

/** The signature of a release image that is not signed: the plain sentence, the technical one folded. */
export const renderSigPlain = (state: Img['sig']['state'], text: string): string =>
  `<div class="note ${state === 'mismatch' ? 'bad' : 'info'}" id="sig-state" data-state="${state}" role="${state === 'mismatch' ? 'alert' : 'status'}">`
  + `<p>${esc(tp(state === 'mismatch' ? 'badSig' : 'noSig'))}</p>${fold('sig-tech', `<p>${esc(text)}</p>`)}</div>`;

/** "Keep settings" on Check when it refuses the image or keeps nothing; empty when the settings stay. */
export function renderKeepPlain(v: PlanVerdict, tech: string): string {
  if (v.ok && v.plan.kept.length) return '';
  return `<div class="note ${v.ok ? 'warn' : 'bad'}" id="keep-note" role="${v.ok ? 'status' : 'alert'}"><p>${esc(tp(v.ok ? 'notKept' : 'badKeep'))}</p>`
    + `${fold('keep-tech', tech)}</div>`;
}

/** What the page has checked, once WRITE is enabled, and what to do now. */
export function renderReady(b: Board, img: Img, plan: PlanVerdict | null): string {
  const lines = [tp(per('ready', b)), tp('readyImage', { tag: img.tag ?? '' })];
  if (img.sig.state === 'signed') lines.push(tp('readySigned'));
  if (plan?.ok && plan.plan.kept.length) lines.push(tp('readyKept'));
  return `<ul class="ready" id="ready">${lines.map((s) => `<li>${esc(s)}</li>`).join('')}</ul><p id="go">${esc(tp(per('go', b)))}</p>`;
}

/** The result of a write that ended well, with the technical text folded. */
export const doneNote = (n: Note, resetMissing: boolean): Note => plainNote(n, resetMissing ? 'doneReset' : per('done', board()));

/** The next step on Done: after the panel the IOmcu's task, after the IOmcu the page that goes on. */
export function renderNextPlain(b: Board, tech: string): string {
  const url = NEXT_URL[b.id];
  return `<p>${esc(tp(`next_${b.id}` as PlainKey))}${url ? ` <a id="next-link" href="${url[st.lang]}">${esc(tp(`link_${b.id}` as PlainKey))}</a>` : ''}</p>`
    + fold('next-tech', `<p>${esc(tech)}</p>`);
}
