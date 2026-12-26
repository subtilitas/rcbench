// A dropped folder gone through by name; loaded with the first one.

import type { Picked } from './picked.ts';

/** One entry of a dropped folder, as the browser gives it. */
type Entry = FileSystemEntry;

/** The names in a folder; the browser gives them in parts. */
async function children(dir: FileSystemDirectoryEntry): Promise<Entry[]> {
  const reader = dir.createReader();
  const out: Entry[] = [];
  for (;;) {
    const part = await new Promise<Entry[]>((ok, bad) => { reader.readEntries(ok, bad); });
    if (part.length === 0) return out;
    out.push(...part);
  }
}

/** Every file under dropped entries, with its path; no file is read. */
export async function walk(entries: readonly Entry[], out: Picked[]): Promise<Picked[]> {
  for (const e of entries) {
    if (e.isDirectory) await walk(await children(e as FileSystemDirectoryEntry), out);
    else if (/\.csv$|^plane\.(del|ren|new)$/i.test(e.name)) {
      out.push({
        path: e.fullPath.replace(/^\//, ''), get: () => new Promise<File>((ok, bad) => { (e as FileSystemFileEntry).file(ok, bad); }),
      });
    }
  }
  return out;
}
