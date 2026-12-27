// STEP (ISO 10303-21, AP214 automotive_design) writer for the inlay: one
// MANIFOLD_SOLID_BREP of planar faces.  The faces come from solid.ts as
// polygon loops; the writer fills the entity templates below.  Each vertex
// is one VERTEX_POINT and each edge one EDGE_CURVE on a LINE, shared by the
// two faces that use it, once in each direction.

import type { Face, V3 } from './solid.ts';

const num = (v: number): string => {
  const s = (Math.round(v * 1000) / 1000 + 0).toString();
  return s.includes('.') ? s : `${s}.`;
};
/** A direction's component: 9 decimals, so that a unit vector stays one. */
const comp = (v: number): string => {
  const s = (Math.round(v * 1e9) / 1e9 + 0).toString();
  return s.includes('.') || s.includes('e') ? s : `${s}.`;
};
const tuple = (v: readonly number[]): string => `(${v.map(num).join(',')})`;
const dtuple = (v: readonly number[]): string => `(${v.map(comp).join(',')})`;

/** A quoted STEP string: quotes doubled, no line breaks. */
const quote = (s: string): string => `'${s.replace(/'/g, "''").replace(/[\r\n]+/g, ' ')}'`;

class Writer {
  private lines: string[] = [];
  private n = 0;
  /** Add an entity and return its number. */
  add(body: string): number {
    this.n += 1;
    this.lines.push(`#${this.n} = ${body};`);
    return this.n;
  }
  /** Reserve a number for an entity written later. */
  reserve(): number {
    this.n += 1;
    return this.n;
  }
  put(n: number, body: string): void {
    this.lines.push(`#${n} = ${body};`);
  }
  get text(): string {
    return this.lines.join('\n');
  }
  get count(): number {
    return this.lines.length;
  }
}

const unit = (a: V3, b: V3): V3 => {
  const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]];
  const m = Math.hypot(d[0] as number, d[1] as number, d[2] as number);
  return [(d[0] as number) / m, (d[1] as number) / m, (d[2] as number) / m];
};

/** A direction perpendicular to n. */
const reference = (n: V3): V3 => {
  const t: V3 = Math.abs(n[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0];
  const c: V3 = [n[1] * t[2] - n[2] * t[1], n[2] * t[0] - n[0] * t[2], n[0] * t[1] - n[1] * t[0]];
  const m = Math.hypot(c[0], c[1], c[2]);
  // A direction perpendicular to both n and c, for a reference lying in the plane.
  const r: V3 = [(n[1] * c[2] - n[2] * c[1]) / m, (n[2] * c[0] - n[0] * c[2]) / m, (n[0] * c[1] - n[1] * c[0]) / m];
  return [r[0] + 0, r[1] + 0, r[2] + 0];
};

/** The header of a STEP file: the file name and the time stamp. */
export interface StepOptions {
  /** The file name written into the header. */
  name: string;
  /** The time stamp of the header, ISO 8601 without zone. */
  time: string;
}

/** The text of the STEP file for a closed shell of planar faces. */
export function writeStep(faces: readonly Face[], opts: StepOptions): string {
  const w = new Writer();
  w.add("APPLICATION_PROTOCOL_DEFINITION('international standard','automotive_design',2000,#2)");
  w.add("APPLICATION_CONTEXT('core data for automotive mechanical design processes')");
  w.add('SHAPE_DEFINITION_REPRESENTATION(#4,#10)');
  w.add("PRODUCT_DEFINITION_SHAPE('','',#5)");
  w.add("PRODUCT_DEFINITION('design','',#6,#9)");
  w.add("PRODUCT_DEFINITION_FORMATION('','',#7)");
  w.add("PRODUCT('inlay','inlay','',(#8))");
  w.add("PRODUCT_CONTEXT('',#2,'mechanical')");
  w.add("PRODUCT_DEFINITION_CONTEXT('part definition',#2,'design')");
  const rep = w.reserve(); // 10
  const ax = w.reserve(); // 11
  const shell = w.reserve();
  const solid = w.reserve();
  const context = w.reserve();
  const point = (v: readonly number[]): number => w.add(`CARTESIAN_POINT('',${tuple(v)})`);
  const dir = (v: readonly number[]): number => w.add(`DIRECTION('',${dtuple(v)})`);
  const placement = (o: readonly number[], z: V3, x: V3): number => {
    const po = point(o);
    const pz = dir(z);
    const px = dir(x);
    return w.add(`AXIS2_PLACEMENT_3D('',#${po},#${pz},#${px})`);
  };
  w.put(ax, `AXIS2_PLACEMENT_3D('',#${point([0, 0, 0])},#${dir([0, 0, 1])},#${dir([1, 0, 0])})`);
  w.put(rep, `ADVANCED_BREP_SHAPE_REPRESENTATION('',(#${ax},#${solid}),#${context})`);
  w.put(solid, `MANIFOLD_SOLID_BREP('inlay',#${shell})`);

  // One vertex per distinct point, one edge per distinct pair of vertices.
  const vertex = new Map<string, number>();
  const vertexOf = (v: V3): number => {
    const key = `${num(v[0])},${num(v[1])},${num(v[2])}`;
    let id = vertex.get(key);
    if (id === undefined) {
      id = w.add(`VERTEX_POINT('',#${point(v)})`);
      vertex.set(key, id);
    }
    return id;
  };
  const edges = new Map<string, { id: number; from: number }>();
  const oriented = (a: V3, b: V3): number => {
    const va = vertexOf(a);
    const vb = vertexOf(b);
    const key = va < vb ? `${va}_${vb}` : `${vb}_${va}`;
    let e = edges.get(key);
    if (e === undefined) {
      const line = w.add(`LINE('',#${point(a)},#${w.add(`VECTOR('',#${dir(unit(a, b))},${num(Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]))})`)})`);
      e = { id: w.add(`EDGE_CURVE('',#${va},#${vb},#${line},.T.)`), from: va };
      edges.set(key, e);
    }
    return w.add(`ORIENTED_EDGE('',*,*,#${e.id},${e.from === va ? '.T.' : '.F.'})`);
  };
  const faceIds: number[] = [];
  for (const f of faces) {
    const outer = f.loops[0] as V3[];
    const plane = w.add(`PLANE('',#${placement(outer[0] as V3, f.normal, reference(f.normal))})`);
    const bounds = f.loops.map((loop, k) => {
      const oe = loop.map((p, i) => oriented(p, loop[(i + 1) % loop.length] as V3));
      const el = w.add(`EDGE_LOOP('',(${oe.map((e) => `#${e}`).join(',')}))`);
      return w.add(`${k === 0 ? 'FACE_OUTER_BOUND' : 'FACE_BOUND'}('',#${el},.T.)`);
    });
    faceIds.push(w.add(`ADVANCED_FACE('',(${bounds.map((b) => `#${b}`).join(',')}),#${plane},.T.)`));
  }
  w.put(shell, `CLOSED_SHELL('',(${faceIds.map((f) => `#${f}`).join(',')}))`);

  const metre = w.reserve();
  const radian = w.reserve();
  const steradian = w.reserve();
  const uncertainty = w.reserve();
  w.put(context, `( GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNCERTAINTY_ASSIGNED_CONTEXT((#${uncertainty})) GLOBAL_UNIT_ASSIGNED_CONTEXT((#${metre},#${radian},#${steradian})) REPRESENTATION_CONTEXT('Context #1','3D Context with UNIT and UNCERTAINTY') )`);
  w.put(metre, '( LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.) )');
  w.put(radian, '( NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.) )');
  w.put(steradian, '( NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT() )');
  w.put(uncertainty, `UNCERTAINTY_MEASURE_WITH_UNIT(LENGTH_MEASURE(1.E-05),#${metre},'distance_accuracy_value','confusion accuracy')`);
  w.add("PRODUCT_RELATED_PRODUCT_CATEGORY('part',$,(#7))");

  const header = [
    'ISO-10303-21;',
    'HEADER;',
    "FILE_DESCRIPTION(('rcbench inlay'),'2;1');",
    `FILE_NAME(${quote(opts.name)},${quote(opts.time)},(''),(''),'rcbench inlay creator','rcbench inlay creator','');`,
    "FILE_SCHEMA(('AUTOMOTIVE_DESIGN { 1 0 10303 214 1 1 1 1 }'));",
    'ENDSEC;',
    'DATA;',
  ];
  return `${[...header, w.text, 'ENDSEC;', 'END-ISO-10303-21;'].join('\n')}\n`;
}
