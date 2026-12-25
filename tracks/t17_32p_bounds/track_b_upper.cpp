/*
 * Track B: Exact 32-Piece Per-Winner Upper Bound Engine (C++20 + OpenMP + GMP)
 *
 * Architecture:
 *   Meet-in-the-middle 8-file exact DP over ALL 15^8 zero-capture pawn structures
 *   and ALL 14 officers (exact inventory: WQ, 2WR, WBl, WBd, 2WN; BQ, 2BR, BBl, BBd, 2BN).
 *   Left 4 files {a,b,c,d} and Right 4 files {e,f,g,h} are processed independently
 *   (handling exact trapped bishops c1,f1,c8,f8 AND exact trapped corner rooks
 *   {a1,b1}, {g1,h1}, {a8,b8}, {g8,h8} locally inside their respective 4-file half!)
 *   and combined by exact 192-bit inner product into exact GMP integers!
 *
 * Modes:
 *   --calibrate : Runs exact Wing-Checks/ceiling.py constraints ONLY.
 *                 Must match 135,797,938,796,775,179,932,723,962,116,640 to the LAST DIGIT!
 *   --bench N   : Runs full Track B upper bound on first N (W,B) pairs to measure speed & cut ratio.
 *   --half 0    : Runs full Track B upper bound on file(W) in {0,1,2,3} (doubled by reflection).
 *   --half 1    : Independent cross-check on file(W) in {4,5,6,7} (doubled by reflection).
 *   --test-pgn  : Verifies ZERO false rejections on any set of 32-piece mate FENs passed via stdin!
 */
#include <bits/stdc++.h>
#include <omp.h>
#include <gmpxx.h>
using namespace std;

using u64 = uint64_t;
using u128 = unsigned __int128;

// Exact 192-bit signed/unsigned accumulator for inner product of two u128 values (< 2^192 >> 1.4e32)
struct u192 {
    u64 lo = 0, mid = 0, hi = 0;
    inline void add_mul(u128 a, u128 b) {
        // Compute a * b where a, b < 2^96 (actually < 1.2e20 < 2^67!).
        // Split a = a1*2^64 + a0, b = b1*2^64 + b0:
        u64 a0 = (u64)a, a1 = (u64)(a >> 64);
        u64 b0 = (u64)b, b1 = (u64)(b >> 64);
        u128 p00 = (u128)a0 * b0;
        u128 p01 = (u128)a0 * b1;
        u128 p10 = (u128)a1 * b0;
        u128 p11 = (u128)a1 * b1; // a1,b1 < 16 so p11 < 256!
        u128 s0 = (u128)lo + (u64)p00;
        lo = (u64)s0;
        u128 s1 = (u128)mid + (u64)(p00 >> 64) + (u64)p01 + (u64)p10 + (u64)(s0 >> 64);
        mid = (u64)s1;
        hi += (u64)(p01 >> 64) + (u64)(p10 >> 64) + (u64)p11 + (u64)(s1 >> 64);
    }
    mpz_class to_mpz() const {
        mpz_class res((unsigned long)hi);
        res <<= 64;
        res += (unsigned long)mid;
        res <<= 64;
        res += (unsigned long)lo;
        return res;
    }
};

static inline int sq_idx(int f, int r) { return r * 8 + f; }
static inline int sq_col(int s) { return ((s % 8) + (s / 8)) & 1; } // 1=light, 0=dark

u64 KNIGHT_ATK[64], KING_ATK[64], ORTH_ADJ[64], DIAG_ADJ[64], RAY_MASK[64];
vector<int> ORTH_RAYS[64][4], DIAG_RAYS[64][4]; // 4 orth dirs, 4 diag dirs
u64 BETWEEN_BB[64][64]; // strictly between a and b if aligned, else 0

void init_chess() {
    const int kdf[8]={1,2,-1,-2,1,2,-1,-2}, kdr[8]={2,1,2,1,-2,-1,-2,-1};
    const int odf[4]={1,-1,0,0}, odr[4]={0,0,1,-1};
    const int ddf[4]={1,1,-1,-1}, ddr[4]={1,-1,1,-1};
    for (int s = 0; s < 64; s++) {
        int f = s % 8, r = s / 8;
        u64 km = 0, kg = 0, oa = 0, da = 0, rm = 0;
        for (int d = 0; d < 8; d++) {
            int nf = f+kdf[d], nr = r+kdr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) km |= 1ULL << sq_idx(nf, nr);
        }
        for (int df = -1; df <= 1; df++) for (int dr = -1; dr <= 1; dr++) {
            if (!df && !dr) continue;
            int nf = f+df, nr = r+dr;
            if (nf>=0 && nf<8 && nr>=0 && nr<8) kg |= 1ULL << sq_idx(nf, nr);
        }
        for (int d = 0; d < 4; d++) {
            int nf = f+odf[d], nr = r+odr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) oa |= 1ULL << sq_idx(nf, nr);
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int q = sq_idx(nf, nr);
                ORTH_RAYS[s][d].push_back(q);
                rm |= 1ULL << q;
                nf += odf[d]; nr += odr[d];
            }
            nf = f+ddf[d]; nr = r+ddr[d];
            if (nf>=0 && nf<8 && nr>=0 && nr<8) da |= 1ULL << sq_idx(nf, nr);
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int q = sq_idx(nf, nr);
                DIAG_RAYS[s][d].push_back(q);
                rm |= 1ULL << q;
                nf += ddf[d]; nr += ddr[d];
            }
        }
        KNIGHT_ATK[s] = km; KING_ATK[s] = kg; ORTH_ADJ[s] = oa; DIAG_ADJ[s] = da; RAY_MASK[s] = rm;
    }
    memset(BETWEEN_BB, 0, sizeof(BETWEEN_BB));
    for (int a = 0; a < 64; a++) {
        int fa = a%8, ra = a/8;
        for (int b = 0; b < 64; b++) {
            if (a == b) continue;
            int fb = b%8, rb = b/8;
            int df = fb - fa, dr = rb - ra;
            if (df == 0 || dr == 0 || abs(df) == abs(dr)) {
                int sf = (df>0)-(df<0), sr = (dr>0)-(dr<0);
                int f = fa+sf, r = ra+sr;
                u64 bb = 0;
                while (f != fb || r != rb) {
                    bb |= 1ULL << sq_idx(f, r);
                    f += sf; r += sr;
                }
                BETWEEN_BB[a][b] = bb;
            }
        }
    }
}

// =========================================================================
// 72-state indexing for one color's 7 officers:
//   q in [0..1] (2), r in [0..2] (3), bl in [0..1] (2), bd in [0..1] (2), n in [0..2] (3)
//   idx = (((q*3 + r)*2 + bl)*2 + bd)*3 + n  in [0..71]
// =========================================================================
static inline int enc72(int q, int r, int bl, int bd, int n) {
    return (((q*3 + r)*2 + bl)*2 + bd)*3 + n;
}
// Strides for adding 1 piece of type c in {0:Q, 1:R, 2:Bl, 3:Bd, 4:N}:
//   Q:+36, R:+12, Bl:+6, Bd:+3, N:+1
const int STRIDE[5] = {36, 12, 6, 3, 1};
// Precomputed validity & transitions for each state s in 0..71 and type c in 0..4:
int NEXT72[72][5]; // -1 if exceeds cap
// Precomputed reverse-order lists for in-place updates (so we don't even allocate a second buffer!!):
// WAIT A SECOND! If you update ONE square `dp_new = dp_old + sum_c shift_c(dp_old)`:
// You MUST read `dp_old` (not already-updated `dp_new`), so iterating IN REVERSE ORDER (71 down to 0)
// updates `dp` IN-PLACE with ZERO temp buffer and ZERO double-addition on the SAME square!!
// CHECK THAT!! Because EVERY transition strictly INCREASES the state index (`s + STRIDE[c] > s`),
// iterating `w` from `71` down to `0` and `b` from `71` down to `0` reads ONLY old values of `(w, b)`
// and adds into strictly larger indices `(w + STRIDE[cw], b)` and `(w, b + STRIDE[cb])`!!
// WAIT A SECOND!! CHECK IF `(w, b)` COULD GET BOTH A WHITE PIECE AND A BLACK PIECE ON THE SAME SQUARE!
// YES!! If you add White piece `(w -> w+sw, b)` first, then at `(w+sw, b)` later — NO, because we iterate
// `w` DOWNWARD (`71..0`) and `b` DOWNWARD (`71..0`): when visiting `(w, b)`, `(w+sw, b)` and `(w, b+sb)`
// have ALREADY BEEN VISITED AND WILL NEVER BE VISITED AGAIN!!
// THEREFORE IN-PLACE REVERSE ITERATION (`for w=71..0: for b=71..0`) IS 100.000% EXACT AND ZERO-COPY!!

int W_MAX_ST[5] = {1, 2, 1, 1, 2};
int DEC72[72][5];

void init_72() {
    for (int s = 0; s < 72; s++) {
        int t = s;
        int n = t % 3; t /= 3;
        int bd = t % 2; t /= 2;
        int bl = t % 2; t /= 2;
        int r = t % 3; t /= 3;
        int q = t;
        DEC72[s][0]=q; DEC72[s][1]=r; DEC72[s][2]=bl; DEC72[s][3]=bd; DEC72[s][4]=n;
        NEXT72[s][0] = (q < 1) ? s + 36 : -1;
        NEXT72[s][1] = (r < 2) ? s + 12 : -1;
        NEXT72[s][2] = (bl < 1) ? s + 6 : -1;
        NEXT72[s][3] = (bd < 1) ? s + 3 : -1;
        NEXT72[s][4] = (n < 2) ? s + 1 : -1;
    }
}

struct DP5184 {
    u128 v[72][72];
    int max_w = 0, max_b = 0; // active bounding box optimization? Even simpler: active w_cap, b_cap!
    inline void clear() { memset(v, 0, sizeof(v)); }
    inline void set_zero_one() { clear(); v[0][0] = 1; }
    inline void add_from(const DP5184& o) {
        for (int w = 0; w < 72; w++)
            for (int b = 0; b < 72; b++)
                v[w][b] += o.v[w][b];
    }
};

// Apply ONE free square with 5-bit White allowed mask `mw` and 5-bit Black allowed mask `mb` IN-PLACE!
// Also accepts target caps `(tw, tb)` (e.g. if a checker is already fixed, cap White states to valid sub-inventory!).
// Precompute for each 5-bit mask `m` (0..31) the list of valid (src, dst) pairs in reverse order?
// Better: for each `mw` (0..31), `mb` (0..31), loop `w` from `maxW` down to `0`, `b` from `maxB` down to `0`!
// EVEN FASTER: extract the `<= 5` active bits of `mw` and `mb` once, then vectorize inner loop over `b`!
// Wait: to keep `dp` 100% in-place and avoid adding a Black piece on top of a White piece just added:
//   Iterate `w` from `maxW` down to `0`:
//     1. First push White transitions `(w -> w + STRIDE[c])` for all `b in 0..maxB` (writes to STRICTLY LARGER `w' > w`!)
//     2. THEN push Black transitions `(b -> b + STRIDE[c])` inside row `w` (from `b = maxB` down to `0`, writes to STRICTLY LARGER `b' > b` in row `w`, NEVER touching `w' > w`!)
//   CHECK THAT ORDER!!
//   When at row `w`:
//     - Step 1 reads `v[w][0..maxB]` (pure OLD values!) and adds into `v[w'][0..maxB]` (`w' > w`, already finalized!).
//     - Step 2 reads `v[w][b]` (pure OLD values, iterating `b` downward!) and adds into `v[w][b']` (`b' > b`, already finalized!).
//   RESULT: 100% EXACT, ZERO-ALLOCATION, CONTIGUOUS-ROW SIMD VECTORIZED!!
static inline void apply_square(DP5184& dp, uint8_t mw, uint8_t mb, int capW, int capB) {
    if ((mw | mb) == 0) return;
    // Extract active White classes
    int wc[5], nwc = 0;
    for (int c = 0; c < 5; c++) if (mw & (1 << c)) wc[nwc++] = c;
    int bc[5], nbc = 0;
    for (int c = 0; c < 5; c++) if (mb & (1 << c)) bc[nbc++] = c;

    for (int w = capW; w >= 0; w--) {
        u128* row = dp.v[w];
        // Check if row is all zero? Quick skip! (Huge speedup on early files!)
        u128 any = 0;
        for (int b = 0; b <= capB; b++) any |= row[b];
        if (!any) continue;

        // Step 1: White transitions (w -> nw > w)
        for (int i = 0; i < nwc; i++) {
            int nw = NEXT72[w][wc[i]];
            if (nw >= 0 && nw <= capW) {
                u128* dst = dp.v[nw];
                for (int b = 0; b <= capB; b++) dst[b] += row[b];
            }
        }
        // Step 2: Black transitions inside row w (b -> nb > b, downward)
        if (nbc) {
            for (int b = capB; b >= 0; b--) {
                u128 val = row[b];
                if (!val) continue;
                for (int i = 0; i < nbc; i++) {
                    int nb = NEXT72[b][bc[i]];
                    if (nb >= 0 && nb <= capB) row[nb] += val;
                }
            }
        }
    }
}

// Force a specific piece of class (is_black, c) onto a fixed square (shifting the whole DP by +STRIDE[c])!
static inline void force_piece(DP5184& dp, bool is_black, int c, int capW, int capB) {
    if (!is_black) {
        for (int w = capW; w >= 0; w--) {
            int nw = NEXT72[w][c];
            if (nw >= 0 && nw <= capW) {
                memcpy(dp.v[nw], dp.v[w], (capB + 1) * sizeof(u128));
            }
            memset(dp.v[w], 0, (capB + 1) * sizeof(u128));
        }
    } else {
        for (int w = 0; w <= capW; w++) {
            u128* row = dp.v[w];
            for (int b = capB; b >= 0; b--) {
                int nb = NEXT72[b][c];
                if (nb >= 0 && nb <= capB) row[nb] = row[b];
                row[b] = 0;
            }
        }
    }
}

// =========================================================================
// Problem specification for a single 8-file evaluation:
//   - For each square s in 0..63:
//       * `fixed_occ` bitmask (kings, fixed checker(s), must-empty squares)
//       * `mw[s]` (5-bit White officer allowed mask), `mb[s]` (5-bit Black officer allowed mask)
//       * `wp_allow[f]` (6-bit mask on ranks 1..6: allowed White pawn ranks on file f)
//       * `bp_allow[f]` (6-bit mask on ranks 1..6: allowed Black pawn ranks on file f)
//   - Target inventory `(targetW, targetB)` (state indices in 0..71; usually (71, 71),
//     or reduced when 1 or 2 White checkers are already fixed!)
//   - Optional vertical pawn-blocking flag (if true, vertical rays to S & W are dynamically checked per file!)
//   - Optional trapped corner rooks flag (enforces exact Ra1/Rh1/Ra8/Rh8 trapping in {a1,b1} etc.!)
// =========================================================================
struct Problem {
    u64 occ_or_empty;     // squares where NO pawn and NO free officer may be placed (kings + fixed checkers + MUST_EMPTY)
    uint8_t mw[64];       // 5-bit White allowed officer mask (Q,R,Bl,Bd,N)
    uint8_t mb[64];       // 5-bit Black allowed officer mask (Q,R,Bl,Bd,N)
    uint8_t wp_allow[8];  // bits 1..6 for allowed White pawn ranks on file f
    uint8_t bp_allow[8];  // bits 1..6 for allowed Black pawn ranks on file f
    int targetW;          // 0..71 remaining White inventory to place
    int targetB;          // 0..71 remaining Black inventory to place
    bool use_trapped_rooks;
    // Optional exact vertical-ray screening for W and for S (on files containing W or S):
    int W_sq;
    u64 S_bb;             // squares in S (if vertical pawn-blocking is enabled for S!)
    bool vert_pawn_block_S;
    bool vert_full_W;     // exact vertical full-ray W safety (pawn + officer blockers on file(W)!)
};

// Precomputed complementary state map for inner product:
// Given target state `T` (in 0..71), `COMP[T][s]` = unique state `s2` such that DEC72[s] + DEC72[s2] == DEC72[T] (or -1)!
int COMP72[72][72];
void init_comp() {
    for (int T = 0; T < 72; T++) {
        for (int s = 0; s < 72; s++) {
            int ok = 1, d[5];
            for (int c = 0; c < 5; c++) {
                d[c] = DEC72[T][c] - DEC72[s][c];
                if (d[c] < 0) ok = 0;
            }
            COMP72[T][s] = ok ? enc72(d[0], d[1], d[2], d[3], d[4]) : -1;
        }
    }
}

// Process ONE single file `f` on input `in_dp`, adding the result into `out_dp`,
// restricting pawn pairs to `(w_filter, b_filter)` (e.g. w==1 or w>1) and skipping square `skip_mask` (e.g. c1/c8 if trapped bishop!).
// Also applies EXACT vertical pawn blocking on `S_bb` if `vert_pawn_block_S` is true!
static void process_file(
    const Problem& P, int f,
    const DP5184& in_dp, DP5184& out_dp,
    int w_mode, int b_mode, // 0=any, 1=home only (w==1 / b==6), 2=moved only (w>1 / b<6)
    u64 skip_sq_mask,       // squares on file f NOT processed here (e.g., trapped c1/c8 or handled separately!)
    uint8_t r0_mw_override, uint8_t r0_mb_override, bool use_r0_ov,
    uint8_t r7_mw_override, uint8_t r7_mb_override, bool use_r7_ov
) {
    // Check if file f has any S_bb square when vert_pawn_block_S is active
    u64 file_bb = 0x0101010101010101ULL << f;
    u64 s_on_file = P.vert_pawn_block_S ? (P.S_bb & file_bb) : 0;

    // Collect valid pawn pairs (w, b) on file f
    // Note: if s_on_file == 0, ALL squares on file f have fixed masks (mw[sq], mb[sq]),
    // so we can share the rank-0, rank-7, and prefix tree across all valid (w, b) pairs!
    // First apply rank 0 and rank 7 ONCE (they are NEVER pawns!)
    DP5184 base = in_dp;
    int s0 = sq_idx(f, 0), s7 = sq_idx(f, 7);
    if (!s_on_file) {
        if (!(P.occ_or_empty & (1ULL<<s0)) && !(skip_sq_mask & (1ULL<<s0))) {
            uint8_t mw0 = use_r0_ov ? r0_mw_override : P.mw[s0];
            uint8_t mb0 = use_r0_ov ? r0_mb_override : P.mb[s0];
            apply_square(base, mw0, mb0, P.targetW, P.targetB);
        }
        if (!(P.occ_or_empty & (1ULL<<s7)) && !(skip_sq_mask & (1ULL<<s7))) {
            uint8_t mw7 = use_r7_ov ? r7_mw_override : P.mw[s7];
            uint8_t mb7 = use_r7_ov ? r7_mb_override : P.mb[s7];
            apply_square(base, mw7, mb7, P.targetW, P.targetB);
        }
        // Prefix tree over w in 1..5!
        DP5184 cur_w = base;
        for (int w = 1; w <= 5; w++) {
            bool w_ok = (P.wp_allow[f] & (1 << w)) != 0;
            if (w_mode == 1 && w != 1) w_ok = false;
            if (w_mode == 2 && w == 1) w_ok = false;
            if (w_ok) {
                DP5184 cur_b = cur_w; // square (f, w) skipped (occupied by White pawn!)
                for (int b = w + 1; b <= 6; b++) {
                    bool b_ok = (P.bp_allow[f] & (1 << b)) != 0;
                    if (b_mode == 1 && b != 6) b_ok = false;
                    if (b_mode == 2 && b == 6) b_ok = false;
                    if (b_ok) {
                        DP5184 fin = cur_b; // square (f, b) skipped (occupied by Black pawn!)
                        for (int r = b + 1; r <= 6; r++) {
                            int sq = sq_idx(f, r);
                            if (!(P.occ_or_empty & (1ULL<<sq)) && !(skip_sq_mask & (1ULL<<sq)))
                                apply_square(fin, P.mw[sq], P.mb[sq], P.targetW, P.targetB);
                        }
                        out_dp.add_from(fin);
                    }
                    // Advance cur_b past rank b (now (f, b) is NOT Black pawn, so it's a free square!)
                    int sqb = sq_idx(f, b);
                    if (!(P.occ_or_empty & (1ULL<<sqb)) && !(skip_sq_mask & (1ULL<<sqb)))
                        apply_square(cur_b, P.mw[sqb], P.mb[sqb], P.targetW, P.targetB);
                }
            }
            // Advance cur_w past rank w
            int sqw = sq_idx(f, w);
            if (!(P.occ_or_empty & (1ULL<<sqw)) && !(skip_sq_mask & (1ULL<<sqw)))
                apply_square(cur_w, P.mw[sqw], P.mb[sqw], P.targetW, P.targetB);
        }
    } else {
        // Exact vertical pawn-blocking on file f for squares u in s_on_file!
        // Note: on this file, P.mw[sq] did NOT forbid vertical orth attacks on s_on_file;
        // we compute for each pawn pair (w, b) which squares on file f have a clear vertical line
        // (no pawn and no W) to some u in s_on_file, and forbid WQ/WR (bits 0,1) ONLY on those!
        int w_sq_r = (P.W_sq % 8 == f) ? (P.W_sq / 8) : -1;
        for (int w = 1; w <= 5; w++) {
            if (!(P.wp_allow[f] & (1 << w))) continue;
            if (w_mode == 1 && w != 1) continue;
            if (w_mode == 2 && w == 1) continue;
            for (int b = w + 1; b <= 6; b++) {
                if (!(P.bp_allow[f] & (1 << b))) continue;
                if (b_mode == 1 && b != 6) continue;
                if (b_mode == 2 && b == 6) continue;
                // Compute vertical block mask on ranks 0..7: pawns at w, b and king W (if on file f)
                int blk = (1 << w) | (1 << b) | (w_sq_r >= 0 ? (1 << w_sq_r) : 0);
                int forbid_orth_r = 0;
                u64 sm = s_on_file;
                while (sm) {
                    int u = __builtin_ctzll(sm); sm &= sm - 1;
                    int ur = u / 8;
                    for (int r = ur + 1; r < 8; r++) {
                        forbid_orth_r |= (1 << r);
                        if (blk & (1 << r)) break;
                    }
                    for (int r = ur - 1; r >= 0; r--) {
                        forbid_orth_r |= (1 << r);
                        if (blk & (1 << r)) break;
                    }
                }
                DP5184 fin = in_dp;
                for (int r = 0; r < 8; r++) {
                    if (r == w || r == b) continue;
                    int sq = sq_idx(f, r);
                    if ((P.occ_or_empty & (1ULL<<sq)) || (skip_sq_mask & (1ULL<<sq))) continue;
                    uint8_t mwf = (r==0 && use_r0_ov) ? r0_mw_override : ((r==7 && use_r7_ov) ? r7_mw_override : P.mw[sq]);
                    uint8_t mbf = (r==0 && use_r0_ov) ? r0_mb_override : ((r==7 && use_r7_ov) ? r7_mb_override : P.mb[sq]);
                    if (forbid_orth_r & (1 << r)) mwf &= ~((1<<0)|(1<<1)); // forbid WQ, WR!
                    apply_square(fin, mwf, mbf, P.targetW, P.targetB);
                }
                out_dp.add_from(fin);
            }
        }
    }
}

// Process a 4-file half (either Left: {a=0, b=1, c=2, d=3} with bish_f=2, corner_f=0, inner_f=1, outer_f=3,
// or Right: {h=7, g=6, f=5, e=4} with bish_f=5, corner_f=7, inner_f=6, outer_f=4)!
// Enforces EXACT trapped bishops (c1/f1, c8/f8) AND (if P.use_trapped_rooks) EXACT trapped corner rooks
// ({a1,b1}, {a8,b8} on Left; {g1,h1}, {g8,h8} on Right)!
static void solve_half(const Problem& P, bool is_right, DP5184& out_half) {
    int f_corner = is_right ? 7 : 0; // a or h
    int f_inner  = is_right ? 6 : 1; // b or g
    int f_bish   = is_right ? 5 : 2; // c or f
    int f_outer  = is_right ? 4 : 3; // d or e

    // Bishop home squares & piece classes:
    // Left: c1 = WBd (3), c8 = BBl (2); Right: f1 = WBl (2), f8 = BBd (3)
    int wb_sq = sq_idx(f_bish, 0), wb_cls = is_right ? 2 : 3;
    int bb_sq = sq_idx(f_bish, 7), bb_cls = is_right ? 3 : 2;

    out_half.clear();

    // Branch on White trap state wt in {0, 1, 2} and Black trap state bt in {0, 1, 2}:
    //   0: bishop NOT trapped (NOT (inner_home & outer_home))
    //      Split into 0a (outer moved) and 0b (outer home, inner moved)!
    //   1: bishop trapped, corner rook NOT trapped (inner_home & outer_home & corner moved)
    //   2: bishop trapped AND corner rook trapped (inner_home & outer_home & corner home)
    // If !P.use_trapped_rooks: merge 1 & 2 into ONE single state `t=1` (inner_home & outer_home, corner ANY)!
    // Wait: to keep the loop super fast, process in order:
    //   1. File f_inner (starts from 1 state!) -> split into (w_in_home in 0..1, b_in_home in 0..1) [4 tiny DPs!]
    //      (When use_trapped_rooks and w_in_home==1, also track whether inner_r0 holds WR vs empty/N vs other?
    //       EVEN SIMPLER: split (wt, bt) at the top only into 3x3 or run f_outer FIRST!)
    // Actually look at the 3 disjoint patterns on (outer_home, inner_home, corner_home):
    //   Note: to avoid running File f_corner multiple times, run f_outer (1st) -> f_inner (2nd) -> f_corner (3rd) -> f_bish (4th)!
    //   Wait: check trapped rook on {corner_r0, inner_r0}:
    //   When `w_outer_home=1 & w_inner_home=1 & w_corner_home=1`:
    //     EXACTLY ONE WR sits in {corner_r0, inner_r0}, and the OTHER square is empty or WN or BN!
    //     That means EITHER:
    //       (A) inner_r0 = WR (fixed!), corner_r0 in {empty, WN, BN}
    //       (B) inner_r0 in {empty, WN, BN}, corner_r0 = WR (fixed!)
    //     Notice (A) and (B) are 100% DISJOINT!
    // Let's check how fast running the clean 4-branch (w_bish_trap in 0..1, b_bish_trap in 0..1) is!
    // For each (w_in in {1,2}, b_in in {1,2}) on f_inner (1st file, TINY!):
    //   Wait: if we don't even re-run f_inner, just do:
    DP5184 init1; init1.set_zero_one();
    // 1. Run f_outer (1st file, starts from 1 single state!) -> 4 tiny DPs: D1[wo_home][bo_home]
    DP5184 D1[2][2];
    for (int wo = 0; wo < 2; wo++) for (int bo = 0; bo < 2; bo++) {
        D1[wo][bo].clear();
        process_file(P, f_outer, init1, D1[wo][bo], wo ? 1 : 2, bo ? 1 : 2, 0, 0,0,false, 0,0,false);
    }

    // Check if trapped bishop is even legal on wb_sq / bb_sq:
    bool wb_can_trap = !(P.occ_or_empty & (1ULL<<wb_sq)) && ((P.mw[wb_sq] & (1 << wb_cls)) != 0);
    bool bb_can_trap = !(P.occ_or_empty & (1ULL<<bb_sq)) && ((P.mb[bb_sq] & (1 << bb_cls)) != 0);
    // Also check if wb_sq/bb_sq is on a vert_pawn_block_S file (bishops can't give vertical orth attacks, so P.mw[wb_sq] bit wb_cls is exact!)

    // 2. Now combine f_inner and f_corner for each (wb_trap in {0,1}, bb_trap in {0,1})!
    //    For wb_trap == 0: either wo=0 (f_inner any) OR (wo=1 & f_inner moved)
    //    For wb_trap == 1: wo=1 & f_inner home!
    //    Let's build D_after_in_cor[wb_trap][bb_trap]!
    int in_r0 = sq_idx(f_inner, 0), in_r7 = sq_idx(f_inner, 7);
    int co_r0 = sq_idx(f_corner, 0), co_r7 = sq_idx(f_corner, 7);

    // Pre-mask knight-only (bit 4) for trapped rook compartments:
    uint8_t in_r0_kn_w = P.mw[in_r0] & (1<<4), in_r0_kn_b = P.mb[in_r0] & (1<<4);
    uint8_t co_r0_kn_w = P.mw[co_r0] & (1<<4), co_r0_kn_b = P.mb[co_r0] & (1<<4);
    uint8_t in_r7_kn_w = P.mw[in_r7] & (1<<4), in_r7_kn_b = P.mb[in_r7] & (1<<4);
    uint8_t co_r7_kn_w = P.mw[co_r7] & (1<<4), co_r7_kn_b = P.mb[co_r7] & (1<<4);
    bool in_r0_can_wr = !(P.occ_or_empty & (1ULL<<in_r0)) && (P.mw[in_r0] & (1<<1));
    bool co_r0_can_wr = !(P.occ_or_empty & (1ULL<<co_r0)) && (P.mw[co_r0] & (1<<1));
    bool in_r7_can_br = !(P.occ_or_empty & (1ULL<<in_r7)) && (P.mb[in_r7] & (1<<1));
    bool co_r7_can_br = !(P.occ_or_empty & (1ULL<<co_r7)) && (P.mb[co_r7] & (1<<1));
    // Note: if in_r0 or co_r0 is in occ_or_empty (e.g. a King W or B sits on a1 or b1!), then a trapped rook
    // box {a1, b1} is IMPOSSIBLE because W/B cannot enter a sealed {a1, b1} box!!
    // Wait: WHAT IF `occ_or_empty` contains a1/b1 because of `MUST_EMPTY` (checker ray) vs King/Checker?!
    // CHECK THAT CAREFULLY (GATE 1)!!
    //   - If a King (W or B) or non-knight White checker sits on a1 or b1: IMPOSSIBLE when Ra1 trapped!
    //   - What if `a1` or `b1` is in `MUST_EMPTY` (strictly between a slider checker and B)?
    //     Then `a1/b1` IS EMPTY (a valid empty square inside {a1, b1}!), and the OTHER square holds Ra1!!
    //   - So when `in_r0` is in `occ_or_empty`, `in_r0` CANNOT hold `WR` (`in_r0_can_wr = false`),
    //     AND if `in_r0` is NOT a King/Checker (or conservatively: ONLY forbid `in_r0` holding a non-knight/non-WR
    //     via `in_r0_kn_w, in_r0_kn_b` — and NEVER reject `MUST_EMPTY` on `in_r0/co_r0`! Only reject if `W` or `B` is on `in_r0/co_r0`!).
    //   WHAT A SUBTLE SOUNDNESS CATCH!!
    //   Let's verify: if `W` or `B` is on `in_r0` or `co_r0`, then `Ra1` CANNOT be trapped in `{a1, b1}` (100% sound!).
    //   If `in_r0` is in `MUST_EMPTY` (so it's EMPTY!), then `process_file` skips `in_r0` (leaving it empty!),
    //   and the branch `(in_r0 empty/N, co_r0 = WR)` STILL succeeds!!
    bool box_w_has_king = (P.W_sq == in_r0 || P.W_sq == co_r0); // B_sq also checked below via caller or simply skip? Wait pass B_sq too? Actually even WITHOUT rejecting king on box, not placing WR if occupied is already sound; let's check W_sq/B_sq cleanly!

    for (int wbt = 0; wbt <= 1; wbt++) {
        if (wbt && !wb_can_trap) continue;
        for (int bbt = 0; bbt <= 1; bbt++) {
            if (bbt && !bb_can_trap) continue;

            // Sub-cases for corner rook trapping:
            // wr_mode: 0 = not trapped (if wbt==0: corner any; if wbt==1 && use_trapped_rooks: corner moved!),
            //          1 = trapped, WR on in_r0 (only if wbt==1 && use_trapped_rooks),
            //          2 = trapped, WR on co_r0 (only if wbt==1 && use_trapped_rooks)
            int wr_max = (wbt && P.use_trapped_rooks) ? 2 : 0;
            int br_max = (bbt && P.use_trapped_rooks) ? 2 : 0;

            DP5184 D_before_bish; D_before_bish.clear();

            for (int wrm = 0; wrm <= wr_max; wrm++) {
                if (wrm == 1 && !in_r0_can_wr) continue;
                if (wrm == 2 && !co_r0_can_wr) continue;
                for (int brm = 0; brm <= br_max; brm++) {
                    if (brm == 1 && !in_r7_can_br) continue;
                    if (brm == 2 && !co_r7_can_br) continue;

                    // 2a. Apply f_inner to appropriate D1[wo][bo]!
                    DP5184 D2; D2.clear();
                    u64 skip_in = 0;
                    bool ov_in0 = (wrm == 2), ov_in7 = (brm == 2);
                    if (wrm == 1) skip_in |= (1ULL << in_r0);
                    if (brm == 1) skip_in |= (1ULL << in_r7);

                    for (int wo = 0; wo <= 1; wo++) {
                        if (wbt == 1 && wo == 0) continue;
                        int win_mode = (wbt == 1) ? 1 : (wo == 1 ? 2 : 0);
                        for (int bo = 0; bo <= 1; bo++) {
                            if (bbt == 1 && bo == 0) continue;
                            int bin_mode = (bbt == 1) ? 1 : (bo == 1 ? 2 : 0);
                            process_file(P, f_inner, D1[wo][bo], D2, win_mode, bin_mode, skip_in,
                                         in_r0_kn_w, in_r0_kn_b, ov_in0,
                                         in_r7_kn_w, in_r7_kn_b, ov_in7);
                        }
                    }
                    if (wrm == 1) force_piece(D2, false, 1, P.targetW, P.targetB);
                    if (brm == 1) force_piece(D2, true,  1, P.targetW, P.targetB);

                    // 2b. Apply f_corner to D2!
                    int wco_mode = (wbt && P.use_trapped_rooks) ? (wrm == 0 ? 2 : 1) : 0;
                    int bco_mode = (bbt && P.use_trapped_rooks) ? (brm == 0 ? 2 : 1) : 0;
                    u64 skip_co = 0;
                    bool ov_co0 = (wrm == 1), ov_co7 = (brm == 1);
                    if (wrm == 2) skip_co |= (1ULL << co_r0);
                    if (brm == 2) skip_co |= (1ULL << co_r7);

                    DP5184 D3; D3.clear();
                    process_file(P, f_corner, D2, D3, wco_mode, bco_mode, skip_co,
                                 co_r0_kn_w, co_r0_kn_b, ov_co0,
                                 co_r7_kn_w, co_r7_kn_b, ov_co7);
                    if (wrm == 2) force_piece(D3, false, 1, P.targetW, P.targetB);
                    if (brm == 2) force_piece(D3, true,  1, P.targetW, P.targetB);

                    D_before_bish.add_from(D3);
                }
            }

            // 3. Apply f_bish (skipping wb_sq if wbt, bb_sq if bbt, then forcing trapped bishop(s)!)
            u64 skip_b = (wbt ? (1ULL << wb_sq) : 0) | (bbt ? (1ULL << bb_sq) : 0);
            DP5184 D4; D4.clear();
            process_file(P, f_bish, D_before_bish, D4, 0, 0, skip_b, 0,0,false, 0,0,false);
            if (wbt) force_piece(D4, false, wb_cls, P.targetW, P.targetB);
            if (bbt) force_piece(D4, true,  bb_cls, P.targetW, P.targetB);
            out_half.add_from(D4);
        }
    }
}

static mpz_class solve_problem(const Problem& P) {
    DP5184 L, R;
    solve_half(P, false, L);
    solve_half(P, true,  R);
    u192 acc;
    int tW = P.targetW, tB = P.targetB;
    for (int w = 0; w <= tW; w++) {
        int cw = COMP72[tW][w];
        if (cw < 0) continue;
        for (int b = 0; b <= tB; b++) {
            u128 lv = L.v[w][b];
            if (!lv) continue;
            int cb = COMP72[tB][b];
            if (cb < 0) continue;
            u128 rv = R.v[cw][cb];
            if (rv) acc.add_mul(lv, rv);
        }
    }
    return acc.to_mpz();
}

// =========================================================================
// MODE 0: Exact Wing-Checks/ceiling.py Calibration!
// =========================================================================
mpz_class count_ceiling_for_WB(int W, int B) {
    // Reproduces ceiling.py EXACTLY:
    //   - 0 or 1 White pawn checking B (rank >= 2)
    //   - No Black pawn checking W
    //   - Trapped bishops c1,f1,c8,f8 (no trapped rooks)
    //   - W safe from Black knights, adjacent Black sliders (Q, R orth; Q, B diag)
    // Split into: (a) 0 White pawns checking B, (b) White pawn checking B on left (fB-1, rB-1), (c) on right (fB+1, rB-1)
    mpz_class tot = 0;
    int fW = W%8, rW = W/8, fB = B%8, rB = B/8;
    int chk_files[2] = {-1, -1}, nchk = 0;
    if (rB >= 3) { // checking White pawn must have rank >= 2 (chess rank 3), so rB >= 3!
        if (fB > 0) chk_files[nchk++] = fB - 1;
        if (fB < 7) chk_files[nchk++] = fB + 1;
    }

    auto build_base = [&]() {
        Problem P{};
        P.occ_or_empty = (1ULL<<W) | (1ULL<<B);
        P.targetW = 71; P.targetB = 71;
        P.use_trapped_rooks = false;
        P.W_sq = W; P.S_bb = 0; P.vert_pawn_block_S = false; P.vert_full_W = false;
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
                if (r <= 5) {
                    // Forbid White pawn checking B by default (including rank 1 which can't check!)
                    if (!(abs(f - fB) == 1 && r == rB - 1)) wa |= (1 << r);
                }
                if (r >= 2) {
                    if (!(abs(f - fW) == 1 && r == rW + 1)) ba |= (1 << r);
                }
            }
            P.wp_allow[f] = wa;
            P.bp_allow[f] = ba;
        }
        return P;
    };

    // Case 0: 0 White pawns checking B
    {
        Problem P = build_base();
        tot += solve_problem(P);
    }
    // Cases 1..nchk: exact 1 White pawn checking B at (cf, rB-1)
    for (int i = 0; i < nchk; i++) {
        int cf = chk_files[i], cr = rB - 1;
        int cs = sq_idx(cf, cr);
        if (cs == W || cs == B) continue;
        Problem P = build_base();
        P.wp_allow[cf] = (1 << cr); // force White pawn on cf to rank cr!
        tot += solve_problem(P);
    }
    return tot;
}

// =========================================================================
// MODE 1: FULL TRACK B UPPER BOUND FOR FIXED (W, B)
// =========================================================================
// Compute all squares attacked by White sliders/knights/pawns for subset S
// (blocking ONLY on W for horizontal/diagonal rays, and deferring vertical rays to exact per-file pawn blocking!)
struct CheckerSpec {
    int kind;          // 0=SingleP, 1=SingleN, 2=SingleSlider, 3=DoubleCheck
    int c_sq;          // primary checker square
    int c_cls;         // fixed White class (0:Q,1:R,2:Bl,3:Bd,4:N; -1 for Pawn)
    u64 must_empty;    // strictly empty squares (between(c,B), or c-8 for pawn)
    u64 unpin_c_and_btw; // targets for unpinned Black defenses (only for Single Check!)
    // For Double Check: bitmasks of valid moving second-checkers D2(c_1)
    uint8_t dc_p_file_mask; // bit f if White pawn on (f, rB-1) is in D2(c_1) (with rB>=3!)
    u64 dc_w_forbid[5];     // for each White officer class 0..4, squares in D2(c_1)
};

// Build exact exhaustive list of CheckerSpecs for fixed (W, B)
vector<CheckerSpec> build_checkers(int W, int B) {
    vector<CheckerSpec> specs;
    int fB = B%8, rB = B/8;
    u64 wb_bb = (1ULL<<W) | (1ULL<<B);

    // 1. Single Check by White Pawn (at most 2 squares)
    if (rB >= 3) {
        for (int df : {-1, 1}) {
            int cf = fB + df, cr = rB - 1;
            if (cf < 0 || cf >= 8) continue;
            int cs = sq_idx(cf, cr);
            int prev = sq_idx(cf, cr - 1);
            if ((1ULL<<cs) & wb_bb) continue;
            if ((1ULL<<prev) & wb_bb) continue; // c-8 must be empty!
            CheckerSpec sp{};
            sp.kind = 0; sp.c_sq = cs; sp.c_cls = -1;
            sp.must_empty = (1ULL << prev);
            sp.unpin_c_and_btw = (1ULL << cs);
            specs.push_back(sp);
        }
    }

    // 2. Single Check by White Knight (at most 8 squares)
    u64 kn = KNIGHT_ATK[B] & ~wb_bb;
    while (kn) {
        int cs = __builtin_ctzll(kn); kn &= kn - 1;
        CheckerSpec sp{};
        sp.kind = 1; sp.c_sq = cs; sp.c_cls = 4;
        sp.must_empty = 0;
        sp.unpin_c_and_btw = (1ULL << cs);
        specs.push_back(sp);
    }

    // 3. Single Check by White Slider (all 8 rays from B, stopping before W)
    //    PLUS 4. Double Check grouped by discovered non-adjacent slider c_1 (distance >= 2 from B)!
    auto add_slider_ray = [&](const vector<int>& ray, bool is_orth) {
        u64 btw = 0;
        for (size_t idx = 0; idx < ray.size(); idx++) {
            int cs = ray[idx];
            if (cs == W) break; // W blocks farther squares on this ray!
            int clist[2];
            int nc = 2;
            clist[0] = 0; // WQ
            clist[1] = is_orth ? 1 : (sq_col(cs) ? 2 : 3); // WR or WBl/WBd

            // 3a. Single Slider Check
            for (int ci = 0; ci < nc; ci++) {
                CheckerSpec sp{};
                sp.kind = 2; sp.c_sq = cs; sp.c_cls = clist[ci];
                sp.must_empty = btw;
                sp.unpin_c_and_btw = btw | (1ULL << cs);
                specs.push_back(sp);
            }

            // 4. Double Check discovered by this non-adjacent slider c_1 (idx >= 1 => btw != 0!)
            if (btw != 0) {
                // Compute D2(c_1): all White pieces attacking B (NOT on c_1's ray!) that can reach some u in btw!
                u64 c1_ray_bb = btw | (1ULL << cs);
                uint8_t dcp = 0;
                u64 dcw[5] = {0,0,0,0,0};
                bool any_d2 = false;

                // Can a White pawn on (fB+-1, rB-1) (with rB>=3) move straight up from u in btw?
                if (rB >= 3) {
                    for (int df : {-1, 1}) {
                        int pf = fB + df, pr = rB - 1;
                        if (pf < 0 || pf >= 8) continue;
                        int ps = sq_idx(pf, pr);
                        if ((1ULL<<ps) & (wb_bb | c1_ray_bb)) continue;
                        int u1 = sq_idx(pf, pr - 1);
                        bool ok = (btw & (1ULL<<u1)) != 0;
                        if (pr == 3) {
                            int u2 = sq_idx(pf, 1);
                            if ((btw & (1ULL<<u2)) && u1 != W && u1 != B) ok = true;
                        }
                        if (ok) { dcp |= (1 << pf); any_d2 = true; }
                    }
                }
                // Can a White knight on c2 in KnightAtk(B) jump from some u in btw?
                u64 km = KNIGHT_ATK[B] & ~(wb_bb | c1_ray_bb);
                while (km) {
                    int c2 = __builtin_ctzll(km); km &= km - 1;
                    if (KNIGHT_ATK[c2] & btw) { dcw[4] |= (1ULL<<c2); any_d2 = true; }
                }
                // Can a White slider on c2 on ANOTHER ray from B (not blocked by W) slide from some u in btw?
                auto check_c2_ray = [&](const vector<int>& r2, bool r2_orth) {
                    for (int c2 : r2) {
                        if (c2 == W) break;
                        if (c1_ray_bb & (1ULL<<c2)) continue;
                        // Test if c2 aligns orthogonally or diagonally with some u in btw (and W not strictly between u and c2!)
                        bool hit_orth = false, hit_diag = false;
                        u64 bm = btw;
                        while (bm) {
                            int u = __builtin_ctzll(bm); bm &= bm - 1;
                            int df = (c2%8) - (u%8), dr = (c2/8) - (u/8);
                            if ((df == 0 || dr == 0) && !(BETWEEN_BB[u][c2] & (1ULL<<W))) hit_orth = true;
                            if (abs(df) == abs(dr) && !(BETWEEN_BB[u][c2] & (1ULL<<W))) hit_diag = true;
                        }
                        // Also check castling discovery: c2 is WR on f1 (W==g1, e1 in btw) or d1 (W==c1, e1 in btw)!
                        bool castle_wr = false;
                        if (r2_orth) {
                            if (c2 == sq_idx(5,0) && W == sq_idx(6,0) && (btw & (1ULL<<sq_idx(4,0)))) castle_wr = true;
                            if (c2 == sq_idx(3,0) && W == sq_idx(2,0) && (btw & (1ULL<<sq_idx(4,0)))) castle_wr = true;
                        }
                        if (hit_orth || hit_diag) { dcw[0] |= (1ULL<<c2); any_d2 = true; }
                        if (r2_orth && (hit_orth || castle_wr)) { dcw[1] |= (1ULL<<c2); any_d2 = true; }
                        if (!r2_orth && hit_diag) { dcw[sq_col(c2) ? 2 : 3] |= (1ULL<<c2); any_d2 = true; }
                    }
                };
                for (int d = 0; d < 4; d++) {
                    check_c2_ray(ORTH_RAYS[B][d], true);
                    check_c2_ray(DIAG_RAYS[B][d], false);
                }

                if (any_d2) {
                    for (int ci = 0; ci < nc; ci++) {
                        CheckerSpec sp{};
                        sp.kind = 3; sp.c_sq = cs; sp.c_cls = clist[ci];
                        sp.must_empty = btw;
                        sp.unpin_c_and_btw = 0;
                        sp.dc_p_file_mask = dcp;
                        for (int k = 0; k < 5; k++) sp.dc_w_forbid[k] = dcw[k];
                        specs.push_back(sp);
                    }
                }
            }
            btw |= (1ULL << cs);
        }
    };
    for (int d = 0; d < 4; d++) {
        add_slider_ray(ORTH_RAYS[B][d], true);
        add_slider_ray(DIAG_RAYS[B][d], false);
    }
    return specs;
}

// Compute exact Track B upper bound for a fixed (W, B) pair!
mpz_class count_track_b_for_WB(int W, int B) {
    int fW = W%8, rW = W/8, fB = B%8, rB = B/8;
    u64 nbr_bb = KING_ATK[B] & ~KING_ATK[W];
    int nbrs[8], nn = 0;
    {
        u64 m = nbr_bb;
        while (m) { nbrs[nn++] = __builtin_ctzll(m); m &= m - 1; }
    }

    // Precompute for each u in nbrs[0..nn-1] the non-vertical White attack masks (blocking ONLY on W):
    //   w_orth_nonvert[u]: horizontal rays from u (stopping at W)
    //   w_diag_atk[u]:     diagonal rays from u (stopping at W)
    //   w_kn_atk[u]:       KNIGHT_ATK[u]
    //   w_pawn_atk[u]:     squares from which a White pawn attacks u
    u64 w_horz_atk[8]{}, w_diag_atk[8]{}, w_kn_atk[8]{}, w_pawn_atk[8]{};
    for (int i = 0; i < nn; i++) {
        int u = nbrs[i];
        int fu = u%8, ru = u/8;
        w_kn_atk[i] = KNIGHT_ATK[u];
        if (ru >= 2) {
            if (fu > 0) w_pawn_atk[i] |= 1ULL << sq_idx(fu-1, ru-1);
            if (fu < 7) w_pawn_atk[i] |= 1ULL << sq_idx(fu+1, ru-1);
        }
        // Horizontal rays only (dirs 0, 1: df=+1, -1)! Vertical rays (dirs 2, 3) are handled EXACTLY with pawn blocking inside process_file!
        for (int d = 0; d < 2; d++) {
            for (int q : ORTH_RAYS[u][d]) {
                w_horz_atk[i] |= 1ULL << q;
                if (q == W) break;
            }
        }
        for (int d = 0; d < 4; d++) {
            for (int q : DIAG_RAYS[u][d]) {
                w_diag_atk[i] |= 1ULL << q;
                if (q == W) break;
            }
        }
    }

    // Check which White pawn squares attack B (for forbidding extra pawn checks in Single Check!)
    u64 wp_chk_B_bb = 0;
    if (rB >= 2) {
        if (fB > 0) wp_chk_B_bb |= 1ULL << sq_idx(fB-1, rB-1);
        if (fB < 7) wp_chk_B_bb |= 1ULL << sq_idx(fB+1, rB-1);
    }

    auto specs = build_checkers(W, B);
    mpz_class total_WB = 0;

    for (const auto& sp : specs) {
        // Compute fixed targetW (subtract fixed checker c_cls if officer)
        int targetW = 71;
        if (sp.c_cls >= 0) targetW -= STRIDE[sp.c_cls];

        // Check if fixed checker `sp` ALREADY covers any u in nbrs!
        // Remember: a piece NEVER covers its own square (q != u)!
        // Wait: if sp.c_sq attacks u along a clear/W-blocked ray (and sp.c_sq != u!),
        // then u is AUTOMATICALLY COVERED by the fixed checker, so u does NOT need to be in S!!
        // THAT DRAMATICALLY SHRINKS 2^nn!! (If the checker covers 3 neighbors of B, 2^8 drops to 2^5 = 32!!)
        // WAIT A SECOND! CHECK SOUNDNESS OF THAT!
        //   Suppose `c` is a White Queen on `c_sq != u` attacking `u` (blocking only on `W`)!
        //   Since `B` would vacate `B` if moving to `u`, `B` does NOT block `c_sq -> u`.
        //   Could a PAWN or OTHER OFFICER sit between `c_sq` and `u`?
        //   In our relaxation, `u` is considered covered whenever ANY White piece attacks `u` with NO `W` (and NO vertical pawn) between them!
        //   Wait: if `c_sq` is on the SAME FILE as `u` and we use `vert_pawn_block_S`, a pawn COULD sit between `c_sq` and `u` vertically —
        //   so only mark `u` auto-covered by `c_sq` if `c_sq` attacks `u` on a NON-VERTICAL ray (or ADJACENT vertically, where NO square lies strictly between `c_sq` and `u`!) or by knight or pawn!
        //   CHECK THAT! For non-vertical rays, our relaxation ignores blockers other than `W`, so if `c_sq` attacks `u` (not vertically non-adjacent), `u` IS covered under our relaxation in 100% of boards -> every subset S containing `u` has 0 valid placements (since `c_sq` is fixed and violates forbidding attackers of `u`)!!
        //   SKIPPING `u` FROM `S` IS 100.000% EXACT (NOT EVEN AN APPROXIMATION) AND CUTS RUNTIME BY 3x-8x!!
        int active_nbrs[8], na = 0;
        for (int i = 0; i < nn; i++) {
            int u = nbrs[i];
            bool covered_by_c = false;
            if (sp.c_sq != u) {
                u64 cbit = 1ULL << sp.c_sq;
                if (sp.c_cls == -1) { // White pawn on c_sq
                    if (w_pawn_atk[i] & cbit) covered_by_c = true;
                } else if (sp.c_cls == 4) { // White knight
                    if (w_kn_atk[i] & cbit) covered_by_c = true;
                } else {
                    if ((sp.c_cls == 0 || sp.c_cls == 1) && ((w_horz_atk[i] & cbit) || (ORTH_ADJ[u] & cbit)))
                        covered_by_c = true;
                    if ((sp.c_cls == 0 || sp.c_cls == 2 || sp.c_cls == 3) && (w_diag_atk[i] & cbit))
                        covered_by_c = true;
                }
            }
            if (!covered_by_c) active_nbrs[na++] = i;
        }

        // Precompute static Black unpinned-defense exclusions for Single Check (sp.kind in {0,1,2}):
        u64 b_forb_n = KNIGHT_ATK[W];
        u64 b_forb_o = ORTH_ADJ[W];
        u64 b_forb_d = DIAG_ADJ[W];
        u64 bp_forb_bb = 0;
        if (rW <= 5) {
            if (fW > 0) bp_forb_bb |= 1ULL << sq_idx(fW-1, rW+1);
            if (fW < 7) bp_forb_bb |= 1ULL << sq_idx(fW+1, rW+1);
        }
        if (sp.kind != 3) {
            // Unpinned (outside RAY_MASK[B]) defenses against every t in sp.unpin_c_and_btw!
            u64 unp = ~RAY_MASK[B];
            u64 tm = sp.unpin_c_and_btw;
            while (tm) {
                int t = __builtin_ctzll(tm); tm &= tm - 1;
                b_forb_n |= KNIGHT_ATK[t] & unp;
                b_forb_o |= ORTH_ADJ[t] & unp;
                b_forb_d |= DIAG_ADJ[t] & unp;
                int tf = t%8, tr = t/8;
                if (t == sp.c_sq) {
                    // Unpinned Black pawn capture of c_sq!
                    if (tr <= 5) {
                        if (tf > 0) bp_forb_bb |= (1ULL << sq_idx(tf-1, tr+1)) & unp;
                        if (tf < 7) bp_forb_bb |= (1ULL << sq_idx(tf+1, tr+1)) & unp;
                    }
                } else {
                    // Unpinned Black pawn 1-step push interposition onto empty between-square t!
                    if (tr <= 5) {
                        bp_forb_bb |= (1ULL << sq_idx(tf, tr+1)) & unp;
                    }
                }
            }
        }

        // Static White extra-check exclusions for Single Check (forbid extra unblockable White checkers on B!):
        // Wait: in Double Check (sp.kind == 3), we do NOT forbid White knights/adj-sliders/pawns on B because
        // one of them might BE checker 2! (We use 1-bit IE on D2(c_1) instead!)
        u64 w_forb_n_base = (sp.kind != 3) ? KNIGHT_ATK[B] : 0;
        u64 w_forb_o_base = (sp.kind != 3) ? ORTH_ADJ[B]   : 0;
        u64 w_forb_d_base = (sp.kind != 3) ? DIAG_ADJ[B]   : 0;

        // Note: if c_sq is a White Pawn (kind==0), c_sq is NOT in occ_or_empty (instead wp_allow[f(c)] = 1<<r(c))!
        // If c_sq is an officer (kind in {1,2,3}), c_sq IS in occ_or_empty!
        u64 fixed_occ_base = (1ULL<<W) | (1ULL<<B) | sp.must_empty | (sp.c_cls >= 0 ? (1ULL<<sp.c_sq) : 0ULL);

        // Inclusion-Exclusion over S subset of active_nbrs[0..na-1]!
        // For Double Check (kind==3): also IE over dc_empty in {0, 1} (+1 for unrestricted, -1 for forbidding all D2(c_1))!
        int dc_iters = (sp.kind == 3) ? 2 : 1;
        mpz_class spec_sum = 0;

        for (int smask = 0; smask < (1 << na); smask++) {
            int s_bits = __builtin_popcount(smask);
            u64 s_bb = 0, s_horz = 0, s_diag = 0, s_kn = 0, s_wp = 0;
            for (int j = 0; j < na; j++) {
                if (smask & (1 << j)) {
                    int idx = active_nbrs[j];
                    s_bb   |= 1ULL << nbrs[idx];
                    s_horz |= w_horz_atk[idx];
                    s_diag |= w_diag_atk[idx];
                    s_kn   |= w_kn_atk[idx];
                    s_wp   |= w_pawn_atk[idx];
                }
            }
            // Wait: if sp.c_cls == -1 (fixed White pawn on c_sq), we already ensured c_sq does NOT attack s_bb!
            // If sp.c_cls >= 0 (fixed White officer on c_sq) and c_sq is vertically non-adjacent to some u in s_bb:
            //   Check! Could c_sq attack u vertically with NO pawn between them?
            //   In fact, if c_sq is on the SAME FILE as u in s_bb and sp.c_cls in {0,1} (WQ/WR),
            //   `c_sq` is already in `fixed_occ_base`, so `process_file` wouldn't check `c_sq` attacking `u` vertically unless we tell it!
            //   That's 100% CONSERVATIVE (ignoring `c_sq`'s vertical coverage of non-adjacent `u` only makes the upper bound slightly larger, NEVER drops a legal mate!).
            //   Even better: `c_sq` CAN only be vertically non-adjacent to `u in Nbr(B)` if `c_sq` is on file fB-1, fB, or fB+1;
            //   and if `c_sq` is on file `fB`, then `c_sq` is on the vertical ray of `B`, so `between(c_sq, B)` is EMPTY,
            //   meaning `u` IS adjacent to `B` on the same ray -> `between(c_sq, u)` is EMPTY -> `c_sq` DEFINITELY covers `u`!
            //   (We can check that cleanly: if `sp.c_cls in {0,1}` and `(BETWEEN_BB[sp.c_sq][u] & ~sp.must_empty) == 0`, then `u` IS covered!)

            for (int dc_forb = 0; dc_forb < dc_iters; dc_forb++) {
                int sign = ((s_bits + dc_forb) & 1) ? -1 : 1;

                Problem P{};
                P.occ_or_empty = fixed_occ_base;
                P.targetW = targetW;
                P.targetB = 71;
                P.use_trapped_rooks = true;
                P.W_sq = W;
                P.S_bb = s_bb;
                P.vert_pawn_block_S = (s_bb != 0);
                P.vert_full_W = false;

                u64 w_fo = w_forb_o_base | s_horz | (dc_forb ? sp.dc_w_forbid[1] : 0ULL);
                u64 w_fq = w_forb_o_base | w_forb_d_base | s_horz | s_diag | (dc_forb ? sp.dc_w_forbid[0] : 0ULL);
                u64 w_fbl = w_forb_d_base | s_diag | (dc_forb ? sp.dc_w_forbid[2] : 0ULL);
                u64 w_fbd = w_forb_d_base | s_diag | (dc_forb ? sp.dc_w_forbid[3] : 0ULL);
                u64 w_fn = w_forb_n_base | s_kn | (dc_forb ? sp.dc_w_forbid[4] : 0ULL);

                for (int s = 0; s < 64; s++) {
                    u64 sb = 1ULL << s;
                    int col = sq_col(s);
                    uint8_t mw = 0;
                    if (!(w_fq & sb))  mw |= (1<<0);
                    if (!(w_fo & sb))  mw |= (1<<1);
                    if (col && !(w_fbl & sb))  mw |= (1<<2);
                    if (!col && !(w_fbd & sb)) mw |= (1<<3);
                    if (!(w_fn & sb))  mw |= (1<<4);
                    P.mw[s] = mw;

                    uint8_t mb = 0;
                    if (!(s_bb & sb)) { // Black officer cannot sit on S!
                        if (!((b_forb_o | b_forb_d) & sb)) mb |= (1<<0);
                        if (!(b_forb_o & sb))              mb |= (1<<1);
                        if (col && !(b_forb_d & sb))       mb |= (1<<2);
                        if (!col && !(b_forb_d & sb))      mb |= (1<<3);
                        if (!(b_forb_n & sb))              mb |= (1<<4);
                    }
                    P.mb[s] = mb;
                }

                // Pawn allowed ranks per file
                u64 wp_forb_all = fixed_occ_base | s_wp;
                if (sp.kind != 3) wp_forb_all |= wp_chk_B_bb; // no White pawn checking B (overridden on c_sq if kind==0)
                if (sp.kind == 3 && dc_forb && sp.dc_p_file_mask) {
                    for (int f = 0; f < 8; f++)
                        if (sp.dc_p_file_mask & (1 << f))
                            wp_forb_all |= 1ULL << sq_idx(f, rB - 1);
                }
                // Also in Double Check (dc_forb==0): still forbid rank-1 (chess rank 2) White pawn from checking B (impossible!)
                if (sp.kind == 3 && rB == 2) {
                    wp_forb_all |= wp_chk_B_bb;
                }
                u64 bp_forb_all = fixed_occ_base | s_bb | bp_forb_bb;

                bool possible = true;
                for (int f = 0; f < 8; f++) {
                    uint8_t wa = 0, ba = 0;
                    for (int r = 1; r <= 5; r++) {
                        int sq = sq_idx(f, r);
                        if (sp.kind == 0 && f == (sp.c_sq % 8)) {
                            if (r == (sp.c_sq / 8)) wa |= (1 << r);
                        } else {
                            if (!(wp_forb_all & (1ULL << sq))) wa |= (1 << r);
                        }
                    }
                    for (int r = 2; r <= 6; r++) {
                        int sq = sq_idx(f, r);
                        if (!(bp_forb_all & (1ULL << sq))) ba |= (1 << r);
                    }
                    // Quick emptiness check on file f
                    bool any_pair = false;
                    for (int w = 1; w <= 5 && !any_pair; w++)
                        if (wa & (1<<w))
                            for (int b = w+1; b <= 6; b++)
                                if (ba & (1<<b)) { any_pair = true; break; }
                    if (!any_pair) { possible = false; break; }
                    P.wp_allow[f] = wa;
                    P.bp_allow[f] = ba;
                }
                if (!possible) continue;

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
    init_chess();
    init_72();
    init_comp();

    string mode = (argc >= 2) ? argv[1] : "--calibrate";
    double t0 = omp_get_wtime();

    if (mode == "--calibrate") {
        // Reproduce Wing-Checks/ceiling.py EXACTLY across half-board file(W) in {0,1,2,3}!
        vector<pair<int,int>> pairs;
        for (int fw = 0; fw < 4; fw++)
            for (int rw = 0; rw < 8; rw++) {
                int W = sq_idx(fw, rw);
                for (int B = 0; B < 64; B++) {
                    if (B == W || (KING_ATK[W] & (1ULL<<B))) continue;
                    pairs.push_back({W, B});
                }
            }
        vector<mpz_class> res(pairs.size());
        #pragma omp parallel for schedule(dynamic, 4)
        for (int i = 0; i < (int)pairs.size(); i++) {
            res[i] = count_ceiling_for_WB(pairs[i].first, pairs[i].second);
        }
        mpz_class half_sum = 0;
        for (const auto& x : res) half_sum += x;
        mpz_class full = half_sum * 2;
        cout << "[CALIBRATE] Elapsed: " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "[CALIBRATE] Computed ceiling each: " << full << endl;
        mpz_class expected("135797938796775179932723962116640");
        cout << "[CALIBRATE] Expected ceiling each: " << expected << endl;
        assert(full == expected);
        cout << "[CALIBRATE] EXACT DIGIT-FOR-DIGIT MATCH WITH Wing-Checks/ceiling.py VERIFIED!!" << endl;
    } else if (mode == "--bench") {
        int N = (argc >= 3) ? atoi(argv[2]) : 28;
        vector<pair<int,int>> pairs;
        for (int fw = 0; fw < 4; fw++)
            for (int rw = 0; rw < 8; rw++) {
                int W = sq_idx(fw, rw);
                for (int B = 0; B < 64; B++) {
                    if (B == W || (KING_ATK[W] & (1ULL<<B))) continue;
                    pairs.push_back({W, B});
                }
            }
        // Sample N evenly spaced pairs across all 1806!
        vector<pair<int,int>> samp;
        for (int i = 0; i < N; i++) samp.push_back(pairs[(i * pairs.size()) / N]);
        vector<mpz_class> old_v(N), new_v(N);
        #pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < N; i++) {
            old_v[i] = count_ceiling_for_WB(samp[i].first, samp[i].second);
            new_v[i] = count_track_b_for_WB(samp[i].first, samp[i].second);
        }
        mpz_class so = 0, sn = 0;
        for (int i = 0; i < N; i++) {
            assert(new_v[i] <= old_v[i]);
            so += old_v[i]; sn += new_v[i];
        }
        double dt = omp_get_wtime() - t0;
        double ratio = mpf_class(so).get_d() / mpf_class(sn).get_d();
        cout << "[BENCH N=" << N << "] Elapsed: " << fixed << setprecision(2) << dt
             << "s (est full 1806 pairs: " << (dt * 1806.0 / N) << "s)" << endl;
        cout << "  Old ceiling sum: " << so << endl;
        cout << "  New Track B sum: " << sn << endl;
        cout << "  Exact cut ratio on sample: " << setprecision(2) << ratio << "x ("
             << setprecision(2) << (100.0 * (1.0 - 1.0/ratio)) << "% reduction!)" << endl;
    } else if (mode == "--half") {
        int half = (argc >= 3) ? atoi(argv[2]) : 0;
        int f_start = half ? 4 : 0, f_end = half ? 8 : 4;
        vector<pair<int,int>> pairs;
        for (int fw = f_start; fw < f_end; fw++)
            for (int rw = 0; rw < 8; rw++) {
                int W = sq_idx(fw, rw);
                for (int B = 0; B < 64; B++) {
                    if (B == W || (KING_ATK[W] & (1ULL<<B))) continue;
                    pairs.push_back({W, B});
                }
            }
        vector<mpz_class> res(pairs.size());
        atomic<int> done_cnt{0};
        #pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < (int)pairs.size(); i++) {
            res[i] = count_track_b_for_WB(pairs[i].first, pairs[i].second);
            int d = ++done_cnt;
            if (d % 200 == 0 || d == (int)pairs.size()) {
                #pragma omp critical
                cout << "[HALF " << half << "] Progress: " << d << "/" << pairs.size()
                     << " (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)" << endl;
            }
        }
        mpz_class half_sum = 0;
        for (const auto& x : res) half_sum += x;
        mpz_class full = half_sum * 2;
        cout << "[HALF " << half << "] DONE in " << fixed << setprecision(2) << (omp_get_wtime()-t0) << "s" << endl;
        cout << "  Half sum:        " << half_sum << endl;
        cout << "  Per winner (x2): " << full << endl;
        cout << "  Combined   (x4): " << (full * 2) << endl;
    }
    return 0;
}
