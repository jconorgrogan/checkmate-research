"""Decompose SA-7's III-preD pawn words by Capture-2 mechanism and see exact impact on 14p/15p/16p!"""
from pathlib import Path
from collections import Counter, defaultdict
import chess as c

assert __debug__

TRACK07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')

def word48(b):
    return ''.join('0' if b.piece_type_at(x) != 1 else '1' if b.color_at(x) else '2'
                   for j in range(8) for x in range(8 + j, 56, 8))

def add_sym(s, b):
    s.add(word48(b))
    s.add(word48(b.mirror()))

def is_8_intact(b):
    for f in range(8):
        ws = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        if not (len(ws) == 1 and len(bs) == 1 and ws[0] < bs[0]): return False
    return True

def min_blocked_from_board(b):
    per_file = []
    for f in range(8):
        ws = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bs = [r for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        cnt = 0
        if ws and bs:
            cnt += sum(1 for r in ws if r < max(bs))
            cnt += sum(1 for r in bs if r > min(ws))
        per_file.append(cnt)
    return sum(per_file), tuple(sorted(per_file))

HOME_DIAGS_SET = {(48, 41), (55, 46), (53, 44), (53, 46)}
LOWER_HOME_DIAGS_SET = {(8, 17), (15, 22), (13, 20), (13, 22)}

by_cat = defaultdict(set)
diags = [(48, 41), (55, 46), (53, 44), (53, 46)]
steps = [(8,16), (13,21), (15,23), (48,40), (53,45), (55,47)]

for x, y in diags:
    for mask in range(64):
        b = c.Board()
        for ksq in (1, 6, 57, 62): b.remove_piece_at(ksq)
        b.set_piece_at(y, b.remove_piece_at(x))
        ok = True
        for j, (fr, to) in enumerate(steps):
            if mask >> j & 1:
                if fr == x or b.piece_at(to) is not None: ok = False; break
                b.set_piece_at(to, b.remove_piece_at(fr))
        if not ok: continue
        # (a) OxO
        add_sym(by_cat["1_OxO"], b)
        # (b) OxP: advanced edge + retake
        for sq in (16, 23, 40, 47, y):
            if b.piece_type_at(sq) == c.PAWN:
                a = b.copy(stack=False); a.remove_piece_at(sq)
                if sq == y:
                    add_sym(by_cat["2a_retake"], a)
                elif sq % 8 == x % 8:
                    add_sym(by_cat["2c_adv_LX"], a)
                else:
                    add_sym(by_cat["2d_adv_Z_closed_by_SA3"], a)
        # (c) PxO
        for sq in list(c.scan_forward(b.pawns)):
            col = b.color_at(sq)
            dr = 1 if col == c.WHITE else -1
            r, f = sq // 8, sq % 8
            nr = r + dr
            if not (1 <= nr <= 6): continue
            for df in (-1, 1):
                nf = f + df
                if not (0 <= nf <= 7): continue
                dst = nr * 8 + nf
                if b.piece_at(dst) is not None: continue
                if col == c.WHITE and f == y % 8 and nf == x % 8: continue
                a = b.copy(stack=False)
                a.set_piece_at(dst, a.remove_piece_at(sq))
                if is_8_intact(a):
                    add_sym(by_cat["3a_boom_closed_by_SA7"], a)
                    continue
                mb, _ = min_blocked_from_board(a)
                if mb <= 13:
                    add_sym(by_cat["3z_13p_closed_by_SA3"], a)
                elif not col and sq == y:
                    add_sym(by_cat["3b_same_pawn_nonboom"], a)
                elif (sq, dst) in HOME_DIAGS_SET:
                    add_sym(by_cat["3c_dbl_home_UU"], a)
                elif (sq, dst) in LOWER_HOME_DIAGS_SET:
                    add_sym(by_cat["3e_dbl_home_UL"], a)
                elif not col:
                    add_sym(by_cat["3cd_rev_Upper_PxN"], a)
                else:
                    add_sym(by_cat["3ef_rev_Lower_PxN"], a)

for k, ws in sorted(by_cat.items()):
    # Count min_blocked distribution of words
    mbc = Counter()
    for w in ws:
        per = []
        for fi in range(8):
            sl = w[fi*6:(fi+1)*6]
            ws_r = [i for i, ch in enumerate(sl) if ch == '1']
            bs_r = [i for i, ch in enumerate(sl) if ch == '2']
            cnt = 0
            if ws_r and bs_r:
                cnt += sum(1 for r in ws_r if r < max(bs_r))
                cnt += sum(1 for r in bs_r if r > min(ws_r))
            per.append(cnt)
        mbc[sum(per)] += 1
    print(f"{k:26s}: {len(ws):5d} words | min_blocked={dict(sorted(mbc.items()))}")

# Check what SA-7's bdd_L2b_sa7_full actually contained from III-preD!
sa7_l2 = set((TRACK07 / 'bdd_L2b_sa7_full.txt').read_text().splitlines())
non_iiipred = (
    set((TRACK07 / 'bdd_branchI_L2b.txt').read_text().splitlines()) |
    set((TRACK07 / 'words_b2_sa7.txt').read_text().splitlines()) |
    set((TRACK07 / 'words_b3_sa7.txt').read_text().splitlines())
)
only_iiipred = sa7_l2 - non_iiipred
print(f"\nSA-7 L2b total words: {len(sa7_l2)}, non-III-preD: {len(non_iiipred)}, UNIQUE to III-preD: {len(only_iiipred)}")
for k, ws in sorted(by_cat.items()):
    u = ws & only_iiipred
    if u:
        print(f"  UNIQUE-to-III-preD from {k:26s}: {len(u):5d}")
