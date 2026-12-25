#!/usr/bin/env python3
"""
SA-66 Audit 3 (Python Clean-Room): Independent From-Scratch Verification of ALL 122/122
(nb=5, lp=10) Depth-0 Certificates in certs_122_29p10p.txt (488 full games incl. J-duals!).
Does NOT import any SA-38 script.
"""
import time
from collections import Counter
from pathlib import Path
import chess as c

assert __debug__, "Must run Python without -O!"
assert c.__version__ == '2.0.0'

STAGE3 = Path('/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3')
T31 = Path('/Users/computer/checkmate-work/tracks/t31_14to16_interruptions')
REMOVE_PATH = Path(
    '/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/'
    'Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/'
    'Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove'
)

def indep_sig(b: c.Board):
    nb = lp = 0
    for f in range(8):
        wr = [r for r in range(8) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.WHITE)]
        br = [r for r in range(8) if b.piece_at(r*8+f) == c.Piece(c.PAWN, c.BLACK)]
        if wr and br and min(wr) < max(br):
            lw = sum(1 for r in wr if r < max(br))
            lb = sum(1 for r in br if r > min(wr))
            nb += 1
            lp += lw + lb
    return nb, lp

def j_uci(u: str) -> str:
    assert len(u) == 4
    fr = c.parse_square(u[:2]) ^ 56
    to = c.parse_square(u[2:]) ^ 56
    return c.square_name(fr) + c.square_name(to)

def replay_strict(starter: bool, ucis: list[str]):
    b = c.Board()
    b.turn = starter
    caps = 0
    max_hm = 0
    max_rep = 1
    rep = Counter()
    def rkey(x: c.Board):
        return (x.board_fen(), x.turn, x.castling_rights, x.ep_square if x.has_legal_en_passant() else None)
    rep[rkey(b)] += 1
    for u in ucis:
        assert not b.is_game_over(claim_draw=False)
        m = c.Move.from_uci(u)
        assert m.promotion is None, f"Unexpected promotion {u}"
        assert b.is_legal(m), f"Illegal move {u} on {b.fen()}"
        assert not b.is_castling(m), f"Unexpected castling {u}"
        if b.is_capture(m):
            caps += 1
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold draw at {u}"
        max_hm = max(max_hm, b.halfmove_clock)
        k = rkey(b)
        rep[k] += 1
        max_rep = max(max_rep, rep[k])
    assert caps == 3, f"Expected exactly 3 captures (0 4th-capture pruning), got {caps}"
    assert b.occupied.bit_count() == 29
    return b, max_hm, max_rep

def independently_extract_all_510_exits():
    """Independently re-extract ALL (nb<=4) and (nb==5,lp==10) 29p exits from T31 and C47."""
    found = []
    # 1) T31 oxp35 D1/D2
    CERTS = T31 / 'certs'
    for idx, pfen in enumerate((CERTS / 'oxp35_parents.txt').read_text().splitlines()):
        b = c.Board(pfen + ' 0 1')
        req = b.castling_rights
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                q = b.copy(stack=False); q.push(m1)
                nb, lp = indep_sig(q)
                assert nb >= 5
                if nb == 5 and lp == 10:
                    found.append(('T31_oxp35_d1', m1.uci(), ' '.join(q.fen().split()[:4])))
                continue
            q1 = b.copy(stack=False); q1.push(m1)
            if (q1.castling_rights & req) != req: continue
            if q1.is_check():
                for mr in q1.legal_moves:
                    qr = q1.copy(stack=False); qr.push(mr)
                    if (qr.castling_rights & req) != req: continue
                    assert q1.is_capture(mr)
                    nb, lp = indep_sig(qr)
                    assert nb >= 5
                    if nb == 5 and lp == 10:
                        found.append(('T31_oxp35_d1chk', mr.uci(), ' '.join(qr.fen().split()[:4])))
                continue
            if m1.uci() in ('a2a3', 'f2f3', 'h2h3', 'a3a4', 'h3h4'):
                for m2 in q1.legal_moves:
                    if q1.is_capture(m2):
                        q2 = q1.copy(stack=False); q2.push(m2)
                        nb, lp = indep_sig(q2)
                        assert nb >= 5
                        if nb == 5 and lp == 10:
                            found.append(('T31_oxp35_d2', m2.uci(), ' '.join(q2.fen().split()[:4])))
    # 2) T31 b2_pxn165 D1
    for idx, pfen in enumerate((CERTS / 'b2_pxn165_parents.txt').read_text().splitlines()):
        b = c.Board(pfen + ' 0 1')
        req = b.castling_rights
        for m1 in b.legal_moves:
            if b.is_capture(m1):
                q = b.copy(stack=False); q.push(m1)
                nb, lp = indep_sig(q)
                assert nb >= 5
                if nb == 5 and lp == 10:
                    found.append(('T31_pxn165_d1', m1.uci(), ' '.join(q.fen().split()[:4])))
                continue
            q1 = b.copy(stack=False); q1.push(m1)
            if (q1.castling_rights & req) != req: continue
            if q1.is_check():
                for mr in q1.legal_moves:
                    qr = q1.copy(stack=False); qr.push(mr)
                    if (qr.castling_rights & req) != req: continue
                    assert q1.is_capture(mr)
                    nb, lp = indep_sig(qr)
                    assert nb >= 5
                    if nb == 5 and lp == 10:
                        found.append(('T31_pxn165_d1chk', mr.uci(), ' '.join(qr.fen().split()[:4])))
    # 3) C47 pre42
    H_C47 = [56, 63, 0, 7]
    for k in sorted((STAGE3 / 'c47_cold2.txt').read_text().splitlines()):
        t, *w = k.split(); x, y, r, turn, u, v = map(int, w)
        if turn or x == 49: continue
        a = c.Board()
        a.castling_rights = sum(1 << h for j, h in enumerate(H_C47) if int(t[j // 2]) == 1 + j % 2)
        a.turn = False
        for i in (1, 6, 57, 62): a.remove_piece_at(i)
        a.set_piece_at(y, a.remove_piece_at(48 + x % 8))
        a.set_piece_at(16 + x % 8, a.remove_piece_at(8 + y % 8))
        for j, h in enumerate(H_C47):
            d = r // 5**j % 5
            if d >= 2: a.set_piece_at(h ^ 16, a.remove_piece_at(h ^ 8))
            if d & 1: a.set_piece_at(h ^ 1, a.remove_piece_at(h))
            if d == 4: a.set_piece_at(h ^ 8, a.remove_piece_at(h))
        for j, h in enumerate([53, 13]):
            if r // 625 >> j & 1: a.set_piece_at(h ^ 24, a.remove_piece_at(h))
        a.set_piece_at(u, c.Piece(c.KNIGHT, False))
        a.set_piece_at(v, c.Piece(c.KNIGHT, True))
        req = a.castling_rights
        for m in a.legal_moves:
            if a.is_capture(m):
                q = a.copy(stack=False); q.push(m)
                nb, lp = indep_sig(q)
                assert nb >= 5
                if nb == 5 and lp == 10:
                    found.append(('C47_pre42', m.uci(), ' '.join(q.fen().split()[:4])))
                continue
            q = a.copy(stack=False); q.push(m)
            if q.castling_rights != req: continue
            if q.is_check() and not q.is_checkmate() and all(q.is_capture(n) for n in q.legal_moves):
                for mr in q.legal_moves:
                    qr = q.copy(stack=False); qr.push(mr)
                    if (qr.castling_rights & req) != req: continue
                    nb, lp = indep_sig(qr)
                    assert nb >= 5
                    if nb == 5 and lp == 10:
                        found.append(('C47_pre42_chk', mr.uci(), ' '.join(qr.fen().split()[:4])))
    return found

def main():
    t0 = time.time()
    print("=" * 78)
    print("SA-66 AUDIT 3 (PYTHON): INDEPENDENT 122-CERT VERIFICATION (488 FULL REPLAYS)")
    print("=" * 78)

    # 1. Independently re-extract all (5,10) exits and verify exact multiset match with certs_122_29p10p.txt
    indep_found = independently_extract_all_510_exits()
    assert len(indep_found) == 122, f"Expected 122, independently extracted {len(indep_found)}"

    cert_lines = (STAGE3 / 'certs_122_29p10p.txt').read_text().splitlines()
    assert len(cert_lines) == 122

    # Load Checkmate-32/remove prefixes independently to check prefix matches!
    remove_prefixes = {}
    for line in REMOVE_PATH.read_text().splitlines():
        toks = line.split()
        if not toks: continue
        sq = c.parse_square(toks[0])
        if sq not in (c.C2, c.E2, c.F2, c.H2): continue
        ucis = toks[3:]
        for st in (c.WHITE, c.BLACK):
            b = c.Board(); b.turn = st
            ok = True
            for u in ucis:
                m = c.Move.from_uci(u)
                if not b.is_legal(m): ok = False; break
                b.push(m)
            if ok:
                goal = c.Board(); goal.remove_piece_at(sq)
                if b.board_fen() == goal.board_fen() and b.castling_rights == c.BB_CORNERS and b.ep_square is None:
                    remove_prefixes[(sq, st, b.turn)] = ucis
    assert len(remove_prefixes) == 16

    cert_extracted = []
    cls_counts = Counter()
    chk_counts = Counter()
    max_hm_all = 0
    max_rep_all = 0
    max_len_all = 0
    total_replays = 0

    for idx, cl in enumerate(cert_lines):
        parts = [x.strip() for x in cl.split('|')]
        assert len(parts) == 9 and int(parts[0]) == idx
        src, ctx, mv_uci, want_fk, rem_sq_name, init_t_s, w_str, b_str = parts[1:]
        cert_extracted.append((mv_uci, want_fk))

        rem_sq = c.parse_square(rem_sq_name)
        assert rem_sq in (c.C2, c.E2, c.F2, c.H2)
        init_turn = (init_t_s == 'w')
        w_ucis = w_str.split()
        b_ucis = b_str.split()
        max_len_all = max(max_len_all, len(w_ucis), len(b_ucis))

        # Check exact Checkmate-32/remove(v) prefix match!
        pw = remove_prefixes[(rem_sq, c.WHITE, init_turn)]
        pb = remove_prefixes[(rem_sq, c.BLACK, init_turn)]
        assert w_ucis[:len(pw)] == pw, f"Row {idx} White game does not start with remove({rem_sq_name})!"
        assert b_ucis[:len(pb)] == pb, f"Row {idx} Black game does not start with remove({rem_sq_name})!"
        assert w_ucis[len(pw):] == b_ucis[len(pb):], f"Row {idx} suffixes differ!"

        target = c.Board(want_fk + ' 0 1')
        assert target.occupied.bit_count() == 29
        assert indep_sig(target) == (5, 10)
        assert target.ep_square is None and not target.has_legal_en_passant()
        assert not target.is_checkmate() and not target.is_stalemate()
        # Verify home pieces claimed in report: Ke1, Ke8, Qd1, Qd8, Bc1, Bf1, Bf8
        for hsq, hpt, hcol in [
            (c.E1, c.KING, c.WHITE), (c.E8, c.KING, c.BLACK),
            (c.D1, c.QUEEN, c.WHITE), (c.D8, c.QUEEN, c.BLACK),
            (c.C1, c.BISHOP, c.WHITE), (c.F1, c.BISHOP, c.WHITE), (c.F8, c.BISHOP, c.BLACK),
        ]:
            assert target.piece_at(hsq) == c.Piece(hpt, hcol), f"Row {idx} missing home piece at {c.square_name(hsq)}"
        cls_counts[(src, ctx.split(':')[0], mv_uci, rem_sq_name, target.is_check())] += 1
        chk_counts[target.is_check()] += 1

        # Direct White-first & Black-first replays
        for starter, ucis in ((c.WHITE, w_ucis), (c.BLACK, b_ucis)):
            endb, hm, rp = replay_strict(starter, ucis)
            max_hm_all = max(max_hm_all, hm)
            max_rep_all = max(max_rep_all, rp)
            assert endb.board_fen() == target.board_fen()
            assert endb.turn == target.turn
            assert (endb.castling_rights & target.castling_rights) == target.castling_rights
            assert endb.ep_square is None and not endb.has_legal_en_passant()
            total_replays += 1

        # Explicit J-reflected Black-first & White-first replays reaching target.mirror()!
        j_tar = target.mirror()
        assert indep_sig(j_tar) == (5, 10)
        for starter, orig_ucis in ((c.BLACK, w_ucis), (c.WHITE, b_ucis)):
            j_ucis = [j_uci(u) for u in orig_ucis]
            endb, hm, rp = replay_strict(starter, j_ucis)
            max_hm_all = max(max_hm_all, hm)
            max_rep_all = max(max_rep_all, rp)
            assert endb.board_fen() == j_tar.board_fen()
            assert endb.turn == j_tar.turn
            assert (endb.castling_rights & j_tar.castling_rights) == j_tar.castling_rights
            assert endb.ep_square is None and not endb.has_legal_en_passant()
            total_replays += 1

    # Verify exact multiset equality between our independent extraction and certs_122_29p10p.txt!
    indep_ms = Counter((mv, fk) for _, mv, fk in indep_found)
    cert_ms = Counter(cert_extracted)
    assert indep_ms == cert_ms, f"Mismatch between indep extraction and certs_122! diff={indep_ms ^ cert_ms}"

    print(f"INDEPENDENT EXTRACTION BIJECTION: 122/122 EXACT MATCH (distinct_fen4={len(set(fk for _, fk in cert_extracted))})")
    print(f"INDEPENDENT PYTHON-CHESS REPLAYS: {total_replays}/488 PASS (244 direct + 244 J-dual)")
    print(f"  max_hm={max_hm_all} (<150), max_rep={max_rep_all} (<5), max_len={max_len_all}, 0 FIDE draws, 0 4th-cap pruning")
    print(f"  in_check={chk_counts[True]}, quiet={chk_counts[False]} (expected 69 check / 53 quiet)")
    print("  Breakdown by class:")
    for k, v in sorted(cls_counts.items()):
        print(f"    {k}: {v}")
    assert chk_counts[True] == 69 and chk_counts[False] == 53
    assert max_hm_all == 51 and max_len_all == 66
    print(f"AUDIT 3 (PYTHON) PASSED in {time.time()-t0:.2f}s!")

if __name__ == '__main__':
    main()
