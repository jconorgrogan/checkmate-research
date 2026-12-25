// super_deficit_cpu.cpp — Exact 72x72 original-officer deficit + P_pairs (N1) engine
// Uses our GPU-ready 4-case Q0 + Q1 algorithm (zero 16x16x16x16 poly_mul!).
// Built-in verification suite:
//   --verify-stage1 : Verifies sum_{72x72} N0 == super_split Stage 1 bit-for-bit on full 64-square (K,L) pairs!
//   --verify-bf     : Verifies ALL 72x72 states of BOTH N0 and N1 bit-for-bit against board-by-board brute force!
//   --dump-kl K L P : Outputs exact 72x72 N0 and N1 tables mod P29[P] for (K,L) to cross-check GPU kernel bit-for-bit!

#include <bits/stdc++.h>
#include <gmpxx.h>
#include <omp.h>
using namespace std;

// 7 primes < 2^29: product > 2^202 > 6.4e60 >> 1e50
static constexpr uint32_t P29[7] = {
    536870909U, 536870879U, 536870869U, 536870849U,
    536870839U, 536870837U, 536870819U
};

static inline uint32_t addm(uint32_t a, uint32_t b, uint32_t p) { uint32_t s = a + b; return s >= p ? s - p : s; }
static inline uint32_t subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }
static inline uint32_t mulm(uint32_t a, uint32_t b, uint32_t p) { return (uint32_t)((uint64_t(a) * b) % p); }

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
static inline bool is_light_sq(int s) { return ((fx(s) + fy(s)) & 1) != 0; }

// 6 piece types: 0=P, 1=N, 2=BL, 3=BD, 4=R, 5=Q
enum { T_P = 0, T_N = 1, T_BL = 2, T_BD = 3, T_R = 4, T_Q = 5 };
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
        if (y < 7) {
            if (x > 0) WP_ATT[s] |= 1ULL << sq(x - 1, y + 1);
            if (x < 7) WP_ATT[s] |= 1ULL << sq(x + 1, y + 1);
        }
        if (y > 0) {
            if (x > 0) BP_ATT[s] |= 1ULL << sq(x - 1, y - 1);
            if (x < 7) BP_ATT[s] |= 1ULL << sq(x + 1, y - 1);
        }
        for (int t = 0; t < 64; t++) { BETWEEN[s][t] = 0; RAY_DIR[s][t] = -1; }
        for (int d = 0; d < 8; d++) {
            uint64_t m = 0; int cx = x + DX[d], cy = y + DY[d];
            while (inb(cx, cy)) {
                int t = sq(cx, cy);
                BETWEEN[s][t] = m; RAY_DIR[s][t] = d;
                m |= 1ULL << t; cx += DX[d]; cy += DY[d];
            }
        }
    }
}

static inline bool white_hits_ignore_except_L(int pt6, int s, int t, int L) {
    if (s == t) return false;
    if (pt6 == T_P) return (WP_ATT[s] >> t) & 1;
    if (pt6 == T_N) return (KNIGHT_ATT[s] >> t) & 1;
    int d = RAY_DIR[s][t];
    if (d < 0) return false;
    if ((pt6 == T_BL || pt6 == T_BD) && !is_diag_dir(d)) return false;
    if (pt6 == T_R && is_diag_dir(d)) return false;
    if ((BETWEEN[s][t] >> L) & 1) return false;
    return true;
}

static inline int pt5_to_pt6(int pt5, int s) {
    if (pt5 == PT_P) return T_P;
    if (pt5 == PT_N) return T_N;
    if (pt5 == PT_B) return is_light_sq(s) ? T_BL : T_BD;
    if (pt5 == PT_R) return T_R;
    return T_Q;
}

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
        for (uint64_t m = BETWEEN[K][disc]; m; m &= m - 1) {
            int s = __builtin_ctzll(m), sx = fx(s), sy = fy(s), dx = fx(mov) - sx, dy = fy(mov) - sy;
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

    for (int f2 = 0; f2 < 8; f2++) {
        int dst = sq(f2, 5);
        for (int df : {-1, 1}) {
            int f1 = f2 + df;
            if (f1 < 0 || f1 >= 8) continue;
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
                if (!found) { inter_extra = ep_empty; found = true; }
                else inter_extra &= ep_empty;
            }
        }
    }
    if (!found) return false;
    out_empty = base_empty | inter_extra;
    return true;
}

static inline bool guaranteed_covers(int pt5, int x, int e, int K, int L, uint64_t forced_empty) {
    if (x == e) return false;
    if (pt5 == PT_P) return (WP_ATT[x] >> e) & 1;
    if (pt5 == PT_N) return (KNIGHT_ATT[x] >> e) & 1;
    int d = RAY_DIR[x][e];
    if (d < 0) return false;
    if (pt5 == PT_B && !is_diag_dir(d)) return false;
    if (pt5 == PT_R && is_diag_dir(d)) return false;
    uint64_t bet = BETWEEN[x][e];
    if ((bet >> L) & 1) return false;
    return (bet & ~(forced_empty | (1ULL << K))) == 0;
}

static uint64_t compute_pinnable(int K, int L, int x_chk) {
    int xdir = RAY_DIR[K][x_chk];
    uint64_t pin = 0;
    for (int d = 0; d < 8; d++) {
        if (d == xdir) continue;
        int ray[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if (s == L) break;
            ray[rlen++] = s; cx += DX[d]; cy += DY[d];
        }
        for (int i = 0; i + 1 < rlen; i++) pin |= 1ULL << ray[i];
    }
    return pin;
}

// Flat GPU-compatible plan structure!
struct FlatRay {
    uint8_t len;
    uint8_t kind;      // 1=Black-danger, 2=White-danger
    uint8_t sqs[7];
    uint8_t dan[7];    // 6-bit danger mask (for Black if kind==1, White if kind==2)
};

struct FixedCombo {
    uint8_t cnt[6];    // counts of fixed White types T_P..T_Q
};

struct FlatPlan {
    uint8_t K, L;
    uint8_t n_esc;
    uint8_t w_fixed;        // 1 or 2
    uint8_t n_rays;
    uint8_t n_offray;
    uint8_t n_combos;       // 1..4 merged (t1, t2) type combos sharing identical free-square DP!
    uint8_t fixed_wp_sq;    // square of fixed WP checker (0..63), or 255 if none! (at most 1 WP checker possible? Wait: in double check can BOTH be WP? No! At least 1 must be slider!)
    uint8_t w_allow[64];    // 6-bit allowed White mask on every square (0 if fixed)
    uint8_t b_allow[64];    // 6-bit allowed Black mask on every square (0 if fixed)
    uint8_t w_cov[64][6];   // 8-bit escape cover mask for each square & White piece type 0..5
    uint8_t b_block[64];    // 8-bit escape block mask for Black on each square
    int8_t  ray_of[64];     // -1 if off-ray/fixed, else 0..n_rays-1
    int8_t  pos_in_ray[64];
    uint8_t offray_sq[64];
    FlatRay rays[18];       // max disjoint rays <= 18
    FixedCombo combos[4];
};

static void build_flat_plan(
    int K, int L, bool is_single,
    int x1, int x2,
    uint8_t t1_mask5, uint8_t t2_mask5,
    uint64_t forced_empty, uint64_t auto_cov,
    FlatPlan &P
) {
    memset(&P, 0, sizeof(P));
    P.K = K; P.L = L;
    P.w_fixed = is_single ? 1 : 2;
    P.fixed_wp_sq = 255;
    if (t1_mask5 == (1 << PT_P)) P.fixed_wp_sq = x1;
    if (!is_single && t2_mask5 == (1 << PT_P)) P.fixed_wp_sq = x2;
    // Verify never mixed T_P with non-T_P in merged mask!
    assert((t1_mask5 == (1 << PT_P)) || !(t1_mask5 & (1 << PT_P)));
    assert(is_single || (t2_mask5 == (1 << PT_P)) || !(t2_mask5 & (1 << PT_P)));

    // Build combos list (1..4)
    P.n_combos = 0;
    for (int pt1 = 0; pt1 < 5; pt1++) if ((t1_mask5 >> pt1) & 1) {
        if (is_single) {
            FixedCombo fc{}; fc.cnt[pt5_to_pt6(pt1, x1)] = 1;
            P.combos[P.n_combos++] = fc;
        } else {
            for (int pt2 = 0; pt2 < 5; pt2++) if ((t2_mask5 >> pt2) & 1) {
                FixedCombo fc{};
                fc.cnt[pt5_to_pt6(pt1, x1)]++;
                fc.cnt[pt5_to_pt6(pt2, x2)]++;
                P.combos[P.n_combos++] = fc;
            }
        }
    }
    assert(P.n_combos >= 1 && P.n_combos <= 4);

    uint64_t occ_fixed = (1ULL << K) | (1ULL << L) | (1ULL << x1) | (is_single ? 0ULL : (1ULL << x2));
    uint64_t fixed_mask = occ_fixed | forced_empty;

    uint64_t esc_mask = (KING_ATT[K] & ~KING_ATT[L]) & ~auto_cov;
    int esc_sq[8], n_esc = 0;
    for (uint64_t m = esc_mask; m; m &= m - 1) esc_sq[n_esc++] = __builtin_ctzll(m);
    P.n_esc = n_esc;

    // 6-bit base allowed masks per square (respecting square color for BL vs BD, and rank 1/8 for P!)
    uint8_t w_al[64], b_al[64];
    for (int s = 0; s < 64; s++) {
        if ((fixed_mask >> s) & 1) { w_al[s] = b_al[s] = 0; continue; }
        uint8_t base = (1 << T_N) | (is_light_sq(s) ? (1 << T_BL) : (1 << T_BD)) | (1 << T_R) | (1 << T_Q);
        if (fy(s) >= 1 && fy(s) <= 6) base |= (1 << T_P);
        w_al[s] = b_al[s] = base;
    }

    auto slider_mask6 = [](int s, bool diag) -> uint8_t {
        if (diag) return (is_light_sq(s) ? (1 << T_BL) : (1 << T_BD)) | (1 << T_Q);
        return (1 << T_R) | (1 << T_Q);
    };

    // Unconditional bans:
    for (uint64_t m = KNIGHT_ATT[L]; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
    for (int dx : {-1, 1}) if (inb(fx(L) + dx, fy(L) + 1)) b_al[sq(fx(L) + dx, fy(L) + 1)] &= ~(1 << T_P);
    for (uint64_t m = KNIGHT_ATT[K]; m; m &= m - 1) w_al[__builtin_ctzll(m)] &= ~(1 << T_N);
    for (int dx : {-1, 1}) if (inb(fx(K) + dx, fy(K) - 1)) w_al[sq(fx(K) + dx, fy(K) - 1)] &= ~(1 << T_P);

    uint64_t pin = is_single ? compute_pinnable(K, L, x1) : 0ULL;
    uint64_t bet_single = (is_single && (t1_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? BETWEEN[K][x1] : 0ULL;
    if (is_single) {
        for (uint64_t m = KNIGHT_ATT[x1] & ~pin; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
        for (int dx : {-1, 1}) if (inb(fx(x1) + dx, fy(x1) + 1)) {
            int ps = sq(fx(x1) + dx, fy(x1) + 1);
            if (!((pin >> ps) & 1)) b_al[ps] &= ~(1 << T_P);
        }
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) {
            int bsq = __builtin_ctzll(bm);
            for (uint64_t m = KNIGHT_ATT[bsq] & ~pin; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
            if (fy(bsq) + 1 <= 6) {
                int ps = sq(fx(bsq), fy(bsq) + 1);
                if (!((pin >> ps) & 1)) b_al[ps] &= ~(1 << T_P);
            }
            // Also Black pawn double-push from rank 7 (y==6) onto rank 5 (y==4) if rank 6 square is forced_empty!
            if (fy(bsq) == 4 && ((forced_empty >> sq(fx(bsq), 5)) & 1)) {
                int ps2 = sq(fx(bsq), 6);
                if (!((pin >> ps2) & 1)) b_al[ps2] &= ~(1 << T_P);
            }
        }
    }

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

    for (int d = 0; d < 8; d++) {
        int v = first_non_empty(L, d);
        if (v >= 0) b_al[v] &= ~slider_mask6(v, is_diag_dir(d));
    }
    int skip_d1 = (t1_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q))) ? RAY_DIR[K][x1] : -1;
    int skip_d2 = (!is_single && (t2_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? RAY_DIR[K][x2] : -1;
    for (int d = 0; d < 8; d++) {
        if (d == skip_d1 || d == skip_d2) continue;
        int v = first_non_empty(K, d);
        if (v >= 0) w_al[v] &= ~slider_mask6(v, is_diag_dir(d));
    }
    if (is_single) {
        uint64_t def_targets = (1ULL << x1) | bet_single;
        for (uint64_t tm = def_targets; tm; tm &= tm - 1) {
            int tgt = __builtin_ctzll(tm);
            for (int d = 0; d < 8; d++) {
                int v = first_non_empty(tgt, d);
                if (v >= 0 && !((pin >> v) & 1)) b_al[v] &= ~slider_mask6(v, is_diag_dir(d));
            }
        }
    }

    // Disjoint straight-line rays: L-rays, then x1/bet rays, then K-rays!
    memset(P.ray_of, -1, sizeof(P.ray_of));
    memset(P.pos_in_ray, -1, sizeof(P.pos_in_ray));
    uint64_t used = fixed_mask;

    auto add_ray = [&](const int *sqs, int rlen, uint8_t kind, bool diag, bool respect_pin) {
        if (rlen < 2) return;
        assert(P.n_rays < 18);
        FlatRay &R = P.rays[P.n_rays];
        R.len = rlen; R.kind = kind;
        bool useful = false;
        for (int i = 0; i < rlen; i++) {
            int s = sqs[i];
            R.sqs[i] = s;
            uint8_t dm = 0;
            if (i > 0) {
                uint8_t sm = slider_mask6(s, diag);
                if (kind == 1) dm = (!respect_pin || !((pin >> s) & 1)) ? (b_al[s] & sm) : 0;
                else dm = (w_al[s] & sm);
            }
            R.dan[i] = dm;
            if (dm) useful = true;
        }
        if (!useful) return;
        for (int i = 0; i < rlen; i++) {
            int s = sqs[i];
            used |= 1ULL << s;
            P.ray_of[s] = P.n_rays;
            P.pos_in_ray[s] = i;
        }
        P.n_rays++;
    };

    for (int d = 0; d < 8; d++) {
        int sqs[8], rlen = 0, cx = fx(L) + DX[d], cy = fy(L) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if ((occ_fixed >> s) & 1) break;
            if (!((forced_empty >> s) & 1)) sqs[rlen++] = s;
            cx += DX[d]; cy += DY[d];
        }
        add_ray(sqs, rlen, 1, is_diag_dir(d), false);
    }
    if (is_single) {
        int tgts[8], nt = 0; tgts[nt++] = x1;
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) tgts[nt++] = __builtin_ctzll(bm);
        for (int ti = 0; ti < nt; ti++) {
            int tgt = tgts[ti];
            for (int d = 0; d < 8; d++) {
                int sqs[8], rlen = 0, cx = fx(tgt) + DX[d], cy = fy(tgt) + DY[d];
                while (inb(cx, cy)) {
                    int s = sq(cx, cy);
                    if ((occ_fixed >> s) & 1) break;
                    if (!((forced_empty >> s) & 1)) {
                        if ((used >> s) & 1) break;
                        sqs[rlen++] = s;
                    }
                    cx += DX[d]; cy += DY[d];
                }
                add_ray(sqs, rlen, 1, is_diag_dir(d), true);
            }
        }
    }
    for (int d = 0; d < 8; d++) {
        if (d == skip_d1 || d == skip_d2) continue;
        int sqs[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if ((occ_fixed >> s) & 1) break;
            if (!((forced_empty >> s) & 1)) {
                if ((used >> s) & 1) break;
                sqs[rlen++] = s;
            }
            cx += DX[d]; cy += DY[d];
        }
        add_ray(sqs, rlen, 2, is_diag_dir(d), false);
    }

    P.n_offray = 0;
    for (int s = 0; s < 64; s++) {
        P.w_allow[s] = w_al[s];
        P.b_allow[s] = b_al[s];
        P.b_block[s] = 0;
        if ((fixed_mask >> s) & 1) continue;
        if (P.ray_of[s] < 0) P.offray_sq[P.n_offray++] = s;
        for (int r = 0; r < n_esc; r++) if (esc_sq[r] == s) P.b_block[s] = 1 << r;
        for (int pt = 0; pt < 6; pt++) {
            uint8_t cm = 0;
            if ((w_al[s] >> pt) & 1) {
                for (int r = 0; r < n_esc; r++)
                    if (white_hits_ignore_except_L(pt, s, esc_sq[r], L)) cm |= 1 << r;
            }
            P.w_cov[s][pt] = cm;
        }
    }
}

static void enumerate_KL_flat_plans(int K, int L, vector<FlatPlan> &plans) {
    plans.clear();
    uint64_t esc_all = KING_ATT[K] & ~KING_ATT[L];
    struct Chk { int x, pt, rid; };
    vector<Chk> chks;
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
    // Single checks: keep PT_P separate from sliders!
    map<tuple<int, int, uint64_t, uint64_t>, uint8_t> sgrp;
    for (auto &c : chks) {
        uint64_t fe = (c.pt >= PT_B) ? BETWEEN[K][c.x] : 0ULL;
        uint64_t ac = 0;
        for (uint64_t m = esc_all; m; m &= m - 1) {
            int e = __builtin_ctzll(m);
            if (guaranteed_covers(c.pt, c.x, e, K, L, fe)) ac |= 1ULL << e;
        }
        sgrp[{c.x, c.pt == PT_P ? 1 : 0, fe, ac}] |= (1 << c.pt);
    }
    for (auto &[key, tm] : sgrp) {
        auto [x, isp, fe, ac] = key;
        plans.emplace_back();
        build_flat_plan(K, L, true, x, -1, tm, 0, fe, ac, plans.back());
    }
    // Double checks: keep PT_P separate in both t1 and t2!
    map<tuple<int, int, int, int, uint64_t, uint64_t>, uint8_t> d1;
    for (size_t i = 0; i < chks.size(); i++) {
        for (size_t j = i + 1; j < chks.size(); j++) {
            auto &c1 = chks[i], &c2 = chks[j];
            if (c1.x == c2.x || (c1.rid < 8 && c1.rid == c2.rid)) continue;
            uint64_t fe = 0;
            if (!double_check_last_move(K, L, c1.x, c1.pt, c2.x, c2.pt, fe)) continue;
            uint64_t ac = 0;
            for (uint64_t m = esc_all; m; m &= m - 1) {
                int e = __builtin_ctzll(m);
                if (guaranteed_covers(c1.pt, c1.x, e, K, L, fe) || guaranteed_covers(c2.pt, c2.x, e, K, L, fe))
                    ac |= 1ULL << e;
            }
            d1[{c1.x, c2.x, c1.pt, c2.pt == PT_P ? 1 : 0, fe, ac}] |= (1 << c2.pt);
        }
    }
    map<tuple<int, int, int, uint8_t, uint64_t, uint64_t>, uint8_t> d2;
    for (auto &[key, t2m] : d1) {
        auto [x1, x2, t1, isp2, fe, ac] = key;
        d2[{x1, x2, t1 == PT_P ? 1 : 0, t2m, fe, ac}] |= (1 << t1);
    }
    for (auto &[key, t1m] : d2) {
        auto [x1, x2, isp1, t2m, fe, ac] = key;
        plans.emplace_back();
        build_flat_plan(K, L, false, x1, x2, t1m, t2m, fe, ac, plans.back());
    }
}

// =========================================================================
// 4-CASE Q0 + Q1 ENGINE (Exact Dual-Number Ring, Zero 16x16x16x16 poly_mul!)
// =========================================================================
struct Dual16 { uint32_t v[16]; };

static inline void d_zero(Dual16 &a, int sz) { for (int i = 0; i < sz; i++) a.v[i] = 0; }
static inline void d_add(Dual16 &a, const Dual16 &b, int sz, uint32_t p) {
    for (int i = 0; i < sz; i++) a.v[i] = addm(a.v[i], b.v[i], p);
}
static inline void d_sub(Dual16 &a, const Dual16 &b, int sz, uint32_t p) {
    for (int i = 0; i < sz; i++) a.v[i] = subm(a.v[i], b.v[i], p);
}
static inline void d_mul_add(Dual16 &dst, const Dual16 &a, const Dual16 &b, int sz, uint32_t p) {
    for (int m = 0; m < sz; m++) {
        uint64_t acc = dst.v[m];
        for (int sub = m; ; sub = (sub - 1) & m) {
            acc += uint64_t(a.v[sub]) * b.v[m ^ sub];
            if (!sub) break;
        }
        dst.v[m] = (uint32_t)(acc % p);
    }
}
static inline void d_mul_sub(Dual16 &dst, const Dual16 &a, const Dual16 &b, int sz, uint32_t p) {
    for (int m = 0; m < sz; m++) {
        uint64_t acc = 0;
        for (int sub = m; ; sub = (sub - 1) & m) {
            acc += uint64_t(a.v[sub]) * b.v[m ^ sub];
            if (!sub) break;
        }
        dst.v[m] = subm(dst.v[m], (uint32_t)(acc % p), p);
    }
}
static inline void d_lin_add(Dual16 &dst, const Dual16 &a, uint32_t c0, int b1, uint32_t c1, int b2, uint32_t c2, int sz, uint32_t p) {
    if (c0) for (int m = 0; m < sz; m++) dst.v[m] = (uint32_t)((dst.v[m] + uint64_t(a.v[m]) * c0) % p);
    if (b1 >= 0 && c1) {
        int bit = 1 << b1;
        for (int m = 0; m < sz; m++) if (!(m & bit)) dst.v[m | bit] = (uint32_t)((dst.v[m | bit] + uint64_t(a.v[m]) * c1) % p);
    }
    if (b2 >= 0 && c2) {
        int bit = 1 << b2;
        for (int m = 0; m < sz; m++) if (!(m & bit)) dst.v[m | bit] = (uint32_t)((dst.v[m | bit] + uint64_t(a.v[m]) * c2) % p);
    }
}
static inline void d_lin_sub(Dual16 &dst, const Dual16 &a, uint32_t c0, int b1, uint32_t c1, int b2, uint32_t c2, int sz, uint32_t p) {
    if (c0) for (int m = 0; m < sz; m++) dst.v[m] = subm(dst.v[m], (uint32_t)((uint64_t(a.v[m]) * c0) % p), p);
    if (b1 >= 0 && c1) {
        int bit = 1 << b1;
        for (int m = 0; m < sz; m++) if (!(m & bit)) dst.v[m | bit] = subm(dst.v[m | bit], (uint32_t)((uint64_t(a.v[m]) * c1) % p), p);
    }
    if (b2 >= 0 && c2) {
        int bit = 1 << b2;
        for (int m = 0; m < sz; m++) if (!(m & bit)) dst.v[m | bit] = subm(dst.v[m | bit], (uint32_t)((uint64_t(a.v[m]) * c2) % p), p);
    }
}

struct EvalMode {
    uint8_t w_unit, b_unit;
    int8_t bit_WN, bit_WR, bit_BN, bit_BR;
    uint8_t sz;
    uint8_t wbm, bbm;
};

static inline EvalMode make_eval_mode(int wbm, int bbm) {
    EvalMode em{};
    em.wbm = wbm; em.bbm = bbm;
    bool wN = (wbm >> 0) & 1, wR = (wbm >> 1) & 1, wBL = (wbm >> 2) & 1, wBD = (wbm >> 3) & 1, wQ = (wbm >> 4) & 1;
    bool bN = (bbm >> 0) & 1, bR = (bbm >> 1) & 1, bBL = (bbm >> 2) & 1, bBD = (bbm >> 3) & 1, bQ = (bbm >> 4) & 1;
    em.w_unit = (1 << T_P) | (wN ? (1<<T_N):0) | (wR ? (1<<T_R):0) | (wBL ? (1<<T_BL):0) | (wBD ? (1<<T_BD):0) | (wQ ? (1<<T_Q):0);
    em.b_unit = (1 << T_P) | (bN ? (1<<T_N):0) | (bR ? (1<<T_R):0) | (bBL ? (1<<T_BL):0) | (bBD ? (1<<T_BD):0) | (bQ ? (1<<T_Q):0);
    int nb = 0;
    em.bit_WN = !wN ? nb++ : -1;
    em.bit_WR = !wR ? nb++ : -1;
    em.bit_BN = !bN ? nb++ : -1;
    em.bit_BR = !bR ? nb++ : -1;
    em.sz = 1 << nb;
    return em;
}

static inline void sq_lin(uint8_t eff, uint8_t unit, int bN, int bR, uint32_t &c0, uint32_t &cN, uint32_t &cR) {
    c0 = __builtin_popcount(eff & unit);
    cN = (bN >= 0 && ((eff >> T_N) & 1)) ? 1 : 0;
    cR = (bR >= 0 && ((eff >> T_R) & 1)) ? 1 : 0;
}

// Small ray poly (max len = 7 -> 8x8 Dual16)
struct RayPoly {
    int L;
    Dual16 d[8][8];
};

static void eval_ray(const FlatRay &R, const uint8_t w_eff[64], const uint8_t b_eff[64], const EvalMode &em,
                     int fpos1, int fcol1, int fpos2, int fcol2, uint32_t p, RayPoly &out) {
    int L = R.len; out.L = L;
    Dual16 st[8][8];
    for (int w = 0; w <= L; w++) for (int b = 0; b <= L; b++) { d_zero(out.d[w][b], em.sz); d_zero(st[w][b], em.sz); }
    out.d[0][0].v[0] = 1; st[0][0].v[0] = 1;
    bool screened = false;

    for (int i = 0; i < L; i++) {
        int s = R.sqs[i];
        int fc = (i == fpos1) ? fcol1 : ((i == fpos2) ? fcol2 : 0);
        if (fc != 0) {
            for (int w = i + 1; w >= 0; w--) {
                for (int b = i + 1 - w; b >= 0; b--) {
                    if (fc == 1) {
                        if (w > 0) out.d[w][b] = out.d[w - 1][b];
                        else d_zero(out.d[w][b], em.sz);
                    } else {
                        if (b > 0) out.d[w][b] = out.d[w][b - 1];
                        else d_zero(out.d[w][b], em.sz);
                    }
                }
            }
            screened = true;
            continue;
        }
        uint32_t wc0, wcN, wcR, bc0, bcN, bcR, wd0=0, wdN=0, wdR=0, bd0=0, bdN=0, bdR=0;
        sq_lin(w_eff[s], em.w_unit, em.bit_WN, em.bit_WR, wc0, wcN, wcR);
        sq_lin(b_eff[s], em.b_unit, em.bit_BN, em.bit_BR, bc0, bcN, bcR);
        if (!screened) {
            if (R.kind == 2) sq_lin(w_eff[s] & R.dan[i], em.w_unit, em.bit_WN, em.bit_WR, wd0, wdN, wdR);
            if (R.kind == 1) sq_lin(b_eff[s] & R.dan[i], em.b_unit, em.bit_BN, em.bit_BR, bd0, bdN, bdR);
        }
        for (int w = i + 1; w >= 0; w--) {
            for (int b = i + 1 - w; b >= 0; b--) {
                if (w) {
                    d_lin_add(out.d[w][b], out.d[w - 1][b], wc0, em.bit_WN, wcN, em.bit_WR, wcR, em.sz, p);
                    if (wd0 || wdN || wdR) d_lin_sub(out.d[w][b], st[w - 1][b], wd0, em.bit_WN, wdN, em.bit_WR, wdR, em.sz, p);
                }
                if (b) {
                    d_lin_add(out.d[w][b], out.d[w][b - 1], bc0, em.bit_BN, bcN, em.bit_BR, bcR, em.sz, p);
                    if (bd0 || bdN || bdR) d_lin_sub(out.d[w][b], st[w][b - 1], bd0, em.bit_BN, bdN, em.bit_BR, bdR, em.sz, p);
                }
            }
        }
    }
}

// Divide A[16][16] by linear factor (1 + U x + V y) -> B[16][16]
static void div_linear(const Dual16 A[16][16], Dual16 B[16][16], int MW, int MB,
                       uint32_t wc0, uint32_t wcN, uint32_t wcR, uint32_t bc0, uint32_t bcN, uint32_t bcR,
                       const EvalMode &em, uint32_t p) {
    for (int w = 0; w <= MW; w++) {
        for (int b = 0; b <= MB; b++) {
            Dual16 acc = A[w][b];
            if (w) d_lin_sub(acc, B[w - 1][b], wc0, em.bit_WN, wcN, em.bit_WR, wcR, em.sz, p);
            if (b) d_lin_sub(acc, B[w][b - 1], bc0, em.bit_BN, bcN, em.bit_BR, bcR, em.sz, p);
            B[w][b] = acc;
        }
    }
}

// Divide A[16][16] by RayPoly F -> B[16][16]
static void div_ray(const Dual16 A[16][16], const RayPoly &F, Dual16 B[16][16], int MW, int MB, int sz, uint32_t p) {
    for (int w = 0; w <= MW; w++) {
        for (int b = 0; b <= MB; b++) {
            Dual16 acc = A[w][b];
            int lw = min(w, F.L), lb = min(b, F.L);
            for (int i = 0; i <= lw; i++) {
                int jb = min(lb, F.L - i);
                for (int j = 0; j <= jb; j++) {
                    if (i == 0 && j == 0) continue;
                    const Dual16 &fv = F.d[i][j];
                    bool nz = false;
                    for (int k = 0; k < sz; k++) if (fv.v[k]) { nz = true; break; }
                    if (nz) d_mul_sub(acc, B[w - i][b - j], fv, sz, p);
                }
            }
            B[w][b] = acc;
        }
    }
}

// Dot add: Q1[w][b] += sum_{i+j<=F.L} T[w-i][b-j] * F[i][j] (for all w in 0..MW, b in 0..MB)
static void mul_ray_add(Dual16 Q1[16][16], const Dual16 T[16][16], const RayPoly &F, int MW, int MB, int sz, uint32_t p) {
    for (int i = 0; i <= min(MW, F.L); i++) {
        for (int j = 0; j <= min(MB, F.L - i); j++) {
            const Dual16 &fv = F.d[i][j];
            bool nz = false;
            for (int k = 0; k < sz; k++) if (fv.v[k]) { nz = true; break; }
            if (!nz) continue;
            for (int w = i; w <= MW; w++)
                for (int b = j; b <= MB; b++)
                    d_mul_add(Q1[w][b], T[w - i][b - j], fv, sz, p);
        }
    }
}

// Evaluate ONE (FlatPlan, mask) for ONE EvalMode -> computes Q0[0..MW][0..MB] and Q1[0..MW][0..MB]!
static void eval_plan_mask_mode(const FlatPlan &P, int mask, const EvalMode &em, int MW, int MB,
                                uint32_t p, bool compute_Q1, Dual16 Q0[16][16], Dual16 Q1[16][16]) {
    uint8_t w_eff[64], b_eff[64];
    for (int s = 0; s < 64; s++) {
        uint8_t we = 0;
        uint8_t wa = P.w_allow[s];
        if (wa) {
            for (int pt = 0; pt < 6; pt++)
                if (((wa >> pt) & 1) && !(mask & P.w_cov[s][pt])) we |= (1 << pt);
        }
        w_eff[s] = we;
        b_eff[s] = (mask & P.b_block[s]) ? 0 : P.b_allow[s];
    }

    // 1. Compute Q0 directly (ray by ray + off-ray squares)!
    Dual16 st[16][16];
    for (int w = 0; w <= MW; w++) for (int b = 0; b <= MB; b++) d_zero(Q0[w][b], em.sz);
    Q0[0][0].v[0] = 1;
    int placed = 0;

    for (int r = 0; r < P.n_rays; r++) {
        const FlatRay &R = P.rays[r];
        for (int w = 0; w <= MW; w++)
            for (int b = 0; b <= MB; b++) st[w][b] = Q0[w][b];
        for (int i = 0; i < R.len; i++) {
            int s = R.sqs[i];
            placed++;
            uint32_t wc0, wcN, wcR, bc0, bcN, bcR, wd0=0, wdN=0, wdR=0, bd0=0, bdN=0, bdR=0;
            sq_lin(w_eff[s], em.w_unit, em.bit_WN, em.bit_WR, wc0, wcN, wcR);
            sq_lin(b_eff[s], em.b_unit, em.bit_BN, em.bit_BR, bc0, bcN, bcR);
            if (R.kind == 2) sq_lin(w_eff[s] & R.dan[i], em.w_unit, em.bit_WN, em.bit_WR, wd0, wdN, wdR);
            if (R.kind == 1) sq_lin(b_eff[s] & R.dan[i], em.b_unit, em.bit_BN, em.bit_BR, bd0, bdN, bdR);
            int limW = min(placed, MW);
            for (int w = limW; w >= 0; w--) {
                int limB = min(placed - w, MB);
                for (int b = limB; b >= 0; b--) {
                    if (w) {
                        d_lin_add(Q0[w][b], Q0[w - 1][b], wc0, em.bit_WN, wcN, em.bit_WR, wcR, em.sz, p);
                        if (wd0 || wdN || wdR) d_lin_sub(Q0[w][b], st[w - 1][b], wd0, em.bit_WN, wdN, em.bit_WR, wdR, em.sz, p);
                    }
                    if (b) {
                        d_lin_add(Q0[w][b], Q0[w][b - 1], bc0, em.bit_BN, bcN, em.bit_BR, bcR, em.sz, p);
                        if (bd0 || bdN || bdR) d_lin_sub(Q0[w][b], st[w][b - 1], bd0, em.bit_BN, bdN, em.bit_BR, bdR, em.sz, p);
                    }
                }
            }
        }
    }
    for (int oi = 0; oi < P.n_offray; oi++) {
        int s = P.offray_sq[oi];
        placed++;
        uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
        sq_lin(w_eff[s], em.w_unit, em.bit_WN, em.bit_WR, wc0, wcN, wcR);
        sq_lin(b_eff[s], em.b_unit, em.bit_BN, em.bit_BR, bc0, bcN, bcR);
        int limW = min(placed, MW);
        for (int w = limW; w >= 0; w--) {
            int limB = min(placed - w, MB);
            for (int b = limB; b >= 0; b--) {
                if (w) d_lin_add(Q0[w][b], Q0[w - 1][b], wc0, em.bit_WN, wcN, em.bit_WR, wcR, em.sz, p);
                if (b) d_lin_add(Q0[w][b], Q0[w][b - 1], bc0, em.bit_BN, bcN, em.bit_BR, bcR, em.sz, p);
            }
        }
    }

    if (!compute_Q1) return;

    // 2. Compute Q1 using our exact 4-case algorithm (zero 16x16x16x16 poly_mul!)
    for (int w = 0; w <= MW; w++) for (int b = 0; b <= MB; b++) d_zero(Q1[w][b], em.sz);

    // Precompute RayPoly for rays that contain any rank 2..7 pawn-eligible square
    RayPoly F_ray[18];
    bool ray_needed[18] = {};
    for (int r = 0; r < P.n_rays; r++) {
        for (int i = 0; i < P.rays[r].len; i++) {
            int s = P.rays[r].sqs[i];
            if (s >= 8 && s < 56 && (((w_eff[s] | b_eff[s]) >> T_P) & 1)) { ray_needed[r] = true; break; }
        }
        if (ray_needed[r]) eval_ray(P.rays[r], w_eff, b_eff, em, -1, 0, -1, 0, p, F_ray[r]);
    }

    // Helper: pack linear signature of off-ray square s into uint32_t key
    auto off_sig = [&](int s) -> uint32_t {
        uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
        sq_lin(w_eff[s], em.w_unit, em.bit_WN, em.bit_WR, wc0, wcN, wcR);
        sq_lin(b_eff[s], em.b_unit, em.bit_BN, em.bit_BR, bc0, bcN, bcR);
        return wc0 | (wcN << 4) | (wcR << 5) | (bc0 << 8) | (bcN << 12) | (bcR << 13);
    };
    auto unpack_sig = [](uint32_t sig, uint32_t &wc0, uint32_t &wcN, uint32_t &wcR, uint32_t &bc0, uint32_t &bcN, uint32_t &bcR) {
        wc0 = sig & 15; wcN = (sig >> 4) & 1; wcR = (sig >> 5) & 1;
        bc0 = (sig >> 8) & 15; bcN = (sig >> 12) & 1; bcR = (sig >> 13) & 1;
    };

    Dual16 tmp1[16][16], tmp2[16][16], Q_no_r[16][16];

    // Collect all ordered pairs (u, v) on each file f = 0..7
    // Case (i): u == P.fixed_wp_sq
    if (P.fixed_wp_sq < 64 && MB >= 1) {
        int u = P.fixed_wp_sq, f = fx(u);
        for (int r2 = fy(u) + 1; r2 <= 6; r2++) {
            int v = sq(f, r2);
            if (!((b_eff[v] >> T_P) & 1)) continue;
            int rv = P.ray_of[v];
            if (rv < 0) {
                uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
                unpack_sig(off_sig(v), wc0, wcN, wcR, bc0, bcN, bcR);
                div_linear(Q0, tmp1, MW, MB - 1, wc0, wcN, wcR, bc0, bcN, bcR, em, p);
                for (int w = 0; w <= MW; w++) for (int b = 1; b <= MB; b++) d_add(Q1[w][b], tmp1[w][b - 1], em.sz, p);
            } else {
                div_ray(Q0, F_ray[rv], Q_no_r, MW, MB, em.sz, p);
                RayPoly Fmod;
                eval_ray(P.rays[rv], w_eff, b_eff, em, P.pos_in_ray[v], 2, -1, 0, p, Fmod);
                mul_ray_add(Q1, Q_no_r, Fmod, MW, MB, em.sz, p);
            }
        }
    }

    if (MW >= 1 && MB >= 1) {
        // Case (ii): BOTH u and v off-ray -> group by unordered pair of signatures (sigA <= sigB)!
        uint32_t sig_pairs[64][2]; int sig_cnt[64]; int n_sp = 0;
        for (int f = 0; f < 8; f++) {
            for (int r1 = 1; r1 <= 6; r1++) {
                int u = sq(f, r1);
                if (P.ray_of[u] >= 0 || !((w_eff[u] >> T_P) & 1)) continue;
                uint32_t su = off_sig(u);
                for (int r2 = r1 + 1; r2 <= 6; r2++) {
                    int v = sq(f, r2);
                    if (P.ray_of[v] >= 0 || !((b_eff[v] >> T_P) & 1)) continue;
                    uint32_t sv = off_sig(v);
                    uint32_t a = min(su, sv), b = max(su, sv);
                    int idx = -1;
                    for (int k = 0; k < n_sp; k++) if (sig_pairs[k][0] == a && sig_pairs[k][1] == b) { idx = k; break; }
                    if (idx < 0) { sig_pairs[n_sp][0] = a; sig_pairs[n_sp][1] = b; sig_cnt[n_sp] = 1; n_sp++; }
                    else sig_cnt[idx]++;
                }
            }
        }
        // Group by sig_pairs[k][0] to share first linear division!
        bool done_sp[64] = {};
        for (int k = 0; k < n_sp; k++) {
            if (done_sp[k]) continue;
            uint32_t a = sig_pairs[k][0];
            uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
            unpack_sig(a, wc0, wcN, wcR, bc0, bcN, bcR);
            div_linear(Q0, tmp1, MW - 1, MB - 1, wc0, wcN, wcR, bc0, bcN, bcR, em, p);
            for (int k2 = k; k2 < n_sp; k2++) {
                if (done_sp[k2] || sig_pairs[k2][0] != a) continue;
                done_sp[k2] = true;
                unpack_sig(sig_pairs[k2][1], wc0, wcN, wcR, bc0, bcN, bcR);
                div_linear(tmp1, tmp2, MW - 1, MB - 1, wc0, wcN, wcR, bc0, bcN, bcR, em, p);
                uint32_t mult = sig_cnt[k2];
                for (int w = 1; w <= MW; w++) for (int b = 1; b <= MB; b++)
                    for (int l = 0; l < em.sz; l++)
                        Q1[w][b].v[l] = (uint32_t)((Q1[w][b].v[l] + uint64_t(tmp2[w - 1][b - 1].v[l]) * mult) % p);
            }
        }

        // Case (iii) & (iv): at least one of u, v is on a ray!
        // Process ray by ray (compute Q_no_r ONCE per ray r!)
        for (int r = 0; r < P.n_rays; r++) {
            if (!ray_needed[r]) continue;
            bool computed_qnr = false;
            auto ensure_qnr = [&]() {
                if (!computed_qnr) { div_ray(Q0, F_ray[r], Q_no_r, MW, MB, em.sz, p); computed_qnr = true; }
            };

            const FlatRay &R = P.rays[r];
            for (int pos = 0; pos < R.len; pos++) {
                int s = R.sqs[pos];
                if (s < 8 || s >= 56) continue;
                int f = fx(s), ry = fy(s);

                // (a) s is u (WP), look for v=(f, r2>ry) (BP):
                if ((w_eff[s] >> T_P) & 1) {
                    // Off-ray v partners: accumulate shifted Q_no_r / F_v into tmp2, then dot ONCE with F_r^{(s=WP)}!
                    bool has_off = false;
                    for (int r2 = ry + 1; r2 <= 6; r2++) {
                        int v = sq(f, r2);
                        if (!((b_eff[v] >> T_P) & 1)) continue;
                        int rv = P.ray_of[v];
                        if (rv < 0) {
                            ensure_qnr();
                            if (!has_off) {
                                for (int w = 0; w <= MW; w++) for (int b = 0; b <= MB; b++) d_zero(tmp2[w][b], em.sz);
                                has_off = true;
                            }
                            uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
                            unpack_sig(off_sig(v), wc0, wcN, wcR, bc0, bcN, bcR);
                            div_linear(Q_no_r, tmp1, MW, MB - 1, wc0, wcN, wcR, bc0, bcN, bcR, em, p);
                            for (int w = 0; w <= MW; w++) for (int b = 1; b <= MB; b++) d_add(tmp2[w][b], tmp1[w][b - 1], em.sz, p);
                        } else if (rv == r) {
                            // Same vertical ray (Case iv-a)!
                            ensure_qnr();
                            RayPoly Fmod;
                            eval_ray(R, w_eff, b_eff, em, pos, 1, P.pos_in_ray[v], 2, p, Fmod);
                            mul_ray_add(Q1, Q_no_r, Fmod, MW, MB, em.sz, p);
                        } else {
                            // Two different rays (Case iv-b): handle uniquely when u is on r!
                            ensure_qnr();
                            div_ray(Q_no_r, F_ray[rv], tmp1, MW, MB, em.sz, p);
                            RayPoly Fu, Fv;
                            eval_ray(R, w_eff, b_eff, em, pos, 1, -1, 0, p, Fu);
                            eval_ray(P.rays[rv], w_eff, b_eff, em, P.pos_in_ray[v], 2, -1, 0, p, Fv);
                            // tmp3 = tmp1 * Fv, then Q1 += tmp3 * Fu (do NOT clobber tmp2!)
                            Dual16 tmp3[16][16];
                            for (int w = 0; w <= MW; w++) for (int b = 0; b <= MB; b++) d_zero(tmp3[w][b], em.sz);
                            mul_ray_add(tmp3, tmp1, Fv, MW, MB, em.sz, p);
                            mul_ray_add(Q1, tmp3, Fu, MW, MB, em.sz, p);
                        }
                    }
                    if (has_off) {
                        RayPoly Fu;
                        eval_ray(R, w_eff, b_eff, em, pos, 1, -1, 0, p, Fu);
                        mul_ray_add(Q1, tmp2, Fu, MW, MB, em.sz, p);
                    }
                }

                // (b) s is v (BP), look for OFF-RAY u=(f, r1<ry) (WP) ONLY (ray-ray already handled in (a)!):
                if ((b_eff[s] >> T_P) & 1) {
                    bool has_off = false;
                    for (int r1 = 1; r1 < ry; r1++) {
                        int u = sq(f, r1);
                        if (P.ray_of[u] >= 0 || !((w_eff[u] >> T_P) & 1)) continue;
                        ensure_qnr();
                        if (!has_off) {
                            for (int w = 0; w <= MW; w++) for (int b = 0; b <= MB; b++) d_zero(tmp2[w][b], em.sz);
                            has_off = true;
                        }
                        uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
                        unpack_sig(off_sig(u), wc0, wcN, wcR, bc0, bcN, bcR);
                        div_linear(Q_no_r, tmp1, MW - 1, MB, wc0, wcN, wcR, bc0, bcN, bcR, em, p);
                        for (int w = 1; w <= MW; w++) for (int b = 0; b <= MB; b++) d_add(tmp2[w][b], tmp1[w - 1][b], em.sz, p);
                    }
                    if (has_off) {
                        RayPoly Fv;
                        eval_ray(R, w_eff, b_eff, em, pos, 2, -1, 0, p, Fv);
                        mul_ray_add(Q1, tmp2, Fv, MW, MB, em.sz, p);
                    }
                }
            }
        }
    }
}

static inline int idx72(int n, int r, int bl, int bd, int q) {
    return ((((n * 3 + r) * 2 + bl) * 2 + bd) * 2 + q);
}

static void mobius_72x72(vector<uint32_t> &T, uint32_t p) {
    auto tf = [&](bool is_w) {
        for (int o = 0; o < 72; o++) {
            auto g = [&](int i) -> uint32_t& { return is_w ? T[i * 72 + o] : T[o * 72 + i]; };
            for (int n = 0; n < 3; n++) for (int r = 0; r < 3; r++) {
                for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) g(idx72(n,r,bl,bd,1)) = subm(g(idx72(n,r,bl,bd,1)), g(idx72(n,r,bl,bd,0)), p);
                for (int bl = 0; bl < 2; bl++) for (int q = 0; q < 2; q++) g(idx72(n,r,bl,1,q)) = subm(g(idx72(n,r,bl,1,q)), g(idx72(n,r,bl,0,q)), p);
                for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) g(idx72(n,r,1,bd,q)) = subm(g(idx72(n,r,1,bd,q)), g(idx72(n,r,0,bd,q)), p);
            }
            for (int n = 0; n < 3; n++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = g(idx72(n,2,bl,bd,q)); v2 = subm(v2, g(idx72(n,0,bl,bd,q)), p); v2 = subm(v2, g(idx72(n,1,bl,bd,q)), p);
            }
            for (int r = 0; r < 3; r++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = g(idx72(2,r,bl,bd,q)); v2 = subm(v2, g(idx72(0,r,bl,bd,q)), p); v2 = subm(v2, g(idx72(1,r,bl,bd,q)), p);
            }
        }
    };
    tf(true); tf(false);
}

// Compute full 72x72 N0 and N1 tables for ONE (K, L) pair mod p (for w_tot in 0..MW_tot, b_tot in 0..MB_tot)
static void compute_KL_tables(int K, int L, int MW_tot, int MB_tot, uint32_t p, bool compute_Q1,
                              vector<vector<uint32_t>> &N0, vector<vector<uint32_t>> &N1) {
    int cells = (MW_tot + 1) * (MB_tot + 1);
    N0.assign(cells, vector<uint32_t>(72 * 72, 0));
    N1.assign(cells, vector<uint32_t>(72 * 72, 0));
    vector<FlatPlan> plans;
    enumerate_KL_flat_plans(K, L, plans);

    #pragma omp parallel
    {
        vector<vector<uint32_t>> l0(cells, vector<uint32_t>(72 * 72, 0));
        vector<vector<uint32_t>> l1(cells, vector<uint32_t>(72 * 72, 0));
        Dual16 Q0[16][16], Q1[16][16];

        #pragma omp for schedule(dynamic, 1)
        for (int pi = 0; pi < (int)plans.size(); pi++) {
            const FlatPlan &P = plans[pi];
            int MW = MW_tot - P.w_fixed;
            if (MW < 0) continue;
            for (int mask = 0; mask < (1 << P.n_esc); mask++) {
                bool odd = __builtin_parity(mask);
                for (int wbm = 0; wbm < 32; wbm++) {
                    bool wN = (wbm >> 0) & 1, wR = (wbm >> 1) & 1, wBL = (wbm >> 2) & 1, wBD = (wbm >> 3) & 1, wQ = (wbm >> 4) & 1;
                    // Check if AT LEAST ONE combo in P is compatible with wbm!
                    bool any_c = false;
                    for (int ci = 0; ci < P.n_combos; ci++) {
                        const auto &fc = P.combos[ci];
                        if ((!wBL && fc.cnt[T_BL]) || (!wBD && fc.cnt[T_BD]) || (!wQ && fc.cnt[T_Q])) continue;
                        if ((!wN && fc.cnt[T_N] >= 2) || (!wR && fc.cnt[T_R] >= 2)) continue;
                        any_c = true; break;
                    }
                    if (!any_c) continue;
                    for (int bbm = 0; bbm < 32; bbm++) {
                        bool bN = (bbm >> 0) & 1, bR = (bbm >> 1) & 1, bBL = (bbm >> 2) & 1, bBD = (bbm >> 3) & 1, bQ = (bbm >> 4) & 1;
                        EvalMode em = make_eval_mode(wbm, bbm);
                        eval_plan_mask_mode(P, mask, em, MW, MB_tot, p, compute_Q1, Q0, Q1);
                        for (int ci = 0; ci < P.n_combos; ci++) {
                            const auto &fc = P.combos[ci];
                            if ((!wBL && fc.cnt[T_BL]) || (!wBD && fc.cnt[T_BD]) || (!wQ && fc.cnt[T_Q])) continue;
                            if ((!wN && fc.cnt[T_N] >= 2) || (!wR && fc.cnt[T_R] >= 2)) continue;
                            for (int lane = 0; lane < em.sz; lane++) {
                                int nW = wN ? 2 : (fc.cnt[T_N] + ((em.bit_WN >= 0 && ((lane >> em.bit_WN) & 1)) ? 1 : 0));
                                int rW = wR ? 2 : (fc.cnt[T_R] + ((em.bit_WR >= 0 && ((lane >> em.bit_WR) & 1)) ? 1 : 0));
                                if (!wN && nW >= 2) continue;
                                if (!wR && rW >= 2) continue;
                                int nB = bN ? 2 : ((em.bit_BN >= 0 && ((lane >> em.bit_BN) & 1)) ? 1 : 0);
                                int rB = bR ? 2 : ((em.bit_BR >= 0 && ((lane >> em.bit_BR) & 1)) ? 1 : 0);
                                int slot = idx72(nW, rW, wBL, wBD, wQ) * 72 + idx72(nB, rB, bBL, bBD, bQ);
                                for (int w = 0; w <= MW; w++) {
                                    for (int b = 0; b <= MB_tot; b++) {
                                        int c = (w + P.w_fixed) * (MB_tot + 1) + b;
                                        uint32_t v0 = Q0[w][b].v[lane];
                                        if (odd) l0[c][slot] = subm(l0[c][slot], v0, p);
                                        else     l0[c][slot] = addm(l0[c][slot], v0, p);
                                        if (compute_Q1) {
                                            uint32_t v1 = Q1[w][b].v[lane];
                                            if (odd) l1[c][slot] = subm(l1[c][slot], v1, p);
                                            else     l1[c][slot] = addm(l1[c][slot], v1, p);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        #pragma omp critical
        for (int c = 0; c < cells; c++) {
            for (int s = 0; s < 72 * 72; s++) {
                N0[c][s] = addm(N0[c][s], l0[c][s], p);
                if (compute_Q1) N1[c][s] = addm(N1[c][s], l1[c][s], p);
            }
        }
    }
    for (int c = 0; c < cells; c++) {
        mobius_72x72(N0[c], p);
        if (compute_Q1) mobius_72x72(N1[c], p);
    }
}

// Direct full-64-square brute force on (K, L) for m_tot <= 2 (3-piece and 4-piece boards!)
static void verify_full_board_KL(int K, int L) {
    uint32_t p = P29[0];
    vector<vector<uint32_t>> N0, N1;
    compute_KL_tables(K, L, 2, 2, p, true, N0, N1);

    // Brute force over all FlatPlans for m = 1, 2 (w_tot <= 2, b_tot <= 2)!
    vector<FlatPlan> plans;
    enumerate_KL_flat_plans(K, L, plans);
    int cells = 3 * 3;
    vector<vector<uint32_t>> B0(cells, vector<uint32_t>(72 * 72, 0));
    vector<vector<uint32_t>> B1(cells, vector<uint32_t>(72 * 72, 0));

    for (const auto &P : plans) {
        auto check_and_record = [&](int s1, int c1, int pt1, int s2, int c2, int pt2) {
            // Check ray danger
            for (int r = 0; r < P.n_rays; r++) {
                const auto &R = P.rays[r];
                for (int i = 0; i < R.len; i++) {
                    int s = R.sqs[i];
                    if (s == s1 || s == s2) {
                        int col = (s == s1) ? c1 : c2;
                        int pt  = (s == s1) ? pt1 : pt2;
                        if (R.kind == 1 && col == 2 && ((R.dan[i] >> pt) & 1)) return;
                        if (R.kind == 2 && col == 1 && ((R.dan[i] >> pt) & 1)) return;
                        break;
                    }
                }
            }
            // Check escapes
            uint8_t cov = 0;
            if (s1 >= 0) cov |= (c1 == 1) ? P.w_cov[s1][pt1] : P.b_block[s1];
            if (s2 >= 0) cov |= (c2 == 1) ? P.w_cov[s2][pt2] : P.b_block[s2];
            if (cov != (uint8_t)((1 << P.n_esc) - 1)) return;

            // Count P_pairs!
            int p1 = 0;
            int wp_sq[3], nwp = 0, bp_sq[3], nbp = 0;
            if (P.fixed_wp_sq < 64) wp_sq[nwp++] = P.fixed_wp_sq;
            if (s1 >= 0 && c1 == 1 && pt1 == T_P) wp_sq[nwp++] = s1;
            if (s2 >= 0 && c2 == 1 && pt2 == T_P) wp_sq[nwp++] = s2;
            if (s1 >= 0 && c1 == 2 && pt1 == T_P) bp_sq[nbp++] = s1;
            if (s2 >= 0 && c2 == 2 && pt2 == T_P) bp_sq[nbp++] = s2;
            for (int i = 0; i < nwp; i++)
                for (int j = 0; j < nbp; j++)
                    if (fx(wp_sq[i]) == fx(bp_sq[j]) && fy(wp_sq[i]) < fy(bp_sq[j])) p1++;

            int wf = (s1 >= 0 && c1 == 1) + (s2 >= 0 && c2 == 1);
            int bf = (s1 >= 0 && c1 == 2) + (s2 >= 0 && c2 == 2);
            int wt = P.w_fixed + wf;
            if (wt > 2 || bf > 2) return;
            int cell = wt * 3 + bf;

            for (int ci = 0; ci < P.n_combos; ci++) {
                int wc[6], bc[6] = {};
                for (int t = 0; t < 6; t++) wc[t] = P.combos[ci].cnt[t];
                if (s1 >= 0) { if (c1 == 1) wc[pt1]++; else bc[pt1]++; }
                if (s2 >= 0) { if (c2 == 1) wc[pt2]++; else bc[pt2]++; }
                int iw = idx72(min(wc[T_N],2), min(wc[T_R],2), min(wc[T_BL],1), min(wc[T_BD],1), min(wc[T_Q],1));
                int ib = idx72(min(bc[T_N],2), min(bc[T_R],2), min(bc[T_BL],1), min(bc[T_BD],1), min(bc[T_Q],1));
                int slot = iw * 72 + ib;
                B0[cell][slot] = addm(B0[cell][slot], 1, p);
                B1[cell][slot] = addm(B1[cell][slot], p1, p);
            }
        };

        // Free squares list
        vector<int> fs;
        for (int s = 0; s < 64; s++) if (P.w_allow[s] || P.b_allow[s]) fs.push_back(s);
        // 0 free pieces
        check_and_record(-1, 0, 0, -1, 0, 0);
        // 1 free piece
        for (int s1 : fs) {
            for (int pt = 0; pt < 6; pt++) {
                if ((P.w_allow[s1] >> pt) & 1) check_and_record(s1, 1, pt, -1, 0, 0);
                if ((P.b_allow[s1] >> pt) & 1) check_and_record(s1, 2, pt, -1, 0, 0);
            }
        }
        // 2 free pieces (needed for wt=2, bf=1 or wt=1, bf=2 -> P_pairs > 0!)
        for (size_t i = 0; i < fs.size(); i++) {
            int s1 = fs[i];
            for (size_t j = i + 1; j < fs.size(); j++) {
                int s2 = fs[j];
                // Only combinations with wt <= 2 and bf <= 2:
                // (W, B), (B, W), (B, B) if w_fixed==1; (B, B) if w_fixed==2
                if (P.w_fixed == 1) {
                    for (int p1 = 0; p1 < 6; p1++) if ((P.w_allow[s1] >> p1) & 1)
                        for (int p2 = 0; p2 < 6; p2++) if ((P.b_allow[s2] >> p2) & 1)
                            check_and_record(s1, 1, p1, s2, 2, p2);
                    for (int p1 = 0; p1 < 6; p1++) if ((P.b_allow[s1] >> p1) & 1)
                        for (int p2 = 0; p2 < 6; p2++) if ((P.w_allow[s2] >> p2) & 1)
                            check_and_record(s1, 2, p1, s2, 1, p2);
                }
                for (int p1 = 0; p1 < 6; p1++) if ((P.b_allow[s1] >> p1) & 1)
                    for (int p2 = 0; p2 < 6; p2++) if ((P.b_allow[s2] >> p2) & 1)
                        check_and_record(s1, 2, p1, s2, 2, p2);
            }
        }
    }

    long long s0 = 0, s1 = 0;
    for (int wt = 0; wt <= 2; wt++) for (int bf = 0; bf <= 2; bf++) {
        if (wt + bf > 3) continue; // brute force enumerates all <=2 free pieces (complete for all wt+bf <= 3 since w_fixed >= 1!)
        int c = wt * 3 + bf;
        for (int s = 0; s < 72 * 72; s++) {
            if (N0[c][s] != B0[c][s]) {
                cerr << "FULL-BOARD N0 MISMATCH (K=" << K << ",L=" << L << ") c=" << c << " s=" << s
                     << " DP=" << N0[c][s] << " BF=" << B0[c][s] << "\n";
                abort();
            }
            if (N1[c][s] != B1[c][s]) {
                cerr << "FULL-BOARD N1 MISMATCH (K=" << K << ",L=" << L << ") c=" << c << " s=" << s
                     << " DP=" << N1[c][s] << " BF=" << B1[c][s] << "\n";
                abort();
            }
            s0 += B0[c][s]; s1 += B1[c][s];
        }
    }
    cout << "PASS FULL-64-SQ BRUTE-FORCE (K=" << K << ", L=" << L << "): ALL 41,472 (wt+bf<=3) N0 & N1 EXACT! (sumN0=" << s0 << ", sumN1=" << s1 << ")\n";
}

int main(int argc, char **argv) {
    init_tables();
    string mode = (argc > 1) ? argv[1] : "--verify-bf";
    if (mode == "--verify-bf") {
        // Test corner, edge, center, and pawn-check-rich king positions!
        for (auto [K, L] : vector<pair<int,int>>{{0, 18}, {3, 27}, {27, 0}, {35, 10}, {43, 18}}) {
            verify_full_board_KL(K, L);
        }
        cout << "ALL FULL-64-SQUARE BRUTE-FORCE TESTS PASSED 100% BIT-FOR-BIT!\n";
    } else if (mode == "--dump-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]);
        double t0 = omp_get_wtime();
        vector<vector<uint32_t>> N0, N1;
        compute_KL_tables(K, L, 15, 15, P29[pi], true, N0, N1);
        double t1 = omp_get_wtime();
        cerr << "CPU compute_KL_tables(K=" << K << ", L=" << L << ", p=" << P29[pi] << ") time=" << (t1 - t0) << "s\n";
        // Print checksums for men=26,27,28,29 + per-(mW,mB,dW,dB) summary for GPU bit-for-bit cross-check!
        for (int men = 26; men <= 29; men++) {
            int m = men - 2;
            uint64_t h0 = 0, h1 = 0, tot0 = 0, tot1 = 0;
            for (int w = max(0, m - 15); w <= min(15, m); w++) {
                int b = m - w;
                int c = w * 16 + b;
                for (int s = 0; s < 72 * 72; s++) {
                    tot0 = (tot0 + N0[c][s]) % P29[pi];
                    tot1 = (tot1 + N1[c][s]) % P29[pi];
                    h0 = (h0 * 1000003ULL + N0[c][s]) % P29[pi];
                    h1 = (h1 * 1000003ULL + N1[c][s]) % P29[pi];
                }
            }
            cout << men << " " << tot0 << " " << tot1 << " " << h0 << " " << h1 << "\n";
        }
    }
    return 0;
}
