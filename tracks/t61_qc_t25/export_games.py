#!/usr/bin/env python3
"""
Clean-room game exporter (SA-61): runs SA-25's unmodified Python generators
(verify_all_hubs.py, verify_2pawn_all_hubs.py, repair_3396_clean.py) and
captures the EXACT UCI move sequences from Start for independent C++20
clean_chess.hpp replay.
"""
import csv
import itertools
import pathlib
import sys
import chess

sys.path.insert(0, "/Users/computer/checkmate-work/tracks/t25_fide32_diam")

OUT_DIR = pathlib.Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

# Track all chess.Board instances created inside each call
_CREATED = []
_OrigBoard = chess.Board

class TrackingBoard(_OrigBoard):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self._init_fen = self.board_fen()
        self._start_turn = None
        _CREATED.append(self)

    def push(self, move):
        if len(self.move_stack) == 0:
            self._start_turn = self.turn
        return super().push(move)

chess.Board = TrackingBoard

import verify_all_hubs as vah
import verify_2pawn_all_hubs as v2h
import repair_3396_clean as r3396
from explore_32_boundaries import DESTS, make_base_board
from check_king_avoidance import get_true_fixed_squares

def export_single_boundary_hubs():
    print("[1/3] Exporting all 13,336 single-boundary hub games...", flush=True)
    hub_tasks = {}
    for u_tag in (0, 1, 2):
        for l_tag in (0, 1, 2):
            for z in DESTS:
                for e_mask in range(64):
                    b = make_base_board(u_tag, l_tag, z, e_mask)
                    if b is None:
                        continue
                    fixed, mob = get_true_fixed_squares(u_tag, l_tag, z, e_mask, b)
                    trap_slots = []
                    if z == chess.B6 and u_tag != 1:
                        trap_slots.append((chess.A8, [None, chess.WHITE, chess.BLACK]))
                    if z == chess.C6 and (e_mask & 1):
                        trap_slots.append((chess.B8, [None, chess.WHITE, chess.BLACK]))
                    if z == chess.G6 and not (e_mask & 4) and u_tag != 2:
                        trap_slots.append((chess.H8, [None, chess.WHITE, chess.BLACK]))
                    if (e_mask & 2):
                        if (e_mask & 4) or z == chess.F6:
                            trap_slots.append((chess.G8, [None, chess.WHITE, chess.BLACK]))
                        elif not mob["ke8"] and z not in (chess.E6, chess.E5):
                            trap_slots.append((chess.G8, [None, chess.WHITE]))
                    if (e_mask & 16):
                        if (e_mask & 32):
                            trap_slots.append((chess.G1, [None, chess.WHITE, chess.BLACK]))
                        else:
                            trap_slots.append((chess.G1, [None, chess.BLACK]))
                    req = 0
                    if u_tag == 1: req |= chess.BB_A8
                    elif u_tag == 2: req |= chess.BB_H8
                    if l_tag == 1: req |= chess.BB_A1
                    elif l_tag == 2: req |= chess.BB_H1
                    for vals in itertools.product(*(opts for _, opts in trap_slots)):
                        td = {trap_slots[i][0]: vals[i] for i in range(len(vals)) if vals[i] is not None}
                        if sum(1 for c in td.values() if c == chess.WHITE) > 2: continue
                        if sum(1 for c in td.values() if c == chess.BLACK) > 2: continue
                        if z == chess.G6 and not (e_mask & 4) and td.get(chess.G8) == chess.WHITE and chess.H8 in td: continue
                        wn_tr = sum(1 for c in td.values() if c == chess.WHITE)
                        bn_tr = sum(1 for c in td.values() if c == chess.BLACK)
                        l_key = l_tag if wn_tr == 2 else -1
                        u_key = u_tag if bn_tr == 2 else -1
                        key = (z, e_mask, tuple(sorted(td.items())), u_key, l_key)
                        hub_tasks[key] = hub_tasks.get(key, 0) | req

    assert len(hub_tasks) == 3334, len(hub_tasks)
    out_path = OUT_DIR / "exported_single_hubs.tsv"
    n_games = 0
    with open(out_path, "w") as out:
        for hub_id, ((z, e_mask, trap_tup, uk, lk), req) in enumerate(sorted(hub_tasks.items())):
            _CREATED.clear()
            max_c, res = vah.build_hub_for_case(z, e_mask, dict(trap_tup), req)
            # In build_hub_for_case, the 4 chk boards start at standard startpos and replay full seq
            start_bfen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"
            replayed = {}
            for bd in _CREATED:
                if bd._init_fen == start_bfen and len(bd.move_stack) > 0:
                    key = (bd._start_turn, bd.turn)
                    if key in res and bd.board_fen() == res[key][0] and len(bd.move_stack) == res[key][2]:
                        replayed[key] = bd
            assert len(replayed) == 4, (hub_id, len(replayed))
            # Convert req bitmask (chess.BB_*) to CR bits: K=1(H1), Q=2(A1), k=4(H8), q=8(A8)
            req_cr = ((1 if req & chess.BB_H1 else 0) |
                      (2 if req & chess.BB_A1 else 0) |
                      (4 if req & chess.BB_H8 else 0) |
                      (8 if req & chess.BB_A8 else 0))
            for (st, tt), bd in sorted(replayed.items()):
                mvs = " ".join(m.uci() for m in bd.move_stack)
                out.write(f"{hub_id}\t{chess.square_name(z)}\t{e_mask}\t{req_cr}\t{1 if st else 0}\t{1 if tt else 0}\t{bd.board_fen()}\t{bd.halfmove_clock}\t{mvs}\n")
                n_games += 1
    print(f"    Exported {n_games} single-boundary games -> {out_path}", flush=True)

def export_2pawn_hubs():
    print("[2/3] Exporting all 5,440 2-pawn hub games...", flush=True)
    CC = v2h.CC
    with open(CC / "forced.csv") as f: forced = list(csv.reader(f))[1:]
    def root_board(i):
        b = _OrigBoard(forced[i][6] + " w - - 0 1")
        b.castling_rights = v2h.rights_mask(forced[i][0])
        return b
    with open(CC / "continuations.csv") as f: cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f: tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set

    uniq = set()
    for case_s, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(case_s); tag = forced[i][0]; b = root_board(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv)
        alts = alt_s.split(); last_mv = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(last_mv.to_square) == chess.PAWN: continue
        if len(alts) == 2:
            prev = a.copy(stack=False); prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
                uniq.add(("cont_c1", tag) + v2h.get_pawns_and_traps(a))
    for case_s, mv_s, seq_s in tri:
        i = int(case_s); tag = forced[i][0]; b = root_board(i); b.push_uci(mv_s)
        uniq.add(("tri_c5", tag) + v2h.get_pawns_and_traps(b))
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            tag = forced[i][0]; b = root_board(i)
            m_mv = chess.Move.from_uci(m_s); m_pawn = (b.piece_type_at(m_mv.from_square) == chess.PAWN)
            b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s); n_pawn = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            orig_c = 0 if n_pawn else (1 if m_pawn else 2)
            b.push(n_mv)
            alts = alt_s.split(); bm = b.mirror(); last_mv = chess.Move.from_uci(alts[-1])
            if bm.piece_type_at(last_mv.to_square) == chess.PAWN: continue
            if len(alts) == 2:
                prev = bm.copy(stack=False); prev.set_piece_at(last_mv.from_square, prev.remove_piece_at(last_mv.to_square))
                if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and orig_c == 0:
                    uniq.add(("next_c1", tag) + v2h.get_pawns_and_traps(b))

    assert len(uniq) == 1360, len(uniq)
    out_path = OUT_DIR / "exported_2pawn_hubs.tsv"
    n_games = 0
    start_bfen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"
    with open(out_path, "w") as out:
        for hid, (src, tag, wp, bp, traps) in enumerate(sorted(uniq)):
            _CREATED.clear()
            mc = v2h.build_trapped_2pawn_hub(tag, wp, bp, traps)
            bds = [bd for bd in _CREATED if bd._init_fen == start_bfen and len(bd.move_stack) > 0]
            assert len(bds) == 4, (hid, len(bds))
            req = v2h.rights_mask(tag)
            req_cr = ((1 if req & chess.BB_H1 else 0) |
                      (2 if req & chess.BB_A1 else 0) |
                      (4 if req & chess.BB_H8 else 0) |
                      (8 if req & chess.BB_A8 else 0))
            for bd in bds:
                mvs = " ".join(m.uci() for m in bd.move_stack)
                out.write(f"{hid}\t{src}\t{tag}\t{req_cr}\t{1 if bd._start_turn else 0}\t{1 if bd.turn else 0}\t{bd.board_fen()}\t{bd.halfmove_clock}\t{mvs}\n")
                n_games += 1
    print(f"    Exported {n_games} 2-pawn hub games -> {out_path}", flush=True)

def export_131_repairs():
    print("[3/3] Exporting all 131 direct 2-pawn clock_new==0 repairs...", flush=True)
    chess.Board = _OrigBoard  # speed up repair_3396_clean
    CC = r3396.CC
    with open(CC / "forced.csv") as f: forced = list(csv.reader(f))[1:]
    with open(CC / "continuations.csv") as f: cont = list(csv.reader(f))[1:]
    with open(CC / "triangle.csv") as f: tri = list(csv.reader(f))
    tri_set = {(int(r[0]), r[1]) for r in tri}
    one_set = {(int(r[0]), r[1]) for r in cont if not r[2]} - tri_set
    def rb(i):
        b = _OrigBoard(forced[i][6] + " w - - 0 1")
        b.castling_rights = r3396.rights_mask(forced[i][0])
        return b
    jobs = []
    for cs, mv_s, alt_s in cont:
        if not alt_s: continue
        i = int(cs); b = rb(i); mv = chess.Move.from_uci(mv_s)
        if b.piece_type_at(mv.from_square) != chess.PAWN: continue
        a = b.copy(stack=False); a.push(mv); alts = alt_s.split(); lm = chess.Move.from_uci(alts[-1])
        if a.piece_type_at(lm.to_square) == chess.PAWN or len(alts) != 2: continue
        prev = a.copy(stack=False); prev.set_piece_at(lm.from_square, prev.remove_piece_at(lm.to_square))
        if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN:
            st, mvs = r3396.get_forced_game_oriented(forced[i])
            jobs.append(("cont_c1", i, forced[i][0], st, mvs + [mv_s], a))
    for cs, mv_s, _ in tri:
        i = int(cs); b = rb(i); b.push_uci(mv_s)
        st, mvs = r3396.get_forced_game_oriented(forced[i])
        jobs.append(("tri_c5", i, forced[i][0], st, mvs + [mv_s], b))
    with open(CC / "next.csv") as f:
        for r in csv.reader(f):
            i, m_s, n_s, alt_s = int(r[0]), r[1], r[2], r[3]
            if (i, m_s) not in one_set or not alt_s: continue
            b = rb(i)
            m_mv = chess.Move.from_uci(m_s); mp = (b.piece_type_at(m_mv.from_square) == chess.PAWN); b.push(m_mv)
            n_mv = chess.Move.from_uci(n_s); np = (b.piece_type_at(n_mv.from_square) == chess.PAWN)
            oc = 0 if np else (1 if mp else 2); b.push(n_mv)
            alts = alt_s.split(); bm = b.mirror(); lm = chess.Move.from_uci(alts[-1])
            if bm.piece_type_at(lm.to_square) == chess.PAWN or len(alts) != 2: continue
            prev = bm.copy(stack=False); prev.set_piece_at(lm.from_square, prev.remove_piece_at(lm.to_square))
            if prev.piece_type_at(chess.Move.from_uci(alts[0]).to_square) == chess.PAWN and oc == 0:
                st, mvs = r3396.get_forced_game_oriented(forced[i])
                jobs.append(("next_c1", i, forced[i][0], st, mvs + [m_s, n_s], b))

    out_path = OUT_DIR / "exported_131_repairs.tsv"
    n_ok = 0
    with open(out_path, "w") as out:
        for src, i, tag, st, mvs, tgt in jobs:
            req = r3396.rights_mask(tag)
            res = r3396.repair_job(st, mvs, tgt, req)
            if res is not None:
                req_cr = ((1 if req & chess.BB_H1 else 0) |
                          (2 if req & chess.BB_A1 else 0) |
                          (4 if req & chess.BB_H8 else 0) |
                          (8 if req & chess.BB_A8 else 0))
                opp = not st
                out.write(f"{src}\t{i}\t{tag}\t{req_cr}\t{1 if opp else 0}\t{1 if tgt.turn else 0}\t{tgt.board_fen()}\t0\t{' '.join(res)}\n")
                n_ok += 1
    # Also export tri 0 target FEN & original game for retrograde proof!
    tri0_i = int(tri[0][0])
    tri0_mv = tri[0][1]
    tri0_b = rb(tri0_i)
    tri0_b.push_uci(tri0_mv)
    with open(OUT_DIR / "tri0_info.txt", "w") as tf:
        tf.write(f"case={tri0_i}\ntag={forced[tri0_i][0]}\nmv={tri0_mv}\nfen={tri0_b.fen()}\norig_starter={forced[tri0_i][5]}\norig_mvs={forced[tri0_i][7]}\n")
    print(f"    Exported {n_ok} / {len(jobs)} direct 2-pawn repairs -> {out_path}", flush=True)

if __name__ == "__main__":
    export_single_boundary_hubs()
    export_2pawn_hubs()
    export_131_repairs()
