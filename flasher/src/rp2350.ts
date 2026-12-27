// Writes an image into an RP2350's flash over PICOBOOT: erase, write, read
// back, reboot.

import { FLASH_SECTOR, NO_PARTITION_INDEX, PicobootError } from './picoboot.ts';
import type { Picoboot, TargetPartition } from './picoboot.ts';
import { FAMILY, FLASH_BASE, FLASH_END, familyName, regionBytes } from './uf2.ts';
import type { Region, Uf2Image } from './uf2.ts';

/** Bytes per erase, write and read command: 16 sectors. */
export const CHUNK = 16 * FLASH_SECTOR;

/**
 * A flash range to erase: its offset in bytes from the flash start, 4096-byte aligned, and its
 * size.
 */
export interface EraseRange {
  /** Bytes from the flash start; 4096-byte aligned. */
  offset: number;
  size: number;
}

/**
 * The image slots A and B of the IOmcu's flash table, a copy of the
 * partitions of `firmware/iomcu/partitions.json` that take an image family.
 * The module, the rbmod carrier and the Core2350B share the table; a unit
 * test holds the copy equal to the file.
 */
export const IOMCU_SLOTS: readonly EraseRange[] = [
  { offset: 0x2000, size: 2036 * 1024 },
  { offset: 2044 * 1024, size: 2036 * 1024 },
];

/**
 * The image slots of the rsn9 carrier's 2MB table, a copy of the partitions
 * of `firmware/iomcu/partitions-rsn9.json` that take an image family; a unit
 * test holds the copy equal to the file.
 */
export const RSN9_SLOTS: readonly EraseRange[] = [
  { offset: 0x2000, size: 1012 * 1024 },
  { offset: 1020 * 1024, size: 1012 * 1024 },
];

/** The flash of the RP2350 boards: 4MB on the module, the rbmod carrier and the Core2350B. */
export const FLASH_4MB = 4 * 1024 * 1024;
/** The RP2354B's flash in the package, on the rsn9 carrier: 2MB. */
export const FLASH_2MB = 2 * 1024 * 1024;
/** The most the RP2350's flash window addresses: 16MB. */
export const FLASH_MAX = FLASH_END - FLASH_BASE;

/**
 * Refuses a write or an erase that ends past the board's flash. A QSPI
 * address past the end of a smaller part wraps to its start, so an erase
 * past 2MB on the rsn9 would erase sector 0 and slot A.
 */
function holdToFlash(writes: readonly Region[], erases: readonly EraseRange[], flashBytes: number): void {
  const mb = (n: number): string => `${n / (1024 * 1024)}MB`;
  const pt = tableEnd(writes);
  if (pt !== null && pt > flashBytes) {
    throw new PicobootError('plan', `the image's partition table reaches 0x${pt.toString(16)}, past the board's ${mb(flashBytes)} flash`);
  }
  for (const w of writes) {
    if (w.addr + w.data.length > FLASH_BASE + flashBytes) {
      throw new PicobootError('plan', `the image writes 0x${(w.addr - FLASH_BASE).toString(16)}+0x${w.data.length.toString(16)}, past the board's ${mb(flashBytes)} flash`);
    }
  }
  for (const e of erases) {
    if (e.offset + e.size > flashBytes) {
      throw new PicobootError('plan', `erase range 0x${e.offset.toString(16)}+0x${e.size.toString(16)} ends past the board's ${mb(flashBytes)} flash`);
    }
  }
}

/**
 * The slots an install image leaves as they are, as the release manifest
 * names them (`tools/flash_manifest.py` `erase_ranges`): every slot that
 * holds none of the written sectors. Empty when the image writes into no
 * slot, so a file of another layout erases nothing.
 */
export function otherSlots(writes: readonly Region[], slots: readonly EraseRange[] = IOMCU_SLOTS): EraseRange[] {
  const hit = (s: EraseRange): boolean => writes.some((w) => {
    const start = w.addr - FLASH_BASE;
    return start < s.offset + s.size && start + w.data.length > s.offset;
  });
  if (!slots.some(hit)) return [];
  return slots.filter((s) => !hit(s)).map((s) => ({ ...s }));
}

/**
 * The end of the partition table an image writes, bytes from the flash start:
 * the last sector of its last partition. Reads the PICOBIN block with a
 * PARTITION_TABLE item (type 0x0A) in the image's first 4096 bytes, as
 * picotool's `bintool/metadata.h` lays it out. Null without one.
 */
export function tableEnd(writes: readonly Region[]): number | null {
  const first = writes.find((w) => w.addr <= FLASH_BASE && w.addr + w.data.length > FLASH_BASE);
  if (!first) return null;
  const base = FLASH_BASE - first.addr;
  const len = Math.min(4096, first.data.length - base);
  const v = new DataView(first.data.buffer, first.data.byteOffset + base, len);
  const at = (i: number): number | null => (i * 4 + 4 <= len ? v.getUint32(i * 4, true) : null);
  for (let s = 0; s * 4 + 4 <= len; s++) {
    if (at(s) !== 0xffffded3) continue;
    let i = s + 1;
    for (let guard = 0; guard < 64; guard++) {
      const head = at(i);
      if (head === null) break;
      const type = head & 0xff;
      const size = type & 0x80 ? (head >>> 8) & 0xffff : (head >>> 8) & 0xff;
      if (type === 0xff || size === 0) break;
      if (type === 0x0a) {
        const count = (head >>> 24) & 0x0f;
        let j = i + 2;
        let end = 0;
        for (let p = 0; p < count; p++) {
          const loc = at(j);
          const flags = at(j + 1);
          if (loc === null || flags === null) return null;
          end = Math.max(end, (((loc >>> 13) & 0x1fff) + 1) * FLASH_SECTOR);
          j += 2;
          if (flags & 0x1) j += 2;
          j += (flags & 0x180) >>> 7;
          if (flags & 0x1000) {
            const w = at(j);
            if (w === null) return null;
            j += 1 + Math.floor((w & 0xff) / 4);
          }
        }
        return end;
      }
      i += size;
    }
  }
  return null;
}

/** The flash the chip on the cable shows, as `probeFlash` finds it. */
export interface FlashSeen {
  /** Bytes, or null when the chip does not tell. */
  bytes: number | null;
  /** 'devinfo': the boot ROM's FLASH_DEVINFO from OTP; 'mirror': the first 512 bytes repeat at 2MB; 'over2mb': they do not; 'unknown'. */
  how: 'devinfo' | 'mirror' | 'over2mb' | 'unknown';
}

/**
 * Finds the size of the flash on the cable before a write. First the boot
 * ROM's FLASH_DEVINFO (GET_INFO SYS): a CS0 size other than 16MB comes from
 * OTP and is the part's. 16MB is also the boot ROM's value when OTP holds
 * none, so it tells nothing. Then picotool's probe: a QSPI address past
 * the end of a 2MB part wraps, so the first 512 bytes read again at 2MB
 * there and differ on a larger part. A blank or uniform start (both 256-byte
 * pages equal) tells nothing.
 */
export async function probeFlash(pb: Picoboot): Promise<FlashSeen> {
  try {
    const info = await pb.sysInfo();
    const cs0 = info.flashDevInfo === null ? 0 : (info.flashDevInfo >>> 8) & 0xf;
    if (cs0 > 0 && cs0 < 12) return { bytes: 4096 << cs0, how: 'devinfo' };
  } catch {
    // An answer the page cannot read: the probe below decides.
  }
  try {
    const head = await pb.read(FLASH_BASE, 512);
    if (firstDiff(head.subarray(0, 256), head.subarray(256, 512)) < 0) return { bytes: null, how: 'unknown' };
    const at2 = await pb.read(FLASH_BASE + FLASH_2MB, 512);
    return firstDiff(head, at2) < 0 ? { bytes: FLASH_2MB, how: 'mirror' } : { bytes: null, how: 'over2mb' };
  } catch {
    return { bytes: null, how: 'unknown' };
  }
}

/**
 * Whether a plan for a board with `boardBytes` of flash may run on the chip
 * seen: refused when the chip's flash is smaller (an erase or write past its
 * end wraps to the flash start), and for a 2MB board on a chip with more
 * than 2MB (the rsn9 image on another board). Null when the plan may run.
 */
export function flashMismatch(boardBytes: number, seen: FlashSeen): string | null {
  const mb = (n: number): string => `${n / (1024 * 1024)}MB`;
  if (seen.bytes !== null && seen.bytes < boardBytes) {
    return `the chip on the cable has ${mb(seen.bytes)} of flash (${seen.how === 'devinfo' ? 'FLASH_DEVINFO' : 'its start repeats at 2MB'}), the chosen board ${mb(boardBytes)}: choose the board on the cable`;
  }
  const over = seen.how === 'over2mb' || (seen.bytes !== null && seen.bytes > FLASH_2MB);
  if (boardBytes <= FLASH_2MB && over) {
    return `the chip on the cable has more than 2MB of flash, the chosen board ${mb(boardBytes)}: choose the board on the cable`;
  }
  return null;
}

/** What the page sends: sector-aligned regions and extra ranges to erase. */
export interface FlashPlan {
  /** 4096-byte aligned regions at addresses in the 0x10000000 window. */
  writes: Region[];
  erases: EraseRange[];
}

/**
 * Pads each region to whole 4096-byte sectors with 0xFF and merges regions
 * that share a sector, so every erase covers bytes the plan writes.
 */
export function sectorAlign(regions: readonly Region[]): Region[] {
  const sectors = new Map<number, Uint8Array>();
  for (const r of regions) {
    for (let i = 0; i < r.data.length;) {
      const addr = r.addr + i;
      const base = addr - (addr % FLASH_SECTOR);
      let sector = sectors.get(base);
      if (!sector) { sector = new Uint8Array(FLASH_SECTOR).fill(0xff); sectors.set(base, sector); }
      const n = Math.min(r.data.length - i, base + FLASH_SECTOR - addr);
      sector.set(r.data.subarray(i, i + n), addr - base);
      i += n;
    }
  }
  const bases = [...sectors.keys()].sort((a, b) => a - b);
  const out: Region[] = [];
  for (const base of bases) {
    const last = out[out.length - 1];
    if (last && last.addr + last.data.length === base) {
      const data = new Uint8Array(last.data.length + FLASH_SECTOR);
      data.set(last.data);
      data.set(sectors.get(base)!, last.data.length);
      last.data = data;
    } else {
      out.push({ addr: base, data: sectors.get(base)! });
    }
  }
  return out;
}

/** Moves regions linked at 0x10000000 to a partition that starts `offset` bytes into the flash. */
export function shiftRegions(regions: readonly Region[], offset: number): Region[] {
  return regions.map((r) => ({ addr: r.addr + offset, data: r.data }));
}

/** A plan that writes a raw binary at the flash start, refused past the board's flash. */
export function planBin(bytes: Uint8Array, flashBytes: number = FLASH_MAX): FlashPlan {
  if (bytes.length === 0) throw new PicobootError('plan', 'the file is empty');
  if (FLASH_BASE + bytes.length > FLASH_END) throw new PicobootError('plan', 'the file exceeds 16MB');
  const writes = sectorAlign([{ addr: FLASH_BASE, data: bytes }]);
  holdToFlash(writes, [], flashBytes);
  return { writes, erases: [] };
}

/**
 * A plan for a UF2 image. Blocks of the absolute family go where they say.
 * Blocks of another family go into the partition the boot ROM names for the
 * family, as a drag-and-drop would place them; `target` is that answer.
 * Every write and erase ends inside `flashBytes`, the board's flash.
 */
export function planUf2(img: Uf2Image, target: TargetPartition | 'refused' | null, erases: readonly EraseRange[] = [], flashBytes: number = FLASH_MAX): FlashPlan {
  let regions = img.regions;
  if (img.family !== FAMILY.ABSOLUTE) {
    if (target === 'refused') throw new PicobootError('partition', `the device takes no ${familyName(img.family)} image`);
    if (target && target.index !== null && target.index !== NO_PARTITION_INDEX) {
      regions = shiftRegions(regions, target.start);
      const end = FLASH_BASE + target.end;
      for (const r of regions) {
        if (r.addr + r.data.length > end) throw new PicobootError('partition', `the image exceeds partition ${target.index}`);
      }
    }
  }
  for (const e of erases) {
    if (e.offset % FLASH_SECTOR !== 0 || e.size % FLASH_SECTOR !== 0 || e.size <= 0) {
      throw new PicobootError('plan', `erase range 0x${e.offset.toString(16)}+0x${e.size.toString(16)} is not sector aligned`);
    }
  }
  const writes = sectorAlign(regions);
  holdToFlash(writes, erases, flashBytes);
  return { writes, erases: [...erases] };
}

/**
 * A step of an RP2350 write: exclusive access, flash info, partition info, erase, write, verify or
 * reboot.
 */
export type Rp2350Step = 'exclusive' | 'flash' | 'partition' | 'erase' | 'write' | 'verify' | 'reboot';

/** The progress of an RP2350 write: the step, the bytes done and the bytes in total. */
export interface Progress {
  step: Rp2350Step;
  done: number;
  total: number;
}

/** A failure with the step it happened in. */
export class StepError extends Error {
  readonly step: string;
  readonly cause: unknown;
  constructor(step: string, cause: unknown) {
    super(`${step}: ${cause instanceof Error ? cause.message : String(cause)}`);
    this.step = step;
    this.cause = cause;
  }
}

async function inStep<T>(step: string, run: () => Promise<T>): Promise<T> {
  try { return await run(); } catch (e) { throw e instanceof StepError ? e : new StepError(step, e); }
}

function* chunks(addr: number, size: number): Generator<[number, number]> {
  for (let off = 0; off < size; off += CHUNK) yield [addr + off, Math.min(CHUNK, size - off)];
}

const firstDiff = (a: Uint8Array, b: Uint8Array): number => {
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return i;
  return -1;
};

/**
 * Runs a plan: exclusive access, exit XIP, erase the extra ranges, erase and
 * write each region, read every region and every extra range back, reboot.
 * The progress callback counts bytes per step.
 */
export async function runPlan(pb: Picoboot, plan: FlashPlan, onProgress: (p: Progress) => void,
  check?: { flashBytes: number; log?: (line: string) => void }): Promise<void> {
  await inStep('exclusive', async () => {
    await pb.exclusive();
    await pb.exitXip();
  });
  if (check) {
    // Before the first erase: the chip on the cable, not only the board chosen.
    await inStep('flash', async () => {
      const seen = await probeFlash(pb);
      check.log?.(`flash on the cable: ${seen.bytes !== null ? `${seen.bytes} bytes` : seen.how === 'over2mb' ? 'more than 2MB' : 'not known'} (${seen.how})`);
      const why = flashMismatch(check.flashBytes, seen);
      if (why) throw new PicobootError('plan', why);
    });
  }
  const writeBytes = regionBytes(plan.writes);
  const eraseBytes = plan.erases.reduce((n, e) => n + e.size, 0);
  await inStep('erase', async () => {
    let done = 0;
    onProgress({ step: 'erase', done, total: eraseBytes + writeBytes });
    for (const e of plan.erases) {
      for (const [a, n] of chunks(FLASH_BASE + e.offset, e.size)) {
        await pb.erase(a, n);
        done += n;
        onProgress({ step: 'erase', done, total: eraseBytes + writeBytes });
      }
    }
    for (const r of plan.writes) {
      for (const [a, n] of chunks(r.addr, r.data.length)) {
        await pb.erase(a, n);
        done += n;
        onProgress({ step: 'erase', done, total: eraseBytes + writeBytes });
      }
    }
  });
  await inStep('write', async () => {
    let done = 0;
    onProgress({ step: 'write', done, total: writeBytes });
    for (const r of plan.writes) {
      for (const [a, n] of chunks(r.addr, r.data.length)) {
        await pb.write(a, r.data.subarray(a - r.addr, a - r.addr + n));
        done += n;
        onProgress({ step: 'write', done, total: writeBytes });
      }
    }
  });
  await inStep('verify', async () => {
    let done = 0;
    const total = writeBytes + eraseBytes;
    onProgress({ step: 'verify', done, total });
    for (const r of plan.writes) {
      for (const [a, n] of chunks(r.addr, r.data.length)) {
        const got = await pb.read(a, n);
        const want = r.data.subarray(a - r.addr, a - r.addr + n);
        const at = firstDiff(want, got);
        if (at >= 0) throw new PicobootError('verify', `flash differs from the image at 0x${(a + at).toString(16)}`);
        done += n;
        onProgress({ step: 'verify', done, total });
      }
    }
    for (const e of plan.erases) {
      for (const [a, n] of chunks(FLASH_BASE + e.offset, e.size)) {
        const got = await pb.read(a, n);
        const at = got.findIndex((b) => b !== 0xff);
        if (at >= 0) throw new PicobootError('verify', `erased flash is not blank at 0x${(a + at).toString(16)}`);
        done += n;
        onProgress({ step: 'verify', done, total });
      }
    }
  });
  await inStep('reboot', async () => {
    onProgress({ step: 'reboot', done: 0, total: 1 });
    await pb.reboot();
    onProgress({ step: 'reboot', done: 1, total: 1 });
  });
}
