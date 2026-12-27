# Design

**Intent:** draughts that look and behave like the chess built into PocketBook readers: the same header, board, notation
under it and a slightly transparent menu. Men are drawn as pawns and kings as queens of that chess, the icon is its queen. A new game asks one
question on a screen, under a row of pieces: players, colour, level with rules. The application begins with the same picture, as the chess does. Lines of the pieces are 2 pixels thick on
the board and 3 in the picture (display 1072 pixels wide), measured on the chess.

| Rules | Board | Men capture | Kings | Captures (always mandatory) |
|---|---|---|---|---|
| Slovak (Czech) | 8 × 8 | forward | flying | a king goes before a man; a capture has to be finished |
| Russian | 8 × 8 | also backward | flying | free choice; a man promoted on the way goes on as a king |
| English | 8 × 8 | forward | one square | free choice; promotion ends the move; Black begins |
| International | 10 × 10 | also backward | flying | the most pieces; promotion only where the move ends |

Captured pieces leave the board after the whole move and none is jumped over twice. Who has no move loses. A draw is the
third repetition of a position or a long play of kings without a capture (`quietPlies` in `rules.cpp`).

**Structure:** `src/core` holds the rules, the opponent, the game and the entry in the menu of the reader, all without
InkView. `src/ui/app.cpp` draws through the small interface `platform.h`, which has two forms: InkView and a simulator.
The opponent thinks in its own thread. The game is stored after every move.
Without the notation (Settings in the menu, kept in `settings.txt`) the board is larger and stands in the middle of the space under the header, whose turn it is stays under it.

**Last move:** a black square where it began, corners where it ended, crosses where pieces were captured. A hint is a search
of the fifth level, shown by frames and never played; it is off until switched on in Settings. Level 1 plays any legal move in 30 of 100 cases; in files the levels
are one lower, so games stored before it was added keep their strength. Finished games against the reader are counted in
`stats.txt`, undo takes the end back.

**Review** shows the positions of the game one by one and never changes it; the opponent waits with its move until it ends.
The pictures of the rules mark what `legalMoves` returns, so they cannot differ from the game. With fewer men the first
row loses c1, e1 and a1 (for Black the opposite squares). A win after a hint is counted in its own column.

A new game asks first when an unfinished one would be lost. An own piece that cannot move says why (`whyNot` in `rules.cpp`). A tap
beside a window closes it.

**Updates:** About only starts PB Community Market, which downloads and verifies new versions. The application itself never
connects to the internet.

**Out of scope:** playing over a network, control with arrow keys on readers without a touch screen.
