# Endgame census

This publication note supplies the census referenced by the [archived safety check](phase7/safety/README.md). Both kings count. Each state includes the placement and the side to move at a fresh reversible-move count. The previous mover's king must be safe. Pawns occupy ranks 2 through 5. Promoted material can include several pieces of the same type.

| Pieces | Stored material classes | Board and turn pairs before symmetry reduction |
|---|---:|---:|
| 2 | 1 | 1,384 |
| 3 | 5 | 317,380 |
| 4 | 30 | 35,370,402 |
| 5 | 110 | 2,549,803,172 |
| 6 | 365 | 133,513,134,010 |
| **Total** | **511** | **136,098,626,348** |

After symmetry reduction the [safety census](phase7/safety/first/counts) covers 26,697,915,890 legal entries. The [compressed files](phase7/safety/first/tables.sha) occupy 3,622,327,615 bytes before tar packaging. These counts describe the space of legal endgames, including positions that may never arise from the starting array. The [proof](../PROOF.md) only needs the safety implications of table entries reached from the strategies.
