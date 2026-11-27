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

## Regenerate the table

```sh
python generate_sty.py path/to/ibus-hiragana/layouts/new_stickney.us.json > new-stickney.sty
python generate_sty.py --small-ya-yu path/to/ibus-hiragana/layouts/new_stickney.us.json > new-stickney-small-ya-yu.sty
```
