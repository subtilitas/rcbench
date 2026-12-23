// The STL of whole designs: no triangle without area, no normal of length 0,
// a closed mesh with outward winding.  The first design is one whose pockets
// with finger holes left flat triangles and zero normals in the file.

import { strict as assert } from 'node:assert';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';
import { faces, stlFile } from '../src/design.ts';
import { decode } from '../src/state.ts';
import { type Face, cleanLoop, triangles } from '../src/solid.ts';
import { writeStep } from '../src/step.ts';
import { writeStl } from '../src/stl.ts';
import { parseStep, readStlTriangles, stlProblems } from './helpers.ts';

const XT60 = 'box=420,280,60&floor=3&wall=3&e=bench,110,90,0,,,,;display_node_xt60,250,80,0,,,,;angle185,345,60,0,,,,;balance_node,345,150,0,,,,;power_node,250,215,0,,,,;rsn9,90,225,0,,,,&a=1';

const designs = [XT60, ...readFileSync(new URL('./ocp-designs.txt', import.meta.url), 'utf8').split('\n').filter((l) => l.trim() !== '' && !l.startsWith('#'))];

designs.forEach((text, i) => {
  test(`design ${i}: the STL has no flat triangle, no zero normal, a closed outward mesh`, () => {
    const s = decode(text);
    assert.ok(s !== null);
    const tris = readStlTriangles(stlFile(s));
    assert.ok(tris.length > 12);
    assert.deepEqual(stlProblems(tris), []);
  });

  test(`design ${i}: the triangles before the writer have no flat one`, () => {
    const s = decode(text)!;
    for (const t of triangles(faces(s))) {
      const u = [t.b[0] - t.a[0], t.b[1] - t.a[1], t.b[2] - t.a[2]];
      const v = [t.c[0] - t.a[0], t.c[1] - t.a[1], t.c[2] - t.a[2]];
      const m = Math.hypot(u[1]! * v[2]! - u[2]! * v[1]!, u[2]! * v[0]! - u[0]! * v[2]!, u[0]! * v[1]! - u[1]! * v[0]!);
      assert.ok(m > 1e-9, `flat triangle ${JSON.stringify(t)}`);
    }
  });

  test(`design ${i}: every STEP face has an area and a loop without doubled or collinear points`, () => {
    const s = decode(text)!;
    for (const f of faces(s)) {
      for (const lp of f.loops) {
        const pts = lp.map((p) => [p[0], p[1], p[2]] as const);
        if (f.normal[2] !== 0) assert.equal(cleanLoop(pts.map((p) => [p[0], p[1]] as const)).length, pts.length, 'a loop point lies on the line of its neighbours');
        // The doubled area of the loop's polygon in its plane (Newell's sum).
        let nx = 0, ny = 0, nz = 0;
        pts.forEach((a, k) => {
          const b = pts[(k + 1) % pts.length]!;
          nx += (a[1] - b[1]) * (a[2] + b[2]);
          ny += (a[2] - b[2]) * (a[0] + b[0]);
          nz += (a[0] - b[0]) * (a[1] + b[1]);
          assert.ok(Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]) > 1e-9, 'doubled loop point');
        });
        assert.ok(Math.hypot(nx, ny, nz) > 1e-6, 'loop without area');
      }
    }
    assert.equal(parseStep(writeStep(faces(s), { name: 'x', time: 't' })).counts.get('ADVANCED_FACE'), faces(s).length);
  });
});

test('the writer drops a triangle without area and writes no zero normal', () => {
  const flat: Face = { normal: [0, 0, 1], loops: [[[0, 0, 0], [5, 0, 0], [10, 0, 0]]] };
  const tris = readStlTriangles(writeStl([flat], 't'));
  assert.equal(tris.length, 0);
});
