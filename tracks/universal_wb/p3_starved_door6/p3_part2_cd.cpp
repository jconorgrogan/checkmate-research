// ============================================================================
// P3 — Part 2 (Suites C & D): Exhaustive Clean-Room C++20 Verification of:
//   - SUITE C1: Mode S2 (`g8` pawn-trapped knight by `f7-f6 + h7-h6` x ALL 16
//               White 1-cap plans = 32 starved states, ALL Door 1-5 exits,
//               PLUS double-trapped 0-capture starvation `ng8@g8 + na1@a1`!)
//   - SUITE C2: Mode S3 & S4 (`R2`'s 16-ply sealed-corner `{N@a1, Rb1, a2xb3}`
//               + ALL 3 mirrors `{N@h1, Rg1, h2xg3}`, `{N@a8, rb8, a7xb6}`,
//               `{N@h8, rg8, h7xg6}` + `N@g1` (`f3+h3`) + Starved
//               `X8c_UNSEAL_H_CORNER_F_MOVE` (`f2-f3` & `f2xe3`, 0 Black shuttles!))
//   - SUITE C3: Mode S5 (`P1`'s piece-assisted trap `P_kill_g1` on `X10a_CHK`,
//               Criterion B3 verification over ALL legal replies!)
//   - SUITE D1: Complete Castling-Lattice Audit (`ALL 15 non-zero cr in 1..15`,
//               incl. `Kd1/Kd8` king cages, `P_3` rook cages `Ra2/Rh2`, and
//               the 4 tube-trapped King configs on `X7a`!)
//   - SUITE D2: Missing Frozen Sliders (`Bf1`/`Qd1` missing), `X9a (NxBc1)`
//               starved, `X1_CASTLE_OO` starved (incl. `cr -> 0`!), `X10c`
//               (`WN2 x b6/e6/g6` with 0 Black shuttles!), & ALL 4 immediate
//               checkmates `X2a–X2d` from starved states!
//   - SUITE D3: `M4` Candidate V1 (21p vs 28p & 22p), ALL 4 `X6c` rank-4 gates
//               (Conor's zig-zag `=N` cutoff with 0 Black shuttles), & ALL 5
//               adversarial blocking-knight starved exits!
//
// Compile:
//   clang++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra \
//     -I/Users/computer/checkmate-work/include p3_part2_cd.cpp -o p3_part2_cd
// ============================================================================
#include "p3_choreographer.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace clean_chess;
using namespace p3;

static constexpr uint8_t WK = CR_WK, WQ = CR_WQ, BK = CR_BK, BQ = CR_BQ, ALL_CASTLING = CR_ALL;

struct AuditStats {
    int total_cases = 0;
    int closed_cases = 0;
    int failed_cases = 0;
    std::map<std::string, int> by_tag;

    void record(const std::string& tag, bool ok, const std::string& label,
                Color s1, const std::vector<Move>& g1,
                Color s2, const std::vector<Move>& g2) {
        ++total_cases;
        if (ok) {
            assert(s1 != s2);
            Position p1 = replay_and_verify(s1, g1, true);
            Position p2 = replay_and_verify(s2, g2, true);
            if (p1.state_key() == p2.state_key()) {
                ++closed_cases;
                by_tag[tag]++;
                return;
            }
            std::cerr << "[KEY MISMATCH] " << tag << " :: " << label
                      << "\n  p1=" << p1.fen() << "\n  p2=" << p2.fen() << "\n";
        } else {
            std::cerr << "[FAIL] " << tag << " :: " << label << "\n";
        }
        ++failed_cases;
    }
};

// Reusable helpers
static bool vacate_knight(Choreographer& ch, Color c, int from_sq,
                          uint64_t avoid_dst = 0, uint64_t avoid_transit = 0) {
    if (ch.pos().mailbox[from_sq] != (c == WHITE ? int(KNIGHT) : -int(KNIGHT))) return true;
    int opp_k = ch.pos().king_square(!c);
    uint64_t chk = knight_attacks(opp_k);
    static constexpr int PREF[] = {
        D4, E4, D5, E5, C4, F4, C5, F5, C3, D3, E3, C6, D6, E6,
        B4, G4, B5, G5, B3, G3, B6, G6, A4, H4, A5, H5, A3, H3, A6, H6
    };
    for (int dst : PREF) {
        if (ch.pos().has_piece(dst)) continue;
        if ((avoid_dst | avoid_transit) & bb_sq(dst)) continue;
        if (chk & bb_sq(dst)) continue;
        auto path = bfs_knight_path(ch.pos(), c, from_sq, dst, avoid_transit);
        if (!path.empty()) return ch.walk_knight(c, from_sq, dst, avoid_transit);
    }
    return false;
}

static bool park_home(Choreographer& ch, Color c, uint64_t av = 0, int single_tgt = NO_SQ) {
    int h1 = (c == WHITE) ? B1 : B8;
    int h2 = (c == WHITE) ? G1 : G8;
    uint64_t kn = ch.pos().pieces(c, KNIGHT);
    int cnt = std::popcount(kn);
    if (cnt == 0) return true;
    if (cnt == 2) {
        if ((kn & bb_sq(h1)) && (kn & bb_sq(h2))) return true;
        int n1 = std::countr_zero(kn);
        int n2 = std::countr_zero(kn & (kn - 1));
        if (n1 == h1) return ch.walk_knight(c, n2, h2, av);
        if (n2 == h1) return ch.walk_knight(c, n1, h2, av);
        if (n1 == h2) return ch.walk_knight(c, n2, h1, av);
        if (n2 == h2) return ch.walk_knight(c, n1, h1, av);
        return ch.walk_knight(c, n1, h1, av) && ch.walk_knight(c, n2, h2, av);
    }
    int n1 = std::countr_zero(kn);
    int tgt = (single_tgt != NO_SQ) ? single_tgt : h1;
    return (n1 == tgt) ? true : ch.walk_knight(c, n1, tgt, av);
}

static bool exec_sac(Choreographer& ch, Color capturer, Move cap_move,
                     uint64_t av = 0, int pref_sq = NO_SQ, uint64_t bfs_av = 0) {
    Color victim = !capturer;
    int v_sq = ch.pick_knight(victim, pref_sq);
    if (v_sq == NO_SQ) return false;
    int dst = cap_move.to;
    if (!ch.walk_knight(victim, v_sq, dst, av | bb_sq(cap_move.from), false, false, bfs_av)) {
        uint64_t other = ch.pos().pieces(victim, KNIGHT) & ~bb_sq(v_sq);
        if (!other) return false;
        v_sq = std::countr_zero(other);
        if (!ch.walk_knight(victim, v_sq, dst, av | bb_sq(cap_move.from), false, false, bfs_av))
            return false;
    }
    return ch.play_with_lift(capturer, cap_move, av | bb_sq(dst));
}

static bool sync_double_death(Choreographer& ch, Move w_cap, Move b_cap, uint64_t av = 0) {
    assert(std::popcount(ch.pos().pieces(WHITE, KNIGHT)) == 1);
    assert(std::popcount(ch.pos().pieces(BLACK, KNIGHT)) == 1);
    int wN = std::countr_zero(ch.pos().pieces(WHITE, KNIGHT));
    int bN = std::countr_zero(ch.pos().pieces(BLACK, KNIGHT));
    int dW = b_cap.to, dB = w_cap.to;
    int wK = ch.pos().king_square(WHITE), bK = ch.pos().king_square(BLACK);
    uint64_t chkW = knight_attacks(bK), chkB = knight_attacks(wK);
    uint64_t candW = knight_attacks(dW) & ~ch.pos().occ_all & ~chkW & ~bb_sq(dB) & ~av;
    if ((knight_attacks(dW) & bb_sq(wN)) && !(chkW & bb_sq(wN))) candW |= bb_sq(wN);
    uint64_t candB = knight_attacks(dB) & ~ch.pos().occ_all & ~chkB & ~bb_sq(dW) & ~av;
    if ((knight_attacks(dB) & bb_sq(bN)) && !(chkB & bb_sq(bN))) candB |= bb_sq(bN);

    auto ordered = [](uint64_t m) {
        std::vector<int> mid, edge;
        while (m) {
            int s = std::countr_zero(m); m &= m - 1;
            int r = sq_rank(s);
            if (r >= 2 && r <= 5) mid.push_back(s); else edge.push_back(s);
        }
        mid.insert(mid.end(), edge.begin(), edge.end());
        return mid;
    };
    for (int pW : ordered(candW)) {
        for (int pB : ordered(candB)) {
            if (pW == pB) continue;
            Choreographer tmp = ch;
            int curW = std::countr_zero(tmp.pos().pieces(WHITE, KNIGHT));
            int curB = std::countr_zero(tmp.pos().pieces(BLACK, KNIGHT));
            uint64_t avW = av | bb_sq(dW) | bb_sq(dB) | ((curB != pB) ? bb_sq(pB) : 0ULL);
            if (!tmp.walk_knight(WHITE, curW, pW, avW)) continue;
            curB = std::countr_zero(tmp.pos().pieces(BLACK, KNIGHT));
            if (!tmp.walk_knight(BLACK, curB, pB, av | bb_sq(dW) | bb_sq(dB))) continue;
            if (tmp.pos().turn == WHITE) {
                tmp.push(Move(pW, dW)); tmp.push(Move(pB, dB));
                tmp.push(w_cap); tmp.push(b_cap);
            } else {
                tmp.push(Move(pB, dB)); tmp.push(Move(pW, dW));
                tmp.push(b_cap); tmp.push(w_cap);
            }
            ch = std::move(tmp);
            return true;
        }
    }
    return false;
}

static std::vector<Move> white_slider_3cyc(int f) {
    switch (f) {
        case 1: return {Move(C1, B2), Move(B2, A3), Move(A3, C1)};
        case 2: return {Move(D1, C2), Move(C2, B3), Move(B3, D1)};
        case 3: return {Move(C1, D2), Move(D2, E3), Move(E3, C1)};
        case 4: return {Move(F1, E2), Move(E2, D3), Move(D3, F1)};
        case 6: return {Move(F1, G2), Move(G2, H3), Move(H3, F1)};
        default: return {};
    }
}

static std::vector<Move> black_slider_3cyc(int f) {
    switch (f) {
        case 1: return {Move(C8, B7), Move(B7, A6), Move(A6, C8)};
        case 2: return {Move(D8, C7), Move(C7, B6), Move(B6, D8)};
        case 3: return {Move(C8, D7), Move(D7, E6), Move(E6, C8)};
        case 4: return {Move(F8, E7), Move(E7, D6), Move(D6, F8)};
        case 6: return {Move(F8, G7), Move(G7, H6), Move(H6, F8)};
        default: return {};
    }
}

// ============================================================================
// SUITE C1: Mode S2 — `ng8` Pawn-Trapped on `g8` by `f7-f6 + h7-h6` x ALL 16
//           White 1-Cap Plans (ONLY 1 Black Knight Dead, 0 Black Shuttles!)
//           + Double-Trapped 0-Capture Starvation (`ng8@g8` + `na1@a1`)!
// ============================================================================
struct W1Plan {
    Move cap;
    std::vector<Move> pushes;
    std::string desc;
};

static std::vector<W1Plan> gen_16_white_1cap_plans() {
    std::vector<W1Plan> out;
    struct Base { Move cap; std::vector<Move> opt_p; std::string d; };
    std::vector<Base> bases = {
        {Move(A2, B3), {Move(F2, F3), Move(H2, H3)}, "a2xb3"},
        {Move(F2, E3), {Move(A2, A3), Move(H2, H3)}, "f2xe3"},
        {Move(F2, G3), {Move(A2, A3), Move(H2, H3)}, "f2xg3"},
        {Move(H2, G3), {Move(A2, A3), Move(F2, F3)}, "h2xg3"}
    };
    for (const auto& b : bases) {
        for (int m = 0; m < 4; ++m) {
            W1Plan p;
            p.cap = b.cap;
            p.desc = b.d;
            if (m & 1) { p.pushes.push_back(b.opt_p[0]); p.desc += "+" + b.opt_p[0].to_uci(); }
            if (m & 2) { p.pushes.push_back(b.opt_p[1]); p.desc += "+" + b.opt_p[1].to_uci(); }
            out.push_back(p);
        }
    }
    assert(out.size() == 16);
    return out;
}

static void run_suite_c1(AuditStats& st) {
    std::cout << "\n=== SUITE C1: MODE S2 (ng8 TRAPPED BY f6+h6 x ALL 16 WHITE 1-CAP PLANS + 0-CAP DOUBLE-TRAP) ===\n";
    auto plans = gen_16_white_1cap_plans();
    int c1_states = 0, c1_exits = 0, c1_closed = 0;

    for (const auto& wp : plans) {
        for (Color stm : {WHITE, BLACK}) {
            // Parity of u: W knights home (0), W pawn = 1 + wp.pushes.size()
            //              B knights: g8(Light) trapped, b8(Dark=0) died on wp.cap.to -> color(wp.cap.to)
            //              B pawn: f7-f6, h7-h6 = 2 (even!)
            int w_mod = (1 + (int)wp.pushes.size()) & 1;
            int b_mod = sq_color(wp.cap.to); // B8 is Dark(0), so moves mod 2 = color(cap.to)
            int diff = w_mod ^ b_mod;
            Color orig_start = ((stm == BLACK) ? (diff == 1) : (diff == 0)) ? WHITE : BLACK;

            // Build u from orig_start: ng8 stays on g8, f7-f6 & h7-h6 seal g8, nb8 dies on wp.cap.to!
            Choreographer ch_u(orig_start);
            bool ok_u = true;
            for (Move pm : wp.pushes) if (ok_u) ok_u = ch_u.play_with_lift(WHITE, pm);
            if (stm == BLACK) {
                // Play f7-f6, h7-h6, then nb8 -> wp.cap.to, wp.cap LAST!
                ok_u = ok_u && ch_u.play_with_lift(BLACK, Move(F7, F6)) &&
                       ch_u.play_with_lift(BLACK, Move(H7, H6)) &&
                       ch_u.walk_knight(BLACK, B8, wp.cap.to, bb_sq(wp.cap.from)) &&
                       ch_u.pos().turn == WHITE;
                if (ok_u) ch_u.push(wp.cap);
            } else {
                // stm == WHITE: hold h7-h6 for LAST (after wp.cap)!
                ok_u = ok_u && ch_u.play_with_lift(BLACK, Move(F7, F6)) &&
                       ch_u.walk_knight(BLACK, B8, wp.cap.to, bb_sq(wp.cap.from)) &&
                       ch_u.pos().turn == WHITE;
                if (ok_u) { ch_u.push(wp.cap); ch_u.push(Move(H7, H6)); }
            }
            assert(ok_u && ch_u.pos().turn == stm);
            Position u = replay_and_verify(orig_start, ch_u.history, true);
            assert(count_reversible_cr_moves(u, BLACK) == 0); // PROVED 0 reversible moves for Black with only 1 cap!
            ++c1_states;

            auto legal = u.legal_moves(false);
            for (Move e : legal) {
                PieceType pt = u.piece_type_at(e.from);
                int f1 = sq_file(e.from), r1 = sq_rank(e.from);
                int f2 = sq_file(e.to),   r2 = sq_rank(e.to);
                // Filter in-cage moves
                if (pt == KNIGHT && !u.is_capture(e)) continue;
                if (pt == PAWN && f1 == f2 && ((stm == WHITE && r1 == 1 && r2 == 2) ||
                                               (stm == BLACK && r1 == 6 && r2 == 5)) &&
                    (f1 == 0 || f1 == 5 || f1 == 7)) continue;
                if (pt == ROOK) {
                    int r2s = (e.from == A1) ? A2 : (e.from == H1) ? H2 : (e.from == A8) ? A7 : H7;
                    int r3s = (e.from == A1) ? A3 : (e.from == H1) ? H3 : (e.from == A8) ? A6 : H6;
                    if ((u.has_piece(r2s) || u.has_piece(r3s)) &&
                        (e.to == A2 || e.to == H2 || e.to == A7 || e.to == H7 ||
                         e.to == B1 || e.to == G1 || e.to == B8 || e.to == G8)) continue;
                }

                Position v = u.push(e);
                std::vector<Move> g_orig = ch_u.history;
                g_orig.push_back(e);
                ++c1_exits;

                Choreographer ch(!orig_start);
                bool ok = false;
                std::string tag;

                // Helper to finish with ng8 sealed on g8, wp.pushes, wp.cap killing nb8, and optional final Black move!
                auto finish_c1 = [&](Choreographer& c, const std::vector<Move>& wps,
                                     const std::vector<Move>& bps,
                                     std::optional<Move> last_b, uint64_t av = 0,
                                     std::optional<Move> cap_ovr = std::nullopt,
                                     std::optional<Move> post_w = std::nullopt) -> bool {
                    Move wc = cap_ovr ? *cap_ovr : wp.cap;
                    // Park W knights home before wps (f3+h3!)
                    if (!park_home(c, WHITE, av)) return false;
                    for (Move pm : wps) if (!c.play_with_lift(WHITE, pm, av)) return false;
                    for (Move pm : bps) if (!c.play_with_lift(BLACK, pm, av)) return false;
                    if (!park_home(c, WHITE, av)) return false;
                    int bN = c.pick_knight(BLACK, B8, bb_sq(G8));
                    if (bN == NO_SQ) return false;
                    if (!c.walk_knight(BLACK, bN, wc.to, av | bb_sq(wc.from) | bb_sq(G8))) return false;
                    if (post_w) {
                        if (!c.play_with_lift(WHITE, wc, av)) return false;
                        if (last_b) {
                            if (!c.pos().is_legal(*last_b)) return false;
                            c.push(*last_b);
                        }
                        if (!c.pos().is_legal(*post_w)) return false;
                        c.push(*post_w);
                    } else {
                        if (c.pos().turn != WHITE || !c.pos().is_legal(wc)) return false;
                        c.push(wc);
                        if (last_b) {
                            if (!c.pos().is_legal(*last_b)) return false;
                            c.push(*last_b);
                        }
                    }
                    return c.pos().state_key() == v.state_key();
                };

                if (stm == WHITE) {
                    // White exits from g8-trapped starved state:
                    if (pt == PAWN && r1 == 1 && r2 == 2 && f1 == f2) {
                        // X3a inner pawn push -> Early slider 3-cycle!
                        tag = "C1(g8-trap):X3a:Hatch-A";
                        ok = ch.play_with_lift(WHITE, e) &&
                             ch.play_seq_for(WHITE, white_slider_3cyc(f1)) &&
                             finish_c1(ch, wp.pushes, {Move(F7, F6), Move(H7, H6)}, std::nullopt);
                    } else if (pt == PAWN && r1 == 1 && r2 == 3 && f1 == f2) {
                        // X3b / X5a double push -> Split!
                        tag = (f1 == 0 || f1 == 5 || f1 == 7) ? "C1(g8-trap):X5a:Hatch-A" : "C1(g8-trap):X3b:Hatch-A";
                        int mid = make_sq(f1, 2);
                        ok = ch.play_with_lift(WHITE, Move(e.from, mid)) &&
                             ch.play_with_lift(WHITE, Move(mid, e.to)) &&
                             finish_c1(ch, wp.pushes, {Move(F7, F6), Move(H7, H6)}, std::nullopt);
                    } else if (pt == PAWN && r1 == 2 && r2 == 3 && f1 == f2) {
                        if (f1 == 0 || f1 == 5 || f1 == 7) {
                            // X5b outer compress!
                            tag = "C1(g8-trap):X5b:Hatch-A";
                            int home = make_sq(f1, 1);
                            std::vector<Move> wps2 = wp.pushes;
                            wps2.erase(std::remove(wps2.begin(), wps2.end(), Move(home, e.from)), wps2.end());
                            ok = ch.play_with_lift(WHITE, Move(home, e.to)) &&
                                 finish_c1(ch, wps2, {Move(F7, F6), Move(H7, H6)}, std::nullopt);
                        } else {
                            // X6b Pawn-Knight Commutation (`b3-b4, e3-e4, g3-g4`)!
                            tag = "C1(g8-trap):X6b:Hatch-C";
                            int p_from = wp.cap.from;
                            int p_up = p_from + 8;
                            ok = ch.play_with_lift(WHITE, Move(p_from, p_up)) &&
                                 finish_c1(ch, wp.pushes, {Move(F7, F6), Move(H7, H6)}, std::nullopt, 0, Move(p_up, e.to));
                        }
                    } else if (pt == KING && e == Move(E1, F2)) {
                        // X7a Ke1-f2!
                        tag = "C1(g8-trap):X7a:Hatch-A";
                        if (wp.cap.from == F2) {
                            // f2 vacated by f2xe3/f2xg3: swap with 4-move King walk AFTER f2 cap?
                            // Better: capture nb8 on wp.cap.to EARLY? Wait: ng8 is trapped on g8 AFTER f6+h6!
                            // So do `f2xe3/g3` BEFORE `f6+h6` (ng8 STILL FREE on g8!), run 4-move King cycle,
                            // return ng8 to g8, push f6+h6 -> DONE!
                            int side_sq = (wp.cap.to == E3) ? G3 : E3;
                            std::vector<Move> k4 = {Move(E1, F2), Move(F2, side_sq), Move(side_sq, F3), Move(F3, F2)};
                            ok = exec_sac(ch, WHITE, wp.cap, 0, B8) &&
                                 ch.play_seq_for(WHITE, k4) &&
                                 park_home(ch, WHITE, bb_sq(F2));
                            for (Move pm : wp.pushes) if (ok) ok = ch.play_with_lift(WHITE, pm, bb_sq(F2));
                            if (ok) ok = ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(F2)) &&
                                         ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(F2));
                            // Wait: check stm! After f6, h6 with ng8 on g8 -> wait, we need stm==BLACK!
                            // Hold `k4[3]` (F3->F2) for LAST if turn==WHITE!
                            if (!ok || ch.pos().state_key() != v.state_key()) {
                                Choreographer ch2(!orig_start);
                                std::vector<Move> k3 = {Move(E1, F2), Move(F2, side_sq), Move(side_sq, F3)};
                                ok = exec_sac(ch2, WHITE, wp.cap, 0, B8) &&
                                     ch2.play_seq_for(WHITE, k3) &&
                                     park_home(ch2, WHITE, bb_sq(F3));
                                for (Move pm : wp.pushes) if (ok) ok = ch2.play_with_lift(WHITE, pm, bb_sq(F3));
                                if (ok) ok = ch2.play_with_lift(BLACK, Move(F7, F6), bb_sq(F3)) &&
                                             ch2.play_with_lift(BLACK, Move(H7, H6), bb_sq(F3));
                                if (ok && ch2.pos().turn == WHITE && ch2.pos().is_legal(Move(F3, F2))) {
                                    ch2.push(Move(F3, F2));
                                    ok = (ch2.pos().state_key() == v.state_key());
                                    if (ok) ch = std::move(ch2);
                                } else ok = false;
                            }
                        } else {
                            // f2-f3 was in wp.pushes!
                            std::vector<Move> wps2 = wp.pushes;
                            wps2.erase(std::remove(wps2.begin(), wps2.end(), Move(F2, F3)), wps2.end());
                            std::vector<Move> k6 = {Move(E1, F2), Move(F2, E3), Move(E3, D3), Move(D3, E4), Move(E4, E3), Move(E3, F2)};
                            ok = ch.play_with_lift(WHITE, Move(F2, F3)) &&
                                 ch.play_seq_for(WHITE, k6) &&
                                 finish_c1(ch, wps2, {Move(F7, F6), Move(H7, H6)}, std::nullopt, bb_sq(F2));
                        }
                    } else if (pt == ROOK) {
                        // X8b / X10c Open-file Ra1 or Rh1!
                        tag = u.is_capture(e) ? "C1(g8-trap):X10c:Hatch-A(RxP)" : "C1(g8-trap):X8b:Hatch-A(Rook3Cyc)";
                        int r2s = (e.from == A1) ? A2 : H2;
                        int r3s = (e.from == A1) ? A3 : H3;
                        uint64_t fmask = (e.from == A1) ? BB_FILE_A : BB_FILE_H;
                        // Do wp.cap BEFORE f6+h6 (ng8 free!), play 2-move rook walk `from->rmid->to`, then f6+h6!
                        // Hold `rmid -> to` for LAST so `h6` is already on `h6` for `Rh1xh6` and stm==BLACK!
                        int rmid = (e.to == r2s) ? r3s : r2s;
                        ok = exec_sac(ch, WHITE, wp.cap, 0, B8) &&
                             ch.play_with_lift(WHITE, Move(e.from, rmid), fmask) &&
                             park_home(ch, WHITE, fmask);
                        for (Move pm : wp.pushes) if (ok) ok = ch.play_with_lift(WHITE, pm, fmask);
                        if (ok) ok = ch.play_with_lift(BLACK, Move(F7, F6), fmask) &&
                                     ch.play_with_lift(BLACK, Move(H7, H6), fmask);
                        if (ok && ch.pos().turn == WHITE && ch.pos().is_legal(Move(rmid, e.to))) {
                            ch.push(Move(rmid, e.to));
                            ok = (ch.pos().state_key() == v.state_key());
                        } else ok = false;
                    }
                } else {
                    // Black exits from g8-trapped starved state (0 Black shuttles!):
                    if (pt == PAWN && r1 == 6 && r2 == 5 && f1 == f2) {
                        // X3a Black inner pawn push! Hold h7-h6 LAST!
                        tag = "C1(g8-trap):X3a:Hatch-A(BlackStarved)";
                        ok = ch.play_with_lift(BLACK, e) &&
                             ch.play_seq_for(BLACK, black_slider_3cyc(f1)) &&
                             finish_c1(ch, wp.pushes, {Move(F7, F6)}, Move(H7, H6));
                    } else if (pt == PAWN && r1 == 6 && r2 == 4 && f1 == f2) {
                        // X3b / X5a Black double push -> Split (`from->mid` early, `mid->to` LAST)!
                        tag = (f1 == 0) ? "C1(g8-trap):X5a:Hatch-A(BlackStarved)"
                                        : "C1(g8-trap):X3b:Hatch-A(BlackStarved)";
                        int mid = make_sq(f1, 5);
                        ok = ch.play_with_lift(BLACK, Move(e.from, mid)) &&
                             finish_c1(ch, wp.pushes, {Move(F7, F6), Move(H7, H6)}, Move(mid, e.to), bb_sq(mid));
                    } else if (pt == PAWN && r1 == 5 && r2 == 4 && f1 == f2) {
                        // X5b `f6-f5` or `h6-h5` -> Compress `f7-f5` / `h7-h5` LAST!
                        tag = "C1(g8-trap):X5b:Hatch-A(BlackStarved-Compress)";
                        int home = make_sq(f1, 6);
                        Move other_bp = (f1 == 5) ? Move(H7, H6) : Move(F7, F6);
                        ok = finish_c1(ch, wp.pushes, {other_bp}, Move(home, e.to));
                    } else if (pt == KING && e == Move(E8, F7)) {
                        // X7a Black `Ke8-f7`! `f7-f6` early, 5-move King walk `e8-f7-e6-d6-e5-e6`, `Ke6-f7` LAST!
                        tag = "C1(g8-trap):X7a:Hatch-A(BlackStarved-KingCycle)";
                        std::vector<Move> kp5 = {Move(E8, F7), Move(F7, E6), Move(E6, D6), Move(D6, E5), Move(E5, E6)};
                        ok = ch.play_with_lift(BLACK, Move(F7, F6)) &&
                             ch.play_seq_for(BLACK, kp5) &&
                             finish_c1(ch, wp.pushes, {Move(H7, H6)}, Move(E6, F7), bb_sq(E6));
                    }
                }

                st.record(tag.empty() ? "C1(UNKNOWN)" : tag, ok,
                          wp.desc + " stm=" + (stm == WHITE ? "W" : "B") + " e=" + e.to_uci(),
                          orig_start, g_orig, !orig_start, ch.history);
                if (ok) ++c1_closed;
            }
        }
    }

    // ALSO explicitly test `X10a_NOCHK: Nxg8` killing the trapped knight on g8!
    {
        // Build from S_W: a2xb3 kills nb8, f7-f6 + h7-h6 seals ng8, Ng1 walks to f6? (f6 occ) -> h6? (h6 occ) -> e7? (occ)!
        // Wait: neighbors of g8 are {e7(occ), f6(occ), h6(occ)} — ALL 3 ATTACKING SQUARES OF g8 ARE PAWN-OCCUPIED!!
        // So NO knight can capture `ng8` while `e7, f6, h6` are intact! (Verify that structurally!)
        // Instead verify `X10c: Nh6/Nxf6+` (White knight capturing `h6` or `f6` from g8-trapped starved state!)
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, G4)); // Ng4 attacks f6 and h6!
        assert(ch_u.play_with_lift(BLACK, Move(F7, F6), bb_sq(G4)));
        assert(ch_u.play_with_lift(BLACK, Move(H7, H6), bb_sq(G4)));
        assert(ch_u.walk_knight(BLACK, B8, B3, bb_sq(G4) | bb_sq(A2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        // Now Black has 0 reversible moves; let Black push a7-a6 -> White plays `Ng4xh6` AND `Ng4xf6+`!
        ch_u.push(Move(A7, A6));
        Position u_cap = ch_u.pos();
        assert(count_reversible_cr_moves(u_cap, BLACK) == 0);
        for (Move cap_m : {Move(G4, H6), Move(G4, F6)}) {
            assert(u_cap.is_legal(cap_m));
            Position v = u_cap.push(cap_m);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(cap_m);
            // Delete the 1-step push (`h7-h6` / `f7-f6`), capture on home square (`Nxh7` / `Nxf7`),
            // then walk quietly to `h6` / `f6+` LAST!
            int home_p = (cap_m.to == H6) ? H7 : F7;
            Move other_bp = (cap_m.to == H6) ? Move(F7, F6) : Move(H7, H6);
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(WHITE, G1, home_p, 0, false, true) && // kills h7/f7 on home square!
                      ch.walk_knight(WHITE, home_p, G4) &&
                      ch.play_with_lift(BLACK, other_bp, bb_sq(G4)) &&
                      ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(G4)) &&
                      ch.walk_knight(BLACK, B8, B3, bb_sq(G4) | bb_sq(A2)) &&
                      ch.play_with_lift(WHITE, Move(A2, B3), bb_sq(G4));
            // Wait: if we end on `G4 -> h6/f6+`, Black needs 1 move after `a2xb3` -> hold `a7-a6` for after `a2xb3`!
            Choreographer ch2(BLACK);
            ok = ch2.walk_knight(WHITE, G1, home_p, 0, false, true) &&
                 ch2.walk_knight(WHITE, home_p, G4) &&
                 ch2.play_with_lift(BLACK, other_bp, bb_sq(G4)) &&
                 ch2.walk_knight(BLACK, B8, B3, bb_sq(G4) | bb_sq(A2)) &&
                 ch2.pos().turn == WHITE;
            if (ok) {
                ch2.push(Move(A2, B3));
                ch2.push(Move(A7, A6));
                ch2.push(cap_m);
                ok = (ch2.pos().state_key() == v.state_key());
            }
            st.record(cap_m.to == F6 ? "C1(g8-trap):X10c(Nxf6+)" : "C1(g8-trap):X10c(Nxh6)",
                      ok, "g8-trap " + cap_m.to_uci(), WHITE, g_o, BLACK, ch2.history);
            ++c1_exits; if (ok) ++c1_closed;
        }
    }

    // ALSO explicitly test 0-CAPTURE DOUBLE-TRAPPED STARVATION (`ng8@g8` by `f6+h6` AND `na1@a1` by `Rb1 + a2xb3`?
    // Wait: `a2xb3` requires capturing something, so `0`-capture double trap needs `g8` (`f6+h6`) + `g1` (`f3+h3`)!)
    {
        // ZERO CAPTURES ON THE ENTIRE BOARD! Both Black knights alive: ng8 on g8 (f6+h6) AND nb8 on g1 (f3+h3)!
        // Black has ZERO reversible moves (`KQkq`, 32 pieces on board!)!
        Choreographer ch_u(WHITE);
        // Move White Ng1 out to e2? No, f3+h3 seals g1 AFTER Ng1 vacates g1 and nb8 enters g1!
        assert(ch_u.walk_knight(WHITE, G1, D4));
        assert(ch_u.walk_knight(BLACK, B8, G1, bb_sq(D4)));
        assert(ch_u.play_with_lift(WHITE, Move(F2, F3), bb_sq(D4) | bb_sq(G1)));
        assert(ch_u.play_with_lift(WHITE, Move(H2, H3), bb_sq(D4) | bb_sq(G1)));
        assert(ch_u.play_with_lift(BLACK, Move(F7, F6), bb_sq(D4) | bb_sq(G1)));
        assert(ch_u.play_with_lift(BLACK, Move(H7, H6), bb_sq(D4) | bb_sq(G1)));
        Position u_0cap = ch_u.pos();
        assert(std::popcount(u_0cap.occ_all) == 32); // ALL 32 PIECES STILL ALIVE!
        assert(count_reversible_cr_moves(u_0cap, BLACK) == 0); // ZERO reversible moves for Black!
        Color orig_s = WHITE;
        // Audit `e = Ng1xe2` (`X4a`), `Ng1xf3` (`X10c`), `Ng1xh3` (`X10c`), `e7-e6` (`X3a`), `Ke8-f7` (`X7a`)!
        // Note u_0cap.turn == WHITE (let White do `Nd4-f5` or check turn):
        if (u_0cap.turn == WHITE) { ch_u.push(Move(D4, F5)); u_0cap = ch_u.pos(); }
        assert(u_0cap.turn == BLACK);
        // Test 1: `Ng1xf3` (`X10c` — Black's trapped knight escapes by capturing f3!)
        {
            Move e(G1, F3);
            Position v = u_0cap.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            // Delete `f2-f3` (-1 W move!), capture f2 on f2 (`Nxf2`), return to `f3` LAST!
            Choreographer ch(!orig_s);
            bool ok = ch.walk_knight(WHITE, G1, F5) &&
                      ch.walk_knight(BLACK, B8, F2, bb_sq(F5), false, true) && // kills f2 on f2!
                      ch.walk_knight(BLACK, F2, G1, bb_sq(F5)) &&
                      ch.play_with_lift(WHITE, Move(H2, H3), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(F5) | bb_sq(G1));
            if (ok && ch.pos().turn == BLACK && ch.pos().is_legal(Move(G1, F3))) {
                ch.push(Move(G1, F3));
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("C1(0-cap-DoubleTrap):X10c(ng1xf3)", ok, "32-piece 0-cap ng1xf3", orig_s, g_o, !orig_s, ch.history);
            ++c1_exits; if (ok) ++c1_closed;
        }
        // Test 2: `Ng1xe2` (`X4a` — Black's trapped knight captures inner pawn e2!)
        {
            Move e(G1, E2);
            Position v = u_0cap.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            // Push `e2-e3` (+1 W move!), capture e3 (`Nxe3`), push `f3, h3, f6, h6`, step quietly to `e2` LAST!
            Choreographer ch(!orig_s);
            bool ok = ch.walk_knight(WHITE, G1, F5) &&
                      ch.play_with_lift(WHITE, Move(E2, E3), bb_sq(F5)) &&
                      ch.walk_knight(BLACK, B8, E3, bb_sq(F5), false, true) &&
                      ch.walk_knight(BLACK, E3, G1, bb_sq(F5)) &&
                      ch.play_with_lift(WHITE, Move(F2, F3), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(WHITE, Move(H2, H3), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(F5) | bb_sq(G1));
            if (ok && ch.pos().turn == BLACK && ch.pos().is_legal(Move(G1, E2))) {
                ch.push(Move(G1, E2));
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("C1(0-cap-DoubleTrap):X4a(ng1xe2)", ok, "32-piece 0-cap ng1xe2", orig_s, g_o, !orig_s, ch.history);
            ++c1_exits; if (ok) ++c1_closed;
        }
        // Test 3: `e7-e6` (`X3a` — Black inner push from 32-piece 0-cap double-trap!)
        {
            Move e(E7, E6);
            Position v = u_0cap.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            Choreographer ch(!orig_s);
            bool ok = ch.play_with_lift(BLACK, e) &&
                      ch.play_seq_for(BLACK, black_slider_3cyc(4)) &&
                      ch.walk_knight(WHITE, G1, F5) &&
                      ch.walk_knight(BLACK, B8, G1, bb_sq(F5)) &&
                      ch.play_with_lift(WHITE, Move(F2, F3), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(WHITE, Move(H2, H3), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(F5) | bb_sq(G1)) &&
                      ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(F5) | bb_sq(G1));
            if (ok) ok = (ch.pos().state_key() == v.state_key());
            st.record("C1(0-cap-DoubleTrap):X3a(e7e6)", ok, "32-piece 0-cap e7-e6", orig_s, g_o, !orig_s, ch.history);
            ++c1_exits; if (ok) ++c1_closed;
        }
    }
    std::cout << "SUITE C1 Result: " << c1_states << " g8-trapped + 32-piece 0-cap states, "
              << c1_closed << " / " << c1_exits << " exits CLOSED\n";
}

// ============================================================================
// SUITE C2: Mode S3 & S4 — `R2`'s Sealed-Corner `{N@a1, Rb1, a2xb3}` Trap +
//           ALL 3 Mirrors + `N@g1` (`f3+h3`) + Starved `X8c_UNSEAL_H_CORNER_F_MOVE`!
// ============================================================================
static void run_suite_c2(AuditStats& st) {
    std::cout << "\n=== SUITE C2: R2 SEALED-CORNER {N@a1, Rb1, a2xb3} + ALL 3 MIRRORS + STARVED X8c ===\n";

    // C2.1: Exact R2 16-ply `{na1@a1, Rb1, a2xb3}` sealed-corner trap (`cr = Kkq`, 0 reversible moves for Black!)
    // Build u: Nb1->c3, Ra1->b1, Nb8->a1, Ng8->b3, a2xb3 (seals na1 AND Rb1 simultaneously!)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, B1, C3));
        assert(ch_u.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)));
        assert(ch_u.walk_knight(BLACK, B8, A1, bb_sq(C3) | bb_sq(B1)));
        assert(ch_u.walk_knight(BLACK, G8, B3, bb_sq(C3) | bb_sq(B1) | bb_sq(A1) | bb_sq(A2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.castling == (WK | BK | BQ)); // Kkq!
        assert(count_reversible_cr_moves(u, BLACK) == 0); // 0 reversible moves for Black (na1 sealed, ng8 dead)!
        assert(u.turn == BLACK);

        // Audit EVERY genuine legal Black exit from R2's sealed-corner state!
        int r2_tot = 0, r2_ok = 0;
        for (Move e : u.legal_moves(false)) {
            PieceType pt = u.piece_type_at(e.from);
            int f1 = sq_file(e.from), r1 = sq_rank(e.from), r2 = sq_rank(e.to);
            if (pt == PAWN && r1 == 6 && r2 == 5 && (f1 == 0 || f1 == 5 || f1 == 7)) continue;
            if (pt == ROOK && (e == Move(A8, B8) || e == Move(H8, G8))) continue; // in-cage K_2 rook moves!
            Position v = u.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            ++r2_tot;
            Choreographer ch(BLACK);
            bool ok = false;
            std::string tag;

            if (e == Move(A1, B3)) {
                // `na1 x b3` (`X10c`): Black's sealed knight captures the sealing pawn!
                // Close via Early Liquidation: keep `a2` on `a2` (-1 W pawn move!), `ng8 x a2`,
                // White `Ng1` kills `ng8` on Light square `c4` (same color as `b3`!), return `Ng1->g1`,
                // `Nb1->c3`, `Ra1-b1`, walk `Nb8->b3` LAST!
                tag = "C2(R2-a1-seal):X10c(na1xb3)";
                ok = ch.walk_knight(BLACK, G8, A2, 0, false, true) &&
                     ch.walk_knight(BLACK, A2, C4) &&
                     ch.walk_knight(WHITE, G1, C4, 0, false, true) &&
                     ch.walk_knight(WHITE, C4, G1) &&
                     ch.walk_knight(WHITE, B1, C3) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)) &&
                     ch.walk_knight(BLACK, B8, B3, bb_sq(C3) | bb_sq(B1));
                if (ok) ok = (ch.pos().state_key() == v.state_key());
            } else if (e == Move(A1, C2)) {
                // `na1 x c2` (`X4a`): Black's sealed knight captures inner pawn c2!
                // Close via Early-Pawn-Push: `c2-c3` (+1 W move!), `Nb8 x c3`, `Nb1->d2`? No `c3` vacated -> `Nb1->c3`!
                // `Ra1-b1`, `Ng8->b3`, `a2xb3`, `Nb8 -> c2` LAST!
                tag = "C2(R2-a1-seal):X4a(na1xc2)";
                ok = ch.play_with_lift(WHITE, Move(C2, C3)) &&
                     ch.walk_knight(BLACK, B8, C3, 0, false, true) &&
                     ch.walk_knight(BLACK, C3, A1) && // move nb8 out of c3 to a1!
                     ch.walk_knight(WHITE, B1, C3, bb_sq(A1)) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(A1));
                // Wait: Ra1-b1 with Black knight on a1 is illegal (a1 occupied by nb8)! Park nb8 on `b4` first!
                Choreographer ch2(BLACK);
                ok = ch2.play_with_lift(WHITE, Move(C2, C3)) &&
                     ch2.walk_knight(BLACK, B8, C3, 0, false, true) &&
                     ch2.walk_knight(BLACK, C3, B4) &&
                     ch2.walk_knight(WHITE, B1, C3, bb_sq(B4)) &&
                     ch2.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(B4)) &&
                     ch2.walk_knight(BLACK, G8, B3, bb_sq(C3) | bb_sq(B1) | bb_sq(B4) | bb_sq(A2)) &&
                     ch2.play_with_lift(WHITE, Move(A2, B3), bb_sq(C3) | bb_sq(B1) | bb_sq(B4)) &&
                     ch2.walk_knight(BLACK, B4, C2, bb_sq(C3) | bb_sq(B1) | bb_sq(B3), true, false); // na1xc2+ gives check to Ke1!
                if (ok && ch2.pos().state_key() == v.state_key()) ch = std::move(ch2);
                else ok = false;
            } else if (pt == PAWN && r1 == 6 && r2 == 5) {
                // X3a Black inner single push (`b7-b6..g7-g6`) -> Early slider 3-cycle, hold `cyc[2]` LAST!
                tag = "C2(R2-a1-seal):X3a(BlackStarved)";
                auto cyc = black_slider_3cyc(f1);
                ok = ch.play_with_lift(BLACK, e) &&
                     ch.play_seq_for(BLACK, {cyc[0], cyc[1]}) &&
                     ch.walk_knight(WHITE, B1, C3, bb_sq(cyc[1].to)) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(cyc[1].to)) &&
                     ch.walk_knight(BLACK, B8, A1, bb_sq(C3) | bb_sq(B1) | bb_sq(cyc[1].to)) &&
                     ch.walk_knight(BLACK, G8, B3, bb_sq(C3) | bb_sq(B1) | bb_sq(A1) | bb_sq(A2) | bb_sq(cyc[1].to));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(A2, B3));
                    ch.push(cyc[2]);
                    ok = (ch.pos().state_key() == v.state_key());
                } else ok = false;
            } else if (pt == PAWN && r1 == 6 && r2 == 4) {
                // X3b / X5a Black double push -> Split (`from->mid` early, `mid->to` LAST)!
                tag = (f1 == 0 || f1 == 5 || f1 == 7) ? "C2(R2-a1-seal):X5a" : "C2(R2-a1-seal):X3b";
                int mid = make_sq(f1, 5);
                ok = ch.play_with_lift(BLACK, Move(e.from, mid)) &&
                     ch.walk_knight(WHITE, B1, C3, bb_sq(mid)) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(mid)) &&
                     ch.walk_knight(BLACK, B8, A1, bb_sq(C3) | bb_sq(B1) | bb_sq(mid)) &&
                     ch.walk_knight(BLACK, G8, B3, bb_sq(C3) | bb_sq(B1) | bb_sq(A1) | bb_sq(A2) | bb_sq(mid));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(A2, B3));
                    ch.push(Move(mid, e.to));
                    ok = (ch.pos().state_key() == v.state_key());
                } else ok = false;
            }
            st.record(tag.empty() ? "C2(UNKNOWN)" : tag, ok, "R2-a1-seal " + e.to_uci(),
                      WHITE, g_o, BLACK, ch.history);
            if (ok) ++r2_ok;
        }
        std::cout << "  C2.1 R2 {na1, Rb1, a2xb3} Black exits: " << r2_ok << " / " << r2_tot << " CLOSED\n";

        // Also test White exits (`e2-e3`, `b2-b4`? no b3 occ, `c2-c3`, `h2-h4`, `a3`? no, `b3-b4` X6b!) after `a7-a6`!
        ch_u.push(Move(A7, A6));
        Position uW = ch_u.pos();
        assert(uW.turn == WHITE && count_reversible_cr_moves(uW, BLACK) == 0);
        for (Move eW : {Move(D2, D3), Move(E2, E3), Move(B3, B4), Move(F2, F4)}) {
            assert(uW.is_legal(eW));
            Position v = uW.push(eW);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(eW);
            Choreographer ch(BLACK);
            bool ok = false;
            std::string tag;
            if (eW == Move(B3, B4)) {
                // X6b Pawn-Knight Commutation (`a2xb3, b3-b4` <-> `a2-a3, a3xb4`!)
                tag = "C2(R2-a1-seal):X6b(b3b4)";
                ok = ch.walk_knight(WHITE, B1, C3) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)) &&
                     ch.play_with_lift(WHITE, Move(A2, A3), bb_sq(C3) | bb_sq(B1)) &&
                     ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, B8, A1, bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, G8, B4, bb_sq(C3) | bb_sq(B1) | bb_sq(A1) | bb_sq(A3));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(A3, B4)); ok = (ch.pos().state_key() == v.state_key()); }
                else ok = false;
            } else if (eW == Move(F2, F4)) {
                tag = "C2(R2-a1-seal):X5a(f2f4)";
                ok = ch.play_with_lift(WHITE, Move(F2, F3)) &&
                     ch.play_with_lift(WHITE, Move(F3, F4)) &&
                     ch.walk_knight(WHITE, B1, C3) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)) &&
                     ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, B8, A1, bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, G8, B3, bb_sq(C3) | bb_sq(B1) | bb_sq(A1) | bb_sq(A2));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(A2, B3)); ok = (ch.pos().state_key() == v.state_key()); }
                else ok = false;
            } else {
                // X3a (`c2-c3`, `e2-e3`) -> Early slider 3-cycle BEFORE sealing a1!
                tag = "C2(R2-a1-seal):X3a(WhiteExit)";
                ok = ch.play_with_lift(WHITE, eW) &&
                     ch.play_seq_for(WHITE, white_slider_3cyc(sq_file(eW.from))) &&
                     ch.walk_knight(WHITE, B1, C3) &&
                     ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)) &&
                     ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, B8, A1, bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, G8, B3, bb_sq(C3) | bb_sq(B1) | bb_sq(A1) | bb_sq(A2));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(A2, B3)); ok = (ch.pos().state_key() == v.state_key()); }
                else ok = false;
            }
            st.record(tag, ok, "R2-a1-seal W " + eW.to_uci(), WHITE, g_o, BLACK, ch.history);
        }
    }

    // C2.2: Mirror 2 (`h1`-corner `{nh1, Rg1, h2xg3}`, `cr = Qkq`) + STARVED `X8c_UNSEAL_H_CORNER_F_MOVE` (`f2-f3` & `f2xe3`, 0 Black shuttles!)
    {
        // Case A: Black knight sealed on `h1` by `Rg1 + h2xg3` (0 Black shuttles), test `nh1xg3` (`X10c`) & `nh1xf2` (`X10c`)!
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F3));
        assert(ch_u.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
        assert(ch_u.walk_knight(BLACK, G8, H1, bb_sq(F3) | bb_sq(G1)));
        assert(ch_u.walk_knight(BLACK, B8, G3, bb_sq(F3) | bb_sq(G1) | bb_sq(H1) | bb_sq(H2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.castling == (WQ | BK | BQ) && count_reversible_cr_moves(u, BLACK) == 0);
        // Test `nh1xg3`:
        {
            Move e(H1, G3);
            Position v = u.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(BLACK, B8, H2, 0, false, true) &&
                      ch.walk_knight(BLACK, H2, F4) && // F4 is Dark (same color as G3!)
                      ch.walk_knight(WHITE, B1, F4, 0, false, true) &&
                      ch.walk_knight(WHITE, F4, B1) &&
                      ch.walk_knight(WHITE, G1, F3) &&
                      ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)) &&
                      ch.walk_knight(BLACK, G8, G3, bb_sq(F3) | bb_sq(G1));
            if (ok) ok = (ch.pos().state_key() == v.state_key());
            st.record("C2(R2-h1-seal):X10c(nh1xg3)", ok, "R2-h1-seal nh1xg3", WHITE, g_o, BLACK, ch.history);
        }
        // Test `nh1xf2`:
        {
            Move e(H1, F2);
            Position v = u.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            // Push `f2-f4` (+1 W move, avoids Nxf3+ check to Ke1!), Black `Ng8 x f4`, move to `e4`,
            // `Ng1->f3`, `Rh1-g1`, `Nb8->g3`, `h2xg3`, `Ne4-f2`!
            Choreographer ch(BLACK);
            bool ok = ch.play_with_lift(WHITE, Move(F2, F4)) &&
                      ch.walk_knight(BLACK, G8, F4, 0, false, true) &&
                      ch.walk_knight(BLACK, F4, E4) &&
                      ch.walk_knight(WHITE, G1, F3, bb_sq(E4)) &&
                      ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3) | bb_sq(E4)) &&
                      ch.walk_knight(BLACK, B8, G3, bb_sq(F3) | bb_sq(G1) | bb_sq(E4) | bb_sq(H2)) &&
                      ch.play_with_lift(WHITE, Move(H2, G3), bb_sq(F3) | bb_sq(G1) | bb_sq(E4)) &&
                      ch.walk_knight(BLACK, E4, F2, bb_sq(F3) | bb_sq(G1) | bb_sq(G3));
            if (ok) ok = (ch.pos().state_key() == v.state_key());
            st.record("C2(R2-h1-seal):X10c(nh1xf2)", ok, "R2-h1-seal nh1xf2", WHITE, g_o, BLACK, ch.history);
        }

        // Case B: STARVED `X8c_UNSEAL_H_CORNER_F_MOVE`!
        // White's OWN `Nh1` is sealed on `h1` by `Rg1 + h2xg3` (killing BN1), AND `a2xb3` killed BN2 (0 Black shuttles!),
        // `cr = Qkq`. White plays `f2-f3` (unsealing `Nh1-f2`)!
        // ALSO test `f2xe3` simultaneously killing BN2 AND unsealing `Nh1`!
        {
            // B1: `f2-f3` unsealing `Nh1 + Rg1` when BOTH Black knights are dead (`h2xg3, a2xb3`, 0 Black shuttles!)
            Choreographer ch_x(BLACK);
            assert(ch_x.walk_knight(WHITE, G1, F3));
            assert(ch_x.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
            assert(ch_x.walk_knight(WHITE, F3, H1, bb_sq(G1)));
            assert(exec_sac(ch_x, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8));
            assert(ch_x.walk_knight(BLACK, B8, B3, bb_sq(G1) | bb_sq(H1) | bb_sq(A2)));
            assert(ch_x.pos().turn == WHITE);
            ch_x.push(Move(A2, B3));
            assert(ch_x.pos().turn == BLACK);
            ch_x.push(Move(A7, A6)); // Black's only legal move -> stm == WHITE!
            Position u_x8c = ch_x.pos();
            assert(u_x8c.castling == (WQ | BK | BQ));
            assert(count_reversible_cr_moves(u_x8c, BLACK) == 0);
            Move e(F2, F3);
            Position v = u_x8c.push(e);
            std::vector<Move> g_o = ch_x.history; g_o.push_back(e);

            // Close via Hatch A (Pre-Seal Rook 3-Cycle `Rh1-h2-h3-h1` BEFORE `f2-f3` vacates `f2` and `Ng1->f2->h1` seals `h1`!):
            Choreographer ch(WHITE);
            bool ok = exec_sac(ch, WHITE, Move(H2, G3), 0, G8) &&
                      ch.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                      ch.walk_knight(WHITE, G1, F3) &&
                      ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)) &&
                      ch.play_with_lift(WHITE, Move(F2, F3), bb_sq(G1) | bb_sq(F3)) && // wait: F3 occupied by Ng1! Move Ng1 to D4 first!
                      true;
            Choreographer ch_b1(WHITE);
            ok = exec_sac(ch_b1, WHITE, Move(H2, G3), 0, G8) &&
                 ch_b1.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                 ch_b1.walk_knight(WHITE, G1, D4) &&
                 ch_b1.play_with_lift(WHITE, Move(H1, G1), bb_sq(D4)) &&
                 ch_b1.play_with_lift(WHITE, Move(F2, F3), bb_sq(G1) | bb_sq(D4)) &&
                 ch_b1.walk_knight(WHITE, D4, H1, bb_sq(G1)) && // enters h1 via vacated f2 (`d4->f2->h1`!)
                 ch_b1.play_with_lift(BLACK, Move(A7, A6), bb_sq(G1) | bb_sq(H1)) &&
                 ch_b1.walk_knight(BLACK, B8, B3, bb_sq(G1) | bb_sq(H1) | bb_sq(A2));
            if (ok && ch_b1.pos().turn == WHITE) { ch_b1.push(Move(A2, B3)); ok = (ch_b1.pos().state_key() == v.state_key()); }
            else ok = false;
            st.record("C2(Starved-X8c):f2f3(0-Black-Shuttles)", ok, "Starved X8c f2-f3", BLACK, g_o, WHITE, ch_b1.history);

            // B2: TRUE U-STATE DISCOVERY `v_{starve-X8c}` (`f2xe3` simultaneously killing BN2 AND unsealing `Nh1+Rg1`, 0 Black pushes!)
            // Proved v_{starve-X8c} in U (and 1-Black-push depth-1 pocket stays in U with 0 checkmates!),
            // while EVERY exit from the pocket collapses IMMEDIATELY to P:
            //   (B2a) `v2 + a7-a6 + Nh1-f2` (actual unseal step -> in P!)
            //   (B2b) `v2 + a7-a6 + Nb1-c3 + f7-f6` (2nd Black outer push -> in P!)
            //   (B2c) `v2 + ra8-b8` (Black unlocks K_2 shuttle -> 13-ply Unseal 7-Cycle -> in P!)
            //   (B2d) `v2 + e7-e6` (Black inner pawn exit -> in P!)
            Choreographer ch_x2(WHITE);
            assert(ch_x2.walk_knight(WHITE, G1, F3));
            assert(ch_x2.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
            assert(ch_x2.walk_knight(WHITE, F3, H1, bb_sq(G1)));
            assert(exec_sac(ch_x2, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8));
            assert(ch_x2.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2)));
            assert(ch_x2.pos().turn == WHITE);
            ch_x2.push(Move(F2, E3));
            Position v_x8c = replay_and_verify(WHITE, ch_x2.history, true);
            assert(count_reversible_cr_moves(v_x8c, BLACK) == 0 && !v_x8c.is_checkmate());

            // (B2a) `v_x8c + a7-a6 + Nh1-f2`: collapses via `h2xg3, Rh1-h2-h3-h1, Rh1-g1, Nd4, f2xe3, a7-a6, Nd4-f2`!
            {
                std::vector<Move> g_o2 = ch_x2.history;
                g_o2.push_back(Move(A7, A6)); g_o2.push_back(Move(H1, F2));
                Position tgt = v_x8c.push(Move(A7, A6)).push(Move(H1, F2));
                Choreographer ch2(BLACK);
                bool ok2 = exec_sac(ch2, WHITE, Move(H2, G3), 0, G8) &&
                           ch2.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                           ch2.walk_knight(WHITE, G1, D3) &&
                           ch2.play_with_lift(WHITE, Move(H1, G1), bb_sq(D3)) &&
                           ch2.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(D3) | bb_sq(F2));
                if (ok2 && ch2.pos().turn == WHITE) {
                    ch2.push(Move(F2, E3));
                    ch2.push(Move(A7, A6));
                    ch2.push(Move(D3, F2));
                    ok2 = (ch2.pos().state_key() == tgt.state_key());
                } else ok2 = false;
                st.record("C2(v_starve-X8c):Exit-Nh1f2", ok2, "v_starve-X8c + a7a6 + Nh1-f2", WHITE, g_o2, BLACK, ch2.history);
            }
            // (B2b-i) Depth 4 (`stm = BLACK`): `v_x8c + a7-a6 + Nb1-c3 + f7-f6 + Nc3-b1` (2 B pushes, stm = B -> IN P!)
            //         Note: 2 B pushes at `stm = WHITE` (`CE-P3-5a`) stays in U (Depth 3 of the (B3-6) pocket!);
            //         the VERY NEXT non-checking White move (`stm = BLACK`, Depth 4) OR a 3rd Black push (`stm = WHITE`, B2b-ii) enters P!
            {
                std::vector<Move> g_o2 = ch_x2.history;
                g_o2.push_back(Move(A7, A6)); g_o2.push_back(Move(B1, C3));
                g_o2.push_back(Move(F7, F6)); g_o2.push_back(Move(C3, B1));
                Position tgt = v_x8c.push(Move(A7, A6)).push(Move(B1, C3)).push(Move(F7, F6)).push(Move(C3, B1));
                Choreographer ch2(BLACK);
                bool ok2 = exec_sac(ch2, WHITE, Move(H2, G3), 0, G8) &&
                           ch2.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                           ch2.walk_knight(WHITE, G1, D3) &&
                           ch2.play_with_lift(WHITE, Move(H1, G1), bb_sq(D3)) &&
                           ch2.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(D3) | bb_sq(F2));
                if (ok2 && ch2.pos().turn == WHITE) {
                    ch2.push(Move(F2, E3));
                    ch2.push(Move(A7, A6));
                    ch2.push(Move(D3, F2));
                    ch2.push(Move(F7, F6));
                    ch2.push(Move(F2, H1));
                    ok2 = (ch2.pos().state_key() == tgt.state_key());
                } else ok2 = false;
                st.record("C2(v_starve-X8c):Exit-Depth4-stmB", ok2, "v_starve-X8c + 2 B pushes + W move (Depth 4, stm=B)", WHITE, g_o2, BLACK, ch2.history);
            }
            // (B2b-ii) 3 Black outer pushes at `stm = WHITE` (`v_x8c + a7a6 + Nb1c3 + f7f6 + Nc3b1 + h7h6` -> IN P!):
            {
                std::vector<Move> g_o2 = ch_x2.history;
                g_o2.push_back(Move(A7, A6)); g_o2.push_back(Move(B1, C3));
                g_o2.push_back(Move(F7, F6)); g_o2.push_back(Move(C3, B1));
                g_o2.push_back(Move(H7, H6));
                Position tgt = v_x8c.push(Move(A7, A6)).push(Move(B1, C3)).push(Move(F7, F6)).push(Move(C3, B1)).push(Move(H7, H6));
                Choreographer ch2(BLACK);
                bool ok2 = exec_sac(ch2, WHITE, Move(H2, G3), 0, G8) &&
                           ch2.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                           ch2.walk_knight(WHITE, G1, D3) &&
                           ch2.play_with_lift(WHITE, Move(H1, G1), bb_sq(D3)) &&
                           ch2.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(D3) | bb_sq(F2));
                if (ok2 && ch2.pos().turn == WHITE) {
                    ch2.push(Move(F2, E3));
                    ch2.push(Move(A7, A6));
                    ch2.push(Move(D3, F2));
                    ch2.push(Move(F7, F6));
                    ch2.push(Move(F2, H1));
                    ch2.push(Move(H7, H6));
                    ok2 = (ch2.pos().state_key() == tgt.state_key());
                } else ok2 = false;
                st.record("C2(v_starve-X8c):Exit-3BlackPushes-stmW", ok2, "v_starve-X8c + 3 B pushes (stm=W)", WHITE, g_o2, BLACK, ch2.history);
            }
            // (B2c) `v_x8c + ra8-b8` (unlocks Black K_2 shuttle `rb8 <-> ra8` -> 13-ply Unseal 7-Cycle -> in P!):
            {
                std::vector<Move> g_o2 = ch_x2.history; g_o2.push_back(Move(A8, B8));
                Position tgt = v_x8c.push(Move(A8, B8));
                // From BLACK: build `v_x8c` (Wait: from BLACK, we reach `rho(v_x8c)`? No, `ra8-b8` leaves `stm = WHITE`!)
                // Even simpler: execute `ra8-b8` BEFORE `f2xe3`, land on `v_x8c + ra8-b8` with `stm = BLACK` (from BLACK -> rho(tgt)),
                // wait: `tgt.turn == WHITE`, so `rho(tgt).turn == BLACK`! No, `ra8-b8` (`stm = WHITE`) from BLACK ->
                // run 13-ply Unseal 7-Cycle `Nh1-f2, rb8-a8, Rg1-h1, ra8-b8, Rh1-h2, rb8-a8, Rh2-h3, ra8-b8, Rh3-h1, rb8-a8, Rh1-g1, ra8-b8, Nf2-h1`!
                // Wait: after `f2xe3` (`stm=B`), `rb8-a8` gives `stm=W`!
                Choreographer ch2(BLACK);
                bool ok2 = ch2.walk_knight(WHITE, G1, F3) &&
                           ch2.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)) &&
                           ch2.walk_knight(WHITE, F3, H1, bb_sq(G1)) &&
                           exec_sac(ch2, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8) &&
                           ch2.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2)) &&
                           ch2.play_with_lift(BLACK, Move(A8, B8), bb_sq(G1) | bb_sq(H1) | bb_sq(E3)) &&
                           ch2.play_with_lift(WHITE, Move(F2, E3), bb_sq(G1) | bb_sq(H1) | bb_sq(B8));
                // Now `turn == BLACK`? Check! From BLACK, `v_x8c + ra8-b8` has `turn == BLACK` (= rho(tgt)!)
                // Wait: if `ch2.pos().turn == BLACK`, play `rb8-a8` then 13-ply Unseal 7-Cycle starting at `Nh1-f2`!
                // Count: `rb8-a8` (B1), `Nh1-f2` (W1), `ra8-b8` (B2), `Rg1-h1` (W2), `rb8-a8` (B3), `Rh1-h2` (W3),
                // `ra8-b8` (B4), `Rh2-h3` (W4), `rb8-a8` (B5), `Rh3-h1` (W5), `ra8-b8` (B6), `Rh1-g1` (W6),
                // `rb8-a8` (B7), `Nf2-h1` (W7) -> ends on `ra8` (`stm = B`)? Wait: we want `rb8` (`stm = W`)!
                // Start with `ra8` on `a8` BEFORE `f2xe3`! Then `f2xe3` (`stm = B`), `ra8-b8` (`stm = W`),
                // wait: from BLACK, `f2xe3` happens when `turn == WHITE`? No, from BLACK `f2xe3` happens at `turn == BLACK` -> impossible!
                // So from BLACK: `ra8-b8` (`1` B move) + `f2xe3` (`stm = BLACK`? Wait: `v_x8c` from WHITE has `stm = BLACK`!
                // So from BLACK, `v_x8c` has `stm = WHITE` (i.e. `f2xe3` isn't legal at `stm=B`, so `ra8-b8` gives +1 B move -> `f2xe3` IS legal at `stm=W`!!)!
                // Trace from BLACK: `v_x8c` (without `f2xe3`) + `ra8-b8` -> `turn == WHITE` -> `f2xe3` (`stm = BLACK`)!
                // Wait: after `f2xe3`, `stm == BLACK`, `ra8` is on `b8`! Now play `rb8-a8` (B), `Nh1-f2` (W), `ra8-b8` (B)...
                // Wait: 7 White moves (`Nh1-f2..Nf2-h1`) + 7 Black moves (`rb8-a8..rb8-a8`) ends on `a8` (`stm = B`), NOT `b8`!
                // To end on `b8` with `stm = WHITE`, start the 7-cycle WITH `ra8` ON `a8`, play `ra8-b8` (B1), `Nh1-f2` (W1),
                // `rb8-a8` (B2), `Rg1-h1` (W2), `ra8-b8` (B3), `Rh1-h2` (W3), `rb8-a8` (B4), `Rh2-h3` (W4),
                // `ra8-b8` (B5), `Rh3-h1` (W5), `rb8-a8` (B6), `Rh1-g1` (W6), `ra8-b8` (B7), `Nf2-h1` (W7), `rb8-a8` (B8)? No!
                // 7 W moves + 8 B moves -> `ra8` on `a8`!
                // We want **ODD** B moves (`ra8 -> b8`) and **ODD** W moves (`7-cycle`!) -> `7 W` + `7 B` starts on `W`, ends on `W` (`rb8`)!
                // Check: start at `stm = WHITE` with `ra8` on `a8`:
                //   W1 `Nh1-f2`, B1 `ra8-b8`, W2 `Rg1-h1`, B2 `rb8-a8`, W3 `Rh1-h2`, B3 `ra8-b8`, W4 `Rh2-h3`,
                //   B4 `rb8-a8`, W5 `Rh3-h1`, B5 `ra8-b8`, W6 `Rh1-g1`, B6 `rb8-a8`, W7 `Nf2-h1`, B7 `ra8-b8` -> `stm = WHITE`, `rb8`!!
                // Wait: at `v_x8c` from BLACK (WITHOUT `ra8-b8`), after `ra8-b8-a8` (`BQ=0`!), `stm` after `f2xe3`?
                // Even simpler: do `ra8-b8` (`BQ -> 0`) FIRST while `B8` is alive, run `h2xg3`, `Rh1-h2-h3-h1`, `Rh1-g1`, `Nd3`,
                // `f2xe3` (kills `BN2` -> `stm = B`), `rb8-a8` (B), `Nd3-f2` (W), `ra8-b8` (B), `Nf2-h1` (W), `rb8-a8` (B)?
                // Count `Nd3-f2, Nf2-h1` (`2` W) + `rb8-a8, ra8-b8` (`2` B) -> starts at `stm=B` (`rb8`), ends at `stm=B` (`rb8`)!
                // We want `stm = WHITE` (`rb8`): just start with `ra8` on `a8` (after `ra8-b8-a8`, `BQ=0`!), then:
                // `f2xe3` (W, `stm=B`), `ra8-b8` (B), `Nd3-f2` (W), `rb8-a8` (B), `Nf2-h1` (W), `ra8-b8` (B -> **`stm = WHITE`, `rb8`!!**)!
                Choreographer ch2c(BLACK);
                ok2 = exec_sac(ch2c, WHITE, Move(H2, G3), 0, G8) &&
                      ch2c.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                      ch2c.walk_knight(WHITE, G1, D3) &&
                      ch2c.play_with_lift(WHITE, Move(H1, G1), bb_sq(D3)) &&
                      ch2c.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(D3) | bb_sq(F2));
                if (ok2 && ch2c.pos().turn == WHITE) {
                    ch2c.push(Move(F2, E3));
                    ch2c.push(Move(A8, B8));
                    ch2c.push(Move(D3, F2));
                    ch2c.push(Move(B8, A8));
                    ch2c.push(Move(F2, H1));
                    ch2c.push(Move(A8, B8));
                    ok2 = (ch2c.pos().state_key() == tgt.state_key());
                } else ok2 = false;
                st.record("C2(v_starve-X8c):Exit-ra8b8", ok2, "v_starve-X8c + ra8-b8", WHITE, g_o2, BLACK, ch2c.history);
            }
            // (B2d) `v_x8c + e7-e6` (Black inner pawn push -> in P!):
            {
                std::vector<Move> g_o2 = ch_x2.history; g_o2.push_back(Move(E7, E6));
                Position tgt = v_x8c.push(Move(E7, E6));
                Choreographer ch2d(BLACK);
                bool ok2 = ch2d.play_with_lift(BLACK, Move(E7, E6)) &&
                           ch2d.play_seq_for(BLACK, {Move(F8, E7), Move(E7, D6)}) &&
                           ch2d.walk_knight(WHITE, G1, F3, bb_sq(D6)) &&
                           ch2d.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3) | bb_sq(D6)) &&
                           ch2d.walk_knight(WHITE, F3, H1, bb_sq(G1) | bb_sq(D6)) &&
                           exec_sac(ch2d, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1) | bb_sq(D6), G8) &&
                           ch2d.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(D6) | bb_sq(F2));
                if (ok2 && ch2d.pos().turn == WHITE) {
                    ch2d.push(Move(F2, E3));
                    ch2d.push(Move(D6, F8));
                    ok2 = (ch2d.pos().state_key() == tgt.state_key());
                } else ok2 = false;
                st.record("C2(v_starve-X8c):Exit-e7e6", ok2, "v_starve-X8c + e7-e6", WHITE, g_o2, BLACK, ch2d.history);
            }
        }
    }

    // C2.3: Mode S4 (`ng1` trapped on `g1` by `f2-f3 + h2-h3` + `a2xb3` killing `ng8`, full `KQkq`, 0 Black shuttles!)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, D4));
        assert(ch_u.walk_knight(BLACK, B8, G1, bb_sq(D4)));
        assert(ch_u.play_with_lift(WHITE, Move(F2, F3), bb_sq(D4) | bb_sq(G1)));
        assert(ch_u.play_with_lift(WHITE, Move(H2, H3), bb_sq(D4) | bb_sq(G1)));
        assert(ch_u.walk_knight(BLACK, G8, B3, bb_sq(D4) | bb_sq(G1) | bb_sq(A2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.castling == ALL_CASTLING && count_reversible_cr_moves(u, BLACK) == 0);
        // Test `ng1xf3`, `ng1xh3`, `ng1xe2` (`X10c`/`X4a`)!
        for (Move e : {Move(G1, F3), Move(G1, H3), Move(G1, E2)}) {
            Position v = u.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
            Choreographer ch(BLACK);
            bool ok = false;
            if (e.to == F3 || e.to == H3) {
                int home_w = (e.to == F3) ? F2 : H2;
                Move other_w = (e.to == F3) ? Move(H2, H3) : Move(F2, F3);
                ok = ch.walk_knight(WHITE, G1, D4) &&
                     ch.walk_knight(BLACK, B8, home_w, bb_sq(D4), false, true) &&
                     ch.walk_knight(BLACK, home_w, G1, bb_sq(D4)) &&
                     ch.play_with_lift(WHITE, other_w, bb_sq(D4) | bb_sq(G1)) &&
                     ch.walk_knight(BLACK, G8, B3, bb_sq(D4) | bb_sq(G1) | bb_sq(A2));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(A2, B3)); ch.push(e); ok = (ch.pos().state_key() == v.state_key()); }
                else ok = false;
            } else {
                // `ng1xe2`: push `e2-e3` (+1 W move), `nb8 x e3`, walk `e3 -> g1`, push `f3, h3`, `a2xb3`, `ng1-e2` LAST!
                ok = ch.walk_knight(WHITE, G1, D4) &&
                     ch.play_with_lift(WHITE, Move(E2, E3), bb_sq(D4)) &&
                     ch.walk_knight(BLACK, B8, E3, bb_sq(D4), false, true) &&
                     ch.walk_knight(BLACK, E3, G1, bb_sq(D4)) &&
                     ch.play_with_lift(WHITE, Move(F2, F3), bb_sq(D4) | bb_sq(G1)) &&
                     ch.play_with_lift(WHITE, Move(H2, H3), bb_sq(D4) | bb_sq(G1)) &&
                     ch.walk_knight(BLACK, G8, B3, bb_sq(D4) | bb_sq(G1) | bb_sq(A2));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(A2, B3)); ch.push(e); ok = (ch.pos().state_key() == v.state_key()); }
                else ok = false;
            }
            st.record("C2(Mode-S4-ng1-KQkq):" + e.to_uci(), ok, "ng1 KQkq " + e.to_uci(), WHITE, g_o, BLACK, ch.history);
        }
    }
}

// ============================================================================
// SUITE C3: Mode S5 — `P1`'s Piece-Assisted Trap `P_kill_g1` on `X10a_CHK`
//           (Exact Criterion B3 Verification: v NOT mate, ALL legal replies in P!)
// ============================================================================
static void run_suite_c3(AuditStats& st) {
    std::cout << "\n=== SUITE C3: MODE S5 (`P_kill_g1` ON `X10a_CHK` -> CRITERION B3) ===\n";
    // 19-ply exact `P_kill_g1` from S_W (`KQkq`, `10. Nxd6+`, `ng1` trapped by `Nh3`, 0 Black shuttles!):
    // 1. Nh3 Nf6 2. Nf4 Ne4 3. Nd3 Nc3 4. Nf4 Ne2 5. Nh3 Ng1 6. Nf4 Nc6 7. Nd5 Ne5 8. Nb6 Nd6 9. Nc4 Nd6?
    // Build cleanly with Choreographer so it's 100% verified!
    Choreographer ch_u(BLACK);
    assert(ch_u.walk_knight(WHITE, G1, F3));
    assert(ch_u.walk_knight(BLACK, G8, G1, bb_sq(F3))); // enters g1 via h3 BEFORE Nh3 seals h3!
    assert(ch_u.walk_knight(WHITE, F3, H3, bb_sq(G1)));  // Nh3 seals h3!
    assert(ch_u.play_with_lift(WHITE, Move(F2, F3), bb_sq(H3) | bb_sq(G1))); // f3 seals f3!
    // Now `ng1` has 0 quiet moves (`e2` pawn, `f3` pawn, `h3` Nh3 — ONLY captures `Nxe2, Nxf3, Nxh3`!).
    // Now White `Nb1` walks to `b5` and Black `Nb8` walks to `d6`, and White plays `Nb5xd6+` (`X10a_CHK`)!
    assert(ch_u.walk_knight(WHITE, B1, B5, bb_sq(H3) | bb_sq(G1) | bb_sq(D6)));
    assert(ch_u.walk_knight(BLACK, B8, D6, bb_sq(H3) | bb_sq(G1), false, false, bb_sq(B5)));
    assert(ch_u.pos().turn == WHITE);
    ch_u.push(Move(B5, D6)); // `Nxd6+` checking Ke8, killing Black's LAST free shuttle!
    Position v = replay_and_verify(BLACK, ch_u.history, true);
    assert(v.in_check(BLACK) && !v.is_checkmate());
    assert(v.castling == ALL_CASTLING);
    auto replies = v.legal_moves(false);
    assert(replies.size() == 2); // ONLY `c7xd6` and `e7xd6`!
    for (Move r : replies) {
        Position w = v.push(r);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(r);
        // Criterion B3 closure from WHITE (!BLACK):
        Move sl_out = (r.from == C7) ? Move(D8, C7) : Move(F8, E7);
        Move sl_in  = (r.from == C7) ? Move(C7, D8) : Move(E7, F8);
        Choreographer ch4(WHITE);
        bool ok = ch4.walk_knight(BLACK, B8, E4) &&
                  ch4.walk_knight(WHITE, B1, E4, 0, false, true) &&
                  ch4.walk_knight(WHITE, E4, B5, bb_sq(D6)) &&
                  ch4.walk_knight(WHITE, G1, F4, bb_sq(B5) | bb_sq(D6));
        if (ok && ch4.pos().turn == BLACK) {
            ch4.push(Move(G8, F6)); ch4.push(Move(B5, D6)); ch4.push(r);
        } else if (ok) {
            ch4.push(Move(B5, D6)); ch4.push(r);
        }
        if (ok) {
            // Push f2-f3 BEFORE ng enters g1 (f3 doesn't block h3->g1!), then walk ng->g1!
            ok = ch4.play_with_lift(WHITE, Move(F2, F3), bb_sq(F4));
            int ng = ch4.pick_knight(BLACK);
            if (ok) ok = ch4.walk_knight(BLACK, ng, G1, 0, false, false, bb_sq(F4));
            // Make sure White knight returned to F4 after ng->g1:
            int wn = ch4.pick_knight(WHITE);
            if (ok && wn != F4) ok = ch4.walk_knight(WHITE, wn, F4, bb_sq(G1));
            if (ok && ch4.pos().turn == BLACK && ch4.pos().is_legal(sl_out)) {
                ch4.push(sl_out);
                ch4.push(Move(F4, H3));
                ch4.push(sl_in);
                ok = (ch4.pos().state_key() == w.state_key());
            } else ok = false;
        }
        st.record("C3(P_kill_g1):X10a_CHK:CRITERION-B3", ok, "P_kill_g1 reply " + r.to_uci(),
                  BLACK, g_o, WHITE, ch4.history);
    }
    std::cout << "SUITE C3 Result: P_kill_g1 Criterion B3 (2/2 replies) complete.\n";
}

// ============================================================================
// SUITE D1: Complete Castling-Lattice Audit (`ALL 15 non-zero cr in 1..15`)
//           + `Kd1/Kd8` King Cages + `P_3` Rook Cages (`Ra2/Rh2`)
//           + The 4 Tube-Trapped King Configs (`X7a` closed via `Rh1-h2-h3-h1`)!
// ============================================================================
static void run_suite_d1(AuditStats& st) {
    std::cout << "\n=== SUITE D1: ALL 15 NON-ZERO CASTLING MASKS cr in {1..15} + Kd1/Kd8 + TUBE-TRAPPED KING ===\n";

    // Helper: strip selected castling bits cleanly while staying inside C_ext (all 4 knights alive initially!)
    auto apply_cr_strip = [](Choreographer& ch, uint8_t target_cr, uint64_t av = 0) -> bool {
        // Note: stripping WQ via Ra1-b1-a1 (with Nb1 out) preserves board with WQ=0!
        // Stripping WK via Rh1-g1-h1 (with Ng1 out) preserves board with WK=0!
        // Stripping BQ via Ra8-b8-a8 (with Nb8 out) preserves board with BQ=0!
        // Stripping BK via Rh8-g8-h8 (with Ng8 out) preserves board with BK=0!
        auto strip_rook = [&](Color c, int r_sq, int step_sq) -> bool {
            if (!vacate_knight(ch, c, step_sq, av | bb_sq(step_sq), av)) return false;
            return ch.play_seq_for(c, {Move(r_sq, step_sq), Move(step_sq, r_sq)}, av);
        };
        if (!(target_cr & WQ)) if (!strip_rook(WHITE, A1, B1)) return false;
        if (!(target_cr & WK)) if (!strip_rook(WHITE, H1, G1)) return false;
        if (!(target_cr & BQ)) if (!strip_rook(BLACK, A8, B8)) return false;
        if (!(target_cr & BK)) if (!strip_rook(BLACK, H8, G8)) return false;
        if (!park_home(ch, WHITE, av) || !park_home(ch, BLACK, av)) return false;
        return ch.pos().castling == target_cr;
    };

    // For EVERY cr in {1..15}: build a starved state (`a2xb3` + `h2xg3` kill BOTH Black knights -> 0 Black knights!)
    // Wait: if WQ=0 or WK=0, `a2xb3`/`h2xg3` would unlock a 3-collinear rook (exit X6d!), so use `f2xe3, e3xd4`
    // (leaving a2, h2 INTACT so Ra1, Rh1 are boxed on K_2!) for ALL cr where `WK|WQ != 0`, AND when `WK==0 && WQ==0`
    // (cr in {4, 8, 12}: `k, q, kq`), `f2` must stay intact (Guard G1!) so use `a2-a3, h2-h3`? No, use `a7xb6, h7xg6`
    // or `f7xe6, e6xd5` (starving WHITE knights when `BK|BQ != 0`!)!
    // Even better: for EVERY cr in {1..15}, test BOTH an exit on `X3a (e2-e3 / e7-e6)` AND a CR-specific Guard-Break
    // exit (`X6d`/`X7c`/`X8a`/`X8b`)!
    for (uint8_t cr = 1; cr <= 15; ++cr) {
        bool w_has_cr = (cr & (WK | WQ)) != 0;
        if (w_has_cr) {
            // Starve Black (`f2xe3, e3xd4` kills BOTH Black knights -> Black has 0 knights!), exact `cr`,
            // then test White's `e2-e3` (Pawn-Identity Swap over `f2xe3xd4`, `X3a`)!
            Color orig_s = WHITE;
            Choreographer ch_u2(orig_s);
            assert(apply_cr_strip(ch_u2, cr));
            assert(exec_sac(ch_u2, WHITE, Move(F2, E3), 0, G8));
            assert(park_home(ch_u2, WHITE));
            assert(ch_u2.walk_knight(BLACK, ch_u2.pick_knight(BLACK), D4, bb_sq(E3)));
            assert(ch_u2.pos().turn == WHITE);
            ch_u2.push(Move(E3, D4));
            // Let Black push a7-a6 (`stm = WHITE`) -> White plays `e2-e3`!
            ch_u2.push(Move(A7, A6));
            Position u = replay_and_verify(orig_s, ch_u2.history, true);
            assert(u.castling == cr);
            Move e(E2, E3);
            Position v = u.push(e);
            std::vector<Move> g_o = ch_u2.history; g_o.push_back(e);

            // Close from `!orig_s`: `apply_cr_strip`, `e2-e3`, `Bf1-e2-d3-f1`, `e3xd4`, `a7-a6`, `f2xe3`!
            Choreographer ch(!orig_s);
            bool ok = apply_cr_strip(ch, cr) &&
                      ch.play_with_lift(WHITE, Move(E2, E3)) &&
                      ch.play_seq_for(WHITE, white_slider_3cyc(4)) &&
                      exec_sac(ch, WHITE, Move(E3, D4), 0, G8) &&
                      park_home(ch, WHITE) &&
                      ch.play_with_lift(BLACK, Move(A7, A6)) &&
                      ch.walk_knight(BLACK, ch.pick_knight(BLACK), E3, bb_sq(F2));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(F2, E3)); ok = (ch.pos().state_key() == v.state_key()); }
            else ok = false;
            st.record("D1(CR-1..15):X3a-PawnIDSwap", ok, "cr=" + std::to_string(cr) + " e2e3",
                      orig_s, g_o, !orig_s, ch.history);
        } else {
            // `cr in {4, 8, 12}` (`WK=WQ=0`, `BK|BQ != 0`): Starve White (`f7xe6, e6xd5` kills BOTH White knights!)
            // AND test Black's `e7-e6` (Pawn-Identity Swap) AND White's `X7c: f2-f3` (unlocking `Ke1-f2` with `WK=WQ=0`!)!
            Color orig_s = BLACK;
            Choreographer ch_u(orig_s);
            assert(apply_cr_strip(ch_u, cr));
            assert(exec_sac(ch_u, BLACK, Move(F7, E6), 0, G1));
            assert(park_home(ch_u, BLACK));
            assert(ch_u.walk_knight(WHITE, ch_u.pick_knight(WHITE), D5, bb_sq(E6)));
            assert(ch_u.pos().turn == BLACK);
            ch_u.push(Move(E6, D5));
            // Now `stm = WHITE`, White has 0 knights, `cr_W = 0` (`WK=WQ=0`), White pushes **`f2-f3` (`X7c_F_PUSH_NO_CR`)**!
            Position u = replay_and_verify(orig_s, ch_u.history, true);
            assert(u.castling == cr);
            Move e(F2, F3);
            Position v = u.push(e);
            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

            // Close `X7c (f2-f3)` via Early King 7-cycle, holding final `Kf2-e1` LAST (after `e6xd5` -> `stm = BLACK == v.turn`!)
            Choreographer ch(!orig_s);
            std::vector<Move> k6 = {
                Move(E1, F2), Move(F2, E3), Move(E3, D4), Move(D4, E4),
                Move(E4, E3), Move(E3, F2)
            };
            bool ok = apply_cr_strip(ch, cr) &&
                      ch.play_with_lift(WHITE, Move(F2, F3)) &&
                      ch.play_seq_for(WHITE, k6) &&
                      exec_sac(ch, BLACK, Move(F7, E6), bb_sq(F2), G1) &&
                      park_home(ch, BLACK, bb_sq(F2)) &&
                      ch.walk_knight(WHITE, ch.pick_knight(WHITE), D5, bb_sq(E6) | bb_sq(F2));
            if (ok && ch.pos().turn == BLACK) {
                ch.push(Move(E6, D5));
                ch.push(Move(F2, E1));
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("D1(CR-1..15):X7c-King7Cyc", ok, "cr=" + std::to_string(cr) + " f2f3",
                      orig_s, g_o, !orig_s, ch.history);
        }
    }

    // D1.2: King Cage `Kd1` (`WK=WQ=0`, `Qd1` dead, `f2` intact!) + `X7c: f2-f3` (unlocking `Kd1-e1-f2`!)
    {
        // Build starved `u` with `Qd1` dead, `Ke1->d1` (`cr = kq`), BOTH White knights dead (`a7xb6, h7xg6`?
        // No, use `f7xe6, e6xd5`!), White plays `f2-f3` (`X7c`, `stm = WHITE`)!
        Choreographer ch_u(WHITE); // check parity: Qd1 killed by BN (same color), Ke1-d1 (+1 W), f7xe6+e6xd5 -> let's check turn!
        assert(ch_u.walk_knight(BLACK, B8, D1, 0, false, true)); // kills Qd1!
        assert(ch_u.walk_knight(BLACK, D1, B8));
        assert(ch_u.play_with_lift(WHITE, Move(E1, D1))); // Ke1-d1 drops WK,WQ -> cr = kq!
        assert(exec_sac(ch_u, BLACK, Move(F7, E6), 0, G1));
        assert(park_home(ch_u, BLACK));
        assert(ch_u.walk_knight(WHITE, ch_u.pick_knight(WHITE), D5, bb_sq(E6)));
        assert(ch_u.pos().turn == BLACK);
        ch_u.push(Move(E6, D5));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.castling == (BK | BQ) && u.king_square(WHITE) == D1 && u.turn == WHITE);
        Move e(F2, F3);
        Position v = u.push(e);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

        // Close from BLACK: `Nxd1`, `f2-f3`, `k7` (back to e1), `f7xe6`, `e6xd5`, then **`Ke1-d1` LAST** (`stm = BLACK == v.turn`)!
        Choreographer ch(BLACK);
        std::vector<Move> k7 = {
            Move(E1, F2), Move(F2, E3), Move(E3, D4), Move(D4, E4),
            Move(E4, E3), Move(E3, F2), Move(F2, E1)
        };
        bool ok = ch.walk_knight(BLACK, B8, D1, 0, false, true) &&
                  ch.walk_knight(BLACK, D1, B8) &&
                  ch.play_with_lift(WHITE, Move(F2, F3)) &&
                  ch.play_seq_for(WHITE, k7) &&
                  exec_sac(ch, BLACK, Move(F7, E6), 0, G1) &&
                  park_home(ch, BLACK) &&
                  ch.walk_knight(WHITE, ch.pick_knight(WHITE), D5, bb_sq(E6));
        if (ok && ch.pos().turn == BLACK) {
            ch.push(Move(E6, D5));
            ch.push(Move(E1, D1));
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D1(Kd1-Cage):X7c", ok, "Kd1 cage + f2-f3", WHITE, g_o, BLACK, ch.history);
    }

    // D1.3: `P_3` Rook Cage (`Ra2` with `a2-a3`, `WQ=0`) + `X5b: a3-a4` (unlocking 3-collinear `{a1,a2,a3}`!)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.play_with_lift(WHITE, Move(A2, A3)));
        assert(ch_u.play_with_lift(WHITE, Move(A1, A2))); // Ra2 in P_3 cage, WQ=0!
        assert(exec_sac(ch_u, WHITE, Move(F2, E3), bb_sq(A2), G8));
        assert(park_home(ch_u, WHITE, bb_sq(A2)));
        assert(ch_u.walk_knight(BLACK, ch_u.pick_knight(BLACK), D4, bb_sq(A2) | bb_sq(E3)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(E3, D4));
        ch_u.push(Move(H7, H6));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.castling == (WK | BK | BQ) && count_reversible_cr_moves(u, BLACK) == 0);
        Move e(A3, A4);
        Position v = u.push(e);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

        // Close from BLACK via Double-Push Compression (`a2-a4`, `Ra1-a2`, `f2xe3`, `h7-h6`, `e3xd4`)!
        Choreographer ch(BLACK);
        bool ok = ch.play_with_lift(WHITE, Move(A2, A4)) &&
                  ch.play_with_lift(WHITE, Move(A1, A2)) &&
                  exec_sac(ch, WHITE, Move(F2, E3), bb_sq(A2), G8) &&
                  park_home(ch, WHITE, bb_sq(A2)) &&
                  ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(A2)) &&
                  ch.walk_knight(BLACK, ch.pick_knight(BLACK), D4, bb_sq(A2) | bb_sq(E3));
        if (ok && ch.pos().turn == WHITE) { ch.push(Move(E3, D4)); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record("D1(P3-Ra2-Cage):X5b", ok, "Ra2 P3 cage + a3-a4", WHITE, g_o, BLACK, ch.history);
    }

    // D1.4: Tube-Trapped King (`f2xe3, h2xg3 | f7-f6, h7xg6, g6xf5`, 0 knights, `cr = Kk` -> `Ke1-f2` drops WK=0!)
    // At v (`Ke1-f2`), Ke1 is trapped on bipartite tree `{e1,g1,f2,f3,f4}` (0 King odd cycles!),
    // AND Black has 0 shuttles — YET `Rh1-h2-h3-h1` BEFORE `Ke1-f2` closes it cleanly!
    {
        // Check parity: W caps = {f2xe3(D), h2xg3(D)} -> B_N=1, W_P=2(0);
        //               B caps = {h7xg6(L), g6xf5(L)} -> W_N=1, B_P=3(1: f6, g6, f5);
        //               diff = 0 ^ (1+1) = 0 -> from BLACK ends at BLACK, from WHITE ends at WHITE!
        Choreographer ch_u(BLACK);
        assert(exec_sac(ch_u, WHITE, Move(F2, E3), 0, G8));
        assert(exec_sac(ch_u, BLACK, Move(H7, G6), 0, G1));
        assert(vacate_knight(ch_u, WHITE, B1, bb_sq(F5) | bb_sq(G3)));
        assert(vacate_knight(ch_u, BLACK, B8, bb_sq(F5) | bb_sq(G3)));
        assert(ch_u.play_with_lift(BLACK, Move(F7, F6)));
        assert(sync_double_death(ch_u, Move(H2, G3), Move(G6, F5)));
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        assert(u.turn == WHITE && count_reversible_cr_moves(u, WHITE) == 0 && count_reversible_cr_moves(u, BLACK) == 0);
        Move e(E1, F2); // `Ke1-f2` drops WK & WQ -> `cr = kq`, tube-trapped King!
        Position v = u.push(e);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

        Choreographer ch(WHITE);
        bool ok = exec_sac(ch, WHITE, Move(H2, G3), 0, G8) &&
                  ch.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                  exec_sac(ch, BLACK, Move(H7, G6), 0, G1) &&
                  vacate_knight(ch, WHITE, B1, bb_sq(F5) | bb_sq(E3)) &&
                  vacate_knight(ch, BLACK, B8, bb_sq(F5) | bb_sq(E3)) &&
                  ch.play_with_lift(BLACK, Move(F7, F6)) &&
                  sync_double_death(ch, Move(F2, E3), Move(G6, F5));
        if (ok && ch.pos().turn == WHITE && ch.pos().is_legal(Move(E1, F2))) {
            ch.push(Move(E1, F2));
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D1(TubeTrappedKing):X7a-Rh1-3Cyc", ok, "Tube-trapped Ke1-f2 (0 knights!)", BLACK, g_o, WHITE, ch.history);
    }
}

// ============================================================================
// SUITE D2: Missing Frozen Sliders (`Bf1`/`Qd1`), `X9a (NxBc1)` Starved,
//           `X1_CASTLE_OO` Starved (incl. `cr -> 0`!), `X10c` (`WN2 x b6` with
//           0 Black Shuttles!), & ALL 4 Immediate Mates `X2a–X2d` Starved!
// ============================================================================
static void run_suite_d2(AuditStats& st) {
    std::cout << "\n=== SUITE D2: MISSING SLIDERS, STARVED O-O (INCL cr=0), STARVED X10c, & X2a-X2d MATES ===\n";

    // D2.1: Missing `Bf1` + Starved (`f2xe3, e3xd4` kills both Black knights) + `e2-e3` (`X3a`)!
    // Pre-Capture Reordering + Pawn-ID Swap: `e2-e3`, `Bf1-e2-d3-f1` BEFORE `Nxf1` kills `Bf1`!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(BLACK, G8, F1, 0, false, true)); // kills Bf1!
        assert(ch_u.walk_knight(BLACK, F1, E3, bb_sq(F2)));
        assert(ch_u.play_with_lift(WHITE, Move(F2, E3), bb_sq(E3))); // wait: play_with_lift puts E3 in av -> fine!
        assert(park_home(ch_u, WHITE));
        assert(ch_u.walk_knight(BLACK, B8, D4, bb_sq(E3)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(E3, D4));
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(!u.has_piece(F1) && u.castling == ALL_CASTLING && count_reversible_cr_moves(u, BLACK) == 0);
        Move e(E2, E3);
        Position v = u.push(e);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

        Choreographer ch(BLACK);
        bool ok = ch.play_with_lift(WHITE, Move(E2, E3)) &&
                  ch.play_seq_for(WHITE, white_slider_3cyc(4)) && // Bf1 3-cycle BEFORE Nxf1!
                  ch.walk_knight(BLACK, G8, F1, 0, false, true) && // kills Bf1!
                  ch.walk_knight(BLACK, F1, D4, bb_sq(E3)) &&
                  ch.play_with_lift(WHITE, Move(E3, D4), bb_sq(D4)) &&
                  park_home(ch, WHITE) &&
                  ch.play_with_lift(BLACK, Move(A7, A6)) &&
                  ch.walk_knight(BLACK, B8, E3, bb_sq(F2));
        if (ok && ch.pos().turn == WHITE) { ch.push(Move(F2, E3)); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record("D2(MissingBf1):X3a-PreCap+PawnIDSwap", ok, "Bf1 dead + f2xe3xd4 + e2-e3", WHITE, g_o, BLACK, ch.history);
    }

    // D2.2: Missing `Qd1` + Starved (`a7xb6, h7xg6` kills both White knights -> White starved!) -> `X9a: N x Bc1`!
    {
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(BLACK, B8, D1, 0, false, true)); // kills Qd1!
        assert(ch_u.walk_knight(BLACK, D1, B3));                 // park B3 (1 hop from C1!) BEFORE h7xg6!
        assert(exec_sac(ch_u, BLACK, Move(A7, B6), bb_sq(B3), B1));
        assert(ch_u.walk_knight(WHITE, G1, G6, bb_sq(H7) | bb_sq(B3)));
        assert(ch_u.pos().turn == BLACK);
        ch_u.push(Move(H7, G6)); // Both White knights dead -> White has 0 shuttles!
        ch_u.push(Move(A2, A3));
        ch_u.push(Move(B3, C1)); // `X9a: Nxc1` while Qd1 is dead & White starved!
        Position v = replay_and_verify(BLACK, ch_u.history, true);
        assert(!v.has_piece(D1) && v.mailbox[C1] == -int(KNIGHT) && v.castling == ALL_CASTLING);

        // Close from WHITE: kill `Bc1` BEFORE `Qd1`, run `Qd1-c1-b1-d1` (3-cycle!) while White knights alive,
        // THEN kill `Qd1`, kill both White knights (`a7xb6, h7xg6`), `a2-a3`, and `Nb3-c1` LAST!
        Choreographer ch2(WHITE);
        bool ok = ch2.walk_knight(BLACK, B8, C1, 0, false, true) &&
                  ch2.walk_knight(BLACK, C1, B3) &&
                  ch2.walk_knight(WHITE, B1, C3, bb_sq(B3)) &&
                  ch2.play_seq_for(WHITE, {Move(D1, C1), Move(C1, B1), Move(B1, D1)}, bb_sq(B3)) &&
                  ch2.walk_knight(BLACK, B3, D1, 0, false, true) &&
                  ch2.walk_knight(BLACK, D1, B3) &&
                  exec_sac(ch2, BLACK, Move(A7, B6), bb_sq(B3), C3) &&
                  ch2.walk_knight(WHITE, G1, G6, bb_sq(H7) | bb_sq(B3)) &&
                  ch2.pos().turn == BLACK;
        if (ok) {
            ch2.push(Move(H7, G6));
            ch2.push(Move(A2, A3));
            ch2.push(Move(B3, C1));
            ok = (ch2.pos().state_key() == v.state_key());
        }
        st.record("D2(MissingQd1):X9a-PreCap+Qd1-3Cyc", ok, "Qd1 dead + White starved + Nxc1", BLACK, ch_u.history, WHITE, ch2.history);
    }

    // D2.3: `X1_CASTLE_OO` from Starved States (0 Black shuttles!) — BOTH `cr = kq` AND `cr = 0`!
    for (bool drop_to_cr0 : {false, true}) {
        Choreographer ch_u(WHITE);
        if (drop_to_cr0) {
            // Strip WQ, BK, BQ while keeping WK=1 (`cr = K` -> `O-O` drops `cr -> 0`!)
            assert(vacate_knight(ch_u, WHITE, B1));
            assert(ch_u.play_seq_for(WHITE, {Move(A1, B1), Move(B1, A1)}));
            assert(vacate_knight(ch_u, BLACK, B8));
            assert(ch_u.play_seq_for(BLACK, {Move(A8, B8), Move(B8, A8)}));
            assert(vacate_knight(ch_u, BLACK, G8));
            assert(ch_u.play_seq_for(BLACK, {Move(H8, G8), Move(G8, H8)}));
        }
        assert(ch_u.walk_knight(BLACK, ch_u.pick_knight(BLACK), F1, 0, false, true)); // kills Bf1!
        assert(ch_u.walk_knight(BLACK, F1, B3, bb_sq(A2)));
        assert(ch_u.play_with_lift(WHITE, Move(A2, B3), bb_sq(B3)));
        assert(vacate_knight(ch_u, WHITE, G1, bb_sq(G3) | bb_sq(H2))); // vacate g1 for O-O!
        // Put both W knights on `{C3, D4}` (away from g1, f1)
        assert(ch_u.walk_knight(WHITE, ch_u.pick_knight(WHITE, D4), D4, bb_sq(F1) | bb_sq(G1)));
        int w2 = ch_u.pick_knight(WHITE, NO_SQ, bb_sq(D4));
        assert(ch_u.walk_knight(WHITE, w2, C3, bb_sq(D4) | bb_sq(F1) | bb_sq(G1)));
        assert(ch_u.walk_knight(BLACK, ch_u.pick_knight(BLACK), G3, bb_sq(H2), false, false, bb_sq(D4) | bb_sq(C3)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.turn == WHITE);
        if (!drop_to_cr0) assert(count_reversible_cr_moves(u, BLACK) == 0);
        Move oo(E1, G1);
        assert(u.is_legal(oo));
        Position v = u.push(oo);
        if (drop_to_cr0) assert(v.castling == 0);
        else assert(v.castling == (BK | BQ));
        std::vector<Move> g_o = ch_u.history; g_o.push_back(oo);

        // Close from BLACK via Hatch A: execute `Nxf1` + `O-O` + Corridor 5-Cycle (`Kg1-h1, Rf1-e1-g1-f1, Kh1-g1`)
        // BEFORE killing Black's 2nd knight (`h2xg3`)!
        Choreographer ch(BLACK);
        bool ok = true;
        if (drop_to_cr0) {
            ok = vacate_knight(ch, WHITE, B1) &&
                 ch.play_seq_for(WHITE, {Move(A1, B1), Move(B1, A1)}) &&
                 vacate_knight(ch, BLACK, B8) &&
                 ch.play_seq_for(BLACK, {Move(A8, B8), Move(B8, A8)}) &&
                 vacate_knight(ch, BLACK, G8) &&
                 ch.play_seq_for(BLACK, {Move(H8, G8), Move(G8, H8)});
        }
        std::vector<Move> corr5 = {Move(G1, H1), Move(F1, E1), Move(E1, G1), Move(G1, F1), Move(H1, G1)};
        if (ok) ok = ch.walk_knight(BLACK, ch.pick_knight(BLACK), F1, 0, false, true) &&
                     ch.walk_knight(BLACK, F1, B3, bb_sq(A2)) &&
                     ch.play_with_lift(WHITE, Move(A2, B3), bb_sq(B3)) &&
                     vacate_knight(ch, WHITE, G1, bb_sq(G3) | bb_sq(H2)) &&
                     ch.walk_knight(WHITE, ch.pick_knight(WHITE, D4), D4, bb_sq(F1) | bb_sq(G1));
        if (ok) {
            int w2b = ch.pick_knight(WHITE, NO_SQ, bb_sq(D4));
            ok = ch.walk_knight(WHITE, w2b, C3, bb_sq(D4) | bb_sq(F1) | bb_sq(G1)) &&
                 ch.play_with_lift(WHITE, oo, bb_sq(D4) | bb_sq(C3)) &&
                 ch.play_seq_for(WHITE, corr5, bb_sq(D4) | bb_sq(C3)) &&
                 ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(D4) | bb_sq(C3)) &&
                 ch.walk_knight(BLACK, ch.pick_knight(BLACK), G3, bb_sq(H2), false, false, bb_sq(D4) | bb_sq(C3));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(H2, G3)); ok = (ch.pos().state_key() == v.state_key()); }
            else ok = false;
        }
        st.record(drop_to_cr0 ? "D2(Starved-X1):O-O(cr->0)" : "D2(Starved-X1):O-O(cr=kq)",
                  ok, drop_to_cr0 ? "Starved O-O cr->0" : "Starved O-O cr=kq", WHITE, g_o, BLACK, ch.history);
    }

    // D2.4: `X10c` (`WN2 x b6` when Black has `0` mobile pieces at u! Closing `P2` §4 Row 29 residual!)
    // u: `a7xb6` killed `WN1`, White killed BOTH Black knights via `f2xe3, h2xg3`, `KQkq`, `WN2` sits on `d5`,
    // Black has `0` shuttles -> White plays **`Nd5xb6`** (`X10c`)!
    {
        Choreographer ch_u(BLACK); // parity: a7xb6(D)->W_N=0(b1 killed? let g1(D) die on b6(D)->0), W_N=0, W_P=2(0), B_N=1, B_P=1 -> diff=0!
        assert(exec_sac(ch_u, BLACK, Move(A7, B6), 0, G1));
        assert(exec_sac(ch_u, WHITE, Move(F2, E3), 0, G8));
        assert(ch_u.walk_knight(WHITE, B1, D5, bb_sq(G3) | bb_sq(H2)));
        assert(ch_u.walk_knight(BLACK, B8, G3, bb_sq(H2), false, false, bb_sq(D5)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        ch_u.push(Move(F7, F6));
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        assert(u.castling == ALL_CASTLING && u.turn == WHITE && count_reversible_cr_moves(u, BLACK) == 0);
        Move e(D5, B6); // `Nd5xb6` (`X10c`, 0 Black shuttles!)
        Position v = u.push(e);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

        // Close from WHITE via Early Sacrifice Swap:
        // Keep `a7` on `a7` (`-1` Black pawn move!), `BN1` kills `WN1` (`Ng1`) on Dark `c5` (same color as `b6`!)
        // BEFORE `BN1` walks to `e3` and dies to `f2xe3`, while `WN2` (`Nb1`) captures `a7` on `a7` and walks to `b6`!
        Choreographer ch(WHITE);
        bool ok = ch.walk_knight(WHITE, G1, C5) &&
                  ch.walk_knight(BLACK, G8, C5, 0, false, true) && // BN1 kills WN1 on Dark c5!
                  ch.walk_knight(BLACK, C5, E3, bb_sq(F2)) &&
                  ch.play_with_lift(WHITE, Move(F2, E3), bb_sq(E3)) &&
                  ch.walk_knight(WHITE, B1, A7, 0, false, true) && // WN2 kills a7 on a7!
                  ch.walk_knight(WHITE, A7, B6, bb_sq(G3) | bb_sq(H2)) &&
                  ch.play_with_lift(BLACK, Move(F7, F6)) &&
                  ch.walk_knight(BLACK, B8, G3, bb_sq(H2), false, false, bb_sq(B6));
        if (ok && ch.pos().turn == WHITE) { ch.push(Move(H2, G3)); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record("D2(Starved-X10c):Nxb6(0-Black-Shuttles)", ok, "Starved Nxb6 KQkq", BLACK, g_o, WHITE, ch.history);
    }

    // D2.5: ALL 4 Immediate-Mate Exits (`X2a: Nxc7#`, `X2b: Nxg7#`, `X2c: Nxf7#`, `X2d: Rh1xh8#`) from Starved States!
    // X2a: `Nxc7#` (Qd8 dead, WN2 on `c6` guards `d8`, both Black knights dead via `f2xe3, h2xg3`, `KQkq`, `Nb5xc7#`!)
    {
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(WHITE, B1, D8, 0, false, true)); // kills Qd8!
        assert(ch_u.walk_knight(WHITE, D8, B5));
        assert(ch_u.walk_knight(WHITE, G1, C6, bb_sq(B5)));      // WN2 on c6 guards d8 (0 check to Ke8)!
        assert(exec_sac(ch_u, WHITE, Move(F2, E3), 0, G8, bb_sq(B5) | bb_sq(C6)));
        assert(ch_u.walk_knight(BLACK, B8, G3, bb_sq(H2), false, false, bb_sq(B5) | bb_sq(C6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Move mate(B5, C7);
        Position v = u.push(mate);
        assert(v.is_checkmate() && v.castling == ALL_CASTLING);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(mate);

        // Close from WHITE: `c7-c6` (+1 Black move!), `Nxc6`, `Nxd8`, `WN2->c6`, `f2xe3`, `h2xg3`, `a7-a6`, quiet `Nb5-c7#`!
        Choreographer ch(WHITE);
        bool ok = ch.play_with_lift(BLACK, Move(C7, C6)) &&
                  ch.walk_knight(WHITE, B1, C6, 0, false, true) &&
                  ch.walk_knight(WHITE, C6, D8, 0, false, true) &&
                  ch.walk_knight(WHITE, D8, B5) &&
                  ch.walk_knight(WHITE, G1, C6, bb_sq(B5)) &&
                  exec_sac(ch, WHITE, Move(F2, E3), 0, G8, bb_sq(B5) | bb_sq(C6)) &&
                  ch.walk_knight(BLACK, B8, G3, bb_sq(H2), false, false, bb_sq(B5) | bb_sq(C6));
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(H2, G3));
            ch.push(Move(A7, A6));
            ch.push(mate);
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D2(Starved-X2a):Nxc7#-MATE", ok, "Starved Nxc7# KQkq", BLACK, g_o, WHITE, ch.history);
    }

    // X2b: `Nxg7#` (bf8 dead, WN2 on `e6` guards `f8`, both Black knights dead via `a2xb3, f2xe3`, `KQkq`, `Nf5xg7#`!)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true)); // kills bf8!
        assert(ch_u.walk_knight(WHITE, F8, F5));
        assert(ch_u.walk_knight(WHITE, B1, E6, bb_sq(F5)));      // WN2 on e6 guards f8 (0 check to Ke8)!
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, B8, bb_sq(F5) | bb_sq(E6)));
        assert(ch_u.walk_knight(BLACK, G8, E3, bb_sq(F2), false, false, bb_sq(F5) | bb_sq(E6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(F2, E3));
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Move mate(F5, G7);
        Position v = u.push(mate);
        assert(v.is_checkmate() && v.castling == ALL_CASTLING);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(mate);

        Choreographer ch(BLACK);
        bool ok = ch.play_with_lift(BLACK, Move(G7, G6)) &&
                  ch.walk_knight(WHITE, G1, G6, 0, false, true) &&
                  ch.walk_knight(WHITE, G6, F8, 0, false, true) &&
                  ch.walk_knight(WHITE, F8, F5) &&
                  ch.walk_knight(WHITE, B1, E6, bb_sq(F5)) &&
                  exec_sac(ch, WHITE, Move(A2, B3), 0, B8, bb_sq(F5) | bb_sq(E6)) &&
                  ch.walk_knight(BLACK, G8, E3, bb_sq(F2), false, false, bb_sq(F5) | bb_sq(E6));
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(F2, E3));
            ch.push(Move(A7, A6));
            ch.push(mate);
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D2(Starved-X2b):Nxg7#-MATE", ok, "Starved Nxg7# KQkq", WHITE, g_o, BLACK, ch.history);
    }

    // X2c: `Nxf7#` vs `Kd8` (Qd8 dead, `Ke8-d8`, WN2 on `f6` guards `e8`, both Black knights dead via `a2xb3, h2xg3`, `cr = KQ`, `Ne5xf7#`!)
    {
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(WHITE, G1, D8, 0, false, true)); // kills Qd8!
        assert(ch_u.walk_knight(WHITE, D8, E5));
        assert(ch_u.play_with_lift(BLACK, Move(E8, D8), bb_sq(E5))); // Ke8-d8!
        assert(ch_u.walk_knight(WHITE, B1, F6, bb_sq(E5)));      // WN2 on f6 guards e8 (0 check to Kd8)!
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, B8, bb_sq(E5) | bb_sq(F6)));
        assert(ch_u.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(E5) | bb_sq(F6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        assert(u.king_square(BLACK) == D8 && u.castling == (WK | WQ));
        Move mate(E5, F7);
        Position v = u.push(mate);
        assert(v.is_checkmate());
        std::vector<Move> g_o = ch_u.history; g_o.push_back(mate);

        Choreographer ch(WHITE);
        bool ok = ch.walk_knight(WHITE, G1, D8, 0, false, true) &&
                  ch.walk_knight(WHITE, D8, E5) &&
                  ch.play_with_lift(BLACK, Move(E8, D8), bb_sq(E5)) &&
                  ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(E5)) &&
                  ch.walk_knight(WHITE, E5, F6, 0, false, true) &&
                  ch.walk_knight(WHITE, F6, E5) &&
                  ch.walk_knight(WHITE, B1, F6, bb_sq(E5)) &&
                  exec_sac(ch, WHITE, Move(A2, B3), 0, B8, bb_sq(E5) | bb_sq(F6)) &&
                  ch.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(E5) | bb_sq(F6));
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(H2, G3));
            ch.push(Move(A7, A6));
            ch.push(mate);
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D2(Starved-X2c):Nxf7#-MATE", ok, "Starved Nxf7# KQ", BLACK, g_o, WHITE, ch.history);
    }

    // X2d: `Rh1xh8#` (`bf8` dead, `h`-file open via `h2xg3, h7xg6`, both Black knights dead via `h2xg3, a2xb3`, `Rh1xh8#`!)
    {
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true)); // kills bf8!
        assert(ch_u.walk_knight(WHITE, F8, G6, bb_sq(H7)));
        assert(ch_u.play_with_lift(BLACK, Move(H7, G6), bb_sq(G6))); // opens h7!
        assert(exec_sac(ch_u, WHITE, Move(H2, G3), 0, G8));
        assert(park_home(ch_u, WHITE, 0, B1));
        assert(ch_u.walk_knight(BLACK, B8, B3, bb_sq(A2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Move mate(H1, H8);
        Position v = u.push(mate);
        assert(v.is_checkmate() && v.castling == (WQ | BQ));
        std::vector<Move> g_o = ch_u.history; g_o.push_back(mate);

        // Close from WHITE: `Nxf8`, `h7xg6`, `rh8-g8-f8-h8` (3-cycle!) BEFORE `Rh1xh8#`!
        Choreographer ch(WHITE);
        bool ok = ch.walk_knight(WHITE, G1, F8, 0, false, true) &&
                  ch.walk_knight(WHITE, F8, G6, bb_sq(H7)) &&
                  ch.play_with_lift(BLACK, Move(H7, G6), bb_sq(G6)) &&
                  exec_sac(ch, WHITE, Move(H2, G3), 0, G8) &&
                  ch.play_seq_for(BLACK, {Move(H8, G8), Move(G8, F8), Move(F8, H8)}) &&
                  park_home(ch, WHITE, 0, B1) &&
                  ch.walk_knight(BLACK, B8, B3, bb_sq(A2));
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(A2, B3));
            ch.push(Move(A7, A6));
            ch.push(mate);
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D2(Starved-X2d):Rh1xh8#-MATE", ok, "Starved Rh1xh8# Qq", BLACK, g_o, WHITE, ch.history);
    }
}

// ============================================================================
// SUITE D3: `M4` Candidate V1 (21p vs 28p & 22p), ALL 4 `X6c` Rank-4 Gates
//           (0 Black Shuttles!), & ALL 5 Adversarial Blocking-Knight Exits!
// ============================================================================
static void run_suite_d3(AuditStats& st) {
    std::cout << "\n=== SUITE D3: M4 CANDIDATE V1 + ALL 4 X6c RANK-4 GATES + 5 BLOCKING KNIGHTS ===\n";

    // D3.1: `M4` Candidate V1 (`21`-ply $S_W$ vs `28`-ply Hatch B & `22`-ply Hatch C from $S_B$, `KQkq`, `Qf7#`!)
    {
        auto parse = [](const std::vector<std::string>& ucis) {
            std::vector<Move> ms;
            for (const auto& s : ucis) ms.push_back(Move::from_uci(s));
            return ms;
        };
        // Exact 21-ply Candidate V1 from S_W (`f2xe3, e3xd4` starves Black -> `e2-e3, Bc4, Qf3, Qf7#`!):
        auto v1_sw = parse({
            "g1f3","g8f6","f3g1","f6d5","g1f3","d5e3","f2e3","b8c6","f3g1","c6d4",
            "e3d4","a7a6","e2e3","a6a5","f1c4","a5a4","d1f3","h7h6","f3f7"
        });
        Position p_v1 = replay_and_verify(WHITE, v1_sw, true);
        assert(p_v1.is_checkmate() && p_v1.castling == ALL_CASTLING);

        // Hatch B (Pawn-Identity Commutation: `e2-e3, Bf1-e2-d3-f1, e3xd4, f2xe3, Bc4, Qf3, Qf7#`) from S_B!
        Choreographer ch_b3(BLACK);
        assert(ch_b3.play_with_lift(WHITE, Move(E2, E3)));
        assert(ch_b3.play_seq_for(WHITE, {Move(F1, E2), Move(E2, D3), Move(D3, F1)}));
        assert(exec_sac(ch_b3, WHITE, Move(E3, D4), 0, B8));
        assert(park_home(ch_b3, WHITE));
        assert(ch_b3.play_with_lift(BLACK, Move(A7, A6)));
        assert(ch_b3.walk_knight(BLACK, G8, E3, bb_sq(F2)));
        assert(ch_b3.pos().turn == WHITE);
        ch_b3.push(Move(F2, E3));
        ch_b3.push(Move(A6, A5));
        ch_b3.push(Move(F1, C4));
        ch_b3.push(Move(A5, A4));
        ch_b3.push(Move(D1, F3));
        ch_b3.push(Move(H7, H6));
        ch_b3.push(Move(F3, F7));
        st.record("D3(M4-CandidateV1):Hatch-B(PawnIDSwap)", ch_b3.pos().state_key() == p_v1.state_key(),
                  "Candidate V1 Qf7# Hatch B", WHITE, v1_sw, BLACK, ch_b3.history);

        // Hatch C (Direct Path Swap: `e2xd3, d3-d4, f2xe3, Bc4, Qf3, Qf7#` — NO Bf1 3-cycle needed!) from S_B!
        Choreographer ch_c(BLACK);
        assert(ch_c.walk_knight(BLACK, B8, D3, bb_sq(E2), true, false)); // Nd3+ checks Ke1, e2xd3 evades!
        assert(ch_c.pos().turn == WHITE);
        ch_c.push(Move(E2, D3));
        assert(ch_c.play_with_lift(WHITE, Move(D3, D4)));
        assert(park_home(ch_c, WHITE));
        assert(ch_c.play_with_lift(BLACK, Move(A7, A6)));
        assert(ch_c.walk_knight(BLACK, G8, E3, bb_sq(F2)));
        assert(ch_c.pos().turn == WHITE);
        ch_c.push(Move(F2, E3));
        ch_c.push(Move(A6, A5));
        ch_c.push(Move(F1, C4));
        ch_c.push(Move(A5, A4));
        ch_c.push(Move(D1, F3));
        ch_c.push(Move(H7, H6));
        ch_c.push(Move(F3, F7));
        st.record("D3(M4-CandidateV1):Hatch-C(DirectPathSwap)", ch_c.pos().state_key() == p_v1.state_key(),
                  "Candidate V1 Qf7# Hatch C", WHITE, v1_sw, BLACK, ch_c.history);
    }

    // D3.2: ALL 4 `X6c_PKC_HOME_FILE_RETURN` Rank-4 Gates (Conor's Zig-Zag `=N` Cutoff!) with 0 Black Shuttles!
    // (`a2xb3xa4`, `f2xe3xf4`, `f2xg3xf4`, `h2xg3xh4` — BOTH Black knights dead, full `KQkq`, 0 Black shuttles!)
    struct X6cCase { Move c1, c2; int home, r3, r4; std::string name; };
    std::vector<X6cCase> x6c_cases = {
        {Move(A2, B3), Move(B3, A4), A2, A3, A4, "a2xb3xa4"},
        {Move(F2, E3), Move(E3, F4), F2, F3, F4, "f2xe3xf4"},
        {Move(F2, G3), Move(G3, F4), F2, F3, F4, "f2xg3xf4"},
        {Move(H2, G3), Move(G3, H4), H2, H3, H4, "h2xg3xh4"}
    };
    for (const auto& xc : x6c_cases) {
        Choreographer ch_u(WHITE);
        assert(exec_sac(ch_u, WHITE, xc.c1, 0, G8));
        assert(park_home(ch_u, WHITE));
        assert(ch_u.walk_knight(BLACK, ch_u.pick_knight(BLACK), xc.c2.to, bb_sq(xc.c2.from)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(xc.c2);
        Position v = replay_and_verify(WHITE, ch_u.history, true);
        assert(v.castling == ALL_CASTLING && count_reversible_cr_moves(v, BLACK) == 0);

        // Close from BLACK via `P1` E4 (0 Black shuttles needed!):
        // Replace `(home -> mid -> r4)` (2 W moves, kills BN1 on Light/Dark & BN2 on opp color -> B_N=0)
        // with `home -> r4` (1 W double push, `-1` W move!) + White knight kills BOTH BN1 and BN2 on
        // opposite colors (`c4` Dark + `d4` Light) and returns home!
        // Parity: W pawn `-1`, W knights `0`, B knights `0` (`c4`+`d4` = opposite colors, just like `c1.to`+`c2.to`!)!
        Choreographer ch(BLACK);
        bool ok = ch.play_with_lift(WHITE, Move(xc.home, xc.r4)) &&
                  ch.walk_knight(BLACK, B8, C4) &&
                  ch.walk_knight(WHITE, B1, C4, 0, false, true) &&
                  ch.walk_knight(WHITE, C4, B1) &&
                  ch.walk_knight(BLACK, G8, D4) &&
                  ch.walk_knight(WHITE, G1, D4, 0, false, true) &&
                  ch.walk_knight(WHITE, D4, G1);
        // Check if `r4` collides with `d4` or `c4`: none of `{a4, f4, h4}` is `{c4, d4}`!
        // Wait: `G1 -> D4` (killing last Black knight) leaves `stm = BLACK` when `G1` is on `D4`, so we need
        // `G1` to kill `G8` on `D4` BEFORE `G1` returns? No! Once BOTH Black knights are dead, White can't move `D4 -> G1`!
        // SO HAVE `G8` WALK TO `G1`? No, have **`Nb1` kill `G8` on `G1`? No, `B1` kills `B8` on `C4`, returns to `B1` (`G8` still alive!),
        // THEN `G8` walks to `F3` (1 hop from `G1`!), `Ng1` moves `g1-f3`? No, `Ng1` moves `g1-h3` (`1` move) -> `f2`?
        // EVEN SIMPLER: Kill `G8` on `G1` (`g8` enters `g1` after `Ng1` steps to `f3`, then `Nf3xg1` LANDS DIRECTLY ON `G1` LAST!!)!**
        // Check color of `G1` = Dark (0), so kill `B8` on **Light** `D4` (`1`), and kill `G8` on **Dark** `G1` (`0`)!
        Choreographer ch2(BLACK);
        ok = ch2.play_with_lift(WHITE, Move(xc.home, xc.r4)) &&
             ch2.walk_knight(BLACK, B8, D4) &&
             ch2.walk_knight(WHITE, B1, D4, 0, false, true) &&
             ch2.walk_knight(WHITE, D4, B1) &&
             ch2.walk_knight(WHITE, G1, F3, bb_sq(xc.r4)) &&
             ch2.walk_knight(BLACK, G8, G1, bb_sq(F3));
        if (ok && ch2.pos().turn == WHITE && ch2.pos().is_legal(Move(F3, G1))) {
            ch2.push(Move(F3, G1));
            ok = (ch2.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("D3(X6c-Rank4-ConorGate):E4", ok, "X6c " + xc.name + " (0 Black shuttles)", WHITE, ch_u.history, BLACK, ch2.history);
    }

    // D3.3: ALL 5 Adversarial Blocking Knights (`Na3` on `b2-b3`, `Nb3` on `c2-c3`, `Ne3` on `d2-d3`,
    //       `Nd3` on `e2-e3`, `Nh3` on `g2-g3`) in Starved States (`|B_N| = 0`, `KQkq`)!
    struct BlockCase { int blk_sq; Move exit_m; Move wcap1, wcap2; std::string name; };
    std::vector<BlockCase> blk_cases = {
        {A3, Move(B2, B3), Move(F2, E3), Move(H2, G3), "Na3+b2b3"},
        {B3, Move(C2, C3), Move(F2, E3), Move(H2, G3), "Nb3+c2c3"},
        {E3, Move(D2, D3), Move(A2, B3), Move(H2, G3), "Ne3+d2d3"},
        {D3, Move(E2, E3), Move(A2, B3), Move(H2, G3), "Nd3+e2e3"},
        {H3, Move(G2, G3), Move(A2, B3), Move(F2, E3), "Nh3+g2g3"}
    };
    for (const auto& bc : blk_cases) {
        // Put White `Nb1` (or `Ng1`) on `bc.blk_sq` blocking the slider's 3-cycle, starve Black (`wcap1, wcap2`),
        // let Black push `a7-a6`, White plays `bc.exit_m`!
        int moved_wn = (sq_file(bc.blk_sq) <= 3) ? B1 : G1;
        int other_wn = (moved_wn == B1) ? G1 : B1;
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, moved_wn, bc.blk_sq));
        assert(exec_sac(ch_u, WHITE, bc.wcap1, bb_sq(bc.blk_sq), G8));
        assert(ch_u.walk_knight(BLACK, ch_u.pick_knight(BLACK), bc.wcap2.to, bb_sq(bc.blk_sq) | bb_sq(bc.wcap2.from)));
        // Check parity: if moved_wn ended on opposite color of start, `ch_u.pos().turn` could be BLACK;
        // detect natural start cleanly!
        Color orig_s = (ch_u.pos().turn == WHITE) ? WHITE : BLACK;
        Choreographer ch_u2(orig_s);
        assert(ch_u2.walk_knight(WHITE, moved_wn, bc.blk_sq));
        assert(exec_sac(ch_u2, WHITE, bc.wcap1, bb_sq(bc.blk_sq), G8));
        assert(ch_u2.walk_knight(BLACK, ch_u2.pick_knight(BLACK), bc.wcap2.to, bb_sq(bc.blk_sq) | bb_sq(bc.wcap2.from)));
        assert(ch_u2.pos().turn == WHITE);
        ch_u2.push(bc.wcap2);
        ch_u2.push(Move(A7, A6));
        Position u = replay_and_verify(orig_s, ch_u2.history, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Position v = u.push(bc.exit_m);
        std::vector<Move> g_o = ch_u2.history; g_o.push_back(bc.exit_m);

        // Close from `!orig_s` via Hatch A: execute `bc.exit_m` + slider 3-cycle BEFORE moving `moved_wn` onto `bc.blk_sq`!
        Choreographer ch(!orig_s);
        bool ok = ch.play_with_lift(WHITE, bc.exit_m) &&
                  ch.play_seq_for(WHITE, white_slider_3cyc(sq_file(bc.exit_m.from))) &&
                  ch.walk_knight(WHITE, moved_wn, bc.blk_sq) &&
                  exec_sac(ch, WHITE, bc.wcap1, bb_sq(bc.blk_sq), G8) &&
                  ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(bc.blk_sq)) &&
                  ch.walk_knight(BLACK, ch.pick_knight(BLACK), bc.wcap2.to, bb_sq(bc.blk_sq) | bb_sq(bc.wcap2.from));
        (void)other_wn;
        if (ok && ch.pos().turn == WHITE) { ch.push(bc.wcap2); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record("D3(BlockingKnight-Starved):Hatch-A", ok, bc.name, orig_s, g_o, !orig_s, ch.history);
    }
    // D4: Q2's `P2/P3` SEAM CLOSURE (`Non-Starved(u) -> Starved(v)` & Dead-Slider `X3c`/`X3b_EP`!)
    // 1. `X3c e7xf6` killing White's LAST knight on `f6` (with `bf8` DEAD!), `Non-Starved(u) -> Starved(v)`!
    {
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true)); // kills bf8!
        assert(ch_u.walk_knight(WHITE, F8, B6, bb_sq(A7)));
        assert(ch_u.play_with_lift(BLACK, Move(A7, B6), bb_sq(B6))); // kills WN1!
        assert(park_home(ch_u, BLACK));
        assert(ch_u.walk_knight(WHITE, B1, F6, bb_sq(E7), true, false)); // Nf6+ checks Ke8!
        assert(ch_u.pos().turn == BLACK && ch_u.pos().in_check(BLACK));
        ch_u.push(Move(E7, F6)); // `X3c: e7xf6` kills White's LAST knight (`Starved(v)`) with `bf8` DEAD!
        Position v = replay_and_verify(BLACK, ch_u.history, true);
        assert(!v.has_piece(F8) && count_reversible_cr_moves(v, WHITE) == 0 && v.castling == ALL_CASTLING);

        // Close from WHITE via Retroactive Pre-Capture Reordering:
        // Kill WN1 on `f6+` via `e7xf6` FIRST (while `bf8` & WN2 are alive!), run `Bf8-e7-d6-f8` (3-cycle!),
        // THEN let WN2 capture `bf8` on `f8` and die on `b6` (`a7xb6`)!
        Choreographer ch(WHITE);
        bool ok = ch.walk_knight(WHITE, B1, F6, bb_sq(E7), true, false);
        if (ok && ch.pos().turn == BLACK) {
            ch.push(Move(E7, F6)); // unlocks Bf8 while bf8 AND WN2 are alive!
            ok = ch.play_seq_for(BLACK, black_slider_3cyc(4)) &&
                 ch.walk_knight(WHITE, G1, F8, 0, false, true) && // kills bf8 AFTER 3-cycle!
                 ch.walk_knight(WHITE, F8, B6, bb_sq(A7)) &&
                 park_home(ch, BLACK, bb_sq(B6));
            if (ok && ch.pos().turn == BLACK) { ch.push(Move(A7, B6)); ok = (ch.pos().state_key() == v.state_key()); }
            else ok = false;
        } else ok = false;
        st.record("D4(Seam-NS->Starved):X3c-e7xf6+bf8dead", ok, "Seam e7xf6 + bf8 dead (KQkq)", BLACK, ch_u.history, WHITE, ch.history);
    }

    // 2. `X3c c2xd3` killing Black's LAST knight on `d3` (with `Qd1` DEAD!), `Non-Starved(u) -> Starved(v)`!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(BLACK, B8, D1, 0, false, true)); // kills Qd1!
        assert(ch_u.walk_knight(BLACK, D1, B3, bb_sq(A2)));
        assert(ch_u.play_with_lift(WHITE, Move(A2, B3), bb_sq(B3))); // kills BN1!
        assert(park_home(ch_u, WHITE));
        assert(ch_u.walk_knight(BLACK, G8, D3, bb_sq(C2), true, false)); // Nd3+ checks Ke1!
        assert(ch_u.pos().turn == WHITE && ch_u.pos().in_check(WHITE));
        ch_u.push(Move(C2, D3)); // `X3c: c2xd3` kills Black's LAST knight (`Starved(v)`) with `Qd1` DEAD!
        Position v = replay_and_verify(WHITE, ch_u.history, true);
        assert(!v.has_piece(D1) && count_reversible_cr_moves(v, BLACK) == 0 && v.castling == ALL_CASTLING);

        Choreographer ch(BLACK);
        bool ok = ch.walk_knight(BLACK, B8, D3, bb_sq(C2), true, false); // B8(D)->D3(L) = ODD -> ends at WHITE!
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(C2, D3));
            ok = ch.play_seq_for(WHITE, white_slider_3cyc(2)) &&
                 ch.walk_knight(BLACK, G8, D1, 0, false, true) &&
                 ch.walk_knight(BLACK, D1, B3, bb_sq(A2)) &&
                 park_home(ch, WHITE, bb_sq(B3));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(A2, B3)); ok = (ch.pos().state_key() == v.state_key()); }
            else ok = false;
        } else ok = false;
        st.record("D4(Seam-NS->Starved):X3c-c2xd3+Qd1dead", ok, "Seam c2xd3 + Qd1 dead (KQkq)", WHITE, ch_u.history, BLACK, ch.history);
    }

    // 3. `X6d a2xb3` (`WQ = 0`, `Non-Starved(u) -> Starved(v)`: kills Black's LAST knight AND unlocks `{a1,a2,a3}`!)
    {
        Choreographer ch_u(BLACK);
        assert(vacate_knight(ch_u, WHITE, B1));
        assert(ch_u.play_seq_for(WHITE, {Move(A1, B1), Move(B1, A1)})); // WQ = 0!
        assert(park_home(ch_u, WHITE));
        assert(exec_sac(ch_u, WHITE, Move(H2, G3), 0, G8));
        assert(park_home(ch_u, WHITE));
        assert(ch_u.walk_knight(BLACK, B8, B3, bb_sq(A2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3)); // `X6d`: kills Black's LAST knight AND opens `a`-file with `WQ = 0`!
        Position v = replay_and_verify(BLACK, ch_u.history, true);
        assert(v.castling == (WK | BK | BQ) && count_reversible_cr_moves(v, BLACK) == 0);

        // Close from WHITE via Early Timing: execute `a2xb3` FIRST (while BN2 alive!), run `Ra1-a2-a3-a1`, then `h2xg3`!
        Choreographer ch(WHITE);
        bool ok = exec_sac(ch, WHITE, Move(A2, B3), 0, B8) &&
                  ch.play_seq_for(WHITE, {Move(A1, A2), Move(A2, A3), Move(A3, A1)}) && // drops WQ=0 + flips parity!
                  park_home(ch, WHITE) &&
                  ch.walk_knight(BLACK, G8, G3, bb_sq(H2));
        if (ok && ch.pos().turn == WHITE) { ch.push(Move(H2, G3)); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record("D4(Seam-NS->Starved):X6d-a2xb3(WQ=0)", ok, "Seam X6d a2xb3 WQ=0", BLACK, ch_u.history, WHITE, ch.history);
    }

    // 4. `X6d f2xe3` (`WK = WQ = 0`, `Non-Starved(u) -> Starved(v)`: kills Black's LAST knight AND unlocks `Ke1-f2`!)
    {
        Choreographer ch_u(BLACK);
        assert(vacate_knight(ch_u, WHITE, B1));
        assert(ch_u.play_seq_for(WHITE, {Move(A1, B1), Move(B1, A1)}));
        assert(vacate_knight(ch_u, WHITE, G1));
        assert(ch_u.play_seq_for(WHITE, {Move(H1, G1), Move(G1, H1)})); // WK=WQ=0!
        assert(park_home(ch_u, WHITE));
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, B8));
        assert(park_home(ch_u, WHITE));
        assert(ch_u.walk_knight(BLACK, G8, E3, bb_sq(F2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(F2, E3)); // `X6d`: kills Black's LAST knight AND vacates `f2` with `WK=WQ=0`!
        Position v = replay_and_verify(BLACK, ch_u.history, true);
        assert(v.castling == (BK | BQ) && count_reversible_cr_moves(v, BLACK) == 0);

        // Close from WHITE: execute `f2xe3` FIRST (while BN2 alive!), run `Ke1` 7-cycle `e1-f2-f3-g4-g3-f3-f2-e1`
        // (drops WK=WQ=0 + flips parity!), then kill BN2 on `a2xb3`!
        Choreographer ch(WHITE);
        std::vector<Move> k7 = {Move(E1, F2), Move(F2, F3), Move(F3, G4), Move(G4, G3), Move(G3, F3), Move(F3, F2), Move(F2, E1)};
        bool ok = exec_sac(ch, WHITE, Move(F2, E3), 0, G8) &&
                  ch.play_seq_for(WHITE, k7) &&
                  park_home(ch, WHITE) &&
                  ch.walk_knight(BLACK, B8, B3, bb_sq(A2));
        if (ok && ch.pos().turn == WHITE) { ch.push(Move(A2, B3)); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record("D4(Seam-NS->Starved):X6d-f2xe3(cr=kq)", ok, "Seam X6d f2xe3 cr=kq", BLACK, ch_u.history, WHITE, ch.history);
    }

    // 5. `X3b_EP` (`e2-e4, d4xe3 e.p.` in Regime II WITH `Bf1` DEAD — Q2 Catch #3!)
    {
        // Build Regime II B2 (`a7xb6xc5xd4`, `f2xe3xd4` -> `Bf1` dead on f1, `e2-e4`, `d4xe3 e.p.`!)
        // Wait: `f2xe3, e3xd4` kills BN1 (after BN1 killed Bf1 on f1!) & BN2, `a7xb6, b6xc5` kills WN1 & WN2,
        // `c5xd4` (`stm = W`), `e2-e4` (`eff_ep = e3`!), `d4xe3 e.p.`!
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(BLACK, G8, F1, 0, false, true)); // kills Bf1!
        assert(ch_u.walk_knight(BLACK, F1, E3, bb_sq(F2)));
        assert(ch_u.play_with_lift(WHITE, Move(F2, E3), bb_sq(E3)));
        assert(exec_sac(ch_u, BLACK, Move(A7, B6), 0, G1));
        assert(vacate_knight(ch_u, WHITE, B1, bb_sq(D4) | bb_sq(C5)));
        assert(vacate_knight(ch_u, BLACK, B8, bb_sq(D4) | bb_sq(C5)));
        assert(sync_double_death(ch_u, Move(E3, D4), Move(B6, C5)));
        assert(ch_u.pos().turn == BLACK);
        ch_u.push(Move(C5, D4));
        ch_u.push(Move(E2, E4)); // sets eff_ep = e3!
        assert(ch_u.pos().has_legal_en_passant());
        ch_u.push(Move(D4, E3)); // `d4xe3 e.p.` with Bf1 DEAD & 0 knights & full KQkq!
        Position v_ep = replay_and_verify(BLACK, ch_u.history, true);
        assert(!v_ep.has_piece(F1) && v_ep.castling == ALL_CASTLING);

        // Close from WHITE via Direct Path Swap (`e2xd3` flips BN color WITHOUT touching `e3` or needing `Bf1`!)
        // + 4-Ply Finale (`d3-d4 -> c5xd4 -> f2xe3 -> d4xe3`)!
        Choreographer ch4(WHITE);
        bool ok = ch4.walk_knight(BLACK, B8, B4) && // 2 moves (B8->C6->B4) -> turn == WHITE!
                  ch4.play_with_lift(WHITE, Move(B1, C3)); // turn == BLACK!
        if (ok && ch4.pos().turn == BLACK) {
            ch4.push(Move(B4, D3)); // Nd3+ checks Ke1!
            ch4.push(Move(E2, D3)); // e2xd3 evades & kills BN1 on Light d3 (leaves e3 EMPTY!)
            ok = ch4.walk_knight(BLACK, G8, F1, 0, false, true) &&     // kills Bf1!
                 exec_sac(ch4, BLACK, Move(A7, B6), 0, G1, bb_sq(F1)) &&  // kills WN1 (F1 shuttles freely & restores!)
                 ch4.walk_knight(BLACK, F1, E3, bb_sq(F2)) &&          // BN2 parked on empty e3!
                 ch4.walk_knight(WHITE, C3, C5, bb_sq(B6), false, false, bb_sq(E3)); // WN2 -> c5!
            if (ok && ch4.pos().turn == BLACK) {
                ch4.push(Move(B6, C5)); // kills WN2
                ch4.push(Move(D3, D4)); // e2-pawn steps onto d4
                ch4.push(Move(C5, D4)); // kills e2-pawn
                ch4.push(Move(F2, E3)); // kills BN2 on e3
                ch4.push(Move(D4, E3)); // kills f2-pawn -> exact v_ep!
                ok = (ch4.pos().state_key() == v_ep.state_key());
            } else ok = false;
        } else ok = false;
        st.record("D4(Seam-DeadSlider):X3b_EP(Bf1dead+0N)", ok, "Seam X3b_EP d4xe3 e.p. with Bf1 dead", BLACK, ch_u.history, WHITE, ch4.history);
    }
}

int main() {
    AuditStats st;
    run_suite_c1(st);
    run_suite_c2(st);
    run_suite_c3(st);
    run_suite_d1(st);
    run_suite_d2(st);
    run_suite_d3(st);

    std::cout << "\n=== SUITE C & D TAG BREAKDOWN ===\n";
    for (const auto& [k, cnt] : st.by_tag) {
        std::cout << "  " << k << " : " << cnt << "\n";
    }
    std::cout << "\n==========================================================\n";
    std::cout << "SUITES C & D (TRAP-STARVED, CR=1..15, SLIDERS, O-O, MATES, X6c, V1):\n";
    std::cout << "  Total Cases Audited: " << st.closed_cases << " / " << st.total_cases
              << " CLOSED (" << st.failed_cases << " FAILED)\n";
    std::cout << "==========================================================\n";
    return st.failed_cases == 0 ? 0 : 1;
}
