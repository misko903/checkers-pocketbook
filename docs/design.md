# Design

**Intent:** draughts that look and behave like the chess built into PocketBook readers: the same header, board, notation
under it and a slightly transparent menu. Men are drawn as pawns and kings as queens of that chess.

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

**Out of scope:** playing over a network, control with arrow keys on readers without a touch screen.
