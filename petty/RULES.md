# Petty chess on a 5×6 board

## Starting position

White moves first. From White's side, the files run from a to e, left to right, and the ranks from 1 to 6, near to far. Both back ranks have the same piece order from the a-file to the e-file.

| Rank | a | b | c | d | e |
|---:|:---:|:---:|:---:|:---:|:---:|
| 6 | ♛ | ♚ | ♝ | ♞ | ♜ |
| 5 | ♟ | ♟ | ♟ | ♟ | ♟ |
| 4 | · | · | · | · | · |
| 3 | · | · | · | · | · |
| 2 | ♙ | ♙ | ♙ | ♙ | ♙ |
| 1 | ♕ | ♔ | ♗ | ♘ | ♖ |

The starting position in Forsyth–Edwards notation is `qkbnr/ppppp/5/5/PPPPP/QKBNR w - - 0 1`.

## Legal moves

Players alternate turns. Kings, queens, rooks, bishops and knights move and capture as in standard chess. A move may neither leave nor put the moving player's king in check. There is no castling.

Pawns advance one square into an empty square and capture one square diagonally forward. White moves toward rank 6 and Black toward rank 1. There is no initial double step or en passant capture.

A pawn reaching the last rank must immediately become a queen, rook, bishop or knight of its own color. All four choices are available even if the player already has a piece of that type.

## Game outcomes

A player with no legal move loses if in check and draws otherwise. Checkmate takes precedence over a draw on the same move.

This project uses the following draw conventions.

- A draw can be claimed when the same position occurs for the third time. The pieces and their colors must match on every square, with the same player to move. The occurrences need not be consecutive.
- A player can claim a draw after 100 consecutive half-moves without a pawn move or capture, or by declaring a legal move that would complete that sequence. One half-move is one turn by one player. Each pawn move or capture resets the count to zero.
- Play that continues forever is drawn.

## Rule sources

The setup and movement rules follow [Sullivan and Bodlaender's description of Petty Chess](https://www.chessvariants.com/small.dir/petty.html). This project uses unrestricted promotion, as in [Fairy-Stockfish's Petty variant](https://github.com/fairy-stockfish/Fairy-Stockfish/blob/master/src/variants.ini). The optional rule restricting promotion to missing pieces is outside the scope of these proofs.
