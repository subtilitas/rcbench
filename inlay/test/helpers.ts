// Shared by the tests: pockets from the catalogue and a reader of the STEP
// text that does not use the writer's own data structures.

import { CATALOGUE } from '../src/catalogue.ts';
import { type Poly, place } from '../src/geom.ts';
import type { Pocket } from '../src/solid.ts';

/** A catalogue element's pocket placed at (x, y) turned by deg. */
export function pocketOf(id: string, x: number, y: number, deg: number, depth: number): Pocket {
  const el = CATALOGUE.elements.find((e) => e.id === id);
  if (el === undefined) throw new Error(`no element ${id}`);
  return { poly: place(el.outline as Poly, x, y, deg), depth };
}

export interface ParsedStep {
  counts: Map<string, number>;
  faces: { loops: number[][]; plane: number }[];
  /** Directed edges (vertex ids) in face traversal order. */
  directed: string[];
  vertices: number;
  edges: number;
  points: Map<number, [number, number, number]>;
  planes: Map<number, { origin: [number, number, number]; normal: [number, number, number] }>;
  vertexPoint: Map<number, number>;
}

/** Read the entities of a STEP text back. */
export function parseStep(text: string): ParsedStep {
  const ents = new Map<number, { type: string; args: string }>();
  for (const m of text.matchAll(/#(\d+) = ([A-Z_0-9]+)\(([\s\S]*?)\);\n/g)) ents.set(Number(m[1]), { type: m[2] as string, args: m[3] as string });
  const counts = new Map<string, number>();
  for (const e of ents.values()) counts.set(e.type, (counts.get(e.type) ?? 0) + 1);
  const ref = (s: string): number[] => [...s.matchAll(/#(\d+)/g)].map((m) => Number(m[1]));
  const vec = (s: string): [number, number, number] => {
    const g = /\(([^()]*)\)\s*$/.exec(s)?.[1] ?? '';
    return g.split(',').map(Number) as [number, number, number];
  };
  const points = new Map<number, [number, number, number]>();
  const dirs = new Map<number, [number, number, number]>();
  for (const [id, e] of ents) {
    if (e.type === 'CARTESIAN_POINT') points.set(id, vec(e.args));
    if (e.type === 'DIRECTION') dirs.set(id, vec(e.args));
  }
  const vertexPoint = new Map<number, number>();
  for (const [id, e] of ents) if (e.type === 'VERTEX_POINT') vertexPoint.set(id, ref(e.args)[0] as number);
  const planes = new Map<number, { origin: [number, number, number]; normal: [number, number, number] }>();
  for (const [id, e] of ents) {
    if (e.type !== 'PLANE') continue;
    const [a2] = ref(e.args) as [number];
    const [po, pz] = ref(ents.get(a2)?.args ?? '') as [number, number];
    planes.set(id, { origin: points.get(po) as [number, number, number], normal: dirs.get(pz) as [number, number, number] });
  }
  const edgeCurve = new Map<number, { from: number; to: number }>();
  for (const [id, e] of ents) if (e.type === 'EDGE_CURVE') { const r = ref(e.args); edgeCurve.set(id, { from: r[0] as number, to: r[1] as number }); }
  const faces: ParsedStep['faces'] = [];
  const directed: string[] = [];
  for (const e of ents.values()) {
    if (e.type !== 'ADVANCED_FACE') continue;
    const r = ref(e.args);
    const plane = r[r.length - 1] as number;
    const loops: number[][] = [];
    for (const b of r.slice(0, -1)) {
      const el = ref(ents.get(ref(ents.get(b)?.args ?? '')[0] as number)?.args ?? '');
      const vs: number[] = [];
      for (const oe of el) {
        const o = ents.get(oe) as { args: string };
        const ec = edgeCurve.get(ref(o.args)[0] as number) as { from: number; to: number };
        const fwd = o.args.trim().endsWith('.T.');
        const [a, b2] = fwd ? [ec.from, ec.to] : [ec.to, ec.from];
        directed.push(`${a}>${b2}`);
        vs.push(a);
      }
      loops.push(vs);
    }
    faces.push({ loops, plane });
  }
  return { counts, faces, directed, vertices: vertexPoint.size, edges: edgeCurve.size, points, planes, vertexPoint };
}
