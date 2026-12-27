// The `info` cell a run file carries on its first data row
// (shared/logfile/log_info.c): dut=MG90S&note=greased&date=...&fw=...
// Each value is cut at its field's size on the panel.

/** log_info_t: each key and the most bytes its value keeps. */
export const INFO_KEYS = { dut: 23, note: 23, date: 16, fw: 15, servo: 19, meter: 19, angle: 11, id: 23 } as const;
/** A key of the `info` cell. */
export type InfoKey = keyof typeof INFO_KEYS;
/** The `info` cell of a run: the text of each key. */
export type Info = Record<InfoKey, string>;

/** The column the cell stands in. */
export const INFO_HEAD = 'info';

/** An `info` with every key empty. */
export const emptyInfo = (): Info => ({ dut: '', note: '', date: '', fw: '', servo: '', meter: '', angle: '', id: '' });

/** escaped(): a byte the writer writes as `_`. */
const escaped = (c: number): boolean => c < 0x20 || c === 0x7f || c === 0x26 || c === 0x3d || c === 0x3b || c === 0x22;

/** log_info_clean(): s with each escaped byte as `_`, cut to max bytes. */
export function infoClean(s: string, max: number): string {
  let out = '';
  for (let i = 0; i < s.length && i < max; i++) out += escaped(s.charCodeAt(i)) ? '_' : s[i];
  return out;
}

/** log_info_parse(): the cell's known keys; ok when one key was known. */
export function infoParse(cell: string): { ok: boolean; info: Info } {
  const info = emptyInfo();
  let ok = false;
  for (const part of cell.split('&')) {
    const eq = part.indexOf('=');
    if (eq < 0) continue;
    const key = part.slice(0, eq);
    if (!Object.hasOwn(INFO_KEYS, key)) continue;
    info[key as InfoKey] = part.slice(eq + 1, eq + 1 + INFO_KEYS[key as InfoKey]);
    ok = true;
  }
  return { ok, info };
}
