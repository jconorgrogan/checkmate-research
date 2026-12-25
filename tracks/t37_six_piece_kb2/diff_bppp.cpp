#include "chess6.hpp"
#include <set>
using namespace c6;

// Copy of indep2::is_mate to diff directly on BPpp!
inline int sgn2(int x) { return (x > 0) - (x < 0); }
bool attacks2(const int bd[64], int from, int to) {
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
    int sf = sgn2(df), sr = sgn2(dr);
    int f = f1 + sf, rk = r1 + sr;
    while (f != f2 || rk != r2) {
        if (bd[(rk << 3) | f]) return false;
        f += sf; rk += sr;
    }
    return true;
}
bool in_check2(const int bd[64], int side, int ksq) {
    for (int sq = 0; sq < 64; sq++)
        if (bd[sq] && col(bd[sq]) != side && attacks2(bd, sq, ksq)) return true;
    return false;
}
bool is_mate2(const Position &f) {
    int bd[64] = {};
    for (int i = 0; i < 6; i++) bd[f.s[i]] = f.h[i];
    if (in_check2(bd, 0, f.s[0])) return false;
    if (!in_check2(bd, 1, f.s[1])) return false;
    int bsqs[3] = {f.s[1], f.s[4], f.s[5]};
    for (int idx = 0; idx < 3; idx++) {
        int from = bsqs[idx], pc = bd[from], t = typ(pc);
        int f1 = from & 7, r1 = from >> 3;
        auto try_to = [&](int to) -> bool {
            if (bd[to] && col(bd[to]) == 1) return false;
            int saved = bd[to];
            bd[from] = 0;
            bd[to] = (t == P && (to >> 3) == 0) ? q : pc;
            int nbk = (idx == 0) ? to : f.s[1];
            bool ok = !in_check2(bd, 1, nbk);
            bd[from] = pc; bd[to] = saved;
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
        }
    }
    return true;
}

int main() {
    setup_tables();
    Position f;
    f.n0 = 6; f.h[0] = K; f.h[1] = k; f.h[2] = B; f.h[3] = P; f.h[4] = p; f.h[5] = p;
    int diff_mate = 0, diff_prune = 0;
    for (int c = 0; c < 64; c++) {
        f.s[1] = c;
        U is = ~bit(c);
        while (is) {
            int i = pop(is); f.s[2] = i;
            bool ic = (checks[B][c] & bit(i)) != 0;
            U js = PAWN_MASK & ~(bit(c) | bit(i));
            if (!ic) js &= checks[P][c];
            while (js) {
                int j = pop(js); f.s[3] = j;
                U cij = bit(c) | bit(i) | bit(j);
                U us = PAWN_MASK & ~cij;
                while (us) {
                    int u = pop(us); f.s[4] = u;
                    U vs = PAWN_MASK & ~(cij | bit(u)) & ~(bit(u) | (bit(u) - 1));
                    while (vs) {
                        int v = pop(vs); f.s[5] = v;
                        U uv = bit(u) | bit(v);
                        U attacked = cover_mask(B, i, bit(j) | uv) | cover_mask(P, j, bit(i) | uv) | uv;
                        if (!(attacked & bit(c))) continue;
                        U kings = ~(cij | uv | att[k][c]);
                        U open = att[k][c] & ~attacked;
                        while (open && kings) kings &= att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings); f.s[0] = a;
                            if (!f.mating()) continue;
                            if (!is_mate2(f)) {
                                if (diff_mate < 5) std::cout << "DIFF_MATE: " << f.to_fen() << "\n";
                                diff_mate++;
                            } else {
                                // Check indep2's open[] bounding box!
                                int bd[64] = {};
                                bd[c] = k; bd[i] = B; bd[j] = P; bd[u] = p; bd[v] = p;
                                int bkf = c & 7, bkr = c >> 3;
                                int f_lo = 0, f_hi = 7, r_lo = 0, r_hi = 7;
                                for (int df = -1; df <= 1; df++)
                                    for (int dr = -1; dr <= 1; dr++) {
                                        if (!df && !dr) continue;
                                        int nf = bkf + df, nr = bkr + dr;
                                        if (nf < 0 || nf >= 8 || nr < 0 || nr >= 8) continue;
                                        int sq = (nr << 3) | nf;
                                        if (sq == u || sq == v) continue;
                                        if (attacks2(bd, i, sq) || attacks2(bd, j, sq)) continue;
                                        f_lo = std::max(f_lo, nf - 1); f_hi = std::min(f_hi, nf + 1);
                                        r_lo = std::max(r_lo, nr - 1); r_hi = std::min(r_hi, nr + 1);
                                    }
                                int af = a & 7, ar = a >> 3;
                                if (af < f_lo || af > f_hi || ar < r_lo || ar > r_hi) {
                                    if (diff_prune < 5) std::cout << "DIFF_PRUNE: " << f.to_fen() << "\n";
                                    diff_prune++;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    std::cout << "diff_mate=" << diff_mate << " diff_prune=" << diff_prune << "\n";
    return 0;
}
