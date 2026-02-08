#include <stdio.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdlib.h>

// Board: row 0 = rank 8, row 7 = rank 1; col 0 = file a, col 7 = file h
// White pieces: uppercase (K, Q, R, B, N, P)
// Black pieces: lowercase (k, q, r, b, n, p)

char initialBoard[8][8] = {
    {'k', 'b', 'K', '.', '.', '.', '.', '.'},
    {'p', 'p', '.', '.', '.', '.', '.', '.'},
    {'.', 'P', '.', '.', '.', '.', '.', '.'},
    {'.', '.', '.', '.', '.', '.', '.', '.'},
    {'.', '.', '.', '.', '.', '.', '.', '.'},
    {'.', '.', '.', '.', '.', '.', '.', '.'},
    {'.', '.', '.', '.', '.', '.', '.', '.'},
    {'R', '.', '.', '.', '.', '.', '.', '.'}
};

bool isPlayerPiece(char piece, char player) {
    if (piece == '.') return false;
    if (player == 'w') return isupper((unsigned char)piece);
    return islower((unsigned char)piece);
}

void printBoard(char board[8][8]) {
    for (int i = 0; i < 8; i++) {
        printf("  %d ", 8 - i);
        for (int j = 0; j < 8; j++)
            printf("%c ", board[i][j]);
        printf("\n");
    }
    printf("    a b c d e f g h\n");
}

static void moveToStr(char *buf, int fromX, int fromY, int toX, int toY) {
    buf[0] = 'a' + fromX;
    buf[1] = '8' - fromY;
    buf[2] = '-';
    buf[3] = 'a' + toX;
    buf[4] = '8' - toY;
    buf[5] = '\0';
}

// Check if path is clear for sliding pieces (rook, bishop, queen)
bool pathIsClear(char board[8][8], int fromX, int fromY, int toX, int toY) {
    int dx = (toX > fromX) ? 1 : (toX < fromX) ? -1 : 0;
    int dy = (toY > fromY) ? 1 : (toY < fromY) ? -1 : 0;
    int x = fromX + dx, y = fromY + dy;
    while (x != toX || y != toY) {
        if (board[y][x] != '.') return false;
        x += dx;
        y += dy;
    }
    return true;
}

// Check if a square is attacked by any piece of 'attacker'
bool isSquareAttackedBy(char board[8][8], int row, int col, char attacker) {
    // Knight attacks
    static const int knightD[8][2] = {
        {-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}
    };
    for (int i = 0; i < 8; i++) {
        int r = row + knightD[i][0], c = col + knightD[i][1];
        if (r >= 0 && r < 8 && c >= 0 && c < 8) {
            char p = board[r][c];
            if (isPlayerPiece(p, attacker) && toupper((unsigned char)p) == 'N')
                return true;
        }
    }

    // King attacks
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int r = row + dr, c = col + dc;
            if (r >= 0 && r < 8 && c >= 0 && c < 8) {
                char p = board[r][c];
                if (isPlayerPiece(p, attacker) && toupper((unsigned char)p) == 'K')
                    return true;
            }
        }
    }

    // Sliding pieces: directions 0-3 straight (rook/queen), 4-7 diagonal (bishop/queen)
    static const int dirs[8][2] = {
        {0,1},{0,-1},{1,0},{-1,0},{1,1},{1,-1},{-1,1},{-1,-1}
    };
    for (int d = 0; d < 8; d++) {
        int r = row + dirs[d][0], c = col + dirs[d][1];
        while (r >= 0 && r < 8 && c >= 0 && c < 8) {
            char p = board[r][c];
            if (p != '.') {
                if (isPlayerPiece(p, attacker)) {
                    char pt = toupper((unsigned char)p);
                    if (pt == 'Q') return true;
                    if (d < 4 && pt == 'R') return true;
                    if (d >= 4 && pt == 'B') return true;
                }
                break;
            }
            r += dirs[d][0];
            c += dirs[d][1];
        }
    }

    // Pawn attacks (a pawn on pawnSrcRow, col±1 attacks this square)
    int pawnSrcRow = (attacker == 'w') ? row + 1 : row - 1;
    for (int dc = -1; dc <= 1; dc += 2) {
        int c = col + dc;
        if (pawnSrcRow >= 0 && pawnSrcRow < 8 && c >= 0 && c < 8) {
            char p = board[pawnSrcRow][c];
            if (isPlayerPiece(p, attacker) && toupper((unsigned char)p) == 'P')
                return true;
        }
    }

    return false;
}

bool isInCheck(char board[8][8], char player) {
    char king = (player == 'w') ? 'K' : 'k';
    char opponent = (player == 'w') ? 'b' : 'w';
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (board[r][c] == king)
                return isSquareAttackedBy(board, r, c, opponent);
    return false;
}

// Check piece movement rules (ignoring check legality)
bool pieceMoveIsValid(char board[8][8], int fromX, int fromY, int toX, int toY) {
    if (fromX == toX && fromY == toY) return false;
    char piece = board[fromY][fromX];
    if (piece == '.') return false;
    char target = board[toY][toX];
    char player = isupper((unsigned char)piece) ? 'w' : 'b';

    // Can't capture own piece
    if (target != '.' && isPlayerPiece(target, player)) return false;

    int dx = toX - fromX, dy = toY - fromY;
    int absDx = abs(dx), absDy = abs(dy);
    char pt = toupper((unsigned char)piece);

    switch (pt) {
    case 'K':
        return absDx <= 1 && absDy <= 1;
    case 'N':
        return (absDx == 1 && absDy == 2) || (absDx == 2 && absDy == 1);
    case 'R':
        if (dx != 0 && dy != 0) return false;
        return pathIsClear(board, fromX, fromY, toX, toY);
    case 'B':
        if (absDx != absDy) return false;
        return pathIsClear(board, fromX, fromY, toX, toY);
    case 'Q':
        if (dx != 0 && dy != 0 && absDx != absDy) return false;
        return pathIsClear(board, fromX, fromY, toX, toY);
    case 'P': {
        int dir = (player == 'w') ? -1 : 1;
        int startRow = (player == 'w') ? 6 : 1;
        if (dx == 0) {
            if (dy == dir && target == '.') return true;
            if (dy == 2 * dir && fromY == startRow && target == '.'
                && board[fromY + dir][fromX] == '.')
                return true;
        } else if (absDx == 1 && dy == dir) {
            if (target != '.' && !isPlayerPiece(target, player)) return true;
        }
        return false;
    }
    }
    return false;
}

// Make a move, handling pawn promotion (auto-queen). Returns captured piece.
// Caller must save board[fromY][fromX] BEFORE calling this for undo with promotion.
char makeMove(char board[8][8], int fromX, int fromY, int toX, int toY) {
    char captured = board[toY][toX];
    char piece = board[fromY][fromX];
    board[toY][toX] = piece;
    board[fromY][fromX] = '.';
    // Pawn promotion
    if (toupper((unsigned char)piece) == 'P') {
        if ((isupper((unsigned char)piece) && toY == 0) ||
            (islower((unsigned char)piece) && toY == 7)) {
            board[toY][toX] = isupper((unsigned char)piece) ? 'Q' : 'q';
        }
    }
    return captured;
}

// Undo a move, restoring original piece (handles promotion) and captured piece
void undoMove(char board[8][8], int fromX, int fromY, int toX, int toY,
              char captured, char origPiece) {
    board[fromY][fromX] = origPiece;
    board[toY][toX] = captured;
}

// Check if move is legal: valid piece move + doesn't leave own king in check
bool moveIsValid(char board[8][8], int fromX, int fromY, int toX, int toY, char player) {
    if (!isPlayerPiece(board[fromY][fromX], player)) return false;
    if (!pieceMoveIsValid(board, fromX, fromY, toX, toY)) return false;
    // Temporarily make move, check if own king is in check
    char orig = board[fromY][fromX];
    char cap = makeMove(board, fromX, fromY, toX, toY);
    bool inCheck = isInCheck(board, player);
    undoMove(board, fromX, fromY, toX, toY, cap, orig);
    return !inCheck;
}

bool isCheckmate(char board[8][8], char player) {
    if (!isInCheck(board, player)) return false;
    for (int fy = 0; fy < 8; fy++)
        for (int fx = 0; fx < 8; fx++) {
            if (!isPlayerPiece(board[fy][fx], player)) continue;
            for (int ty = 0; ty < 8; ty++)
                for (int tx = 0; tx < 8; tx++)
                    if (moveIsValid(board, fx, fy, tx, ty, player))
                        return false;
        }
    return true;
}

// Solve mate-in-2 and print the solution
bool solveMateIn2(char board[8][8], char player) {
    char opponent = (player == 'w') ? 'b' : 'w';
    char buf[8];

    for (int fromY = 0; fromY < 8; fromY++) {
        for (int fromX = 0; fromX < 8; fromX++) {
            if (!isPlayerPiece(board[fromY][fromX], player)) continue;

            for (int toY = 0; toY < 8; toY++) {
                for (int toX = 0; toX < 8; toX++) {
                    if (!moveIsValid(board, fromX, fromY, toX, toY, player)) continue;

                    char orig1 = board[fromY][fromX];
                    char cap1 = makeMove(board, fromX, fromY, toX, toY);

                    if (isCheckmate(board, opponent)) {
                        moveToStr(buf, fromX, fromY, toX, toY);
                        printf("Mate in 1: %s (%c)\n", buf, orig1);
                        undoMove(board, fromX, fromY, toX, toY, cap1, orig1);
                        return true;
                    }

                    bool allResponsesMated = true;
                    bool opponentHasResponse = false;

                    for (int ofy = 0; ofy < 8 && allResponsesMated; ofy++) {
                        for (int ofx = 0; ofx < 8 && allResponsesMated; ofx++) {
                            if (!isPlayerPiece(board[ofy][ofx], opponent)) continue;
                            for (int oty = 0; oty < 8 && allResponsesMated; oty++) {
                                for (int otx = 0; otx < 8 && allResponsesMated; otx++) {
                                    if (!moveIsValid(board, ofx, ofy, otx, oty, opponent)) continue;

                                    char orig2 = board[ofy][ofx];
                                    char cap2 = makeMove(board, ofx, ofy, otx, oty);
                                    opponentHasResponse = true;

                                    bool canMateHere = false;
                                    for (int mfy = 0; mfy < 8 && !canMateHere; mfy++) {
                                        for (int mfx = 0; mfx < 8 && !canMateHere; mfx++) {
                                            if (!isPlayerPiece(board[mfy][mfx], player)) continue;
                                            for (int mty = 0; mty < 8 && !canMateHere; mty++) {
                                                for (int mtx = 0; mtx < 8 && !canMateHere; mtx++) {
                                                    if (!moveIsValid(board, mfx, mfy, mtx, mty, player)) continue;
                                                    char orig3 = board[mfy][mfx];
                                                    char cap3 = makeMove(board, mfx, mfy, mtx, mty);
                                                    if (isCheckmate(board, opponent)) {
                                                        canMateHere = true;
                                                    }
                                                    undoMove(board, mfx, mfy, mtx, mty, cap3, orig3);
                                                }
                                            }
                                        }
                                    }

                                    undoMove(board, ofx, ofy, otx, oty, cap2, orig2);
                                    if (!canMateHere) allResponsesMated = false;
                                }
                            }
                        }
                    }

                    undoMove(board, fromX, fromY, toX, toY, cap1, orig1);

                    if (allResponsesMated && opponentHasResponse) {
                        moveToStr(buf, fromX, fromY, toX, toY);
                        printf("Key move: %s (%c)\n", buf, orig1);

                        // Print all responses and mating moves
                        orig1 = board[fromY][fromX];
                        cap1 = makeMove(board, fromX, fromY, toX, toY);
                        for (int ofy = 0; ofy < 8; ofy++) {
                            for (int ofx = 0; ofx < 8; ofx++) {
                                if (!isPlayerPiece(board[ofy][ofx], opponent)) continue;
                                for (int oty = 0; oty < 8; oty++) {
                                    for (int otx = 0; otx < 8; otx++) {
                                        if (!moveIsValid(board, ofx, ofy, otx, oty, opponent)) continue;
                                        char orig2 = board[ofy][ofx];
                                        char cap2 = makeMove(board, ofx, ofy, otx, oty);
                                        moveToStr(buf, ofx, ofy, otx, oty);
                                        printf("  If %s (%c): ", buf, orig2);
                                        for (int mfy = 0; mfy < 8; mfy++) {
                                            for (int mfx = 0; mfx < 8; mfx++) {
                                                if (!isPlayerPiece(board[mfy][mfx], player)) continue;
                                                for (int mty = 0; mty < 8; mty++) {
                                                    for (int mtx = 0; mtx < 8; mtx++) {
                                                        if (!moveIsValid(board, mfx, mfy, mtx, mty, player)) continue;
                                                        char orig3 = board[mfy][mfx];
                                                        char cap3 = makeMove(board, mfx, mfy, mtx, mty);
                                                        if (isCheckmate(board, opponent)) {
                                                            moveToStr(buf, mfx, mfy, mtx, mty);
                                                            printf("%s (%c)#  ", buf, orig3);
                                                        }
                                                        undoMove(board, mfx, mfy, mtx, mty, cap3, orig3);
                                                    }
                                                }
                                            }
                                        }
                                        printf("\n");
                                        undoMove(board, ofx, ofy, otx, oty, cap2, orig2);
                                    }
                                }
                            }
                        }
                        undoMove(board, fromX, fromY, toX, toY, cap1, orig1);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

int main() {
    printf("Position:\n");
    printBoard(initialBoard);
    printf("\n");

    if (solveMateIn2(initialBoard, 'w')) {
        printf("\nSolution found: Mate-in-2 for white\n");
    } else {
        printf("\nNo solution found: No mate-in-2 for white\n");
    }

    return 0;
}
