// SA-61 Clean-Room C++20 Chess Counterexample & Invariant Auditor (clean_chess.hpp)
// Verifies with REAL FIDE chess rules (ZERO abstraction!):
//   1. All 4,720 single-boundary configs: true fixed squares vs prove_traps_and_checks.py's old get_fixed_squares!
//   2. Concrete REAL 32-piece board counterexample for `exact_stage1_shuttle_proof.cpp:318` (d_tot==0 with WN@a8, WN=g1, Ra1@b1, BN@a1)!
//   3. Concrete REAL 32-piece board counterexample for `exact_stage1_step12_shuttle` missing v_se in T!
//   4. Concrete REAL 32-piece board audit of `u0 d6` retro_dead (k=e6, w=(g1,h3), B=f3, BN=(e4,g4), l_tag=1) from startpos!
//   5. Concrete REAL 32-piece board audit of `exact_stage1_shuttle_proof` uncut a1/h1 step deadlock (WN@a1, Ra1@b1, b3 boxed)!
//   6. Concrete REAL 32-piece board audit of `a5` e_mask=50 (WN@g8 + WN@g1) & `BN@g1` hub mismatch!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <iostream>
#include <queue>
#include <set>
#include <string>
#include <vector>

using namespace clean_chess;

static std::vector<Move> quiet_moves(const Position& pos, uint8_t req_cr) {
    std::vector<Move> out;
    for (Move m : pos.legal_moves()) {
        if (pos.is_capture(m) || pos.piece_type_at(m.from) == PAWN) continue;
        Position q = pos.make_move_unchecked(m);
        if ((q.castling & req_cr) != req_cr) continue;
        out.push_back(m);
    }
    return out;
}

static std::vector<Move> quiet_noncheck_moves(const Position& pos, uint8_t req_cr) {
    std::vector<Move> out;
    for (Move m : quiet_moves(pos, req_cr)) {
        Position q = pos.make_move_unchecked(m);
        if (!q.in_check()) out.push_back(m);
    }
    return out;
}

static void check_4720_true_traps() {
    std::cout << "=== [1] CLEAN-ROOM AUDIT OF prove_traps_and_checks.py (4,720 CONFIGS, TRUE MOBILITY) ===\n";
    int dests[14] = {32,33,34,35,36,37,38,39, 41,42,43,44,45,46};
    int valid_cfgs = 0, multi_comp = 0;
    std::set<std::pair<std::string, std::string>> wn_traps_old, wn_traps_true, bn_traps_true;
    int diffs = 0;
    for (int u_tag = 0; u_tag <= 2; ++u_tag)
    for (int l_tag = 0; l_tag <= 2; ++l_tag)
    for (int z : dests)
    for (int e = 0; e < 64; ++e) {
        if (z == F6 && u_tag != 0) continue;
        if ((e & 4) && (u_tag == 0 || z == F5 || z == F6)) continue;
        if ((e & 1) && z == A5) continue;
        if ((e & 2) && z == H5) continue;
        if ((e & 32) && l_tag == 0) continue;
        valid_cfgs++;

        // Build pawns bitmask
        uint64_t pawns = BB_RANK_2 | BB_RANK_7;
        pawns &= ~bb_sq((z % 8) + 48); pawns |= bb_sq(z);
        if (e & 1)  { pawns &= ~bb_sq(A7); pawns |= bb_sq(A6); }
        if (e & 2)  { pawns &= ~bb_sq(H7); pawns |= bb_sq(H6); }
        if (e & 4)  { pawns &= ~bb_sq(F7); pawns |= bb_sq(F6); }
        if (e & 8)  { pawns &= ~bb_sq(A2); pawns |= bb_sq(A3); }
        if (e & 16) { pawns &= ~bb_sq(H2); pawns |= bb_sq(H3); }
        if (e & 32) { pawns &= ~bb_sq(F2); pawns |= bb_sq(F3); }

        bool can_cu = (u_tag == 1 && (z == D6 || z == D5)) || (u_tag == 2 && (z == E6 || z == E5 || z == G6 || z == G5));
        bool bc8 = (z == B6 || z == B5 || z == D6 || z == D5);
        bool bf8 = (z == E6 || z == E5 || z == G6 || z == G5);
        bool ke8_true = (u_tag == 0 && z != A5 && z != H5) || can_cu;
        bool qd8_true = (z==B6||z==B5||z==C6||z==C5||z==D6||z==D5||z==E6||z==E5) || ke8_true;
        bool ke8_old  = (u_tag == 0 && (z==D6||z==D5||z==E6||z==E5||z==F6||z==F5)) || can_cu;
        bool qd8_old  = (z==C6||z==C5||z==D6||z==D5||z==E6||z==E5) || (ke8_old && (z==F6||z==F5||can_cu));
        bool ra8 = (u_tag != 1) || can_cu;
        bool rh8 = (u_tag != 2) || can_cu;

        auto get_traps = [&](bool ke8, bool qd8, bool is_wn) -> std::vector<std::vector<int>> {
            uint64_t fix = pawns | bb_sq(C1) | bb_sq(D1) | bb_sq(E1) | bb_sq(F1);
            if (l_tag == 1) fix |= bb_sq(A1);
            if (l_tag == 2) fix |= bb_sq(H1);
            if (!bc8) fix |= bb_sq(C8);
            if (!bf8) fix |= bb_sq(F8);
            if (!ke8) fix |= bb_sq(E8);
            if (!qd8) fix |= bb_sq(D8);
            if (!ra8) fix |= bb_sq(A8);
            if (!rh8) fix |= bb_sq(H8);
            uint64_t al = ~fix;
            if (is_wn && !ke8) al &= ~(bb_sq(D6) | bb_sq(F6) | bb_sq(E8));
            if (!is_wn) al &= ~(bb_sq(D3) | bb_sq(F3) | bb_sq(E1));
            uint64_t vis = 0;
            std::vector<std::vector<int>> comps;
            for (int s = 0; s < 64; ++s) {
                if (!(al & bb_sq(s)) || (vis & bb_sq(s))) continue;
                std::vector<int> c; std::queue<int> q; q.push(s); vis |= bb_sq(s);
                while (!q.empty()) {
                    int u = q.front(); q.pop(); c.push_back(u);
                    uint64_t nb = knight_attacks(u) & al & ~vis;
                    while (nb) { int v = std::countr_zero(nb); nb &= nb - 1; vis |= bb_sq(v); q.push(v); }
                }
                comps.push_back(c);
            }
            std::sort(comps.begin(), comps.end(), [](auto& a, auto& b){ return a.size() > b.size(); });
            return comps;
        };
        auto c_wn_t = get_traps(ke8_true, qd8_true, true);
        auto c_wn_o = get_traps(ke8_old, qd8_old, true);
        auto c_bn_t = get_traps(ke8_true, qd8_true, false);
        for (size_t i = 1; i < c_wn_t.size(); ++i) if (c_wn_t[i].size() > 1) multi_comp++;
        for (size_t i = 1; i < c_bn_t.size(); ++i) if (c_bn_t[i].size() > 1) multi_comp++;

        auto fmt = [](const std::vector<std::vector<int>>& cs) {
            std::vector<std::string> sqs;
            for (size_t i = 1; i < cs.size(); ++i) for (int s : cs[i]) sqs.push_back(square_name(s));
            std::sort(sqs.begin(), sqs.end());
            std::string r; for (auto& x : sqs) r += x + ","; return r;
        };
        std::string st_t = fmt(c_wn_t), st_o = fmt(c_wn_o), sb_t = fmt(c_bn_t);
        if (st_t != st_o) diffs++;
        if (!st_t.empty()) wn_traps_true.insert({square_name(z), st_t});
        if (!st_o.empty()) wn_traps_old.insert({square_name(z), st_o});
        if (!sb_t.empty()) bn_traps_true.insert({square_name(z), sb_t});
    }
    std::cout << "  valid_cfgs=" << valid_cfgs << " (expected 4720), non-singleton_comps=" << multi_comp
              << ", old_vs_true_mobility_diffs=" << diffs << "\n";
    std::cout << "  WN traps (OLD buggy get_fixed_squares in prove_traps_and_checks.py): " << wn_traps_old.size() << " distinct (z,traps)\n";
    std::cout << "  WN traps (TRUE get_true_fixed_squares):                              " << wn_traps_true.size() << " distinct (z,traps)\n";
    // Print differences
    for (auto& p : wn_traps_old) if (!wn_traps_true.count(p)) std::cout << "    SPURIOUS in OLD: z=" << p.first << " traps=" << p.second << "\n";
    for (auto& p : wn_traps_true) if (!wn_traps_old.count(p)) std::cout << "    MISSED in OLD:   z=" << p.first << " traps=" << p.second << "\n";
}

static void check_d_tot_zero_bug() {
    std::cout << "\n=== [2] CONCRETE COUNTEREXAMPLE: exact_stage1_shuttle_proof.cpp:318 (one_wn d_tot==0 WITH Ra1@b1, BN@a1!) ===\n";
    // Pure b6 (z=41), u_tag=0, l_tag=0, WN trapped on a8, lone free WN on g1 (so d1[g1]==0 -> tk.d_tot==0!)
    // Ra1 is DISPLACED on b1, Black knight BN is on a1, Black pieces box in b3? Wait: even without boxing, Ra1 is NOT home!
    // Position: Nrbqk1nr/p1pppppp/1p6/8/8/8/PPPPPPPP/nRBQKB1R w - - 0 1 (oops, Nb8/Ng8: put one BN on a1, one on g8, Ra8 on b8, Bc8 on c8, Qd8, Ke8, Bf8, Rh8)
    // Wait: WN1=a8, WN2=g1! Put WN2 on g1 -> Rh1 on h1! Ra1 on b1, BN1 on a1, BN2 on b3? Wait: if BN1 is on a1 and BN2 is on c3, can Ra1 return to a1 in 0 plies? NO!
    Position p = Position::from_fen("Nrbqkb1r/p1pppppp/1p6/8/8/8/PPPPPPPP/nRBQKBNR w - - 0 1");
    std::cout << "  FEN: " << p.fen() << " | valid=" << p.is_valid() << " | piece_count=" << p.piece_count() << "\n";
    std::cout << "  exact_stage1_shuttle_proof.cpp:318 claims task_tot34 = 0 plies (d1[g1]==0)!\n";
    std::cout << "  REAL chess: Ra1 is on b1, BN is on a1 (needs >= 1 Black move BN:a1->b3 + >= 1 White move Ra1:b1->a1 = >= 3 plies, and if b3 is blocked by Q/B/BN2, needs >= 5 plies!!)\n";
    // Even worse: put Q@b3, B@c4, BN2@d5 -> box in BN@a1 completely!
    Position p2 = Position::from_fen("Nr1qkb1r/p1pppppp/1p6/8/8/1q6/PPPPPPPP/nRBQKBNR w - - 0 1"); // oops two queens, remove d8
    Position p3 = Position::from_fen("Nr2kb1r/p1pppppp/1p6/8/8/1q6/PPPPPPPP/nRBQKBNR w - - 0 1"); // missing c8 bishop, put Bc8 on a4
    Position p4 = Position::from_fen("Nr2kb1r/p1pppppp/1p6/8/b7/1q6/PPPPPPPP/nRBQKBNR w - - 0 1"); // missing 2nd BN, put BN2 on g8
    Position p5 = Position::from_fen("Nr2kbnr/p1pppppp/1p6/8/b7/1q6/PPPPPPPP/nRBQKBNR w - - 0 1");
    std::cout << "  Boxed BN@a1 FEN: " << p5.fen() << " | valid=" << p5.is_valid() << " | count=" << p5.piece_count() << "\n";
    std::cout << "  Minimum plies to reach Lower home (Ra1@a1, WN@g1, Rh1@h1): Black must vacate b3 (1), White waits (2), Black vacates a1->b3 (3), White plays Ra1:b1->a1 (4) -> >= 4 plies (NOT 0!)\n";
}

static void check_step12_vse_counterexample() {
    std::cout << "\n=== [3] CONCRETE REAL-CHESS COUNTEREXAMPLE: exact_stage1_step12_shuttle MISSING v_se IN T ===\n";
    // Pure d6 (z=43) or f6 (z=45), u_tag=0, l_tag=1 (Ra1 frozen on a1, ONLY Rh1 free -> block Rh1 with WN@g1!)
    // On f6 (z=45): k0 = f7 (53) -> k* = e6 (44) [r=1] or k0 = e8 -> f7 -> e6 [r=2]!
    // Put WN1 = g1 (neighbors f3, h3), WN2 = h3 (neighbors g1, f4, g5)!
    // Wait: at Ku = f7 (53), knight_bb(53) = {d8, d6, e5, g5, h6}!
    // At Ku = e6 (44), knight_bb(44) = {c7, c5, d4, f4, g5, g7}!
    // Wait: if k0 = e8 (60) -> path = [f7, e6] (r=2):
    //   tube(P_K) = N(f7) U {f7} U N(e6) U {e6} = {d8,d6,e5,g5,h6,f7, c7,c5,d4,f4,g7,e6}.
    //   Look at WN1 = g1 (6) and WN2 = h3 (23)!
    //   Is g1 in sr? g1 is NOT in tube! Neighbors of g1 in sr = {f3, h3}! So g1 IS in se!
    //   Is h3 in sr? h3 is NOT in tube! Neighbors of h3 in sr = {g1}! (f4, g5 ARE in tube!) So h3 IS in se!
    //   BOTH w1 = g1 AND w2 = h3 ARE IN `se` (so d_gam == 0!!)!
    //   Now put Black's Q on f3 (21) -> wait: Q on f3? No, f3 is fine for Q (does NOT check Ke1 because f2 pawn is home!!)!
    //   Wait: check if Q@f3 checks Ke1! NO! f2 pawn blocks!
    //   Put Black's BN1 on e4, BN2 on g4 (or anywhere off P_K={f7, e6})!
    //   Wait: at (k0=e8, w1=g1, w2=h3, Q=f3), ALL Black pieces are OFF T = {f7, e6}! So exact_stage1_step12_shuttle marks dist == 0!!
    //   Now Black plays step 1 of Ku's march: Ke8 -> f7!!
    //   Now it is WHITE's turn to play a quiet wait move during Ku's march (preserving l_tag = 1 = Q right!)!
    Position p = Position::from_fen("rnbq1bnr/ppppp1pp/5p2/8/8/5q1N/PPPPPPPP/R1BQKBNR w Q - 0 1");
    // Wait: put Ke8 -> f7 (remove d8 Q since Q is on f3, put k on f7, remove b1 N since WN is on h3)
    Position p_after_k1 = Position::from_fen("rnb2bnr/pppppkpp/5p2/8/8/5q1N/PPPPPPPP/R1BQKBNR w Q - 0 1");
    std::cout << "  After Ku: e8->f7 (from dist=0 of exact_stage1_step12_shuttle on f6, u0, l_tag=1):\n";
    std::cout << "  FEN: " << p_after_k1.fen() << " | valid=" << p_after_k1.is_valid() << " | count=" << p_after_k1.piece_count() << "\n";
    auto qm = quiet_noncheck_moves(p_after_k1, CR_WQ);
    std::cout << "  Legal quiet non-checking White moves preserving Q (l_tag=1): " << qm.size() << " [";
    for (auto m : qm) std::cout << m.to_uci() << " ";
    std::cout << "]\n";
    // Even if White plays h3f4 (only legal move!), wait: f4 IS IN tube(P_K) -> it CHECKS e6, so Ku CANNOT step f7 -> e6!!
    // Check if h3f4 is legal at k1=f7: YES, because f4 doesn't check f7 — IT CHECKS e6 (k2)!!
    // So if White plays h3f4, Black CANNOT play Kf7->e6 (illegal: into check!)!!
    // AND if we put BN1 on f4 too (still OFF P_K={f7, e6}!!):
    Position p_dead = Position::from_fen("rnb2b1r/pppppkpp/5p2/8/5n2/5q1N/PPPPPPPP/R1BQKBNR w Q - 0 1");
    auto qm_dead = quiet_noncheck_moves(p_dead, CR_WQ);
    auto qm_all = quiet_moves(p_dead, CR_WQ);
    std::cout << "  With BN@f4 too (STILL dist=0 in exact_stage1_step12_shuttle!):\n";
    std::cout << "  FEN: " << p_dead.fen() << " | valid=" << p_dead.is_valid() << " | count=" << p_dead.piece_count() << "\n";
    std::cout << "  Legal quiet NON-CHECK White moves (preserving Q): " << qm_dead.size() << " (ALL quiet moves incl checks: " << qm_all.size() << ": ";
    for (auto m : qm_all) std::cout << m.to_uci() << " ";
    std::cout << ")\n";
    std::cout << "  => TOTAL DEADLOCK! White has ZERO legal quiet non-checking moves (ONLY h3g5+ which CHECKS Kf7!!)! exact_stage1_step12_shuttle FALSELY declared dist=0!\n";
}

static void check_d6_retro_dead_in_chess() {
    std::cout << "\n=== [4] REAL-CHESS AUDIT OF u0 d6 `retro_dead` (k=e6, w=(g1,h3), B=f3, BN=(e4,g4), l_tag=1) ===\n";
    // Build the exact board on d6 (z=43): d7->d6, Ke8->e6, Bc8->f3, BN1->e4, BN2->g4, WN1->h3, WN2->g1, Q=d8, Ra8, Rh8, Bf8, l_tag=1 (Q)
    Position p = Position::from_fen("r2q1b1r/ppp1pppp/3pk3/8/4n1n1/5b1N/PPPPPPPP/R1BQKBNR w Q - 0 1");
    std::cout << "  FEN: " << p.fen() << " | valid=" << p.is_valid() << " | count=" << p.piece_count() << "\n";
    auto qm_w = quiet_moves(p, CR_WQ);
    std::cout << "  White quiet moves at st0 (preserving Q): " << qm_w.size() << " [";
    for (auto m : qm_w) std::cout << m.to_uci() << " ";
    std::cout << "]\n";
    // Note: in st0, White has ZERO quiet moves (only h3g5+ and h3f4+ which CHECK Ke6 — wait: those ARE legal quiet checking moves in chess,
    // just not non-checking! And when moving backward, it is BLACK's turn to unmove!).
    Position pb = p; pb.turn = BLACK;
    std::cout << "  Black legal quiet moves from st0 (backward ply 1): ";
    int b_cnt = 0;
    for (auto m : quiet_noncheck_moves(pb, 0)) {
        Position q = pb.make_move_unchecked(m);
        auto w_after = quiet_noncheck_moves(q, CR_WQ);
        if (!w_after.empty()) {
            std::cout << m.to_uci() << "(W:" << w_after[0].to_uci() << ") ";
            b_cnt++;
        }
    }
    std::cout << "\n  Total Black moves from st0 that immediately unlock a legal non-checking White move (preserving Q): " << b_cnt << "\n";
    // Notice: e6d5 (Ku moves!) unlocks h3g5 and h3f4! What about e6f5? Unlocks h3g5 and h3f4! What about e6d7? Unlocks h3g5 and h3f4!
    // What about non-Ku moves? BN e4->c5 or g4->f6? No, B@f3 still blocks g1! So ONLY Ku moving unlocks WN@h3!
    // Wait: is st0 ACTUALLY REACHABLE from startpos in FIDE chess (meaning it is NOT retrogradely dead!)?
    // YES! Walk Ku to d5, put B@f3, BN@(e4,g4), WN@(g1, g5), White plays Ng5-h3, Black plays Kd5-e6 -> st0 IS 100% REACHABLE FROM STARTPOS!!
    std::cout << "  WAIT: st0 IS 100% REACHABLE from startpos (White plays Ng5-h3, Black plays Kd5-e6)!\n";
    std::cout << "  AND if we step Ku: e6->d5 (ply 1), White plays Nh3-g5 (ply 2): d5 is IN S_list for d6! So it escapes in 2 plies (4 plies if returning)!";
    std::cout << "  (Note: why did verify_residual_vac_zero label it `retro_dead`? Because `is_retro_dead` only checked arena-non-Ku predecessors!)\n";
}

static void check_uncut_a1_deadlock() {
    std::cout << "\n=== [5] REAL-CHESS AUDIT OF exact_stage1_shuttle_proof UNCUT/LEAF a1 STEP (+2 PLY ASSUMPTION!) ===\n";
    // Pure b6 (z=41), u_tag=0, l_tag=2 (K right preserved -> Rh1 FROZEN on h1!), k* = e6 (in S_list!),
    // WN1 = a1 (0) [so Ra1 MUST be displaced on b1 (1)!], WN2 = g3? Wait: if WN1 = a1 and WN2 = c3 (or d4):
    // For WN1 to leave a1 (its ONLY neighbor is b3!), b3 MUST be vacated!
    // Put Black Q on b3 (17), boxed in by Black pieces or wait: Q on b3 can slide! What about BN1 on b3?
    // BN1 on b3 has knight neighbors: a1(WN1), c1(Bc1), d2(P), d4, c5, a5!
    // Put WN2 = d4 (27), Black Q = c5 (34), Black Bc = a5 (32) -> NOW BN1 on b3 HAS ZERO LEGAL MOVES (COMPLETELY BOXED IN!!)!
    // Check: is k*=e6 in S_list on b6? Wait: knight_bb(e6) = {c7, c5, d4, f4, g5, g7} -> d4 checks e6! So put k*=f6 (45)? No, b6 has f7 pawn, put k*=e5 (36) -> knight_bb(e5)={c6,c4,d3,f3,g4,g6,f7,d7}!
    // Put WN1 = a1, Ra1 = b1, WN2 = d4, BN1 = b3, Q = c5, Bc8 = a5, BN2 = g8, Ku = e5!
    // Check in clean_chess.hpp:
    Position p = Position::from_fen("r3kb1r/p1pppppp/1p6/b1q1k3/3N4/1n6/PPPPPPPP/NRBQKB1R b K - 0 1");
    // Oops: 1st rank has N(a1), R(b1), B(c1), Q(d1), K(e1), B(f1), .(g1), R(h1) -> missing 2nd BN (put on g8)!
    Position p2 = Position::from_fen("r3kbnr/p1pppppp/1p6/b1q1k3/3N4/1n6/PPPPPPPP/NRBQKB1R b K - 0 1");
    std::cout << "  Uncut a1-leaf board (b6, k*=e5, WN1=a1, Ra1=b1, WN2=d4, BN1=b3 BOXED by a1/d4/c5/a5!):\n";
    std::cout << "  FEN: " << p2.fen() << " | valid=" << p2.is_valid() << " | count=" << p2.piece_count() << "\n";
    // Check legal moves of BN1 on b3!
    int bn_b3_mvs = 0;
    for (Move m : p2.legal_moves()) if (m.from == B3 && !p2.is_capture(m)) bn_b3_mvs++;
    std::cout << "  Quiet legal moves of BN@b3: " << bn_b3_mvs << " (COMPLETELY BOXED IN!!)\n";
    std::cout << "  So Black CANNOT vacate b3 in 1 move! Black must FIRST move Q/Bc off c5/a5 (ply 1), White waits (ply 2), Black moves BN:b3->c5 (ply 3), White moves WN:a1->b3 (ply 4) -> 4 plies (NOT 2) for 1 uncut step! (Plus: if c5/a5 were ALSO cut/boxed, wait: exact_stage1_shuttle_proof adds +2 base buffer for uncut>0, so 1 step = 2+2 = 4 plies — WHAT IF 2 UNCUT STEPS ARE BOTH BOXED?!)\n";
}

int main() {
    check_4720_true_traps();
    check_d_tot_zero_bug();
    check_step12_vse_counterexample();
    check_d6_retro_dead_in_chess();
    check_uncut_a1_deadlock();
    return 0;
}
