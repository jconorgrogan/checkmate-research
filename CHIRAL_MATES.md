# Chiral Mates and the Chiral Balance Conjecture

A checkmate can remember who moved first. In [the example below](#one-board-pair-32-states), Black can deliver mate with **any of 16 castling masks**. White can reach the reflected mate with **only 14**.

> **[Natural Chess](NATURAL_CHESS.md)** ends on king capture. Even without castling records,
> 341,088 king-first wins with all pawns home have no reachable mirror.
> Replay the seven-ply win and [check the counts](scripts/verify_natural_chess.py).

## What the position remembers

In clockless legal chess (`V_leg`), let τ flip ranks, exchange piece colors and the turn, and exchange `K ↔ k` and `Q ↔ q`. A **Chiral Mate** is a checkmate reachable from the standard White-to-move start whose exact image under τ is unreachable from that start. Effective en passant is absent at mate.

These are the checkmate subset of Andrew Buchanan's [chess vampires](VAMPIRE_PARITY_REPORT.md). Reflecting an entire game also changes the starter. An unreachable mirror therefore distinguishes the two possible starters. The castling bits are **fossil historical information**. They have zero future causal influence at mate, yet they constrain which pasts could have produced it.

## Three levels of symmetry

Pair each White-winning board and turn with its Black-winning reflection, counting each pair once. The [board-only theorem](README.md) gives reachability on both sides. Let `a` and `b` count the reachable masks on the White-winning and Black-winning sides respectively. Let `N(a, b)` count pairs with those multiplicities.

1. **Directional symmetry** would give equally many pairs with `a > b` and `b > a`. This ignores the sizes of the gaps.
2. **Distributional symmetry (Chiral Balance Conjecture, open)** says **`N(a, b) = N(b, a)`** for every pair of multiplicities. This implies directional symmetry and global full-state equality because `W − B = Σ (a − b) N(a, b)`. Each term cancels its transpose. Global equality alone would allow different gap sizes to offset one another.
3. **Structural symmetry** would give every reachable mask its exact color-swapped counterpart on the reflected board. This forces `a = b` on each pair and implies level 2. The example below disproves level 3.

### Generalized Hidden-History Chirality (Beyond 8×8 Chess)

**Setup.** Consider any finite, deterministic, alternating-turn system whose rules respect a mirror involution τ that exchanges players. The only initial asymmetry is one bit specifying who moves first. Each full state `x = (v, h)` consists of a visible state `v` and history bits `h` that are causally inert at termination.

**What can an observer infer?** Fix a starter and an observation π that respects reflection. A terminal observation `π(x)` is chiral if it is reachable from that start but `τ(π(x))` is not. Seeing it alone identifies the starter. **Hidden-history chirality** occurs when no visible terminal state `v` is chiral (visible erasure), yet some full terminal state `(v, h)` is chiral (hidden survival).

**Open question.** Mirror symmetry alone cannot guarantee balance. In a two-move game, the first mover locks a bit recording their identity and the second must pass. If the visible result names the first mover as winner, a Player 1 start gives one reachable history for a Player 1 win and none for its mirror (`1 vs 0`).

After visible erasure, let `a` and `b` count distinct reachable histories on the two sides of each visible mirror pair, ordered by player as above. **Which structural conditions on the transition graph force global conservation of distinguishability, `N(a, b) = N(b, a)`, even when `a ≠ b` locally?** In higher dimensions, exhaustive search for balance or optimal play can become impractical, motivating structural invariants. In unbounded systems capable of simulating arbitrary computations, both decision problems can be undecidable.

## One board pair, 32 states

For **`M_KQkq_30`** the Black-winning board and turn are

```text
r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w
```

The table groups masks by outcome. Each column uses the actual rights on that board, so corresponding masks exchange case.

| Black wins | White wins on the mirror | Reachability |
|---|---|---|
| `KQkq` | `KQkq` | Black only |
| `KQq` | `Qkq` | Black only |
| `KQk`, `Kkq`, `Qkq` | `Kkq`, `KQk`, `KQq` | Both |
| `KQ`, `Kk`, `Kq`, `Qk`, `Qq`, `kq` | `kq`, `Kk`, `Qk`, `Kq`, `Qq`, `KQ` | Both |
| `K`, `Q`, `k`, `q`, `-` | `k`, `q`, `K`, `Q`, `-` | Both |
| **16/16** | **14/16** | **One contribution to N(14, 16)** |

### Replayable games

Black keeps all rights.

```pgn
1. Na3 Nf6 2. Nc4 Ne4 3. Nb6 axb6 4. Nf3 Nc6 5. Ne5 Na7
6. Nc4 Nc3 7. Na5 Ncb5 8. Nc6 dxc6 9. f3 Qd6 10. h3 Qg3# 0-1
```

White keeps `KQ`. Black's king returns home after losing both rights.

```pgn
1. Nf3 Na6 2. Ne5 Nc5 3. Nd3 Nb3 4. axb3 Nf6 5. Nc3 Ne4
6. Na2 f6 7. Ndb4 Nc3 8. dxc3 h6 9. Qd3 Kf7 10. Qf5 Ke8 11. Qg6# 1-0
```

Replacing the king trip with `9...Rb8 10. Qf5 Ra8` preserves `KQk`. Using `9...Rg8 10. Qf5 Rh8` preserves `KQq`. White can also keep `Kkq` by spending three moves on a rook circuit.

```pgn
1. Nf3 Na6 2. Ne5 Nc5 3. Nd3 Nb3 4. axb3 Nf6 5. Ra3 Ng8
6. Ra2 Nf6 7. Ra1 Ng8 8. Nc3 Nf6 9. Na2 Ne4 10. Ndb4 Nc3
11. dxc3 f6 12. Qd3 h6 13. Qg6# 1-0
```

To remove further rights, the [verifier](scripts/verify_chiral_balance.py) prefixes rook excursions that restore the starting diagram and turn. It checks every move, mate, board, turn and mask. With Python 3.10+ and python-chess, run

```sh
python3 scripts/verify_chiral_balance.py
python3 scripts/verify_chiral_balance.py --pgn > games.pgn
python3 scripts/verify_chiral_balance.py --audit
```

The PGN includes one game per reachable state plus the alternative king trip. The optional audit reads repository files.

### Why White cannot keep Qkq or KQkq

All pawns survive, so there are no promotions. The home pawns force `axb3` and `dxc3` to take Black's two knights. With `kq`, Black's king and rooks never moved. The home pawn walls cage both bishops and the queen. After the second capture Black has at most two replies left, `f6` and `h6`.

The verifier reverses every possible quiet White move interleaved with those pushes and tries restoring either knight at the last capture. It checks legality forward at each step. No branch allows `axb3` last. Before `dxc3`, the pawn on d2 still confines the queen and c1 bishop, and `Q` fixes the king. Only one diagram survives for each mask, White to move.

```text
r1bqkb1r/pppppppp/8/8/1N6/1Pn5/NPPPPPPP/R1BQKB1R w
```

Count the captured knight at b3 alongside c3, a2 and b4. The parity of the number on dark squares matches the starting knights, so their total moves are even. The h1 rook, if free, can only shuttle to g1 and is home again. All other officers were confined. The only pawn move was `axb3`. That makes **odd** elapsed plies with White to move, impossible from a White start.

## How many certified Chiral Mates does A04 give?

The [A04 audit](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) gives a **disjoint lower bound of 42,436** from the following sets. The first two rows alone give 36,268. Adding locked E30 gives 36,284.

| A04 source | White | Black | Total | White − Black |
|---|---:|---:|---:|---:|
| §3 complete E31 | 15,170 | 15,167 | 30,337 | +3 |
| §5 locked GX | 3,017 | 2,914 | 5,931 | +103 |
| §4 locked E30 | 8 | 8 | 16 | 0 |
| §6 P2-01 30 pieces, 16 pawns | 2,886 | 2,886 | 5,772 | 0 |
| §6 P2-01 30 pieces, 15 pawns | 190 | 190 | 380 | 0 |
| **Union** | **21,271** | **21,165** | **42,436** | **+106** |

The recount sums the clock rows in §§3–5 and checks unique state keys in the [three exports](tracks/phase2/p2_01/). After normalizing to White winning, the 31-piece export is already in E31's Rb1 arm (§§3 and 6). The 30-piece exports separate by pawn count. No 16-pawn export row has the Ra2 required by locked E30. Every 15-pawn export row has an open a, f or h switch, excluding locked GX. The recount relies on A04's reachability and exclusion certificates for those families. It does not rerun the original exhaustive searches.

**Local cancellation fails** within E31 and within locked GX. Their combined excess is +106. These families restrict the allowed histories and masks. Their counts do not determine the global multiplicity distribution. Both Chiral Balance and global full-state `W = B` remain open.
