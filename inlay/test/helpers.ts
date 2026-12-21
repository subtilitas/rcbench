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

export interface StlTriangle { normal: number[]; v: number[][] }

/** The triangles of a binary STL: the stored normal and the 3 vertices as 32-bit floats. */
export function readStlTriangles(bytes: Uint8Array): StlTriangle[] {
  const dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const n = dv.getUint32(80, true);
  if (bytes.length !== 84 + 50 * n) throw new Error('STL length does not match its triangle count');
  const out: StlTriangle[] = [];
  for (let i = 0; i < n; i++) {
    const f = (k: number): number => dv.getFloat32(84 + 50 * i + 4 * k, true);
    out.push({ normal: [f(0), f(1), f(2)], v: [[f(3), f(4), f(5)], [f(6), f(7), f(8)], [f(9), f(10), f(11)]] });
  }
  return out;
}

/** Doubled area of a triangle and its (unnormalised) normal, in 64-bit floats. */
export function triangleCross(t: StlTriangle): number[] {
  const [a, b, c] = t.v as [number[], number[], number[]];
  const u = [b[0]! - a[0]!, b[1]! - a[1]!, b[2]! - a[2]!];
  const w = [c[0]! - a[0]!, c[1]! - a[1]!, c[2]! - a[2]!];
  return [u[1]! * w[2]! - u[2]! * w[1]!, u[2]! * w[0]! - u[0]! * w[2]!, u[0]! * w[1]! - u[1]! * w[0]!];
}

/**
 * Problems of an STL mesh, as texts; an empty list is a good mesh: no
 * triangle without area (doubled area at most 1e-9mm2), every stored
 * normal of length 1 that points the way the triangle turns (checked from
 * a doubled area of 1e-3mm2: the 32-bit corners of a thinner sliver may turn
 * the other way), every directed edge used once and its reverse
 * once, and a positive enclosed volume (outward winding).
 */
export function stlProblems(tris: readonly StlTriangle[]): string[] {
  const out: string[] = [];
  const edges = new Map<string, number>();
  let vol = 0;
  tris.forEach((t, i) => {
    const n = triangleCross(t);
    const m = Math.hypot(n[0]!, n[1]!, n[2]!);
    if (m <= 1e-9) out.push(`triangle ${i} has no area (${m})`);
    const sl = Math.hypot(t.normal[0]!, t.normal[1]!, t.normal[2]!);
    if (Math.abs(sl - 1) > 1e-6) out.push(`triangle ${i} has a normal of length ${sl}`);
    else if (m >= 1e-3 && (n[0]! * t.normal[0]! + n[1]! * t.normal[1]! + n[2]! * t.normal[2]!) / m < 0.999) out.push(`triangle ${i} has a normal against its winding`);
    const [a, b, c] = t.v as [number[], number[], number[]];
    for (const [p, q] of [[a, b], [b, c], [c, a]] as const) {
      const key = `${p.join(',')}>${q.join(',')}`;
      edges.set(key, (edges.get(key) ?? 0) + 1);
    }
    vol += (a[0]! * (b[1]! * c[2]! - b[2]! * c[1]!) - a[1]! * (b[0]! * c[2]! - b[2]! * c[0]!) + a[2]! * (b[0]! * c[1]! - b[1]! * c[0]!)) / 6;
  });
  for (const [e, n] of edges) {
    const [a, b] = e.split('>');
    if (n !== 1) out.push(`edge ${e} used ${n} times`);
    if (edges.get(`${b}>${a}`) !== 1) out.push(`edge ${e} has no single opposite`);
  }
  if (!(vol > 0)) out.push(`enclosed volume ${vol} is not positive`);
  return out;
}
