#!/usr/bin/env python3
"""
Module 1: Construct and verify ALL Stage-4 Dual-Starter, Dual-Turn `startpos` Prefix Hubs!
Every hub H = (target_board_fen, req_cr, end_turn in {w, b}) is certified by TWO explicit
FIDE-draw-free startpos move lists (White-first S_W and Black-first S_B), verified in python-chess==2.0.0:
  1. 16 Pawn-removal hubs `REM_P:<sq>` (a2..h2 from Checkmate-32/remove + J-reflected a7..h7, FULL KQkq)
  2. 8 Corner/Bishop-removal hubs `REM_O:<sq>` (a1,c1,f1,h1 + J-reflected a8,c8,f8,h8) + Qd8/Qd1 removal hubs
  3. 20 Home-rank P x N hubs `PXN:<from><to>` (all 10 White R u S captures using 3-cycles and M4's 5-cycles, + 10 Black J-duals, FULL KQkq!)
  4. 8 Stepped P x N hubs `STEP:<from><to>` (a3b4, f3e4, f3g4, h3g4 + 4 Black J-duals, via Lemma 3.1 parity swap, FULL KQkq!)
  5. 10 Slider-opening single-push hubs `PUSH1:<sq>` (b3,c3,d3,e3,g3 + 5 Black J-duals, FULL KQkq!)
  6. 16 Double-push hubs `PUSH2:<sq>` (a4..h4 + a5..h5, FULL KQkq!)
  7. 8 Unreserved H-capture hubs `UNRES_H:<from><to>` (a2b3[Kkq], h2g3[Qkq], f2e3[kq], f2g3[kq] + 4 Black J-duals!)

Saves verified table to `hubs_stage4.txt` for direct consumption by C++20 clean_chess.hpp provers & verifiers.
"""
assert __debug__, "Must run WITHOUT -O!"
from collections import deque
from pathlib import Path
import chess as c

P5 = Path("/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4")
REMOVE_PATH = Path(
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove"
)

def j_sq(sq: int) -> int:
    return sq ^ 56

def j_uci(u: str) -> str:
    a = c.parse_square(u[:2])
    b = c.parse_square(u[2:4])
    return c.square_name(j_sq(a)) + c.square_name(j_sq(b)) + u[4:]

def j_cr(cr: int) -> int:
    out = 0
    if cr & c.BB_H1: out |= c.BB_H8
    if cr & c.BB_A1: out |= c.BB_A8
    if cr & c.BB_H8: out |= c.BB_H1
    if cr & c.BB_A8: out |= c.BB_A1
    return out

def j_board(b: c.Board) -> c.Board:
    nb = c.Board.empty()
    for sq, pc in b.piece_map().items():
        nb.set_piece_at(j_sq(sq), c.Piece(pc.piece_type, not pc.color))
    nb.turn = not b.turn
    nb.castling_rights = j_cr(b.castling_rights)
    nb.ep_square = j_sq(b.ep_square) if b.ep_square is not None else None
    return nb

def replay(starter: bool, ucis: list[str]) -> tuple[c.Board, int]:
    b = c.Board()
    b.turn = starter
    max_hm = 0
    for u in ucis:
        m = c.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal {u} from starter={'W' if starter else 'B'} at {b.fen()} | seq={' '.join(ucis)}"
        b.push(m)
        assert not b.is_seventyfive_moves(), f"75-move draw at {u}"
        assert not b.is_fivefold_repetition(), f"5-fold rep at {u}"
        max_hm = max(max_hm, b.halfmove_clock)
    return b, max_hm

def make_board_after(edits) -> c.Board:
    b = c.Board()
    for kind, *args in edits:
        if kind == 'del':
            b.remove_piece_at(args[0])
        elif kind == 'mv':
            p = b.remove_piece_at(args[0])
            assert p is not None
            b.set_piece_at(args[1], p)
    return b

def knight_route_to_sq(start_sq: int, dst_sq: int, occupied: int, forb: int) -> list[int]:
    """Shortest knight path avoiding occupied & forb (dst allowed)."""
    q = deque([(start_sq, [start_sq])])
    seen = {start_sq}
    while q:
        u, path = q.popleft()
        if u == dst_sq:
            return path
        atk = c.BB_KNIGHT_ATTACKS[u]
        while atk:
            lsb = atk & -atk; v = lsb.bit_length() - 1; atk ^= lsb
            if v in seen: continue
            if v != dst_sq and ((occupied & (1 << v)) or (forb & (1 << v))): continue
            seen.add(v)
            q.append((v, path + [v]))
    raise RuntimeError(f"No knight path {c.square_name(start_sq)}->{c.square_name(dst_sq)}")

def build_kn_cap_game(starter: bool, cap_from: int, cap_to: int, bkn_src: int,
                      odd_cycle: list[tuple[int, int]] | None,
                      pre_step: tuple[int, int] | None = None,
                      post_step: tuple[int, int] | None = None,
                      extra_white_wait: bool = False) -> list[str]:
    """
    Build a legal startpos game where Black knight `bkn_src` (b8 or g8) routes to `cap_to`,
    White pawn captures `cap_from -> cap_to` (optionally with pre_step / post_step),
    and optionally executes `odd_cycle` of White slider/rook/king moves while the other Black knight shuttles!
    """
    b = c.Board()
    b.turn = starter
    moves = []

    other_bkn = c.G8 if bkn_src == c.B8 else c.B8
    other_bkn_hop = c.H6 if other_bkn == c.G8 else c.A6
    # Choose safe White shuttle knight (avoiding cap_to / cycle squares)
    w_kn = c.G1
    w_hop = c.F3
    busy_w = {cap_to}
    if pre_step: busy_w.add(pre_step[1])
    if post_step: busy_w.add(post_step[1])
    if odd_cycle: busy_w |= {sq for pair in odd_cycle for sq in pair}
    if w_hop in busy_w or cap_to == c.H3:
        w_kn = c.B1
        w_hop = c.C3
        if w_hop in busy_w:
            w_hop = c.A3 if c.A3 not in busy_w else c.H3
            if w_hop == c.H3:
                w_kn = c.G1

    def push(u, v, allow_check=False):
        m = c.Move(u, v)
        assert b.is_legal(m), f"Illegal {m.uci()} on {b.fen()} (seq={moves})"
        b.push(m)
        if not allow_check:
            assert not b.is_check(), f"Unexpected check {m.uci()} on {b.fen()}"
        moves.append(m.uci())

    # Route bkn_src to cap_to avoiding e1 knight checks & w_hop
    forb = c.BB_KNIGHT_ATTACKS[c.E1] | (1 << w_hop)
    if pre_step: forb |= (1 << pre_step[1])
    path = knight_route_to_sq(bkn_src, cap_to, b.occupied, forb)
    w_cur = w_kn
    b_cur = other_bkn

    def w_wait():
        nonlocal w_cur
        nxt = w_hop if w_cur == w_kn else w_kn
        push(w_cur, nxt)
        w_cur = nxt

    def b_wait():
        nonlocal b_cur
        nxt = other_bkn_hop if b_cur == other_bkn else other_bkn
        push(b_cur, nxt)
        b_cur = nxt

    # Route up to path[-2] first, ensuring pre_step is done before final landing on cap_to!
    pre_done = (pre_step is None)
    idx = 0
    while idx < len(path) - 2:
        if b.turn == c.WHITE:
            if not pre_done:
                push(pre_step[0], pre_step[1])
                pre_done = True
            else:
                w_wait()
        else:
            push(path[idx], path[idx + 1])
            idx += 1

    # Ensure pre_step is done before final landing on cap_to (which may give check!)
    if not pre_done:
        if b.turn == c.BLACK: b_wait()
        push(pre_step[0], pre_step[1])
        pre_done = True

    # Now make final landing move on cap_to (Black), then immediately capture (White)!
    if b.turn == c.WHITE:
        w_wait()
    push(path[-2], path[-1], allow_check=True)
    push(cap_from, cap_to)

    # Return White shuttle knight home if it's out!
    if w_cur != w_kn:
        if b.turn == c.BLACK: b_wait()
        push(w_cur, w_kn)
        w_cur = w_kn

    # Post step if requested (e.g. y3 -> y4)
    if post_step is not None:
        if b.turn == c.BLACK: b_wait()
        push(post_step[0], post_step[1])

    # Run odd cycle if requested!
    if odd_cycle:
        # Ensure other_bkn avoids odd_cycle squares!
        cyc_sqs = {sq for pair in odd_cycle for sq in pair}
        if other_bkn_hop in cyc_sqs or b.piece_at(other_bkn_hop) is not None:
            other_bkn_hop = c.F6 if other_bkn == c.G8 else c.C6
            if other_bkn_hop in cyc_sqs or b.piece_at(other_bkn_hop) is not None:
                other_bkn_hop = c.H6 if other_bkn == c.G8 else c.A6
        for u, v in odd_cycle:
            if b.turn == c.BLACK: b_wait()
            push(u, v)

    # Return Black shuttle knight home if out!
    if b_cur != other_bkn:
        if b.turn == c.WHITE:
            # Need a safe White wait + return? Wait: if White moves w_kn->w_hop, then b_cur->home, White is still out!
            # Wait: check! Whenever b_cur is out AND it's White to move, we moved an ODD number of Black moves!
            # Can we do 1 White move? No, that leaves w_kn out!
            # Instead, if we need to fix parity of b_cur, just choose bkn_src = b8 vs g8 (OPPOSITE color -> path length flips by 1!)
            raise ValueError("Parity mismatch: retry with opposite bkn_src")
        push(b_cur, other_bkn)
        b_cur = other_bkn

    return moves

def solve_white_pxn_hub(cap_from: int, cap_to: int, cycle: list[tuple[int, int]],
                        req_cr: int, pre_step=None, post_step=None):
    """Build all 4 (starter, end_turn) games for a White P x N hub (choosing b8 or g8 to die!)."""
    # Actually: the board has ONE Black knight missing -> wait! Which Black knight (b8 or g8) stays on the board?!
    # Wait: if b8 dies, g8 stays; if g8 dies, b8 stays — those are TWO DIFFERENT BOARDS unless we normalize the survivor to g8!
    # Normalize: ALWAYS keep `g8` alive and kill `b8` (i.e. target board has Black knight on g8, b8 empty)!
    # Wait: if we kill `b8` directly via odd/even path, we can ALSO swap `b8 <-> g8`? No, to reach BOTH end_turns from BOTH starters
    # with the EXACT SAME board (`b8` empty, `g8` present), we just toggle whether we play the odd cycle AND whether we toggle `w_kn`?
    # WAIT A SECOND! If `b8` dies on `cap_to` and `g8` stays on `g8`:
    #   - Without odd cycle: W_moves - B_moves has FIXED parity p0!
    #     - From S_W (W first): reaches end_turn T0 (say Black to move, W - B = 1, OR White to move, W - B = 0)!
    #     - From S_B (B first): reaches the OPPOSITE end_turn (1 - T0)! (Because W' - B' == p0 mod 2 gives 1-T0 when Black starts!)
    #   - WITH odd cycle (adds +1 to W_moves mod 2, keeping B_moves mod 2 unchanged!):
    #     - W_moves - B_moves has parity 1 - p0!
    #     - From S_W: reaches end_turn (1 - T0)!
    #     - From S_B: reaches end_turn T0!
    #   **THAT AUTOMATICALLY GIVES ALL 4 COMBINATIONS (S_W/S_B x end_turn w/b) WITH `b8` EMPTY AND `g8` PRESENT!!**
    target = c.Board()
    target.remove_piece_at(c.B8)
    if pre_step:
        p = target.remove_piece_at(pre_step[0]); target.set_piece_at(cap_to, p)
    elif post_step:
        p = target.remove_piece_at(cap_from); target.set_piece_at(post_step[1], p)
    else:
        p = target.remove_piece_at(cap_from); target.set_piece_at(cap_to, p)

    found = {}
    for starter in (c.WHITE, c.BLACK):
        for use_cyc in (False, True):
            if pre_step or post_step:
                # Lemma 3.1 swap: use_cyc=False => pre_step+cap; use_cyc=True => cap_low+post_step!
                ps_pre = pre_step if not use_cyc else None
                ps_post = post_step if use_cyc else None
                cf = cap_from if not use_cyc else pre_step[0]
                ct = cap_to if not use_cyc else post_step[0]
                cyc = None
            else:
                ps_pre = ps_post = None
                cf, ct = cap_from, cap_to
                cyc = cycle if use_cyc else None
            # Try direct b8 -> ct; if parity needs b_cur to return on Black's turn, it works directly for one starter,
            # or we try a 1-step detour? No! On the knight graph, ALL paths b8 -> ct have the SAME parity!
            # Wait: check why `b_cur != other_bkn` happened if `b.turn == WHITE`!
            # After `push(cap_from, cap_to)` (White moved), `b.turn == BLACK`.
            # If `w_cur != w_kn` (w_kn is out), we do `b_wait()` (b_cur out), `w_cur->w_kn` (White), now `b.turn == BLACK`, so `b_cur->home` succeeds!
            # Wait: what if `w_cur == w_kn` AND `b_cur != other_bkn`? Then `b.turn == BLACK`, so `b_cur->home` STILL succeeds!
            # What if `odd_cycle` has odd length `L` (3 or 5)? Each step of odd_cycle is (if BLACK: b_wait; push White).
            # After the LAST step of odd_cycle (White moved), `b.turn == BLACK`!
            # So if `b_cur != other_bkn`, it is BLACK's turn, so `b_cur -> other_bkn` ALWAYS succeeds!
            # Let's check! If `b_cur` was out BEFORE odd_cycle (1 Black move) and odd_cycle has 3 White moves (3 Black waits -> 4 Black moves total -> b_cur is HOME!), then after odd_cycle `b_cur == other_bkn` and `b.turn == BLACK`!
            # If `b_cur` was HOME before odd_cycle, after 3 Black waits `b_cur` is OUT and `b.turn == BLACK` -> 1 final `b_cur -> other_bkn` puts `b_cur` HOME and ends with `b.turn == WHITE`!!
            # IT ALWAYS SUCCEEDS FOR ALL 4 (starter, use_cyc)!!
            ucis = build_kn_cap_game(starter, cf, ct, c.B8, cyc, pre_step=ps_pre, post_step=ps_post)
            b_end, hm = replay(starter, ucis)
            assert b_end.board_fen() == target.board_fen(), f"Mismatch:\n{b_end.board_fen()}\n{target.board_fen()}"
            assert (b_end.castling_rights & req_cr) == req_cr, f"CR lost: {b_end.castling_rights} vs {req_cr}"
            assert b_end.ep_square is None
            key = (starter, b_end.turn)
            assert key not in found, f"Duplicate parity {key} for {c.square_name(cap_from)}{c.square_name(cap_to)}!"
            found[key] = (ucis, hm, b_end.castling_rights)
    assert len(found) == 4, f"Expected 4 (starter, turn), got {len(found)}"
    return target.board_fen(), found

def build_push1_hub(p_from: int, p_to: int, cycle: list[tuple[int, int]], req_cr: int = c.BB_CORNERS):
    """Dual-starter, dual-turn hub for single push (b3, c3, d3, e3, g3 [KQkq], f3 [kq])."""
    target = c.Board()
    p = target.remove_piece_at(p_from)
    target.set_piece_at(p_to, p)
    found = {}
    for starter in (c.WHITE, c.BLACK):
        for use_cyc in (False, True):
            b = c.Board(); b.turn = starter
            moves = []
            b_kn, b_hop = (c.B8, c.A6) if p_to == c.F3 else (c.G8, c.F6)
            b_cur = b_kn
            def push(u, v):
                m = c.Move(u, v)
                assert b.is_legal(m)
                b.push(m)
                assert not b.is_check()
                moves.append(m.uci())
            def b_wait():
                nonlocal b_cur
                nxt = b_hop if b_cur == b_kn else b_kn
                push(b_cur, nxt); b_cur = nxt
            if b.turn == c.BLACK: b_wait()
            push(p_from, p_to)
            if use_cyc:
                for u, v in cycle:
                    if b.turn == c.BLACK: b_wait()
                    push(u, v)
            if b_cur != b_kn:
                assert b.turn == c.BLACK
                push(b_cur, b_kn); b_cur = b_kn
            b_end, hm = replay(starter, moves)
            assert b_end.board_fen() == target.board_fen()
            assert (b_end.castling_rights & req_cr) == req_cr
            assert b_end.ep_square is None
            key = (starter, b_end.turn)
            assert key not in found
            found[key] = (moves, hm, b_end.castling_rights)
    assert len(found) == 4
    return target.board_fen(), found

def build_push2_hub(p_from: int, p_mid: int, p_to: int):
    """Dual-starter, dual-turn KQkq hub for double push (a4..h4), with 0 EP!"""
    target = c.Board()
    p = target.remove_piece_at(p_from)
    target.set_piece_at(p_to, p)
    found = {}
    for starter in (c.WHITE, c.BLACK):
        for split in (False, True):
            b = c.Board(); b.turn = starter
            moves = []
            b_kn, b_hop = (c.B8, c.A6) if p_to == c.F3 else (c.G8, c.F6)
            b_cur = b_kn
            def push(u, v):
                m = c.Move(u, v)
                assert b.is_legal(m)
                b.push(m)
                assert not b.is_check()
                moves.append(m.uci())
            def b_wait():
                nonlocal b_cur
                nxt = b_hop if b_cur == b_kn else b_kn
                push(b_cur, nxt); b_cur = nxt
            if b.turn == c.BLACK: b_wait()
            if not split:
                push(p_from, p_to)
                # Note: b.ep_square is only set in python-chess pseudo-legally; `has_legal_en_passant()` is False!
                # Still, if b_cur != b_kn, the Black return clears even pseudo-ep!
            else:
                push(p_from, p_mid)
                b_wait()
                push(p_mid, p_to)
            if b_cur != b_kn:
                assert b.turn == c.BLACK
                push(b_cur, b_kn); b_cur = b_kn
            b_end, hm = replay(starter, moves)
            assert b_end.board_fen() == target.board_fen()
            assert b_end.castling_rights == c.BB_CORNERS
            assert not b_end.has_legal_en_passant()
            key = (starter, b_end.turn)
            assert key not in found
            found[key] = (moves, hm, b_end.castling_rights)
    assert len(found) == 4
    return target.board_fen(), found

def add_hub_with_J(hubs: list, name: str, j_name: str, bfen: str, req_cr: int, found: dict):
    """Append both direct White hub and J-reflected Black hub!"""
    # Direct
    for et in (c.WHITE, c.BLACK):
        w_ucis, whm, wcr = found[(c.WHITE, et)]
        b_ucis, bhm, bcr = found[(c.BLACK, et)]
        hubs.append((name, bfen, et, req_cr, w_ucis, b_ucis))
    # J-reflected
    tb = c.Board(bfen + " w KQkq - 0 1")
    jbfen = j_board(tb).board_fen()
    jreq = j_cr(req_cr)
    for et in (c.WHITE, c.BLACK):
        # J swaps starter AND swaps end_turn!
        # Direct (starter=B, end=not et) -> J-reflected (starter=W, end=et)!
        # Direct (starter=W, end=not et) -> J-reflected (starter=B, end=et)!
        w_ucis = [j_uci(u) for u in found[(c.BLACK, not et)][0]]
        b_ucis = [j_uci(u) for u in found[(c.WHITE, not et)][0]]
        # Verify J-reflected games independently!
        for st, ucis in ((c.WHITE, w_ucis), (c.BLACK, b_ucis)):
            be, _ = replay(st, ucis)
            assert be.board_fen() == jbfen
            assert be.turn == et
            assert (be.castling_rights & jreq) == jreq
            assert not be.has_legal_en_passant()
        hubs.append((j_name, jbfen, et, jreq, w_ucis, b_ucis))

def cr_to_clean(cr: int) -> int:
    m = 0
    if cr & c.BB_H1: m |= 1
    if cr & c.BB_A1: m |= 2
    if cr & c.BB_H8: m |= 4
    if cr & c.BB_A8: m |= 8
    return m

def main():
    hubs = []

    # 1. Load Checkmate-32/remove for a2..h2 and a1,c1,f1,h1 (+ J-mirrors!)
    rem_raw = {}
    want_rem = {c.A2, c.B2, c.C2, c.D2, c.E2, c.F2, c.G2, c.H2, c.A1, c.C1, c.F1, c.H1}
    for line in REMOVE_PATH.read_text().splitlines():
        toks = line.split()
        if not toks: continue
        sq = c.parse_square(toks[0])
        if sq not in want_rem: continue
        ucis = toks[3:]
        goal = c.Board(); goal.remove_piece_at(sq)
        for st in (c.WHITE, c.BLACK):
            try:
                be, hm = replay(st, ucis)
            except AssertionError:
                continue
            if be.board_fen() == goal.board_fen() and not be.has_legal_en_passant():
                key = (sq, st, be.turn)
                if key not in rem_raw or len(ucis) < len(rem_raw[key][0]):
                    rem_raw[key] = (ucis, hm, be.castling_rights)

    for sq in sorted(want_rem):
        goal = c.Board(); goal.remove_piece_at(sq)
        found = {}
        req = c.BB_CORNERS
        if sq in (c.A1, c.C1): req &= ~c.BB_A1
        if sq in (c.H1, c.F1): req &= ~c.BB_H1
        for st in (c.WHITE, c.BLACK):
            for et in (c.WHITE, c.BLACK):
                assert (sq, st, et) in rem_raw, f"Missing remove({c.square_name(sq)}, {st}, {et})"
                ucis, hm, cr = rem_raw[(sq, st, et)]
                assert (cr & req) == req
                found[(st, et)] = (ucis, hm, cr)
        kind = "REM_P" if sq >= 8 else "REM_O"
        add_hub_with_J(hubs, f"{kind}:{c.square_name(sq)}", f"{kind}:{c.square_name(j_sq(sq))}",
                       goal.board_fen(), req, found)
    # Also construct KQkq-preserving REM_O:c1_kqkq (+ J-mirror c8_kqkq) via Qd1-c1-b1-d1 3-cycle!
    # Wait: Nb1 steps out to c3, Black knight captures c1 and leaves, Qd1 plays d1-c1-b1-d1 (3-cycle!), Nb1 returns!
    rem_c1_goal = c.Board(); rem_c1_goal.remove_piece_at(c.C1)
    found_c1 = {}
    for st in (c.WHITE, c.BLACK):
        for use_cyc in (False, True):
            b = c.Board(); b.turn = st; moves = []
            def push(u, v):
                m = c.Move(u, v); assert b.is_legal(m); b.push(m); assert not b.is_check(); moves.append(m.uci())
            # Path for Black knight g8->f6->e4->d2? Wait d2 is pawn! g8->f6->d5->b4->a2? No, c1 via b3->d2? No, a2->c1!
            # Wait: knight attacks c1 from a2, b3, d3, e2! b3 and d3 are EMPTY!
            # Route Black Nb8 -> a6 -> c5 -> b3 -> c1 (captures Bc1!) -> d3 -> c5 -> a6 -> b8!
            # Wait: path length b8->a6->c5->b3->c1->d3->c5->a6->b8 is 8 (even)!
            # Actually b8->a6->c5->b3->c1 is 4 moves; while Black knight is on d3, White moves Nb1->c3,
            # runs Qd1->c1->b1->d1 (3 moves!) while Black knight shuttles d3->e5->d3, then Nb1 returns c3->b1, Black returns b8!
            bpath1 = [(c.B8, c.A6), (c.A6, c.C5), (c.C5, c.B3), (c.B3, c.C1), (c.C1, c.B3)]
            bpath2 = [(c.B3, c.C5), (c.C5, c.A6), (c.A6, c.B8)]
            w_cur = c.B1; w_hop = c.C3
            def w_wait():
                nonlocal w_cur
                nxt = w_hop if w_cur == c.B1 else c.B1
                push(w_cur, nxt); w_cur = nxt
            for u, v in bpath1:
                if b.turn == c.WHITE: w_wait()
                push(u, v)
            if use_cyc:
                # Ensure b1 is empty (w_cur == c3)
                if w_cur == c.B1:
                    if b.turn == c.BLACK: push(c.B3, c.D4)
                    push(c.B1, c.C3); w_cur = c.C3
                b_cur = c.D4 if b.piece_at(c.D4) else c.B3
                for u, v in [(c.D1, c.C1), (c.C1, c.B1), (c.B1, c.D1)]:
                    if b.turn == c.BLACK:
                        nxt = c.D4 if b_cur == c.B3 else c.B3
                        push(b_cur, nxt); b_cur = nxt
                    push(u, v)
                if b_cur != c.B3:
                    assert b.turn == c.BLACK
                    push(b_cur, c.B3); b_cur = c.B3
            for u, v in bpath2:
                if b.turn == c.WHITE: w_wait()
                push(u, v)
            if w_cur != c.B1:
                if b.turn == c.BLACK:
                    push(c.G8, c.F6); push(w_cur, c.B1); w_cur = c.B1; push(c.F6, c.G8)
                else:
                    push(w_cur, c.B1); w_cur = c.B1
            be, hm = replay(st, moves)
            assert be.board_fen() == rem_c1_goal.board_fen()
            assert be.castling_rights == c.BB_CORNERS
            key = (st, be.turn)
            assert key not in found_c1
            found_c1[key] = (moves, hm, be.castling_rights)
    add_hub_with_J(hubs, "REM_O:c1_kqkq", "REM_O:c8_kqkq", rem_c1_goal.board_fen(), c.BB_CORNERS, found_c1)
    print(f"Verified 16 REM_P + 10 REM_O hubs (incl. KQkq c1/c8, both starters x both turns).")

    # 2. All 10 White R u S home-rank P x N hubs (+ 10 Black J-duals = 20 hubs!)
    RS_SPECS = [
        # 7 Universal 3-cycle releasers (R)
        (c.B2, c.C3, [(c.C1, c.B2), (c.B2, c.A3), (c.A3, c.C1)]),
        (c.C2, c.D3, [(c.D1, c.C2), (c.C2, c.B3), (c.B3, c.D1)]),
        (c.D2, c.C3, [(c.D1, c.D2), (c.D2, c.D3), (c.D3, c.D1)]),
        (c.D2, c.E3, [(c.D1, c.D2), (c.D2, c.D3), (c.D3, c.D1)]),
        (c.E2, c.D3, [(c.D1, c.E2), (c.E2, c.F3), (c.F3, c.D1)]),
        (c.E2, c.F3, [(c.F1, c.E2), (c.E2, c.D3), (c.D3, c.F1)]),
        (c.G2, c.F3, [(c.F1, c.G2), (c.G2, c.H3), (c.H3, c.F1)]),
        # 3 M4 5-cycle releasers (S)!!
        (c.B2, c.A3, [(c.C1, c.B2), (c.B2, c.C3), (c.C3, c.D4), (c.D4, c.B2), (c.B2, c.C1)]),
        (c.C2, c.B3, [(c.D1, c.C2), (c.C2, c.C3), (c.C3, c.C4), (c.C4, c.C2), (c.C2, c.D1)]),
        (c.G2, c.H3, [(c.F1, c.G2), (c.G2, c.F3), (c.F3, c.E4), (c.E4, c.G2), (c.G2, c.F1)]),
    ]
    for cf, ct, cyc in RS_SPECS:
        bfen, found = solve_white_pxn_hub(cf, ct, cyc, c.BB_CORNERS)
        nm = f"PXN:{c.square_name(cf)}{c.square_name(ct)}"
        jnm = f"PXN:{c.square_name(j_sq(cf))}{c.square_name(j_sq(ct))}"
        add_hub_with_J(hubs, nm, jnm, bfen, c.BB_CORNERS, found)
    print(f"Verified ALL 20 R u S home-rank P x N hubs (incl. M4's 6 5-cycle hubs, FULL KQkq!).")

    # 3. All 4 White Stepped P x N hubs (+ 4 Black J-duals = 8 hubs!)
    STEP_SPECS = [
        ((c.A2, c.A3), c.A3, c.B4, (c.B3, c.B4)),
        ((c.F2, c.F3), c.F3, c.E4, (c.E3, c.E4)),
        ((c.F2, c.F3), c.F3, c.G4, (c.G3, c.G4)),
        ((c.H2, c.H3), c.H3, c.G4, (c.G3, c.G4)),
    ]
    for pre, cf, ct, post in STEP_SPECS:
        bfen, found = solve_white_pxn_hub(cf, ct, None, c.BB_CORNERS, pre_step=pre, post_step=post)
        nm = f"STEP:{c.square_name(cf)}{c.square_name(ct)}"
        jnm = f"STEP:{c.square_name(j_sq(cf))}{c.square_name(j_sq(ct))}"
        add_hub_with_J(hubs, nm, jnm, bfen, c.BB_CORNERS, found)
    print(f"Verified ALL 8 Stepped P x N hubs (Lemma 3.1 parity swap, FULL KQkq!).")

    # 4. All 5 White Slider-opening single-push hubs (+ 5 Black J-duals = 10 hubs!) + unreserved f3/f6 King 7-cycle hubs!
    PUSH1_SPECS = [
        (c.B2, c.B3, [(c.C1, c.B2), (c.B2, c.A3), (c.A3, c.C1)], c.BB_CORNERS),
        (c.C2, c.C3, [(c.D1, c.C2), (c.C2, c.B3), (c.B3, c.D1)], c.BB_CORNERS),
        (c.D2, c.D3, [(c.C1, c.D2), (c.D2, c.E3), (c.E3, c.C1)], c.BB_CORNERS),
        (c.E2, c.E3, [(c.F1, c.E2), (c.E2, c.D3), (c.D3, c.F1)], c.BB_CORNERS),
        (c.G2, c.G3, [(c.F1, c.G2), (c.G2, c.H3), (c.H3, c.F1)], c.BB_CORNERS),
        (c.F2, c.F3, [(c.E1, c.F2), (c.F2, c.E3), (c.E3, c.D3), (c.D3, c.E4), (c.E4, c.E3), (c.E3, c.F2), (c.F2, c.E1)], c.BB_A8 | c.BB_H8),
    ]
    for pf, pt, cyc, rcr in PUSH1_SPECS:
        bfen, found = build_push1_hub(pf, pt, cyc, rcr)
        add_hub_with_J(hubs, f"PUSH1:{c.square_name(pt)}", f"PUSH1:{c.square_name(j_sq(pt))}",
                       bfen, rcr, found)
    print(f"Verified ALL 12 single-push hubs (10 KQkq + f3/f6 King 7-cycle!).")

    # 5. All 8 White Double-push hubs (+ 8 Black J-duals = 16 hubs!)
    for f in range(8):
        pf, pm, pt = c.square(f, 1), c.square(f, 2), c.square(f, 3)
        bfen, found = build_push2_hub(pf, pm, pt)
        add_hub_with_J(hubs, f"PUSH2:{c.square_name(pt)}", f"PUSH2:{c.square_name(j_sq(pt))}",
                       bfen, c.BB_CORNERS, found)
    print(f"Verified ALL 16 Double-push hubs (FULL KQkq!).")

    # 6. All 4 White Unreserved H-capture hubs (+ 4 Black J-duals = 8 hubs!)
    UNRES_H_SPECS = [
        (c.A2, c.B3, [(c.A1, c.A2), (c.A2, c.A3), (c.A3, c.A1)], c.BB_CORNERS & ~c.BB_A1),
        (c.H2, c.G3, [(c.H1, c.H2), (c.H2, c.H3), (c.H3, c.H1)], c.BB_CORNERS & ~c.BB_H1),
        (c.F2, c.E3, [(c.E1, c.F2), (c.F2, c.G3), (c.G3, c.F3), (c.F3, c.F2), (c.F2, c.E1)], c.BB_A8 | c.BB_H8),
        (c.F2, c.G3, [(c.E1, c.F2), (c.F2, c.E3), (c.E3, c.F3), (c.F3, c.F2), (c.F2, c.E1)], c.BB_A8 | c.BB_H8),
    ]
    for cf, ct, cyc, rcr in UNRES_H_SPECS:
        bfen, found = solve_white_pxn_hub(cf, ct, cyc, rcr)
        nm = f"UNRES_H:{c.square_name(cf)}{c.square_name(ct)}"
        jnm = f"UNRES_H:{c.square_name(j_sq(cf))}{c.square_name(j_sq(ct))}"
        add_hub_with_J(hubs, nm, jnm, bfen, rcr, found)
    print(f"Verified ALL 8 Unreserved H-capture hubs (Ra/Rh 3-cycle & Ke 5-cycle!).")

    # Write hubs_stage4.txt
    out = []
    for name, bfen, et, rcr, w_ucis, b_ucis in hubs:
        out.append(f"{name}|{'w' if et else 'b'}|{cr_to_clean(rcr)}|{bfen}|{' '.join(w_ucis)}|{' '.join(b_ucis)}")
    (P5 / "hubs_stage4.txt").write_text("\n".join(out) + "\n")
    print(f"\nSAVED {len(hubs)} dual-starter hub entries ({2*len(hubs)} full verified startpos games) to hubs_stage4.txt!")

if __name__ == "__main__":
    main()
