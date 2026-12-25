// super_split.cpp — Exact arbitrary-precision (4-prime CRT -> GMP) checkmate upper bound engine
// Stage 1: Reproduces Supply-Checks/small/split.cpp (--split) and implements
//          Super-Split (--super): Exact Single/Double Check partition + clear check rays +
//          double-check last-move geometry + non-pinnable capture/interposition exclusion +
//          disjoint K/x/L ray safety + brute-force small-board exact cross-check (--verify-small).

#include <bits/stdc++.h>
#include <gmpxx.h>
#include <omp.h>

using namespace std;

// 4 pseudo-Mersenne primes < 2^61: product > 2.8e73 >> max possible count (~1e50)
static constexpr uint64_t M61 = (1ULL << 61) - 1;
static constexpr uint64_t PRIMES[4] = {
    (1ULL << 61) - 1,    // 2305843009213693951
    (1ULL << 61) - 31,   // 2305843009213693921
    (1ULL << 61) - 45,   // 2305843009213693907
    (1ULL << 61) - 229   // 2305843009213693723
};
static constexpr uint64_t PC[4] = {1, 31, 45, 229};

template<int PI>
struct Mod {
    static constexpr uint64_t P = PRIMES[PI];
    static constexpr uint64_t C = PC[PI];

    static inline uint64_t reduce(uint64_t t) {
        // Valid for t < 8 * 2^61 (so t >> 61 <= 7, 7*C <= 1603 << P)
        t = (t & M61) + (t >> 61) * C;
        if (t >= P) t -= P;
        return t;
    }
    static inline uint64_t add_mul(uint64_t a, uint64_t y, uint64_t n) {
        // n <= 6, a < P, y < P -> a + y*n < 7*P < 2^64
        return reduce(a + y * n);
    }
    static inline uint64_t sub_mul(uint64_t a, uint64_t y, uint64_t d) {
        // d <= 5, a < P, y < P -> a + 5*P - y*d < 6*P < 2^64
        return reduce(a + d * P - y * d);
    }
    static inline uint64_t add(uint64_t a, uint64_t b) {
        uint64_t s = a + b;
        return s >= P ? s - P : s;
    }
    static inline uint64_t sub(uint64_t a, uint64_t b) {
        return a >= b ? a - b : a + P - b;
    }
    static inline uint64_t mul(uint64_t a, uint64_t b) {
        return (uint64_t)((__uint128_t(a) * b) % P);
    }
};

// Reconstruct exact nonnegative integer from 3 primes and verify against 4th prime!
static mpz_class crt_reconstruct(const uint64_t r[4]) {
    mpz_class m0((unsigned long)PRIMES[0]);
    mpz_class m1((unsigned long)PRIMES[1]);
    mpz_class m2((unsigned long)PRIMES[2]);
    mpz_class m3((unsigned long)PRIMES[3]);

    // Garver / standard 3-prime CRT
    auto inv_mod = [](uint64_t a, uint64_t p) -> uint64_t {
        uint64_t res = 1, b = a % p, e = p - 2;
        while (e) {
            if (e & 1) res = (uint64_t)((__uint128_t(res) * b) % p);
            b = (uint64_t)((__uint128_t(b) * b) % p);
            e >>= 1;
        }
        return res;
    };

    uint64_t x0 = r[0];
    uint64_t inv01 = inv_mod(PRIMES[0] % PRIMES[1], PRIMES[1]);
    uint64_t diff1 = (r[1] >= x0 % PRIMES[1]) ? (r[1] - x0 % PRIMES[1]) : (r[1] + PRIMES[1] - x0 % PRIMES[1]);
    uint64_t x1 = (uint64_t)((__uint128_t(diff1) * inv01) % PRIMES[1]);

    mpz_class v01 = mpz_class((unsigned long)x0) + m0 * mpz_class((unsigned long)x1);
    uint64_t v01_m2 = mpz_class(v01 % m2).get_ui();
    uint64_t inv01_2 = inv_mod((uint64_t)((__uint128_t(PRIMES[0] % PRIMES[2]) * (PRIMES[1] % PRIMES[2])) % PRIMES[2]), PRIMES[2]);
    uint64_t diff2 = (r[2] >= v01_m2) ? (r[2] - v01_m2) : (r[2] + PRIMES[2] - v01_m2);
    uint64_t x2 = (uint64_t)((__uint128_t(diff2) * inv01_2) % PRIMES[2]);

    mpz_class val = v01 + m0 * m1 * mpz_class((unsigned long)x2);
    // Verify against 4th prime!
    uint64_t check3 = mpz_class(val % m3).get_ui();
    if (check3 != r[3]) {
        cerr << "CRT VERIFICATION FAILED! check3=" << check3 << " expected=" << r[3] << "\n";
        abort();
    }
    return val;
}

// Board geometry: sq = y*8 + x (x in 0..7, y in 0..7)
static inline int fx(int s) { return s & 7; }
static inline int fy(int s) { return s >> 3; }
static inline int sq(int x, int y) { return (y << 3) | x; }
static inline bool inb(int x, int y) { return (unsigned)x < 8 && (unsigned)y < 8; }
static inline int cheb(int a, int b) { return max(abs(fx(a) - fx(b)), abs(fy(a) - fy(b))); }

static constexpr int DX[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
static constexpr int DY[8] = {-1,  0,  1,-1, 1,-1, 0, 1};
static constexpr int KX[8] = {-2, -2, -1, -1, 1, 1, 2, 2};
static constexpr int KY[8] = {-1,  1, -2,  2,-2, 2,-1, 1};

// Piece bit indices: 0=P, 1=N, 2=B, 3=R, 4=Q
enum { PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4 };
static constexpr int MASK_ALL = 31;
static constexpr int MASK_OFF = 30; // N, B, R, Q (no pawn)

static uint64_t KING_ATT[64];
static uint64_t KNIGHT_ATT[64];
static uint64_t WP_ATT[64]; // squares a White pawn at s attacks
static uint64_t BP_ATT[64]; // squares a Black pawn at s attacks
static uint64_t BETWEEN[64][64]; // strictly between a and b if on queen ray, else 0
static int RAY_DIR[64][64]; // direction index 0..7 from a to b, or -1

static void init_tables() {
    for (int s = 0; s < 64; s++) {
        int x = fx(s), y = fy(s);
        KING_ATT[s] = KNIGHT_ATT[s] = WP_ATT[s] = BP_ATT[s] = 0;
        for (int d = 0; d < 8; d++) {
            if (inb(x + DX[d], y + DY[d])) KING_ATT[s] |= 1ULL << sq(x + DX[d], y + DY[d]);
            if (inb(x + KX[d], y + KY[d])) KNIGHT_ATT[s] |= 1ULL << sq(x + KX[d], y + KY[d]);
        }
        if (y < 7) {
            if (x > 0) WP_ATT[s] |= 1ULL << sq(x - 1, y + 1);
            if (x < 7) WP_ATT[s] |= 1ULL << sq(x + 1, y + 1);
        }
        if (y > 0) {
            if (x > 0) BP_ATT[s] |= 1ULL << sq(x - 1, y - 1);
            if (x < 7) BP_ATT[s] |= 1ULL << sq(x + 1, y - 1);
        }
        for (int t = 0; t < 64; t++) {
            BETWEEN[s][t] = 0;
            RAY_DIR[s][t] = -1;
        }
        for (int d = 0; d < 8; d++) {
            uint64_t mask = 0;
            int cx = x + DX[d], cy = y + DY[d];
            while (inb(cx, cy)) {
                int t = sq(cx, cy);
                BETWEEN[s][t] = mask;
                RAY_DIR[s][t] = d;
                mask |= 1ULL << t;
                cx += DX[d]; cy += DY[d];
            }
        }
    }
}

static inline bool is_diag_dir(int d) { return DX[d] != 0 && DY[d] != 0; }

// Does White piece of type pt at s attack t (ignoring blockers EXCEPT L)?
static inline bool white_hits_ignore_except_L(int pt, int s, int t, int L) {
    if (s == t) return false;
    if (pt == PT_P) return (WP_ATT[s] >> t) & 1;
    if (pt == PT_N) return (KNIGHT_ATT[s] >> t) & 1;
    int d = RAY_DIR[s][t];
    if (d < 0) return false;
    if (pt == PT_B && !is_diag_dir(d)) return false;
    if (pt == PT_R && is_diag_dir(d)) return false;
    if ((BETWEEN[s][t] >> L) & 1) return false;
    return true;
}

// =========================================================================
// MODE 0: Exact reproduction of Supply-Checks/small/split.cpp (sanity check)
// =========================================================================
template<int PI>
static void run_split_prime(uint64_t out_counts[31]) {
    using M = Mod<PI>;
    memset(out_counts, 0, 31 * sizeof(uint64_t));

    #pragma omp parallel
    {
        uint64_t local[31] = {};
        #pragma omp for schedule(dynamic, 1)
        for (int pair_idx = 0; pair_idx < 32 * 64; pair_idx++) {
            int L = (pair_idx / 64) + 32; // note: split.cpp uses file-major! Let's use x(K) < 4!
            int K = pair_idx % 64;
            // Use x(K) < 4 instead for exact symmetry (files a..d)
            int kx = (pair_idx / 64) % 4;
            int ky = (pair_idx / 64) / 4;
            K = sq(kx, ky);
            L = pair_idx % 64;
            if (L == K || cheb(L, K) < 2) continue;

            uint64_t need = (KING_ATT[K] & ~KING_ATT[L]) | (1ULL << K);
            int targets[9], len = 0;
            for (int s = 0; s < 64; s++) if ((need >> s) & 1) targets[len++] = s;

            // Build L-ray square ordering
            int slot[64], mark[64] = {}, num = 0;
            uint64_t seen = (1ULL << K) | (1ULL << L);
            int lray_dir[64];
            memset(lray_dir, -1, sizeof(lray_dir));
            for (int d = 0; d < 8; d++) {
                int cx = fx(L) + DX[d], cy = fy(L) + DY[d];
                int start_num = num;
                while (inb(cx, cy)) {
                    int v = sq(cx, cy);
                    if (v == K) break;
                    slot[num++] = v;
                    seen |= 1ULL << v;
                    lray_dir[v] = d;
                    cx += DX[d]; cy += DY[d];
                }
                if (num > start_num) mark[start_num] = 1;
            }
            mark[num] = 1;
            for (int s = 0; s < 64; s++) if (!((seen >> s) & 1)) slot[num++] = s;
            assert(num == 62);

            // Precompute per-slot piece cover masks
            uint16_t w_norm[62][5], w_hard[62][5];
            int wn_cnt[62] = {}, wh_cnt[62] = {}, b_tot[62] = {}, b_thr[62] = {};
            uint16_t b_block[62] = {};
            for (int i = 0; i < 62; i++) {
                int v = slot[i];
                for (int r = 0; r < len; r++) if (targets[r] == v && v != K) b_block[i] = 1 << r;
                bool back = (fy(v) == 0 || fy(v) == 7);
                for (int pt = 0; pt < 5; pt++) {
                    if (pt == PT_P && back) continue;
                    // Black piece
                    bool b_att_L = false;
                    if (pt == PT_P) b_att_L = (BP_ATT[v] >> L) & 1;
                    else if (pt == PT_N) b_att_L = (KNIGHT_ATT[v] >> L) & 1;
                    else if (lray_dir[v] >= 0) {
                        bool dg = is_diag_dir(lray_dir[v]);
                        b_att_L = (pt == PT_Q) || (pt == PT_B && dg) || (pt == PT_R && !dg);
                    }
                    if (!b_att_L) b_tot[i]++;
                    else if (pt >= PT_B && cheb(v, L) > 1) { b_tot[i]++; b_thr[i]++; }

                    // White piece
                    uint16_t cm = 0;
                    for (int r = 0; r < len; r++) {
                        if (white_hits_ignore_except_L(pt, v, targets[r], L)) cm |= 1 << r;
                    }
                    int k_bit = -1;
                    for (int r = 0; r < len; r++) if (targets[r] == K) k_bit = r;
                    bool chks_K = (cm >> k_bit) & 1;
                    if (pt == PT_P && chks_K && fy(v) == 1) continue;
                    bool is_hard = chks_K && (pt <= PT_N || cheb(v, K) == 1);
                    if (is_hard) w_hard[i][wh_cnt[i]++] = cm;
                    else w_norm[i][wn_cnt[i]++] = cm;
                }
            }

            // Inclusion-exclusion over subsets of targets
            uint64_t work_z[16][16], work_o[16][16], start_z[16][16], start_o[16][16];
            for (int mask = 0; mask < (1 << len); mask++) {
                memset(work_z, 0, sizeof(work_z));
                memset(work_o, 0, sizeof(work_o));
                work_z[0][0] = 1;
                for (int i = 0; i < 62; i++) {
                    if (mark[i]) {
                        memcpy(start_z, work_z, sizeof(work_z));
                        memcpy(start_o, work_o, sizeof(work_o));
                    }
                    int c = (mask & b_block[i]) ? 0 : b_tot[i];
                    int d = (mask & b_block[i]) ? 0 : b_thr[i];
                    int ca = 0;
                    for (int j = 0; j < wn_cnt[i]; j++) ca += !(mask & w_norm[i][j]);
                    int hv = 0;
                    for (int j = 0; j < wh_cnt[i]; j++) hv += !(mask & w_hard[i][j]);

                    int maxw = min(i + 1, 15);
                    for (int w = maxw; w >= 0; w--) {
                        int maxb = min(i + 1 - w, 15);
                        for (int b = maxb; b >= 0; b--) {
                            uint64_t az = work_z[w][b], ao = work_o[w][b];
                            if (w) {
                                if (ca) {
                                    az = M::add_mul(az, work_z[w - 1][b], ca);
                                    ao = M::add_mul(ao, work_o[w - 1][b], ca);
                                }
                                if (hv) {
                                    ao = M::add_mul(ao, work_z[w - 1][b], hv);
                                }
                            }
                            if (b) {
                                if (c) {
                                    az = M::add_mul(az, work_z[w][b - 1], c);
                                    ao = M::add_mul(ao, work_o[w][b - 1], c);
                                }
                                if (d) {
                                    az = M::sub_mul(az, start_z[w][b - 1], d);
                                    ao = M::sub_mul(ao, start_o[w][b - 1], d);
                                }
                            }
                            work_z[w][b] = az;
                            work_o[w][b] = ao;
                        }
                    }
                }
                bool odd = __builtin_parity(mask);
                for (int w = 0; w <= 15; w++) {
                    for (int b = 0; b <= 15; b++) {
                        uint64_t s = M::add(work_z[w][b], work_o[w][b]);
                        s = M::add(s, s); // x2 for file reflection
                        if (odd) local[w + b] = M::sub(local[w + b], s);
                        else local[w + b] = M::add(local[w + b], s);
                    }
                }
            }
        }
        #pragma omp critical
        for (int j = 0; j <= 30; j++) out_counts[j] = M::add(out_counts[j], local[j]);
    }
}

// =========================================================================
// MODE 1: Super-Split (Exact Single/Double Check + Clear Rays + Defense + Disjoint K/x/L rays!)
// =========================================================================

struct DoubleCfg {
    int x1, x2;
    uint8_t t1_mask, t2_mask; // bitmask of PT_P..PT_Q (all pairs in t1_mask x t2_mask valid with SAME forced_empty & auto_cov!)
    uint64_t forced_empty;    // bitmask of squares forced empty (strictly between K-x1, K-x2, plus last-move intersection!)
    uint64_t auto_cov;        // bitmask of Esc squares guaranteed covered by BOTH t1_mask & t2_mask
};

// Compute exact intersection of required empty squares for double check (K, L, x1, t1, x2, t2)
// Returns true if valid last move exists, and sets out_empty (which ALREADY includes BETWEEN[K][x1] | BETWEEN[K][x2]).
static bool double_check_last_move(int K, int L, int x1, int t1, int x2, int t2, uint64_t &out_empty) {
    uint64_t base_empty = 0;
    if (t1 >= PT_B) base_empty |= BETWEEN[K][x1];
    if (t2 >= PT_B) base_empty |= BETWEEN[K][x2];
    uint64_t occ_fixed = (1ULL << K) | (1ULL << L) | (1ULL << x1) | (1ULL << x2);
    if (base_empty & occ_fixed) return false;

    bool found = false;
    uint64_t inter_extra = ~0ULL;

    auto try_move = [&](int disc, int td, int mov, int tm) {
        if (td < PT_B || cheb(K, disc) < 2) return;
        uint64_t ray = BETWEEN[K][disc];
        for (uint64_t m = ray; m; m &= m - 1) {
            int s = __builtin_ctzll(m);
            int sx = fx(s), sy = fy(s), dx = fx(mov) - sx, dy = fy(mov) - sy;
            if (dx == 0 && dy == 0) continue;
            auto consider = [&](uint64_t extra) {
                if (extra & occ_fixed) return;
                if (!found) { inter_extra = extra; found = true; }
                else inter_extra &= extra;
            };
            if (tm == PT_P) {
                if (dx == 0 && dy == 1 && sy >= 1) consider(0);
                else if (dx == 0 && dy == 2 && sy == 1) consider(1ULL << sq(sx, 2));
                else if (abs(dx) == 1 && dy == 1 && sy >= 1) consider(0);
            } else {
                // Promotion from rank 7 (sy==6) onto rank 8 (fy(mov)==7)
                if (fy(mov) == 7 && sy == 6 && abs(dx) <= 1) consider(0);
                if (tm == PT_N && abs(dx * dy) == 2) consider(0);
                else if (tm == PT_B && abs(dx) == abs(dy)) consider(BETWEEN[s][mov]);
                else if (tm == PT_R && (dx == 0 || dy == 0)) consider(BETWEEN[s][mov]);
                else if (tm == PT_Q && (dx == 0 || dy == 0 || abs(dx) == abs(dy))) consider(BETWEEN[s][mov]);
            }
        }
    };
    try_move(x1, t1, x2, t2);
    try_move(x2, t2, x1, t1);

    // En passant double check: White pawn moves from s1=(f1,4) capturing BP at s2=(f2,4) to dst=(f2,5)
    for (int f2 = 0; f2 < 8; f2++) {
        int dst = sq(f2, 5);
        for (int df : {-1, 1}) {
            int f1 = f2 + df;
            if (f1 < 0 || f1 >= 8) continue;
            int s1 = sq(f1, 4), s2 = sq(f2, 4);
            uint64_t ep_empty = (1ULL << s1) | (1ULL << s2);
            if (ep_empty & occ_fixed) continue;
            if (dst == K || dst == L) continue;
            // dst MUST be occupied by White pawn (so either x1==dst with t1==P, x2==dst with t2==P, or neither is dst -> dst not in base_empty)
            if ((base_empty >> dst) & 1) continue;
            auto chk_ok = [&](int x, int t) -> bool {
                if (x == dst) return t == PT_P;
                if (t < PT_B) return false;
                uint64_t bet = BETWEEN[K][x];
                if ((bet >> dst) & 1) return false;
                return (bet & ep_empty) != 0;
            };
            if (chk_ok(x1, t1) && chk_ok(x2, t2)) {
                // Note: dst must hold WP; ep_empty must be empty. (We don't force dst=WP in extra_empty, just ep_empty empty!)
                if (!found) { inter_extra = ep_empty; found = true; }
                else inter_extra &= ep_empty;
            }
        }
    }

    if (!found) return false;
    out_empty = base_empty | inter_extra;
    return true;
}

// Does piece of type pt at x GUARANTEED attack escape square e (all squares strictly between x and e are in {K} U forced_empty, and not L)?
static inline bool guaranteed_covers(int pt, int x, int e, int K, int L, uint64_t forced_empty) {
    if (x == e) return false;
    if (pt == PT_P) return (WP_ATT[x] >> e) & 1;
    if (pt == PT_N) return (KNIGHT_ATT[x] >> e) & 1;
    int d = RAY_DIR[x][e];
    if (d < 0) return false;
    if (pt == PT_B && !is_diag_dir(d)) return false;
    if (pt == PT_R && is_diag_dir(d)) return false;
    uint64_t bet = BETWEEN[x][e];
    if ((bet >> L) & 1) return false;
    uint64_t allowed_between = forced_empty | (1ULL << K);
    return (bet & ~allowed_between) == 0;
}

static uint64_t compute_pinnable(int K, int L, int x_chk) {
    int xdir = RAY_DIR[K][x_chk];
    uint64_t pin = 0;
    for (int d = 0; d < 8; d++) {
        if (d == xdir) continue; // moving along K-x ray to capture x is never pinned!
        int ray[8], rlen = 0;
        int cx = fx(K) + DX[d], cy = fy(K) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if (s == L) break; // L blocks any White slider beyond L!
            ray[rlen++] = s;
            cx += DX[d]; cy += DY[d];
        }
        for (int i = 0; i + 1 < rlen; i++) pin |= 1ULL << ray[i];
    }
    return pin;
}

// Compute allowed masks + ray structure for ONE fixed (K, L, chk) configuration!
struct ConfigPlan {
    int n_free;                 // number of non-fixed squares
    int slot[64];               // ordering of non-fixed squares
    uint8_t ray_start[64];      // 1 if slot[i] starts a new ray (or starts off-ray block)
    uint8_t ray_kind[64];       // 0=off-ray, 1=Black-danger ray (L or x/b), 2=White-danger ray (K)
    uint8_t w_allow[64];        // allowed White piece mask (bits 0..4) on slot[i]
    uint8_t b_allow[64];        // allowed Black piece mask (bits 0..4) on slot[i]
    uint8_t w_danger[64];       // dangerous White piece mask on slot[i] (if ray_kind==2)
    uint8_t b_danger[64];       // dangerous Black piece mask on slot[i] (if ray_kind==1)
    uint16_t w_cov[64][5];      // escape targets covered by White piece pt at slot[i]
    uint16_t b_block[64];       // escape target blocked by Black piece at slot[i]
    int n_esc;                  // number of remaining uncovered escape targets (<= 8)
    int w_fixed;                // number of fixed White checkers (1 or 2)
    int w_mult;                 // number of type choices for fixed checker(s) (product of popcount(t_mask))
    int n_ray_slots;            // first n_ray_slots are on rays; remaining are off-ray!
};

static void build_config_plan(
    int K, int L,
    bool is_single,
    int x1, uint8_t t1_mask,
    int x2, uint8_t t2_mask,
    uint64_t forced_empty,
    uint64_t auto_cov,
    ConfigPlan &plan
) {
    uint64_t occ_fixed = (1ULL << K) | (1ULL << L) | (1ULL << x1) | (is_single ? 0ULL : (1ULL << x2));
    uint64_t fixed_mask = occ_fixed | forced_empty;

    uint64_t esc_mask = (KING_ATT[K] & ~KING_ATT[L]) & ~auto_cov;
    int esc_sq[8], n_esc = 0;
    for (uint64_t m = esc_mask; m; m &= m - 1) esc_sq[n_esc++] = __builtin_ctzll(m);
    plan.n_esc = n_esc;
    plan.w_fixed = is_single ? 1 : 2;
    plan.w_mult = __builtin_popcount(t1_mask) * (is_single ? 1 : __builtin_popcount(t2_mask));

    // Base allowed masks on every square
    uint8_t w_al[64], b_al[64];
    for (int s = 0; s < 64; s++) {
        uint8_t base = (fy(s) == 0 || fy(s) == 7) ? MASK_OFF : MASK_ALL;
        w_al[s] = b_al[s] = base;
    }

    // 1. Exact unconditional bans:
    // (a) No Black knight or Black pawn attacking L
    for (uint64_t m = KNIGHT_ATT[L]; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << PT_N);
    for (int dx : {-1, 1}) if (inb(fx(L) + dx, fy(L) + 1)) b_al[sq(fx(L) + dx, fy(L) + 1)] &= ~(1 << PT_P);
    // (b) No OTHER White knight or White pawn checking K (and never rank-2 WP attacking K!)
    for (uint64_t m = KNIGHT_ATT[K]; m; m &= m - 1) w_al[__builtin_ctzll(m)] &= ~(1 << PT_N);
    for (int dx : {-1, 1}) if (inb(fx(K) + dx, fy(K) - 1)) w_al[sq(fx(K) + dx, fy(K) - 1)] &= ~(1 << PT_P);

    // (c) Single check non-pinnable knight & pawn defense bans on x1 and all b in (K, x1)
    uint64_t pin = is_single ? compute_pinnable(K, L, x1) : 0ULL;
    uint64_t bet_single = (is_single && (t1_mask & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? BETWEEN[K][x1] : 0ULL;
    if (is_single) {
        // Capture of x1
        for (uint64_t m = KNIGHT_ATT[x1] & ~pin; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << PT_N);
        for (int dx : {-1, 1}) {
            if (inb(fx(x1) + dx, fy(x1) + 1)) {
                int ps = sq(fx(x1) + dx, fy(x1) + 1);
                if (!((pin >> ps) & 1)) b_al[ps] &= ~(1 << PT_P);
            }
        }
        // Interposition on each b in (K, x1)
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) {
            int bsq = __builtin_ctzll(bm);
            for (uint64_t m = KNIGHT_ATT[bsq] & ~pin; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << PT_N);
            if (fy(bsq) + 1 <= 6) {
                int ps = sq(fx(bsq), fy(bsq) + 1);
                if (!((pin >> ps) & 1)) b_al[ps] &= ~(1 << PT_P);
            }
        }
    }

    // (d) Unconditional first-non-empty-square slider bans on ALL L-rays, OTHER K-rays, and (single) x1/bet rays!
    auto first_non_empty = [&](int orig, int d) -> int {
        int cx = fx(orig) + DX[d], cy = fy(orig) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if ((occ_fixed >> s) & 1) return -1;
            if (!((forced_empty >> s) & 1)) return s;
            cx += DX[d]; cy += DY[d];
        }
        return -1;
    };

    // L-rays step 1
    for (int d = 0; d < 8; d++) {
        int v = first_non_empty(L, d);
        if (v >= 0) {
            uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
            b_al[v] &= ~sban;
        }
    }
    // K-rays step 1 (skipping checker ray directions!)
    int skip_d1 = (t1_mask & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q))) ? RAY_DIR[K][x1] : -1;
    int skip_d2 = (!is_single && (t2_mask & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? RAY_DIR[K][x2] : -1;
    for (int d = 0; d < 8; d++) {
        if (d == skip_d1 || d == skip_d2) continue;
        int v = first_non_empty(K, d);
        if (v >= 0) {
            uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
            w_al[v] &= ~sban;
        }
    }
    // Single-check x1 and bet_single rays step 1
    if (is_single) {
        uint64_t def_targets = (1ULL << x1) | bet_single;
        for (uint64_t tm = def_targets; tm; tm &= tm - 1) {
            int tgt = __builtin_ctzll(tm);
            for (int d = 0; d < 8; d++) {
                int v = first_non_empty(tgt, d);
                if (v >= 0 && !((pin >> v) & 1)) {
                    uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
                    b_al[v] &= ~sban;
                }
            }
        }
    }

    // 2. Build DISJOINT multi-square rays in priority order:
    //    (1) ALL 8 L-rays (full length, skipping forced_empty, stopping at occ_fixed!)
    //    (2) Single-check x1-defense rays (then bet_single rays) disjoint from used
    //    (3) Other K-rays disjoint from used
    uint64_t used = fixed_mask;
    int num = 0;

    auto add_ray = [&](const int *sqs, int rlen, uint8_t kind, uint8_t sban, bool respect_pin) {
        if (rlen < 2) return; // length-1 rays already handled by unconditional bans!
        plan.ray_start[num] = 1;
        for (int i = 0; i < rlen; i++) {
            int s = sqs[i];
            used |= 1ULL << s;
            plan.slot[num] = s;
            if (i > 0) plan.ray_start[num] = 0;
            plan.ray_kind[num] = kind;
            plan.w_allow[num] = w_al[s];
            plan.b_allow[num] = b_al[s];
            if (kind == 1) {
                plan.w_danger[num] = 0;
                plan.b_danger[num] = (i > 0 && (!respect_pin || !((pin >> s) & 1))) ? (b_al[s] & sban) : 0;
            } else {
                plan.b_danger[num] = 0;
                plan.w_danger[num] = (i > 0) ? (w_al[s] & sban) : 0;
            }
            num++;
        }
    };

    // (1) L-rays
    for (int d = 0; d < 8; d++) {
        int sqs[8], rlen = 0;
        int cx = fx(L) + DX[d], cy = fy(L) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if ((occ_fixed >> s) & 1) break;
            if (!((forced_empty >> s) & 1)) sqs[rlen++] = s;
            cx += DX[d]; cy += DY[d];
        }
        uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
        add_ray(sqs, rlen, 1, sban, false);
    }

    // (2) Single-check x1 and bet_single defense rays (disjoint prefixes!)
    if (is_single) {
        int tgts[8], nt = 0;
        tgts[nt++] = x1;
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) tgts[nt++] = __builtin_ctzll(bm);
        for (int ti = 0; ti < nt; ti++) {
            int tgt = tgts[ti];
            for (int d = 0; d < 8; d++) {
                int sqs[8], rlen = 0;
                int cx = fx(tgt) + DX[d], cy = fy(tgt) + DY[d];
                while (inb(cx, cy)) {
                    int s = sq(cx, cy);
                    if ((occ_fixed >> s) & 1) break;
                    if (!((forced_empty >> s) & 1)) {
                        if ((used >> s) & 1) break;
                        sqs[rlen++] = s;
                    }
                    cx += DX[d]; cy += DY[d];
                }
                // Check if at least one square at index >= 1 has non-zero b_danger!
                uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
                bool useful = false;
                for (int i = 1; i < rlen; i++) if (!((pin >> sqs[i]) & 1) && (b_al[sqs[i]] & sban)) useful = true;
                if (useful) add_ray(sqs, rlen, 1, sban, true);
            }
        }
    }

    // (3) Other K-rays (disjoint prefixes!)
    for (int d = 0; d < 8; d++) {
        if (d == skip_d1 || d == skip_d2) continue;
        int sqs[8], rlen = 0;
        int cx = fx(K) + DX[d], cy = fy(K) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if ((occ_fixed >> s) & 1) break;
            if (!((forced_empty >> s) & 1)) {
                if ((used >> s) & 1) break;
                sqs[rlen++] = s;
            }
            cx += DX[d]; cy += DY[d];
        }
        uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
        bool useful = false;
        for (int i = 1; i < rlen; i++) if (w_al[sqs[i]] & sban) useful = true;
        if (useful) add_ray(sqs, rlen, 2, sban, false);
    }

    plan.n_ray_slots = num;
    // (4) Remaining off-ray squares
    for (int s = 0; s < 64; s++) {
        if ((used >> s) & 1) continue;
        plan.slot[num] = s;
        plan.ray_start[num] = (num == plan.n_ray_slots) ? 1 : 0;
        plan.ray_kind[num] = 0;
        plan.w_allow[num] = w_al[s];
        plan.b_allow[num] = b_al[s];
        plan.w_danger[num] = 0;
        plan.b_danger[num] = 0;
        num++;
    }
    plan.n_free = num;

    // Precompute escape-coverage masks for each free slot
    for (int i = 0; i < num; i++) {
        int s = plan.slot[i];
        plan.b_block[i] = 0;
        for (int r = 0; r < n_esc; r++) if (esc_sq[r] == s) plan.b_block[i] = 1 << r;
        for (int pt = 0; pt < 5; pt++) {
            uint16_t cm = 0;
            if ((plan.w_allow[i] >> pt) & 1) {
                for (int r = 0; r < n_esc; r++) {
                    if (white_hits_ignore_except_L(pt, s, esc_sq[r], L)) cm |= 1 << r;
                }
            }
            plan.w_cov[i][pt] = cm;
        }
    }
}

// Evaluate one ConfigPlan modulo prime PI, accumulating into local[m_total] (m_total = w_total + b_total in 1..30)
template<int PI>
static void eval_plan_prime(const ConfigPlan &plan, uint64_t local[31], int mult_factor) {
    using M = Mod<PI>;
    int maxW_free = 15 - plan.w_fixed;
    int nf = plan.n_free;
    int n_esc = plan.n_esc;
    uint64_t mult_total = (uint64_t)plan.w_mult * (uint64_t)mult_factor;

    uint64_t work[16][16], start[16][16];
    for (int mask = 0; mask < (1 << n_esc); mask++) {
        // Initialize
        for (int w = 0; w <= maxW_free; w++) memset(work[w], 0, 16 * sizeof(uint64_t));
        work[0][0] = 1;

        for (int i = 0; i < nf; i++) {
            uint8_t rk = plan.ray_kind[i];
            if (rk != 0 && plan.ray_start[i]) {
                for (int w = 0; w <= maxW_free; w++) memcpy(start[w], work[w], 16 * sizeof(uint64_t));
            }
            int wa = 0, wd = 0;
            uint8_t wmask = plan.w_allow[i];
            uint8_t wdmask = plan.w_danger[i];
            for (int pt = 0; pt < 5; pt++) {
                if (((wmask >> pt) & 1) && !(mask & plan.w_cov[i][pt])) {
                    wa++;
                    if ((wdmask >> pt) & 1) wd++;
                }
            }
            int ba = (mask & plan.b_block[i]) ? 0 : __builtin_popcount(plan.b_allow[i]);
            int bd = (mask & plan.b_block[i]) ? 0 : __builtin_popcount(plan.b_danger[i]);

            int limW = min(i + 1, maxW_free);
            if (rk == 0 || (wd == 0 && bd == 0)) {
                for (int w = limW; w >= 0; w--) {
                    int limB = min(i + 1 - w, 15);
                    for (int b = limB; b >= 0; b--) {
                        uint64_t cur = work[w][b];
                        if (w && wa) cur = M::add_mul(cur, work[w - 1][b], wa);
                        if (b && ba) cur = M::add_mul(cur, work[w][b - 1], ba);
                        work[w][b] = cur;
                    }
                }
            } else if (rk == 1) {
                for (int w = limW; w >= 0; w--) {
                    int limB = min(i + 1 - w, 15);
                    for (int b = limB; b >= 0; b--) {
                        uint64_t cur = work[w][b];
                        if (w && wa) cur = M::add_mul(cur, work[w - 1][b], wa);
                        if (b) {
                            if (ba) cur = M::add_mul(cur, work[w][b - 1], ba);
                            if (bd) cur = M::sub_mul(cur, start[w][b - 1], bd);
                        }
                        work[w][b] = cur;
                    }
                }
            } else { // rk == 2
                for (int w = limW; w >= 0; w--) {
                    int limB = min(i + 1 - w, 15);
                    for (int b = limB; b >= 0; b--) {
                        uint64_t cur = work[w][b];
                        if (w) {
                            if (wa) cur = M::add_mul(cur, work[w - 1][b], wa);
                            if (wd) cur = M::sub_mul(cur, start[w - 1][b], wd);
                        }
                        if (b && ba) cur = M::add_mul(cur, work[w][b - 1], ba);
                        work[w][b] = cur;
                    }
                }
            }
        }
        bool odd = __builtin_parity(mask);
        for (int w = 0; w <= maxW_free; w++) {
            for (int b = 0; b <= 15; b++) {
                uint64_t val = M::mul(work[w][b], mult_total);
                int idx = w + plan.w_fixed + b;
                if (odd) local[idx] = M::sub(local[idx], val);
                else local[idx] = M::add(local[idx], val);
            }
        }
    }
}

// Generate all Single-Check and Double-Check ConfigPlans for a fixed (K, L)
static void enumerate_KL_plans(int K, int L, vector<ConfigPlan> &plans) {
    plans.clear();
    uint64_t esc_all = KING_ATT[K] & ~KING_ATT[L];

    // All typed checkers (x, pt) for this (K, L) with L not on BETWEEN[K][x]
    struct Chk { int x; int pt; int ray_id; }; // ray_id: 0..7 for slider rays from K, 8+x for N/P
    vector<Chk> chks;
    for (int x = 0; x < 64; x++) {
        if (x == K || x == L) continue;
        int dx = fx(x) - fx(K), dy = fy(x) - fy(K);
        if (abs(dx) == 1 && dy == -1 && fy(x) >= 2) chks.push_back({x, PT_P, 8 + x});
        if (abs(dx * dy) == 2) chks.push_back({x, PT_N, 8 + x});
        int d = RAY_DIR[K][x];
        if (d >= 0 && !((BETWEEN[K][x] >> L) & 1)) {
            if (is_diag_dir(d)) {
                chks.push_back({x, PT_B, d});
                chks.push_back({x, PT_Q, d});
            } else {
                chks.push_back({x, PT_R, d});
                chks.push_back({x, PT_Q, d});
            }
        }
    }

    // 1. SINGLE CHECKS: group by (x, forced_empty, auto_cov) so R & Q merge automatically when identical!
    map<tuple<int, uint64_t, uint64_t>, uint8_t> single_groups;
    for (auto &c : chks) {
        uint64_t fe = (c.pt >= PT_B) ? BETWEEN[K][c.x] : 0ULL;
        uint64_t ac = 0;
        for (uint64_t m = esc_all; m; m &= m - 1) {
            int e = __builtin_ctzll(m);
            if (guaranteed_covers(c.pt, c.x, e, K, L, fe)) ac |= 1ULL << e;
        }
        single_groups[{c.x, fe, ac}] |= (1 << c.pt);
    }
    for (auto &[key, tmask] : single_groups) {
        auto [x, fe, ac] = key;
        plans.emplace_back();
        build_config_plan(K, L, true, x, tmask, -1, 0, fe, ac, plans.back());
    }

    // 2. DOUBLE CHECKS: group by (x1, x2, forced_empty, auto_cov) for merging identical slider types!
    // Careful: only merge into (t1_mask x t2_mask) if it's a Cartesian product!
    // Even simpler: group first by (x1, x2, t1, fe, ac) to merge t2, then by (x1, x2, t2_mask, fe, ac) to merge t1!
    map<tuple<int, int, int, uint64_t, uint64_t>, uint8_t> dbl_step1;
    for (size_t i = 0; i < chks.size(); i++) {
        for (size_t j = i + 1; j < chks.size(); j++) {
            const auto &c1 = chks[i];
            const auto &c2 = chks[j];
            if (c1.x == c2.x) continue;
            if (c1.ray_id < 8 && c1.ray_id == c2.ray_id) continue;
            uint64_t fe = 0;
            if (!double_check_last_move(K, L, c1.x, c1.pt, c2.x, c2.pt, fe)) continue;
            uint64_t ac = 0;
            for (uint64_t m = esc_all; m; m &= m - 1) {
                int e = __builtin_ctzll(m);
                if (guaranteed_covers(c1.pt, c1.x, e, K, L, fe) ||
                    guaranteed_covers(c2.pt, c2.x, e, K, L, fe)) {
                    ac |= 1ULL << e;
                }
            }
            dbl_step1[{c1.x, c2.x, c1.pt, fe, ac}] |= (1 << c2.pt);
        }
    }
    map<tuple<int, int, uint8_t, uint64_t, uint64_t>, uint8_t> dbl_step2;
    for (auto &[key, t2m] : dbl_step1) {
        auto [x1, x2, t1, fe, ac] = key;
        dbl_step2[{x1, x2, t2m, fe, ac}] |= (1 << t1);
    }
    for (auto &[key, t1m] : dbl_step2) {
        auto [x1, x2, t2m, fe, ac] = key;
        plans.emplace_back();
        build_config_plan(K, L, false, x1, t1m, x2, t2m, fe, ac, plans.back());
    }
}

template<int PI>
static void run_super_prime(uint64_t out_counts[31], long long *out_plans = nullptr, long long *out_subsets = nullptr) {
    using M = Mod<PI>;
    memset(out_counts, 0, 31 * sizeof(uint64_t));
    long long tot_plans = 0, tot_subsets = 0;

    #pragma omp parallel
    {
        uint64_t local[31] = {};
        long long lp = 0, ls = 0;
        vector<ConfigPlan> plans;
        plans.reserve(512);

        #pragma omp for schedule(dynamic, 1)
        for (int pair_idx = 0; pair_idx < 32 * 64; pair_idx++) {
            int kx = (pair_idx / 64) % 4;
            int ky = (pair_idx / 64) / 4;
            int K = sq(kx, ky);
            int L = pair_idx % 64;
            if (L == K || cheb(L, K) < 2) continue;

            enumerate_KL_plans(K, L, plans);
            lp += (long long)plans.size();
            for (const auto &plan : plans) {
                ls += (1LL << plan.n_esc);
                eval_plan_prime<PI>(plan, local, 2); // x2 for file reflection
            }
        }
        #pragma omp critical
        {
            for (int j = 0; j <= 30; j++) out_counts[j] = M::add(out_counts[j], local[j]);
            tot_plans += lp;
            tot_subsets += ls;
        }
    }
    if (out_plans) *out_plans = tot_plans;
    if (out_subsets) *out_subsets = tot_subsets;
}

// =========================================================================
// BRUTE-FORCE VERIFIER on small m = 1, 2 (3-piece and 4-piece boards) for fixed (K, L)!
// Directly checks EVERY board passing the exact predicate defined by ConfigPlan!
// =========================================================================
static void verify_small_bruteforce(int K, int L) {
    vector<ConfigPlan> plans;
    enumerate_KL_plans(K, L, plans);

    // 1. DP counts (for this single (K, L), mult=1)
    uint64_t dp_r[4][31] = {};
    for (const auto &p : plans) {
        eval_plan_prime<0>(p, dp_r[0], 1);
        eval_plan_prime<1>(p, dp_r[1], 1);
        eval_plan_prime<2>(p, dp_r[2], 1);
        eval_plan_prime<3>(p, dp_r[3], 1);
    }
    mpz_class dp1 = crt_reconstruct((const uint64_t[4]){dp_r[0][1], dp_r[1][1], dp_r[2][1], dp_r[3][1]});
    mpz_class dp2 = crt_reconstruct((const uint64_t[4]){dp_r[0][2], dp_r[1][2], dp_r[2][2], dp_r[3][2]});

    // 2. Direct brute force over ALL 1-nonking and 2-nonking boards for EACH plan!
    // Check plan-by-plan exact equality!
    uint64_t bf1 = 0, bf2 = 0;
    for (const auto &p : plans) {
        // Reconstruct escape coverage directly by testing every placement of 0 or 1 extra piece (for m=1,2)
        int nf = p.n_free;
        // For a board of placements on the free slots (empty, or white pt, or black pt):
        auto check_plan_board = [&](int s_a, int col_a, int pt_a, int s_b, int col_b, int pt_b) -> bool {
            // Check ray safety on all ray_kind != 0 rays
            int i = 0;
            while (i < p.n_ray_slots) {
                assert(p.ray_start[i]);
                int j = i + 1;
                while (j < p.n_ray_slots && !p.ray_start[j]) j++;
                // Find first occupied slot in [i, j)
                for (int u = i; u < j; u++) {
                    if (u == s_a || u == s_b) {
                        int col = (u == s_a) ? col_a : col_b;
                        int pt  = (u == s_a) ? pt_a  : pt_b;
                        if (p.ray_kind[u] == 1 && col == 1 && ((p.b_danger[u] >> pt) & 1)) return false;
                        if (p.ray_kind[u] == 2 && col == 0 && ((p.w_danger[u] >> pt) & 1)) return false;
                        break;
                    }
                }
                i = j;
            }
            // Check all escape targets 0..n_esc-1 covered
            uint16_t cov = 0;
            if (s_a >= 0) cov |= (col_a == 0) ? p.w_cov[s_a][pt_a] : p.b_block[s_a];
            if (s_b >= 0) cov |= (col_b == 0) ? p.w_cov[s_b][pt_b] : p.b_block[s_b];
            return cov == (uint16_t)((1 << p.n_esc) - 1);
        };

        if (p.w_fixed == 1) {
            // m = 1: 0 free pieces
            if (check_plan_board(-1, 0, 0, -1, 0, 0)) bf1 += p.w_mult;
            // m = 2: 1 free piece
            for (int u = 0; u < nf; u++) {
                for (int pt = 0; pt < 5; pt++) {
                    if ((p.w_allow[u] >> pt) & 1) {
                        if (check_plan_board(u, 0, pt, -1, 0, 0)) bf2 += p.w_mult;
                    }
                    if ((p.b_allow[u] >> pt) & 1) {
                        if (check_plan_board(u, 1, pt, -1, 0, 0)) bf2 += p.w_mult;
                    }
                }
            }
        } else if (p.w_fixed == 2) {
            // m = 2: 0 free pieces
            if (check_plan_board(-1, 0, 0, -1, 0, 0)) bf2 += p.w_mult;
        }
    }
    cout << "VERIFY (K=" << K << ", L=" << L << "): m=1 DP=" << dp1 << " BF=" << bf1
         << " | m=2 DP=" << dp2 << " BF=" << bf2 << "\n";
    assert(dp1 == mpz_class((unsigned long)bf1));
    assert(dp2 == mpz_class((unsigned long)bf2));
}


static void eval_plan_double(const ConfigPlan &plan, double out26_28[3], int mult_factor) {
    int maxW_free = 15 - plan.w_fixed;
    int nf = plan.n_free, n_esc = plan.n_esc;
    double mult_total = (double)plan.w_mult * (double)mult_factor;
    double work[16][16], start[16][16];
    out26_28[0] = out26_28[1] = out26_28[2] = 0.0;
    for (int mask = 0; mask < (1 << n_esc); mask++) {
        for (int w = 0; w <= maxW_free; w++) memset(work[w], 0, 16 * sizeof(double));
        work[0][0] = 1.0;
        for (int i = 0; i < nf; i++) {
            uint8_t rk = plan.ray_kind[i];
            if (rk != 0 && plan.ray_start[i]) {
                for (int w = 0; w <= maxW_free; w++) memcpy(start[w], work[w], 16 * sizeof(double));
            }
            int wa = 0, wd = 0;
            uint8_t wmask = plan.w_allow[i], wdmask = plan.w_danger[i];
            for (int pt = 0; pt < 5; pt++) {
                if (((wmask >> pt) & 1) && !(mask & plan.w_cov[i][pt])) {
                    wa++;
                    if ((wdmask >> pt) & 1) wd++;
                }
            }
            int ba = (mask & plan.b_block[i]) ? 0 : __builtin_popcount(plan.b_allow[i]);
            int bd = (mask & plan.b_block[i]) ? 0 : __builtin_popcount(plan.b_danger[i]);
            int limW = min(i + 1, maxW_free);
            for (int w = limW; w >= 0; w--) {
                int limB = min(i + 1 - w, 15);
                for (int b = limB; b >= 0; b--) {
                    double cur = work[w][b];
                    if (w && wa) cur += work[w - 1][b] * wa;
                    if (rk == 2 && w && wd) cur -= start[w - 1][b] * wd;
                    if (b && ba) cur += work[w][b - 1] * ba;
                    if (rk == 1 && b && bd) cur -= start[w][b - 1] * bd;
                    work[w][b] = cur;
                }
            }
        }
        double sgn = __builtin_parity(mask) ? -mult_total : mult_total;
        for (int men = 26; men <= 28; men++) {
            int m = men - 2 - plan.w_fixed;
            double s = 0.0;
            for (int w = max(0, m - 15); w <= min(maxW_free, m); w++) s += work[w][m - w];
            out26_28[men - 26] += sgn * s;
        }
    }
}

int main() {
    init_tables();
    struct Rec { int K, L, is_single, nsub; double v26, v27, v28; };
    vector<Rec> all_recs;
    #pragma omp parallel
    {
        vector<Rec> loc;
        vector<ConfigPlan> plans;
        #pragma omp for schedule(dynamic, 1)
        for (int ki = 0; ki < 32; ki++) {
            int K = sq(ki & 3, ki >> 2);
            for (int L = 0; L < 64; L++) {
                if (L == K || cheb(L, K) < 2) continue;
                enumerate_KL_plans(K, L, plans);
                for (auto &pl : plans) {
                    double o[3];
                    eval_plan_double(pl, o, 2);
                    loc.push_back({K, L, pl.w_fixed == 1 ? 1 : 0, 1 << pl.n_esc, o[0], o[1], o[2]});
                }
            }
        }
        #pragma omp critical
        all_recs.insert(all_recs.end(), loc.begin(), loc.end());
    }
    double tot26=0, tot27=0, tot28=0, s26=0, s27=0, s28=0;
    long long tot_sub=0, s_sub=0, s_pl=0;
    for (auto &r : all_recs) {
        tot26+=r.v26; tot27+=r.v27; tot28+=r.v28; tot_sub+=r.nsub;
        if (r.is_single) { s26+=r.v26; s27+=r.v27; s28+=r.v28; s_sub+=r.nsub; s_pl++; }
    }
    printf("TOTAL plans=%zu subs=%lld | 26=%.4e 27=%.4e 28=%.4e\n", all_recs.size(), tot_sub, tot26, tot27, tot28);
    printf("SINGLE plans=%lld (%.1f%%) subs=%lld (%.1f%%) | 26=%.2f%% 27=%.2f%% 28=%.2f%%\n",
           s_pl, 100.0*s_pl/all_recs.size(), s_sub, 100.0*s_sub/tot_sub,
           100.0*s26/tot26, 100.0*s27/tot27, 100.0*s28/tot28);
    printf("DOUBLE plans=%zu subs=%lld | 28=%.4e (%.3f%%)\n",
           all_recs.size()-s_pl, tot_sub-s_sub, tot28-s28, 100.0*(tot28-s28)/tot28);

    // Sort by density = v28 / nsub descending!
    sort(all_recs.begin(), all_recs.end(), [](const Rec &a, const Rec &b){
        return (a.v28 / a.nsub) > (b.v28 / b.nsub);
    });
    printf("\nPARETO CURVE (sorted by 28p_mass / nsub):\n");
    long long csub = 0; double c26=0, c27=0, c28=0;
    double targets[] = {0.01, 0.02, 0.05, 0.08, 0.10, 0.15, 0.20, 0.30, 0.50, 1.0};
    int ti = 0;
    for (size_t i = 0; i < all_recs.size(); i++) {
        csub += all_recs[i].nsub; c26 += all_recs[i].v26; c27 += all_recs[i].v27; c28 += all_recs[i].v28;
        while (ti < 10 && (double)csub / tot_sub >= targets[ti]) {
            printf("  top %5.1f%% subs (%7lld subs, %6zu plans): covers 26p=%6.2f%%  27p=%6.2f%%  28p=%6.2f%% | tail28=%.3e  tail27=%.3e\n",
                   100.0*csub/tot_sub, csub, i+1, 100.0*c26/tot26, 100.0*c27/tot27, 100.0*c28/tot28, tot28-c28, tot27-c27);
            ti++;
        }
    }
    return 0;
}
