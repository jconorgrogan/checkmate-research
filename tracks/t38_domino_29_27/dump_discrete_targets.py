"""
Dump and inspect all 505 Branch II and 812 Branch III-postD distinct reaching-any targets
(with exact priority flags r29, r28, r27) so we can close 100% of 29p/8p (97 + 30) AND as many
of the 505 + 812 (28p/4p & 27p/0-1p) as possible with explicit chess.Board() dual-starter games!
"""
import os, sys, json, time
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
import chess as c

assert __debug__

BASE = Path('/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47')
EQ31 = BASE / 'Checkmate-31-Equality'
FD = EQ31 / 'Checkmate-Four-Diagonals'
TS = FD / 'Checkmate-Three-Steps'
LATE_DIR = FD / 'wave4/late'
T07 = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16')
T38 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27')

sys.path.insert(0, str(T07))
import close_branch2_and_3postd as cb
sys.path.insert(0, str(T38))
import inspect_survivors as ins

bits = c.scan_forward

def dump_b2():
    sys.path.insert(0, str(TS / 'Checkmate-30-Proof/pawn31'))
    pairs_dir = TS / 'pairs'
    sys.path.insert(0, str(pairs_dir))
    old_cwd = os.getcwd()
    os.chdir(pairs_dir)
    import proof as pr
    covered = pr.read(['a0.txt', 'a270.txt', 'a540.txt', 'a810.txt', 'split.txt'])
    rows = pr.rows

    def other_newseeds(i, m, n, g):
        t, x, y, b = rows[i]
        s = next(iter(b.pieces(2, True)))
        h = s ^ 17
        if b.piece_at(h) != c.Piece(2, False): return None
        for z in bits(c.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
            a = b.copy(stack=False)
            a.set_piece_at(z, a.remove_piece_at(s))
            a.set_piece_at(s, a.remove_piece_at(h))
            if not pr.ok(t, x, y, a): continue
            seq = [m, c.Move(s, h), c.Move(z, s), n]
            try: q = pr.replay(a, [e.uci() for e in seq], True)
            except AssertionError: continue
            if pr.key(q) == pr.key(g): return a, seq
        return None

    targets = {}
    for i, (tag, x, y, b0) in enumerate(rows):
        for mm in b0.legal_moves:
            if b0.is_capture(mm):
                a = b0.copy(stack=False); a.push(mm)
                if a.castling_rights != b0.castling_rights: continue
                if b0.piece_type_at(mm.to_square) == c.PAWN and mm.to_square % 8 == y % 8 and b0.turn == False: continue
                if b0.piece_type_at(mm.from_square) == c.PAWN and b0.turn == True and mm.from_square % 8 == y % 8 and mm.to_square % 8 == x % 8: continue
                nb, lp, locked = ins.blocked_sig(a)
                if nb > 6: continue
                r29, r28, r27, stag = ins.reaches_targets(locked)
                if not (r29 or r28 or r27): continue
                closed = False
                if b0.piece_type_at(mm.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[mm.to_square] & ~b0.occupied):
                        cand = cb.stage(b0, mm.from_square, z)
                        if pr.ok(tag, x, y, cand) and cb.run_seq(cand, [c.Move(z, mm.to_square)], a):
                            closed = True; break
                if not closed and b0.piece_type_at(mm.from_square) != c.KNIGHT:
                    lk = next(iter(b0.pieces(c.KNIGHT, c.WHITE)))
                    for w in bits(c.BB_KNIGHT_ATTACKS[lk] & ~b0.occupied):
                        if closed: break
                        for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b0.occupied):
                            if z == lk: continue
                            cand = cb.stage(b0, lk, z)
                            if not pr.ok(tag, x, y, cand) or not cand.is_legal(mm): continue
                            c1 = cand.copy(stack=False); c1.push(mm)
                            if c1.castling_rights != cand.castling_rights: continue
                            for wait in c1.legal_moves:
                                if c1.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or c1.is_capture(wait): continue
                                if cb.run_seq(cand, [mm, wait, c.Move(z, w), cb.rev(wait), c.Move(w, lk)], a):
                                    closed = True; break
                            if closed: break
                if not closed and cb.safe_stationary_removal([b0], mm.to_square, tag):
                    closed = True
                if not closed:
                    key = (a.board_fen(), int(a.turn), a.castling_rights)
                    _, det = cb.cap_kind(b0, mm)
                    targets[key] = {
                        'src': 'B2_ply1', 'row': i, 'tag': tag, 'x': x, 'y': y, 'det': det,
                        'cap': mm.uci(), 'r29': r29, 'r28': r28, 'r27': r27, 'shape': list(stag),
                        'fen': a.board_fen(), 'turn': int(a.turn), 'rights': a.castling_rights,
                        'is_check': a.is_check(), 'b0_fen': b0.board_fen(),
                    }
                continue

            q = pr.step(b0, mm)
            if not q or (i, mm.uci()) in covered: continue
            for n in q.generate_legal_captures():
                a = q.copy(stack=False); a.push(n)
                if a.castling_rights != q.castling_rights: continue
                if not pr.locks(tag, x, y, b0) and other_newseeds(i, mm, n, a): continue
                if q.piece_type_at(n.to_square) == c.PAWN and n.to_square % 8 == y % 8 and q.turn == False: continue
                if q.piece_type_at(n.from_square) == c.PAWN and q.turn == True and n.from_square % 8 == y % 8 and n.to_square % 8 == x % 8: continue
                nb, lp, locked = ins.blocked_sig(a)
                if nb > 6: continue
                r29, r28, r27, stag = ins.reaches_targets(locked)
                if not (r29 or r28 or r27): continue
                closed = False
                if q.piece_type_at(n.from_square) == c.KNIGHT:
                    for z in bits(c.BB_KNIGHT_ATTACKS[n.to_square] & ~b0.occupied):
                        cand = cb.stage(b0, n.from_square, z)
                        if pr.ok(tag, x, y, cand) and cb.run_seq(cand, [mm, c.Move(z, n.to_square)], a):
                            closed = True; break
                if not closed:
                    for uk in b0.pieces(c.KNIGHT, c.BLACK):
                        if uk == n.from_square or closed: continue
                        for w in bits(c.BB_KNIGHT_ATTACKS[uk] & ~b0.occupied):
                            if closed: break
                            for z in bits(c.BB_KNIGHT_ATTACKS[w] & ~b0.occupied):
                                if z == uk: continue
                                cand = cb.stage(b0, uk, z)
                                if not pr.ok(tag, x, y, cand) or not cand.is_legal(mm): continue
                                c1 = cand.copy(stack=False); c1.push(mm)
                                if not c1.is_legal(n): continue
                                c2 = c1.copy(stack=False); c2.push(n)
                                if c2.castling_rights != cand.castling_rights: continue
                                for wait in c2.legal_moves:
                                    if c2.piece_type_at(wait.from_square) in (c.PAWN, c.KING) or c2.is_capture(wait): continue
                                    if cb.run_seq(cand, [mm, n, wait, c.Move(z, w), cb.rev(wait), c.Move(w, uk)], a):
                                        closed = True; break
                                if closed: break
                if not closed and cb.safe_stationary_removal([b0, q], n.to_square, tag):
                    closed = True
                if not closed:
                    key = (a.board_fen(), int(a.turn), a.castling_rights)
                    _, det = cb.cap_kind(q, n)
                    targets[key] = {
                        'src': 'B2_ply2', 'row': i, 'tag': tag, 'x': x, 'y': y, 'det': det,
                        'cap': f"{mm.uci()}+{n.uci()}", 'r29': r29, 'r28': r28, 'r27': r27, 'shape': list(stag),
                        'fen': a.board_fen(), 'turn': int(a.turn), 'rights': a.castling_rights,
                        'is_check': a.is_check(), 'b0_fen': b0.board_fen(),
                    }
    os.chdir(old_cwd)
    return list(targets.values())


def dump_b3post():
    late_files = sorted(str(f) for f in LATE_DIR.glob('*.vleft'))
    targets = {}
    with ProcessPoolExecutor(max_workers=14) as ex:
        for part in ex.map(ins._inspect_late_file, late_files):
            for it in part:
                src, t, x, y, d, det, cap, r29, r28, r27, stag, fen, turn, rights = it
                if not (r29 or r28 or r27): continue
                key = (fen, turn, rights)
                if key not in targets:
                    b = c.Board(fen + ' w - - 0 1')
                    b.turn = bool(turn); b.castling_rights = rights
                    targets[key] = {
                        'src': 'B3_' + src, 'tag': t, 'x': x, 'y': y, 'd': d, 'det': det,
                        'cap': cap, 'r29': r29, 'r28': r28, 'r27': r27, 'shape': list(stag),
                        'fen': fen, 'turn': turn, 'rights': rights, 'is_check': b.is_check(),
                    }
    return list(targets.values())


if __name__ == '__main__':
    b2 = dump_b2()
    b3 = dump_b3post()
    (T38 / 'b2_targets_505.json').write_text(json.dumps(b2, indent=1))
    (T38 / 'b3post_targets_812.json').write_text(json.dumps(b3, indent=1))
    print(f"Saved {len(b2)} B2 targets and {len(b3)} B3-postD targets.")
    print("\n--- SAMPLE B2 r29 targets (97 total) ---")
    b2_29 = [x for x in b2 if x['r29']]
    print("By (src, tag, x->y, cap, is_check):")
    for k, v in sorted(Counter((x['src'], x['tag'], f"{c.square_name(x['x'])}x{c.square_name(x['y'])}", x['det'], x['cap'], x['is_check']) for x in b2_29).items()):
        print(f"  {k}: {v}")
    print("\nFirst 5 B2 r29 examples:")
    for x in b2_29[:5]:
        print(" ", x)
    print("\nFirst 3 B2 r29 BxP examples:")
    for x in [z for z in b2_29 if z['det'] == 'BxP'][:3]:
        print(" ", x)
    print("\n--- SAMPLE B3-postD r29 targets (30 total) ---")
    b3_29 = [x for x in b3 if x['r29']]
    print("By (src, tag, x->y, d, cap, is_check):")
    for k, v in sorted(Counter((x['src'], x['tag'], f"{c.square_name(x['x'])}x{c.square_name(x['y'])}", c.square_name(x['d']), x['det'], x['cap'].split('+')[-1], x['is_check']) for x in b3_29).items()):
        print(f"  {k}: {v}")
    print("\nFirst 3 B3-postD r29 examples:")
    for x in b3_29[:3]:
        print(" ", x)
    print("\n--- B3-postD ALL 812 by (src, cap1, cap2_pawn_move, is_check) ---")
    for k, v in sorted(Counter((x['src'], f"{c.square_name(x['x'])}x{c.square_name(x['y'])}", x['cap'].split('+')[-1], x['is_check']) for x in b3).items()):
        print(f"  {k}: {v}")
    print("\n--- B2 ALL 505 by (src, cap1, det, cap2, is_check) ---")
    for k, v in sorted(Counter((x['src'], f"{c.square_name(x['x'])}x{c.square_name(x['y'])}", x['det'], x['cap'].split('+')[-1], x['is_check']) for x in b2).items()):
        print(f"  {k}: {v}")
