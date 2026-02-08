# mate2 — Chess Mate-in-2 Puzzle Solver

A brute-force mate-in-2 chess puzzle solver written in C.

## The Puzzle

```
  8  k b K . . . . .
  7  p p . . . . . .
  6  . P . . . . . .
  5  . . . . . . . .
  4  . . . . . . . .
  3  . . . . . . . .
  2  . . . . . . . .
  1  R . . . . . . .
     a b c d e f g h
```

White to play and mate in 2.

### Solution

**1. Ra6!** (quiet rook move to a6)

| Black response | White mates with |
|---|---|
| Bc7, Bd6, Be5, Bf4, Bg3, Bh2 | Ra7# |
| bxa6 | b7# |

Ra6 creates the unstoppable threat of Ra7#. The black king on a8 is boxed in by its own pieces (bishop on b8, pawn on b7) and the white king on c8 controls b8. If the bishop moves off b8, Ra7# delivers mate since b8 is still guarded by the white king. The only other legal move is bxa6, but then b7# is mate because the king can't escape to b8 (white king) or a7 (white pawn on a7 would be there... actually after bxa6 the a7 pawn moved to a6, so a7 is empty, but the pushed pawn on b7 controls a8 by check and the king has nowhere to go).

---

## Bugs Found in the Original Code

The original `mate2.c` had six bugs ranging from memory corruption to a fundamentally broken algorithm.

### Bug 1: Array index corruption in `makeMove`/`undoMove`

The functions declared coordinates as `char fromX` (using `'a'`–`'h'`) but used them directly as array indices without converting:

```c
// BROKEN: 'a' is 97, causing out-of-bounds access into board[y][97]
void makeMove(char board[8][8], char fromX, int fromY, char toX, int toY) {
    board[toY][toX] = board[fromY][fromX];  // toX='a' => index 97
    board[fromY][fromX] = '.';
}
```

**Fix:** Switched all coordinates to `int` (0–7) throughout.

### Bug 2: Captured pieces lost on undo

`undoMove` always placed `'.'` on the destination square, permanently destroying any captured piece:

```c
// BROKEN: if a piece was captured on (toX, toY), it's gone forever
void undoMove(char board[8][8], ...) {
    board[fromY][fromX] = board[toY][toX];
    board[toY][toX] = '.';  // should restore the captured piece
}
```

**Fix:** `makeMove` now returns the captured piece, and `undoMove` takes both the captured piece and the original moving piece (needed for pawn promotion undo) as parameters.

### Bug 3: Piece ownership check always fails

The code compared the piece character directly to the player character (`'w'`/`'b'`):

```c
// BROKEN: 'K' == 'w' is always false, 'R' == 'w' is always false, etc.
if (board[fromY][fromX - 'a'] == player) { ... }
```

No white piece has the character `'w'` and no black piece has the character `'b'`, so this condition never matched and the solver iterated over zero pieces.

**Fix:** Added `isPlayerPiece()` using `isupper()`/`islower()` to determine piece ownership.

### Bug 4: Missing white's 2nd move (the mating move)

A mate-in-2 requires three half-moves: white move 1 → black response → white move 2 (checkmate). The original code only had two levels of search — it went straight from the black response to a checkmate test, skipping white's second move entirely.

**Fix:** Added the third nested search loop for white's second move.

### Bug 5: Checking the wrong side for checkmate

After the opponent's response, the code checked if the *player* (white) was in checkmate:

```c
// BROKEN: checks if WHITE is mated, should check BLACK
if (isCheckmate(board, player)) { ... }
```

**Fix:** Changed to `isCheckmate(board, opponent)` after white's second move.

### Bug 6: Existential vs. universal quantifier

The algorithm returned `true` if *any single* black response led to a favorable outcome. A correct mate-in-2 requires that *every* black response can be answered with a mating move.

```c
// BROKEN: finds ONE black response that "works" and declares victory
if (isCheckmate(board, player)) {
    undoMove(...);
    undoMove(...);
    return true;  // wrong: should require ALL responses to be mateable
}
```

**Fix:** Track `allResponsesMated` as a boolean AND across all opponent responses. Only return `true` when every response has a white mating reply.

### Bug 7: Stub implementations

`isCheckmate` always returned `false` and `moveIsValid` always returned `true`. These were replaced with full implementations including:

- Piece movement rules for all six piece types (K, Q, R, B, N, P)
- Path-clear checks for sliding pieces
- Square-attack detection from all piece types and directions
- Check and checkmate detection (in check + no legal escape)
- Move legality (piece rules + doesn't leave own king in check)
- Pawn promotion (auto-queen)

## Building and Running

```
gcc -O2 -o mate2 mate2.c
./mate2
```
