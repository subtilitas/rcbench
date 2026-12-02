import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createRequire } from "node:module";

const require = createRequire(import.meta.url);
const dat = require("../dat.js");
const data = JSON.parse(readFileSync(new URL("../data/terms.json", import.meta.url), "utf8"));
const terms = [
  { id: "xt60", variants: ["Ix Teh sechzig", "Ix Teh sechs null"] },
  { id: "can", variants: ["Kän", "Zeh A En"] },
  { id: "ok", variants: ["Okay"] },
];

test("header, format and term count come first", () => {
  const lines = dat.build(terms, {}).split("\n");
  assert.equal(lines[0], dat.HEADER);
  assert.equal(lines[1], "format 1");
  assert.equal(lines[2], "terms 3");
});

test("a pick writes its 1-based number and its text", () => {
  const t = dat.build(terms, { xt60: { pick: 1 } });
  assert.match(t, /^xt60\t2\tIx Teh sechs null$/m);
});

test("own text wins over a pick", () => {
  const t = dat.build(terms, { can: { pick: 0, own: "  Kän-Bus " } });
  assert.match(t, /^can\town\tKän-Bus$/m);
});

test("nothing chosen writes a dash and an empty form", () => {
  assert.match(dat.build(terms, {}), /^ok\t-\t$/m);
});

test("a pick outside the variants counts as nothing chosen", () => {
  assert.match(dat.build(terms, { ok: { pick: 5 } }), /^ok\t-\t$/m);
  assert.match(dat.build(terms, { ok: { pick: -1 } }), /^ok\t-\t$/m);
});

test("tabs and line breaks in own text become single spaces", () => {
  assert.equal(dat.clean("a\tb\r\nc   d"), "a b c d");
  assert.equal(dat.clean(null), "");
  assert.match(dat.build(terms, { ok: { own: "O\tK" } }), /^ok\town\tO K$/m);
});

test("build and parse round-trip", () => {
  const picks = { xt60: { pick: 0 }, can: { own: "Kän" } };
  const back = dat.parse(dat.build(terms, picks));
  assert.equal(back.terms, 3);
  assert.deepEqual(back.picks.xt60, { pick: 0, own: "", spoken: "Ix Teh sechzig" });
  assert.deepEqual(back.picks.can, { pick: null, own: "Kän", spoken: "Kän" });
  assert.deepEqual(back.picks.ok, { pick: null, own: "", spoken: "" });
});

test("parse accepts CRLF line ends", () => {
  const back = dat.parse(dat.build(terms, { ok: { pick: 0 } }).replace(/\n/g, "\r\n"));
  assert.equal(back.picks.ok.pick, 0);
});

test("parse rejects foreign or broken files with the line number", () => {
  assert.throws(() => dat.parse("hello"), /line 1/);
  assert.throws(() => dat.parse(dat.HEADER + "\nformat 2\nterms 0\n"), /line 2/);
  assert.throws(() => dat.parse(dat.HEADER + "\nformat 1\nx\n"), /line 3/);
  assert.throws(() => dat.parse(dat.HEADER + "\nformat 1\nterms 1\nok\t1\n"), /line 4: 3 fields/);
  assert.throws(() => dat.parse(dat.HEADER + "\nformat 1\nterms 1\nok\tx\tOkay\n"), /line 4: choice/);
  assert.throws(() => dat.parse(dat.HEADER + "\nformat 1\nterms 1\nok\t0\tOkay\n"), /line 4: choice/);
});

test("parse rejects a file with fewer term lines than declared", () => {
  const cut = dat.build(terms, {}).split("\n").slice(0, 5).join("\n") + "\n";
  assert.throws(() => dat.parse(cut), /line 3: 3 terms declared, 2 found/);
});

test("chosen counts picks and own texts", () => {
  assert.equal(dat.chosen(terms, { xt60: { pick: 0 }, can: { own: " " }, ok: { own: "O K" } }), 2);
  assert.equal(dat.chosen(terms, undefined), 0);
});

test("terms.json: format 1, unique ids, at least one variant, an example line", () => {
  assert.equal(data.format, 1);
  const ids = data.terms.map((t) => t.id);
  assert.equal(new Set(ids).size, ids.length);
  for (const t of data.terms) {
    assert.match(t.id, /^[a-z0-9]+$/);
    assert.ok(t.variants.length >= 1, t.id);
    assert.ok(t.example.length > 0, t.id);
    for (const v of t.variants) assert.equal(dat.clean(v), v, t.id);
  }
});

test("every term of terms.json round-trips with every variant", () => {
  for (const t of data.terms) {
    t.variants.forEach((v, i) => {
      const back = dat.parse(dat.build(data.terms, { [t.id]: { pick: i } }));
      assert.equal(back.picks[t.id].spoken, v);
    });
  }
});
