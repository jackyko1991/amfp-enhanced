//! Proof of concept: Rust staticlib with a C ABI, linked into 32-bit MSVC C++.
//! Rules: no panic crosses FFI (catch_unwind); Rust-allocated strings are freed
//! only by `amfp_string_free`; input strings are borrowed (ptr+len, UTF-8).
use std::ffi::{c_char, CString};
use std::panic::catch_unwind;

/// Pure logic (unit-testable without the engine): count Unicode scalar values
/// and CJK ideographs in a UTF-8 buffer.
pub fn count_chars(s: &str) -> (usize, usize) {
    let total = s.chars().count();
    let cjk = s.chars().filter(|c| ('\u{4E00}'..='\u{9FFF}').contains(c)).count();
    (total, cjk)
}

#[no_mangle]
pub extern "C" fn amfp_abi_version() -> u32 { 1 }

/// Returns a newly allocated NUL-terminated UTF-8 string, or NULL on error.
/// Caller must release it with `amfp_string_free`.
#[no_mangle]
pub extern "C" fn amfp_describe_utf8(ptr: *const u8, len: usize) -> *mut c_char {
    catch_unwind(|| {
        if ptr.is_null() { return std::ptr::null_mut(); }
        let bytes = unsafe { std::slice::from_raw_parts(ptr, len) };
        let Ok(s) = std::str::from_utf8(bytes) else { return std::ptr::null_mut() };
        let (total, cjk) = count_chars(s);
        CString::new(format!("hello from Rust: {total} chars, {cjk} CJK"))
            .map(CString::into_raw).unwrap_or(std::ptr::null_mut())
    }).unwrap_or(std::ptr::null_mut())
}

#[no_mangle]
pub extern "C" fn amfp_string_free(p: *mut c_char) {
    if !p.is_null() { let _ = catch_unwind(|| unsafe { drop(CString::from_raw(p)) }); }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn counts_cjk() { assert_eq!(count_chars("豬機器 ok"), (6, 3)); }
}
