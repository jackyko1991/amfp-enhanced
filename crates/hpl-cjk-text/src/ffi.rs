//! C ABI for the 32-bit game exe. Header: `include/hpl_cjk_text.h` (cbindgen, checked by
//! `tests/header.rs`). Rules: fixed-width types only, no panic crosses the boundary, Rust
//! never keeps caller pointers.

use crate::{break_allowed, decode_utf8_bmp, is_cjk};
use std::panic::{catch_unwind, AssertUnwindSafe};

/// Bumped whenever an exported signature or struct changes.
pub const HPL_CJK_ABI_VERSION: u32 = 1;

/// Success.
pub const HPL_CJK_OK: i32 = 0;
/// `dst_cap` was too small; `out.len` holds the length needed.
pub const HPL_CJK_BUFFER_TOO_SMALL: i32 = 1;
/// A required pointer was null.
pub const HPL_CJK_NULL_POINTER: i32 = -1;
/// Internal error (a caught panic).
pub const HPL_CJK_PANIC: i32 = -2;

/// Result of [`hpl_cjk_decode_utf8`].
#[repr(C)]
#[derive(Clone, Copy, Debug, Default)]
pub struct HplCjkDecodeResult {
    /// UTF-16 code units written (or needed, with `HPL_CJK_BUFFER_TOO_SMALL`).
    pub len: u32,
    /// Malformed UTF-8 sequences replaced with U+FFFD.
    pub invalid: u32,
    /// Code points above U+FFFF replaced with U+FFFD.
    pub astral: u32,
}

#[no_mangle]
pub extern "C" fn hpl_cjk_abi_version() -> u32 {
    HPL_CJK_ABI_VERSION
}

/// Decodes UTF-8 into BMP-only UTF-16. `dst_cap >= src_len` always suffices.
///
/// # Safety
/// `src` must point to `src_len` readable bytes (may be null when `src_len` is 0), `dst` to
/// `dst_cap` writable u16s (may be null when `dst_cap` is 0), and `out` to a writable result.
#[no_mangle]
pub unsafe extern "C" fn hpl_cjk_decode_utf8(
    src: *const u8,
    src_len: u32,
    dst: *mut u16,
    dst_cap: u32,
    out: *mut HplCjkDecodeResult,
) -> i32 {
    if out.is_null() || (src.is_null() && src_len > 0) || (dst.is_null() && dst_cap > 0) {
        return HPL_CJK_NULL_POINTER;
    }
    let bytes: &[u8] = if src_len == 0 { &[] } else { std::slice::from_raw_parts(src, src_len as usize) };
    let decoded = catch_unwind(AssertUnwindSafe(|| decode_utf8_bmp(bytes)));
    let Ok((units, stats)) = decoded else {
        return HPL_CJK_PANIC;
    };
    let result = HplCjkDecodeResult { len: units.len() as u32, invalid: stats.invalid, astral: stats.astral };
    *out = result;
    if units.len() > dst_cap as usize {
        return HPL_CJK_BUFFER_TOO_SMALL;
    }
    if !units.is_empty() {
        std::ptr::copy_nonoverlapping(units.as_ptr(), dst, units.len());
    }
    HPL_CJK_OK
}

fn to_char(unit: u32) -> Option<char> {
    char::from_u32(unit)
}

/// 1 if a line may break between UTF-16 code units `prev` and `next`, else 0.
#[no_mangle]
pub extern "C" fn hpl_cjk_break_allowed(prev: u32, next: u32) -> u32 {
    match (to_char(prev), to_char(next)) {
        (Some(a), Some(b)) => catch_unwind(|| break_allowed(a, b)).unwrap_or(false) as u32,
        _ => 0,
    }
}

/// 1 if `c` counts as CJK for line breaking, else 0.
#[no_mangle]
pub extern "C" fn hpl_cjk_is_cjk(c: u32) -> u32 {
    to_char(c).map(|ch| catch_unwind(|| is_cjk(ch)).unwrap_or(false)).unwrap_or(false) as u32
}
