#!/usr/bin/env python3
"""Write an fcitx5-anthy kana table for New Stickney, read from ibus-hiragana's layouts/new_stickney.us.json.

usage: generate_sty.py [--small-ya-yu] new_stickney.us.json > table.sty
"""
import json
import sys

# Center shift. Anthy never passes Space to its kana table, so Space stays the convert key.
PREFIX = "'"
NUMBER_ROW = set("1234567890-=")
# --small-ya-yu: ゃ and ゅ unshifted, with ぬ and ・ moved to free center-shift slots.
SMALL_YA_YU_UNSHIFTED = {'y': 'ゃ', '/': 'ゅ'}
SMALL_YA_YU_CENTER_SHIFTED = {'t': 'ぬ', 'q': '・'}

# Toggles applied by ゛ and ゜ to the kana before them, as in ibus-hiragana's engine.py.
DAKUTEN = dict(zip(
    'あいうえおかきくけこさしすせそたちつてとはひふへほやゆよわ'
    'ぁぃぅぇぉがぎぐげござじずぜぞだぢづでどばびぶべぼゃゅょゎゔゝゞ',
    'ぁぃぅぇぉがぎぐげござじずぜぞだぢづでどばびぶべぼゃゅょゎ'
    'あいゔえおかきくけこさしすせそたちつてとはひふへほやゆよわうゞゝ'))
HANDAKUTEN = dict(zip('はひふへほぱぴぷぺぽ', 'ぱぴぷぺぽはひふへほ'))


def style_escape(text):
    return ''.join('\\' + c if c in '#\\=[], \t' else c for c in text)


def is_hiragana(text):
    return len(text) == 1 and 'ぁ' <= text <= 'ゖ'


def rule_value(committed, output):
    """Hiragana stays pending so a following ゛ or ゜ can still change it."""
    if is_hiragana(output):
        return f'{style_escape(committed)},{output}'
    return style_escape(committed + output)


def kana_rules(layout_keys, small_ya_yu):
    unshifted = {}
    shifted = {}
    for ascii_key, _, kana, shifted_kana in layout_keys:
        if not ascii_key.strip() or ascii_key == PREFIX or ascii_key in NUMBER_ROW:
            continue
        if kana.strip():
            unshifted[ascii_key] = kana
        if shifted_kana.strip():
            shifted[PREFIX + ascii_key] = shifted_kana
    if small_ya_yu:
        unshifted |= SMALL_YA_YU_UNSHIFTED
        shifted |= {PREFIX + key: kana for key, kana in SMALL_YA_YU_CENTER_SHIFTED.items()}
    shifted[PREFIX + PREFIX] = '　'

    [dakuten_key] = [key for key, kana in unshifted.items() if kana == '゛']
    [handakuten_key] = [key for key, kana in shifted.items() if kana == '゜']

    rules = {key: rule_value('', kana) for key, kana in (unshifted | shifted).items()}
    rules |= {kana + dakuten_key: rule_value('', toggled) for kana, toggled in DAKUTEN.items()}
    # A kana that ゜ can follow keeps the prefix pending, so every other shifted key must commit it.
    for kana, toggled in HANDAKUTEN.items():
        rules |= {kana + key: rule_value(kana, output) for key, output in shifted.items()}
        rules[kana + handakuten_key] = rule_value('', toggled)
    return rules


def main():
    small_ya_yu = '--small-ya-yu' in sys.argv[1:]
    [layout_path] = [arg for arg in sys.argv[1:] if arg != '--small-ya-yu']
    with open(layout_path, encoding='utf-8') as layout_file:
        layout_keys = json.load(layout_file)['Key']
    print('FormatVersion = 0.0.0')
    print('Title         = New Stickney 101US' + (', ゃ on Y, ゅ on /' if small_ya_yu else ''))
    print('Version       = 0.0.1')
    print()
    print('[KanaTable/FundamentalTable]')
    for key, value in kana_rules(layout_keys, small_ya_yu).items():
        print(f'{style_escape(key)}={value}')


if __name__ == '__main__':
    main()
