#include "chess6.hpp"
#include <omp.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>

using namespace c6;
namespace fs = std::filesystem;

// Completely independent coordinate-based checkmate verifier (no bitboard attack tables!)
namespace indep {
inline int sgn(int x) { return (x > 0) - (x < 0); }

bool attacks_coord(const int b[64], int from, int to) {
    int pc = b[from];
    if (!pc || from == to) return false;
    int f1 = from & 7, r1 = from >> 3;
    int f2 = to & 7, r2 = to >> 3;
    int df = f2 - f1, dr = r2 - r1;
    int t = typ(pc);
    if (t == P) return dr == (col(pc) ? -1 : 1) && std::abs(df) == 1;
    if (t == N) return std::abs(df * dr) == 2;
    if (t == K) return std::max(std::abs(df), std::abs(dr)) == 1;
    if (t == B && std::abs(df) != std::abs(dr)) return false;
    if (t == R && df != 0 && dr != 0) return false;
    if (t == Q && df != 0 && dr != 0 && std::abs(df) != std::abs(dr)) return false;
    int sf = sgn(df), sr = sgn(dr);
    int f = f1 + sf, r = r1 + sr;
    while (f != f2 || r != r2) {
        if (b[(r << 3) | f]) return false;
        f += sf; r += sr;
    }
    return true;
}

bool in_check_coord(const int b[64], int side, int ksq) {
    for (int sq = 0; sq < 64; sq++) {
        if (b[sq] && col(b[sq]) != side && attacks_coord(b, sq, ksq)) return true;
    }
    return false;
}

bool is_mate_coord(int wk, int bk, int w1, int s1, int w2, int s2, int d1, int u1, int d2, int u2) {
    int b[64] = {};
    b[wk] = K; b[bk] = k; b[s1] = w1; b[s2] = w2; b[u1] = d1; b[u2] = d2;
    if (in_check_coord(b, 0, wk)) return false;
    if (!in_check_coord(b, 1, bk)) return false;

    int black_sqs[3] = {bk, u1, u2};
    for (int idx = 0; idx < 3; idx++) {
        int from = black_sqs[idx];
        int pc = b[from];
        int t = typ(pc);
        for (int to = 0; to < 64; to++) {
            if (to == from) continue;
            if (b[to] && col(b[to]) == 1) continue;
            bool ok_shape = false;
            int f1 = from & 7, r1 = from >> 3, f2 = to & 7, r2 = to >> 3;
            int df = f2 - f1, dr = r2 - r1;
            if (t == P) {
                if (!b[to]) {
                    if (df == 0 && dr == -1) ok_shape = true;
                    else if (df == 0 && dr == -2 && r1 == 6 && !b[(5 << 3) | f1]) ok_shape = true;
                } else {
                    if (dr == -1 && std::abs(df) == 1) ok_shape = true;
                }
            } else {
                ok_shape = attacks_coord(b, from, to);
            }
            if (!ok_shape) continue;
            int saved = b[to];
            b[from] = 0;
            b[to] = (t == P && r2 == 0) ? q : pc;
            int nbk = (idx == 0) ? to : bk;
            bool safe = !in_check_coord(b, 1, nbk);
            b[from] = pc;
            b[to] = saved;
            if (safe) return false;
        }
    }
    return true;
}

// Independent enumerator: iterate (k, K) first, then (w1, w2) requiring at least one attacks k, then (d1, d2) with ZERO cover_mask pruning!
long long count_geom_indep(const std::string &id) {
    int w1 = TYPES.find(id[0]), w2 = TYPES.find(id[1]);
    int d1 = TYPES.find(id[2]), d2 = TYPES.find(id[3]);
    int r1_lo = (typ(w1) == P) ? 8 : 0, r1_hi = (typ(w1) == P) ? 56 : 64;
    int r2_lo = (typ(w2) == P) ? 8 : 0, r2_hi = (typ(w2) == P) ? 56 : 64;
    int u1_lo = (typ(d1) == P) ? 8 : 0, u1_hi = (typ(d1) == P) ? 56 : 64;
    int u2_lo = (typ(d2) == P) ? 8 : 0, u2_hi = (typ(d2) == P) ? 56 : 64;

    long long total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int bk = 0; bk < 64; bk++) {
        for (int s1 = r1_lo; s1 < r1_hi; s1++) {
            if (s1 == bk) continue;
            bool c1 = (checks[w1][bk] & bit(s1)) != 0;
            int s2_start = (w1 == w2) ? (s1 + 1) : r2_lo;
            for (int s2 = s2_start; s2 < r2_hi; s2++) {
                if (s2 == bk || s2 == s1) continue;
                bool c2 = (checks[w2][bk] & bit(s2)) != 0;
                if (!c1 && !c2) continue;
                // Now loop wk (non-adjacent to bk) and u1, u2
                for (int u1 = u1_lo; u1 < u1_hi; u1++) {
                    if (u1 == bk || u1 == s1 || u1 == s2) continue;
                    int u2_start = (d1 == d2) ? (u1 + 1) : u2_lo;
                    for (int u2 = u2_start; u2 < u2_hi; u2++) {
                        if (u2 == bk || u2 == s1 || u2 == s2 || u2 == u1) continue;
                        // Fast check: at least one of w1, w2 still attacks bk with {s1,s2,u1,u2}
                        U occ4 = bit(bk) | bit(s1) | bit(s2) | bit(u1) | bit(u2);
                        if (!hits(w1, s1, bk, occ4) && !hits(w2, s2, bk, occ4)) continue;
                        // Try EVERY non-adjacent White king square (NO cover_mask pruning!)
                        for (int wk = 0; wk < 64; wk++) {
                            if (occ4 & bit(wk)) continue;
                            if (std::max(std::abs((wk & 7) - (bk & 7)), std::abs((wk >> 3) - (bk >> 3))) <= 1) continue;
                            if (is_mate_coord(wk, bk, w1, s1, w2, s2, d1, u1, d2, u2)) {
                                int poss = piece_rights(wk, bk, d1, u1) | piece_rights(wk, bk, d2, u2);
                                int mult = 1 << __builtin_popcount(poss);
                                total += mult;
                            }
                        }
                    }
                }
            }
        }
    }
    return total;
}
}  // namespace indep

inline uint64_t pack_pos(const Position &f) {
    uint64_t code = 0;
    for (int i = 0; i < 6; i++) code |= (uint64_t(f.s[i]) << (6 * i));
    code |= (uint64_t(f.rights) << 36);
    return code;
}

int main(int argc, char **argv) {
    setup_tables();
    bool do_indep = (argc > 1 && std::string(argv[1]) == "--indep");
    if (do_indep) {
        std::vector<std::string> checks_invs = {"BPqq", "BNqq", "BBqq", "BPrr", "BPrq", "BPpp"};
        for (const auto &id : checks_invs) {
            auto t0 = std::chrono::steady_clock::now();
            long long g = indep::count_geom_indep(id);
            double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "INDEP " << id << " geometric=" << g << " (" << std::fixed << std::setprecision(2) << s << "s)" << std::endl;
        }
        return 0;
    }

    // Full dump + depth-5 verification across all 45 inventories!
    fs::create_directories("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/surv");
    fs::create_directories("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/exclusions");

    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::vector<std::string> invs;
    for (const auto &w : winners) {
        for (size_t i = 0; i < defs.size(); i++) {
            for (size_t j = i; j < defs.size(); j++) {
                invs.push_back(w + defs[i] + defs[j]);
            }
        }
    }

    std::ofstream d5log("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/depth5_check.csv");
    d5log << "inventory,surv_d4,fail_d5,surv_d5,boards_d5,rights_d5,secs\n";

    long long grand_fail5 = 0, grand_surv5 = 0, grand_boards5 = 0;

    for (const auto &id : invs) {
        auto t0 = std::chrono::steady_clock::now();
        int w1 = TYPES.find(id[0]), w2 = TYPES.find(id[1]);
        int d1 = TYPES.find(id[2]), d2 = TYPES.find(id[3]);
        U w1_mask = (typ(w1) == P) ? PAWN_MASK : ~0ULL;
        U w2_mask = (typ(w2) == P) ? PAWN_MASK : ~0ULL;
        U d1_mask = (typ(d1) == P) ? PAWN_MASK : ~0ULL;
        U d2_mask = (typ(d2) == P) ? PAWN_MASK : ~0ULL;

        struct Task { int c; int i; };
        std::vector<Task> tasks;
        for (int c = 0; c < 64; c++) {
            U m = w1_mask & ~bit(c);
            while (m) tasks.push_back({c, pop(m)});
        }

        int nthreads = omp_get_max_threads();
        std::vector<std::vector<uint64_t>> thread_surv(nthreads);
        std::vector<std::vector<std::string>> thread_ex(nthreads);
        long long surv_d4 = 0, fail_d5 = 0, surv_d5 = 0, boards_d5 = 0, rights_d5 = 0;

        #pragma omp parallel reduction(+:surv_d4,fail_d5,surv_d5,boards_d5,rights_d5)
        {
            int tid = omp_get_thread_num();
            auto &my_surv = thread_surv[tid];
            auto &my_ex = thread_ex[tid];
            my_surv.reserve(100000);

            Position f;
            f.n0 = 6;
            f.h[0] = K; f.h[1] = k;
            f.h[2] = w1; f.h[3] = w2;
            f.h[4] = d1; f.h[5] = d2;

            #pragma omp for schedule(dynamic, 4)
            for (size_t ti = 0; ti < tasks.size(); ti++) {
                int c = tasks[ti].c, i = tasks[ti].i;
                f.s[1] = c; f.s[2] = i;
                bool i_checks = (checks[w1][c] & bit(i)) != 0;
                U js = w2_mask & ~(bit(c) | bit(i));
                if (w1 == w2) js &= ~(bit(i) | (bit(i) - 1));
                if (!i_checks) js &= checks[w2][c];
                while (js) {
                    int j = pop(js);
                    f.s[3] = j;
                    U cij = bit(c) | bit(i) | bit(j);
                    U us = d1_mask & ~cij;
                    while (us) {
                        int u = pop(us);
                        f.s[4] = u;
                        U vs = d2_mask & ~(cij | bit(u));
                        if (d1 == d2) vs &= ~(bit(u) | (bit(u) - 1));
                        while (vs) {
                            int v = pop(vs);
                            f.s[5] = v;
                            U uv = bit(u) | bit(v);
                            U attacked = cover_mask(w1, i, bit(j) | uv)
                                       | cover_mask(w2, j, bit(i) | uv)
                                       | uv;
                            if (!(attacked & bit(c))) continue;
                            U kings = ~(cij | uv | att[k][c]);
                            U open = att[k][c] & ~attacked;
                            while (open && kings) kings &= att[K][pop(open)];
                            while (kings) {
                                int a = pop(kings);
                                f.s[0] = a;
                                if (!f.mating()) continue;
                                int possible = 0;
                                for (int q = 2; q < 6; q++) possible |= piece_rights(f.s[0], f.s[1], f.h[q], f.s[q]);
                                for (int h = possible;; h = (h - 1) & possible) {
                                    f.rights = h;
                                    if (!f.chain_with_static(4, true)) {
                                        // Record interesting deep exclusions (passing ply 1!)
                                        if (f.chain_pure(1, true)) {
                                            int reason = 0;
                                            if (!f.static_ok()) reason = 10;
                                            else if (!f.chain_pure(2, true)) reason = 2;
                                            else if (!f.chain_pure(3, true)) reason = 3;
                                            else if (!f.chain_pure(4, true)) reason = 4;
                                            else if (!f.chain_with_static(1, true)) reason = 11;
                                            else if (!f.chain_with_static(2, true)) reason = 12;
                                            else if (!f.chain_with_static(3, true)) reason = 13;
                                            else reason = 14;
                                            my_ex.push_back(std::to_string(reason) + " " + f.to_fen());
                                        }
                                    } else {
                                        surv_d4++;
                                        if (!f.chain_with_static(5, true)) {
                                            fail_d5++;
                                            my_ex.push_back("5 " + f.to_fen());
                                        } else {
                                            surv_d5++;
                                            if (h == 0) boards_d5++;
                                            else rights_d5++;
                                            my_surv.push_back(pack_pos(f));
                                        }
                                    }
                                    if (!h) break;
                                }
                            }
                        }
                    }
                }
            }
        }

        // Write survivors binary
        std::ofstream out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/surv/" + id + ".bin", std::ios::binary);
        for (const auto &vec : thread_surv) {
            if (!vec.empty()) out.write(reinterpret_cast<const char *>(vec.data()), vec.size() * sizeof(uint64_t));
        }
        // Write deep exclusions
        std::vector<std::string> all_ex;
        for (auto &vec : thread_ex) {
            all_ex.insert(all_ex.end(), vec.begin(), vec.end());
        }
        if (!all_ex.empty()) {
            std::sort(all_ex.begin(), all_ex.end());
            std::ofstream exout("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/exclusions/" + id + ".txt");
            for (const auto &s : all_ex) exout << s << "\n";
        }

        double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        grand_fail5 += fail_d5;
        grand_surv5 += surv_d5;
        grand_boards5 += boards_d5;

        d5log << id << "," << surv_d4 << "," << fail_d5 << "," << surv_d5 << "," << boards_d5 << "," << rights_d5 << "," << std::fixed << std::setprecision(2) << secs << "\n";
        d5log.flush();
        if (fail_d5 > 0 || !all_ex.empty()) {
            std::cout << id << " surv_d4=" << surv_d4 << " FAIL_D5=" << fail_d5 << " deep_ex=" << all_ex.size() << " (" << secs << "s)" << std::endl;
        }
    }

    std::cout << "=== DEPTH-5 SUMMARY ===\n"
              << "grand_fail5=" << grand_fail5
              << " grand_surv5=" << grand_surv5
              << " grand_boards5=" << grand_boards5 << std::endl;
    return 0;
}
