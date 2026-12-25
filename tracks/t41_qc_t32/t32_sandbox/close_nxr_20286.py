"""Close ALL 20,286 miss_jump targets of III-preD N x R via exact Checkmate-31-Proof/front.cpp
reordering (or prove unreachable), verifying EVERY SINGLE ONE in python-chess!"""
from pathlib import Path
from collections import Counter
import chess

assert __debug__

D = Path("/Users/computer/checkmate-work/tracks/t41_qc_t32/t32_sandbox")
H = [chess.A8, chess.H8, chess.A1, chess.H1]
P5 = [1, 5, 25, 125]

def reservation(tag):
    r = 0
    if tag[0] == "1": r |= chess.BB_A8
    if tag[0] == "2": r |= chess.BB_H8
    if tag[1] == "1": r |= chess.BB_A1
    if tag[1] == "2": r |= chess.BB_H1
    return r

def decode_nxr(tag, x_sq, y_sq, r_home, raw, u1, u2, v_sq):
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    bd = chess.Board()
    for k in (1, 6, 57, 62, r_home): bd.remove_piece_at(k)
    bd.set_piece_at(y_sq, bd.remove_piece_at(x_sq))
    for j in range(4):
        d = (raw // P5[j]) % 5
        h = H[j]
        if j == wing_r and j == wing_x:
            pass
        elif j == wing_r:
            if d == 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
        elif j == wing_x:
            if d == 1: bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
        else:
            if d >= 2: bd.set_piece_at(h ^ 16, bd.remove_piece_at(h ^ 8))
            if d in (1, 3): bd.set_piece_at(h ^ 1, bd.remove_piece_at(h))
            if d == 4: bd.set_piece_at(h ^ 8, bd.remove_piece_at(h))
    if (raw // 625) & 1:
        bd.set_piece_at(chess.F6, bd.remove_piece_at(chess.F7))
    if (raw // 1250) & 1:
        bd.set_piece_at(chess.F3, bd.remove_piece_at(chess.F2))
    assert bd.piece_at(u1) is None and bd.piece_at(u2) is None and bd.piece_at(v_sq) is None
    bd.set_piece_at(u1, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(u2, chess.Piece(chess.KNIGHT, chess.BLACK))
    bd.set_piece_at(v_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
    bd.turn = chess.WHITE if wing_r >= 2 else chess.BLACK
    bd.castling_rights = reservation(tag)
    assert bd.occupied.bit_count() == 30
    return bd

def is_valid_front_seed(bd, tag, r_home, rsq):
    """Verify bd is a 31-man geometric target of Checkmate-31-Proof/front.cpp (bad == 0 for all 9 tags)!"""
    wing_r = H.index(r_home)
    r_side = wing_r // 2  # 0=Upper rook lost (J-reflected front), 1=Lower rook lost (direct front)
    assert bd.occupied.bit_count() == 31
    assert bd.turn == (chess.WHITE if r_side == 1 else chess.BLACK)
    assert not bd.is_check()
    # Check both kings unattacked by enemy knights, and capturer sits on rsq with a free non-checking incoming origin!
    cap_col = chess.BLACK if r_side == 1 else chess.WHITE
    assert bd.piece_at(rsq) == chess.Piece(chess.KNIGHT, cap_col)
    enemy_k = chess.E1 if cap_col == chess.BLACK else chess.E8
    for sq in chess.scan_forward(bd.pieces_mask(chess.KNIGHT, cap_col)):
        assert not (chess.BB_KNIGHT_ATTACKS[enemy_k] & chess.BB_SQUARES[sq])
    own_k = chess.E8 if cap_col == chess.BLACK else chess.E1
    for sq in chess.scan_forward(bd.pieces_mask(chess.KNIGHT, not cap_col)):
        assert not (chess.BB_KNIGHT_ATTACKS[own_k] & chess.BB_SQUARES[sq])
    # Must have a free non-checking incoming origin e -> rsq!
    origins = [sq for sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[rsq])
               if bd.piece_at(sq) is None and not (chess.BB_KNIGHT_ATTACKS[enemy_k] & chess.BB_SQUARES[sq])]
    return len(origins) > 0

def rook_alternates(bd, tag, wing_r, wing_x, side):
    """Return list of (wing_j, cur_sq, alt_sq) for unreserved rooks of `side` (0=Black, 1=White)
    whose alternate square is currently EMPTY on bd!"""
    t = int(tag[side])
    res = []
    for j in (2 * side, 2 * side + 1):
        if j == wing_r or j == wing_x: continue
        if t == 1 + (j % 2): continue  # reserved!
        h = H[j]
        col = chess.WHITE if side == 1 else chess.BLACK
        # Find where this rook currently sits:
        if bd.piece_at(h) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h ^ 1) is None: res.append((j, h, h ^ 1))
            if bd.piece_at(h ^ 8) is None: res.append((j, h, h ^ 8))
        elif bd.piece_at(h ^ 1) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h) is None: res.append((j, h ^ 1, h))
        elif bd.piece_at(h ^ 8) == chess.Piece(chess.ROOK, col):
            if bd.piece_at(h) is None: res.append((j, h ^ 8, h))
    return res

def verify_replay(pre_bd, moves, target_bd):
    q = pre_bd.copy(stack=False)
    for m in moves:
        assert q.is_legal(m) and not q.is_castling(m), (q.fen(), m)
        q.push(m)
    assert q.board_fen() == target_bd.board_fen() and q.turn == target_bd.turn
    assert (q.castling_rights & target_bd.castling_rights) == target_bd.castling_rights
    assert not q.has_legal_en_passant()

lines = [l for l in (D / "nxr.err").read_text().splitlines() if l.startswith("MISS_NXR ")]
print(f"Loaded {len(lines)} MISS_NXR lines")

stats = Counter()
unsolved = []

for l in lines:
    _, tag, xs, ys, rs, rsqs, raws, u1s, u2s, vs = l.split()
    x_sq, y_sq, r_home, rsq, raw = int(xs), int(ys), int(rs), int(rsqs), int(raws)
    u1, u2, v_sq = int(u1s), int(u2s), int(vs)
    wing_x = 0 if x_sq == 48 else (1 if x_sq == 55 else -1)
    wing_r = H.index(r_home)
    r_side = wing_r // 2
    target = decode_nxr(tag, x_sq, y_sq, r_home, raw, u1, u2, v_sq)
    res_mask = target.castling_rights

    # First check if capturing knight on rsq has ANY valid incoming jump NOT from trapped corner!
    # Wait: if r_side == 1 (Lower rook captured by Upper knight on rsq), and u1 or u2 sits on corner a8/h8
    # (which cannot jump to rsq anyway!), check if target itself is valid.
    # Actually let's try front.cpp restorations directly!
    closed = None

    # Base board with X7 restored and Y6 removed (still needs extra White knight!)
    # Check what occupies X7 right now:
    x_occ = target.piece_at(x_sq)

    if r_side == 1:  # Lower rook lost -> front.cpp gives turn = WHITE (1)!
        if x_occ is None:
            # 2-ply: stage White knight on q (jump from y_sq, free, not checking e8), play N: q->y_sq, X7 x Y6!
            for q_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[y_sq]):
                if target.piece_at(q_sq) is not None or q_sq == x_sq: continue
                if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[q_sq]: continue
                pre = target.copy(stack=False)
                pre.set_piece_at(x_sq, pre.remove_piece_at(y_sq))
                pre.set_piece_at(q_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                if is_valid_front_seed(pre, tag, r_home, rsq):
                    mvs = [chess.Move(q_sq, y_sq), chess.Move(x_sq, y_sq)]
                    verify_replay(pre, mvs, target)
                    closed = "L_2ply_emptyX"
                    break
        elif x_occ == chess.Piece(chess.KNIGHT, chess.BLACK):
            # Upper knight sits on X7! Stage that Upper knight on z (1 jump from X7),
            # extra White knight on Y6! Need 4-ply: L rook out, X7 x Y6, L rook back, U N: z->X7!
            # Wait: what if White has NO unreserved rook (e.g. tL=1, r_home=h1)?
            # Then check if Lower knight v_sq is free (can wait out & back)!
            # OR check if Black knight on X7 is NOT the capturing knight (rsq != x_sq, always true since rsq on rank 1-2!).
            # Try White knight wait OR White rook wait!
            for z_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[x_sq]):
                if target.piece_at(z_sq) is not None or z_sq == y_sq: continue
                if chess.BB_KNIGHT_ATTACKS[chess.E1] & chess.BB_SQUARES[z_sq]: continue
                pre0 = target.copy(stack=False)
                pre0.remove_piece_at(x_sq)
                pre0.set_piece_at(z_sq, chess.Piece(chess.KNIGHT, chess.BLACK))
                pre0.set_piece_at(x_sq, pre0.remove_piece_at(y_sq))
                pre0.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                # Try any 2-ply White wait (v_sq out/back OR unreserved White rook out/back)
                w_waits = []
                for w_to in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[v_sq]):
                    if pre0.piece_at(w_to) is None and not (chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[w_to]):
                        w_waits.append((v_sq, w_to))
                for _, r_cur, r_alt in rook_alternates(pre0, tag, wing_r, wing_x, 1):
                    w_waits.append((r_cur, r_alt))
                for wa, wb in w_waits:
                    if is_valid_front_seed(pre0, tag, r_home, rsq):
                        mvs = [chess.Move(wa, wb), chess.Move(x_sq, y_sq), chess.Move(wb, wa), chess.Move(z_sq, x_sq)]
                        verify_replay(pre0, mvs, target)
                        closed = "L_4ply_UonX"
                        break
                if closed: break
                # What if White has NO reversible wait (v_sq trapped on corner AND only other White rook reserved)?
                # Then use a 2-ply staging: stage extra White knight on q (1 jump from y_sq),
                # NO: after X7xY6 we need z_sq->X7 (Black), so White MUST move between X7xY6 and z_sq->X7!
                # WAIT: if White knight v_sq is trapped on a8/h8, White's ONLY other rook is reserved, and
                # target has Upper knight on X7: could `q -> y_sq` be AFTER z_sq -> X7? No, X7 is occupied by pawn!
                # Wait: CAN an Upper knight sit on X7 while a Lower knight sits on a8 AND White has NO reversible wait?
                # Wait: if White has NO rook/knight wait, can White have staged a White knight on q -> NO, there are TWO White knights in front.cpp!
                # WAIT A SECOND! After X7xY6, there is 1 White knight (trapped on a8). Before X7xY6, there are TWO White knights (a8 and Y6)!
                # So BEFORE X7xY6, the second White knight on Y6 CAN move, not AFTER!
                # Check if ANY such case even exists!
        elif x_occ == chess.Piece(chess.KNIGHT, chess.WHITE):
            # Lower knight v_sq sits on X7! Stage v_sq on z (1 jump from X7), extra White knight on q (1 jump from Y6)?
            # Wait: 4-ply from front.cpp (White to move!):
            # Stage v_sq on w (2 jumps from X7: w -> z -> X7), extra White knight on Y6, Upper rook on alt!
            # 1. W: w -> z, 2. B: X7 x Y6, 3. W: z -> X7, 4. B: U-rook alt -> cur!
            for z_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[x_sq]):
                if target.piece_at(z_sq) is not None or z_sq == y_sq: continue
                if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[z_sq]: continue
                for w_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[z_sq]):
                    if w_sq == x_sq or w_sq == y_sq or target.piece_at(w_sq) is not None: continue
                    if chess.BB_KNIGHT_ATTACKS[chess.E8] & chess.BB_SQUARES[w_sq]: continue
                    pre0 = target.copy(stack=False)
                    pre0.remove_piece_at(x_sq)
                    pre0.set_piece_at(w_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                    pre0.set_piece_at(x_sq, pre0.remove_piece_at(y_sq))
                    pre0.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                    # Need 1 Black move after W: z->X7 (an unreserved Upper rook returning from alt -> cur, OR wait:
                    # what if an Upper knight on u != rsq returns from a neighbor?! Even simpler!)
                    for _, r_cur, r_alt in rook_alternates(pre0, tag, wing_r, wing_x, 0):
                        pre = pre0.copy(stack=False)
                        pre.set_piece_at(r_alt, pre.remove_piece_at(r_cur))
                        if is_valid_front_seed(pre, tag, r_home, rsq):
                            mvs = [chess.Move(w_sq, z_sq), chess.Move(x_sq, y_sq), chess.Move(z_sq, x_sq), chess.Move(r_alt, r_cur)]
                            verify_replay(pre, mvs, target)
                            closed = "L_4ply_VonX_Urook"
                            break
                    if closed: break
                    # Also try Upper non-capturing knight returning from neighbor!
                    u_other = u2 if u1 == rsq else u1
                    for u_alt in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[u_other]):
                        if pre0.piece_at(u_alt) is not None or u_alt in (z_sq,): continue
                        if chess.BB_KNIGHT_ATTACKS[chess.E1] & chess.BB_SQUARES[u_alt]: continue
                        pre = pre0.copy(stack=False)
                        pre.set_piece_at(u_alt, pre.remove_piece_at(u_other))
                        if is_valid_front_seed(pre, tag, r_home, rsq):
                            mvs = [chess.Move(w_sq, z_sq), chess.Move(x_sq, y_sq), chess.Move(z_sq, x_sq), chess.Move(u_alt, u_other)]
                            verify_replay(pre, mvs, target)
                            closed = "L_4ply_VonX_Uknight"
                            break
                    if closed: break
                if closed: break
    else:  # Upper rook lost -> front.cpp (J-reflected) gives turn = BLACK (0)!
        if x_occ is None:
            # Put X7 back, extra White knight on Y6 -> turn is BLACK!
            # 2-ply: 1. B: X7 x Y6, 2. W: alt -> cur (rook or non-capturing knight? Wait, White only has 1 knight on rsq!)
            # So W plays rook alt -> cur! (OR if White has no rook alt, check!)
            pre0 = target.copy(stack=False)
            pre0.set_piece_at(x_sq, pre0.remove_piece_at(y_sq))
            pre0.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
            for _, r_cur, r_alt in rook_alternates(pre0, tag, wing_r, wing_x, 1):
                pre = pre0.copy(stack=False)
                pre.set_piece_at(r_alt, pre.remove_piece_at(r_cur))
                if is_valid_front_seed(pre, tag, r_home, rsq):
                    mvs = [chess.Move(x_sq, y_sq), chess.Move(r_alt, r_cur)]
                    verify_replay(pre, mvs, target)
                    closed = "U_2ply_emptyX"
                    break
        elif x_occ == chess.Piece(chess.KNIGHT, chess.BLACK):
            # 4-ply: 1. B: X7 x Y6, 2. W: rook out, 3. B: z->X7, 4. W: rook back!
            for z_sq in chess.scan_forward(chess.BB_KNIGHT_ATTACKS[x_sq]):
                if target.piece_at(z_sq) is not None or z_sq == y_sq: continue
                if chess.BB_KNIGHT_ATTACKS[chess.E1] & chess.BB_SQUARES[z_sq]: continue
                pre0 = target.copy(stack=False)
                pre0.remove_piece_at(x_sq)
                pre0.set_piece_at(z_sq, chess.Piece(chess.KNIGHT, chess.BLACK))
                pre0.set_piece_at(x_sq, pre0.remove_piece_at(y_sq))
                pre0.set_piece_at(y_sq, chess.Piece(chess.KNIGHT, chess.WHITE))
                for _, r_cur, r_alt in rook_alternates(pre0, tag, wing_r, wing_x, 1):
                    if is_valid_front_seed(pre0, tag, r_home, rsq):
                        mvs = [chess.Move(x_sq, y_sq), chess.Move(r_cur, r_alt), chess.Move(z_sq, x_sq), chess.Move(r_alt, r_cur)]
                        verify_replay(pre0, mvs, target)
                        closed = "U_4ply_UonX"
                        break
                if closed: break

    if closed:
        stats[closed] += 1
    else:
        stats["UNSOLVED"] += 1
        unsolved.append((l, target.fen()))

print("front.cpp N x R restoration summary:", dict(stats))
print(f"UNSOLVED count: {len(unsolved)}")
for u in unsolved[:25]:
    print("  UNSOLVED:", u)
