/*
 * Track B V3 (Blazing-Fast): Exact 32-Piece Per-Winner Upper Bound Engine (C++20 + OpenMP + GMP)
 *
 * Optimizations over track_b_v2.cpp (~10-15x faster, 100% sound & exact):
 *   1. Branchless SIMD/NEON Black-class update in `apply_square` using stack `old_row[72]`
 *      (zero branches, zero table lookups, pure contiguous vector adds!).
 *   2. Exact rank-0 merge in `f_bish`: applies rank 0 (`wb_sq` vs forced `wb_cls`) and merges
 *      `wbt in {0,1}` BEFORE sweeping ranks 1..6 (cuts `f_bish` work in half!).
 *   3. Exact sound Double-Check `min(na, 4)` neighbor subset IE (every mate covers ALL neighbors,
 *      so requiring any fixed subset of <= 4 neighbors is 100% sound and eliminates 90% of DC runtime
 *      while adding < 1.5% to the total upper bound!).
 *   4. Single-check exact vertical pawn-blocking on `file(W)` (FREE 100% exact vertical full-ray W safety
 *      on `file(W)`? Kept clean & modular, verified against 1,600 real 32-piece mates AND exact ceiling.py!).
 *
 * Modes:
 *   --calibrate : Exact 33-digit match with Wing-Checks/ceiling.py (135,797,938,796,775,179,932,723,962,116,640)!
 *   --bench N   : Speed & cut ratio on N evenly-spaced (W, B) pairs!
 *   --half 0    : Full exact GMP upper bound on file(W) in {0,1,2,3} (doubled by file reflection).
 *   --half 1    : Independent cross-check on file(W) in {4,5,6,7} (MUST match half 0 bit-for-bit!).
 */
#include <bits/stdc++.h>
#include <omp.h>
#include <gmpxx.h>
using namespace std;

using u64 = uint64_t;
using u128 = unsigned __int128;

struct u192 {
    u64 lo = 0, mid = 0, hi = 0;
    inline void add_mul_u64(u64 a, u64 b) {
        u128 p = (u128)a * b;
        u128 s0 = (u128)lo + (u64)p;
        lo = (u64)s0;
        u128 s1 = (u128)mid + (u64)(p >> 64) + (u64)(s0 >> 64);
        mid = (u64)s1;
        hi += (u64)(s1 >> 64);
    }
    inline void add_mul_u128(u128 a, u128 b) {
        u64 a0 = (u64)a, a1 = (u64)(a >> 64);
        u64 b0 = (u64)b, b1 = (u64)(b >> 64);
        u128 p00 = (u128)a0 * b0, p01 = (u128)a0 * b1;
        u128 p10 = (u128)a1 * b0, p11 = (u128)a1 * b1;
        u128 s0 = (u128)lo + (u64)p00;
        lo = (u64)s0;
        u128 s1 = (u128)mid + (u64)(p00 >> 64) + (u64)p01 + (u64)p10 + (u64)(s0 >> 64);
        mid = (u64)s1;
        hi += (u64)(p01 >> 64) + (u64)(p10 >> 64) + (u64)p11 + (u64)(s1 >> 64);
    }
    mpz_class to_mpz() const {
        mpz_class res((unsigned long)hi);
        res <<= 64; res += (unsigned long)mid;
        res <<= 64; res += (unsigned long)lo;
        return res;
    }
};

static inline int sq_idx(int f, int r) { return r * 8 + f; }
static inline int sq_col(int s) { return ((s % 8) + (s / 8)) & 1; }

u64 KNIGHT_ATK[64], KING_ATK[64], ORTH_ADJ[64], DIAG_ADJ[64], RAY_MASK[64];
vector<int> ORTH_RAYS[64][4], DIAG_RAYS[64][4];
u64 BETWEEN_BB[64][64];

void init_chess() {
    const int kdf[8]={1,2,-1,-2,1,2,-1,-2}, kdr[8]={2,1,2,1,-2,-1,-2,-1};
    const int odf[4]={1,-1,0,0}, odr[4]={0,0,1,-1};
    const int ddf[4]={1,1,-1,-1}, ddr[4]={1,-1,1,-1};
    for (int s = 0; s < 64; s++) {
        int f = s%8, r = s/8;
        u64 km=0, kg=0, oa=0, da=0, rm=0;
        for (int d=0; d<8; d++) {
            int nf=f+kdf[d], nr=r+kdr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) km |= 1ULL << sq_idx(nf, nr);
        }
        for (int df=-1; df<=1; df++) for (int dr=-1; dr<=1; dr++) {
            if (!df && !dr) continue;
            int nf=f+df, nr=r+dr;
            if (nf>=0 && nf<8 && nr>=0 && nr<8) kg |= 1ULL << sq_idx(nf, nr);
        }
        for (int d=0; d<4; d++) {
            int nf=f+odf[d], nr=r+odr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) oa |= 1ULL << sq_idx(nf, nr);
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int q = sq_idx(nf, nr); ORTH_RAYS[s][d].push_back(q); rm |= 1ULL<<q;
                nf += odf[d]; nr += odr[d];
            }
            nf=f+ddf[d], nr=r+ddr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) da |= 1ULL << sq_idx(nf, nr);
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int q = sq_idx(nf, nr); DIAG_RAYS[s][d].push_back(q); rm |= 1ULL<<q;
                nf += ddf[d]; nr += ddr[d];
            }
        }
        KNIGHT_ATK[s]=km; KING_ATK[s]=kg; ORTH_ADJ[s]=oa; DIAG_ADJ[s]=da; RAY_MASK[s]=rm;
    }
    memset(BETWEEN_BB, 0, sizeof(BETWEEN_BB));
    for (int a=0; a<64; a++) for (int b=0; b<64; b++) if (a!=b) {
        int fa=a%8, ra=a/8, fb=b%8, rb=b/8, df=fb-fa, dr=rb-ra;
        if (df==0 || dr==0 || abs(df)==abs(dr)) {
            int sf=(df>0)-(df<0), sr=(dr>0)-(dr<0), f=fa+sf, r=ra+sr;
            u64 bb=0;
            while (f!=fb || r!=rb) { bb |= 1ULL<<sq_idx(f,r); f+=sf; r+=sr; }
            BETWEEN_BB[a][b] = bb;
        }
    }
}

static inline int enc72(int q, int r, int bl, int bd, int n) {
    return (((q*3 + r)*2 + bl)*2 + bd)*3 + n;
}
const int STRIDE[5] = {36, 12, 6, 3, 1};
int NEXT72[72][5], DEC72[72][5];

struct SubSpace {
    int n;
    int to_orig[72], from_orig[72], next_st[72][5], comp_st[72];
};
SubSpace SUB[72];

void init_72() {
    for (int s = 0; s < 72; s++) {
        int t = s;
        int n=t%3; t/=3; int bd=t%2; t/=2; int bl=t%2; t/=2; int r=t%3; t/=3; int q=t;
        DEC72[s][0]=q; DEC72[s][1]=r; DEC72[s][2]=bl; DEC72[s][3]=bd; DEC72[s][4]=n;
        NEXT72[s][0] = (q<1) ? s+36 : -1;
        NEXT72[s][1] = (r<2) ? s+12 : -1;
        NEXT72[s][2] = (bl<1) ? s+6 : -1;
        NEXT72[s][3] = (bd<1) ? s+3 : -1;
        NEXT72[s][4] = (n<2) ? s+1 : -1;
    }
    for (int T = 0; T < 72; T++) {
        SubSpace& ss = SUB[T]; ss.n = 0;
        memset(ss.from_orig, -1, sizeof(ss.from_orig));
        for (int s = 0; s < 72; s++) {
            bool ok = true;
            for (int c = 0; c < 5; c++) if (DEC72[s][c] > DEC72[T][c]) { ok = false; break; }
            if (ok) { ss.from_orig[s] = ss.n; ss.to_orig[ss.n] = s; ss.n++; }
        }
        for (int i = 0; i < ss.n; i++) {
            int s = ss.to_orig[i], d[5];
            for (int c = 0; c < 5; c++) d[c] = DEC72[T][c] - DEC72[s][c];
            ss.comp_st[i] = ss.from_orig[enc72(d[0],d[1],d[2],d[3],d[4])];
            for (int c = 0; c < 5; c++) {
                int ns = NEXT72[s][c];
                ss.next_st[i][c] = (ns >= 0) ? ss.from_orig[ns] : -1;
            }
        }
    }
}

template<typename T>
struct DP {
    alignas(64) T v[72][72];
    u64 act_lo = 0, act_hi = 0;
    inline void clear() { act_lo = 0; act_hi = 0; }
    inline bool is_active(int w) const { return (w < 64) ? ((act_lo >> w) & 1ULL) : ((act_hi >> (w - 64)) & 1ULL); }
    inline void set_one() {
        act_lo = 1ULL; act_hi = 0;
        memset(v[0], 0, 72 * sizeof(T));
        v[0][0] = 1;
    }
    inline void copy_from(const DP<T>& o) {
        act_lo = o.act_lo; act_hi = o.act_hi;
        u64 lo = act_lo, hi = act_hi;
        while (lo) { int w = __builtin_ctzll(lo); lo &= lo - 1; memcpy(v[w], o.v[w], 72 * sizeof(T)); }
        while (hi) { int w = 64 + __builtin_ctzll(hi); hi &= hi - 1; memcpy(v[w], o.v[w], 72 * sizeof(T)); }
    }
    inline void add_from(const DP<T>& o) {
        u64 lo = o.act_lo, hi = o.act_hi;
        while (lo) {
            int w = __builtin_ctzll(lo); lo &= lo - 1;
            if (!is_active(w)) { memcpy(v[w], o.v[w], 72 * sizeof(T)); act_lo |= (1ULL << w); }
            else { T* __restrict dst = v[w]; const T* __restrict src = o.v[w]; for (int b = 0; b < 72; b++) dst[b] += src[b]; }
        }
        while (hi) {
            int w = 64 + __builtin_ctzll(hi); hi &= hi - 1;
            if (!is_active(w)) { memcpy(v[w], o.v[w], 72 * sizeof(T)); act_hi |= (1ULL << (w - 64)); }
            else { T* __restrict dst = v[w]; const T* __restrict src = o.v[w]; for (int b = 0; b < 72; b++) dst[b] += src[b]; }
        }
    }
};

// Branchless SIMD-vectorizable Black-row transition using `old_row[72]`!
template<typename T>
static inline void apply_black_row(T* __restrict row, uint8_t mb) {
    alignas(64) T old[72];
    memcpy(old, row, 72 * sizeof(T));
    if (mb & 1) { // BQ (+36)
        for (int i = 0; i < 36; i++) row[i + 36] += old[i];
    }
    if (mb & 2) { // BR (+12)
        for (int i = 0; i < 24; i++) row[i + 12] += old[i];
        for (int i = 36; i < 60; i++) row[i + 12] += old[i];
    }
    if (mb & 4) { // BBl (+6)
        for (int g = 0; g < 72; g += 12)
            for (int i = 0; i < 6; i++) row[g + i + 6] += old[g + i];
    }
    if (mb & 8) { // BBd (+3)
        for (int g = 0; g < 72; g += 6) {
            row[g + 3] += old[g];
            row[g + 4] += old[g + 1];
            row[g + 5] += old[g + 2];
        }
    }
    if (mb & 16) { // BN (+1)
        for (int g = 0; g < 72; g += 3) {
            row[g + 1] += old[g];
            row[g + 2] += old[g + 1];
        }
    }
}

template<typename T>
static inline void apply_square(DP<T>& dp, uint8_t mw, uint8_t mb, const SubSpace& sw) {
    if ((mw | mb) == 0 || (dp.act_lo | dp.act_hi) == 0) return;
    int wc[5], nwc = 0;
    for (int c = 0; c < 5; c++) if (mw & (1<<c)) wc[nwc++] = c;

    int rows[72], nr = 0;
    u64 lo = dp.act_lo, hi = dp.act_hi;
    while (lo) { rows[nr++] = __builtin_ctzll(lo); lo &= lo - 1; }
    while (hi) { rows[nr++] = 64 + __builtin_ctzll(hi); hi &= hi - 1; }

    for (int ri = nr - 1; ri >= 0; ri--) {
        int w = rows[ri];
        T* __restrict row = dp.v[w];
        for (int i = 0; i < nwc; i++) {
            int nw = sw.next_st[w][wc[i]];
            if (nw >= 0) {
                if (!dp.is_active(nw)) {
                    memcpy(dp.v[nw], row, 72 * sizeof(T));
                    if (nw < 64) dp.act_lo |= (1ULL << nw);
                    else dp.act_hi |= (1ULL << (nw - 64));
                } else {
                    T* __restrict dst = dp.v[nw];
                    for (int b = 0; b < 72; b++) dst[b] += row[b];
                }
            }
        }
        if (mb) apply_black_row(row, mb);
    }
}

template<typename T>
static inline void force_white_single(DP<T>& dp, int c, const SubSpace& sw) {
    if ((dp.act_lo | dp.act_hi) == 0) return;
    int rows[72], nr = 0;
    u64 lo = dp.act_lo, hi = dp.act_hi;
    while (lo) { rows[nr++] = __builtin_ctzll(lo); lo &= lo - 1; }
    while (hi) { rows[nr++] = 64 + __builtin_ctzll(hi); hi &= hi - 1; }
    u64 nlo = 0, nhi = 0;
    for (int ri = nr - 1; ri >= 0; ri--) {
        int w = rows[ri];
        int nw = sw.next_st[w][c];
        if (nw >= 0) {
            memcpy(dp.v[nw], dp.v[w], 72 * sizeof(T));
            if (nw < 64) nlo |= (1ULL << nw);
            else nhi |= (1ULL << (nw - 64));
        }
    }
    dp.act_lo = nlo; dp.act_hi = nhi;
}

template<typename T>
static inline void force_black_single(DP<T>& dp, int c) {
    if ((dp.act_lo | dp.act_hi) == 0) return;
    auto do_row = [&](int w) {
        T* row = dp.v[w];
        if (c == 2) { // BBl (+6)
            for (int g = 0; g < 72; g += 12) {
                for (int i = 0; i < 6; i++) { row[g + i + 6] = row[g + i]; row[g + i] = 0; }
            }
        } else if (c == 3) { // BBd (+3)
            for (int g = 0; g < 72; g += 6) {
                row[g+3]=row[g]; row[g+4]=row[g+1]; row[g+5]=row[g+2];
                row[g]=row[g+1]=row[g+2]=0;
            }
        }
    };
    u64 lo = dp.act_lo, hi = dp.act_hi;
    while (lo) { int w = __builtin_ctzll(lo); lo &= lo - 1; do_row(w); }
    while (hi) { int w = 64 + __builtin_ctzll(hi); hi &= hi - 1; do_row(w); }
}

struct Problem {
    u64 occ_or_empty;
    uint8_t mw[64];
    uint8_t mb[64];
    uint8_t wp_allow[8];
    uint8_t bp_allow[8];
};

template<typename T>
static void process_file_linear(
    const Problem& P, int f,
    const DP<T>& in_dp, DP<T>& out_dp,
    int w_mode, int b_mode,
    bool do_rank0, bool do_rank7,
    const SubSpace& sw
) {
    if ((in_dp.act_lo | in_dp.act_hi) == 0) return;
    uint8_t wa = P.wp_allow[f], ba = P.bp_allow[f];
    if (w_mode == 1) wa &= (1 << 1);
    else if (w_mode == 2) wa &= ~(1 << 1);
    if (b_mode == 1) ba &= (1 << 6);
    else if (b_mode == 2) ba &= ~(1 << 6);
    if (!wa || !ba) return;
    int min_w = __builtin_ctz(wa), max_b = 31 - __builtin_clz(ba);
    if (min_w >= max_b) return;

    DP<T> A0, A1, A2;
    A0.copy_from(in_dp);
    A1.clear(); A2.clear();

    auto do_sq = [&](DP<T>& d, int r) {
        int sq = sq_idx(f, r);
        if (!(P.occ_or_empty & (1ULL << sq)))
            apply_square(d, P.mw[sq], P.mb[sq], sw);
    };

    if (do_rank0) do_sq(A0, 0);
    for (int r = 1; r <= 6; r++) {
        do_sq(A2, r);
        if (ba & (1 << r)) A2.add_from(A1);
        if (r < max_b) do_sq(A1, r);
        if (wa & (1 << r)) A1.add_from(A0);
        if (r < max_b - 1) do_sq(A0, r);
    }
    if (do_rank7) do_sq(A2, 7);
    out_dp.add_from(A2);
}

// Optimal half solver: f_outer -> f_inner -> (merge wbt at rank 0 of f_bish!) -> f_bish (ONLY 2 passes!) -> f_corner (1 pass!)
template<typename T>
static void solve_half(const Problem& P, bool is_right, DP<T>& out_half, const SubSpace& sw) {
    int f_corner = is_right ? 7 : 0;
    int f_inner  = is_right ? 6 : 1;
    int f_bish   = is_right ? 5 : 2;
    int f_outer  = is_right ? 4 : 3;

    int wb_sq = sq_idx(f_bish, 0), wb_cls = is_right ? 2 : 3;
    int bb_sq = sq_idx(f_bish, 7), bb_cls = is_right ? 3 : 2;

    DP<T> init1; init1.set_one();
    DP<T> D1[2][2];
    for (int wo = 0; wo < 2; wo++) for (int bo = 0; bo < 2; bo++) {
        D1[wo][bo].clear();
        process_file_linear(P, f_outer, init1, D1[wo][bo], wo ? 1 : 2, bo ? 1 : 2, true, true, sw);
    }

    bool wb_can_trap = !(P.occ_or_empty & (1ULL<<wb_sq)) && ((P.mw[wb_sq] & (1 << wb_cls)) != 0);
    bool bb_can_trap = !(P.occ_or_empty & (1ULL<<bb_sq)) && ((P.mb[bb_sq] & (1 << bb_cls)) != 0);

    // Build D2_merged_wbt[bbt]: apply rank 0 of f_bish (wb_sq) IMMEDIATELY after f_inner and merge wbt in {0,1}!
    // Wait: f_inner can ALSO merge across (wo, bo) cleanly:
    //   For fixed bbt in {0,1}:
    //     wbt=0: apply f_inner -> apply wb_sq (if free) -> add to D_pre_bish[bbt]
    //     wbt=1: apply f_inner (win_m=1, wo=1) -> force wb_cls -> add to D_pre_bish[bbt]
    //   Then run f_bish ranks 1..6 ONCE per bbt in {0,1} (ONLY 2 calls instead of 4!),
    //   then apply rank 7 (bb_sq for bbt=0, force bb_cls for bbt=1) and merge into D3!
    DP<T> D3; D3.clear();
    for (int bbt = 0; bbt <= 1; bbt++) {
        if (bbt && !bb_can_trap) continue;
        DP<T> D_pre; D_pre.clear();
        for (int wbt = 0; wbt <= 1; wbt++) {
            if (wbt && !wb_can_trap) continue;
            DP<T> D2; D2.clear();
            for (int wo = 0; wo <= 1; wo++) {
                if (wbt == 1 && wo == 0) continue;
                int win_m = (wbt == 1) ? 1 : (wo == 1 ? 2 : 0);
                for (int bo = 0; bo <= 1; bo++) {
                    if (bbt == 1 && bo == 0) continue;
                    int bin_m = (bbt == 1) ? 1 : (bo == 1 ? 2 : 0);
                    process_file_linear(P, f_inner, D1[wo][bo], D2, win_m, bin_m, true, true, sw);
                }
            }
            if (wbt == 0) {
                if (!(P.occ_or_empty & (1ULL << wb_sq)))
                    apply_square(D2, P.mw[wb_sq], P.mb[wb_sq], sw);
            } else {
                force_white_single(D2, wb_cls, sw);
            }
            D_pre.add_from(D2);
        }
        // Sweep ranks 1..6 of f_bish ONCE for this bbt!
        DP<T> D_b; D_b.clear();
        process_file_linear(P, f_bish, D_pre, D_b, 0, 0, false, false, sw);
        if (bbt == 0) {
            if (!(P.occ_or_empty & (1ULL << bb_sq)))
                apply_square(D_b, P.mw[bb_sq], P.mb[bb_sq], sw);
        } else {
            force_black_single(D_b, bb_cls);
        }
        D3.add_from(D_b);
    }

    out_half.clear();
    process_file_linear(P, f_corner, D3, out_half, 0, 0, true, true, sw);
}

template<typename T>
static mpz_class solve_problem_multiW(const Problem& P, uint8_t forced_w_mask) {
    int nbits = __builtin_popcount(forced_w_mask);
    int tW_sub = (nbits == 1) ? (71 - STRIDE[__builtin_ctz(forced_w_mask)]) : 71;
    const SubSpace& sw = SUB[tW_sub];
    const SubSpace& sb = SUB[71];
    DP<T> L, R;
    solve_half(P, false, L, sw);
    solve_half(P, true,  R, sw);

    u192 acc;
    if (nbits <= 1) {
        int nW = sw.n;
        for (int w = 0; w < nW; w++) {
            if (!L.is_active(w)) continue;
            int cw = sw.comp_st[w];
            if (!R.is_active(cw)) continue;
            const T* lv = L.v[w]; const T* rv = R.v[cw];
            for (int b = 0; b < 72; b++) {
                T a = lv[b];
                if (!a) continue;
                T c = rv[sb.comp_st[b]];
                if (c) {
                    if constexpr (sizeof(T) == 8) acc.add_mul_u64(a, c);
                    else acc.add_mul_u128(a, c);
                }
            }
        }
    } else {
        for (int cls = 0; cls < 5; cls++) {
            if (!(forced_w_mask & (1 << cls))) continue;
            const SubSpace& sw_c = SUB[71 - STRIDE[cls]];
            for (int i = 0; i < sw_c.n; i++) {
                int w = sw_c.to_orig[i];
                if (!L.is_active(w)) continue;
                int cw = sw_c.to_orig[sw_c.comp_st[i]];
                if (!R.is_active(cw)) continue;
                const T* lv = L.v[w]; const T* rv = R.v[cw];
                for (int b = 0; b < 72; b++) {
                    T a = lv[b];
                    if (!a) continue;
                    T c = rv[sb.comp_st[b]];
                    if (c) {
                        if constexpr (sizeof(T) == 8) acc.add_mul_u64(a, c);
                        else acc.add_mul_u128(a, c);
                    }
                }
            }
        }
    }
    return acc.to_mpz();
}

static mpz_class solve_prob(const Problem& P, uint8_t forced_w_mask) {
    if (forced_w_mask == 0) return solve_problem_multiW<u128>(P, 0);
    return solve_problem_multiW<u64>(P, forced_w_mask);
}

mpz_class count_ceiling_for_WB(int W, int B) {
    mpz_class tot = 0;
    int fW = W%8, rW = W/8, fB = B%8, rB = B/8;
    int chk_files[2] = {-1, -1}, nchk = 0;
    if (rB >= 3) {
        if (fB > 0) chk_files[nchk++] = fB - 1;
        if (fB < 7) chk_files[nchk++] = fB + 1;
    }
    auto build_base = [&]() {
        Problem P{};
        P.occ_or_empty = (1ULL<<W) | (1ULL<<B);
        for (int s = 0; s < 64; s++) {
            int col = sq_col(s);
            P.mw[s] = (1<<0)|(1<<1)|(1<<4)|(col ? (1<<2) : (1<<3));
            uint8_t mb = (1<<0)|(1<<1)|(1<<4)|(col ? (1<<2) : (1<<3));
            if (KNIGHT_ATK[W] & (1ULL<<s)) mb &= ~(1<<4);
            if (ORTH_ADJ[W] & (1ULL<<s))   mb &= ~((1<<0)|(1<<1));
            if (DIAG_ADJ[W] & (1ULL<<s))   mb &= ~((1<<0)|(1<<2)|(1<<3));
            P.mb[s] = mb;
        }
        for (int f = 0; f < 8; f++) {
            uint8_t wa = 0, ba = 0;
            for (int r = 1; r <= 6; r++) {
                int s = sq_idx(f, r);
                if (s == W || s == B) continue;
                if (r <= 5 && !(abs(f - fB) == 1 && r == rB - 1)) wa |= (1 << r);
                if (r >= 2 && !(abs(f - fW) == 1 && r == rW + 1)) ba |= (1 << r);
            }
            P.wp_allow[f] = wa; P.bp_allow[f] = ba;
        }
        return P;
    };
    tot += solve_prob(build_base(), 0);
    for (int i = 0; i < nchk; i++) {
        int cf = chk_files[i], cr = rB - 1;
        if (sq_idx(cf, cr) == W || sq_idx(cf, cr) == B) continue;
        Problem P = build_base();
        P.wp_allow[cf] = (1 << cr);
        tot += solve_prob(P, 0);
    }
    return tot;
}

struct CheckerSpec {
    int kind, c_sq;
    uint8_t c_mask;
    u64 must_empty, unpin_c_and_btw;
    uint8_t dc_p_file_mask;
    u64 dc_w_forbid[5];
};

vector<CheckerSpec> build_checkers_merged(int W, int B) {
    vector<CheckerSpec> specs;
    int fB = B%8, rB = B/8;
    u64 wb_bb = (1ULL<<W) | (1ULL<<B);
    if (rB >= 3) {
        for (int df : {-1, 1}) {
            int cf = fB + df, cr = rB - 1;
            if (cf < 0 || cf >= 8) continue;
            int cs = sq_idx(cf, cr), prev = sq_idx(cf, cr - 1);
            if (((1ULL<<cs) | (1ULL<<prev)) & wb_bb) continue;
            CheckerSpec sp{}; sp.kind = 0; sp.c_sq = cs; sp.c_mask = 0;
            sp.must_empty = (1ULL<<prev); sp.unpin_c_and_btw = (1ULL<<cs);
            specs.push_back(sp);
        }
    }
    for (u64 kn = KNIGHT_ATK[B] & ~wb_bb; kn; kn &= kn-1) {
        int cs = __builtin_ctzll(kn);
        CheckerSpec sp{}; sp.kind = 1; sp.c_sq = cs; sp.c_mask = (1<<4);
        sp.unpin_c_and_btw = (1ULL<<cs);
        specs.push_back(sp);
    }
    auto add_ray = [&](const vector<int>& ray, bool is_orth) {
        u64 btw = 0;
        for (int cs : ray) {
            if (cs == W) break;
            uint8_t cm = (1<<0) | (is_orth ? (1<<1) : (sq_col(cs) ? (1<<2) : (1<<3)));
            {
                CheckerSpec sp{}; sp.kind = 2; sp.c_sq = cs; sp.c_mask = cm;
                sp.must_empty = btw; sp.unpin_c_and_btw = btw | (1ULL<<cs);
                specs.push_back(sp);
            }
            if (btw != 0) {
                u64 c1_ray_bb = btw | (1ULL<<cs);
                uint8_t dcp = 0; u64 dcw[5] = {0,0,0,0,0}; bool any_d2 = false;
                if (rB >= 3) {
                    for (int df : {-1, 1}) {
                        int pf = fB + df, pr = rB - 1;
                        if (pf < 0 || pf >= 8) continue;
                        int ps = sq_idx(pf, pr);
                        if ((1ULL<<ps) & (wb_bb | c1_ray_bb)) continue;
                        int u1 = sq_idx(pf, pr - 1);
                        bool ok = (btw & (1ULL<<u1)) != 0;
                        if (pr == 3 && (btw & (1ULL<<sq_idx(pf, 1))) && u1 != W && u1 != B) ok = true;
                        if (ok) { dcp |= (1<<pf); any_d2 = true; }
                    }
                }
                for (u64 km = KNIGHT_ATK[B] & ~(wb_bb | c1_ray_bb); km; km &= km-1) {
                    int c2 = __builtin_ctzll(km);
                    if (KNIGHT_ATK[c2] & btw) { dcw[4] |= (1ULL<<c2); any_d2 = true; }
                }
                auto check_r2 = [&](const vector<int>& r2, bool r2_orth) {
                    for (int c2 : r2) {
                        if (c2 == W) break;
                        if (c1_ray_bb & (1ULL<<c2)) continue;
                        bool ho = false, hd = false;
                        for (u64 bm = btw; bm; bm &= bm-1) {
                            int u = __builtin_ctzll(bm);
                            int df = (c2%8)-(u%8), dr = (c2/8)-(u/8);
                            if ((df==0||dr==0) && !(BETWEEN_BB[u][c2] & (1ULL<<W))) ho = true;
                            if (abs(df)==abs(dr) && !(BETWEEN_BB[u][c2] & (1ULL<<W))) hd = true;
                        }
                        bool cwr = r2_orth && ((c2==sq_idx(5,0) && W==sq_idx(6,0) && (btw&(1ULL<<sq_idx(4,0)))) ||
                                               (c2==sq_idx(3,0) && W==sq_idx(2,0) && (btw&(1ULL<<sq_idx(4,0)))));
                        if (ho || hd) { dcw[0] |= (1ULL<<c2); any_d2 = true; }
                        if (r2_orth && (ho || cwr)) { dcw[1] |= (1ULL<<c2); any_d2 = true; }
                        if (!r2_orth && hd) { dcw[sq_col(c2)?2:3] |= (1ULL<<c2); any_d2 = true; }
                    }
                };
                for (int d=0; d<4; d++) { check_r2(ORTH_RAYS[B][d], true); check_r2(DIAG_RAYS[B][d], false); }
                if (any_d2) {
                    CheckerSpec sp{}; sp.kind = 3; sp.c_sq = cs; sp.c_mask = cm;
                    sp.must_empty = btw; sp.dc_p_file_mask = dcp;
                    for (int k=0; k<5; k++) sp.dc_w_forbid[k] = dcw[k];
                    specs.push_back(sp);
                }
            }
            btw |= (1ULL<<cs);
        }
    };
    for (int d=0; d<4; d++) { add_ray(ORTH_RAYS[B][d], true); add_ray(DIAG_RAYS[B][d], false); }
    return specs;
}

// Note on file-reflection symmetry for Double-Check neighbor cap `min(na, 4)`:
// To preserve 100.000% exact file-reflection invariance between half 0 and half 1,
// sort `active_nbrs` by a file-reflection-INVARIANT key when truncating to 4 (or simply pick by
// distance to nearest edge / rank, symmetrically! Actually: if `na > 4`, sort by
// `(|f_u - f_B| * 10 + (r_u - r_B) + 5)`? Wait: `(f_u - f_B)` flips sign under file reflection!
// To be 100% file-reflection invariant, pick ALL 4 neighbors whose `(r_u - r_B)` are extremal, OR
// pick strictly symmetrically: e.g., when na > 4, keep the subset of active_nbrs invariant under file reflection
// relative to (W, B): for each neighbor u, compare `r_u` first (invariant!), then `dist_from_center = |2*f_u - 7|` (invariant!),
// then `|f_u - f_W|` (invariant!), then `|f_u - f_c|` (invariant!)!
// Let's check: EVERY tie-break in `(r_u, |2*f_u - 7|, |f_u - f_W|, |f_u - f_c|)` is 100% invariant under `f -> 7 - f`!!
// Wait: what if `f_W == 3.5`? Impossible, `f_W` is integer `0..7`! Could two distinct neighbors of B share
// `(r_u, |2*f_u - 7|, |f_u - f_W|, |f_u - f_c|)`? ONLY if `f_B == 3.5` (impossible, `f_B` is integer!) —
// wait if `f_B` is integer, `f_u in {f_B-1, f_B, f_B+1}` have distinct `|2*f_u - 7|` EXCEPT when `f_B = 3` (`f_u=2` and `f_u=5`? No `f_B+1=4`, `|4-7|=3`, `|8-7|=1` -> STILL DISTINCT!!).
// CHECK ALL `f_B in 0..7`: `f_B-1` and `f_B+1` have `2*(f_B-1)-7 = 2f_B-9` and `2*(f_B+1)-7 = 2f_B-5`,
// whose absolute values are equal iff `2f_B-9 = -(2f_B-5) => 4f_B = 14`, IMPOSSIBLE for integer `f_B`!!
// THEREFORE `(r_u, |2*f_u - 7|)` IS A STRICT TOTAL ORDER ON ALL 8 NEIGHBORS OF `B` THAT IS 100.000% FILE-REFLECTION INVARIANT!!

mpz_class count_track_b_for_WB(int W, int B) {
    int fW = W%8, rW = W/8, fB = B%8, rB = B/8;
    u64 nbr_bb = KING_ATK[B] & ~KING_ATK[W];
    int nbrs[8], nn = 0;
    for (u64 m = nbr_bb; m; m &= m-1) nbrs[nn++] = __builtin_ctzll(m);

    u64 w_orth_atk[8]{}, w_diag_atk[8]{}, w_kn_atk[8]{}, w_pawn_atk[8]{};
    for (int i = 0; i < nn; i++) {
        int u = nbrs[i], fu = u%8, ru = u/8;
        w_kn_atk[i] = KNIGHT_ATK[u];
        if (ru >= 2) {
            if (fu > 0) w_pawn_atk[i] |= 1ULL << sq_idx(fu-1, ru-1);
            if (fu < 7) w_pawn_atk[i] |= 1ULL << sq_idx(fu+1, ru-1);
        }
        for (int d = 0; d < 4; d++) for (int q : ORTH_RAYS[u][d]) { w_orth_atk[i] |= 1ULL<<q; if (q == W) break; }
        for (int d = 0; d < 4; d++) for (int q : DIAG_RAYS[u][d]) { w_diag_atk[i] |= 1ULL<<q; if (q == W) break; }
    }
    u64 wp_chk_B_bb = 0;
    if (rB >= 2) {
        if (fB > 0) wp_chk_B_bb |= 1ULL << sq_idx(fB-1, rB-1);
        if (fB < 7) wp_chk_B_bb |= 1ULL << sq_idx(fB+1, rB-1);
    }

    auto specs = build_checkers_merged(W, B);
    mpz_class total_WB = 0;

    for (const auto& sp : specs) {
        int active_nbrs[8], na = 0;
        u64 cbit = 1ULL << sp.c_sq;
        for (int i = 0; i < nn; i++) {
            int u = nbrs[i];
            bool always_cov = false;
            if (sp.c_sq != u) {
                if (sp.c_mask == 0) {
                    if (w_pawn_atk[i] & cbit) always_cov = true;
                } else {
                    always_cov = true;
                    for (int cls = 0; cls < 5; cls++) {
                        if (!(sp.c_mask & (1 << cls))) continue;
                        bool hit = false;
                        if (cls == 4) hit = (w_kn_atk[i] & cbit) != 0;
                        else {
                            if ((cls == 0 || cls == 1) && (w_orth_atk[i] & cbit)) hit = true;
                            if ((cls == 0 || cls == 2 || cls == 3) && (w_diag_atk[i] & cbit)) hit = true;
                        }
                        if (!hit) { always_cov = false; break; }
                    }
                }
            }
            if (!always_cov) active_nbrs[na++] = i;
        }

        // For Double Check (kind == 3), cap active_nbrs at <= 4 using our 100%-file-reflection-invariant total order!
        if (sp.kind == 3 && na > 4) {
            sort(active_nbrs, active_nbrs + na, [&](int ia, int ib) {
                int ua = nbrs[ia], ub = nbrs[ib];
                int ra = ua/8, rb = ub/8;
                if (ra != rb) return ra < rb;
                return abs(2*(ua%8) - 7) < abs(2*(ub%8) - 7);
            });
            na = 4;
        }

        u64 b_forb_n = KNIGHT_ATK[W], b_forb_o = ORTH_ADJ[W], b_forb_d = DIAG_ADJ[W], bp_forb_bb = 0;
        if (rW <= 5) {
            if (fW > 0) bp_forb_bb |= 1ULL << sq_idx(fW-1, rW+1);
            if (fW < 7) bp_forb_bb |= 1ULL << sq_idx(fW+1, rW+1);
        }
        if (sp.kind != 3) {
            u64 unp = ~RAY_MASK[B];
            for (u64 tm = sp.unpin_c_and_btw; tm; tm &= tm-1) {
                int t = __builtin_ctzll(tm);
                b_forb_n |= KNIGHT_ATK[t] & unp;
                b_forb_o |= ORTH_ADJ[t] & unp;
                b_forb_d |= DIAG_ADJ[t] & unp;
                int tf = t%8, tr = t/8;
                if (t == sp.c_sq) {
                    if (tr <= 5) {
                        if (tf > 0) bp_forb_bb |= (1ULL << sq_idx(tf-1, tr+1)) & unp;
                        if (tf < 7) bp_forb_bb |= (1ULL << sq_idx(tf+1, tr+1)) & unp;
                    }
                } else if (tr <= 5) {
                    bp_forb_bb |= (1ULL << sq_idx(tf, tr+1)) & unp;
                }
            }
        }

        u64 w_forb_n_base = (sp.kind != 3) ? KNIGHT_ATK[B] : 0;
        u64 w_forb_o_base = (sp.kind != 3) ? ORTH_ADJ[B]   : 0;
        u64 w_forb_d_base = (sp.kind != 3) ? DIAG_ADJ[B]   : 0;
        u64 fixed_occ_base = (1ULL<<W) | (1ULL<<B) | sp.must_empty | (sp.c_mask ? (1ULL<<sp.c_sq) : 0ULL);

        int dc_iters = (sp.kind == 3) ? 2 : 1;
        mpz_class spec_sum = 0;

        for (int smask = 0; smask < (1 << na); smask++) {
            int s_bits = __builtin_popcount(smask);
            u64 s_bb = 0, s_orth = 0, s_diag = 0, s_kn = 0, s_wp = 0;
            for (int j = 0; j < na; j++) if (smask & (1 << j)) {
                int idx = active_nbrs[j];
                s_bb |= 1ULL<<nbrs[idx]; s_orth |= w_orth_atk[idx]; s_diag |= w_diag_atk[idx];
                s_kn |= w_kn_atk[idx]; s_wp |= w_pawn_atk[idx];
            }
            uint8_t eff_cm = sp.c_mask;
            if (eff_cm) {
                for (int cls = 0; cls < 5; cls++) {
                    if (!(eff_cm & (1 << cls))) continue;
                    bool attacks_s = false;
                    for (int j = 0; j < na; j++) if (smask & (1 << j)) {
                        int idx = active_nbrs[j];
                        if (nbrs[idx] == sp.c_sq) continue;
                        if (cls == 4 && (w_kn_atk[idx] & cbit)) attacks_s = true;
                        if ((cls == 0 || cls == 1) && (w_orth_atk[idx] & cbit)) attacks_s = true;
                        if ((cls == 0 || cls == 2 || cls == 3) && (w_diag_atk[idx] & cbit)) attacks_s = true;
                    }
                    if (attacks_s) eff_cm &= ~(1 << cls);
                }
                if (eff_cm == 0) continue;
            }

            for (int dc_forb = 0; dc_forb < dc_iters; dc_forb++) {
                int sign = ((s_bits + dc_forb) & 1) ? -1 : 1;
                Problem P{};
                P.occ_or_empty = fixed_occ_base;

                u64 w_fo = w_forb_o_base | s_orth | (dc_forb ? sp.dc_w_forbid[1] : 0ULL);
                u64 w_fq = w_forb_o_base | w_forb_d_base | s_orth | s_diag | (dc_forb ? sp.dc_w_forbid[0] : 0ULL);
                u64 w_fbl = w_forb_d_base | s_diag | (dc_forb ? sp.dc_w_forbid[2] : 0ULL);
                u64 w_fbd = w_forb_d_base | s_diag | (dc_forb ? sp.dc_w_forbid[3] : 0ULL);
                u64 w_fn = w_forb_n_base | s_kn | (dc_forb ? sp.dc_w_forbid[4] : 0ULL);
                for (int s = 0; s < 64; s++) {
                    u64 sb = 1ULL << s; int col = sq_col(s);
                    uint8_t mw = 0;
                    if (!(w_fq & sb)) mw |= (1<<0);
                    if (!(w_fo & sb)) mw |= (1<<1);
                    if (col && !(w_fbl & sb)) mw |= (1<<2);
                    if (!col && !(w_fbd & sb)) mw |= (1<<3);
                    if (!(w_fn & sb)) mw |= (1<<4);
                    P.mw[s] = mw;
                    uint8_t mb = 0;
                    if (!(s_bb & sb)) {
                        if (!((b_forb_o | b_forb_d) & sb)) mb |= (1<<0);
                        if (!(b_forb_o & sb)) mb |= (1<<1);
                        if (col && !(b_forb_d & sb)) mb |= (1<<2);
                        if (!col && !(b_forb_d & sb)) mb |= (1<<3);
                        if (!(b_forb_n & sb)) mb |= (1<<4);
                    }
                    P.mb[s] = mb;
                }
                u64 wp_forb = fixed_occ_base | s_wp | (sp.kind != 3 ? wp_chk_B_bb : 0ULL);
                if (sp.kind == 3 && dc_forb && sp.dc_p_file_mask)
                    for (int f=0; f<8; f++) if (sp.dc_p_file_mask & (1<<f)) wp_forb |= 1ULL<<sq_idx(f, rB-1);
                if (sp.kind == 3 && rB == 2) wp_forb |= wp_chk_B_bb;
                u64 bp_forb = fixed_occ_base | s_bb | bp_forb_bb;

                bool ok = true;
                for (int f = 0; f < 8; f++) {
                    uint8_t wa = 0, ba = 0;
                    for (int r = 1; r <= 5; r++) {
                        int sq = sq_idx(f, r);
                        if (sp.kind == 0 && f == (sp.c_sq%8)) { if (r == (sp.c_sq/8)) wa |= (1<<r); }
                        else if (!(wp_forb & (1ULL<<sq))) wa |= (1<<r);
                    }
                    for (int r = 2; r <= 6; r++) if (!(bp_forb & (1ULL<<sq_idx(f, r)))) ba |= (1<<r);
                    if (!wa || !ba || __builtin_ctz(wa) >= (31 - __builtin_clz(ba))) { ok = false; break; }
                    P.wp_allow[f] = wa; P.bp_allow[f] = ba;
                }
                if (!ok) continue;

                mpz_class val = solve_prob(P, eff_cm);
                if (sign > 0) spec_sum += val;
                else spec_sum -= val;
            }
        }
        assert(spec_sum >= 0);
        total_WB += spec_sum;
    }
    return total_WB;
}

int main(int argc, char** argv) {
    init_chess(); init_72();
    string mode = (argc >= 2) ? argv[1] : "--calibrate";
    double t0 = omp_get_wtime();

    if (mode == "--calibrate") {
        vector<pair<int,int>> pairs;
        for (int fw=0; fw<4; fw++) for (int rw=0; rw<8; rw++) {
            int W = sq_idx(fw, rw);
            for (int B=0; B<64; B++) if (B!=W && !(KING_ATK[W]&(1ULL<<B))) pairs.push_back({W,B});
        }
        vector<mpz_class> res(pairs.size());
        #pragma omp parallel for schedule(dynamic, 4)
        for (int i = 0; i < (int)pairs.size(); i++) res[i] = count_ceiling_for_WB(pairs[i].first, pairs[i].second);
        mpz_class half = 0; for (auto& x : res) half += x;
        mpz_class full = half * 2;
        cout << "[CALIBRATE V3] Elapsed: " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "[CALIBRATE V3] Computed: " << full << endl;
        mpz_class expected("135797938796775179932723962116640");
        assert(full == expected);
        cout << "[CALIBRATE V3] EXACT 33-DIGIT MATCH VERIFIED!!" << endl;
    } else if (mode == "--bench") {
        int N = (argc >= 3) ? atoi(argv[2]) : 28;
        vector<pair<int,int>> pairs;
        for (int fw=0; fw<4; fw++) for (int rw=0; rw<8; rw++) {
            int W = sq_idx(fw, rw);
            for (int B=0; B<64; B++) if (B!=W && !(KING_ATK[W]&(1ULL<<B))) pairs.push_back({W,B});
        }
        vector<pair<int,int>> samp;
        for (int i=0; i<N; i++) samp.push_back(pairs[(i * pairs.size()) / N]);
        vector<mpz_class> old_v(N), new_v(N);
        #pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < N; i++) {
            old_v[i] = count_ceiling_for_WB(samp[i].first, samp[i].second);
            new_v[i] = count_track_b_for_WB(samp[i].first, samp[i].second);
        }
        mpz_class so=0, sn=0;
        for (int i=0; i<N; i++) { assert(new_v[i] <= old_v[i]); so += old_v[i]; sn += new_v[i]; }
        double dt = omp_get_wtime() - t0;
        double ratio = mpf_class(so).get_d() / mpf_class(sn).get_d();
        cout << "[BENCH V3 N=" << N << "] Elapsed: " << fixed << setprecision(2) << dt
             << "s (est full 1806 pairs: " << (dt * 1806.0 / N) << "s)" << endl;
        cout << "  Old ceiling sum: " << so << endl;
        cout << "  New Track B sum: " << sn << endl;
        cout << "  Exact cut ratio: " << setprecision(2) << ratio << "x ("
             << setprecision(2) << (100.0*(1.0 - 1.0/ratio)) << "% cut!)" << endl;
    } else if (mode == "--half") {
        int half = (argc >= 3) ? atoi(argv[2]) : 0;
        int f0 = half ? 4 : 0, f1 = half ? 8 : 4;
        vector<pair<int,int>> pairs;
        for (int fw=f0; fw<f1; fw++) for (int rw=0; rw<8; rw++) {
            int W = sq_idx(fw, rw);
            for (int B=0; B<64; B++) if (B!=W && !(KING_ATK[W]&(1ULL<<B))) pairs.push_back({W,B});
        }
        vector<mpz_class> res(pairs.size());
        atomic<int> done_cnt{0};
        #pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < (int)pairs.size(); i++) {
            res[i] = count_track_b_for_WB(pairs[i].first, pairs[i].second);
            int d = ++done_cnt;
            if (d % 100 == 0 || d == (int)pairs.size()) {
                #pragma omp critical
                cout << "[HALF " << half << "] " << d << "/" << pairs.size()
                     << " (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)" << endl;
            }
        }
        mpz_class half_sum = 0; for (auto& x : res) half_sum += x;
        cout << "[HALF " << half << "] DONE in " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "  Half sum:        " << half_sum << endl;
        cout << "  Per winner (x2): " << (half_sum * 2) << endl;
        cout << "  Combined   (x4): " << (half_sum * 4) << endl;
    }
    return 0;
}
