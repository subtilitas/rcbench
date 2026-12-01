// SAVE PNG: the graph as it stands (lanes, window, cursor, markers) drawn
// again at 1280px wide on the page's theme, with the summary and a line a
// file above it (number, colour and line pattern, name, file), saved as a
// PNG file.  The file is made in the browser; nothing is uploaded.

import { shown } from '../reader/bytes.ts';
import { type Look, PATTERNS, type Scene, draw, fileWidth, sceneHeight } from '../plot/draw.ts';
import type { Run } from '../runs.ts';
import { legendName } from './legend.ts';

/** The PNG file's width, px. */
export const PNG_WIDTH = 1280;
const HEAD_TOP = 12;
const LINE = 22;

/** The PNG file's height, px, for a scene and a number of files. */
export const pngHeight = (s: Scene, files: number): number =>
  HEAD_TOP + LINE + files * LINE + 8 + sceneHeight(s.lanes.length, s.laneH, s.compare);

/** Draw the export on a canvas of PNG_WIDTH x pngHeight(). */
export function exportCanvas(s: Scene, title: string, runs: readonly Run[], look: Look): HTMLCanvasElement {
  const c = document.createElement('canvas');
  c.width = PNG_WIDTH;
  c.height = pngHeight(s, runs.length);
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
  return c;
}

/** Save the export as a PNG file named name. */
export function exportPng(s: Scene, title: string, runs: readonly Run[], look: Look, name: string): void {
  const c = exportCanvas(s, title, runs, look);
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
