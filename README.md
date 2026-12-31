<img src="docs/icon.png" width="100" align="right" alt="">

# Checkers for PocketBook

Draughts for PocketBook e-readers that look and feel like the built-in chess. Unofficial, not affiliated with PocketBook.

![A game, the menu, a new game and international draughts](docs/screens.png)

- Four sets of rules: Slovak (Czech), Russian, English and international on a 10 × 10 board
- Against the reader on six levels, the first one for children, or two players on one reader: the board can turn to the
  player, or black pieces face the opponent across the table
- The stronger player can begin with one to three men fewer
- The last move is marked, the reader counts won and lost games and can suggest a move (off at first, see Settings)
- Review of a game move by move, rules explained with pictures
- Keys of the reader: the ones for turning pages take a move back and play it again, Menu, Back and Home
- The game is stored after every move and goes on when you open the application again
- Dark mode together with the reader (firmware 6.8 or newer); the board and the pieces keep their colours
- Undo, choice of the colour, notation that can be hidden: the board then stands in the middle
- English, Czech, French, German, Italian, Polish, Slovak and Spanish, by the language of the reader

**Status:** a test version. Tried on the PB634 (Verse Pro, firmware 6.10), the last time version 0.1.4; other models have not been tried, the build for
the RK3566 chip (InkPad One, Verta, PocketBook Q) neither.

## Install

It is also in the [PB Community Market](https://github.com/misko903/pocketbook-market), which brings new versions too. By hand:

1. Unpack [checkers-pocketbook.zip](https://github.com/misko903/checkers-pocketbook/releases/latest/download/checkers-pocketbook.zip) and copy the folder `applications` to the storage of the reader.
2. Disconnect the reader, turn it off completely and on again. The application is among your own ones, without an icon.
3. Open it once. It adds itself with its icon to the games and tells you so.
4. Turn the reader off and on once more.

The stored game, settings and a log are in `system/dama`. The menu of the reader as it was before stays in
`system/config/desktop/view.json.dama.bak`.

## Development

Needs Python with the packages of `tools/requirements.txt`; zig from them is the only compiler.

- `python tools/make.py test`: tests of the rules, the opponent, storing and the texts
- `python tools/check_screens.py`: random games on several displays, windows in all languages, opening a stored game
- `python tools/sim.py <script> <folder>`: screens on a computer
- `python tools/package.py <version>`: the package for both kinds of processors. `inkview.h` and `hwconfig.h` of the
  [PocketBook SDK](https://github.com/pocketbook/SDK_6.3.0) (branch 6.5, SDK-B288) belong to `build/sdk`,
  see [build.yml](.github/workflows/build.yml).
- A new language is a file in `src/core/lang/` and one line in `src/core/i18n.cpp`.

A tag `vX.Y.Z` builds the package and attaches it to the release. More in [docs/design.md](docs/design.md).

## Licence

GPL-3.0. cJSON in `third_party/` has its own licence (MIT).
