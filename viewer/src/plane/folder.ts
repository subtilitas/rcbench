// The files a person picked, as the panel's card has them: planes under
// Planes/<plane>/, a servo's runs under Servos/<id>/, runs without a servo
// in USER/LOGS.  Only names are looked at here.

import type { Picked } from './picked.ts';

/** The two folders of the card that hold runs (card_tree.h). */
const SERVOS = 'servos';
const USER_LOGS = 'user/logs';

const lower = (s: string): string => s.toLowerCase();
/** The part of a path after its last `/`. */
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

/** plane.ren of a folder: the old name and the new one, a line each (shared/plane/plane_store.h); null for a piece of one. */
const noteOf = (text: string): { from: string; to: string } | null => {
  const m = /^([^\n]+)\n([^\n]+)\n/.exec(text);
  return m === null ? null : { from: m[1] as string, to: m[2] as string };
};

/**
 * The files without the folders the panel does not list as planes either.  A folder with plane.del and neither plane.csv nor plane.new
 * is what is left of a deleted plane.  Folders side by side with one plane.ren are one folder under two names, which a rename cut short
 * leaves: the one under the new name stays.
 */
export async function standing(files: readonly Picked[]): Promise<Picked[]> {
  const has = (dir: string, name: string): boolean => files.some((f) => dirOf(f.path) === dir && lower(baseName(f.path)) === name);
  const out = new Set(files.filter((f) => lower(baseName(f.path)) === 'plane.del').map((f) => dirOf(f.path))
    .filter((dir) => !has(dir, 'plane.csv') && !has(dir, 'plane.new')));
  const noted: { dir: string; key: string; stays: boolean }[] = [];
  for (const f of files) {
    if (lower(baseName(f.path)) !== 'plane.ren') continue;
    const note = noteOf(await (await f.get()).slice(0, 512).text());
    const dir = dirOf(f.path);
    if (note === null) continue;
    const same = lower(note.from) === lower(note.to) ? (s: string): string => s : lower;
    noted.push({ dir, key: `${dirOf(dir)}/\n${note.from}\n${note.to}`, stays: same(baseName(dir)) === same(note.to) });
  }
  for (const n of noted) if (!n.stays && noted.some((o) => o.stays && o.key === n.key)) out.add(n.dir);
  return files.filter((f) => !out.has(dirOf(f.path)));
}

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
