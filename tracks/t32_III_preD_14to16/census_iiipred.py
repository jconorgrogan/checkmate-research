"""Exhaustive census of all 208 III-preD Capture-2 templates (focus on the 146 with min_blocked >= 14)."""
from collections import Counter, defaultdict
import chess

assert __debug__

HOME_DIAGS = [
    (chess.A7, chess.B6, "a7xb6"),
    (chess.F7, chess.E6, "f7xe6"),
    (chess.F7, chess.G6, "f7xg6"),
    (chess.H7, chess.G6, "h7xg6"),
]

def blocked_pawn_count(file_pawns):
    per_file = []
    for f in range(8):
        ws = [r for r, col in file_pawns[f] if col]
        bs = [r for r, col in file_pawns[f] if not col]
        cnt = 0
        if ws and bs:
            max_b = max(bs)
            min_w = min(ws)
            cnt += sum(1 for r in ws if r < max_b)
            cnt += sum(1 for r in bs if r > min_w)
        per_file.append(cnt)
    return sum(per_file), tuple(sorted(per_file)), per_file

def is_8_intact(file_pawns):
    for f in range(8):
        ws = [r for r, col in file_pawns[f] if col]
        bs = [r for r, col in file_pawns[f] if not col]
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]):
            return False
    return True

cats = defaultdict(list)
total = 0
ge14 = 0

for x_sq, y_sq, name in HOME_DIAGS:
    xf, yf = chess.square_file(x_sq), chess.square_file(y_sq)
    def base_pawns():
        fp = [[] for _ in range(8)]
        for f in range(8):
            fp[f].append((1, True))
            if f != xf:
                fp[f].append((6, False))
        fp[yf].append((5, False))
        return fp

    # 1. Officer takes Officer (grouped as 1 template per diag in verify_1a.py)
    fp = base_pawns()
    mb, shape, _ = blocked_pawn_count(fp)
    total += 1
    assert mb == 15
    ge14 += 1
    cats["1_OxO (N/R x N, N x R/B/Q)"].append((name, "OxO", mb, shape))

    # 2. Knight takes Pawn (all 16 pawns)
    for f in range(8):
        for idx, (r, col) in enumerate(base_pawns()[f]):
            fp = base_pawns()
            fp[f].pop(idx)
            mb, shape, _ = blocked_pawn_count(fp)
            total += 1
            if mb >= 14:
                ge14 += 1
                desc = f"N x {'L' if col else 'U'}_{'abcdefgh'[f]}{r+1}"
                if f == yf and not col and r == 5:
                    cat = "2a_NxP_retake (N x displaced U_Y6)"
                elif f == yf and not col and r == 6:
                    cat = "2b_NxP_stationary_UY7 (N x stationary U_Y7)"
                elif f == xf and col:
                    cat = "2c_NxP_LX (N x L_X: stationary X2 or stepped X3)"
                else:
                    cat = f"2x_OTHER_{mb}"
                cats[cat].append((name, desc, mb, shape))

    # 3. Pawn takes Knight
    for f in range(8):
        for idx, (r, col) in enumerate(base_pawns()[f]):
            for df in (-1, 1):
                w = f + df
                if not (0 <= w < 8):
                    continue
                step_ranks = [r]
                if (f in (0, 5, 7)) and ((col and r == 1) or (not col and r == 6)):
                    step_ranks.append(r + (1 if col else -1))
                for sr in step_ranks:
                    land_r = sr + (1 if col else -1)
                    fp = base_pawns()
                    fp[f].pop(idx)
                    fp[w].append((land_r, col))
                    mb, shape, _ = blocked_pawn_count(fp)
                    total += 1
                    if mb >= 14:
                        ge14 += 1
                        move_desc = f"{'L' if col else 'U'} {'abcdefgh'[f]}{sr+1}x{'abcdefgh'[w]}{land_r+1}"
                        if is_8_intact(fp):
                            cat = "3a_PxN_boomerang (16p 8-intact, ALREADY CLOSED by SA-7)"
                        elif not col and f == yf and sr == 5:
                            cat = "3b_PxN_same_pawn_nonboom (displaced U_Y6 x N on Z5, Z!=X)"
                        elif not col and sr == 6:
                            cat = f"3c_PxN_Upper_home (U_Z7 x N, mb={mb}, shape={shape})"
                        elif not col and sr == 5:
                            cat = f"3d_PxN_Upper_stepped (U_Z6 x N, Z in a/f/h, mb={mb})"
                        elif col and sr == 1:
                            cat = f"3e_PxN_Lower_home (L_Z2 x N, mb={mb}, shape={shape})"
                        elif col and sr == 2:
                            cat = f"3f_PxN_Lower_stepped (L_Z3 x N, Z in a/f/h, mb={mb})"
                        else:
                            cat = f"3x_OTHER_{mb}"
                        cats[cat].append((name, move_desc, mb, shape))

print(f"Total templates: {total}, with min_blocked >= 14: {ge14}")
for cat, items in sorted(cats.items()):
    print(f"\n[{len(items):3d}] {cat}")
    for it in items[:12]:
        print(f"      {it[0]} -> {it[1]} (mb={it[2]}, shape={it[3]})")
    if len(items) > 12:
        print(f"      ... ({len(items) - 12} more)")
