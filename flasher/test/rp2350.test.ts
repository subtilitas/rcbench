// The RP2350 write: sector alignment, the plan of a UF2 and of a binary, the erase ranges, and the run against a fake boot ROM.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { CMD, IF_CMD_STATUS, IF_RESET, Picoboot, PicobootError, decodeSysInfo } from '../src/picoboot.ts';
import type { UsbDeviceLike } from '../src/picoboot.ts';
import { CHUNK, FLASH_2MB, FLASH_4MB, IOMCU_SLOTS, RSN9_SLOTS, StepError, flashMismatch, otherSlots, planBin, planUf2, probeFlash, runPlan, sectorAlign, tableEnd } from '../src/rp2350.ts';
import { readFileSync } from 'node:fs';
import { FAMILY, parseUf2 } from '../src/uf2.ts';
import { makeUf2 } from './fixtures.ts';

/** A flash of 4MB behind the Picoboot methods runPlan calls, with a log of the calls. */
class FakeFlash {
  flash = new Uint8Array(4 * 1024 * 1024).fill(0x5a);
  calls: string[] = [];
  failWrite = false;
  corrupt = false;
  private off(addr: number): number { return addr - 0x10000000; }
  async exclusive(): Promise<Uint8Array> { this.calls.push('exclusive'); return new Uint8Array(0); }
  async exitXip(): Promise<Uint8Array> { this.calls.push('exit-xip'); return new Uint8Array(0); }
  async erase(addr: number, size: number): Promise<Uint8Array> {
    assert.equal(addr % 4096, 0);
    assert.equal(size % 4096, 0);
    assert.ok(size <= CHUNK);
    this.calls.push(`erase ${addr.toString(16)}+${size.toString(16)}`);
    this.flash.fill(0xff, this.off(addr), this.off(addr) + size);
    return new Uint8Array(0);
  }
  async write(addr: number, data: Uint8Array): Promise<Uint8Array> {
    if (this.failWrite) throw new PicobootError('write', 'transfer stalled');
    assert.equal(addr % 256, 0);
    for (let i = 0; i < data.length; i++) this.flash[this.off(addr) + i]! &= data[i]!;
    if (this.corrupt) this.flash[this.off(addr)] = 0;
    return new Uint8Array(0);
  }
  async read(addr: number, size: number): Promise<Uint8Array> { return this.flash.slice(this.off(addr), this.off(addr) + size); }
  async reboot(): Promise<Uint8Array> { this.calls.push('reboot'); return new Uint8Array(0); }
}

const asPb = (f: FakeFlash): Picoboot => f as unknown as Picoboot;

test('regions are padded to whole sectors with 0xFF and merged when they share one', () => {
  const out = sectorAlign([
    { addr: 0x10000100, data: new Uint8Array(256).fill(1) },
    { addr: 0x10000300, data: new Uint8Array(256).fill(2) },
    { addr: 0x10003000, data: new Uint8Array(10).fill(3) },
  ]);
  assert.deepEqual(out.map((r) => [r.addr, r.data.length]), [[0x10000000, 4096], [0x10003000, 4096]]);
  assert.equal(out[0]!.data[0], 0xff);
  assert.equal(out[0]!.data[0x100], 1);
  assert.equal(out[0]!.data[0x200], 0xff);
  assert.equal(out[0]!.data[0x300], 2);
});

test('an absolute UF2 image is written where it says, with the extra range erased and read back blank', async () => {
  const uf2 = parseUf2(makeUf2(0x10002000, 40, FAMILY.ABSOLUTE));
  const plan = planUf2(uf2, null, [{ offset: 0x1ff000, size: 0x1fd000 }]);
  const f = new FakeFlash();
  const steps: string[] = [];
  await runPlan(asPb(f), plan, (p) => { if (steps.at(-1) !== p.step) steps.push(p.step); });
  assert.deepEqual(steps, ['erase', 'write', 'verify', 'reboot']);
  assert.deepEqual(f.calls.slice(0, 2), ['exclusive', 'exit-xip']);
  assert.equal(f.calls.at(-1), 'reboot');
  assert.deepEqual(f.flash.subarray(0x2000, 0x2000 + 40 * 256), uf2.regions[0]!.data);
  assert.equal(f.flash[0x1fff], 0x5a, 'the byte before the image is not touched');
  assert.ok(f.flash.subarray(0x1ff000, 0x3fc000).every((b) => b === 0xff));
  assert.equal(f.flash[0x3fc000], 0x5a, 'the store after slot B is not touched');
});

test('an ARM-S image goes into the partition the boot ROM names, shifted from 0x10000000', () => {
  const uf2 = parseUf2(makeUf2(0x10000000, 4, FAMILY.RP2350_ARM_S, true));
  const plan = planUf2(uf2, { index: 1, start: 0x1ff000, end: 0x3fc000 });
  assert.equal(plan.writes[0]!.addr, 0x101ff000);
  const abs = planUf2(uf2, { index: null, start: 0, end: 0x400000 });
  assert.equal(abs.writes[0]!.addr, 0x10000000);
  assert.throws(() => planUf2(uf2, 'refused'), /takes no rp2350-arm-s image/);
  assert.throws(() => planUf2(parseUf2(makeUf2(0x10000000, 64)), { index: 0, start: 0x2000, end: 0x4000 }), /exceeds partition 0/);
  assert.throws(() => planUf2(uf2, null, [{ offset: 100, size: 4096 }]), /not sector aligned/);
});

test('a raw binary goes to the flash start', () => {
  const plan = planBin(new Uint8Array(5000).fill(9));
  assert.deepEqual(plan.writes.map((r) => [r.addr, r.data.length]), [[0x10000000, 8192]]);
  assert.throws(() => planBin(new Uint8Array(0)), /empty/);
});

test('a failed write names the step', async () => {
  const f = new FakeFlash();
  f.failWrite = true;
  await assert.rejects(runPlan(asPb(f), planBin(new Uint8Array(300)), () => undefined),
    (e: unknown) => e instanceof StepError && e.step === 'write' && /stalled/.test(e.message));
  assert.ok(!f.calls.includes('reboot'));
});

test('flash that differs from the image fails the verify step and is not rebooted', async () => {
  const f = new FakeFlash();
  f.corrupt = true;
  await assert.rejects(runPlan(asPb(f), planBin(new Uint8Array(300).fill(7)), () => undefined),
    (e: unknown) => e instanceof StepError && e.step === 'verify' && /0x10000000/.test(e.message));
  assert.ok(!f.calls.includes('reboot'));
});

/** A USB device that records transfers and answers like the boot ROM. */
function fakeUsb(stallOn?: number): { dev: UsbDeviceLike; log: string[] } {
  const log: string[] = [];
  let pendingIn = 0;
  let stalled = false;
  const ok = <T>(x: T): Promise<T> => Promise.resolve(x);
  const dev = {
    vendorId: 0x2e8a, productId: 0x000f, opened: false,
    configuration: { interfaces: [
      { interfaceNumber: 0, alternate: { interfaceClass: 8, endpoints: [] } },
      { interfaceNumber: 1, alternate: { interfaceClass: 0xff, endpoints: [
        { endpointNumber: 3, direction: 'out', type: 'bulk' }, { endpointNumber: 4, direction: 'in', type: 'bulk' }] } },
    ] },
    open: () => { log.push('open'); return ok(undefined); },
    close: () => ok(undefined),
    selectConfiguration: () => ok(undefined),
    claimInterface: (n: number) => { log.push(`claim ${n}`); return ok(undefined); },
    releaseInterface: () => ok(undefined),
    clearHalt: () => ok(undefined),
    controlTransferOut: (s: USBControlTransferParameters) => { log.push(`ctrl-out ${s.request} idx ${s.index}`); stalled = false; return ok({ status: 'ok', bytesWritten: 0 }); },
    controlTransferIn: (s: USBControlTransferParameters) => {
      log.push(`ctrl-in ${s.request}`);
      const b = new Uint8Array(16);
      new DataView(b.buffer).setUint32(4, 4, true);
      return ok({ status: 'ok', data: new DataView(b.buffer) });
    },
    transferOut: (ep: number, data: Uint8Array) => {
      if (data.length === 32 && new DataView(data.buffer, data.byteOffset).getUint32(0, true) === 0x431fd10b) {
        const id = data[8]!;
        log.push(`cmd ${id.toString(16)} ep ${ep}`);
        if (id === stallOn) stalled = true;
        pendingIn = id & 0x80 ? new DataView(data.buffer, data.byteOffset).getUint32(12, true) : 0;
      } else {
        log.push(`out ${data.length}`);
      }
      return ok({ status: stalled ? 'stall' : 'ok', bytesWritten: data.length });
    },
    transferIn: (ep: number, len: number) => {
      const n = pendingIn > 0 ? pendingIn : 0;
      pendingIn = 0;
      log.push(`in ${n} ep ${ep} of ${len}`);
      return ok({ status: stalled ? 'stall' : 'ok', data: new DataView(new ArrayBuffer(n)) });
    },
  };
  return { dev: dev as unknown as UsbDeviceLike, log };
}

test('a transfer: command, data, then a zero-length acknowledgement in the other direction', async () => {
  const { dev, log } = fakeUsb();
  const pb = await Picoboot.open(dev);
  assert.deepEqual(log.slice(0, 3), ['open', 'claim 1', `ctrl-out ${IF_RESET} idx 1`]);
  log.length = 0;
  await pb.write(0x10000000, new Uint8Array(4096));
  assert.deepEqual(log, [`cmd ${CMD.WRITE.toString(16)} ep 3`, 'out 4096', 'in 0 ep 4 of 64']);
  log.length = 0;
  const got = await pb.read(0x10000000, 512);
  assert.equal(got.length, 512);
  assert.deepEqual(log, [`cmd ${CMD.READ.toString(16)} ep 3`, 'in 512 ep 4 of 512', 'out 0']);
  log.length = 0;
  await pb.erase(0x10000000, 4096);
  assert.deepEqual(log, [`cmd ${CMD.FLASH_ERASE.toString(16)} ep 3`, 'in 0 ep 4 of 64']);
});

test('a stall reads the command status, resets the interface and names the status', async () => {
  const { dev, log } = fakeUsb(CMD.FLASH_ERASE);
  const pb = await Picoboot.open(dev);
  log.length = 0;
  await assert.rejects(pb.erase(0x20000000, 4096), (e: unknown) => e instanceof PicobootError && e.status === 'INVALID_ADDRESS');
  assert.ok(log.includes(`ctrl-in ${IF_CMD_STATUS}`));
  assert.ok(log.includes(`ctrl-out ${IF_RESET} idx 1`));
});

test('a device with another USB ID is refused', async () => {
  const { dev } = fakeUsb();
  (dev as { productId: number }).productId = 0x0009;
  await assert.rejects(Picoboot.open(dev), /no RP2350 in BOOTSEL/);
});

test('the IOmcu slots are the image partitions of firmware/iomcu/partitions.json', () => {
  const table = JSON.parse(readFileSync(new URL('../../firmware/iomcu/partitions.json', import.meta.url), 'utf8')) as {
    partitions: { start: string; size: string; families?: string[] }[];
  };
  const kib = (v: string): number => Number(/^(\d+)K$/.exec(v)![1]) * 1024;
  const slots = table.partitions
    .filter((p) => (p.families ?? []).some((f) => f !== 'data'))
    .map((p) => ({ offset: kib(p.start), size: kib(p.size) }));
  assert.deepEqual(slots, IOMCU_SLOTS);
});

test('the rsn9 slots are the image partitions of firmware/iomcu/partitions-rsn9.json', () => {
  const table = JSON.parse(readFileSync(new URL('../../firmware/iomcu/partitions-rsn9.json', import.meta.url), 'utf8')) as {
    partitions: { start: string; size: string; families?: string[] }[];
  };
  const kib = (v: string): number => Number(/^(\d+)K$/.exec(v)![1]) * 1024;
  const slots = table.partitions
    .filter((p) => (p.families ?? []).some((f) => f !== 'data'))
    .map((p) => ({ offset: kib(p.start), size: kib(p.size) }));
  assert.deepEqual(slots, RSN9_SLOTS);
  for (const p of table.partitions) assert.ok(kib(p.start) + kib(p.size) <= FLASH_2MB);
});

test('an rsn9 install into slot A erases the rsn9 slot B, 1020K + 1012K, inside 2MB', () => {
  const uf2 = parseUf2(makeUf2(0x10002000, 40, FAMILY.ABSOLUTE, true));
  const erase = otherSlots(planUf2(uf2, null).writes, RSN9_SLOTS);
  assert.deepEqual(erase, [{ offset: 1020 * 1024, size: 1012 * 1024 }]);
  const plan = planUf2(uf2, null, erase, FLASH_2MB);
  assert.deepEqual(plan.erases, erase);
});

test('a write or an erase past the board\'s flash is refused: the 4MB slot B on the 2MB rsn9 wraps to the flash start', () => {
  const uf2 = parseUf2(makeUf2(0x10002000, 40, FAMILY.ABSOLUTE, true));
  assert.throws(() => planUf2(uf2, null, [IOMCU_SLOTS[1]!], FLASH_2MB), /ends past the board's 2MB flash/);
  assert.doesNotThrow(() => planUf2(uf2, null, [IOMCU_SLOTS[1]!], FLASH_4MB));
  assert.throws(() => planUf2(uf2, null, [{ offset: FLASH_2MB, size: 4096 }], FLASH_2MB), /past the board's 2MB flash/);
  const high = parseUf2(makeUf2(0x10000000 + FLASH_2MB, 2, FAMILY.ABSOLUTE, true));
  assert.throws(() => planUf2(high, null, [], FLASH_2MB), /writes 0x200000\+0x1000, past the board's 2MB flash/);
  const last = parseUf2(makeUf2(0x10000000 + FLASH_2MB - 512, 2, FAMILY.ABSOLUTE, true));
  assert.doesNotThrow(() => planUf2(last, null, [], FLASH_2MB));
  assert.throws(() => planBin(new Uint8Array(FLASH_2MB + 1), FLASH_2MB), /past the board's 2MB flash/);
  assert.doesNotThrow(() => planBin(new Uint8Array(FLASH_2MB), FLASH_2MB));
});

test('a local install UF2 into slot A erases slot B, one into B erases A, one into no slot erases nothing', () => {
  const [a, b] = IOMCU_SLOTS;
  const at = (offset: number): { addr: number; data: Uint8Array }[] => [{ addr: 0x10000000 + offset, data: new Uint8Array(4096) }];
  assert.deepEqual(otherSlots(at(a!.offset)), [b]);
  assert.deepEqual(otherSlots(at(b!.offset + b!.size - 4096)), [a]);
  assert.deepEqual(otherSlots(at(b!.offset + b!.size)), []);
  assert.deepEqual(otherSlots(planUf2(parseUf2(makeUf2(0x10002000, 40, FAMILY.ABSOLUTE, true)), null).writes), [b]);
});

/** A PICOBIN block with a PARTITION_TABLE item, as picotool's bintool/metadata.h lays it out: partitions [first, last] sectors, the second with an id and a name. */
function ptBlock(parts: [number, number][]): Uint8Array {
  const items: number[] = [];
  parts.forEach(([first, last], i) => {
    const flags = i === 1 ? 0x1 | 0x1000 : 0;
    items.push(first | (last << 13), flags);
    if (flags & 0x1) items.push(0x1234, 0x5678);
    if (flags & 0x1000) items.push(0x43424103); // name "ABC": its length byte 3, then the bytes, in one word
  });
  const size = 2 + items.length;
  const words = [0xffffded3, 0x0a | (size << 8) | (parts.length << 24), 0xfc0000, ...items, 0xff | (size << 8), 0, 0xab123579];
  const out = new Uint8Array(4096).fill(0xff);
  const v = new DataView(out.buffer);
  words.forEach((w, i) => v.setUint32(16 + i * 4, w >>> 0, true));
  return out;
}

test('the partition table\'s end is read from the image: the 4MB table reaches 4088KiB, the rsn9 table 2040KiB', () => {
  const four = ptBlock([[2, 510], [511, 1019], [1020, 1021]]);
  const two = ptBlock([[2, 254], [255, 507], [508, 509]]);
  assert.equal(tableEnd([{ addr: 0x10000000, data: four }]), 1022 * 4096);
  assert.equal(tableEnd([{ addr: 0x10000000, data: two }]), 510 * 4096);
  assert.equal(tableEnd([{ addr: 0x10002000, data: four }]), null);
  assert.equal(tableEnd([{ addr: 0x10000000, data: new Uint8Array(4096) }]), null);
  const uf2 = { family: FAMILY.ABSOLUTE, regions: [{ addr: 0x10000000, data: four }] } as unknown as ReturnType<typeof parseUf2>;
  assert.throws(() => planUf2(uf2, null, [], FLASH_2MB), /partition table reaches 0x3fe000, past the board's 2MB flash/);
  assert.doesNotThrow(() => planUf2(uf2, null, [], FLASH_4MB));
});

test('GET_INFO SYS is read in flag order: package_id and FLASH_DEVINFO', () => {
  const b = new Uint8Array(32);
  const v = new DataView(b.buffer);
  [5, 0x9, 1, 0xaa, 0xbb, 0x0900].forEach((w, i) => v.setUint32(i * 4, w, true));
  assert.deepEqual(decodeSysInfo(b), { packageId: 1, flashDevInfo: 0x0900 });
  [2, 0x8, 0x0c00].forEach((w, i) => v.setUint32(i * 4, w, true));
  assert.deepEqual(decodeSysInfo(b), { packageId: null, flashDevInfo: 0x0c00 });
  assert.throws(() => decodeSysInfo(new Uint8Array(4)), /too short/);
});

/** A 2MB part: addresses wrap at 2MB; FLASH_DEVINFO as given. */
class Fake2MB extends FakeFlash {
  devinfo = 0x0c00;
  readonly size: number;
  constructor(size = 2 * 1024 * 1024) { super(); this.size = size; for (let i = 0; i < 512; i++) this.flash[i] = (i & 0xff) ^ (i >= 256 ? 0xa5 : 0); }
  async sysInfo(): Promise<{ packageId: number | null; flashDevInfo: number | null }> { return { packageId: 0, flashDevInfo: this.devinfo }; }
  override async read(addr: number, size: number): Promise<Uint8Array> {
    const out = new Uint8Array(size);
    for (let i = 0; i < size; i++) out[i] = this.flash[(addr - 0x10000000 + i) % this.size]!;
    return out;
  }
}

test('the flash on the cable: FLASH_DEVINFO from OTP first, then the start repeating at 2MB; 16MB and a blank start tell nothing', async () => {
  const two = new Fake2MB();
  assert.deepEqual(await probeFlash(asPb(two)), { bytes: FLASH_2MB, how: 'mirror' });
  const four = new Fake2MB(4 * 1024 * 1024);
  assert.deepEqual(await probeFlash(asPb(four)), { bytes: null, how: 'over2mb' });
  const blank = new FakeFlash() as FakeFlash & { sysInfo?: unknown };
  blank.sysInfo = async () => ({ packageId: 0, flashDevInfo: 0x0c00 });
  assert.deepEqual(await probeFlash(asPb(blank as FakeFlash)), { bytes: null, how: 'unknown' });
  const otp = new Fake2MB(4 * 1024 * 1024);
  otp.devinfo = 0x0900;
  assert.deepEqual(await probeFlash(asPb(otp)), { bytes: FLASH_2MB, how: 'devinfo' });
  assert.match(flashMismatch(FLASH_4MB, { bytes: FLASH_2MB, how: 'mirror' })!, /2MB of flash .* chosen board 4MB/);
  assert.match(flashMismatch(FLASH_2MB, { bytes: null, how: 'over2mb' })!, /more than 2MB/);
  assert.match(flashMismatch(FLASH_2MB, { bytes: 8 * 1024 * 1024, how: 'devinfo' })!, /more than 2MB/);
  assert.equal(flashMismatch(FLASH_2MB, { bytes: FLASH_2MB, how: 'mirror' }), null);
  assert.equal(flashMismatch(FLASH_4MB, { bytes: null, how: 'over2mb' }), null);
  assert.equal(flashMismatch(FLASH_4MB, { bytes: null, how: 'unknown' }), null);
  assert.equal(flashMismatch(FLASH_2MB, { bytes: null, how: 'unknown' }), null);
});

test('a 4MB plan on a 2MB part stops before the first erase: nothing erased or written', async () => {
  const f = new Fake2MB();
  const before = f.flash.slice();
  const uf2 = parseUf2(makeUf2(0x10002000, 40, FAMILY.ABSOLUTE, true));
  const plan = planUf2(uf2, null, [IOMCU_SLOTS[1]!], FLASH_4MB);
  const lines: string[] = [];
  await assert.rejects(runPlan(asPb(f), plan, () => undefined, { flashBytes: FLASH_4MB, log: (l) => lines.push(l) }),
    (e: unknown) => e instanceof StepError && e.step === 'flash' && /choose the board on the cable/.test(e.message));
  assert.deepEqual(f.calls, ['exclusive', 'exit-xip']);
  assert.deepEqual(f.flash, before);
  assert.match(lines[0]!, /2097152 bytes \(mirror\)/);
  // The rsn9 plan on the same part runs.
  const ok = planUf2(uf2, null, [RSN9_SLOTS[1]!], FLASH_2MB);
  await runPlan(asPb(f), ok, () => undefined, { flashBytes: FLASH_2MB });
  assert.ok(f.calls.includes('reboot'));
});
