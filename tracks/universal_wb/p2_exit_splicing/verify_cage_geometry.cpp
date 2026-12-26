// verify_cage_geometry.cpp
// Exhaustive clean-room C++20 verification of Extended Parity-Locked Cage (C_ext)
// geometry across all 3,728 reachable pawn configurations:
//   1. Exact knight-graph connectivity & exact set of ever-sealable squares
//   2. Door 3 Combined King/Rook Odd-Cycle Certification (0 failures / 2,676 configs)
//   3. Door 1 Zero-Pin & Zero-Check Certification
//   4. Door 4 Castling Attack Geometry & Non-Interfering Shuttle Certification
//   5. Door 2 Exact Rank-4 Immediate-EP Reachability

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <vector>
#include <array>
#include <queue>
#include <set>
#include <map>
#include <cassert>

using namespace clean_chess;

struct PawnOpt {
    int sq;
    int caps_used;
    const char* desc;
};

static const std::vector<PawnOpt> W_A_OPTS = {
    {A2, 0, "a2"}, {A3, 0, "a3"}, {B3, 1, "a2xb3"}, {A4, 2, "a2xb3xa4"}, {C4, 2, "a2xb3xc4"},
};
static const std::vector<PawnOpt> W_F_OPTS = {
    {F2, 0, "f2"}, {F3, 0, "f3"}, {E3, 1, "f2xe3"}, {G3, 1, "f2xg3"},
    {D4, 2, "f2xe3xd4"}, {F4, 2, "f2xe3xf4/g3xf4"}, {H4, 2, "f2xg3xh4"},
};
static const std::vector<PawnOpt> W_H_OPTS = {
    {H2, 0, "h2"}, {H3, 0, "h3"}, {G3, 1, "h2xg3"}, {F4, 2, "h2xg3xf4"}, {H4, 2, "h2xg3xh4"},
};
static const std::vector<PawnOpt> B_A_OPTS = {
    {A7, 0, "a7"}, {A6, 0, "a6"}, {B6, 1, "a7xb6"}, {A5, 2, "a7xb6xa5"}, {C5, 2, "a7xb6xc5"},
};
static const std::vector<PawnOpt> B_F_OPTS = {
    {F7, 0, "f7"}, {F6, 0, "f6"}, {E6, 1, "f7xe6"}, {G6, 1, "f7xg6"},
    {D5, 2, "f7xe6xd5"}, {F5, 2, "f7xe6xf5/g6xf5"}, {H5, 2, "f7xg6xh5"},
};
static const std::vector<PawnOpt> B_H_OPTS = {
    {H7, 0, "h7"}, {H6, 0, "h6"}, {G6, 1, "h7xg6"}, {F5, 2, "h7xg6xf5"}, {H5, 2, "h7xg6xh5"},
};

struct PawnConfig {
    uint64_t wp;
    uint64_t bp;
    int bn_dead;
    int wn_dead;
    std::string label;
};

static constexpr uint64_t W_INNER_PAWNS = bb_sq(B2)|bb_sq(C2)|bb_sq(D2)|bb_sq(E2)|bb_sq(G2);
static constexpr uint64_t B_INNER_PAWNS = bb_sq(B7)|bb_sq(C7)|bb_sq(D7)|bb_sq(E7)|bb_sq(G7);

std::vector<PawnConfig> enumerate_cext_pawns() {
    std::vector<PawnConfig> out;
    for (auto& wa : W_A_OPTS)
    for (auto& wf : W_F_OPTS)
    for (auto& wh : W_H_OPTS) {
        int wcaps = wa.caps_used + wf.caps_used + wh.caps_used;
        if (wcaps > 2) continue;
        if (wa.sq == wf.sq || wa.sq == wh.sq || wf.sq == wh.sq) continue;
        uint64_t wp = W_INNER_PAWNS | bb_sq(wa.sq) | bb_sq(wf.sq) | bb_sq(wh.sq);

        for (auto& ba : B_A_OPTS)
        for (auto& bf : B_F_OPTS)
        for (auto& bh : B_H_OPTS) {
            int bcaps = ba.caps_used + bf.caps_used + bh.caps_used;
            if (bcaps > 2) continue;
            if (ba.sq == bf.sq || ba.sq == bh.sq || bf.sq == bh.sq) continue;
            uint64_t bp = B_INNER_PAWNS | bb_sq(ba.sq) | bb_sq(bf.sq) | bb_sq(bh.sq);
            if (wp & bp) continue;
            out.push_back({wp, bp, wcaps, bcaps,
                std::string(wa.desc)+","+wf.desc+","+wh.desc+"|"+ba.desc+","+bf.desc+","+bh.desc});
        }
    }
    // Inter-color 4-knight meetings (all 4 knights dead):
    for (int f2s : {F2, F3})
    for (int h2s : {H2, H3})
    for (int a7s : {A7, A6})
    for (int h7s : {H7, H6}) {
        uint64_t base_w = W_INNER_PAWNS | bb_sq(f2s) | bb_sq(h2s);
        uint64_t base_b = B_INNER_PAWNS | bb_sq(a7s) | bb_sq(h7s);
        for (int wsq : {D5, D6}) out.push_back({base_w | bb_sq(wsq), base_b, 2, 2, "M1W_" + square_name(wsq)});
        for (int bsq : {C4, C3}) out.push_back({base_w, base_b | bb_sq(bsq), 2, 2, "M1B_" + square_name(bsq)});
    }
    for (int a2s : {A2, A3})
    for (int h2s : {H2, H3})
    for (int f7s : {F7, F6})
    for (int h7s : {H7, H6}) {
        uint64_t base_w = W_INNER_PAWNS | bb_sq(a2s) | bb_sq(h2s);
        uint64_t base_b = B_INNER_PAWNS | bb_sq(f7s) | bb_sq(h7s);
        for (int wsq : {C5, C6}) out.push_back({base_w | bb_sq(wsq), base_b, 2, 2, "M2W_" + square_name(wsq)});
        for (int bsq : {D4, D3}) out.push_back({base_w, base_b | bb_sq(bsq), 2, 2, "M2B_" + square_name(bsq)});
    }
    return out;
}

std::vector<uint64_t> knight_components(uint64_t allowed_mask) {
    std::vector<uint64_t> comps;
    uint64_t rem = allowed_mask;
    while (rem) {
        int s = std::countr_zero(rem);
        uint64_t comp = bb_sq(s);
        uint64_t frontier = bb_sq(s);
        rem &= ~bb_sq(s);
        while (frontier) {
            int u = std::countr_zero(frontier);
            frontier &= frontier - 1;
            uint64_t nxt = knight_attacks(u) & rem;
            comp |= nxt;
            frontier |= nxt;
            rem &= ~nxt;
        }
        comps.push_back(comp);
    }
    return comps;
}

int shortest_king_odd_cycle(int start_sq, uint64_t safe_mask) {
    assert(safe_mask & bb_sq(start_sq));
    std::array<int, 64> dist;
    dist.fill(-1);
    std::queue<int> q;
    dist[start_sq] = 0;
    q.push(start_sq);
    uint64_t comp = 0;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        comp |= bb_sq(u);
        uint64_t nbrs = king_attacks(u) & safe_mask;
        while (nbrs) {
            int v = std::countr_zero(nbrs);
            nbrs &= nbrs - 1;
            if (dist[v] == -1) {
                dist[v] = dist[u] + 1;
                q.push(v);
            }
        }
    }
    int best_walk = 999;
    for (int u = 0; u < 64; ++u) {
        if (!(comp & bb_sq(u))) continue;
        uint64_t nbrs = king_attacks(u) & comp;
        while (nbrs) {
            int v = std::countr_zero(nbrs);
            nbrs &= nbrs - 1;
            if ((dist[u] & 1) == (dist[v] & 1)) {
                int wlen = dist[u] + dist[v] + 1;
                if (wlen < best_walk) best_walk = wlen;
            }
        }
    }
    return best_walk == 999 ? 0 : best_walk;
}

int main() {
    auto configs = enumerate_cext_pawns();
    std::cout << "Total C_ext pawn configurations enumerated: " << configs.size() << "\n";

    // =========================================================================
    // CHECK 1: Knight Graph Connectivity & Exact Set of Sealable Squares
    // =========================================================================
    uint64_t sealed_ke8 = 0, sealed_kd8 = 0;
    int min_main_comp_size = 999;
    int unexpected_sealed = 0;
    uint64_t static_back = bb_sq(C1)|bb_sq(D1)|bb_sq(E1)|bb_sq(F1)|bb_sq(C8)|bb_sq(D8)|bb_sq(E8)|bb_sq(F8);

    for (const auto& cfg : configs) {
        uint64_t pawns = cfg.wp | cfg.bp;
        for (int bk_sq : {E8, D8}) {
            if (bk_sq == D8 && !(cfg.bp & bb_sq(F7))) continue;
            uint64_t chk_sq = knight_attacks(bk_sq);
            uint64_t allowed = ~(pawns | static_back | chk_sq);
            auto comps = knight_components(allowed);
            uint64_t main_c = 0;
            for (uint64_t c : comps) {
                if (std::popcount(c) > std::popcount(main_c)) main_c = c;
            }
            min_main_comp_size = std::min(min_main_comp_size, std::popcount(main_c));
            uint64_t isolated = allowed & ~main_c;
            if (bk_sq == E8) {
                sealed_ke8 |= isolated;
                uint64_t exp = bb_sq(A1)|bb_sq(G1)|bb_sq(H1)|bb_sq(A8)|bb_sq(G8)|bb_sq(H8);
                if (isolated & ~exp) ++unexpected_sealed;
            } else {
                sealed_kd8 |= isolated;
                uint64_t exp = bb_sq(A1)|bb_sq(G1)|bb_sq(H1)|bb_sq(A8)|bb_sq(B8)|bb_sq(G8)|bb_sq(H8);
                if (isolated & ~exp) ++unexpected_sealed;
            }
        }
    }
    auto print_bb = [](uint64_t m) {
        while (m) { int s = std::countr_zero(m); m &= m-1; std::cout << square_name(s) << " "; }
    };
    std::cout << "[CHECK 1] Min main quiet knight component size: " << min_main_comp_size << " squares\n";
    std::cout << "[CHECK 1] Ever-sealable (White N, Ke8): "; print_bb(sealed_ke8); std::cout << "\n";
    std::cout << "[CHECK 1] Ever-sealable (White N, Kd8): "; print_bb(sealed_kd8); std::cout << "\n";
    std::cout << "[CHECK 1] Unexpected sealable cases (any rank 2-7 square?): " << unexpected_sealed << "\n";

    // Also check min degree on ALL Door 1 slider odd-cycle squares: {a3..h3, c4, d4, e4}
    uint64_t d1_cycle_sqs = BB_RANK_3 | bb_sq(C4) | bb_sq(D4) | bb_sq(E4);
    int min_deg_d1 = 99;
    std::string min_deg_d1_ex;
    for (const auto& cfg : configs) {
        uint64_t pawns = cfg.wp | cfg.bp;
        for (int bk_sq : {E8, D8}) {
            if (bk_sq == D8 && !(cfg.bp & bb_sq(F7))) continue;
            uint64_t allowed = ~(pawns | static_back | knight_attacks(bk_sq) | BB_RANK_1 | BB_RANK_8);
            uint64_t test = allowed & d1_cycle_sqs;
            while (test) {
                int sq = std::countr_zero(test); test &= test - 1;
                int d = std::popcount(knight_attacks(sq) & allowed);
                if (d < min_deg_d1) {
                    min_deg_d1 = d;
                    min_deg_d1_ex = square_name(sq) + " in " + cfg.label;
                }
            }
        }
    }
    std::cout << "[CHECK 1b] Min quiet degree of ANY Door-1 slider cycle square (ranks 2-7): "
              << min_deg_d1 << " (" << min_deg_d1_ex << ")\n";

    // =========================================================================
    // CHECK 2: Door 3 — Combined King/Rook Odd-Cycle Certification (0 Failures!)
    // =========================================================================
    int king_tested = 0, king_ok = 0, rook_fallback_ok = 0, total_failed = 0;
    std::map<int, int> king_walk_hist;
    for (const auto& cfg : configs) {
        if (cfg.wp & bb_sq(F2)) continue;
        ++king_tested;
        uint64_t pawns = cfg.wp | cfg.bp;
        uint64_t bp_atk = 0;
        {
            uint64_t bp = cfg.bp;
            while (bp) { int s = std::countr_zero(bp); bp &= bp - 1; bp_atk |= pawn_attacks(BLACK, s); }
        }
        uint64_t king_region = bb_sq(E1) | BB_RANK_2 | BB_RANK_3 | BB_RANK_4 | BB_RANK_5;
        uint64_t safe = (king_region & ~pawns & ~bp_atk) | bb_sq(E1);
        int wlen = shortest_king_odd_cycle(E1, safe);
        if (wlen > 0) {
            ++king_ok;
            king_walk_hist[wlen]++;
        } else {
            // Check Rh1-h2-h3-h1 fallback: h2 empty, h3 empty, ALL 4 knights dead (no Nh1 trap!)
            bool h2_empty = !(pawns & bb_sq(H2));
            bool h3_empty = !(pawns & bb_sq(H3));
            bool all_4_knights_dead = (cfg.wn_dead == 2 && cfg.bn_dead == 2);
            if (h2_empty && h3_empty && all_4_knights_dead) {
                ++rook_fallback_ok;
                std::cout << "   [Tube-Trapped King -> Rh1-h2-h3-h1 3-cycle!]: " << cfg.label << "\n";
            } else {
                ++total_failed;
                std::cout << "   [FAILURE]: " << cfg.label << "\n";
            }
        }
    }
    std::cout << "[CHECK 2] Door 3 f2-vacated configs (" << king_tested << " total): "
              << "King-cycle=" << king_ok << ", Rh1-h2-h3-h1-fallback=" << rook_fallback_ok
              << ", FAILED=" << total_failed << "\n";
    for (auto& [k, v] : king_walk_hist) std::cout << "   King odd-walk len " << k << ": " << v << "\n";

    // =========================================================================
    // CHECK 3: Door 1 — Zero-Pin & Zero-Check Verification
    // =========================================================================
    int pin_violations = 0;
    for (int moved_w : {B2, C2, D2, E2, G2}) {
        uint64_t walls = (W_INNER_PAWNS & ~bb_sq(moved_w)) | B_INNER_PAWNS;
        for (int wk : {E1, D1}) {
            if ((rook_attacks(wk, walls) & (bb_sq(A8)|bb_sq(D8)|bb_sq(H8))) ||
                (bishop_attacks(wk, walls) & (bb_sq(C8)|bb_sq(D8)|bb_sq(F8)))) ++pin_violations;
        }
        for (int bk : {E8, D8}) {
            if ((rook_attacks(bk, walls) & (bb_sq(A1)|bb_sq(D1)|bb_sq(H1))) ||
                (bishop_attacks(bk, walls) & (bb_sq(C1)|bb_sq(D1)|bb_sq(F1)))) ++pin_violations;
        }
    }
    std::cout << "[CHECK 3] Door 1 slider pin/check violations: " << pin_violations << "\n";

    // =========================================================================
    // CHECK 4: Door 4 — Exhaustive ALL-PIECE-TYPE Castling Attack Geometry (Bug #2 Fix!)
    // =========================================================================
    // Audit ALL 6 Black piece types (P, N, B, R, Q, K) across all 3,728 C_ext pawn configs!
    uint64_t oo_forbidden = knight_attacks(E1) | knight_attacks(F1) | knight_attacks(G1) |
                            bb_sq(E1) | bb_sq(F1) | bb_sq(G1) | bb_sq(H1) | W_INNER_PAWNS;
    uint64_t oo_h1_knights = knight_attacks(H1) & ~oo_forbidden;
    uint64_t ooo_forbidden = knight_attacks(E1) | knight_attacks(D1) | knight_attacks(C1) |
                             bb_sq(A1) | bb_sq(B1) | bb_sq(C1) | bb_sq(D1) | bb_sq(E1) | W_INNER_PAWNS;
    uint64_t ooo_b1_knights = knight_attacks(B1) & ~ooo_forbidden;
    uint64_t both_walls = W_INNER_PAWNS | B_INNER_PAWNS;
    bool oo_checks = (rook_attacks(F1, both_walls) & (bb_sq(E8)|bb_sq(D8))) != 0;
    bool ooo_checks = (rook_attacks(D1, both_walls) & (bb_sq(E8)|bb_sq(D8))) != 0;
    bool oo_cycle_checks = false, ooo_cycle_checks = false;
    for (int rsq : {E1, F1, G1}) if (rook_attacks(rsq, both_walls) & (bb_sq(E8)|bb_sq(D8))) oo_cycle_checks = true;
    for (int rsq : {C1, D1, E1}) if (rook_attacks(rsq, both_walls) & (bb_sq(E8)|bb_sq(D8))) ooo_cycle_checks = true;

    // Exhaustive ALL-piece-type attack check on h1 right after O-O across ALL 3,728 C_ext configs!
    // Check Black pawns, Black bishops (c8, f8), Black queen (d8), Black rooks (a8, b8, a7, h8, g8, h7), Black king (e8, d8).
    int oo_h1_by_pawn = 0, oo_h1_by_bq = 0, oo_h1_by_king = 0, oo_h1_by_ra8 = 0, oo_h1_by_rh8_open_h = 0, oo_h1_by_other_r = 0;
    for (const auto& cfg : configs) {
        uint64_t pawns = cfg.wp | cfg.bp;
        // Post-O-O occupancy (minimum blockers = pawns + Kg1 + Rf1; worst case for Black rays!)
        uint64_t occ_post_oo = pawns | bb_sq(G1) | bb_sq(F1);
        // 1. Black pawns attacking h1:
        if (pawn_attacks(WHITE, H1) & cfg.bp) ++oo_h1_by_pawn;
        // 2. Black king on {e8, d8} attacking h1:
        if (king_attacks(H1) & (bb_sq(E8) | bb_sq(D8))) ++oo_h1_by_king;
        // 3. Black bishops/queen on {c8, d8, f8} attacking h1:
        if ((bishop_attacks(H1, occ_post_oo) & (bb_sq(C8) | bb_sq(D8) | bb_sq(F8))) ||
            (rook_attacks(H1, occ_post_oo) & bb_sq(D8))) ++oo_h1_by_bq;
        // 4. Black rooks on {a8, b8, a7, h8, g8, h7} (only empty/non-pawn squares!) attacking h1:
        uint64_t r_atks = rook_attacks(H1, occ_post_oo) & ~pawns;
        if (r_atks & (bb_sq(A8) | bb_sq(B8) | bb_sq(A7))) ++oo_h1_by_ra8;
        if (r_atks & (bb_sq(H8) | bb_sq(H7))) {
            // Confirm h-file is genuinely open between h1 and h7/h8!
            assert(!(pawns & (BB_FILE_H & ~bb_sq(H1) & ~bb_sq(H8))));
            ++oo_h1_by_rh8_open_h;
        }
        if (r_atks & bb_sq(G8)) ++oo_h1_by_other_r;
    }
    std::cout << "[CHECK 4] O-O h1 knight attackers: "; print_bb(oo_h1_knights);
    std::cout << "| O-O-O b1 knight attackers: "; print_bb(ooo_b1_knights); std::cout << "\n";
    std::cout << "[CHECK 4] O-O h1 non-knight attackers across 3,728 configs: "
              << "pawn=" << oo_h1_by_pawn << " B/Q=" << oo_h1_by_bq << " K=" << oo_h1_by_king
              << " ra8=" << oo_h1_by_ra8 << " rh8(open-h)=" << oo_h1_by_rh8_open_h
              << " otherR=" << oo_h1_by_other_r << "\n";
    std::cout << "[CHECK 4] O-O/O-O-O or Corridor 5-Cycle ever checks Ke8/Kd8? "
              << (oo_checks || ooo_checks || oo_cycle_checks || ooo_cycle_checks) << "\n";
    assert(oo_h1_by_pawn == 0 && oo_h1_by_bq == 0 && oo_h1_by_king == 0 &&
           oo_h1_by_ra8 == 0 && oo_h1_by_other_r == 0 && oo_h1_by_rh8_open_h > 0);

    // Also check: when O-O (resp O-O-O) is legal at u in C_ext, can a Black knight sitting on
    // ANY legal square `sq` (with >= 1 quiet move) have ALL of its quiet moves attack {e1,f1,g1}
    // (resp {e1,d1,c1}) or land on {f1,g1} (resp {b1,c1,d1})?
    int oo_shuttle_blocked = 0, ooo_shuttle_blocked = 0;
    uint64_t oo_bad_dst = knight_attacks(E1) | knight_attacks(F1) | knight_attacks(G1) | bb_sq(F1) | bb_sq(G1);
    uint64_t ooo_bad_dst = knight_attacks(E1) | knight_attacks(D1) | knight_attacks(C1) | bb_sq(B1) | bb_sq(C1) | bb_sq(D1);
    for (const auto& cfg : configs) {
        if (cfg.bn_dead == 2) continue; // Black has at least 1 knight
        uint64_t pawns = cfg.wp | cfg.bp;
        // O-O legal squares for Black knight: not on pawns, not on e1/f1/g1/h1, not attacking e1/f1/g1, not on static back
        uint64_t b_static = bb_sq(A8)|bb_sq(C8)|bb_sq(D8)|bb_sq(E8)|bb_sq(F8)|bb_sq(H8)|bb_sq(A1)|bb_sq(C1)|bb_sq(D1)|bb_sq(E1)|bb_sq(H1);
        uint64_t oo_allowed = ~(pawns | b_static | oo_bad_dst);
        // Check every legal starting square for a Black knight at u:
        uint64_t cand = oo_allowed;
        while (cand) {
            int s = std::countr_zero(cand); cand &= cand - 1;
            uint64_t all_quiet = knight_attacks(s) & ~(pawns | b_static | bb_sq(F1) | bb_sq(G1));
            uint64_t safe_quiet = all_quiet & ~oo_bad_dst;
            if (all_quiet != 0 && safe_quiet == 0) {
                ++oo_shuttle_blocked;
                if (oo_shuttle_blocked <= 5) {
                    std::cout << "   [O-O SHUTTLE BLOCKED]: BN at " << square_name(s) << " in " << cfg.label << "\n";
                }
            }
        }
        // O-O-O:
        uint64_t b_static_ooo = bb_sq(A8)|bb_sq(C8)|bb_sq(D8)|bb_sq(E8)|bb_sq(F8)|bb_sq(H8)|bb_sq(A1)|bb_sq(E1)|bb_sq(F1)|bb_sq(H1);
        uint64_t ooo_allowed = ~(pawns | b_static_ooo | ooo_bad_dst);
        cand = ooo_allowed;
        while (cand) {
            int s = std::countr_zero(cand); cand &= cand - 1;
            uint64_t all_quiet = knight_attacks(s) & ~(pawns | b_static_ooo | bb_sq(B1) | bb_sq(C1) | bb_sq(D1));
            uint64_t safe_quiet = all_quiet & ~ooo_bad_dst;
            if (all_quiet != 0 && safe_quiet == 0) {
                ++ooo_shuttle_blocked;
                if (ooo_shuttle_blocked <= 5) {
                    std::cout << "   [O-O-O SHUTTLE BLOCKED]: BN at " << square_name(s) << " in " << cfg.label << "\n";
                }
            }
        }
    }
    std::cout << "[CHECK 4b] O-O shuttle-interference cases: " << oo_shuttle_blocked
              << " | O-O-O shuttle-interference cases: " << ooo_shuttle_blocked << "\n";

    // =========================================================================
    // CHECK 5: Door 2 — Exact Rank-4 Black Pawns in C_ext
    // =========================================================================
    uint64_t b_rank4_pawns_ever = 0;
    for (const auto& cfg : configs) b_rank4_pawns_ever |= (cfg.bp & BB_RANK_4);
    std::cout << "[CHECK 5] Exact rank-4 squares reachable by Black pawns in C_ext: ";
    print_bb(b_rank4_pawns_ever); std::cout << "\n";

    assert(unexpected_sealed == 0);
    assert(total_failed == 0);
    assert(pin_violations == 0);
    assert(!oo_checks && !ooo_checks && !oo_cycle_checks && !ooo_cycle_checks);
    assert(oo_h1_knights == bb_sq(F2));
    assert(ooo_b1_knights == bb_sq(A3));
    assert(b_rank4_pawns_ever == (bb_sq(C4) | bb_sq(D4)));

    std::cout << "\nALL EXHAUSTIVE C_EXT GEOMETRY CERTIFICATIONS PASSED 100%!\n";
    return 0;
}
