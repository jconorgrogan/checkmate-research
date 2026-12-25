"""
Explore and optimize the Phase-1 highway H and Phase-2 disjoint group partition of A56.
Board layout (reference orientation: White mates Black Kh8 via Nh6-f7#):
  Fixed: h8=k, g8=r (shuttles f8<->g8, f8 empty), f7=N# (from h6, h6 empty), h1=K
  Flexible Black corner shields: g7 in {d,n}, h7 in {q,r,l,n}
  Arena A56 (56 squares): all squares except {h8, g8, f8, g7, h7, f7, h6, h1}
  Phase 1 active board (45 squares): A56 minus {a2..a8} (held-back a-pawn lane) minus {f1, g1, g2, h2} (White temporary guards + waiter)
"""
import chess
from collections import deque

EXCL_A56 = {chess.H8, chess.G8, chess.F8, chess.G7, chess.H7, chess.F7, chess.H6, chess.H1}
A56 = sorted(sq for sq in range(64) if sq not in EXCL_A56)
A56_SET = set(A56)
A_LANE = {chess.A2, chess.A3, chess.A4, chess.A5, chess.A6, chess.A7, chess.A8}
W_GUARDS = {chess.F1, chess.G1, chess.G2, chess.H2}
P1_SET = A56_SET - A_LANE - W_GUARDS
assert len(A56_SET) == 56 and len(P1_SET) == 45

ATK = {}
BTW = [[chess.between(u, v) for v in range(64)] for u in range(64)]
for pt in [chess.ROOK, chess.BISHOP, chess.QUEEN, chess.KNIGHT]:
    b = chess.Board.empty()
    arr = [0] * 64
    for u in range(64):
        b.set_piece_at(u, chess.Piece(pt, chess.WHITE))
        arr[u] = b.attacks_mask(u)
        b.remove_piece_at(u)
    ATK[pt] = arr

FORBID = {
    'N': {chess.G6},
    'n': {chess.F2, chess.G3},
    'R': set(),
    'Q': set(),
    'L': {s for s in range(64) if chess.BB_DARK_SQUARES & (1 << s)},
    'D': {s for s in range(64) if chess.BB_LIGHT_SQUARES & (1 << s)},
}
PT_MAP = {'N': chess.KNIGHT, 'n': chess.KNIGHT, 'R': chess.ROOK, 'Q': chess.QUEEN, 'L': chess.BISHOP, 'D': chess.BISHOP}

def bfs_strict(k, start, free_set, target_set):
    pt = PT_MAP[k]; forb = FORBID[k]
    if start in forb: return {}
    free_mask = sum(1 << s for s in free_set)
    dist = {start: 0}
    q = deque([start])
    while q:
        u = q.popleft()
        d = dist[u]
        m = ATK[pt][u]
        for v in (free_set | target_set):
            if v in dist or v in forb or not (m & (1 << v)): continue
            if pt != chess.KNIGHT and (BTW[u][v] & ~free_mask): continue
            dist[v] = d + 1
            if v in free_set:
                q.append(v)
    return {v: d for v, d in dist.items() if v in target_set}

def eval_H(H_names):
    H = {chess.parse_square(n) for n in H_names.split()}
    assert H <= P1_SET, f"Bad H: {[chess.square_name(s) for s in H - P1_SET]}"
    E = P1_SET - H
    a_free = H | (A_LANE - {chess.A8})
    H_mask = sum(1 << s for s in H)
    targets = {}
    stats = {}
    for k in ['N', 'n', 'L', 'D', 'R', 'Q']:
        vH = sorted(H - FORBID[k])
        seen = set(); comps = []
        for u in vH:
            if u in seen: continue
            r = bfs_strict(k, u, H, set(vH))
            c = set(r.keys()); seen |= c; comps.append(c)
        comps.sort(key=len, reverse=True)
        main_H = comps[0]
        pt = PT_MAP[k]
        t_k = set()
        for u in E - FORBID[k]:
            m = ATK[pt][u]
            for v in main_H:
                if (m & (1 << v)) and (pt == chess.KNIGHT or (BTW[u][v] & ~H_mask) == 0):
                    t_k.add(u); break
        targets[k] = t_k
        max_d = max((max(bfs_strict(k, u, H, t_k).values()) for u in t_k), default=0)
        a8_d = bfs_strict(k, chess.A8, a_free, t_k) if k in 'NLRQ' else {}
        a8_ok = (len(a8_d) == len(t_k)) if k in 'NLRQ' else True
        a8_max = max(a8_d.values(), default=0) if a8_ok else 99
        stats[k] = (len(t_k), max_d, a8_max, len(main_H), len(vH))
    return H, E, targets, stats

# Test Supply-H + b7 (18 sq) and small tweaks to get a8_max <= 4 and R targets >= 20!
candidates = [
    ("Sup+b7 (18)", "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7"),
    ("Sup+b7-g4+c4 (18)", "c3 e4 b2 d3 d4 e2 c4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7"),
    ("Sup+b7-e2+c4 (18)", "c3 e4 b2 d3 d4 c4 g4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7"),
    ("Sup+b7-c7+c4 (18)", "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7"),
    ("Sup+b7-d7+c4 (18)", "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c7 c4 b7"),
    ("Sup+b7+c4 (19)", "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7 c4"),
    ("Sup+b7-b2+c4 (18)", "c3 e4 c4 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7"),
    ("Sup+b7-c3+c4 (18)", "c4 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7"),
    ("Sup+b7+c4-g5 (18)", "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 c4 c7 d7 b7"),
    ("Sup+b7+b4-g4 (18)", "c3 e4 b2 d3 d4 e2 b4 f4 f5 e5 d5 d6 b6 c6 g5 c7 d7 b7"),
    ("Sup+b7+b4-c7 (18)", "c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 b4 d7 b7"),
]

for name, hstr in candidates:
    H, E, targets, stats = eval_H(hstr)
    s = " | ".join(f"{k}:{stats[k][0]}(d{stats[k][1]},a{stats[k][2]})" for k in ['N','n','L','D','R','Q'])
    print(f"{name:18s} |E|={len(E):2d} :: {s}")
