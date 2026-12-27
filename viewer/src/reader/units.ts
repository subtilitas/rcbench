// The units a figure or an axis takes a column in, and each one's factor:
// the tables of shared/logfile/log_fig_read.c (k_amp, k_volt, k_us, k_ms,
// k_deg).  Units are byte strings, as the reader reads a file.

/** A unit as written (a byte string) and what one of it is in the figure's unit. */
export type Units = readonly (readonly [string, number])[];
const MU = '\u00c2\u00b5';
const GREEK_MU = '\u00ce\u00bc';
/** The units of a current and their factors to A. */
export const AMP: Units = [['', 1], ['A', 1], ['mA', 1e-3], ['uA', 1e-6], [`${MU}A`, 1e-6], [`${GREEK_MU}A`, 1e-6]];
/** The units of a voltage and their factors to V. */
export const VOLT: Units = [['', 1], ['V', 1], ['mV', 1e-3], ['kV', 1e3]];
/** The units of a pulse width and their factors to us. */
export const US: Units = [['', 1], ['us', 1], [`${MU}s`, 1], [`${GREEK_MU}s`, 1], ['ms', 1e3]];
/** The units of a time and their factors to ms. */
export const MS: Units = [['', 1], ['ms', 1], ['s', 1e3], ['us', 1e-3], [`${MU}s`, 1e-3], [`${GREEK_MU}s`, 1e-3]];
/** The units of an angle and their factors to degrees. */
export const DEG: Units = [['', 1], ['deg', 1], ['\u00c2\u00b0', 1]];

/** The factor of unit u in a table; null for a unit the table does not list. */
export function unitFactor(u: string, units: Units): number | null {
  for (const [name, k] of units) if (u === name) return k;
  return null;
}
