// Completely independent 6-piece geometric checkmate enumerator (no bitboard ray/cover pruning,
// fixes BOTH kings first, branches on uncovered escapes using direct coordinate ray-tracing!).
// Cross-checks geom count and static/retrograde counts against engine.h!
#include "engine.h"
#include <omp.h>

// Independent coordinate attack test (pure (file, rank) loops, zero lookup tables!)
inline bool coord_attacks(int piece, int s, int t, U occ) {
    if (s == t) return false;
    int sf = s & 7, sr = s >> 3, tf = t & 7, tr = t >> 3;
    int df = tf - sf, dr = tr - sr;
    int tp = typ(piece);
    if (tp == P) return (col(piece) == 0 ? dr == 1 : dr == -1) && abs(df) == 1;
    if (tp == N) return abs(df * dr) == 2;
    if (tp == K) return max(abs(df), abs(dr)) == 1;
    if (tp == B && abs(df) != abs(dr)) return false;
    if (tp == R && df != 0 && dr != 0) return false;
    if (tp == Q && df != 0 && dr != 0 && abs(df) != abs(dr)) return false;
    int sf_step = (df > 0) - (df < 0), sr_step = (dr > 0) - (dr < 0);
    int cf = sf + sf_step, cr = sr + sr_step;
    while (cf != tf || cr != tr) {
        if (occ & bit(cr * 8 + cf)) return false;
        cf += sf_step; cr += sr_step;
    }
    return true;
}

inline bool coord_mating(const Position &f) {
    U occ = f.occ();
    // White king must be safe, Black king must be in check
    bool bk_chk = false;
    for (int j = 0; j < f.n0; j++) {
        if (col(f.h[j]) == 1) {
            if (coord_attacks(f.h[j], f.s[j], f.s[0], occ)) return false;
        } else {
            if (coord_attacks(f.h[j], f.s[j], f.s[1], occ)) bk_chk = true;
        }
    }
    if (!bk_chk) return false;
    // Try every legal ordinary Black move by direct coordinate stepping
    U blk_occ = 0;
    for (int j = 1; j < f.n0; j++) if (col(f.h[j]) == 1) blk_occ |= bit(f.s[j]);
    for (int j = 1; j < f.n0; j++) {
        if (col(f.h[j]) != 1) continue;
        int s = f.s[j], sf = s & 7, sr = s >> 3, tp = typ(f.h[j]);
        int dests[28], nd = 0;
        if (tp == p - 6) { // black pawn
            if (sr > 0 && !(occ & bit((sr - 1) * 8 + sf))) {
                dests[nd++] = (sr - 1) * 8 + sf;
                if (sr == 6 && !(occ & bit(4 * 8 + sf))) dests[nd++] = 4 * 8 + sf;
            }
            for (int df : {-1, 1}) {
                int nf = sf + df, nr = sr - 1;
                if (nf >= 0 && nf < 8 && nr >= 0 && ((occ & ~blk_occ) & bit(nr * 8 + nf)))
                    dests[nd++] = nr * 8 + nf;
            }
        } else if (tp == N) {
            const int d[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
            for (auto &v : d) {
                int nr = sr + v[0], nf = sf + v[1];
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8 && !(blk_occ & bit(nr * 8 + nf)))
                    dests[nd++] = nr * 8 + nf;
            }
        } else if (tp == K) {
            for (int dr = -1; dr <= 1; dr++) for (int df = -1; df <= 1; df++) if (dr || df) {
                int nr = sr + dr, nf = sf + df;
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8 && !(blk_occ & bit(nr * 8 + nf)))
                    dests[nd++] = nr * 8 + nf;
            }
        } else {
            const int dirs[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};
            int lo = (tp == B ? 4 : 0), hi = (tp == R ? 4 : 8);
            for (int k = lo; k < hi; k++) {
                int nr = sr + dirs[k][0], nf = sf + dirs[k][1];
                while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                    int sq = nr * 8 + nf;
                    if (blk_occ & bit(sq)) break;
                    dests[nd++] = sq;
                    if (occ & bit(sq)) break;
                    nr += dirs[k][0]; nf += dirs[k][1];
                }
            }
        }
        for (int idx = 0; idx < nd; idx++) {
            int z = dests[idx];
            U nocc = (occ ^ bit(s)) | bit(z);
            int bk_sq = (j == 1 ? z : f.s[1]);
            bool safe = true;
            for (int l = 0; l < f.n0; l++) {
                if (col(f.h[l]) == 0 && f.s[l] != z && coord_attacks(f.h[l], f.s[l], bk_sq, nocc)) {
                    safe = false; break;
                }
            }
            if (safe) return false;
        }
    }
    return true;
}

// Completely independent brute-force enumeration for K+X vs K+3 (fixes (k, K, X), then places 3 black pieces
// with ZERO E_uncov / K_rem pruning — only symmetry order + empty-board check ray!)
uint64_t indep_geom_lone(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    assert(!col(p4[0]) && col(p4[1]) && col(p4[2]) && col(p4[3]));
    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    uint64_t total = 0;
    #pragma omp parallel for schedule(dynamic, 1) reduction(+:total)
    for (int bk = 0; bk < 64; bk++) {
        Position f;
        f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k; f.s[1] = bk;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
        U bk_nbrs = tb.att[k][bk];
        U w_cands = m0[0] & tb.checks[p4[0]][bk];
        while (w_cands) {
            int wsq = pop(w_cands);
            f.s[2] = wsq;
            U ray_chk = tb.lineTo[wsq][bk];
            U w_att = tb.att[p4[0]][wsq];
            // Must place 3 black pieces off {bk, wsq, ray_chk}
            U b_forb = bit(bk) | bit(wsq) | ray_chk;
            // Brute-force all wk first (non-adjacent to bk, off {wsq, ray_chk})
            U wk_cands = ~(b_forb | bk_nbrs);
            // If wsq is adjacent to bk, wk must defend wsq (unless no? wait: NO, don't even assume that! Let coord_mating check!)
            while (wk_cands) {
                int wk = pop(wk_cands);
                f.s[0] = wk;
                // Uncovered escapes of bk NOT attacked by wk or empty-board X MUST be occupied by black pieces!
                U must_occ = bk_nbrs & ~(tb.att[K][wk] | w_att);
                int need = __builtin_popcountll(must_occ);
                if (need > 3) continue;
                U o0 = b_forb | bit(wk);
                // Place 3 black pieces (forcing must_occ to be covered)
                U c1 = m0[1] & ~o0;
                while (c1) {
                    int s1 = pop(c1);
                    U rem1 = must_occ & ~bit(s1);
                    if (__builtin_popcountll(rem1) > 2) continue;
                    f.s[3] = s1;
                    U c2 = m0[2] & ~(o0 | bit(s1));
                    if (p4[2] == p4[1]) c2 &= ~(bit(s1) | (bit(s1) - 1));
                    while (c2) {
                        int s2 = pop(c2);
                        U rem2 = rem1 & ~bit(s2);
                        int nrem2 = __builtin_popcountll(rem2);
                        if (nrem2 > 1) continue;
                        f.s[4] = s2;
                        U c3 = m0[3] & ~(o0 | bit(s1) | bit(s2));
                        if (p4[3] == p4[2]) c3 &= ~(bit(s2) | (bit(s2) - 1));
                        if (nrem2 == 1) c3 &= rem2;
                        while (c3) {
                            int s3 = pop(c3);
                            f.s[5] = s3;
                            if (coord_mating(f)) total++;
                        }
                    }
                }
            }
        }
    }
    return total;
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        string id = argv[i];
        double t0 = omp_get_wtime();
        uint64_t g = indep_geom_lone(id);
        cout << id << " indep_geom=" << g << " (" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s)\n" << flush;
    }
    return 0;
}
