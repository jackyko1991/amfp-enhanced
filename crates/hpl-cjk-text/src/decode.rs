//! UTF-8 to UTF-16 decoding restricted to the BMP (the engine's `wchar_t` is 16-bit and its
//! bitmap fonts look glyphs up per code unit).

/// What the decoder had to replace with U+FFFD.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct DecodeStats {
    /// Malformed UTF-8 sequences (each maximal invalid run counts once, as in
    /// `String::from_utf8_lossy`).
    pub invalid: u32,
    /// Valid code points above U+FFFF (never emitted as surrogate pairs).
    pub astral: u32,
}

const REPLACEMENT: u16 = 0xFFFD;

/// Decodes `bytes`; the result never contains surrogates and is never longer than the input.
pub fn decode_utf8_bmp(bytes: &[u8]) -> (Vec<u16>, DecodeStats) {
    let mut out = Vec::with_capacity(bytes.len());
    let mut stats = DecodeStats::default();
    for chunk in bytes.utf8_chunks() {
        for c in chunk.valid().chars() {
            let cp = c as u32;
            if cp > 0xFFFF {
                out.push(REPLACEMENT);
                stats.astral = stats.astral.saturating_add(1);
            } else {
                out.push(cp as u16);
            }
        }
        if !chunk.invalid().is_empty() {
            out.push(REPLACEMENT);
            stats.invalid = stats.invalid.saturating_add(1);
        }
    }
    (out, stats)
}
