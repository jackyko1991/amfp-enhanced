//! UTF-8 decoding and CJK line breaking (避頭尾) shared by the AMFP-2026 exe (C ABI, see
//! `ffi`) and the Traditional Chinese translation tooling (PyO3, crate `hpl-cjk-text-py`).
//!
//! Two consumers, one set of rules:
//! - the **2026 exe** asks [`break_allowed`] for every pair of characters while wrapping;
//! - the **stock-exe TC build** cannot change the engine, so [`insert_break_spaces`] inserts
//!   U+0020 wherever a break is allowed (the stock engine only breaks at U+0020).
//!
//! The rules mirror `scripts/common.py` of the TC tooling; `tests/tc_parity.rs` carries its
//! test table.

pub mod breakspace;
pub mod decode;
pub mod ffi;
pub mod rules;

pub use breakspace::{default_icon_pad, insert_break_spaces, BreakSpaceOptions};
pub use decode::{decode_utf8_bmp, DecodeStats};
pub use rules::{break_allowed, is_cjk, NO_LINE_END, NO_LINE_START};
