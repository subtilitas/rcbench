// The shared color tokens: both themes define the same set, the text colors read at 4.5:1, and no app defines a token again.

import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

const read = (path: string): string => readFileSync(new URL(path, import.meta.url), 'utf8');
const TOKENS = read('../tokens.css');
const APPS = ['configurator', 'flasher', 'viewer', 'inlay'];

/** The custom properties of the first `:root` block (light) and of the one in the dark media query. */
function themes(css: string): { light: Map<string, string>; dark: Map<string, string> } {
  const grab = (block: string): Map<string, string> => new Map([...block.matchAll(/(--[\w-]+):\s*([^;]+);/g)].map((m) => [m[1] as string, (m[2] as string).trim()]));
  const dark = css.indexOf('@media (prefers-color-scheme: dark)');
  return { light: grab(css.slice(0, dark)), dark: grab(css.slice(dark)) };
}

/** `css` without its `@media print { ... }` blocks: a page may set the tokens again for the printer. */
function withoutPrint(css: string): string {
  let out = css;
  for (let at = out.indexOf('@media print {'); at >= 0; at = out.indexOf('@media print {')) {
    let depth = 0;
    let end = at;
    for (; end < out.length; end += 1) {
      if (out[end] === '{') depth += 1;
      else if (out[end] === '}' && --depth === 0) break;
    }
    out = out.slice(0, at) + out.slice(end + 1);
  }
  return out;
}

/** The relative luminance of a `#rrggbb` colour (WCAG 2). */
function luminance(hex: string): number {
  const [r, g, b] = [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255).map((c) => (c <= 0.03928 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4));
  return 0.2126 * (r as number) + 0.7152 * (g as number) + 0.0722 * (b as number);
}

/** The contrast ratio of two `#rrggbb` colours. */
function contrast(a: string, b: string): number {
  const [hi, lo] = [luminance(a), luminance(b)].sort((x, y) => y - x);
  return ((hi as number) + 0.05) / ((lo as number) + 0.05);
}

test('both themes define the same tokens', () => {
  const { light, dark } = themes(TOKENS);
  assert.deepEqual([...dark.keys()].filter((k) => k !== 'color-scheme').sort(), [...light.keys()].filter((k) => k !== 'color-scheme').sort());
  assert.ok(light.size >= 16);
});

test('text and status colours read at 4.5:1 or more on the surface and the page background', () => {
  const { light, dark } = themes(TOKENS);
  for (const [name, theme] of [['light', light], ['dark', dark]] as const) {
    for (const ground of ['--surface', '--bg']) {
      for (const ink of ['--ink', '--muted', '--accent', '--danger', '--ok', '--warn', '--note']) {
        const ratio = contrast(theme.get(ink) as string, theme.get(ground) as string);
        assert.ok(ratio >= 4.5, `${name} ${ink} on ${ground}: ${ratio.toFixed(2)}`);
      }
    }
    assert.ok(contrast(theme.get('--on-accent') as string, theme.get('--accent') as string) >= 4.5, `${name} on-accent`);
    for (const [ink, ground] of [['--danger', '--danger-bg'], ['--ok', '--ok-bg'], ['--warn', '--warn-bg'], ['--note', '--note-bg']]) {
      const ratio = contrast(theme.get(ink as string) as string, theme.get(ground as string) as string);
      assert.ok(ratio >= 4.5, `${name} ${ink} on ${ground}: ${ratio.toFixed(2)}`);
    }
  }
});

test('the tokens are the colours of the panel', () => {
  const { light, dark } = themes(TOKENS);
  const table = read('../../../shared/theme/ui_theme.c');
  for (const [name, theme] of [['LIGHT', light], ['DARK', dark]] as const) {
    const at = table.indexOf(`[UI_THEME_${name}]`);
    for (const [token, role] of [['--bg', 'BG'], ['--surface', 'PANEL'], ['--ink', 'TEXT'], ['--accent', 'ACCENT'], ['--ok', 'OK'], ['--danger', 'DANGER'], ['--warn', 'WARN']] as const) {
      const rgb = /\{\s*(\d+),\s*(\d+),\s*(\d+)/.exec(table.slice(table.indexOf(`[UI_C_${role}]`, at)));
      const hex = '#' + [1, 2, 3].map((i) => Number(rgb?.[i]).toString(16).padStart(2, '0')).join('');
      assert.equal(theme.get(token), hex, `${name} ${token}`);
    }
  }
});

test('no app defines a shared token again, and each app imports the shared shell', () => {
  const shared = new Set([...themes(TOKENS).light.keys()]);
  for (const app of APPS) {
    const css = read(`../../../${app}/src/style.css`);
    assert.match(css, /@import '\.\.\/\.\.\/web\/shared\/shell\.css';/, app);
    const own = themes(withoutPrint(css));
    for (const name of [...own.light.keys(), ...own.dark.keys()]) {
      assert.ok(!shared.has(name) || name === 'color-scheme', `${app} defines ${name}`);
    }
  }
});

test('the inlay creator has the shared series colours, the log viewer the quantities of the panel', () => {
  const series = themes(read('../series.css'));
  assert.equal(series.light.size, 8);
  assert.equal(series.dark.size, 8);
  assert.match(read('../../../inlay/src/style.css'), /@import '\.\.\/\.\.\/web\/shared\/series\.css';/);
  const own = themes(withoutPrint(read('../../../inlay/src/style.css')));
  for (const name of series.light.keys()) assert.ok(!own.light.has(name), `inlay defines ${name}`);
  assert.doesNotMatch(read('../../../viewer/src/style.css'), /series\.css|--s[1-8]/);
});
