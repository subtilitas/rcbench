import { defineConfig } from 'vite';

// The page is served at /rcbench/inlay/ on the repository's GitHub Pages
// site, beside the configurator at /rcbench/, the flasher at /rcbench/flash/
// and the log viewer at /rcbench/logs/. `vite preview` serves the build
// under the same base, so the browser tests load the paths the deployed page
// loads. The build is one script and one style sheet with no dynamic import,
// so that tools/single.ts can write it into a single HTML file.
export default defineConfig({
  base: '/rcbench/inlay/',
  build: {
    outDir: 'dist',
    target: 'es2022',
    assetsInlineLimit: 0,
    modulePreload: false,
    cssCodeSplit: false,
  },
  preview: {
    port: 4176,
    strictPort: true,
  },
});
