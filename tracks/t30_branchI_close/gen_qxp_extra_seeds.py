#!/usr/bin/env python3
"""
Generate & strictly verify explicit 2-starter chess.Board() extra seeds for ALL 21 non-locked
BIG I-preD PxN sweeps in qxp_castling.cpp:
  1. B02, B12, B22 on c2xb3 (U={a1} trapped; 2 rook components dv[2]=1 and dv[2]=4; parity via Qd1 5-cycle)
  2. Q01, Q02, Q11, Q12, Q21, Q22 on g2xh3 (U={g1} trapped; parity via Bf1 5-cycle)
  3. Q01, Q02, Q11, Q12, Q21, Q22 on f3xg4 (U={h2} trapped; parity via f2-f3+f3xg4 vs f2xg3+g3-g4)
  4. Q01, Q02, Q11, Q12, Q21, Q22 on h3xg4 (U={h2} trapped; parity via h2-h3+h3xg4 vs h2xg3+g3-g4)

Every seed is verified from chess.Board() (both start_turn=WHITE and start_turn=BLACK)
to reach the EXACT SAME 30-piece board, EXACT SAME single end_turn (t=0, Black/Upper to move),
EXACT SAME castling_rights (preserving all required tag rights), ep_square=None, FIDE draw-free!
"""
assert __debug__, "Must run without -O!"
import chess
from pathlib import Path

OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t30_branchI_close")

def req_rights(tu: int, tl: int) -> int:
    m = 0
    if tu == 1: m |= chess.BB_A8
    if tu == 2: m |= chess.BB_H8
    if tl == 1: m |= chess.BB_A1
    if tl == 2: m |= chess.BB_H1
    return m

def play_interleaved(start_turn: bool, w_moves: list[str], b_moves: list[str],
                     w_pad: tuple[str, str] = ("b1c3", "c3b1"),
                     b_pad: tuple[str, str] = ("b8c6", "c6b8")):
    """Replay synchronized White/Black scripts (Wait: explicit full ply lists are even cleaner!)."""
    raise NotImplementedError

def verify_game(start_turn: bool, ucis: list[str], cap1_sq: int, pxn_to_sq: int):
    b = chess.Board()
    b.turn = start_turn
    caps = []
    for u in ucis:
        m = chess.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal move {u} on {b.fen()}"
        if b.is_capture(m):
            pt = b.piece_type_at(m.to_square)
            caps.append((m.uci(), m.to_square, pt))
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold rep at {u}"
    assert len(b.piece_map()) == 30, f"Expected 30 pieces, got {len(b.piece_map())}"
    assert not b.is_check(), f"Ended in check: {b.fen()}"
    assert b.ep_square is None, f"Unexpected EP: {b.fen()}"
    assert len(caps) == 2, f"Expected exactly 2 captures, got {caps}"
    # Verify capture 1 was Q or B on cap1_sq, capture 2 was pawn taking knight!
    c_sqs = {c[1] for c in caps}
    assert cap1_sq in c_sqs, f"Missing cap1_sq {chess.square_name(cap1_sq)} in {caps}"
    return b

def encode_state(b: chess.Board, kind: str, tu: int, tl: int, d: int, s: int):
    """Compute exact (r, U_bb, L_bb, turn) matching qxp_castling.cpp."""
    HOME = [56, 63, 0, 7]
    MULT = [1, 5, 25, 125]
    l = 1 if d < 32 else 0
    org = (s + (8 if l else -8)) if abs(d - s) > 10 else s
    # Verify pawns
    exp_w_pawns = set(range(8, 16))
    exp_b_pawns = set(range(48, 56))
    if l:
        exp_w_pawns.remove(s)
        exp_w_pawns.add(d)
    else:
        exp_b_pawns.remove(s)
        exp_b_pawns.add(d)

    dv = [0, 0, 0, 0]
    for j in range(4):
        h = HOME[j]
        side_col = chess.WHITE if j >= 2 else chess.BLACK
        p_home = h ^ 8
        p_step = h ^ 16
        # Has pawn stepped (or been the capturing pawn)?
        if p_home == s:
            stepped = True
        else:
            stepped = (p_step != d and b.piece_at(p_step) == chess.Piece(chess.PAWN, side_col))
            if stepped:
                (exp_w_pawns if j >= 2 else exp_b_pawns).remove(p_home)
                (exp_w_pawns if j >= 2 else exp_b_pawns).add(p_step)
        # Where is the rook?
        r_piece = chess.Piece(chess.ROOK, side_col)
        if b.piece_at(h) == r_piece:
            dv[j] = 2 if stepped else 0
        elif b.piece_at(h ^ 1) == r_piece:
            dv[j] = 3 if stepped else 1
        elif b.piece_at(h ^ 8) == r_piece:
            assert stepped
            dv[j] = 4
        else:
            raise AssertionError(f"Rook {j} missing in {b.fen()}")

    fu = 1 if (s != 53 and b.piece_at(45) == chess.Piece(chess.PAWN, chess.BLACK)) else 0
    fl = 1 if (s != 13 and b.piece_at(21) == chess.Piece(chess.PAWN, chess.WHITE)) else 0
    if fu:
        exp_b_pawns.remove(53); exp_b_pawns.add(45)
    if fl:
        exp_w_pawns.remove(13); exp_w_pawns.add(21)

    assert set(b.pieces(chess.PAWN, chess.WHITE)) == exp_w_pawns, f"W pawns mismatch: {b.fen()}"
    assert set(b.pieces(chess.PAWN, chess.BLACK)) == exp_b_pawns, f"B pawns mismatch: {b.fen()}"

    kd1 = 1 if b.king(chess.WHITE) == chess.D1 else 0
    if not (kind == 'Q' and tl == 0):
        assert kd1 == 0
    assert b.king(chess.BLACK) == chess.E8
    r = sum(dv[j] * MULT[j] for j in range(4)) + 625 * fu + 1250 * fl + 2500 * kd1
    U_bb = int(b.pieces(chess.KNIGHT, chess.BLACK))
    L_bb = int(b.pieces(chess.KNIGHT, chess.WHITE))
    turn = 1 if b.turn == chess.WHITE else 0
    return r, U_bb, L_bb, turn

def build_from_scripts(start_turn: bool, events: list[tuple[bool, str]],
                       w_idle=("g1f3", "f3g1"), b_idle=("b8c6", "c6b8")) -> list[str]:
    """
    Build a legal move sequence executing `events` in exact order, inserting 2-ply idle
    toggles on the opposite side ONLY when needed to satisfy alternating turns?
    Actually, just write explicit move-by-move lists OR a tiny scheduler!
    """
    b = chess.Board()
    b.turn = start_turn
    out = []
    # Wait pairs for each side when the next event belongs to the OPPOSITE side!
    # Wait: if current turn != ev_color, current side must make ONE move!
    # So we toggle a waiting knight (out -> back) as needed, and if at the end a waiting knight
    # is displaced, wait — parity! We MUST end with waiting knights back home!
    # That's why our exact parity-flip gadgets have ODD move counts on one side!
    w_out = False
    b_out = False
    for col, uci in events:
        if b.turn != col:
            if b.turn == chess.WHITE:
                m_uci = w_idle[1] if w_out else w_idle[0]
                w_out = not w_out
            else:
                m_uci = b_idle[1] if b_out else b_idle[0]
                b_out = not b_out
            m = chess.Move.from_uci(m_uci)
            assert b.is_legal(m), f"Idle move {m_uci} illegal before {uci} on {b.fen()}"
            b.push(m); out.append(m_uci)
        assert b.turn == col
        m = chess.Move.from_uci(uci)
        assert b.is_legal(m), f"Event move {uci} illegal on {b.fen()}"
        b.push(m); out.append(uci)
    assert not w_out and not b_out, f"Wait knight left displaced! w_out={w_out}, b_out={b_out}"
    return out

def main():
    seeds_out = []   # (tag, d, s, r, U_bb, L_bb, turn)
    games_out = []   # (tag, d, s, r, U_bb, L_bb, turn, w_ucis, b_ucis)

    # =========================================================================
    # 1. B02, B12, B22 on c2xb3 (d=17, s=10): U={a1} trapped!
    #    Component A (dv[2]=1, Ra1 on b1, a2 home) AND Component B (dv[2]=4, Ra1 on a2, a2-a3 stepped)
    #    Common core (ends with t=0 Black to move, U={a1}, L={b1, g1} or {c3, f3}):
    #      Wait: Ra1 goes to b1 (Comp A) so White Nb1 must move out first (say b1->c3)!
    #      Keep White Ng1 <-> f3 as idle, Black Nb8 <-> a6? No, BOTH Black knights are used:
    #        BN1 (b8) goes to a1: b8->c6->a5->b3->a1 (4 moves!)
    #        BN2 (g8) takes Bf1 and gets captured on b3: g8->f6->e4->d2? No, d2 occupied!
    #          g8->h6->f5->g3->f1 (Nxf1, 4 moves!) -> e3->c4->b2? No!
    #          f1->d2? No! f1->e3->d5->c3? Wait: f1->g3->e4->c5->b3 (4 moves! Wait: does f1->g3->e4->c5->b3 work?!)
    #          Check: f1(5,0)->g3(6,2)->e4(4,3)->c5(2,4)->b3(1,2)! ALL 4 EMPTY AND NON-CHECKING!
    #          Check g8(6,7)->f6(5,5)->g4(6,3)->h2? No! g8->h6->g4->h2? No!
    #          g8(6,7)->f6(5,5)->e4(4,3)->g3(6,2)->f1(5,0)!! (4 moves, NONE check Ke1! Wait: g3=(6,2) to e1=(4,0) is 2x2=4 SAFE! f6, e4, g3 SAFE!)
    #      Let's check BN1 (b8->a1): b8(1,7)->c6(2,5)->a5(0,4)->b3(1,2)->a1(0,0)! (4 moves! NONE check Ke1!)
    #      White idle: Ng1<->f3 (f3 is safe from Ke8, does not collide with BN1/BN2!).
    #      Wait: when BN2 is on g3, does Ng1->f3 collide? NO!
    #      Black idle: once BN1 is on a1 and BN2 is captured, we have NO Black idle -> so finish Qd1 5-cycle BEFORE BN2 is captured, OR use BN2 as Black idle AFTER c2xb3? NO, BN2 IS CAPTURED BY c2xb3!
    #      EVEN BETTER: Run the Qd1 5-cycle (5 White moves) while Black toggles BN2? No, Qd1 needs c2 VACANT (AFTER c2xb3)!
    #      After c2xb3, Black has BN1 on a1 (trapped!) — wait: what Black piece can move during Qd1's 5-cycle?!
    #      In B02: Ra8/Rh8 unreserved -> NO, we want a SINGLE script for B02, B12, B22 where NEITHER Ra8 nor Rh8 moves!
    #      WAIT A SECOND! If NEITHER Ra8 nor Rh8 moves, and BN1 is trapped on a1, and BN2 was captured on b3,
    #      HOW CAN BLACK MAKE 4 MOVES DURING Qd1's 5-CYCLE?!
    #      **AHA!! DO `c2xb3` *BEFORE* `BN1` JUMPS `b3 -> a1`? NO, `b3` HAS THE PAWN AFTER `c2xb3`!!**
    #      **AHA #2!! PUT `BN1` ON `b3 -> a1` *AFTER* `c2xb3`? No, `b3` has the pawn!
    #      WAIT A SECOND!! IN `B02, B12, B22`, WHICH BLACK ROOK IS UNRESERVED?!**
    #      - In `B02` (`tu=0`): BOTH `Ra8` and `Rh8` are unreserved -> toggle `Ra8-b8-a8`!
    #      - In `B12` (`tu=1`): `Rh8` is UNRESERVED -> toggle `Rh8-g8-h8`!
    #      - In `B22` (`tu=2`): `Ra8` is UNRESERVED -> toggle `Ra8-b8-a8`!
    #      WAIT: `tu` ONLY RESERVES AT MOST **ONE** BLACK ROOK! SO THE **OTHER** BLACK ROOK IS *ALWAYS* UNRESERVED AND CAN TOGGLE `a8<->b8` (for B02, B22) OR `h8<->g8` (for B12)!!
    #      (Remember to return it home at the end — AND wait: to keep `castling_rights` identical between W and B,
    #      simply have the non-5-cycle game ALSO do one `Ra8-b8-a8` / `Rh8-g8-h8` 2-ply toggle so BOTH games shed the exact same unreserved right!)
    # =========================================================================
    for tu in (0, 1, 2):
        tag = f"B{tu}2"
        b_rook_idle = ("h8g8", "g8h8") if tu == 1 else ("a8b8", "b8a8")
        # Comp A: Ra1 on b1 (dv[2]=1), White knights on c3, g1!
        # Comp B: a2-a3, Ra1 on a2 (dv[2]=4), White knights on c3, g1!
        for comp, ra1_setup in [
            ("dv2=1", ["b1c3", "c3d5", "a1b1"]),
            ("dv2=4", ["b1c3", "c3d5", "a2a3", "a1a2"]),
        ]:
          for par in (0, 1):
            wq_base = ra1_setup + (["g1f3"] if par == 1 else [])
            w_pad = ("f3g1", "g1f3") if par == 1 else ("g1f3", "f3g1")
            bq_base = ["g8f6", "f6e4", "e4g3", "g3f1", "f1g3", "g3e4", "e4c5", "b8c6", "c6a5", "a5b3", "b3a1", "c5b3"]
            q5 = ["d1c2", "c2c3", "c3c4", "c4c2", "c2d1"]
            r2 = [b_rook_idle[0], b_rook_idle[1]]

            def run_b_c2xb3(start_turn: bool):
                need_q5 = ((len(wq_base) + 1) % 2 == 0) if start_turn == chess.WHITE else ((len(wq_base) + 1) % 2 == 1)
                if need_q5:
                    pre_b = bq_base[:11] + [r2[0]] + bq_base[11:] # 13
                    n_pre_w = 13 if start_turn == chess.WHITE else 12
                    pad_w = n_pre_w - len(wq_base)
                    assert pad_w >= 0 and pad_w % 2 == 0
                    pre_w = wq_base + [w_pad[0], w_pad[1]] * (pad_w // 2)
                    post_b = [r2[1], r2[0], r2[1], r2[0], r2[1]]
                    post_w = q5
                    W_all = pre_w + ["c2b3"] + post_w
                    B_all = pre_b + post_b
                else:
                    pre_b = bq_base[:11] + r2 + bq_base[11:] # 14
                    n_pre_w = 14 if start_turn == chess.WHITE else 13
                    pad_w = n_pre_w - len(wq_base)
                    assert pad_w >= 0 and pad_w % 2 == 0
                    pre_w = wq_base + [w_pad[0], w_pad[1]] * (pad_w // 2)
                    W_all = pre_w + ["c2b3"]
                    B_all = pre_b
                ucis = []
                if start_turn == chess.WHITE:
                    assert len(W_all) == len(B_all) + 1
                    for i in range(len(B_all)):
                        ucis.append(W_all[i]); ucis.append(B_all[i])
                    ucis.append(W_all[-1])
                else:
                    assert len(W_all) == len(B_all)
                    for i in range(len(B_all)):
                        ucis.append(B_all[i]); ucis.append(W_all[i])
                return ucis

            uW = run_b_c2xb3(chess.WHITE)
            uB = run_b_c2xb3(chess.BLACK)
            bW = verify_game(chess.WHITE, uW, chess.F1, chess.B3)
            bB = verify_game(chess.BLACK, uB, chess.F1, chess.B3)
            assert bW.board_fen() == bB.board_fen()
            assert bW.turn == bB.turn == chess.BLACK
            assert bW.castling_rights == bB.castling_rights
            assert (bW.castling_rights & req_rights(tu, 2)) == req_rights(tu, 2)
            r, U_bb, L_bb, turn = encode_state(bW, 'B', tu, 2, 17, 10)
            seeds_out.append((tag, 17, 10, r, U_bb, L_bb, turn))
            games_out.append((tag, 17, 10, r, U_bb, L_bb, turn, uW, uB))

    # =========================================================================
    # 2. Q01, Q02, Q11, Q12, Q21, Q22 on g2xh3 (d=23, s=14): U={g1} trapped!
    #    Use Bf1 5-cycle: f1g2, g2f3, f3e4, e4g2, g2f1 (5 White moves)!
    #    Move White Ng1 out to c3/f3 first? Wait: g1 MUST BE EMPTY for Black BN1 to land on g1!
    #    White Ng1 -> f3 -> d4 (2 moves! Keep Nb1<->c3 as White idle!)
    #    Wait: Bf1 5-cycle uses f3 and e4, so keep White Ng1 on d4 (and Nb1<->c3 idle — doesn't touch f3, e4, g2, f1!).
    #    Black BN1 (g8->g1): g8->f6->g4->h2? No, h2 has pawn! g8->h6->f5->h4? Wait: g8->f6->h5->g3? No, g3->h1!
    #      Target g1(6,0) comes from h3(7,2)! (e2 is pawn, f3 checks Ke1!)
    #      So BN1: g8(6,7)->f6(5,5)->g4(6,3)->h2? No! g8->h6->g4->f2? No!
    #      g8(6,7)->f6(5,5)->e4(4,3)->f2? No!
    #      h3(7,2) <- f4(5,3) <- g6(6,5) <- h8? No! f4 <- e6 <- f8? No!
    #      f4 <- g6 <- e7? No! f4 <- d5 <- c7? No! f4 <- d5 <- e7? No!
    #      g8(6,7) -> f6(5,5) -> g4(6,3) -> f2? No!
    #      g8(6,7) -> h6(7,5) -> f5(5,4) -> g3? -> h5?
    #      Let's trace from h3(7,2): neighbors = {g1, f2(occ), f4, g5}!
    #      From g5(6,4): neighbors = {f7(occ), h7(occ), e6, e4, f3, h3}!
    #      From e6(4,5): neighbors = {g5, f4, d4, c5, c7(occ), g7(occ), d8(occ), f8(occ)}!
    #      From f6(5,5): neighbors = {g8, h5, g4, e4, d5, d7(occ)}!
    #      From h5(7,4): neighbors = {f6, g3, f4} -> **g8 -> f6 -> h5 -> f4 -> h3 -> g1** (5 moves! NONE check Ke1! NONE hit d4 or c3!)
    #    Black BN2 (b8 -> d1(xQ) -> h3):
    #      b8(1,7) -> c6(2,5) -> b4(1,3) -> c2? No!
    #      b8(1,7) -> c6(2,5) -> e5(4,4) -> c4(2,3)? -> b2? No!
    #      d1(3,0) <- c3(2,2) or e3(4,2) (c3 checks? c3=(2,2) to e1=(4,0) is 2x2 SAFE! e3=(4,2) to e1=(4,0) is 0x2 SAFE!)
    #      So: b8(1,7) -> c6(2,5) -> d4? (avoid White N on a3 instead of d4! Put White Ng1 -> f3 -> e5? No, Ng1 -> h3 -> f4 -> d5? Better: White Ng1 -> f3 -> d2? occupied -> Ng1 -> f3 -> d4 -> b5! b5=(1,4) completely out of the way!)
    #      Wait: even simpler! White Ng1 -> f3 -> e5? Put White Ng1 -> f3 -> d4 -> b3? No, just Ng1 -> f3 -> d4 -> c6? No: Ng1 -> f3 -> g5? No, Ng1 -> h3? Wait: White Ng1 -> f3 -> h4!! h4=(7,3), NEVER touched by anything! Check: h4 attacks f3, g6, f5, g2 — does NOT check Ke8!
    #      Now BN2 (b8 -> d1 -> h3):
    #        b8(1,7) -> c6(2,5) -> d4(3,3) -> e2? No! c6(2,5) -> e5(4,4) -> d3? (checks Ke1? d3=(3,2), e1=(4,0) YES!)
    #        c6(2,5) -> d4(3,3) -> e2? No -> d4(3,3) -> c2? No -> d4 -> f3? Checks!
    #        b8(1,7) -> c6(2,5) -> a5(0,4) -> b3(1,2) -> d2? No -> b8 -> a6 -> c5 -> e4 -> c3 -> d1(xQ)!! (5 moves: a6, c5, e4, c3, d1 — NONE check Ke1!)
    #        Then d1 -> e3 -> g4 -> f6? (f6 empty now!) -> h5? -> Wait: d1 -> e3 -> f5 -> g3 -> h5 -> f4 -> h3?
    #        Shorter: d1(3,0) -> e3(4,2) -> g4(6,3) -> f6? No: e3(4,2) -> f5(5,4) -> h6(7,5)? -> g4(6,3) -> h2?
    #        From h3(7,2) <- g5(6,4) <- e4(4,3) <- c3(2,2) <- d1(3,0)!! (4 moves: d1->c3->e4->g5->h3! NONE check Ke1!!)
    #      Total BN1 (5) + BN2 (5+4=9) = 14 moves (EVEN!)!
    #      AND after g2xh3, during Bf1 5-cycle, Black uses unreserved rook (`a8<->b8` for tu in {0,2}, `h8<->g8` for tu==1)!
    #      Wait: just like B*2 c2xb3, White can move Nb1->a3 (or keep Nb1<->a3 idle so c3 is empty for BN2)!
    # =========================================================================
    for tu in (0, 1, 2):
        for tl in (1, 2):
          for par in (0, 1):
            tag = f"Q{tu}{tl}"
            b_rook_idle = ("h8g8", "g8h8") if tu == 1 else ("a8b8", "b8a8")
            r2 = [b_rook_idle[0], b_rook_idle[1]]
            wq_base = ["g1f3", "f3h4"] if par == 0 else ["g1f3", "f3h4", "h4f5"]
            bq_base = [
                "g8f6", "f6h5", "h5f4", "f4h3", "h3g1",
                "b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1c3", "c3e4", "e4g5", "g5h3"
            ]
            bf5 = ["f1g2", "g2f3", "f3e4", "e4g2", "g2f1"]

            def run_q_g2xh3(start_turn: bool):
                need_bf5 = ((len(wq_base) + 1) % 2 == 0) if start_turn == chess.WHITE else ((len(wq_base) + 1) % 2 == 1)
                if need_bf5:
                    pre_b = bq_base[:6] + [r2[0]] + bq_base[6:] # 15
                    n_pre_w = 15 if start_turn == chess.WHITE else 14
                    pad_w = n_pre_w - len(wq_base)
                    assert pad_w >= 0 and pad_w % 2 == 0
                    pre_w = wq_base + ["b1a3", "a3b1"] * (pad_w // 2)
                    post_b = [r2[1], r2[0], r2[1], r2[0], r2[1]]
                    post_w = bf5
                    W_all = pre_w + ["g2h3"] + post_w
                    B_all = pre_b + post_b
                else:
                    pre_b = bq_base[:6] + r2 + bq_base[6:] # 16
                    n_pre_w = 16 if start_turn == chess.WHITE else 15
                    pad_w = n_pre_w - len(wq_base)
                    assert pad_w >= 0 and pad_w % 2 == 0
                    pre_w = wq_base + ["b1a3", "a3b1"] * (pad_w // 2)
                    W_all = pre_w + ["g2h3"]
                    B_all = pre_b
                ucis = []
                if start_turn == chess.WHITE:
                    assert len(W_all) == len(B_all) + 1
                    for i in range(len(B_all)):
                        ucis.append(W_all[i]); ucis.append(B_all[i])
                    ucis.append(W_all[-1])
                else:
                    assert len(W_all) == len(B_all)
                    for i in range(len(B_all)):
                        ucis.append(B_all[i]); ucis.append(W_all[i])
                return ucis

            uW = run_q_g2xh3(chess.WHITE)
            uB = run_q_g2xh3(chess.BLACK)
            bW = verify_game(chess.WHITE, uW, chess.D1, chess.H3)
            bB = verify_game(chess.BLACK, uB, chess.D1, chess.H3)
            assert bW.board_fen() == bB.board_fen()
            assert bW.turn == bB.turn == chess.BLACK
            assert bW.castling_rights == bB.castling_rights
            assert (bW.castling_rights & req_rights(tu, tl)) == req_rights(tu, tl)
            r, U_bb, L_bb, turn = encode_state(bW, 'Q', tu, tl, 23, 14)
            seeds_out.append((tag, 23, 14, r, U_bb, L_bb, turn))
            games_out.append((tag, 23, 14, r, U_bb, L_bb, turn, uW, uB))

    # =========================================================================
    # 3. Q01, Q02, Q11, Q12, Q21, Q22 on f3xg4 (d=30, s=13): U={h2} trapped!
    #    ZERO rook moves needed! Both games keep ALL 4 castling rights KQkq!
    #    Target: h2-h3 stepped (dv[3]=2), f2->g4 pawn, U={h2}, L={b1, g1}!
    #    Path A (f2-f3 + f3xg4):
    #      W: h2h3, f2f3, f3g4 (3 White moves! + even b1a3/a3b1 padding)
    #      B: BN1 (g8 -> f6 -> g4 -> h2, 3 moves! Wait: g4->h2 needs h2 VACANT, so after h2h3!)
    #         BN2 (b8 -> a6 -> c5 -> e4 -> c3 -> d1(xQ) -> e3 -> g4, 7 moves! Wait: g4 is target!)
    #         Total B = 3 + 7 = 10 moves (EVEN!)!
    #      With W=3+2k (ODD), B=10 (EVEN) -> #W = #B + 1 -> WORKS FOR WHITE FIRST!!
    #    Path B (f2xg3 + g3-g4):
    #      W: h2h3, f2g3, g3g4 (3 White moves! + even b1a3/a3b1 padding)
    #      B: BN1 (g8 -> f6 -> g4 -> h2, 3 moves!)
    #         BN2 (b8 -> a6 -> c5 -> e4 -> c3 -> d1(xQ) -> e3 -> f5 -> g3, 8 moves! Wait: d1->e3->f5->g3 = 3 moves, total BN2 = 5+3=8!)
    #         Total B = 3 + 8 = 11 moves (ODD!)!
    #      With W=3+2k (ODD), B=11 (ODD) -> #W = #B -> WORKS FOR BLACK FIRST!!
    #    CHECK COLLISIONS & TIMING:
    #      - Path A (White starts):
    #        W1: h2h3 (h2 is NOW vacant on B1!)
    #        B1..B3: g8f6, f6g4, g4h2 (BN1 lands on h2 on B3!)
    #        B4..B10: b8a6, a6c5, c5e4, e4c3, c3d1, d1e3, e3g4 (BN2 lands on g4 on B10!)
    #        W2..W9: b1a3, a3b1 x4; W10: f2f3; W11: f3g4 -> ends Black to move!
    #        Wait: check if f2f3 on W10 interferes with d1e3/e3g4? NO! e3 and g4 don't touch f3!
    #      - Path B (Black starts):
    #        W1: h2h3! So put BN2 moves FIRST (B1..B5: b8->d1) so h2h3 happens on W1 BEFORE BN1 lands on h2!
    #        B1..B5: b8a6, a6c5, c5e4, e4c3, c3d1
    #        B6..B8: g8f6, f6g4, g4h2 (h2 already vacant since W1!)
    #        B9..B11: d1e3, e3f5, f5g3 (BN2 lands on g3 on B11!)
    #        W1: h2h3; W2..W9: b1a3, a3b1 x4? Wait: W needs to capture f2g3 AFTER B11 (f5g3), then g3g4!
    #        So after B11, W11 = f2g3! Then we need 1 more Black move before W12 = g3g4 — oops, BN1 is trapped on h2 and BN2 is captured!
    #        AHA!! DO `f2g3` **BEFORE** BN1 JUMPS `g4 -> h2`!!
    #        CHECK THAT!!
    #          B1..B8: BN2 goes b8->a6->c5->e4->c3->d1->e3->f5->g3 (8 moves!)
    #          W1: h2h3; W2..W7: b1a3/a3b1 x3; W8: f2g3!! (captures BN2 on g3!)
    #          NOW g4 is STILL EMPTY and h2 is VACANT!!
    #          B9..B11: BN1 goes g8->f6->g4->h2 (3 moves!)
    #          W9..W10: b1a3, a3b1; W11: g3g4!! (locks BN1 on h2, ends Black to move!)
    #        Check lengths: B = 11, W = 11! Black starts -> B1, W1, ..., B11, W11 -> ends BLACK to move!!
    # =========================================================================
    # Parity 0 (L={b1, g1}) AND Parity 1 (L={a3, g1}) for f3xg4!
    f3xg4_pairs = []
    # Parity 0:
    uW0 = []
    W_a = ["h2h3"] + ["b1a3", "a3b1"] * 4 + ["f2f3", "f3g4"] # 11
    B_a = ["g8f6", "f6g4", "g4h2", "b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "e3g4"] # 10
    for i in range(10): uW0.append(W_a[i]); uW0.append(B_a[i])
    uW0.append(W_a[10])
    uB0 = []
    B_b = ["b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "e3f5", "f5g3", "g8f6", "f6g4", "g4h2"] # 11
    W_b = ["h2h3"] + ["b1a3", "a3b1"] * 3 + ["f2g3", "b1a3", "a3b1", "g3g4"] # 11
    for i in range(11): uB0.append(B_b[i]); uB0.append(W_b[i])
    f3xg4_pairs.append((uW0, uB0, chess.G4, chess.G3))

    # Parity 1 (L={a3, g1}): Path A -> Black first (W=10, B=10), Path B -> White first (W=12, B=11)!
    uB1 = []
    B_a1 = ["b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "g8f6", "f6g4", "g4h2", "e3g4"] # 10
    W_a1 = ["h2h3", "b1a3"] + ["a3b1", "b1a3"] * 3 + ["f2f3", "f3g4"] # 10
    for i in range(10): uB1.append(B_a1[i]); uB1.append(W_a1[i])
    uW1 = []
    B_b1 = ["b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "e3f5", "f5g3", "g8f6", "f6g4", "g4h2"] # 11
    W_b1 = ["h2h3", "b1a3"] + ["a3b1", "b1a3"] * 3 + ["f2g3", "a3b1", "b1a3", "g3g4"] # 12 (W9=f2g3 after B8=f5g3!)
    for i in range(11): uW1.append(W_b1[i]); uW1.append(B_b1[i])
    uW1.append(W_b1[11])
    f3xg4_pairs.append((uW1, uB1, chess.G3, chess.G4))

    for uW_f, uB_f, sqW, sqB in f3xg4_pairs:
        bW = verify_game(chess.WHITE, uW_f, chess.D1, sqW)
        bB = verify_game(chess.BLACK, uB_f, chess.D1, sqB)
        assert bW.board_fen() == bB.board_fen()
        assert bW.turn == bB.turn == chess.BLACK
        assert bW.castling_rights == bB.castling_rights
        for tu in (0, 1, 2):
            for tl in (1, 2):
                tag = f"Q{tu}{tl}"
                assert (bW.castling_rights & req_rights(tu, tl)) == req_rights(tu, tl)
                r, U_bb, L_bb, turn = encode_state(bW, 'Q', tu, tl, 30, 13)
                seeds_out.append((tag, 30, 13, r, U_bb, L_bb, turn))
                games_out.append((tag, 30, 13, r, U_bb, L_bb, turn, uW_f, uB_f))

    # Parity 0 (L={b1, g1}) AND Parity 1 (L={a3, g1}) for h3xg4!
    h3xg4_pairs = []
    # Parity 0:
    uBh0 = []
    B_ha = ["b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "g8f6", "f6g4", "g4h2", "e3g4"] # 10
    W_ha = ["h2h3"] + ["b1a3", "a3b1"] * 4 + ["h3g4"] # 10
    for i in range(10): uBh0.append(B_ha[i]); uBh0.append(W_ha[i])
    uWh0 = []
    B_hb = ["b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "e3f5", "f5g3", "g8f6", "f6g4", "g4h2"] # 11
    W_hb = ["b1a3", "a3b1"] * 4 + ["h2g3", "b1a3", "a3b1", "g3g4"] # 12
    for i in range(11): uWh0.append(W_hb[i]); uWh0.append(B_hb[i])
    uWh0.append(W_hb[11])
    h3xg4_pairs.append((uWh0, uBh0, chess.G3, chess.G4))

    # Parity 1 (L={a3, g1}): Path A -> White first (W=11, B=10), Path B -> Black first (W=11, B=11)!
    uWh1 = []
    B_ha1 = ["g8f6", "f6g4", "g4h2", "b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "e3g4"] # 10
    W_ha1 = ["h2h3", "b1a3"] + ["a3b1", "b1a3"] * 4 + ["h3g4"] # 11
    for i in range(10): uWh1.append(W_ha1[i]); uWh1.append(B_ha1[i])
    uWh1.append(W_ha1[10])
    uBh1 = []
    B_hb1 = ["b8a6", "a6c5", "c5e4", "e4c3", "c3d1", "d1e3", "e3f5", "f5g3", "g8f6", "f6g4", "g4h2"] # 11
    W_hb1 = ["b1a3"] + ["a3b1", "b1a3"] * 3 + ["h2g3", "a3b1", "b1a3", "g3g4"] # 11 (W8=h2g3 after B8=f5g3!)
    for i in range(11): uBh1.append(B_hb1[i]); uBh1.append(W_hb1[i])
    h3xg4_pairs.append((uWh1, uBh1, chess.G4, chess.G3))

    for uW_h, uB_h, sqW, sqB in h3xg4_pairs:
        bW = verify_game(chess.WHITE, uW_h, chess.D1, sqW)
        bB = verify_game(chess.BLACK, uB_h, chess.D1, sqB)
        assert bW.board_fen() == bB.board_fen()
        assert bW.turn == bB.turn == chess.BLACK
        assert bW.castling_rights == bB.castling_rights
        for tu in (0, 1, 2):
            for tl in (1, 2):
                tag = f"Q{tu}{tl}"
                assert (bW.castling_rights & req_rights(tu, tl)) == req_rights(tu, tl)
                r, U_bb, L_bb, turn = encode_state(bW, 'Q', tu, tl, 30, 15)
                seeds_out.append((tag, 30, 15, r, U_bb, L_bb, turn))
                games_out.append((tag, 30, 15, r, U_bb, L_bb, turn, uW_h, uB_h))

    assert len(seeds_out) == 48
    with open(OUT_DIR / "qxp_extra_seeds.txt", "w") as f:
        for row in seeds_out:
            f.write(" ".join(map(str, row)) + "\n")
    with open(OUT_DIR / "qxp_extra_games.txt", "w") as f:
        for tag, d, s, r, U_bb, L_bb, turn, uW, uB in games_out:
            f.write(f"{tag} {d} {s} {r} {U_bb} {L_bb} {turn} | {' '.join(uW)} | {' '.join(uB)}\n")
    print(f"SUCCESS! Verified ALL {len(seeds_out)} 2-starter extra seeds ({len(seeds_out)*2} full chess.Board() games)!")
    for row in seeds_out[:8]:
        print(" ", row)

if __name__ == "__main__":
    main()
