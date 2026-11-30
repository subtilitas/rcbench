// The reader works on byte strings: one character a byte of the file, so
// every length and cut is the C reader's, in bytes.  Text shown on the page
// is decoded from UTF-8 back to characters.

/**
 * A file's bytes as a byte string.  The browser's latin1 decoder is
 * windows-1252, which maps 0x80 to 0x9F elsewhere; a file without those
 * bytes is decoded by it, any other byte by byte.
 */
export function byteString(bytes: Uint8Array): string {
  if (!bytes.some((b) => b >= 0x80 && b <= 0x9f)) return new TextDecoder('latin1').decode(bytes);
  let out = '';
  for (let i = 0; i < bytes.length; i += 0x8000) {
    out += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  }
  return out;
}

/** A byte string read as UTF-8; a byte that is no UTF-8 shows as U+FFFD. */
export function shown(s: string): string {
  const bytes = new Uint8Array(s.length);
  for (let i = 0; i < s.length; i++) bytes[i] = s.charCodeAt(i) & 0xff;
  return new TextDecoder('utf-8').decode(bytes);
}
