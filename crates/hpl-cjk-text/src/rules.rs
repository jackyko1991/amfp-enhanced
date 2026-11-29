//! 避頭尾 (kinsoku) tables and the break predicate.

/// Characters that must never start a line (TC tooling: `NO_LINE_START`).
pub const NO_LINE_START: &[char] = &[
    '，', '。', '、', '！', '？', '：', '；', '…', '‥', '」', '』', '）', '》', '〉', '】', '〕', '—',
    '”', '’', '．', '・', '〜', '～',
];
/// Characters that must never end a line (TC tooling: `NO_LINE_END`).
pub const NO_LINE_END: &[char] = &['「', '『', '（', '《', '〈', '【', '〔', '“', '‘'];

/// Spaces that a line may break after but never before: ASCII space, ideographic space,
/// en space (the TC build's wide/padding spaces).
const BREAK_AFTER_SPACES: &[char] = &[' ', '\u{3000}', '\u{2002}'];

/// CJK for line-breaking purposes (TC tooling: `is_cjk`).
pub fn is_cjk(c: char) -> bool {
    let o = c as u32;
    (0x2E80..=0x9FFF).contains(&o)
        || (0xF900..=0xFAFF).contains(&o)
        || (0xFE30..=0xFE4F).contains(&o)
        || (0xFF00..=0xFFEF).contains(&o)
        || (0x20000..=0x3FFFF).contains(&o)
        || NO_LINE_START.contains(&c)
        || NO_LINE_END.contains(&c)
}

/// May a line break between `prev` and `next`?
///
/// - never before a no-line-start character or before a space;
/// - never after a no-line-end character;
/// - always after a space (the engine drops a space at a break);
/// - between two CJK characters;
/// - nowhere else (inside Latin words, or where Latin and CJK touch without a space).
pub fn break_allowed(prev: char, next: char) -> bool {
    if NO_LINE_START.contains(&next) || BREAK_AFTER_SPACES.contains(&next) {
        return false;
    }
    if NO_LINE_END.contains(&prev) {
        return false;
    }
    if BREAK_AFTER_SPACES.contains(&prev) {
        return true;
    }
    is_cjk(prev) && is_cjk(next)
}
