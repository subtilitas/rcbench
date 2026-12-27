// The release choice: the release of the visit, the boards each release carries and the K518's first release, against the Pages data in the fixture.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { BOARDS } from '../src/boards.ts';
import { readIndex, readManifest } from '../src/manifest.ts';
import type { Manifest, ReleaseEntry } from '../src/manifest.ts';
import { boardDefault, releaseFor, releasesFor, visitRelease } from '../src/release.ts';

// fw/ of the Pages site on 2026-11-23: v0.23.11 to v0.23.16 (testing) and
// v0.22.1 (stable, the IOmcu image alone).
const dir = new URL('./pages-fw/', import.meta.url);
const json = (name: string): unknown => JSON.parse(readFileSync(new URL(name, dir), 'utf8'));
const RELEASES = readIndex(json('index.json'));
const MANIFESTS = new Map<string, Manifest>(RELEASES.map((r) => [r.tag, readManifest(json(`${r.tag}.manifest.json`), r.tag)]));

// Boards of the page that no release of the fixture carries.
const LATER = ['dial-k518', 'node-srv', 'node-ws185', 'node-ws169', 'iomcu-rsn9', 'iomcu-rsn9-console'];

const only = (tags: string[]): ReleaseEntry[] => RELEASES.filter((r) => tags.includes(r.tag));
const simple = (visit: string | null) => ({ visit, chosen: null, advanced: false });

test('the fixture is the Pages data of 2026-11-23', () => {
  assert.deepEqual(RELEASES.map((r) => `${r.tag} ${r.kind}`), [
    'v0.23.16 testing', 'v0.23.15 testing', 'v0.23.14 testing', 'v0.23.13 testing',
    'v0.23.12 testing', 'v0.23.11 testing', 'v0.22.1 stable']);
  assert.deepEqual(MANIFESTS.get('v0.22.1')!.images.map((i) => i.board), ['iomcu']);
  assert.equal(MANIFESTS.get('v0.23.16')!.images.length, 8);
  assert.deepEqual(releasesFor('dial', RELEASES, MANIFESTS).map((r) => r.tag), ['v0.23.16', 'v0.23.15', 'v0.23.14', 'v0.23.13']);
  assert.deepEqual(releasesFor('core2350b', RELEASES, MANIFESTS), []);
});

test('one release for the visit: the panel image\'s default, written to every board it carries', () => {
  const visit = visitRelease(RELEASES, MANIFESTS);
  assert.equal(visit, 'v0.23.16');
  for (const b of BOARDS.filter((x) => !x.planned && !LATER.includes(x.id))) assert.equal(releaseFor(b.id, RELEASES, MANIFESTS, simple(visit)), 'v0.23.16', b.id);
  // The per-board rule alone gives the IOmcu the stable v0.22.1; the visit
  // release keeps panel and IOmcu on one release.
  assert.equal(boardDefault('iomcu', RELEASES, MANIFESTS), 'v0.22.1');
  assert.equal(releaseFor('core2350b', RELEASES, MANIFESTS, simple(visit)), null);
});

test('the K518, the servo node, the 1.85, the 1.69, the rsn9 IOmcu and its console image have no release in the 2026-11-23 data; a release that carries them is theirs', () => {
  const visit = visitRelease(RELEASES, MANIFESTS);
  for (const id of LATER) {
    assert.deepEqual(releasesFor(id, RELEASES, MANIFESTS), [], id);
    assert.equal(releaseFor(id, RELEASES, MANIFESTS, simple(visit)), null, id);
  }
  const m = MANIFESTS.get('v0.23.16')!;
  const dial = m.images.find((i) => i.board === 'dial')!;
  // The K518 waits for its first working release, whatever a manifest carries.
  const here = LATER.filter((id) => id !== 'dial-k518');
  const extra = LATER.map((board) => ({ ...dial, board, chip: board.startsWith('iomcu-rsn9') ? 'rp2350' as const : dial.chip, file: `rcbench-${board}-merged-0.23.16.bin` }));
  const withThem = new Map(MANIFESTS);
  withThem.set('v0.23.16', { ...m, images: [...m.images, ...extra] });
  assert.deepEqual(releasesFor('dial-k518', RELEASES, withThem), []);
  for (const id of here) {
    assert.deepEqual(releasesFor(id, RELEASES, withThem).map((r) => r.tag), ['v0.23.16'], id);
    assert.equal(releaseFor(id, RELEASES, withThem, simple(visit)), 'v0.23.16', id);
  }
});

test('the K518 takes no release below v0.24.1-rc8, in Advanced neither', () => {
  const dial = MANIFESTS.get('v0.23.16')!.images.find((i) => i.board === 'dial')!;
  const rel = (tag: string, kind: ReleaseEntry['kind']): ReleaseEntry => ({ tag, kind, published: '2026-12-26T00:00:00Z' });
  const old = [rel('v0.24.1-rc7', 'testing'), rel('v0.24.1-rc3', 'testing'), rel('v0.24.0', 'stable')];
  const all = [rel('v0.24.1', 'testing'), rel('v0.24.1-rc8', 'testing'), ...old];
  const map = new Map<string, Manifest>(all.map((r) => [r.tag, { ...r, images: [dial, { ...dial, board: 'dial-k518' }] }]));
  assert.deepEqual(releasesFor('dial-k518', all, map).map((r) => r.tag), ['v0.24.1', 'v0.24.1-rc8']);
  assert.equal(releaseFor('dial-k518', old, map, { visit: 'v0.24.0', chosen: 'v0.24.1-rc7', advanced: true }), null);
  assert.equal(releaseFor('dial-k518', all, map, simple('v0.24.0')), 'v0.24.1');
  // The M5Stack Dial has no such floor.
  assert.equal(releaseFor('dial', old, map, simple('v0.24.0')), 'v0.24.0');
});

test('a board the visit release does not carry falls back to the per-board rule', () => {
  // v0.23.16 without its C6 image: a release that leaves one image out.
  const m = MANIFESTS.get('v0.23.16')!;
  const without = new Map(MANIFESTS);
  without.set('v0.23.16', { ...m, images: m.images.filter((i) => i.board !== 'c6') });
  const visit = visitRelease(RELEASES, without);
  assert.equal(visit, 'v0.23.16');
  assert.equal(releaseFor('c6', RELEASES, without, simple(visit)), 'v0.23.15');
  assert.equal(releaseFor('dial', RELEASES, without, simple(visit)), 'v0.23.16');
});

test('without a release that carries a panel image every board takes the per-board rule', () => {
  const list = only(['v0.22.1']);
  assert.equal(visitRelease(list, MANIFESTS), null);
  assert.equal(releaseFor('iomcu', list, MANIFESTS, simple(null)), 'v0.22.1');
  assert.equal(releaseFor('panel', list, MANIFESTS, simple(null)), null);
  assert.equal(releaseFor('dial', list, MANIFESTS, simple(null)), null);
});

test('on the release set before the nodes the visit release is v0.23.12 and the nodes have none', () => {
  const list = only(['v0.23.12', 'v0.23.11', 'v0.22.1']);
  const visit = visitRelease(list, MANIFESTS);
  assert.equal(visit, 'v0.23.12');
  assert.equal(releaseFor('iomcu', list, MANIFESTS, simple(visit)), 'v0.23.12');
  assert.equal(releaseFor('c6', list, MANIFESTS, simple(visit)), 'v0.23.12');
  assert.equal(releaseFor('node-pwr', list, MANIFESTS, simple(visit)), null);
});

test('Advanced writes the picked release while it carries the board; simple mode ignores a pick', () => {
  const visit = visitRelease(RELEASES, MANIFESTS);
  const pick = (chosen: string, advanced: boolean) => ({ visit, chosen, advanced });
  assert.equal(releaseFor('iomcu', RELEASES, MANIFESTS, pick('v0.22.1', true)), 'v0.22.1');
  assert.equal(releaseFor('iomcu', RELEASES, MANIFESTS, pick('v0.22.1', false)), 'v0.23.16');
  assert.equal(releaseFor('panel', RELEASES, MANIFESTS, pick('v0.22.1', true)), 'v0.23.16');
  assert.equal(releaseFor('c6', RELEASES, MANIFESTS, pick('v0.23.11', true)), 'v0.23.11');
  assert.equal(releaseFor('dial', RELEASES, MANIFESTS, pick('v0.23.11', true)), 'v0.23.16');
  assert.equal(releaseFor('dial', RELEASES, MANIFESTS, pick('v9.9.9', true)), 'v0.23.16');
});

test('a stable release with a panel image becomes the visit release over newer testing ones', () => {
  const p = MANIFESTS.get('v0.23.16')!;
  const withStable = new Map(MANIFESTS);
  const stable: ReleaseEntry = { tag: 'v0.24.0', kind: 'stable', published: '2026-11-22T00:00:00Z' };
  withStable.set('v0.24.0', { ...stable, images: p.images.filter((i) => i.board === 'panel' || i.board === 'iomcu') });
  const testing: ReleaseEntry = { tag: 'v0.25.0', kind: 'testing', published: '2026-11-23T00:00:00Z' };
  withStable.set('v0.25.0', { ...testing, images: p.images });
  const list = [testing, stable, ...RELEASES];
  const visit = visitRelease(list, withStable);
  assert.equal(visit, 'v0.24.0');
  assert.equal(releaseFor('iomcu', list, withStable, simple(visit)), 'v0.24.0');
  // The dial is not in v0.24.0: the per-board rule finds no stable release
  // with a Dial image and takes the newest, v0.25.0.
  assert.equal(releaseFor('dial', list, withStable, simple(visit)), 'v0.25.0');
});
