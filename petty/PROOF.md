# Petty chess is a draw under perfect play

**White can avoid defeat with 1.b3. Black can avoid defeat against all seven first moves.** Together, these strategies prove that the [initial position](RULES.md) has game-theoretic value **draw**. The combined computer verification passed on December 19, 2026.

This is a *weak solution*. It supplies strategies from the starting position. It also settles the position after 1.b3, where both players can hold. A defense against another first move rules out a White win there, but leaves open whether Black can win.

[Verify the result](VERIFICATION.md) · [Opening decisions](evidence/opening) · [Final check](evidence/finalcheck) · [Search code](solver/README.md)

## The two strategies

White starts with **1.b3**. Black has seven replies. The first two White turns of the [recorded strategy](evidence/opening) are short enough to inspect directly.

| Black plays | White answers |
|---|---|
| 1…a4 | 2.b4 |
| 1…b4 | 2.a3 |
| 1…c4 | 2.d3 |
| 1…d4 | 2.a3 |
| 1…e4 | 2.a3 |
| 1…Nc4 | 2.bxc4 |
| 1…Ne4 | 2.a3 |

Black must cover every legal White first move. For three openings the certificate starts immediately after White moves. In the other four, a separate opening check supplies Black's move and enumerates every legal White reply before turning the resulting positions over to the certificates.

| White plays | Black answers | Start of certificate coverage |
|---|---|---|
| 1.a3 | 1…a4 | All 8 White second moves |
| 1.b3 | 1…b4 | All 14 White second moves |
| 1.c3 | 1…b4 | Directly after 1.c3 |
| 1.d3 | 1…a4 | All 9 White second moves |
| 1.e3 | 1…b4 | Directly after 1.e3 |
| 1.Nc3 | 1…b4 | Directly after 1.Nc3 |
| 1.Ne3 | 1…d4 | All 8 White second moves |

The [opening checker](verifier/phase7/seal/check.py) compares two move generators on all 513 nonempty move sequences through three plies. It then checks that the [branch index](verifier/phase7/seal/seal4/branches) accounts for all seven first moves and all 39 required second moves. Some sequences reach the same board. For example, 1.a3 a4 2.d3 and 1.d3 a4 2.a3 share a certificate. For four other sequences, a [short connecting strategy](verifier/phase7/whole/manor/actions) links the opening to two certificates. Its [checker](verifier/phase7/stitch/check.py) verifies every exit.

## Why the strategies suffice

Fix the player whose safety we want to prove. At every new decision the checker requires one legal move for that player. It then enumerates **every legal reply** by the opponent. Each resulting decision must be covered in turn, repeat an already covered board with the same side to move, or reach a safe ending.

Suppose the opponent could nevertheless force a win. A line ending in checkmate would be finite. On that line the checker would encounter an uncovered reply, an unsafe ending or a checkmated defender. Each causes rejection. A cycle cannot hide an exit because all opposing moves from the cycle are examined. If play continues forever it is drawn. Earlier draw claims can only help the player trying to avoid defeat.

The two strategies are checked separately. Each may choose a different continuation after a different opening history. Neither needs to win against a mistake.

### Endgame boundaries

A player with only a king cannot deliver checkmate. For other endings, the opening traversal can stop when material drops to six pieces. The move crossing that boundary must be a capture, so the reversible-move count starts at zero.

A [separate test](verifier/phase7/safety/closure.cpp) checks the safety implied by the table labels. A drawn entry must protect both sides. A decisive entry only needs to protect the favored side from losing. The test verifies one safe move on the defender's turn and all replies on the opponent's turn, accounting for mate and stalemate.

Some quiet moves use one ply of the 100-ply allowance and reach a position whose fresh-clock label alone would be insufficient. The [clock check](verifier/phase7/safety/clock.cpp) examines the remaining 99 plies, including checkmate on the last ply. Across 511 material classes the test covered 26,697,915,890 legal symmetry-reduced entries, 235,947,828,879 replies and 74,683 clock exceptions. The result depends on the [stated draw and promotion rules](RULES.md).

## What was checked

Each *tape* encodes the defender's choices in a deterministic traversal order. The readers regenerate the legal moves. They compare exact board keys when merging repeated positions.

| Strategy | Tapes | Defender boards | Opposing replies | Endgame visits |
|---|---:|---:|---:|---:|
| White | 1 | 3,953,981,824 | 7,438,673,748 | 622,836,610 |
| Black | 24 | 61,509,042,817 | 130,531,761,246 | 13,242,416,933 |
| **Sum** | **25** | **65,463,024,641** | **137,970,434,994** | **13,865,253,543** |

[Per-tape totals](evidence/totals) deduplicate boards within each tape. Different tapes can overlap. The totals exclude the separate opening and connecting steps and do not measure the size of the game.

The original mailbox and bitboard readers agreed on each tape. They use different move generators and share endgame data and indexing conventions. The [final assembly](evidence/finalcheck) matched [22 earlier replays](evidence/reused) to the archived inputs, replayed the last three tapes and repeated the endgame safety test. The [fresh replay procedure](VERIFICATION.md) runs all 25 anew.

## The last gap

One critical line began **1.a3 a4 2.Qa2 c4 3.e3 Ne4 4.Nc3 Rd6 5.Qa1 Qa5 6.Rd1 d4 7.Na2 d3 8.c3 Nc5 9.e4**. Instead of capturing on e4, Black leaves the pawn blocked and plays **9…Nb3**. White has only **10.Re1** and **10.Nb4**. Black answers either with **10…Kc5**.

The [worked example](solver/README.md) lets a reader follow all 38 Black decisions and 329 White replies in that part of the search. The example treats 177 distinct exits as assumptions. The proof for 1.a3 a4 2.Qa2 comes from replaying the full `archway` tape from that opening, which can choose different moves deeper in the line.
