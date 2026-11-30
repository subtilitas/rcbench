// What a column belongs to, from its name: the rules of
// shared/logfile/log_fields.c (log_field_meta(), log_fields_find()).

import { FIELD_RULES, LOG_NAME_MAX } from '../gen/tables.ts';
import { cut, ieq, lowerAscii } from './numbers.ts';
import type { Analysis } from './csv.ts';

/** log_field_meta(): the group of a column name, "Other" when no rule matches. */
export function fieldMeta(name: string): { group: string; unit: string } {
  for (const [kind, pattern, group, unit] of FIELD_RULES) {
    let hit: boolean;
    switch (kind) {
      case 'EXACT': hit = name === pattern; break;
      case 'PREFIX': hit = name.startsWith(pattern); break;
      case 'PREFIX_CI': hit = lowerAscii(name).startsWith(lowerAscii(pattern)); break;
      default: hit = pattern.split('|').includes(name); break;
    }
    if (hit) return { group, unit };
  }
  return { group: 'Other', unit: '' };
}

/** The group a build gives a field: its rule's, else "Unit <unit>", else "Data". */
export function fieldGroup(name: string, unit: string): string {
  const meta = fieldMeta(name);
  if (meta.group !== 'Other') return cut(meta.group, LOG_NAME_MAX);
  if (unit !== '') return cut(`Unit ${unit}`, LOG_NAME_MAX);
  return 'Data';
}

/** log_fields_find(): the first column of that name, case folded; numeric skips the time axis and text columns. */
export function fieldsFind(an: Analysis, name: string, numeric: boolean): number {
  for (let c = 0; c < an.columns.length; c++) {
    if (numeric && (c === an.timeIndex || !an.columns[c]!.numeric)) continue;
    if (ieq(an.columns[c]!.name, name)) return c;
  }
  return -1;
}
