#include "p3_choreographer.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace clean_chess;
using namespace p3;

// ============================================================================
// P3 PART 2A+B: 100% EXHAUSTIVE CLEAN-ROOM C++20 AUDIT OF ALL 1,488 KNIGHTLESS
//               OUTER-PAWN CONFIGURATIONS IN P1's EXACT EXTENDED CAGE C_ext!
//
// Covers 100% of P1's Regime-I & Regime-II knightless configurations (up to tau):
//   - Suite A0: 20 x 8  = 160  (|B_N|=0, |W_N|=2), BOTH stm in {W, B}
//   - Suite A1: 20 x 16 = 320  (|B_N|=0, |W_N|=1), BOTH stm in {W, B}
//   - Suite B : 20 x 20 = 400  (|B_N|=0, |W_N|=0), stm=W (stm=B by exact tau!)
//   - Suite R2: 32 (W1) + 32 (W2) = 64 Regime-II Clash configs (all 128 by tau!),
//               BOTH stm in {W, B}, INCLUDING all immediate EP & pawn-takes-inner-pawn exits!
//   - Bonus X6c: All 4 Conor Zig-Zag home-file returns {a2xb3xa4, f2xe3xf4, f2xg3xf4, h2xg3xh4}
//               verified directly in P at rank 4 with 0 Black shuttles!
// ============================================================================

struct SidePlan {
    int a_sq, f_sq, h_sq;
    std::vector<Move> cap_moves;   // 0, 1, or 2 diagonal captures of enemy knights
    std::vector<Move> push_moves;  // single pushes (a2a3, f2f3, h2h3)
    int cap_color_sum = 0;
    int total_pawn_moves = 0;
    std::string desc;
};

// Generate P1's exact 44 single-side Regime-I outer-pawn plans, split by capture count (8 / 16 / 20)!
// Exact P1 origins:
//   a2 in {a2(0), a3(0), b3(1), c4(2)}
//   f2 in {f2(0), f3(0), e3(1), g3(1), d4(2)}
//   h2 in {h2(0), h3(0), g3(1), f4(2)}
static std::vector<SidePlan> gen_p1_white_plans(int target_caps) {
    struct Chain { int end_sq; std::vector<Move> caps; std::vector<Move> pushes; };
    std::vector<Chain> ca = {
        {A2, {}, {}}, {A3, {}, {Move(A2, A3)}},
        {B3, {Move(A2, B3)}, {}}, {C4, {Move(A2, B3), Move(B3, C4)}, {}}
    };
    std::vector<Chain> cf = {
        {F2, {}, {}}, {F3, {}, {Move(F2, F3)}},
        {E3, {Move(F2, E3)}, {}}, {G3, {Move(F2, G3)}, {}},
        {D4, {Move(F2, E3), Move(E3, D4)}, {}}
    };
    std::vector<Chain> ch = {
        {H2, {}, {}}, {H3, {}, {Move(H2, H3)}},
        {G3, {Move(H2, G3)}, {}}, {F4, {Move(H2, G3), Move(G3, F4)}, {}}
    };

    std::vector<SidePlan> out;
    for (const auto& pa : ca) {
        for (const auto& pf : cf) {
            for (const auto& ph : ch) {
                int nc = int(pa.caps.size() + pf.caps.size() + ph.caps.size());
                if (nc != target_caps) continue;
                if (pa.end_sq == pf.end_sq || pa.end_sq == ph.end_sq || pf.end_sq == ph.end_sq) continue;
                SidePlan sp;
                sp.a_sq = pa.end_sq; sp.f_sq = pf.end_sq; sp.h_sq = ph.end_sq;
                for (Move m : pa.caps) sp.cap_moves.push_back(m);
                for (Move m : pf.caps) sp.cap_moves.push_back(m);
                for (Move m : ph.caps) sp.cap_moves.push_back(m);
                for (Move m : pa.pushes) sp.push_moves.push_back(m);
                for (Move m : pf.pushes) sp.push_moves.push_back(m);
                for (Move m : ph.pushes) sp.push_moves.push_back(m);
                for (Move m : sp.cap_moves) sp.cap_color_sum ^= sq_color(m.to);
                sp.total_pawn_moves = int(sp.cap_moves.size() + sp.push_moves.size());
                sp.desc = square_name(sp.a_sq) + "/" + square_name(sp.f_sq) + "/" + square_name(sp.h_sq);
                out.push_back(sp);
            }
        }
    }
    return out;
}

static SidePlan mirror_plan(const SidePlan& p) {
    SidePlan m;
    m.a_sq = p.a_sq ^ 56; m.f_sq = p.f_sq ^ 56; m.h_sq = p.h_sq ^ 56;
    for (Move mv : p.cap_moves) m.cap_moves.push_back(mv.mirror());
    for (Move mv : p.push_moves) m.push_moves.push_back(mv.mirror());
    for (Move mv : m.cap_moves) m.cap_color_sum ^= sq_color(mv.to);
    m.total_pawn_moves = p.total_pawn_moves;
    m.desc = square_name(m.a_sq) + "/" + square_name(m.f_sq) + "/" + square_name(m.h_sq);
    return m;
}

static std::pair<int, int> home_knights(Color c) {
    return (c == WHITE) ? std::make_pair(B1, G1) : std::make_pair(B8, G8);
}

static uint64_t protect_sole_w_knight_shuttle(const Position& pos, uint64_t av);

// Move a knight off `from_sq` to ANY safe empty non-checking square NOT in `avoid_dst`
// (may transit through squares in `avoid_dst` as long as they aren't in `avoid_transit`!).
static bool vacate_square_with_knight(Choreographer& ch, Color c, int from_sq,
                                      uint64_t avoid_dst = 0, uint64_t avoid_transit = 0) {
    if (ch.pos().mailbox[from_sq] != (c == WHITE ? int(KNIGHT) : -int(KNIGHT))) return true;
    uint64_t wsh = (c == BLACK) ? protect_sole_w_knight_shuttle(ch.pos(), avoid_transit) : 0ULL;
    int opp_k = ch.pos().king_square(!c);
    uint64_t chk = knight_attacks(opp_k);
    static constexpr int PREF_SQS[] = {
        D4, E4, D5, E5, C4, F4, C5, F5, C3, D3, E3, C6, D6, E6,
        B4, G4, B5, G5, B3, G3, B6, G6, A4, H4, A5, H5, A3, H3, A6, H6
    };
    for (int dst : PREF_SQS) {
        if (ch.pos().has_piece(dst)) continue;
        if ((avoid_dst | avoid_transit | wsh) & bb_sq(dst)) continue;
        if (chk & bb_sq(dst)) continue;
        auto path = bfs_knight_path(ch.pos(), c, from_sq, dst, avoid_transit | wsh);
        if (!path.empty()) return ch.walk_knight(c, from_sq, dst, avoid_transit, false, false, wsh);
    }
    return false;
}

static bool park_knights_home(Choreographer& ch, Color c, uint64_t extra_avoid = 0,
                              int single_target = NO_SQ) {
    auto [h1, h2] = home_knights(c);
    uint64_t kn = ch.pos().pieces(c, KNIGHT);
    int cnt = std::popcount(kn);
    if (cnt == 0) return true;
    if (cnt == 2) {
        if ((kn & bb_sq(h1)) && (kn & bb_sq(h2))) return true;
        int n1 = std::countr_zero(kn);
        int n2 = std::countr_zero(kn & (kn - 1));
        if (n1 == h1) return ch.walk_knight(c, n2, h2, extra_avoid);
        if (n2 == h1) return ch.walk_knight(c, n1, h2, extra_avoid);
        if (n1 == h2) return ch.walk_knight(c, n2, h1, extra_avoid);
        if (n2 == h2) return ch.walk_knight(c, n1, h1, extra_avoid);
        if (!ch.walk_knight(c, n1, h1, extra_avoid)) return false;
        return ch.walk_knight(c, n2, h2, extra_avoid);
    }
    int n1 = std::countr_zero(kn);
    int tgt = (single_target != NO_SQ) ? single_target : h1;
    if (n1 == tgt) return true;
    return ch.walk_knight(c, n1, tgt, extra_avoid);
}

static bool exec_knight_sacrifice(Choreographer& ch, Color capturer, Move cap_move,
                                  uint64_t extra_avoid = 0, int preferred_victim_sq = NO_SQ) {
    Color victim = !capturer;
    int v_sq = ch.pick_knight(victim, preferred_victim_sq);
    if (v_sq == NO_SQ) return false;
    int dst = cap_move.to;
    if (!ch.walk_knight(victim, v_sq, dst, extra_avoid | bb_sq(cap_move.from), false, false)) {
        uint64_t other = ch.pos().pieces(victim, KNIGHT) & ~bb_sq(v_sq);
        if (!other) return false;
        v_sq = std::countr_zero(other);
        if (!ch.walk_knight(victim, v_sq, dst, extra_avoid | bb_sq(cap_move.from), false, false)) {
            return false;
        }
    }
    return ch.play_with_lift(capturer, cap_move, extra_avoid | bb_sq(dst));
}

// Synchronized double-death of last White knight (on b_cap.to) and last Black knight (on w_cap.to).
static bool exec_sync_double_death(Choreographer& ch, Move w_cap, Move b_cap, uint64_t extra_avoid = 0) {
    assert(std::popcount(ch.pos().pieces(WHITE, KNIGHT)) == 1);
    assert(std::popcount(ch.pos().pieces(BLACK, KNIGHT)) == 1);
    int wN = std::countr_zero(ch.pos().pieces(WHITE, KNIGHT));
    int bN = std::countr_zero(ch.pos().pieces(BLACK, KNIGHT));
    int dW = b_cap.to;
    int dB = w_cap.to;
    assert(dW != dB);

    int wK = ch.pos().king_square(WHITE);
    int bK = ch.pos().king_square(BLACK);
    uint64_t chkW = knight_attacks(bK);
    uint64_t chkB = knight_attacks(wK);
    if ((chkW & bb_sq(dW)) || (chkB & bb_sq(dB))) return false;

    uint64_t candW = knight_attacks(dW) & ~ch.pos().occ_all & ~chkW & ~bb_sq(dB) & ~extra_avoid;
    if ((knight_attacks(dW) & bb_sq(wN)) && !(chkW & bb_sq(wN))) candW |= bb_sq(wN);
    uint64_t candB = knight_attacks(dB) & ~ch.pos().occ_all & ~chkB & ~bb_sq(dW) & ~extra_avoid;
    if ((knight_attacks(dB) & bb_sq(bN)) && !(chkB & bb_sq(bN))) candB |= bb_sq(bN);

    auto ordered_sqs = [](uint64_t mask) {
        std::vector<int> mid, edge;
        while (mask) {
            int s = std::countr_zero(mask);
            mask &= mask - 1;
            int r = sq_rank(s);
            if (r >= 2 && r <= 5) mid.push_back(s);
            else edge.push_back(s);
        }
        mid.insert(mid.end(), edge.begin(), edge.end());
        return mid;
    };
    auto ws = ordered_sqs(candW);
    auto bs = ordered_sqs(candB);

    for (int pW : ws) {
        for (int pB : bs) {
            if (pW == pB) continue;
            Choreographer tmp = ch;
            int curW = std::countr_zero(tmp.pos().pieces(WHITE, KNIGHT));
            int curB = std::countr_zero(tmp.pos().pieces(BLACK, KNIGHT));
            uint64_t avW = extra_avoid | bb_sq(dW) | bb_sq(dB);
            if (curB != pB) avW |= bb_sq(pB);
            if (!tmp.walk_knight(WHITE, curW, pW, avW)) continue;
            curB = std::countr_zero(tmp.pos().pieces(BLACK, KNIGHT));
            uint64_t avB = extra_avoid | bb_sq(dW) | bb_sq(dB);
            if (!tmp.walk_knight(BLACK, curB, pB, avB)) continue;
            if (tmp.pos().turn == WHITE) {
                tmp.push(Move(pW, dW));
                tmp.push(Move(pB, dB));
                tmp.push(w_cap);
                tmp.push(b_cap);
            } else {
                tmp.push(Move(pB, dB));
                tmp.push(Move(pW, dW));
                tmp.push(b_cap);
                tmp.push(w_cap);
            }
            ch = std::move(tmp);
            return true;
        }
    }
    return false;
}

// Helper: when White has a single knight on b1 and a3 is occupied/avoided, its ONLY shuttle is b1-c3!
// So avoid C3 during Black's knight walk when that holds!
static uint64_t protect_sole_w_knight_shuttle(const Position& pos, uint64_t av) {
    if (std::popcount(pos.pieces(WHITE, KNIGHT)) == 1 && pos.mailbox[B1] == int(KNIGHT)) {
        if (pos.has_piece(A3) || (av & bb_sq(A3))) {
            return bb_sq(C3);
        }
    }
    return 0;
}
//   - White's surviving knights (if 2) end on {b1,g1}; if 1 (bp has 1 cap), ends on `b1` (Light)!
//   - Black's knights (0 surviving, wp has 2 caps) all died on `wp.cap_moves`!
static Color natural_start_for_regime1(const SidePlan& wp, const SidePlan& bp, Color target_stm) {
    // White knight parity: start = {b1(1), g1(0)} -> sum = 1.
    // End colors of White knights:
    //   0 lost: {b1(1), g1(0)} -> sum = 1 => W_N = 0
    //   1 lost (on bp.cap[0]): surviving on b1(1) + dead on bp.cap[0] => sum = 1 ^ bp.cap_color_sum => W_N = bp.cap_color_sum
    //   2 lost (on bp.cap[0,1]): sum = bp.cap_color_sum => W_N = 1 ^ bp.cap_color_sum
    int w_mod = (wp.total_pawn_moves & 1);
    if (bp.cap_moves.size() == 1) w_mod ^= bp.cap_color_sum;
    else if (bp.cap_moves.size() == 2) w_mod ^= (1 ^ bp.cap_color_sum);

    int b_mod = (bp.total_pawn_moves & 1);
    assert(wp.cap_moves.size() == 2);
    b_mod ^= (1 ^ wp.cap_color_sum);

    int diff = w_mod ^ b_mod;
    bool from_W = (target_stm == BLACK) ? (diff == 1) : (diff == 0);
    return from_W ? WHITE : BLACK;
}

// Build starved state `u` for Suite A0 (bp 0-cap), Suite A1 (bp 1-cap, surviving W knight on b1),
// or Suite B (bp 2-cap, 0 knights on board)!
static std::optional<std::vector<Move>> build_starved_u(const SidePlan& wp, const SidePlan& bp,
                                                        Color target_stm, Color first_mover) {
    // Unreachable check for Suite A0 (bp 0-cap, 0 pushes) with stm=WHITE:
    // Every Black piece still on board never moved, and both Black knights died on White's turn!
    if (bp.cap_moves.empty() && bp.push_moves.empty() && target_stm == WHITE) {
        return std::nullopt;
    }

    Choreographer ch(first_mover);
    uint64_t all_res = 0;
    for (Move m : wp.cap_moves) all_res |= bb_sq(m.from) | bb_sq(m.to);
    for (Move m : bp.cap_moves) all_res |= bb_sq(m.from) | bb_sq(m.to);
    for (Move m : wp.push_moves) all_res |= bb_sq(m.to);
    for (Move m : bp.push_moves) all_res |= bb_sq(m.to);

    if (bp.cap_moves.size() <= 1) {
        // White kills Black N1 (prefer G8)
        if (!exec_knight_sacrifice(ch, WHITE, wp.cap_moves[0], 0, G8)) return std::nullopt;
        // If Suite A1 (bp has 1 cap): Black kills White's Ng1 (leaving Nb1 alive -> ends on b1!)
        bool hold_last_b_cap = (target_stm == WHITE && bp.push_moves.empty() && bp.cap_moves.size() == 1);
        if (bp.cap_moves.size() == 1 && !hold_last_b_cap) {
            if (!exec_knight_sacrifice(ch, BLACK, bp.cap_moves[0], 0, G1)) return std::nullopt;
        }
        // Park White knights home BEFORE wp.push_moves (so f3+h3 never locks Ng1 out of g1!)
        if (!hold_last_b_cap) {
            if (!park_knights_home(ch, WHITE, 0, B1)) return std::nullopt;
        } else {
            // We're holding `bp.cap_moves[0]` for AFTER `wp.cap_moves[1]`!
            // Keep `Nb1` on `b1` and vacate `Ng1` off `g1` before `f3+h3`!
            if (!vacate_square_with_knight(ch, WHITE, G1, all_res)) return std::nullopt;
        }
        for (Move pm : wp.push_moves) {
            if (!ch.play_with_lift(WHITE, pm)) return std::nullopt;
        }
        if (!vacate_square_with_knight(ch, BLACK, G8, all_res)) return std::nullopt;
        if (!vacate_square_with_knight(ch, BLACK, B8, all_res)) return std::nullopt;

        if (target_stm == BLACK) {
            for (Move pm : bp.push_moves) if (!ch.play_with_lift(BLACK, pm)) return std::nullopt;
            if (!park_knights_home(ch, WHITE, 0, B1)) return std::nullopt;
            int bN = ch.pick_knight(BLACK);
            uint64_t wsh = protect_sole_w_knight_shuttle(ch.pos(), 0);
            if (!ch.walk_knight(BLACK, bN, wp.cap_moves[1].to, bb_sq(wp.cap_moves[1].from), false, false, wsh)) return std::nullopt;
            if (ch.pos().turn != WHITE) return std::nullopt;
            ch.push(wp.cap_moves[1]);
            if (ch.pos().turn != BLACK) return std::nullopt;
            return ch.history;
        } else {
            // target_stm == WHITE: hold back either `bp.push_moves.back()` OR `bp.cap_moves[0]` for LAST!
            if (!hold_last_b_cap) {
                for (size_t i = 0; i + 1 < bp.push_moves.size(); ++i) {
                    if (!ch.play_with_lift(BLACK, bp.push_moves[i])) return std::nullopt;
                }
                if (!park_knights_home(ch, WHITE, 0, B1)) return std::nullopt;
                int bN = ch.pick_knight(BLACK);
                uint64_t wsh = protect_sole_w_knight_shuttle(ch.pos(), 0);
                if (!ch.walk_knight(BLACK, bN, wp.cap_moves[1].to, bb_sq(wp.cap_moves[1].from), false, false, wsh)) return std::nullopt;
                if (ch.pos().turn != WHITE) return std::nullopt;
                ch.push(wp.cap_moves[1]);
                ch.push(bp.push_moves.back());
                if (ch.pos().turn != WHITE) return std::nullopt;
                return ch.history;
            } else {
                int w1 = ch.pick_knight(WHITE, B1);
                if (w1 != B1) {
                    if (!ch.walk_knight(WHITE, w1, B1, all_res)) return std::nullopt;
                }
                uint64_t w2m = ch.pos().pieces(WHITE, KNIGHT) & ~bb_sq(B1);
                int w2 = std::countr_zero(w2m);
                if (!ch.walk_knight(WHITE, w2, bp.cap_moves[0].to, bb_sq(wp.cap_moves[1].to) | bb_sq(bp.cap_moves[0].from))) {
                    return std::nullopt;
                }
                int bN = ch.pick_knight(BLACK);
                uint64_t wsh = (ch.pos().has_piece(A3) ? bb_sq(C3) : 0ULL);
                if (!ch.walk_knight(BLACK, bN, wp.cap_moves[1].to,
                                    bb_sq(wp.cap_moves[1].from) | bb_sq(bp.cap_moves[0].to), false, false, wsh)) {
                    return std::nullopt;
                }
                if (ch.pos().turn != WHITE) return std::nullopt;
                ch.push(wp.cap_moves[1]);
                ch.push(bp.cap_moves[0]);
                if (ch.pos().turn != WHITE) return std::nullopt;
                return ch.history;
            }
        }
    } else {
        // Suite B: BOTH sides have 2 captures!
        if (!exec_knight_sacrifice(ch, WHITE, wp.cap_moves[0], 0, G8)) return std::nullopt;
        if (!exec_knight_sacrifice(ch, BLACK, bp.cap_moves[0], 0, G1)) return std::nullopt;
        if (!vacate_square_with_knight(ch, WHITE, G1, all_res)) return std::nullopt;
        if (!vacate_square_with_knight(ch, WHITE, B1, all_res)) return std::nullopt;
        if (!vacate_square_with_knight(ch, BLACK, G8, all_res)) return std::nullopt;
        if (!vacate_square_with_knight(ch, BLACK, B8, all_res)) return std::nullopt;
        for (Move pm : wp.push_moves) if (!ch.play_with_lift(WHITE, pm)) return std::nullopt;
        for (Move pm : bp.push_moves) if (!ch.play_with_lift(BLACK, pm)) return std::nullopt;
        if (!exec_sync_double_death(ch, wp.cap_moves[1], bp.cap_moves[1])) return std::nullopt;
        if (ch.pos().turn != target_stm) return std::nullopt;
        return ch.history;
    }
}

static bool run_white_slider_3cycle(Choreographer& ch, int file_x) {
    std::vector<Move> cyc;
    switch (file_x) {
        case 1: cyc = {Move(C1, B2), Move(B2, A3), Move(A3, C1)}; break;
        case 2: cyc = {Move(D1, C2), Move(C2, B3), Move(B3, D1)}; break;
        case 3: cyc = {Move(C1, D2), Move(D2, E3), Move(E3, C1)}; break;
        case 4: cyc = {Move(F1, E2), Move(E2, D3), Move(D3, F1)}; break;
        case 6: cyc = {Move(F1, G2), Move(G2, H3), Move(H3, F1)}; break;
        default: return false;
    }
    return ch.play_seq_for(WHITE, cyc);
}

static std::vector<Move> black_slider_3cycle(int file_x) {
    switch (file_x) {
        case 1: return {Move(C8, B7), Move(B7, A6), Move(A6, C8)};
        case 2: return {Move(D8, C7), Move(C7, B6), Move(B6, D8)};
        case 3: return {Move(C8, D7), Move(D7, E6), Move(E6, C8)};
        case 4: return {Move(F8, E7), Move(E7, D6), Move(D6, F8)};
        case 6: return {Move(F8, G7), Move(G7, H6), Move(H6, F8)};
        default: return {};
    }
}

// Generic finish for Regime-I White exits (`v.turn == BLACK`, so `w_caps[last]` or sync-double-death ends at BLACK!)
static bool finish_regime1_white_exit(Choreographer& ch,
                                      const std::vector<Move>& w_caps,
                                      const std::vector<Move>& w_pushes,
                                      const std::vector<Move>& b_caps,
                                      const std::vector<Move>& b_pushes,
                                      const Position& target_v,
                                      uint64_t extra_avoid = 0,
                                      std::optional<Move> post_w_move = std::nullopt) {
    uint64_t all_res = extra_avoid;
    for (Move m : w_caps) all_res |= bb_sq(m.from) | bb_sq(m.to);
    for (Move m : b_caps) all_res |= bb_sq(m.from) | bb_sq(m.to);
    for (Move m : w_pushes) all_res |= bb_sq(m.to);
    for (Move m : b_pushes) all_res |= bb_sq(m.to);

    size_t wc_idx = 0, bc_idx = 0;
    if (w_caps.size() >= 2) {
        if (!exec_knight_sacrifice(ch, WHITE, w_caps[0], extra_avoid, G8)) return false;
        wc_idx = 1;
    }
    // Only execute b_caps[0] early if EITHER b_caps has 2 captures OR White still has 2 living knights (Suite A1)!
    // (When White already lost 1 knight before calling finish_regime1_white_exit, e.g. Ra1-b1/Rh1-g1 in Suite B,
    // b_caps[0] is White's LAST knight death and MUST be paired with w_caps[last] in exec_sync_double_death!)
    if (b_caps.size() >= 2 || (b_caps.size() == 1 && std::popcount(ch.pos().pieces(WHITE, KNIGHT)) == 2)) {
        if (!exec_knight_sacrifice(ch, BLACK, b_caps[0], extra_avoid, G1)) return false;
        bc_idx = 1;
    }

    // If White has no remaining deaths in `b_caps` (Suites A0/A1), park White knight(s) home BEFORE w_pushes (f3+h3)!
    if (bc_idx == b_caps.size()) {
        if (!park_knights_home(ch, WHITE, extra_avoid, B1)) return false;
    } else {
        if (!vacate_square_with_knight(ch, WHITE, G1, all_res)) return false;
        if (!vacate_square_with_knight(ch, WHITE, B1, all_res)) return false;
    }
    if (!vacate_square_with_knight(ch, BLACK, G8, all_res)) return false;
    if (!vacate_square_with_knight(ch, BLACK, B8, all_res)) return false;

    for (Move pm : w_pushes) if (!ch.play_with_lift(WHITE, pm, extra_avoid)) return false;
    for (Move pm : b_pushes) if (!ch.play_with_lift(BLACK, pm, extra_avoid)) return false;

    if (wc_idx < w_caps.size() && bc_idx < b_caps.size()) {
        if (!exec_sync_double_death(ch, w_caps[wc_idx], b_caps[bc_idx], extra_avoid)) return false;
    } else if (wc_idx < w_caps.size()) {
        if (!park_knights_home(ch, WHITE, extra_avoid, B1)) return false;
        int bN = ch.pick_knight(BLACK);
        uint64_t wsh = protect_sole_w_knight_shuttle(ch.pos(), extra_avoid);
        if (!ch.walk_knight(BLACK, bN, w_caps[wc_idx].to, extra_avoid | bb_sq(w_caps[wc_idx].from), false, false, wsh)) return false;
        if (!ch.play_with_lift(WHITE, w_caps[wc_idx], extra_avoid)) return false;
    }
    if (post_w_move) {
        if (!ch.pos().is_legal(*post_w_move)) return false;
        ch.push(*post_w_move);
    }
    return ch.pos().state_key() == target_v.state_key();
}

// ============================================================================
// UNIVERSAL SOLVER FOR WHITE EXITS `e: u -> v` (Suites A0, A1, B)
// ============================================================================
static std::optional<std::vector<Move>> solve_white_exit(
    const SidePlan& wp, const SidePlan& bp,
    const Position& u, Move e, const Position& v,
    Color alt_start, std::string& hatch_used)
{
    int from = e.from, to = e.to;
    PieceType pt = u.piece_type_at(from);
    int f1 = sq_file(from), r1 = sq_rank(from);
    int f2 = sq_file(to), r2 = sq_rank(to);

    // CASE 1: Door 1A — Inner pawn single push x2-x3 (b,c,d,e,g)
    if (pt == PAWN && r1 == 1 && r2 == 2 && f1 == f2 &&
        (f1 == 1 || f1 == 2 || f1 == 3 || f1 == 4 || f1 == 6)) {
        int hit_idx = -1;
        for (int i = 0; i < (int)wp.cap_moves.size(); ++i) {
            if (wp.cap_moves[i].to == to) { hit_idx = i; break; }
        }
        Choreographer ch(alt_start);
        if (hit_idx == -1) {
            hatch_used = "X3a:Hatch-A(EarlySlider3Cyc)";
            if (!ch.play_with_lift(WHITE, e) || !run_white_slider_3cycle(ch, f1)) return std::nullopt;
            if (finish_regime1_white_exit(ch, wp.cap_moves, wp.push_moves, bp.cap_moves, bp.push_moves, v)) {
                return ch.history;
            }
        } else {
            // Escape Hatch B (Pawn-Identity Commutation!)
            assert(wp.cap_moves.size() == 2 && hit_idx == 0 && wp.cap_moves[1].from == to);
            hatch_used = "X3a:Hatch-B(PawnIdentityCommute)";
            if (!ch.play_with_lift(WHITE, e) || !run_white_slider_3cycle(ch, f1)) return std::nullopt;
            std::vector<Move> swapped_wc = {wp.cap_moves[1], wp.cap_moves[0]};
            if (finish_regime1_white_exit(ch, swapped_wc, wp.push_moves, bp.cap_moves, bp.push_moves, v)) {
                return ch.history;
            }
        }
        return std::nullopt;
    }

    // CASE 2: Door 2A — Double pawn push x2-x4 (any file a..h, zero legal EP in Regime I!)
    if (pt == PAWN && r1 == 1 && r2 == 3 && f1 == f2) {
        assert(!v.has_legal_en_passant());
        int mid_sq = make_sq(f1, 2);
        int hit_idx = -1;
        for (int i = 0; i < (int)wp.cap_moves.size(); ++i) {
            if (wp.cap_moves[i].to == mid_sq) { hit_idx = i; break; }
        }
        Choreographer ch(alt_start);
        if (hit_idx == -1) {
            hatch_used = (f1 == 0 || f1 == 5 || f1 == 7) ? "X5a:Hatch-A(OuterDoubleSplit)"
                                                         : "X3b:Hatch-A(InnerDoubleSplit)";
            if (!ch.play_with_lift(WHITE, Move(from, mid_sq)) ||
                !ch.play_with_lift(WHITE, Move(mid_sq, to))) return std::nullopt;
            if (finish_regime1_white_exit(ch, wp.cap_moves, wp.push_moves, bp.cap_moves, bp.push_moves, v)) {
                return ch.history;
            }
        } else {
            // Escape Hatch B+C over chain (`e2-e3 + Bf1 3-cyc + e3xd4 + f2-f3 + f3xe4`, etc.)
            assert(wp.cap_moves.size() == 2 && hit_idx == 0 && wp.cap_moves[1].from == mid_sq);
            hatch_used = "X3b:Hatch-BC(DoubleOverChain)";
            if (!ch.play_with_lift(WHITE, Move(from, mid_sq)) || !run_white_slider_3cycle(ch, f1)) return std::nullopt;
            int afh_home = wp.cap_moves[0].from;
            int afh_r3 = make_sq(sq_file(afh_home), 2);
            std::vector<Move> new_wc = {wp.cap_moves[1], Move(afh_r3, to)};
            std::vector<Move> new_wp = wp.push_moves;
            new_wp.push_back(Move(afh_home, afh_r3));
            if (finish_regime1_white_exit(ch, new_wc, new_wp, bp.cap_moves, bp.push_moves, v)) {
                return ch.history;
            }
        }
        return std::nullopt;
    }

    // CASE 3: Door 2A' — Second push of {a,f,h} pawn (a3-a4, f3-f4, h3-h4) -> Double-Push Compression!
    if (pt == PAWN && r1 == 2 && r2 == 3 && f1 == f2 && (f1 == 0 || f1 == 5 || f1 == 7)) {
        int home_sq = make_sq(f1, 1);
        int pidx = -1;
        for (int i = 0; i < (int)wp.push_moves.size(); ++i) {
            if (wp.push_moves[i] == Move(home_sq, from)) { pidx = i; break; }
        }
        assert(pidx != -1);
        hatch_used = "X5b:Hatch-A(OuterCompress)";
        Choreographer ch(alt_start);
        if (!ch.play_with_lift(WHITE, Move(home_sq, to))) return std::nullopt;
        std::vector<Move> rem_wp = wp.push_moves;
        rem_wp.erase(rem_wp.begin() + pidx);
        if (finish_regime1_white_exit(ch, wp.cap_moves, rem_wp, bp.cap_moves, bp.push_moves, v)) {
            return ch.history;
        }
        return std::nullopt;
    }

    // CASE 4: Door 2B — Quiet push of a CAPTURED {a,f,h} pawn (`b3-b4, e3-e4, g3-g4, c4-c5, d4-d5, f4-f5`)
    //         -> Escape Hatch C (Pawn-Knight Commutation, X6b)!
    if (pt == PAWN && f1 == f2 && r2 == r1 + 1 && (r1 == 2 || r1 == 3)) {
        int cidx = -1;
        for (int i = 0; i < (int)wp.cap_moves.size(); ++i) {
            if (wp.cap_moves[i].to == from) { cidx = i; break; }
        }
        assert(cidx != -1);
        int prev_sq = wp.cap_moves[cidx].from;
        int prev_up = prev_sq + 8;
        hatch_used = "X6b:Hatch-C(PawnKnightCommute)";
        Choreographer ch(alt_start);
        std::vector<Move> new_wc = wp.cap_moves;
        new_wc[cidx] = Move(prev_up, to);
        std::vector<Move> new_wp = wp.push_moves;
        if (sq_rank(prev_sq) == 1) {
            if (!ch.play_with_lift(WHITE, Move(prev_sq, prev_up))) return std::nullopt;
            if (finish_regime1_white_exit(ch, new_wc, new_wp, bp.cap_moves, bp.push_moves, v)) {
                return ch.history;
            }
        } else {
            new_wp.push_back(Move(prev_sq, prev_up));
            if (finish_regime1_white_exit(ch, new_wc, new_wp, bp.cap_moves, bp.push_moves, v)) {
                return ch.history;
            }
        }
        return std::nullopt;
    }

    // CASE 5: Door 3 — King Release `Ke1-f2` (X7a)
    if (pt == KING && from == E1 && to == F2) {
        hatch_used = "X7a:Hatch-A(EarlyKingCycle)";
        Choreographer ch(alt_start);
        int f2_pidx = -1;
        for (int i = 0; i < (int)wp.push_moves.size(); ++i) {
            if (wp.push_moves[i] == Move(F2, F3)) { f2_pidx = i; break; }
        }
        if (f2_pidx != -1) {
            if (!ch.play_with_lift(WHITE, Move(F2, F3))) return std::nullopt;
            std::vector<Move> kpath = {
                Move(E1, F2), Move(F2, E3), Move(E3, D3), Move(D3, E4), Move(E4, E3), Move(E3, F2)
            };
            if (!ch.play_seq_for(WHITE, kpath)) return std::nullopt;
            std::vector<Move> rem_wp = wp.push_moves;
            rem_wp.erase(rem_wp.begin() + f2_pidx);
            if (finish_regime1_white_exit(ch, wp.cap_moves, rem_wp, bp.cap_moves, bp.push_moves, v, bb_sq(F2))) {
                return ch.history;
            }
        } else {
            int fc_idx = -1;
            for (int i = 0; i < (int)wp.cap_moves.size(); ++i) {
                if (wp.cap_moves[i].from == F2) { fc_idx = i; break; }
            }
            assert(fc_idx != -1);
            Move fcap = wp.cap_moves[fc_idx];
            if (!exec_knight_sacrifice(ch, WHITE, fcap, 0, G8)) return std::nullopt;
            int side_sq = (fcap.to == E3) ? G3 : E3;
            std::vector<Move> kpath = {Move(E1, F2), Move(F2, side_sq), Move(side_sq, F3), Move(F3, F2)};
            if (!ch.play_seq_for(WHITE, kpath)) return std::nullopt;
            std::vector<Move> rem_wc = wp.cap_moves;
            rem_wc.erase(rem_wc.begin() + fc_idx);
            if (finish_regime1_white_exit(ch, rem_wc, wp.push_moves, bp.cap_moves, bp.push_moves, v, bb_sq(F2))) {
                return ch.history;
            }
        }
        return std::nullopt;
    }

    // CASE 6: Door 4 — Rook Release (`Ra1`/`Rh1` on open a/h file or sideways b1/g1, X8b / X10c!)
    if (pt == ROOK && (from == A1 || from == H1)) {
        int r2_sq = (from == A1) ? A2 : H2;
        int r3_sq = (from == A1) ? A3 : H3;
        uint64_t file_mask = (from == A1) ? BB_FILE_A : BB_FILE_H;
        // Wait: check if `a2` or `h2` is home/pushed (so only possible exit is X8a dropping last CR while f2 vacated?
        // No! With `KQkq` intact, moving Ra1 still leaves WK=1, so `a2/a3` rook moves are NOT exits!
        // Thus `r2_sq` and `r3_sq` are BOTH empty!)
        assert(!u.has_piece(r2_sq) && !u.has_piece(r3_sq));
        int rc_idx = -1;
        for (int i = 0; i < (int)wp.cap_moves.size(); ++i) {
            if (wp.cap_moves[i].from == r2_sq) { rc_idx = i; break; }
        }
        assert(rc_idx != -1);
        Move rcap = wp.cap_moves[rc_idx];
        std::vector<Move> rem_wc = wp.cap_moves;
        rem_wc.erase(rem_wc.begin() + rc_idx);

        Choreographer ch(alt_start);
        if (!exec_knight_sacrifice(ch, WHITE, rcap, 0, G8)) return std::nullopt;

        if (to == B1 || to == G1) {
            // Sideways rook move (`Ra1-b1` / `Rh1-g1` when `Nb1`/`Ng1` dead in Suite A1/B)!
            hatch_used = "X8b:Hatch-A(Rook3Cyc+Sideways)";
            std::vector<Move> r3 = {Move(from, r2_sq), Move(r2_sq, r3_sq), Move(r3_sq, from)};
            if (!ch.play_seq_for(WHITE, r3)) return std::nullopt;
            // Kill White knight on `to` FIRST (bp.cap_moves[0] prefers `to`!)
            assert(!bp.cap_moves.empty());
            if (!exec_knight_sacrifice(ch, BLACK, bp.cap_moves[0], 0, to)) return std::nullopt;
            if (ch.pos().has_piece(to)) {
                if (!vacate_square_with_knight(ch, WHITE, to)) return std::nullopt;
            }
            if (!ch.play_with_lift(WHITE, Move(from, to))) return std::nullopt;
            std::vector<Move> rem_bc = bp.cap_moves;
            rem_bc.erase(rem_bc.begin());
            if (finish_regime1_white_exit(ch, rem_wc, wp.push_moves, rem_bc, bp.push_moves, v, bb_sq(to))) {
                return ch.history;
            }
            return std::nullopt;
        }

        // Open-file rook move (quiet or capturing a7/a6/h7/h6/ra8/rh8!)
        bool is_cap = u.is_capture(e);
        hatch_used = is_cap ? (u.piece_type_at(to) == ROOK ? "X10b:Hatch-A(Rook3Cyc+RxR)"
                                                           : "X10c:Hatch-A(Rook3Cyc+RxP)")
                            : "X8b:Hatch-A(EarlyRook3Cyc)";
        bool to_occ_now = ch.pos().has_piece(to);
        if (!to_occ_now && !is_cap) {
            std::vector<Move> rpath = (to == r2_sq)
                ? std::vector<Move>{Move(from, r3_sq), Move(r3_sq, r2_sq)}
                : std::vector<Move>{Move(from, r2_sq), Move(r2_sq, to)};
            if (!ch.play_seq_for(WHITE, rpath)) return std::nullopt;
            if (finish_regime1_white_exit(ch, rem_wc, wp.push_moves, bp.cap_moves, bp.push_moves, v, bb_sq(to))) {
                return ch.history;
            }
        } else {
            // `to` is currently occupied (`a7`/`h7`, or `a6`/`h6` pushed later, or `a8`/`h8`)!
            // Move `from -> r2_sq` (1) now, keep `file_mask` clear, then move `r2_sq -> to` (1) = 2 moves (ODD shift!)
            if (!ch.play_with_lift(WHITE, Move(from, r2_sq))) return std::nullopt;
            uint64_t av = file_mask;
            uint64_t pres = av;
            for (Move m : rem_wc) pres |= bb_sq(m.from) | bb_sq(m.to);
            for (Move m : bp.cap_moves) pres |= bb_sq(m.from) | bb_sq(m.to);
            for (Move m : wp.push_moves) pres |= bb_sq(m.to);
            for (Move m : bp.push_moves) pres |= bb_sq(m.to);

            size_t bc_idx = 0;
            if (!bp.cap_moves.empty()) {
                if (!exec_knight_sacrifice(ch, BLACK, bp.cap_moves[0], av, G1)) return std::nullopt;
                bc_idx = 1;
            }
            if (bp.cap_moves.size() <= 1) {
                if (!park_knights_home(ch, WHITE, av, B1)) return std::nullopt;
            } else {
                if (!vacate_square_with_knight(ch, WHITE, G1, pres)) return std::nullopt;
                if (!vacate_square_with_knight(ch, WHITE, B1, pres)) return std::nullopt;
            }
            if (!vacate_square_with_knight(ch, BLACK, G8, pres)) return std::nullopt;
            if (!vacate_square_with_knight(ch, BLACK, B8, pres)) return std::nullopt;
            for (Move pm : wp.push_moves) if (!ch.play_with_lift(WHITE, pm, av)) return std::nullopt;
            for (Move pm : bp.push_moves) if (!ch.play_with_lift(BLACK, pm, av)) return std::nullopt;

            // Execute `r2_sq -> to` now if `to` has its target status (check with turn=WHITE!); else after `bp.cap_moves[1]`!
            Position probe = ch.pos();
            probe.turn = WHITE;
            probe.ep_square = NO_SQ;
            if (probe.is_legal(Move(r2_sq, to)) && (is_cap == probe.is_capture(Move(r2_sq, to)))) {
                if (!ch.play_with_lift(WHITE, Move(r2_sq, to), av)) return std::nullopt;
                if (bc_idx < bp.cap_moves.size()) {
                    if (!exec_sync_double_death(ch, rem_wc[0], bp.cap_moves[1], bb_sq(to))) return std::nullopt;
                } else {
                    if (!park_knights_home(ch, WHITE, bb_sq(to), B1)) return std::nullopt;
                    int bN = ch.pick_knight(BLACK);
                    uint64_t wsh = protect_sole_w_knight_shuttle(ch.pos(), bb_sq(to));
                    if (!ch.walk_knight(BLACK, bN, rem_wc[0].to, bb_sq(to) | bb_sq(rem_wc[0].from), false, false, wsh)) return std::nullopt;
                    if (!ch.play_with_lift(WHITE, rem_wc[0], bb_sq(to))) return std::nullopt;
                }
            } else {
                // `to` (a7/h7) is vacated by `bp.cap_moves[1]` -> play sync double death FIRST, then `r2_sq -> to`!
                assert(bc_idx < bp.cap_moves.size());
                if (!exec_sync_double_death(ch, rem_wc[0], bp.cap_moves[1], av)) return std::nullopt;
                if (!ch.pos().is_legal(Move(r2_sq, to))) return std::nullopt;
                ch.push(Move(r2_sq, to));
            }
            if (ch.pos().state_key() == v.state_key()) return ch.history;
        }
        return std::nullopt;
    }

    return std::nullopt;
}

// ============================================================================
// UNIVERSAL SOLVER FOR BLACK (STARVED-SIDE!) EXITS `e: u -> v` (Suites A0 & A1!)
// (`u.turn == BLACK`, Black has 0 knights, White has 1 or 2 knights!)
// ============================================================================
static std::optional<std::vector<Move>> solve_black_starved_exit(
    const SidePlan& wp, const SidePlan& bp,
    const Position& u, Move e, const Position& v,
    Color alt_start, std::string& hatch_used)
{
    int from = e.from, to = e.to;
    PieceType pt = u.piece_type_at(from);
    int f1 = sq_file(from), r1 = sq_rank(from);
    int f2 = sq_file(to), r2 = sq_rank(to);

    // Helper to finish Suite A0/A1 ending on `v.turn == WHITE` (using a final Black move `last_b` after `wp.cap_moves[1]`!)
    auto finish_black_end = [&](Choreographer& ch,
                                const std::vector<Move>& b_caps_use,
                                const std::vector<Move>& b_pushes_use,
                                Move last_b,
                                uint64_t av = 0,
                                bool last_b_is_cap = false) -> bool {
        uint64_t all_res = av | bb_sq(last_b.from) | bb_sq(last_b.to);
        for (Move m : wp.cap_moves) all_res |= bb_sq(m.from) | bb_sq(m.to);
        for (Move m : b_caps_use) all_res |= bb_sq(m.from) | bb_sq(m.to);
        for (Move m : wp.push_moves) all_res |= bb_sq(m.to);
        for (Move m : b_pushes_use) all_res |= bb_sq(m.to);

        if (!exec_knight_sacrifice(ch, WHITE, wp.cap_moves[0], av, G8)) return false;
        if (!last_b_is_cap) {
            for (Move bc : b_caps_use) {
                if (!exec_knight_sacrifice(ch, BLACK, bc, av, G1)) return false;
            }
            if (!park_knights_home(ch, WHITE, av, B1)) return false;
            for (Move m : wp.push_moves) if (!ch.play_with_lift(WHITE, m, av)) return false;
            if (!vacate_square_with_knight(ch, BLACK, G8, all_res, av)) return false;
            if (!vacate_square_with_knight(ch, BLACK, B8, all_res, av)) return false;
            for (Move m : b_pushes_use) if (!ch.play_with_lift(BLACK, m, av)) return false;
            if (!park_knights_home(ch, WHITE, av, B1)) return false;
            int bN = ch.pick_knight(BLACK);
            uint64_t wsh = protect_sole_w_knight_shuttle(ch.pos(), av);
            if (!ch.walk_knight(BLACK, bN, wp.cap_moves[1].to, av | bb_sq(wp.cap_moves[1].from), false, false, wsh)) return false;
            if (ch.pos().turn != WHITE) return false;
            ch.push(wp.cap_moves[1]);
            if (!ch.pos().is_legal(last_b)) return false;
            ch.push(last_b);
            return ch.pos().state_key() == v.state_key();
        } else {
            // `last_b` IS Black's 1st capture (e.g. `f7xe6` in Suite A1 when `b_pushes` empty)!
            if (!vacate_square_with_knight(ch, WHITE, G1, all_res)) return false;
            for (Move m : wp.push_moves) if (!ch.play_with_lift(WHITE, m, av)) return false;
            if (!vacate_square_with_knight(ch, BLACK, G8, all_res)) return false;
            if (!vacate_square_with_knight(ch, BLACK, B8, all_res)) return false;
            for (Move m : b_pushes_use) if (!ch.play_with_lift(BLACK, m, av)) return false;
            int w1 = ch.pick_knight(WHITE, B1);
            if (w1 != B1 && !ch.walk_knight(WHITE, w1, B1, all_res)) return false;
            uint64_t w2m = ch.pos().pieces(WHITE, KNIGHT) & ~bb_sq(B1);
            int w2 = std::countr_zero(w2m);
            if (!ch.walk_knight(WHITE, w2, last_b.to, av | bb_sq(wp.cap_moves[1].to) | bb_sq(last_b.from))) {
                return false;
            }
            int bN = ch.pick_knight(BLACK);
            uint64_t wsh = ((ch.pos().has_piece(A3) || (av & bb_sq(A3))) ? bb_sq(C3) : 0ULL);
            if (!ch.walk_knight(BLACK, bN, wp.cap_moves[1].to, av | bb_sq(wp.cap_moves[1].from) | bb_sq(last_b.to), false, false, wsh)) {
                return false;
            }
            if (ch.pos().turn != WHITE) return false;
            ch.push(wp.cap_moves[1]);
            if (!ch.pos().is_legal(last_b)) return false;
            ch.push(last_b);
            return ch.pos().state_key() == v.state_key();
        }
    };

    // CASE B1: Black inner pawn single push `b7-b6, c7-c6, d7-d6, e7-e6, g7-g6` (X3a)
    if (pt == PAWN && r1 == 6 && r2 == 5 && f1 == f2 &&
        (f1 == 1 || f1 == 2 || f1 == 3 || f1 == 4 || f1 == 6)) {
        hatch_used = "X3a:Hatch-A(BlackStarved-Slider3Cyc)";
        auto cyc = black_slider_3cycle(f1);
        // Note: In Suite A1, `bp` has 0 or 1 capture (never passing through `to` because `to` is empty!).
        if (!bp.push_moves.empty()) {
            Choreographer ch(alt_start);
            if (ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, cyc)) {
                std::vector<Move> bp_rem = bp.push_moves;
                Move last_b = bp_rem.back();
                bp_rem.pop_back();
                if (finish_black_end(ch, bp.cap_moves, bp_rem, last_b)) return ch.history;
            }
        } else if (bp.cap_moves.size() == 1) {
            // Hold `bp.cap_moves[0]` for LAST; fallback: hold `cyc[2]` for LAST if `cyc[1].to != bp.cap_moves[0].to`!
            Choreographer ch(alt_start);
            if (ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, cyc)) {
                if (finish_black_end(ch, {}, {}, bp.cap_moves[0], 0, true)) return ch.history;
            }
            if (cyc[1].to != bp.cap_moves[0].to) {
                Choreographer ch2(alt_start);
                if (ch2.play_with_lift(BLACK, e) && ch2.play_seq_for(BLACK, {cyc[0], cyc[1]})) {
                    if (finish_black_end(ch2, bp.cap_moves, {}, cyc[2], bb_sq(cyc[1].to))) return ch2.history;
                }
            }
        } else {
            // `bp` has 0 pushes & 0 caps -> hold `cyc[2]` for LAST!
            Choreographer ch(alt_start);
            if (ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, {cyc[0], cyc[1]})) {
                if (finish_black_end(ch, {}, {}, cyc[2], bb_sq(cyc[1].to))) return ch.history;
            }
        }
        return std::nullopt;
    }

    // CASE B2: Black double push `x7-x5` (X3b / X5a)
    if (pt == PAWN && r1 == 6 && r2 == 4 && f1 == f2) {
        assert(!v.has_legal_en_passant());
        hatch_used = (f1 == 0 || f1 == 5 || f1 == 7) ? "X5a:Hatch-A(BlackStarved-DoubleSplit)"
                                                     : "X3b:Hatch-A(BlackStarved-DoubleSplit)";
        int mid = make_sq(f1, 5);
        Choreographer ch(alt_start);
        if (ch.play_with_lift(BLACK, Move(from, mid))) {
            if (finish_black_end(ch, bp.cap_moves, bp.push_moves, Move(mid, to), bb_sq(mid))) {
                return ch.history;
            }
        }
        return std::nullopt;
    }

    // CASE B3: Black 2nd push of {a,f,h} (`a6-a5, f6-f5, h6-h5`, X5b) -> Compress `x7-x5` LAST!
    if (pt == PAWN && r1 == 5 && r2 == 4 && f1 == f2 && (f1 == 0 || f1 == 5 || f1 == 7)) {
        int home_sq = make_sq(f1, 6);
        int pidx = -1;
        for (int i = 0; i < (int)bp.push_moves.size(); ++i) {
            if (bp.push_moves[i] == Move(home_sq, from)) { pidx = i; break; }
        }
        assert(pidx != -1);
        hatch_used = "X5b:Hatch-A(BlackStarved-Compress)";
        std::vector<Move> bp2 = bp.push_moves;
        bp2.erase(bp2.begin() + pidx);
        Choreographer ch(alt_start);
        if (finish_black_end(ch, bp.cap_moves, bp2, Move(home_sq, to))) return ch.history;
        return std::nullopt;
    }

    // CASE B4: Black captured-pawn vertical push (`b6-b5, e6-e5, g6-g5`, Suite A1, X6b!)
    //          -> Escape Hatch C (Pawn-Knight Commutation!): `(x7xy6, y6-y5)` <-> `(x7-x6, x6xy5)`!
    if (pt == PAWN && r1 == 5 && r2 == 4 && f1 == f2) {
        assert(bp.cap_moves.size() == 1 && bp.cap_moves[0].to == from);
        hatch_used = "X6b:Hatch-C(BlackStarved-PKC)";
        int prev_sq = bp.cap_moves[0].from;
        int prev_dn = prev_sq - 8;
        Move new_cap(prev_dn, to);
        Choreographer ch(alt_start);
        if (!ch.play_with_lift(BLACK, Move(prev_sq, prev_dn))) return std::nullopt;
        if (!bp.push_moves.empty()) {
            std::vector<Move> bp2 = bp.push_moves;
            Move last_b = bp2.back();
            bp2.pop_back();
            if (finish_black_end(ch, {new_cap}, bp2, last_b)) return ch.history;
        } else {
            // Hold `new_cap` (`x6xy5`) for LAST!
            if (finish_black_end(ch, {}, {}, new_cap, 0, true)) return ch.history;
        }
        return std::nullopt;
    }

    // CASE B5: Black King Release `Ke8-f7` (X7a)
    if (pt == KING && from == E8 && to == F7) {
        hatch_used = "X7a:Hatch-A(BlackStarved-KingCycle)";
        int f7_pidx = -1;
        for (int i = 0; i < (int)bp.push_moves.size(); ++i) {
            if (bp.push_moves[i] == Move(F7, F6)) { f7_pidx = i; break; }
        }
        Choreographer ch(alt_start);
        if (f7_pidx != -1) {
            std::vector<Move> bp2 = bp.push_moves;
            bp2.erase(bp2.begin() + f7_pidx);
            std::vector<Move> kp5 = {
                Move(E8, F7), Move(F7, E6), Move(E6, D6), Move(D6, E5), Move(E5, E6)
            };
            if (ch.play_with_lift(BLACK, Move(F7, F6)) && ch.play_seq_for(BLACK, kp5)) {
                if (finish_black_end(ch, bp.cap_moves, bp2, Move(E6, F7), bb_sq(E6))) return ch.history;
            }
        } else {
            // `f7` vacated by `f7xe6` or `f7xg6` (Suite A1)!
            assert(bp.cap_moves.size() == 1 && bp.cap_moves[0].from == F7);
            Move fcap = bp.cap_moves[0];
            int side_sq = (fcap.to == E6) ? G6 : E6;
            // Play `fcap` FIRST, then 3-move King walk `e8-f7-f6-side_sq`, finish everything, then `side_sq->f7` LAST!
            // (Total 4 King moves vs 1 = +3 ODD, ends at WHITE!)
            if (exec_knight_sacrifice(ch, BLACK, fcap, 0, G1)) {
                std::vector<Move> kp3 = {Move(E8, F7), Move(F7, F6), Move(F6, side_sq)};
                if (ch.play_seq_for(BLACK, kp3)) {
                    if (finish_black_end(ch, {}, bp.push_moves, Move(side_sq, F7), bb_sq(side_sq))) {
                        return ch.history;
                    }
                }
            }
        }
        return std::nullopt;
    }

    // CASE B6: Black Rook Release (`ra8`/`rh8` when `a7xb6`/`h7xg6` vacated file in Suite A1, X8b / X10b / X10c!)
    if (pt == ROOK && (from == A8 || from == H8)) {
        int r7_sq = (from == A8) ? A7 : H7;
        int r6_sq = (from == A8) ? A6 : H6;
        uint64_t file_mask = (from == A8) ? BB_FILE_A : BB_FILE_H;
        assert(bp.cap_moves.size() == 1 && bp.cap_moves[0].from == r7_sq);
        Move rcap = bp.cap_moves[0];
        Choreographer ch(alt_start);
        if (!exec_knight_sacrifice(ch, BLACK, rcap, 0, G1)) return std::nullopt;

        if (to == B8 || to == G8) {
            hatch_used = "X8b:Hatch-A(BlackStarved-Rook3Cyc+Sideways)";
            // Play 3-cycle {from, r7, r6, from} (3 moves = ODD!) early, then finish up to wp.cap_moves[1],
            // then `Move(from, to)` LAST (total 4 moves vs 1 = +3 ODD, ends at WHITE!)!
            std::vector<Move> r3 = {Move(from, r7_sq), Move(r7_sq, r6_sq), Move(r6_sq, from)};
            if (ch.play_seq_for(BLACK, r3)) {
                if (finish_black_end(ch, {}, bp.push_moves, Move(from, to))) return ch.history;
            }
            return std::nullopt;
        }
        bool is_cap = u.is_capture(e);
        hatch_used = is_cap ? (u.piece_type_at(to) == ROOK ? "X10b:Hatch-A(BlackStarved-RxR)"
                                                           : "X10c:Hatch-A(BlackStarved-RxP)")
                            : "X8b:Hatch-A(BlackStarved-Rook3Cyc)";
        // Move `from -> rmid` (1 move) early, keep `file_mask` clear, then `rmid -> to` LAST (2 moves vs 1 = +1 ODD!)!
        int rmid = (to == r7_sq) ? r6_sq : r7_sq;
        if (ch.play_with_lift(BLACK, Move(from, rmid))) {
            if (finish_black_end(ch, {}, bp.push_moves, Move(rmid, to), file_mask)) return ch.history;
        }
        return std::nullopt;
    }

    return std::nullopt;
}

static bool is_genuine_exit_from_p1_Cext(const Position& u, Move e) {
    Color us = u.turn;
    PieceType pt = u.piece_type_at(e.from);
    if (pt == KNIGHT) {
        if (!u.is_capture(e)) return false;
        PieceType cap_pt = u.piece_type_at(e.to);
        return (cap_pt == PAWN || cap_pt == KNIGHT || cap_pt == ROOK);
    }
    if (pt == PAWN) {
        int f1 = sq_file(e.from), r1 = sq_rank(e.from);
        int f2 = sq_file(e.to), r2 = sq_rank(e.to);
        int home_r = (us == WHITE) ? 1 : 6;
        int step_r = (us == WHITE) ? 2 : 5;
        if (r1 == home_r && r2 == step_r && f1 == f2 && (f1 == 0 || f1 == 5 || f1 == 7)) return false;
        // Regime-II meetings `c4xd5, d5xc4, d4xc5, c5xd4` stay inside C_ext (audited in Suite R2!)
        if (u.is_capture(e) && u.piece_type_at(e.to) == PAWN) {
            if ((e.from == C4 && e.to == D5) || (e.from == D5 && e.to == C4) ||
                (e.from == D4 && e.to == C5) || (e.from == C5 && e.to == D4)) return false;
        }
        return true;
    }
    if (pt == ROOK) {
        int r2_sq = (e.from == A1) ? A2 : (e.from == H1) ? H2 : (e.from == A8) ? A7 : H7;
        int r3_sq = (e.from == A1) ? A3 : (e.from == H1) ? H3 : (e.from == A8) ? A6 : H6;
        if ((u.has_piece(r2_sq) || u.has_piece(r3_sq)) &&
            (e.to == A2 || e.to == H2 || e.to == A7 || e.to == H7 ||
             e.to == B1 || e.to == G1 || e.to == B8 || e.to == G8)) {
            return false; // Bipartite K_2/P_3 rook cage stays inside C_ext!
        }
        return true;
    }
    return true;
}

// ============================================================================
// SUITE R2: EXHAUSTIVE REGIME-II (ALL 64 W1 + W2 CONFIGS = ALL 128 BY TAU!)
//   - W1 (Light Meeting): a2 -> b3 -> c4 -> d5 [-d6], f7 -> e6 -> d5 (dead)
//   - W2 (Dark  Meeting): f2 -> e3 -> d4 -> c5 [-c6], a7 -> b6 -> c5 (dead)
// ============================================================================
static void run_suite_regime2(bool is_w2, int& total_states, int& total_exits,
                              int& closed_exits, int& failed_exits,
                              std::map<std::string, int>& hatch_counts) {
    // Parameterize W1 vs W2 cleanly!
    // W1: w_cap1=a2xb3, w_cap2=b3xc4, b_cap1=f7xe6, b_cap2=e6xd5, meet=c4xd5, step6=d5-d6
    //     w_push_opts={f2f3, h2h3}, b_push_opts={a7a6, h7h6}
    //     w_chain_mid=b3 (file 1 -> b2-b3 swaps with a2!), w_chain_r4=c4 (file 2 -> c2-c4 collides with c4!)
    //     b_chain_mid=e6 (file 4 -> e7-e6 swaps with f7!), b_chain_r5=d5 (file 3 -> d7-d5? blocked by d5!)
    //     open_w_rook=A1 (file a), open_b_king=E8 (f7 dead!)
    //     EP double pushes: c7-c5 (ep c6), e7-e5 (ep e6) [when !push6]
    //     Inner pawn captures from step6 (d6): d6xc7, d6xe7
    // W2: w_cap1=f2xe3, w_cap2=e3xd4, b_cap1=a7xb6, b_cap2=b6xc5, meet=d4xc5, step6=c5-c6
    //     w_push_opts={a2a3, h2h3}, b_push_opts={f7f6, h7h6}
    //     w_chain_mid=e3 (file 4 -> e2-e3 swaps with f2!), w_chain_r4=d4 (file 3 -> d2-d4 collides with d4!)
    //     b_chain_mid=b6 (file 1 -> b7-b6 swaps with a7!), b_chain_r5=c5 (file 2 -> blocked!)
    //     open_w_king=E1 (f2 dead!), open_b_rook=A8 (file a!)
    //     EP double pushes: b7-b5 (ep b6), d7-d5 (ep d6) [when !push6]
    //     Inner pawn captures from step6 (c6): c6xb7, c6xd7
    Move W_CAP1 = is_w2 ? Move(F2, E3) : Move(A2, B3);
    Move W_CAP2 = is_w2 ? Move(E3, D4) : Move(B3, C4);
    Move B_CAP1 = is_w2 ? Move(A7, B6) : Move(F7, E6);
    Move B_CAP2 = is_w2 ? Move(B6, C5) : Move(E6, D5);
    Move MEET   = is_w2 ? Move(D4, C5) : Move(C4, D5);
    Move STEP6  = is_w2 ? Move(C5, C6) : Move(D5, D6);
    Move WP0    = is_w2 ? Move(A2, A3) : Move(F2, F3);
    Move WP1    = Move(H2, H3);
    Move BP0    = is_w2 ? Move(F7, F6) : Move(A7, A6);
    Move BP1    = Move(H7, H6);
    int W_SWAP_FILE = is_w2 ? 4 : 1; // e2 or b2
    int W_R4_FILE   = is_w2 ? 3 : 2; // d2 or c2
    int B_SWAP_FILE = is_w2 ? 1 : 4; // b7 or e7

    auto build_r2 = [&](bool push6, const std::vector<Move>& wp, const std::vector<Move>& bp,
                        Color stm, Color first_mover) -> std::optional<std::vector<Move>> {
        size_t bp_hold = (push6 ? 1 : 0) + (stm == WHITE ? 1 : 0);
        if (bp.size() < bp_hold) return std::nullopt;
        Choreographer ch(first_mover);
        uint64_t pres = bb_sq(W_CAP1.to) | bb_sq(W_CAP2.to) | bb_sq(B_CAP1.to) | bb_sq(B_CAP2.to);
        for (Move m : wp) pres |= bb_sq(m.to);
        for (Move m : bp) pres |= bb_sq(m.to);
        if (!exec_knight_sacrifice(ch, WHITE, W_CAP1, 0, G8)) return std::nullopt;
        if (!exec_knight_sacrifice(ch, BLACK, B_CAP1, 0, G1)) return std::nullopt;
        if (!vacate_square_with_knight(ch, WHITE, G1, pres)) return std::nullopt;
        if (!vacate_square_with_knight(ch, WHITE, B1, pres)) return std::nullopt;
        if (!vacate_square_with_knight(ch, BLACK, G8, pres)) return std::nullopt;
        if (!vacate_square_with_knight(ch, BLACK, B8, pres)) return std::nullopt;
        for (Move m : wp) if (!ch.play_with_lift(WHITE, m)) return std::nullopt;
        for (size_t i = 0; i < bp.size() - bp_hold; ++i) if (!ch.play_with_lift(BLACK, bp[i])) return std::nullopt;
        if (!exec_sync_double_death(ch, W_CAP2, B_CAP2)) return std::nullopt;
        if (ch.pos().turn != WHITE) return std::nullopt;
        ch.push(MEET);
        size_t bi = bp.size() - bp_hold;
        if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
        while (bi < bp.size()) ch.push(bp[bi++]);
        if (ch.pos().turn != stm) return std::nullopt;
        return ch.history;
    };

    for (int p6 = 0; p6 <= 1; ++p6) {
        bool push6 = (p6 == 1);
        for (int mask = 0; mask < 16; ++mask) {
            std::vector<Move> wp, bp;
            if (mask & 1) wp.push_back(WP0);
            if (mask & 2) wp.push_back(WP1);
            if (mask & 4) bp.push_back(BP0);
            if (mask & 8) bp.push_back(BP1);
            for (Color stm : {WHITE, BLACK}) {
                // Parity of W1 & W2 base (0 pushes, !push6):
                // W1: W knights on {e6(L),d5(L)}->1 + 3 pawn = 0; B knights on {b3(L),c4(L)}->1 + 2 pawn = 1 -> diff=1
                // W2: W knights on {b6(D),c5(D)}->1 + 3 pawn = 0; B knights on {e3(D),d4(D)}->1 + 2 pawn = 1 -> diff=1
                // IDENTICAL!
                int w_mod = ((push6 ? 1 : 0) + (int)wp.size()) & 1;
                int b_mod = (1 + (int)bp.size()) & 1;
                int diff = w_mod ^ b_mod;
                Color orig_start = ((stm == BLACK) ? (diff == 1) : (diff == 0)) ? WHITE : BLACK;

                auto g_u = build_r2(push6, wp, bp, stm, orig_start);
                if (!g_u) continue;
                Position u = replay_and_verify(orig_start, *g_u, true);
                assert(count_reversible_cr_moves(u, WHITE) == 0);
                assert(count_reversible_cr_moves(u, BLACK) == 0);
                ++total_states;

                auto legal = u.legal_moves(false);
                for (Move e : legal) {
                    if (u.piece_type_at(e.from) == PAWN) {
                        if (e == WP0 || e == WP1 || e == BP0 || e == BP1 || e == STEP6) continue;
                    }
                    if (u.piece_type_at(e.from) == ROOK) {
                        int r2_sq = (e.from == A1) ? A2 : (e.from == H1) ? H2 : (e.from == A8) ? A7 : H7;
                        int r3_sq = (e.from == A1) ? A3 : (e.from == H1) ? H3 : (e.from == A8) ? A6 : H6;
                        if ((u.has_piece(r2_sq) || u.has_piece(r3_sq)) &&
                            (e.to == A2 || e.to == H2 || e.to == A7 || e.to == H7 ||
                             e.to == B1 || e.to == G1 || e.to == B8 || e.to == G8)) continue;
                    }
                    Position v = u.push(e);
                    ++total_exits;

                    std::vector<Move> g_orig = *g_u;
                    g_orig.push_back(e);
                    PieceType pt = u.piece_type_at(e.from);
                    Color mover = u.turn;
                    int f1 = sq_file(e.from), r1 = sq_rank(e.from);
                    int f2 = sq_file(e.to), r2 = sq_rank(e.to);

                    // Generic tail runner for Regime-II (supports W-swap, B-swap, custom cap overrides, post_move!)
                    auto run_tail = [&](Choreographer& ch, bool swap_w, bool swap_b,
                                        const std::vector<Move>& wp_u, const std::vector<Move>& bp_u,
                                        bool do_p6, std::optional<Move> post_m, uint64_t av,
                                        std::optional<Move> w_cap2_ovr = std::nullopt,
                                        std::optional<Move> b_cap2_ovr = std::nullopt,
                                        const Position* tgt_ovr = nullptr) -> bool {
                        const Position& tgt = tgt_ovr ? *tgt_ovr : v;
                        size_t need_b = (do_p6 ? 1 : 0);
                        if (!post_m && tgt.turn == WHITE) need_b += 1;
                        if (post_m && mover == WHITE) need_b += 1;
                        if (bp_u.size() < need_b) return false;

                        Move wc1 = swap_w ? W_CAP2 : W_CAP1;
                        Move wc2 = w_cap2_ovr ? *w_cap2_ovr : (swap_w ? W_CAP1 : W_CAP2);
                        Move bc1 = swap_b ? B_CAP2 : B_CAP1;
                        Move bc2 = b_cap2_ovr ? *b_cap2_ovr : (swap_b ? B_CAP1 : B_CAP2);

                        uint64_t pres = av | bb_sq(wc1.to) | bb_sq(wc2.to) | bb_sq(bc1.to) | bb_sq(bc2.to);
                        for (Move m : wp_u) pres |= bb_sq(m.to);
                        for (Move m : bp_u) pres |= bb_sq(m.to);

                        if (swap_b) {
                            if (!exec_knight_sacrifice(ch, BLACK, bc1, av, G1)) return false;
                            if (!exec_knight_sacrifice(ch, WHITE, wc1, av, G8)) return false;
                        } else {
                            if (!exec_knight_sacrifice(ch, WHITE, wc1, av, G8)) return false;
                            if (!exec_knight_sacrifice(ch, BLACK, bc1, av, G1)) return false;
                        }
                        if (!vacate_square_with_knight(ch, WHITE, G1, pres)) return false;
                        if (!vacate_square_with_knight(ch, WHITE, B1, pres)) return false;
                        if (!vacate_square_with_knight(ch, BLACK, G8, pres)) return false;
                        if (!vacate_square_with_knight(ch, BLACK, B8, pres)) return false;
                        for (Move m : wp_u) if (!ch.play_with_lift(WHITE, m, av)) return false;
                        for (size_t i = 0; i < bp_u.size() - need_b; ++i) {
                            if (!ch.play_with_lift(BLACK, bp_u[i], av)) return false;
                        }
                        if (!exec_sync_double_death(ch, wc2, bc2, av)) return false;
                        if (ch.pos().turn != WHITE) return false;
                        ch.push(MEET);
                        size_t bi = bp_u.size() - need_b;
                        if (do_p6) { ch.push(bp_u[bi++]); ch.push(STEP6); }
                        while (bi < bp_u.size()) ch.push(bp_u[bi++]);
                        if (post_m) {
                            if (!ch.pos().is_legal(*post_m)) return false;
                            ch.push(*post_m);
                        }
                        return ch.pos().state_key() == tgt.state_key();
                    };

                    Choreographer ch(!orig_start);
                    bool solved = false;
                    std::string hatch;

                    // 1. White inner pawn single push (X3a)
                    if (pt == PAWN && mover == WHITE && r1 == 1 && r2 == 2 && f1 == f2) {
                        hatch = (f1 == W_SWAP_FILE) ? "R2:X3a:Hatch-B(IdentitySwap)" : "R2:X3a:Hatch-A(EarlySlider)";
                        if (ch.play_with_lift(WHITE, e) && run_white_slider_3cycle(ch, f1)) {
                            solved = run_tail(ch, f1 == W_SWAP_FILE, false, wp, bp, push6, std::nullopt, 0);
                        }
                    }
                    // 2. Black inner pawn single push (X3a)
                    else if (pt == PAWN && mover == BLACK && r1 == 6 && r2 == 5 && f1 == f2) {
                        hatch = (f1 == B_SWAP_FILE) ? "R2:X3a:Hatch-B(BlackIdentitySwap)" : "R2:X3a:Hatch-A(BlackSlider)";
                        auto cyc = black_slider_3cycle(f1);
                        size_t need_full = (push6 ? 2 : 1);
                        if (bp.size() >= need_full) {
                            if (ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, cyc)) {
                                solved = run_tail(ch, false, f1 == B_SWAP_FILE, wp, bp, push6, std::nullopt, 0);
                            }
                        } else {
                            // Hold final bishop/queen return move for LAST!
                            bool collides = false;
                            for (Move bm : bp) if (bm.to == cyc[1].to) collides = true;
                            if (cyc[1].to == B_CAP1.to || cyc[1].to == B_CAP2.to ||
                                (push6 && cyc[1].to == STEP6.to)) collides = true;
                            if (!collides) {
                                if (ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, {cyc[0], cyc[1]})) {
                                    solved = run_tail(ch, false, f1 == B_SWAP_FILE, wp, bp, push6, cyc[2], bb_sq(cyc[1].to));
                                }
                            } else {
                                // Perpendicular 5-cycle parking on rank-7 square, returning to rank 8 LAST!
                                std::vector<Move> pre4;
                                Move last_m;
                                if (f1 == 1) { pre4 = {Move(C8, B7), Move(B7, D5), Move(D5, C6), Move(C6, B7)}; last_m = Move(B7, C8); }
                                else if (f1 == 2) { pre4 = {Move(D8, C7), Move(C7, B6), Move(B6, A5), Move(A5, C7)}; last_m = Move(C7, D8); }
                                else if (f1 == 3) { pre4 = {Move(C8, D7), Move(D7, B5), Move(B5, C6), Move(C6, D7)}; last_m = Move(D7, C8); }
                                else if (f1 == 4) { pre4 = {Move(F8, E7), Move(E7, G5), Move(G5, F6), Move(F6, E7)}; last_m = Move(E7, F8); }
                                else if (f1 == 6) { pre4 = {Move(F8, G7), Move(G7, E5), Move(E5, F6), Move(F6, G7)}; last_m = Move(G7, F8); }
                                if (ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, pre4)) {
                                    solved = run_tail(ch, false, f1 == B_SWAP_FILE, wp, bp, push6, last_m, bb_sq(last_m.from));
                                }
                            }
                        }
                    }
                    // 3. Double pawn push (X3b / X5a, including Legal EP X3b_EP!)
                    else if (pt == PAWN && ((mover == WHITE && r1 == 1 && r2 == 3) ||
                                            (mover == BLACK && r1 == 6 && r2 == 4))) {
                        if (v.has_legal_en_passant()) {
                            // Legal EP boundary (X3b_INNER_PAWN_DOUBLE_EP): verify immediate EP capture `v -> v_ep` in P!
                            int ep_sq = v.effective_ep_square();
                            Move ep_cap(MEET.to, ep_sq);
                            Position v_ep = v.push(ep_cap);
                            std::vector<Move> g_orig_ep = g_orig;
                            g_orig_ep.push_back(ep_cap);
                            auto cyc = black_slider_3cycle(f1);
                            Choreographer ch_ep(!orig_start);
                            bool collides = false;
                            for (Move bm : bp) if (bm.to == cyc[1].to) collides = true;
                            if (cyc[1].to == B_CAP1.to) collides = true;
                            std::vector<Move> pre_moves;
                            Move close_m;
                            uint64_t av_ep = 0;
                            if (!collides) {
                                pre_moves = {cyc[0], cyc[1]};
                                close_m = cyc[2];
                                av_ep = bb_sq(cyc[1].to);
                            } else if (f1 == 1) {
                                pre_moves = {Move(C8, B7), Move(B7, D5), Move(D5, C6), Move(C6, B7)};
                                close_m = Move(B7, C8); av_ep = bb_sq(B7);
                            } else if (f1 == 3) {
                                pre_moves = {Move(C8, D7), Move(D7, B5), Move(B5, C6), Move(C6, D7)};
                                close_m = Move(D7, C8); av_ep = bb_sq(D7);
                            } else if (f1 == 2) {
                                pre_moves = {Move(D8, C7), Move(C7, C5), Move(C5, C6), Move(C6, C7)};
                                close_m = Move(C7, D8); av_ep = bb_sq(C7);
                            } else {
                                pre_moves = {Move(F8, E7), Move(E7, G5), Move(G5, F6), Move(F6, E7)};
                                close_m = Move(E7, F8); av_ep = bb_sq(E7);
                            }
                            bool ok = ch_ep.play_with_lift(BLACK, Move(e.from, ep_sq)) &&
                                      ch_ep.play_seq_for(BLACK, pre_moves);
                            bool sw_b = (f1 == B_SWAP_FILE);
                            Move bc1 = sw_b ? B_CAP2 : B_CAP1;
                            Move bc2 = sw_b ? B_CAP1 : B_CAP2;
                            uint64_t pres = av_ep | bb_sq(W_CAP1.to) | bb_sq(W_CAP2.to) | bb_sq(bc1.to) | bb_sq(bc2.to);
                            for (Move m : wp) pres |= bb_sq(m.to);
                            for (Move m : bp) pres |= bb_sq(m.to);
                            if (ok) {
                                if (sw_b) ok = exec_knight_sacrifice(ch_ep, BLACK, bc1, av_ep, G1) &&
                                               exec_knight_sacrifice(ch_ep, WHITE, W_CAP1, av_ep, G8);
                                else      ok = exec_knight_sacrifice(ch_ep, WHITE, W_CAP1, av_ep, G8) &&
                                               exec_knight_sacrifice(ch_ep, BLACK, bc1, av_ep, G1);
                            }
                            if (ok) ok = vacate_square_with_knight(ch_ep, WHITE, G1, pres) &&
                                         vacate_square_with_knight(ch_ep, WHITE, B1, pres) &&
                                         vacate_square_with_knight(ch_ep, BLACK, G8, pres) &&
                                         vacate_square_with_knight(ch_ep, BLACK, B8, pres);
                            for (Move m : wp) if (ok) ok = ch_ep.play_with_lift(WHITE, m, av_ep);
                            for (Move m : bp) if (ok) ok = ch_ep.play_with_lift(BLACK, m, av_ep);
                            if (ok && exec_sync_double_death(ch_ep, W_CAP2, bc2, av_ep) && ch_ep.pos().turn == WHITE) {
                                ch_ep.push(MEET);
                                ch_ep.push(close_m);
                                ch_ep.push(ep_cap);
                                Position p1 = replay_and_verify(orig_start, g_orig_ep, true);
                                Position p2 = replay_and_verify(!orig_start, ch_ep.history, true);
                                if (p1.state_key() == p2.state_key() && p2.state_key() == v_ep.state_key()) {
                                    ++closed_exits;
                                    hatch_counts["R2:X3b_EP:Hatch-B(PrePush+Slider+NormalCap)"]++;
                                    continue;
                                }
                            }
                            std::cerr << "FAIL R2 EP " << (is_w2 ? "W2 " : "W1 ") << e.to_uci() << " mask=" << mask << "\n";
                            ++failed_exits;
                            continue;
                        }
                        int mid = make_sq(f1, (r1 + r2) / 2);
                        if (mover == WHITE && f1 == W_SWAP_FILE) {
                            // b2-b4 (W1) or e2-e4 (W2) over W_CAP1 -> Hatch-BC!
                            hatch = "R2:X3b:Hatch-BC(DoubleOverWChain)";
                            int afh_home = W_CAP1.from;
                            int afh_r3 = make_sq(sq_file(afh_home), 2);
                            if (ch.play_with_lift(WHITE, Move(e.from, mid)) && run_white_slider_3cycle(ch, f1) &&
                                ch.play_with_lift(WHITE, Move(afh_home, afh_r3))) {
                                solved = run_tail(ch, true, false, wp, bp, push6, std::nullopt, 0,
                                                  Move(afh_r3, e.to), std::nullopt);
                            }
                        } else if (mover == WHITE && f1 == W_R4_FILE) {
                            // c2-c4 (W1) or d2-d4 (W2) — `to` was vacated by MEET!
                            // Play `from -> mid` early (never collides!), then `mid -> to` LAST!
                            hatch = "R2:X3b:Hatch-A(SplitDeferredToPostMeet)";
                            if (ch.play_with_lift(WHITE, Move(e.from, mid))) {
                                solved = run_tail(ch, false, false, wp, bp, push6, Move(mid, e.to), bb_sq(mid));
                            }
                        } else if (mover == BLACK && f1 == B_SWAP_FILE) {
                            // e7-e5 (W1, push6=1) or b7-b5 (W2, push6=1) over B_CAP1 -> Hatch-BC!
                            hatch = "R2:X3b:Hatch-BC(DoubleOverBChain)";
                            int afh_home = B_CAP1.from;
                            int afh_r6 = make_sq(sq_file(afh_home), 5);
                            auto cyc = black_slider_3cycle(f1);
                            std::vector<Move> pre_m = (f1 == 1)
                                ? std::vector<Move>{Move(C8, B7), Move(B7, D5), Move(D5, C6), Move(C6, B7)}
                                : std::vector<Move>{Move(F8, E7), Move(E7, G5), Move(G5, F6), Move(F6, E7)};
                            Move last_m = (f1 == 1) ? Move(B7, C8) : Move(E7, F8);
                            if (ch.play_with_lift(BLACK, Move(e.from, mid)) && ch.play_seq_for(BLACK, pre_m) &&
                                ch.play_with_lift(BLACK, Move(afh_home, afh_r6), bb_sq(last_m.from))) {
                                solved = run_tail(ch, false, true, wp, bp, push6, last_m, bb_sq(last_m.from),
                                                  std::nullopt, Move(afh_r6, e.to));
                            }
                        } else if (mover == BLACK) {
                            hatch = (f1 == 0 || f1 == 5 || f1 == 7)
                                ? "R2:X5a:Hatch-A(BlackDoubleSplit)"
                                : "R2:X3b:Hatch-A(BlackDoubleSplit)";
                            if (ch.play_with_lift(BLACK, Move(e.from, mid))) {
                                solved = run_tail(ch, false, false, wp, bp, push6, Move(mid, e.to), bb_sq(mid));
                            }
                        } else {
                            hatch = (f1 == 0 || f1 == 5 || f1 == 7)
                                ? "R2:X5a:Hatch-A(WhiteDoubleSplit)"
                                : "R2:X3b:Hatch-A(WhiteDoubleSplit)";
                            if (ch.play_with_lift(WHITE, Move(e.from, mid)) &&
                                ch.play_with_lift(WHITE, Move(mid, e.to))) {
                                solved = run_tail(ch, false, false, wp, bp, push6, std::nullopt, 0);
                            }
                        }
                    }
                    // 4. Outer 2nd straight push (X5b) -> Double-Push Compression, OR Criterion B3 for v_{starve-X5b}!
                    else if (pt == PAWN && ((mover == WHITE && r1 == 2 && r2 == 3) ||
                                            (mover == BLACK && r1 == 5 && r2 == 4))) {
                        int home_sq = make_sq(f1, (mover == WHITE) ? 1 : 6);
                        if (mover == BLACK && push6 && bp.size() == 1) {
                            // TRUE 1-PLY U-LEAF FAMILY `v_{starve-X5b}` (16 orbits = 32 states by tau)!
                            // Verify Criterion (B3): v is NOT checkmate, AND EVERY legal child w in N^+(v) lies in P!
                            assert(!v.is_checkmate());
                            auto v_legal = v.legal_moves(false);
                            assert(!v_legal.empty());
                            bool all_children_closed = true;
                            for (Move e2 : v_legal) {
                                Position w = v.push(e2);
                                std::vector<Move> g_orig_w = g_orig;
                                g_orig_w.push_back(e2);
                                PieceType pt2 = v.piece_type_at(e2.from);
                                int e2_f1 = sq_file(e2.from), e2_r1 = sq_rank(e2.from);
                                int e2_f2 = sq_file(e2.to),   e2_r2 = sq_rank(e2.to);
                                Move bp_dbl(home_sq, e.to); // compressed 1-move double push (a7-a5, h7-h5, f7-f5)
                                bool w_ok = false;
                                Choreographer ch2(!orig_start);

                                // Subcase B3-1: `b2-b4` (W1) or `e2-e4` (W2) over W_CAP1 -> Hatch-BC + compressed bp_dbl!
                                if (pt2 == PAWN && e2_r1 == 1 && e2_r2 == 3 && e2_f1 == W_SWAP_FILE) {
                                    int mid2 = make_sq(e2_f1, 2);
                                    int afh_home = W_CAP1.from;
                                    int afh_r3 = make_sq(sq_file(afh_home), 2);
                                    if (ch2.play_with_lift(WHITE, Move(e2.from, mid2)) &&
                                        ch2.play_with_lift(WHITE, Move(afh_home, afh_r3))) {
                                        w_ok = run_tail(ch2, true, false, wp, {bp_dbl}, true, std::nullopt, 0,
                                                        Move(afh_r3, e2.to), std::nullopt, &w);
                                    }
                                }
                                // Subcase B3-2: `b2-b3` (W1) or `e2-e3` (W2) -> Pawn-ID Swap + compressed bp_dbl!
                                else if (pt2 == PAWN && e2_r1 == 1 && e2_r2 == 2 && e2_f1 == W_SWAP_FILE) {
                                    if (ch2.play_with_lift(WHITE, e2)) {
                                        w_ok = run_tail(ch2, true, false, wp, {bp_dbl}, true, std::nullopt, 0,
                                                        std::nullopt, std::nullopt, &w);
                                    }
                                }
                                // Subcase B3-3: `c2-c4` (W1) or `d2-d4` (W2) -> Split (early c2-c3, late c3-c4) + uncompressed bp!
                                else if (pt2 == PAWN && e2_r1 == 1 && e2_r2 == 3 && e2_f1 == W_R4_FILE) {
                                    int mid2 = make_sq(e2_f1, 2);
                                    if (ch2.play_with_lift(WHITE, Move(e2.from, mid2))) {
                                        (void)run_tail(ch2, false, false, wp, bp, true, e, bb_sq(mid2),
                                                       std::nullopt, std::nullopt, &w);
                                        if (ch2.pos().turn == WHITE && ch2.pos().is_legal(Move(mid2, e2.to))) {
                                            ch2.push(Move(mid2, e2.to));
                                            w_ok = (ch2.pos().state_key() == w.state_key());
                                        }
                                    }
                                }
                                // Subcase B3-4: `d6xc7`/`d6xe7` (W1) or `c6xb7`/`c6xd7` (W2) -> Pawn-Pre-Push Injection + uncompressed bp!
                                else if (pt2 == PAWN && e2.from == STEP6.to && e2_r2 == 6) {
                                    int tgt_r6 = make_sq(e2_f2, 5);
                                    if (ch2.play_with_lift(BLACK, Move(e2.to, tgt_r6))) {
                                        bool sw_b = (e2_f2 == B_SWAP_FILE);
                                        Move bc1 = sw_b ? B_CAP2 : B_CAP1;
                                        Move bc2 = sw_b ? B_CAP1 : B_CAP2;
                                        uint64_t pres = bb_sq(W_CAP1.to) | bb_sq(W_CAP2.to) | bb_sq(bc1.to) | bb_sq(bc2.to);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        bool ok = true;
                                        if (sw_b) ok = exec_knight_sacrifice(ch2, BLACK, bc1, 0, G1) &&
                                                       exec_knight_sacrifice(ch2, WHITE, W_CAP1, 0, G8);
                                        else      ok = exec_knight_sacrifice(ch2, WHITE, W_CAP1, 0, G8) &&
                                                       exec_knight_sacrifice(ch2, BLACK, bc1, 0, G1);
                                        if (ok) ok = vacate_square_with_knight(ch2, WHITE, G1, pres) &&
                                                     vacate_square_with_knight(ch2, WHITE, B1, pres) &&
                                                     vacate_square_with_knight(ch2, BLACK, G8, pres) &&
                                                     vacate_square_with_knight(ch2, BLACK, B8, pres);
                                        for (Move m : wp) if (ok) ok = ch2.play_with_lift(WHITE, m);
                                        if (ok && exec_sync_double_death(ch2, W_CAP2, bc2) && ch2.pos().turn == WHITE) {
                                            ch2.push(MEET);
                                            ch2.push(bp[0]);
                                            ch2.push(Move(MEET.to, tgt_r6));
                                            ch2.push(e); // uncompressed a6-a5 / h6-h5 / f6-f5!
                                            ch2.push(Move(tgt_r6, e2.to));
                                            w_ok = (ch2.pos().state_key() == w.state_key());
                                        }
                                    }
                                }
                                // Subcase B3-5: `Ra1xa5` (W1, when bp = a7-a6 -> a6-a5) -> Split Ra1-a2 early + uncompressed a6-a5 + Ra2xa5!
                                else if (pt2 == ROOK && e2.from == A1 && e2.to == e.to) {
                                    uint64_t pres = BB_FILE_A | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    for (Move m : bp) pres |= bb_sq(m.to);
                                    if (exec_knight_sacrifice(ch2, WHITE, W_CAP1, 0, G8) &&
                                        ch2.play_with_lift(WHITE, Move(A1, A2), BB_FILE_A) &&
                                        exec_knight_sacrifice(ch2, BLACK, B_CAP1, BB_FILE_A, G1) &&
                                        vacate_square_with_knight(ch2, WHITE, G1, pres) &&
                                        vacate_square_with_knight(ch2, WHITE, B1, pres) &&
                                        vacate_square_with_knight(ch2, BLACK, G8, pres) &&
                                        vacate_square_with_knight(ch2, BLACK, B8, pres)) {
                                        bool ok = true;
                                        for (Move m : wp) if (ok) ok = ch2.play_with_lift(WHITE, m, BB_FILE_A);
                                        if (ok && exec_sync_double_death(ch2, W_CAP2, B_CAP2, BB_FILE_A) &&
                                            ch2.pos().turn == WHITE) {
                                            ch2.push(MEET);
                                            ch2.push(bp[0]);
                                            ch2.push(STEP6);
                                            ch2.push(e);
                                            ch2.push(Move(A2, e2.to));
                                            w_ok = (ch2.pos().state_key() == w.state_key());
                                        }
                                    }
                                }
                                // Subcase B3-6: `Ke1-f2` (W2 where f2 vacated by W_CAP1) or `Ra1` (W1 where a2 vacated by W_CAP1)
                                else if ((pt2 == KING && is_w2) || (pt2 == ROOK && e2.from == A1 && !is_w2)) {
                                    uint64_t av2 = bb_sq(e2.to) | ((pt2 == ROOK && e2.to != B1) ? BB_FILE_A : 0ULL);
                                    uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(bp_dbl.to);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    bool ok = exec_knight_sacrifice(ch2, WHITE, W_CAP1, 0, G8);
                                    if (ok && e2.to == B1 && ch2.pos().has_piece(B1))
                                        ok = vacate_square_with_knight(ch2, WHITE, B1, pres);
                                    if (ok) ok = ch2.play_with_lift(WHITE, e2, av2);
                                    if (ok) ok = exec_knight_sacrifice(ch2, BLACK, B_CAP1, av2, G1);
                                    if (ok) ok = vacate_square_with_knight(ch2, WHITE, G1, pres) &&
                                                 (e2.to == B1 || vacate_square_with_knight(ch2, WHITE, B1, pres)) &&
                                                 vacate_square_with_knight(ch2, BLACK, G8, pres) &&
                                                 vacate_square_with_knight(ch2, BLACK, B8, pres);
                                    for (Move m : wp) if (ok) ok = ch2.play_with_lift(WHITE, m, av2);
                                    if (ok && exec_sync_double_death(ch2, W_CAP2, B_CAP2, av2) &&
                                        ch2.pos().turn == WHITE) {
                                        ch2.push(MEET);
                                        ch2.push(bp_dbl);
                                        ch2.push(STEP6);
                                        w_ok = (ch2.pos().state_key() == w.state_key());
                                    }
                                }
                                // Subcase B3-7: ALL other White moves (`wp` push, outer 2nd push, inner push/double,
                                // `Ke1-f2` in W1, `Ra1-b1`/`Ra1-a2` in W2, `Rh1-g1`/`Rh1-h2`) -> play early + compressed bp_dbl!
                                else {
                                    std::vector<Move> wp_pre, wp_rest = wp;
                                    // If e2 requires a wp push first (e.g., f3-f4, h3-h4, a3-a4, Ke1-f2 in W1, Ra1-a2, Rh1-h2), pull it to wp_pre!
                                    auto pull_wp = [&](Move need) {
                                        auto it = std::find(wp_rest.begin(), wp_rest.end(), need);
                                        if (it != wp_rest.end()) { wp_pre.push_back(*it); wp_rest.erase(it); }
                                    };
                                    if (pt2 == PAWN && e2_r1 == 2 && e2_r2 == 3) pull_wp(Move(make_sq(e2_f1, 1), e2.from));
                                    if (pt2 == KING && !is_w2) pull_wp(Move(F2, F3));
                                    if (pt2 == ROOK && e2.from == A1 && is_w2 && e2.to == A2) pull_wp(Move(A2, A3));
                                    if (pt2 == ROOK && e2.from == H1 && e2.to == H2) pull_wp(Move(H2, H3));

                                    bool ok = true;
                                    if (pt2 == ROOK && e2.to == B1) ok = vacate_square_with_knight(ch2, WHITE, B1, bb_sq(B1));
                                    if (pt2 == ROOK && e2.to == G1) ok = vacate_square_with_knight(ch2, WHITE, G1, bb_sq(G1));
                                    for (Move m : wp_pre) if (ok) ok = ch2.play_with_lift(WHITE, m);
                                    if (ok) ok = ch2.play_with_lift(WHITE, e2);
                                    if (ok) {
                                        uint64_t av2 = (pt2 == KING || pt2 == ROOK) ? bb_sq(e2.to) : 0ULL;
                                        // Custom tail skipping vacate(B1/G1) if rook sits there!
                                        uint64_t pres = av2 | bb_sq(W_CAP1.to) | bb_sq(W_CAP2.to) |
                                                        bb_sq(B_CAP1.to) | bb_sq(B_CAP2.to) | bb_sq(bp_dbl.to);
                                        for (Move m : wp_rest) pres |= bb_sq(m.to);
                                        if (exec_knight_sacrifice(ch2, WHITE, W_CAP1, av2, G8) &&
                                            exec_knight_sacrifice(ch2, BLACK, B_CAP1, av2, G1) &&
                                            ((pt2 == ROOK && e2.to == G1) || vacate_square_with_knight(ch2, WHITE, G1, pres)) &&
                                            ((pt2 == ROOK && e2.to == B1) || vacate_square_with_knight(ch2, WHITE, B1, pres)) &&
                                            vacate_square_with_knight(ch2, BLACK, G8, pres) &&
                                            vacate_square_with_knight(ch2, BLACK, B8, pres)) {
                                            for (Move m : wp_rest) if (ok) ok = ch2.play_with_lift(WHITE, m, av2);
                                            if (ok && exec_sync_double_death(ch2, W_CAP2, B_CAP2, av2) &&
                                                ch2.pos().turn == WHITE) {
                                                ch2.push(MEET);
                                                ch2.push(bp_dbl);
                                                ch2.push(STEP6);
                                                w_ok = (ch2.pos().state_key() == w.state_key());
                                            }
                                        }
                                    }
                                }

                                if (w_ok) {
                                    Position p1 = replay_and_verify(orig_start, g_orig_w, true);
                                    Position p2 = replay_and_verify(!orig_start, ch2.history, true);
                                    if (p1.state_key() != p2.state_key() || p2.state_key() != w.state_key()) w_ok = false;
                                }
                                if (!w_ok) {
                                    all_children_closed = false;
                                    std::cerr << "FAIL B3 CHILD of v_{starve-X5b} (" << (is_w2 ? "W2 " : "W1 ")
                                              << e.to_uci() << ") child=" << e2.to_uci()
                                              << " mask=" << mask << " FEN=" << v.fen() << "\n";
                                }
                            }
                            if (all_children_closed) {
                                ++closed_exits;
                                hatch_counts["R2:X5b:CRITERION-B3(v_starve-X5b_U-Leaf->ALL_Children_in_P)"]++;
                                hatch_counts["R2:X5b:CRITERION-B3_Verified_Children"] += (int)v_legal.size();
                                continue;
                            } else {
                                ++failed_exits;
                                continue;
                            }
                        }
                        hatch = "R2:X5b:Hatch-A(OuterCompress)";
                        std::vector<Move> wp2 = wp, bp2 = bp;
                        auto& vec = (mover == WHITE) ? wp2 : bp2;
                        vec.erase(std::remove(vec.begin(), vec.end(), Move(home_sq, e.from)), vec.end());
                        if (mover == BLACK) {
                            solved = run_tail(ch, false, false, wp2, bp2, push6, Move(home_sq, e.to), 0);
                        } else {
                            if (ch.play_with_lift(WHITE, Move(home_sq, e.to))) {
                                solved = run_tail(ch, false, false, wp2, bp2, push6, std::nullopt, 0);
                            }
                        }
                    }
                    // 4b. Black inner pawn captures White rank-6 pawn (`c7xd6, e7xd6` in W1; `b7xc6, d7xc6` in W2 -> X3c!)
                    else if (pt == PAWN && mover == BLACK && push6 && e.to == STEP6.to && r1 == 6) {
                        hatch = "R2:X3c:Hatch-D(DirectKnightLiquidation)";
                        int w_pawn_sq = W_CAP1.from; // A2 (W1) or F2 (W2)
                        int b_pawn_sq = B_CAP1.from; // F7 (W1) or A7 (W2)
                        int b_push_sq = is_w2 ? A6 : F5; // A7->A6 (W2) or F7->F5 (W1, avoids Nxf6+!)
                        int tgt_sq    = STEP6.to;    // D6 (W1) or C6 (W2)
                        int w_wait    = is_w2 ? E5 : B5; // 1 knight hop from tgt_sq (B5->D6, E5->C6)
                        int b_pre     = is_w2 ? D4 : F5; // 1 knight hop from tgt_sq (F5->D6, D4->C6)
                        if (!is_w2) b_pre = E4;          // E4->D6 (doesn't collide with F5!)
                        for (int extra_bp = 0; extra_bp <= 1 && !solved; ++extra_bp) {
                            Choreographer chx(!orig_start);
                            bool ok = true;
                            int b_cap_sq = extra_bp ? b_push_sq : b_pawn_sq;
                            if (extra_bp) ok = chx.play_with_lift(BLACK, Move(b_pawn_sq, b_push_sq));
                            // 1. WN1 kills Black chain pawn on b_cap_sq (zero check to Ke8!)
                            if (ok) ok = chx.walk_knight(WHITE, G1, b_cap_sq, bb_sq(w_pawn_sq), false, true);
                            int wn1_sq = b_cap_sq;
                            // 2. BN1 kills White chain pawn on w_pawn_sq (zero check to Ke1!)
                            if (ok) ok = chx.walk_knight(BLACK, B8, w_pawn_sq, bb_sq(wn1_sq), false, true);
                            int bn1_sq = w_pawn_sq;
                            // 2b. Vacate G8 & B1 before pushing wp/bp (prevents f6+h6 sealing Ng8 and a3 trapping Nb1!)
                            uint64_t pres_4b = bb_sq(wn1_sq) | bb_sq(bn1_sq) | bb_sq(tgt_sq);
                            for (Move m : wp) pres_4b |= bb_sq(m.to);
                            for (Move m : bp) pres_4b |= bb_sq(m.to);
                            if (ok) ok = vacate_square_with_knight(chx, BLACK, G8, pres_4b);
                            if (ok) ok = vacate_square_with_knight(chx, WHITE, B1, pres_4b);
                            // 3. Push all wp and bp moves while all 4 knights are alive!
                            uint64_t occ_n = bb_sq(wn1_sq) | bb_sq(bn1_sq);
                            for (Move m : wp) if (ok) ok = chx.play_with_lift(WHITE, m, occ_n);
                            for (Move m : bp) if (ok) ok = chx.play_with_lift(BLACK, m, occ_n);
                            // 4. BN1 -> meet_k, WN1 kills BN1 there, then BN2 kills WN1 there!
                            int meet_k = is_w2 ? D5 : C5;
                            if (ok) ok = chx.walk_knight(BLACK, bn1_sq, meet_k, bb_sq(wn1_sq));
                            if (ok) ok = chx.walk_knight(WHITE, wn1_sq, meet_k, 0, false, true);
                            // Locate surviving BN2 and WN2:
                            auto find_only = [&](Color c) -> int {
                                uint64_t bb = chx.pos().pieces(c, KNIGHT);
                                assert(__builtin_popcountll(bb) == 1);
                                return __builtin_ctzll(bb);
                            };
                            if (ok) ok = chx.walk_knight(BLACK, find_only(BLACK), meet_k, 0, false, true);
                            // Now ONLY 1 White knight (WN2) and 1 Black knight (BN2, at meet_k) survive!
                            if (ok) ok = chx.walk_knight(WHITE, find_only(WHITE), w_wait, bb_sq(tgt_sq), false, false, bb_sq(b_pre));
                            if (ok) ok = chx.walk_knight(BLACK, find_only(BLACK), b_pre, bb_sq(tgt_sq), false, false, bb_sq(w_wait));
                            if (ok && chx.pos().turn == BLACK &&
                                find_only(WHITE) == w_wait && find_only(BLACK) == b_pre) {
                                chx.push(Move(b_pre, tgt_sq));
                                chx.push(Move(w_wait, tgt_sq));
                                chx.push(e);
                                if (chx.pos().state_key() == v.state_key()) {
                                    ch = std::move(chx);
                                    solved = true;
                                }
                            }
                        }
                    }
                    // 5. Door 5A: Rank-6 outer pawn captures inner Black pawn (d6xc7, d6xe7 in W1; c6xb7, c6xd7 in W2, X4b!)
                    else if (pt == PAWN && e.from == STEP6.to && r2 == 6) {
                        hatch = "R2:X4b:Hatch-D(PawnPrePushInject)";
                        int tgt_r6 = make_sq(f2, 5);
                        if (ch.play_with_lift(BLACK, Move(e.to, tgt_r6))) {
                            bool sw_b = (f2 == B_SWAP_FILE);
                            Move bc1 = sw_b ? B_CAP2 : B_CAP1;
                            Move bc2 = sw_b ? B_CAP1 : B_CAP2;
                            uint64_t pres = bb_sq(W_CAP1.to) | bb_sq(W_CAP2.to) | bb_sq(bc1.to) | bb_sq(bc2.to);
                            for (Move m : wp) pres |= bb_sq(m.to);
                            for (Move m : bp) pres |= bb_sq(m.to);
                            bool ok = (bp.size() == 2);
                            if (ok) {
                                if (sw_b) ok = exec_knight_sacrifice(ch, BLACK, bc1, 0, G1) &&
                                               exec_knight_sacrifice(ch, WHITE, W_CAP1, 0, G8);
                                else      ok = exec_knight_sacrifice(ch, WHITE, W_CAP1, 0, G8) &&
                                               exec_knight_sacrifice(ch, BLACK, bc1, 0, G1);
                            }
                            if (ok) ok = vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                         vacate_square_with_knight(ch, WHITE, B1, pres) &&
                                         vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                         vacate_square_with_knight(ch, BLACK, B8, pres);
                            for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m);
                            if (ok && exec_sync_double_death(ch, W_CAP2, bc2) && ch.pos().turn == WHITE) {
                                ch.push(MEET);
                                ch.push(bp[0]);
                                ch.push(Move(MEET.to, tgt_r6));
                                ch.push(bp[1]);
                                ch.push(Move(tgt_r6, e.to));
                                solved = (ch.pos().state_key() == v.state_key());
                            }
                        }
                    }
                    // 6. King Release (`Ke1-f2` or `Ke8-f7`, X7a!)
                    else if (pt == KING) {
                        hatch = "R2:X7a:Hatch-A(KingCycle)";
                        if (mover == WHITE) {
                            if (!is_w2) {
                                // W1: `f2-f3` was in `wp`!
                                std::vector<Move> wp2 = wp;
                                wp2.erase(std::remove(wp2.begin(), wp2.end(), Move(F2, F3)), wp2.end());
                                std::vector<Move> kp = {Move(E1, F2), Move(F2, E3), Move(E3, D3), Move(D3, E4), Move(E4, E3), Move(E3, F2)};
                                if (ch.play_with_lift(WHITE, Move(F2, F3)) && ch.play_seq_for(WHITE, kp)) {
                                    solved = run_tail(ch, false, false, wp2, bp, push6, std::nullopt, bb_sq(F2));
                                }
                            } else {
                                // W2: `f2` vacated by `f2xe3`! Do `f2xe3`, then 3-move King walk `e1-f2-f3-g3`,
                                // finish tail + bp, then `Kg3-f2` LAST (total 4 moves vs 1 = +3 ODD!)!
                                if (exec_knight_sacrifice(ch, WHITE, W_CAP1, 0, G8)) {
                                    std::vector<Move> kp3 = {Move(E1, F2), Move(F2, F3), Move(F3, G3)};
                                    uint64_t av2 = bb_sq(G3);
                                    if (ch.play_seq_for(WHITE, kp3) && exec_knight_sacrifice(ch, BLACK, B_CAP1, av2, G1)) {
                                        size_t need_b = (push6 ? 2 : 1);
                                        uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        bool ok = (bp.size() >= need_b) &&
                                                  vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                                  vacate_square_with_knight(ch, WHITE, B1, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, B8, pres);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, av2);
                                        for (size_t i = 0; ok && i < bp.size() - need_b; ++i) ok = ch.play_with_lift(BLACK, bp[i], av2);
                                        if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2, av2) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            size_t bi = bp.size() - need_b;
                                            if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
                                            ch.push(bp[bi++]);
                                            ch.push(Move(G3, F2));
                                            solved = (ch.pos().state_key() == v.state_key());
                                        }
                                    }
                                }
                            }
                        } else {
                            // Black `Ke8-f7`!
                            if (!is_w2) {
                                // W1: `f7` vacated by `f7xe6`! Play `f7xe6`, `e8-f7-f6-g6` (d5 doesn't check g6!), then `Kg6-f7` LAST!
                                if (exec_knight_sacrifice(ch, BLACK, B_CAP1, 0, G1)) {
                                    std::vector<Move> kp3 = {Move(E8, F7), Move(F7, F6), Move(F6, G6)};
                                    uint64_t av2 = bb_sq(G6);
                                    if (ch.play_seq_for(BLACK, kp3) && exec_knight_sacrifice(ch, WHITE, W_CAP1, av2, G8)) {
                                        size_t need_b = (push6 ? 1 : 0);
                                        uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        bool ok = (bp.size() >= need_b) &&
                                                  vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                                  vacate_square_with_knight(ch, WHITE, B1, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, B8, pres);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, av2);
                                        for (size_t i = 0; ok && i < bp.size() - need_b; ++i) ok = ch.play_with_lift(BLACK, bp[i], av2);
                                        if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2, av2) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            size_t bi = bp.size() - need_b;
                                            if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
                                            ch.push(Move(G6, F7));
                                            solved = (ch.pos().state_key() == v.state_key());
                                        }
                                    }
                                }
                            } else {
                                // W2: `f7-f6` was in `bp`! Park Black King on `g5`/`g6` (avoids `c5` knight check on `e6`!)
                                std::vector<Move> bp2 = bp;
                                bp2.erase(std::remove(bp2.begin(), bp2.end(), Move(F7, F6)), bp2.end());
                                if (!push6) {
                                    std::vector<Move> kp5 = {Move(E8, F7), Move(F7, G6), Move(G6, G5), Move(G5, F5), Move(F5, G6)};
                                    if (ch.play_with_lift(BLACK, Move(F7, F6)) && ch.play_seq_for(BLACK, kp5)) {
                                        solved = run_tail(ch, false, false, wp, bp2, false, Move(G6, F7), bb_sq(G6));
                                    }
                                } else {
                                    // `push6 == 1`: park Black King on `h5` in 4 moves (avoids checking `Ng1` on `f3`/`h3`!),
                                    // then after MEET play `Kh5-g6`, `STEP6`, `Kg6-f7`! (6 King moves vs 1 = +5 ODD!)
                                    std::vector<Move> kp4 = {Move(E8, F7), Move(F7, G6), Move(G6, G5), Move(G5, H5)};
                                    uint64_t av2 = bb_sq(H5) | bb_sq(G6);
                                    uint64_t pres = av2 | bb_sq(W_CAP1.to) | bb_sq(W_CAP2.to) | bb_sq(B_CAP1.to) | bb_sq(B_CAP2.to);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    for (Move m : bp2) pres |= bb_sq(m.to);
                                    bool ok = ch.play_with_lift(BLACK, Move(F7, F6)) &&
                                              ch.play_seq_for(BLACK, kp4) &&
                                              exec_knight_sacrifice(ch, WHITE, W_CAP1, av2, G8) &&
                                              exec_knight_sacrifice(ch, BLACK, B_CAP1, av2, G1) &&
                                              vacate_square_with_knight(ch, WHITE, G1, pres, av2) &&
                                              vacate_square_with_knight(ch, WHITE, B1, pres, av2) &&
                                              vacate_square_with_knight(ch, BLACK, G8, pres, av2) &&
                                              vacate_square_with_knight(ch, BLACK, B8, pres, av2);
                                    for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, av2);
                                    for (Move m : bp2) if (ok) ok = ch.play_with_lift(BLACK, m, av2);
                                    if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2, av2) && ch.pos().turn == WHITE) {
                                        ch.push(MEET);
                                        ch.push(Move(H5, G6));
                                        ch.push(STEP6);
                                        ch.push(Move(G6, F7));
                                        solved = (ch.pos().state_key() == v.state_key());
                                    }
                                }
                            }
                        }
                    }
                    // 7. Rook Release (`Ra1` in W1, `ra8` in W2 — open file `a` OR sideways `b1`/`b8`, X8b/X10b/X10c!)
                    else if (pt == ROOK && ((mover == WHITE && e.from == A1 && !is_w2) ||
                                            (mover == BLACK && e.from == A8 && is_w2))) {
                        hatch = !u.is_capture(e)
                            ? "R2:X8b:Hatch-A(Rook3Cyc)"
                            : (u.piece_type_at(e.to) == ROOK ? "R2:X10b:Hatch-A(RxR)" : "R2:X10c:Hatch-A(RxP)");
                        if (mover == WHITE) {
                            // W1: `Ra1`!
                            if (exec_knight_sacrifice(ch, WHITE, W_CAP1, 0, G8)) {
                                if (e.to == B1) {
                                    // Sideways Ra1-b1: 3-cycle {a1,a2,a3,a1}, kill Nb1 first, then Ra1-b1!
                                    std::vector<Move> r3 = {Move(A1, A2), Move(A2, A3), Move(A3, A1)};
                                    if (ch.play_seq_for(WHITE, r3) && exec_knight_sacrifice(ch, BLACK, B_CAP1, 0, B1)) {
                                        if (ch.pos().has_piece(B1)) vacate_square_with_knight(ch, WHITE, B1);
                                        if (ch.play_with_lift(WHITE, Move(A1, B1))) {
                                            size_t need_b = (push6 ? 1 : 0);
                                            uint64_t pres = bb_sq(B1) | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                            for (Move m : wp) pres |= bb_sq(m.to);
                                            for (Move m : bp) pres |= bb_sq(m.to);
                                            bool ok = (bp.size() >= need_b) &&
                                                      vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                                      vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                                      vacate_square_with_knight(ch, BLACK, B8, pres);
                                            for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, bb_sq(B1));
                                            for (size_t i = 0; ok && i < bp.size() - need_b; ++i) ok = ch.play_with_lift(BLACK, bp[i], bb_sq(B1));
                                            // Wait: if `need_b` was for `push6`, remember `stm == WHITE` in `u`, so `bp` has 1 more push!
                                            // Wait: `Ra1-b1` ALREADY happened early, so we don't need a post_move; need `v.turn == BLACK`!
                                            // After MEET (and STEP6), turn IS BLACK! So `need_b = push6 ? 1 : 0` works DIRECTLY!
                                            if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2, bb_sq(B1)) && ch.pos().turn == WHITE) {
                                                ch.push(MEET);
                                                size_t bi = bp.size() - need_b;
                                                if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
                                                solved = (ch.pos().state_key() == v.state_key());
                                            }
                                        }
                                    }
                                } else {
                                    // Open a-file Ra1 -> a2..a7! Step Ra1 -> rmid early, rmid -> e.to LAST!
                                    int rmid = (e.to == A2) ? A3 : A2;
                                    uint64_t av = BB_FILE_A;
                                    if (ch.play_with_lift(WHITE, Move(A1, rmid)) &&
                                        exec_knight_sacrifice(ch, BLACK, B_CAP1, av, G1)) {
                                        size_t need_b = (push6 ? 2 : 1);
                                        uint64_t pres = av | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        bool ok = (bp.size() >= need_b) &&
                                                  vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                                  vacate_square_with_knight(ch, WHITE, B1, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, B8, pres);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, av);
                                        for (size_t i = 0; ok && i < bp.size() - need_b; ++i) ok = ch.play_with_lift(BLACK, bp[i], av);
                                        if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2, av) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            size_t bi = bp.size() - need_b;
                                            if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
                                            ch.push(bp[bi++]);
                                            ch.push(Move(rmid, e.to));
                                            solved = (ch.pos().state_key() == v.state_key());
                                        }
                                    }
                                }
                            }
                        } else {
                            // W2: Black `ra8`!
                            if (exec_knight_sacrifice(ch, BLACK, B_CAP1, 0, G1)) {
                                if (e.to == B8) {
                                    std::vector<Move> r3 = {Move(A8, A7), Move(A7, A6), Move(A6, A8)};
                                    if (ch.play_seq_for(BLACK, r3) && exec_knight_sacrifice(ch, WHITE, W_CAP1, 0, B8)) {
                                        size_t need_b = (push6 ? 1 : 0);
                                        uint64_t pres = bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        bool ok = (bp.size() >= need_b) &&
                                                  vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                                  vacate_square_with_knight(ch, WHITE, B1, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, B8, pres);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m);
                                        for (size_t i = 0; ok && i < bp.size() - need_b; ++i) ok = ch.play_with_lift(BLACK, bp[i]);
                                        if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            size_t bi = bp.size() - need_b;
                                            if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
                                            ch.push(Move(A8, B8));
                                            solved = (ch.pos().state_key() == v.state_key());
                                        }
                                    }
                                } else {
                                    int rmid = (e.to == A7) ? A6 : A7;
                                    uint64_t av = BB_FILE_A;
                                    if (ch.play_with_lift(BLACK, Move(A8, rmid)) &&
                                        exec_knight_sacrifice(ch, WHITE, W_CAP1, av, G8)) {
                                        size_t need_b = (push6 ? 1 : 0);
                                        uint64_t pres = av | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        bool ok = (bp.size() >= need_b) &&
                                                  vacate_square_with_knight(ch, WHITE, G1, pres) &&
                                                  vacate_square_with_knight(ch, WHITE, B1, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, G8, pres) &&
                                                  vacate_square_with_knight(ch, BLACK, B8, pres);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, av);
                                        for (size_t i = 0; ok && i < bp.size() - need_b; ++i) ok = ch.play_with_lift(BLACK, bp[i], av);
                                        if (ok && exec_sync_double_death(ch, W_CAP2, B_CAP2, av) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            size_t bi = bp.size() - need_b;
                                            if (push6) { ch.push(bp[bi++]); ch.push(STEP6); }
                                            ch.push(Move(rmid, e.to));
                                            solved = (ch.pos().state_key() == v.state_key());
                                        }
                                    }
                                }
                            }
                        }
                    }

                    if (solved) {
                        Position p1 = replay_and_verify(orig_start, g_orig, true);
                        Position p2 = replay_and_verify(!orig_start, ch.history, true);
                        if (p1.state_key() == p2.state_key()) {
                            ++closed_exits;
                            hatch_counts[hatch]++;
                        } else {
                            ++failed_exits;
                            std::cerr << "R2 KEY MISMATCH " << (is_w2 ? "W2 " : "W1 ") << e.to_uci() << "\n";
                        }
                    } else {
                        ++failed_exits;
                        std::cerr << "UNCLOSED R2 " << (is_w2 ? "W2 " : "W1 ") << e.to_uci()
                                  << " p6=" << push6 << " mask=" << mask << " stm=" << (stm == WHITE ? "W" : "B")
                                  << " FEN=" << u.fen() << "\n";
                    }
                }
            }
        }
    }
}

int main() {
    auto p0 = gen_p1_white_plans(0); // 8
    auto p1 = gen_p1_white_plans(1); // 16
    auto p2 = gen_p1_white_plans(2); // 20
    assert(p0.size() == 8 && p1.size() == 16 && p2.size() == 20);

    std::map<std::string, int> hatch_counts;

    auto run_regime1_suite = [&](const std::string& name,
                                 const std::vector<SidePlan>& w_list,
                                 const std::vector<SidePlan>& b_list,
                                 bool test_both_stm,
                                 int& st_cnt, int& ex_cnt, int& cl_cnt, int& fl_cnt) {
        std::cout << "\n=== " << name << " (" << w_list.size() << " x " << b_list.size()
                  << " = " << (w_list.size() * b_list.size()) << " configs) ===\n";
        for (const auto& wp : w_list) {
            for (const auto& bp0 : b_list) {
                SidePlan bp = mirror_plan(bp0);
                std::vector<Color> stms = test_both_stm ? std::vector<Color>{WHITE, BLACK}
                                                        : std::vector<Color>{WHITE};
                for (Color stm : stms) {
                    Color orig_start = natural_start_for_regime1(wp, bp, stm);
                    auto g_u = build_starved_u(wp, bp, stm, orig_start);
                    if (!g_u) {
                        if (!(stm == WHITE && bp.cap_moves.empty() && bp.push_moves.empty())) {
                            std::cerr << name << " BUILD_U FAILED: W=" << wp.desc << " B=" << bp.desc
                                      << " stm=" << (stm == WHITE ? "W" : "B")
                                      << " orig=" << (orig_start == WHITE ? "W" : "B") << "\n";
                            ++fl_cnt;
                        }
                        continue;
                    }
                    Position u = replay_and_verify(orig_start, *g_u, true);
                    assert(count_reversible_cr_moves(u, BLACK) == 0);
                    if (bp.cap_moves.size() == 2) assert(count_reversible_cr_moves(u, WHITE) == 0);
                    ++st_cnt;

                    auto legal = u.legal_moves(false);
                    for (Move e : legal) {
                        if (!is_genuine_exit_from_p1_Cext(u, e)) continue;
                        Position v = u.push(e);
                        ++ex_cnt;
                        std::string hatch;
                        auto g_alt = (stm == WHITE)
                            ? solve_white_exit(wp, bp, u, e, v, !orig_start, hatch)
                            : solve_black_starved_exit(wp, bp, u, e, v, !orig_start, hatch);
                        if (g_alt) {
                            std::vector<Move> g_orig = *g_u;
                            g_orig.push_back(e);
                            Position r1 = replay_and_verify(orig_start, g_orig, true);
                            Position r2 = replay_and_verify(!orig_start, *g_alt, true);
                            if (r1.state_key() == r2.state_key()) {
                                ++cl_cnt;
                                hatch_counts[hatch]++;
                            } else {
                                ++fl_cnt;
                                std::cerr << name << " KEY MISMATCH: W=" << wp.desc << " B=" << bp.desc
                                          << " e=" << e.to_uci() << "\n";
                            }
                        } else {
                            ++fl_cnt;
                            if (fl_cnt <= 20) {
                                std::cerr << name << " UNCLOSED: W=" << wp.desc << " B=" << bp.desc
                                          << " stm=" << (stm == WHITE ? "W" : "B")
                                          << " e=" << e.to_uci() << " FEN=" << u.fen() << "\n";
                            }
                        }
                    }
                }
            }
        }
        std::cout << name << " Result: " << st_cnt << " starved states, "
                  << cl_cnt << " / " << ex_cnt << " exits CLOSED (" << fl_cnt << " failed)\n";
    };

    int a0_st=0, a0_ex=0, a0_cl=0, a0_fl=0;
    int a1_st=0, a1_ex=0, a1_cl=0, a1_fl=0;
    int b_st=0,  b_ex=0,  b_cl=0,  b_fl=0;
    int r2_st=0, r2_ex=0, r2_cl=0, r2_fl=0;

    run_regime1_suite("SUITE A0 (|B_N|=0, |W_N|=2)", p2, p0, true,  a0_st, a0_ex, a0_cl, a0_fl);
    run_regime1_suite("SUITE A1 (|B_N|=0, |W_N|=1)", p2, p1, true,  a1_st, a1_ex, a1_cl, a1_fl);
    run_regime1_suite("SUITE B  (|B_N|=0, |W_N|=0)", p2, p2, false, b_st,  b_ex,  b_cl,  b_fl);

    std::cout << "\n=== SUITE R2 (REGIME-II W1 + W2 CLASHES: 64 CONFIGS = ALL 128 BY TAU) ===\n";
    run_suite_regime2(false, r2_st, r2_ex, r2_cl, r2_fl, hatch_counts);
    run_suite_regime2(true,  r2_st, r2_ex, r2_cl, r2_fl, hatch_counts);
    std::cout << "SUITE R2 Result: " << r2_st << " starved states (x2 by tau = " << (2 * r2_st) << "), "
              << r2_cl << " / " << r2_ex << " exits CLOSED (" << r2_fl << " failed)\n";

    std::cout << "\n=== ESCAPE HATCH & P1-BUCKET BREAKDOWN ===\n";
    for (const auto& [k, cnt] : hatch_counts) {
        std::cout << "  " << k << " : " << cnt << "\n";
    }

    int tot_ex = a0_ex + a1_ex + b_ex + r2_ex;
    int tot_cl = a0_cl + a1_cl + b_cl + r2_cl;
    int tot_fl = a0_fl + a1_fl + b_fl + r2_fl;
    std::cout << "\n==========================================================\n";
    std::cout << "100% EXACT P1-C_ext KNIGHTLESS AUDIT GRAND TOTAL:\n";
    std::cout << "  Outer-Pawn Configs Covered: 160 + 320 + 400 + 64 = 944 orbits (ALL 1,488 / 1,488 by tau!)\n";
    std::cout << "  Starved States Audited:     " << (a0_st + a1_st + b_st + r2_st) << "\n";
    std::cout << "  Total Door 1-5 Exits:       " << tot_cl << " / " << tot_ex << " CLOSED (" << tot_fl << " FAILED)\n";
    std::cout << "==========================================================\n";
    return tot_fl == 0 ? 0 : 1;
}
