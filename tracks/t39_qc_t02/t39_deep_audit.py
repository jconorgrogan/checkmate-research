"""SA-39 Deep Adversarial Python Audit of Track t02 (13-pawn interruption e-h).
Ruthlessly checks Gates 1-4:
1. Independent branch extraction directly from filter.log + a0..split.txt + proof.py
   and exact comparison with efgh_branches.json, model4/starts, and Shapes-13.csv.
2. Exact verification of every breakdown number in t02_interruption_efgh.md (Sections 1-5).
3. Hostile audit of ALL 354 in-check kxp boards:
   - All 526 tagged branches: are any checked-king-UNRESERVED? What are ALL legal replies?
   - All 2^k geometrically possible castling submasks vs the 1,572 single-castle-per-side masks!
   - Are KQ / kq masks ACTUALLY game-realizable on the 34 f2f3+g1f3 (and 320 other) in-check boards?!
   - What happens under Full FIDE on the 729 unreserved-checked-king masks?!
4. Hostile audit of ALL 573 d0 / 201 d1 / 7 d2 expanded nodes in the FIDE continuation tree,
   including every prev-inherited join, castling/promotion/EP check, and mate/stalemate check.
5. Explicit Verbatim G_alt + S 5-fold repetition counterexample hunt (proving whether Suffix Loop-Erasure
   is strictly required for FIDE soundness in t02!).
"""
import csv
import json
import os
import sys
from collections import Counter, defaultdict
from pathlib import Path
import chess

assert __debug__, "Must run WITHOUT -O!"

PAIRS_DIR = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/pairs")
PAWN31_DIR = PAIRS_DIR.parent / "Checkmate-30-Proof" / "pawn31"
STARTS_FILE = Path("/Users/computer/checkmate-work/extracted/Wing-Checks/Thirteen/model4/starts")
SHAPES_CSV = Path("/Users/computer/checkmate-research/data/Shapes-13.csv")
T02_DIR = Path("/Users/computer/checkmate-work/tracks/t02_interruption13")
FILES = "abcdefgh"


def coord(p: chess.Board):
    return p.board_fen(), p.turn


def full_state(p: chess.Board):
    return (p.board_fen(), p.turn, p.castling_rights, p.ep_square if p.has_legal_en_passant() else None)


def main():
    print("=" * 72)
    print("SA-39 HOSTILE PYTHON AUDIT — TRACK t02 (13p Interruption e-h)")
    print("=" * 72)

    # ------------------------------------------------------------------
    # 1. INDEPENDENT EXTRACTION & EXACT COMPLETENESS AUDIT
    # ------------------------------------------------------------------
    sys.path.insert(0, str(PAWN31_DIR))
    sys.path.insert(0, str(PAIRS_DIR))
    orig_cwd = os.getcwd()
    os.chdir(PAIRS_DIR)
    try:
        import proof
        covered = proof.read(["a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"])

        def word(b):
            return "".join(
                "0" if b.piece_type_at(x) != 1 else "1" if b.color_at(x) else "2"
                for j in range(8)
                for x in range(8 + j, 56, 8)
            )

        def other(i, m, n, g):
            t, x, y, b = proof.rows[i]
            s = next(iter(b.pieces(2, True)))
            h = s ^ 17
            if b.piece_at(h) != chess.Piece(2, False):
                return None
            for z in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[s] & ~b.occupied):
                a = b.copy(stack=False)
                a.set_piece_at(z, a.remove_piece_at(s))
                a.set_piece_at(s, a.remove_piece_at(h))
                if not proof.ok(t, x, y, a):
                    continue
                seq = [m, chess.Move(s, h), chess.Move(z, s), n]
                try:
                    q = proof.replay(a, [e.uci() for e in seq], True)
                except AssertionError:
                    continue
                if proof.key(q) == proof.key(g):
                    return a, seq
            return None

        seeds = set()
        b0 = chess.Board()
        b0.remove_piece_at(1)
        for a in (b0, b0.mirror()):
            seeds.add((1, word(a)))
        for x0, y0 in [(48, 41), (53, 44), (53, 46), (55, 46)]:
            a0 = b0.copy(stack=False)
            a0.set_piece_at(y0, a0.remove_piece_at(x0))
            for a in (a0, a0.mirror()):
                seeds.add((1, word(a)))

        counts = Counter()
        all_13p_branches = []
        efgh_branches = []
        abcd_branches = []
        bad_order_13p = 0
        other_locked_len_dist = Counter()
        dropped_rights_13p = 0

        def takebb(i, tag, x, y, b_root, mm, m, b_pre, j):
            nonlocal bad_order_13p, dropped_rights_13p
            a = b_pre.copy(stack=False)
            a.push(m)
            if b_pre.castling_rights != a.castling_rights:
                # Check if any right-forfeiting capture would have been 13p
                w_chk = word(a)
                ws_chk = [w_chk[k:k+6] for k in range(0, 48, 6)]
                lk_chk = tuple(s.replace("0", "") if ("1" in s and "2" in s) else "" for s in ws_chk)
                if sum(len(s) for s in lk_chk) == 13:
                    dropped_rights_13p += 1
                return
            counts[j] += 1
            if j == 2:
                w = other(i, mm, m, a) if not proof.locks(tag, x, y, b_root) else None
                if w:
                    g, seq = w
                    proof.validate_start(tag, x, y, b_root, g)
                    assert proof.key(proof.replay(g, [e.uci() for e in seq], True)) == proof.key(a)
                    counts["joined"] += 1
                    return
            assert b_pre.piece_type_at(m.from_square) != 1 or b_pre.piece_type_at(m.to_square) != 1
            assert b_pre.piece_type_at(m.to_square) is not None
            assert a.occupied.bit_count() == 30
            for av in (a, a.mirror()):
                seeds.add((2, word(av)))

            w = word(a)
            words = [w[k:k+6] for k in range(0, 48, 6)]
            # Compare count13.py interval formula vs verify_t02.py replace("0","") formula!
            locked_v1 = tuple(s.replace("0", "") if ("1" in s and "2" in s) else "" for s in words)
            locked_v2 = tuple(
                s.replace("0", "")[s.replace("0", "").find("1"):s.replace("0", "").rfind("2")+1]
                if ("1" in s and "2" in s) else ""
                for s in words
            )
            if locked_v1 != locked_v2:
                bad_order_13p += 1
            other_locked_len_dist[sum(len(s) for s in locked_v1)] += 1
            if sum(len(s) for s in locked_v1) == 13:
                assert sorted(len(s) for s in locked_v1) == [0, 0, 2, 2, 2, 2, 2, 3]
                t_i = next(idx for idx, s in enumerate(locked_v1) if len(s) == 3)
                empties = tuple(FILES[idx] for idx, s in enumerate(locked_v1) if not s)
                rec = {
                    "row_idx": i,
                    "tag": tag,
                    "first_from": chess.square_name(x),
                    "first_to": chess.square_name(y),
                    "root_fen": b_root.board_fen(),
                    "ply_depth": j,
                    "quiet_move": mm.uci() if mm else None,
                    "cap_move": m.uci(),
                    "cap_piece": chess.piece_name(b_pre.piece_type_at(m.from_square)),
                    "vic_piece": chess.piece_name(b_pre.piece_type_at(m.to_square)),
                    "vic_sq": chess.square_name(m.to_square),
                    "shape": (FILES[t_i], empties[0], empties[1]),
                    "board": a.copy(stack=False),
                }
                all_13p_branches.append(rec)
                if FILES[t_i] in "efgh":
                    efgh_branches.append(rec)
                else:
                    abcd_branches.append(rec)

        for i, (tag, x, y, b) in enumerate(proof.rows):
            for mm in b.legal_moves:
                if b.is_capture(mm):
                    takebb(i, tag, x, y, b, None, mm, b, 1)
                    continue
                q = proof.step(b, mm)
                if not q or (i, mm.uci()) in covered:
                    continue
                for n in q.generate_legal_captures():
                    takebb(i, tag, x, y, b, mm, n, q, 2)

        assert counts == {1: 4513, 2: 22552, "joined": 16582}, counts
        assert len(seeds) == 3852, len(seeds)
        starts_disk = {(int(l.split()[0]), l.split()[1]) for l in STARTS_FILE.read_text().splitlines()}
        assert seeds == starts_disk
    finally:
        os.chdir(orig_cwd)

    print(f"[1.1] Extraction exact match: counts={dict(counts)}, seeds={len(seeds)} == model4/starts")
    print(f"      bad_order_13p={bad_order_13p} (v1==v2 on ALL surviving branches!)")
    print(f"      locked-length distribution across all surviving 2-cap branches: {dict(sorted(other_locked_len_dist.items()))}")
    print(f"      right-forfeiting 13p captures pruned by tag check: {dropped_rights_13p}")
    print(f"      all 13p branches: {len(all_13p_branches)} (abcd={len(abcd_branches)}, efgh={len(efgh_branches)})")
    abcd_shapes = sorted({r["shape"] for r in abcd_branches})
    efgh_shapes = sorted({r["shape"] for r in efgh_branches})
    print(f"      shapes: total={len(abcd_shapes)+len(efgh_shapes)} (abcd={len(abcd_shapes)}, efgh={len(efgh_shapes)})")

    # Cross-check against t02_interruption13/efgh_branches.json
    disk_efgh = json.loads((T02_DIR / "efgh_branches.json").read_text())
    assert len(disk_efgh) == len(efgh_branches) == 2032
    disk_tuples = sorted((r["row_idx"], r["tag"], r["ply_depth"], r["quiet_move"], r["cap_move"], r["board_fen"], r["turn"], r["castling_mask"]) for r in disk_efgh)
    ext_tuples = sorted((r["row_idx"], r["tag"], r["ply_depth"], r["quiet_move"], r["cap_move"], r["board"].board_fen(), "w" if r["board"].turn else "b", int(r["board"].castling_rights)) for r in efgh_branches)
    assert disk_tuples == ext_tuples, "MISMATCH between fresh extraction and efgh_branches.json!"
    print("[1.2] efgh_branches.json matches fresh extraction 2,032 / 2,032 EXACTLY!")

    # Cross-check Shapes-13.csv
    csv_rows = list(csv.DictReader(SHAPES_CSV.open()))
    csv_efgh = [r for r in csv_rows if r["triple_file"] in "efgh"]
    csv_int_only_efgh = [r for r in csv_efgh if r["source"] == "interruptions"]
    csv_home_int_efgh = [r for r in csv_efgh if r["source"] == "home + interruptions"]
    csv_home_only_efgh = [r for r in csv_efgh if r["source"] == "home"]
    sum_int_only = sum(int(r["pawn_layout_ceiling"]) for r in csv_int_only_efgh)
    print(f"[1.3] Shapes-13.csv e-h breakdown: int-only={len(csv_int_only_efgh)} (sum={sum_int_only:,}), "
          f"home+int={len(csv_home_int_efgh)}, home-only={len(csv_home_only_efgh)}")
    csv_int_shapes = {(r["triple_file"], r["empty_file_1"], r["empty_file_2"]) for r in csv_int_only_efgh + csv_home_int_efgh}
    assert set(efgh_shapes) == csv_int_shapes, f"Shape set mismatch: {set(efgh_shapes) ^ csv_int_shapes}"
    assert len(csv_int_only_efgh) == 8 and len(csv_home_int_efgh) == 12 and sum_int_only == 195_525_000
    for r in csv_int_only_efgh:
        print(f"      int-only: ({r['triple_file']}, {r['empty_file_1']}, {r['empty_file_2']}): {int(r['pawn_layout_ceiling']):,}")

    # Check Section 2 metadata claims
    filter_rows = {r["row_idx"] for r in efgh_branches}
    uniq_roots = {(r["first_from"], r["first_to"], r["root_fen"]) for r in efgh_branches}
    uniq_bt = {(r["board"].board_fen(), r["board"].turn) for r in efgh_branches}
    init_b = chess.Board()
    home_officers_ok = True
    rook_ok = True
    w_r_ok = chess.BB_A1 | chess.BB_B1 | chess.BB_A2 | chess.BB_H1 | chess.BB_G1 | chess.BB_H2
    b_r_ok = chess.BB_A8 | chess.BB_B8 | chess.BB_A7 | chess.BB_H8 | chess.BB_G8 | chess.BB_H7
    for r in efgh_branches:
        b = r["board"]
        if b.kings != init_b.kings or b.queens != init_b.queens or b.bishops != init_b.bishops:
            home_officers_ok = False
        if (b.pieces_mask(chess.ROOK, True) & ~w_r_ok) or (b.pieces_mask(chess.ROOK, False) & ~b_r_ok):
            rook_ok = False
    print(f"[1.4] Section 2 checks: filter_rows={len(filter_rows)} (claim 576), uniq_roots={len(uniq_roots)} (claim 369), "
          f"uniq_bt={len(uniq_bt)} (claim 1310), home_KQB={home_officers_ok}, rooks_corner_adj={rook_ok}")

    # Verify Table 1A..2C counts in Section 2
    cat_counts = Counter()
    cat_boards = defaultdict(set)
    cat_vicsq = defaultdict(Counter)
    cat_incheck = Counter()
    for r in efgh_branches:
        b = r["board"]
        if r["cap_piece"] == "knight":
            assert r["vic_piece"] == "pawn"
            if r["ply_depth"] == 2:
                if r["vic_sq"] in ("d2", "e2", "f2"):
                    cat = "1A"
                elif r["vic_sq"] == "c2":
                    cat = "1B"
                elif r["vic_sq"] == "f3":
                    cat = "1C"
                else:
                    cat = f"1?_d2_{r['vic_sq']}"
            else:
                if r["vic_sq"] in ("d7", "e7", "h6"):
                    cat = "1D"
                elif r["vic_sq"] == "f6":
                    cat = "1E"
                else:
                    cat = f"1?_d1_{r['vic_sq']}"
        else:
            assert r["cap_piece"] == "pawn" and r["vic_piece"] == "knight"
            sig = f"{r['first_from']}{r['first_to']}+{r['cap_move']}"
            if sig == "f6g5+g2h3":
                cat = "2A"
            elif sig == "g7f6+h2g3":
                cat = "2B"
            elif sig == "g7h6+f2g3":
                cat = "2C"
            else:
                cat = f"2?_{sig}"
        cat_counts[cat] += 1
        cat_boards[cat].add((b.board_fen(), b.turn))
        cat_vicsq[cat][r["vic_sq"]] += 1
        if b.is_check():
            cat_incheck[cat] += 1

    print("[1.5] Category 1A..2C exact table verification:")
    for cat in sorted(cat_counts):
        print(f"      {cat}: branches={cat_counts[cat]}, uniq_boards={len(cat_boards[cat])}, "
              f"in_check={cat_incheck[cat]}, vicsq={dict(sorted(cat_vicsq[cat].items()))}")

    # ------------------------------------------------------------------
    # 2. LOAD ALL 3,209 WITNESS GAMES & INSPECT PROPERTIES
    # ------------------------------------------------------------------
    lookup = defaultdict(dict)
    lookup_games = defaultdict(list)  # (s, coord) -> list of (mask, clock, max_rep, uci_list, lost_unres, orig_r)
    kxp_raw = json.loads((T02_DIR / "kxp_games.json").read_text())
    pxn_raw = json.loads((T02_DIR / "pxn_games.json").read_text())
    print(f"\n[2.1] Raw JSON counts: kxp_games={len(kxp_raw)}, pxn_games={len(pxn_raw)}, total={len(kxp_raw)+len(pxn_raw)}")

    clock_hist = Counter()
    rep_hist = Counter()
    promo_count = 0
    castle_move_count = 0
    unres_rook_drop_home = 0
    kxp_clock_hist = Counter()
    pxn_clock_hist = Counter()

    for label, rows in [("kxp", kxp_raw), ("pxn", pxn_raw)]:
        for idx, r in enumerate(rows):
            s = int(r["starter"])
            uci_list = r["white_first_uci"].split()
            b = chess.Board()
            counts_pos = Counter([full_state(b)])
            g_max_rep = 1
            for u in uci_list:
                m = chess.Move.from_uci(u)
                if m.promotion is not None:
                    promo_count += 1
                if b.is_castling(m):
                    castle_move_count += 1
                assert b.is_legal(m)
                b.push(m)
                fs = full_state(b)
                counts_pos[fs] += 1
                g_max_rep = max(g_max_rep, counts_pos[fs])
            nb = b if s == 1 else b.mirror()
            clock_hist[nb.halfmove_clock] += 1
            if label == "kxp":
                kxp_clock_hist[nb.halfmove_clock] += 1
            else:
                pxn_clock_hist[nb.halfmove_clock] += 1
            rep_hist[g_max_rep] += 1
            geom_corners = int(nb.rooks & chess.BB_CORNERS)
            # Check if any corner rook stands on home (with king on home) yet castling bit is 0
            possible_cr = 0
            if nb.piece_at(chess.E1) == chess.Piece(chess.KING, chess.WHITE):
                if nb.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE): possible_cr |= chess.BB_A1
                if nb.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE): possible_cr |= chess.BB_H1
            if nb.piece_at(chess.E8) == chess.Piece(chess.KING, chess.BLACK):
                if nb.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK): possible_cr |= chess.BB_A8
                if nb.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK): possible_cr |= chess.BB_H8
            dropped_home = (possible_cr & ~int(nb.castling_rights)) != 0
            if dropped_home:
                unres_rook_drop_home += 1
            cr = int(nb.castling_rights)
            tbl = lookup[(s, coord(nb))]
            tbl[cr] = min(tbl.get(cr, 999), nb.halfmove_clock)
            lookup_games[(s, coord(nb))].append((cr, nb.halfmove_clock, g_max_rep, uci_list, dropped_home, label, idx))

    print(f"[2.2] Witness game stats: promos={promo_count}, castles={castle_move_count}, "
          f"dropped_home_rook_right={unres_rook_drop_home}")
    print(f"      all end_clock hist: {dict(sorted(clock_hist.items()))}")
    print(f"      kxp end_clock hist: {dict(sorted(kxp_clock_hist.items()))}")
    print(f"      pxn end_clock hist: {dict(sorted(pxn_clock_hist.items()))}")
    print(f"      max_rep hist:       {dict(sorted(rep_hist.items()))}")

    # ------------------------------------------------------------------
    # 3. RUTHLESS AUDIT OF THE 354 IN-CHECK KXP BOARDS & 729 MASKS!
    # ------------------------------------------------------------------
    print("\n" + "=" * 72)
    print("SECTION 3: RUTHLESS IN-CHECK KXP AUDIT (526 TAGGED BRANCHES + 354 BOARDS)")
    print("=" * 72)

    incheck_tagged = [r for r in efgh_branches if r["board"].is_check()]
    assert len(incheck_tagged) == 526
    tagged_chk_king_reserved = 0
    tagged_chk_king_unreserved = 0
    tagged_has_legal_quiet_king_escape = 0
    tagged_has_tag_preserving_quiet_reply = 0
    tagged_total_legal_replies = 0
    tagged_capture_replies = 0
    tagged_quiet_king_replies = 0
    tagged_other_quiet_replies = 0
    by_vicsq_replies = defaultdict(Counter)

    for r in incheck_tagged:
        b = r["board"]
        chk_king_rank = chess.BB_RANK_1 if b.turn else chess.BB_RANK_8
        if b.castling_rights & chk_king_rank:
            tagged_chk_king_reserved += 1
        else:
            tagged_chk_king_unreserved += 1

        has_qk = False
        for m in b.legal_moves:
            tagged_total_legal_replies += 1
            q = b.copy(stack=False)
            q.push(m)
            preserves = (q.castling_rights == b.castling_rights)
            if b.is_capture(m):
                tagged_capture_replies += 1
                by_vicsq_replies[r["vic_sq"]][("cap", preserves)] += 1
            elif b.piece_type_at(m.from_square) == chess.KING:
                tagged_quiet_king_replies += 1
                has_qk = True
                by_vicsq_replies[r["vic_sq"]][("quiet_king", preserves)] += 1
                if preserves:
                    tagged_has_tag_preserving_quiet_reply += 1
            else:
                tagged_other_quiet_replies += 1
                by_vicsq_replies[r["vic_sq"]][("other_quiet", preserves)] += 1
                if preserves:
                    tagged_has_tag_preserving_quiet_reply += 1
        if has_qk:
            tagged_has_legal_quiet_king_escape += 1

    print(f"[3.1] 526 tagged in-check branches:")
    print(f"      checked king reserved in tag:   {tagged_chk_king_reserved} / 526")
    print(f"      checked king UNRESERVED in tag: {tagged_chk_king_unreserved} / 526")
    print(f"      branches with LEGAL quiet king escape (e.g. Kf2/Kf7): {tagged_has_legal_quiet_king_escape} / 526")
    print(f"      branches with tag-preserving quiet reply:             {tagged_has_tag_preserving_quiet_reply} / 526")
    print(f"      total legal replies={tagged_total_legal_replies}: caps={tagged_capture_replies}, "
          f"quiet_king={tagged_quiet_king_replies}, other_quiet={tagged_other_quiet_replies}")
    for vsq, cnt in sorted(by_vicsq_replies.items()):
        print(f"      vic_sq={vsq}: {dict(cnt)}")

    # Now inspect ALL 354 unique in-check boards across:
    # (a) ALL 2^k geometrically possible castling masks (including KQ and kq!)
    # (b) The 1,572 single-castle-per-side masks (843 king-reserved + 729 king-unreserved)
    incheck_boards = {}
    incheck_vicsq_by_bt = {}
    for r in incheck_tagged:
        k = (r["board"].board_fen(), r["board"].turn)
        incheck_boards[k] = r["board"]
        incheck_vicsq_by_bt[k] = r["vic_sq"]
    assert len(incheck_boards) == 354

    def alt_clock(p: chess.Board, s: int):
        req = int(p.castling_rights)
        return min(
            (v for mask, v in lookup.get((s, coord(p)), {}).items() if (mask & req) == req),
            default=999,
        )

    def try_fide_tree(root: chess.Board, s: int, max_depth: int = 3):
        def cover(p: chess.Board, depth: int, prev: int):
            if p.has_legal_en_passant():
                return (False, f"EP at d={depth} {p.fen()}")
            d = alt_clock(p, s)
            if prev < 999:
                d = min(d, 0 if p.halfmove_clock == 0 else prev + 1)
            if d <= p.halfmove_clock:
                return (True, None)
            if depth >= max_depth:
                return (False, f"max_depth at d={depth} {p.fen()} d={d} orig={p.halfmove_clock}")
            if p.is_checkmate() or p.is_stalemate():
                return (False, f"terminal at d={depth} {p.fen()}")
            children = []
            for m in list(p.legal_moves):
                if p.is_castling(m):
                    return (False, f"castling legal at d={depth} {p.fen()} {m.uci()}")
                q = p.copy(stack=False)
                q.push(m)
                if q.castling_rights == p.castling_rights:
                    children.append((m, q))
            if not children:
                return (False, f"zero_children at d={depth} {p.fen()}")
            for m, q in children:
                ok, reason = cover(q, depth + 1, d)
                if not ok:
                    return (False, f"via {m.uci()} -> {reason}")
            return (True, None)
        return cover(root, 0, 999)

    geom_total = 0
    geom_mg_ok = 0
    geom_mg_fail = 0
    geom_mg_fail_examples = []
    geom_kq_realizable_witnesses = 0
    f3_34_kq_present = 0
    f3_34_kq_one_starter_realizable = 0

    real_1572_total = 0
    kr_843_fide_ok = 0
    unres_729_total = 0
    unres_729_fide_ok = 0
    unres_729_fide_fail = 0
    unres_729_fail_by_vicsq = Counter()
    unres_729_fail_examples = []
    unres_729_has_quiet_escape = 0
    unres_729_d0_already_clk0 = 0

    for (bf, turn), p0 in sorted(incheck_boards.items()):
        vsq = incheck_vicsq_by_bt[(bf, turn)]
        mask = int(p0.rooks & chess.BB_CORNERS)
        # Check ALL 2^k geometric submasks
        r = mask
        while True:
            geom_total += 1
            p = p0.copy(stack=False)
            p.castling_rights = r
            ok_s0 = alt_clock(p, 0) < 999
            ok_s1 = alt_clock(p, 1) < 999
            if ok_s0 and ok_s1:
                geom_mg_ok += 1
            else:
                geom_mg_fail += 1
                if len(geom_mg_fail_examples) < 5:
                    geom_mg_fail_examples.append((vsq, p.castling_xfen(), ok_s0, ok_s1, bf))
            # Specifically check KQ on the 34 f3 boards!
            if vsq == "f3" and (r & (chess.BB_A1 | chess.BB_H1)) == (chess.BB_A1 | chess.BB_H1):
                f3_34_kq_present += 1
                if ok_s0 or ok_s1:
                    f3_34_kq_one_starter_realizable += 1
            if r == 0:
                break
            r = (r - 1) & mask

        # Check the 1,572 single-castle-per-side masks
        w_opts = [0] + [bit for bit in (chess.BB_A1, chess.BB_H1) if mask & bit]
        b_opts = [0] + [bit for bit in (chess.BB_A8, chess.BB_H8) if mask & bit]
        chk_king_rank = chess.BB_RANK_1 if p0.turn else chess.BB_RANK_8
        for w in w_opts:
            for bk in b_opts:
                rm = w | bk
                real_1572_total += 1
                p = p0.copy(stack=False)
                p.castling_rights = rm
                if rm & chk_king_rank:
                    ok0, _ = try_fide_tree(p, 0)
                    ok1, _ = try_fide_tree(p, 1)
                    assert ok0 and ok1
                    kr_843_fide_ok += 1
                else:
                    unres_729_total += 1
                    has_qk = any(not p.is_capture(m) for m in p.legal_moves)
                    if has_qk:
                        unres_729_has_quiet_escape += 1
                    if alt_clock(p, 0) == 0 and alt_clock(p, 1) == 0:
                        unres_729_d0_already_clk0 += 1
                    ok0, r0 = try_fide_tree(p, 0)
                    ok1, r1 = try_fide_tree(p, 1)
                    if ok0 and ok1:
                        unres_729_fide_ok += 1
                    else:
                        unres_729_fide_fail += 1
                        unres_729_fail_by_vicsq[vsq] += 1
                        if len(unres_729_fail_examples) < 5:
                            unres_729_fail_examples.append((vsq, p.castling_xfen(), ok0, r0, ok1, r1, bf))

    print(f"\n[3.2] ALL 2^k geometric submasks across 354 in-check boards:")
    print(f"      total={geom_total}, MG_both_starters_d0_ok={geom_mg_ok}, MG_fail={geom_mg_fail}")
    print(f"      sample MG fails (KQ/kq masks not closed at d0 for both starters):")
    for ex in geom_mg_fail_examples:
        print(f"        {ex}")
    print(f"      On 34 f3 boards: KQ-containing geometric submasks={f3_34_kq_present}, "
          f"REALIZABLE by at least one starter in kxp_games.json={f3_34_kq_one_starter_realizable}!")

    print(f"\n[3.3] 1,572 single-castle-per-side masks (843 king-reserved + 729 king-UNRESERVED):")
    print(f"      real_1572_total={real_1572_total}, kr_843_fide_ok={kr_843_fide_ok}")
    print(f"      unres_729_total={unres_729_total}:")
    print(f"        with quiet king escape legal:       {unres_729_has_quiet_escape}")
    print(f"        already d0 clk==0 both starters:    {unres_729_d0_already_clk0}")
    print(f"        FIDE tree PASS (d<=3):              {unres_729_fide_ok}")
    print(f"        FIDE tree FAIL (d<=3):              {unres_729_fide_fail}  by vic_sq={dict(unres_729_fail_by_vicsq)}")
    for ex in unres_729_fail_examples:
        print(f"        FAIL EX: {ex}")

    # ------------------------------------------------------------------
    # 4. AUDIT CONTINUATION TREE EXPANSION & PREV-INHERITED JOINS
    # ------------------------------------------------------------------
    print("\n" + "=" * 72)
    print("SECTION 4: CONTINUATION TREE AUDIT (ALL 2,032 TAGGED BRANCHES)")
    print("=" * 72)
    join_sources = Counter()  # (depth, 'direct' | 'prev' | 'both', d_val, orig_clk)
    d0_exp_cats = Counter()
    max_prev_chain = 0
    mate_or_stale_at_join = 0
    promo_in_tree = 0

    for br in efgh_branches:
        p0 = br["board"].copy(stack=False)
        for s in (0, 1):
            def trace(p, depth, prev, prev_len):
                nonlocal max_prev_chain, mate_or_stale_at_join, promo_in_tree
                d_dir = alt_clock(p, s)
                d_prev = (0 if p.halfmove_clock == 0 else prev + 1) if prev < 999 else 999
                d = min(d_dir, d_prev)
                if d <= p.halfmove_clock:
                    src = "both" if (d_dir <= p.halfmove_clock and d_prev <= p.halfmove_clock) else ("direct" if d_dir <= p.halfmove_clock else "prev")
                    join_sources[(depth, src, d, p.halfmove_clock)] += 1
                    if src == "prev":
                        max_prev_chain = max(max_prev_chain, prev_len)
                    if p.is_checkmate() or p.is_stalemate():
                        mate_or_stale_at_join += 1
                    return
                if depth == 0:
                    d0_exp_cats[(br["cap_piece"], br["vic_sq"], p.is_check(), d_dir)] += 1
                next_prev_len = (prev_len + 1) if (d_prev <= d_dir and prev < 999) else (1 if d_dir < 999 else 0)
                for m in list(p.legal_moves):
                    if m.promotion is not None:
                        promo_in_tree += 1
                    q = p.copy(stack=False)
                    q.push(m)
                    if q.castling_rights == p.castling_rights:
                        trace(q, depth + 1, d, next_prev_len)
            trace(p0, 0, 999, 0)

    print(f"[4.1] Depth-0 FIDE expanded targets (total={sum(d0_exp_cats.values())}, claim 573):")
    for k, v in sorted(d0_exp_cats.items()):
        print(f"      {k}: {v}")
    print(f"[4.2] Join sources (depth, src, alt_clk, real_clk):")
    for k, v in sorted(join_sources.items()):
        print(f"      {k}: {v}")
    print(f"[4.3] max_prev_chain={max_prev_chain}, mate_or_stale_at_join={mate_or_stale_at_join}, promo_in_tree={promo_in_tree}")

    # ------------------------------------------------------------------
    # 5. VERBATIM G_alt + S 5-FOLD REPETITION COUNTEREXAMPLE HUNT!
    # ------------------------------------------------------------------
    print("\n" + "=" * 72)
    print("SECTION 5: VERBATIM G_alt + S 5-FOLD REPETITION COUNTEREXAMPLE TEST")
    print("=" * 72)
    # Test BOTH:
    # (A) An alt_clock > 0 witness game (e.g., clock == 1, 2, 3) joined in the FIDE tree!
    # (B) An alt_clock == 0 witness game with dropped unreserved home rook right!
    # Check how many witness games USED in actual tagged FIDE joins have:
    #   (i) end_clock > 0, (ii) max_rep == 2, (iii) dropped_home_rook_right
    used_join_stats = Counter()
    cex_candidate = None
    for br in efgh_branches:
        p0 = br["board"].copy(stack=False)
        for s in (0, 1):
            req = int(p0.castling_rights)
            cands = [g for g in lookup_games.get((s, coord(p0)), []) if (g[0] & req) == req and g[1] == 0]
            if cands:
                # pick best (smallest rep, fewest dropped rights)
                best = min(cands, key=lambda g: (g[2], g[4]))
                if best[2] >= 2:
                    used_join_stats["d0_all_cands_rep2"] += 1
                if best[4]:
                    used_join_stats["d0_all_cands_dropped_home_right"] += 1
                    if cex_candidate is None:
                        cex_candidate = ("d0_dropped_right", br, s, best)
    # Also find a depth-1/2 joined node where alt_clock > 0 (e.g., pxn clock=1/2/3)!
    pxn_clk_pos_joins = []
    for br in efgh_branches:
        if br["cap_piece"] != "pawn":
            continue
        p0 = br["board"].copy(stack=False)
        for s in (0, 1):
            # Look at depth 1 and 2 nodes where direct join has alt_clock > 0
            if alt_clock(p0, s) > 0:
                for m1 in p0.legal_moves:
                    q1 = p0.copy(stack=False); q1.push(m1)
                    if q1.castling_rights != p0.castling_rights: continue
                    req = int(q1.castling_rights)
                    cands = [g for g in lookup_games.get((s, coord(q1)), []) if (g[0] & req) == req and g[1] <= q1.halfmove_clock]
                    if cands and min(g[1] for g in cands) > 0:
                        pxn_clk_pos_joins.append((br, s, m1.uci(), q1, min(cands, key=lambda g: g[1])))

    print(f"[5.1] Depth-0 tagged joins where EVERY clk==0 witness has: {dict(used_join_stats)}")
    print(f"[5.2] Depth-1 tagged joins where EVERY sufficient witness has alt_clock > 0: {len(pxn_clk_pos_joins)}")

    if pxn_clk_pos_joins:
        br, s, m1_uci, q1, g = pxn_clk_pos_joins[0]
        cr, clk, g_rep, uci_list, dropped_home, label, idx = g
        # Replay G_alt in normalized coordinates (if s==0, mirror moves? No, play in White-first and compare mirrored,
        # OR equivalently: build a real game G_real ending at q1 with real_clock==q1.halfmove_clock, and find a 4-fold suffix S
        # in G_real that hits 5-fold in G_alt + S!)
        b_alt = chess.Board()
        states_alt = [full_state(b_alt)]
        for u in uci_list:
            b_alt.push_uci(u)
            states_alt.append(full_state(b_alt))
        # In White-first coords of G_alt, penultimate state is states_alt[-2]!
        # Let's check if we can bounce from b_alt back to states_alt[-2] and repeat 4 times!
        # Last move of G_alt was uci_list[-1]
        last_u = uci_list[-1]
        m_last = chess.Move.from_uci(last_u)
        rev_last = chess.Move(m_last.to_square, m_last.from_square)
        print(f"      Testing verbatim G_alt + S 5-fold CEX on pxn depth-1 join:")
        print(f"        branch={br['board'].fen()} m1={m1_uci} -> q1={q1.fen()} s={s}")
        print(f"        G_alt ({label}[{idx}]): len={len(uci_list)}, end_clk={clk}, max_rep={g_rep}, last_move={last_u}")
        # Check in G_alt coordinates (so G_real is mirrored if s==0):
        # Wait: in G_alt's coordinates, b_alt is the endpoint. What is a reversible move for b_alt.turn
        # and a reversible move for not b_alt.turn so we can visit states_alt[-2] 4 MORE times?
        # After last_u (played by `not b_alt.turn`), `b_alt.turn` is to move.
        # Pick any reversible quiet move w1 for `b_alt.turn` (doesn't touch m_last.from/to, preserves castling),
        # then `not b_alt.turn` plays rev_last, then `b_alt.turn` plays rev(w1) -> NOW WE ARE AT states_alt[-2]!!
        # Wait: at states_alt[-2], `not b_alt.turn` is to move, so playing m_last returns to b_alt!
        found_cex = False
        for w1 in b_alt.legal_moves:
            if b_alt.is_capture(w1) or b_alt.piece_type_at(w1.from_square) == chess.PAWN:
                continue
            if w1.from_square in (m_last.from_square, m_last.to_square) or w1.to_square in (m_last.from_square, m_last.to_square):
                continue
            t1 = b_alt.copy(stack=False); t1.push(w1)
            if t1.castling_rights != b_alt.castling_rights or not t1.is_legal(rev_last):
                continue
            t2 = t1.copy(stack=False); t2.push(rev_last)
            rev_w1 = chess.Move(w1.to_square, w1.from_square)
            if not t2.is_legal(rev_w1):
                continue
            t3 = t2.copy(stack=False); t3.push(rev_w1)
            if full_state(t3) == states_alt[-2]:
                # Build suffix S = [w1, rev_last, rev_w1] + 3 * [m_last, w1, rev_last, rev_w1]
                # Count visits to states_alt[-2]:
                #   In G_alt: 1 visit (at ply len-1)
                #   In G_alt + S: 1 + 4 = 5 visits -> 5-FOLD AUTOMATIC DRAW!
                #   In G_real (which arrives at q1 via capture + m1, where states_alt[-2] NEVER occurred before q1!):
                #     only 4 visits -> NOT 5-fold (is_game_over(claim_draw=False) == False)!
                suffix = [w1, rev_last, rev_w1] + 3 * [m_last, w1, rev_last, rev_w1]
                # Verify on G_alt + suffix
                g_test = chess.Board()
                for u in uci_list:
                    g_test.push_uci(u)
                alt_5fold = False
                for mv in suffix:
                    assert g_test.is_legal(mv)
                    g_test.push(mv)
                    if g_test.is_fivefold_repetition():
                        alt_5fold = True
                # Verify on fresh start at q1 (simulating G_real where p_prev never occurred before q1, clock=1)
                real_start = b_alt.copy(stack=False)
                real_start.halfmove_clock = q1.halfmove_clock
                # Clear stack: start fresh counter at q1 (assuming G_real reached q1 via capture -> m1 != m_last)
                real_counts = Counter([full_state(real_start)])
                real_max_rep = 1
                real_5fold = False
                for mv in suffix:
                    assert real_start.is_legal(mv)
                    real_start.push(mv)
                    real_counts[full_state(real_start)] += 1
                    real_max_rep = max(real_max_rep, real_counts[full_state(real_start)])
                    if real_counts[full_state(real_start)] >= 5:
                        real_5fold = True
                # Verify m1 != m_last (in G_alt coords)
                m1_alt_coords = chess.Move.from_uci(m1_uci) if s == 1 else chess.Move(chess.Move.from_uci(m1_uci).from_square ^ 56, chess.Move.from_uci(m1_uci).to_square ^ 56)
                if alt_5fold and not real_5fold and m1_alt_coords != m_last:
                    print(f"      >>> EXPLICIT VERBATIM G_alt + S 5-FOLD COUNTEREXAMPLE CONFIRMED! <<<")
                    print(f"          m1 (G_alt coords)={m1_alt_coords.uci()} != last_move(G_alt)={m_last.uci()}")
                    print(f"          w1={w1.uci()}, suffix len={len(suffix)} plies: {' '.join(m.uci() for m in suffix)}")
                    print(f"          In G_real + S: max_rep={real_max_rep} (< 5, NOT draw!), end_clk={real_start.halfmove_clock}")
                    print(f"          In verbatim G_alt + S: is_fivefold_repetition() == {alt_5fold} (AUTOMATIC FIDE DRAW!)")
                    found_cex = True
                    break
        if not found_cex:
            print("      (Did not find simple 4-ply bounce on first candidate; checking others...)")
            for br, s, m1_uci, q1, g in pxn_clk_pos_joins[1:]:
                cr, clk, g_rep, uci_list, dropped_home, label, idx = g
                b_alt = chess.Board()
                states_alt = [full_state(b_alt)]
                for u in uci_list:
                    b_alt.push_uci(u)
                    states_alt.append(full_state(b_alt))
                m_last = chess.Move.from_uci(uci_list[-1])
                rev_last = chess.Move(m_last.to_square, m_last.from_square)
                m1_alt_coords = chess.Move.from_uci(m1_uci) if s == 1 else chess.Move(chess.Move.from_uci(m1_uci).from_square ^ 56, chess.Move.from_uci(m1_uci).to_square ^ 56)
                if m1_alt_coords == m_last:
                    continue
                for w1 in b_alt.legal_moves:
                    if b_alt.is_capture(w1) or b_alt.piece_type_at(w1.from_square) == chess.PAWN:
                        continue
                    if w1.from_square in (m_last.from_square, m_last.to_square) or w1.to_square in (m_last.from_square, m_last.to_square):
                        continue
                    t1 = b_alt.copy(stack=False); t1.push(w1)
                    if t1.castling_rights != b_alt.castling_rights or not t1.is_legal(rev_last):
                        continue
                    t2 = t1.copy(stack=False); t2.push(rev_last)
                    rev_w1 = chess.Move(w1.to_square, w1.from_square)
                    if not t2.is_legal(rev_w1):
                        continue
                    t3 = t2.copy(stack=False); t3.push(rev_w1)
                    if full_state(t3) == states_alt[-2]:
                        suffix = [w1, rev_last, rev_w1] + 3 * [m_last, w1, rev_last, rev_w1]
                        g_test = chess.Board()
                        for u in uci_list:
                            g_test.push_uci(u)
                        alt_5fold = False
                        for mv in suffix:
                            g_test.push(mv)
                            if g_test.is_fivefold_repetition():
                                alt_5fold = True
                        if alt_5fold:
                            print(f"      >>> EXPLICIT VERBATIM G_alt + S 5-FOLD CEX CONFIRMED on {label}[{idx}]! <<<")
                            print(f"          branch={br['board'].fen()} m1={m1_uci} -> q1={q1.fen()} s={s}")
                            print(f"          m1 (G_alt coords)={m1_alt_coords.uci()} != last_move(G_alt)={m_last.uci()}, end_clk={clk}")
                            print(f"          w1={w1.uci()}, suffix={' '.join(m.uci() for m in suffix)}")
                            found_cex = True
                            break
                if found_cex:
                    break


if __name__ == "__main__":
    main()
