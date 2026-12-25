"""Construct and verify TWO full legal chess games from chess.Board() (one White-first,
one Black-first, preserving exact placement, turn, required castling rights, zero EP,
and FIDE 75-move / 5-fold draw freedom) for ALL 599 distinct non-O×N I-postD residual states
in i_postd_small.txt!

Key scheduling invariant:
  1. Never trap BOTH of a side's knights (or block its only mobile rook) while the OTHER side
     still needs waiting moves!
  2. Specifically:
     - Place ALL free (non-trapped) knights BEFORE pushing trapping pawns (leaving at least one
       free/untrapped piece per side available as a waiter as long as possible!).
     - Place rooks and non-trapping pawns while both sides still have mobile waiters.
     - Execute trapping pawns / final PxN / final knight jump LAST, in exact causal order,
       so the last mover (`not target.turn`) makes the final move (or finishes with exact turn)!
"""
import sys
import time
from pathlib import Path
from collections import deque, Counter
import chess as c

assert __debug__

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_seeds as vs

IN_FILE = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16/i_postd_small.txt')
OUT_CERT = Path('/Users/computer/checkmate-work/tracks/t07_30p_14to16/i_postd_small_599.cert')

def find_knight_path(board, src, dst, avoid=set(), allow_final_check=False):
    if src == dst:
        return []
    col = board.color_at(src)
    if col is None or board.piece_type_at(src) != c.KNIGHT:
        return None
    opp_king = board.king(not col)
    occ = board.occupied & ~(1 << src)
    q = deque([(src, [])])
    seen = {src}
    while q:
        u, path = q.popleft()
        for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
            if v in seen or (occ >> v & 1):
                continue
            if v != dst and v in avoid:
                continue
            if not (allow_final_check and v == dst) and (c.BB_KNIGHT_ATTACKS[opp_king] >> v & 1):
                continue
            np = path + [c.Move(u, v)]
            if v == dst:
                return np
            seen.add(v)
            q.append((v, np))
    return None

def parse_pawn_plan(seed_board, target_board):
    pawn_pushes = []
    pxn_cap = None
    for col in (c.WHITE, c.BLACK):
        sp = set(seed_board.pieces(c.PAWN, col))
        tp = set(target_board.pieces(c.PAWN, col))
        removed = sorted(sp - tp)
        added = sorted(tp - sp)
        rem_f = {sq % 8: sq for sq in removed}
        add_f = {}
        for sq in added:
            add_f.setdefault(sq % 8, []).append(sq)
        for f, rsq in list(rem_f.items()):
            if f in add_f:
                if len(add_f[f]) == 1:
                    pawn_pushes.append((col, rsq, add_f[f][0]))
                    del add_f[f]; del rem_f[f]
                elif len(add_f[f]) == 2:
                    s_list = sorted(add_f[f])
                    straight_dst = s_list[-1] if col == c.WHITE else s_list[0]
                    cap_dst = s_list[0] if col == c.WHITE else s_list[-1]
                    pawn_pushes.append((col, rsq, straight_dst))
                    add_f[f] = [cap_dst]; del rem_f[f]
        unmatched_rem = list(rem_f.values())
        unmatched_add = [x for lst in add_f.values() for x in lst]
        if unmatched_rem or unmatched_add:
            assert len(unmatched_rem) == 1 and len(unmatched_add) == 1
            pxn_cap = (col, unmatched_rem[0], unmatched_add[0])
    return pawn_pushes, pxn_cap

def will_be_trapped(sq, col, target_board):
    pawns_and_fixed = target_board.pawns | target_board.bishops | target_board.queens | target_board.kings
    chk_sqs = c.BB_KNIGHT_ATTACKS[target_board.king(not col)]
    exits = c.BB_KNIGHT_ATTACKS[sq] & ~pawns_and_fixed & ~chk_sqs
    return exits == 0

class Scheduler:
    """Builds a legal chess game by maintaining TWO queues of remaining actions (White & Black)
    with explicit causal preconditions! Whenever it is `turn`'s move:
      - If `turn` has a ready action whose preconditions are satisfied and is legal, execute it!
      - Otherwise execute a safe reversible waiting move (preferring a piece with no remaining
        blocking dependencies, or returning a pending shuttle)!
    This naturally interleaves White & Black moves without EVER starving either side of waiters!
    """
    def __init__(self, board, res_rights):
        self.b = board.copy(stack=False)
        self.res_rights = res_rights
        self.moves = []
        self.pending = {}  # col -> (orig, cur)

    def push(self, m):
        assert self.b.is_legal(m)
        self.b.push(m)
        assert (self.b.castling_rights & self.res_rights) == self.res_rights
        self.moves.append(m.uci())

def build_interleaved(seed_board, target_board, res_rights, is_pxn=False, parity_gadget=None, first_cap_sq=None, variant=0):
    """Build a legal move sequence from `seed_board` to `target_board` using a clean
    dependency-driven interleaved scheduler!"""
    b = seed_board.copy(stack=False)
    moves = []
    pawn_pushes, pxn_cap = parse_pawn_plan(seed_board, target_board)

    # Identify rook target moves (col, corner, dst)
    rook_targets = {}
    for col, corners in [(c.WHITE, (c.A1, c.H1)), (c.BLACK, (c.A8, c.H8))]:
        tr = set(target_board.pieces(c.ROOK, col))
        for hc in corners:
            if not seed_board.piece_at(hc): continue
            if hc in tr: rook_targets[(col, hc)] = hc
            elif (hc ^ 1) in tr: rook_targets[(col, hc)] = hc ^ 1
            elif (hc ^ 8) in tr: rook_targets[(col, hc)] = hc ^ 8
            else: assert False

    t_knights = {
        c.WHITE: sorted(target_board.pieces(c.KNIGHT, c.WHITE)),
        c.BLACK: sorted(target_board.pieces(c.KNIGHT, c.BLACK)),
    }

    # Pre-check: instead of ad-hoc sequential phases, construct an ordered task list PER COLOR
    # plus a shared dependency graph, and run a simple beam / greedy legal step scheduler!
    # Even simpler and 100% rock-solid:
    # Separate EVERY target into clean independent macro-steps:
    #   - Every non-trapped knight, every rook move, every pawn push, every parity gadget,
    #     first capture (Nxd1/Nxf1), and second capture (PxN)!
    # Notice: during the game, the ONLY time a side has ZERO reversible waits is when:
    #   (a) All its knights are already in trapped squares AND
    #   (b) All its unreserved rooks are trapped (blocked by an enemy/own knight on corner or pawn home)!
    # Therefore, if we simply execute ALL moves in this order:
    #   STAGE A (Both sides mobile — lots of waiters!):
    #     1. `c3_Q` gadget (if active): c2-c3, Qd1-c2-b3-d1.
    #     2. Capture 1 (`Nxd1` or `Nxf1`), then move that knight to center.
    #     3. Evacuate all knights off back rank (`b1,g1,b8,g8`) to center.
    #     4. Move rooks going to knight-squares (`hc -> hc^1`).
    #     5. Execute any `b6_B / c6_Q / g6_B / g3_B` gadget:
    #        WAIT: if `b6_B` traps a knight on `a8`, put THAT knight on `a8` FIRST (Step 4.5)!
    #        If `g6_B` traps a knight on `h8` or `g8`, put THAT knight on `h8/g8` FIRST!
    #        If `g3_B` traps a knight on `h1` or `g1`, put THAT knight on `h1/g1` FIRST!
    #   STAGE B (Simultaneous placement with smart waiter-preservation!):
    #     Use a single event loop! Maintain:
    #       - `todo_pawns`: list of `(col, cur_sq, dst_sq, split_flag)`
    #       - `todo_rooks`: list of `(col, cur_sq, dst_sq)`
    #       - `todo_knights`: target squares for each color (mapped dynamically to current knights!)
    #       - `todo_pxn`: `(pcol, pfrom, pto)` (requires victim knight staged at `pto`, which might give check!)
    #     On EACH ply (`turn = b.turn`), pick a LEGAL move for `turn` that makes progress WITHOUT
    #     deadlocking `not turn`, or if no progress move is ready for `turn`, play a legal wait!

    # Wait: let's implement that EXACT dependency-aware event loop! It's ~100 lines and handles EVERY edge case!
    # Track pawn states: map (col, file) -> (cur_sq, target_sq, is_pxn_pawn, pxn_dst, need_split)
    p_state = {}
    split_assigned = False
    for pcol, fsq, tsq in pawn_pushes:
        ns = False
        if parity_gadget == 'split_double' and abs(tsq - fsq) == 16 and not split_assigned:
            ns = True; split_assigned = True
        p_state[(pcol, fsq % 8)] = [fsq, tsq, False, None, ns]
    if pxn_cap is not None:
        pcol, fsq, tsq = pxn_cap
        # Target before capture is rank directly diagonally behind tsq!
        pre_cap_sq = (tsq - 8 if pcol == c.WHITE else tsq + 8) - (tsq % 8 - fsq % 8)
        p_state[(pcol, fsq % 8)] = [fsq, pre_cap_sq, True, tsq, False]

    # Track gadget state!
    # Each gadget is a sequence of moves for a specific color, with preconditions!
    gadget_seq = []
    gadget_col = None
    gadget_done = False
    if parity_gadget == 'c3_Q':
        gadget_col = c.WHITE; gadget_seq = ['c2c3', 'd1c2', 'c2b3', 'b3d1']
    elif parity_gadget == 'b6_B':
        gadget_col = c.BLACK; gadget_seq = ['b7b6', 'c8b7', 'b7a6', 'a6c8']
    elif parity_gadget == 'c6_Q':
        gadget_col = c.BLACK; gadget_seq = ['c7c6', 'd8c7', 'c7b6', 'b6d8']
    elif parity_gadget == 'g6_B':
        gadget_col = c.BLACK; gadget_seq = ['g7g6', 'f8g7', 'g7h6', 'h6f8']
    elif parity_gadget == 'g3_B':
        gadget_col = c.WHITE; gadget_seq = ['g2g3', 'f1g2', 'g2h3', 'h3f1']
    else:
        gadget_done = True
    gadget_idx = 0

    first_cap_done = (first_cap_sq is None)
    pxn_done = (pxn_cap is None)

    # Which target knight squares are blocked by which pawn destinations?
    # A pawn landing on `psq` blocks knight `kt` (of color `kcol`) iff `psq` is a knight jump from `kt`
    # AND `kt` will be trapped once all pawns finish!
    trapped_by_pawn = {}  # pawn_dest_sq -> list of (kcol, kt) that MUST be placed BEFORE pawn lands on pawn_dest_sq!
    for kcol in (c.WHITE, c.BLACK):
        for kt in t_knights[kcol]:
            if will_be_trapped(kt, kcol, target_board):
                for pcol, fsq, tsq in pawn_pushes:
                    if c.BB_KNIGHT_ATTACKS[kt] >> tsq & 1:
                        trapped_by_pawn.setdefault(tsq, []).append((kcol, kt))
                    # Also if double push passes through mid square
                    if abs(tsq - fsq) == 16:
                        mid = (tsq + fsq) // 2
                        if c.BB_KNIGHT_ATTACKS[kt] >> mid & 1:
                            trapped_by_pawn.setdefault(mid, []).append((kcol, kt))
                if pxn_cap and (c.BB_KNIGHT_ATTACKS[kt] >> pxn_cap[2] & 1):
                    trapped_by_pawn.setdefault(pxn_cap[2], []).append((kcol, kt))

    # Also which squares must remain FREE for gadget_seq?
    gadget_clear = {'b6_B': {c.A6}, 'c6_Q': {c.B6}, 'g6_B': {c.H6}, 'g3_B': {c.H3}}.get(parity_gadget, set())

    # Helper: check if rook on `cur` has reached its target
    rook_cur = {}
    for (col, hc), dst in rook_targets.items():
        rook_cur[(col, hc)] = hc

    # Helper: compute exact knight assignment (map each current knight -> goal square or 'SAC' for PxN victim or 'CAP1')
    # Maintain explicit identity of each knight on the board!
    # Wait: even simpler, at any point we know which target knight squares `t_knights[col]` are ALREADY occupied by a knight of `col`!
    def placed_knights(col):
        cur = set(b.pieces(c.KNIGHT, col))
        return cur & set(t_knights[col])

    def knights_ready_for_pawn_sq(psq):
        for kcol, kt in trapped_by_pawn.get(psq, []):
            if b.piece_at(kt) != c.Piece(c.KNIGHT, kcol):
                return False
        return True

    def all_other_side_done(other_col):
        """Return True if `other_col` has NO remaining moves needed (or only its very last move!)."""
        if not first_cap_done and other_col == c.BLACK: return False
        if not gadget_done and other_col == gadget_col: return False
        for (col, f), st in p_state.items():
            if col == other_col:
                if st[0] != st[1]: return False
                if st[2] and not pxn_done: return False
        for (col, hc), dst in rook_targets.items():
            if col == other_col and rook_cur[(col, hc)] != dst: return False
        if set(b.pieces(c.KNIGHT, other_col)) != set(t_knights[other_col]): return False
        return True

    def count_remaining_tasks(col):
        cnt = 0
        if not first_cap_done and col == c.BLACK: cnt += 3
        if not gadget_done and col == gadget_col: cnt += (len(gadget_seq) - gadget_idx)
        for (pcol, f), st in p_state.items():
            if pcol == col:
                if st[0] != st[1]: cnt += 1
                if st[2] and not pxn_done: cnt += 1
        for (rcol, hc), dst in rook_targets.items():
            if rcol == col and rook_cur[(rcol, hc)] != dst: cnt += 1
        # Unplaced knights
        cur_k = set(b.pieces(c.KNIGHT, col))
        tar_k = set(t_knights[col])
        cnt += len(tar_k - cur_k)
        if not pxn_done and pxn_cap[0] != col:
            # Need 1 extra knight to be sacrificed!
            cnt += 1
        return cnt

    # Squares currently locked (knights already on trapped target squares!)
    def locked_set():
        lk = set()
        for col in (c.WHITE, c.BLACK):
            for kt in t_knights[col]:
                if b.piece_at(kt) == c.Piece(c.KNIGHT, col):
                    # Lock it if it's trapped or all pawns are done!
                    if will_be_trapped(kt, col, target_board):
                        lk.add(kt)
        return lk

    def is_safe_move(m, allow_check=False):
        if not b.is_legal(m): return False
        a = b.copy(stack=False); a.push(m)
        if (a.castling_rights & res_rights) != res_rights: return False
        if not allow_check and a.is_check(): return False
        if a.has_legal_en_passant(): return False
        return True

    def try_push(m, allow_check=False):
        if not is_safe_move(m, allow_check=allow_check): return False
        # Update pawn/rook/gadget tracking
        nonlocal first_cap_done, pxn_done, gadget_done, gadget_idx
        pt = b.piece_type_at(m.from_square)
        col = b.turn
        if pt == c.ROOK:
            for (rcol, hc), cur in list(rook_cur.items()):
                if rcol == col and cur == m.from_square:
                    rook_cur[(rcol, hc)] = m.to_square; break
        if pt == c.PAWN:
            f = m.from_square % 8
            if (col, f) in p_state:
                if m.to_square % 8 == f:
                    p_state[(col, f)][0] = m.to_square
                else:
                    assert not pxn_done and m.to_square == pxn_cap[2]
                    pxn_done = True
        if not first_cap_done and m.to_square == first_cap_sq and b.is_capture(m):
            first_cap_done = True
        b.push(m)
        moves.append(m.uci())
        return True

    # Track whether we just staged the PxN victim knight (giving check or ready to be captured IMMEDIATELY!)
    pxn_victim_ready = False

    # Run bounded greedy interleaved loop (max 110 plies -> keeps FIDE halfmove_clock tiny!)
    for step_num in range(110):
        # Check goal!
        if (b.board_fen() == target_board.board_fen()
            and b.turn == target_board.turn
            and (b.castling_rights & res_rights) == res_rights
            and not b.has_legal_en_passant()
            and gadget_done):
            return moves, b.turn

        col = b.turn
        opp = not col
        moved = False

        # Priority 0: If we are IN CHECK (from staging PxN victim on f3/f6!), MUST play PxN immediately!
        if b.is_check():
            assert not pxn_done and col == pxn_cap[0]
            st = p_state[(col, pxn_cap[1] % 8)]
            m = c.Move(st[0], pxn_cap[2])
            if try_push(m):
                pxn_victim_ready = False
                continue
            return None

        # Priority 0b: If pxn_victim_ready and it's capturer's turn, execute PxN immediately!
        if pxn_victim_ready and not pxn_done and col == pxn_cap[0]:
            st = p_state[(col, pxn_cap[1] % 8)]
            if st[0] == st[1]:
                m = c.Move(st[0], pxn_cap[2])
                if try_push(m):
                    pxn_victim_ready = False
                    continue

        # Priority 1: c3_Q gadget MUST run BEFORE Nxd1!
        if not gadget_done and parity_gadget == 'c3_Q' and col == c.WHITE:
            m = c.Move.from_uci(gadget_seq[gadget_idx])
            if try_push(m):
                gadget_idx += 1
                if gadget_idx == len(gadget_seq): gadget_done = True
                continue

        # Priority 1b: Other slider gadgets (b6_B, c6_Q, g6_B, g3_B) once blocking trapped knights are placed!
        if not gadget_done and parity_gadget != 'c3_Q' and col == gadget_col:
            m = c.Move.from_uci(gadget_seq[gadget_idx])
            can_start = True
            if gadget_idx == 0:
                # First move is the pawn push (e.g. b7-b6): require any knight trapped by it to be placed first!
                if not knights_ready_for_pawn_sq(m.to_square):
                    can_start = False
            if can_start and try_push(m):
                gadget_idx += 1
                if gadget_idx == len(gadget_seq): gadget_done = True
                continue

        # Priority 2: First capture (Nxd1 or Nxf1) once c3_Q (if any) is done!
        if not first_cap_done and col == c.BLACK and (parity_gadget != 'c3_Q' or gadget_done):
            # Pick a Black knight to walk to first_cap_sq and capture!
            bk_list = sorted(b.pieces(c.KNIGHT, c.BLACK))
            if variant % 2 == 1: bk_list.reverse()
            for bksq in bk_list:
                if c.BB_KNIGHT_ATTACKS[bksq] >> first_cap_sq & 1:
                    if try_push(c.Move(bksq, first_cap_sq)):
                        moved = True; break
                else:
                    # Step 1 move closer to an attack square of first_cap_sq
                    best_step = None
                    best_len = 99
                    for adj in c.scan_forward(c.BB_KNIGHT_ATTACKS[first_cap_sq]):
                        if not b.piece_at(adj) and not (c.BB_KNIGHT_ATTACKS[b.king(c.WHITE)] >> adj & 1):
                            p = find_knight_path(b, bksq, adj)
                            if p and len(p) < best_len:
                                best_len = len(p); best_step = p[0]
                    if best_step and try_push(best_step):
                        moved = True; break
            if moved: continue

        # Helper: check if making move `m` would starve `col` of ALL future waiters while `opp` STILL has >1 task!
        def would_starve_self(m):
            if count_remaining_tasks(opp) <= 1 and (pxn_done or pxn_cap[0] == col):
                return False
            # Simulate m and check if `col` still has at least 1 reversible quiet move (knight or unreserved rook)!
            a = b.copy(stack=False); a.push(m)
            a.turn = col
            for ptype in (c.KNIGHT, c.ROOK):
                for sq in a.pieces(ptype, col):
                    if ptype == c.KNIGHT and will_be_trapped(sq, col, target_board) and sq in t_knights[col]:
                        # Don't count a knight that's already on a final trapped square (we don't want to move it off!)
                        pass
                    for nm in a.generate_legal_moves(from_mask=1 << sq):
                        if a.is_capture(nm): continue
                        a2 = a.copy(stack=False); a2.push(nm)
                        if not a2.is_check() and (a2.castling_rights & res_rights) == res_rights:
                            # Make sure nm isn't moving a knight OFF a square that is ALREADY locked after its blocking pawn pushed!
                            return False
            return True

        # Helper: check if move `m` would block `opp`'s ONLY remaining mobile rook/knight while `opp` still needs waiters!
        def would_starve_opp(m):
            if count_remaining_tasks(col) <= 1:
                return False
            a = b.copy(stack=False); a.push(m)
            # Check if `opp` still has at least 1 legal non-capturing right-preserving move!
            for nm in a.legal_moves:
                if a.is_capture(nm): continue
                a2 = a.copy(stack=False); a2.push(nm)
                if not a2.is_check() and (a2.castling_rights & res_rights) == res_rights:
                    return False
            return True

        # Priority 3: Move rooks to their target squares (especially hc -> hc^1 which frees corners for knights!)
        for (rcol, hc), dst in rook_targets.items():
            if rcol != col: continue
            cur = rook_cur[(rcol, hc)]
            if cur == dst: continue
            # Note: to go to hc^8, pawn must have vacated hc^8! To go to hc^1, knight must have vacated hc^1!
            m = c.Move(cur, dst)
            if cur != hc and dst != hc and not b.is_legal(m):
                m = c.Move(cur, hc)  # return to corner first!
            if is_safe_move(m) and not would_starve_opp(m):
                if try_push(m):
                    moved = True; break
        if moved: continue

        # Priority 4: Move knights!
        # Match current knights of `col` to needed goals:
        #   - Any target square in `t_knights[col]` not yet occupied by a knight of `col`
        #   - If `not pxn_done and col != pxn_cap[0]`: one extra knight is the PxN VICTIM (needs to reach `pxn_cap[2]` once `pxn_cap` pawn is in position & all other tasks almost done!)
        cur_ks = sorted(b.pieces(c.KNIGHT, col))
        tar_ks = list(t_knights[col])
        unplaced_tar = [t for t in tar_ks if t not in cur_ks]
        extra_ks = [k for k in cur_ks if k not in tar_ks]

        # Sub-priority 4a: Evacuate any knight sitting on a rook's target square or pawn's path or gadget_clear!
        obstruction_sqs = set()
        for (rcol, hc), dst in rook_targets.items():
            if rook_cur[(rcol, hc)] != dst: obstruction_sqs.add(dst)
        for (pcol, f), st in p_state.items():
            if st[0] != st[1]:
                step = 8 if pcol == c.WHITE else -8
                sq = st[0] + step
                while True:
                    obstruction_sqs.add(sq)
                    if sq == st[1]: break
                    sq += step
        if not gadget_done:
            obstruction_sqs |= gadget_clear
            for u in gadget_seq[gadget_idx:]:
                obstruction_sqs.add(c.parse_square(u[2:4]))

        # Sort unplaced_tar:
        #   1) Knights trapped by pawns (so pawns can push ASAP!), EXCEPT wait if placing it into `a1/h1/a8/h8` would starve opp or self!
        #   2) Free targets (fewest exits first, e.g. `a2` before `b4`!)
        pawns_fixed = target_board.pawns | target_board.bishops | target_board.queens | target_board.kings
        chk_col = c.BB_KNIGHT_ATTACKS[target_board.king(opp)]
        unplaced_tar.sort(key=lambda sq: (
            0 if will_be_trapped(sq, col, target_board) else 1,
            (c.BB_KNIGHT_ATTACKS[sq] & ~pawns_fixed & ~chk_col).bit_count()
        ))

        if extra_ks and unplaced_tar:
            # Try to advance an `extra_k` one step toward an `unplaced_tar`!
            # Avoid stepping onto already-placed target squares (locked_k)
            locked_k = set(cur_ks) & set(tar_ks)
            best_m = None
            best_score = (999, 999)
            for ksrc in extra_ks:
                for kdst in unplaced_tar:
                    # Wait: don't jump onto a corner occupied by a rook yet
                    if b.piece_at(kdst): continue
                    p = find_knight_path(b, ksrc, kdst, avoid=locked_k)
                    if not p: continue
                    step_m = p[0]
                    # If this is the FINAL landing onto a trapped square, check starvation!
                    if len(p) == 1 and will_be_trapped(kdst, col, target_board):
                        if would_starve_self(step_m) or would_starve_opp(step_m):
                            continue
                    if is_safe_move(step_m):
                        sc = (0 if will_be_trapped(kdst, col, target_board) else 1, len(p))
                        if sc < best_score:
                            best_score = sc; best_m = step_m
            if best_m and try_push(best_m):
                continue

        # Sub-priority 4b: Evacuate an extra_k sitting on an obstruction square!
        for ksrc in extra_ks:
            if ksrc in obstruction_sqs:
                for nm in b.generate_legal_moves(from_mask=1 << ksrc):
                    if b.is_capture(nm) or nm.to_square in obstruction_sqs: continue
                    if is_safe_move(nm) and try_push(nm):
                        moved = True; break
                if moved: break
        if moved: continue

        # Priority 5: Push ready pawns!
        for (pcol, f), st in p_state.items():
            if pcol != col or st[0] == st[1]: continue
            cur_sq, dst_sq, is_p, p_dst, need_split = st
            # Don't push the gadget pawn outside the gadget!
            if not gadget_done and gadget_idx == 0 and c.parse_square(gadget_seq[0][:2]) == cur_sq:
                continue
            step = 8 if col == c.WHITE else -8
            dist = abs(dst_sq - cur_sq)
            if dist == 16 and not need_split:
                cand_m = c.Move(cur_sq, dst_sq)
                check_sqs = [cur_sq + step, dst_sq]
            else:
                cand_m = c.Move(cur_sq, cur_sq + step)
                check_sqs = [cur_sq + step]
            # Check gadget_clear and trapped_by_pawn preconditions!
            if not gadget_done and any(sq in gadget_clear for sq in check_sqs):
                continue
            if not all(knights_ready_for_pawn_sq(sq) for sq in check_sqs):
                continue
            if is_safe_move(cand_m) and not would_starve_self(cand_m) and not would_starve_opp(cand_m):
                if try_push(cand_m):
                    moved = True; break
        if moved: continue

        # Priority 6: Stage the PxN victim knight onto `pxn_cap[2]`!
        if not pxn_done and col != pxn_cap[0] and extra_ks and not unplaced_tar:
            # Make sure capturing pawn is in pre-capture square, AND all other tasks for capturer (except PxN) are ready (or capturer still has moves!)
            cap_col = pxn_cap[0]
            cap_st = p_state[(cap_col, pxn_cap[1] % 8)]
            pto = pxn_cap[2]
            if cap_st[0] == cap_st[1] and knights_ready_for_pawn_sq(pto):
                # Check if ALL other non-pxn moves are done OR capturer doesn't starve after PxN!
                # Actually, only jump to `pto` (especially if `pto` gives check!) when ready:
                # If `pto` doesn't give check, wait if `pto` traps capturer? No, check `would_starve` after `pto + PxN`!
                vsrc = extra_ks[0]
                locked_k = set(cur_ks) & set(tar_ks)
                if vsrc == pto:
                    pxn_victim_ready = True
                else:
                    p = find_knight_path(b, vsrc, pto, avoid=locked_k, allow_final_check=True)
                    if p:
                        step_m = p[0]
                        is_final_jump = (len(p) == 1)
                        # If final jump into `pto`, make sure if `pxn` would starve `cap_col`, `col` has 0 other moves left!
                        can_jump = True
                        if is_final_jump:
                            # Test playing step_m followed by PxN!
                            if not is_safe_move(step_m, allow_check=True): can_jump = False
                            else:
                                a1 = b.copy(stack=False); a1.push(step_m)
                                cap_m = c.Move(cap_st[0], pto)
                                if not a1.is_legal(cap_m): can_jump = False
                                else:
                                    # If this is almost the end, or col has 0 tasks after this, GO!
                                    if count_remaining_tasks(col) > 1:
                                        # Only delay if col still has rooks/pawns/gadget left!
                                        other_col_tasks = False
                                        if not gadget_done and gadget_col == col: other_col_tasks = True
                                        for (pc, pf), pst in p_state.items():
                                            if pc == col and pst[0] != pst[1]: other_col_tasks = True
                                        for (rc, hc), rdst in rook_targets.items():
                                            if rc == col and rook_cur[(rc, hc)] != rdst: other_col_tasks = True
                                        if other_col_tasks: can_jump = False
                        if can_jump and try_push(step_m, allow_check=is_final_jump):
                            if is_final_jump: pxn_victim_ready = True
                            continue

        # Priority 7: Play a safe reversible waiting move for `col`!
        # Prefer moving an extra_k (not yet at target), then a free (non-trapped) knight, then an unreserved rook!
        wait_cands = []
        for ksrc in extra_ks:
            for nm in b.generate_legal_moves(from_mask=1 << ksrc):
                if b.is_capture(nm): continue
                if is_safe_move(nm):
                    # Prefer staying near center and not on obstruction_sqs
                    sc = (1 if nm.to_square in obstruction_sqs else 0, abs(nm.to_square // 8 - 3.5) + abs(nm.to_square % 8 - 3.5))
                    wait_cands.append((0, sc, nm))
        # Also unreserved rook that is NOT blocked and NOT needed elsewhere (or can toggle back and forth!)
        for (rcol, hc), dst in rook_targets.items():
            if rcol != col: continue
            cur = rook_cur[(rcol, hc)]
            for nm in b.generate_legal_moves(from_mask=1 << cur):
                if b.is_capture(nm): continue
                if is_safe_move(nm):
                    wait_cands.append((1, (0 if nm.to_square == dst else 1, 0), nm))
        # Also any knight (even on target!) that is NOT trapped and can step out and back!
        for ksrc in cur_ks:
            if ksrc in extra_ks: continue
            if will_be_trapped(ksrc, col, target_board): continue
            for nm in b.generate_legal_moves(from_mask=1 << ksrc):
                if b.is_capture(nm): continue
                if is_safe_move(nm):
                    wait_cands.append((2, (1 if nm.to_square in obstruction_sqs else 0, 0), nm))
        # Also if a trapped knight hasn't been trapped YET (its blocking pawn hasn't moved!), it can temporarily step out!
        for ksrc in cur_ks:
            if ksrc in extra_ks or not will_be_trapped(ksrc, col, target_board): continue
            for nm in b.generate_legal_moves(from_mask=1 << ksrc):
                if b.is_capture(nm): continue
                if is_safe_move(nm):
                    wait_cands.append((3, (0, 0), nm))

        if wait_cands:
            wait_cands.sort(key=lambda x: (x[0], x[1], x[2].uci()))
            # Avoid immediate 2-fold ping-pong with previous move if another wait exists, unless needed!
            pick = wait_cands[variant % min(len(wait_cands), 3)][2] if len(wait_cands) > 1 and step_num % 7 == 0 else wait_cands[0][2]
            if try_push(pick):
                continue

        # Last resort: relax starvation guard on Priority 4/5/6 (we are at the very last 1-2 moves!)
        for ksrc in extra_ks:
            for kdst in unplaced_tar:
                if b.piece_at(kdst): continue
                p = find_knight_path(b, ksrc, kdst, avoid=set(cur_ks) & set(tar_ks))
                if p and try_push(p[0]):
                    moved = True; break
            if moved: break
        if moved: continue
        for (pcol, f), st in p_state.items():
            if pcol != col or st[0] == st[1]: continue
            cur_sq, dst_sq, is_p, p_dst, need_split = st
            step = 8 if col == c.WHITE else -8
            cand_m = c.Move(cur_sq, dst_sq) if (abs(dst_sq - cur_sq) == 16 and not need_split) else c.Move(cur_sq, cur_sq + step)
            if all(knights_ready_for_pawn_sq(sq) for sq in ([cur_sq + step, dst_sq] if abs(dst_sq - cur_sq) == 16 and not need_split else [cur_sq + step])):
                if try_push(cand_m): moved = True; break
        if moved: continue
        return None

    return None

def strip_loops(starter, moves):
    """Delete any cycle between identical (board_fen, turn, castling_rights, ep) states.
    Strictly preserves legality, start, end, and eliminates all repetitions!"""
    b = c.Board(); b.turn = starter
    def state_k(q):
        return (q.board_fen(), q.turn, q.castling_rights, q.ep_square if q.has_legal_en_passant() else None)
    states = [state_k(b)]
    kept = []
    pos_idx = {states[0]: 0}
    for u in moves:
        b.push_uci(u)
        sk = state_k(b)
        if sk in pos_idx:
            # Excise loop back to pos_idx[sk]!
            cut = pos_idx[sk]
            for old_s in states[cut + 1:]:
                pos_idx.pop(old_s, None)
            states = states[:cut + 1]
            kept = kept[:cut]
        else:
            pos_idx[sk] = len(states)
            states.append(sk)
            kept.append(u)
    return kept

def verify_game(starter, moves, target_board, res_rights):
    b = c.Board()
    b.turn = starter
    max_hm = 0
    for u in moves:
        m = c.Move.from_uci(u)
        assert b.is_legal(m), f"Illegal {u} in {b.fen()}"
        b.push(m)
        assert not b.is_seventyfive_moves()
        assert not b.is_fivefold_repetition()
        max_hm = max(max_hm, b.halfmove_clock)
    assert b.board_fen() == target_board.board_fen()
    assert b.turn == target_board.turn
    assert (b.castling_rights & res_rights) == res_rights
    assert not b.has_legal_en_passant()
    return max_hm

def main():
    t0 = time.time()
    single = vs.load_all_single_removals()
    double_seeds = {}
    home_occ = set(range(0, 16)) | set(range(48, 64))
    forbidden_u = home_occ | {c.D3, c.F3}
    def knight_roundtrip(start_sq, target_sq, forbidden):
        q = deque([(start_sq, [start_sq])]); seen = {start_sq}
        while q:
            u, path = q.popleft()
            if u == target_sq:
                full = path + list(reversed(path[:-1]))
                return [c.square_name(full[i]) + c.square_name(full[i+1]) for i in range(len(full)-1)]
            for v in c.scan_forward(c.BB_KNIGHT_ATTACKS[u]):
                if v in seen or (v != target_sq and v in forbidden): continue
                seen.add(v); q.append((v, path + [v]))
        raise RuntimeError()

    def get_double_seed(first_sq, vsq):
        if (first_sq, vsq) in double_seeds: return double_seeds[(first_sq, vsq)]
        bk = c.G8 if vsq != c.G8 else c.B8
        wk = c.G1 if vsq != c.G1 else c.B1
        for ws in c.scan_forward(c.BB_KNIGHT_ATTACKS[wk]):
            if ws in home_occ or ws in {c.D6, c.F6}: continue
            try: u_trip = knight_roundtrip(bk, first_sq, forbidden_u | {ws})
            except RuntimeError: continue
            k = len(u_trip)
            w_sh = [c.square_name(wk) + c.square_name(ws), c.square_name(ws) + c.square_name(wk)] * (k // 2)
            built = {}; ok = True
            for st in (False, True):
                for et in (False, True):
                    pre, _, _ = single[(vsq, st, et)]
                    suf = vs.interleave(et, w_sh, u_trip)
                    try: b, _ = vs.replay_full(st, pre + suf)
                    except AssertionError: ok = False; break
                    built[(st, et)] = (pre + suf, b)
                if not ok: break
            if ok:
                double_seeds[(first_sq, vsq)] = built
                return built
        raise RuntimeError()

    lines = IN_FILE.read_text().splitlines()
    stats = Counter()
    misses = []
    certs = []
    max_hm_global = 0

    for line in lines:
        fen, meta, _ = line.split(' | ')
        src, tag, d_str, det, mv = meta.split()
        d = int(d_str)
        target = c.Board(fen + ' 0 1')
        res_rights = target.castling_rights
        first_sq = c.D1 if tag[0] == 'Q' else c.F1

        if det in ('NxR', 'NxP'):
            vsq = None
            if det == 'NxR':
                for rcol, corners in [(c.WHITE, (c.A1, c.H1)), (c.BLACK, (c.A8, c.H8))]:
                    if len(target.pieces(c.ROOK, rcol)) == 1:
                        rem_r = next(iter(target.pieces(c.ROOK, rcol)))
                        vsq = corners[1] if rem_r % 8 < 4 else corners[0]
            else:
                for pcol in (c.WHITE, c.BLACK):
                    for f in range(8):
                        if not any(target.piece_at(r*8+f) == c.Piece(c.PAWN, pcol) for r in range(1, 7)):
                            vsq = (8 if pcol == c.WHITE else 48) + f; break
            dseed = get_double_seed(first_sq, vsq)
            solved = False
            for init_turn in (c.WHITE, c.BLACK):
                if solved: break
                for var in range(4):
                    _, sb = dseed[(True, init_turn)]
                    out = build_interleaved(sb.copy(stack=False), target, res_rights, is_pxn=False, variant=var)
                    if out is not None and out[1] == target.turn:
                        g0 = strip_loops(False, dseed[(False, init_turn)][0] + out[0])
                        g1 = strip_loops(True, dseed[(True, init_turn)][0] + out[0])
                        max_hm_global = max(max_hm_global, verify_game(False, g0, target, res_rights), verify_game(True, g1, target, res_rights))
                        certs.append((fen, tag, det, g0, g1))
                        stats[('SOLVED', det)] += 1
                        solved = True; break
            if not solved:
                stats[('MISS', det)] += 1; misses.append(line)
        else:
            gadget_map = {18: 'c3_Q', 22: 'g3_B', 24: 'split_double', 29: 'split_double', 31: 'split_double', 41: 'b6_B', 42: 'c6_Q', 46: 'g6_B'}
            gad = gadget_map[d]
            found = {}
            for gopt in (None, gad):
                for st in (False, True):
                    if st in found: continue
                    for var in range(4):
                        sb = c.Board(); sb.turn = st
                        out = build_interleaved(sb, target, res_rights, is_pxn=True, parity_gadget=gopt, first_cap_sq=first_sq, variant=var)
                        if out is not None and out[1] == target.turn:
                            cleaned = strip_loops(st, out[0])
                            max_hm_global = max(max_hm_global, verify_game(st, cleaned, target, res_rights))
                            found[st] = cleaned; break
            if len(found) == 2:
                certs.append((fen, tag, det, found[False], found[True]))
                stats[('SOLVED', det)] += 1
            else:
                stats[('MISS', det, d, len(found))] += 1
                misses.append((line, list(found.keys())))

    dt = time.time() - t0
    print(f"Finished 599 small targets in {dt:.1f}s")
    print("Stats:", dict(sorted(stats.items())))
    print(f"Total solved: {len(certs)} / {len(lines)}, max FIDE halfmove_clock: {max_hm_global}")
    if misses:
        print(f"Misses ({len(misses)}):")
        for m in misses[:12]: print(" ", m)
    else:
        with OUT_CERT.open('w') as f:
            for fen, tag, det, g0, g1 in certs:
                f.write(f"{fen} | {tag} {det} | {' '.join(g0)} | {' '.join(g1)}\n")
        print(f"WROTE 100% VERIFIED CERTIFICATE: {OUT_CERT} ({len(certs)} pairs = {len(certs)*2} full games!)")

if __name__ == '__main__':
    main()
