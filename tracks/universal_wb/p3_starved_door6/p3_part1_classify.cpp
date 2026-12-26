#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace clean_chess;

// Square color: 0 = Dark (a1), 1 = Light (b1/a2)
inline int sq_color(int sq) { return (sq_file(sq) + sq_rank(sq)) & 1; }

struct PawnChain {
    int start_sq;
    int end_sq;
    int num_caps;
    int num_pushes;
    std::vector<int> path;      // squares visited (including start, end)
    std::vector<int> cap_sqs;   // squares where captures happened
    std::string desc;
};

// Enumerate all single-pawn pure-diagonal or 1-push paths for {a2, f2, h2} inside C_ext
// (up to 2 captures; pure-diagonal means num_pushes == 0, or single push means num_caps == 0, num_pushes == 1)
static std::vector<PawnChain> gen_single_pawn_pure_chains(int start_sq) {
    std::vector<PawnChain> out;
    int f0 = sq_file(start_sq), r0 = sq_rank(start_sq);

    // 0 moves (home)
    out.push_back({start_sq, start_sq, 0, 0, {start_sq}, {}, square_name(start_sq) + "(home)"});

    // 1 single push (0 captures)
    int p1 = make_sq(f0, r0 + 1);
    out.push_back({start_sq, p1, 0, 1, {start_sq, p1}, {}, square_name(start_sq) + "-" + square_name(p1)});

    // 1 pure diagonal capture
    for (int df1 : {-1, 1}) {
        int f1 = f0 + df1, r1 = r0 + 1;
        if (f1 < 0 || f1 >= 8) continue;
        int s1 = make_sq(f1, r1);
        out.push_back({start_sq, s1, 1, 0, {start_sq, s1}, {s1},
                       square_name(start_sq) + "x" + square_name(s1)});

        // 2 pure diagonal captures
        for (int df2 : {-1, 1}) {
            int f2 = f1 + df2, r2 = r1 + 1;
            if (f2 < 0 || f2 >= 8) continue;
            int s2 = make_sq(f2, r2);
            out.push_back({start_sq, s2, 2, 0, {start_sq, s1, s2}, {s1, s2},
                           square_name(start_sq) + "x" + square_name(s1) + "x" + square_name(s2)});
        }
    }
    return out;
}

struct SideSkeleton {
    int a_sq, f_sq, h_sq; // final squares of a2, f2, h2 pawns (-1 if captured)
    int total_caps;
    int cap_color_sum_mod2; // sum of sq_color(cap_sq) mod 2
    int total_pawn_moves;
    std::string desc;
    // Also record whether multiple distinct paths give same (a_sq, f_sq, h_sq)
    // (e.g. f2xe3xf4 vs f2xg3xf4 — same color sum!)
    std::vector<std::string> routes;
};

static std::vector<SideSkeleton> gen_white_pure_skeletons() {
    auto ca = gen_single_pawn_pure_chains(A2);
    auto cf = gen_single_pawn_pure_chains(F2);
    auto ch = gen_single_pawn_pure_chains(H2);

    std::map<std::tuple<int, int, int, int>, SideSkeleton> dedup;
    for (const auto& pa : ca) {
        for (const auto& pf : cf) {
            for (const auto& ph : ch) {
                int caps = pa.num_caps + pf.num_caps + ph.num_caps;
                if (caps > 2) continue;
                // No two pawns on the same final square
                if (pa.end_sq == pf.end_sq || pa.end_sq == ph.end_sq || pf.end_sq == ph.end_sq) continue;
                // Also check if one pawn's final square blocks another pawn's intermediate square
                // Wait: in pure diagonal, if f2->g3->f4 and h2->g3, f2 can go FIRST (f2xg3, g3xf4), then h2xg3!
                // Wait: that has total_caps = 3 > 2, so already excluded!
                // For total_caps <= 2, if two pawns capture, each captures ONCE -> endpoints must be distinct,
                // so no intermediate collisions exist!
                int csum = 0;
                for (int sq : pa.cap_sqs) csum ^= sq_color(sq);
                for (int sq : pf.cap_sqs) csum ^= sq_color(sq);
                for (int sq : ph.cap_sqs) csum ^= sq_color(sq);
                int pmoves = (pa.num_caps + pa.num_pushes) + (pf.num_caps + pf.num_pushes) +
                             (ph.num_caps + ph.num_pushes);

                auto key = std::make_tuple(pa.end_sq, pf.end_sq, ph.end_sq, caps);
                std::string r = pa.desc + "," + pf.desc + "," + ph.desc;
                auto it = dedup.find(key);
                if (it == dedup.end()) {
                    SideSkeleton sk;
                    sk.a_sq = pa.end_sq;
                    sk.f_sq = pf.end_sq;
                    sk.h_sq = ph.end_sq;
                    sk.total_caps = caps;
                    sk.cap_color_sum_mod2 = csum;
                    sk.total_pawn_moves = pmoves;
                    sk.desc = square_name(pa.end_sq) + "/" + square_name(pf.end_sq) + "/" + square_name(ph.end_sq);
                    sk.routes.push_back(r);
                    dedup[key] = sk;
                } else {
                    // Verify ALL pure-diagonal routes to the exact same pawn squares have identical
                    // capture-color parity and move count!
                    assert(it->second.cap_color_sum_mod2 == csum);
                    assert(it->second.total_pawn_moves == pmoves);
                    it->second.routes.push_back(r);
                }
            }
        }
    }
    std::vector<SideSkeleton> res;
    for (auto& [k, v] : dedup) res.push_back(v);
    return res;
}

// Verify a game sequence from startpos (or mirrored startpos) and return resulting Position
static Position replay_uci_checked(const Position& start, const std::vector<std::string>& ucis,
                                   bool check_fide_draws = true) {
    Game g(start);
    for (const auto& u : ucis) {
        g.push_uci(u);
        if (check_fide_draws) {
            assert(g.pos.halfmove_clock < 150);
            assert(g.max_rep_seen < 5);
        }
    }
    return g.pos;
}

static Position startpos_B() {
    Position p = Position::startpos();
    p.turn = BLACK;
    return p;
}

// Verify that a target position is in P by checking BOTH G_W (from S_W) and G_B (from S_B -> verified as tau(G_B) from S_W)
static void verify_in_P(const std::string& label,
                        const std::vector<std::string>& gW,
                        const std::vector<std::string>& gB,
                        uint8_t expected_cr = CR_ALL) {
    Position pW = replay_uci_checked(Position::startpos(), gW);
    Position pB = replay_uci_checked(startpos_B(), gB);

    // Also verify tau(gB) starting from REAL startpos (WHITE to move)!
    std::vector<std::string> tau_gB;
    tau_gB.reserve(gB.size());
    for (const auto& u : gB) {
        tau_gB.push_back(Move::from_uci(u).mirror().to_uci());
    }
    Position pTauB = replay_uci_checked(Position::startpos(), tau_gB);

    if (!(pW.state_key() == pB.state_key())) {
        std::cerr << "FAIL [" << label << "]: StateKey mismatch!\n"
                  << "  pW: " << pW.fen() << "\n"
                  << "  pB: " << pB.fen() << "\n";
        std::exit(1);
    }
    if (!(pW.mirror().state_key() == pTauB.state_key())) {
        std::cerr << "FAIL [" << label << "]: Mirror StateKey mismatch!\n";
        std::exit(1);
    }
    if (pW.castling != expected_cr) {
        std::cerr << "FAIL [" << label << "]: Castling mismatch! Got " << pW.castling_fen()
                  << " expected mask " << int(expected_cr) << "\n";
        std::exit(1);
    }
}

// Check knight graph connectivity on middle-4 ranks {a3..h6} minus check squares and occupied squares
static bool check_knight_graph_connectivity(uint64_t blocked_pawns, Color mover,
                                            std::vector<int>& disconnected_sqs) {
    disconnected_sqs.clear();
    // Safe middle-4 ranks
    uint64_t mid = BB_RANK_3 | BB_RANK_4 | BB_RANK_5 | BB_RANK_6;
    uint64_t check_sqs = (mover == WHITE) ? (bb_sq(D6) | bb_sq(F6)) : (bb_sq(D3) | bb_sq(F3));
    uint64_t allowed = mid & ~check_sqs & ~blocked_pawns;
    // Also add own home knight squares b1/g1 (or b8/g8)
    uint64_t homes = (mover == WHITE) ? (bb_sq(B1) | bb_sq(G1)) : (bb_sq(B8) | bb_sq(G8));
    allowed |= homes;

    int start = (mover == WHITE) ? B1 : B8;
    uint64_t vis = 0;
    std::queue<int> q;
    q.push(start);
    vis |= bb_sq(start);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        uint64_t nbrs = knight_attacks(u) & allowed & ~vis;
        while (nbrs) {
            int v = std::countr_zero(nbrs);
            nbrs &= nbrs - 1;
            vis |= bb_sq(v);
            q.push(v);
        }
    }
    uint64_t miss = allowed & ~vis;
    while (miss) {
        int sq = std::countr_zero(miss);
        miss &= miss - 1;
        disconnected_sqs.push_back(sq);
    }
    return disconnected_sqs.empty();
}

// Check ALL 64 squares for knight trapping (0 legal quiet reversible moves for a Black knight)
// inside P1's EXACT C_ext lattice (44x44 Regime-I + 128 Regime-II outer-pawn configs, ALL Guard-G3
// K_2/P_3 rook placements, ALL Guard-G2-valid dead-slider subsets D <= {Qd1, Bf1, qd8, bf8}, and
// ALL Guard-G1-valid King placements {E1, D1} x {E8, D8}).
static void audit_knight_trapping_squares(const std::vector<SideSkeleton>&) {
    std::cout << "\n=== PART 1C: EXHAUSTIVE 64-SQUARE KNIGHT-TRAPPING AUDIT INSIDE EXACT P1 C_ext ===\n";

    // Build P1's EXACT 44 Regime-I single-side outer-pawn configs (verbatim from verify_c1_c2.cpp)
    struct P1Side { int a_sq, f_sq, h_sq, caps; std::string desc; };
    std::vector<P1Side> reg1;
    const std::array<std::pair<int, int>, 4> A_OPT = {{{A2, 0}, {A3, 0}, {B3, 1}, {C4, 2}}};
    const std::array<std::pair<int, int>, 5> F_OPT = {{{F2, 0}, {F3, 0}, {E3, 1}, {G3, 1}, {D4, 2}}};
    const std::array<std::pair<int, int>, 4> H_OPT = {{{H2, 0}, {H3, 0}, {G3, 1}, {F4, 2}}};
    for (auto [a, ca] : A_OPT) {
        for (auto [f, cf] : F_OPT) {
            for (auto [h, ch] : H_OPT) {
                if (ca + cf + ch > 2) continue;
                if (a == f || a == h || f == h) continue;
                reg1.push_back({a, f, h, ca + cf + ch,
                                square_name(a) + "/" + square_name(f) + "/" + square_name(h)});
            }
        }
    }
    assert(reg1.size() == 44);

    // Build ALL 44x44 Regime-I + 128 Regime-II outer-pawn pairs
    struct PawnPair { P1Side w, b; bool is_reg2; };
    std::vector<PawnPair> pairs;
    for (const auto& ws : reg1)
        for (const auto& bs : reg1)
            pairs.push_back({ws, bs, false});
    // Regime II W1/B1 & W2/B2 (exact 128 configs; all have |W_N|=|B_N|=0)
    for (int w_a : {D5, D6})
        for (int w_f : {F2, F3})
            for (int w_h : {H2, H3})
                for (int b_a : {A2, A3})
                    for (int b_h : {H2, H3}) {
                        pairs.push_back({{w_a, w_f, w_h, 2, "W1(" + square_name(w_a) + ")"},
                                         {b_a, -1, b_h, 2, "W1B"}, true});
                        pairs.push_back({{-1, w_f, w_h, 2, "B1W"},
                                         {b_a, w_a ^ 56, b_h, 2, "B1(" + square_name(w_a ^ 56) + ")"}, true});
                    }
    for (int w_f : {C5, C6})
        for (int w_a : {A2, A3})
            for (int w_h : {H2, H3})
                for (int b_f : {F2, F3})
                    for (int b_h : {H2, H3}) {
                        pairs.push_back({{w_a, w_f, w_h, 2, "W2(" + square_name(w_f) + ")"},
                                         {-1, b_f, b_h, 2, "W2B"}, true});
                        pairs.push_back({{w_a, -1, w_h, 2, "B2W"},
                                         {w_f ^ 56, b_f, b_h, 2, "B2(" + square_name(w_f ^ 56) + ")"}, true});
                    }

    // Per-side valid (Ra_sq, Rh_sq, K_sq, Q_alive, Bf_alive) respecting P1 Guards G1, G2, G3
    struct BackRankCfg { int ra, rh, k; bool q, bf; };
    auto gen_side_backrank = [](const P1Side& s, bool is_black) {
        auto flip = [&](int sq) { return is_black ? (sq ^ 56) : sq; };
        std::vector<BackRankCfg> out;
        std::vector<int> ra_opts = {A1};
        if (s.a_sq == A2) ra_opts.push_back(B1);
        else if (s.a_sq == A3) { ra_opts.push_back(B1); ra_opts.push_back(A2); }
        else if (s.a_sq == B3) ra_opts.push_back(B1); // G3-Seal(a1/a8)

        std::vector<int> rh_opts = {H1};
        if (s.h_sq == H2) rh_opts.push_back(G1);
        else if (s.h_sq == H3) { rh_opts.push_back(G1); rh_opts.push_back(H2); }
        else if (s.h_sq == G3 && s.f_sq == F2) rh_opts.push_back(G1); // G3-Seal(h1/h8)

        for (int ra : ra_opts) {
            for (int rh : rh_opts) {
                // Guard G1: if BOTH rooks left home, cr_side == 0, which requires f_sq == F2!
                if (ra != A1 && rh != H1 && s.f_sq != F2) continue;
                for (int q_al = 0; q_al <= 1; ++q_al) {
                    for (int bf_al = 0; bf_al <= 1; ++bf_al) {
                        // Guard G2: if Bf dead, WK/BK MUST be 1 -> rh MUST be H1!
                        if (!bf_al && rh != H1) continue;
                        // K on E1 (if cr_side==0 [both rooks off home], Guard G1 requires bf_al==1, already guaranteed by rh!=H1)
                        out.push_back({flip(ra), flip(rh), flip(E1), q_al != 0, bf_al != 0});
                        // K on D1 (Guard G1: requires cr_side=0 -> f_sq==F2, bf_al==1, q_al==0!)
                        if (s.f_sq == F2 && bf_al && !q_al) {
                            out.push_back({flip(ra), flip(rh), flip(D1), false, true});
                        }
                    }
                }
            }
        }
        return out;
    };

    std::map<int, std::string> zero_legal_witness;
    std::map<int, std::string> zero_rev_k0;
    std::map<int, std::string> zero_rev_k1;
    std::map<int, std::string> zero_rev_k2;
    std::map<int, std::string> zero_rev_k3;
    std::map<std::pair<int,int>, std::string> mutual_2bn_witness;

    int checked_configs = 0;
    int checked_ge1bn_configs = 0;
    int checked_2bn_configs = 0;

    for (const auto& pp : pairs) {
        // Compute pawn masks first (skip colliding pawn pairs)
        uint64_t wp_occ = bb_sq(B2) | bb_sq(C2) | bb_sq(D2) | bb_sq(E2) | bb_sq(G2);
        if (pp.w.a_sq >= 0) wp_occ |= bb_sq(pp.w.a_sq);
        if (pp.w.f_sq >= 0) wp_occ |= bb_sq(pp.w.f_sq);
        if (pp.w.h_sq >= 0) wp_occ |= bb_sq(pp.w.h_sq);

        uint64_t bp_occ = bb_sq(B7) | bb_sq(C7) | bb_sq(D7) | bb_sq(E7) | bb_sq(G7);
        if (pp.b.a_sq >= 0) bp_occ |= bb_sq(pp.b.a_sq ^ 56);
        if (pp.b.f_sq >= 0) bp_occ |= bb_sq(pp.b.f_sq ^ 56);
        if (pp.b.h_sq >= 0) bp_occ |= bb_sq(pp.b.h_sq ^ 56);
        if (wp_occ & bp_occ) continue;

        auto w_brs = gen_side_backrank(pp.w, false);
        auto b_brs = gen_side_backrank(pp.b, true);
        bool can_have_ge1bn = (!pp.is_reg2 && pp.w.caps <= 1);
        bool can_have_2bn = (!pp.is_reg2 && pp.w.caps == 0);

        for (const auto& wb : w_brs) {
            uint64_t w_occ = wp_occ | bb_sq(C1) | bb_sq(wb.k) | bb_sq(wb.ra) | bb_sq(wb.rh);
            if (wb.q)  w_occ |= bb_sq(D1);
            if (wb.bf) w_occ |= bb_sq(F1);
            if (w_occ & bp_occ) continue;
            uint64_t wk_chk = knight_attacks(wb.k);

            for (const auto& bb : b_brs) {
                // Global cr != 0: cannot have BOTH sides on D1/D8 simultaneously!
                if (wb.k == D1 && bb.k == D8) continue;
                uint64_t b_occ = bp_occ | bb_sq(C8) | bb_sq(bb.k) | bb_sq(bb.ra) | bb_sq(bb.rh);
                if (bb.q)  b_occ |= bb_sq(D8);
                if (bb.bf) b_occ |= bb_sq(F8);
                if (w_occ & b_occ) continue;

                uint64_t all_occ = w_occ | b_occ;
                ++checked_configs;
                if (can_have_ge1bn) ++checked_ge1bn_configs;
                if (can_have_2bn) ++checked_2bn_configs;

                uint64_t deg1_mask = 0;
                int deg1_only_nbr[64];

                for (int sq = 0; sq < 64; ++sq) {
                    if (all_occ & bb_sq(sq)) continue;
                    // For a Black knight to actually exist on sq inside C_ext, need >= 1 Black knight (i.e. !is_reg2 && w.caps <= 1)!
                    if (pp.is_reg2 || pp.w.caps >= 2) continue;
                    uint64_t nbrs = knight_attacks(sq);
                    if ((nbrs & b_occ) == nbrs) {
                        if (!zero_legal_witness.count(sq))
                            zero_legal_witness[sq] = "W=" + pp.w.desc + " B=" + pp.b.desc;
                    }
                    uint64_t free_n = nbrs & ~all_occ;
                    int k = std::popcount(free_n);
                    bool non_chk = !(wk_chk & bb_sq(sq));
                    if (k == 0) {
                        if (!zero_rev_k0.count(sq))
                            zero_rev_k0[sq] = "W=" + pp.w.desc + " B=" + pp.b.desc;
                    } else if (k == 1 && non_chk) {
                        deg1_mask |= bb_sq(sq);
                        deg1_only_nbr[sq] = std::countr_zero(free_n);
                        if (!zero_rev_k1.count(sq))
                            zero_rev_k1[sq] = "W=" + pp.w.desc + " B=" + pp.b.desc + " blk=" + square_name(deg1_only_nbr[sq]);
                    } else if (k == 2 && non_chk) {
                        if (!zero_rev_k2.count(sq)) {
                            int b1 = std::countr_zero(free_n);
                            int b2 = std::countr_zero(free_n & (free_n - 1));
                            zero_rev_k2[sq] = "W=" + pp.w.desc + " B=" + pp.b.desc + " blks={" + square_name(b1) + "," + square_name(b2) + "}";
                        }
                    } else if (k == 3 && non_chk) {
                        if (!zero_rev_k3.count(sq))
                            zero_rev_k3[sq] = "W=" + pp.w.desc + " B=" + pp.b.desc;
                    }
                }
                if (can_have_2bn) {
                    uint64_t m = deg1_mask;
                    while (m) {
                        int s1 = std::countr_zero(m);
                        m &= m - 1;
                        int s2 = deg1_only_nbr[s1];
                        if (s2 > s1 && (deg1_mask & bb_sq(s2)) && deg1_only_nbr[s2] == s1) {
                            auto key = std::make_pair(s1, s2);
                            if (!mutual_2bn_witness.count(key))
                                mutual_2bn_witness[key] = "W=" + pp.w.desc + " B=" + pp.b.desc;
                        }
                    }
                }
            }
        }
    }

    auto print_sq_list = [](const std::string& label, const std::map<int, std::string>& mp) {
        std::cout << label << " (" << mp.size() << "): ";
        for (const auto& [sq, _] : mp) std::cout << square_name(sq) << " ";
        std::cout << "\n";
    };
    std::cout << "Checked " << checked_configs << " total exact P1 C_ext pawn/K_2+P_3-rook/dead-slider/Kd1-Kd8 configs ("
              << checked_ge1bn_configs << " with |B_N|>=1, " << checked_2bn_configs << " with |B_N|=2).\n";
    print_sq_list("  k=0 (0 legal moves, pure static)", zero_legal_witness);
    print_sq_list("  k=0 (0 reversible moves, pure static pawn+rook+slider)", zero_rev_k0);
    print_sq_list("  k=1 (0 reversible moves w/ 1 knight blocker, non-check)", zero_rev_k1);
    print_sq_list("  k=2 (0 reversible moves w/ 2 knight blockers, non-check)", zero_rev_k2);
    print_sq_list("  k=3 (0 reversible moves w/ 3 knight blockers, non-check)", zero_rev_k3);
    std::cout << "  Mutual 2-Black-knight traps (0 White knight blockers): " << mutual_2bn_witness.size() << "\n";
    assert(mutual_2bn_witness.empty());
}

int main() {
    std::cout << "=== PART 1A: PURE-DIAGONAL {a,f,h} SKELETON ENUMERATION & CONNECTIVITY ===\n";
    auto w_skels = gen_white_pure_skeletons();
    int c0 = 0, c1 = 0, c2 = 0;
    for (const auto& sk : w_skels) {
        if (sk.total_caps == 0) ++c0;
        else if (sk.total_caps == 1) ++c1;
        else if (sk.total_caps == 2) ++c2;
    }
    std::cout << "White pure-diagonal {a,f,h} skeletons: total=" << w_skels.size()
              << " (0-cap=" << c0 << ", 1-cap=" << c1 << ", 2-cap=" << c2 << ")\n";

    // Count two-sided collision-free pure-diagonal combinations and check knight graph connectivity!
    int total_2side = 0;
    int total_2side_both_2cap = 0;
    int conn_fail_W = 0, conn_fail_B = 0;
    int conn_fail_W_other = 0, conn_fail_B_other = 0;
    for (const auto& ws : w_skels) {
        uint64_t wm = bb_sq(ws.a_sq) | bb_sq(ws.f_sq) | bb_sq(ws.h_sq);
        for (const auto& bs : w_skels) {
            uint64_t bm = bb_sq(bs.a_sq ^ 56) | bb_sq(bs.f_sq ^ 56) | bb_sq(bs.h_sq ^ 56);
            if (wm & bm) continue;
            ++total_2side;
            if (ws.total_caps == 2 && bs.total_caps == 2) ++total_2side_both_2cap;
            std::vector<int> disc;
            if (!check_knight_graph_connectivity(wm | bm, WHITE, disc)) {
                ++conn_fail_W;
                for (int s : disc) if (s != G1) ++conn_fail_W_other;
            }
            if (!check_knight_graph_connectivity(wm | bm, BLACK, disc)) {
                ++conn_fail_B;
                for (int s : disc) if (s != G8) ++conn_fail_B_other;
            }
        }
    }
    std::cout << "Two-sided collision-free pure-diagonal skeletons: " << total_2side
              << " (both 2-cap: " << total_2side_both_2cap << ")\n";
    std::cout << "Knight-graph connectivity failures across all " << total_2side
              << " skeletons: W=" << conn_fail_W << " (non-g1: " << conn_fail_W_other
              << "), B=" << conn_fail_B << " (non-g8: " << conn_fail_B_other << ")\n";

    std::cout << "\n=== PART 1B: MACHINE-VERIFIED ESCAPE HATCH C (MIXED PUSH+CAPTURE), ZIG-ZAG =N, P3 EP, & P_TRAP REFUTATION ===\n";

    // 1. Verify ALL 8 basic mixed push+capture 1-knight cases (a2/f2/h2) in P with KQkq intact!
    // Each pair: (push then cap) vs (cap then push) reaches identical board with opposite parity!
    // (a) a2->b4: (a2-a3, a3xNb4) [b4 Dark] vs (a2xNb3, b3-b4) [b3 Light]
    verify_in_P("Mixed a2->b4",
        // S_W: a2-a3, a3xNb4 (Nb8->a6->c5->b4? wait: a6->c5 is (+2,-1), c5->b4 is invalid!
        // Let's check exact knight path b8->c6->a5->c4? No, b8(D)->a6(L)->c5(D)->... wait b4 is (2,4) Dark!
        // b8(D) -> c6(L) -> b4(D)!! Wait: c6(3,6) -> b4(2,4) is (-1,-2)! 2 moves!
        {"a2a3", "b8c6", "b1c3", "c6b4", "a3b4", "g8f6", "c3b1", "f6g8"},
        // S_B: a2xNb3 (b3 is Light: b8(D)->c6(L)->a5(D)->b3(L), 3 moves!), b3-b4
        {"b8c6", "b1c3", "c6a5", "c3b1", "a5b3", "a2b3", "g8f6", "b3b4", "f6g8"}
    );
    // (b) f2->e4: (f2-f3, f3xNe4) [e4 Light] vs (f2xNe3, e3-e4) [e3 Dark]
    // g8(L) -> f6(D) -> e4(L) (2 moves); g8(L) -> f6(D) -> g4(L) -> e3(D) (3 moves)
    verify_in_P("Mixed f2->e4",
        {"f2f3", "g8f6", "b1c3", "f6e4", "f3e4", "b8c6", "c3b1", "c6b8"},
        {"g8f6", "b1c3", "f6g4", "c3b1", "g4e3", "f2e3", "b8c6", "e3e4", "c6b8"}
    );
    // (c) f2->g4: (f2-f3, f3xNg4) [g4 Light] vs (f2xNg3, g3-g4) [g3 Dark]
    // g8(L)->f6(D)->g4(L) (2 moves); g8(L)->h6(D)->f5(L)->g3(D) (3 moves)
    verify_in_P("Mixed f2->g4",
        {"f2f3", "g8f6", "b1c3", "f6g4", "f3g4", "b8c6", "c3b1", "c6b8"},
        {"g8h6", "b1c3", "h6f5", "c3b1", "f5g3", "f2g3", "b8c6", "g3g4", "c6b8"}
    );
    // (d) h2->g4: (h2-h3, h3xNg4) [g4 Light] vs (h2xNg3, g3-g4) [g3 Dark]
    verify_in_P("Mixed h2->g4",
        {"h2h3", "g8f6", "b1c3", "f6g4", "h3g4", "b8c6", "c3b1", "c6b8"},
        {"g8h6", "b1c3", "h6f5", "c3b1", "f5g3", "h2g3", "b8c6", "g3g4", "c6b8"}
    );
    // (e) Collision case (2 knights killed on g3 + g4 by f2 & h2):
    // S_W: h2xNg3 (D), f2-f3, f3xNg4 (L) -> doubled g3, g4 pawns! (7 W, 6 B -> stm=B)
    // S_B: f2xNg3 (D), g3-g4, h2xNg3 (D) -> EXACT same doubled g3, g4 pawns, KQkq, stm=B! (7 B, 7 W -> stm=B)
    // Black N1: g8(L)->h6(D)->f5(L)->g3(D) [3]; Black N2: b8(D)->c6(L)->d4(D)->f5(L)->g3(D) [4]; total B=7
    // White: c3,b1,f2g3,g3g4,c3,b1,h2g3 = 7!
    verify_in_P("Mixed Collision h2xg3 + f2-f3xg4 (Identity Swap!)",
        {"b1c3", "g8h6", "c3b1", "h6f5", "b1c3", "f5g3", "h2g3", "b8c6", "f2f3", "c6e5",
         "c3b1", "e5g4", "f3g4"},
        {"g8h6", "b1c3", "h6f5", "c3b1", "f5g3", "f2g3", "b8c6", "g3g4", "c6d4", "b1c3",
         "d4f5", "c3b1", "f5g3", "h2g3"}
    );

    // 2. Verify CONOR'S ZIG-ZAG UNDERPROMOTION =N CASES:
    // (a) f2xe3xf4-f5-f6-f7+-f8=N (Note: f6-f7+ checks Ke8! So Qd8 must be cleared first so Ke8-d8 answers f7+; KQ intact!)
    // White Ng1 kills Bf8 (g1-f3-e5-g6-xf8) AND Qd8 (f8-e6? no, e6-d8! f8->g6->e5->c6->xd8->e6, f7xe6)!
    // Let's trace: g1->f3->e5->g6->xf8->e6(wait e6->d8 is (-1,+2)! YES!! f8->e6->xd8->c6->e5->... Wait:
    // f8(6,8) -> e6(5,6) -> d8(4,8) -> e6(5,6), f7xe6! That kills BOTH Bf8 AND Qd8 AND dies on e6 in 7 moves!
    // Check: g1(D)->f3(L)->e5(D)->g6(L)->xf8(D)->e6(L)->xd8(D)->e6(L) [7 moves! Zero checks to e8!])
    // Let's verify exact counts:
    // S_W: Ng1 (7) + f2xe3, e3xf4, f4-f5, f5-f6, f6-f7+, f7-f8=N (6) + Nb1 bounces (2) = 15 W, 14 B -> stm=B!
    // S_B: Ng1 (7) + f2xe3, e3-e4, e4xf5, f5-f6, f6-f7+, f7-f8=N (6) + Nb1 bounces (2) = 15 W, 15 B -> stm=B!
    verify_in_P("Conor Zig-Zag f2xe3xf4-f5-f6-f7+-f8=N (Qd8+Bf8 cleared, Ke8-d8, KQ intact!)",
        // S_W (15 W, 14 B -> stm=B):
        {"g1f3", "g8f6", "f3e5", "f6g4", "e5g6", "g4e3", "f2e3", "b8c6",
         "g6f8", "c6e5", "f8e6", "e5g6", "e6d8", "g6f4", "d8e6", "f7e6",
         "e3f4", "a7a6", "f4f5", "h7h6", "f5f6", "e6e5", "f6f7", "e8d8",
         "f7f8n"},
        // S_B (13 B, 13 W -> stm=B! Check: S_W has 25 plies = 13 W, 12 B -> stm=B!):
        // Wait: S_W had 13 W, 12 B! Let's give S_B 13 B, 13 W (26 plies -> stm=B!):
        // Black N1: g8->f6->g4->e3 (3); Black N2: b8->c6->d4->b5->d4->f5 (5); fxe6, a6, h6, e5, Kd8 (5) -> total 13 B!
        // White Ng1: f3, e5, g6, xf8, e6, xd8, e6 (7); f2xe3, e3-e4, e4xf5, f5-f6, f6-f7+, f7-f8=N (6) -> total 13 W!
        {"g8f6", "g1f3", "f6g4", "f3e5", "g4e3", "f2e3", "b8c6", "e5g6",
         "c6d4", "g6f8", "d4b5", "f8e6", "b5d4", "e6d8", "d4f5", "d8e6",
         "f7e6", "e3e4", "a7a6", "e4f5", "h7h6", "f5f6", "e6e5", "f6f7",
         "e8d8", "f7f8n"},
        CR_WK | CR_WQ
    );

    // (b) a2xNb3 -> b3xNa4 -> a4-a5-a6-a7-a8=N (with a7xNb6, Nxa8; KQk intact!)
    // S_W: Black N1 dies on b3 (L), Black N2 dies on a4 (L)
    // S_B: Black N1 dies on b3 (L), Black N2 dies on a5 (D) via b3-b4, b4xNa5!
    // White Ng1 kills Ra8 on a8 (g1->f3->d4->c6->a7? a7 occ! g1->f3->e5->c6->a7 occ! Wait: how does White N reach a8?
    // b6 attacks a8! g1(D)->f3(L)->d4(D)->c6(L)->b8? b8 occ until nb8 leaves! Better: g1->f3->d4->b5->c7? no, d4->c6->b8->... wait: b6(D) -> a8(L)!
    // Check: g1(D)->f3(L)->e5(D)->c6(L)->b8? No: f3(L)->d4(D)->c6(L)? c6 does NOT attack a8! ONLY b6 and c7 attack a8!
    // So Ng1 goes g1(D)->f3(L)->d4(D)->b5(L)? no d4->b5 is (-2,+1)! b5(2,5) -> c7/a7/d6/d4/c3/a3.
    // To reach b6(2,6): d5(4,5)->b6(2,6) YES! g1(D)->f3(L)->d4(D)->c6? no: g1(D)->f3(L)->e5(D)->d7(occ), g1->h3->f4->d5->b6!
    // Check g1->h3(L)->f4(D)->d5(L)->b6(D)->xa8(L)->b6(D), then a7xb6!
    // YES! 6 moves for Ng1 to kill Ra8 and die on b6!
    // Check Black N1 to b3 (L): b8(D)->c6(L)->a5(D)->b3(L) (3 moves)
    // Check Black N2 to a4 (L) [S_W]: g8(L)->f6(D)->d5(L)? d5 used earlier -> g8(L)->f6(D)->e4(L)->c5(D)->a4(L) (4 moves)
    // Check Black N2 to a5 (D) [S_B]: g8(L)->f6(D)->d7(occ)/e4(L)->c5(D)... a5 is Dark! g8(L)->f6(D)->d5(L)? -> c3? No: f6->e4(L)->c5(D)? Wait: c5(3,5) -> a5 not knight!
    // Neighbors of a5(1,5): b7, c6, c4, b3. So g8(L)->f6(D)->d5(L)->c3(D)? No: g8(L)->f6(D)->e4(L)->c3(D)->b5? No, g8(L)->f6(D)->d5(L)->b4(D)? No, d5(4,5)->c3(3,3) is (-1,-2); c3(3,3)->a4(1,4);
    // To reach c6(L): g8(L)->f6(D)->e8? no: g8(L)->h6(D)->f5(L)->d6(D)? no d6 checks! f5(L)->e3(D)->c4(L)->a5(D)!!
    // Check: g8(7,8)->h6(8,6)->f5(6,5)->e3(5,3)->c4(3,4)->a5(1,5) (5 moves, zero checks!).
    verify_in_P("Conor Zig-Zag a2xb3xa4-a5-a6-a7-a8=N (KQk intact!)",
        // S_W: 16 W, 15 B -> stm=B
        {"g1h3", "b8c6", "h3f4", "c6a5", "f4d5", "a5b3", "a2b3", "g8f6",
         "d5b6", "f6e4", "b6a8", "e4c5", "a8b6", "a7b6", "b1c3", "c5a4",
         "b3a4", "h7h6", "a4a5", "f7f6", "a5a6", "b6b5", "a6a7", "b5b4",
         "c3b1", "b4b3", "a7a8n"},
        // S_B: 16 B, 16 W -> stm=B (exact same board, KQk, b3-b4 & b4xNa5!)
        // Wait: in S_W we did 14 W, 13 B? Count S_W: 27 plies = 14 W, 13 B!
        // Let's check S_B with b3-b4, b4xNa5 (14 B, 14 W = 28 plies):
        // B1: Nc6, W1: Nh3, B2: Na5, W2: Nf4, B3: Nb3, W3: axb3, B4: Nh6, W4: Nd5,
        // B5: Nf5, W5: Nb6, B6: Ne3, W6: Nxa8, B7: Nc4, W7: Nb6, B8: axb6, W8: b4,
        // B9: Na5, W9: bxa5, B10: h6, W10: a6, B11: f6, W11: a7, B12: b5, W12: Nc3,
        // B13: b4, W13: Nb1, B14: b3, W14: a8=N! (Check: 28 plies = 14 B, 14 W -> stm=B!)
        // Wait: on W8: b4, is b4 empty? Yes, Black's b6 pawn hasn't moved yet! Then W9: bxa5 vacates b4 BEFORE B13: b4!
        {"b8c6", "g1h3", "c6a5", "h3f4", "a5b3", "a2b3", "g8h6", "f4d5",
         "h6f5", "d5b6", "f5e3", "b6a8", "e3c4", "a8b6", "a7b6", "b3b4",
         "c4a5", "b4a5", "h7h6", "a5a6", "f7f6", "a6a7", "b6b5", "b1c3",
         "b5b4", "c3b1", "b4b3", "a7a8n"},
        CR_WK | CR_WQ | CR_BK
    );

    // (c) h2xNg3 -> g3xNh4 -> h4-h5-h6-h7-h8=N (with h7xNg6, Nxh8; KQq intact!)
    // White Nb1 kills Rh8 via b1(L)->c3(D)->e4(L)->f6(D)? checks! Use b1->c3->d5->f6? checks!
    // Use b1(L)->c3(D)->e4(L)->g5(D)->h7(occ), g5(D)->f7(occ), g5->e6(L)->g7(occ), e4(L)->f2(occ),
    // Need g6(L) -> h8(D)! Path to g6(L): b1(L)->c3(D)->e4(L)->f6(chk), b1(L)->c3(D)->d5(L)->e7(occ),
    // e4(L)->g3(D)->h5(L)->g7(occ), e4(L)->f6(chk), c3(D)->e4(L)->g5(D)->h3(L)->f4(D)->e6(L)->g5(D)...
    // Wait: neighbors of g6(7,6): e7, e5, f4, h4, f8, h8!
    // Path to f4(D): b1(L)->c3(D)? no, b1(L)->c3(D)->d5(L)->f4(D)->g6(L)->xh8(D)->g6(L), h7xg6!
    // Check: b1(2,1)->c3(3,3)->d5(4,5)->f4(6,4)->g6(7,6)->h8(8,8)->g6(7,6)! ZERO checks!
    // Black N1 to g3(D): g8(L)->h6(D)->f5(L)->g3(D) (3 moves)
    // Black N2 to h4(D) [S_W]: b8(D)->c6(L)->e5(D)->f3(L)? f3 checks Ke1! Use c6(L)->d4(D)->f5(L)->h4(D) (4 moves)!
    // Black N2 to h5(L) [S_B]: b8(D)->c6(L)->e5(D)->g4(L)->f6(D)->h5(L) (5 moves)!
    verify_in_P("Conor Zig-Zag h2xg3xh4-h5-h6-h7-h8=N (KQq intact!)",
        {"b1c3", "g8h6", "c3d5", "h6f5", "d5f4", "f5g3", "h2g3", "b8c6",
         "f4g6", "c6d4", "g6h8", "d4f5", "h8g6", "h7g6", "g1f3", "f5h4",
         "g3h4", "a7a6", "h4h5", "f7f6", "h5h6", "g6g5", "h6h7", "g5g4",
         "f3g1", "g4g3", "h7h8n"},
        {"g8h6", "b1c3", "h6f5", "c3d5", "f5g3", "h2g3", "b8c6", "d5f4",
         "c6e5", "f4g6", "e5g4", "g6h8", "g4f6", "h8g6", "h7g6", "g3g4",
         "f6h5", "g4h5", "a7a6", "h5h6", "f7f6", "h6h7", "g6g5", "g1f3",
         "g5g4", "f3g1", "g4g3", "h7h8n"},
        CR_WK | CR_WQ | CR_BQ
    );

    // 3. Verify m10 Lemma P3 (E6 + Immediate-EP Sub-Corridor):
    // (a) f7xNg6, g6-g5-g4, h2-h4, g4xh3 e.p. (KQkq intact!)
    verify_in_P("m10 Lemma P3(a): f7xg6-g5-g4, h2-h4, gxh3 e.p. (KQkq)",
        {"g1f3", "g8f6", "f3e5", "f6g8", "e5g6", "f7g6", "b1c3", "g6g5",
         "c3b1", "g5g4", "h2h4", "g4h3"},
        {"f7f6", "g1f3", "g8h6", "f3g5", "f6g5", "b1c3", "h6g8", "c3b1",
         "g5g4", "h2h4", "g4h3"}
    );
    // (b) h7xNg6, g6-g5-g4, h2-h4, g4xh3 e.p. (KQkq)
    verify_in_P("m10 Lemma P3(b): h7xg6-g5-g4, h2-h4, gxh3 e.p. (KQkq)",
        {"g1f3", "g8f6", "f3e5", "f6g8", "e5g6", "h7g6", "b1c3", "g6g5",
         "c3b1", "g5g4", "h2h4", "g4h3"},
        {"h7h6", "g1f3", "g8f6", "f3g5", "h6g5", "b1c3", "f6g8", "c3b1",
         "g5g4", "h2h4", "g4h3"}
    );
    // (c) Clash #1 + Immediate EP: a2xb3xc4, f7xe6xd5xc4, b2-b4, c4xb3 e.p. (KQkq!)
    // Fixes subtle collision in m04 Thm 7(3) via Escape Hatch B (b2-b3 + Bc1 3-cycle, b3xc4, a2xb3, d5xc4, c4xb3)!
    // S_W: W moves: b1c3, c3d5, g1f3, a2b3, f3g5, g5e6, b3c4, b2b4 = 8 W;
    //      B moves: b8c6, c6a5, a5b3, g8h6, h6f5, f5e3, e3c4, f7e6, e6d5, d5c4, c4b3 = 11 B?
    // Wait: let's match White & Black counts cleanly! White only has 2 knights (2+3=5 moves) + 3 pawn moves = 8 W;
    // Black has 2 knights (3+4=7 moves) + 4 pawn moves = 11 B -> White adds 3? No, 2*k extra knight bounces!
    // Wait: 8 W vs 11 B -> difference is 3 (ODD!). White knights can add +2,+4 -> 8+4=12 W, Black adds +1? No, +0/+2!
    // Wait: White moves (5+3=8 EVEN), Black moves (7+4=11 ODD)! So at stm=W (after c4xb3 e.p.),
    // S_W requires W == B (SAME parity!), WAIT A SECOND!!
    // CHECK THE PARITY OF `Clash #1 + b2-b4, c4xb3 e.p.`!!
    // White: Nb1(L)->d5(L) [EVEN], Ng1(D)->e6(L) [ODD] -> W_N = ODD! Plus a2xb3, b3xc4, b2-b4 = 3 (ODD) -> W_tot = EVEN!
    // Black: nb8(D)->b3(L) [ODD], ng8(L)->c4(L) [EVEN] -> B_N = ODD! Plus f7xe6, e6xd5, d5xc4, c4xb3 = 4 (EVEN) -> B_tot = ODD!
    // SO `Clash #1 + b2-b4, c4xb3 e.p.` (ending with stm=W) HAS W_tot=EVEN, B_tot=ODD -> B = W + 1 -> THAT'S REACHED FROM S_B!
    // And from S_W, `b2-b3` + Bc1 3-cycle flips W_tot to ODD, matching W == B -> REACHED FROM S_W!
    // Let's verify BOTH S_W (via Escape Hatch B + Bc1 3-cycle) and S_B (via direct Clash #1 + EP)!
    verify_in_P("Clash #1 + b2-b4, c4xb3 e.p. (Fixes m04 Thm 7(3) via Escape Hatch B!)",
        // From S_W (stm=W -> ends at stm=W, 14 W, 14 B):
        // W1: b2b3, B1: Nc6, W2: Bb2, B2: Na5, W3: Ba3, B3: Nb3, W4: Bc1 [Bc1 3-cycle done! Wait: b3 occupied by b2, so Nb3 can't land on b3!
        // Use Nf6-g8 shuttle during Bc1 3-cycle, then send N1 to c4 (b3xc4), then N2 to b3 (a2xb3)!]:
        // W1: b3, B1: Nf6, W2: Bb2, B2: Ng8, W3: Ba3, B3: Nf6, W4: Bc1, B4: Ng8,
        // W5: Nc3, B5: Nh6, W6: Nd5, B6: Nf5, W7: Nf3, B7: Ne3, W8: Ng5, B8: Nc4,
        // W9: bxc4, B9: Nc6, W10: Ne6, B10: fxe6, W11: (wait W has 0 knights left if d5 dies -> keep Nb1 alive for 2 bounces!)
        // Wait: after B10: fxe6, White still has Nb1 on d5 and a2 on a2!
        // Let's keep Nb1 hopping until nb8 reaches b3:
        // B9: Nc6, W10: Nf3? already on g5! Let's send Nb1 to d5 AFTER a2xb3!
        // Clean trace (14 W, 14 B -> stm=W):
        // 1. b3 Nf6  2. Bb2 Ng8  3. Ba3 Nf6  4. Bc1 Ng8
        // 5. Nf3 Nh6 6. Ng5 Nf5  7. Ne6 fxe6 8. Nc3 Ne3
        // 9. Na4 Nc4 10. bxc4 Nc6 11. Nc3 Na5 12. Nd5 Nb3
        // 13. axb3 exd5 14. (wait White needs 1 more move? No, after 13... exd5 it's WTM! We need dxc4 & cxb3 too!)
        // Wait: after 13... exd5 (13 B), White has ZERO knights and only pawns! White CANNOT make 2 moves while Black plays dxc4, cxb3!
        // Oh! Just let Black play dxc4 BEFORE 13... Nb3, OR play 12... exd5 BEFORE 13. axb3:
        // 1. b3 Nf6  2. Bb2 Ng8  3. Ba3 Nf6  4. Bc1 Ng8
        // 5. Nf3 Nh6 6. Ng5 Nf5  7. Ne6 fxe6 8. Nc3 Ne3
        // 9. Nd5 Nc4 10. bxc4 exd5 [White has 0 knights, wait! We need a2xb3 still!]
        // So keep ONE White knight alive on b1/c3 until Black finishes exd5, dxc4, wait: Black needs White's knight on d5 to play exd5!
        // So kill White N2 (on d5) LAST among White knights, AFTER a2xb3!
        // Check:
        // 1. b3 Nf6  2. Bb2 Ng8  3. Ba3 Nf6  4. Bc1 Ng8
        // 5. Nf3 Nh6 6. Ng5 Nf5  7. Ne6 fxe6 8. Nc3 Ne3
        // 9. Nb1 Nc4 10. bxc4 Nc6 11. Nc3 Na5 12. Nd5 Nb3
        // 13. axb3 [Now a2 is on b3, b2 is on c4, White has Nd5, Black has e6!]
        // Wait: after 13. axb3, Black plays 13... exd5, then White STILL needs a move before 14... dxc4 and 15... cxb3!
        // AHA! Who moves for White on moves 14 and 15?! **Bc1!! Bc1 IS FREE ON c1-b2-a3!!**
        // Look at that: 14. Bb2 dxc4 15. Bc1 cxb3!!
        // ZERO extra pawns touched, KQkq 100% INTACT, Bc1 goes c1->b2->c1 (EVEN)!
        // Wait: check if a2 is on b3 when Bc1 goes to b2: YES! b2 is EMPTY! c1->b2->c1 doesn't touch b3!
        {"b2b3", "g8f6", "c1b2", "f6g8", "b2a3", "g8f6", "a3c1", "f6g8",
         "g1f3", "g8h6", "f3g5", "h6f5", "g5e6", "f7e6", "b1c3", "f5e3",
         "c3b1", "e3c4", "b3c4", "b8c6", "b1c3", "c6a5", "c3d5", "a5b3",
         "a2b3", "e6d5", "c1b2", "d5c4", "b2c1", "c4b3"},
        // From S_B (direct Clash #1 + b2-b4, c4xb3 e.p.! 12 B, 11 W -> stm=W):
        // B1: Nc6, W1: Nf3, B2: Na5, W2: Ng5, B3: Nb3, W3: axb3, B4: Nh6, W4: Ne6,
        // B5: fxe6, W5: Nc3, B6: Nf5, W6: Nb1, B7: Ne3, W7: Nc3, B8: Nc4, W8: bxc4,
        // B9: (wait we need Nd5 for exd5!)
        // B1: Nc6, W1: Nf3, B2: Na5, W2: Ng5, B3: Nb3, W3: axb3, B4: Nh6, W4: Ne6,
        // B5: fxe6, W5: Nc3, B6: Nf5, W6: Nd5, B7: Ne3, W7: (wait Nd5 can wait? No, if exd5 happens before Ne3->c4,
        // then c4 is empty! Wait: we want b3xc4 BEFORE exd5, d5xc4! So Nd5 bounces Nd5-c3-d5 while Black does Ne3-c4!)
        // Let's trace cleanly (12 B, 11 W -> stm=W):
        // B1: Nc6, W1: Nc3, B2: Na5, W2: Nb1, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Nf3, B5: Nf5, W5: Ng5, B6: Ne3, W6: Ne6,
        // B7: fxe6, W7: Nc3, B8: Nc4, W8: bxc4, B9: (wait now Black needs exd5 -> White plays Nd5 first!)
        // Reorder W7/W8:
        // B1: Nc6, W1: Nc3, B2: Na5, W2: Nd5, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Nf3, B5: Nf5, W5: Ng5, B6: Ne3, W6: Ne6,
        // B7: fxe6, W7: Nb4? no d5->c3->d5!
        // B1: Nc6, W1: Nf3, B2: Na5, W2: Ng5, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Ne6, B5: fxe6, W5: Nc3, B6: Nf5, W6: Nb1,
        // B7: Ne3, W7: Nc3, B8: Nc4, W8: bxc4, B9: (Black has 0 moves except exd5, so White MUST have N on d5 by W8!)
        // Easy! Put Nb1 on d5 on W6, wait: on W8 White plays bxc4, so Nd5 is ALREADY on d5!
        // Trace:
        // B1: Nc6, W1: Nf3, B2: Na5, W2: Ng5, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Ne6, B5: fxe6, W5: Nc3, B6: Nf5, W6: Nd5,
        // B7: Ne3, W7: Nf4? No, keep Nd5 on d5? White must make a move W7! Play W4: Nc3, W5: Nd5?
        // Count W moves needed BEFORE B9: exd5:
        // Ng1: f3, g5, e6 (3); a2xb3 (1); Nb1: c3, d5 (2); b3xc4 (1) -> total 7 W moves!
        // Count B moves BEFORE B9: exd5:
        // nb8: c6, a5, b3 (3); ng8: h6, f5, e3, c4 (4); fxe6 (1) -> total 8 B moves!
        // 8 B moves and 7 W moves -> PERFECT!! B8 is Nc4, W8 is bxc4, B9 is exd5, W9 is (no W move before d5xc4? Wait: W9 is b2-b4? No, d5xc4 must happen BEFORE b2-b4, c4xb3 e.p.!!).
        // WAIT A SECOND! After B9: exd5, White only has `b2-b4`? No! `b2-b4` CANNOT happen before `d5xc4`!
        // So after `exd5`, White STILL needs a move to wait while Black plays `d5xc4`, and THEN White plays `b2-b4`, and Black plays `c4xb3 e.p.`!
        // Wait: HOW CAN WHITE WAIT AFTER `exd5` IF ALL WHITE KNIGHTS ARE DEAD AND ALL OTHER PAWNS ARE HOME?!
        // **OH!! STOP AND LOOK!!**
        // In `Clash #1 + b2-b4, c4xb3 e.p.`, at the moment `d5` captures `c4`, ALL 4 KNIGHTS ARE ALREADY DEAD (`exd5` killed the last White knight!)!
        // So after `exd5` (stm=W), White MUST make a move! Can White play `b2-b4` BEFORE `d5xc4`? YES!! `b2-b4` leaves `b4` empty? NO, `b4` is White's pawn, then Black plays `d5xc4` (now `ep` EXPIRED!), so Black CANNOT play `c4xb3 e.p.`!!
        // SO WHITE MUST HAVE A WAITING MOVE AFTER `exd5` — meaning `h2-h3` or `f2-f3` (or `Nb1` wasn't the one killed on `d5`? No, BOTH White knights died on `e6, d5`!).
        // Adding `h2-h3` (1 White move) + `h7-h6` (1 Black move) — OR `Ra1-b1-a1` (loses `Q`) — wait: without `h2-h3`, IS `Clash #1 + b2-b4, c4xb3 e.p.` (with ALL OTHER 13 PAWNS UNMOVED AND `KQkq`) EVEN REACHABLE FROM *EITHER* $S_W$ OR $S_B$?!
        // CHECK THAT!
        // After `f7xe6` (kills W N1) and `e6xd5` (kills W N2), BOTH White knights are DEAD!
        // And `b2-b4` MUST be played IMMEDIATELY BEFORE `c4xb3 e.p.`, which MUST be AFTER `d5xc4`, which MUST be AFTER `e6xd5`!
        // Wait: after `e6xd5` (`stm = W`), what legal move can White play WITHOUT moving `f2, h2`, inner pawns, or `KQkq`?!
        // **`b3xc4`!!**
        // WHOA!! `e6xd5` happens BEFORE `b3xc4`, then White plays **`b3xc4`** (killing Black N2 on `c4`!), then Black plays **`d5xc4`** (killing `a2` pawn on `c4`!), then White plays **`b2-b4`**, then Black plays **`c4xb3 e.p.`**!!
        // OH!! WHAT A GENIUS MOVE ORDER!!
        // Trace it:
        // B1: Nc6, W1: Nf3, B2: Na5, W2: Ng5, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Ne6, B5: fxe6, W5: Nc3, B6: Nf5, W6: Nd5,
        // B7: Ne3, W7: (wait: need B8: Nc4 and B7: exd5! So put W6: Nd5 BEFORE B7: exd5!)
        // B1: Nc6, W1: Nf3, B2: Na5, W2: Ng5, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Nc3, B5: Nf5, W5: Ne6, B6: fxe6, W6: Nd5,
        // B7: Ne3, W7: (Wait: ng8 needs 4 moves h6,f5,e3,c4; nb8 needs 3 moves c6,a5,b3; total 7 knight moves + fxe6 + exd5 = 9 B moves before W plays bxc4!)
        // Wait: White only has 6 knight+pawn moves before bxc4 (`Nf3,Ng5,Ne6,Nc3,Nd5,axb3`)! So White adds 2 knight bounces (`Nc3-b1-c3`), making 8 W moves!
        // B1: Nc6, W1: Nc3, B2: Na5, W2: Nb1, B3: Nb3, W3: axb3,
        // B4: Nh6, W4: Nf3, B5: Nf5, W5: Ng5, B6: Ne3, W6: Ne6,
        // B7: fxe6, W7: Nc3, B8: Nc4, W8: Nd5, B9: exd5, W9: bxc4,
        // B10: dxc4, W10: b4, B11: cxb3 e.p.!! (11 B, 10 W -> stm=W!! EXACT!!)
        {"b8c6", "b1c3", "c6a5", "c3b1", "a5b3", "a2b3",
         "g8h6", "g1f3", "h6f5", "f3g5", "f5e3", "g5e6",
         "f7e6", "b1c3", "e3c4", "c3d5", "e6d5", "b3c4",
         "d5c4", "b2b4", "c4b3"}
    );

    // 4. REFUTATION OF m01 THEOREM 5(4): P_trap (b2xa3, g2xh3, b7xa6, g7xh6, cr=KQkq, WTM)
    //    AND P_trap_cr0 (same + Ra1-b1, Rh1-g1, ra8-b8, rh8-g8, cr=0, WTM) ARE BOTH IN P!!
    //    (m01 missed Bc1's 5-cycle c1-b2-c3-d4-b2-c1 after b2xa3!)
    // Trace P_trap from S_W (all 4 knights killed on a3[L], h3[D], a6[D], h6[L]):
    //   Nb1(L)->a6(D) [3: b1-c3-b5? Wait: b1(L)->c3(D)->b5(L)->a6? no b5->a6 invalid! b1(L)->a3(D)? no a3 is L!
    //   b1(2,1)[L] -> c3(3,3)[D] -> b5(2,5)[L] -> c7(occ); b1->c3->d5(L)->b6(D)->a4(L)->c5(D)->a6(D)? no!
    //   a6(1,6) is Light(1+6=7)! WAIT: a1=(0,0) Dark, a6=(0,5) -> 0+5=5 ODD = LIGHT!
    //   Check squares in 0-indexed (f+r)%2:
    //   a1=(0,0) D(0), b1=(1,0) L(1), g1=(6,0) D(0)
    //   a3=(0,2) D(0)!! h3=(7,2) L(1)!!
    //   a6=(0,5) L(1)!! h6=(7,5) D(0)!!
    //   b8=(1,7) D(0), g8=(6,7) L(1).
    //   Paths:
    //   Nb1(L)->c3(D)->b5(L)->c7? no: b1(1,0)->a3(0,2)[D]->c4(2,3)[L]->b6(1,5)[D]? no (1,5) is D! -> a6 is (0,5) L!
    //   Neighbors of a6(0,5): b8(1,7), c7(2,6), c5(2,4)[D], b4(1,3)[D].
    //   So Nb1(L)->c3(D)->d5(L)->c7? no: b1(L)->a3(D)->b5(L)->d6(chk); b1(L)->c3(D)->b5(L)->d4(D)->c6(L)->b4(D)->a6(L) (6)
    //   Shorter: b1(L)->c3(D)->a4(L)->b6(D)? no: b1(L)->a3(D)->c4(L)->b6(D)? still D!
    //   Wait: b1(L) to a6(L) is EVEN (2 or 4): b1(1,0)->c3(2,2)->b5? no: b1(1,0)->a3(0,2)->c4(2,3)? wait (2,3) is L!
    //   c4(2,3)->b6? (1,5) D! Wait: a6(0,5) is L, neighbors are b4(1,3)[D] and c5(2,4)[D].
    //   So b1(1,0)[L]->c3(2,2)[D]->a4(0,3)[L]->c5(2,4)[D]->a6(0,5)[L] = 4 moves!
    //   Ng1(D)->h3(L)->g5(D)->f7(occ); g1(6,0)[D]->f3(5,2)[L]->g5(6,4)[D]->h3(7,2)[L]->f4(5,3)[D]->g6(6,5)[L]->h4(7,3)[D]?
    //   Neighbors of h6(7,5)[D]: f7(occ), f5(5,4)[L], g4(6,3)[L].
    //   So Ng1(D)->f3(L)->e5(D)->f7? no: g1(D)->h3(L)->f4(D)->g6(L)? no f4->h5(L)->g3?
    //   g1(6,0)[D]->f3(5,2)[L]->d4(3,3)[D]->f5(5,4)[L]->h6(7,5)[D] = 4 moves!
    //   Mirror for Black:
    //   nb8(0-idx 1,7)[D]->c6(2,5)[L]->a5(0,4)[D]->c4(2,3)[L]->a3(0,2)[D] = 4 moves!
    //   ng8(0-idx 6,7)[L]->f6(5,5)[D]->d5(3,4)[L]->f4(5,3)[D]->h3(7,2)[L] = 4 moves!
    //   Total from S_W: 4+4+2 = 10 W, 4+4+2 = 10 B -> stm = W!
    //   From S_B (with Bc1 5-cycle c1-b2-c3-d4-b2-c1 after b2xa3!!):
    //   5 extra White moves + 6 extra Black knight moves (3 bounces of ng8) -> 15 W, 16 B -> stm = W!
    std::vector<std::string> ptrap_W = {
        "b1c3", "b8c6", "c3a4", "c6a5", "a4c5", "a5c4", "c5a6", "b7a6",
        "g1f3", "c4a3", "b2a3", "g8f6", "f3d4", "f6d5", "d4f5", "d5f4",
        "f5h6", "g7h6", "g2h3"? "g2h3" : "g2h3" // wait: f4->h3 FIRST!
    };
    ptrap_W = {
        "b1c3", "b8c6", "c3a4", "c6a5", "a4c5", "a5c4", "c5a6", "b7a6",
        "g1f3", "c4a3", "b2a3", "g8f6", "f3d4", "f6d5", "d4f5", "d5f4",
        "f5h6", "f4h3", "g2h3", "g7h6"
    };
    // From S_B: execute b2xa3 FIRST, then Bc1 5-cycle (c1-b2-c3-d4-b2-c1) while ng8 shuttles f6<->g8!
    // Let's trace S_B (16 B, 15 W -> stm = W):
    // B1: Nc6, W1: Nc3, B2: Na5, W2: Na4, B3: Nc4, W3: Nc5, B4: Na3, W4: bxa3,
    // B5: Nf6, W5: Bb2, B6: Ng8, W6: Bc3, B7: Nf6, W7: Bd4, B8: Ng8, W8: Bb2,
    // B9: Nf6, W9: Bc1 [Bc1 5-cycle DONE! 5 W moves, 5 B moves! Now resume exact captures:]
    // B10: Nd5, W10: Na6, B11: bxa6, W11: Nf3, B12: Nf4, W12: Nd4, B13: Nh3, W13: gxh3,
    // B14: (wait: White still needs d4-f5-h6, Black only has g7xh6! Reorder so White reaches h6 BEFORE B13: Nh3!)
    // Let's do:
    // B1: Nc6, W1: Nc3, B2: Na5, W2: Na4, B3: Nc4, W3: Nc5, B4: Na3, W4: bxa3,
    // B5: Nf6, W5: Bb2, B6: Ng8, W6: Bc3, B7: Nf6, W7: Bd4, B8: Ng8, W8: Bb2,
    // B9: Nf6, W9: Bc1, B10: Ng8, W10: Na6, B11: bxa6, W11: Nf3, B12: Nf6, W12: Nd4,
    // B13: Nd5, W13: Nf5, B14: Nf4, W14: Nh6, B15: Nh3, W15: gxh3, B16: gxh6!
    // Check counts: 16 B, 15 W -> stm = W!! Exact same board, KQkq, ZERO repetitions!!
    std::vector<std::string> ptrap_B = {
        "b8c6", "b1c3", "c6a5", "c3a4", "a5c4", "a4c5", "c4a3", "b2a3",
        "g8f6", "c1b2", "f6g8", "b2c3", "g8f6", "c3d4", "f6g8", "d4b2",
        "g8f6", "b2c1", "f6g8", "c5a6", "b7a6", "g1f3", "g8f6", "f3d4",
        "f6d5", "d4f5", "d5f4", "f5h6", "f4h3", "g2h3", "g7h6"
    };
    verify_in_P("REFUTATION OF m01 Thm 5(4): P_trap (KQkq) IS IN P!", ptrap_W, ptrap_B, CR_ALL);

    // And P_trap_cr0 (append Ra1-b1, ra8-b8, Rh1-g1, rh8-g8):
    auto ptrap0_W = ptrap_W;
    auto ptrap0_B = ptrap_B;
    for (const char* m : {"a1b1", "a8b8", "h1g1", "h8g8"}) {
        ptrap0_W.push_back(m);
        ptrap0_B.push_back(m);
    }
    verify_in_P("REFUTATION OF m01 Thm 5(4): P_trap_cr0 (cr=0) IS IN P!", ptrap0_W, ptrap0_B, CR_NONE);

    std::cout << "ALL PART 1B VERIFICATIONS PASSED 100% IN clean_chess.hpp (-UNDEBUG)!\n";

    // Run Part 1C: 64-square knight trapping audit
    audit_knight_trapping_squares(w_skels);

    return 0;
}

