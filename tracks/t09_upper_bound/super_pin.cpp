// super_pin.cpp — Exact 3-State K-Ray Pin Automaton + Super-Split (4-Prime CRT -> GMP)
//
// Strictly tightens Super-Split by enforcing the EXACT 3-state pin automaton along every
// disjoint non-check K-ray in single-check plans:
//   - A Black piece on a pinnable K-ray square s_i that would unblockably capture the single
//     checker x1 or interpose on BETWEEN[K][x1] (knight, pawn capture/push, or first-non-empty
//     slider) is ONLY legal if:
//       (1) all squares between K and s_i on R_K are EMPTY (s_i is the first piece on R_K), AND
//       (2) the FIRST occupied square strictly beyond s_i on R_K holds a White slider matching
//           R_K's direction (B/Q on diagonal, R/Q on orthogonal).
//   - If R_K reaches the board edge or L without truncation by an earlier ray, state P (needing
//     a White pinner) is DROPPED at the end of R_K!
//   - Also enforces exact 2D (mW <= 15, mB <= 15) material cap!
//
// Compile:
//   g++ -std=c++20 -O3 -I/Users/computer/checkmate-work/include -Xpreprocessor -fopenmp \
//       -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp \
//       -I/opt/homebrew/opt/gmp/include -L/opt/homebrew/opt/gmp/lib -lgmpxx -lgmp \
//       super_pin.cpp -o super_pin
// Usage:
//   ./super_pin --verify-bf        (brute-force exact cross-check including m=3 pin rays!)
//   ./super_pin --check-fens <file> (verify 0 false rejections on real checkmate FENs!)
//   ./super_pin --run [order]      (order=0: L->Kpin->x1, order=1: Kpin->L->x1)

#include <bits/stdc++.h>
#include <gmpxx.h>
#include <omp.h>

using namespace std;

static constexpr uint64_t M61 = (1ULL << 61) - 1;
static constexpr uint64_t PRIMES[4] = {
    (1ULL << 61) - 1,
    (1ULL << 61) - 31,
    (1ULL << 61) - 45,
    (1ULL << 61) - 229
};
static constexpr uint64_t PC[4] = {1, 31, 45, 229};

template<int PI>
struct Mod {
    static constexpr uint64_t P = PRIMES[PI];
    static constexpr uint64_t C = PC[PI];
    static inline uint64_t reduce(uint64_t t) {
        t = (t & M61) + (t >> 61) * C;
        if (t >= P) t -= P;
        return t;
    }
    static inline uint64_t add_mul(uint64_t a, uint64_t y, uint64_t n) { return reduce(a + y * n); }
    static inline uint64_t sub_mul(uint64_t a, uint64_t y, uint64_t d) { return reduce(a + d * P - y * d); }
    static inline uint64_t add(uint64_t a, uint64_t b) { uint64_t s = a + b; return s >= P ? s - P : s; }
    static inline uint64_t sub(uint64_t a, uint64_t b) { return a >= b ? a - b : a + P - b; }
    static inline uint64_t mul(uint64_t a, uint64_t b) { return (uint64_t)((__uint128_t(a) * b) % P); }
};

static mpz_class crt_reconstruct(const uint64_t r[4]) {
    mpz_class m0((unsigned long)PRIMES[0]), m1((unsigned long)PRIMES[1]);
    mpz_class m2((unsigned long)PRIMES[2]), m3((unsigned long)PRIMES[3]);
    auto inv_mod = [](uint64_t a, uint64_t p) -> uint64_t {
        uint64_t res = 1, b = a % p, e = p - 2;
        while (e) { if (e & 1) res = (uint64_t)((__uint128_t(res) * b) % p); b = (uint64_t)((__uint128_t(b) * b) % p); e >>= 1; }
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
    uint64_t check3 = mpz_class(val % m3).get_ui();
    if (check3 != r[3]) { cerr << "CRT FAILED!\n"; abort(); }
    return val;
}

static inline int fx(int s) { return s & 7; }
static inline int fy(int s) { return s >> 3; }
static inline int sq(int x, int y) { return (y << 3) | x; }
static inline bool inb(int x, int y) { return (unsigned)x < 8 && (unsigned)y < 8; }
static inline int cheb(int a, int b) { return max(abs(fx(a) - fx(b)), abs(fy(a) - fy(b))); }

static constexpr int DX[8] = {-1,-1,-1, 0, 0, 1, 1, 1};
static constexpr int DY[8] = {-1, 0, 1,-1, 1,-1, 0, 1};
static constexpr int KX[8] = {-2,-2,-1,-1, 1, 1, 2, 2};
static constexpr int KY[8] = {-1, 1,-2, 2,-2, 2,-1, 1};
static inline bool is_diag_dir(int d) { return DX[d] != 0 && DY[d] != 0; }
enum { PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4 };

static uint64_t KING_ATT[64], KNIGHT_ATT[64], WP_ATT[64], BP_ATT[64], BETWEEN[64][64];
static int RAY_DIR[64][64];

static void init_tables() {
    for (int s = 0; s < 64; s++) {
        int x = fx(s), y = fy(s);
        KING_ATT[s] = KNIGHT_ATT[s] = WP_ATT[s] = BP_ATT[s] = 0;
        for (int d = 0; d < 8; d++) {
            if (inb(x + DX[d], y + DY[d])) KING_ATT[s] |= 1ULL << sq(x + DX[d], y + DY[d]);
            if (inb(x + KX[d], y + KY[d])) KNIGHT_ATT[s] |= 1ULL << sq(x + KX[d], y + KY[d]);
        }
        if (y < 7) { if (x > 0) WP_ATT[s] |= 1ULL << sq(x-1, y+1); if (x < 7) WP_ATT[s] |= 1ULL << sq(x+1, y+1); }
        if (y > 0) { if (x > 0) BP_ATT[s] |= 1ULL << sq(x-1, y-1); if (x < 7) BP_ATT[s] |= 1ULL << sq(x+1, y-1); }
        for (int t = 0; t < 64; t++) { BETWEEN[s][t] = 0; RAY_DIR[s][t] = -1; }
        for (int d = 0; d < 8; d++) {
            uint64_t m = 0; int cx = x + DX[d], cy = y + DY[d];
            while (inb(cx, cy)) { int t = sq(cx, cy); BETWEEN[s][t] = m; RAY_DIR[s][t] = d; m |= 1ULL << t; cx += DX[d]; cy += DY[d]; }
        }
    }
}

static inline bool white_hits_ignore_except_L(int pt, int s, int t, int L) {
    if (s == t) return false;
    if (pt == PT_P) return (WP_ATT[s] >> t) & 1;
    if (pt == PT_N) return (KNIGHT_ATT[s] >> t) & 1;
    int d = RAY_DIR[s][t]; if (d < 0) return false;
    if (pt == PT_B && !is_diag_dir(d)) return false;
    if (pt == PT_R && is_diag_dir(d)) return false;
    if ((BETWEEN[s][t] >> L) & 1) return false;
    return true;
}

static bool double_check_last_move(int K, int L, int x1, int t1, int x2, int t2, uint64_t &out_empty) {
    uint64_t base_empty = 0;
    if (t1 >= PT_B) base_empty |= BETWEEN[K][x1];
    if (t2 >= PT_B) base_empty |= BETWEEN[K][x2];
    uint64_t occ_fixed = (1ULL << K) | (1ULL << L) | (1ULL << x1) | (1ULL << x2);
    if (base_empty & occ_fixed) return false;
    bool found = false; uint64_t inter_extra = ~0ULL;
    auto try_move = [&](int disc, int td, int mov, int tm) {
        if (td < PT_B || cheb(K, disc) < 2) return;
        for (uint64_t m = BETWEEN[K][disc]; m; m &= m - 1) {
            int s = __builtin_ctzll(m), sx = fx(s), sy = fy(s), dx = fx(mov) - sx, dy = fy(mov) - sy;
            if (dx == 0 && dy == 0) continue;
            auto consider = [&](uint64_t extra) {
                if (extra & occ_fixed) return;
                if (!found) { inter_extra = extra; found = true; } else inter_extra &= extra;
            };
            if (tm == PT_P) {
                if (dx == 0 && dy == 1 && sy >= 1) consider(0);
                else if (dx == 0 && dy == 2 && sy == 1) consider(1ULL << sq(sx, 2));
                else if (abs(dx) == 1 && dy == 1 && sy >= 1) consider(0);
            } else {
                if (fy(mov) == 7 && sy == 6 && abs(dx) <= 1) consider(0);
                if (tm == PT_N && abs(dx * dy) == 2) consider(0);
                else if (tm == PT_B && abs(dx) == abs(dy)) consider(BETWEEN[s][mov]);
                else if (tm == PT_R && (dx == 0 || dy == 0)) consider(BETWEEN[s][mov]);
                else if (tm == PT_Q && (dx == 0 || dy == 0 || abs(dx) == abs(dy))) consider(BETWEEN[s][mov]);
            }
        }
    };
    try_move(x1, t1, x2, t2); try_move(x2, t2, x1, t1);
    for (int f2 = 0; f2 < 8; f2++) {
        int dst = sq(f2, 5);
        for (int df : {-1, 1}) {
            int f1 = f2 + df; if (f1 < 0 || f1 >= 8) continue;
            int s1 = sq(f1, 4), s2 = sq(f2, 4);
            uint64_t ep_empty = (1ULL << s1) | (1ULL << s2);
            if ((ep_empty & occ_fixed) || dst == K || dst == L || ((base_empty >> dst) & 1)) continue;
            auto chk_ok = [&](int x, int t) -> bool {
                if (x == dst) return t == PT_P;
                if (t < PT_B) return false;
                uint64_t bet = BETWEEN[K][x];
                if ((bet >> dst) & 1) return false;
                return (bet & ep_empty) != 0;
            };
            if (chk_ok(x1, t1) && chk_ok(x2, t2)) {
                if (!found) { inter_extra = ep_empty; found = true; } else inter_extra &= ep_empty;
            }
        }
    }
    if (!found) return false;
    out_empty = base_empty | inter_extra;
    return true;
}

static inline bool guaranteed_covers(int pt, int x, int e, int K, int L, uint64_t forced_empty) {
    if (x == e) return false;
    if (pt == PT_P) return (WP_ATT[x] >> e) & 1;
    if (pt == PT_N) return (KNIGHT_ATT[x] >> e) & 1;
    int d = RAY_DIR[x][e]; if (d < 0) return false;
    if (pt == PT_B && !is_diag_dir(d)) return false;
    if (pt == PT_R && is_diag_dir(d)) return false;
    uint64_t bet = BETWEEN[x][e]; if ((bet >> L) & 1) return false;
    return (bet & ~(forced_empty | (1ULL << K))) == 0;
}

static uint64_t compute_pinnable(int K, int L, int x_chk) {
    int xdir = RAY_DIR[K][x_chk]; uint64_t pin = 0;
    for (int d = 0; d < 8; d++) {
        if (d == xdir) continue;
        int ray[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
        while (inb(cx, cy)) { int s = sq(cx, cy); if (s == L) break; ray[rlen++] = s; cx += DX[d]; cy += DY[d]; }
        for (int i = 0; i + 1 < rlen; i++) pin |= 1ULL << ray[i];
    }
    return pin;
}

struct PinRay {
    uint8_t len;
    uint8_t kind;     // 1 = B-danger (L or x1/bet), 2 = W-danger only (K-ray double check or no b_def), 3 = 3-state K-pin ray!
    uint8_t true_end; // for kind==3: 1 if reached board edge or L (drop P state!), 0 if truncated by used (keep P state!)
    uint8_t sqs[7];
    uint8_t w_al[7], b_al[7];
    uint8_t w_dan[7];     // kind==2 or kind==3: White sliders checking K (and for kind==3: White pinners!)
    uint8_t b_dan[7];     // kind==1: Black sliders forbidden when first; kind==3: b_pin_only (defenders needing pin!)
    uint16_t w_cov[7][5];
    uint16_t b_block[7];
};

struct PinPlan {
    int K, L, x1, x2;
    bool is_single;
    uint8_t t1_mask, t2_mask;
    uint64_t forced_empty;
    int w_fixed, w_mult, n_esc, n_rays, n_off;
    PinRay rays[24];
    uint8_t off_sq[64], off_wal[64], off_bal[64];
    uint16_t off_wcov[64][5], off_bblk[64];
};

static void build_pin_plan(
    int K, int L, bool is_single, int x1, uint8_t t1_mask, int x2, uint8_t t2_mask,
    uint64_t forced_empty, uint64_t auto_cov, int ray_order, PinPlan &P
) {
    memset(&P, 0, sizeof(P));
    P.K = K; P.L = L; P.is_single = is_single; P.x1 = x1; P.x2 = x2;
    P.t1_mask = t1_mask; P.t2_mask = t2_mask; P.forced_empty = forced_empty;
    P.w_fixed = is_single ? 1 : 2;
    P.w_mult = is_single ? __builtin_popcount(t1_mask) : (__builtin_popcount(t1_mask) * __builtin_popcount(t2_mask));

    uint64_t occ_fixed = (1ULL << K) | (1ULL << L) | (1ULL << x1) | (is_single ? 0ULL : (1ULL << x2));
    uint64_t fixed_mask = occ_fixed | forced_empty;
    uint64_t esc_mask = (KING_ATT[K] & ~KING_ATT[L]) & ~auto_cov;
    int esc_sq[8], n_esc = 0;
    for (uint64_t m = esc_mask; m; m &= m - 1) esc_sq[n_esc++] = __builtin_ctzll(m);
    P.n_esc = n_esc;

    uint8_t w_al[64], b_al[64], b_def[64];
    for (int s = 0; s < 64; s++) {
        b_def[s] = 0;
        if ((fixed_mask >> s) & 1) { w_al[s] = b_al[s] = 0; continue; }
        uint8_t base = (fy(s) == 0 || fy(s) == 7) ? 30 : 31;
        w_al[s] = b_al[s] = base;
    }
    // Knight/pawn attacks on L and K
    for (uint64_t m = KNIGHT_ATT[L]; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << PT_N);
    for (int dx : {-1, 1}) if (inb(fx(L) + dx, fy(L) + 1)) b_al[sq(fx(L) + dx, fy(L) + 1)] &= ~(1 << PT_P);
    for (uint64_t m = KNIGHT_ATT[K]; m; m &= m - 1) w_al[__builtin_ctzll(m)] &= ~(1 << PT_N);
    for (int dx : {-1, 1}) if (inb(fx(K) + dx, fy(K) - 1)) w_al[sq(fx(K) + dx, fy(K) - 1)] &= ~(1 << PT_P);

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

    // Unconditional step-1 slider bans on L and K
    for (int d = 0; d < 8; d++) {
        int v = first_non_empty(L, d);
        if (v >= 0) b_al[v] &= ~(is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q)));
    }
    int skip_d1 = (t1_mask & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q))) ? RAY_DIR[K][x1] : -1;
    int skip_d2 = (!is_single && (t2_mask & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? RAY_DIR[K][x2] : -1;
    for (int d = 0; d < 8; d++) {
        if (d == skip_d1 || d == skip_d2) continue;
        int v = first_non_empty(K, d);
        if (v >= 0) w_al[v] &= ~(is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q)));
    }

    // Collect ALL unblockable Black defenders b_def[s] in single check!
    uint64_t pin = is_single ? compute_pinnable(K, L, x1) : 0ULL;
    uint64_t bet_single = (is_single && (t1_mask & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? BETWEEN[K][x1] : 0ULL;
    if (is_single) {
        for (uint64_t m = KNIGHT_ATT[x1]; m; m &= m - 1) b_def[__builtin_ctzll(m)] |= (1 << PT_N);
        for (int dx : {-1, 1}) if (inb(fx(x1) + dx, fy(x1) + 1)) b_def[sq(fx(x1) + dx, fy(x1) + 1)] |= (1 << PT_P);
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) {
            int bsq = __builtin_ctzll(bm);
            for (uint64_t m = KNIGHT_ATT[bsq]; m; m &= m - 1) b_def[__builtin_ctzll(m)] |= (1 << PT_N);
            if (fy(bsq) + 1 <= 6) b_def[sq(fx(bsq), fy(bsq) + 1)] |= (1 << PT_P);
            if (fy(bsq) == 4 && ((forced_empty >> sq(fx(bsq), 5)) & 1)) b_def[sq(fx(bsq), 6)] |= (1 << PT_P);
        }
        uint64_t def_targets = (1ULL << x1) | bet_single;
        for (uint64_t tm = def_targets; tm; tm &= tm - 1) {
            int tgt = __builtin_ctzll(tm);
            for (int d = 0; d < 8; d++) {
                int v = first_non_empty(tgt, d);
                if (v >= 0) b_def[v] |= is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
            }
        }
        // Unconditionally remove b_def from ALL non-pinnable squares!
        for (int s = 0; s < 64; s++) {
            b_def[s] &= b_al[s];
            if (!((pin >> s) & 1)) {
                b_al[s] &= ~b_def[s];
                b_def[s] = 0;
            }
        }
    }

    uint64_t used = fixed_mask;
    auto fill_cov = [&](int s, uint8_t wal, uint16_t wcov[5], uint16_t &bblk) {
        bblk = 0;
        for (int r = 0; r < n_esc; r++) if (esc_sq[r] == s) bblk = 1 << r;
        for (int pt = 0; pt < 5; pt++) {
            uint16_t cm = 0;
            if ((wal >> pt) & 1)
                for (int r = 0; r < n_esc; r++) if (white_hits_ignore_except_L(pt, s, esc_sq[r], L)) cm |= 1 << r;
            wcov[pt] = cm;
        }
    };

    auto add_L_rays = [&]() {
        for (int d = 0; d < 8; d++) {
            int sqs[8], rlen = 0, cx = fx(L) + DX[d], cy = fy(L) + DY[d];
            while (inb(cx, cy)) {
                int s = sq(cx, cy);
                if ((occ_fixed >> s) & 1) break;
                if (!((forced_empty >> s) & 1)) {
                    if ((used >> s) & 1) break;
                    sqs[rlen++] = s;
                }
                cx += DX[d]; cy += DY[d];
            }
            if (rlen < 2) continue;
            uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
            bool useful = false;
            for (int i = 1; i < rlen; i++) if (b_al[sqs[i]] & sban) useful = true;
            if (!useful) continue;
            PinRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 1; R.true_end = 0;
            for (int i = 0; i < rlen; i++) {
                int s = sqs[i]; used |= 1ULL << s;
                R.sqs[i] = s; R.w_al[i] = w_al[s]; R.b_al[i] = b_al[s];
                R.w_dan[i] = 0; R.b_dan[i] = (i > 0) ? (b_al[s] & sban) : 0;
                fill_cov(s, w_al[s], R.w_cov[i], R.b_block[i]);
            }
        }
    };

    auto add_K_rays = [&]() {
        for (int d = 0; d < 8; d++) {
            if (d == skip_d1 || d == skip_d2) continue;
            int sqs[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
            bool hit_used = false;
            while (inb(cx, cy)) {
                int s = sq(cx, cy);
                if ((occ_fixed >> s) & 1) break; // must be L (or x2 in double check where b_def==0)
                if (!((forced_empty >> s) & 1)) {
                    if ((used >> s) & 1) { hit_used = true; break; }
                    sqs[rlen++] = s;
                }
                cx += DX[d]; cy += DY[d];
            }
            if (rlen == 0) continue;
            uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
            bool has_bdef = false, has_wdan = false;
            for (int i = 0; i < rlen; i++) {
                if (b_def[sqs[i]]) has_bdef = true;
                if (i > 0 && (w_al[sqs[i]] & sban)) has_wdan = true;
            }
            if (!has_bdef && !has_wdan) continue;
            if (has_bdef && is_single) {
                // 3-state K-pin ray! (Even if rlen==1 and hit_used==false, b_def wouldn't be set because pin stops at rlen-1!)
                // If rlen==1 and hit_used==true, nothing useful (s0 can be in P and P survives)!
                if (rlen < 2 && hit_used) continue;
                PinRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 3; R.true_end = hit_used ? 0 : 1;
                for (int i = 0; i < rlen; i++) {
                    int s = sqs[i]; used |= 1ULL << s;
                    R.sqs[i] = s; R.w_al[i] = w_al[s]; R.b_al[i] = b_al[s];
                    R.w_dan[i] = (i > 0) ? (w_al[s] & sban) : 0;
                    R.b_dan[i] = b_def[s];
                    fill_cov(s, w_al[s], R.w_cov[i], R.b_block[i]);
                }
            } else if (rlen >= 2 && has_wdan) {
                PinRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 2; R.true_end = 0;
                for (int i = 0; i < rlen; i++) {
                    int s = sqs[i]; used |= 1ULL << s;
                    R.sqs[i] = s; R.w_al[i] = w_al[s]; R.b_al[i] = b_al[s];
                    R.w_dan[i] = (i > 0) ? (w_al[s] & sban) : 0; R.b_dan[i] = 0;
                    fill_cov(s, w_al[s], R.w_cov[i], R.b_block[i]);
                }
            }
        }
    };

    auto add_def_rays = [&]() {
        if (!is_single) return;
        int tgts[8], nt = 0; tgts[nt++] = x1;
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) tgts[nt++] = __builtin_ctzll(bm);
        for (int ti = 0; ti < nt; ti++) {
            int tgt = tgts[ti];
            for (int d = 0; d < 8; d++) {
                int sqs[8], rlen = 0, cx = fx(tgt) + DX[d], cy = fy(tgt) + DY[d];
                while (inb(cx, cy)) {
                    int s = sq(cx, cy);
                    if ((occ_fixed >> s) & 1) break;
                    if (!((forced_empty >> s) & 1)) { if ((used >> s) & 1) break; sqs[rlen++] = s; }
                    cx += DX[d]; cy += DY[d];
                }
                if (rlen < 2) continue;
                uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
                bool useful = false;
                for (int i = 1; i < rlen; i++) if (!((pin >> sqs[i]) & 1) && (b_al[sqs[i]] & sban)) useful = true;
                if (!useful) continue;
                PinRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 1; R.true_end = 0;
                for (int i = 0; i < rlen; i++) {
                    int s = sqs[i]; used |= 1ULL << s;
                    R.sqs[i] = s; R.w_al[i] = w_al[s]; R.b_al[i] = b_al[s];
                    R.w_dan[i] = 0; R.b_dan[i] = (i > 0 && !((pin >> s) & 1)) ? (b_al[s] & sban) : 0;
                    fill_cov(s, w_al[s], R.w_cov[i], R.b_block[i]);
                }
            }
        }
    };

    auto add_K_rays_filtered = [&](bool want_pin) {
        for (int d = 0; d < 8; d++) {
            if (d == skip_d1 || d == skip_d2) continue;
            int sqs[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
            bool hit_used = false;
            while (inb(cx, cy)) {
                int s = sq(cx, cy);
                if ((occ_fixed >> s) & 1) break;
                if (!((forced_empty >> s) & 1)) {
                    if ((used >> s) & 1) { hit_used = true; break; }
                    sqs[rlen++] = s;
                }
                cx += DX[d]; cy += DY[d];
            }
            if (rlen == 0) continue;
            uint8_t sban = is_diag_dir(d) ? ((1 << PT_B) | (1 << PT_Q)) : ((1 << PT_R) | (1 << PT_Q));
            bool has_bdef = false, has_wdan = false;
            for (int i = 0; i < rlen; i++) {
                if (b_def[sqs[i]]) has_bdef = true;
                if (i > 0 && (w_al[sqs[i]] & sban)) has_wdan = true;
            }
            if (!has_bdef && !has_wdan) continue;
            if (want_pin) {
                if (!(has_bdef && is_single)) continue;
                if (rlen < 2 && hit_used) continue;
                PinRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 3; R.true_end = hit_used ? 0 : 1;
                for (int i = 0; i < rlen; i++) {
                    int s = sqs[i]; used |= 1ULL << s;
                    R.sqs[i] = s; R.w_al[i] = w_al[s]; R.b_al[i] = b_al[s];
                    R.w_dan[i] = (i > 0) ? (w_al[s] & sban) : 0;
                    R.b_dan[i] = b_def[s];
                    fill_cov(s, w_al[s], R.w_cov[i], R.b_block[i]);
                }
            } else {
                if (has_bdef && is_single) continue;
                if (rlen >= 2 && has_wdan) {
                    PinRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 2; R.true_end = 0;
                    for (int i = 0; i < rlen; i++) {
                        int s = sqs[i]; used |= 1ULL << s;
                        R.sqs[i] = s; R.w_al[i] = w_al[s]; R.b_al[i] = b_al[s];
                        R.w_dan[i] = (i > 0) ? (w_al[s] & sban) : 0; R.b_dan[i] = 0;
                        fill_cov(s, w_al[s], R.w_cov[i], R.b_block[i]);
                    }
                }
            }
        }
    };

    if (ray_order == 0) { add_L_rays(); add_K_rays(); add_def_rays(); }
    else if (ray_order == 1) { add_K_rays(); add_L_rays(); add_def_rays(); }
    else if (ray_order == 3) { add_K_rays_filtered(true); add_L_rays(); add_K_rays_filtered(false); add_def_rays(); }
    else { add_L_rays(); add_def_rays(); add_K_rays(); }

    P.n_off = 0;
    for (int s = 0; s < 64; s++) {
        if ((used >> s) & 1) continue;
        int idx = P.n_off++;
        P.off_sq[idx] = s; P.off_wal[idx] = w_al[s]; P.off_bal[idx] = b_al[s];
        fill_cov(s, w_al[s], P.off_wcov[idx], P.off_bblk[idx]);
    }
}

template<int PI>
static void eval_pin_plan(const PinPlan &P, uint64_t local[31], int mult_factor) {
    using M = Mod<PI>;
    int maxW = 15 - P.w_fixed;
    uint64_t mult_total = (uint64_t)P.w_mult * (uint64_t)mult_factor;

    uint64_t Q[16][16], ST[16][16], E[16][16], Pn[16][16], Dn[16][16];
    for (int mask = 0; mask < (1 << P.n_esc); mask++) {
        for (int w = 0; w <= maxW; w++) memset(Q[w], 0, 16 * sizeof(uint64_t));
        Q[0][0] = 1;
        int placed = 0;

        for (int r = 0; r < P.n_rays; r++) {
            const PinRay &R = P.rays[r];
            if (R.kind == 1 || R.kind == 2) {
                for (int w = 0; w <= maxW; w++) memcpy(ST[w], Q[w], 16 * sizeof(uint64_t));
                for (int i = 0; i < R.len; i++) {
                    placed++;
                    int wa = 0, wd = 0;
                    for (int pt = 0; pt < 5; pt++) if (((R.w_al[i] >> pt) & 1) && !(mask & R.w_cov[i][pt])) {
                        wa++; if ((R.w_dan[i] >> pt) & 1) wd++;
                    }
                    int ba = (mask & R.b_block[i]) ? 0 : __builtin_popcount(R.b_al[i]);
                    int bd = (mask & R.b_block[i]) ? 0 : __builtin_popcount(R.b_dan[i]);
                    int limW = min(placed, maxW);
                    for (int w = limW; w >= 0; w--) {
                        int limB = min(placed - w, 15);
                        for (int b = limB; b >= 0; b--) {
                            uint64_t cur = Q[w][b];
                            if (w && wa) cur = M::add_mul(cur, Q[w-1][b], wa);
                            if (w && wd) cur = M::sub_mul(cur, ST[w-1][b], wd);
                            if (b && ba) cur = M::add_mul(cur, Q[w][b-1], ba);
                            if (b && bd) cur = M::sub_mul(cur, ST[w][b-1], bd);
                            Q[w][b] = cur;
                        }
                    }
                }
            } else { // kind == 3: Exact 3-state K-pin automaton (E, Pn, Dn)!
                for (int w = 0; w <= maxW; w++) {
                    memcpy(E[w], Q[w], 16 * sizeof(uint64_t));
                    memset(Pn[w], 0, 16 * sizeof(uint64_t));
                    memset(Dn[w], 0, 16 * sizeof(uint64_t));
                }
                for (int i = 0; i < R.len; i++) {
                    placed++;
                    int wa = 0, wp = 0;
                    for (int pt = 0; pt < 5; pt++) if (((R.w_al[i] >> pt) & 1) && !(mask & R.w_cov[i][pt])) {
                        wa++; if ((R.w_dan[i] >> pt) & 1) wp++;
                    }
                    int ws = wa - wp;
                    int ba = (mask & R.b_block[i]) ? 0 : __builtin_popcount(R.b_al[i]);
                    int bp = (mask & R.b_block[i]) ? 0 : __builtin_popcount(R.b_dan[i]);
                    int bs = ba - bp;
                    int limW = min(placed, maxW);
                    for (int w = limW; w >= 0; w--) {
                        int limB = min(placed - w, 15);
                        for (int b = limB; b >= 0; b--) {
                            // Dn_new = Dn + wa*Dn[w-1][b] + bs*Dn[w][b-1] + ws*E[w-1][b] + bs*E[w][b-1] + wp*Pn[w-1][b]
                            uint64_t dn = Dn[w][b];
                            if (w) {
                                if (wa) dn = M::add_mul(dn, Dn[w-1][b], wa);
                                if (ws) dn = M::add_mul(dn, E[w-1][b], ws);
                                if (wp) dn = M::add_mul(dn, Pn[w-1][b], wp);
                            }
                            if (b && bs) {
                                dn = M::add_mul(dn, Dn[w][b-1], bs);
                                dn = M::add_mul(dn, E[w][b-1], bs);
                            }
                            // Pn_new = Pn + bp*E[w][b-1]
                            uint64_t pn = Pn[w][b];
                            if (b && bp) pn = M::add_mul(pn, E[w][b-1], bp);
                            // E_new = E (unchanged!)
                            Dn[w][b] = dn;
                            Pn[w][b] = pn;
                        }
                    }
                }
                int limW = min(placed, maxW);
                for (int w = 0; w <= limW; w++) {
                    int limB = min(placed - w, 15);
                    for (int b = 0; b <= limB; b++) {
                        uint64_t tot = M::add(E[w][b], Dn[w][b]);
                        if (!R.true_end) tot = M::add(tot, Pn[w][b]);
                        Q[w][b] = tot;
                    }
                }
            }
        }
        for (int oi = 0; oi < P.n_off; oi++) {
            placed++;
            int wa = 0;
            for (int pt = 0; pt < 5; pt++) if (((P.off_wal[oi] >> pt) & 1) && !(mask & P.off_wcov[oi][pt])) wa++;
            int ba = (mask & P.off_bblk[oi]) ? 0 : __builtin_popcount(P.off_bal[oi]);
            int limW = min(placed, maxW);
            for (int w = limW; w >= 0; w--) {
                int limB = min(placed - w, 15);
                for (int b = limB; b >= 0; b--) {
                    uint64_t cur = Q[w][b];
                    if (w && wa) cur = M::add_mul(cur, Q[w-1][b], wa);
                    if (b && ba) cur = M::add_mul(cur, Q[w][b-1], ba);
                    Q[w][b] = cur;
                }
            }
        }
        bool odd = __builtin_parity(mask);
        for (int w = 0; w <= maxW; w++) for (int b = 0; b <= 15; b++) {
            uint64_t val = M::mul(Q[w][b], mult_total);
            int idx = w + P.w_fixed + b;
            local[idx] = odd ? M::sub(local[idx], val) : M::add(local[idx], val);
        }
    }
}

static void enumerate_KL_pin_plans(int K, int L, int ray_order, vector<PinPlan> &plans) {
    plans.clear();
    uint64_t esc_all = KING_ATT[K] & ~KING_ATT[L];
    struct Chk { int x, pt, rid; }; vector<Chk> chks;
    for (int x = 0; x < 64; x++) {
        if (x == K || x == L) continue;
        int dx = fx(x) - fx(K), dy = fy(x) - fy(K);
        if (abs(dx) == 1 && dy == -1 && fy(x) >= 2) chks.push_back({x, PT_P, 8 + x});
        if (abs(dx * dy) == 2) chks.push_back({x, PT_N, 8 + x});
        int d = RAY_DIR[K][x];
        if (d >= 0 && !((BETWEEN[K][x] >> L) & 1)) {
            if (is_diag_dir(d)) { chks.push_back({x, PT_B, d}); chks.push_back({x, PT_Q, d}); }
            else { chks.push_back({x, PT_R, d}); chks.push_back({x, PT_Q, d}); }
        }
    }
    map<tuple<int, uint64_t, uint64_t>, uint8_t> sgrp;
    for (auto &c : chks) {
        uint64_t fe = (c.pt >= PT_B) ? BETWEEN[K][c.x] : 0ULL, ac = 0;
        for (uint64_t m = esc_all; m; m &= m - 1) { int e = __builtin_ctzll(m); if (white_hits_ignore_except_L(c.pt, c.x, e, L)) ac |= 1ULL << e; }
        sgrp[{c.x, fe, ac}] |= (1 << c.pt);
    }
    for (auto &[key, tm] : sgrp) { auto [x, fe, ac] = key; plans.emplace_back(); build_pin_plan(K, L, true, x, tm, -1, 0, fe, ac, ray_order, plans.back()); }
    map<tuple<int, int, int, uint64_t, uint64_t>, uint8_t> d1;
    for (size_t i = 0; i < chks.size(); i++) for (size_t j = i + 1; j < chks.size(); j++) {
        auto &c1 = chks[i], &c2 = chks[j];
        if (c1.x == c2.x || (c1.rid < 8 && c1.rid == c2.rid)) continue;
        uint64_t fe = 0; if (!double_check_last_move(K, L, c1.x, c1.pt, c2.x, c2.pt, fe)) continue;
        uint64_t ac = 0; for (uint64_t m = esc_all; m; m &= m - 1) { int e = __builtin_ctzll(m); if (white_hits_ignore_except_L(c1.pt, c1.x, e, L) || white_hits_ignore_except_L(c2.pt, c2.x, e, L)) ac |= 1ULL << e; }
        d1[{c1.x, c2.x, c1.pt, fe, ac}] |= (1 << c2.pt);
    }
    map<tuple<int, int, uint8_t, uint64_t, uint64_t>, uint8_t> d2;
    for (auto &[key, t2m] : d1) { auto [x1, x2, t1, fe, ac] = key; d2[{x1, x2, t2m, fe, ac}] |= (1 << t1); }
    for (auto &[key, t1m] : d2) { auto [x1, x2, t2m, fe, ac] = key; plans.emplace_back(); build_pin_plan(K, L, false, x1, t1m, x2, t2m, fe, ac, ray_order, plans.back()); }
}

// Direct board membership verifier (checks if an actual board passes AT LEAST ONE PinPlan!)
// Piece encoding: col 0=White, 1=Black; pt 0..4 = P,N,B,R,Q; K=Black king sq, L=White king sq
static bool check_board_passes_pin(int K, int L, const int board_col[64], const int board_pt[64], int ray_order) {
    vector<PinPlan> plans;
    enumerate_KL_pin_plans(K, L, ray_order, plans);
    for (const auto &P : plans) {
        if (board_col[P.x1] != 0 || !((P.t1_mask >> board_pt[P.x1]) & 1)) continue;
        if (!P.is_single && (board_col[P.x2] != 0 || !((P.t2_mask >> board_pt[P.x2]) & 1))) continue;
        bool ok = true;
        for (int s = 0; s < 64 && ok; s++) if (((P.forced_empty >> s) & 1) && board_col[s] >= 0) ok = false;
        if (!ok) continue;
        uint16_t cov = 0;
        for (int r = 0; r < P.n_rays && ok; r++) {
            const PinRay &R = P.rays[r];
            int st = 0; // 0=empty, 1=need_pinner, 2=done
            for (int i = 0; i < R.len && ok; i++) {
                int s = R.sqs[i], c = board_col[s], pt = board_pt[s];
                if (c < 0) continue;
                if (c == 0) {
                    if (!((R.w_al[i] >> pt) & 1)) { ok = false; break; }
                    cov |= R.w_cov[i][pt];
                } else {
                    if (!((R.b_al[i] >> pt) & 1)) { ok = false; break; }
                    cov |= R.b_block[i];
                }
                if (R.kind == 1) {
                    if (st == 0) { if (c == 1 && ((R.b_dan[i] >> pt) & 1)) ok = false; st = 2; }
                } else if (R.kind == 2) {
                    if (st == 0) { if (c == 0 && ((R.w_dan[i] >> pt) & 1)) ok = false; st = 2; }
                } else { // kind == 3
                    if (st == 0) {
                        if (c == 0) { if ((R.w_dan[i] >> pt) & 1) ok = false; st = 2; }
                        else { st = ((R.b_dan[i] >> pt) & 1) ? 1 : 2; }
                    } else if (st == 1) {
                        if (c == 0 && ((R.w_dan[i] >> pt) & 1)) st = 2;
                        else ok = false;
                    } else {
                        if (c == 1 && ((R.b_dan[i] >> pt) & 1)) ok = false;
                    }
                }
            }
            if (R.kind == 3 && R.true_end && st == 1) ok = false;
        }
        for (int oi = 0; oi < P.n_off && ok; oi++) {
            int s = P.off_sq[oi], c = board_col[s], pt = board_pt[s];
            if (c < 0) continue;
            if (c == 0) { if (!((P.off_wal[oi] >> pt) & 1)) ok = false; else cov |= P.off_wcov[oi][pt]; }
            else        { if (!((P.off_bal[oi] >> pt) & 1)) ok = false; else cov |= P.off_bblk[oi]; }
        }
        if (ok && cov == (uint16_t)((1 << P.n_esc) - 1)) return true;
    }
    return false;
}

// Brute-force exact cross-check including m = 1, 2, 3 (tests actual 3-state P -> D pin transitions!)
static void verify_bf_3piece(int K, int L, int ray_order) {
    vector<PinPlan> plans;
    enumerate_KL_pin_plans(K, L, ray_order, plans);
    uint64_t dp_r[4][31] = {};
    for (const auto &p : plans) {
        eval_pin_plan<0>(p, dp_r[0], 1);
        eval_pin_plan<1>(p, dp_r[1], 1);
        eval_pin_plan<2>(p, dp_r[2], 1);
        eval_pin_plan<3>(p, dp_r[3], 1);
    }
    mpz_class dp1 = crt_reconstruct((const uint64_t[4]){dp_r[0][1], dp_r[1][1], dp_r[2][1], dp_r[3][1]});
    mpz_class dp2 = crt_reconstruct((const uint64_t[4]){dp_r[0][2], dp_r[1][2], dp_r[2][2], dp_r[3][2]});
    mpz_class dp3 = crt_reconstruct((const uint64_t[4]){dp_r[0][3], dp_r[1][3], dp_r[2][3], dp_r[3][3]});

    // Brute-force ALL 0, 1, 2 free pieces across ALL plans!
    uint64_t bf1 = 0, bf2 = 0, bf3 = 0;
    for (const auto &P : plans) {
        // Flatten slots with ray ownership
        struct Slot { int sq, r, pos; uint8_t wal, bal; uint16_t wcov[5], bblk; };
        vector<Slot> sl;
        for (int r = 0; r < P.n_rays; r++) for (int i = 0; i < P.rays[r].len; i++) {
            Slot s{}; s.sq = P.rays[r].sqs[i]; s.r = r; s.pos = i;
            s.wal = P.rays[r].w_al[i]; s.bal = P.rays[r].b_al[i];
            memcpy(s.wcov, P.rays[r].w_cov[i], sizeof(s.wcov)); s.bblk = P.rays[r].b_block[i];
            sl.push_back(s);
        }
        for (int oi = 0; oi < P.n_off; oi++) {
            Slot s{}; s.sq = P.off_sq[oi]; s.r = -1; s.pos = -1;
            s.wal = P.off_wal[oi]; s.bal = P.off_bal[oi];
            memcpy(s.wcov, P.off_wcov[oi], sizeof(s.wcov)); s.bblk = P.off_bblk[oi];
            sl.push_back(s);
        }
        int nf = (int)sl.size();
        uint16_t full_cov = (uint16_t)((1 << P.n_esc) - 1);

        auto ray_ok = [&](int r, int p1, int c1, int t1, int p2, int c2, int t2) -> bool {
            const PinRay &R = P.rays[r];
            // Check ordered positions
            int st = 0;
            for (int i = 0; i < R.len; i++) {
                int c = -1, pt = -1;
                if (i == p1) { c = c1; pt = t1; }
                else if (i == p2) { c = c2; pt = t2; }
                if (c < 0) continue;
                if (R.kind == 1) { if (st == 0) { if (c == 1 && ((R.b_dan[i] >> pt) & 1)) return false; st = 2; } }
                else if (R.kind == 2) { if (st == 0) { if (c == 0 && ((R.w_dan[i] >> pt) & 1)) return false; st = 2; } }
                else {
                    if (st == 0) { if (c == 0) { if ((R.w_dan[i] >> pt) & 1) return false; st = 2; } else st = ((R.b_dan[i] >> pt) & 1) ? 1 : 2; }
                    else if (st == 1) { if (c == 0 && ((R.w_dan[i] >> pt) & 1)) st = 2; else return false; }
                    else { if (c == 1 && ((R.b_dan[i] >> pt) & 1)) return false; }
                }
            }
            if (R.kind == 3 && R.true_end && st == 1) return false;
            return true;
        };

        // 0 free pieces
        if (full_cov == 0) {
            if (P.w_fixed == 1) bf1 += P.w_mult;
            else bf2 += P.w_mult;
        }
        // 1 free piece
        for (int a = 0; a < nf; a++) {
            for (int c1 = 0; c1 < 2; c1++) {
                uint8_t al1 = (c1 == 0) ? sl[a].wal : sl[a].bal;
                for (int t1 = 0; t1 < 5; t1++) if ((al1 >> t1) & 1) {
                    if (sl[a].r >= 0 && !ray_ok(sl[a].r, sl[a].pos, c1, t1, -1, 0, 0)) continue;
                    uint16_t cov1 = (c1 == 0) ? sl[a].wcov[t1] : sl[a].bblk;
                    if (cov1 == full_cov) {
                        if (P.w_fixed == 1) bf2 += P.w_mult; else bf3 += P.w_mult;
                    }
                }
            }
        }
        // 2 free pieces (only needed for P.w_fixed == 1 -> m = 3!)
        if (P.w_fixed == 1) {
            for (int a = 0; a < nf; a++) for (int b = a + 1; b < nf; b++) {
                bool same_r = (sl[a].r >= 0 && sl[a].r == sl[b].r);
                for (int c1 = 0; c1 < 2; c1++) {
                    uint8_t al1 = (c1 == 0) ? sl[a].wal : sl[a].bal;
                    for (int t1 = 0; t1 < 5; t1++) if ((al1 >> t1) & 1) {
                        if (!same_r && sl[a].r >= 0 && !ray_ok(sl[a].r, sl[a].pos, c1, t1, -1, 0, 0)) continue;
                        uint16_t cov1 = (c1 == 0) ? sl[a].wcov[t1] : sl[a].bblk;
                        for (int c2 = 0; c2 < 2; c2++) {
                            uint8_t al2 = (c2 == 0) ? sl[b].wal : sl[b].bal;
                            for (int t2 = 0; t2 < 5; t2++) if ((al2 >> t2) & 1) {
                                uint16_t cov2 = cov1 | ((c2 == 0) ? sl[b].wcov[t2] : sl[b].bblk);
                                if (cov2 != full_cov) continue;
                                if (same_r) {
                                    if (!ray_ok(sl[a].r, sl[a].pos, c1, t1, sl[b].pos, c2, t2)) continue;
                                } else {
                                    if (sl[b].r >= 0 && !ray_ok(sl[b].r, sl[b].pos, c2, t2, -1, 0, 0)) continue;
                                }
                                bf3 += P.w_mult;
                            }
                        }
                    }
                }
            }
        }
    }
    cout << "BF-PIN (K=" << K << ",L=" << L << ",ord=" << ray_order << "): "
         << "m=1 " << dp1 << "/" << bf1
         << " | m=2 " << dp2 << "/" << bf2
         << " | m=3 " << dp3 << "/" << bf3 << "\n";
    assert(dp1 == mpz_class((unsigned long)bf1));
    assert(dp2 == mpz_class((unsigned long)bf2));
    assert(dp3 == mpz_class((unsigned long)bf3));
}

template<int PI>
static void run_pin_prime(int ray_order, uint64_t out[31]) {
    using M = Mod<PI>;
    memset(out, 0, 31 * sizeof(uint64_t));
    #pragma omp parallel
    {
        uint64_t local[31] = {};
        vector<PinPlan> plans; plans.reserve(512);
        #pragma omp for schedule(dynamic, 1)
        for (int idx = 0; idx < 32 * 64; idx++) {
            int K = sq((idx / 64) % 4, (idx / 64) / 4);
            int L = idx % 64;
            if (L == K || cheb(L, K) < 2) continue;
            enumerate_KL_pin_plans(K, L, ray_order, plans);
            for (const auto &p : plans) eval_pin_plan<PI>(p, local, 2);
        }
        #pragma omp critical
        for (int j = 0; j <= 30; j++) out[j] = M::add(out[j], local[j]);
    }
}

int main(int argc, char **argv) {
    init_tables();
    string mode = (argc > 1) ? argv[1] : "--verify-bf";

    if (mode == "--verify-bf") {
        for (int ord = 0; ord <= 1; ord++) {
            for (auto [K, L] : vector<pair<int,int>>{{0, 18}, {3, 27}, {27, 45}, {35, 10}})
                verify_bf_3piece(K, L, ord);
        }
        cout << "ALL 3-PIECE BRUTE-FORCE PIN-AUTOMATON CROSS-CHECKS PASSED 100%!\n";
        return 0;
    }

    if (mode == "--check-boards") {
        // Reads lines: K L n_pieces (sq col pt)*
        int ray_order = (argc > 2) ? atoi(argv[2]) : 0;
        int total = 0, failed = 0;
        int K, L, np;
        while (cin >> K >> L >> np) {
            int bcol[64], bpt[64];
            memset(bcol, -1, sizeof(bcol)); memset(bpt, -1, sizeof(bpt));
            for (int i = 0; i < np; i++) { int s, c, pt; cin >> s >> c >> pt; bcol[s] = c; bpt[s] = pt; }
            total++;
            if (!check_board_passes_pin(K, L, bcol, bpt, ray_order)) {
                failed++;
                cerr << "REJECTED BOARD #" << total << " K=" << K << " L=" << L << " np=" << np << "\n";
            }
        }
        cout << "BOARD SOUNDNESS CHECK (ord=" << ray_order << "): " << (total - failed) << "/" << total << " PASSED (" << failed << " failed)\n";
        return failed ? 1 : 0;
    }

    if (mode == "--run") {
        int ray_order = (argc > 2) ? atoi(argv[2]) : 0;
        double t0 = omp_get_wtime();
        uint64_t r[4][31] = {};
        run_pin_prime<0>(ray_order, r[0]);
        cerr << "1 prime (ord=" << ray_order << ") time=" << (omp_get_wtime() - t0) << "s\n";
        run_pin_prime<1>(ray_order, r[1]);
        run_pin_prime<2>(ray_order, r[2]);
        run_pin_prime<3>(ray_order, r[3]);
        cerr << "Total 4-prime time=" << (omp_get_wtime() - t0) << "s\n";
        for (int m = 1; m <= 30; m++) {
            uint64_t rm[4] = {r[0][m], r[1][m], r[2][m], r[3][m]};
            cout << (m + 2) << " " << crt_reconstruct(rm) << "\n";
        }
        return 0;
    }
    return 1;
}
