"""Deep adversarial audit of all remaining claims in t04_home_postD.md."""
from pathlib import Path
from collections import Counter, defaultdict
import chess as c

assert __debug__

LATE_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late')
SOLREV_DIR = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/solreverse')
T04_DIR = Path('/Users/computer/checkmate-work/tracks/t04_home_postD')
CERTS = T04_DIR / 'certs'
REMOVE_PATH = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/remove')
H = [56, 63, 0, 7]
TAGS = ['01', '02', '10', '11', '12', '20', '21', '22']

def reservation(t):
    return sum(1 << h for j, h in enumerate(H) if int(t[j // 2]) == 1 + j % 2)

def decode_late(t, x, y, d, r, u, v):
    b = c.Board()
    s = (8 if d < 32 else 48) + d % 8
    for j, h in enumerate(H):
        b.remove_piece_at(h ^ 1)
        a = r // 5**j % 5
        if a >= 2 and (h ^ 8) != s:
            b.set_piece_at(h ^ 16, b.remove_piece_at(h ^ 8))
        if a in (1, 3):
            b.set_piece_at(h ^ 1, b.remove_piece_at(h))
    for i, h in enumerate((53, 13)):
        if r // 625 >> i & 1:
            b.set_piece_at(h ^ 24, b.remove_piece_at(h))
    b.set_piece_at(y, b.remove_piece_at(x))
    b.set_piece_at(d, b.remove_piece_at(s))
    for j, h in enumerate(H):
        if r // 5**j % 5 == 4:
            b.set_piece_at(h ^ 8, b.remove_piece_at(h))
    for z in c.scan_forward(u):
        b.set_piece_at(z, c.Piece(2, False))
    b.set_piece_at(v, c.Piece(2, True))
    b.turn = d >= 32
    b.castling_rights = reservation(t)
    return b

def step_quiet(b, m):
    if not b.is_legal(m) or b.is_capture(m): return None
    q = b.copy(stack=False); q.push(m)
    return q if b.castling_rights == q.castling_rights else None

def min_blocked_pawns(b):
    blocked = 0
    for f in range(8):
        ws = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.WHITE] & c.BB_FILES[f])]
        bs = [sq // 8 for sq in c.scan_forward(b.pawns & b.occupied_co[c.BLACK] & c.BB_FILES[f])]
        if ws and bs:
            min_w, max_b = min(ws), max(bs)
            blocked += sum(1 for r in ws if r < max_b) + sum(1 for r in bs if r > min_w)
    return blocked

def is_forced3(q):
    if not q.is_check() or q.is_checkmate(): return False
    for n in q.legal_moves:
        qq = q.copy(stack=False); qq.push(n)
        if qq.castling_rights == q.castling_rights and not q.is_capture(n):
            return False
    return True

# Load remove table & certs (just clocks + endpoint castling rights)
rem = {}
for line in REMOVE_PATH.read_text().splitlines():
    h_s, s, t, *moves = line.split()
    h = c.parse_square(h_s)
    if h // 8 != 1: continue
    first = not int(s); end_t = not int(t)
    rem[(h, first, end_t)] = moves
    mmoves = [c.Move(c.Move.from_uci(u).from_square ^ 56, c.Move.from_uci(u).to_square ^ 56).uci() for u in moves]
    rem[(h ^ 56, not first, not end_t)] = mmoves

def cert_end_info_rem(path):
    out = {}
    lost_unres = 0
    for line in path.read_text().splitlines():
        fen, turn_s, rights_s, z_s, st_s, *moves = line.split()
        z_home = int(z_s); s_turn = bool(int(st_s))
        b = c.Board()
        for u in rem[(z_home, True, s_turn)] + moves:
            b.push_uci(u)
        out[(fen, int(turn_s), int(rights_s), z_home)] = (b.halfmove_clock, b.castling_rights)
        # Check if an unreserved corner rook sits on its home square WITHOUT castling right!
        for h in H:
            if b.piece_type_at(h) == c.ROOK and not (b.castling_rights & (1 << h)):
                lost_unres += 1
                break
    return out, lost_unres

def cert_end_info_games(path):
    out = {}
    lost_unres = 0
    for line in path.read_text().splitlines():
        fen, turn_s, rights_s, wt_s, *moves = line.split()
        b = c.Board(); b.turn = bool(int(wt_s))
        for u in moves: b.push_uci(u)
        out.setdefault((fen, int(turn_s), int(rights_s)), {})[int(wt_s)] = (b.halfmove_clock, b.castling_rights)
        for h in H:
            if b.piece_type_at(h) == c.ROOK and not (b.castling_rights & (1 << h)):
                lost_unres += 1
                break
    return out, lost_unres

dr_info, dr_lost_unres = cert_end_info_rem(CERTS / 'direct_remove.cert')
nxp_info, nxp_lost_unres = cert_end_info_games(CERTS / 'direct_nxp_fide.cert')
kf2_info, kf2_lost_unres = cert_end_info_rem(CERTS / 'direct_kf2_fide.cert')
f2_info, f2_lost_unres = cert_end_info_games(CERTS / 'forced13_2cap.cert')

print(f"Cert entries where a rook sits on home corner without castling right:")
print(f"  direct_remove={dr_lost_unres}/{len(dr_info)}, direct_nxp={nxp_lost_unres}/{len(nxp_info)*2}, direct_kf2={kf2_lost_unres}/{len(kf2_info)}, forced13={f2_lost_unres}/{len(f2_info)*2}")

# 1. Exact per-subcase forced3 vs remove & exact reachable FIDE partition
sub_forced3 = Counter()
sub_rem = Counter()
direct_fide_by_reach = Counter()
forced_fide_by_reach = Counter()
unreach_direct_cases = []
unreach_forced_cases = []
unreach_parents_info = Counter()

# 2. Check ALL 310 non-forcing quiet checks AND verify *.gap / *.out / *.alt / solreverse accounting!
gap_total = 0; out_total = 0; alt_total = 0; solrev_total = 0; gap_unreach = 0
nonforcing_checks = 0; nonforcing_in_gap = 0; nonforcing_in_runner = 0

for tag in TAGS:
    vleft = (LATE_DIR / f'{tag}.vleft').read_text().splitlines()
    pos = set((LATE_DIR / f'{tag}.pos').read_text().splitlines())
    gap_lines = (LATE_DIR / f'{tag}.gap').read_text().splitlines()
    out_lines = (LATE_DIR / f'{tag}.out').read_text().splitlines()
    alt_lines = (LATE_DIR / f'{tag}.alt').read_text().splitlines()
    solrev_file = SOLREV_DIR / f'{tag}.cert'
    solrev_lines = solrev_file.read_text().splitlines() if solrev_file.exists() else []

    gap_total += len(gap_lines)
    out_total += len(out_lines)
    alt_total += len(alt_lines)
    solrev_total += len(solrev_lines)
    gap_set = {(int(l.split()[0]), l.split()[1]) for l in gap_lines}

    for idx, line in enumerate(vleft):
        in_pos = (line in pos)
        t, *w = line.split(); t = t.zfill(2)
        x, y, d, r, u, v = map(int, w)
        b = decode_late(t, x, y, d, r, u, v)
        if not in_pos:
            # Inspect why unreachable!
            u_sqs = sorted(c.scan_forward(u))
            unreach_parents_info[(c.square_name(x), c.square_name(y), v == x, 63 in u_sqs or 56 in u_sqs)] += 1

        for m in b.generate_legal_captures():
            a = b.copy(stack=False); a.push(m)
            if a.castling_rights != b.castling_rights: continue
            if min_blocked_pawns(a) != 13: continue
            mover = 'L' if b.turn else 'U'
            dst = m.to_square
            subk = f'{mover}_rank{dst//8+1}_isD={dst==d}'
            if is_forced3(a):
                sub_forced3[subk] += 1
                direct_fide_by_reach[('forced3', in_pos)] += 1
                continue
            sub_rem[subk] += 1
            z_home = (8 if mover == 'U' else 48) + dst % 8
            rk = (a.board_fen(), int(a.turn), a.castling_rights, z_home)
            fk = (a.board_fen(), int(a.turn), a.castling_rights)
            rem_clk = dr_info[rk][0]
            if rem_clk == 0:
                direct_fide_by_reach[('depth0_remove_clk0', in_pos)] += 1
            elif fk in nxp_info:
                direct_fide_by_reach[('depth0_nxp_clk0', in_pos)] += 1
            elif a.is_check():
                direct_fide_by_reach[('depth1_kf2', in_pos)] += 1
            else:
                direct_fide_by_reach[('unreach_clk>0', in_pos)] += 1
                unreach_direct_cases.append((tag, idx, line, m.uci(), rem_clk, a.board_fen()))

        for m in b.legal_moves:
            p = step_quiet(b, m)
            if p is None: continue
            is_fc = p.is_check() and not p.is_checkmate() and all(step_quiet(p, n) is None for n in p.legal_moves)
            if p.is_check() and not is_fc:
                nonforcing_checks += 1
                if (idx, m.uci()) in gap_set:
                    nonforcing_in_gap += 1
                else:
                    nonforcing_in_runner += 1
            if is_fc:
                for n in p.legal_moves:
                    a = p.copy(stack=False); a.push(n)
                    if a.castling_rights != p.castling_rights: continue
                    if min_blocked_pawns(a) != 13: continue
                    fk = (a.board_fen(), int(a.turn), a.castling_rights)
                    c0, c1 = f2_info[fk][0][0], f2_info[fk][1][0]
                    if c0 == 0 and c1 == 0:
                        forced_fide_by_reach[('depth0_2cap_clk0', in_pos)] += 1
                    else:
                        forced_fide_by_reach[('unreach_clk1', in_pos)] += 1
                        unreach_forced_cases.append((tag, idx, line, m.uci(), n.uci(), (c0, c1), a.board_fen()))

    for l in gap_lines:
        idx = int(l.split()[0])
        if vleft[idx] not in pos:
            gap_unreach += 1

print("\n=== GAP / CLOSURE ACCOUNTING (compare t04_home_postD.md line 21) ===")
print(f"gap_total={gap_total}, gap_unreach={gap_unreach}, last_closed={gap_total - gap_unreach - out_total}, out_total={out_total}, alt_closed={out_total - alt_total}, alt_total={alt_total}, closing_closed={alt_total - solrev_total}, solrev_total={solrev_total}")
print(f"Non-forcing quiet checks: total={nonforcing_checks}, in_runner={nonforcing_in_runner}, in_gap={nonforcing_in_gap}")

print("\n=== DIRECT 13p SUBCASE SPLIT (forced3 vs remove, compare Table 2 lines 51-58) ===")
for k in sorted(set(sub_forced3) | set(sub_rem)):
    print(f"  {k}: total={sub_forced3[k]+sub_rem[k]} (forced3={sub_forced3[k]}, remove={sub_rem[k]})")

print("\n=== DIRECT 13p FIDE BY (mechanism, in_pos) ===")
for k, v in sorted(direct_fide_by_reach.items()):
    print(f"  {k}: {v}")

print("\n=== FORCED 13p FIDE BY (mechanism, in_pos) ===")
for k, v in sorted(forced_fide_by_reach.items()):
    print(f"  {k}: {v}")

print("\n=== ALL 178 UNREACHABLE PARENTS GEOMETRY SUMMARY (x, y, v==x, corner_u) ===")
for k, v in sorted(unreach_parents_info.items()):
    print(f"  {k}: {v}")

print(f"\n=== ALL {len(unreach_direct_cases)} UNREACHABLE DIRECT FIDE clk>0 CASES ===")
for item in unreach_direct_cases:
    print(" ", item)

print(f"\n=== ALL {len(unreach_forced_cases)} UNREACHABLE FORCED FIDE clk>0 CASES (first 10 + summary) ===")
u_f_geom = Counter()
for tag, idx, line, m, n, clks, fen in unreach_forced_cases:
    t, *w = line.split(); x, y, d, r, u, v = map(int, w)
    u_f_geom[(c.square_name(x), c.square_name(y), c.square_name(v), tuple(c.square_name(s) for s in c.scan_forward(u)), m, n, clks)] += 1
for k, v in sorted(u_f_geom.items()):
    print(f"  {k}: {v}")
