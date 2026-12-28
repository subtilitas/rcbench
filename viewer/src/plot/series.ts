// What a series is drawn in: the colour of its quantity, as on the panel
// (log_series.c), a measured position apart from the one commanded.  The
// command is dashed, the measurement solid.

import { MEASURED, REST_ROLES, SERIES_COLORS, UNIT_ROLES } from '../gen/tables.ts';

/** A lane's line on one file. */
export interface LaneLook { color: string; dash: readonly number[] }

/** A command's line, px on and off. */
export const COMMAND_DASH: readonly number[] = [8, 4];

/** The colour role of the column of a name and a unit, as the file has them; `place` counts for a quantity without one. */
export function seriesRole(name: string, unit: string, place: number): string {
  const role = Object.hasOwn(UNIT_ROLES, unit) ? UNIT_ROLES[unit]! : REST_ROLES[place % REST_ROLES.length]!;
  return role === 'ACCENT' && MEASURED.includes(name.toLowerCase()) ? 'MEASURED' : role;
}

/** The line of a column in a theme. */
export function laneLook(field: { name: string; unit: string; column: number }, dark: boolean): LaneLook {
  const role = seriesRole(field.name, field.unit, field.column);
  return { color: SERIES_COLORS[dark ? 'dark' : 'light'][role]!, dash: role === 'ACCENT' ? COMMAND_DASH : [] };
}
