/**
 * german.dat: the speaker's chosen spoken forms for the special terms of the German narration.
 *
 * Format 1, UTF-8 text, LF line ends:
 *   line 1  "# rcbench-sprechtext german.dat"
 *   line 2  "format 1"
 *   line 3  "terms <number of terms in data/terms.json>"
 *   then one line per term: <id> TAB <variant number, 1-based, or "own" or "-"> TAB <spoken form>
 * The spoken form is the chosen variant's text, the speaker's own text, or empty when nothing is chosen.
 * Tabs and line breaks inside a spoken form are written as single spaces.
 */
(function (root, factory) {
  const api = factory();
  if (typeof module === "object" && module.exports) module.exports = api;
  else root.GermanDat = api;
})(typeof self !== "undefined" ? self : this, function () {
  const HEADER = "# rcbench-sprechtext german.dat";
  const FORMAT = 1;

  /** Collapse tabs, line breaks and repeated spaces to single spaces, trim the ends. */
  function clean(text) {
    return String(text == null ? "" : text).replace(/[\t\r\n]+/g, " ").replace(/ {2,}/g, " ").trim();
  }

  /**
   * Build the file text.
   * @param terms  array of {id, variants: string[]} in file order
   * @param picks  object id -> {pick: 0-based variant index or null, own: string}; own text wins over pick
   * @returns the german.dat text, ending with a line break
   */
  function build(terms, picks) {
    const lines = [HEADER, "format " + FORMAT, "terms " + terms.length];
    for (const t of terms) {
      const p = (picks && picks[t.id]) || {};
      const own = clean(p.own);
      let choice = "-";
      let spoken = "";
      if (own) {
        choice = "own";
        spoken = own;
      } else if (Number.isInteger(p.pick) && p.pick >= 0 && p.pick < t.variants.length) {
        choice = String(p.pick + 1);
        spoken = clean(t.variants[p.pick]);
      }
      lines.push([t.id, choice, spoken].join("\t"));
    }
    return lines.join("\n") + "\n";
  }

  /**
   * Read a german.dat text back.
   * @returns {format, terms, picks: object id -> {pick: 0-based index or null, own: string, spoken: string}}
   * @throws Error with a message naming the line when the text is not a german.dat of format 1
   */
  function parse(text) {
    const lines = String(text).replace(/\r\n/g, "\n").split("\n");
    if (lines[0] !== HEADER) throw new Error("line 1: not a german.dat file");
    const fm = /^format (\d+)$/.exec(lines[1] || "");
    if (!fm || Number(fm[1]) !== FORMAT) throw new Error("line 2: format " + FORMAT + " expected");
    const tm = /^terms (\d+)$/.exec(lines[2] || "");
    if (!tm) throw new Error("line 3: term count expected");
    const picks = {};
    for (let i = 3; i < lines.length; i++) {
      if (lines[i] === "") continue;
      const parts = lines[i].split("\t");
      if (parts.length !== 3) throw new Error("line " + (i + 1) + ": 3 fields expected");
      const [id, choice, spoken] = parts;
      if (choice === "own") picks[id] = { pick: null, own: spoken, spoken };
      else if (choice === "-") picks[id] = { pick: null, own: "", spoken: "" };
      else if (/^\d+$/.test(choice) && Number(choice) >= 1) picks[id] = { pick: Number(choice) - 1, own: "", spoken };
      else throw new Error("line " + (i + 1) + ": choice must be a number, own or -");
    }
    const found = Object.keys(picks).length;
    if (found !== Number(tm[1])) throw new Error("line 3: " + tm[1] + " terms declared, " + found + " found");
    return { format: FORMAT, terms: Number(tm[1]), picks };
  }

  /** Number of terms with a pick or own text. */
  function chosen(terms, picks) {
    return terms.filter((t) => {
      const p = (picks && picks[t.id]) || {};
      return clean(p.own) !== "" || Number.isInteger(p.pick);
    }).length;
  }

  return { HEADER, FORMAT, clean, build, parse, chosen };
});
