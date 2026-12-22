# Results

**Petty chess has been weakly solved as a draw under perfect play.** With **1.b3**, White is guaranteed at least a draw against any defense. For Black, a non-losing strategy has been verified against every legal first move, including **1.b3**. A forced win has therefore been ruled out for both sides.

Two 5×5 variants, Baby and Jacobs–Meirovitz chess, have also been weakly solved as draws. In all three games, seven legal first moves are available to White. One proven drawing move for each game is shown below.

| Variant | Board | Result | Proven drawing move for White | Opposing replies checked |
|---|---|---|---|---:|
| [Petty](petty/PROOF.md) | 5×6 | Draw | **1.b3** | 137,970,434,994 |
| [Baby](5x5-supplement/BABY.md) | 5×5 | Draw | **1.a3** | 45,567,574 |
| [Jacobs–Meirovitz](5x5-supplement/JACOBS.md) | 5×5 | Draw | **1.c3** | 46,718,837 |

## What was proved about the Petty opening?

The two strategies can be followed together. After **1.b3**, all seven legal Black replies are covered by White’s strategy. In Black’s strategy, **1…b4** is selected. All 14 legal continuations by White are then covered by Black’s defense, including **2.a3**, the move selected in White’s strategy. A draw under perfect play has therefore also been established for the position after **1.b3 b4 2.a3**.

Less has been established about the other six first moves. After **1.a3**, for example, a White win has been ruled out by the defense beginning **1…a4**. A Black win has yet to be proved or ruled out. Whether **1.b3** is the only drawing first move is therefore an open question.

This distinction is central to a *weak solution*. The result has been established from the starting position. A game-theoretic value has not been assigned to every legal position.

## Relation to earlier solutions

In 2013, a draw was proved for [Gardner chess](https://arxiv.org/abs/1307.7118) by Mehdi Mhalla and Frédéric Prost. On the same 5×5 board, a forced mate in 25 moves for White was reported for [Mallett chess](https://membres-lig.imag.fr/prost/MiniChessResolution/), in which White is given two knights and Black two bishops.

A larger board was used in [Roger Sayle’s 2024 solution of Los Alamos chess game 2](https://doi.org/10.3233/ICG-240247). A forced win in 21 moves was established for Black from a particular 6×6 position. In the historical game, White’s queen had been removed and White’s first move, P–K3, had already been played.

For Petty, the full starting material of ten pieces per side was retained, and no opening move was imposed. Under the [rules used here](petty/RULES.md), pawns advance one square and may be promoted to a queen, rook, bishop or knight even if a piece of that type is still on the board. The variant in which promotion is restricted to missing pieces was excluded.

No earlier published solution was found for Petty, Baby or Jacobs–Meirovitz chess under the rules specified here. References to earlier solutions are welcome.

## Scale of the proofs

After three plies (one move by each side and a second move by White), **457** legal move sequences were counted for [Petty](petty/verifier/phase7/seal/check.py), compared with **504** for Baby and **499** for Jacobs–Meirovitz. All three games begin with 20 pieces. On the Petty board, the two pawn ranks are separated by two empty ranks. On the 5×5 boards, they are separated by one.

Yet about **1,495 times** as many opposing replies were checked during replay of the Petty strategies as during replay of both 5×5 proofs combined. Of the 138 billion replies checked for Petty, **94.6%** were checked in the verification of Black’s defense.

These figures measure the work recorded for particular proofs. In the [Petty totals](petty/evidence/totals), each defender board was counted once per proof tape. The same board could be counted on multiple tapes. Separate opening and endgame checks were excluded. In the [5×5 proofs](5x5-supplement/README.md), the seven Black defenses for each game were merged before replay. Neither the relative sizes of the game trees nor the minimum cost of solving the games can be inferred from the ratio.

[Cloud compute costs](methodology/compute-and-costs.md) were estimated at **$376 for Petty** and **$5.21 for the two 5×5 games combined**. Unsuccessful searches and verification were included. Model usage, local hardware, storage, network charges and taxes were excluded.

## Verification status

The combined [Petty check](petty/evidence/finalcheck) was completed on December 19, 2026. Results from 22 earlier tape replays were matched to the archived inputs, the final three tapes were replayed, and the endgame safety checks were repeated.

All 25 tapes can be [replayed from scratch](petty/VERIFICATION.md) using 41.6 GB of external proof data. Both [5×5 proofs](5x5-supplement/README.md) can be verified offline from this repository. No model access or repetition of the original search is required.
