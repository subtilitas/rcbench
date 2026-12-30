// The graph on a canvas: one lane a quantity, all on one x axis (the run's
// time, or the pulse or step of an XY file), each lane on its own scale
// over every file shown.  One file draws each lane in the colour of
// its quantity, a command and LIMIT's searches 2 and 3 dashed, and the markers of its file; up to 4 files
// draw a colour, a line pattern and a number a file (3.11.2 of the result
// graphs plan).  A gap where rows are missing breaks a time trace and is
// hatched for file 1; the cursor is a vertical line through every lane.  Of
// two cursors the one moved is a solid line with a filled tag, the other a
// dashed line with an outlined tag.

import type { Data } from '../reader/csv.ts';
import { type Mark, type MarkKind, TRACE_NONE } from './marks.ts';
import type { LaneLook } from './series.ts';
import { linkStart, linkStep } from './sweep.ts';
import type { Layout } from '../runs.ts';
import type { Tag } from './pair.ts';
import { type Window, type WindowFigures, decimals, formatValue, gapRanges, ticks, traceColumns } from './view.ts';

/** The width of the left margin of the plot, in px. */
export const LEFT = 72;
/** The width of the right margin of the plot, in px. */
export const RIGHT = 12;
const TOP = 6;
const LANE_GAP = 10;
const AXIS = 30;
/** The matched range's bar under the x axis, with its text. */
const BAR = 18;

/**
 * The colors of the plot: ink, muted text, hairlines, surface, cursor, ok, warn, danger, the series
 * and the files.
 */
export interface Look {
  ink: string; muted: string; hair: string; surface: string; cursor: string; ok: string; warn: string; danger: string;
  files: readonly string[];
}

/** A file's line pattern on the canvas: file 1 solid, 2 dashed 8 on 4 off, 3 dotted 2 on 3 off, 4 dash-dot 8, 3, 2, 3. */
export const PATTERNS: readonly (readonly number[])[] = [[], [8, 4], [2, 3], [8, 3, 2, 3]];
/** A file's line width, px: the reference 2px, the others 1.5px. */
export const fileWidth = (f: number): number => (f === 0 ? 2 : 1.5);

/** A lane of the plot: its column name and unit and the range it shows. */
export interface Lane { name: string; unit: string; lo: number; hi: number }

/**
 * One file as the canvas draws it: its rows' places, each lane's values
 * (null where the file lacks the column) and field in the file's build
 * (-1 then), its rows at the cursor and at the other one of two (-1: none),
 * and on a time layout the window's figures for a plot width
 * of width - LEFT - RIGHT (computed here when absent).
 */
export interface FileScene {
  index: number; layout: Layout; values: (Float32Array | null)[]; fields: number[]; data: Data; threshold: number;
  cursor: number; other: number; figs?: WindowFigures;
}

/**
 * What the canvas draws: the lanes, the files, the window, the cursor, the lane height, the colors,
 * the texts and the markers.
 */
export interface Scene {
  lanes: Lane[]; files: FileScene[]; win: Window; cursorX: number;
  /** Cursors A and B; empty with one cursor. */
  tags: Tag[]; compare: boolean; laneH: number; look: Look;
  gapText: string; xUnit: string; marks: Mark[]; markText: (k: MarkKind) => string;
  matched: [number, number] | null; matchedText: string;
  /** Each lane's column in file 1's analysis, where its levels belong, and its line on one file. */
  laneColumn: number[]; laneLook: LaneLook[];
}

/** The canvas height a number of lanes needs, px. */
export const sceneHeight = (lanes: number, laneH: number, compare: boolean): number =>
  TOP + Math.max(1, lanes) * (laneH + LANE_GAP) + AXIS + (compare ? BAR : 0);

/** The plot's x pixel of value x, in CSS px. */
export const xPixel = (x: number, win: Window, width: number): number =>
  LEFT + ((x - win.x0) / (win.x1 - win.x0)) * (width - LEFT - RIGHT - 1);

/** The value of x pixel px, in CSS px. */
export const xValue = (px: number, win: Window, width: number): number =>
  win.x0 + ((px - LEFT) / (width - LEFT - RIGHT - 1)) * (win.x1 - win.x0);

const unitShown = (u: string): string => (u === 'deg' ? '°' : u);

/** The colour of file f in lane k: the lane's colour for one file, else the file's. */
const colorOf = (s: Scene, f: number, k: number): string =>
  s.compare ? s.look.files[f % s.look.files.length]! : s.laneLook[k]!.color;

function markColor(s: Scene, k: MarkKind): string {
  if (k === 'BOUND') return s.look.danger;
  if (k === 'END') return s.look.ok;
  return s.look.muted;
}

/**
 * Draws the scene on the canvas of `width` CSS px: the lanes with their traces, the axes, the
 * markers and the cursor.
 */
export function draw(ctx: CanvasRenderingContext2D, width: number, s: Scene): void {
  const { win, look } = s;
  const height = sceneHeight(s.lanes.length, s.laneH, s.compare);
  const plotW = width - LEFT - RIGHT;
  ctx.clearRect(0, 0, width, height);
  ctx.fillStyle = look.surface;
  ctx.fillRect(0, 0, width, height);
  ctx.font = '12px system-ui, sans-serif';
  ctx.textBaseline = 'middle';
  const lanesBottom = TOP + s.lanes.length * (s.laneH + LANE_GAP);
  const xp = (x: number): number => xPixel(x, win, width);

  // Where rows of file 1 are missing: a hatch through every lane and its word.
  const ref = s.files.find((f) => f.index === 0);
  if (ref !== undefined && ref.layout.time) {
    for (const g of ref.figs?.gaps ?? gapRanges(ref.data, win, ref.threshold)) {
      const a = xp(g.x0);
      const b = Math.max(a + 2, xp(g.x1));
      ctx.save();
      ctx.beginPath();
      ctx.rect(a, TOP, b - a, lanesBottom - TOP - LANE_GAP);
      ctx.clip();
      ctx.strokeStyle = look.hair;
      ctx.lineWidth = 1;
      for (let x = a - lanesBottom; x < b; x += 6) {
        ctx.beginPath();
        ctx.moveTo(x, lanesBottom);
        ctx.lineTo(x + lanesBottom, 0);
        ctx.stroke();
      }
      ctx.restore();
      if (b - a > 80) {
        ctx.fillStyle = look.muted;
        ctx.textAlign = 'center';
        ctx.fillText(s.gapText, (a + b) / 2, TOP + 10);
      }
    }
  }

  s.lanes.forEach((lane, k) => {
    const top = TOP + k * (s.laneH + LANE_GAP);
    const h = s.laneH;
    const { lo, hi } = lane;
    // The top 22px hold the lane's name; the traces run below them.
    const y = (v: number): number => top + h - 4 - ((v - lo) / (hi - lo)) * (h - 26);
    ctx.strokeStyle = look.hair;
    ctx.lineWidth = 1;
    ctx.strokeRect(LEFT + 0.5, top + 0.5, plotW - 1, h - 1);
    ctx.fillStyle = look.muted;
    ctx.textAlign = 'right';
    const dec = decimals(hi - lo);
    for (const v of ticks(lo, hi, Math.max(2, Math.floor(h / 40)))) {
      const py = Math.round(y(v)) + 0.5;
      ctx.beginPath();
      ctx.moveTo(LEFT, py);
      ctx.lineTo(LEFT + plotW - 1, py);
      ctx.globalAlpha = 0.5;
      ctx.stroke();
      ctx.globalAlpha = 1;
      ctx.fillText(v.toFixed(Math.max(0, dec - 1)), LEFT - 6, py);
    }
    ctx.save();
    ctx.beginPath();
    ctx.rect(LEFT, top, plotW, h);
    ctx.clip();
    // The levels of one file: FREE and THRESHOLD of its current, from the center to the side's end.
    if (!s.compare) {
      for (const m of s.marks) {
        if (!m.level || m.column !== s.laneColumn[k]) continue;
        const py = Math.round(y(m.at)) + 0.5;
        const a = xp(Math.min(m.x0, m.x1));
        const b = xp(Math.max(m.x0, m.x1));
        ctx.strokeStyle = m.kind === 'THRESHOLD' ? look.warn : look.muted;
        ctx.lineWidth = 1;
        ctx.setLineDash([4, 4]);
        ctx.beginPath();
        ctx.moveTo(a, py);
        ctx.lineTo(b, py);
        ctx.stroke();
        ctx.setLineDash([]);
        ctx.fillStyle = ctx.strokeStyle;
        const low = m.x1 < m.x0;
        ctx.textAlign = low ? 'left' : 'right';
        ctx.fillText(s.markText(m.kind), low ? a + 2 : b - 2, py - 7);
      }
    }
    // Files from the last to the first, so the reference lies on top.
    for (const f of [...s.files].reverse()) {
      const values = f.values[k];
      if (values === null || values === undefined) continue;
      drawFile(ctx, s, f, values, k, y, plotW, width);
    }
    ctx.restore();
    // The lane's name and each file's value at the cursor.
    ctx.textAlign = 'left';
    let tx = LEFT + 8;
    if (!s.compare) {
      ctx.fillStyle = colorOf(s, 0, k);
      ctx.fillRect(tx, top + 7, 10, 10);
      tx += 16;
    }
    ctx.fillStyle = look.ink;
    const unit = unitShown(lane.unit);
    const head = `${lane.name}${unit !== '' ? ` (${unit})` : ''}`;
    ctx.fillText(head, tx, top + 12);
    tx += ctx.measureText(head).width + 12;
    for (const f of s.files) {
      const at = (row: number): string => {
        const v = f.values[k];
        const field = f.fields[k]!;
        const none = v === null || v === undefined || row < 0 || (s.tags.length > 0 && f.data.held[field]?.[row] === 1);
        return none && s.tags.length > 0 ? '---' : formatValue(none ? NaN : v![row]!, lane.unit, hi - lo);
      };
      // One file names the value at both cursors, a comparison each file's at the moved one.
      const texts = s.compare ? [`${f.index + 1} ${at(f.cursor)}`]
        : s.tags.length > 0 ? s.tags.map((g) => `${g.letter} ${at(g.moved ? f.cursor : f.other)}`) : [at(f.cursor)];
      ctx.fillStyle = s.compare ? colorOf(s, f.index, k) : look.ink;
      for (const text of texts) {
        ctx.fillText(text, tx, top + 12);
        tx += ctx.measureText(text).width + 12;
      }
    }
  });

  // One file's vertical markers through every lane, their words stacked at the top.
  if (!s.compare) {
    const placed: number[] = [];
    for (const m of s.marks) {
      if (m.level) continue;
      const px = Math.round(xp(m.at)) + 0.5;
      if (px < LEFT || px > LEFT + plotW) continue;
      ctx.strokeStyle = markColor(s, m.kind);
      ctx.lineWidth = 1;
      ctx.setLineDash(m.kind === 'LAST' || m.kind === 'CENTER' ? [3, 3] : []);
      ctx.beginPath();
      ctx.moveTo(px, TOP + 22);
      ctx.lineTo(px, lanesBottom - LANE_GAP);
      ctx.stroke();
      ctx.setLineDash([]);
      const row = placed.filter((p) => Math.abs(p - px) < 90).length;
      placed.push(px);
      ctx.fillStyle = markColor(s, m.kind);
      const right = px > LEFT + plotW - 90;
      ctx.textAlign = right ? 'right' : 'left';
      ctx.fillText(s.markText(m.kind), px + (right ? -3 : 3), TOP + 30 + 13 * (row % 4));
    }
  }

  // The x axis.
  ctx.fillStyle = look.muted;
  ctx.strokeStyle = look.hair;
  ctx.lineWidth = 1;
  ctx.textAlign = 'center';
  const axisY = lanesBottom - LANE_GAP;
  const xdec = decimals(win.x1 - win.x0);
  for (const v of ticks(win.x0, win.x1, Math.max(2, Math.floor(plotW / 110)))) {
    const px = Math.round(xp(v)) + 0.5;
    ctx.beginPath();
    ctx.moveTo(px, axisY);
    ctx.lineTo(px, axisY + 5);
    ctx.stroke();
    // A label at either end of the axis stays inside the canvas.
    ctx.textAlign = px > width - 36 ? 'right' : 'center';
    ctx.fillText(`${v.toFixed(Math.max(0, xdec - 1))}${unitShown(s.xUnit)}`, ctx.textAlign === 'right' ? width - 2 : px, axisY + 16);
  }

  // The matched range: the part of x every file covers.
  if (s.compare) {
    const by = axisY + AXIS + 2;
    if (s.matched !== null) {
      const a = Math.max(LEFT, xp(s.matched[0]));
      const b = Math.min(LEFT + plotW, xp(s.matched[1]));
      ctx.fillStyle = look.cursor;
      ctx.globalAlpha = 0.35;
      if (b >= a) ctx.fillRect(a, by - 2, Math.max(2, b - a), 4);
      ctx.globalAlpha = 1;
    }
    ctx.fillStyle = look.muted;
    ctx.textAlign = 'left';
    ctx.fillText(s.matchedText, LEFT, by + 10);
  }

  // The cursors through every lane; without tags the one cursor.
  const cursors: { x: number; moved: boolean; tag?: Tag }[] = s.tags.length > 0 ? s.tags.map((tag) => ({ ...tag, tag }))
    : [{ x: s.cursorX, moved: true }];
  for (const { x, moved, tag } of cursors) {
    const cx = Math.round(xp(x)) + 0.5;
    if (!(cx >= LEFT && cx <= LEFT + plotW)) continue;
    ctx.strokeStyle = look.cursor;
    ctx.lineWidth = 1;
    ctx.setLineDash(moved ? [] : [6, 4]);
    ctx.beginPath();
    ctx.moveTo(cx, TOP);
    ctx.lineTo(cx, axisY);
    ctx.stroke();
    ctx.setLineDash([]);
    if (tag !== undefined) {
      const other = s.tags.find((o) => o !== tag)!;
      tagAt(ctx, look, tag, tagLeft(cx, Math.round(xp(other.x)) + 0.5, tag.letter === 'A', plotW), axisY - TAG_H - 2);
    }
  }
}

const TAG_W = 18;
const TAG_H = 16;

/** The left edge of a cursor's tag: centered on its line, and beside it where the other cursor's tag would cover it. */
function tagLeft(cx: number, other: number, first: boolean, plotW: number): number {
  const near = Math.abs(cx - other) < TAG_W + 2;
  const left = cx < other || (cx === other && first);
  const end = LEFT + plotW;
  if (near) return left ? Math.min(cx, end + RIGHT - TAG_W) - TAG_W : Math.min(cx, end + RIGHT - TAG_W);
  return Math.max(LEFT, Math.min(end - TAG_W, cx - TAG_W / 2));
}

/** A cursor's letter on a box: filled for the cursor moved, outlined for the other. */
function tagAt(ctx: CanvasRenderingContext2D, look: Look, g: Tag, x: number, y: number): void {
  ctx.fillStyle = g.moved ? look.cursor : look.surface;
  ctx.strokeStyle = look.cursor;
  ctx.lineWidth = 1;
  ctx.fillRect(x, y, TAG_W, TAG_H);
  ctx.strokeRect(x + 0.5, y + 0.5, TAG_W - 1, TAG_H - 1);
  ctx.fillStyle = g.moved ? look.surface : look.cursor;
  ctx.textAlign = 'center';
  ctx.font = '700 12px system-ui, sans-serif';
  ctx.fillText(g.letter, x + TAG_W / 2, y + TAG_H / 2 + 0.5);
  ctx.font = '12px system-ui, sans-serif';
}

/** One file's traces in one lane, and its dot at the cursor. */
function drawFile(ctx: CanvasRenderingContext2D, s: Scene, f: FileScene, values: Float32Array, k: number,
  y: (v: number) => number, plotW: number, width: number): void {
  const color = colorOf(s, f.index, k);
  const l = f.layout;
  const xp = (x: number): number => xPixel(x, s.win, width);
  ctx.strokeStyle = color;
  ctx.fillStyle = color;
  ctx.lineJoin = 'round';
  if (l.time) {
    ctx.lineWidth = s.compare ? fileWidth(f.index) : 2;
    ctx.setLineDash([...(s.compare ? PATTERNS[f.index]! : s.laneLook[k]!.dash)]);
    ctx.beginPath();
    let started = false;
    for (const c of f.figs?.lanes.get(f.fields[k]!)?.columns ?? traceColumns(f.data, values, s.win, plotW, f.threshold)) {
      const px = LEFT + c.px + 0.5;
      if (!started || c.gap) ctx.moveTo(px, y(c.first));
      else ctx.lineTo(px, y(c.first));
      if (c.max > c.min) {
        ctx.lineTo(px, y(c.min));
        ctx.lineTo(px, y(c.max));
      }
      ctx.lineTo(px, y(c.last));
      started = true;
    }
    ctx.stroke();
  } else {
    // log_link_step(): each row joins from its trace's last row with a value; a SERVO run's
    // reversal (ROW_TURN) joins from the last row drawn of either direction, so the two
    // directions meet at the turn and no line runs back across the plot.
    const from = new Int32Array(l.x.length);
    const lk = linkStart();
    for (let i = 0; i < l.x.length; i++) {
      const bits = l.bits !== null ? l.bits[i]! : l.trace[i]!;
      from[i] = linkStep(lk, i, bits, Number.isFinite(values[i]!) && Number.isFinite(l.x[i]!));
    }
    l.traces.forEach((tr, t) => {
      ctx.lineWidth = tr.thin ? 1 : s.compare ? fileWidth(f.index) : 2;
      // On one file LIMIT's later searches are dashed; in a comparison the pattern is the file's, and they are dimmed.
      ctx.globalAlpha = tr.thin || (s.compare && tr.dashed) ? 0.55 : 1;
      ctx.setLineDash(s.compare ? [...PATTERNS[f.index]!] : tr.dashed ? [6, 4] : []);
      if (tr.points) {
        for (let i = 0; i < l.x.length; i++) {
          if (l.trace[i] !== t || !Number.isFinite(values[i]!)) continue;
          ctx.beginPath();
          ctx.arc(xp(l.x[i]!), y(values[i]!), 4, 0, 2 * Math.PI);
          ctx.fill();
        }
        return;
      }
      ctx.beginPath();
      let alone = -1;
      let count = 0;
      let pen = -1;
      // Rows of one stroke in one pixel column draw their first point, their lowest and highest,
      // and their last: at most 4 lineTo calls a column, a spike of one row kept.
      let colPx = NaN;
      let colX = 0;
      let first = 0;
      let lo = 0;
      let hi = 0;
      let last = 0;
      const flush = (): void => {
        if (Number.isNaN(colPx)) return;
        if (hi > lo) {
          ctx.lineTo(colX, lo);
          ctx.lineTo(colX, hi);
        }
        if (last !== first || hi > lo) ctx.lineTo(colX, last);
        colPx = NaN;
      };
      for (let i = 0; i < l.x.length; i++) {
        if (l.trace[i] !== t || !Number.isFinite(values[i]!) || !Number.isFinite(l.x[i]!)) continue;
        alone = i;
        count++;
        const j = from[i]!;
        if (j < 0) {
          flush();
          pen = -1;
          continue;
        }
        // A segment wholly left or right of the window builds no path; the next one starts with a move.
        const xa = l.x[j]!;
        const xb = l.x[i]!;
        if ((xa < s.win.x0 && xb < s.win.x0) || (xa > s.win.x1 && xb > s.win.x1)) {
          flush();
          pen = -1;
          continue;
        }
        const px = xp(xb);
        const py = y(values[i]!);
        if (pen === j && Math.round(px) === colPx) {
          lo = Math.min(lo, py);
          hi = Math.max(hi, py);
          last = py;
          pen = i;
          continue;
        }
        flush();
        if (pen !== j) ctx.moveTo(xp(l.x[j]!), y(values[j]!));
        ctx.lineTo(px, py);
        colPx = Math.round(px);
        colX = px;
        first = py;
        lo = py;
        hi = py;
        last = py;
        pen = i;
      }
      flush();
      ctx.stroke();
      // A trace of one row is a point.
      if (count === 1 && from[alone]! < 0) {
        ctx.beginPath();
        ctx.arc(xp(l.x[alone]!), y(values[alone]!), 2.5, 0, 2 * Math.PI);
        ctx.fill();
      }
    });
    ctx.globalAlpha = 1;
    ctx.setLineDash([]);
    // RUDDER AUTO's STEPS: a row outside its tolerance in the warning colour, a write's tick under its point.
    for (let i = 0; i < l.x.length; i++) {
      if (l.trace[i] === TRACE_NONE || !Number.isFinite(values[i]!)) continue;
      const warn = l.warn !== null && l.warn[i] === 1;
      const tick = l.tick !== null && l.tick[i] === 1;
      if (!warn && !tick) continue;
      const px = xp(l.x[i]!);
      const py = y(values[i]!);
      if (warn) {
        ctx.fillStyle = s.look.warn;
        ctx.beginPath();
        ctx.arc(px, py, 3.5, 0, 2 * Math.PI);
        ctx.fill();
      }
      if (tick) {
        ctx.strokeStyle = color;
        ctx.lineWidth = 1;
        ctx.beginPath();
        ctx.moveTo(px, py + 5);
        ctx.lineTo(px, py + 10);
        ctx.stroke();
      }
    }
  }
  ctx.setLineDash([]);
  // A dot where each cursor meets the trace.
  for (const row of [f.other, f.cursor]) {
    const cv = row >= 0 ? values[row]! : NaN;
    if (!Number.isFinite(cv) || l.trace[row] === TRACE_NONE || (s.tags.length > 0 && f.data.held[f.fields[k]!]?.[row] === 1)) continue;
    ctx.fillStyle = color;
    ctx.strokeStyle = s.look.surface;
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(xp(l.x[row]!), y(cv), 4, 0, 2 * Math.PI);
    ctx.fill();
    ctx.stroke();
  }
}
