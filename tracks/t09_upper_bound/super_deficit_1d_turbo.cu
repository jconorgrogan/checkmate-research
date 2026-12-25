// super_deficit_1d_turbo.cu — Ultra-Fast Zero-Spill Warp-Cooperative CUDA Engine
// Exact 72x72 Original-Officer Deficit + P_pairs (N1) in 1D Total-Men Poly Ring (men = 26, 27, 28)!
//
// Algorithmic & GPU optimizations (100% mathematically identical to super_deficit_1d_gpu.cu):
//   1. Target men = {26, 27, 28} (m_tot = 24, 25, 26; M_max = 26 - w_fixed <= 25).
//   2. Triangular pruning in Q0: skip m < min_m - remaining_squares (dead coefficients!).
//   3. Zero local-memory stack frame: all per-subset Q1 pair metadata built once on thread 0 in __shared__!
//   4. Case (iii) ray-offray signature grouping: 1 d_div_linear per distinct off-ray signature per ray!
//   5. Case (iv-b) unordered {r < rv} ray pairs + tiny F_prod = F_r^(p1) * F_rv^(p2) convolution
//      (eliminates d_mul_ray_full_1d completely, eliminates sm_T2 array completely, halves {r,rv} divisions!).
//   6. Single-warp blocks (blockDim=32, 162 blocks in Y): only 3 shared arrays (Q0, ST, T1) -> ~11 KB smem/block
//      -> 5 blocks/SM on Turing sm_75 (high latency hiding, zero DRAM spill!).

#include <cuda_runtime.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cmath>
#include <vector>
#include <map>
#include <tuple>
#include <string>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <chrono>

using namespace std;

#define CUDA_CHECK(call) do { \
    cudaError_t err = (call); \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error at %s:%d: %s\n", __FILE__, __LINE__, cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

static constexpr uint32_t P29[7] = {
    536870909U, 536870879U, 536870869U, 536870849U,
    536870839U, 536870837U, 536870819U
};
static constexpr uint32_t C29[7] = {3, 33, 43, 63, 73, 75, 93};

static constexpr int MAX_M = 26; // indices 0..25 (m_tot <= 26 -> m_free <= 25 for w_fixed >= 1!)
static constexpr int N_OUT = 3;  // men 26, 27, 28 (m_tot = 24, 25, 26), or m_tot = 1, 2, 3 in verify-bf

// =========================================================================
// HOST BOARD & PLAN ENUMERATION (EXACT MATCH WITH super_deficit_1d_gpu.cu)
// =========================================================================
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

struct FlatRay {
    uint8_t len;
    uint8_t kind;
    uint8_t sqs[7];
    uint8_t dan[7];
};

struct FixedCombo {
    uint8_t cnt[6];
};

struct alignas(4) FlatPlan {
    uint8_t K, L;
    uint8_t n_esc;
    uint8_t w_fixed;
    uint8_t n_rays;
    uint8_t n_offray;
    uint8_t n_combos;
    uint8_t fixed_wp_sq;
    uint8_t n_free;
    uint8_t _pad[3];
    uint8_t w_allow[64];
    uint8_t b_allow[64];
    uint8_t w_cov[64][6];
    uint8_t b_block[64];
    int8_t  ray_of[64];
    int8_t  pos_in_ray[64];
    uint8_t offray_sq[64];
    FlatRay rays[18];
    FixedCombo combos[4];
};
static_assert(sizeof(FlatPlan) % 4 == 0, "FlatPlan must be 4-byte aligned");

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
    assert((t1_mask5 == (1 << PT_P)) || !(t1_mask5 & (1 << PT_P)));
    assert(is_single || (t2_mask5 == (1 << PT_P)) || !(t2_mask5 & (1 << PT_P)));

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
    P.n_free = 0;
    for (int s = 0; s < 64; s++) {
        P.w_allow[s] = w_al[s];
        P.b_allow[s] = b_al[s];
        P.b_block[s] = 0;
        if ((fixed_mask >> s) & 1) continue;
        P.n_free++;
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

struct LaneInfo {
    uint8_t wbm, bbm;
    uint8_t w_unit, b_unit;
    int8_t  bit_WN, bit_WR, bit_BN, bit_BR;
    uint8_t sz;
    uint8_t lane;
    uint8_t grp_base;
    uint8_t ib_slot;
};

static LaneInfo h_LANES[5184];
__constant__ LaneInfo d_LANES[5184];

static inline int idx72_h(int n, int r, int bl, int bd, int q) {
    return ((((n * 3 + r) * 2 + bl) * 2 + bd) * 2 + q);
}

static void init_lanes() {
    int out = 0;
    for (int nr_mask = 0; nr_mask < 16; nr_mask++) {
        int wN = (nr_mask >> 0) & 1, wR = (nr_mask >> 1) & 1;
        int bN = (nr_mask >> 2) & 1, bR = (nr_mask >> 3) & 1;
        int nb = (!wN) + (!wR) + (!bN) + (!bR);
        int sz = 1 << nb;
        int b_idx = 0;
        int8_t bit_WN = !wN ? b_idx++ : -1;
        int8_t bit_WR = !wR ? b_idx++ : -1;
        int8_t bit_BN = !bN ? b_idx++ : -1;
        int8_t bit_BR = !bR ? b_idx++ : -1;
        for (int w3 = 0; w3 < 8; w3++) {
            int wBL = (w3 >> 0) & 1, wBD = (w3 >> 1) & 1, wQ = (w3 >> 2) & 1;
            int wbm = wN | (wR << 1) | (wBL << 2) | (wBD << 3) | (wQ << 4);
            uint8_t w_u = (1<<T_P)|(wN?(1<<T_N):0)|(wR?(1<<T_R):0)|(wBL?(1<<T_BL):0)|(wBD?(1<<T_BD):0)|(wQ?(1<<T_Q):0);
            for (int b3 = 0; b3 < 8; b3++) {
                int bBL = (b3 >> 0) & 1, bBD = (b3 >> 1) & 1, bQ = (b3 >> 2) & 1;
                int bbm = bN | (bR << 1) | (bBL << 2) | (bBD << 3) | (bQ << 4);
                uint8_t b_u = (1<<T_P)|(bN?(1<<T_N):0)|(bR?(1<<T_R):0)|(bBL?(1<<T_BL):0)|(bBD?(1<<T_BD):0)|(bQ?(1<<T_Q):0);
                int gbase = out & 31;
                assert((gbase & (sz - 1)) == 0);
                for (int lane = 0; lane < sz; lane++) {
                    int nB = bN ? 2 : ((bit_BN >= 0 && ((lane >> bit_BN) & 1)) ? 1 : 0);
                    int rB = bR ? 2 : ((bit_BR >= 0 && ((lane >> bit_BR) & 1)) ? 1 : 0);
                    h_LANES[out++] = {
                        (uint8_t)wbm, (uint8_t)bbm, w_u, b_u,
                        bit_WN, bit_WR, bit_BN, bit_BR,
                        (uint8_t)sz, (uint8_t)lane, (uint8_t)gbase,
                        (uint8_t)idx72_h(nB, rB, bBL, bBD, bQ)
                    };
                }
            }
        }
        assert((out & 31) == 0);
    }
    assert(out == 5184);
}

struct SubsetTask {
    uint32_t plan_idx;
    uint8_t  mask;
};

// =========================================================================
// DEVICE PRIMITIVES
// =========================================================================
__device__ __forceinline__ uint32_t red32(uint32_t t, uint32_t p, uint32_t c) {
    t = (t & 0x1fffffffU) + (t >> 29) * c;
    if (t >= p) t -= p;
    return t;
}
__device__ __forceinline__ uint32_t red64_small(uint64_t t, uint32_t p, uint32_t c) {
    uint32_t r = (uint32_t)(t & 0x1fffffffULL) + (uint32_t)(t >> 29) * c;
    if (r >= p) r -= p;
    return r;
}
__device__ __forceinline__ uint32_t red64(uint64_t t, uint32_t p, uint32_t c) {
    t = (t & 0x1fffffffULL) + (t >> 29) * c;
    t = (t & 0x1fffffffULL) + (t >> 29) * c;
    uint32_t r = (uint32_t)t;
    if (r >= p) r -= p;
    if (r >= p) r -= p;
    return r;
}
__device__ __forceinline__ uint32_t d_addm(uint32_t a, uint32_t b, uint32_t p) {
    uint32_t s = a + b; return s >= p ? s - p : s;
}
__device__ __forceinline__ uint32_t d_subm(uint32_t a, uint32_t b, uint32_t p) {
    return a >= b ? a - b : a + p - b;
}

__device__ __forceinline__ uint32_t warp_lin_add_wb(
    uint32_t dst, uint32_t prev,
    uint32_t c0, uint32_t cWN, uint32_t cWR, uint32_t cBN, uint32_t cBR,
    const LaneInfo &li, uint32_t p, uint32_t c
) {
    uint64_t acc = (uint64_t)dst + (uint64_t)prev * c0;
    if (li.bit_WN >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_WN);
        if (cWN && (li.lane & (1 << li.bit_WN))) acc += v;
    }
    if (li.bit_WR >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_WR);
        if (cWR && (li.lane & (1 << li.bit_WR))) acc += v;
    }
    if (li.bit_BN >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_BN);
        if (cBN && (li.lane & (1 << li.bit_BN))) acc += v;
    }
    if (li.bit_BR >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_BR);
        if (cBR && (li.lane & (1 << li.bit_BR))) acc += v;
    }
    return red64_small(acc, p, c);
}

__device__ __forceinline__ uint32_t warp_lin_sub_wb(
    uint32_t dst, uint32_t prev,
    uint32_t c0, uint32_t cWN, uint32_t cWR, uint32_t cBN, uint32_t cBR,
    const LaneInfo &li, uint32_t p, uint32_t c
) {
    uint64_t sub_v = (uint64_t)prev * c0;
    if (li.bit_WN >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_WN);
        if (cWN && (li.lane & (1 << li.bit_WN))) sub_v += v;
    }
    if (li.bit_WR >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_WR);
        if (cWR && (li.lane & (1 << li.bit_WR))) sub_v += v;
    }
    if (li.bit_BN >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_BN);
        if (cBN && (li.lane & (1 << li.bit_BN))) sub_v += v;
    }
    if (li.bit_BR >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_BR);
        if (cBR && (li.lane & (1 << li.bit_BR))) sub_v += v;
    }
    return d_subm(dst, red64_small(sub_v, p, c), p);
}

__device__ __forceinline__ uint32_t warp_lin_sub_1c(
    uint32_t dst, uint32_t a,
    uint32_t c0, int8_t b1, uint32_t c1, int8_t b2, uint32_t c2,
    uint8_t lane, uint32_t p, uint32_t c
) {
    uint32_t sub_v = a * c0;
    if (b1 >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, a, 1 << b1);
        if (c1 && (lane & (1 << b1))) sub_v += v;
    }
    if (b2 >= 0) {
        uint32_t v = __shfl_xor_sync(0xffffffffU, a, 1 << b2);
        if (c2 && (lane & (1 << b2))) sub_v += v;
    }
    return d_subm(dst, red32(sub_v, p, c), p);
}

__device__ __forceinline__ uint32_t warp_dual_mul(
    uint32_t a, uint32_t b, uint8_t lane, uint8_t grp_base, uint8_t sz, uint32_t p, uint32_t c
) {
    if (sz == 1) return red64(uint64_t(a) * b, p, c);
    uint64_t acc = 0;
    for (int s = 0; s < (int)sz; s++) {
        uint32_t av = __shfl_sync(0xffffffffU, a, grp_base + s);
        uint32_t bv = __shfl_sync(0xffffffffU, b, grp_base + (lane ^ s));
        if ((s & lane) == s) acc += uint64_t(av) * bv;
    }
    return red64(acc, p, c);
}

__device__ __forceinline__ void d_sq_lin_wb(
    uint8_t we, uint8_t be, const LaneInfo &li,
    uint32_t &c0, uint32_t &cWN, uint32_t &cWR, uint32_t &cBN, uint32_t &cBR
) {
    c0 = __popc(we & li.w_unit) + __popc(be & li.b_unit);
    cWN = (li.bit_WN >= 0 && ((we >> T_N) & 1)) ? 1U : 0U;
    cWR = (li.bit_WR >= 0 && ((we >> T_R) & 1)) ? 1U : 0U;
    cBN = (li.bit_BN >= 0 && ((be >> T_N) & 1)) ? 1U : 0U;
    cBR = (li.bit_BR >= 0 && ((be >> T_R) & 1)) ? 1U : 0U;
}

__device__ __forceinline__ void d_sq_lin_1c(uint8_t eff, uint8_t unit, int8_t bN, int8_t bR,
                                            uint32_t &c0, uint32_t &cN, uint32_t &cR) {
    c0 = __popc(eff & unit);
    cN = (bN >= 0 && ((eff >> T_N) & 1)) ? 1U : 0U;
    cR = (bR >= 0 && ((eff >> T_R) & 1)) ? 1U : 0U;
}

__device__ __forceinline__ int idx72_d(int n, int r, int bl, int bd, int q) {
    return ((((n * 3 + r) * 2 + bl) * 2 + bd) * 2 + q);
}

// 1D ray polynomial F[0..7] into shared memory stride-32 buffer (ZERO local stack!)
__device__ static void d_eval_ray_1d_sm(
    const FlatRay &R, const uint8_t w_eff[64], const uint8_t b_eff[64], const LaneInfo &li,
    int fpos1, int fpos2, int lx, uint32_t p, uint32_t c, uint32_t *out, uint32_t *st
) {
    int L = R.len;
    for (int m = 0; m <= L; m++) { out[m * 32 + lx] = 0; st[m * 32 + lx] = 0; }
    if (li.lane == 0) { out[0 * 32 + lx] = 1; st[0 * 32 + lx] = 1; }
    bool screened = false;

    for (int i = 0; i < L; i++) {
        int s = R.sqs[i];
        if (i == fpos1 || i == fpos2) {
            for (int m = i + 1; m >= 1; m--) out[m * 32 + lx] = out[(m - 1) * 32 + lx];
            out[0 * 32 + lx] = 0;
            screened = true;
            continue;
        }
        uint32_t c0, cWN, cWR, cBN, cBR;
        d_sq_lin_wb(w_eff[s], b_eff[s], li, c0, cWN, cWR, cBN, cBR);
        uint32_t d0 = 0, dN = 0, dR = 0;
        if (!screened && i > 0) {
            if (R.kind == 2) d_sq_lin_1c(w_eff[s] & R.dan[i], li.w_unit, li.bit_WN, li.bit_WR, d0, dN, dR);
            else             d_sq_lin_1c(b_eff[s] & R.dan[i], li.b_unit, li.bit_BN, li.bit_BR, d0, dN, dR);
        }
        for (int m = i + 1; m >= 1; m--) {
            uint32_t cur = warp_lin_add_wb(out[m * 32 + lx], out[(m - 1) * 32 + lx], c0, cWN, cWR, cBN, cBR, li, p, c);
            if (!screened && i > 0) {
                if (R.kind == 2) cur = warp_lin_sub_1c(cur, st[(m - 1) * 32 + lx], d0, li.bit_WN, dN, li.bit_WR, dR, li.lane, p, c);
                else             cur = warp_lin_sub_1c(cur, st[(m - 1) * 32 + lx], d0, li.bit_BN, dN, li.bit_BR, dR, li.lane, p, c);
            }
            out[m * 32 + lx] = cur;
        }
    }
}

__device__ static void d_div_linear_1d(
    const uint32_t *A, uint32_t *B, int M, int lx,
    uint32_t c0, uint32_t cWN, uint32_t cWR, uint32_t cBN, uint32_t cBR,
    const LaneInfo &li, uint32_t p, uint32_t c
) {
    uint32_t prev = A[0 * 32 + lx];
    B[0 * 32 + lx] = prev;
    for (int m = 1; m <= M; m++) {
        uint32_t cur = warp_lin_sub_wb(A[m * 32 + lx], prev, c0, cWN, cWR, cBN, cBR, li, p, c);
        B[m * 32 + lx] = cur;
        prev = cur;
    }
}

__device__ static void d_div_ray_1d(
    const uint32_t *A, const uint32_t *F, int FL, uint32_t *B, int M, int lx,
    const LaneInfo &li, uint32_t p, uint32_t c
) {
    for (int m = 0; m <= M; m++) {
        uint32_t acc = A[m * 32 + lx];
        int lim = (m < FL) ? m : FL;
        for (int i = 1; i <= lim; i++) {
            uint32_t prod = warp_dual_mul(B[(m - i) * 32 + lx], F[i * 32 + lx], li.lane, li.grp_base, li.sz, p, c);
            acc = d_subm(acc, prod, p);
        }
        B[m * 32 + lx] = acc;
    }
}

// Multiply T * F ONLY at target indices m = (m_base + oi) - w_fixed, with optional shift (+0 or +1)!
__device__ static void d_mul_poly_add_targets(
    uint32_t q1_out[N_OUT], const uint32_t *T, int T_max, const uint32_t *F, int FL, int shift,
    int m_base, int w_fixed, int lx, const LaneInfo &li, uint32_t p, uint32_t c
) {
    for (int oi = 0; oi < N_OUT; oi++) {
        int m = (m_base + oi) - w_fixed - shift;
        if (m < 0) continue;
        int i_lo = (m - T_max > 0) ? (m - T_max) : 0;
        int i_hi = (m < FL) ? m : FL;
        uint32_t acc = q1_out[oi];
        for (int i = i_lo; i <= i_hi; i++) {
            uint32_t prod = warp_dual_mul(T[(m - i) * 32 + lx], F[i * 32 + lx], li.lane, li.grp_base, li.sz, p, c);
            acc = d_addm(acc, prod, p);
        }
        q1_out[oi] = acc;
    }
}

// =========================================================================
// MAIN TURBO 1D KERNEL:
// Grid: (num_tasks, 162) | Block: 32 threads (1 warp) -> 162 * 32 = 5,184 threads!
// Shared memory: FlatPlan (~1.2 KB) + Q0, ST, T1 (3 * 26 * 32 * 4 = 9.98 KB)
//                + F1[8], F2[8], F3[8], Fprod[15] (39 * 32 * 4 = 4.99 KB)
//                + metadata (~0.8 KB) = ~17.0 KB total -> 3 blocks/SM (zero spills!)
// Wait: use blockDim=64 (2 warps, grid.y=81) to amortize FlatPlan + metadata load across 2 warps?
// Let's compare: 1 warp = 17 KB -> 3 blocks = 3 warps/SM; 2 warps = 1.2 + 0.8 + 2*(9.98 + 4.99) = 32 KB -> 2 blocks = 4 warps/SM!
// WAIT: with blockDim=32 and reusing F3/Fprod: F1[8], F2[8], Fprod[15] = 31*32*4 = 3.97 KB -> total 15.8 KB -> 4 blocks/SM = 4 warps/SM!
// EVEN BETTER: overlap Fprod[15] (only used in Case iv-b, when Q0 is DONE? No, Q0 is still needed for subsequent rays!)
// Total for blockDim=32: 1.2 + 0.6 + 9.98 + 3.97 = 15.75 KB -> 4 blocks/SM on 64 KB SRAM!
// =========================================================================
__global__ void __launch_bounds__(32, 4) eval_1d_turbo_kernel(
    const FlatPlan * __restrict__ plans,
    const SubsetTask * __restrict__ tasks,
    int num_tasks,
    int m_base, // 24 for men=26..28, or 1 for verify-bf
    uint32_t p, uint32_t c,
    uint32_t mult_factor,
    bool compute_Q1,
    unsigned long long * __restrict__ out_N0,
    unsigned long long * __restrict__ out_N1
) {
    int task_idx = blockIdx.x;
    if (task_idx >= num_tasks) return;
    int lx = threadIdx.x; // 0..31
    int global_lane_tid = blockIdx.y * 32 + lx;

    __shared__ FlatPlan sP;
    __shared__ uint8_t sw_eff[64];
    __shared__ uint8_t sb_eff[64];
    __shared__ uint8_t s_mask;
    __shared__ uint8_t s_odd;

    // Only 3 full-length arrays (Q0, ST, T1) + 3 tiny ray arrays (F1, F2, Fprod)! ZERO stack frame!
    __shared__ uint32_t Q0[MAX_M * 32];
    __shared__ uint32_t ST[MAX_M * 32];
    __shared__ uint32_t T1[MAX_M * 32];
    __shared__ uint32_t F1[8 * 32];
    __shared__ uint32_t F2[8 * 32];
    __shared__ uint32_t Fprod[15 * 32];

    // Shared metadata for Q1 Case (ii) (built ONCE by thread 0!)
    __shared__ uint16_t sp_a[64], sp_b[64];
    __shared__ uint8_t  sp_cnt[64];
    __shared__ int      n_sp;

    // Cooperative load of FlatPlan (32 threads)
    {
        const uint32_t *src = reinterpret_cast<const uint32_t*>(&plans[tasks[task_idx].plan_idx]);
        uint32_t *dst = reinterpret_cast<uint32_t*>(&sP);
        int nwords = (int)(sizeof(FlatPlan) / 4);
        for (int i = lx; i < nwords; i += 32) dst[i] = src[i];
        if (lx == 0) {
            s_mask = tasks[task_idx].mask;
            s_odd = __popc((unsigned)s_mask) & 1;
        }
    }
    __syncwarp();

    // Compute w_eff and b_eff (32 threads -> 2 squares per thread!)
    {
        uint8_t mask = s_mask;
        for (int s = lx; s < 64; s += 32) {
            uint8_t we = 0, wa = sP.w_allow[s];
            if (wa) {
                for (int pt = 0; pt < 6; pt++)
                    if (((wa >> pt) & 1) && !(mask & sP.w_cov[s][pt])) we |= (1 << pt);
            }
            sw_eff[s] = we;
            sb_eff[s] = (mask & sP.b_block[s]) ? 0 : sP.b_allow[s];
        }
    }
    __syncwarp();

    LaneInfo li = d_LANES[global_lane_tid];
    int M = (m_base + N_OUT - 1) - (int)sP.w_fixed;
    if (M >= MAX_M) M = MAX_M - 1;
    // Notice: if compute_Q1 == true, Q1 needs ALL Q0[0..M] (for polynomial division)!
    // If compute_Q1 == false, we can prune m < min_m - rem!
    int min_need_q0 = compute_Q1 ? 0 : (m_base - (int)sP.w_fixed);
    int tot_free = (int)sP.n_free;

    // 1. Compute Q0[0..M]
    for (int m = 0; m <= M; m++) Q0[m * 32 + lx] = 0;
    if (li.lane == 0) Q0[0 * 32 + lx] = 1;
    int placed = 0;

    for (int r = 0; r < sP.n_rays; r++) {
        const FlatRay &R = sP.rays[r];
        int lim_copy = (placed < M) ? placed : M;
        for (int m = 0; m <= lim_copy; m++) ST[m * 32 + lx] = Q0[m * 32 + lx];
        for (int m = lim_copy + 1; m <= M; m++) ST[m * 32 + lx] = 0;

        for (int i = 0; i < R.len; i++) {
            int s = R.sqs[i];
            placed++;
            int rem = tot_free - placed;
            int lo_m = min_need_q0 - rem;
            if (lo_m < 1) lo_m = 1;
            int hi_m = (placed < M) ? placed : M;
            uint32_t c0, cWN, cWR, cBN, cBR;
            d_sq_lin_wb(sw_eff[s], sb_eff[s], li, c0, cWN, cWR, cBN, cBR);
            uint32_t d0 = 0, dN = 0, dR = 0;
            if (i > 0) {
                if (R.kind == 2) d_sq_lin_1c(sw_eff[s] & R.dan[i], li.w_unit, li.bit_WN, li.bit_WR, d0, dN, dR);
                else             d_sq_lin_1c(sb_eff[s] & R.dan[i], li.b_unit, li.bit_BN, li.bit_BR, d0, dN, dR);
            }
            for (int m = hi_m; m >= lo_m; m--) {
                uint32_t cur = warp_lin_add_wb(Q0[m * 32 + lx], Q0[(m - 1) * 32 + lx], c0, cWN, cWR, cBN, cBR, li, p, c);
                if (i > 0) {
                    if (R.kind == 2) cur = warp_lin_sub_1c(cur, ST[(m - 1) * 32 + lx], d0, li.bit_WN, dN, li.bit_WR, dR, li.lane, p, c);
                    else             cur = warp_lin_sub_1c(cur, ST[(m - 1) * 32 + lx], d0, li.bit_BN, dN, li.bit_BR, dR, li.lane, p, c);
                }
                Q0[m * 32 + lx] = cur;
            }
        }
    }

    for (int oi = 0; oi < sP.n_offray; oi++) {
        int s = sP.offray_sq[oi];
        placed++;
        int rem = tot_free - placed;
        int lo_m = min_need_q0 - rem;
        if (lo_m < 1) lo_m = 1;
        int hi_m = (placed < M) ? placed : M;
        uint32_t c0, cWN, cWR, cBN, cBR;
        d_sq_lin_wb(sw_eff[s], sb_eff[s], li, c0, cWN, cWR, cBN, cBR);
        for (int m = hi_m; m >= lo_m; m--) {
            Q0[m * 32 + lx] = warp_lin_add_wb(Q0[m * 32 + lx], Q0[(m - 1) * 32 + lx], c0, cWN, cWR, cBN, cBR, li, p, c);
        }
    }

    // 2. Compute Q1 (optimized!)
    uint32_t q1_out[N_OUT];
    #pragma unroll
    for (int oi = 0; oi < N_OUT; oi++) q1_out[oi] = 0;

    if (compute_Q1) {
        // Case (i): u == fixed_wp_sq
        if (sP.fixed_wp_sq < 64) {
            int u = sP.fixed_wp_sq, f = u & 7;
            for (int r2 = (u >> 3) + 1; r2 <= 6; r2++) {
                int v = (r2 << 3) | f;
                if (!((sb_eff[v] >> T_P) & 1)) continue;
                int rv = sP.ray_of[v];
                if (rv < 0) {
                    uint32_t c0, cWN, cWR, cBN, cBR;
                    d_sq_lin_wb(sw_eff[v], sb_eff[v], li, c0, cWN, cWR, cBN, cBR);
                    d_div_linear_1d(Q0, T1, M - 1, lx, c0, cWN, cWR, cBN, cBR, li, p, c);
                    for (int oi = 0; oi < N_OUT; oi++) {
                        int m = (m_base + oi) - sP.w_fixed;
                        if (m >= 1) q1_out[oi] = d_addm(q1_out[oi], T1[(m - 1) * 32 + lx], p);
                    }
                } else {
                    d_eval_ray_1d_sm(sP.rays[rv], sw_eff, sb_eff, li, -1, -1, lx, p, c, F1, F2);
                    d_div_ray_1d(Q0, F1, sP.rays[rv].len, ST, M - 1, lx, li, p, c);
                    d_eval_ray_1d_sm(sP.rays[rv], sw_eff, sb_eff, li, sP.pos_in_ray[v], -1, lx, p, c, F1, F2);
                    d_mul_poly_add_targets(q1_out, ST, M - 1, F1, sP.rays[rv].len, 0, m_base, sP.w_fixed, lx, li, p, c);
                }
            }
        }

        // Case (ii): BOTH u and v off-ray (table built ONCE by thread 0 in shared memory!)
        if (lx == 0) {
            int cnt = 0;
            for (int f = 0; f < 8; f++) {
                for (int r1 = 1; r1 <= 6; r1++) {
                    int u = (r1 << 3) | f;
                    if (sP.ray_of[u] >= 0 || !((sw_eff[u] >> T_P) & 1)) continue;
                    uint16_t su = (uint16_t)sw_eff[u] | ((uint16_t)sb_eff[u] << 6);
                    for (int r2 = r1 + 1; r2 <= 6; r2++) {
                        int v = (r2 << 3) | f;
                        if (sP.ray_of[v] >= 0 || !((sb_eff[v] >> T_P) & 1)) continue;
                        uint16_t sv = (uint16_t)sw_eff[v] | ((uint16_t)sb_eff[v] << 6);
                        uint16_t a = (su < sv) ? su : sv, b = (su < sv) ? sv : su;
                        int idx = -1;
                        for (int k = 0; k < cnt; k++) if (sp_a[k] == a && sp_b[k] == b) { idx = k; break; }
                        if (idx < 0) { sp_a[cnt] = a; sp_b[cnt] = b; sp_cnt[cnt] = 1; cnt++; }
                        else sp_cnt[idx]++;
                    }
                }
            }
            n_sp = cnt;
        }
        __syncwarp();

        if (M >= 2 && n_sp > 0) {
            uint64_t done_mask = 0;
            for (int k = 0; k < n_sp; k++) {
                if ((done_mask >> k) & 1) continue;
                uint16_t a = sp_a[k];
                uint32_t c0, cWN, cWR, cBN, cBR;
                d_sq_lin_wb(a & 63, a >> 6, li, c0, cWN, cWR, cBN, cBR);
                d_div_linear_1d(Q0, ST, M - 2, lx, c0, cWN, cWR, cBN, cBR, li, p, c);
                for (int k2 = k; k2 < n_sp; k2++) {
                    if (((done_mask >> k2) & 1) || sp_a[k2] != a) continue;
                    done_mask |= 1ULL << k2;
                    uint16_t bsig = sp_b[k2];
                    d_sq_lin_wb(bsig & 63, bsig >> 6, li, c0, cWN, cWR, cBN, cBR);
                    // Stream T2 = ST / L_b in registers without storing T2!
                    uint32_t prev = ST[0 * 32 + lx];
                    int oi0 = (2 + sP.w_fixed) - m_base;
                    if ((unsigned)oi0 < (unsigned)N_OUT)
                        q1_out[oi0] = red64(uint64_t(q1_out[oi0]) + uint64_t(prev) * sp_cnt[k2], p, c);
                    for (int m = 1; m <= M - 2; m++) {
                        uint32_t cur = warp_lin_sub_wb(ST[m * 32 + lx], prev, c0, cWN, cWR, cBN, cBR, li, p, c);
                        prev = cur;
                        int oi = (m + 2 + sP.w_fixed) - m_base;
                        if ((unsigned)oi < (unsigned)N_OUT)
                            q1_out[oi] = red64(uint64_t(q1_out[oi]) + uint64_t(cur) * sp_cnt[k2], p, c);
                    }
                }
            }
        }

        // Case (iii) & (iv): ray by ray (grouped off-ray signatures + unordered {r < rv} pairs!)
        // Shared helper buffers for current ray r (built by thread 0!)
        __shared__ uint16_t ro_sig[24];
        __shared__ uint8_t  ro_pos_cnt[24][7]; // multiplicity of (sig_idx, pos_in_ray)
        __shared__ int      n_ro;
        __shared__ uint8_t  same_p1[16], same_p2[16];
        __shared__ int      n_same;
        __shared__ uint8_t  rr_rv[18];
        __shared__ uint8_t  rr_p1[32], rr_p2[32], rr_grp[32];
        __shared__ int      n_rr_grps, n_rr_pairs;

        for (int r = 0; r < sP.n_rays; r++) {
            const FlatRay &R = sP.rays[r];
            if (lx == 0) {
                n_ro = 0; n_same = 0; n_rr_grps = 0; n_rr_pairs = 0;
                for (int pos = 0; pos < R.len; pos++) {
                    int s = R.sqs[pos];
                    if (s < 8 || s >= 56) continue;
                    int f = s & 7, ry = s >> 3;
                    // (a) s is u (WP), check v above on file f
                    if ((sw_eff[s] >> T_P) & 1) {
                        for (int r2 = ry + 1; r2 <= 6; r2++) {
                            int v = (r2 << 3) | f;
                            if (!((sb_eff[v] >> T_P) & 1)) continue;
                            int rv = sP.ray_of[v];
                            if (rv < 0) {
                                uint16_t sig = (uint16_t)sw_eff[v] | ((uint16_t)sb_eff[v] << 6);
                                int si = -1;
                                for (int k = 0; k < n_ro; k++) if (ro_sig[k] == sig) { si = k; break; }
                                if (si < 0) {
                                    si = n_ro++;
                                    ro_sig[si] = sig;
                                    for (int j = 0; j < 7; j++) ro_pos_cnt[si][j] = 0;
                                }
                                ro_pos_cnt[si][pos]++;
                            } else if (rv == r) {
                                same_p1[n_same] = pos;
                                same_p2[n_same] = sP.pos_in_ray[v];
                                n_same++;
                            } else if (rv > r) {
                                int gi = -1;
                                for (int k = 0; k < n_rr_grps; k++) if (rr_rv[k] == rv) { gi = k; break; }
                                if (gi < 0) { gi = n_rr_grps++; rr_rv[gi] = rv; }
                                rr_p1[n_rr_pairs] = pos;
                                rr_p2[n_rr_pairs] = sP.pos_in_ray[v];
                                rr_grp[n_rr_pairs] = gi;
                                n_rr_pairs++;
                            }
                        }
                    }
                    // (b) s is v (BP), check u below on file f
                    if ((sb_eff[s] >> T_P) & 1) {
                        for (int r1 = 1; r1 < ry; r1++) {
                            int u = (r1 << 3) | f;
                            if (!((sw_eff[u] >> T_P) & 1)) continue;
                            int ru = sP.ray_of[u];
                            if (ru < 0) {
                                uint16_t sig = (uint16_t)sw_eff[u] | ((uint16_t)sb_eff[u] << 6);
                                int si = -1;
                                for (int k = 0; k < n_ro; k++) if (ro_sig[k] == sig) { si = k; break; }
                                if (si < 0) {
                                    si = n_ro++;
                                    ro_sig[si] = sig;
                                    for (int j = 0; j < 7; j++) ro_pos_cnt[si][j] = 0;
                                }
                                ro_pos_cnt[si][pos]++;
                            } else if (ru > r) {
                                // Unordered pair {r, ru} with r < ru! (ru == r already handled in (a)!)
                                int gi = -1;
                                for (int k = 0; k < n_rr_grps; k++) if (rr_rv[k] == ru) { gi = k; break; }
                                if (gi < 0) { gi = n_rr_grps++; rr_rv[gi] = ru; }
                                rr_p1[n_rr_pairs] = pos;
                                rr_p2[n_rr_pairs] = sP.pos_in_ray[u];
                                rr_grp[n_rr_pairs] = gi;
                                n_rr_pairs++;
                            }
                        }
                    }
                }
            }
            __syncwarp();

            if (n_ro == 0 && n_same == 0 && n_rr_grps == 0) continue;

            // Compute ST = Q0 / F_r ONCE (only up to M - 1 because every modified F_r has F_r[0] == 0!)
            if (M < 2) continue;
            d_eval_ray_1d_sm(R, sw_eff, sb_eff, li, -1, -1, lx, p, c, F1, F2);
            d_div_ray_1d(Q0, F1, R.len, ST, M - 1, lx, li, p, c);

            // (1) Same-ray pairs (Case iv-a): sum all F_mod into Fprod[0..R.len], multiply ONCE!
            if (n_same > 0) {
                for (int m = 0; m <= R.len; m++) Fprod[m * 32 + lx] = 0;
                for (int si = 0; si < n_same; si++) {
                    d_eval_ray_1d_sm(R, sw_eff, sb_eff, li, same_p1[si], same_p2[si], lx, p, c, F1, F2);
                    for (int m = 2; m <= R.len; m++)
                        Fprod[m * 32 + lx] = d_addm(Fprod[m * 32 + lx], F1[m * 32 + lx], p);
                }
                d_mul_poly_add_targets(q1_out, ST, M - 1, Fprod, R.len, 0, m_base, sP.w_fixed, lx, li, p, c);
            }

            // (2) Ray-offray pairs (Case iii): 1 d_div_linear per distinct off-ray signature!
            // First compute F_pos only for needed positions? Better: for each signature si, accumulate weighted F_r^(pos) into Fprod!
            if (n_ro > 0) {
                for (int si = 0; si < n_ro; si++) {
                    for (int m = 0; m <= R.len; m++) Fprod[m * 32 + lx] = 0;
                    for (int pos = 0; pos < R.len; pos++) {
                        uint32_t mult = ro_pos_cnt[si][pos];
                        if (!mult) continue;
                        d_eval_ray_1d_sm(R, sw_eff, sb_eff, li, pos, -1, lx, p, c, F1, F2);
                        for (int m = 1; m <= R.len; m++)
                            Fprod[m * 32 + lx] = red64(uint64_t(Fprod[m * 32 + lx]) + uint64_t(F1[m * 32 + lx]) * mult, p, c);
                    }
                    uint16_t sig = ro_sig[si];
                    uint32_t c0, cWN, cWR, cBN, cBR;
                    d_sq_lin_wb(sig & 63, sig >> 6, li, c0, cWN, cWR, cBN, cBR);
                    d_div_linear_1d(ST, T1, M - 2, lx, c0, cWN, cWR, cBN, cBR, li, p, c);
                    // shift=1 because off-ray partner contributes x^1!
                    d_mul_poly_add_targets(q1_out, T1, M - 2, Fprod, R.len, 1, m_base, sP.w_fixed, lx, li, p, c);
                }
            }

            // (3) Ray-ray pairs (Case iv-b, r < rv): 1 d_div_ray per partner ray rv + tiny F_r^(p1) * F_rv^(p2)!
            for (int gi = 0; gi < n_rr_grps; gi++) {
                int rv = rr_rv[gi];
                const FlatRay &Rv = sP.rays[rv];
                d_eval_ray_1d_sm(Rv, sw_eff, sb_eff, li, -1, -1, lx, p, c, F1, F2);
                // T1 = ST / F_rv (only up to M - 2 because F_prod has degree >= 2!)
                d_div_ray_1d(ST, F1, Rv.len, T1, M - 2, lx, li, p, c);

                int Lsum = R.len + Rv.len;
                for (int m = 0; m <= Lsum; m++) Fprod[m * 32 + lx] = 0;

                for (int pi = 0; pi < n_rr_pairs; pi++) {
                    if (rr_grp[pi] != gi) continue;
                    // Evaluate F_r^(p1) into F1, then wait: d_eval_ray_1d_sm uses 2nd buffer as scratch st!
                    // Put F_r^(p1) into F1 (using F2 as scratch), then put F_rv^(p2) into F2 (using... wait: we need scratch!)
                    // Easy! Put F_r^(p1)[1..7] into 7 registers! (R.len <= 7 -> ONLY 7 uint32_t registers!!)
                    d_eval_ray_1d_sm(R, sw_eff, sb_eff, li, rr_p1[pi], -1, lx, p, c, F1, F2);
                    uint32_t fr_reg[8];
                    #pragma unroll
                    for (int i = 0; i < 8; i++) fr_reg[i] = (i <= R.len) ? F1[i * 32 + lx] : 0U;
                    d_eval_ray_1d_sm(Rv, sw_eff, sb_eff, li, rr_p2[pi], -1, lx, p, c, F1, F2);
                    for (int i = 1; i <= R.len; i++) {
                        uint32_t ai = fr_reg[i];
                        for (int j = 1; j <= Rv.len; j++) {
                            uint32_t prod = warp_dual_mul(ai, F1[j * 32 + lx], li.lane, li.grp_base, li.sz, p, c);
                            Fprod[(i + j) * 32 + lx] = d_addm(Fprod[(i + j) * 32 + lx], prod, p);
                        }
                    }
                }
                d_mul_poly_add_targets(q1_out, T1, M - 2, Fprod, Lsum, 0, m_base, sP.w_fixed, lx, li, p, c);
            }
        }
    }

    // 3. Scatter into global 72x72 accumulators
    bool wN = (li.wbm >> 0) & 1, wR = (li.wbm >> 1) & 1;
    bool wBL = (li.wbm >> 2) & 1, wBD = (li.wbm >> 3) & 1, wQ = (li.wbm >> 4) & 1;
    int nW_free = (li.bit_WN >= 0 && ((li.lane >> li.bit_WN) & 1)) ? 1 : 0;
    int rW_free = (li.bit_WR >= 0 && ((li.lane >> li.bit_WR) & 1)) ? 1 : 0;

    for (int ci = 0; ci < sP.n_combos; ci++) {
        const FixedCombo &fc = sP.combos[ci];
        if ((!wBL && fc.cnt[T_BL]) || (!wBD && fc.cnt[T_BD]) || (!wQ && fc.cnt[T_Q])) continue;
        int nW = wN ? 2 : (fc.cnt[T_N] + nW_free);
        int rW = wR ? 2 : (fc.cnt[T_R] + rW_free);
        if (!wN && nW >= 2) continue;
        if (!wR && rW >= 2) continue;
        int slot = idx72_d(nW, rW, wBL, wBD, wQ) * 72 + (int)li.ib_slot;
        for (int oi = 0; oi < N_OUT; oi++) {
            int m = (m_base + oi) - sP.w_fixed;
            if (m < 0) continue;
            uint32_t v0 = Q0[m * 32 + lx];
            if (mult_factor == 2) v0 = d_addm(v0, v0, p);
            if (v0) {
                uint32_t add0 = s_odd ? (p - v0) : v0;
                atomicAdd(&out_N0[oi * 5184 + slot], (unsigned long long)add0);
            }
            if (compute_Q1) {
                uint32_t v1 = q1_out[oi];
                if (mult_factor == 2) v1 = d_addm(v1, v1, p);
                if (v1) {
                    uint32_t add1 = s_odd ? (p - v1) : v1;
                    atomicAdd(&out_N1[oi * 5184 + slot], (unsigned long long)add1);
                }
            }
        }
    }
}

static inline uint32_t h_subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }
static void mobius_72x72_host(uint32_t *T, uint32_t p) {
    auto tf = [&](bool is_w) {
        for (int o = 0; o < 72; o++) {
            auto g = [&](int i) -> uint32_t& { return is_w ? T[i * 72 + o] : T[o * 72 + i]; };
            for (int n = 0; n < 3; n++) for (int r = 0; r < 3; r++) {
                for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) g(idx72_h(n,r,bl,bd,1)) = h_subm(g(idx72_h(n,r,bl,bd,1)), g(idx72_h(n,r,bl,bd,0)), p);
                for (int bl = 0; bl < 2; bl++) for (int q = 0; q < 2; q++) g(idx72_h(n,r,bl,1,q)) = h_subm(g(idx72_h(n,r,bl,1,q)), g(idx72_h(n,r,bl,0,q)), p);
                for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) g(idx72_h(n,r,1,bd,q)) = h_subm(g(idx72_h(n,r,1,bd,q)), g(idx72_h(n,r,0,bd,q)), p);
            }
            for (int n = 0; n < 3; n++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = g(idx72_h(n,2,bl,bd,q)); v2 = h_subm(v2, g(idx72_h(n,0,bl,bd,q)), p); v2 = h_subm(v2, g(idx72_h(n,1,bl,bd,q)), p);
            }
            for (int r = 0; r < 3; r++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = g(idx72_h(2,r,bl,bd,q)); v2 = h_subm(v2, g(idx72_h(0,r,bl,bd,q)), p); v2 = h_subm(v2, g(idx72_h(1,r,bl,bd,q)), p);
            }
        }
    };
    tf(true); tf(false);
}

static void run_plans_turbo_gpu(
    const vector<FlatPlan> &plans, int m_base, uint32_t p, uint32_t c,
    uint32_t mult_factor, bool compute_Q1,
    vector<uint32_t> &h_N0, vector<uint32_t> &h_N1
) {
    vector<SubsetTask> tasks;
    tasks.reserve(plans.size() * 16);
    for (uint32_t pi = 0; pi < (uint32_t)plans.size(); pi++) {
        int nsub = 1 << plans[pi].n_esc;
        for (int m = 0; m < nsub; m++) tasks.push_back({pi, (uint8_t)m});
    }

    FlatPlan *d_plans = nullptr;
    SubsetTask *d_tasks = nullptr;
    unsigned long long *d_N0 = nullptr, *d_N1 = nullptr;
    size_t out_elems = (size_t)N_OUT * 5184;

    CUDA_CHECK(cudaMalloc(&d_plans, plans.size() * sizeof(FlatPlan)));
    CUDA_CHECK(cudaMalloc(&d_tasks, tasks.size() * sizeof(SubsetTask)));
    CUDA_CHECK(cudaMalloc(&d_N0, out_elems * sizeof(unsigned long long)));
    CUDA_CHECK(cudaMalloc(&d_N1, out_elems * sizeof(unsigned long long)));
    CUDA_CHECK(cudaMemcpy(d_plans, plans.data(), plans.size() * sizeof(FlatPlan), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d_tasks, tasks.data(), tasks.size() * sizeof(SubsetTask), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemset(d_N0, 0, out_elems * sizeof(unsigned long long)));
    CUDA_CHECK(cudaMemset(d_N1, 0, out_elems * sizeof(unsigned long long)));

    const int CHUNK = 32768;
    for (int off = 0; off < (int)tasks.size(); off += CHUNK) {
        int cnt = min(CHUNK, (int)tasks.size() - off);
        dim3 grid(cnt, 162);
        dim3 block(32);
        eval_1d_turbo_kernel<<<grid, block>>>(d_plans, d_tasks + off, cnt, m_base, p, c, mult_factor, compute_Q1, d_N0, d_N1);
    }
    CUDA_CHECK(cudaDeviceSynchronize());

    vector<unsigned long long> raw0(out_elems), raw1(out_elems);
    CUDA_CHECK(cudaMemcpy(raw0.data(), d_N0, out_elems * sizeof(unsigned long long), cudaMemcpyDeviceToHost));
    CUDA_CHECK(cudaMemcpy(raw1.data(), d_N1, out_elems * sizeof(unsigned long long), cudaMemcpyDeviceToHost));

    for (size_t i = 0; i < out_elems; i++) {
        h_N0[i] = (uint32_t)((h_N0[i] + raw0[i]) % p);
        h_N1[i] = (uint32_t)((h_N1[i] + raw1[i]) % p);
    }

    CUDA_CHECK(cudaFree(d_plans));
    CUDA_CHECK(cudaFree(d_tasks));
    CUDA_CHECK(cudaFree(d_N0));
    CUDA_CHECK(cudaFree(d_N1));
}

static void brute_force_KL_1d(int K, int L, uint32_t p, vector<uint32_t> &bf0, vector<uint32_t> &bf1) {
    vector<FlatPlan> plans;
    enumerate_KL_flat_plans(K, L, plans);
    bf0.assign(3 * 5184, 0);
    bf1.assign(3 * 5184, 0);
    for (const auto &P : plans) {
        int max_add = 3 - P.w_fixed;
        vector<int> free_sqs;
        for (int s = 0; s < 64; s++) if (P.w_allow[s] || P.b_allow[s]) free_sqs.push_back(s);
        int nf = (int)free_sqs.size();
        int chosen_sq[3], chosen_col[3], chosen_pt[3];
        auto eval_board = [&](int k) {
            uint8_t cov = 0;
            for (int i = 0; i < k; i++) {
                int s = chosen_sq[i];
                if (chosen_col[i] == 1) cov |= P.w_cov[s][chosen_pt[i]];
                else cov |= P.b_block[s];
            }
            if (cov != (uint8_t)((1 << P.n_esc) - 1)) return;
            for (int r = 0; r < P.n_rays; r++) {
                const FlatRay &R = P.rays[r];
                for (int i = 0; i < R.len; i++) {
                    int s = R.sqs[i], found = -1;
                    for (int j = 0; j < k; j++) if (chosen_sq[j] == s) { found = j; break; }
                    if (found >= 0) {
                        if (R.kind == 1 && chosen_col[found] == 2 && ((R.dan[i] >> chosen_pt[found]) & 1)) return;
                        if (R.kind == 2 && chosen_col[found] == 1 && ((R.dan[i] >> chosen_pt[found]) & 1)) return;
                        break;
                    }
                }
            }
            uint64_t wp_m = (P.fixed_wp_sq < 64) ? (1ULL << P.fixed_wp_sq) : 0ULL, bp_m = 0ULL;
            int wcnt[6] = {0}, bcnt[6] = {0};
            for (int i = 0; i < k; i++) {
                if (chosen_col[i] == 1) { wcnt[chosen_pt[i]]++; if (chosen_pt[i] == T_P) wp_m |= 1ULL << chosen_sq[i]; }
                else { bcnt[chosen_pt[i]]++; if (chosen_pt[i] == T_P) bp_m |= 1ULL << chosen_sq[i]; }
            }
            int pairs = 0;
            for (int f = 0; f < 8; f++) {
                int wc = 0;
                for (int ry = 1; ry <= 6; ry++) {
                    int s = (ry << 3) | f;
                    if ((bp_m >> s) & 1) pairs += wc;
                    if ((wp_m >> s) & 1) wc++;
                }
            }
            int ib = idx72_h(min(bcnt[T_N], 2), min(bcnt[T_R], 2), bcnt[T_BL] > 0, bcnt[T_BD] > 0, bcnt[T_Q] > 0);
            int oi = (P.w_fixed + k) - 1;
            for (int ci = 0; ci < P.n_combos; ci++) {
                int wc[6];
                for (int t = 0; t < 6; t++) wc[t] = wcnt[t] + P.combos[ci].cnt[t];
                int iw = idx72_h(min(wc[T_N], 2), min(wc[T_R], 2), wc[T_BL] > 0, wc[T_BD] > 0, wc[T_Q] > 0);
                int slot = oi * 5184 + iw * 72 + ib;
                bf0[slot] = (bf0[slot] + 1) % p;
                bf1[slot] = (bf1[slot] + pairs) % p;
            }
        };
        auto dfs = [&](auto &self, int start, int k) -> void {
            eval_board(k);
            if (k == max_add) return;
            for (int idx = start; idx < nf; idx++) {
                int s = free_sqs[idx];
                chosen_sq[k] = s;
                uint8_t wa = P.w_allow[s], ba = P.b_allow[s];
                for (int pt = 0; pt < 6; pt++) if ((wa >> pt) & 1) { chosen_col[k] = 1; chosen_pt[k] = pt; self(self, idx + 1, k + 1); }
                for (int pt = 0; pt < 6; pt++) if ((ba >> pt) & 1) { chosen_col[k] = 2; chosen_pt[k] = pt; self(self, idx + 1, k + 1); }
            }
        };
        dfs(dfs, 0, 0);
    }
}

int main(int argc, char **argv) {
    init_tables();
    init_lanes();
    CUDA_CHECK(cudaMemcpyToSymbol(d_LANES, h_LANES, sizeof(h_LANES)));

    cudaDeviceProp prop;
    CUDA_CHECK(cudaGetDeviceProperties(&prop, 0));
    cerr << "GPU: " << prop.name << " (SMs=" << prop.multiProcessorCount << ", VRAM=" << (prop.totalGlobalMem >> 20) << " MB)\n";

    string mode = (argc > 1) ? argv[1] : "--bench-k";
    size_t out_elems = (size_t)N_OUT * 5184;

    if (mode == "--verify-bf") {
        uint32_t p = P29[0], c = C29[0];
        int tests[][2] = {{0, 18}, {3, 27}, {27, 0}, {43, 18}};
        for (auto &t : tests) {
            int K = t[0], L = t[1];
            vector<FlatPlan> plans;
            enumerate_KL_flat_plans(K, L, plans);
            vector<uint32_t> hN0(out_elems, 0), hN1(out_elems, 0);
            run_plans_turbo_gpu(plans, 1, p, c, 1, true, hN0, hN1);
            for (int oi = 0; oi < 3; oi++) {
                mobius_72x72_host(&hN0[oi * 5184], p);
                mobius_72x72_host(&hN1[oi * 5184], p);
            }
            vector<uint32_t> bf0, bf1;
            brute_force_KL_1d(K, L, p, bf0, bf1);
            int err0 = 0, err1 = 0;
            for (int oi = 0; oi < 3; oi++) {
                for (int s = 0; s < 5184; s++) {
                    int idx = oi * 5184 + s;
                    if (hN0[idx] != bf0[idx]) { if (err0 < 5) cerr << "N0 MISMATCH " << oi << " " << s << " " << hN0[idx] << " vs " << bf0[idx] << "\n"; err0++; }
                    if (hN1[idx] != bf1[idx]) { if (err1 < 5) cerr << "N1 MISMATCH " << oi << " " << s << " " << hN1[idx] << " vs " << bf1[idx] << "\n"; err1++; }
                }
            }
            cout << "TURBO VERIFY-BF (K=" << K << ", L=" << L << "): err0=" << err0 << " err1=" << err1 << "\n";
            if (err0 || err1) return 1;
        }
        cout << "ALL 4 TURBO BRUTE-FORCE TESTS PASSED 100% BIT-FOR-BIT!\n";
        return 0;
    }

    if (mode == "--bench-k") {
        int K = (argc > 2) ? atoi(argv[2]) : 0;
        int pi = (argc > 3) ? atoi(argv[3]) : 0;
        bool q1 = (argc > 4) ? (atoi(argv[4]) != 0) : true;
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans;
        for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, plans);
        long long nsub = 0; for (auto &pl : plans) nsub += (1LL << pl.n_esc);
        vector<uint32_t> hN0(out_elems, 0), hN1(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_plans_turbo_gpu(plans, 24, p, c, 2, q1, hN0, hN1);
        for (int oi = 0; oi < N_OUT; oi++) {
            mobius_72x72_host(&hN0[oi * 5184], p);
            if (q1) mobius_72x72_host(&hN1[oi * 5184], p);
        }
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "TURBO-1D K=" << K << " q1=" << q1 << " plans=" << plans.size() << " subsets=" << nsub
             << " time=" << sec << "s (est full 32K 1-prime=" << (sec * 6812984.0 / nsub) << "s)\n";
        for (int oi = 0; oi < N_OUT; oi++) {
            uint64_t s0 = 0, s1 = 0;
            for (int s = 0; s < 5184; s++) { s0 = (s0 + hN0[oi*5184+s]) % p; s1 = (s1 + hN1[oi*5184+s]) % p; }
            cout << "  men=" << (26 + oi) << " sumN0=" << s0 << " sumN1=" << s1 << "\n";
        }
        return 0;
    }

    if (mode == "--full") {
        int p_lo = atoi(argv[2]), p_hi = atoi(argv[3]);
        string pref = argv[4];
        bool q1 = (argc > 5) ? (atoi(argv[5]) != 0) : true;
        vector<vector<FlatPlan>> K_plans(32);
        long long tot_p = 0, tot_s = 0;
        for (int ki = 0; ki < 32; ki++) {
            int K = sq(ki & 3, ki >> 2);
            for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, K_plans[ki]);
            tot_p += (long long)K_plans[ki].size();
            for (auto &pl : K_plans[ki]) tot_s += (1LL << pl.n_esc);
        }
        cerr << "Enumerated all 32 K: plans=" << tot_p << " subsets=" << tot_s << "\n";

        for (int pi = p_lo; pi <= p_hi; pi++) {
            uint32_t p = P29[pi], c = C29[pi];
            vector<uint32_t> hN0(out_elems, 0), hN1(out_elems, 0);
            auto t0 = chrono::steady_clock::now();
            for (int ki = 0; ki < 32; ki++) {
                run_plans_turbo_gpu(K_plans[ki], 24, p, c, 2, q1, hN0, hN1);
                if ((ki & 3) == 3) {
                    double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
                    cerr << "  prime " << pi << " (" << p << "): " << (ki + 1) << "/32 K done in " << el << "s\n";
                }
            }
            for (int oi = 0; oi < N_OUT; oi++) {
                mobius_72x72_host(&hN0[oi * 5184], p);
                if (q1) mobius_72x72_host(&hN1[oi * 5184], p);
            }
            double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
            cerr << "DONE prime " << pi << " (" << p << ") in " << sec << "s\n";
            string fname = pref + "_p" + to_string(pi) + ".bin";
            ofstream ofs(fname, ios::binary);
            ofs.write(reinterpret_cast<const char*>(hN0.data()), out_elems * sizeof(uint32_t));
            ofs.write(reinterpret_cast<const char*>(hN1.data()), out_elems * sizeof(uint32_t));
            ofs.close();
            cerr << "Saved " << fname << "\n";
        }
        return 0;
    }
    return 1;
}
