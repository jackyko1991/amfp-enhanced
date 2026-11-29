//! Python bindings for hpl-cjk-text, so the TC tooling uses the exact rules the exe uses.
//! Build: `pixi run develop-py`; tests: `pixi run test-py`.

use hpl_cjk_text as core;
use pyo3::prelude::*;
use std::collections::HashMap;

/// Port of the TC tooling's `insert_break_spaces` (same signature and defaults).
#[pyfunction]
#[pyo3(signature = (text, wide_space='\u{3000}', breaks=true, icon_pad=None))]
fn insert_break_spaces(text: &str, wide_space: char, breaks: bool, icon_pad: Option<HashMap<String, String>>) -> String {
    let opts = core::BreakSpaceOptions {
        wide_space,
        breaks,
        icon_pad: icon_pad.unwrap_or_else(core::default_icon_pad),
    };
    core::insert_break_spaces(text, &opts)
}

/// May a line break between `prev` and `next`? (the 2026 exe's wrap rule)
#[pyfunction]
fn break_allowed(prev: char, next: char) -> bool {
    core::break_allowed(prev, next)
}

#[pyfunction]
fn is_cjk(c: char) -> bool {
    core::is_cjk(c)
}

/// UTF-8 bytes -> (BMP-only text, invalid sequences, astral code points replaced).
#[pyfunction]
fn decode_utf8(data: &[u8]) -> (String, u32, u32) {
    let (units, stats) = core::decode_utf8_bmp(data);
    (String::from_utf16_lossy(&units), stats.invalid, stats.astral)
}

#[pymodule]
#[pyo3(name = "hpl_cjk_text")]
fn py_module(m: &Bound<'_, PyModule>) -> PyResult<()> {
    m.add_function(wrap_pyfunction!(insert_break_spaces, m)?)?;
    m.add_function(wrap_pyfunction!(break_allowed, m)?)?;
    m.add_function(wrap_pyfunction!(is_cjk, m)?)?;
    m.add_function(wrap_pyfunction!(decode_utf8, m)?)?;
    m.add("NO_LINE_START", core::NO_LINE_START.iter().collect::<String>())?;
    m.add("NO_LINE_END", core::NO_LINE_END.iter().collect::<String>())?;
    m.add("DEFAULT_ICON_PAD", core::default_icon_pad())?;
    m.add("ABI_VERSION", core::ffi::HPL_CJK_ABI_VERSION)?;
    Ok(())
}
