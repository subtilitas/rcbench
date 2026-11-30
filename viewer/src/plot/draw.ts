// The graph on a canvas: one lane a column, all on the run's time axis,
// each lane on its own scale (small multiples: no lane shares a y axis
// with another).  A gap where rows are missing breaks every trace and is
// hatched; the cursor is a vertical line through every lane.

import type { Data } from '../reader/csv.ts';
import { shown } from '../reader/bytes.ts';
import { type Window, type WindowFigures, decimals, formatValue, gapRanges, scaleOf, ticks, traceColumns } from './view.ts';

export const LEFT = 72;
export const RIGHT = 12;
const TOP = 6;
const LANE_GAP = 10;
const AXIS = 30;

export interface Look {
  ink: string; muted: string; hair: string; surface: string; cursor: string; series: readonly string[];
}

export interface Scene {
  data: Data; shown: readonly number[]; win: Window; cursor: number; threshold: number;
  laneH: number; look: Look; gapText: string; xUnit: string;
  /** The window's figures for a plot width of width - LEFT - RIGHT; computed here when absent. */
  figs?: WindowFigures;
}

/** The canvas height a number of lanes needs, px. */
export const sceneHeight = (lanes: number, laneH: number): number => TOP + Math.max(1, lanes) * (laneH + LANE_GAP) + AXIS;

/** The plot's x pixel of value x, in CSS px. */
export const xPixel = (x: number, win: Window, width: number): number =>
  LEFT + ((x - win.x0) / (win.x1 - win.x0)) * (width - LEFT - RIGHT - 1);

/** The value of x pixel px, in CSS px. */
export const xValue = (px: number, win: Window, width: number): number =>
  win.x0 + ((px - LEFT) / (width - LEFT - RIGHT - 1)) * (win.x1 - win.x0);

export function draw(ctx: CanvasRenderingContext2D, width: number, s: Scene): void {
  const { data, win, look } = s;
  const height = sceneHeight(s.shown.length, s.laneH);
  const plotW = width - LEFT - RIGHT;
  ctx.clearRect(0, 0, width, height);
  ctx.fillStyle = look.surface;
  ctx.fillRect(0, 0, width, height);
  ctx.font = '12px system-ui, sans-serif';
  ctx.textBaseline = 'middle';

  const lanesBottom = TOP + s.shown.length * (s.laneH + LANE_GAP);
  // Where rows are missing: a hatch through every lane and its word.
  for (const g of s.figs?.gaps ?? gapRanges(data, win, s.threshold)) {
    const a = xPixel(g.x0, win, width);
    const b = Math.max(a + 2, xPixel(g.x1, win, width));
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

  s.shown.forEach((k, lane) => {
    const field = data.fields[k]!;
    const values = data.values[k]!;
    const top = TOP + lane * (s.laneH + LANE_GAP);
    const h = s.laneH;
    const { lo, hi } = scaleOf(field);
    // The top 22px hold the lane's name; the trace runs below them.
    const y = (v: number): number => top + h - 4 - ((v - lo) / (hi - lo)) * (h - 26);
    const color = look.series[k % look.series.length]!;
    // The lane's frame and its ticks.
    ctx.strokeStyle = look.hair;
    ctx.lineWidth = 1;
    ctx.strokeRect(LEFT + 0.5, top + 0.5, plotW - 1, h - 1);
    ctx.fillStyle = look.muted;
    ctx.textAlign = 'right';
    const ts = ticks(lo, hi, Math.max(2, Math.floor(h / 40)));
    const dec = decimals(hi - lo);
    for (const v of ts) {
      const py = Math.round(y(v)) + 0.5;
      ctx.beginPath();
      ctx.moveTo(LEFT, py);
      ctx.lineTo(LEFT + plotW - 1, py);
      ctx.globalAlpha = 0.5;
      ctx.stroke();
      ctx.globalAlpha = 1;
      ctx.fillText(v.toFixed(Math.max(0, dec - 1)), LEFT - 6, py);
    }
    // The trace: per pixel column the span of its rows, joined to the next.
    ctx.save();
    ctx.beginPath();
    ctx.rect(LEFT, top, plotW, h);
    ctx.clip();
    ctx.strokeStyle = color;
    ctx.lineWidth = 2;
    ctx.lineJoin = 'round';
    ctx.beginPath();
    let started = false;
    for (const c of s.figs?.lanes.get(k)?.columns ?? traceColumns(data, values, win, plotW, s.threshold)) {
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
    // A dot where the cursor meets the trace.
    const cv = values[s.cursor]!;
    if (Number.isFinite(cv)) {
      ctx.fillStyle = color;
      ctx.strokeStyle = look.surface;
      ctx.lineWidth = 2;
      ctx.beginPath();
      ctx.arc(xPixel(data.time[s.cursor]!, win, width), y(cv), 4, 0, 2 * Math.PI);
      ctx.fill();
      ctx.stroke();
    }
    ctx.restore();
    // The lane's name and the value at the cursor, in the text ink.
    ctx.fillStyle = color;
    ctx.fillRect(LEFT + 6, top + 7, 10, 10);
    ctx.fillStyle = look.ink;
    ctx.textAlign = 'left';
    const unit = shown(field.unit);
    const v = values[s.cursor]!;
    ctx.fillText(`${shown(field.name)}${unit !== '' ? ` (${unit === 'deg' ? '\u00b0' : unit})` : ''}   ${formatValue(v, unit, hi - lo)}`, LEFT + 22, top + 12);
  });

  // The x axis.
  ctx.fillStyle = look.muted;
  ctx.strokeStyle = look.hair;
  ctx.textAlign = 'center';
  const xs = ticks(win.x0, win.x1, Math.max(2, Math.floor(plotW / 110)));
  const xdec = decimals(win.x1 - win.x0);
  for (const v of xs) {
    const px = Math.round(xPixel(v, win, width)) + 0.5;
    ctx.beginPath();
    ctx.moveTo(px, lanesBottom - LANE_GAP);
    ctx.lineTo(px, lanesBottom - LANE_GAP + 5);
    ctx.stroke();
    ctx.fillText(`${v.toFixed(Math.max(0, xdec - 1))}${s.xUnit}`, px, lanesBottom - LANE_GAP + 16);
  }

  // The cursor through every lane.
  const cx = Math.round(xPixel(data.time[s.cursor]!, win, width)) + 0.5;
  if (cx >= LEFT && cx <= LEFT + plotW) {
    ctx.strokeStyle = look.cursor;
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(cx, TOP);
    ctx.lineTo(cx, lanesBottom - LANE_GAP);
    ctx.stroke();
  }
}
