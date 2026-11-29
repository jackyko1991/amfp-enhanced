//! Break-space insertion for the stock exe, which only wraps at U+0020. A faithful port of
//! `insert_break_spaces` in the TC tooling's `scripts/common.py`:
//!
//! 1. Original spaces become `wide_space` (the CJK fonts give U+0020 ~0 advance). A `$But…`
//!    variable is followed by `icon_pad[action]` as gamepad icon room, which absorbs one
//!    original space right after it. Variables without icon room keep their spaces; at the
//!    end of a string they get a trailing `wide_space`.
//! 2. U+0020 is inserted between two adjacent CJK characters (or after padding before a CJK
//!    character), unless the second is a no-line-start character, the first a no-line-end
//!    character, or the second is padding. After a wide space that replaced an original space,
//!    U+0020 is inserted before any character except no-line-start characters, padding and
//!    tokens.
//!
//! Tokens (`$But…`, `[br]`, `[u…]`) are atomic: nothing is inserted next to them.
//! `breaks = false` applies only rule 1 (short labels that never wrap).

use crate::rules::{is_cjk, NO_LINE_END, NO_LINE_START};
use std::collections::{HashMap, HashSet};

const ICON_SPACE: char = '\u{3000}';
const DPAD_EXTRA: char = '\u{2002}';

/// Options for [`insert_break_spaces`]; the defaults equal the TC tooling's defaults.
#[derive(Clone, Debug)]
pub struct BreakSpaceOptions {
    pub wide_space: char,
    pub breaks: bool,
    /// Action name (after `$But`) -> padding inserted after the variable.
    pub icon_pad: HashMap<String, String>,
}

impl Default for BreakSpaceOptions {
    fn default() -> Self {
        BreakSpaceOptions { wide_space: '\u{3000}', breaks: true, icon_pad: default_icon_pad() }
    }
}

/// Padding after each `$But<Action>` whose default gamepad binding draws an icon (TC tooling:
/// `DEFAULT_ICON_PAD`, derived from `config/default_user_keys_sdl2.cfg` plus Exit = Start).
/// LB/RB icons are 2 em wide.
pub fn default_icon_pad() -> HashMap<String, String> {
    let one = ICON_SPACE.to_string();
    let two: String = [ICON_SPACE, ICON_SPACE].iter().collect();
    [
        ("Inventory", &one), ("Journal", &one), ("Attack", &two), ("Interact", &two),
        ("Rotate", &one), ("Lantern", &one), ("Run", &one), ("Lean", &one),
        ("Crouch", &one), ("Jump", &one), ("QuestLog", &one), ("Exit", &one),
    ]
    .into_iter()
    .map(|(k, v)| (k.to_string(), v.clone()))
    .collect()
}

/// One element of the masked text.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Item {
    Char(char),
    /// Index into the token list.
    Token(usize),
}

/// Splits `text` into characters and tokens. Tokens follow the TC regex
/// `\[br\]|\[u\d+\]|\$But[A-Za-z]+` (ASCII digits).
fn tokenize(text: &str) -> (Vec<Item>, Vec<String>) {
    let mut items = Vec::new();
    let mut tokens = Vec::new();
    let mut rest = text;
    while let Some(c) = rest.chars().next() {
        if let Some(len) = token_len(rest) {
            tokens.push(rest[..len].to_string());
            items.push(Item::Token(tokens.len() - 1));
            rest = &rest[len..];
        } else {
            items.push(Item::Char(c));
            rest = &rest[c.len_utf8()..];
        }
    }
    (items, tokens)
}

fn token_len(s: &str) -> Option<usize> {
    let b = s.as_bytes();
    if s.starts_with("[br]") {
        return Some(4);
    }
    if s.starts_with("[u") {
        let digits = b[2..].iter().take_while(|c| c.is_ascii_digit()).count();
        if digits > 0 && b.get(2 + digits) == Some(&b']') {
            return Some(3 + digits);
        }
    }
    if s.starts_with("$But") {
        let letters = b[4..].iter().take_while(|c| c.is_ascii_alphabetic()).count();
        if letters > 0 {
            return Some(4 + letters);
        }
    }
    None
}

/// Port of `insert_break_spaces`; see the module docs for the rules.
pub fn insert_break_spaces(text: &str, opts: &BreakSpaceOptions) -> String {
    let (masked, tokens) = tokenize(text);
    let ws = opts.wide_space;

    // Padding after each $But token (empty when the action draws no icon).
    let but_pad = |item: Item| -> Option<&str> {
        match item {
            Item::Token(t) => tokens[t]
                .strip_prefix("$But")
                .map(|action| opts.icon_pad.get(action).map(String::as_str).unwrap_or("")),
            Item::Char(_) => None,
        }
    };
    let mut pads: HashSet<char> = [ws, ICON_SPACE, DPAD_EXTRA].into();
    for v in opts.icon_pad.values() {
        let mut it = v.chars();
        if let (Some(c), None) = (it.next(), it.next()) {
            pads.insert(c);
        }
    }

    // Rule 1: spaces and icon padding.
    let mut chars: Vec<Item> = Vec::with_capacity(masked.len() * 2);
    let mut orig_space: HashSet<usize> = HashSet::new();
    for (i, &item) in masked.iter().enumerate() {
        if item == Item::Char(' ') {
            if i > 0 && but_pad(masked[i - 1]).is_some_and(|p| !p.is_empty()) {
                continue; // absorbed by the icon room
            }
            orig_space.insert(chars.len());
            chars.push(Item::Char(ws));
            continue;
        }
        chars.push(item);
        if let Some(pad) = but_pad(item) {
            if !pad.is_empty() {
                chars.extend(pad.chars().map(Item::Char));
            } else if i == masked.len() - 1 {
                chars.push(Item::Char(ws));
            }
        }
    }

    let render = |items: &[Item]| -> String {
        let mut s = String::with_capacity(text.len() * 2);
        for item in items {
            match *item {
                Item::Char(c) => s.push(c),
                Item::Token(t) => s.push_str(&tokens[t]),
            }
        }
        s
    };
    if !opts.breaks {
        return render(&chars);
    }

    // Rule 2: break spaces.
    let cjk = |item: Item| matches!(item, Item::Char(c) if is_cjk(c));
    let is_pad = |item: Item| matches!(item, Item::Char(c) if pads.contains(&c));
    let in_set = |item: Item, set: &[char]| matches!(item, Item::Char(c) if set.contains(&c));
    let mut out: Vec<Item> = Vec::with_capacity(chars.len() * 2);
    for (i, &c) in chars.iter().enumerate() {
        if i > 0 {
            let a = chars[i - 1];
            let blocked = in_set(c, NO_LINE_START) || is_pad(c);
            let after_space = orig_space.contains(&(i - 1)) && matches!(c, Item::Char(_));
            let between_cjk = (cjk(a) || is_pad(a)) && cjk(c) && !in_set(a, NO_LINE_END);
            if !blocked && (after_space || between_cjk) {
                out.push(Item::Char(' '));
            }
        }
        out.push(c);
    }
    render(&out)
}
