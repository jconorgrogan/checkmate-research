// Completely independent geometric checkmate enumerator (NO cover_mask pruning,
// NO bitboard attack tables — uses direct coordinate geometry + escape-branching
// verification) to independently cross-check enum6_scan on diverse inventories!
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

namespace indep2 {

enum Piece : int { EMPTY = 0, P = 1, N = 2, B = 3, R = 4, Q = 5, K = 6, p = 7, n = 8, b = 9, r = 10, q = 11, k = 12 };
const std::string TYPES = ".PNBRQKpnbrqk";
inline int col(int z) { return z > 6; }
inline int typ(int z) { return z > 6 ? z - 6 : z; }
inline int sgn(int x) { return (x > 0) - (x < 0); }

bool attacks(const int bd[64], int from, int to) {
    int pc = bd[from];
    if (!pc || from == to) return false;
    int f1 = from & 7, r1 = from >> 3, f2 = to & 7, r2 = to >> 3;
    int df = f2 - f1, dr = r2 - r1, t = typ(pc);
    if (t == P) return dr == (col(pc) ? -1 : 1) && std::abs(df) == 1;
    if (t == N) return std::abs(df * dr) == 2;
    if (t == K) return std::max(std::abs(df), std::abs(dr)) == 1;
    if (t == B && std::abs(df) != std::abs(dr)) return false;
    if (t == R && df != 0 && dr != 0) return false;
    if (t == Q && df != 0 && dr != 0 && std::abs(df) != std::abs(dr)) return false;
    int sf = sgn(df), sr = sgn(dr);
    int f = f1 + sf, rk = r1 + sr;
    while (f != f2 || rk != r2) {
        if (bd[(rk << 3) | f]) return false;
        f += sf; rk += sr;
    }
    return true;
}

bool in_check(const int bd[64], int side, int ksq) {
    for (int sq = 0; sq < 64; sq++) {
        if (bd[sq] && col(bd[sq]) != side && attacks(bd, sq, ksq)) return true;
    }
    return false;
}

bool is_mate(const int bd_in[64], int wk, int bk, int u1, int u2) {
    int bd[64];
    std::memcpy(bd, bd_in, sizeof(bd));
    if (in_check(bd, 0, wk)) return false;
    if (!in_check(bd, 1, bk)) return false;

    int bsqs[3] = {bk, u1, u2};
    for (int idx = 0; idx < 3; idx++) {
        int from = bsqs[idx], pc = bd[from], t = typ(pc);
        int f1 = from & 7, r1 = from >> 3;
        // Generate pseudo-legal moves by piece type directly via coordinates
        auto try_to = [&](int to) -> bool {
            if (bd[to] && col(bd[to]) == 1) return false;
            int saved = bd[to];
            bd[from] = 0;
            bd[to] = (t == P && (to >> 3) == 0) ? q : pc;
            int nbk = (idx == 0) ? to : bk;
            bool ok = !in_check(bd, 1, nbk);
            bd[from] = pc;
            bd[to] = saved;
            return ok;
        };
        if (t == K) {
            for (int df = -1; df <= 1; df++)
                for (int dr = -1; dr <= 1; dr++) {
                    if (!df && !dr) continue;
                    int nf = f1 + df, nr = r1 + dr;
                    if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8 && try_to((nr << 3) | nf)) return false;
                }
        } else if (t == P) {
            int s1 = ((r1 - 1) << 3) | f1;
            if (!bd[s1]) {
                if (try_to(s1)) return false;
                if (r1 == 6) {
                    int s2 = (4 << 3) | f1;
                    if (!bd[s2] && try_to(s2)) return false;
                }
            }
            for (int df : {-1, 1}) {
                int nf = f1 + df;
                if (nf >= 0 && nf < 8) {
                    int cap = ((r1 - 1) << 3) | nf;
                    if (bd[cap] && col(bd[cap]) == 0 && try_to(cap)) return false;
                }
            }
        } else if (t == N) {
            static const int dN[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
            for (auto &d : dN) {
                int nf = f1 + d[0], nr = r1 + d[1];
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8 && try_to((nr << 3) | nf)) return false;
            }
        } else {
            static const int dB[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
            static const int dR[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
            if (t == B || t == Q) {
                for (auto &d : dB) {
                    int nf = f1 + d[0], nr = r1 + d[1];
                    while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                        int to = (nr << 3) | nf;
                        if (bd[to] && col(bd[to]) == 1) break;
                        if (try_to(to)) return false;
                        if (bd[to]) break;
                        nf += d[0]; nr += d[1];
                    }
                }
            }
            if (t == R || t == Q) {
                for (auto &d : dR) {
                    int nf = f1 + d[0], nr = r1 + d[1];
                    while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                        int to = (nr << 3) | nf;
                        if (bd[to] && col(bd[to]) == 1) break;
                        if (try_to(to)) return false;
                        if (bd[to]) break;
                        nf += d[0]; nr += d[1];
                    }
                }
            }
        }
    }
    return true;
}

bool geom_hits_empty(int pc, int from, int to) {
    if (from == to) return false;
    int df = (to & 7) - (from & 7), dr = (to >> 3) - (from >> 3), t = typ(pc);
    if (t == P) return dr == 1 && std::abs(df) == 1;
    if (t == N) return std::abs(df * dr) == 2;
    if (t == B) return std::abs(df) == std::abs(dr);
    return false;
}

// Completely independent geometric count: fix (bk, s1, s2, u1, u2), then ONLY test wk squares that are
// adjacent to EVERY unblocked, unattacked neighbor of bk (computed directly via coordinate attacks!).
long long count_indep(const std::string &id) {
    int w1 = TYPES.find(id[0]), w2 = TYPES.find(id[1]);
    int d1 = TYPES.find(id[2]), d2 = TYPES.find(id[3]);
    int r1_lo = (typ(w1) == P) ? 8 : 0, r1_hi = (typ(w1) == P) ? 56 : 64;
    int r2_lo = (typ(w2) == P) ? 8 : 0, r2_hi = (typ(w2) == P) ? 56 : 64;
    int u1_lo = (typ(d1) == P) ? 8 : 0, u1_hi = (typ(d1) == P) ? 56 : 64;
    int u2_lo = (typ(d2) == P) ? 8 : 0, u2_hi = (typ(d2) == P) ? 56 : 64;

    long long total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int bk = 0; bk < 64; bk++) {
        int bkf = bk & 7, bkr = bk >> 3;
        int nbrs[8], nnbr = 0;
        for (int df = -1; df <= 1; df++)
            for (int dr = -1; dr <= 1; dr++) {
                if (!df && !dr) continue;
                int nf = bkf + df, nr = bkr + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) nbrs[nnbr++] = (nr << 3) | nf;
            }

        int bd[64] = {};
        bd[bk] = k;
        for (int s1 = r1_lo; s1 < r1_hi; s1++) {
            if (s1 == bk) continue;
            bool c1 = geom_hits_empty(w1, s1, bk);
            bd[s1] = w1;
            int s2_start = (w1 == w2) ? (s1 + 1) : r2_lo;
            for (int s2 = s2_start; s2 < r2_hi; s2++) {
                if (s2 == bk || s2 == s1) continue;
                if (!c1 && !geom_hits_empty(w2, s2, bk)) continue;
                bd[s2] = w2;
                for (int u1 = u1_lo; u1 < u1_hi; u1++) {
                    if (bd[u1]) continue;
                    bd[u1] = d1;
                    int u2_start = (d1 == d2) ? (u1 + 1) : u2_lo;
                    for (int u2 = u2_start; u2 < u2_hi; u2++) {
                        if (bd[u2]) continue;
                        bd[u2] = d2;
                        if (attacks(bd, s1, bk) || attacks(bd, s2, bk)) {
                            // Remove bk temporarily so slider x-rays through bk are properly counted!
                            bd[bk] = 0;
                            int open[8], nopen = 0;
                            for (int ni = 0; ni < nnbr; ni++) {
                                int sq = nbrs[ni];
                                if (sq == u1 || sq == u2) continue;
                                if (attacks(bd, s1, sq) || attacks(bd, s2, sq)) continue;
                                open[nopen++] = sq;
                            }
                            bd[bk] = k;
                            // Intersect bounding box of White king squares adjacent to all open[]
                            int f_lo = 0, f_hi = 7, r_lo = 0, r_hi = 7;
                            for (int oi = 0; oi < nopen; oi++) {
                                int of = open[oi] & 7, ork = open[oi] >> 3;
                                f_lo = std::max(f_lo, of - 1); f_hi = std::min(f_hi, of + 1);
                                r_lo = std::max(r_lo, ork - 1); r_hi = std::min(r_hi, ork + 1);
                            }
                            for (int rk = r_lo; rk <= r_hi; rk++) {
                                for (int fl = f_lo; fl <= f_hi; fl++) {
                                    int wk = (rk << 3) | fl;
                                    if (bd[wk]) continue;
                                    if (std::max(std::abs(fl - bkf), std::abs(rk - bkr)) <= 1) continue;
                                    bd[wk] = K;
                                    if (is_mate(bd, wk, bk, u1, u2)) {
                                        int poss = 0;
                                        if (bk == 60) {
                                            if (d1 == r && u1 == 56) poss |= 4;
                                            if (d1 == r && u1 == 63) poss |= 8;
                                            if (d2 == r && u2 == 56) poss |= 4;
                                            if (d2 == r && u2 == 63) poss |= 8;
                                        }
                                        total += (1 << __builtin_popcount(poss));
                                    }
                                    bd[wk] = 0;
                                }
                            }
                        }
                        bd[u2] = 0;
                    }
                    bd[u1] = 0;
                }
                bd[s2] = 0;
            }
            bd[s1] = 0;
        }
    }
    return total;
}

}  // namespace indep2

int main() {
    std::vector<std::pair<std::string, long long>> ref = {
        {"BPqq", 56414},
        {"BPrr", 115502},
        {"BPrq", 163786},
        {"BNqq", 118248},
        {"BBqq", 180592},
        {"BPpp", 345800},
        {"BBrr", 436509},
        {"BNrr", 298082},
    };
    int fails = 0;
    for (const auto &[id, exp] : ref) {
        auto t0 = std::chrono::steady_clock::now();
        long long got = indep2::count_indep(id);
        double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        bool ok = (got == exp);
        if (!ok) fails++;
        std::cout << (ok ? "PASS " : "FAIL ") << id << " indep_geom=" << got << " expected=" << exp
                  << " (" << std::fixed << std::setprecision(2) << secs << "s)" << std::endl;
    }
    std::cout << "Independent enumerator cross-check: " << (ref.size() - fails) << "/" << ref.size() << " EXACT MATCH\n";
    return fails ? 1 : 0;
}
