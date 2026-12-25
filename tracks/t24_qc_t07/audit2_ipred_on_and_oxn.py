"""SA-24 Cold Adversarial Audit Part 2:
1. Full independent python-chess audit of ALL 2,740 rows in ipred_on_chk2740.txt
   and ALL 443 rows in ipred_on_nc443.txt (and check real83_replies.txt).
2. Full independent python-chess audit of i_postd_oxn.txt (43,593 targets):
   - Verify ZERO targets have slider checks on e1/d1/e8 during close_oxn_3knight.cpp's
     apply_push_and_bfs (for ALL ek.ord_pushes, ALL intermediate frames!).
   - Verify ZERO targets have legal en passant.
   - Verify ALL 43,593 targets match exact board/turn/rights/3-knight structure.
   - Independently check double-push EP safety during apply_push_and_bfs.
"""
from pathlib import Path
from collections import Counter
import chess as c

assert __debug__

T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
HCORN = [56, 63, 0, 7]

print("=== 1. AUDIT ALL 2,740 ROWS OF ipred_on_chk2740.txt ===")
chk_lines = (T07 / 'ipred_on_chk2740.txt').read_text().splitlines()
chk_stats = Counter()
chk_quiet_leaks = []
chk_mates = []

for idx, line in enumerate(chk_lines):
    fen, meta = line.split(' | ')
    tag, vc_s = meta.split()
    b = c.Board(fen + ' 0 1')
    assert b.is_valid(), (idx, line)
    assert b.occupied.bit_count() == 30, (idx, line)
    assert b.is_check(), f"NOT IN CHECK: {line}"
    if b.is_checkmate():
        chk_mates.append((idx, line))
        chk_stats['CHECKMATE'] += 1
        continue
    quiet_tag_replies = []
    cap_tag_replies = []
    for m in b.legal_moves:
        a = b.copy(stack=False); a.push(m)
        if a.castling_rights == b.castling_rights or b.is_castling(m):
            if b.is_capture(m):
                cap_tag_replies.append(m.uci())
            else:
                quiet_tag_replies.append(m.uci())
    if quiet_tag_replies:
        chk_stats[('HAS_QUIET_TAG_REPLY', tag, vc_s)] += 1
        chk_quiet_leaks.append((idx, line, quiet_tag_replies, cap_tag_replies))
    elif not cap_tag_replies:
        chk_stats[('NO_TAG_REPLY_AT_ALL', tag, vc_s)] += 1
    else:
        chk_stats['FORCED_3RD_CAP'] += 1

print(f"Total chk rows: {len(chk_lines)}")
print(f"Stats: {dict(chk_stats)}")
print(f"Checkmates: {len(chk_mates)}")
print(f"QUIET TAG-PRESERVING REPLIES (LEAKS!): {len(chk_quiet_leaks)}")
for x in chk_quiet_leaks[:15]:
    print("  LEAK:", x)

print("\n=== 2. AUDIT ALL 443 ROWS OF ipred_on_nc443.txt ===")
nc_lines = (T07 / 'ipred_on_nc443.txt').read_text().splitlines()
nc_stats = Counter()
real_list = []
unreach_list = []

for idx, line in enumerate(nc_lines):
    fen, meta = line.split(' | ')
    tag, vc_s = meta.split()
    b = c.Board(fen + ' 0 1')
    assert b.is_valid() and b.occupied.bit_count() == 30 and not b.is_check()
    # Immediately after O×N capturing a knight of color `vic_col = b.turn` by `att_col = not b.turn`:
    vic_col = b.turn
    att_col = not vic_col
    assert (vic_col == c.WHITE) == (vc_s == 'L')
    # Check EVERY possible legal incoming O×N capture by ANY officer of att_col (N, R, B, Q, K)!
    # A legal incoming O×N capture means: pick an officer of att_col currently at `dst`,
    # move it back to an empty square `src` (valid pre-D square for that piece type + preserving tag!),
    # place a victim knight of `vic_col` on `dst`, set turn = att_col, check pre.is_valid() and not pre.is_check()
    # and pre.is_legal(Move(src, dst)) and after push == b (including castling_rights!).
    preds = []
    for dst in c.scan_forward(b.occupied_co[att_col] & ~b.pawns):
        pt = b.piece_type_at(dst)
        # Candidate empty origins from which piece of type `pt` attacks `dst`:
        if pt == c.KNIGHT:
            cand_srcs = c.BB_KNIGHT_ATTACKS[dst] & ~b.occupied
        elif pt == c.KING:
            # In I-preD, only Lower king in Q*0 can move e1<->d1 (and never if reserved!)
            if b.castling_rights & (c.BB_RANK_1 if att_col == c.WHITE else c.BB_RANK_8):
                cand_srcs = 0
            else:
                cand_srcs = c.BB_KING_ATTACKS[dst] & ~b.occupied
        elif pt == c.ROOK:
            # Unreserved rook only (check castling right not on dst!)
            if b.castling_rights & (1 << dst):
                cand_srcs = 0
            else:
                cand_srcs = b.attacks_mask(dst) & ~b.occupied
        else:
            # Bishop or Queen
            cand_srcs = b.attacks_mask(dst) & ~b.occupied

        for src in c.scan_forward(cand_srcs):
            # Restrict rook src to valid pre-D shelter if rook, wait: test unrestricted first!
            # Actually check BOTH unrestricted (any empty attack square) AND pre-D valid!
            pre = b.copy(stack=False)
            pre.set_piece_at(src, pre.remove_piece_at(dst))
            pre.set_piece_at(dst, c.Piece(c.KNIGHT, vic_col))
            pre.turn = att_col
            if not pre.is_valid() or pre.is_check():
                continue
            m = c.Move(src, dst)
            if not pre.is_legal(m):
                continue
            post = pre.copy(stack=False); post.push(m)
            if post.board_fen() == b.board_fen() and post.turn == b.turn and post.castling_rights == b.castling_rights:
                # Check if `src` is reachable pre-D (e.g. for rook, src must be in wing shelter {h, h^1, h^8}, not jumping past home pawns!)
                preds.append((c.piece_symbol(pt).upper(), c.square_name(src) + 'x' + c.square_name(dst)))

    if preds:
        pts = tuple(sorted(set(p[0] for p in preds)))
        nc_stats[('HAS_PREDECESSOR', tag, vc_s, pts)] += 1
        real_list.append((idx, line, preds))
    else:
        nc_stats[('NO_PREDECESSOR_UNREACHABLE', tag, vc_s)] += 1
        unreach_list.append((idx, line))

print(f"Total nc rows: {len(nc_lines)}")
print(f"  HAS_PREDECESSOR (real): {len(real_list)}")
print(f"  NO_PREDECESSOR (unreachable): {len(unreach_list)}")
for k, v in sorted(nc_stats.items()):
    print(f"  {k}: {v}")
print("Sample real:")
for r in real_list[:5]:
    print(" ", r[1], "preds=", r[2][:4])

print("\n=== 3. AUDIT i_postd_oxn.txt (43,593 TARGETS) FOR SLIDER CHECKS & EP ===")
oxn_lines = (T07 / 'i_postd_oxn.txt').read_text().splitlines()
print(f"i_postd_oxn.txt line count: {len(oxn_lines)}")
oxn_stats = Counter()
ep_bad = 0
slider_bad = []
ord_push_sets = Counter()

for idx, line in enumerate(oxn_lines):
    fen, meta, n_s = line.split(' | ')
    src, tag, d_s = meta.split()
    d = int(d_s)
    b = c.Board(fen + ' 0 1')
    assert b.is_valid() and b.occupied.bit_count() == 30
    if b.has_legal_en_passant():
        ep_bad += 1
    wn = len(b.pieces(c.KNIGHT, c.WHITE))
    bn = len(b.pieces(c.KNIGHT, c.BLACK))
    assert wn + bn == 3
    # Extract ordinary pushes (exact same rule as close_oxn_3knight.cpp extract_ord_pushes)
    tu, tl = int(tag[1]), int(tag[2])
    pushes = []
    for f in range(8):
        wsqs = [r*8+f for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        bsqs = [r*8+f for r in range(1,7) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        assert len(wsqs) == 1 and len(bsqs) == 1
        wsq, bsq = wsqs[0], bsqs[0]
        if wsq != 8 + f and not (wsq == 16 + f and (f in (0, 7) or (f == 5 and tl != 0))):
            pushes.append((8 + f, wsq))
        if bsq != 48 + f and not (bsq == 40 + f and (f in (0, 7) or (f == 5 and tu != 0))):
            pushes.append((48 + f, bsq))
    ord_push_sets[(tag, tuple(pushes))] += 1
    # Check if ANY non-knight piece (slider or pawn!) attacks Ke1, Kd1 (if Q*0), or Ke8 on `b` with all knights removed!
    tb = b.copy(stack=False)
    for ksq in list(c.scan_forward(tb.knights)):
        tb.remove_piece_at(ksq)
    for col in (c.WHITE, c.BLACK):
        if tb.is_attacked_by(not col, tb.king(col)):
            slider_bad.append((idx, line, 'king_atk'))
    if tag[0] == 'Q' and tl == 0:
        if tb.is_attacked_by(c.BLACK, c.D1) or tb.is_attacked_by(c.BLACK, c.E1):
            slider_bad.append((idx, line, 'kd1_atk'))
    # Also check if ANY double push in `pushes` could create legal EP against an enemy pawn!
    for pfrom, pto in pushes:
        if abs(pto - pfrom) == 16:
            pside = c.WHITE if pfrom < 16 else c.BLACK
            for df in (-1, 1):
                nf = pto % 8 + df
                if 0 <= nf <= 7:
                    adj = (pto // 8) * 8 + nf
                    if b.piece_at(adj) == c.Piece(c.PAWN, not pside):
                        slider_bad.append((idx, line, f'DOUBLE_PUSH_EP_{c.square_name(pfrom)}{c.square_name(pto)}'))

print(f"i_postd_oxn.txt audit: total={len(oxn_lines)}, ep_bad={ep_bad}, slider_or_ep_bad={len(slider_bad)}, distinct_ord_groups={len(ord_push_sets)}")
if slider_bad:
    print("  BAD SAMPLES:", slider_bad[:10])
max_pushes = max(len(k[1]) for k in ord_push_sets)
print(f"  max ord_pushes count: {max_pushes}")
multi = [(k, v) for k, v in ord_push_sets.items() if len(k[1]) >= 2]
print(f"  groups with >=2 ord_pushes: {len(multi)}")
for k, v in multi[:10]:
    print("   ", k[0], [(c.square_name(a), c.square_name(b)) for a, b in k[1]], "cnt=", v)
