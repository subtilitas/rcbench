// The files a person picked, as the panel's card has them: planes under
// Planes/<plane>/, a servo's runs under Servos/<id>/, runs without a servo
// in USER/LOGS.  Only names are looked at here.

import type { Picked } from './picked.ts';

/** The two folders of the card that hold runs (card_tree.h). */
const SERVOS = 'servos';
const USER_LOGS = 'user/logs';

const lower = (s: string): string => s.toLowerCase();
export const baseName = (path: string): string => path.slice(path.lastIndexOf('/') + 1);
const dirOf = (path: string): string => path.slice(0, Math.max(0, path.lastIndexOf('/')));

/**
 * A plane found: its folder and name, its file and its batches, the highest number first.  `twice` names a file that is there two
 * times: of files picked by hand, two planes have the same names.
 */
export interface Found { dir: string; name: string; plane: Picked | null; batches: { number: number; file: Picked }[]; twice: string }

const BATCH_NAME = /^batch_(\d{3})\.csv$/i;

/** Whether a name is one of a plane's files. */
export const isPlaneName = (name: string): boolean => /^plane\.csv$/i.test(name) || BATCH_NAME.test(name);

/** The planes in the files, by their name: a folder with plane.csv or a batch. */
export function planesIn(files: readonly Picked[]): Found[] {
  const by = new Map<string, Found>();
  for (const f of files) {
    const name = baseName(f.path);
    if (!isPlaneName(name)) continue;
    const dir = dirOf(f.path);
    const found = by.get(dir) ?? { dir, name: baseName(dir), plane: null, batches: [], twice: '' };
    by.set(dir, found);
    const m = BATCH_NAME.exec(name);
    if (m === null ? found.plane !== null : found.batches.some((b) => b.number === Number(m[1]))) found.twice ||= name;
    if (m === null) found.plane = f;
    else found.batches.push({ number: Number(m[1]), file: f });
  }
  for (const p of by.values()) p.batches.sort((a, b) => b.number - a.number);
  return [...by.values()].sort((a, b) => a.name.localeCompare(b.name));
}

/** Whether a path ends in another, whole folders only, in any case of the letters. */
const endsIn = (path: string, tail: string): boolean => lower(path) === tail || lower(path).endsWith(`/${tail}`);

/** The files a servo's run can be, best first: in its servo's folder, in USER/LOGS, else picked without a folder. */
export function runFiles(files: readonly Picked[], servo: string, run: string): { file: Picked; sure: boolean }[] {
  if (run === '') return [];
  const of = (tail: string): Picked[] => files.filter((f) => endsIn(f.path, lower(tail)));
  const sure = [...of(`${SERVOS}/${servo}/${run}`), ...of(`${USER_LOGS}/${run}`)];
  // A bare name says nothing of the servo: every servo has a `limit run_007.csv` of its own.
  const bare = files.filter((f) => !f.path.includes('/') && lower(f.path) === lower(run));
  return [...sure.map((file) => ({ file, sure: true })), ...bare.map((file) => ({ file, sure: false }))];
}
