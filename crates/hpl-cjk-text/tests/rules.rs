//! The break predicate the 2026 exe uses while wrapping, and its agreement with the
//! break spaces the stock build inserts.

use hpl_cjk_text::{break_allowed, insert_break_spaces, is_cjk, BreakSpaceOptions, NO_LINE_END, NO_LINE_START};

#[test]
fn kinsoku_tables_match_tc_tooling() {
    // Code points printed from the TC tooling's NO_LINE_START / NO_LINE_END.
    let start: Vec<u32> = vec![
        0x2014, 0x2019, 0x201d, 0x2025, 0x2026, 0x3001, 0x3002, 0x3009, 0x300b, 0x300d, 0x300f,
        0x3011, 0x3015, 0x301c, 0x30fb, 0xff01, 0xff09, 0xff0c, 0xff0e, 0xff1a, 0xff1b, 0xff1f, 0xff5e,
    ];
    let end: Vec<u32> = vec![0x2018, 0x201c, 0x3008, 0x300a, 0x300c, 0x300e, 0x3010, 0x3014, 0xff08];
    let mut s: Vec<u32> = NO_LINE_START.iter().map(|&c| c as u32).collect();
    let mut e: Vec<u32> = NO_LINE_END.iter().map(|&c| c as u32).collect();
    s.sort();
    e.sort();
    assert_eq!(s, start);
    assert_eq!(e, end);
}

#[test]
fn is_cjk_ranges() {
    for c in ['你', '豬', 'ア', '，', '「', '…', '—', '\u{3000}', '\u{FF21}'] {
        assert!(is_cjk(c), "{c:?} should be CJK");
    }
    // Hangul is outside the TC tooling's ranges: Korean wraps at spaces.
    for c in ['a', 'Z', '0', ' ', '\u{2002}', 'é', '\u{E000}', '가'] {
        assert!(!is_cjk(c), "{c:?} should not be CJK");
    }
}

#[test]
fn break_between_cjk() {
    assert!(break_allowed('你', '好'));
    assert!(break_allowed('好', '「'));
}

#[test]
fn never_before_line_start_or_after_line_end() {
    assert!(!break_allowed('好', '，'));
    assert!(!break_allowed('好', '。'));
    assert!(!break_allowed('等', '…'));
    assert!(!break_allowed('「', '你'));
    assert!(!break_allowed('（', '注'));
    assert!(!break_allowed(' ', '，'), "a space before 。，etc. is not a break either");
}

#[test]
fn break_after_spaces_not_before() {
    assert!(break_allowed(' ', 'w'));
    assert!(break_allowed('\u{3000}', '好'));
    assert!(!break_allowed('o', ' '));
    assert!(!break_allowed('你', ' '));
}

#[test]
fn no_break_inside_latin_or_at_script_change() {
    assert!(!break_allowed('a', 'b'));
    assert!(!break_allowed('s', '先'));
    assert!(!break_allowed('先', 'M'));
    assert!(!break_allowed('1', '2'));
}

/// For plain CJK/Latin text without spaces or tokens, the stock build inserts a U+0020
/// exactly where the 2026 exe may break.
#[test]
fn predicate_agrees_with_inserted_break_spaces() {
    let samples = [
        "你好，世界。", "「我，」她說：『不。』（好）——走吧……「再見」！", "豬玀的機器",
        "Mandus先生走了", "第1章：開始", "（注）是“你”嗎？",
    ];
    let opts = BreakSpaceOptions { breaks: true, ..Default::default() };
    for s in samples {
        let out = insert_break_spaces(s, &opts);
        let chars: Vec<char> = s.chars().collect();
        let mut expected = String::new();
        for (i, &c) in chars.iter().enumerate() {
            if i > 0 && break_allowed(chars[i - 1], c) {
                expected.push(' ');
            }
            expected.push(c);
        }
        assert_eq!(out, expected, "{s:?}");
    }
}
