// The label of an element on the plan: its number and name, set in the
// pocket's bounding box.  The label is one line when it fits, else wrapped
// at spaces into 2 or 3 lines, and when the pocket is tall and narrow turned
// by -90 degrees (reading upwards).  It is never shortened: two elements
// whose names share a start would read alike.

/** Average glyph width as a share of the font size (system-ui, weight 600). */
const GLYPH = 0.6;
/** Line height as a share of the font size. */
const LINE = 1.15;
/** The share of the box the text may fill. */
const FILL = 0.9;
/** A candidate within this share of the best size is as good as the best; the more readable one wins. */
const NEAR = 0.8;

/**
 * The name of an element as it is drawn in its outline: the lines, the font size in the plan's
 * units and the rotation.
 */
export interface PlanLabel {
  /** The text lines, top to bottom as they read. */
  lines: string[];
  /** Font size in the plan's units. */
  size: number;
  /** 0 for horizontal text, -90 for text that reads upwards. */
  rot: 0 | -90;
}

/** The ways to cut the words into `k` runs of neighbours, each as its lines. */
function wraps(words: readonly string[], k: number): string[][] {
  if (k === 1) return [[words.join(' ')]];
  const out: string[][] = [];
  for (let i = 1; i <= words.length - (k - 1); i++) {
    for (const rest of wraps(words.slice(i), k - 1)) out.push([words.slice(0, i).join(' '), ...rest]);
  }
  return out;
}

/** The font size that sets `lines` into a box of w x h. */
const sizeFor = (lines: readonly string[], w: number, h: number): number => {
  const chars = Math.max(...lines.map((l) => l.length));
  return Math.min((FILL * w) / (GLYPH * chars), (FILL * h) / (LINE * lines.length));
};

/**
 * The label for an element whose pocket's bounding box is w x h.  `maxSize`
 * caps the font; `minSize` is the size the text keeps when the pocket is
 * too small for it, so that the name stays readable and overflows the
 * pocket.
 */
export function planLabel(number: number, name: string, w: number, h: number, maxSize: number, minSize: number): PlanLabel {
  const words = `${number} ${name}`.split(/\s+/).filter((x) => x !== '');
  const cands: { lines: string[]; size: number; rot: 0 | -90 }[] = [];
  // In reading preference: horizontal before turned, fewer lines before more.
  for (const rot of [0, -90] as const) {
    for (let k = 1; k <= Math.min(3, words.length); k++) {
      let best: { lines: string[]; size: number } | null = null;
      for (const lines of wraps(words, k)) {
        const size = rot === 0 ? sizeFor(lines, w, h) : sizeFor(lines, h, w);
        if (best === null || size > best.size) best = { lines, size };
      }
      if (best !== null) cands.push({ ...best, rot });
    }
  }
  const top = Math.max(...cands.map((c) => c.size));
  const goal = Math.min(top, maxSize) * NEAR;
  const pick = cands.find((c) => c.size >= goal) ?? cands[0] as (typeof cands)[number];
  return { lines: pick.lines, size: Math.max(minSize, Math.min(maxSize, pick.size)), rot: pick.rot };
}
