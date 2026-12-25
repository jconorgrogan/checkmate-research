/*
 * Track B V6 (Soundness-Fixed after SA-42 Cold Audit): Exact 32-Piece Per-Winner Upper Bound Engine
 *
 * Critical V6 soundness fix (closing SA-42's diagonal-door counterexamples):
 *   When a2,b2,d2 stay home, Bc1 is trapped on c1 and Ra1 is trapped in {a1,b1}.
 *   - If Ra1 sits on b1 (wrm==1): a1 is completely sealed (only empty or Knight allowed; W,B not in {a1,b1}).
 *   - If Ra1 sits on a1 (wrm==2): when c2 moves, the diagonal door c2 <-> b1 opens!
 *     Thus b1 allows WK, WQ, BQ, WBl, BBl, WN, BN (all non-Rooks 0x1D + WK; NO other Rook WR/BR can
 *     enter b1 orthogonally since a1=Ra1, b2=WP, c1=Bc1, and BK can never legally sit on b1 adjacent to Ra1@a1!).
 *   - Symmetrically for White Kingside ({g1,h1}), Black Queenside ({a8,b8}, allowing BK + 0x1D on b8 when Ra8@a8),
 *     and Black Kingside ({g8,h8}, allowing BK + 0x1D on g8 when Rh8@h8).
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
static inline int mirror_sq(int s) { return (s / 8) * 8 + (7 - (s % 8)); }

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
    inline bool empty() const { return (act_lo | act_hi) == 0; }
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
    inline bool equals(const DP<T>& o) const {
        for (int w = 0; w < 72; w++) {
            bool a = is_active(w), b = o.is_active(w);
            for (int j = 0; j < 72; j++) {
                T va = a ? v[w][j] : 0;
                T vb = b ? o.v[w][j] : 0;
                if (va != vb) return false;
            }
        }
        return true;
    }
};

template<typename T>
static inline void apply_black_row(T* __restrict row, uint8_t mb) {
    alignas(64) T old[72];
    memcpy(old, row, 72 * sizeof(T));
    if (mb & 1) { for (int i = 0; i < 36; i++) row[i + 36] += old[i]; }
    if (mb & 2) {
        for (int i = 0; i < 24; i++) row[i + 12] += old[i];
        for (int i = 36; i < 60; i++) row[i + 12] += old[i];
    }
    if (mb & 4) { for (int g = 0; g < 72; g += 12) for (int i = 0; i < 6; i++) row[g + i + 6] += old[g + i]; }
    if (mb & 8) { for (int g = 0; g < 72; g += 6) { row[g+3]+=old[g]; row[g+4]+=old[g+1]; row[g+5]+=old[g+2]; } }
    if (mb & 16) { for (int g = 0; g < 72; g += 3) { row[g+1]+=old[g]; row[g+2]+=old[g+1]; } }
}

template<typename T>
static inline void apply_square(DP<T>& dp, uint8_t mw, uint8_t mb, const SubSpace& sw) {
    if ((mw | mb) == 0 || dp.empty()) return;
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
static inline void add_occupied_square(const DP<T>& src_dp, DP<T>& dst_dp, uint8_t mw, uint8_t mb, const SubSpace& sw) {
    if ((mw | mb) == 0 || src_dp.empty()) return;
    int wc[5], nwc = 0;
    for (int c = 0; c < 5; c++) if (mw & (1<<c)) wc[nwc++] = c;
    u64 lo = src_dp.act_lo, hi = src_dp.act_hi;
    auto proc = [&](int w) {
        const T* __restrict row = src_dp.v[w];
        for (int i = 0; i < nwc; i++) {
            int nw = sw.next_st[w][wc[i]];
            if (nw >= 0) {
                if (!dst_dp.is_active(nw)) {
                    memcpy(dst_dp.v[nw], row, 72 * sizeof(T));
                    if (nw < 64) dst_dp.act_lo |= (1ULL << nw);
                    else dst_dp.act_hi |= (1ULL << (nw - 64));
                } else {
                    T* __restrict d = dst_dp.v[nw];
                    for (int b = 0; b < 72; b++) d[b] += row[b];
                }
            }
        }
        if (mb) {
            if (!dst_dp.is_active(w)) {
                memset(dst_dp.v[w], 0, 72 * sizeof(T));
                if (w < 64) dst_dp.act_lo |= (1ULL << w);
                else dst_dp.act_hi |= (1ULL << (w - 64));
            }
            T* __restrict d = dst_dp.v[w];
            if (mb & 1) { for (int i = 0; i < 36; i++) d[i + 36] += row[i]; }
            if (mb & 2) {
                for (int i = 0; i < 24; i++) d[i + 12] += row[i];
                for (int i = 36; i < 60; i++) d[i + 12] += row[i];
            }
            if (mb & 4) { for (int g = 0; g < 72; g += 12) for (int i = 0; i < 6; i++) d[g + i + 6] += row[g + i]; }
            if (mb & 8) { for (int g = 0; g < 72; g += 6) { d[g+3]+=row[g]; d[g+4]+=row[g+1]; d[g+5]+=row[g+2]; } }
            if (mb & 16) { for (int g = 0; g < 72; g += 3) { d[g+1]+=row[g]; d[g+2]+=row[g+1]; } }
        }
    };
    while (lo) { int w = __builtin_ctzll(lo); lo &= lo - 1; proc(w); }
    while (hi) { int w = 64 + __builtin_ctzll(hi); hi &= hi - 1; proc(w); }
}

template<typename T>
static inline void force_white_single(DP<T>& dp, int c, const SubSpace& sw) {
    if (dp.empty()) return;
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
    if (dp.empty()) return;
    auto do_row = [&](int w) {
        T* row = dp.v[w];
        if (c == 1) {
            for (int i = 59; i >= 36; i--) row[i + 12] = row[i];
            memset(row + 36, 0, 12 * sizeof(T));
            for (int i = 23; i >= 0; i--) row[i + 12] = row[i];
            memset(row, 0, 12 * sizeof(T));
        } else if (c == 2) {
            for (int g = 0; g < 72; g += 12)
                for (int i = 0; i < 6; i++) { row[g + i + 6] = row[g + i]; row[g + i] = 0; }
        } else if (c == 3) {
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
    u64 occ_or_empty;      // kings + fixed officer checker + MUST_EMPTY
    u64 fixed_pieces_bb;   // W, B, fixed officer checker (actual pieces on board)
    uint8_t mw[64];
    uint8_t mb[64];
    uint8_t wp_allow[8];
    uint8_t bp_allow[8];
    bool use_trapped_rooks;
    int W_sq, B_sq;
    u64 S_bb;
    bool vert_exact_S;     // exact vertical pawn+officer blocking on S_bb (when !is_W_file); pawn-blocking when is_W_file
    bool vert_full_W;      // exact full-ray vertical W safety on file(W)
};

// Blazing-fast linear O(6) single-file processor!
template<typename T>
static void process_file(
    const Problem& P, int f,
    const DP<T>& in_dp, DP<T>& out_dp,
    int w_mode, int b_mode,
    bool do_rank0, bool do_rank7,
    bool r0_forced_safe_occ,
    bool r7_forced_safe_occ,
    bool r7_forced_br,
    uint8_t r0_mw_ov, uint8_t r0_mb_ov, bool use_r0_ov,
    uint8_t r7_mw_ov, uint8_t r7_mb_ov, bool use_r7_ov,
    const SubSpace& sw,
    bool force_15pair_W_for_test = false
) {
    if (in_dp.empty()) return;
    uint8_t wa = P.wp_allow[f], ba = P.bp_allow[f];
    if (w_mode == 1) wa &= (1 << 1);
    else if (w_mode == 2) wa &= ~(1 << 1);
    if (b_mode == 1) ba &= (1 << 6);
    else if (b_mode == 2) ba &= ~(1 << 6);
    if (!wa || !ba) return;
    int min_w = __builtin_ctz(wa), max_b = 31 - __builtin_clz(ba);
    if (min_w >= max_b) return;

    u64 file_bb = 0x0101010101010101ULL << f;
    u64 s_on_file = P.vert_exact_S ? (P.S_bb & file_bb) : 0;
    bool is_W_file = P.vert_full_W && (P.W_sq % 8 == f);

    auto get_m = [&](int r, uint8_t& mw, uint8_t& mb) {
        if ((r == 0 && !do_rank0) || (r == 7 && !do_rank7)) { mw = 0; mb = 0; return; }
        int sq = sq_idx(f, r);
        if (P.occ_or_empty & (1ULL << sq)) { mw = 0; mb = 0; return; }
        if (r == 0 && use_r0_ov) { mw = r0_mw_ov; mb = r0_mb_ov; }
        else if (r == 7 && use_r7_ov) { mw = r7_mw_ov; mb = r7_mb_ov; }
        else { mw = P.mw[sq]; mb = P.mb[sq]; }
    };

    // CASE 1: Standard linear A0 -> A1 -> A2 sweep
    if (!s_on_file && !is_W_file) {
        DP<T> A0, A1, A2;
        A0.copy_from(in_dp); A1.clear(); A2.clear();
        uint8_t mw, mb;
        if (do_rank0) { get_m(0, mw, mb); apply_square(A0, mw, mb, sw); }
        for (int r = 1; r <= 6; r++) {
            get_m(r, mw, mb);
            apply_square(A2, mw, mb, sw);
            if (ba & (1 << r)) A2.add_from(A1);
            if (r < max_b) apply_square(A1, mw, mb, sw);
            if (wa & (1 << r)) A1.add_from(A0);
            if (r < max_b - 1) apply_square(A0, mw, mb, sw);
        }
        if (do_rank7) { get_m(7, mw, mb); apply_square(A2, mw, mb, sw); }
        out_dp.add_from(A2);
        return;
    }

    // CASE 2: Exact linear O(6) sweep for full-ray vertical W safety on file(W) (when !s_on_file)
    if (is_W_file && !s_on_file && !force_15pair_W_for_test) {
        int rW = P.W_sq / 8;
        DP<T> safe[3], all[3];
        safe[0].copy_from(in_dp); all[0].copy_from(in_dp);
        safe[1].clear(); safe[2].clear(); all[1].clear(); all[2].clear();

        for (int r = 0; r < rW; r++) {
            int sq = sq_idx(f, r);
            if ((r == 0 && r0_forced_safe_occ) || (P.fixed_pieces_bb & (1ULL << sq))) {
                for (int k = 0; k < 3; k++) safe[k].copy_from(all[k]);
                continue;
            }
            uint8_t mw, mb; get_m(r, mw, mb);
            uint8_t mb_safe = mb & ~3;
            add_occupied_square(all[2], safe[2], mw, mb_safe, sw);
            apply_square(all[2], mw, mb, sw);
            if (r >= 2 && (ba & (1 << r))) { safe[2].add_from(all[1]); all[2].add_from(all[1]); }
            if (r < max_b) {
                add_occupied_square(all[1], safe[1], mw, mb_safe, sw);
                apply_square(all[1], mw, mb, sw);
            }
            if (r >= 1 && r <= 5 && (wa & (1 << r))) { safe[1].add_from(all[0]); all[1].add_from(all[0]); }
            if (r < max_b - 1) {
                add_occupied_square(all[0], safe[0], mw, mb_safe, sw);
                apply_square(all[0], mw, mb, sw);
            }
        }
        // At r = rW: keep ONLY safe[0..2] as open[0..2], reset blk[0..2] = 0!
        DP<T> open[3], blk[3];
        for (int k = 0; k < 3; k++) { open[k].copy_from(safe[k]); blk[k].clear(); }

        for (int r = rW + 1; r <= 7; r++) {
            int sq = sq_idx(f, r);
            if (r == 7 && r7_forced_br) {
                for (int k = 0; k < 3; k++) open[k].clear();
                continue;
            }
            if ((r == 7 && r7_forced_safe_occ) || (P.fixed_pieces_bb & (1ULL << sq))) {
                for (int k = 0; k < 3; k++) { blk[k].add_from(open[k]); open[k].clear(); }
                continue;
            }
            uint8_t mw, mb; get_m(r, mw, mb);
            uint8_t mb_safe = mb & ~3;
            apply_square(blk[2], mw, mb, sw);
            add_occupied_square(open[2], blk[2], mw, mb_safe, sw);
            if (r >= 2 && (ba & (1 << r))) { blk[2].add_from(blk[1]); blk[2].add_from(open[1]); }
            if (r < max_b) {
                apply_square(blk[1], mw, mb, sw);
                add_occupied_square(open[1], blk[1], mw, mb_safe, sw);
            }
            if (r >= 1 && r <= 5 && (wa & (1 << r))) { blk[1].add_from(blk[0]); blk[1].add_from(open[0]); }
            if (r < max_b - 1) {
                apply_square(blk[0], mw, mb, sw);
                add_occupied_square(open[0], blk[0], mw, mb_safe, sw);
            }
        }
        out_dp.add_from(blk[2]);
        out_dp.add_from(open[2]);
        return;
    }

    // CASE 3: Exact linear O(6) sweep for EXACT vertical pawn + officer ray blocking on S_bb (!is_W_file)
    if (s_on_file && !is_W_file) {
        int sm = 0;
        for (u64 m = s_on_file; m; m &= m - 1) sm |= (1 << (__builtin_ctzll(m) / 8));
        int s_min = __builtin_ctz(sm), s_max = 31 - __builtin_clz(sm);

        // 3a: Inward r = 0 .. s_min - 1 (forbid unscreened WQ/WR; B is transparent!)
        DP<T> safe[3], all[3];
        safe[0].copy_from(in_dp); all[0].copy_from(in_dp);
        safe[1].clear(); safe[2].clear(); all[1].clear(); all[2].clear();

        for (int r = 0; r < s_min; r++) {
            int sq = sq_idx(f, r);
            if (sq == P.B_sq) continue; // B is transparent!
            if ((r == 0 && r0_forced_safe_occ) || (P.fixed_pieces_bb & (1ULL << sq))) {
                for (int k = 0; k < 3; k++) safe[k].copy_from(all[k]);
                continue;
            }
            uint8_t mw, mb; get_m(r, mw, mb);
            uint8_t mw_safe = mw & ~3;
            add_occupied_square(all[2], safe[2], mw_safe, mb, sw);
            apply_square(all[2], mw, mb, sw);
            if (r >= 2 && (ba & (1 << r))) { safe[2].add_from(all[1]); all[2].add_from(all[1]); }
            if (r < max_b) {
                add_occupied_square(all[1], safe[1], mw_safe, mb, sw);
                apply_square(all[1], mw, mb, sw);
            }
            if (r >= 1 && r <= 5 && (wa & (1 << r))) { safe[1].add_from(all[0]); all[1].add_from(all[0]); }
            if (r < max_b - 1) {
                add_occupied_square(all[0], safe[0], mw_safe, mb, sw);
                apply_square(all[0], mw, mb, sw);
            }
        }

        // 3b: Process ranks [s_min .. s_max] -> produce open[0..2] entering r = s_max + 1
        auto step_std = [&](DP<T> A[3], int r, bool forbid_wqr) {
            uint8_t mw, mb; get_m(r, mw, mb);
            if (forbid_wqr) mw &= ~3;
            apply_square(A[2], mw, mb, sw);
            if (r >= 2 && (ba & (1 << r))) A[2].add_from(A[1]);
            if (r < max_b) apply_square(A[1], mw, mb, sw);
            if (r >= 1 && r <= 5 && (wa & (1 << r))) A[1].add_from(A[0]);
            if (r < max_b - 1) apply_square(A[0], mw, mb, sw);
        };

        DP<T> open[3], blk[3];
        for (int k = 0; k < 3; k++) blk[k].clear();

        if (s_min == s_max) {
            for (int k = 0; k < 3; k++) open[k].copy_from(safe[k]);
            step_std(open, s_min, false);
        } else if (s_max == s_min + 1 || (sm & (1 << (s_min + 1)))) {
            // 2 or 3 contiguous squares in S -> every square in [s_min, s_max] is adjacent to another in S!
            for (int k = 0; k < 3; k++) open[k].copy_from(safe[k]);
            for (int r = s_min; r <= s_max; r++) step_std(open, r, true);
        } else {
            // Gap case: S = {s_min, s_min+2}, gap at r_mid = s_min + 1!
            int r_mid = s_min + 1;
            DP<T> safe_m[3], all_m[3];
            for (int k = 0; k < 3; k++) { safe_m[k].copy_from(safe[k]); all_m[k].copy_from(safe[k]); }
            step_std(safe_m, s_min, true);
            step_std(all_m,  s_min, false);

            DP<T> open_m[3], blk_m[3];
            for (int k = 0; k < 3; k++) { open_m[k].clear(); blk_m[k].clear(); }
            int sq_mid = sq_idx(f, r_mid);
            if (sq_mid == P.B_sq) {
                for (int k = 0; k < 3; k++) open_m[k].copy_from(safe_m[k]);
            } else if (P.fixed_pieces_bb & (1ULL << sq_mid)) {
                for (int k = 0; k < 3; k++) blk_m[k].copy_from(all_m[k]);
            } else {
                uint8_t mw, mb; get_m(r_mid, mw, mb);
                uint8_t mw_safe = mw & ~3; // r_mid adjacent to both s_min and s_max -> no WQ/WR!
                for (int k = 0; k < 3; k++) open_m[k].copy_from(safe_m[k]);
                add_occupied_square(all_m[2], blk_m[2], mw_safe, mb, sw);
                if (r_mid >= 2 && (ba & (1 << r_mid))) blk_m[2].add_from(all_m[1]);
                if (r_mid < max_b) add_occupied_square(all_m[1], blk_m[1], mw_safe, mb, sw);
                if (r_mid >= 1 && r_mid <= 5 && (wa & (1 << r_mid))) blk_m[1].add_from(all_m[0]);
                if (r_mid < max_b - 1) add_occupied_square(all_m[0], blk_m[0], mw_safe, mb, sw);
            }
            step_std(open_m, s_max, true);
            step_std(blk_m,  s_max, false);
            for (int k = 0; k < 3; k++) { open[k].copy_from(open_m[k]); open[k].add_from(blk_m[k]); }
        }

        // 3c: Outward r = s_max + 1 .. 7 (forbid unscreened WQ/WR; B is transparent!)
        for (int r = s_max + 1; r <= 7; r++) {
            int sq = sq_idx(f, r);
            if (sq == P.B_sq) continue; // B is transparent!
            if ((r == 7 && (r7_forced_safe_occ || r7_forced_br)) || (P.fixed_pieces_bb & (1ULL << sq))) {
                for (int k = 0; k < 3; k++) { blk[k].add_from(open[k]); open[k].clear(); }
                continue;
            }
            uint8_t mw, mb; get_m(r, mw, mb);
            uint8_t mw_safe = mw & ~3;
            apply_square(blk[2], mw, mb, sw);
            add_occupied_square(open[2], blk[2], mw_safe, mb, sw);
            if (r >= 2 && (ba & (1 << r))) { blk[2].add_from(blk[1]); blk[2].add_from(open[1]); }
            if (r < max_b) {
                apply_square(blk[1], mw, mb, sw);
                add_occupied_square(open[1], blk[1], mw_safe, mb, sw);
            }
            if (r >= 1 && r <= 5 && (wa & (1 << r))) { blk[1].add_from(blk[0]); blk[1].add_from(open[0]); }
            if (r < max_b - 1) {
                apply_square(blk[0], mw, mb, sw);
                add_occupied_square(open[0], blk[0], mw_safe, mb, sw);
            }
        }
        out_dp.add_from(blk[2]);
        out_dp.add_from(open[2]);
        return;
    }

    // CASE 4: Rare combined case (is_W_file && s_on_file, OR force_15pair_W_for_test): exact 15-pair loop
    int rW = P.W_sq / 8;
    uint8_t mwr[8], mbr[8];
    for (int r = 0; r < 8; r++) get_m(r, mwr[r], mbr[r]);
    DP<T> safe, all;
    for (int w = 1; w <= 5; w++) {
        if (!(wa & (1 << w))) continue;
        for (int b = w + 1; b <= 6; b++) {
            if (!(ba & (1 << b))) continue;
            int forbid_orth_r = 0;
            if (s_on_file) {
                int blk_r = (1 << w) | (1 << b) | (1 << rW);
                for (u64 sm = s_on_file; sm; sm &= sm - 1) {
                    int ur = __builtin_ctzll(sm) / 8;
                    for (int r = ur + 1; r < 8; r++) { forbid_orth_r |= (1<<r); if (blk_r & (1<<r)) break; }
                    for (int r = ur - 1; r >= 0; r--) { forbid_orth_r |= (1<<r); if (blk_r & (1<<r)) break; }
                }
            }
            safe.copy_from(in_dp); all.copy_from(in_dp);
            auto step_inward = [&](int r) {
                int sq = sq_idx(f, r);
                if (r == 0 && r0_forced_safe_occ) { safe.copy_from(all); return; }
                if (r == 7 && r7_forced_safe_occ) { safe.copy_from(all); return; }
                if (r == 7 && r7_forced_br)       { safe.clear(); return; }
                if (r == w || r == b || (P.fixed_pieces_bb & (1ULL << sq))) { safe.copy_from(all); return; }
                if ((r == 0 && !do_rank0) || (r == 7 && !do_rank7) || (P.occ_or_empty & (1ULL << sq))) return;
                uint8_t mw = mwr[r];
                if (forbid_orth_r & (1 << r)) mw &= ~3;
                uint8_t mb = mbr[r], mb_safe = mb & ~3;
                add_occupied_square(all, safe, mw, mb_safe, sw);
                apply_square(all, mw, mb, sw);
            };
            for (int r = 0; r < rW; r++) step_inward(r);
            all.copy_from(safe);
            for (int r = 7; r > rW; r--) step_inward(r);
            out_dp.add_from(safe);
        }
    }
}

// General (unfactored) solve_half — used for calibration or when f_corner/f_inner/f_bish has special rays,
// AND still starts with f_outer so used for cross-verification against fast factored solve_half!
template<typename T>
static void solve_half_general(const Problem& P, bool is_right, DP<T>& out_half, const SubSpace& sw) {
    int f_corner = is_right ? 7 : 0;
    int f_inner  = is_right ? 6 : 1;
    int f_bish   = is_right ? 5 : 2;
    int f_outer  = is_right ? 4 : 3;

    int wb_sq = sq_idx(f_bish, 0), wb_cls = is_right ? 2 : 3;
    int bb_sq = sq_idx(f_bish, 7), bb_cls = is_right ? 3 : 2;
    int in_r0 = sq_idx(f_inner, 0), in_r7 = sq_idx(f_inner, 7);
    int co_r0 = sq_idx(f_corner, 0), co_r7 = sq_idx(f_corner, 7);

    DP<T> init1; init1.set_one();
    DP<T> D1[2][2];
    for (int wo = 0; wo < 2; wo++) for (int bo = 0; bo < 2; bo++) {
        D1[wo][bo].clear();
        process_file(P, f_outer, init1, D1[wo][bo], wo ? 1 : 2, bo ? 1 : 2,
                     true, true, false, false, false, 0,0,false, 0,0,false, sw);
    }

    bool wb_can_trap = !(P.occ_or_empty & (1ULL<<wb_sq)) && ((P.mw[wb_sq] & (1 << wb_cls)) != 0);
    bool bb_can_trap = !(P.occ_or_empty & (1ULL<<bb_sq)) && ((P.mb[bb_sq] & (1 << bb_cls)) != 0);

    if (!P.use_trapped_rooks) {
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
                        process_file(P, f_inner, D1[wo][bo], D2, win_m, bin_m,
                                     true, true, false, false, false, 0,0,false, 0,0,false, sw);
                    }
                }
                if (wbt == 0) { if (!(P.occ_or_empty & (1ULL<<wb_sq))) apply_square(D2, P.mw[wb_sq], P.mb[wb_sq], sw); }
                else force_white_single(D2, wb_cls, sw);
                D_pre.add_from(D2);
            }
            DP<T> D_b; D_b.clear();
            process_file(P, f_bish, D_pre, D_b, 0, 0, false, false, false, false, false, 0,0,false, 0,0,false, sw);
            if (bbt == 0) { if (!(P.occ_or_empty & (1ULL<<bb_sq))) apply_square(D_b, P.mw[bb_sq], P.mb[bb_sq], sw); }
            else force_black_single(D_b, bb_cls);
            D3.add_from(D_b);
        }
        out_half.clear();
        process_file(P, f_corner, D3, out_half, 0, 0, true, true, false, false, false, 0,0,false, 0,0,false, sw);
        return;
    }

    // Sound corner-rook box rules (V6, closing diagonal door c2<->b1 / f2<->g1 / c7<->b8 / f7<->g8):
    //   wrm==1 (WR@in_r0): co_r0 is Knight-only (0x10), neither W nor B in {co_r0, in_r0}.
    //   wrm==2 (WR@co_r0): in_r0 allows WK + all non-Rooks (0x1D: Q, Bl, Bd, N); B cannot sit on {co_r0, in_r0}.
    //   brm==1 (BR@in_r7): co_r7 is Knight-only (0x10), neither W nor B in {co_r7, in_r7}.
    //   brm==2 (BR@co_r7): in_r7 allows BK + all non-Rooks (0x1D: Q, Bl, Bd, N); W cannot sit on {co_r7, in_r7}.
    bool in_r0_box_ok = (P.W_sq != in_r0 && P.W_sq != co_r0 && P.B_sq != in_r0 && P.B_sq != co_r0);
    bool co_r0_box_ok = (P.W_sq != co_r0 && P.B_sq != co_r0 && P.B_sq != in_r0);
    bool in_r7_box_ok = (P.W_sq != in_r7 && P.W_sq != co_r7 && P.B_sq != in_r7 && P.B_sq != co_r7);
    bool co_r7_box_ok = (P.W_sq != co_r7 && P.W_sq != in_r7 && P.B_sq != co_r7);
    bool in_r0_vert_S = P.vert_exact_S && ((P.S_bb & (1ULL << sq_idx(f_inner, 1))) != 0);
    bool co_r0_vert_S = P.vert_exact_S && ((P.S_bb & (1ULL << sq_idx(f_corner, 1))) != 0);

    uint8_t in_r0_open_w = P.mw[in_r0] & 0x1D, in_r0_open_b = P.mb[in_r0] & 0x1D;
    uint8_t co_r0_kn_w   = P.mw[co_r0] & 0x10, co_r0_kn_b   = P.mb[co_r0] & 0x10;
    uint8_t in_r7_open_w = P.mw[in_r7] & 0x1D, in_r7_open_b = P.mb[in_r7] & 0x1D;
    uint8_t co_r7_kn_w   = P.mw[co_r7] & 0x10, co_r7_kn_b   = P.mb[co_r7] & 0x10;
    bool in_r0_can_wr = in_r0_box_ok && !in_r0_vert_S && !(P.occ_or_empty & (1ULL<<in_r0)) && (P.mw[in_r0] & 2);
    bool co_r0_can_wr = co_r0_box_ok && !co_r0_vert_S && !(P.occ_or_empty & (1ULL<<co_r0)) && (P.mw[co_r0] & 2);
    bool in_r7_can_br = in_r7_box_ok && !(P.occ_or_empty & (1ULL<<in_r7)) && (P.mb[in_r7] & 2);
    bool co_r7_can_br = co_r7_box_ok && !(P.occ_or_empty & (1ULL<<co_r7)) && (P.mb[co_r7] & 2);
    bool w_co_can_home = (P.wp_allow[f_corner] & 2) != 0;
    bool b_co_can_home = (P.bp_allow[f_corner] & 64) != 0;

    out_half.clear();
    for (int wbt = 0; wbt <= 1; wbt++) {
        if (wbt && (!wb_can_trap || !(P.wp_allow[f_outer]&2) || !(P.wp_allow[f_inner]&2))) continue;
        for (int bbt = 0; bbt <= 1; bbt++) {
            if (bbt && (!bb_can_trap || !(P.bp_allow[f_outer]&64) || !(P.bp_allow[f_inner]&64))) continue;
            int wr_max = (wbt && w_co_can_home) ? 2 : 0;
            int br_max = (bbt && b_co_can_home) ? 2 : 0;
            DP<T> D_before_bish; D_before_bish.clear();
            for (int wrm = 0; wrm <= wr_max; wrm++) {
                if (wrm == 1 && !in_r0_can_wr) continue;
                if (wrm == 2 && !co_r0_can_wr) continue;
                for (int brm = 0; brm <= br_max; brm++) {
                    if (brm == 1 && !in_r7_can_br) continue;
                    if (brm == 2 && !co_r7_can_br) continue;
                    DP<T> D2; D2.clear();
                    for (int wo = 0; wo <= 1; wo++) {
                        if (wbt == 1 && wo == 0) continue;
                        int win_m = (wbt == 1) ? 1 : (wo == 1 ? 2 : 0);
                        for (int bo = 0; bo <= 1; bo++) {
                            if (bbt == 1 && bo == 0) continue;
                            int bin_m = (bbt == 1) ? 1 : (bo == 1 ? 2 : 0);
                            process_file(P, f_inner, D1[wo][bo], D2, win_m, bin_m,
                                         wrm != 1, brm != 1, wrm == 1, false, brm == 1,
                                         in_r0_open_w, in_r0_open_b, wrm == 2,
                                         in_r7_open_w, in_r7_open_b, brm == 2, sw);
                        }
                    }
                    if (wrm == 1) force_white_single(D2, 1, sw);
                    if (brm == 1) force_black_single(D2, 1);
                    int wco_m = wbt ? (wrm == 0 ? 2 : 1) : 0;
                    int bco_m = bbt ? (brm == 0 ? 2 : 1) : 0;
                    DP<T> D3; D3.clear();
                    process_file(P, f_corner, D2, D3, wco_m, bco_m,
                                 wrm != 2, brm != 2, wrm == 2, false, brm == 2,
                                 co_r0_kn_w, co_r0_kn_b, wrm == 1,
                                 co_r7_kn_w, co_r7_kn_b, brm == 1, sw);
                    if (wrm == 2) force_white_single(D3, 1, sw);
                    if (brm == 2) force_black_single(D3, 1);
                    D_before_bish.add_from(D3);
                }
            }
            DP<T> D4; D4.clear();
            process_file(P, f_bish, D_before_bish, D4, 0, 0,
                         !wbt, !bbt, wbt != 0, bbt != 0, false,
                         0,0,false, 0,0,false, sw);
            if (wbt) force_white_single(D4, wb_cls, sw);
            if (bbt) force_black_single(D4, bb_cls);
            out_half.add_from(D4);
        }
    }
}

// Blazing-fast factored solve_half: starts on f_corner (1 active row!), resolves {a1,b1}/{a8,b8}
// right away, runs f_inner (sparse!), merges into 4 (wo,bo) branches for f_outer, and runs f_bish ONCE!
template<typename T>
static void solve_half(const Problem& P, bool is_right, DP<T>& out_half, const SubSpace& sw) {
    if (!P.use_trapped_rooks) { solve_half_general(P, is_right, out_half, sw); return; }

    int f_corner = is_right ? 7 : 0;
    int f_inner  = is_right ? 6 : 1;
    int f_bish   = is_right ? 5 : 2;
    int f_outer  = is_right ? 4 : 3;

    auto is_spec = [&](int f) -> bool {
        u64 fbb = 0x0101010101010101ULL << f;
        return (P.vert_full_W && P.W_sq % 8 == f) || (P.vert_exact_S && (P.S_bb & fbb));
    };

    // Fast factored path requires rank 0 and rank 7 of f_corner, f_inner, f_bish to decouple from ranks 1..6!
    if (is_spec(f_corner) || is_spec(f_inner) || is_spec(f_bish)) {
        solve_half_general(P, is_right, out_half, sw);
        return;
    }

    int wb_sq = sq_idx(f_bish, 0), wb_cls = is_right ? 2 : 3;
    int bb_sq = sq_idx(f_bish, 7), bb_cls = is_right ? 3 : 2;
    int in_r0 = sq_idx(f_inner, 0), in_r7 = sq_idx(f_inner, 7);
    int co_r0 = sq_idx(f_corner, 0), co_r7 = sq_idx(f_corner, 7);

    bool wb_can_trap = !(P.occ_or_empty & (1ULL<<wb_sq)) && ((P.mw[wb_sq] & (1 << wb_cls)) != 0);
    bool bb_can_trap = !(P.occ_or_empty & (1ULL<<bb_sq)) && ((P.mb[bb_sq] & (1 << bb_cls)) != 0);
    bool in_r0_box_ok = (P.W_sq != in_r0 && P.W_sq != co_r0 && P.B_sq != in_r0 && P.B_sq != co_r0);
    bool co_r0_box_ok = (P.W_sq != co_r0 && P.B_sq != co_r0 && P.B_sq != in_r0);
    bool in_r7_box_ok = (P.W_sq != in_r7 && P.W_sq != co_r7 && P.B_sq != in_r7 && P.B_sq != co_r7);
    bool co_r7_box_ok = (P.W_sq != co_r7 && P.W_sq != in_r7 && P.B_sq != co_r7);
    bool in_r0_can_wr = in_r0_box_ok && !(P.occ_or_empty & (1ULL<<in_r0)) && (P.mw[in_r0] & 2);
    bool co_r0_can_wr = co_r0_box_ok && !(P.occ_or_empty & (1ULL<<co_r0)) && (P.mw[co_r0] & 2);
    bool in_r7_can_br = in_r7_box_ok && !(P.occ_or_empty & (1ULL<<in_r7)) && (P.mb[in_r7] & 2);
    bool co_r7_can_br = co_r7_box_ok && !(P.occ_or_empty & (1ULL<<co_r7)) && (P.mb[co_r7] & 2);

    auto app_free = [&](DP<T>& dp, int sq) {
        if (!(P.occ_or_empty & (1ULL << sq))) apply_square(dp, P.mw[sq], P.mb[sq], sw);
    };
    auto app_kn = [&](DP<T>& dp, int sq) {
        if (!(P.occ_or_empty & (1ULL << sq))) apply_square(dp, P.mw[sq] & 0x10, P.mb[sq] & 0x10, sw);
    };
    auto app_nonrook = [&](DP<T>& dp, int sq) {
        if (!(P.occ_or_empty & (1ULL << sq))) apply_square(dp, P.mw[sq] & 0x1D, P.mb[sq] & 0x1D, sw);
    };

    // Step 1: f_corner on ranks 1..6 ONLY (from 1-row init1 — practically free!)
    DP<T> init1; init1.set_one();
    DP<T> C[2][2]; // [w_co_home][b_co_home]: 0 = not home (mode 2), 1 = home (mode 1)
    for (int wc = 0; wc < 2; wc++) for (int bc = 0; bc < 2; bc++) {
        C[wc][bc].clear();
        process_file(P, f_corner, init1, C[wc][bc], wc ? 1 : 2, bc ? 1 : 2,
                     false, false, false, false, false, 0,0,false, 0,0,false, sw);
    }

    // Step 2: Apply White corner box {co_r0, in_r0} -> Wbox[wbt][bc]
    //   wbt=0: a2 free -> (C[0][bc] + C[1][bc]) with free co_r0, in_r0
    //   wbt=1: a2 NH -> C[0][bc] with free co_r0, in_r0;  a2 H -> C[1][bc] with sealed {co_r0, in_r0}
    DP<T> Wbox[2][2];
    for (int bc = 0; bc < 2; bc++) {
        Wbox[0][bc].copy_from(C[0][bc]);
        Wbox[0][bc].add_from(C[1][bc]);
        app_free(Wbox[0][bc], co_r0);
        app_free(Wbox[0][bc], in_r0);

        Wbox[1][bc].clear();
        if (wb_can_trap && (P.wp_allow[f_outer] & 2) && (P.wp_allow[f_inner] & 2)) {
            if (!C[0][bc].empty()) {
                DP<T> t; t.copy_from(C[0][bc]);
                app_free(t, co_r0); app_free(t, in_r0);
                Wbox[1][bc].add_from(t);
            }
            if (!C[1][bc].empty()) {
                if (in_r0_can_wr) {
                    DP<T> t; t.copy_from(C[1][bc]);
                    app_kn(t, co_r0); force_white_single(t, 1, sw);
                    Wbox[1][bc].add_from(t);
                }
                if (co_r0_can_wr) {
                    DP<T> t; t.copy_from(C[1][bc]);
                    app_nonrook(t, in_r0); force_white_single(t, 1, sw);
                    Wbox[1][bc].add_from(t);
                }
            }
        }
    }

    // Step 3: Apply Black corner box {co_r7, in_r7} -> E[wbt][bbt]
    DP<T> E[2][2];
    for (int wbt = 0; wbt < 2; wbt++) {
        E[wbt][0].copy_from(Wbox[wbt][0]);
        E[wbt][0].add_from(Wbox[wbt][1]);
        app_free(E[wbt][0], co_r7);
        app_free(E[wbt][0], in_r7);

        E[wbt][1].clear();
        if (bb_can_trap && (P.bp_allow[f_outer] & 64) && (P.bp_allow[f_inner] & 64)) {
            if (!Wbox[wbt][0].empty()) {
                DP<T> t; t.copy_from(Wbox[wbt][0]);
                app_free(t, co_r7); app_free(t, in_r7);
                E[wbt][1].add_from(t);
            }
            if (!Wbox[wbt][1].empty()) {
                if (in_r7_can_br) {
                    DP<T> t; t.copy_from(Wbox[wbt][1]);
                    app_kn(t, co_r7); force_black_single(t, 1);
                    E[wbt][1].add_from(t);
                }
                if (co_r7_can_br) {
                    DP<T> t; t.copy_from(Wbox[wbt][1]);
                    app_nonrook(t, in_r7); force_black_single(t, 1);
                    E[wbt][1].add_from(t);
                }
            }
        }
    }

    // Step 4: Apply wb_sq (c1) & bb_sq (c8) right on the sparse 1-file DPs E[wbt][bbt]!
    for (int wbt = 0; wbt < 2; wbt++) for (int bbt = 0; bbt < 2; bbt++) {
        if (E[wbt][bbt].empty()) continue;
        if (wbt == 0) app_free(E[wbt][bbt], wb_sq); else force_white_single(E[wbt][bbt], wb_cls, sw);
        if (bbt == 0) app_free(E[wbt][bbt], bb_sq); else force_black_single(E[wbt][bbt], bb_cls);
    }

    // Step 5: f_inner (ranks 1..6 ONLY) routed directly into G[wo_home][bo_home] (0=NH, 1=H) for f_outer!
    // Exact bijection:
    //   wo_home=1 (d2 H):  (wbt=1, b2=H)  OR  (wbt=0, b2=NH)
    //   wo_home=0 (d2 NH): (wbt=0, b2=free) = (wbt=0, b2=H) + (wbt=0, b2=NH)
    // Compute 3 White modes x 3 Black modes on sparse 1-file E:
    //   wm=0: E[0][*] with b2=H  (goes to wo=0 only)
    //   wm=1: E[0][*] with b2=NH (goes to BOTH wo=0 and wo=1!)
    //   wm=2: E[1][*] with b2=H  (goes to wo=1 only)
    DP<T> G[2][2];
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) G[i][j].clear();

    const int src_t[3]  = {0, 0, 1};
    const int p_mode[3] = {1, 2, 1}; // 1=H, 2=NH
    for (int wm = 0; wm < 3; wm++) for (int bm = 0; bm < 3; bm++) {
        const DP<T>& src = E[src_t[wm]][src_t[bm]];
        if (src.empty()) continue;
        DP<T> tmp; tmp.clear();
        process_file(P, f_inner, src, tmp, p_mode[wm], p_mode[bm],
                     false, false, false, false, false, 0,0,false, 0,0,false, sw);
        if (tmp.empty()) continue;
        // Route tmp to G[wo][bo]: wm=0->{0}, wm=1->{0,1}, wm=2->{1}
        for (int wo = 0; wo < 2; wo++) {
            if ((wm == 0 && wo == 1) || (wm == 2 && wo == 0)) continue;
            for (int bo = 0; bo < 2; bo++) {
                if ((bm == 0 && bo == 1) || (bm == 2 && bo == 0)) continue;
                G[wo][bo].add_from(tmp);
            }
        }
    }

    // Step 6: f_outer (full ranks 0..7, 4 calls -> merge into ONE DP!)
    DP<T> D_pre_bish; D_pre_bish.clear();
    for (int wo = 0; wo < 2; wo++) for (int bo = 0; bo < 2; bo++) {
        if (G[wo][bo].empty()) continue;
        process_file(P, f_outer, G[wo][bo], D_pre_bish, wo ? 1 : 2, bo ? 1 : 2,
                     true, true, false, false, false, 0,0,false, 0,0,false, sw);
    }

    // Step 7: f_bish (ranks 1..6 ONLY — SINGLE CALL on the densest file!!)
    out_half.clear();
    process_file(P, f_bish, D_pre_bish, out_half, 0, 0,
                 false, false, false, false, false, 0,0,false, 0,0,false, sw);
}

template<typename T>
static mpz_class solve_problem_multiW(const Problem& P, uint8_t forced_w_mask, bool force_general = false) {
    int nbits = __builtin_popcount(forced_w_mask);
    int tW_sub = (nbits == 1) ? (71 - STRIDE[__builtin_ctz(forced_w_mask)]) : 71;
    const SubSpace& sw = SUB[tW_sub];
    const SubSpace& sb = SUB[71];
    DP<T> L, R;
    if (force_general) {
        solve_half_general(P, false, L, sw);
        solve_half_general(P, true,  R, sw);
    } else {
        solve_half(P, false, L, sw);
        solve_half(P, true,  R, sw);
    }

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

static mpz_class solve_prob(const Problem& P, uint8_t forced_w_mask, bool force_general = false) {
    if (forced_w_mask == 0) return solve_problem_multiW<u128>(P, 0, force_general);
    return solve_problem_multiW<u64>(P, forced_w_mask, force_general);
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
        P.fixed_pieces_bb = P.occ_or_empty;
        P.W_sq = W; P.B_sq = B; P.use_trapped_rooks = false;
        P.vert_exact_S = false; P.vert_full_W = false;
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
                        if (ho || hd) { dcw[0] |= (1ULL<<c2); any_d2 = true; }
                        if (r2_orth && ho) { dcw[1] |= (1ULL<<c2); any_d2 = true; }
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

// Helper: does a specific 32-piece board satisfy Problem P (exact mirror of solve_prob + process_file!)?
struct ConcreteBoard {
    int W, B;
    int wp_r[8], bp_r[8];
    int piece[64]; // -1=empty, 0..4=W(Q,R,Bl,Bd,N), 5..9=B(Q,R,Bl,Bd,N), 10=WP, 11=BP, 12=WK, 13=BK
};

static bool board_matches_problem(const ConcreteBoard& cb, const Problem& P, uint8_t eff_cm, int fixed_c_sq) {
    // 1. Check fixed checker
    if (eff_cm) {
        int pc = cb.piece[fixed_c_sq];
        if (pc < 0 || pc >= 5 || !(eff_cm & (1 << pc))) return false;
    }
    // 2. Check pawns
    for (int f = 0; f < 8; f++) {
        if (!(P.wp_allow[f] & (1 << cb.wp_r[f]))) return false;
        if (!(P.bp_allow[f] & (1 << cb.bp_r[f]))) return false;
        if (cb.wp_r[f] >= cb.bp_r[f]) return false;
    }
    // 3. Check occ_or_empty & per-square officer masks
    for (int s = 0; s < 64; s++) {
        int pc = cb.piece[s];
        if (s == P.W_sq || s == P.B_sq || (eff_cm && s == fixed_c_sq)) continue;
        if (P.occ_or_empty & (1ULL << s)) {
            if (pc != -1) return false;
            continue;
        }
        if (pc == 10 || pc == 11 || pc == -1) continue;
        if (pc >= 0 && pc < 5) { if (!(P.mw[s] & (1 << pc))) return false; }
        else if (pc >= 5 && pc < 10) { if (!(P.mb[s] & (1 << (pc - 5)))) return false; }
    }
    // 4. Trapped back-rank bishops & trapped corner rooks (V6 sound diagonal-door rules!)
    auto is_kn_or_emp    = [](int pc) { return pc == -1 || pc == 4 || pc == 9; };
    auto is_open_inner_w = [](int pc) { return pc == -1 || pc == 12 || (pc >= 0 && pc < 5 && pc != 1) || (pc >= 5 && pc < 10 && pc != 6); };
    auto is_open_inner_b = [](int pc) { return pc == -1 || pc == 13 || (pc >= 0 && pc < 5 && pc != 1) || (pc >= 5 && pc < 10 && pc != 6); };
    auto check_wing = [&](bool is_right) -> bool {
        int fc = is_right ? 7 : 0, fi = is_right ? 6 : 1, fb = is_right ? 5 : 2, fo = is_right ? 4 : 3;
        int wb_cls = is_right ? 2 : 3, bb_cls = is_right ? 3 : 2;
        if (cb.wp_r[fo] == 1 && cb.wp_r[fi] == 1) {
            if (cb.piece[sq_idx(fb, 0)] != wb_cls) return false;
            if (P.use_trapped_rooks && cb.wp_r[fc] == 1) {
                int p1 = cb.piece[sq_idx(fi, 0)], p2 = cb.piece[sq_idx(fc, 0)];
                bool ok1 = (p1 == 1 && is_kn_or_emp(p2) && !(P.S_bb & (1ULL << sq_idx(fi, 1))));
                bool ok2 = (p2 == 1 && is_open_inner_w(p1) && !(P.S_bb & (1ULL << sq_idx(fc, 1))));
                if (!ok1 && !ok2) return false;
            }
        }
        if (cb.bp_r[fo] == 6 && cb.bp_r[fi] == 6) {
            if (cb.piece[sq_idx(fb, 7)] != 5 + bb_cls) return false;
            if (P.use_trapped_rooks && cb.bp_r[fc] == 6) {
                int p1 = cb.piece[sq_idx(fi, 7)], p2 = cb.piece[sq_idx(fc, 7)];
                bool ok1 = (p1 == 6 && is_kn_or_emp(p2));
                bool ok2 = (p2 == 6 && is_open_inner_b(p1));
                if (!ok1 && !ok2) return false;
            }
        }
        return true;
    };
    if (!check_wing(false) || !check_wing(true)) return false;

    // 5. Full-ray vertical W safety
    if (P.vert_full_W) {
        int fW = P.W_sq % 8, rW = P.W_sq / 8;
        for (int dr : {-1, 1}) {
            for (int r = rW + dr; r >= 0 && r < 8; r += dr) {
                int pc = cb.piece[sq_idx(fW, r)];
                if (pc != -1) {
                    if (pc == 5 || pc == 6) return false; // BQ or BR!
                    break;
                }
            }
        }
    }
    // 6. Vertical ray attacks on S_bb
    if (P.vert_exact_S && P.S_bb) {
        for (u64 sm = P.S_bb; sm; sm &= sm - 1) {
            int u = __builtin_ctzll(sm);
            int fu = u % 8, ru = u / 8;
            bool on_W = P.vert_full_W && (fu == P.W_sq % 8);
            for (int dr : {-1, 1}) {
                for (int r = ru + dr; r >= 0 && r < 8; r += dr) {
                    int sq = sq_idx(fu, r);
                    int pc = cb.piece[sq];
                    if (eff_cm && sq == fixed_c_sq) {
                        // Fixed checker handled by c_covers_u_for_cls; if non-B non-WQ/WR, screens!
                        if (!on_W) break;
                        continue;
                    }
                    if (pc == 0 || pc == 1) return false; // WQ or WR vertically attacks u!
                    if (pc == 13) continue; // B is transparent!
                    if (on_W) {
                        if (pc == 10 || pc == 11 || pc == 12) break; // pawn or W blocks on W-file
                    } else {
                        if (pc != -1) break; // ANY non-B piece blocks!
                    }
                }
            }
        }
    }
    return true;
}

mpz_class count_track_b_for_WB(int W, int B, mpz_class* by_kind = nullptr,
                               const ConcreteBoard* probe = nullptr, long long* probe_weight = nullptr) {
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

    auto specs = build_checkers_merged(W, B);
    mpz_class total_WB = 0;
    if (probe_weight) *probe_weight = 0;

    for (const auto& sp : specs) {
        int active_nbrs[8], na = 0;
        u64 cbit = 1ULL << sp.c_sq;
        auto c_covers_u_for_cls = [&](int cls, int i) -> bool {
            int u = nbrs[i];
            if (sp.c_sq == u) return false;
            if (cls == -1) return (w_pawn_atk[i] & cbit) != 0;
            if (cls == 4)  return (w_kn_atk[i] & cbit) != 0;
            if ((cls == 0 || cls == 1) && ((w_horz_atk[i] & cbit) ||
                ((sp.c_sq % 8 == u % 8) && !(BETWEEN_BB[sp.c_sq][u] & (1ULL << W)))))
                return true;
            if ((cls == 0 || cls == 2 || cls == 3) && (w_diag_atk[i] & cbit)) return true;
            return false;
        };
        for (int i = 0; i < nn; i++) {
            bool always_cov = false;
            if (sp.c_mask == 0) always_cov = c_covers_u_for_cls(-1, i);
            else {
                always_cov = true;
                for (int cls = 0; cls < 5; cls++)
                    if ((sp.c_mask & (1<<cls)) && !c_covers_u_for_cls(cls, i)) { always_cov = false; break; }
            }
            if (!always_cov) active_nbrs[na++] = i;
        }
        if (sp.kind == 3 && na > 4) {
            sort(active_nbrs, active_nbrs + na, [&](int ia, int ib) {
                int ua = nbrs[ia], ub = nbrs[ib];
                if (ua/8 != ub/8) return ua/8 < ub/8;
                int da = abs((ua%8) - fB), db = abs((ub%8) - fB);
                if (da != db) return da < db;
                return abs(2*(ua%8) - 7) < abs(2*(ub%8) - 7);
            });
            na = 4;
        }

        // Black exclusions: W safety (including guaranteed-empty rays through sp.must_empty!)
        u64 b_forb_n = KNIGHT_ATK[W], b_forb_o = ORTH_ADJ[W], b_forb_d = DIAG_ADJ[W], bp_forb_bb = 0;
        for (int d = 0; d < 4; d++) {
            for (int q : ORTH_RAYS[W][d]) { b_forb_o |= 1ULL<<q; if (!(sp.must_empty & (1ULL<<q))) break; }
            for (int q : DIAG_RAYS[W][d]) { b_forb_d |= 1ULL<<q; if (!(sp.must_empty & (1ULL<<q))) break; }
        }
        if (rW <= 5) {
            if (fW > 0) bp_forb_bb |= 1ULL << sq_idx(fW-1, rW+1);
            if (fW < 7) bp_forb_bb |= 1ULL << sq_idx(fW+1, rW+1);
        }
        if (sp.kind != 3) {
            u64 unp = ~RAY_MASK[B];
            for (u64 tm = sp.unpin_c_and_btw; tm; tm &= tm-1) {
                int t = __builtin_ctzll(tm);
                b_forb_n |= KNIGHT_ATK[t] & unp;
                for (int d = 0; d < 4; d++) {
                    for (int q : ORTH_RAYS[t][d]) {
                        if (unp & (1ULL<<q)) b_forb_o |= 1ULL<<q;
                        if (!(sp.must_empty & (1ULL<<q))) break;
                    }
                    for (int q : DIAG_RAYS[t][d]) {
                        if (unp & (1ULL<<q)) b_forb_d |= 1ULL<<q;
                        if (!(sp.must_empty & (1ULL<<q))) break;
                    }
                }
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

        u64 w_forb_q_base, w_forb_r_base, w_forb_bl_base, w_forb_bd_base, w_forb_n_base, wp_forb_B_base;
        if (sp.kind != 3) {
            w_forb_n_base  = KNIGHT_ATK[B];
            w_forb_r_base  = ORTH_ADJ[B];
            w_forb_bl_base = DIAG_ADJ[B];
            w_forb_bd_base = DIAG_ADJ[B];
            w_forb_q_base  = ORTH_ADJ[B] | DIAG_ADJ[B];
            wp_forb_B_base = wp_chk_B_bb;
        } else {
            w_forb_n_base  = KNIGHT_ATK[B] & ~sp.dc_w_forbid[4];
            w_forb_r_base  = ORTH_ADJ[B]   & ~sp.dc_w_forbid[1];
            w_forb_bl_base = DIAG_ADJ[B]   & ~sp.dc_w_forbid[2];
            w_forb_bd_base = DIAG_ADJ[B]   & ~sp.dc_w_forbid[3];
            w_forb_q_base  = (ORTH_ADJ[B] | DIAG_ADJ[B]) & ~sp.dc_w_forbid[0];
            u64 dcp_bb = 0;
            if (rB >= 3) {
                for (int f = 0; f < 8; f++) if (sp.dc_p_file_mask & (1<<f)) dcp_bb |= 1ULL << sq_idx(f, rB-1);
            }
            wp_forb_B_base = wp_chk_B_bb & ~dcp_bb;
        }

        u64 fixed_occ_base = (1ULL<<W) | (1ULL<<B) | sp.must_empty | (sp.c_mask ? (1ULL<<sp.c_sq) : 0ULL);
        u64 fixed_pcs_bb   = (1ULL<<W) | (1ULL<<B) | (sp.c_mask ? (1ULL<<sp.c_sq) : 0ULL);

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
            uint8_t eff_cm = sp.c_mask;
            if (eff_cm) {
                for (int cls = 0; cls < 5; cls++) {
                    if (!(eff_cm & (1<<cls))) continue;
                    bool attacks_s = false;
                    for (int j = 0; j < na; j++) if (smask & (1<<j)) {
                        if (c_covers_u_for_cls(cls, active_nbrs[j])) { attacks_s = true; break; }
                    }
                    if (attacks_s) eff_cm &= ~(1<<cls);
                }
                if (eff_cm == 0) continue;
            }

            for (int dc_forb = 0; dc_forb < dc_iters; dc_forb++) {
                int sign = ((s_bits + dc_forb) & 1) ? -1 : 1;
                Problem P{};
                P.occ_or_empty = fixed_occ_base;
                P.fixed_pieces_bb = fixed_pcs_bb;
                P.W_sq = W; P.B_sq = B;
                P.use_trapped_rooks = true;
                P.S_bb = s_bb;
                P.vert_exact_S = (s_bb != 0);
                P.vert_full_W = true;

                u64 w_fr  = w_forb_r_base  | s_horz | (dc_forb ? sp.dc_w_forbid[1] : 0ULL);
                u64 w_fq  = w_forb_q_base  | s_horz | s_diag | (dc_forb ? sp.dc_w_forbid[0] : 0ULL);
                u64 w_fbl = w_forb_bl_base | s_diag | (dc_forb ? sp.dc_w_forbid[2] : 0ULL);
                u64 w_fbd = w_forb_bd_base | s_diag | (dc_forb ? sp.dc_w_forbid[3] : 0ULL);
                u64 w_fn  = w_forb_n_base  | s_kn   | (dc_forb ? sp.dc_w_forbid[4] : 0ULL);
                for (int s = 0; s < 64; s++) {
                    u64 sb = 1ULL << s; int col = sq_col(s);
                    uint8_t mw = 0;
                    if (!(w_fq & sb)) mw |= (1<<0);
                    if (!(w_fr & sb)) mw |= (1<<1);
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
                u64 wp_forb = fixed_occ_base | s_wp | wp_forb_B_base;
                if (sp.kind == 3 && dc_forb && sp.dc_p_file_mask)
                    for (int f=0; f<8; f++) if (sp.dc_p_file_mask & (1<<f)) wp_forb |= 1ULL<<sq_idx(f, rB-1);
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

                if (probe) {
                    if (board_matches_problem(*probe, P, eff_cm, sp.c_sq)) *probe_weight += sign;
                } else {
                    mpz_class val = solve_prob(P, eff_cm);
                    if (sign > 0) spec_sum += val;
                    else spec_sum -= val;
                }
            }
        }
        if (!probe) {
            assert(spec_sum >= 0);
            total_WB += spec_sum;
            if (by_kind) by_kind[sp.kind] += spec_sum;
        }
    }
    return total_WB;
}

static void run_selftest() {
    cout << "=== RUNNING TRACK B V6 COMPREHENSIVE SELFTEST ===" << endl;
    // 1. Linear Case 2 vs 15-pair Case 4 on file(W)
    mt19937_64 rng(42);
    for (int t = 0; t < 40; t++) {
        int W = rng() % 64, B = rng() % 64;
        if (W == B || (KING_ATK[W] & (1ULL<<B))) { t--; continue; }
        Problem P{};
        P.W_sq = W; P.B_sq = B; P.use_trapped_rooks = true;
        P.vert_full_W = true; P.vert_exact_S = false;
        P.occ_or_empty = (1ULL<<W) | (1ULL<<B);
        P.fixed_pieces_bb = P.occ_or_empty;
        for (int s = 0; s < 64; s++) {
            int col = sq_col(s);
            P.mw[s] = (1<<0)|(1<<1)|(1<<4)|(col ? (1<<2) : (1<<3));
            P.mb[s] = (1<<0)|(1<<1)|(1<<4)|(col ? (1<<2) : (1<<3));
        }
        for (int f = 0; f < 8; f++) {
            uint8_t wa = 0, ba = 0;
            for (int r = 1; r <= 5; r++) if (!(P.occ_or_empty & (1ULL<<sq_idx(f,r)))) wa |= (1<<r);
            for (int r = 2; r <= 6; r++) if (!(P.occ_or_empty & (1ULL<<sq_idx(f,r)))) ba |= (1<<r);
            P.wp_allow[f] = wa; P.bp_allow[f] = ba;
        }
        int fW = W % 8;
        DP<u64> in_dp, out_lin, out_15;
        in_dp.set_one(); out_lin.clear(); out_15.clear();
        bool r0s = (t % 3 == 1), r7s = (t % 4 == 1), r7b = (t % 4 == 2);
        process_file(P, fW, in_dp, out_lin, 0, 0, !r0s, !(r7s||r7b), r0s, r7s, r7b, 0,0,false, 0,0,false, SUB[71], false);
        process_file(P, fW, in_dp, out_15,  0, 0, !r0s, !(r7s||r7b), r0s, r7s, r7b, 0,0,false, 0,0,false, SUB[71], true);
        assert(out_lin.equals(out_15));
    }
    cout << "[PASS 1/4] Linear W-file sweep == 15-pair reference (40/40 bit-for-bit!)" << endl;

    // 2. Factored solve_half vs General solve_half (explicitly includes W in {b1,g1} and B in {b8,g8}!)
    const int forced_W[6] = {sq_idx(1,0), sq_idx(6,0), sq_idx(4,0), sq_idx(4,0), sq_idx(1,0), sq_idx(6,0)};
    const int forced_B[6] = {sq_idx(7,7), sq_idx(7,7), sq_idx(1,7), sq_idx(6,7), sq_idx(6,7), sq_idx(1,7)};
    for (int t = 0; t < 36; t++) {
        int W = (t < 6) ? forced_W[t] : (int)(rng() % 64);
        int B = (t < 6) ? forced_B[t] : (int)(rng() % 64);
        if (W == B || (KING_ATK[W] & (1ULL<<B))) { t--; continue; }
        Problem P{};
        P.W_sq = W; P.B_sq = B; P.use_trapped_rooks = true;
        P.vert_full_W = true; P.vert_exact_S = false;
        P.occ_or_empty = (1ULL<<W) | (1ULL<<B);
        P.fixed_pieces_bb = P.occ_or_empty;
        for (int s = 0; s < 64; s++) {
            int col = sq_col(s);
            P.mw[s] = (rng() & 31) & ((1<<0)|(1<<1)|(1<<4)|(col ? (1<<2) : (1<<3)));
            P.mb[s] = (rng() & 31) & ((1<<0)|(1<<1)|(1<<4)|(col ? (1<<2) : (1<<3)));
        }
        for (int f = 0; f < 8; f++) {
            uint8_t wa = 0, ba = 0;
            for (int r = 1; r <= 5; r++) if (!(P.occ_or_empty & (1ULL<<sq_idx(f,r)))) wa |= (1<<r);
            for (int r = 2; r <= 6; r++) if (!(P.occ_or_empty & (1ULL<<sq_idx(f,r)))) ba |= (1<<r);
            P.wp_allow[f] = wa; P.bp_allow[f] = ba;
        }
        DP<u128> fastL, genL, fastR, genR;
        solve_half(P, false, fastL, SUB[71]); solve_half_general(P, false, genL, SUB[71]);
        solve_half(P, true,  fastR, SUB[71]); solve_half_general(P, true,  genR, SUB[71]);
        assert(fastL.equals(genL));
        assert(fastR.equals(genR));
    }
    cout << "[PASS 2/4] Fast factored solve_half == General solve_half (36/36 incl. corner doors bit-for-bit!)" << endl;

    // 3. Brute-force single-file verification of Case 3 (exact vertical pawn+officer blocking on S_bb!)
    for (int t = 0; t < 24; t++) {
        int f = 3, rB = 2 + (t % 4), B = sq_idx(f + (t%2), rB), W = sq_idx(0, 0);
        int sm_pat = 1 + (t % 7); // all 7 non-empty subsets of {rB-1, rB, rB+1}!
        u64 s_bb = 0;
        for (int k = 0; k < 3; k++) if (sm_pat & (1<<k)) s_bb |= (1ULL << sq_idx(f, rB - 1 + k));
        if (s_bb & (1ULL << B)) s_bb &= ~(1ULL << B);
        if (!s_bb) continue;

        Problem P{};
        P.W_sq = W; P.B_sq = B; P.S_bb = s_bb;
        P.vert_exact_S = true; P.vert_full_W = false;
        P.occ_or_empty = (1ULL<<W) | (1ULL<<B);
        P.fixed_pieces_bb = P.occ_or_empty;
        for (int s = 0; s < 64; s++) {
            int col = sq_col(s);
            // Allow Q, R, N for W; Q, N for B (small branching for fast brute force!)
            P.mw[s] = (1<<0) | (1<<1) | (1<<4);
            P.mb[s] = (s_bb & (1ULL<<s)) ? 0 : ((1<<0) | (1<<4));
        }
        uint8_t wa = 0, ba = 0;
        for (int r = 1; r <= 5; r++) if (sq_idx(f,r) != B) wa |= (1<<r);
        for (int r = 2; r <= 6; r++) if (sq_idx(f,r) != B && !(s_bb & (1ULL<<sq_idx(f,r)))) ba |= (1<<r);
        P.wp_allow[f] = wa; P.bp_allow[f] = ba;

        DP<u64> in_dp, out_dp;
        in_dp.set_one(); out_dp.clear();
        process_file(P, f, in_dp, out_dp, 0, 0, true, true, false, false, false, 0,0,false, 0,0,false, SUB[71]);

        // Brute-force enumerate EVERY valid assignment on file f!
        DP<u64> brute; brute.clear();
        int cell[8]; // -1 empty, 10 wp, 11 bp, 13 B, 0 WQ, 1 WR, 4 WN, 5 BQ, 9 BN
        function<void(int,int,int,int,int,int)> dfs = [&](int r, int wq, int wr, int wn, int bq, int bn) {
            if (r == 8) {
                // Verify NO WQ(0)/WR(1) vertically attacks ANY u in s_bb (with B transparent, everything else blocking!)
                for (u64 sm = s_bb; sm; sm &= sm - 1) {
                    int ur = __builtin_ctzll(sm) / 8;
                    for (int dr : {-1, 1}) {
                        for (int rr = ur + dr; rr >= 0 && rr < 8; rr += dr) {
                            int c = cell[rr];
                            if (c == 0 || c == 1) return; // WQ/WR attacks u!
                            if (c == 13 || c == -1) continue; // B transparent, empty transparent
                            break; // blocked by pawn or non-WQ/WR officer!
                        }
                    }
                }
                int ws = enc72(wq, wr, 0, 0, wn), bs = enc72(bq, 0, 0, 0, bn);
                if (!brute.is_active(ws)) {
                    memset(brute.v[ws], 0, 72 * sizeof(u64));
                    if (ws < 64) brute.act_lo |= 1ULL << ws; else brute.act_hi |= 1ULL << (ws - 64);
                }
                brute.v[ws][bs]++;
                return;
            }
            if (cell[r] != -2) { dfs(r+1, wq, wr, wn, bq, bn); return; }
            cell[r] = -1; dfs(r+1, wq, wr, wn, bq, bn);
            if (wq < 1) { cell[r] = 0; dfs(r+1, wq+1, wr, wn, bq, bn); }
            if (wr < 2) { cell[r] = 1; dfs(r+1, wq, wr+1, wn, bq, bn); }
            if (wn < 2) { cell[r] = 4; dfs(r+1, wq, wr, wn+1, bq, bn); }
            if (!(s_bb & (1ULL<<sq_idx(f,r)))) {
                if (bq < 1) { cell[r] = 5; dfs(r+1, wq, wr, wn, bq+1, bn); }
                if (bn < 2) { cell[r] = 9; dfs(r+1, wq, wr, wn, bq, bn+1); }
            }
            cell[r] = -2;
        };
        for (int w = 1; w <= 5; w++) if (wa & (1<<w))
            for (int b = w+1; b <= 6; b++) if (ba & (1<<b)) {
                for (int r=0; r<8; r++) cell[r] = -2;
                if (B % 8 == f) cell[B / 8] = 13;
                cell[w] = 10; cell[b] = 11;
                dfs(0, 0, 0, 0, 0, 0);
            }
        assert(out_dp.equals(brute));
    }
    cout << "[PASS 3/4] Case 3 exact vertical pawn+officer S-ray DP == Brute Force (all 7 subset shapes bit-for-bit!)" << endl;

    // 4. Exact file-reflection symmetry on 14 pairs (explicitly includes W=b1/g1 & B=b8/g8!)
    for (int t = 0; t < 14; t++) {
        int W = (t == 0) ? sq_idx(1,0) : ((t == 1) ? sq_idx(4,0) : (int)(rng() % 64));
        int B = (t == 0) ? sq_idx(7,7) : ((t == 1) ? sq_idx(1,7) : (int)(rng() % 64));
        if (W == B || (KING_ATK[W] & (1ULL<<B))) { t--; continue; }
        mpz_class v1 = count_track_b_for_WB(W, B);
        mpz_class v2 = count_track_b_for_WB(mirror_sq(W), mirror_sq(B));
        assert(v1 == v2);
    }
    cout << "[PASS 4/4] Exact file-reflection symmetry count(W,B) == count(mirror(W),mirror(B)) (14/14 bit-for-bit!)" << endl;
    cout << "=== ALL SELFTESTS PASSED 100.000% ===" << endl;
}

static void run_check_fens(const string& path) {
    ifstream fin(path);
    assert(fin.good());
    string line;
    int total = 0, passed = 0, failed = 0;
    long long min_w = 1e9, max_w = -1e9;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        // Parse FEN piece placement field (first token)
        istringstream iss(line);
        string placement;
        iss >> placement;
        ConcreteBoard cb{};
        for (int s = 0; s < 64; s++) cb.piece[s] = -1;
        for (int f = 0; f < 8; f++) { cb.wp_r[f] = -1; cb.bp_r[f] = -1; }
        int r = 7, f = 0;
        for (char ch : placement) {
            if (ch == '/') { r--; f = 0; continue; }
            if (ch >= '1' && ch <= '8') { f += ch - '0'; continue; }
            int s = sq_idx(f, r), col = sq_col(s);
            if      (ch == 'K') { cb.W = s; cb.piece[s] = 12; }
            else if (ch == 'k') { cb.B = s; cb.piece[s] = 13; }
            else if (ch == 'P') { cb.wp_r[f] = r; cb.piece[s] = 10; }
            else if (ch == 'p') { cb.bp_r[f] = r; cb.piece[s] = 11; }
            else if (ch == 'Q') cb.piece[s] = 0;
            else if (ch == 'R') cb.piece[s] = 1;
            else if (ch == 'B') cb.piece[s] = col ? 2 : 3;
            else if (ch == 'N') cb.piece[s] = 4;
            else if (ch == 'q') cb.piece[s] = 5;
            else if (ch == 'r') cb.piece[s] = 6;
            else if (ch == 'b') cb.piece[s] = col ? 7 : 8;
            else if (ch == 'n') cb.piece[s] = 9;
            f++;
        }
        long long w = 0;
        count_track_b_for_WB(cb.W, cb.B, nullptr, &cb, &w);
        total++;
        min_w = min(min_w, w); max_w = max(max_w, w);
        if (w >= 1) passed++;
        else {
            failed++;
            if (failed <= 5) cout << "  [FAIL weight=" << w << "] " << line << endl;
        }
    }
    cout << "[CHECK-FENS] " << path << ": " << passed << "/" << total
         << " PASSED (failed=" << failed << ", weight range [" << min_w << ", " << max_w << "])" << endl;
    assert(failed == 0);
}

int main(int argc, char** argv) {
    init_chess(); init_72();
    string mode = (argc >= 2) ? argv[1] : "--selftest";
    double t0 = omp_get_wtime();

    if (mode == "--selftest") {
        run_selftest();
        // Also run 33-digit calibration!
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
        cout << "[CALIBRATE V6] Elapsed: " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "[CALIBRATE V6] Computed: " << full << endl;
        assert(full == mpz_class("135797938796775179932723962116640"));
        cout << "[CALIBRATE V6] EXACT 33-DIGIT MATCH VERIFIED!!" << endl;
    } else if (mode == "--check-fens") {
        assert(argc >= 3);
        run_check_fens(argv[2]);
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
        vector<array<mpz_class, 4>> bk(N);
        #pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < N; i++) {
            old_v[i] = count_ceiling_for_WB(samp[i].first, samp[i].second);
            new_v[i] = count_track_b_for_WB(samp[i].first, samp[i].second, bk[i].data());
        }
        mpz_class so=0, sn=0, sk[4]={0,0,0,0};
        for (int i=0; i<N; i++) {
            assert(new_v[i] <= old_v[i]);
            so += old_v[i]; sn += new_v[i];
            for (int k=0; k<4; k++) sk[k] += bk[i][k];
        }
        double dt = omp_get_wtime() - t0;
        double ratio = mpf_class(so).get_d() / mpf_class(sn).get_d();
        cout << "[BENCH V6 N=" << N << "] Elapsed: " << fixed << setprecision(2) << dt
             << "s (est full 1806 pairs: " << (dt * 1806.0 / N) << "s)" << endl;
        cout << "  Old ceiling sum: " << so << endl;
        cout << "  New Track B sum: " << sn << endl;
        cout << "  Exact cut ratio: " << setprecision(2) << ratio << "x ("
             << setprecision(2) << (100.0*(1.0 - 1.0/ratio)) << "% cut!)" << endl;
        const char* kn[4] = {"Pawn", "Knight", "SingleSlider", "DoubleCheck"};
        for (int k=0; k<4; k++) {
            double pct = 100.0 * mpf_class(sk[k]).get_d() / mpf_class(sn).get_d();
            cout << "    kind " << k << " (" << kn[k] << "): " << setprecision(2) << pct << "%" << endl;
        }
    } else if (mode == "--half") {
        int half = (argc >= 3) ? atoi(argv[2]) : 0;
        int f0 = half ? 4 : 0, f1 = half ? 8 : 4;
        vector<pair<int,int>> all_pairs;
        for (int fw=f0; fw<f1; fw++) for (int rw=0; rw<8; rw++) {
            int W = sq_idx(fw, rw);
            for (int B=0; B<64; B++) if (B!=W && !(KING_ATK[W]&(1ULL<<B))) all_pairs.push_back({W,B});
        }
        int i0 = (argc >= 5) ? max(0, atoi(argv[3])) : 0;
        int i1 = (argc >= 5) ? min((int)all_pairs.size(), atoi(argv[4])) : (int)all_pairs.size();
        vector<pair<int,int>> pairs(all_pairs.begin() + i0, all_pairs.begin() + i1);
        vector<mpz_class> res(pairs.size());
        vector<array<mpz_class, 4>> bk(pairs.size());
        atomic<int> done_cnt{0};
        #pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < (int)pairs.size(); i++) {
            res[i] = count_track_b_for_WB(pairs[i].first, pairs[i].second, bk[i].data());
            int d = ++done_cnt;
            if (d % 100 == 0 || d == (int)pairs.size()) {
                #pragma omp critical
                cout << "[HALF " << half << " " << i0 << ":" << i1 << "] " << d << "/" << pairs.size()
                     << " (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)" << endl;
            }
        }
        mpz_class half_sum = 0, sk[4] = {0,0,0,0};
        for (size_t i = 0; i < pairs.size(); i++) {
            half_sum += res[i];
            for (int k=0; k<4; k++) sk[k] += bk[i][k];
        }
        cout << "[HALF " << half << " " << i0 << ":" << i1 << "] DONE in " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "  Range sum:       " << half_sum << endl;
        if (i0 == 0 && i1 == (int)all_pairs.size()) {
            cout << "  Half sum:        " << half_sum << endl;
            cout << "  Per winner (x2): " << (half_sum * 2) << endl;
            cout << "  Combined   (x4): " << (half_sum * 4) << endl;
        }
        const char* kn[4] = {"Pawn", "Knight", "SingleSlider", "DoubleCheck"};
        for (int k=0; k<4; k++) {
            double pct = 100.0 * mpf_class(sk[k]).get_d() / mpf_class(half_sum).get_d();
            cout << "    kind " << k << " (" << kn[k] << ") sum: " << sk[k]
                 << " (" << setprecision(2) << pct << "%)" << endl;
        }
    }
    return 0;
}
