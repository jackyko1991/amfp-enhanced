use hpl_cjk_text::{decode_utf8_bmp, DecodeStats};

fn utf16(s: &str) -> Vec<u16> {
    s.encode_utf16().collect()
}

#[test]
fn ascii_and_two_byte() {
    assert_eq!(decode_utf8_bmp(b"Hello"), (utf16("Hello"), DecodeStats::default()));
    assert_eq!(decode_utf8_bmp("Čeština".as_bytes()), (utf16("Čeština"), DecodeStats::default()));
}

#[test]
fn three_byte_cjk_which_the_stock_engine_mangles() {
    let (out, stats) = decode_utf8_bmp("豬玀的機器「你好」".as_bytes());
    assert_eq!(out, utf16("豬玀的機器「你好」"));
    assert_eq!(stats, DecodeStats::default());
}

#[test]
fn astral_becomes_replacement_never_a_surrogate_pair() {
    // U+20000 (CJK Ext. B) and U+1F600 (emoji) are 4-byte UTF-8.
    let (out, stats) = decode_utf8_bmp("a\u{20000}b\u{1F600}".as_bytes());
    assert_eq!(out, vec![b'a' as u16, 0xFFFD, b'b' as u16, 0xFFFD]);
    assert_eq!(stats, DecodeStats { invalid: 0, astral: 2 });
    assert!(out.iter().all(|&u| !(0xD800..=0xDFFF).contains(&u)));
}

#[test]
fn malformed_sequences_are_replaced_and_counted() {
    // stray continuation byte, truncated 3-byte sequence, overlong '/', encoded surrogate
    let bytes: &[u8] = &[b'x', 0x80, b'y', 0xE4, 0xBD, b'z', 0xC0, 0xAF, 0xED, 0xA0, 0x80];
    let (out, stats) = decode_utf8_bmp(bytes);
    assert_eq!(out[0], b'x' as u16);
    assert!(out.contains(&(b'y' as u16)) && out.contains(&(b'z' as u16)));
    assert!(out.iter().all(|&u| !(0xD800..=0xDFFF).contains(&u)));
    assert!(stats.invalid >= 4, "{stats:?}");
    assert_eq!(stats.astral, 0);
}

#[test]
fn output_never_longer_than_input() {
    for s in ["", "abc", "你好", "a\u{20000}", "é"] {
        let (out, _) = decode_utf8_bmp(s.as_bytes());
        assert!(out.len() <= s.len());
    }
}
