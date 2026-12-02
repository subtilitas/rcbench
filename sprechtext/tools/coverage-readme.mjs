// Line coverage of dat.js from Node's built-in test coverage, written into README.md between the coverage markers.
// Usage: node tools/coverage-readme.mjs          rewrite the README line
//        node tools/coverage-readme.mjs --check  exit 1 when the README line differs from the measured value
import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";

const LCOV = "build/lcov.info";
mkdirSync("build", { recursive: true });
execFileSync(process.execPath, ["--test", "--experimental-test-coverage", "--test-reporter=lcov",
  `--test-reporter-destination=${LCOV}`, "test/*.test.mjs"], { stdio: "inherit" });

let found = 0, hit = 0, file = "";
for (const line of readFileSync(LCOV, "utf8").split("\n")) {
  if (line.startsWith("SF:")) file = line.slice(3);
  else if (file.endsWith("dat.js") && line.startsWith("LF:")) found += Number(line.slice(3));
  else if (file.endsWith("dat.js") && line.startsWith("LH:")) hit += Number(line.slice(3));
}
if (!found) { console.error("no coverage data for dat.js"); process.exit(1); }
const pct = Math.floor((1000 * hit) / found) / 10;
const want = `<!-- coverage -->Line coverage of \`dat.js\`: ${pct} % (${hit} of ${found} lines).<!-- /coverage -->`;
const readme = readFileSync("README.md", "utf8");
const now = /<!-- coverage -->.*<!-- \/coverage -->/.exec(readme);
if (!now) { console.error("README.md has no coverage markers"); process.exit(1); }
if (process.argv.includes("--check")) {
  if (now[0] !== want) { console.error(`README coverage line is stale:\n  is:   ${now[0]}\n  want: ${want}`); process.exit(1); }
  console.log("README coverage line is current:", pct, "%");
} else {
  writeFileSync("README.md", readme.replace(now[0], want));
  console.log("README coverage line set to", pct, "%");
}
