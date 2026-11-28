# New Stickney for fcitx5-anthy

[New Stickney](https://esrille.github.io/ibus-hiragana/en/layouts.html) kana layout (US keyboard) for fcitx5, through Anthy.

- `new-stickney.sty`: Anthy custom kana table, revision 17 as ibus-hiragana ships it.
- `new-stickney-small-ya-yu.sty`: the same with ゃ on Y and ゅ on `/`; ぬ moves to Space, T and ・ to Space, Q.
- `libnewstickney`: fcitx5 add-on that swaps Space and `'` while Anthy is active. Anthy converts with Space and never passes Space to a kana table, so the table uses `'` as center shift and the add-on puts it back on Space.

## Install

Arch:

```sh
cd contrib/arch
makepkg
sudo pacman -U fcitx5-new-stickney-*.pkg.tar.zst
sudo pacman -U new-stickney-tutor-*.pkg.tar.zst  # optional: the tutor
```

Elsewhere:

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
```

In `~/.config/fcitx5/conf/anthy.conf`:

```ini
[General]
TypingMethod=Kana

[KeyProfile]
KanaTable=Custom
CustomKanaTable=new-stickney.sty
```

For the ゃ/ゅ variant, set `CustomKanaTable=new-stickney-small-ya-yu.sty`, or pick it in fcitx5-configtool under Anthy, Key Profile, Custom Kana Table.

Then `fcitx5 -rd >/dev/null 2>&1`. Without the redirect, the forked fcitx5 keeps the terminal's output open and the command never returns.

## Keys

- Tap Space, then a key: center-shifted kana. Hold Space to center-shift every key until release.
- Space twice: full-width space.
- `'`: convert.

## Tutor

`tutor/new-stickney-tutor.html` drills the layout on frequent words. The `new-stickney-tutor` package installs it with a "New Stickney Tutor" app launcher (`new-stickney-tutor`), which opens it as a Chromium app window with its own profile, so stats and run history persist there.

The tutor needs `tutor/words.json`, which is not in this repository because the BCCWJ frequency list it comes from (CC BY-NC-ND 3.0) may not be redistributed. The keyboard layout itself does not need it. `makepkg` downloads the sources and builds it into the separate `new-stickney-tutor` package; for a manual install, build it before running CMake, or CMake skips the tutor. `cmake --install build --component layout` installs only the layout:

```sh
curl -LO https://repository.ninjal.ac.jp/record/3234/files/BCCWJ_frequencylist_suw_ver1_0.zip
unzip BCCWJ_frequencylist_suw_ver1_0.zip
curl -LO https://raw.githubusercontent.com/davidluzgouveia/kanji-data/master/kanji.json
for n in 5 4 3 2 1; do curl -LO https://raw.githubusercontent.com/jamsinclair/open-anki-jlpt-decks/main/src/n$n.csv; done
python tutor/build_words.py BCCWJ_frequencylist_suw_ver1_0.tsv kanji.json n5.csv n4.csv n3.csv n2.csv n1.csv > tutor/words.json
```

## Regenerate the table

```sh
python generate_sty.py path/to/ibus-hiragana/layouts/new_stickney.us.json > new-stickney.sty
python generate_sty.py --small-ya-yu path/to/ibus-hiragana/layouts/new_stickney.us.json > new-stickney-small-ya-yu.sty
```

## License

GPL 3.0 or later; see `COPYING`. The kana tables are generated from ibus-hiragana's Apache 2.0 layout data, which GPL 3.0 can include and GPL 2.0 cannot. `NOTICE` credits ibus-hiragana and the sources of the tutor's word list, which is built locally and carries its own terms (CC BY-NC-ND 3.0 for the BCCWJ frequency data, MIT for the glosses).
