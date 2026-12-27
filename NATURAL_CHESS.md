# Natural Chess · When the board remembers who started

**White can take the king in seven plies.** Start from the usual array, ignore check and stop at the first king capture, following [Joel David Hamkins’s simplified chess](https://jdh.hamkins.org/checkmate-is-not-the-same-as-a-forced-capture-of-the-enemy-king-in-simplified-chess/).

**1. Na3 Na6 2. Nc4 Nb4 3. Nd6 Nd3 4. Nxe8**

![White knight on e8 after taking the king, Black knight on d3 attacking e1](assets/natural_chess_chiral_1.png)

Black's knight already attacks e1. White can ignore it. Black can also win at the first opportunity with **1. Na3 Na6 2. Nf3 Nb4 3. Nb1 Nd3 4. Nc3 Nxe1**. With the pawns home, a knight must cross seven ranks at two or fewer per hop. Four turns suffice for either side, so these are the shortest wins in this family.

## Equal counts without mirror pairs

Reflect ranks and swap colors. Can *any* game starting with White reach the reflected placement? Count each colored board once, ignoring histories, rights, clocks and knight identities. Both players may cooperate.

All sixteen pawns stay home. Both armies retain their bishops, rooks and knights. Only queens may fall before a knight takes the king on e1 or e8. The rows are nested.

| Condition | Mirrorless White wins | Mirrorless Black wins | Total |
|---|---:|---:|---:|
| King is the first capture | 170,544 | 170,544 | **341,088** |
| Losing queen still home | 541,824 | 541,824 | **1,083,648** |
| All captures of the king on e in this family | 1,115,016 | 1,115,016 | **2,230,032** |

## Why the last square matters

Home pawns cannot have moved or been replaced. They seal in the bishops, rule out castling and confine each rook to its corner and the neighboring knight square. Neither queen can move before capture. Only then can its king step between e and d.

Count knights and rooks on light squares plus kings on the d-file, modulo two. This starts even. Every knight hop, rook step and king step flips the bit. Taking a queen or a king on e removes no contribution. White therefore wins on odd parity and Black on even. Reflection preserves the bit because all eight knights and rooks change square color. An e-capture mirror would need the opposite bit.

**A missing king leaves no record of its last square.** Taking it on d flips the bit a second time. If the winning knights occupy both d and e, the reflected game can finish with the other knight. Try the two games in the checker ending on plies 15 and 20. Their final boards are exact mirrors.

The exhaustive forward search reached 2,261,328 e-capture boards. An independent search matched **31,296** of their reflections to d-captures, leaving **2,230,032** without mirrors. A surviving losing queen blocks this exception.

## All 960 Chess960 Starting Positions (`259 vs 0`)

White has more mirrorless wins in **259 starts**. Black has more in **none**. These are cooperative endings with all pawns home and the king as the first capture, wherever it stands. Castling requires rights and clear paths, with no attack tests. We forget rights when comparing final placements. Each start gets its own count.

| Can an odd number of moves restore the opening placement before a capture? | Starts | White leads | Tied | Black leads |
|---|---:|---:|---:|---:|
| Yes | 476 | 0 | 476 | 0 |
| No | 484 | 259 | 225 | 0 |
| **Total** | **960** | **259** | **701** | **0** |

An odd return lets the same visible position occur with either side to move. In those 476 starts every ending pairs with its mirror. Other ties can have many unpaired boards. Standard chess (#518) has 170,544 per side. At #8 (`QBNNBRKR`), only knights can move and White leads by six, 10,662 to 10,656.

Run `python3 scripts/verify_chess960.py` with the Python `chess` package. The [checker](scripts/verify_chess960.py) rebuilds each back rank with castling rights, counts knight placements by move parity and merges boards with two possible last captures. It checks [every row](data/chess960.csv) using the knight connectivity result that a placement of four knights with the required parity is reachable by knight moves from the center unless the previous mover has both knights trapped in back-rank holes. It tests those exceptions for a possible last back-rank move. The script assumes this connectivity result.

## Check the arithmetic

Run `python3 scripts/verify_natural_chess.py` with the Python `chess` package installed. It replays both shortest wins and the mirror pair, checks parity after each ply, and enumerates the static counts independently of the forward search.

For each rook layout and king/queen configuration, choose the other three knight squares. Reject triples blocking both launch squares for the final hop. Each triple allows three choices for the winner’s spare knight. Only one can put that knight on d, and the reflected d-capture must also have a free launch square. This fast check tests necessary endpoint conditions. Reachability of the full sets relies on the separate exhaustive searches.

For the standard-chess question and its retrograde precedents, see [Chiral Mates](CHIRAL_MATES.md) and [chess vampires](VAMPIRE_PARITY_REPORT.md). These counts concern possible endings and say nothing about who can force a win.
