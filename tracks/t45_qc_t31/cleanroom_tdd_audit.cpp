#ifdef NDEBUG
#error Assertions required
#endif

// Independent Clean-Room C++20 + GMP TDD Quiet-Closure & Generating-Polynomial Auditor
// Verifies from scratch (ZERO reuse of fast.hpp or exact_pawn_bounds.cpp!):
//   1. Structural validity of every .tdd DAG (48 levels, exact depth discipline, canonical root).
//   2. Exact GMP base-2^80 polynomial recount + independent 17-bin DP histogram.
//   3. Exact language equality L(stored_tdd) == Q(seed_words) by independently constructing
//      the quiet-pawn-advance closure Q(S) on 8 files x 6 ranks (ranks 2..7) from scratch!

#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <gmpxx.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct Node {
    int h;
    int c[3];
    bool operator==(const Node& o) const noexcept {
        return h == o.h && c[0] == o.c[0] && c[1] == o.c[1] && c[2] == o.c[2];
    }
};

struct NodeHash {
    size_t operator()(const Node& n) const noexcept {
        uint64_t x = (uint64_t(n.h) << 48) ^ (uint64_t(n.c[0]) << 32) ^
                     (uint64_t(n.c[1]) << 16) ^ uint64_t(n.c[2]);
        x ^= x >> 33; x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL;
        return size_t(x ^ (x >> 33));
    }
};

struct PairHash {
    size_t operator()(std::pair<int, int> p) const noexcept {
        uint64_t x = (uint64_t(uint32_t(p.first)) << 32) | uint32_t(p.second);
        x ^= x >> 33; x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33;
        return size_t(x);
    }
};

struct CleanTDD {
    std::vector<Node> nodes; // 0 = false, 1 = true (both at h=48)
    std::unordered_map<Node, int, NodeHash> uniq;
    std::unordered_map<std::pair<int, int>, int, PairHash> union_memo;

    CleanTDD() {
        nodes.push_back(Node{48, {0, 0, 0}});
        nodes.push_back(Node{48, {1, 1, 1}});
    }

    int mk(int h, int c0, int c1, int c2) {
        if (c0 == 0 && c1 == 0 && c2 == 0) return 0;
        Node n{h, {c0, c1, c2}};
        auto it = uniq.find(n);
        if (it != uniq.end()) return it->second;
        int id = int(nodes.size());
        nodes.push_back(n);
        uniq.emplace(n, id);
        return id;
    }

    int join(int a, int b) {
        if (a == 0) return b;
        if (b == 0) return a;
        if (a == b) return a;
        if (a > b) std::swap(a, b);
        auto it = union_memo.find({a, b});
        if (it != union_memo.end()) return it->second;
        const Node& na = nodes[a];
        const Node& nb = nodes[b];
        assert(na.h == nb.h && na.h < 48);
        int res = mk(na.h, join(na.c[0], nb.c[0]), join(na.c[1], nb.c[1]), join(na.c[2], nb.c[2]));
        union_memo.emplace(std::pair<int, int>{a, b}, res);
        return res;
    }

    int from_word(const std::string& w) {
        assert(w.size() == 48);
        int cur = 1;
        for (int h = 47; h >= 0; --h) {
            int d = w[h] - '0';
            assert(d >= 0 && d <= 2);
            int c[3] = {0, 0, 0};
            c[d] = cur;
            cur = mk(h, c[0], c[1], c[2]);
        }
        return cur;
    }

    // One-file quiet closure on a single 6-rank file (ranks r=0..5 representing chess ranks 2..7):
    //   - White pawn ('1') at r in 0..4 can step to r+1 if r+1 is empty ('0')
    //   - White pawn ('1') at r == 5 (rank 7) can promote and vanish -> '0'
    //   - Black pawn ('2') at r in 1..5 can step to r-1 if r-1 is empty ('0')
    //   - Black pawn ('2') at r == 0 (rank 2) can promote and vanish -> '0'
    // Because files are completely independent for quiet pawn advances, we can compute
    // the exact 3^6 = 729-state reachability table per file and apply it level-by-level!
    int close_quiet(int root) {
        static std::array<std::vector<int>, 729> file_reach;
        static bool init = false;
        if (!init) {
            for (int code = 0; code < 729; ++code) {
                // BFS from code
                std::array<bool, 729> vis{};
                std::vector<int> q;
                vis[code] = true;
                q.push_back(code);
                for (size_t qi = 0; qi < q.size(); ++qi) {
                    int s = q[qi];
                    int d[6];
                    int tmp = s;
                    for (int r = 0; r < 6; ++r) { d[r] = tmp % 3; tmp /= 3; }
                    auto push_state = [&]() {
                        int nc = 0, p = 1;
                        for (int r = 0; r < 6; ++r) { nc += d[r] * p; p *= 3; }
                        if (!vis[nc]) { vis[nc] = true; q.push_back(nc); }
                    };
                    for (int r = 0; r < 6; ++r) {
                        if (d[r] == 1) { // White pawn
                            if (r == 5) {
                                d[5] = 0; push_state(); d[5] = 1;
                            } else if (d[r + 1] == 0) {
                                d[r] = 0; d[r + 1] = 1; push_state(); d[r] = 1; d[r + 1] = 0;
                            }
                        } else if (d[r] == 2) { // Black pawn
                            if (r == 0) {
                                d[0] = 0; push_state(); d[0] = 2;
                            } else if (d[r - 1] == 0) {
                                d[r] = 0; d[r - 1] = 2; push_state(); d[r] = 2; d[r - 1] = 0;
                            }
                        }
                    }
                }
                file_reach[code] = std::move(q);
            }
            init = true;
        }

        // Apply file_reach recursively file by file (file boundary at h = 0, 6, 12, ..., 42)
        std::unordered_map<int, int> memo;
        auto close_rec = [&](auto&& self, int u) -> int {
            if (u <= 1) return u;
            auto it = memo.find(u);
            if (it != memo.end()) return it->second;
            int base_h = nodes[u].h;
            assert(base_h % 6 == 0);

            // Enumerate all 6-symbol paths from u to the next file boundary (base_h + 6)
            std::array<int, 729> out_cont{};
            out_cont.fill(0);

            auto collect = [&](auto&& col_rec, int cur, int step, int code, int pow3) -> void {
                if (cur == 0) return;
                if (step == 6) {
                    int closed_tail = self(self, cur);
                    for (int dst : file_reach[code]) {
                        out_cont[dst] = join(out_cont[dst], closed_tail);
                    }
                    return;
                }
                const Node& nd = nodes[cur];
                assert(nd.h == base_h + step);
                for (int sym = 0; sym < 3; ++sym) {
                    if (nd.c[sym]) col_rec(col_rec, nd.c[sym], step + 1, code + sym * pow3, pow3 * 3);
                }
            };
            collect(collect, u, 0, 0, 1);

            // Rebuild 6-level sub-DAG from out_cont[0..728]
            auto build = [&](auto&& bld_rec, int step, int code, int pow3) -> int {
                if (step == 6) return out_cont[code];
                int c0 = bld_rec(bld_rec, step + 1, code + 0 * pow3, pow3 * 3);
                int c1 = bld_rec(bld_rec, step + 1, code + 1 * pow3, pow3 * 3);
                int c2 = bld_rec(bld_rec, step + 1, code + 2 * pow3, pow3 * 3);
                return mk(base_h + step, c0, c1, c2);
            };
            int res = build(build, 0, 0, 1);
            memo.emplace(u, res);
            return res;
        };
        return close_rec(close_rec, root);
    }

    int load_external_tdd(const std::string& path, std::array<mpz_class, 17>& out_hist,
                          mpz_class& out_total, int& out_raw_nodes) {
        std::ifstream in(path);
        if (!in) throw std::runtime_error("Cannot open TDD: " + path);
        int n_vars = 0, n_nodes = 0, n_roots = 0;
        in >> n_vars >> n_nodes >> n_roots;
        assert(n_vars == 48 && n_roots == 1 && n_nodes >= 2);
        out_raw_nodes = n_nodes;

        std::vector<int> depth(n_nodes, 48);
        std::vector<int> map_id(n_nodes, 0);
        map_id[0] = 0;
        map_id[1] = 1;

        // Also compute GMP base-2^80 polynomial AND independent 17-bin DP
        std::vector<mpz_class> poly(n_nodes);
        poly[0] = 0;
        poly[1] = 1;
        std::vector<std::array<mpz_class, 17>> dp(n_nodes);
        dp[1][0] = 1;

        for (int i = 2; i < n_nodes; ++i) {
            int h, a, b, c;
            in >> h >> a >> b >> c;
            assert(h >= 0 && h < 48);
            for (int ch : {a, b, c}) {
                assert(ch >= 0 && ch < i);
                assert(ch == 0 || depth[ch] == h + 1);
            }
            depth[i] = h;
            map_id[i] = mk(h, map_id[a], map_id[b], map_id[c]);

            mpz_class shifted = poly[b] + poly[c];
            shifted <<= 80;
            poly[i] = poly[a] + shifted;

            for (int p = 0; p <= 16; ++p) {
                dp[i][p] = dp[a][p] + (p > 0 ? dp[b][p - 1] + dp[c][p - 1] : mpz_class(0));
            }
        }
        int root = -1;
        std::string tok;
        while (in >> tok) root = std::stoi(tok);
        assert(root >= 0 && root < n_nodes && depth[root] == 0);

        // Extract coefficients from base-2^80 polynomial and verify exact match with 17-bin DP!
        mpz_class mask = (mpz_class(1) << 80) - 1;
        mpz_class cur = poly[root];
        out_total = 0;
        for (int p = 0; p <= 16; ++p) {
            mpz_class coeff = cur & mask;
            assert(coeff == dp[root][p]);
            out_hist[p] = coeff;
            out_total += coeff;
            cur >>= 80;
        }
        assert(cur == 0);
        return map_id[root];
    }
};

static void verify_one_tdd(const std::string& label, const std::string& txt_path,
                           const std::string& tdd_path, const std::string& exp_total,
                           const std::array<std::string, 5>& exp_12to16) {
    CleanTDD g;
    std::ifstream in(txt_path);
    if (!in) throw std::runtime_error("Cannot open " + txt_path);
    int seed_root = 0;
    size_t n_words = 0;
    std::string w;
    while (in >> w) {
        seed_root = g.join(seed_root, g.from_word(w));
        n_words++;
    }
    int closed_root = g.close_quiet(seed_root);

    std::array<mpz_class, 17> hist;
    mpz_class total;
    int raw_nodes = 0;
    int loaded_root = g.load_external_tdd(tdd_path, hist, total, raw_nodes);

    // Canonical DAG uniqueness guarantees loaded_root == closed_root iff languages are IDENTICAL!
    if (loaded_root != closed_root) {
        throw std::runtime_error(label + ": LANGUAGE MISMATCH between stored .tdd and clean-room Q(S)!");
    }

    for (int p = 0; p <= 11; ++p) assert(hist[p] == 0);
    assert(total.get_str() == exp_total);
    for (int k = 0; k < 5; ++k) {
        assert(hist[12 + k].get_str() == exp_12to16[k]);
    }
    std::cout << "  " << label << ": EXACT LANGUAGE EQUALITY L(tdd)==Q(" << n_words
              << " seeds) | nodes=" << raw_nodes << " | total=" << total.get_str()
              << " | 13p=" << hist[13].get_str() << " | 14p=" << hist[14].get_str()
              << " | 15p=" << hist[15].get_str() << " | 16p=" << hist[16].get_str() << " | PASS\n";
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::cout << "========================================================================\n";
    std::cout << "SA-45 CLEAN-ROOM C++20 + GMP TDD QUIET-CLOSURE & POLYNOMIAL AUDITOR\n";
    std::cout << "========================================================================\n";

    const std::string T31 = "/Users/computer/checkmate-work/tracks/t31_14to16_interruptions/";
    verify_one_tdd("bdd_L3_sa31_all",
                   T31 + "bdd_L3_sa31_all.txt", T31 + "bdd_L3_sa31_all.tdd",
                   "247418296875",
                   {"0", "364500000", "8629031250", "69452437500", "168972328125"});
    verify_one_tdd("bdd_L3_branchII_III",
                   T31 + "bdd_L3_branchII_III.txt", T31 + "bdd_L3_branchII_III.tdd",
                   "212961656250",
                   {"0", "364500000", "8629031250", "64896187500", "139071937500"});
    verify_one_tdd("bdd_L3_b2_rem286_only",
                   T31 + "bdd_L3_b2_rem286_only.txt", T31 + "bdd_L3_b2_rem286_only.tdd",
                   "23613609375",
                   {"0", "30375000", "753890625", "6237000000", "16592343750"});

    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "ALL 3 TDD FILES CLEAN-ROOM VERIFIED (EXACT Q(S) EQUALITY + GMP POLY + DP) IN " << dt << "s! PASS.\n";
    return 0;
}
