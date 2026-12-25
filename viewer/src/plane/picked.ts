// What a person picked or dropped, files or a folder.  A whole card can hold
// thousands of files: their names are taken, and a file is read when it is
// shown.

/** A file picked or dropped: its path in the folder, the bare name without one, and how to get at it. */
export interface Picked { path: string; get: () => Promise<File> }

/** The files of a drop, and whether a folder is among it; folders are gone through by name. */
export async function dropped(data: DataTransfer | null): Promise<{ files: Picked[]; folder: boolean }> {
  if (data === null) return { files: [], folder: false };
  // The entries have to be taken before the first wait: the browser empties the list after it.
  const entries = [...data.items].map((i) => i.webkitGetAsEntry?.() ?? null);
  const plain = pickedOf([...data.files]);
  if (!entries.some((e) => e?.isDirectory)) return { files: plain, folder: false };
  const { walk } = await import('./walk.ts');
  return { files: await walk(entries.filter((e) => e !== null), []), folder: true };
}

/** The files of a folder picked with OPEN FOLDER, or of single files. */
export const pickedOf = (list: readonly File[]): Picked[] => list.map((file) => ({
  path: file.webkitRelativePath || file.name, get: () => Promise.resolve(file),
}));

/** Whether the browser takes a folder.  A phone's can have the property and give single files all the same: `touch` tells one. */
export const takesFolder = (input: HTMLInputElement, touch: boolean): boolean => 'webkitdirectory' in input && !touch;
