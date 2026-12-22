# Cross-checking the strategies with Fairy-Stockfish

The [primary replay](../verify.sh) works offline without an engine. This optional audit uses Fairy-Stockfish to check move legality and reply coverage a second way.

## Run the audit

Use a clean copy of [Fairy-Stockfish at revision 4779441](https://github.com/fairy-stockfish/Fairy-Stockfish/tree/4779441312a5ddfbee5e340ce46a6b95d23cd421). From the publication repository root, run the following on Apple Silicon with Clang and Make.

```sh
git clone https://github.com/fairy-stockfish/Fairy-Stockfish.git /tmp/fairy-5x5
git -C /tmp/fairy-5x5 checkout --detach 4779441312a5ddfbee5e340ce46a6b95d23cd421
sh "5x5-supplement/audit/verify.sh" /tmp/fairy-5x5/src
```

For another platform, set the engine's `ARCH` and `COMP` variables, for example `ARCH=x86-64 COMP=gcc` on x86-64 Linux. The script copies the source into temporary storage, substitutes [main.cpp](main.cpp), builds the engine and checks one strategy at a time. Allow at least 2 GB of available memory. The engine checkout stays unchanged. See [AUTHORS](AUTHORS) and [COPYING](COPYING) for the engine's credits and license.

## What the second check covers

The original audit checked the raw move records before compression. This script runs the same tests on records recovered from the published certificates. It shares the [decoder](../src/pack.cpp) with the primary replay. Fairy-Stockfish supplies separate move generation using the [two starting positions](games.ini).

The audit checks the initial White decision or every possible first move against Black. It then reconstructs every stored position, confirms that the prescribed move is legal and checks every legal reply. Each reply must lead to a covered decision or a stalemate for the player following the strategy. A bare opposing king cannot mate, so the check can stop there.

The script compares the four decision and reply counts with [the original counts](expected.txt). Success ends with `PASS all four Fairy-Stockfish cross-checks`.
