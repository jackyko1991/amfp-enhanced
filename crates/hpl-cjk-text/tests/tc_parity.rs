//! The TC tooling's break-space table (Amnesia_A_Machine_for_Pigs_TC tests/test_common.py at
//! 756cfdb), case for case. Corpus-wide parity with the Python original is checked by
//! tests/python/test_parity.py in the umbrella repo.

use hpl_cjk_text::{default_icon_pad, insert_break_spaces, BreakSpaceOptions};
use std::collections::HashMap;

const EN_SP: char = '\u{2002}';
const IDEO: char = '\u{3000}';

fn ibs(src: &str) -> String {
    insert_break_spaces(src, &BreakSpaceOptions::default())
}

fn ibs_with(src: &str, wide_space: char, breaks: bool, icon_pad: Option<HashMap<String, String>>) -> String {
    let opts = BreakSpaceOptions {
        wide_space,
        breaks,
        icon_pad: icon_pad.unwrap_or_else(default_icon_pad),
    };
    insert_break_spaces(src, &opts)
}

#[test]
fn table_insert_break_spaces() {
    let cases: &[(&str, &str)] = &[
        ("你好世界", "你 好 世 界"),
        ("你好，世界。", "你 好， 世 界。"),
        ("等等……好", "等 等…… 好"),
        ("他——走", "他—— 走"),
        ("「你好」”", "「你 好」”"),
        ("「你好」", "「你 好」"),
        ("（注）", "（注）"),
        ("說：「走」", "說： 「走」"),
        ("“你”", "“你”"),
        ("按 $ButInteract 鍵", "按　$ButInteract　　 鍵"),
        ("按$ButInteract鍵", "按$ButInteract　　 鍵"),
        ("按$ButLeanLeft或$ButLeanRight探身", "按$ButLeanLeft或$ButLeanRight探 身"),
        ("按 $ButJournal", "按　$ButJournal　"),
        ("按$ButJournal。", "按$ButJournal　。"),
        ("$ButForward、$ButBackward、", "$ButForward、$ButBackward、"),
        ("按 $ButForward 前進", "按　$ButForward　 前 進"),
        ("按 $ButForward", "按　$ButForward　"),
        ("按 $ButRecentText", "按　$ButRecentText　"),
        ("按$ButExit離開", "按$ButExit　 離 開"),
        ("第一行[br]第二行", "第 一 行[br]第 二 行"),
        ("捷[u268]克", "捷[u268]克"),
        ("Mandus 先生", "Mandus　 先 生"),
        ("你 好", "你　 好"),
        ("Hello world", "Hello　 world"),
        ("Hello world 2", "Hello　 world　 2"),
        ("Hello ，好", "Hello　， 好"),
        ("Hi [br]x", "Hi　[br]x"),
        ("end ", "end　"),
        ("", ""),
    ];
    let mut failures = Vec::new();
    for (src, expected) in cases {
        let got = ibs(src);
        if got != *expected {
            failures.push(format!("{src:?}: got {got:?}, expected {expected:?}"));
        }
    }
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}

#[test]
fn custom_wide_space_ascii() {
    assert_eq!(ibs_with("a b", ' ', true, None), "a  b");
}

#[test]
fn custom_wide_space_behaves_like_u3000() {
    for ws in [IDEO, ' ', EN_SP] {
        assert_eq!(ibs_with("你 好", ws, true, None), format!("你{ws} 好"));
        assert_eq!(ibs_with("Mandus 先生", ws, true, None), format!("Mandus{ws} 先 生"));
        assert_eq!(ibs_with("a b", ws, true, None), format!("a{ws} b"));
        assert_eq!(ibs_with("a b", ws, false, None), format!("a{ws}b"));
    }
}

#[test]
fn without_breaks() {
    let cases: &[(&str, &str)] = &[
        ("按$ButInteract鍵", "按$ButInteract　　鍵"),
        ("按$ButLantern鍵", "按$ButLantern　鍵"),
        ("你 好", "你　好"),
        ("開始新遊戲", "開始新遊戲"),
    ];
    for (src, expected) in cases {
        assert_eq!(ibs_with(src, IDEO, false, None), *expected, "{src:?}");
    }
}

#[test]
fn but_icon_space() {
    let cases: Vec<(&str, String, Option<String>)> = vec![
        ("按 $ButLantern 使用", format!("按{EN_SP}$ButLantern{IDEO} 使 用"), Some(format!("按{EN_SP}$ButLantern{IDEO}使用"))),
        ("按$ButAttack攻擊", format!("按$ButAttack{IDEO}{IDEO} 攻 擊"), Some(format!("按$ButAttack{IDEO}{IDEO}攻擊"))),
        ("按 $ButInteract", format!("按{EN_SP}$ButInteract{IDEO}{IDEO}"), None),
        ("$ButJournal", format!("$ButJournal{IDEO}"), None),
        ("按 $ButJournal。", format!("按{EN_SP}$ButJournal{IDEO}。"), None),
        ("Press $ButJournal now", format!("Press{EN_SP}$ButJournal{IDEO}now"), None),
    ];
    for (src, expected, short) in cases {
        assert_eq!(ibs_with(src, EN_SP, true, None), expected, "{src:?}");
        assert_eq!(ibs_with(src, EN_SP, false, None), short.unwrap_or(expected), "{src:?} breaks=False");
    }
}

#[test]
fn but_icon_pad_custom_table() {
    let zoom: HashMap<String, String> = [("ZoomIn".to_string(), format!("{IDEO}{EN_SP}"))].into();
    assert_eq!(ibs_with("按$ButZoomIn放大", EN_SP, true, Some(zoom)), format!("按$ButZoomIn{IDEO}{EN_SP} 放 大"));
    assert_eq!(ibs_with("按$ButAttack攻擊", EN_SP, true, Some(HashMap::new())), "按$ButAttack攻 擊");
    assert_eq!(ibs_with("按 $ButAttack", EN_SP, true, Some(HashMap::new())), format!("按{EN_SP}$ButAttack{EN_SP}"));
    assert_eq!(ibs_with("按 $ButForward 前進", EN_SP, true, None), format!("按{EN_SP}$ButForward{EN_SP} 前 進"));
    assert_eq!(ibs_with("按 $ButJump 跳", EN_SP, true, None), format!("按{EN_SP}$ButJump{IDEO} 跳"));
}

#[test]
fn default_icon_pad_matches_tc_table() {
    let i = IDEO.to_string();
    let ii = format!("{IDEO}{IDEO}");
    let expected: HashMap<String, String> = [
        ("Inventory", &i), ("Journal", &i), ("Attack", &ii), ("Interact", &ii), ("Rotate", &i),
        ("Lantern", &i), ("Run", &i), ("Lean", &i), ("Crouch", &i), ("Jump", &i),
        ("QuestLog", &i), ("Exit", &i),
    ]
    .into_iter()
    .map(|(k, v)| (k.to_string(), v.clone()))
    .collect();
    assert_eq!(default_icon_pad(), expected);
}

#[test]
fn break_spaces_never_violate_kinsoku() {
    let s = ibs("「我，」她說：『不。』（好）——走吧……「再見」！");
    let chars: Vec<char> = s.chars().collect();
    for (i, &c) in chars.iter().enumerate() {
        if c != ' ' {
            continue;
        }
        let next = chars.get(i + 1).copied();
        let prev = if i > 0 { Some(chars[i - 1]) } else { None };
        assert!(!next.is_some_and(|n| hpl_cjk_text::NO_LINE_START.contains(&n)), "break before {next:?} in {s:?}");
        assert!(!prev.is_some_and(|p| hpl_cjk_text::NO_LINE_END.contains(&p)), "break after {prev:?} in {s:?}");
    }
}
