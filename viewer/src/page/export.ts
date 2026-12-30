// SAVE PNG: the graph as it stands (lanes, window, cursors, markers) drawn
// again at 1280px wide on the page's theme, with the summary and a line a
// file above it (number, colour and line pattern, name, file) and, with two
// cursors, their line and figures below it, saved as a PNG file.  The file is made in the browser; nothing is uploaded.

import { shown } from '../reader/bytes.ts';
import { type Look, PATTERNS, type Scene, draw, fileWidth, sceneHeight } from '../plot/draw.ts';
import type { Run } from '../runs.ts';
import { legendName } from './legend.ts';
import type { PairModel, PairTable } from './pair.ts';

/** The PNG file's width, px. */
export const PNG_WIDTH = 1280;
const HEAD_TOP = 12;
const LINE = 22;

/** The lines a table of the cursors takes: its caption, its head and its rows; a line between tables. */
const tableLines = (m: PairTable | null): number => (m === null ? 0 : m.lines.length + 3);

/** The PNG file's height, px, for a scene, a number of files and what two cursors show. */
export const pngHeight = (s: Scene, files: number, pair: PairModel | null = null): number =>
  HEAD_TOP + LINE + files * LINE + 8 + sceneHeight(s.lanes.length, s.laneH, s.compare)
  + (pair === null ? 0 : LINE * (1 + tableLines(pair.values) + tableLines(pair.power) + pair.notes.length) + 8);

/** Writes one table of the cursors from y on: the first column 280px, the others over the rest; the y below it. */
function writeTable(ctx: CanvasRenderingContext2D, m: PairTable, y: number, look: Look): number {
  const right = (c: number): number => 280 + ((PNG_WIDTH - 296) * c) / (m.head.length - 1);
  const line = (cells: readonly string[], at: number, head: boolean): void => {
    cells.forEach((text, c) => {
      ctx.fillStyle = head || m.off.includes(c) ? look.muted : look.ink;
      ctx.textAlign = c === 0 ? 'left' : 'right';
      ctx.fillText(text, c === 0 ? 16 : right(c), at + LINE / 2, c === 0 ? 270 : undefined);
    });
  };
  ctx.fillStyle = look.ink;
  ctx.textAlign = 'left';
  ctx.fillText(m.cap, 16, y + LINE / 2);
  line(m.head, y + LINE, true);
  m.lines.forEach((l, k) => line([l.name, ...l.cells], y + LINE * (k + 2), false));
  return y + LINE * tableLines(m);
}

/** Draw the export on a canvas of PNG_WIDTH x pngHeight(). */
export function exportCanvas(s: Scene, pair: PairModel | null, title: string, runs: readonly Run[], look: Look): HTMLCanvasElement {
  const c = document.createElement('canvas');
  c.width = PNG_WIDTH;
  c.height = pngHeight(s, runs.length, pair);
  const ctx = c.getContext('2d');
  if (ctx === null) return c;
  ctx.fillStyle = look.surface;
  ctx.fillRect(0, 0, c.width, c.height);
  ctx.textBaseline = 'middle';
  ctx.textAlign = 'left';
  ctx.fillStyle = look.ink;
  ctx.font = '600 15px ui-monospace, Consolas, monospace';
  ctx.fillText(title, 16, HEAD_TOP + LINE / 2);
  ctx.font = '14px system-ui, sans-serif';
  runs.forEach((r, k) => {
    const y = HEAD_TOP + LINE * (k + 1) + LINE / 2;
    const color = s.compare ? look.files[k]! : look.ink;
    ctx.fillStyle = color;
    ctx.fillText(String(k + 1), 16, y);
    ctx.strokeStyle = color;
    ctx.lineWidth = fileWidth(k);
    ctx.setLineDash(s.compare ? [...PATTERNS[k]!] : []);
    ctx.beginPath();
    ctx.moveTo(32, y);
    ctx.lineTo(64, y);
    ctx.stroke();
    ctx.setLineDash([]);
    ctx.globalAlpha = r.visible ? 1 : 0.45;
    ctx.fillText(`${legendName(r)}   ${shown(r.name)}`, 74, y);
    ctx.globalAlpha = 1;
  });
  ctx.save();
  ctx.translate(0, HEAD_TOP + LINE * (runs.length + 1) + 8);
  draw(ctx, PNG_WIDTH, s);
  ctx.restore();
  if (pair !== null) {
    let y = pngHeight(s, runs.length);
    ctx.textBaseline = 'middle';
    ctx.textAlign = 'left';
    ctx.fillStyle = look.ink;
    ctx.font = '14px ui-monospace, Consolas, monospace';
    ctx.fillText(pair.line, 16, y + LINE / 2);
    y += LINE;
    ctx.font = '14px system-ui, sans-serif';
    y = writeTable(ctx, pair.values, y, look);
    if (pair.power !== null) y = writeTable(ctx, pair.power, y, look);
    ctx.fillStyle = look.muted;
    ctx.textAlign = 'left';
    pair.notes.forEach((n, k) => ctx.fillText(n, 16, y + LINE * k + LINE / 2, PNG_WIDTH - 32));
  }
  return c;
}

/** Save the export as a PNG file named name. */
export function exportPng(s: Scene, pair: PairModel | null, title: string, runs: readonly Run[], look: Look, name: string): void {
  const c = exportCanvas(s, pair, title, runs, look);
  c.toBlob((blob) => {
    if (blob === null) return;
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = name;
    document.body.append(a);
    a.click();
    a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 10_000);
  }, 'image/png');
}
