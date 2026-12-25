#!/usr/bin/env python3
"""1. Compute the EXACT quiet-epoch connected component & diameter bound (2 * max_dist_from_root, AND exact BFS from all boundary states!)
   for ALL 36 `bc` cases in Checkmate-47/verify6.py using python-chess 2.0.0 directly!
   Wait: to be 1000% fast AND use chess 2.0.0 exact legality (zero risk of missing a legal move!),
   let's run BFS in Python on all 36 BC boards (deduped by placement+turn+rights -> only 36 boards; wait: let's check component size on board #1 first!).
"""
from collections import deque, Counter
from pathlib import Path
import chess

assert __debug__

BASE30 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof")
H = [56, 63, 0, 7]
def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

rows_1075 = []
for line in (BASE30 / "pawn31/filter.log").read_text().splitlines()[2:]:
    t, x, y, fen = line.split()
    b = chess.Board(fen + " w - - 0 1"); b.castling_rights = reservation(t)
    rows_1075.append((t, chess.parse_square(x), chess.parse_square(y), b))

bc36 = []
for i, (t, x, y, b) in enumerate(rows_1075):
    if y != 42: continue
    for m in b.legal_moves:
        if b.is_capture(m) and b.piece_type_at(m.from_square) == 1 and m.from_square % 8 == y % 8 and m.to_square % 8 == x % 8:
            a = b.copy(stack=False); a.push(m)
            bc36.append((i, t, a))
assert len(bc36) == 36

# Check exact reachable quiet component (EVERY legal non-pawn, non-capture, rights-preserving move,
# INCLUDING quiet checks!) from board 0!
# Wait: since ALL quiet moves are legal chess moves and we only need shortest quiet path from ROOT `a` to ANY
# quiet-reachable state `s` (i.e. eccentricity from `a`!! NOT even full all-pairs diameter —
# THINK ABOUT THAT!! In SA-5's theorem, the quiet segment starts AT THE JOIN `a` and ends at SOME state `s`
# right before the next pawn move/capture/mate! So we ONLY need `ecc(a) = max_{s reachable quietly from a} dist_quiet(a, s)`!!):
# OH!! MY!! GOD!! READ THAT AGAIN!!
# We don't even need `diam(G) = max_{u,v} dist(u,v)` — we ONLY need **`ecc(a) = max_{s reachable from a by quiet tag-preserving moves} dist(a, s)`**,
# which is literally a **SINGLE BFS FROM `a`**!!
# Check! Suppose original game enters `a`, plays a quiet run `a = s_0 -> s_1 -> ... -> s_m` (all tag-preserving quiet moves!),
# and then plays a pawn move / capture / quiet-checkmate from `s_m`!
# Replace `s_0 -> ... -> s_m` by the **SHORTEST quiet path** from `a` to `s_m` (which has length `dist(a, s_m) <= ecc(a)`!),
# and check:
#   - Every move along the shortest path is legal, quiet, preserves required castling rights, never repeats a state (shortest path is simple!),
#   - Never prematurely hits checkmate/stalemate/dead position (Wait: check if ANY state in the quiet component is checkmate/stalemate -> we check during BFS!),
#   - Total halfmove clock at `s_m` is `c_new(a) + dist(a, s_m) <= c_new(a) + ecc(a)`!
#   - If `c_new(a) + ecc(a) <= 149` (and at mate `<= 150`!), then the spliced game NEVER hits 75-move draw OR 5-fold repetition!
# LET'S RUN THIS SINGLE EXACT BFS FROM EACH OF THE 36 BC BOARDS! (First test 1 board to time it!)

def bfs_quiet_ecc(start_board):
    def skey(b):
        return (b.occupied_co[1], b.occupied_co[0], b.rooks, b.knights, b.pawns,
                b.bishops, b.queens, b.kings, b.turn)
    rights = start_board.castling_rights
    k0 = skey(start_board)
    seen = {k0: 0}
    q = deque([(start_board.copy(stack=False), 0)])
    max_d = 0
    mates = 0
    stales = 0
    while q:
        b, d = q.popleft()
        if d > max_d: max_d = d
        if b.is_checkmate():
            mates += 1
            continue # terminal!
        if b.is_stalemate():
            stales += 1
            continue
        for m in b.legal_moves:
            if b.is_capture(m) or b.piece_type_at(m.from_square) == chess.PAWN:
                continue
            nb = b.copy(stack=False)
            nb.push(m)
            if nb.castling_rights != rights:
                continue
            nk = skey(nb)
            if nk not in seen:
                seen[nk] = d + 1
                q.append((nb, d + 1))
    return len(seen), max_d, mates, stales

# Test first 3 boards to see size & speed!
for idx in (0, 20, 28):
    i, t, a = bc36[idx]
    n_states, ecc, mates, stales = bfs_quiet_ecc(a)
    print(f"BC36 idx={idx} i={i} tag={t} states={n_states} EXACT_ECC={ecc} mates={mates} stales={stales} (c_new<=3 -> max_clk<={3+ecc})")
