# How the Petty strategies were found

The search tries to keep one side safe. At its own move it needs one successful choice. After that move it must cover every opposing reply. The difficult part is often a single reply that leads outside the positions already solved. Replacing an earlier choice can make that entire branch unnecessary.

This directory contains a standalone version of the late-stage [ranked search](sieve.h), [a tape encoder and mailbox reader](tape.cpp), and two worked examples. The original search distributed many overlapping subproblems across machines, reused large libraries of previously checked positions and revised opening choices between rounds. The standalone driver works on individual positions. It omits the private caches, distributed scheduler and cloud deployment scripts. For the result from move one use the [full certificate replay](../VERIFICATION.md).

## Find, encode and check a small strategy

From this directory, with Make, a C++20 compiler and libzstd installed, run

```sh
make example
```

On macOS with Homebrew zstd, if needed, add `CPPFLAGS="-I$(brew --prefix zstd)/include" LDFLAGS="-L$(brew --prefix zstd)/lib"` to the Make command. The [example script](example.sh) also uses Python 3.

[This legal sequence](examples/short.line) reaches a [small test position](examples/short.in) with Black to move. The solver finds a move and covers both White replies. The encoder turns the resulting strategy into a tape. A mailbox reader and the original serial bitboard reader each regenerate the moves and agree on three decisions and two replies. No external data is needed. This is a format test on a separate line of play.

## Reconstruct the final knight maneuver

The [last search gap](../PROOF.md#the-last-gap) involved a knight fork on b3. To inspect the original local plan with the Python move generator, run

```sh
python3 -B check_fork.py
```

The script plays the line from the initial board, checks [38 selected Black moves](examples/fork.moves) and enumerates 329 legal White replies. It checks that the distinct positions outside the plan are exactly the [177 listed exits](examples/fork.exits). Those exits are explicit assumptions in this exercise.

To reconstruct the same plan with the C++ search, constrain the solver to the recorded moves and supply the same boundary.

```sh
make search
FORCE=88 FIRST=20 ./search '1kbr1/qpn1p/p1p1P/P1Pp1/NP1P1/QKBR1' 100000 20 \
  examples/fork.exits examples/fork.moves > fork.out
python3 -B check_fork.py fork.out
```

Removing `FORCE` permits alternative choices. Removing both the guide and the boundary asks a much harder question. Only the complete replay from the opening establishes the defense without those assumptions.

## Search a new position

```text
./search PLACEMENT NODE_LIMIT MAX_RANK [EXITS|- [GUIDE]]
```

- Use a legal five-file, six-rank piece placement with Black to move and more than six pieces. To search for White, exchange colors and reverse the ranks, then reverse ranks again when reading the moves.
- Rank controls the search effort spent on difficult replies. It ranges from 0 to 31. It is not a mate distance. The search uses tactical estimates for ordering, records exact successful choices and defers a cycle's acceptance until its dependencies close.
- The optional exit file contains one assumed-safe Black-to-move placement per line. Use `-` for no assumptions. A guide lists a placement and a coordinate move per line.
- Standard output lists the reachable choices. Standard error reports the search size and assumed exits. Exit code 1 means unresolved within the search budget. A result with assumed exits remains conditional. Check the exit status before using any output.

By default the search declines branches requiring table lookups. To enable them, run `make search-tables` and set `PETTY_TABLES` to the directory of 511 extracted endgame files under `data/zero`. The search probes these files on entry by capture. [The full verification procedure](../VERIFICATION.md) separately checks their safety.

For a complete policy, `encode` takes a root list and output tape path and reads the choices from standard input. `mailbox` takes the same root list and a raw tape path. `bitboard` takes the root list and endgame directory and reads a raw tape from standard input. See [example.sh](example.sh) for all three commands. The serial reader is sized for small examples. The archived parallel reader sizes its storage per tape for the full replay.
