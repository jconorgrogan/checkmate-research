# cross_check_python.py
# Independent dual-engine cross-check using python-chess (no -O, assert __debug__)
# verifying our flagship witnesses across Doors 1-5 and Gate-1 U-leaves.

import chess

assert __debug__, "Do not run with -O"

def state_key(b: chess.Board):
    ep = b.ep_square if b.has_legal_en_passant() else None
    return (b.board_fen(), b.turn, b.castling_rights, ep)

def play_from(start_board: chess.Board, ucis, label):
    b = start_board.copy()
    for i, u in enumerate(ucis):
        m = chess.Move.from_uci(u)
        assert m in b.legal_moves, f"Illegal move {u} at ply {i+1} of {label}: {b.fen()}"
        b.push(m)
    return b

def check_pair(name, s0_moves, s0d_moves, expect_mate=False, expect_check=False):
    s0 = chess.Board()
    s0d = s0.mirror()
    assert s0d.board_fen() == s0.board_fen() and s0d.turn == chess.BLACK and s0d.castling_rights == s0.castling_rights
    v1 = play_from(s0, s0_moves, name + " [s0]")
    v2 = play_from(s0d, s0d_moves, name + " [s0^dag]")
    assert state_key(v1) == state_key(v2), f"Mismatch in {name}: {state_key(v1)} vs {state_key(v2)}"
    if expect_mate:
        assert v1.is_checkmate(), f"Expected mate in {name}"
    if expect_check:
        assert v1.is_check(), f"Expected check in {name}"
    print(f"[PY-PASS] {name} ({len(s0_moves)}p vs {len(s0d_moves)}p, cr={v1.castling_xfen()})")

# 1. Door 1D Immediate Checkmate Nxg7# w/ h7xg6 & Bf8 dead (3-move gadget, KQkq)
check_pair(
    "X2b: Immediate Mate Nxg7# w/ h7xg6 (3-move gadget, KQkq)",
    ["b1a3","b8c6","a3c4","c6d4","c4e5","g8f6","e5g6","h7g6","g1f3","f6g8",
     "f3g5","g8f6","g5e6","f6g8","e6f8","g8f6","f8e6","f6g8","e6g5","d4e6",
     "g5f3","e6f8","f3h4","g8f6","h4f5","f6g8","f5g7"],
    ["g7g6","b1a3","b8c6","a3c4","c6d4","c4e5","g8f6","e5g6","h7g6",
     "g1f3","f6g8","f3g5","g8f6","g5e6","f6g8","e6f8","g8f6","f8e6","f6g8",
     "e6g5","d4e6","g5f3","e6f8","f3h4","g8f6","h4f5","f6g8","f5g7"],
    expect_mate=True, expect_check=True
)

# 2. Door 2B Active-EP U-Leaf v_ep -> BOTH 1-ply children (c4xb3 e.p. AND h7-h6) under full KQkq
g_vep = [
    "g1f3","b8c6","f3g5","c6a5","g5e6","a5b3","a2b3","f7e6",
    "b1c3","g8f6","c3a4","f6e4","a4c3","e4d6","c3d5","d6c4",
    "b3c4","e6d5","h2h3","d5c4","b2b4"
]
b_vep = play_from(chess.Board(), g_vep, "v_ep")
assert b_vep.has_legal_en_passant() and b_vep.ep_square == chess.B3 and not b_vep.is_checkmate()
check_pair(
    "X3b_EP (B3): v_ep + c4xb3 e.p. (Pawn-Identity Swap + Bc1 3-cycle, KQkq)",
    g_vep + ["c4b3"],
    ["g8f6","b2b3","f6g8","c1b2","g8f6","b2a3","f6g8","a3c1",
     "g8f6","g1f3","f6e4","f3g5","e4d6","g5e6","d6c4","b3c4",
     "b8c6","b1c3","c6a5","c3d5","a5b3","a2b3","f7e6","c1b2",
     "e6d5","b2c1","d5c4","h2h3","c4b3"]
)
check_pair(
    "X3b_EP (B3): v_ep + h7-h6 non-EP (Split b2-b3 + b3-b4, KQkq)",
    g_vep + ["h7h6"],
    ["g8f6","b2b3","f6g8","b3b4",
     "b8c6","g1f3","c6a5","f3g5","a5b3","g5e6","g8f6","a2b3",
     "f6e4","b1c3","e4d6","c3d5","d6c4","b3c4","f7e6","h2h3",
     "e6d5","c1b2","d5c4","b2c1","h7h6"]
)

# 3. Door 3 Tube-Trapped King -> Rh1-h2-h3-h1 fallback
check_pair(
    "X7a: Tube-Trapped King (P4={e1,f2,f3,f4}) -> Rh1-h2-h3-h1 fallback",
    ["b1c3","b8c6","c3b5","a8b8","g1f3","b8a8","f3h4","g8f6","h4g6","h7g6",
     "b5a3","c6d4","a3c4","d4f5","c4a5","f5g3","h2g3","f6d5","a5b3","d5e3",
     "f2e3","f7f6","b3d4","a8b8","d4f5","g6f5","e1f2"],
    ["b8c6","b1c3","a8b8","c3b5","b8a8","g1f3","g8f6","f3h4","c6d4","h4g6",
     "h7g6","b5a3","d4f5","a3c4","f5g3","h2g3","f6d5","c4a5","d5e3","f2e3",
     "f7f6","a5b3","a8b8","b3d4","b8a8","d4f5","g6f5","e1f2",
     "a8b8","h1h2","b8a8","h2h3","a8b8","h3h1"]
)

# 4. Door 4 O-O dropping cr -> 0 (non-SA-19!) with Nf2 attacking h1
check_pair(
    "X1_CASTLE_OO: O-O dropping cr->0 w/ Nf2 attacking h1 (Evacuated 5-Cycle)",
    ["g1h3","g8f6","b1c3","h8g8","c3b1","g8h8","b1c3","b8a6","c3b1","a8b8","b1c3","b8a8",
     "c3b1","a6b8","b1c3","f6e4","c3b1","e4g3","b1c3","g3f1","f2f3","f1g3","c3b1","g3e4","b1c3","e4f2","e1g1"],
    ["g8f6","g1h3","h8g8","b1c3","g8h8","c3b1","b8a6","b1c3","a8b8","c3b1","b8a8","b1c3",
     "a6b8","c3b1","f6e4","b1c3","e4g3","c3b1","g3f1","f2f3","f1g3","b1c3","g3e4","c3b1","e4f2","b1c3","b8a6","e1g1","a6b8",
     "f1e1","f2g4","g1h1","g4h6","e1g1","h6g4","g1f1","g4f2","h1g1"]
)

# 5. Door 5 X10a_CHK P1's P_kill_g1 -> BOTH 1-ply evasions (cxd6, exd6)
g_pkg1 = [
    "g1f3","g8f6","f3g5","f6h5","b1c3","h5f4","c3b1","f4h3","b1c3","h3g1",
    "g5h3","b8a6","c3b1","a6c5","b1c3","c5e4","c3b5","e4d6","b5d6"
]
b_pkg1 = play_from(chess.Board(), g_pkg1, "P_kill_g1")
assert b_pkg1.is_check() and not b_pkg1.is_checkmate()
assert {m.uci() for m in b_pkg1.legal_moves} == {"c7d6", "e7d6"}
check_pair(
    "X10a_CHK (B3): P_kill_g1 + 10...cxd6",
    g_pkg1 + ["c7d6"],
    ["b8c6","b1c3","c6b4","g1f3","b4d5","c3d5","g8f6","f3d4","f6h5","d4b5","h5f6","b5d6","c7d6",
     "d5c3","f6h5","c3e4","h5f4","e4g5","f4h3","g5f3","h3g1","f3g5","d8c7","g5h3","c7d8"]
)
check_pair(
    "X10a_CHK (B3): P_kill_g1 + 10...exd6",
    g_pkg1 + ["e7d6"],
    ["b8c6","b1c3","c6b4","g1f3","b4d5","c3d5","g8f6","f3d4","f6h5","d4b5","h5f6","b5d6","e7d6",
     "d5c3","f6h5","c3e4","h5f4","e4g5","f4h3","g5f3","h3g1","f3g5","f8e7","g5h3","e7f8"]
)

# 6. X4a Nxd7 (1...d5), X10c Nxf7 (1...f5), X10c Nxf6+ (delete f7-f6), X4b Regime-II c6xd7+
check_pair("X4a: Nxd7 via 1...d5 + Nxd5", ["g1f3","g8f6","f3e5","f6g8","e5d7"],
           ["d7d5","g1h3","g8f6","h3f4","f6g8","f4d5","g8f6","d5b6","f6g8","b6d7"])
check_pair("X10c: Nxf7 via 1...f5 + Nxf5", ["g1f3","g8f6","f3g5","f6g8","g5f7"],
           ["f7f5","g1f3","g8f6","f3d4","f6g8","d4f5","g8f6","f5h6","f6g8","h6f7"])
check_pair("X10c: Checking Nxf6+ via delete f7-f6 + Nxf7", ["g1f3","f7f6","f3g5","g8h6","g5e4","h6g8","e4f6"],
           ["g8h6","g1f3","h6g8","f3g5","g8h6","g5f7","h6g8","f7h6","g8f6","h6g4","f6g8","g4f6"],
           expect_check=True)
check_pair("X4b: Regime-II Checking c6xd7+ (0 knights!)",
           ["b1c3","g8f6","c3a4","f6d5","a4b6","a7b6","g1f3","d5e3","f2e3","b8c6",
            "f3g5","c6a5","g5e4","a5c6","e4c5","c6d4","e3d4","b6c5","d4c5","f7f6","c5c6","h7h6","c6d7"],
           ["g8f6","b1c3","f6d5","c3a4","b8c6","a4b6","a7b6","g1f3","d5e3","f2e3","c6a5","f3g5",
            "a5c6","g5e4","c6d4","e4c5","d7d6","e3d4","b6c5","d4c5","f7f6","c5d6","h7h6","d6d7"],
           expect_check=True)
check_pair("X8c: Unseal h1-corner via f2-f3 (13-ply Unseal 7-Cycle, cr=Qkq)",
           ["g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
            "g3h1","f6e4","b1c3","e4g3","h2g3","b8c6","c3b1","c6b8","f2f3"],
           ["g8f6","g1f3","f6g8","h1g1","g8f6","f3h4","f6g8","h4f5","g8f6","f5g3",
            "f6e4","g3h1","e4g3","h2g3","b8c6","f2f3","c6b8",
            "h1f2","b8c6","g1h1","c6b8","h1h2","b8c6","h2h3","c6b8","h3h1","b8c6","h1g1","c6b8","f2h1"])

# ==============================================================================
# Q2 ROUND-2 REMEDIATION REGRESSION SUITE (ALL 26 WITNESSES: CE-1 THROUGH CE-5c!)
# ==============================================================================
ce1 = "g1f3 g8f6 f3g5 f6h5 b1a3 h5f4 a3c4 f4h3 c4e5 h3g1 g5h3 b8a6 e5c6 a6b8 c6d8 b8a6 d8e6 a6b8 e6f8 b8a6 f8e6 a6b8 e6c5 b8a6 c5a4 a6c5 a4c3 c5e4 c3b5 e4d6 b5d6".split()
b_ce1 = play_from(chess.Board(), ce1, "CE-1 v1")
assert b_ce1.is_check() and not b_ce1.is_checkmate() and {m.uci() for m in b_ce1.legal_moves} == {"e8d8","e8f8","c7d6","e7d6"}

check_pair("Q1 CE-1 Depth-1 reply Ke8-f8", ce1 + ["e8f8"],
           ["g8f6","g1f3","f6h5","f3g5","h5f4","b1a3","f4h3","a3c4","h3g1","g5h3",
            "b8a6","c4e5","a6b8","e5c6","b8a6","c6d8","a6b8","d8e6","b8a6","e6f8",
            "a6c5","f8e6","c5e4","e6c5","e4f6","c5a4","f6d5","a4c3","e8f8","c3d5",
            "f8e8","d5c3","e8f8","c3b5","f8e8","b5d6","e8f8"])
check_pair("Q2 CE-1 Depth-1 reply Ke8-d8", ce1 + ["e8d8"],
           ["g8f6","g1f3","f6h5","f3g5","h5f4","b1a3","f4h3","a3c4","h3g1","g5h3",
            "b8a6","c4e5","a6b8","e5c6","b8a6","c6d8","a6b8","d8e6","b8a6","e6f8",
            "a6c5","f8e6","c5e4","e6c5","e4f6","c5a4","f6d5","a4c3","e8d8","c3d5",
            "d8e8","d5c3","e8d8","c3b5","d8e8","b5d6","e8d8"])
check_pair("Q3 CE-1 Depth-2 w1 + a2-a3 (refutes w1+a2a3 in U)", ce1 + ["c7d6","a2a3"],
           ["g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","c7d6",
            "a2a3","d8c7","b1c3","c7b6","c3e4","b6d8",
            "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
            "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"])
check_pair("Q4 CE-1 Depth-2 w1 + f2-f3 (refutes w1+f2f3 in U)", ce1 + ["c7d6","f2f3"],
           ["g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","c7d6",
            "f2f3","d8c7","b1c3","c7b6","c3e4","b6d8",
            "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
            "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"])
check_pair("Q5 CE-1 Depth-2 w2 (e7xd6) + a2-a3", ce1 + ["e7d6","a2a3"],
           ["g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","e7d6",
            "a2a3","d8e7","b1c3","e7f6","c3e4","f6d8",
            "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
            "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"])
check_pair("Q6 CE-1 Depth-2 w2 (e7xd6) + f2-f3", ce1 + ["e7d6","f2f3"],
           ["g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","e7d6",
            "f2f3","d8e7","b1c3","e7f6","c3e4","f6d8",
            "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
            "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"])
check_pair("Q7 CE-1 Depth-2 w1 + Nh3-g5", ce1 + ["c7d6","h3g5"],
           ["g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","c7d6",
            "b1c3","d8c7","c3e4","c7b6","e4c5","b6d8",
            "c5e6","a6b8","e6d8","b8a6","d8e6","a6b8","e6f8","b8a6","f8e6","a6c5",
            "e6f4","c5e4","f4g6","e4g5","g6f4","g5h3","f4e6","h3g1","e6g5"])
check_pair("Q8 X10a_CHK Nxf6+ (bf8 dead) + g7xf6 + a2-a3",
           ["g1f3","g8f6","f3g5","f6h5","b1a3","h5f4","a3c4","f4h3","c4e5","h3g1",
            "g5h3","b8a6","e5g6","a6b8","g6f8","b8a6","f8g6","a6c5","g6e5","c5e4",
            "e5g4","e4f6","g4f6","g7f6","a2a3"],
           ["b8a6","g1f3","a6c5","f3e5","c5e4","e5g4","e4f6","g4f6","g7f6",
            "a2a3","f8g7","b1c3","g7h6","c3e4","h6f8",
            "e4g5","g8h6","g5e6","h6f5","e6f8","f5d4","f8g6","d4e6","g6f4","e6g5",
            "f4d5","g5h3","d5f4","h3g1","f4h3"])

ce2 = "b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 g1f3 g8f6 f3h4 f6e4 h4g6 h7g6 c3b5 e4g3 b5d4 g3f1 d4f5 f1g3 h2g3 g6f5 a1b1 c6b4 b1a1 b4d5 a1b1 d5f4 g3f4 a8b8 e1g1".split()
check_pair("Q9 CE-2 Door 4 O-O w/ open h-file rh8 (Pre-h7xg6 O-O + Corridor 5-Cycle)", ce2,
           ["g8f6","g1f3","f6e4","b1c3","e4g3","a1b1","g3f1","b1a1","f1g3","f3h4",
            "g3e4","e1g1","b8c6","g1h1","a8b8","f1e1","b8a8","e1g1","a8b8","g1f1","b8a8","h1g1",
            "e4g3","h2g3","c6b4","h4g6","h7g6","c3b5","b4d5","b5d4","d5f4","d4f5","g6f5","g3f4","a8b8","a1b1"])

ce3a = "g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1c3 e4g3 h2g3 b8c6 c3b1 c6e5 b1c3 e5c4 c3b1 c4e3 f2e3".split()
check_pair("Q10 CE-3a (v_{starve-X8c}) Depth-2 unseal (a7-a6 + Nh1-f2)", ce3a + ["a7a6","h1f2"],
           ["g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
            "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6e5","h1g1","e5c4","f4d3","c4e3",
            "f2e3","a7a6","d3f2"])
check_pair("Q11 CE-3a (v_{starve-X8c}) Depth-4 pocket exit (a6, Nc3, f6, Nb1)", ce3a + ["a7a6","b1c3","f7f6","c3b1"],
           ["g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
            "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6e5","h1g1","e5c4","f4d3","c4e3",
            "f2e3","a7a6","d3f2","f7f6","f2h1"])
ce3a_b5 = "g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1c3 e4g3 h2g3 b8c6 c3b5 c6e5 b5a3 e5c4 a3b5 c4e3 f2e3".split()
check_pair("Q12 CE-3a Depth-5 checking-ply-4 exit (a6, a3, f6, Nb5-d6+, c7xd6)", ce3a_b5 + ["a7a6","a2a3","f7f6","b5d6","c7d6"],
           ["g8f6","b1c3","f6g8","c3b5","g8f6","b5d6","c7d6",
            "g1f3","d8c7","h1g1","c7b6","f3h4","b6d8",
            "h4f5","b8c6","f5g3","c6e5","g3h1","e5c4","a2a3","c4e3",
            "f2e3","f6e4","h1f2","a7a6","f2h1","e4g3","h2g3","f7f6"])
ce3b = "b1c3 b8c6 c3a4 c6b8 a4b6 a7b6 g1f3 b8c6 f3e5 c6b8 e5g4 b8c6 g4f6 e7f6".split()
check_pair("Q13 CE-3b X3c check-evasion e7xf6 killing last W knight (Depth 0 B1)", ce3b,
           ["b8c6","g1f3","c6b8","f3e5","b8c6","e5g4","c6b8","g4f6","e7f6",
            "b1c3","f8e7","c3b5","e7d6","b5c3","d6f8","c3a4","b8c6","a4b6","a7b6"])
ce3c = "b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6a5 f3g1 a5c4 b3c4".split()
check_pair("Q14 CE-3c (sealed X6d b3xc4) Depth-2 unseal (a7-a6 + Na1-b3)", ce3c + ["a7a6","a1b3"],
           ["g8f6","b1c3","f6e4","c3b5","e4c5","b5d4","c5b3","a2b3",
            "b8c6","a1a2","c6b8","a2a3","b8c6","a3a1","c6a5","a1b1","a5c4",
            "b3c4","a7a6","d4b3"])
check_pair("Q15 CE-3c (sealed X6d b3xc4) Depth-4 pocket exit (a6, Nf3, f6, Ng1)", ce3c + ["a7a6","g1f3","f7f6","f3g1"],
           ["g8f6","b1c3","f6e4","c3b5","e4c5","b5d4","c5b3","a2b3",
            "b8c6","a1a2","c6b8","a2a3","b8c6","a3a1","c6a5","a1b1","a5c4",
            "b3c4","a7a6","d4b3","f7f6","b3a1"])
check_pair("Q16 Unsealed X6d a2xb3 (WQ=0) killing last B knight (Depth 0 B1)",
           ["b1c3","g8f6","a1b1","f6e4","b1a1","e4g3","h2g3","b8c6","c3b1","c6a5","g1f3","a5b3","a2b3"],
           ["b8c6","g1f3","c6a5","f3g1","a5b3","a2b3",
            "g8f6","a1a2","f6g8","a2a3","g8f6","a3a1","f6e4","g1f3","e4g3","h2g3"])

ce4a = "b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6b4 f3g1 b4a2 g1f3 a2c1".split()
check_pair("Q17 CE-4a X9a on G3-Seal(a1) (Pre-Seal Qd1-c1-b1-d1)", ce4a,
           ["b8c6","b1c3","c6a5","c3a4","a5b3","a4c5","b3c1","g1f3","c1b3",
            "d1c1","b3a5","c1b1","a5c6","b1d1","c6b4","a1b1","g8f6","c5b3","f6e4","b3a1","e4c5",
            "f3g1","c5b3","a2b3","b4a2","g1f3","a2c1"])
ce4b = "g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1c3 e4g3 h2g3 b8c6 c3b1 c6e5 b1c3 e5c4 c3b1 c4e3 b1c3 e3f1".split()
check_pair("Q18 CE-4b X9b on G3-Seal(h1) (Pre-Seal Rh1-g1-f1-h1)", ce4b,
           ["b8c6","g1f3","c6e5","f3h4","e5c4","h4f5","c4e3","b1c3","e3f1",
            "h1g1","f1e3","g1f1","g8f6","f1h1","f6e4","h1g1","e3c4","f5g3","c4e3","g3h1","e4g3",
            "h2g3","e3f1"])
ce4c = "g1f3 b8c6 h1g1 a8b8 f3g5 g8f6 g5f3 f6e4 f3g5 e4g3 g5f3 g3h1 f3g5 c6d4 g5f3 d4f5 f3g5 f5g3 h2g3 b8a8 f2f3".split()
check_pair("Q19 CE-4c X8c w/ BLACK nh1 on h1 (13-ply Conjugated Black-Unseal Cycle)", ce4c,
           ["b8c6","g1f3","a8b8","h1g1","g8f6","f3g5","f6e4","g5f3","e4g3","f3g5","g3h1","g5f3",
            "c6d4","f3g5","d4f5","g5f3","f5g3","h2g3","b8a8","f3g5","a8b8","f2f3","b8a8",
            "b1a3","h1f2","g1h1","f2g4","h1h2","g4e5","h2h3","e5g4","h3h1","g4f2","h1g1","f2h1","a3b1"])

ce5a = "b1c3 g8f6 a1b1 h8g8 b1a1 g8h8 c3a4 f6e4 a4b6 a7b6 g1f3 e4c3 f3g5 c3d1 g5e4 d1e3 f2e3 b8c6 e4c5 c6d4 e3d4 b6c5 a1b1 c5d4 b1a1 d4d3 c2d3".split()
check_pair("Q20 CE-5a X3c Regime II c2xd3 w/ Qd1 dead (Direct Knight Liquidation)", ce5a,
           ["g8f6","b1c3","h8g8","a1b1","g8h8",
            "g1f3","f6e4","f3e5","e4c3","e5c6","c3d1","c6a7","d1f2",
            "a7b5","f2e4","b5d4","e4c5","d4b3","b8a6","b3c5",
            "a6c5","b1a1","c5d3","c2d3"])

ce5b_u = [
    "b1c3","g8f6","c3a4","f6e4","a4b6","a7b6",
    "g1f3","e4c3","f3g5","c3d1","g5f3","d1c3","f3g5","c3e4",
    "g5f3","e4g3","f3g5","g3f1","g5e6","f1e3","f2e3","b8c6",
    "e6g5","h7h6","g5e6","c6d4","e6c5","b6c5","e3d4","c5d4"
]
check_pair("Q21 CE-5b X3b_EP non-EP c2-c4 + f7-f6 (Qd1+Bf1 dead, KQkq, a2/h2 home)", ce5b_u + ["c2c4","f7f6"],
           ["g8f6","c2c3","f6e4","b1a3","e4g3","a3c4","g3f1","c4b6","a7b6",
            "g1f3","f1e3","f3g5","e3d1","g5f3","d1e3","f2e3","b8c6",
            "f3g5","h7h6","g5e6","c6d4","e6c5","b6c5","e3d4","c5d4","c3c4","f7f6"])
check_pair("Q22 CE-5b X3b_EP EP reply c2-c4 + d4xc3 e.p. (Qd1+Bf1 dead, KQkq, a2/h2 home)", ce5b_u + ["c2c4","d4c3"],
           ["g8f6","b1c3","f6e4","g1f3","e4g3","f3e5","g3f1","e5g4","f1e3","g4e5","e3d1","e5g4",
            "d1f2","g4e3","f2e4","c3e4","h7h6","e4c5","a7a5","c5a6","b8a6",
            "e3d5","a6b4","d5b4","a5b4","c2c3","b4c3"])
check_pair("Q23 CE-5b X3b_EP EP reply e2-e4 + d4xe3 e.p. (Qd1+Bf1 dead, KQkq, a2/h2 home)", ce5b_u + ["e2e4","d4e3"],
           ["g8f6","e2e3","f6e4","d1g4","e4g3","b1c3","g3f1","c3a4","f1e3",
            "a4b6","a7b6","g1f3","e3f5","g4f5","b8c6","f3g5","c6e5","g5e4","e5c4","e4c5","c4e3",
            "f5e5","h7h6","e5e4","b6c5","e4d4","c5d4","f2e3","d4e3"])
check_pair("Q24 CE-5c X10b non-checking open-file Ra1xra8 (Ra8-a7-a6-a8, cr=Kk)",
           ["b1c3","b8c6","c3a4","c6a5","a4b6","a7b6","g1f3","a5b3","a2b3","g8f6","a1a8"],
           ["b8c6","b1c3","c6a5","c3a4","a5b3","a4b6","a7b6","a2b3","g8f6","g1f3",
            "f6g8","a1a8","g8f6","a8a7","f6g8","a7a6","g8f6","a6a8"])
check_pair("Q25 CE-5c X10b non-checking open-file Rh1xrh8 w/ bf8 ALIVE (Rh8-h7-h6-h8, cr=Qq)",
           ["g1f3","g8f6","f3h4","f6h5","h4g6","h7g6","b1c3","h5g3","h2g3","b8c6","h1h8"],
           ["g8f6","g1f3","f6h5","f3h4","h5g3","h4g6","h7g6","h2g3","b8c6","b1c3",
            "c6b8","h1h8","b8c6","h8h7","c6b8","h7h6","b8c6","h6h8"])
check_pair("Q26 X10a_CHK Depth-3 checking ply-2 (f3+h3 sealed ng1, Nxd6+, cxd6, Nf6+, gxf6)",
           ["g1f3","g8f6","f3g5","f6h5","b1a3","h5f4","a3c4","f4h3","c4e5","h3g1",
            "f2f3","b8a6","h2h3","a6b8","g5e4","b8a6","e5c6","a6b8","c6d8","b8a6",
            "d8e6","a6b8","e6f8","b8a6","f8e6","a6b8","e6c5","b8c6","c5a4","c6a5",
            "a4c3","a5c4","c3b5","c4d6","b5d6","c7d6","e4f6","g7f6"],
           ["g8f6","g1f3","f6h5","f3g5","h5f4","g5e4","f4h3","e4f6","g7f6",
            "f2f3","f8g7","b1a3","g7h6","a3c4","h6f8",
            "c4e5","h3g1","h2h3","b8a6","e5c6","a6b8","c6d8","b8a6","d8e6","a6b8",
            "e6f8","b8a6","f8e6","a6b8","e6c5","b8c6","c5a4","c6a5","a4c3","a5c4",
            "c3b5","c4d6","b5d6","c7d6"])

# ROUND-2 AUDIT REMEDIATIONS (Q27-Q31): CE-R2-1, CE-R2-2, Ke1-f2, a7xNb6, CE-R2-3
ce_r2_1 = "g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1a3 e4g3 h2g3 b8c6 a3c4 c6b4 c4e5 b4d5 e5g4 d5e3 f2e3".split()
check_pair("Q27 CE-R2-1 (X8c Ng4-f2 plug) Depth-6 closure (+ Ra1-b1)",
           ce_r2_1 + ["a7a6","a2a3","f7f6","g4f2","h7h6","a1b1"],
           ["g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
            "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6b4","h1g1","b4d5",
            "b1a3","d5b4","a1b1","b4d5","a3c4","d5b4","a2a3","b4d5","c4e5","d5b4","e5g4","b4d5",
            "f4d3","d5e3","f2e3","a7a6","d3f2","f7f6","f2h1","h7h6","g4f2"])
ce_r2_2 = "b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 f3g1 c5b3 a2b3 b8c6 g1f3 c6a5 f3d4 a5c4 b3c4".split()
check_pair("Q28 CE-R2-2 (X6d Nd4-b3 plug) Depth-6 closure (+ Rh1-g1)",
           ce_r2_2 + ["a7a6","h2h3","f7f6","d4b3","h7h6","h1g1"],
           ["g8f6","b1c3","f6e4","c3a4","e4c5","g1f3","c5b3","a2b3",
            "b8c6","a1a2","c6b8","a2a3","b8c6","a3a1","c6a5","a1b1","a5c6",
            "h1g1","c6a5","h2h3","a5c6","a4c5","c6a5","f3d4","a5c4",
            "b3c4","a7a6","c5b3","f7f6","b3a1","h7h6","d4b3"])
ce3a_wq0 = "g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 b1c3 e4g3 h2g3 b8c6 a1b1 c6e5 b1a1 e5c4 c3b1 c4e3 f2e3".split()
check_pair("Q29 CE-3a (WQ=0) + a7-a6 + Ke1-f2 Depth-2 closure (Ke1-f2-g3-f3-f2 + h2xg3 LAST)",
           ce3a_wq0 + ["a7a6","e1f2"],
           ["b8c6","g1f3","c6e5","h1g1","e5c4","f3h4","c4e3","f2e3",
            "g8f6","h4f5","f6g8","f5g3","g8f6","g3h1","f6g8","b1c3","g8f6",
            "a1b1","f6g8","b1a1","g8f6","c3b1","f6g8","e1f2","g8f6","f2g3","f6g8","g3f3","g8f6",
            "f3f2","a7a6","b1c3","f6h5","c3b1","h5g3","h2g3"])
ce3a_b6 = "g1f3 g8f6 h1g1 f6g8 f3h4 g8f6 h4f5 f6g8 f5g3 g8f6 g3h1 f6e4 a2a3 e4g3 h2g3 b8c6 b1c3 c6e5 c3a4 e5c4 a4b6 c4e3 f2e3".split()
check_pair("Q30 CE-3a Ply-1 Black outer capture a7xNb6 -> Depth-4 closure",
           ce3a_b6 + ["a7b6","a1a2","f7f6","a2a1"],
           ["g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
            "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6e5","h1g1","e5c4",
            "a2a3","c4e5","b1c3","e5c4","a1a2","c4e5","c3a4","e5c4","a2a1","c4e5",
            "a4b6","e5c4","f4d3","c4e3","f2e3","a7b6","d3f2","f7f6","f2h1"])
check_pair("Q31 CE-R2-3 (X10a_CHK Starved-on-White at u: Ng8xnf6+) -> Depth-0 B1",
           ["g1f3","g8f6","f3h4","f6e4","h4f5","b8c6","f5h6","c6b8","h6g8","h7h6",
            "b1c3","b8c6","c3a4","c6b8","a4b6","a7b6","a2a3","e4f6","g8f6"],
           ["g8f6","b1c3","f6e4","c3a4","h7h6","a4b6","a7b6",
            "g1f3","b8c6","f3g5","c6b8","g5e4","b8c6","a2a3","c6b8","e4f6"],
           expect_check=True)

print("\nALL 43 INDEPENDENT PYTHON-CHESS DUAL-ENGINE CROSS-CHECKS PASSED 100%!")
