# Two drawn 5×5 chess variants

[Baby chess](BABY.md) and [Jacobs–Meirovitz chess](JACOBS.md) are both draws with perfect play from their respective starting positions. White can secure at least a draw with **1.a3** in Baby and **1.c3** in Jacobs–Meirovitz. Black has a drawing defense against all seven legal first moves in each game.

## Verify both results

From the repository root, run

```sh
sh "5x5-supplement/verify.sh"
```

To check one game, append `baby` or `jacobs`. Use a 64-bit little-endian machine with a POSIX shell, Python 3.8 or later and a C++20 compiler with 128-bit integer support. Allow approximately 1 GB of available memory and 400 MB of temporary storage. The script works offline and removes its scratch files on exit. A successful run prints `PASS baby draw` and `PASS jacobs draw`.

| Game | Strategy | Distinct decisions | Legal replies checked |
|---|---|---:|---:|
| Baby | White | 863,055 | 1,210,498 |
| Baby | Black | 14,307,111 | 44,357,076 |
| Jacobs–Meirovitz | White | 949,211 | 1,379,518 |
| Jacobs–Meirovitz | Black | 17,324,311 | 45,339,319 |
| **Total** | | **33,443,688** | **92,286,411** |

## Why the certificates prove a draw

Each certificate gives one legal move for the player following the strategy. The [checker](src/check.cpp) starts at the initial position and follows every legal opposing reply. It checks every exit from a cycle, so the opponent cannot escape the covered positions and deliver mate. A line can stop when the opponent has only a king, which cannot mate. Stalemate and infinite play draw.

Each side can therefore avoid losing. Together, the two guarantees establish the value of the starting position, a weak solution. The proofs make no claim about positions outside these strategies.

## Files and independent checks

- [Baby](BABY.md) and [Jacobs–Meirovitz](JACOBS.md) describe the exact rules, opening moves, search methods, compute costs and commands for further experiments. Run their commands from `5x5-supplement/`.
- [Proof data](proof/) contains one byte per decision. The [preparation script](src/prepare.py) joins the numbered parts of each Black certificate in order and checks the complete files against [SHA256SUMS](SHA256SUMS). The [decoder](src/pack.cpp) expands the choices into board and move records.
- [The Jacobs–Meirovitz cycle check](src/check_cycle.py) also checks the [opening decisions](proof/jacobs-opening.txt) and the exits from a 19-position cycle.
- [The optional Fairy-Stockfish audit](audit/README.md) checks every decoded move and reply using a separate move generator.
- [Search code](src/) and [tablebase construction code](tb/) support rediscovery experiments. Verification requires neither the original search runs nor precomputed tablebases.
