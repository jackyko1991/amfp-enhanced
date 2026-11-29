//! The C ABI as the 32-bit exe sees it: layout, status codes, buffer handling.

use hpl_cjk_text::ffi::*;
use std::mem::{align_of, size_of};
use std::ptr;

#[test]
fn abi_version() {
    assert_eq!(hpl_cjk_abi_version(), HPL_CJK_ABI_VERSION);
    assert_eq!(HPL_CJK_ABI_VERSION, 1);
}

#[test]
fn decode_result_layout_is_identical_on_i686_and_x86_64() {
    assert_eq!(size_of::<HplCjkDecodeResult>(), 12);
    assert_eq!(align_of::<HplCjkDecodeResult>(), 4);
}

#[test]
fn decode_into_caller_buffer() {
    let src = "豬a\u{20000}".as_bytes();
    let mut dst = [0u16; 16];
    let mut out = HplCjkDecodeResult::default();
    let rc = unsafe { hpl_cjk_decode_utf8(src.as_ptr(), src.len() as u32, dst.as_mut_ptr(), dst.len() as u32, &mut out) };
    assert_eq!(rc, HPL_CJK_OK);
    assert_eq!(out.len, 3);
    assert_eq!(&dst[..3], &[0x8C6C, b'a' as u16, 0xFFFD]);
    assert_eq!((out.invalid, out.astral), (0, 1));
}

#[test]
fn decode_reports_needed_length_when_buffer_too_small() {
    let src = "你好嗎".as_bytes();
    let mut dst = [0u16; 2];
    let mut out = HplCjkDecodeResult::default();
    let rc = unsafe { hpl_cjk_decode_utf8(src.as_ptr(), src.len() as u32, dst.as_mut_ptr(), dst.len() as u32, &mut out) };
    assert_eq!(rc, HPL_CJK_BUFFER_TOO_SMALL);
    assert_eq!(out.len, 3);
}

#[test]
fn decode_rejects_null_pointers_but_accepts_empty_input() {
    let mut out = HplCjkDecodeResult::default();
    let mut dst = [0u16; 1];
    let rc = unsafe { hpl_cjk_decode_utf8(ptr::null(), 4, dst.as_mut_ptr(), 1, &mut out) };
    assert_eq!(rc, HPL_CJK_NULL_POINTER);
    let rc = unsafe { hpl_cjk_decode_utf8(b"x".as_ptr(), 1, dst.as_mut_ptr(), 1, ptr::null_mut()) };
    assert_eq!(rc, HPL_CJK_NULL_POINTER);
    let rc = unsafe { hpl_cjk_decode_utf8(ptr::null(), 0, ptr::null_mut(), 0, &mut out) };
    assert_eq!(rc, HPL_CJK_OK);
    assert_eq!(out.len, 0);
}

#[test]
fn break_and_cjk_queries_take_utf16_units() {
    assert_eq!(hpl_cjk_break_allowed('你' as u32, '好' as u32), 1);
    assert_eq!(hpl_cjk_break_allowed('你' as u32, '，' as u32), 0);
    assert_eq!(hpl_cjk_break_allowed(' ' as u32, 'a' as u32), 1);
    assert_eq!(hpl_cjk_is_cjk('豬' as u32), 1);
    assert_eq!(hpl_cjk_is_cjk('a' as u32), 0);
    // surrogates and out-of-range values are simply "not CJK, no break"
    assert_eq!(hpl_cjk_is_cjk(0xD800), 0);
    assert_eq!(hpl_cjk_break_allowed(0xD800, 0xDC00), 0);
    assert_eq!(hpl_cjk_break_allowed(0x110000, '好' as u32), 0);
}
