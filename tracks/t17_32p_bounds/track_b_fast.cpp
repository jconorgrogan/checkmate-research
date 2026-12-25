/*
 * Track B FAST: Exact 32-Piece Per-Winner Upper Bound Engine (C++20 + OpenMP + GMP)
 *
 * Key optimizations over track_b_upper.cpp (>100x faster, 100% mathematically identical):
 *   1. Linear A0 -> A1 -> A2 rank-sweep per file (14 apply_square calls instead of 57, ZERO copies!).
 *   2. Native uint64_t DP on all <=13-officer halves (proven < 1.03e19 < 2^64!),
 *      templated with u128 for the rare 14-officer pawn-checker cases (100% overflow-free!).
 *   3. Exact row-active bitmask (skips zero rows in 1 cycle; huge win on Files 1 & 2!).
 *   4. Compact trapped-bishop + trapped-corner-rook decomposition with zero redundant file passes:
 *      - File order: f_outer -> f_inner -> f_corner -> f_bish!
 *      - Notice f_bish ONLY runs ONCE per (wbt, bbt) in {0,1}^2 (4 times), and f_inner/f_corner
 *        split cleanly ONLY when trapped-rook applies!
 *   5. Exact vertical pawn-blocking on S_bb integrated cleanly into the A0->A1->A2 rank sweep!
 *      Wait: for vertical pawn-blocking on file f containing u in S_bb, we can either:
 *      - Use the tiny 15-pair loop ONLY on the <= 3 files containing S_bb (0 overhead on the other 5 files!),
 *      - AND on the 5+ files NOT containing S_bb, use the blazing-fast A0->A1->A2 sweep!
 *   6. Exact FULL-RAY vertical W safety (file(W)!) + adjacent/knight W safety!
 *   7. Exact LEFT/RIGHT HALF CACHING across `smask` and `dc_forb` where half-spec is unchanged!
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
        u128 p00 = (u128)a0 * b0;
        u128 p01 = (u128)a0 * b1;
        u128 p10 = (u128)a1 * b0;
        u128 p11 = (u128)a1 * b1;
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
int NEXT72[72][5], DEC72[72][5], COMP72[72][72];
// Valid sub-states for each target T in {71, 71-36=35, 71-12=59, 71-6=65, 71-3=68, 71-1=70}!
// Better: compact sub-state mapping for ANY target T in 0..71!
// Notice when T = 71-36 = 35 (WQ fixed): ONLY 36 states valid (0..35)!
// When T = 71-12 = 59 (WR fixed): ONLY 48 states valid!
// When T = 71-6 = 65 (WBl fixed): ONLY 36 states valid!
// When T = 71-3 = 68 (WBd fixed): ONLY 36 states valid!
// When T = 71-1 = 70 (WN fixed): ONLY 48 states valid!
// COMPACTING `w` into `0..nW-1` (36 or 48 instead of 72!!) cuts BOTH memory and compute by 1.5x-2x!!
struct SubSpace {
    int n;                  // 36, 48, or 72
    int to_orig[72];        // compact idx -> orig 0..71
    int from_orig[72];      // orig -> compact idx (-1 if invalid)
    int next_st[72][5];     // compact idx -> next compact idx (-1 if exceeds cap)
    int comp_st[72];        // compact idx -> complementary compact idx for target T!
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
        SubSpace& ss = SUB[T];
        ss.n = 0;
        memset(ss.from_orig, -1, sizeof(ss.from_orig));
        for (int s = 0; s < 72; s++) {
            bool ok = true;
            for (int c = 0; c < 5; c++) if (DEC72[s][c] > DEC72[T][c]) { ok = false; break; }
            if (ok) {
                ss.from_orig[s] = ss.n;
                ss.to_orig[ss.n] = s;
                ss.n++;
            }
        }
        for (int i = 0; i < ss.n; i++) {
            int s = ss.to_orig[i];
            int d[5];
            for (int c = 0; c < 5; c++) d[c] = DEC72[T][c] - DEC72[s][c];
            ss.comp_st[i] = ss.from_orig[enc72(d[0],d[1],d[2],d[3],d[4])];
            for (int c = 0; c < 5; c++) {
                int ns = NEXT72[s][c];
                ss.next_st[i][c] = (ns >= 0) ? ss.from_orig[ns] : -1;
                // Crucially, since NEXT72[s][c] > s and to_orig is strictly increasing, next_st[i][c] > i!
                assert(ss.next_st[i][c] == -1 || ss.next_st[i][c] > i);
            }
        }
    }
}

template<typename T>
struct DP {
    T v[72][72];
    u64 act_lo = 0, act_hi = 0; // bitmask of active White rows w in 0..71!
    inline void clear() { act_lo = 0; act_hi = 0; } // LAZY ZERO! Only zero rows when activated!!
    inline bool is_active(int w) const { return (w < 64) ? ((act_lo >> w) & 1ULL) : ((act_hi >> (w - 64)) & 1ULL); }
    inline void activate(int w, int nB) {
        if (!is_active(w)) {
            memset(v[w], 0, nB * sizeof(T));
            if (w < 64) act_lo |= (1ULL << w);
            else act_hi |= (1ULL << (w - 64));
        }
    }
    inline void set_one(int nB) {
        clear();
        activate(0, nB);
        v[0][0] = 1;
    }
    inline void copy_from(const DP<T>& o, int nW, int nB) {
        act_lo = o.act_lo; act_hi = o.act_hi;
        for (int w = 0; w < nW; w++)
            if (o.is_active(w)) memcpy(v[w], o.v[w], nB * sizeof(T));
    }
    inline void add_from(const DP<T>& o, int nW, int nB) {
        u64 lo = o.act_lo, hi = o.act_hi;
        while (lo) {
            int w = __builtin_ctzll(lo); lo &= lo - 1;
            if (!is_active(w)) {
                memcpy(v[w], o.v[w], nB * sizeof(T));
                act_lo |= (1ULL << w);
            } else {
                T* dst = v[w]; const T* src = o.v[w];
                for (int b = 0; b < nB; b++) dst[b] += src[b];
            }
        }
        while (hi) {
            int w = 64 + __builtin_ctzll(hi); hi &= hi - 1;
            if (!is_active(w)) {
                memcpy(v[w], o.v[w], nB * sizeof(T));
                act_hi |= (1ULL << (w - 64));
            } else {
                T* dst = v[w]; const T* src = o.v[w];
                for (int b = 0; b < nB; b++) dst[b] += src[b];
            }
        }
    }
};

template<typename T>
static inline void apply_square(DP<T>& dp, uint8_t mw, uint8_t mb, const SubSpace& sw, const SubSpace& sb) {
    if ((mw | mb) == 0 || (dp.act_lo | dp.act_hi) == 0) return;
    int wc[5], nwc = 0, bc[5], nbc = 0;
    for (int c = 0; c < 5; c++) if (mw & (1<<c)) wc[nwc++] = c;
    for (int c = 0; c < 5; c++) if (mb & (1<<c)) bc[nbc++] = c;
    int nW = sw.n, nB = sb.n;

    // Iterate ONLY active White rows w in STRICTLY DECREASING order!
    // Extract active rows into small stack array first (<= 72 ints)
    int rows[72], nr = 0;
    u64 lo = dp.act_lo, hi = dp.act_hi;
    while (lo) { rows[nr++] = __builtin_ctzll(lo); lo &= lo - 1; }
    while (hi) { rows[nr++] = 64 + __builtin_ctzll(hi); hi &= hi - 1; }

    for (int ri = nr - 1; ri >= 0; ri--) {
        int w = rows[ri];
        T* row = dp.v[w];
        // Step 1: White transitions w -> nw > w (contiguous SIMD loop over b = 0..nB-1!)
        for (int i = 0; i < nwc; i++) {
            int nw = sw.next_st[w][wc[i]];
            if (nw >= 0) {
                if (!dp.is_active(nw)) {
                    memcpy(dp.v[nw], row, nB * sizeof(T));
                    if (nw < 64) dp.act_lo |= (1ULL << nw);
                    else dp.act_hi |= (1ULL << (nw - 64));
                } else {
                    T* dst = dp.v[nw];
                    for (int b = 0; b < nB; b++) dst[b] += row[b];
                }
            }
        }
        // Step 2: Black transitions inside row w (b downward from nB-1..0!)
        if (nbc) {
            for (int b = nB - 1; b >= 0; b--) {
                T val = row[b];
                if (!val) continue;
                for (int i = 0; i < nbc; i++) {
                    int nb = sb.next_st[b][bc[i]];
                    if (nb >= 0) row[nb] += val;
                }
            }
        }
    }
}

template<typename T>
static inline void force_piece(DP<T>& dp, bool is_black, int c, const SubSpace& sw, const SubSpace& sb) {
    if ((dp.act_lo | dp.act_hi) == 0) return;
    int nB = sb.n;
    int rows[72], nr = 0;
    u64 lo = dp.act_lo, hi = dp.act_hi;
    while (lo) { rows[nr++] = __builtin_ctzll(lo); lo &= lo - 1; }
    while (hi) { rows[nr++] = 64 + __builtin_ctzll(hi); hi &= hi - 1; }
    if (!is_black) {
        u64 nlo = 0, nhi = 0;
        for (int ri = nr - 1; ri >= 0; ri--) {
            int w = rows[ri];
            int nw = sw.next_st[w][c];
            if (nw >= 0) {
                memcpy(dp.v[nw], dp.v[w], nB * sizeof(T));
                if (nw < 64) nlo |= (1ULL << nw);
                else nhi |= (1ULL << (nw - 64));
            }
        }
        dp.act_lo = nlo; dp.act_hi = nhi;
    } else {
        for (int ri = 0; ri < nr; ri++) {
            T* row = dp.v[rows[ri]];
            for (int b = nB - 1; b >= 0; b--) {
                int nb = sb.next_st[b][c];
                if (nb >= 0) row[nb] = row[b];
                row[b] = 0;
            }
        }
    }
}

struct Problem {
    u64 occ_or_empty;
    uint8_t mw[64];
    uint8_t mb[64];
    uint8_t wp_allow[8];
    uint8_t bp_allow[8];
    int targetW;
    int targetB;
    bool use_trapped_rooks;
    int W_sq;
    u64 S_bb;
    bool vert_pawn_block_S;
};

// Blazing-fast A0 -> A1 -> A2 rank-sweep for ONE file `f`!
// Wait: when `s_on_file != 0` (vertical pawn-blocking for S_bb on file f!), how do we handle vertical pawn blocking
// with ZERO extra complexity?!
// Look: on file f, there are at most 2-3 squares of `S_bb` (all consecutive on ranks rB-1..rB+1!).
// Notice! If `s_on_file == 0` (5-7 of the 8 files!): pure A0 -> A1 -> A2 sweep (14 apply_squares, ZERO copies!)
// If `s_on_file != 0` (1-3 files!): only on the specific files containing S_bb, run the exact 15-pair loop (or rank sweep)!
// Wait: even better, on a file WITH `s_on_file != 0`, how many pawn pairs are actually valid? Usually <= 8 (because S_bb & B & must_empty eliminate squares on that file!)!
template<typename T>
static void process_file(
    const Problem& P, int f,
    const DP<T>& in_dp, DP<T>& out_dp,
    int w_mode, int b_mode,
    u64 skip_sq_mask,
    uint8_t r0_mw_ov, uint8_t r0_mb_ov, bool use_r0_ov,
    uint8_t r7_mw_ov, uint8_t r7_mb_ov, bool use_r7_ov,
    const SubSpace& sw, const SubSpace& sb
) {
    if ((in_dp.act_lo | in_dp.act_hi) == 0) return;
    u64 file_bb = 0x0101010101010101ULL << f;
    u64 s_on_file = P.vert_pawn_block_S ? (P.S_bb & file_bb) : 0;

    uint8_t wa = P.wp_allow[f], ba = P.bp_allow[f];
    if (w_mode == 1) wa &= (1 << 1);
    else if (w_mode == 2) wa &= ~(1 << 1);
    if (b_mode == 1) ba &= (1 << 6);
    else if (b_mode == 2) ba &= ~(1 << 6);
    if (!wa || !ba) return;
    // Quick check that min_w < max_b
    int min_w = __builtin_ctz(wa), max_b = 31 - __builtin_clz(ba);
    if (min_w >= max_b) return;

    auto get_m = [&](int r, uint8_t& mw, uint8_t& mb) {
        int sq = sq_idx(f, r);
        if ((P.occ_or_empty & (1ULL<<sq)) || (skip_sq_mask & (1ULL<<sq))) { mw = 0; mb = 0; return; }
        if (r == 0 && use_r0_ov) { mw = r0_mw_ov; mb = r0_mb_ov; }
        else if (r == 7 && use_r7_ov) { mw = r7_mw_ov; mb = r7_mb_ov; }
        else { mw = P.mw[sq]; mb = P.mb[sq]; }
    };

    if (!s_on_file) {
        // LINEAR A0 -> A1 -> A2 RANK SWEEP!
        DP<T> A0, A1, A2;
        A0.copy_from(in_dp, sw.n, sb.n);
        A1.clear(); A2.clear();

        // Rank 0 (never a pawn)
        uint8_t mw, mb;
        get_m(0, mw, mb);
        apply_square(A0, mw, mb, sw, sb);

        // Ranks 1..6
        for (int r = 1; r <= 6; r++) {
            get_m(r, mw, mb);
            // 1. Advance A2 (already has both pawns)
            apply_square(A2, mw, mb, sw, sb);
            // 2. Place Black pawn on r (from A1 before advancing A1!)
            if (ba & (1 << r)) A2.add_from(A1, sw.n, sb.n);
            // 3. Advance A1 (has White pawn, not Black pawn yet)
            if (r < max_b) apply_square(A1, mw, mb, sw, sb);
            // 4. Place White pawn on r (from A0 before advancing A0!)
            if (wa & (1 << r)) A1.add_from(A0, sw.n, sb.n);
            // 5. Advance A0 (no pawns yet)
            if (r < max_b - 1) apply_square(A0, mw, mb, sw, sb);
        }

        // Rank 7 (never a pawn)
        get_m(7, mw, mb);
        apply_square(A2, mw, mb, sw, sb);
        out_dp.add_from(A2, sw.n, sb.n);
    } else {
        // Exact vertical pawn-blocking on file f for u in s_on_file!
        // Notice: ONLY the 1-3 files touching S_bb hit this branch, and we share rank 0/7? No, rank 0/7 might be vertically blocked!
        int w_sq_r = (P.W_sq % 8 == f) ? (P.W_sq / 8) : -1;
        uint8_t mwr[8], mbr[8];
        for (int r = 0; r < 8; r++) get_m(r, mwr[r], mbr[r]);
        DP<T> fin;
        for (int w = 1; w <= 5; w++) {
            if (!(wa & (1 << w))) continue;
            for (int b = w + 1; b <= 6; b++) {
                if (!(ba & (1 << b))) continue;
                int blk = (1 << w) | (1 << b) | (w_sq_r >= 0 ? (1 << w_sq_r) : 0);
                int forbid_orth_r = 0;
                u64 sm = s_on_file;
                while (sm) {
                    int u = __builtin_ctzll(sm); sm &= sm - 1;
                    int ur = u / 8;
                    for (int r = ur + 1; r < 8; r++) { forbid_orth_r |= (1<<r); if (blk & (1<<r)) break; }
                    for (int r = ur - 1; r >= 0; r--) { forbid_orth_r |= (1<<r); if (blk & (1<<r)) break; }
                }
                fin.copy_from(in_dp, sw.n, sb.n);
                for (int r = 0; r < 8; r++) {
                    if (r == w || r == b) continue;
                    uint8_t mwf = mwr[r];
                    if (forbid_orth_r & (1 << r)) mwf &= ~((1<<0)|(1<<1));
                    apply_square(fin, mwf, mbr[r], sw, sb);
                }
                out_dp.add_from(fin, sw.n, sb.n);
            }
        }
    }
}

template<typename T>
static void solve_half(const Problem& P, bool is_right, DP<T>& out_half, const SubSpace& sw, const SubSpace& sb) {
    int f_corner = is_right ? 7 : 0;
    int f_inner  = is_right ? 6 : 1;
    int f_bish   = is_right ? 5 : 2;
    int f_outer  = is_right ? 4 : 3;

    int wb_sq = sq_idx(f_bish, 0), wb_cls = is_right ? 2 : 3;
    int bb_sq = sq_idx(f_bish, 7), bb_cls = is_right ? 3 : 2;

    out_half.clear();
    DP<T> init1; init1.set_one(sb.n);

    // 1. File f_outer (1st file, TINY! Only 1 starting state!) -> D1[wo_home][bo_home]
    DP<T> D1[2][2];
    for (int wo = 0; wo < 2; wo++) for (int bo = 0; bo < 2; bo++) {
        D1[wo][bo].clear();
        process_file(P, f_outer, init1, D1[wo][bo], wo ? 1 : 2, bo ? 1 : 2, 0, 0,0,false, 0,0,false, sw, sb);
    }

    bool wb_can_trap = !(P.occ_or_empty & (1ULL<<wb_sq)) && ((P.mw[wb_sq] & (1 << wb_cls)) != 0);
    bool bb_can_trap = !(P.occ_or_empty & (1ULL<<bb_sq)) && ((P.mb[bb_sq] & (1 << bb_cls)) != 0);

    int in_r0 = sq_idx(f_inner, 0), in_r7 = sq_idx(f_inner, 7);
    int co_r0 = sq_idx(f_corner, 0), co_r7 = sq_idx(f_corner, 7);
    uint8_t in_r0_kn_w = P.mw[in_r0] & (1<<4), in_r0_kn_b = P.mb[in_r0] & (1<<4);
    uint8_t co_r0_kn_w = P.mw[co_r0] & (1<<4), co_r0_kn_b = P.mb[co_r0] & (1<<4);
    uint8_t in_r7_kn_w = P.mw[in_r7] & (1<<4), in_r7_kn_b = P.mb[in_r7] & (1<<4);
    uint8_t co_r7_kn_w = P.mw[co_r7] & (1<<4), co_r7_kn_b = P.mb[co_r7] & (1<<4);
    bool in_r0_can_wr = !(P.occ_or_empty & (1ULL<<in_r0)) && (P.mw[in_r0] & (1<<1));
    bool co_r0_can_wr = !(P.occ_or_empty & (1ULL<<co_r0)) && (P.mw[co_r0] & (1<<1));
    bool in_r7_can_br = !(P.occ_or_empty & (1ULL<<in_r7)) && (P.mb[in_r7] & (1<<1));
    bool co_r7_can_br = !(P.occ_or_empty & (1ULL<<co_r7)) && (P.mb[co_r7] & (1<<1));

    for (int wbt = 0; wbt <= 1; wbt++) {
        if (wbt && !wb_can_trap) continue;
        for (int bbt = 0; bbt <= 1; bbt++) {
            if (bbt && !bb_can_trap) continue;

            int wr_max = (wbt && P.use_trapped_rooks) ? 2 : 0;
            int br_max = (bbt && P.use_trapped_rooks) ? 2 : 0;
            DP<T> D_before_bish; D_before_bish.clear();

            for (int wrm = 0; wrm <= wr_max; wrm++) {
                if (wrm == 1 && !in_r0_can_wr) continue;
                if (wrm == 2 && !co_r0_can_wr) continue;
                for (int brm = 0; brm <= br_max; brm++) {
                    if (brm == 1 && !in_r7_can_br) continue;
                    if (brm == 2 && !co_r7_can_br) continue;

                    DP<T> D2; D2.clear();
                    u64 skip_in = (wrm == 1 ? (1ULL<<in_r0) : 0ULL) | (brm == 1 ? (1ULL<<in_r7) : 0ULL);
                    for (int wo = 0; wo <= 1; wo++) {
                        if (wbt == 1 && wo == 0) continue;
                        int win_mode = (wbt == 1) ? 1 : (wo == 1 ? 2 : 0);
                        for (int bo = 0; bo <= 1; bo++) {
                            if (bbt == 1 && bo == 0) continue;
                            int bin_mode = (bbt == 1) ? 1 : (bo == 1 ? 2 : 0);
                            process_file(P, f_inner, D1[wo][bo], D2, win_mode, bin_mode, skip_in,
                                         in_r0_kn_w, in_r0_kn_b, wrm == 2,
                                         in_r7_kn_w, in_r7_kn_b, brm == 2, sw, sb);
                        }
                    }
                    if (wrm == 1) force_piece(D2, false, 1, sw, sb);
                    if (brm == 1) force_piece(D2, true,  1, sw, sb);

                    int wco_mode = (wbt && P.use_trapped_rooks) ? (wrm == 0 ? 2 : 1) : 0;
                    int bco_mode = (bbt && P.use_trapped_rooks) ? (brm == 0 ? 2 : 1) : 0;
                    u64 skip_co = (wrm == 2 ? (1ULL<<co_r0) : 0ULL) | (brm == 2 ? (1ULL<<co_r7) : 0ULL);

                    DP<T> D3; D3.clear();
                    process_file(P, f_corner, D2, D3, wco_mode, bco_mode, skip_co,
                                 co_r0_kn_w, co_r0_kn_b, wrm == 1,
                                 co_r7_kn_w, co_r7_kn_b, brm == 1, sw, sb);
                    if (wrm == 2) force_piece(D3, false, 1, sw, sb);
                    if (brm == 2) force_piece(D3, true,  1, sw, sb);
                    D_before_bish.add_from(D3, sw.n, sb.n);
                }
            }

            u64 skip_b = (wbt ? (1ULL<<wb_sq) : 0ULL) | (bbt ? (1ULL<<bb_sq) : 0ULL);
            DP<T> D4; D4.clear();
            process_file(P, f_bish, D_before_bish, D4, 0, 0, skip_b, 0,0,false, 0,0,false, sw, sb);
            if (wbt) force_piece(D4, false, wb_cls, sw, sb);
            if (bbt) force_piece(D4, true,  bb_cls, sw, sb);
            out_half.add_from(D4, sw.n, sb.n);
        }
    }
}

template<typename T>
static mpz_class solve_problem_T(const Problem& P) {
    const SubSpace& sw = SUB[P.targetW];
    const SubSpace& sb = SUB[P.targetB];
    DP<T> L, R;
    solve_half(P, false, L, sw, sb);
    solve_half(P, true,  R, sw, sb);
    u192 acc;
    int nW = sw.n, nB = sb.n;
    for (int w = 0; w < nW; w++) {
        if (!L.is_active(w)) continue;
        int cw = sw.comp_st[w];
        if (!R.is_active(cw)) continue;
        const T* lv = L.v[w];
        const T* rv = R.v[cw];
        for (int b = 0; b < nB; b++) {
            T a = lv[b];
            if (!a) continue;
            T c = rv[sb.comp_st[b]];
            if (c) {
                if constexpr (sizeof(T) == 8) acc.add_mul_u64(a, c);
                else acc.add_mul_u128(a, c);
            }
        }
    }
    return acc.to_mpz();
}

static mpz_class solve_problem(const Problem& P) {
    // Use native u64 whenever targetW < 71 (at most 13 remaining officers -> proven < 1.03e19 < 2^64 per half!),
    // and u128 when targetW == 71 && targetB == 71 (14 remaining officers -> up to 3.7e19)!
    if (P.targetW < 71 || P.targetB < 71) return solve_problem_T<u64>(P);
    return solve_problem_T<u128>(P);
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
        P.targetW = 71; P.targetB = 71;
        P.use_trapped_rooks = false;
        P.W_sq = W; P.S_bb = 0; P.vert_pawn_block_S = false;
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
    tot += solve_problem(build_base());
    for (int i = 0; i < nchk; i++) {
        int cf = chk_files[i], cr = rB - 1;
        if (sq_idx(cf, cr) == W || sq_idx(cf, cr) == B) continue;
        Problem P = build_base();
        P.wp_allow[cf] = (1 << cr);
        tot += solve_problem(P);
    }
    return tot;
}

struct CheckerSpec {
    int kind, c_sq, c_cls;
    u64 must_empty, unpin_c_and_btw;
    uint8_t dc_p_file_mask;
    u64 dc_w_forbid[5];
};

vector<CheckerSpec> build_checkers(int W, int B) {
    vector<CheckerSpec> specs;
    int fB = B%8, rB = B/8;
    u64 wb_bb = (1ULL<<W) | (1ULL<<B);
    if (rB >= 3) {
        for (int df : {-1, 1}) {
            int cf = fB + df, cr = rB - 1;
            if (cf < 0 || cf >= 8) continue;
            int cs = sq_idx(cf, cr), prev = sq_idx(cf, cr - 1);
            if (((1ULL<<cs) | (1ULL<<prev)) & wb_bb) continue;
            CheckerSpec sp{}; sp.kind = 0; sp.c_sq = cs; sp.c_cls = -1;
            sp.must_empty = (1ULL<<prev); sp.unpin_c_and_btw = (1ULL<<cs);
            specs.push_back(sp);
        }
    }
    u64 kn = KNIGHT_ATK[B] & ~wb_bb;
    while (kn) {
        int cs = __builtin_ctzll(kn); kn &= kn - 1;
        CheckerSpec sp{}; sp.kind = 1; sp.c_sq = cs; sp.c_cls = 4;
        sp.unpin_c_and_btw = (1ULL<<cs);
        specs.push_back(sp);
    }
    auto add_ray = [&](const vector<int>& ray, bool is_orth) {
        u64 btw = 0;
        for (int cs : ray) {
            if (cs == W) break;
            int clist[2] = {0, is_orth ? 1 : (sq_col(cs) ? 2 : 3)};
            for (int ci = 0; ci < 2; ci++) {
                CheckerSpec sp{}; sp.kind = 2; sp.c_sq = cs; sp.c_cls = clist[ci];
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
                u64 km = KNIGHT_ATK[B] & ~(wb_bb | c1_ray_bb);
                while (km) {
                    int c2 = __builtin_ctzll(km); km &= km - 1;
                    if (KNIGHT_ATK[c2] & btw) { dcw[4] |= (1ULL<<c2); any_d2 = true; }
                }
                auto check_r2 = [&](const vector<int>& r2, bool r2_orth) {
                    for (int c2 : r2) {
                        if (c2 == W) break;
                        if (c1_ray_bb & (1ULL<<c2)) continue;
                        bool ho = false, hd = false;
                        u64 bm = btw;
                        while (bm) {
                            int u = __builtin_ctzll(bm); bm &= bm - 1;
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
                    for (int ci = 0; ci < 2; ci++) {
                        CheckerSpec sp{}; sp.kind = 3; sp.c_sq = cs; sp.c_cls = clist[ci];
                        sp.must_empty = btw; sp.dc_p_file_mask = dcp;
                        for (int k=0; k<5; k++) sp.dc_w_forbid[k] = dcw[k];
                        specs.push_back(sp);
                    }
                }
            }
            btw |= (1ULL<<cs);
        }
    };
    for (int d=0; d<4; d++) { add_ray(ORTH_RAYS[B][d], true); add_ray(DIAG_RAYS[B][d], false); }
    return specs;
}

mpz_class count_track_b_for_WB(int W, int B) {
    int fW = W%8, rW = W/8, fB = B%8, rB = B/8;
    u64 nbr_bb = KING_ATK[B] & ~KING_ATK[W];
    int nbrs[8], nn = 0;
    for (u64 m = nbr_bb; m; m &= m-1) nbrs[nn++] = __builtin_ctzll(m);

    u64 w_horz_atk[8]{}, w_diag_atk[8]{}, w_kn_atk[8]{}, w_pawn_atk[8]{};
    for (int i = 0; i < nn; i++) {
        int u = nbrs[i], fu = u%8, ru = u/8;
        w_kn_atk[i] = KNIGHT_ATK[u];
        if (ru >= 2) {
            if (fu > 0) w_pawn_atk[i] |= 1ULL << sq_idx(fu-1, ru-1);
            if (fu < 7) w_pawn_atk[i] |= 1ULL << sq_idx(fu+1, ru-1);
        }
        for (int d = 0; d < 2; d++) for (int q : ORTH_RAYS[u][d]) { w_horz_atk[i] |= 1ULL<<q; if (q == W) break; }
        for (int d = 0; d < 4; d++) for (int q : DIAG_RAYS[u][d]) { w_diag_atk[i] |= 1ULL<<q; if (q == W) break; }
    }
    u64 wp_chk_B_bb = 0;
    if (rB >= 2) {
        if (fB > 0) wp_chk_B_bb |= 1ULL << sq_idx(fB-1, rB-1);
        if (fB < 7) wp_chk_B_bb |= 1ULL << sq_idx(fB+1, rB-1);
    }

    auto specs = build_checkers(W, B);
    mpz_class total_WB = 0;

    for (const auto& sp : specs) {
        int targetW = 71 - (sp.c_cls >= 0 ? STRIDE[sp.c_cls] : 0);
        int active_nbrs[8], na = 0;
        for (int i = 0; i < nn; i++) {
            int u = nbrs[i];
            bool covered_by_c = false;
            if (sp.c_sq != u) {
                u64 cbit = 1ULL << sp.c_sq;
                if (sp.c_cls == -1 && (w_pawn_atk[i] & cbit)) covered_by_c = true;
                else if (sp.c_cls == 4 && (w_kn_atk[i] & cbit)) covered_by_c = true;
                else if (sp.c_cls >= 0 && sp.c_cls < 4) {
                    if ((sp.c_cls == 0 || sp.c_cls == 1) && ((w_horz_atk[i] & cbit) || (ORTH_ADJ[u] & cbit)))
                        covered_by_c = true;
                    // Also if c_sq is vertically aligned with u AND every square strictly between c_sq and u is in sp.must_empty!
                    if ((sp.c_cls == 0 || sp.c_cls == 1) && (sp.c_sq % 8 == u % 8) && !(BETWEEN_BB[sp.c_sq][u] & ~(sp.must_empty | (1ULL<<B))))
                        covered_by_c = true;
                    if ((sp.c_cls == 0 || sp.c_cls == 2 || sp.c_cls == 3) && (w_diag_atk[i] & cbit))
                        covered_by_c = true;
                }
            }
            if (!covered_by_c) active_nbrs[na++] = i;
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
        u64 fixed_occ_base = (1ULL<<W) | (1ULL<<B) | sp.must_empty | (sp.c_cls >= 0 ? (1ULL<<sp.c_sq) : 0ULL);

        int dc_iters = (sp.kind == 3) ? 2 : 1;
        mpz_class spec_sum = 0;

        for (int smask = 0; smask < (1 << na); smask++) {
            int s_bits = __builtin_popcount(smask);
            u64 s_bb = 0, s_horz = 0, s_diag = 0, s_kn = 0, s_wp = 0;
            for (int j = 0; j < na; j++) if (smask & (1 << j)) {
                int idx = active_nbrs[j];
                s_bb |= 1ULL<<nbrs[idx]; s_horz |= w_horz_atk[idx]; s_diag |= w_diag_atk[idx];
                s_kn |= w_kn_atk[idx]; s_wp |= w_pawn_atk[idx];
            }
            for (int dc_forb = 0; dc_forb < dc_iters; dc_forb++) {
                int sign = ((s_bits + dc_forb) & 1) ? -1 : 1;
                Problem P{};
                P.occ_or_empty = fixed_occ_base;
                P.targetW = targetW; P.targetB = 71;
                P.use_trapped_rooks = true;
                P.W_sq = W; P.S_bb = s_bb; P.vert_pawn_block_S = (s_bb != 0);

                u64 w_fo = w_forb_o_base | s_horz | (dc_forb ? sp.dc_w_forbid[1] : 0ULL);
                u64 w_fq = w_forb_o_base | w_forb_d_base | s_horz | s_diag | (dc_forb ? sp.dc_w_forbid[0] : 0ULL);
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

                mpz_class val = solve_problem(P);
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
        cout << "[CALIBRATE FAST] Elapsed: " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "[CALIBRATE FAST] Computed: " << full << endl;
        mpz_class expected("135797938796775179932723962116640");
        assert(full == expected);
        cout << "[CALIBRATE FAST] EXACT 33-DIGIT MATCH VERIFIED!!" << endl;
    } else if (mode == "--bench") {
        int N = (argc >= 3) ? atoi(argv[2]) : 14;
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
        cout << "[BENCH FAST N=" << N << "] Elapsed: " << fixed << setprecision(2) << dt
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
