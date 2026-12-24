import { defineConfig } from 'vite';
import { panelWords } from './tools/panel-words.ts';

// The page is a GitHub Pages project site, served at /rcbench/. `vite preview`
// serves the build under the same base, so the smoke test loads the paths the
// deployed page loads.
export default defineConfig({
  base: '/rcbench/',
  plugins: [panelWords],
  build: {
    outDir: 'dist',
    target: 'es2022',
    assetsInlineLimit: 0,
    // index.html holds no modulepreload link, so the entry needs no polyfill for one.
    modulePreload: false,
  },
  preview: {
    port: 4173,
    strictPort: true,
  },
});
