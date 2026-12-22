# Baby chess is drawn

The game starts at `kqbnr/ppppp/5/PPPPP/RNBQK` with White to move. Pawns advance one square and promote to Q, R, B or N. There is no castling or en passant. The [Gardnerfish documentation](https://membres-lig.imag.fr/prost/MiniChessResolution/Gardner/index.html) identifies this array under the single-step, no-castling convention. The historical game is documented in [Pritchard's encyclopedia, chapter 13](https://www.jsbeasley.co.uk/encyc/111119.pdf#page=3). Counting legal histories gives 7, 53, 504, 4,707, 50,814, 547,315 and 6,501,717 through seven plies.

**White can hold with 1.a3. Black can hold against all seven starts.** These two guarantees establish equality. A policy selects one legal move at each decision and includes the destinations of every legal reply. Starting inside that set, no player following the policy can reach the first position in which they are mated. Plays that never end and earlier draws by repetition or a move limit are safe. The only material shortcut is that a lone enemy king can never deliver check. The combined certificates give a weak solution from the specified starting position.

## Independent replay

Run the commands below from `5x5-supplement/` on a little-endian 64-bit machine with Python 3.8 or later, a POSIX shell and a C++20 compiler supporting 128-bit integer arithmetic.

```sh
sh verify.sh baby
```

The script checks the certificate digests, compiles the [decoder](src/pack.cpp) and [independent checker](src/check.cpp), expands each certificate in temporary storage and replays both policies. Each compact file is a headerless stream of bytes, each holding the index of the selected legal move at the next new decision. The ordering is depth first, with moves sorted by source square, destination square and resulting piece (pawn, knight, bishop, rook, queen, king). Squares run from a1 across the first rank, then across each succeeding rank. A visited holder position is expanded once. The checker independently tests each decoded choice and traverses every legal opponent reply using a square-array move generator, without search heuristics or tablebases. A successful traversal covers every exit from any cycle. Expect `PASS baby draw`. The script removes its temporary files on exit. Allow approximately 1 GB of available RAM and 400 MB of temporary disk.

| Holder | Distinct decisions | Opponent replies | Edges to active ancestors | Other revisits | Peak stack frames |
|---|---:|---:|---:|---:|---:|
| White | 863,055 | 1,210,498 | 47,716 | 299,518 | 64 |
| Black | 14,307,111 | 44,357,076 | 1,951,248 | 28,085,496 | 65,798 |

Both original decoded policies had zero duplicate decisions and every row was reached. The supplied compact certificates are [White](proof/baby-w) (863,055 bytes) and [Black](proof/baby-b.parts) (14,307,111 bytes). The script joins the numbered Black certificate parts in order. The SHA-256 digests for the complete files are recorded in [SHA256SUMS](SHA256SUMS).

The seven separately checked Black policies were merged and trimmed. At an overlap either certified action suffices, since all its legal continuations belong to the union. Reachability trimming removed 1,007,050 of the 15,314,161 input rows, counting duplicates. The full replay checks closure again after this choice. The table gives historical pre-merge branch statistics. The included final policy can choose another certified move at some overlapping positions.

| White start | One safe Black reply | Decisions before merging | Replies before merging |
|---|---|---:|---:|
| a2a3 | b4a3 | 327,422 | 467,091 |
| b2b3 | e4e3 | 2,710,354 | 4,951,278 |
| c2c3 | b4c3 | 1,528,194 | 2,752,049 |
| d2d3 | c4c3 | 685,924 | 1,015,510 |
| e2e3 | d4e3 | 9,846,589 | 36,664,344 |
| b1a3 | b4a3 | 75,059 | 94,392 |
| b1c3 | b4c3 | 140,619 | 177,770 |

## How the witnesses were found

* The White search exploited a transposition. After 1.a3, the sequences b4b3 c2c3 d4d3 e2e3 and d4d3 e2e3 b4b3 c2c3 reach exactly the same position. Reusing one solution shortened the other search to one expansion. Every other Black deviation is still covered.
* The Black search split 13 candidate defenses into 116 third-ply tasks. Of these, 77 closed on the first pass. The remaining searches reused proven decisions across branches and restarted with different move orders and proof-number estimates. Fairy-Stockfish suggested continuations to try. Only full coverage of all opponent moves qualified a candidate.
* For 1.e3 the search split as far as the 21st ply. The six-man tables located a holding capture in `1kN2/p4/p3p/4K/B4` with Black to play. After Kxc5, an explicit policy covers the endgame. Two other difficult positions, `1kb1B/p3N/p3p/4K/5` and `1kb2/p3N/p2Kp/5/B4`, required 712,415 and 4,697,914 decisions in the first and second expanded witnesses. Favoring moves whose replies were already covered reduced the cost of expanding these tables. The [expander](src/expand.cpp) supplies real moves to the checker.
* Directly expanding every table hit made some exploratory policies exceed 15 million rows per branch. Replaying promising prefixes with table-free workers usually produced smaller proofs. Explicit traversal stacks were necessary for exporting deep endgame cycles.

## Resources

**18 min 37 s** elapsed to both final checks. Discovery used a 12-core ARM64 workstation with 36 GiB of RAM and a rented 192-vCPU ARM64 server with 768 GB of advertised RAM. Charging 1,110 seconds of server rental at $7.39/h gives approximately **$2.28** of compute.

| Work | Counted visits | Measured seconds |
|---|---:|---:|
| Local Black pilots | 80,000,004 | 255 summed job seconds |
| Local White searches and replay | 210,726,533 | 466 CPU |
| Server first split | 817,479,177 | 3,217 summed job seconds |
| Server shared search, first configuration | 3,505,519,847 | 20,242 CPU |
| Server table-assisted search | 228,822,514 | 802 CPU |
| Server shared search, second configuration | 471,517,343 | 1,411 CPU |
| Server separate e3 main search | 1,268,329,730 | 4,024 CPU |
| Table builds and audits | | 201 local and 2,152 server CPU |
| Local merge and final checks | | 17.4 CPU |

Counts include repeated positions. Job seconds overlap, and CPU rows are process counters. The table covers major phases, with additional costs from engine guidance, helper programs, aborted trials and exports. An unsuccessful export consumed about 1,419 CPU seconds. The six-man build occupied 7.72 GB on the server. The final local merge peaked at 1.96 GB resident and the larger verifier at 357 MB.

## Reproducing the discovery procedure

The included certificates let the proof be reproduced deterministically with the command above. The original discovery was an adaptive parallel search. The [proof-number search](src/pn.cpp), [parallel worker](src/worker.h), [job runner](src/farm.cpp), [tablebase builder](tb/build6.cpp) and [merge program](src/merge.cpp) are included for rediscovery experiments. Parallel execution order and heuristic choices affect search size and which strategy is found. Rediscovery uses the documented candidate branches and adaptive search rounds, with deterministic verification of the resulting policy. The repository does not automate the entire original adaptive search sequence.

White's initial search considered all seven responses to 1.a3, with budgets of nine million visits per response. The remaining five were subsequently searched after the suggested White reply with a budget of 30 million visits. The following candidate responses closed White's part of the proof.

| Black reply | White response |
|---|---|
| b4a3 | b1a3 |
| b4b3 | c2c3 |
| c4c3 | a3b4 |
| d4d3 | e2e3 |
| e4e3 | a3b4 |
| d5c3 | a3b4 |
| d5e3 | d2e3 |

The shared store retains completed strategies across overlapping tasks. Tentative ancestor cycles are committed only after all dependent obligations succeed. A failed task can contribute completed subgraphs to later work.

To rebuild the tools and generate the 116 initial Black search tasks, run

```sh
make search bin/check bin/pack
mkdir -p work
python3 src/initial_jobs.py baby > work/baby.jobs
```

The following reproduces one original independent Black task (with a 16-million-visit limit). A partial seed is saved if the search reaches the limit. Use the verifier on any complete exported policy.

```sh
mkdir -p work/baby
BITS=25 MODE=2 DAMP=0 LIMIT=16000000 PART=1 bin/pn 1 0 \
    kqbnr/ppppp/5/PPPPP/RNBQK work/baby/example.p a2a3 b4a3 b2a3
```

Run the generated jobs with the shared-memory runner using an appropriate worker count and dictionary size. For example, four workers with an initial dictionary of 2^25 slots use

```sh
EMIT=1 BITS=23 bin/farm 1 4 25 < work/baby.jobs
```

The historical first pass ran separate proof-number searches for these positions. The shared runner permits reusing discovered policies between jobs. Its input fields are output prefix, initial placement, turn (0 for White), visit budget, heuristic mode, damping, monotonicity and the optional move prefix. Append `BARRIER` before dependent tasks, or `LOAD path.p` to seed from earlier results. Retry unsettled branches with alternative heuristic modes or split on every legal reply following a candidate move. Use `bin/check 5 PLACEMENT TURN perft 1` to enumerate replies. Setting `EMIT=1` writes a policy on successful closure.

For the endgame data used during discovery, build tables in a fresh directory. The six-piece builder processes material classes in ascending piece count and pawn count and propagates wins and losses in increasing retrograde rank. It uses king-pair symmetry to reduce the number of positions.

```sh
make tablebase
export TB_DIR=work/tables
bin/build6 4 5 1
bin/build6 20 6 997
```

The five-man run audits all slots through five men. The six-man run builds the remaining classes and audits a sample with stride 997. The resulting 511 classes occupy 7,724,684,527 bytes. Use `bin/farm6` in place of `bin/farm` with `TB_MAX=6` to use those tables during search. `bin/expand` converts table-assisted partial policies into ordinary move records. `bin/merge` combines completed policies, including opening moves emitted by `bin/line`. Independent verification is required after expansion and merging. No table files are required for replay of the published certificates.

### Raw move records

The decoder and search tools use 16-byte records consisting of two little-endian unsigned 64-bit words. Each record contains a holder-to-move board and one chosen move. Number the squares from 0 to 24, and assign empty, pawn, knight, bishop, rook, queen, king the codes 0 through 6. Let O, T and F be the corresponding 25-bit planes for the three piece-code bits, and W the plane for White occupancy. In both variants the en passant field is zero.

```text
move   = (from << 9) | (to << 3) | (resulting_piece_code - 1)
word_0 = O | (T << 25)
word_1 = F | (W << 25) | (move << 50)
```

The following commands decode the supplied Black certificate for experiments with the discovery tools, or checking the raw records separately.

```sh
make bin/check bin/pack
mkdir -p work
cat proof/baby-b.parts/[0-9][0-9] > work/baby-b
bin/pack 5 kqbnr/ppppp/5/PPPPP/RNBQK 1 unpack work/baby-black.p work/baby-b
bin/check 5 kqbnr/ppppp/5/PPPPP/RNBQK 0 1 safe work/baby-black.p
```

These commands produce the same reachable board-to-move policy as the original proof. Record order depends on traversal.
