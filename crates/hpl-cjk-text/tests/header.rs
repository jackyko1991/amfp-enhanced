//! The committed C header must equal what cbindgen generates from `src/ffi.rs`.
//! Regenerate with: `UPDATE_HEADER=1 cargo test -p hpl-cjk-text --test header`.

use std::path::PathBuf;

#[test]
fn committed_header_is_up_to_date() {
    let crate_dir = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let config = cbindgen::Config::from_file(crate_dir.join("cbindgen.toml")).expect("cbindgen.toml");
    let mut generated = Vec::new();
    cbindgen::Builder::new()
        .with_crate(&crate_dir)
        .with_config(config)
        .generate()
        .expect("cbindgen failed")
        .write(&mut generated);
    let generated = String::from_utf8(generated).unwrap().replace("\r\n", "\n");

    let path = crate_dir.join("include").join("hpl_cjk_text.h");
    if std::env::var_os("UPDATE_HEADER").is_some() {
        std::fs::write(&path, &generated).unwrap();
    }
    let committed = std::fs::read_to_string(&path).unwrap_or_default().replace("\r\n", "\n");
    assert!(committed == generated, "include/hpl_cjk_text.h is stale; rerun with UPDATE_HEADER=1");
    // The header must only use fixed-width types (design rule).
    for banned in ["size_t", "intptr_t", "uintptr_t", " bool "] {
        assert!(!generated.contains(banned), "header uses {banned}");
    }
}
