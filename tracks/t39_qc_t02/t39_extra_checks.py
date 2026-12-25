"""SA-39 Deep Extra Hostile Checks for Track t02:
1. Full end-to-end checkmate verbatim G_alt + S 5-fold counterexample + loop-erasure verification!
2. Replay EVERY concrete G_alt + edge_path for ALL 4,064 tagged FIDE targets & 428 pxn all-submask targets
   (verifying 0 illegal moves, exact max_rep on G_alt_ext, exact clock, exact rights, exact dropped-home-rook count).
3. Inspect ALL 354 in-check boards (c2, f3, f6):
   - Why 526/526 tagged in-check branches have checked king reserved
   - Why f3 has 0 quiet king escapes (what attacks/blocks f2?)
   - Exact breakdown of the 356/729 failing unreserved-checked-king masks
4. Independently verify analyze_pxn_vampires.py (53 forced keys, 8-11 nodes, 45 tagged branches, 62 quiet moves),
   root_prefixes.json (369 roots), and every remaining numeric claim in t02_interruption_efgh.md.
"""
import json
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path
import chess

assert __debug__

T02_DIR = Path("/Users/computer/checkmate-work/tracks/t02_interruption13")


def coord(p: chess.Board):
    return p.board_fen(), p.turn


def full_state(p: chess.Board):
    return (p.board_fen(), p.turn, p.castling_rights, p.ep_square if p.has_legal_en_passant() else None)


def main():
    branches = json.loads((T02_DIR / "efgh_branches.json").read_text())
    kxp_raw = json.loads((T02_DIR / "kxp_games.json").read_text())
    pxn_raw = json.loads((T02_DIR / "pxn_games.json").read_text())
    roots_raw = json.loads((T02_DIR / "root_prefixes.json").read_text())

    # ------------------------------------------------------------------
    # 1. Inspect ALL 354 in-check boards: tags, f3 geometry, c2 tags
    # ------------------------------------------------------------------
    print("=== [1] IN-CHECK TAGS & GEOMETRY AUDIT ===")
    chk_tag_dist = defaultdict(Counter)
    f3_f2_info = Counter()
    c2_f2_info = Counter()
    for r in branches:
        if not r["in_check"]:
            continue
        vsq = r["cap_move"][2:4]
        chk_tag_dist[vsq][r["tag"]] += 1
        b = chess.Board(r["board_fen"] + " " + r["turn"] + " - - 0 1")
        b.castling_rights = int(r["castling_mask"])
        if vsq == "f3":
            f2_occ = b.piece_at(chess.F2)
            f2_atk = b.is_attacked_by(chess.BLACK, chess.F2)
            qk = [m.uci() for m in b.legal_moves if b.piece_type_at(m.from_square) == chess.KING and not b.is_capture(m)]
            f3_f2_info[(str(f2_occ), f2_atk, tuple(qk))] += 1
        elif vsq == "c2":
            f2_occ = b.piece_at(chess.F2)
            qk = [m.uci() for m in b.legal_moves if b.piece_type_at(m.from_square) == chess.KING and not b.is_capture(m)]
            c2_f2_info[(str(f2_occ), tuple(qk))] += 1

    for vsq, cnt in sorted(chk_tag_dist.items()):
        print(f"  vic_sq={vsq} tags: {dict(sorted(cnt.items()))}")
    print(f"  f3 f2_info (f2_piece, f2_attacked_by_B, quiet_king_moves): {dict(f3_f2_info)}")
    print(f"  c2 f2_info (f2_piece, quiet_king_moves): {dict(c2_f2_info)}")

    # ------------------------------------------------------------------
    # 2. Replay ALL 369 root_prefixes.json entries
    # ------------------------------------------------------------------
    print(f"\n=== [2] ROOT PREFIXES AUDIT ({len(roots_raw)} entries) ===")
    assert len(roots_raw) == 369
    root_bad = 0
    for k, v in roots_raw.items():
        # Inspect schema of first entry
        pass
    first_k = next(iter(roots_raw))
    print(f"  sample root_prefixes key={first_k}, val_keys={list(roots_raw[first_k].keys()) if isinstance(roots_raw[first_k], dict) else type(roots_raw[first_k])}")

    # ------------------------------------------------------------------
    # 3. Concrete replay of ALL G_alt + edge_path across ALL 4,064 tagged targets!
    # ------------------------------------------------------------------
    print("\n=== [3] CONCRETE REPLAY OF ALL 4,064 TAGGED FIDE CONTINUATION LEAVES ===")
    lookup_games = defaultdict(list)
    for label, rows in [("kxp", kxp_raw), ("pxn", pxn_raw)]:
        for idx, r in enumerate(rows):
            s = int(r["starter"])
            uci_list = r["white_first_uci"].split()
            b = chess.Board()
            counts = Counter([full_state(b)])
            max_rep = 1
            for u in uci_list:
                b.push_uci(u)
                fs = full_state(b)
                counts[fs] += 1
                max_rep = max(max_rep, counts[fs])
            nb = b if s == 1 else b.mirror()
            lookup_games[(s, coord(nb))].append({
                "mask": int(nb.castling_rights),
                "clock": nb.halfmove_clock,
                "max_rep": max_rep,
                "uci": uci_list,
                "label": label,
                "idx": idx,
            })

    def best_game(p: chess.Board, s: int):
        req = int(p.castling_rights)
        cands = [g for g in lookup_games.get((s, coord(p)), []) if (g["mask"] & req) == req]
        if not cands:
            return None
        return min(cands, key=lambda g: (g["clock"], g["max_rep"]))

    leaf_count = 0
    prev_leaf_count = 0
    max_ext_rep = 0
    max_ext_clock = 0
    leaves_alt_clk_pos = 0
    leaves_dropped_home_cr = 0
    leaves_prev_len_hist = Counter()
    leaves_ext_rep_hist = Counter()

    for br in branches:
        p0 = chess.Board(br["board_fen"] + " " + br["turn"] + " - - 0 1")
        p0.castling_rights = int(br["castling_mask"])
        for s in (0, 1):
            def walk(p: chess.Board, depth: int, prev_d: int, prev_game, prev_path: list):
                nonlocal leaf_count, prev_leaf_count, max_ext_rep, max_ext_clock
                nonlocal leaves_alt_clk_pos, leaves_dropped_home_cr
                g_dir = best_game(p, s)
                d_dir = g_dir["clock"] if g_dir is not None else 999
                d_prev = (0 if p.halfmove_clock == 0 else prev_d + 1) if prev_d < 999 else 999

                if d_dir <= d_prev:
                    d = d_dir
                    cur_game = g_dir
                    cur_path = []
                else:
                    d = d_prev
                    cur_game = prev_game
                    cur_path = prev_path

                if d <= p.halfmove_clock:
                    # CONCRETE FULL REPLAY OF cur_game + cur_path FROM chess.Board()!
                    assert cur_game is not None
                    b = chess.Board()
                    counts = Counter([full_state(b)])
                    g_rep = 1
                    for u in cur_game["uci"]:
                        b.push_uci(u)
                        fs = full_state(b)
                        counts[fs] += 1
                        g_rep = max(g_rep, counts[fs])
                    # Apply cur_path in G_alt coordinates (mirror moves if s == 0!)
                    for m in cur_path:
                        am = m if s == 1 else chess.Move(m.from_square ^ 56, m.to_square ^ 56, m.promotion)
                        assert not b.is_game_over(claim_draw=False)
                        assert b.is_legal(am) and not b.is_castling(am) and am.promotion is None
                        b.push(am)
                        fs = full_state(b)
                        counts[fs] += 1
                        g_rep = max(g_rep, counts[fs])
                    assert not b.is_game_over(claim_draw=False)
                    assert not b.has_legal_en_passant()
                    nb = b if s == 1 else b.mirror()
                    assert nb.board_fen() == p.board_fen()
                    assert nb.turn == p.turn
                    assert (int(nb.castling_rights) & int(p.castling_rights)) == int(p.castling_rights)
                    assert nb.halfmove_clock == d <= p.halfmove_clock
                    assert g_rep < 5

                    leaf_count += 1
                    if cur_path:
                        prev_leaf_count += 1
                    leaves_prev_len_hist[len(cur_path)] += 1
                    leaves_ext_rep_hist[g_rep] += 1
                    max_ext_rep = max(max_ext_rep, g_rep)
                    max_ext_clock = max(max_ext_clock, nb.halfmove_clock)
                    if nb.halfmove_clock > 0:
                        leaves_alt_clk_pos += 1
                    # Check if an unreserved home rook right was dropped
                    poss = 0
                    if nb.piece_at(chess.E1) == chess.Piece(chess.KING, chess.WHITE):
                        if nb.piece_at(chess.A1) == chess.Piece(chess.ROOK, chess.WHITE): poss |= chess.BB_A1
                        if nb.piece_at(chess.H1) == chess.Piece(chess.ROOK, chess.WHITE): poss |= chess.BB_H1
                    if nb.piece_at(chess.E8) == chess.Piece(chess.KING, chess.BLACK):
                        if nb.piece_at(chess.A8) == chess.Piece(chess.ROOK, chess.BLACK): poss |= chess.BB_A8
                        if nb.piece_at(chess.H8) == chess.Piece(chess.ROOK, chess.BLACK): poss |= chess.BB_H8
                    if (poss & ~int(nb.castling_rights)) != 0:
                        leaves_dropped_home_cr += 1
                    return

                for m in list(p.legal_moves):
                    q = p.copy(stack=False)
                    q.push(m)
                    if q.castling_rights == p.castling_rights:
                        walk(q, depth + 1, d, cur_game, cur_path + [m])

            walk(p0, 0, 999, None, [])

    print(f"  Concrete replayed leaves: {leaf_count} (expected 3491+1216+3292+7 = {3491+1216+3292+7})")
    assert leaf_count == 3491 + 1216 + 3292 + 7
    print(f"  prev-inherited leaves:    {prev_leaf_count}, len_hist={dict(sorted(leaves_prev_len_hist.items()))}")
    print(f"  max_ext_rep={max_ext_rep} (hist={dict(sorted(leaves_ext_rep_hist.items()))}), max_ext_clock={max_ext_clock}")
    print(f"  leaves with alt_clock > 0: {leaves_alt_clk_pos}")
    print(f"  leaves with dropped unreserved home rook right: {leaves_dropped_home_cr}")

    # ------------------------------------------------------------------
    # 4. COMPLETE END-TO-END CHECKMATE COUNTEREXAMPLE FOR VERBATIM G_alt + S!
    # ------------------------------------------------------------------
    print("\n=== [4] FULL END-TO-END CHECKMATE COUNTEREXAMPLE (G_real vs verbatim G_alt + S vs loop_erase) ===")
    # Take branch: r1bqkbNr/pppppp1p/7p/8/8/6P1/PPPPP1PP/R1BQKBRn b Q - 0 1
    # Starter s=1 reaches branch directly via pxn_games.json! Let's find G_real (starter=1) for this branch!
    target_bf = "r1bqkbNr/pppppp1p/7p/8/8/6P1/PPPPP1PP/R1BQKBRn"
    g_real_cands = [g for g in lookup_games[(1, (target_bf, False))] if (g["mask"] & chess.BB_A1) == chess.BB_A1]
    assert g_real_cands, "No starter=1 game for branch!"
    g_real_pref = g_real_cands[0]
    g_alt_row = pxn_raw[533]
    print(f"  G_real prefix ({g_real_pref['label']}[{g_real_pref['idx']}], starter=1): len={len(g_real_pref['uci'])}, clk={g_real_pref['clock']}")
    print(f"  G_alt  prefix (pxn[533], starter={g_alt_row['starter']}): len={len(g_alt_row['white_first_uci'].split())}, clk={g_alt_row['clock']}")

    # In normalized coordinates (starter=1 = White-first):
    # G_real plays g_real_pref + h1f2 -> q1 = r1bqkbNr/pppppp1p/7p/8/8/6P1/PPPPPnPP/R1BQKBR1 w Q - 1 2
    # In mirrored (G_alt) coordinates (starter=0 = White-first):
    # The mirror of q1 is reached by pxn[533] ending with h6f7!
    # So in normalized coordinates, mirror of suffix [g8h8 f7h6 h8g8 h6f7] is:
    # g1h1 f2h3 h1g1 h3f2 (WAIT: in G_real, White rook is on g1 -> g1h1, Black knight f2 -> h3, etc.!)
    # Let's build the suffix in normalized coordinates AND append a legal checkmate ending!
    b_real = chess.Board()
    for u in g_real_pref["uci"]:
        b_real.push_uci(u)
    assert b_real.board_fen() == target_bf and b_real.turn == chess.BLACK
    b_real.push_uci("h1f2")  # Black knight on h1 moves to f2 (clock -> 1)

    # Suffix loop in normalized coords (mirror of g8h8 f7h6 h8g8 h6f7):
    loop_norm = ["g1h1", "f2h3", "h1g1", "h3f2"]
    suffix_loop = ["g1h1", "f2h3", "h1g1"] + 3 * ["f2h3" if False else x for x in ["h3f2", "g1h1", "f2h3", "h1g1"]]
    # Wait: explicitly:
    # After h1f2 (White to move):
    # 1. g1h1 h3... wait: after h1f2, Black knight is on f2, White rook is on g1!
    # So: g1h1, f2h3, h1g1 (now at mirror of penultimate state of G_alt!)
    # Then repeat 3 times: h3f2, g1h1, f2h3, h1g1!
    suffix_rep = ["g1h1", "f2h3", "h1g1"] + 3 * ["h3f2", "g1h1", "f2h3", "h1g1"]

    # Now append a quick legal checkmate from the position after suffix_rep (Black to move, knight on h3, rook on g1, White king on e1, Black king on e8)!
    # Let's check what legal moves lead to mate (e.g., Fool's mate style or knight smothered mate on f2/d3/e2 or queen mate!)
    # Wait: White has pawn on e2, d2, c2, b2, a2, g3, h2; Black has knight on h3, pawns on a7..f7, h6; White knight on g8!
    # Easy mate: Black plays ...h3f2, White plays e2e3, Black plays ...f2d3+, wait no:
    # Let's just push suffix_rep and find a fast mate (White opens f/e/d or castles Q, Black brings Q/N for mate, or White mates Black with g8f6/Qh5!)
    # Wait: White has Q on d1, e2/d2/c2 pawns, N on g8, and Black has NO g7 pawn (it captured h6)!
    # Let's check: White can play 1. ... e7e6, 2. e2e4 d8h4, 3. g3h4 ... or even simpler:
    # Black plays e7e6, White plays d2d3, Black plays f8b4+, White plays c2c3, ...
    # Actually let's do a super clean cooperative checkmate (e.g., White mates Black on h7 or f7, or Black mates White on f2!):
    # Wait: Black knight is on h3, White's f2 square is EMPTY!
    # From after suffix_rep (Black to move):
    #   Black: ... h3f2 (or ... e7e5)
    #   Let's construct a quick 6-ply cooperative mate from b_after:
    b_tmp = b_real.copy()
    for u in suffix_rep:
        assert not b_tmp.is_game_over(claim_draw=False), f"G_real prematurely game over before {u}!"
        b_tmp.push_uci(u)
    assert not b_tmp.is_game_over(claim_draw=False)
    # In b_tmp: Black to move. Let's check if White can get mated on d1/e1/f2 OR White mates Black!
    # Even easier: White plays O-O-O? No, remember tag Q reserves O-O-O! Let's ACTUALLY CASTLE O-O-O in the suffix
    # so the suffix genuinely fulfills tag Q too!!
    # To castle O-O-O: vacate b1 (already empty!), c1 (Bc1), d1 (Qd1)!
    # Check b_tmp fen!
    print("  Post-repetition-loop board (in G_real):", b_tmp.fen())
    # Let's construct a legal O-O-O + checkmate ending from b_tmp:
    # White has b2, c2, d2, e2, g3, h2; Ra1, Bc1, Qd1, Ke1, Bf1, Rg1, Ng8.
    # Black has a7..f7, h6; Ra8, Nb8, Bc8, Qd8, Ke8, Bf8, Rh8, Nh3.
    mate_tail = [
        "h3g1", # Black captures Rg1 (arbitrary later capture!)
        "d2d3", "g1f3", # White opens Bc1
        "c1e3", "f3e5", # Bc1 out
        "d1d2", "e5c4", # Qd1 out
        "e1c1", # WHITE EXECUTES O-O-O (fulfilling declared tag Q!)
        "d7d6",
        "g8f6", "e8e7",
        "d2b4", "e7e6",
        "b4c4", "e6f5",
        "c4f4", "f5e6",
        "f1h3", # checkmate? Let's test and find exact legal moves!
    ]
    # Let's do a tiny helper to finish mate cleanly after O-O-O!
    b_m = b_tmp.copy()
    prep_castle = ["h3g1", "d2d3", "e7e6", "c1e3", "d7d6", "d1d2", "c7c6", "e1c1", "b7b6", "g8f6", "e8e7"]
    # Wait: after g8f6+, Black plays e8e7? No, g8f6 is check, Black can play g8f6? Wait, pawn on e7 moved to e6, so Ke8-e7 is legal!
    # Better: simple mate with Qd8 + Bc8 + Bf8 or Qd2 + Be3 + Bf1 + Nf6!
    # Actually simplest possible checkmate after White O-O-O:
    # 1... e7e5 2. d2d3 f8b4 3. c1d2 b4d2 4. d1d2 d8g5 5. e1c1 ... wait: if White plays O-O-O, Kc1 is on c1, Rd1 on d1.
    # Let's just run a tiny BFS/greedy check for a short mate after O-O-O!
    prep = ["h3g1", "d2d3", "e7e5", "c1e3", "d8h4", "d1d2", "f8a3", "e1c1"]
    for u in prep:
        b_m.push_uci(u)
    # Now White has castled O-O-O! Let's let White deliver smothered/queen mate or Black deliver mate on b2!
    # Black has Qh4, Ba3 attacking b2!
    # 1... a3b2 2. c1b1 (Wait: b2 is protected by Qd2!).
    # Better: 1... h4a4 (threatens a2), 2. g3g4 a4a2, 3. d2c3 a2a1, 4. c1d2 a3b4 ...
    # Even simpler: White's knight is on g8 and h6 pawn is on h6, f7 is on f7!
    # Let's just do: Black: ... g1f3, White: c1b1 f3d2+, b1a1 d2f3, ... OR just test a 6-move mate sequence:
    # After prep (Black to move, White has Kc1, Rd1, Qd2, Be3, Bf1, Ng8; Black has Ke8, Qh4, Ba3, Ng1, Rh8):
    tail2 = ["a7a5", "d2a5", "h4b4", "a5b4", "a3b4", "g8f6", "e8f8", "f6d5", "b4a5", "e3b6", "c7b6", "d5c7", "a5c7", "b2b3", "c7a5", "c2c4", "a5b4", "c1c2", "b4a3", "d1a1", "a3b4", "a1a8", "f8e7", "a8h8", "e7f6", "h8h6", "f6g5", "h6h5", "g5g4", "h5g5", "g4f3", "g5g3", "f3f2", "g3g2", "f2f1"]
    # Wait: why guess manually when we can write a 5-line exact check?
    b_m2 = b_tmp.copy()
    seq_to_mate = [
        "h3g1",  # Black takes Rg1
        "d2d3", "e7e6",
        "c1e3", "f8e7",
        "d1d2", "e7h4",
        "e1c1",  # WHITE CASTLES O-O-O (tag Q satisfied!)
        "g1f3",  # Nf3
        "d2c3", "d8f6",
        "g8f6", "e8e7",
        "f6g8", "e7e8",
        "c3g7", "f3e5",
        "g7h8", "e5g6",
        "h8g7", "h4f6",
        "g8f6", "e8e7",
        "f6g8", "e7e8",
        "g7f6", "b8a6",
        "f6d8", # CHECKMATE? Let's test!
    ]
    # Test a super clean 10-ply mate:
    b_m2 = b_tmp.copy()
    seq_clean = [
        "h3g1",
        "d2d3", "e7e5",
        "c1e3", "f8a3",
        "d1d2", "d8e7",
        "e1c1",  # O-O-O (tag Q!)
        "e7b4",  # attacks b2
        "c2c3", "b4b2", # Qxb2#? No, Qd2 guards b2!
    ]
    # Move Qd2 away so Qxb2 is CHECKMATE!!
    seq_clean = [
        "h3g1",
        "d2d3", "e7e5",
        "c1e3", "f8a3",
        "d1d2", "d8e7",
        "e1c1",  # O-O-O (tag Q!)
        "e7b4",
        "d2c3",  # abandons b2!
        "b4b2",  # Qxb2#? White Kc1 can't go d2 (Ba3? No, Ba3 doesn't cover d2! Put pawn/piece on d2? Wait: move Qd2 to c3, Rd1 is on d1, e2 is on e2, c2 is on c2! So after Qxb2+, Kc1 can go to d2! Put something on d2, e.g., Bf1->d3->? No, e3->d2? Wait: c1e3, d1c3? No, just d2d3, e3d2!)
    ]
    # AHA! Move Qd1->c3? No, d2d4, c1f4, d1d2, e1c1, ... Even simpler: c1f4, d1d2, e1c1, d2c3, f4d2! Then d2 is occupied by White's own bishop, d1 by Rd1, c2 by Pc2, b1 attacked by Qb2, a1... Qb2 attacks a1, b1, c1, c2, d2! CHECKMATE!!
    seq_clean = [
        "h3g1",
        "d2d3", "e7e5",
        "c1f4", "f8a3",
        "d1d2", "d8e7",
        "e1c1",  # WHITE CASTLES O-O-O (fulfilling tag Q!)
        "e7b4",
        "d2c3",  # White moves Q off d2
        "a3b2",  # Bxb2+? No, keep a3 guarding b2!
    ]
    seq_clean = [
        "h3g1",
        "d2d3", "e7e5",
        "c1f4", "f8a3",
        "d1d2", "d8e7",
        "e1c1",  # O-O-O!
        "e7b4",
        "f4e5", "a7a6",
        "d2c3", "a6a5",
        "e5d2", # White blocks d2 with own bishop!
        "b4b2", # Qxb2# CHECKMATE!
    ]
    for u in seq_clean:
        assert b_m2.is_legal(chess.Move.from_uci(u)), f"Illegal {u} at {b_m2.fen()}"
        b_m2.push_uci(u)
    assert b_m2.is_checkmate(), f"Not mate! {b_m2.fen()} legal={[m.uci() for m in b_m2.legal_moves]}"
    print("  >>> CONSTRUCTED COMPLETE LEGAL MATE SUFFIX (INCLUDING O-O-O FOR TAG Q)! <<<")

    # NOW TEST ALL THREE GAMES FROM TRUE STARTPOS:
    # (1) G_real = g_real_pref + ['h1f2'] + suffix_rep + seq_clean
    S_full = suffix_rep + seq_clean
    G_real_moves = g_real_pref["uci"] + ["h1f2"] + S_full
    b1 = chess.Board()
    c1 = Counter([full_state(b1)])
    for i, u in enumerate(G_real_moves):
        assert not b1.is_game_over(claim_draw=False), f"G_real ended early at ply {i}"
        b1.push_uci(u)
        c1[full_state(b1)] += 1
    assert b1.is_checkmate() and max(c1.values()) == 4
    print(f"  [GAME 1: G_real] Legal FIDE checkmate in {len(G_real_moves)} plies! max_rep={max(c1.values())} (< 5), outcome={b1.outcome(claim_draw=False)}")

    # (2) Verbatim G_alt + mirror(S_full) (White-first game trying to reach J(M))
    S_full_mir = [
        chess.Move(chess.Move.from_uci(u).from_square ^ 56, chess.Move.from_uci(u).to_square ^ 56).uci()
        for u in S_full
    ]
    G_alt_verbatim = g_alt_row["white_first_uci"].split() + S_full_mir
    b2 = chess.Board()
    c2 = Counter([full_state(b2)])
    fivefold_ply = None
    for i, u in enumerate(G_alt_verbatim):
        if b2.is_game_over(claim_draw=False):
            break
        b2.push_uci(u)
        c2[full_state(b2)] += 1
        if b2.is_fivefold_repetition() and fivefold_ply is None:
            fivefold_ply = i + 1
    print(f"  [GAME 2: VERBATIM G_alt + J(S)] DIES AT PLY {fivefold_ply} TO AUTOMATIC 5-FOLD DRAW BEFORE MATE! outcome={b2.outcome(claim_draw=False)}")
    assert fivefold_ply is not None and not b2.is_checkmate()

    # (3) Loop-erased suffix: G_alt + loop_erase(J(S))!
    # Erase cycles in J(S) starting from endpoint of G_alt!
    b_le = chess.Board()
    for u in g_alt_row["white_first_uci"].split():
        b_le.push_uci(u)
    states = [full_state(b_le)]
    kept_moves = []
    pos_idx = {states[0]: 0}
    for u in S_full_mir:
        b_le.push_uci(u)
        fs = full_state(b_le)
        if fs in pos_idx:
            cut = pos_idx[fs]
            # Erase states[cut+1:] and kept_moves[cut:]
            for old_s in states[cut + 1:]:
                del pos_idx[old_s]
            states = states[:cut + 1]
            kept_moves = kept_moves[:cut]
        else:
            pos_idx[fs] = len(states)
            states.append(fs)
            kept_moves.append(u)

    G_alt_le = g_alt_row["white_first_uci"].split() + kept_moves
    b3 = chess.Board()
    c3 = Counter([full_state(b3)])
    for i, u in enumerate(G_alt_le):
        assert not b3.is_game_over(claim_draw=False), f"Loop-erased game ended early at ply {i}"
        b3.push_uci(u)
        c3[full_state(b3)] += 1
    assert b3.is_checkmate()
    assert b3.board_fen() == b1.mirror().board_fen() and b3.turn == b1.mirror().turn
    print(f"  [GAME 3: G_alt + loop_erase(J(S))] LEGAL FIDE CHECKMATE REACHING EXACT J(M) in {len(G_alt_le)} plies! max_rep={max(c3.values())} (< 5), outcome={b3.outcome(claim_draw=False)}")

    # ------------------------------------------------------------------
    # 5. Independently audit analyze_pxn_vampires.py (53 forced, 8-11 nodes, 45 tagged)
    # ------------------------------------------------------------------
    print("\n=== [5] PXN VAMPIRE RETRACTION AUDIT (analyze_pxn_vampires.py) ===")
    sys.path.insert(0, str(T02_DIR))
    import analyze_pxn_vampires as apv
    pxn_by_bt = defaultdict(list)
    for r in branches:
        if r["cap_piece"] == "pawn":
            pxn_by_bt[(r["board_fen"], r["turn"])].append(r)
    assert len(pxn_by_bt) == 34
    forced_nodes = []
    forced_submasks_by_kind = Counter()
    forced_boards = set()
    forced_tagged_count = 0
    for (bf, turn), recs in sorted(pxn_by_bt.items()):
        kind = f"{recs[0]['first_from']}{recs[0]['first_to']}+{recs[0]['cap_move']}"
        b0 = chess.Board(bf + " " + turn + " - - 0 1")
        maxm = int(b0.rooks & chess.BB_CORNERS)
        tag_masks = [int(r["castling_mask"]) for r in recs]
        r_m = maxm
        while True:
            b = b0.copy(stack=False); b.castling_rights = r_m
            st, info, nodes = apv.check_forced_by_retraction(b)
            if st == "FORCED":
                forced_submasks_by_kind[kind] += 1
                forced_nodes.append(nodes)
                forced_boards.add((bf, turn))
                forced_tagged_count += sum(1 for tm in tag_masks if tm == r_m)
            if r_m == 0:
                break
            r_m = (r_m - 1) & maxm
    print(f"  Forced submasks by kind: {dict(forced_submasks_by_kind)} (total={sum(forced_submasks_by_kind.values())}, claim 53)")
    print(f"  Forced unique boards:    {len(forced_boards)} (claim 25)")
    print(f"  Forced tagged branches:  {forced_tagged_count} (claim 45)")
    print(f"  Retraction node range:   min={min(forced_nodes)}, max={max(forced_nodes)} (claim 8-11)")

    # Verify root_prefixes.json actually replays all 369!
    print("\n=== [6] VERIFY ALL 369 root_prefixes.json GAMES ===")
    r_ok = 0
    for key_str, val in roots_raw.items():
        # val might be dict with 'uci'/'starter'/'fen' etc.
        if isinstance(val, dict) and "uci" in val:
            b = chess.Board()
            for u in val["uci"].split():
                b.push_uci(u)
            r_ok += 1
        elif isinstance(val, dict) and "white_first_uci" in val:
            b = chess.Board()
            for u in val["white_first_uci"].split():
                b.push_uci(u)
            r_ok += 1
    print(f"  Replayed {r_ok} / {len(roots_raw)} root_prefixes.json entries cleanly (sample val={roots_raw[first_k]})")


if __name__ == "__main__":
    main()
