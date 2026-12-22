# Experiments

Seven runs were devoted to Petty chess. The White non-loss strategy was completed in run 05. The Black strategy was completed in run 07, when the draw was verified from the initial position. Baby and Jacobs–Meirovitz were solved in a separate run between Petty runs 02 and 03.

[Algorithms](algorithms.md) · [Compute and costs](compute-and-costs.md) · [Petty proof](../petty/PROOF.md)

## Progress from the opening

From run 02 onward, a list of positions still in need of a defense was maintained for each proposed strategy. Each distinct board was counted once per side, even when reached through several openings. The counts below were taken after any changes to earlier moves.

| Run | White positions open after 1.b3 | Black positions open across all starts |
|---|---:|---:|
| 02 | 226 | 19,199 |
| 03 | 212 | 14,686 |
| 04 | 65 | 9,083 |
| 05 | 0 | 4,663 |
| 06 | 0 | 166 |
| 07 | 0 | 0 |

Positions were counted at different depths and varied greatly in difficulty. The counts cannot be converted into a percentage of work completed. A position could also be removed from the list by changing an earlier move, without its value ever being determined.

## 01 · Selecting a first move

Short defenses were compared before an unrestricted strategy was available. Among strategies sufficient to survive Black’s first 12 turns, the smallest opening tree through Black’s sixth turn was obtained only with **1.b3**. In that tree, 13,956 visits to White positions were counted through that layer. Repeated positions were counted separately when reached by different histories.

Every minimum-size plan failed when survival through Black’s 13th turn was required. The first move was retained as a promising candidate, but the later choices had to be reconsidered. In parallel, endgame tables were built through six pieces under the [four-promotion rules](../petty/RULES.md).

## 02 · Extending the search beyond a move limit

A forced mate by either side on or before its own 17th turn was ruled out. The same board was reached after **1.b3 Ne4 2.d3 Nd6** and **1.d3 Nc4 2.b3 Nd6**. By exploiting this transposition, the last two openings in the bounded test were covered together.

No unrestricted draw could be inferred from survival for 17 turns. Two longer-term strategies were therefore tracked separately. In a sample of 512 unresolved Black positions, the list was reduced to 445 in one round of search. After new replies were generated in the next round, 893 positions were left. By reselecting moves from the recorded alternatives, that number was reduced only to 892. In later runs, earlier decisions were revisited so that expensive branches could be avoided altogether.

## 03 · Testing GPU acceleration

Two ways of handling White promotions were compared in a nine-piece endgame won by Black after **18.Rxb2 Rxb2**. In the smaller calculation, a promotion into an uncomputed material class was allowed if an immediate legal capture or pawn move by Black could be shown to return play to a verified Black win. All 325,076 promotion replies in the resulting proof were covered.

| Endgame calculation | 128-vCPU host | NVIDIA L40S host |
|---|---:|---:|
| 7,560 material classes | 266.52 s | 93.08 s |
| 2,779 classes with the promotion shortcut | 25.11 s | 11.40 s |

Timing was started with the class lists and six-piece tables already prepared. Strategy extraction and replay were included. Identical proof bytes were obtained on the two hosts for each row. The largest saving was obtained by reducing the number of classes. The 23.4-fold difference between the slowest and fastest configurations was measured on this endgame alone. In the revised defense after **1.b3 b4 2.a3 a4 3.axb4 cxb4 4.d3 d4 5.Nb2**, the lost position was avoided by replacing **18.Rxb2** with **18.Kd2**.

Move ordering was also tested on 2,048 positions with equal search limits. With no hints, 58 positions were certified. With Fairy-Stockfish hints, 98 were certified. With a learned model, 105 were certified. Forty were solved only with the model and 33 only with the engine in the paired comparison. No clear advantage was established for either source of hints.

## 04 · Reusing verified positions

The same 737 positions were tested with and without an in-memory index of previously verified decisions. With the index, 286 positions were certified, compared with 144 without it. A 2.11-fold increase in verified positions per CPU-hour was measured over search, export and replay. The cost of constructing the original proofs and loading the index was excluded.

Less benefit was obtained from caching failed attempts. On a separate set of 128 positions, only three additional positions were certified when the cache was enlarged from 96 MiB to 1.5 GiB per worker. With direct SSD reads, 132.09 seconds were needed for a 64-position search that was completed in 29.36 seconds with a warm cache.

A further shortcut was tested on those 64 positions. Matches were provisionally accepted on the basis of an eight-bit fingerprint. All 33 apparent successes were rejected when the full position keys were checked.

A draw was established after **1.b3 b4 2.a3 a4 3.axb4 cxb4 4.d3**. All 15 Black replies were covered for White, and **4…axb3** was verified for Black. The value of the initial position was still unknown.

## 05 · Completing the White strategy

The last gap in White’s strategy was closed in the line beginning **1.b3 a4 2.b4 cxb4 3.d3 a3**. In a proposed continuation with **4.Be3**, an eight-piece position was proved lost for White. That particular line was ruled out. With **4.Bd2** substituted earlier, most of the previously verified continuations could be retained.

Of the 65 outstanding positions, 63 were covered by direct replays. The remaining two were covered by joining shorter strategies to previously checked continuations. The entire White strategy was then replayed from the starting position. All **7,438,673,748 legal Black replies** were regenerated. A forced Black win was thereby excluded.

## 06 · Covering the Black openings

Complete defenses were verified against **1.c3**, **1.e3** and **1.Nc3**. Of the 166 unresolved positions in the other four openings, 112 were reached from more than one opening. Every remaining position reached after **1.Ne3** was also reached after **1.a3**.

Search effort could therefore be shared across openings. After each proposed change, the reachable positions were recomputed from all seven starts so that a gap reopened in another line would be counted.

## 07 · Closing the last gap

In the [last critical line](../petty/PROOF.md#the-last-gap), **9…Nxe4** was replaced by **9…Nb3**, leaving the White pawn blocked on e4. Only **10.Re1** and **10.Nb4** were legal. Both were answered with **10…Kc5**. With this substitution, three unresolved continuations after the capture were bypassed. The new continuations were checked in their place.

The same 4,663 positions inherited from run 05 were accounted for at both Black checkpoints.

| Treatment of the inherited position | After run 06 | After run 07 |
|---|---:|---:|
| Direct proof obtained | 3,949 | 4,058 |
| Different move verified at that position | 3 | 6 |
| Position bypassed by an earlier move | 545 | 599 |
| Still open | 166 | 0 |

A complete replay was still required for each opening. All 25 proof tapes were checked with two move generators. For the final assembly, [22 earlier replay results](../petty/evidence/reused) were reused after the inputs and verifier sources had been matched. The last three tapes were replayed and the endgame safety check was repeated. [All seven openings were covered](../petty/evidence/finalcheck). Eight [deliberately corrupted test cases](../petty/evidence/negative4) were rejected.

For a [fresh verification](../petty/VERIFICATION.md), all 25 tapes are replayed from scratch.

## S01 · Baby and Jacobs–Meirovitz

In a separate five-variant search, the two 5×5 games were solved on the same rented machine and a local workstation. Completed Baby strategies could be reused at matching positions in Jacobs–Meirovitz because the same move and draw rules were used.

In [Baby](../5x5-supplement/BABY.md#how-the-witnesses-were-found), **1.a3** was verified for White. For Black, 13 candidate defenses were split into 116 searches, of which 77 were completed on the first pass. Against **1.e3**, the search was split into smaller tasks as far as the 21st ply.

In [Jacobs–Meirovitz](../5x5-supplement/JACOBS.md#the-last-obstruction-and-its-resolution), **1.c3** was verified for White. The defense against that same move was the last to be completed for Black. A group of 19 mutually connected positions was resolved by checking every exit from a repeating king maneuver. Both games can be [verified offline](../5x5-supplement/README.md#verify-both-results).
