#!/usr/bin/env python3
"""Write tutor/words.json from the BCCWJ short-unit frequency list, kanji-data and the JLPT decks.

usage: build_words.py BCCWJ_frequencylist_suw_ver1_0.tsv kanji.json n5.csv n4.csv n3.csv n2.csv n1.csv > words.json
The first deck that has a word gives its gloss.
"""
import csv
import json
import sys
from collections import defaultdict

SET_SIZE = 3000
CONTENT_POS = ('名詞-普通名詞', '代名詞', '動詞', '形容詞', '形状詞', '副詞', '連体詞', '接続詞', '感動詞')
TO_HIRAGANA = {c: chr(c - 0x60) for c in range(ord('ァ'), ord('ヶ') + 1)}
# Usually written in kana, though BCCWJ lemmas spell them in kanji (為る, 有る, 其の).
KANA_WRITTEN_POS = ('代名詞', '連体詞', '接続詞', '感動詞', '副詞')
KANA_WRITTEN_POS_TAGS = ('非自立可能', '助動詞語幹')


def is_kanji(c):
    return '一' <= c <= '鿿'


def is_word_character(c):
    return is_kanji(c) or 'ぁ' <= c <= 'ヺ' or c in 'ー々'


def word_frequencies(bccwj_path):
    """Per-million frequencies keyed by (reading, lemma), summed over parts of speech, and the keys written in kana."""
    frequencies = defaultdict(lambda: {'internet': 0.0, 'newspaper': 0.0, 'overall': 0.0})
    kana_written = set()
    with open(bccwj_path, encoding='utf-8') as bccwj_file:
        for row in csv.DictReader(bccwj_file, delimiter='\t'):
            if not row['pos'].startswith(CONTENT_POS):
                continue
            reading = row['lForm'].translate(TO_HIRAGANA)
            if not 2 <= len(reading) <= 10 or not all(map(is_word_character, row['lemma'])):
                continue
            if row['pos'].startswith(KANA_WRITTEN_POS) or any(tag in row['pos'] for tag in KANA_WRITTEN_POS_TAGS):
                kana_written.add((reading, row['lemma']))
            pmw = lambda column: float(row[column] or 0)
            counts = frequencies[(reading, row['lemma'])]
            counts['internet'] += pmw('OC_pmw') + pmw('OY_pmw')
            counts['newspaper'] += pmw('PN_pmw')
            counts['overall'] += pmw('pmw')
    return frequencies, kana_written


def english_glosses(jlpt_paths):
    glosses = {}
    for path in jlpt_paths:
        with open(path, encoding='utf-8') as jlpt_file:
            for row in csv.DictReader(jlpt_file):
                expression = row['expression'].split(';')[0].strip()
                glosses.setdefault(expression, row['meaning'].split(',')[0].split(';')[0].strip()[:40])
    return glosses


def main():
    bccwj_path, kanji_path, *jlpt_paths = sys.argv[1:]
    frequencies, kana_written = word_frequencies(bccwj_path)
    with open(kanji_path, encoding='utf-8') as kanji_file:
        jouyou = {k for k, v in json.load(kanji_file).items() if v.get('grade') and v['grade'] <= 8}
    glosses = english_glosses(jlpt_paths)

    def top_words(register, accepts=lambda word: True):
        ranked = sorted((word for word in frequencies if accepts(word)), key=lambda word: -frequencies[word][register])
        return {word: rank for rank, word in enumerate(ranked[:SET_SIZE])}

    ranks = {
        'internet': top_words('internet'),
        'newspaper': top_words('newspaper'),
        'school': top_words('overall', lambda word: all(c in jouyou for c in word[1] if is_kanji(c))),
    }
    words = sorted(set().union(*ranks.values()), key=lambda word: (-frequencies[word]['overall'], word))
    rows = [[reading, reading if (reading, lemma) in kana_written else lemma,
             glosses.get(lemma) or glosses.get(reading, ''), *(ranks[name].get((reading, lemma)) for name in ranks)]
            for reading, lemma in words]
    print('[\n' + ',\n'.join(json.dumps(row, ensure_ascii=False) for row in rows) + '\n]')


if __name__ == '__main__':
    main()
