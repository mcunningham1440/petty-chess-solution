# Jacobs–Meirovitz 5×5 is drawn

The initial position is `bnrqk/ppppp/5/PPPPP/KQRNB`, White to play. Both sides have the normal pieces shown in the array. Use checkmate, drawn stalemate, single pawn steps, Q/R/B/N promotions and no castling or en passant. These are the [Gardnerfish rules](https://membres-lig.imag.fr/prost/MiniChessResolution/Gardner/index.html). The array is documented in [Pritchard's encyclopedia, chapter 13](https://www.jsbeasley.co.uk/encyc/111119.pdf#page=3). Legal histories through seven plies number 7, 53, 499, 4,597, 49,403, 530,004 and 6,319,704.

**White holds with 1.c3. Black holds against every opening.** The proofs supply one move at each required decision for the holder. A replay must cover every legal opposing reply. Thus no finite play following the strategy can end with the holder checkmated. Infinite play draws, and an earlier draw by repetition or a move limit preserves both guarantees. A bare opposing king cannot mate or acquire another piece. The combined certificates give a weak solution from the specified starting position.

## Verify the value

Run the commands below from `5x5-supplement/` on a little-endian 64-bit machine with Python 3.8 or later, a POSIX shell and a C++20 compiler supporting 128-bit integer arithmetic.

```sh
sh verify.sh jacobs
```

The script checks the certificate digests, compiles the [decoder](src/pack.cpp) and [independent checker](src/check.cpp), expands each certificate in temporary storage and replays both policies. Each byte encodes a selected legal-move index. The ordering and traversal are described in [BABY.md](BABY.md) and shared by the two games. The script also verifies the opening-cycle analysis below using [check_cycle.py](src/check_cycle.py). Expect `PASS jacobs draw`. The script removes its temporary files on exit. Allow approximately 1 GB of available RAM and 400 MB of temporary disk.

| Holder | Decisions | Opponent replies | Active ancestor edges | Other revisits | Peak frames |
|---|---:|---:|---:|---:|---:|
| White | 949,211 | 1,379,518 | 48,447 | 381,561 | 55 |
| Black | 17,324,311 | 45,339,319 | 2,162,102 | 25,826,170 | 59,133 |

The final replay visited every record with no duplicate decisions. The supplied compact certificates are [White](proof/jacobs-w) (949,211 bytes) and [Black](proof/jacobs-b.parts) (17,324,311 bytes). The script joins the numbered Black certificate parts in order. The SHA-256 digests for the complete files are recorded in [SHA256SUMS](SHA256SUMS).

| First move | Safe Black reply | Separate decisions | Separate opponent replies |
|---|---|---:|---:|
| a2a3 | b4a3 | 8,593,372 | 20,424,647 |
| b2b3 | c4b3 | 840,025 | 1,652,741 |
| **c2c3** | **b4b3** | **9,659,029** | **29,046,813** |
| d2d3 | c4c3 | 1,106,992 | 2,055,747 |
| e2e3 | c4c3 | 1,094,484 | 2,313,176 |
| d1c3 | b4c3 | 98,137 | 141,284 |
| d1e3 | d4e3 | 360,587 | 802,572 |

Each separately verified branch started just after White's first move. Merging the 21,752,626 input decisions and trimming removed 4,428,315 rows. At overlaps either safe action is sufficient, since the union still contains all required successors. The final check covers all seven opening edges too. The table gives historical pre-merge branch statistics. The included final policy can choose another certified move at an overlap.

## The last obstruction and its resolution

After 1.c3 b3, the hardest move to cover was 2.a3. The two certified policies, played against each other, give the following line.

```text
1. c2c3 b4b3     2. a2a3 d4c3     3. d2c3 e4e3
4. d1e3 d5e4     5. b1e4 e5e4     6. e1d2 e4e5
7. c1d1 e5e4     8. d1c1
```

The position after 8.Rc1 equals the position after 6.Bd2 with Black to play. The cycle is illustrative. The real issue is whether **every** alternative White move also lets Black survive.

Let D be positions with a previously completed strategy for Black, plus safe terminals. Let A be a finite collection of unsettled Black decisions. Begin with S equal to A. Retain a board if some legal Black move has only White replies leading to D or S. A move ending in mate against White or stalemate qualifies immediately. Black stalemate is safe and Black checkmate fails. Remove every board failing the test and iterate. Removing a board never increases the available defenses, so the process reaches a fixed point. On survivors, choose one retained action. Any first loss would then have to occur in D or at a survivor, both impossible. This computes the largest safe subset relative to these allowed exits. Failure to survive means only that more exits or a different collection may be necessary.

The [final pass](proof/jacobs-opening.txt) added 33 mutually supported or individually justified Black decisions. Of those, **26** are reachable from 1.c3 by following the new decisions until reaching a previously covered position. Those 26 have 215 White reply edges, of which 49 stay inside and 166 go to 134 distinct outside positions. The central strongly connected component has just **19 positions**. In all 19 Black shuttles the king between e4 and e5. There are 40 internal White replies and 115 exits to 91 distinct boards. These counts are relative to the final batch, so an exit can lead back later. The [analysis script](src/check_cycle.py) uses the independent checker to regenerate these edges and confirms that all 26 actions occur in the merged Black file. The full proof checks the continuations of all exits. Neither repetition on demand nor a material evaluation is assumed.

## Discovery

1. The White search split the eight legal replies to 1.c3. It closed the last branch after a further split at ply eight. The main Black search began with 18 candidate replies and 159 third-ply jobs. The 12-million-visit first pass closed 79. Because the 5×5 games have the same rules, both shared search processes retained solved Baby subpositions. Proof-number estimates, move ordering and engine lines were guidance only.
2. Varying the ordering and splitting candidate moves at all White replies gave complete strategies for 1.b3, 1.d3, 1.e3 and both knight openings. The other two produced large overlapping trees. A position graph identified equal boards reached in different splits. We then tested all legal actions on the remaining boards with the [fixed-point calculation](src/atlas.cpp).
3. The [combined solver](src/front.cpp) loaded both workers' saved policies. Its first calculation over 5,783 boards certified another 277, including 1.a3. The 1.a3 export passed independently. For 1.c3, successive rounds chose promising uncovered exits, sought strategies for them, and reran the fixed point. Move evaluations from Fairy-Stockfish were used as search heuristics. A large search tree triggered a width cutoff and we added endgame support.
4. [Explicit table expansion](src/batch.cpp) produced 4,982,511 completed decisions through the smaller endgames and a few six-man cases. One further six-man expansion grew rapidly. It was stopped and only the previous complete prefix was reused. The last rounds then closed 1.c3. A concurrent table-assisted run also reported closure. The fully expanded policy was used. All opening policies were checked separately and together on the local workstation. The result is independent of every discovery choice and of every table entry.

## Time and resources

**22 min 32 s** elapsed to the final proof. The White proof took 147 seconds to first verification in parallel. Discovery used a 12-core ARM64 workstation with 36 GiB RAM and the same rented 192-vCPU ARM64 server with 768 GB advertised RAM used for Baby. Charging 1,427 seconds of server rental at $7.39/h gives approximately **$2.93** of compute, including cleanup.

| Server work | Jobs | Counted visits | CPU seconds |
|---|---:|---:|---:|
| White workers | 173 | 205,239,987 | 896 |
| Black shared search, first configuration | 4,360 | 6,779,216,004 | 35,581 |
| Black shared search, second configuration | 2,479 | 4,580,207,572 | 20,023 |
| Initial fixed-point tests | | | 672 |
| Combined search | 3,806 | 1,780,631,821 | 11,444 |
| Table-assisted trial | 4,060 | 172,308,903 | 1,846 |

Search visits count repeat calls. The first two shared Black search CPU figures subtract the time spent solving Baby. The other CPU figures are full process totals, rounded. Black engine guidance logged 4,563 aggregate task seconds on the server and 451 locally. These times include waiting and overlap across tasks. Other costs include White engine scouting, helper processes, table expansion, transfers, checking and builds. The largest remote process peaked at 189,212,276 KiB resident. The final local merge took 12.01 seconds elapsed with 2.05 GB peak resident memory. The two final checks took 9.57 CPU seconds together, with at most 419 MB resident per checker.

## Reproducing the discovery procedure

The complete proof can be reproduced deterministically using `sh verify.sh jacobs`. The adaptive discovery algorithms are also supplied. See [Baby's discovery procedure](BABY.md#reproducing-the-discovery-procedure) for the proof-number worker configuration, tablebase construction, expansion, and merge operations. Rediscovery uses the documented candidate branches and adaptive search rounds, with deterministic verification of the resulting policy. The repository does not automate the entire original adaptive search sequence.

Generate the 159 initial Black search tasks and run them with the shared proof store.

```sh
make search bin/check bin/pack
mkdir -p work
python3 src/initial_jobs.py jacobs > work/jacobs.jobs
EMIT=1 BITS=23 bin/farm 1 4 25 < work/jacobs.jobs
```

Four workers give an illustrative small configuration. The original used concurrent workers and imported closed Baby policies between games. To reproduce the reuse of a completed seed, decode the Baby Black policy as described in [BABY.md](BABY.md#raw-move-records), then prepend `LOAD work/baby-black.p` to the jobs sent to the Black worker. Increase the shared dictionary size to accommodate the imported policy. The first White searches tried each possible response to 1.c3, then split any unresolved replies at the next chosen White move until every branch closed. These were the candidate White moves used in that split.

| Black reply | White response |
|---|---|
| a4a3 | b2a3 |
| b4b3 | a2a3 |
| b4c3 | d2c3 |
| d4c3 | d2c3 |
| d4d3 | d1e3 |
| e4e3 | d2e3 |
| b5a3 | b2a3 |
| b5c3 | d2c3 |

The fixed-point portion can be rerun with the [frontier solver](src/front.cpp), which imports board-to-move policies, searches further leaf positions and evaluates the greatest fixed point of the current set of candidate boards. Its `seed FILE` command imports a decoded policy. Its `scan FILE` command enumerates each legal Black action for boards listed one per line, removes unsettled boards that have no available safe action, and writes the new choices to `FILE.new`. It also writes the unresolved options to `FILE.options`. Its `solve FILE` command accepts lines containing a Black-to-move placement followed by visit limit, heuristic mode, damping and monotonicity parameters. Its `export FILE PLACEMENT` command attempts to write a complete policy for that Black-to-move position. Use `DB`, `BITS` and `NCPU` to configure the shared dictionary, private caches and worker count.

The supplied 33 opening decisions in [jacobs-opening.txt](proof/jacobs-opening.txt) record the final closure. The replay script regenerates the 215 reply edges from the 26 reachable decisions, checks the 19-position component, and confirms each reached action against the complete Black certificate. All of the continuations have been explicitly verified. The independent verifier requires no engine, shared search store, endgame files, or network.
