#include "/workspace/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <chrono>
#include <algorithm>
#include <set>
#include <map>

using namespace clean_chess;

// STRICT ZERO-SHORTCUT ATOMIC SAFE EXIT:
// 1) White has ONLY a bare King (0 attacking pieces -> impossible to checkmate Black ever)
// 2) Stalemate (immediate FIDE Art. 5.2.1 draw)
// 3) White checkmated (Black won immediately)
inline bool is_atomic_safe_exit(const Position& p) {
    if (std::popcount(p.occ[WHITE]) == 1) return true;
    if (!p.has_any_legal_move()) {
        if (p.turn == WHITE) return true;
        return !p.in_check(BLACK);
    }
    return false;
}

struct FortressSolver {
    std::vector<Position> wtm, btm;
    std::unordered_map<StateKey, int, StateKeyHash> wi, bi;
    std::vector<uint8_t> wa, ba, bex;
    std::vector<Move> bex_mv;
    std::vector<std::vector<int>> we;
    std::vector<std::vector<std::pair<int, Move>>> be;

    void add_pos(const Position& p) {
        if (p.turn == WHITE) {
            if (p.in_check(BLACK)) return;
            auto k = p.state_key();
            if (!wi.count(k)) { wi[k] = (int)wtm.size(); wtm.push_back(p); }
        } else {
            if (p.in_check(WHITE)) return;
            if (p.in_check(BLACK) && !p.has_any_legal_move()) return;
            auto k = p.state_key();
            if (!bi.count(k)) { bi[k] = (int)btm.size(); btm.push_back(p); }
        }
    }

    void add_pawn_eg(std::vector<int> wp, std::vector<int> bp) {
        uint64_t fx = 0; for (int s : wp) fx |= bb_sq(s); for (int s : bp) fx |= bb_sq(s);
        for (int bk = 0; bk < 64; ++bk) if (!(fx & bb_sq(bk)))
            for (int wk = 0; wk < 64; ++wk) if (!(fx & bb_sq(wk)) && wk != bk && !(king_attacks(bk) & bb_sq(wk))) {
                Position p = Position::empty();
                p.put_piece(wk, WHITE, KING); for (int s : wp) p.put_piece(s, WHITE, PAWN);
                p.put_piece(bk, BLACK, KING); for (int s : bp) p.put_piece(s, BLACK, PAWN);
                p.turn = WHITE; add_pos(p); p.turn = BLACK; add_pos(p);
            }
    }

    void add_rp_eg(std::vector<int> wp, std::vector<int> bp,
                   const std::vector<int>& bks, const std::vector<int>& brs) {
        uint64_t fx = 0; for (int s : wp) fx |= bb_sq(s); for (int s : bp) fx |= bb_sq(s);
        for (int bk : bks) if (!(fx & bb_sq(bk)))
            for (int br : brs) if (!(fx & bb_sq(br)) && br != bk)
                for (int wk = 0; wk < 64; ++wk) if (!(fx & bb_sq(wk)) && wk != bk && wk != br && !(king_attacks(bk) & bb_sq(wk))) {
                    Position p = Position::empty();
                    p.put_piece(wk, WHITE, KING); for (int s : wp) p.put_piece(s, WHITE, PAWN);
                    p.put_piece(bk, BLACK, KING); p.put_piece(br, BLACK, ROOK);
                    for (int s : bp) p.put_piece(s, BLACK, PAWN);
                    p.turn = WHITE; add_pos(p); p.turn = BLACK; add_pos(p);
                }
    }

    int solve_gfp() {
        int nw = (int)wtm.size(), nb = (int)btm.size();
        wa.assign(nw, 1); ba.assign(nb, 1);
        bex.assign(nb, 0); bex_mv.assign(nb, Move());
        we.assign(nw, {}); be.assign(nb, {});
        std::vector<Move> ms; ms.reserve(64);

        for (int i = 0; i < nw; ++i) {
            if (is_atomic_safe_exit(wtm[i])) continue;
            ms.clear(); wtm[i].generate_legal_moves(ms);
            bool ok = true;
            for (Move m : ms) {
                Position q = wtm[i].make_move_unchecked(m);
                if (is_atomic_safe_exit(q)) continue;
                auto it = bi.find(q.state_key());
                if (it == bi.end()) { ok = false; break; }
                we[i].push_back(it->second);
            }
            if (!ok) { wa[i] = 0; we[i].clear(); }
        }
        for (int i = 0; i < nb; ++i) {
            if (is_atomic_safe_exit(btm[i])) { bex[i] = 1; continue; }
            ms.clear(); btm[i].generate_legal_moves(ms);
            for (Move m : ms) {
                Position q = btm[i].make_move_unchecked(m);
                if (is_atomic_safe_exit(q)) {
                    if (!bex[i]) { bex[i] = 1; bex_mv[i] = m; }
                    continue;
                }
                auto it = wi.find(q.state_key());
                if (it != wi.end()) be[i].push_back({it->second, m});
            }
            if (!bex[i] && be[i].empty()) ba[i] = 0;
        }

        int iters = 0;
        bool ch = true;
        while (ch) {
            ch = false; iters++;
            for (int i = 0; i < nb; ++i) if (ba[i] && !bex[i]) {
                bool ok = false;
                for (auto& [x, mv] : be[i]) if (wa[x]) { ok = true; break; }
                if (!ok) { ba[i] = 0; ch = true; }
            }
            for (int i = 0; i < nw; ++i) if (wa[i]) {
                for (int x : we[i]) if (!ba[x]) { wa[i] = 0; ch = true; break; }
            }
        }
        return iters;
    }

    // Extract minimal forward-reachable closed certificate from seed_fens using canonical home preference
    template<typename CostFn>
    void export_closed_cert(const std::string& label,
                            const std::vector<std::string>& seed_fens,
                            const std::string& out_json_path,
                            CostFn home_cost,
                            int main_pcs,
                            double synth_secs,
                            int gfp_iters) {
        int nw = (int)wtm.size(), nb = (int)btm.size();
        int total_safe_wtm = 0, total_safe_btm = 0, main_safe_wtm = 0;
        for (int i = 0; i < nw; ++i) if (wa[i]) {
            total_safe_wtm++;
            if (wtm[i].piece_count() == main_pcs) main_safe_wtm++;
        }
        for (int i = 0; i < nb; ++i) if (ba[i]) total_safe_btm++;

        // Build deterministic minimal-footprint policy pi_B on all safe BTM states
        std::vector<Move> pi_b(nb, Move());
        std::vector<int> pi_nxt(nb, -1); // -1 means atomic safe exit
        for (int i = 0; i < nb; ++i) {
            if (!ba[i]) continue;
            if (bex[i]) {
                pi_b[i] = bex_mv[i];
                pi_nxt[i] = -1;
            } else {
                int best_cost = 1e9;
                int best_nxt = -1;
                Move best_mv;
                for (auto& [nxt, mv] : be[i]) {
                    if (!wa[nxt]) continue;
                    int c = home_cost(wtm[nxt]);
                    if (c < best_cost || (c == best_cost && mv < best_mv)) {
                        best_cost = c;
                        best_nxt = nxt;
                        best_mv = mv;
                    }
                }
                assert(best_nxt >= 0);
                pi_b[i] = best_mv;
                pi_nxt[i] = best_nxt;
            }
        }

        // Verify all seeds are in Safe_WTM and trace forward-reachable closure
        std::vector<uint8_t> vis_w(nw, 0), vis_b(nb, 0);
        std::queue<int> qw, qb;
        std::vector<std::string> verified_seeds;
        for (const auto& sf : seed_fens) {
            Position sp = Position::from_fen(sf);
            auto it = wi.find(sp.state_key());
            if (it == wi.end() || !wa[it->second]) {
                std::cerr << "WARNING [" << label << "]: seed NOT in Safe_WTM: " << sf << "\n";
                continue;
            }
            verified_seeds.push_back(sp.fen4(true));
            if (!vis_w[it->second]) {
                vis_w[it->second] = 1;
                qw.push(it->second);
            }
        }
        assert(!verified_seeds.empty());

        uint64_t checked_w_moves = 0, checked_b_moves = 0;
        uint64_t exit_bare_king = 0, exit_stalemate = 0, exit_w_mate = 0;
        std::vector<Move> ms; ms.reserve(64);

        while (!qw.empty() || !qb.empty()) {
            while (!qw.empty()) {
                int u = qw.front(); qw.pop();
                const Position& p = wtm[u];
                if (is_atomic_safe_exit(p)) continue;
                ms.clear(); p.generate_legal_moves(ms);
                for (Move m : ms) {
                    checked_w_moves++;
                    Position q = p.make_move_unchecked(m);
                    if (is_atomic_safe_exit(q)) {
                        if (std::popcount(q.occ[WHITE]) == 1) exit_bare_king++;
                        else if (q.turn == WHITE && q.in_check(WHITE)) exit_w_mate++;
                        else exit_stalemate++;
                        continue;
                    }
                    auto it = bi.find(q.state_key());
                    assert(it != bi.end() && ba[it->second]);
                    if (!vis_b[it->second]) {
                        vis_b[it->second] = 1;
                        qb.push(it->second);
                    }
                }
            }
            while (!qb.empty()) {
                int v = qb.front(); qb.pop();
                const Position& p = btm[v];
                assert(!is_atomic_safe_exit(p));
                Move m = pi_b[v];
                checked_b_moves++;
                Position q = p.make_move_unchecked(m);
                if (is_atomic_safe_exit(q)) {
                    if (std::popcount(q.occ[WHITE]) == 1) exit_bare_king++;
                    else if (q.turn == WHITE && q.in_check(WHITE)) exit_w_mate++;
                    else exit_stalemate++;
                    continue;
                }
                int nxt = pi_nxt[v];
                assert(nxt >= 0 && wa[nxt]);
                if (!vis_w[nxt]) {
                    vis_w[nxt] = 1;
                    qw.push(nxt);
                }
            }
        }

        // Gather stats
        int cert_w = 0, cert_b = 0;
        std::map<int, int> pc_dist_w, pc_dist_b;
        std::set<std::pair<int, int>> main_bk_br_pairs;
        for (int i = 0; i < nw; ++i) if (vis_w[i]) {
            cert_w++;
            pc_dist_w[wtm[i].piece_count()]++;
            if (wtm[i].piece_count() == main_pcs && wtm[i].pieces(BLACK, ROOK)) {
                main_bk_br_pairs.insert({wtm[i].king_square(BLACK), std::countr_zero(wtm[i].pieces(BLACK, ROOK))});
            }
        }
        for (int i = 0; i < nb; ++i) if (vis_b[i]) {
            cert_b++;
            pc_dist_b[btm[i].piece_count()]++;
        }

        std::cout << "================================================================\n";
        std::cout << "CERTIFICATE [" << label << "]\n";
        std::cout << "  Full GFP safe basin : WTM=" << total_safe_wtm << " (main " << main_pcs << "p WTM=" << main_safe_wtm
                  << "), BTM=" << total_safe_btm << " (iters=" << gfp_iters << ", time=" << synth_secs << "s)\n";
        std::cout << "  Compact Closed Cert : |S_WTM|=" << cert_w << ", |S_BTM|=" << cert_b
                  << ", |S_total|=" << (cert_w + cert_b) << "\n";
        std::cout << "  Exhaustive Transitions: W_moves=" << checked_w_moves
                  << ", B_policy=" << checked_b_moves << "\n";
        std::cout << "  Atomic Exits Hit    : BareWhiteKing=" << exit_bare_king
                  << ", Stalemate=" << exit_stalemate << ", WhiteCheckmated=" << exit_w_mate << "\n";
        std::cout << "  Distinct main (bK,bR) pairs in |S_WTM|: " << main_bk_br_pairs.size() << "\n";
        std::cout << "  WTM piece breakdown : ";
        for (auto& [pc, cnt] : pc_dist_w) std::cout << pc << "p:" << cnt << " ";
        std::cout << "\n  Seeds verified      : " << verified_seeds.size() << " (e.g. " << verified_seeds[0] << ")\n";

        // Write JSON certificate
        std::ofstream out(out_json_path);
        out << "{\n";
        out << "  \"label\": \"" << label << "\",\n";
        out << "  \"main_piece_count\": " << main_pcs << ",\n";
        out << "  \"gfp_iters\": " << gfp_iters << ",\n";
        out << "  \"synth_seconds\": " << synth_secs << ",\n";
        out << "  \"full_basin_safe_wtm\": " << total_safe_wtm << ",\n";
        out << "  \"full_basin_main_wtm\": " << main_safe_wtm << ",\n";
        out << "  \"full_basin_safe_btm\": " << total_safe_btm << ",\n";
        out << "  \"cert_wtm_count\": " << cert_w << ",\n";
        out << "  \"cert_btm_count\": " << cert_b << ",\n";
        out << "  \"distinct_main_bk_br\": " << main_bk_br_pairs.size() << ",\n";
        out << "  \"seeds\": [";
        for (size_t i = 0; i < verified_seeds.size(); ++i) {
            if (i) out << ", ";
            out << "\"" << verified_seeds[i] << "\"";
        }
        out << "],\n";
        out << "  \"S_WTM\": [\n";
        bool first = true;
        for (int i = 0; i < nw; ++i) if (vis_w[i]) {
            if (!first) out << ",\n";
            first = false;
            out << "    \"" << wtm[i].fen4(true) << "\"";
        }
        out << "\n  ],\n";
        out << "  \"S_BTM_policy\": {\n";
        first = true;
        for (int i = 0; i < nb; ++i) if (vis_b[i]) {
            if (!first) out << ",\n";
            first = false;
            out << "    \"" << btm[i].fen4(true) << "\": \"" << pi_b[i].to_uci() << "\"";
        }
        out << "\n  }\n}\n";
        out.close();
        std::cout << "  Wrote JSON: " << out_json_path << "\n";
    }
};

std::vector<int> all_64() {
    std::vector<int> v(64);
    for (int i = 0; i < 64; ++i) v[i] = i;
    return v;
}

void build_5p_kq_krp_g7() {
    auto t0 = std::chrono::steady_clock::now();
    FortressSolver S;
    S.wi.reserve(1 << 20); S.bi.reserve(1 << 20);
    std::vector<int> bks = {F8, G8, H8, F7, H7};
    std::vector<int> brs = {A6, B6, C6, D6, E6, F6, G6, H6, F7, H7, F8, G8, H8, F5, G5, H5, E7, E8};
    std::vector<Position> main_wtm;
    for (int bk : bks) if (bk != G7)
        for (int br : brs) if (br != G7 && br != bk)
            for (int wk = 0; wk < 64; ++wk) if (wk != G7 && wk != bk && wk != br && !(king_attacks(bk) & bb_sq(wk)))
                for (int wq = 0; wq < 64; ++wq) if (wq != G7 && wq != bk && wq != br && wq != wk) {
                    Position p = Position::empty();
                    p.put_piece(G7, BLACK, PAWN);
                    p.put_piece(wk, WHITE, KING); p.put_piece(wq, WHITE, QUEEN);
                    p.put_piece(bk, BLACK, KING); p.put_piece(br, BLACK, ROOK);
                    p.turn = WHITE; if (!p.in_check(BLACK)) { S.add_pos(p); main_wtm.push_back(p); }
                    p.turn = BLACK; S.add_pos(p);
                }
    // Add all 1-ply post-White-capture BTM states (Qxf6, Qxg7+, etc.)
    std::vector<Move> ms; ms.reserve(64);
    for (auto& p : main_wtm) {
        ms.clear(); p.generate_legal_moves(ms);
        for (Move m : ms) if (p.is_capture(m)) {
            Position q = p.make_move_unchecked(m);
            if (!is_atomic_safe_exit(q)) S.add_pos(q);
        }
    }
    int iters = S.solve_gfp();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    auto cost_fn = [](const Position& p) -> int {
        int bk = p.king_square(BLACK);
        int br = p.pieces(BLACK, ROOK) ? std::countr_zero(p.pieces(BLACK, ROOK)) : -1;
        int kc = (bk == H8) ? 0 : (bk == G8) ? 1 : (bk == H7) ? 2 : (bk == F8) ? 3 : 5;
        int rc = (br == F6) ? 0 : (br == H6) ? 1 : (br == G6) ? 2 : (br == E6) ? 3 :
                 (sq_rank(br) == 5) ? 4 + std::abs(sq_file(br) - 5) : 20 + br;
        return 100 * kc + rc;
    };

    std::vector<std::string> seeds = {
        "7k/6p1/5r2/8/4K3/3Q4/8/8 w - - 0 1",
        "6k1/6p1/5r2/8/4K3/3Q4/8/8 w - - 0 1",
        "7k/6p1/5r2/8/8/5Q2/4K3/8 w - - 0 1",
        "6k1/6p1/7r/8/3K4/2Q5/8/8 w - - 0 1"
    };
    S.export_closed_cert("5p_KQ_vs_KR_Pg7_3rdRankFortress", seeds,
        "/workspace/checkmate-work/tracks/phase2/p2_15/cert_5p_kq_krp_g7.json",
        cost_fn, 5, secs, iters);
}

void build_5p_kq_krp_f7() {
    auto t0 = std::chrono::steady_clock::now();
    FortressSolver S;
    S.wi.reserve(1 << 20); S.bi.reserve(1 << 20);
    std::vector<int> bks = {E8, F8, G8, H8, G7, H7};
    std::vector<int> brs = {A6, B6, C6, D6, E6, F6, G6, H6, E7, G7, H7, E8, F8, G8, H8, E5, F5, G5};
    std::vector<Position> main_wtm;
    for (int bk : bks) if (bk != F7)
        for (int br : brs) if (br != F7 && br != bk)
            for (int wk = 0; wk < 64; ++wk) if (wk != F7 && wk != bk && wk != br && !(king_attacks(bk) & bb_sq(wk)))
                for (int wq = 0; wq < 64; ++wq) if (wq != F7 && wq != bk && wq != br && wq != wk) {
                    Position p = Position::empty();
                    p.put_piece(F7, BLACK, PAWN);
                    p.put_piece(wk, WHITE, KING); p.put_piece(wq, WHITE, QUEEN);
                    p.put_piece(bk, BLACK, KING); p.put_piece(br, BLACK, ROOK);
                    p.turn = WHITE; if (!p.in_check(BLACK)) { S.add_pos(p); main_wtm.push_back(p); }
                    p.turn = BLACK; S.add_pos(p);
                }
    std::vector<Move> ms; ms.reserve(64);
    for (auto& p : main_wtm) {
        ms.clear(); p.generate_legal_moves(ms);
        for (Move m : ms) if (p.is_capture(m)) {
            Position q = p.make_move_unchecked(m);
            if (!is_atomic_safe_exit(q)) S.add_pos(q);
        }
    }
    int iters = S.solve_gfp();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    auto cost_fn = [](const Position& p) -> int {
        int bk = p.king_square(BLACK);
        int br = p.pieces(BLACK, ROOK) ? std::countr_zero(p.pieces(BLACK, ROOK)) : -1;
        int kc = (bk == G8) ? 0 : (bk == H8) ? 1 : (bk == G7) ? 2 : (bk == H7) ? 3 : 5;
        int rc = (br == G6) ? 0 : (br == E6) ? 1 : (br == F6) ? 2 :
                 (sq_rank(br) == 5) ? 4 + std::abs(sq_file(br) - 6) : 20 + br;
        return 100 * kc + rc;
    };

    std::vector<std::string> seeds = {
        "6k1/5p2/6r1/8/4K3/3Q4/8/8 w - - 0 1",
        "7k/5p2/4r3/8/4K3/3Q4/8/8 w - - 0 1",
        "6k1/5p2/4r3/8/3K4/5Q2/8/8 w - - 0 1"
    };
    S.export_closed_cert("5p_KQ_vs_KR_Pf7_PhilidorFortress", seeds,
        "/workspace/checkmate-work/tracks/phase2/p2_15/cert_5p_kq_krp_f7.json",
        cost_fn, 5, secs, iters);
}

void build_8p_kqph5_kr3p() {
    auto t0 = std::chrono::steady_clock::now();
    FortressSolver S;
    S.wi.reserve(1 << 21); S.bi.reserve(1 << 21);
    auto all64 = all_64();
    std::vector<int> bks_sub = {D7, E7, F7, G7, H7, D8, E8, F8, G8, H8, D6, E6, F6, G6, H6};

    std::vector<std::vector<int>> post_bp_sets = {
        {F6, G7, H6}, {E5, G7, H6}, {G5, G7, H6},
        {F6, H6}, {G7, H6}, {E5, H6}, {G5, H6}, {H6}
    };
    for (auto& pbp : post_bp_sets) {
        S.add_pawn_eg({H5}, pbp);
        S.add_rp_eg({H5}, pbp, bks_sub, all64);
    }

    std::vector<int> bks = {E8, F8, G8, H8, F7, H7};
    std::vector<int> brs = {A5, B5, C5, D5, E5, F5, G5, A6, B6, C6, D6, E6, E7, F7, H7, E8, F8, G8, H8};
    uint64_t fx = bb_sq(H5) | bb_sq(F6) | bb_sq(G7) | bb_sq(H6);
    std::vector<Position> main_wtm;
    for (int bk : bks) if (!(fx & bb_sq(bk)))
        for (int br : brs) if (!(fx & bb_sq(br)) && br != bk)
            for (int wk = 0; wk < 64; ++wk) if (!(fx & bb_sq(wk)) && wk != bk && wk != br && !(king_attacks(bk) & bb_sq(wk)))
                for (int wq = 0; wq < 64; ++wq) if (!(fx & bb_sq(wq)) && wq != bk && wq != br && wq != wk) {
                    Position p = Position::empty();
                    p.put_piece(H5, WHITE, PAWN);
                    p.put_piece(F6, BLACK, PAWN); p.put_piece(G7, BLACK, PAWN); p.put_piece(H6, BLACK, PAWN);
                    p.put_piece(wk, WHITE, KING); p.put_piece(wq, WHITE, QUEEN);
                    p.put_piece(bk, BLACK, KING); p.put_piece(br, BLACK, ROOK);
                    p.turn = WHITE; if (!p.in_check(BLACK)) { S.add_pos(p); main_wtm.push_back(p); }
                    p.turn = BLACK; S.add_pos(p);
                }
    std::vector<Move> ms; ms.reserve(64);
    for (auto& p : main_wtm) {
        ms.clear(); p.generate_legal_moves(ms);
        for (Move m : ms) if (p.is_capture(m)) {
            Position q = p.make_move_unchecked(m);
            if (!is_atomic_safe_exit(q)) S.add_pos(q);
        }
    }
    int iters = S.solve_gfp();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    auto cost_fn = [](const Position& p) -> int {
        int bk = p.king_square(BLACK);
        int kc = (bk == G8) ? 0 : (bk == H8) ? 1 : (bk == H7) ? 2 : (bk == F8) ? 3 : (bk == F7) ? 4 : 10 + bk;
        if (p.pieces(WHITE, QUEEN) == 0) {
            // Post-Queen-sac subgame: keep bK near g8/h8/h7 and bR on 5th rank
            int rc = p.pieces(BLACK, ROOK) ? std::countr_zero(p.pieces(BLACK, ROOK)) : 0;
            return 5000 + 100 * kc + rc;
        }
        int br = p.pieces(BLACK, ROOK) ? std::countr_zero(p.pieces(BLACK, ROOK)) : -1;
        int rc = (br == E5) ? 0 : (br == G5) ? 1 : (br == F5) ? 2 : (br == D5) ? 3 :
                 (sq_rank(br) == 4) ? 4 + std::abs(sq_file(br) - 4) : 20 + br;
        return 100 * kc + rc;
    };

    std::vector<std::string> seeds = {
        "6k1/6p1/5p1p/4r2P/4K3/3Q4/8/8 w - - 0 1",
        "7k/6p1/5p1p/4r2P/3K4/5Q2/8/8 w - - 0 1",
        "6k1/6p1/5p1p/6rP/4K3/2Q5/8/8 w - - 0 1",
        "5k2/6p1/5p1p/4r2P/8/3Q4/4K3/8 w - - 0 1"
    };
    S.export_closed_cert("8p_KQPh5_vs_KR3P_f6g7h6_BeyondSyzygy", seeds,
        "/workspace/checkmate-work/tracks/phase2/p2_15/cert_8p_kqph5_kr3p.json",
        cost_fn, 8, secs, iters);
}

void build_9p_kqph5_kr4p() {
    auto t0 = std::chrono::steady_clock::now();
    FortressSolver S;
    S.wi.reserve(1 << 21); S.bi.reserve(1 << 21);
    auto all64 = all_64();
    std::vector<int> bks_sub = {D7, E7, F7, G7, H7, D8, E8, F8, G8, H8, D6, E6, F6, G6, H6};

    std::vector<std::vector<int>> post_bp_sets = {
        {E7, F6, G7, H6}, {E7, E5, G7, H6}, {E7, G5, G7, H6}, {D6, F6, G7, H6},
        {E7, F6, H6}, {E7, G7, H6}, {F6, G7, H6}, {E7, H6}, {F6, H6}, {G7, H6}
    };
    for (auto& pbp : post_bp_sets) {
        S.add_pawn_eg({H5}, pbp);
        S.add_rp_eg({H5}, pbp, bks_sub, all64);
    }

    std::vector<int> bks = {E8, F8, G8, H8, F7, H7};
    std::vector<int> brs = {A5, B5, C5, D5, E5, F5, G5, A6, B6, C6, D6, E6, F7, H7, E8, F8, G8, H8};
    uint64_t fx = bb_sq(H5) | bb_sq(E7) | bb_sq(F6) | bb_sq(G7) | bb_sq(H6);
    std::vector<Position> main_wtm;
    for (int bk : bks) if (!(fx & bb_sq(bk)))
        for (int br : brs) if (!(fx & bb_sq(br)) && br != bk)
            for (int wk = 0; wk < 64; ++wk) if (!(fx & bb_sq(wk)) && wk != bk && wk != br && !(king_attacks(bk) & bb_sq(wk)))
                for (int wq = 0; wq < 64; ++wq) if (!(fx & bb_sq(wq)) && wq != bk && wq != br && wq != wk) {
                    Position p = Position::empty();
                    p.put_piece(H5, WHITE, PAWN);
                    p.put_piece(E7, BLACK, PAWN); p.put_piece(F6, BLACK, PAWN);
                    p.put_piece(G7, BLACK, PAWN); p.put_piece(H6, BLACK, PAWN);
                    p.put_piece(wk, WHITE, KING); p.put_piece(wq, WHITE, QUEEN);
                    p.put_piece(bk, BLACK, KING); p.put_piece(br, BLACK, ROOK);
                    p.turn = WHITE; if (!p.in_check(BLACK)) { S.add_pos(p); main_wtm.push_back(p); }
                    p.turn = BLACK; S.add_pos(p);
                }
    std::vector<Move> ms; ms.reserve(64);
    for (auto& p : main_wtm) {
        ms.clear(); p.generate_legal_moves(ms);
        for (Move m : ms) if (p.is_capture(m)) {
            Position q = p.make_move_unchecked(m);
            if (!is_atomic_safe_exit(q)) S.add_pos(q);
        }
    }
    int iters = S.solve_gfp();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    auto cost_fn = [](const Position& p) -> int {
        int bk = p.king_square(BLACK);
        int kc = (bk == G8) ? 0 : (bk == H8) ? 1 : (bk == H7) ? 2 : (bk == F8) ? 3 : (bk == F7) ? 4 : 10 + bk;
        if (p.pieces(WHITE, QUEEN) == 0) {
            int rc = p.pieces(BLACK, ROOK) ? std::countr_zero(p.pieces(BLACK, ROOK)) : 0;
            return 5000 + 100 * kc + rc;
        }
        int br = p.pieces(BLACK, ROOK) ? std::countr_zero(p.pieces(BLACK, ROOK)) : -1;
        int rc = (br == E5) ? 0 : (br == G5) ? 1 : (br == F5) ? 2 : (br == D5) ? 3 :
                 (sq_rank(br) == 4) ? 4 + std::abs(sq_file(br) - 4) : 20 + br;
        return 100 * kc + rc;
    };

    std::vector<std::string> seeds = {
        "6k1/4p1p1/5p1p/4r2P/4K3/3Q4/8/8 w - - 0 1",
        "7k/4p1p1/5p1p/4r2P/3K4/5Q2/8/8 w - - 0 1",
        "6k1/4p1p1/5p1p/6rP/4K3/2Q5/8/8 w - - 0 1"
    };
    S.export_closed_cert("9p_KQPh5_vs_KR4P_e7f6g7h6_Beyond8pSyzygy", seeds,
        "/workspace/checkmate-work/tracks/phase2/p2_15/cert_9p_kqph5_kr4p.json",
        cost_fn, 9, secs, iters);
}

int main() {
    build_5p_kq_krp_g7();
    build_5p_kq_krp_f7();
    build_8p_kqph5_kr3p();
    build_9p_kqph5_kr4p();
    return 0;
}
