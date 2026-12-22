# Algorithms

Each draw was proved in two parts. For White, one opening move was selected and a defense was found against every legal Black reply. A separate strategy was found for Black against every legal White opening and continuation. A forced win for either player was thereby ruled out.

The methods are described below for [Petty chess](../petty/RULES.md). Differences in the [5×5 proofs](#smaller-boards) are described at the end. Measurements and unsuccessful trials are reported in [Experiments](experiments.md).

## One move against every reply

The side for which a non-loss was being proved is called the *defender*. At each defender position, one legal move was selected. Every legal reply to that move was then generated. The same requirement was applied at each subsequent defender position. A line could be stopped at a safe terminal result, a bare opposing king, or a verified safe endgame.

For example, **1.b3** was selected for White. All seven legal Black replies had to be covered. After **1…c4**, only one White answer was needed. With **2.d3** selected, all nine Black replies had to be covered in turn. The [opening choices](../petty/PROOF.md#the-two-strategies) can be inspected directly.

Positions reached by different move orders were merged when the board and side to move matched exactly. For example, the same Black decision is reached after **1.a3 a4 2.d3** and **1.d3 a4 2.a3**. A single continuation could be used for both openings. White positions were also searched with the same code as Black positions by exchanging colors and reversing the ranks.

## Ranked search

Candidate moves were ordered by short tactical searches, engine suggestions and previously successful choices. Particularly costly branches were often avoided by trying moves for which most replies were already covered.

In the [ranked search](../petty/solver/sieve.h), extra effort was reserved for the hardest replies. For example, with seven unresolved replies and a search rank of *r* ≥ 2, the following limits were applied under the default rule.

1. At rank *r* − 2, at least four of the seven replies had to be covered.
2. At rank *r* − 1, all but one of the remaining replies had to be covered.
3. At the full rank *r*, any remaining reply had to be covered.

In this way, a long forcing line could be followed without the same effort being spent on every side branch. Rank was used to limit branching effort. No bound on game length was implied.

Failed attempts were cached to avoid repeated work. A candidate could be abandoned on the strength of a heuristic or a search limit. A loss could never be certified that way. For every move retained in the proof, all legal opposing replies were regenerated during verification.

## Cycles and shared strategies

A repeated position can be used safely only if every route out of the cycle has also been covered. During recursive search, a return to an unfinished ancestor was recorded as a dependency. The dependent choices were withheld from other searches until the group had been closed. If the proposed defense failed, dependent choices were rolled back.

Larger sets of mutually dependent positions were resolved by a *greatest fixed point* calculation. Given a set of candidate defender positions and a set of previously verified safe positions, the following procedure was used.

1. All nonterminal candidate positions were provisionally retained. Stalemates were accepted and positions in which the defender was checkmated were rejected.
2. A move was discarded if even one opposing reply led outside the retained set and the verified safe positions. Safe terminal outcomes were accepted directly.
3. Any nonterminal position without a remaining move was removed. The test was repeated until no more positions could be removed.

One surviving move was then selected at each retained position. A finite loss would require an uncovered exit or a checkmated defender, both of which were excluded by the check. Infinite play is drawn under the stated rules. Positions removed during this calculation could still be saved by other moves or additional verified continuations.

## Reusing earlier work

At a position shared by two complete non-loss strategies for the same side, either certified move could be selected. All replies to either choice were already covered by the union of the strategies. After each change, reachable positions were recomputed from the opening. This argument is specific to non-loss. A forced win would also require proof of progress toward mate.

A separate question was used to prioritize difficult positions. If just one additional position could be proved safe, which earlier defenses would be completed? For a candidate move, the sets of sufficient assumptions were intersected across all replies. For the defender’s choice, the sets were combined by union across alternative moves. A particularly useful assumption could then be tested directly. If it failed, an earlier decision could be changed, as in run 05 of [Experiments](experiments.md).

## Endgames and the draw clock

[Endgame tables](../petty/verifier/ENDINGS.md) were constructed for positions with up to six pieces, including both kings. The calculation was ordered first by the number of pieces and then by the total distance of the pawns from promotion. With each capture, the first quantity is reduced. With each noncapturing pawn move, the second is reduced. In this order, every move that resets the 100-ply clock can be evaluated using an earlier result. Within each group, results were propagated backward through quiet moves.

The first transition from seven pieces to six must be a capture. The reversible-move count is therefore reset to zero, so a fresh-clock table entry can be used at that point.

For verification, only the safety guarantees of the table labels were required. For a draw, safety was checked for both sides. For a win, only the favored side’s ability to avoid defeat had to be checked. In [74,683 exceptional positions](../petty/verifier/phase7/safety/README.md), a separate check was needed because one quiet move had already been played. With only 99 plies left, a draw could sometimes be claimed before a loss that would have been forced with a fresh clock. Checkmate on the last ply was given priority over a draw claim.

## From search results to a proof

During discovery, a partial strategy could be stopped at an explicit list of positions assumed safe. Those assumptions had to be discharged before the strategy could be accepted. For the [last knight maneuver](../petty/solver/README.md#reconstruct-the-final-knight-maneuver), 38 Black choices and 329 White replies can be inspected with 177 such positions supplied as assumptions.

For the full proof, the selected moves were encoded by their indices in a deterministic ordering of legal moves. One compressed tape was produced for White and 24 for Black. The opening coverage and connections between tapes were checked separately. Legal moves were regenerated by two readers, one with a square array and one with bitboards. The endgame data and indexing conventions were shared. The [verification totals](../petty/PROOF.md#what-was-checked) were summed across tapes. A board reached in more than one tape could be counted more than once.

The [standalone solver](../petty/solver/README.md) can be used to search individual positions and replay small examples. The original distributed search environment is omitted. For [full verification](../petty/VERIFICATION.md), the proof tapes and endgame archive are required. No search cache, engine evaluation or language model is needed.

## Smaller boards

In [Baby](../5x5-supplement/BABY.md) and [Jacobs–Meirovitz](../5x5-supplement/JACOBS.md), endgame tables were used during discovery. The required continuations were expanded into explicit moves, so both proofs can be checked offline without the tables.

A small example of cyclic defense can be seen in [Jacobs–Meirovitz](../5x5-supplement/JACOBS.md#the-last-obstruction-and-its-resolution). In a group of 19 positions, the Black king was moved back and forth between e4 and e5. Of the legal White replies, 40 stayed within the group and 115 led out to 91 distinct positions. All of those exits were covered in the complete proof. The cycle can be inspected with the [opening checker](../5x5-supplement/src/check_cycle.py).
