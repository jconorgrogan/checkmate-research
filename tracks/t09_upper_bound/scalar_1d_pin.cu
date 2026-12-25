// scalar_1d_pin.cu — Ultra-Fast Pure-Register 1D (m = mW + mB) 32x32 Q0 + Q1 (P_pairs) CUDA Engine!
// WITH 100%-Sound auto_cov (white_hits_ignore_except_L) + Exact 3-State K-Ray Pin Automaton (ord=3)!
// All polynomials have length <= 26 (104 bytes -> 100% in registers, ZERO register spills, cycle-1 warp early-exit!)
//
// Compile:
//   nvcc -O3 -std=c++17 -arch=sm_75 scalar_1d_pin.cu -o scalar_1d_pin
// Usage:
//   ./scalar_1d_pin --verify-kl 0 18 0
//   ./scalar_1d_pin --bench-k 0 0
//   ./scalar_1d_pin --full 0 3 s32_1d_pin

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
static constexpr int N_OUT = 3; // men = 26, 27, 28 (m = 24, 25, 26)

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
        if (y < 7) { if (x > 0) WP_ATT[s] |= 1ULL << sq(x-1, y+1); if (x < 7) WP_ATT[s] |= 1ULL << sq(x+1, y+1); }
        if (y > 0) { if (x > 0) BP_ATT[s] |= 1ULL << sq(x-1, y-1); if (x < 7) BP_ATT[s] |= 1ULL << sq(x+1, y-1); }
        for (int t = 0; t < 64; t++) { BETWEEN[s][t] = 0; RAY_DIR[s][t] = -1; }
        for (int d = 0; d < 8; d++) {
            uint64_t m = 0; int cx = x + DX[d], cy = y + DY[d];
            while (inb(cx, cy)) { int t = sq(cx, cy); BETWEEN[s][t] = m; RAY_DIR[s][t] = d; m |= 1ULL << t; cx += DX[d]; cy += DY[d]; }
        }
    }
}

static inline bool white_hits_ignore_except_L_pt5(int pt5, int s, int t, int L) {
    if (s == t) return false;
    if (pt5 == PT_P) return (WP_ATT[s] >> t) & 1;
    if (pt5 == PT_N) return (KNIGHT_ATT[s] >> t) & 1;
    int d = RAY_DIR[s][t]; if (d < 0) return false;
    if (pt5 == PT_B && !is_diag_dir(d)) return false;
    if (pt5 == PT_R && is_diag_dir(d)) return false;
    if ((BETWEEN[s][t] >> L) & 1) return false;
    return true;
}
static inline bool white_hits_ignore_except_L(int pt6, int s, int t, int L) {
    if (s == t) return false;
    if (pt6 == T_P) return (WP_ATT[s] >> t) & 1;
    if (pt6 == T_N) return (KNIGHT_ATT[s] >> t) & 1;
    int d = RAY_DIR[s][t]; if (d < 0) return false;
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

struct FlatRay { uint8_t len, kind, true_end, sqs[7], w_dan[7], b_dan[7]; };
struct alignas(4) FlatPlan {
    uint8_t K, L, n_esc, w_fixed, n_rays, n_offray, n_combos, fixed_wp_sq;
    uint8_t combo_tmask[4];
    uint8_t w_allow[64], b_allow[64], w_cov[64][6], b_block[64];
    int8_t  ray_of[64], pos_in_ray[64];
    uint8_t offray_sq[64];
    FlatRay rays[24];
};
static_assert(sizeof(FlatPlan) % 4 == 0, "FlatPlan 4-byte aligned");

static void build_flat_plan(
    int K, int L, bool is_single, int x1, int x2,
    uint8_t t1_mask5, uint8_t t2_mask5, uint64_t forced_empty, uint64_t auto_cov, FlatPlan &P
) {
    memset(&P, 0, sizeof(P));
    P.K = K; P.L = L; P.w_fixed = is_single ? 1 : 2; P.fixed_wp_sq = 255;
    if (t1_mask5 == (1 << PT_P)) P.fixed_wp_sq = x1;
    if (!is_single && t2_mask5 == (1 << PT_P)) P.fixed_wp_sq = x2;
    P.n_combos = 0;
    for (int pt1 = 0; pt1 < 5; pt1++) if ((t1_mask5 >> pt1) & 1) {
        if (is_single) P.combo_tmask[P.n_combos++] = 1 << pt5_to_pt6(pt1, x1);
        else for (int pt2 = 0; pt2 < 5; pt2++) if ((t2_mask5 >> pt2) & 1)
            P.combo_tmask[P.n_combos++] = (1 << pt5_to_pt6(pt1, x1)) | (1 << pt5_to_pt6(pt2, x2));
    }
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
        uint8_t base = (1 << T_N) | (is_light_sq(s) ? (1 << T_BL) : (1 << T_BD)) | (1 << T_R) | (1 << T_Q);
        if (fy(s) >= 1 && fy(s) <= 6) base |= (1 << T_P);
        w_al[s] = b_al[s] = base;
    }
    auto slider_mask6 = [](int s, bool diag) -> uint8_t {
        return diag ? ((is_light_sq(s) ? (1 << T_BL) : (1 << T_BD)) | (1 << T_Q)) : ((1 << T_R) | (1 << T_Q));
    };
    for (uint64_t m = KNIGHT_ATT[L]; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
    for (int dx : {-1, 1}) if (inb(fx(L) + dx, fy(L) + 1)) b_al[sq(fx(L) + dx, fy(L) + 1)] &= ~(1 << T_P);
    for (uint64_t m = KNIGHT_ATT[K]; m; m &= m - 1) w_al[__builtin_ctzll(m)] &= ~(1 << T_N);
    for (int dx : {-1, 1}) if (inb(fx(K) + dx, fy(K) - 1)) w_al[sq(fx(K) + dx, fy(K) - 1)] &= ~(1 << T_P);

    auto first_non_empty = [&](int orig, int d) -> int {
        int cx = fx(orig) + DX[d], cy = fy(orig) + DY[d];
        while (inb(cx, cy)) { int s = sq(cx, cy); if ((occ_fixed >> s) & 1) return -1; if (!((forced_empty >> s) & 1)) return s; cx += DX[d]; cy += DY[d]; }
        return -1;
    };
    for (int d = 0; d < 8; d++) { int v = first_non_empty(L, d); if (v >= 0) b_al[v] &= ~slider_mask6(v, is_diag_dir(d)); }
    int skip_d1 = (t1_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q))) ? RAY_DIR[K][x1] : -1;
    int skip_d2 = (!is_single && (t2_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? RAY_DIR[K][x2] : -1;
    for (int d = 0; d < 8; d++) { if (d == skip_d1 || d == skip_d2) continue; int v = first_non_empty(K, d); if (v >= 0) w_al[v] &= ~slider_mask6(v, is_diag_dir(d)); }

    uint64_t pin = is_single ? compute_pinnable(K, L, x1) : 0ULL;
    uint64_t bet_single = (is_single && (t1_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? BETWEEN[K][x1] : 0ULL;
    if (is_single) {
        for (uint64_t m = KNIGHT_ATT[x1]; m; m &= m - 1) b_def[__builtin_ctzll(m)] |= (1 << T_N);
        for (int dx : {-1, 1}) if (inb(fx(x1) + dx, fy(x1) + 1)) b_def[sq(fx(x1) + dx, fy(x1) + 1)] |= (1 << T_P);
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) {
            int bsq = __builtin_ctzll(bm);
            for (uint64_t m = KNIGHT_ATT[bsq]; m; m &= m - 1) b_def[__builtin_ctzll(m)] |= (1 << T_N);
            if (fy(bsq) + 1 <= 6) b_def[sq(fx(bsq), fy(bsq) + 1)] |= (1 << T_P);
            if (fy(bsq) == 4 && ((forced_empty >> sq(fx(bsq), 5)) & 1)) b_def[sq(fx(bsq), 6)] |= (1 << T_P);
        }
        uint64_t def_targets = (1ULL << x1) | bet_single;
        for (uint64_t tm = def_targets; tm; tm &= tm - 1) {
            int tgt = __builtin_ctzll(tm);
            for (int d = 0; d < 8; d++) { int v = first_non_empty(tgt, d); if (v >= 0) b_def[v] |= slider_mask6(v, is_diag_dir(d)); }
        }
        for (int s = 0; s < 64; s++) {
            b_def[s] &= b_al[s];
            if (!((pin >> s) & 1)) { b_al[s] &= ~b_def[s]; b_def[s] = 0; }
        }
    }

    memset(P.ray_of, -1, sizeof(P.ray_of));
    memset(P.pos_in_ray, -1, sizeof(P.pos_in_ray));
    uint64_t used = fixed_mask;
    auto add_K_rays_filtered = [&](bool want_pin) {
        for (int d = 0; d < 8; d++) {
            if (d == skip_d1 || d == skip_d2) continue;
            int sqs[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
            bool hit_used = false;
            while (inb(cx, cy)) {
                int s = sq(cx, cy);
                if ((occ_fixed >> s) & 1) break;
                if (!((forced_empty >> s) & 1)) { if ((used >> s) & 1) { hit_used = true; break; } sqs[rlen++] = s; }
                cx += DX[d]; cy += DY[d];
            }
            if (rlen == 0) continue;
            bool diag = is_diag_dir(d), has_bdef = false, has_wdan = false;
            for (int i = 0; i < rlen; i++) {
                if (b_def[sqs[i]]) has_bdef = true;
                if (i > 0 && (w_al[sqs[i]] & slider_mask6(sqs[i], diag))) has_wdan = true;
            }
            if (!has_bdef && !has_wdan) continue;
            if (want_pin) {
                if (!(has_bdef && is_single)) continue;
                if (rlen < 2 && hit_used) continue;
                int ri = P.n_rays++;
                FlatRay &R = P.rays[ri]; R.len = rlen; R.kind = 3; R.true_end = hit_used ? 0 : 1;
                for (int i = 0; i < rlen; i++) {
                    int s = sqs[i]; used |= 1ULL << s; P.ray_of[s] = ri; P.pos_in_ray[s] = i; R.sqs[i] = s;
                    R.w_dan[i] = (i > 0) ? (w_al[s] & slider_mask6(s, diag)) : 0;
                    R.b_dan[i] = b_def[s];
                }
            } else {
                if (has_bdef && is_single) continue;
                if (rlen >= 2 && has_wdan) {
                    int ri = P.n_rays++;
                    FlatRay &R = P.rays[ri]; R.len = rlen; R.kind = 2; R.true_end = 0;
                    for (int i = 0; i < rlen; i++) {
                        int s = sqs[i]; used |= 1ULL << s; P.ray_of[s] = ri; P.pos_in_ray[s] = i; R.sqs[i] = s;
                        R.w_dan[i] = (i > 0) ? (w_al[s] & slider_mask6(s, diag)) : 0;
                        R.b_dan[i] = 0;
                    }
                }
            }
        }
    };
    add_K_rays_filtered(true);
    for (int d = 0; d < 8; d++) {
        int sqs[8], rlen = 0, cx = fx(L) + DX[d], cy = fy(L) + DY[d];
        while (inb(cx, cy)) {
            int s = sq(cx, cy);
            if ((occ_fixed >> s) & 1) break;
            if (!((forced_empty >> s) & 1)) { if ((used >> s) & 1) break; sqs[rlen++] = s; }
            cx += DX[d]; cy += DY[d];
        }
        if (rlen < 2) continue;
        bool diag = is_diag_dir(d), useful = false;
        for (int i = 1; i < rlen; i++) if (b_al[sqs[i]] & slider_mask6(sqs[i], diag)) useful = true;
        if (!useful) continue;
        int ri = P.n_rays++;
        FlatRay &R = P.rays[ri]; R.len = rlen; R.kind = 1; R.true_end = 0;
        for (int i = 0; i < rlen; i++) {
            int s = sqs[i]; used |= 1ULL << s; P.ray_of[s] = ri; P.pos_in_ray[s] = i; R.sqs[i] = s;
            R.w_dan[i] = 0; R.b_dan[i] = (i > 0) ? (b_al[s] & slider_mask6(s, diag)) : 0;
        }
    }
    add_K_rays_filtered(false);
    if (is_single) {
        int tgts[8], nt = 0; tgts[nt++] = x1;
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) tgts[nt++] = __builtin_ctzll(bm);
        for (int ti = 0; ti < nt; ti++) for (int d = 0; d < 8; d++) {
            int sqs[8], rlen = 0, cx = fx(tgts[ti]) + DX[d], cy = fy(tgts[ti]) + DY[d];
            while (inb(cx, cy)) {
                int s = sq(cx, cy);
                if ((occ_fixed >> s) & 1) break;
                if (!((forced_empty >> s) & 1)) { if ((used >> s) & 1) break; sqs[rlen++] = s; }
                cx += DX[d]; cy += DY[d];
            }
            if (rlen < 2) continue;
            bool diag = is_diag_dir(d), useful = false;
            for (int i = 1; i < rlen; i++) if (!((pin >> sqs[i]) & 1) && (b_al[sqs[i]] & slider_mask6(sqs[i], diag))) useful = true;
            if (!useful) continue;
            int ri = P.n_rays++;
            FlatRay &R = P.rays[ri]; R.len = rlen; R.kind = 1; R.true_end = 0;
            for (int i = 0; i < rlen; i++) {
                int s = sqs[i]; used |= 1ULL << s; P.ray_of[s] = ri; P.pos_in_ray[s] = i; R.sqs[i] = s;
                R.w_dan[i] = 0; R.b_dan[i] = (i > 0 && !((pin >> s) & 1)) ? (b_al[s] & slider_mask6(s, diag)) : 0;
            }
        }
    }
    P.n_offray = 0;
    for (int s = 0; s < 64; s++) {
        P.w_allow[s] = w_al[s]; P.b_allow[s] = b_al[s]; P.b_block[s] = 0;
        if ((fixed_mask >> s) & 1) continue;
        if (P.ray_of[s] < 0) P.offray_sq[P.n_offray++] = s;
        for (int r = 0; r < n_esc; r++) if (esc_sq[r] == s) P.b_block[s] = 1 << r;
        for (int pt = 0; pt < 6; pt++) {
            uint8_t cm = 0;
            if ((w_al[s] >> pt) & 1) for (int r = 0; r < n_esc; r++) if (white_hits_ignore_except_L(pt, s, esc_sq[r], L)) cm |= 1 << r;
            P.w_cov[s][pt] = cm;
        }
    }
}

static void enumerate_KL_flat_plans(int K, int L, vector<FlatPlan> &plans) {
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
    map<tuple<int, int, uint64_t, uint64_t>, uint8_t> sgrp;
    for (auto &c : chks) {
        uint64_t fe = (c.pt >= PT_B) ? BETWEEN[K][c.x] : 0ULL, ac = 0;
        for (uint64_t m = esc_all; m; m &= m - 1) { int e = __builtin_ctzll(m); if (white_hits_ignore_except_L_pt5(c.pt, c.x, e, L)) ac |= 1ULL << e; }
        sgrp[{c.x, c.pt == PT_P ? 1 : 0, fe, ac}] |= (1 << c.pt);
    }
    for (auto &[key, tm] : sgrp) { auto [x, isp, fe, ac] = key; plans.emplace_back(); build_flat_plan(K, L, true, x, -1, tm, 0, fe, ac, plans.back()); }
    map<tuple<int, int, int, int, uint64_t, uint64_t>, uint8_t> d1;
    for (size_t i = 0; i < chks.size(); i++) for (size_t j = i + 1; j < chks.size(); j++) {
        auto &c1 = chks[i], &c2 = chks[j];
        if (c1.x == c2.x || (c1.rid < 8 && c1.rid == c2.rid)) continue;
        uint64_t fe = 0; if (!double_check_last_move(K, L, c1.x, c1.pt, c2.x, c2.pt, fe)) continue;
        uint64_t ac = 0; for (uint64_t m = esc_all; m; m &= m - 1) { int e = __builtin_ctzll(m); if (white_hits_ignore_except_L_pt5(c1.pt, c1.x, e, L) || white_hits_ignore_except_L_pt5(c2.pt, c2.x, e, L)) ac |= 1ULL << e; }
        d1[{c1.x, c2.x, c1.pt, c2.pt == PT_P ? 1 : 0, fe, ac}] |= (1 << c2.pt);
    }
    map<tuple<int, int, int, uint8_t, uint64_t, uint64_t>, uint8_t> d2;
    for (auto &[key, t2m] : d1) { auto [x1, x2, t1, isp2, fe, ac] = key; d2[{x1, x2, t1 == PT_P ? 1 : 0, t2m, fe, ac}] |= (1 << t1); }
    for (auto &[key, t1m] : d2) { auto [x1, x2, isp1, t2m, fe, ac] = key; plans.emplace_back(); build_flat_plan(K, L, false, x1, x2, t1m, t2m, fe, ac, plans.back()); }
}

struct SubsetTask { uint32_t plan_idx; uint8_t mask; };

__device__ __forceinline__ uint32_t red32(uint32_t t, uint32_t p, uint32_t c) { t = (t & 0x1fffffffU) + (t >> 29) * c; return t >= p ? t - p : t; }
__device__ __forceinline__ uint32_t red64(uint64_t t, uint32_t p, uint32_t c) {
    t = (t & 0x1fffffffULL) + (t >> 29) * c; t = (t & 0x1fffffffULL) + (t >> 29) * c;
    uint32_t r = (uint32_t)t; if (r >= p) r -= p; if (r >= p) r -= p; return r;
}
__device__ __forceinline__ uint32_t d_addm(uint32_t a, uint32_t b, uint32_t p) { uint32_t s = a + b; return s >= p ? s - p : s; }
__device__ __forceinline__ uint32_t d_subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }
__device__ __forceinline__ uint8_t d_mask_to_unit6(int bm) {
    return (1<<T_P)|((bm&1)?(1<<T_N):0)|((bm&2)?(1<<T_R):0)|((bm&4)?(1<<T_BL):0)|((bm&8)?(1<<T_BD):0)|((bm&16)?(1<<T_Q):0);
}

__device__ static void d_eval_ray_1d(
    const FlatRay &R, const uint8_t wa[64], const uint8_t ba[64], const uint8_t wd[64], const uint8_t bd[64],
    int fpos1, int fcol1, int fpos2, int fcol2, uint32_t p, uint32_t c, uint32_t out[8]
) {
    int L = R.len;
    if (R.kind == 1 || R.kind == 2) {
        uint32_t st[8];
        for (int m = 0; m <= L; m++) out[m] = st[m] = 0;
        out[0] = st[0] = 1;
        bool screened = false;
        for (int i = 0; i < L; i++) {
            int s = R.sqs[i];
            int fc = (i == fpos1) ? fcol1 : ((i == fpos2) ? fcol2 : 0);
            if (fc != 0) {
                for (int m = i + 1; m >= 1; m--) out[m] = out[m - 1];
                out[0] = 0; screened = true; continue;
            }
            uint32_t tc = wa[s] + ba[s];
            uint32_t dn = (!screened && i > 0) ? ((R.kind == 2) ? wd[s] : bd[s]) : 0U;
            for (int m = i + 1; m >= 1; m--) {
                uint32_t cur = red64(out[m] + uint64_t(out[m - 1]) * tc, p, c);
                if (dn) cur = d_subm(cur, red32(st[m - 1] * dn, p, c), p);
                out[m] = cur;
            }
        }
    } else {
        uint32_t E[8], Pn[8], Dn[8];
        for (int m = 0; m <= L; m++) E[m] = Pn[m] = Dn[m] = 0;
        E[0] = 1;
        for (int i = 0; i < L; i++) {
            int s = R.sqs[i];
            int fc = (i == fpos1) ? fcol1 : ((i == fpos2) ? fcol2 : 0);
            if (fc == 1) {
                for (int m = i + 1; m >= 1; m--) { Dn[m] = d_addm(Dn[m - 1], E[m - 1], p); Pn[m] = 0; E[m] = 0; }
                Dn[0] = Pn[0] = E[0] = 0; continue;
            }
            if (fc == 2) {
                bool is_bp = ((R.b_dan[i] >> T_P) & 1) != 0;
                for (int m = i + 1; m >= 1; m--) {
                    if (is_bp) { Pn[m] = E[m - 1]; Dn[m] = 0; }
                    else { Dn[m] = d_addm(Dn[m - 1], E[m - 1], p); Pn[m] = 0; }
                    E[m] = 0;
                }
                Dn[0] = Pn[0] = E[0] = 0; continue;
            }
            uint32_t we = wa[s], wp = (i > 0) ? wd[s] : 0U, ws = we - wp;
            uint32_t bp = bd[s], bs = ba[s] - bp;
            uint32_t t_dn = we + bs, t_e = ws + bs;
            for (int m = i + 1; m >= 1; m--) {
                uint64_t acc = Dn[m] + uint64_t(Dn[m - 1]) * t_dn + uint64_t(E[m - 1]) * t_e;
                if (wp) acc += uint64_t(Pn[m - 1]) * wp;
                Dn[m] = red64(acc, p, c);
                if (bp) Pn[m] = red32(Pn[m] + E[m - 1] * bp, p, c);
            }
        }
        for (int m = 0; m <= L; m++) {
            uint32_t tot = d_addm(E[m], Dn[m], p);
            if (!R.true_end) tot = d_addm(tot, Pn[m], p);
            out[m] = tot;
        }
    }
}

__device__ __forceinline__ void d_div_lin_1d(const uint32_t *A, uint32_t *B, int M, uint32_t tc, uint32_t p, uint32_t c) {
    B[0] = A[0];
    for (int m = 1; m <= M; m++) B[m] = tc ? d_subm(A[m], red64(uint64_t(B[m - 1]) * tc, p, c), p) : A[m];
}

__device__ __forceinline__ void d_div_ray_1d(const uint32_t *A, const uint32_t F[8], int FL, uint32_t *B, int M, uint32_t p, uint32_t c) {
    for (int m = 0; m <= M; m++) {
        uint64_t acc = 0; int lim = (m < FL) ? m : FL;
        for (int k = 1; k <= lim; k++) if (F[k]) acc += uint64_t(B[m - k]) * F[k];
        B[m] = d_subm(A[m], red64(acc, p, c), p);
    }
}

__device__ __forceinline__ void d_mul_add_1d(uint32_t q1[3], const uint32_t *T, int TM, const uint32_t *F, int FL, int sh, int w_fixed, uint32_t p, uint32_t c) {
    for (int oi = 0; oi < 3; oi++) {
        int m = (24 + oi) - w_fixed - sh;
        if (m < 0) continue;
        uint64_t acc = 0;
        int k_lo = (m - TM > 0) ? (m - TM) : 0;
        int k_hi = (m < FL) ? m : FL;
        for (int k = k_lo; k <= k_hi; k++) if (F[k]) acc += uint64_t(T[m - k]) * F[k];
        q1[oi] = d_addm(q1[oi], red64(acc, p, c), p);
    }
}

// Grid: (num_tasks, 32) | Block: 32 threads (1 warp) -> blockIdx.y = wbm (cycle-1 uniform exit!), threadIdx.x = bbm!
__global__ __launch_bounds__(32, 8) void scalar_1d_pin_kernel(
    const FlatPlan * __restrict__ plans,
    const SubsetTask * __restrict__ tasks,
    int num_tasks,
    uint32_t p, uint32_t c,
    uint32_t mult_factor,
    unsigned long long * __restrict__ out_N0,
    unsigned long long * __restrict__ out_N1
) {
    int task_idx = blockIdx.x;
    if (task_idx >= num_tasks) return;
    int wbm = blockIdx.y;
    int bbm = threadIdx.x;

    uint8_t wu = d_mask_to_unit6(wbm);
    const FlatPlan &gP = plans[tasks[task_idx].plan_idx];

    uint32_t combo_mult = 0;
    for (int ci = 0; ci < (int)gP.n_combos; ci++)
        if ((gP.combo_tmask[ci] & ~wu) == 0) combo_mult++;
    if (!combo_mult) return;
    uint32_t cmult = combo_mult * mult_factor;

    __shared__ FlatPlan sP;
    __shared__ uint8_t sw_eff[64], sb_eff[64];
    __shared__ uint8_t swa_c[64], swd_c[64];
    __shared__ uint8_t s_mask, s_odd;
    __shared__ uint16_t sp_a[120], sp_b[120];
    __shared__ uint8_t  sp_cnt[120];
    __shared__ int      n_sp;

    {
        const uint32_t *src = reinterpret_cast<const uint32_t*>(&gP);
        uint32_t *dst = reinterpret_cast<uint32_t*>(&sP);
        int nwords = (int)(sizeof(FlatPlan) / 4);
        for (int i = bbm; i < nwords; i += 32) dst[i] = src[i];
        if (bbm == 0) { s_mask = tasks[task_idx].mask; s_odd = __popc((unsigned)s_mask) & 1; }
    }
    __syncwarp();

    {
        uint8_t mask = s_mask;
        for (int s = bbm; s < 64; s += 32) {
            uint8_t we = 0, wa = sP.w_allow[s];
            if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & sP.w_cov[s][pt])) we |= (1 << pt);
            sw_eff[s] = we;
            sb_eff[s] = (mask & sP.b_block[s]) ? 0 : sP.b_allow[s];
            swa_c[s] = __popc(we & wu);
            swd_c[s] = 0;
        }
    }
    __syncwarp();

    if (bbm == 0) {
        for (int r = 0; r < (int)sP.n_rays; r++) if (sP.rays[r].kind == 2 || sP.rays[r].kind == 3)
            for (int i = 1; i < (int)sP.rays[r].len; i++) { int s = sP.rays[r].sqs[i]; swd_c[s] = __popc(sw_eff[s] & sP.rays[r].w_dan[i] & wu); }
        int cnt = 0;
        for (int f = 0; f < 8; f++) for (int r1 = 1; r1 <= 6; r1++) {
            int u = (r1 << 3) | f; if (sP.ray_of[u] >= 0 || !((sw_eff[u] >> T_P) & 1)) continue;
            uint16_t su = (uint16_t)swa_c[u] | ((uint16_t)sb_eff[u] << 6);
            for (int r2 = r1 + 1; r2 <= 6; r2++) {
                int v = (r2 << 3) | f; if (sP.ray_of[v] >= 0 || !((sb_eff[v] >> T_P) & 1)) continue;
                uint16_t sv = (uint16_t)swa_c[v] | ((uint16_t)sb_eff[v] << 6);
                uint16_t a = (su < sv) ? su : sv, b = (su < sv) ? sv : su;
                int idx = -1; for (int k = 0; k < cnt; k++) if (sp_a[k]==a && sp_b[k]==b) { idx=k; break; }
                if (idx < 0) { sp_a[cnt]=a; sp_b[cnt]=b; sp_cnt[cnt]=1; cnt++; } else sp_cnt[idx]++;
            }
        }
        n_sp = cnt;
    }
    __syncwarp();

    uint8_t bu = d_mask_to_unit6(bbm);
    uint8_t ba_c[64], bd_c[64];
    for (int s = 0; s < 64; s++) { ba_c[s] = __popc(sb_eff[s] & bu); bd_c[s] = 0; }
    for (int r = 0; r < (int)sP.n_rays; r++) {
        if (sP.rays[r].kind == 1) for (int i = 1; i < (int)sP.rays[r].len; i++) { int s = sP.rays[r].sqs[i]; bd_c[s] = __popc(sb_eff[s] & sP.rays[r].b_dan[i] & bu); }
        else if (sP.rays[r].kind == 3) for (int i = 0; i < (int)sP.rays[r].len; i++) { int s = sP.rays[r].sqs[i]; bd_c[s] = __popc(sb_eff[s] & sP.rays[r].b_dan[i] & bu); }
    }

    int Mmax = 26 - (int)sP.w_fixed; // 25 or 24
    uint32_t Q0[26], ST[26], T1[26];
    for (int m = 0; m <= Mmax; m++) Q0[m] = 0;
    Q0[0] = 1;
    int placed = 0;

    for (int r = 0; r < (int)sP.n_rays; r++) {
        const FlatRay &R = sP.rays[r];
        if (R.kind == 1 || R.kind == 2) {
            for (int m = 0; m <= Mmax; m++) ST[m] = Q0[m];
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i]; placed++;
                uint32_t tc = swa_c[s] + ba_c[s];
                uint32_t dn = (i > 0) ? ((R.kind == 2) ? swd_c[s] : bd_c[s]) : 0U;
                int lim = (placed < Mmax) ? placed : Mmax;
                for (int m = lim; m >= 1; m--) {
                    uint32_t cur = red64(Q0[m] + uint64_t(Q0[m - 1]) * tc, p, c);
                    if (dn) cur = d_subm(cur, red32(ST[m - 1] * dn, p, c), p);
                    Q0[m] = cur;
                }
            }
        } else {
            for (int m = 0; m <= Mmax; m++) { ST[m] = Q0[m]; T1[m] = 0; }
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i]; placed++;
                uint32_t we = swa_c[s], wp = (i > 0) ? swd_c[s] : 0U;
                uint32_t bp = bd_c[s], bs = ba_c[s] - bp;
                uint32_t tc = we + bs;
                int lim = (placed < Mmax) ? placed : Mmax;
                for (int m = lim; m >= 1; m--) {
                    uint64_t acc = Q0[m] + uint64_t(Q0[m - 1]) * tc;
                    if (wp) acc += uint64_t(d_subm(T1[m - 1], ST[m - 1], p)) * wp;
                    Q0[m] = red64(acc, p, c);
                    if (bp) T1[m] = red32(T1[m] + ST[m - 1] * bp, p, c);
                }
            }
            if (!R.true_end) for (int m = 0; m <= Mmax; m++) Q0[m] = d_addm(Q0[m], T1[m], p);
        }
    }
    for (int oi = 0; oi < (int)sP.n_offray; oi++) {
        int s = sP.offray_sq[oi]; placed++;
        uint32_t tc = swa_c[s] + ba_c[s];
        int lim = (placed < Mmax) ? placed : Mmax;
        for (int m = lim; m >= 1; m--) Q0[m] = red64(Q0[m] + uint64_t(Q0[m - 1]) * tc, p, c);
    }

    uint32_t q1_out[3] = {0, 0, 0};
    uint32_t F1[8], F2[8], Fp[16];

    if (sP.fixed_wp_sq < 64) {
        int u = sP.fixed_wp_sq, f = u & 7;
        for (int r2 = (u >> 3) + 1; r2 <= 6; r2++) {
            int v = (r2 << 3) | f; if (!((sb_eff[v] >> T_P) & 1)) continue;
            int rv = sP.ray_of[v];
            if (rv < 0) {
                d_div_lin_1d(Q0, T1, Mmax - 1, swa_c[v] + ba_c[v], p, c);
                for (int oi = 0; oi < 3; oi++) { int m = (24 + oi) - sP.w_fixed - 1; q1_out[oi] = d_addm(q1_out[oi], T1[m], p); }
            } else {
                d_eval_ray_1d(sP.rays[rv], swa_c, ba_c, swd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                d_div_ray_1d(Q0, F1, sP.rays[rv].len, ST, Mmax - 1, p, c);
                d_eval_ray_1d(sP.rays[rv], swa_c, ba_c, swd_c, bd_c, sP.pos_in_ray[v], 2, -1, 0, p, c, F1);
                d_mul_add_1d(q1_out, ST, Mmax - 1, F1, sP.rays[rv].len, 0, sP.w_fixed, p, c);
            }
        }
    }

    if (n_sp > 0) {
        uint8_t sc_a[66], sc_b[66], sc_cnt[66]; int n_sc = 0;
        for (int k = 0; k < n_sp; k++) {
            uint8_t ta = (sp_a[k] & 7) + __popc((sp_a[k] >> 6) & bu);
            uint8_t tb = (sp_b[k] & 7) + __popc((sp_b[k] >> 6) & bu);
            if (ta > tb) { uint8_t t = ta; ta = tb; tb = t; }
            int idx = -1; for (int j = 0; j < n_sc; j++) if (sc_a[j]==ta && sc_b[j]==tb) { idx=j; break; }
            if (idx < 0) { sc_a[n_sc]=ta; sc_b[n_sc]=tb; sc_cnt[n_sc]=sp_cnt[k]; n_sc++; } else sc_cnt[idx]+=sp_cnt[k];
        }
        uint64_t dm0 = 0, dm1 = 0;
        auto isd = [&](int k) -> bool { return k<64 ? (((dm0>>k)&1ULL)!=0) : (((dm1>>(k-64))&1ULL)!=0); };
        auto setd = [&](int k) { if (k<64) dm0|=1ULL<<k; else dm1|=1ULL<<(k-64); };
        for (int k = 0; k < n_sc; k++) {
            if (isd(k)) continue;
            uint8_t a = sc_a[k];
            d_div_lin_1d(Q0, ST, Mmax - 2, a, p, c);
            for (int k2 = k; k2 < n_sc; k2++) {
                if (isd(k2) || sc_a[k2] != a) continue;
                setd(k2);
                d_div_lin_1d(ST, T1, Mmax - 2, sc_b[k2], p, c);
                uint32_t mlt = sc_cnt[k2];
                for (int oi = 0; oi < 3; oi++) { int m = (24 + oi) - sP.w_fixed - 2; q1_out[oi] = red64(q1_out[oi] + uint64_t(T1[m]) * mlt, p, c); }
            }
        }
    }

    for (int r = 0; r < (int)sP.n_rays; r++) {
        const FlatRay &R = sP.rays[r];
        uint8_t same_p1[16], same_p2[16]; int n_same = 0;
        uint8_t ro_u_cnt[11][7], ro_v_cnt[11][7];
        for (int t = 0; t < 11; t++) for (int j = 0; j < 7; j++) ro_u_cnt[t][j] = ro_v_cnt[t][j] = 0;
        uint16_t ro_u_mask = 0, ro_v_mask = 0;
        uint8_t rr_rv[24], rr_p1[36], rr_c1[36], rr_p2[36], rr_c2[36], rr_grp[36]; int n_rr_g = 0, n_rr_p = 0;
        for (int pos = 0; pos < (int)R.len; pos++) {
            int s = R.sqs[pos]; if (s < 8 || s >= 56) continue;
            int f = s & 7, ry = s >> 3;
            if ((sw_eff[s] >> T_P) & 1) {
                for (int r2 = ry + 1; r2 <= 6; r2++) {
                    int v = (r2 << 3) | f; if (!((sb_eff[v] >> T_P) & 1)) continue;
                    int rv = sP.ray_of[v];
                    if (rv < 0) { int tc = swa_c[v] + ba_c[v]; ro_u_cnt[tc][pos]++; ro_u_mask |= 1 << tc; }
                    else if (rv == r) { same_p1[n_same]=pos; same_p2[n_same]=sP.pos_in_ray[v]; n_same++; }
                    else if (rv > r) {
                        int gi = -1; for (int k = 0; k < n_rr_g; k++) if (rr_rv[k]==rv) { gi=k; break; }
                        if (gi < 0) { gi=n_rr_g++; rr_rv[gi]=rv; }
                        rr_p1[n_rr_p]=pos; rr_c1[n_rr_p]=1; rr_p2[n_rr_p]=sP.pos_in_ray[v]; rr_c2[n_rr_p]=2; rr_grp[n_rr_p]=gi; n_rr_p++;
                    }
                }
            }
            if ((sb_eff[s] >> T_P) & 1) {
                for (int r1 = 1; r1 < ry; r1++) {
                    int u = (r1 << 3) | f; if (!((sw_eff[u] >> T_P) & 1)) continue;
                    int ru = sP.ray_of[u];
                    if (ru < 0) { int tc = swa_c[u] + ba_c[u]; ro_v_cnt[tc][pos]++; ro_v_mask |= 1 << tc; }
                    else if (ru > r) {
                        int gi = -1; for (int k = 0; k < n_rr_g; k++) if (rr_rv[k]==ru) { gi=k; break; }
                        if (gi < 0) { gi=n_rr_g++; rr_rv[gi]=ru; }
                        rr_p1[n_rr_p]=pos; rr_c1[n_rr_p]=2; rr_p2[n_rr_p]=sP.pos_in_ray[u]; rr_c2[n_rr_p]=1; rr_grp[n_rr_p]=gi; n_rr_p++;
                    }
                }
            }
        }
        if (!n_same && !ro_u_mask && !ro_v_mask && !n_rr_g) continue;
        d_eval_ray_1d(R, swa_c, ba_c, swd_c, bd_c, -1, 0, -1, 0, p, c, F1);
        d_div_ray_1d(Q0, F1, R.len, ST, Mmax - 1, p, c);
        if (n_same) {
            for (int k = 0; k <= R.len; k++) Fp[k] = 0;
            for (int si = 0; si < n_same; si++) {
                d_eval_ray_1d(R, swa_c, ba_c, swd_c, bd_c, same_p1[si], 1, same_p2[si], 2, p, c, F1);
                for (int k = 2; k <= R.len; k++) Fp[k] = d_addm(Fp[k], F1[k], p);
            }
            d_mul_add_1d(q1_out, ST, Mmax - 1, Fp, R.len, 0, sP.w_fixed, p, c);
        }
        uint16_t msk = ro_u_mask | ro_v_mask;
        for (int tc = 0; tc < 11; tc++) {
            if (!((msk >> tc) & 1)) continue;
            for (int k = 0; k <= R.len; k++) Fp[k] = 0;
            for (int pos = 0; pos < (int)R.len; pos++) {
                if (ro_u_cnt[tc][pos]) {
                    d_eval_ray_1d(R, swa_c, ba_c, swd_c, bd_c, pos, 1, -1, 0, p, c, F1);
                    uint32_t mlt = ro_u_cnt[tc][pos];
                    for (int k = 1; k <= R.len; k++) Fp[k] = red64(Fp[k] + uint64_t(F1[k]) * mlt, p, c);
                }
                if (ro_v_cnt[tc][pos]) {
                    d_eval_ray_1d(R, swa_c, ba_c, swd_c, bd_c, pos, 2, -1, 0, p, c, F1);
                    uint32_t mlt = ro_v_cnt[tc][pos];
                    for (int k = 1; k <= R.len; k++) Fp[k] = red64(Fp[k] + uint64_t(F1[k]) * mlt, p, c);
                }
            }
            d_div_lin_1d(ST, T1, Mmax - 2, tc, p, c);
            d_mul_add_1d(q1_out, T1, Mmax - 2, Fp, R.len, 1, sP.w_fixed, p, c);
        }
        for (int gi = 0; gi < n_rr_g; gi++) {
            int rv = rr_rv[gi]; const FlatRay &Rv = sP.rays[rv];
            d_eval_ray_1d(Rv, swa_c, ba_c, swd_c, bd_c, -1, 0, -1, 0, p, c, F1);
            d_div_ray_1d(ST, F1, Rv.len, T1, Mmax - 2, p, c);
            int Lsum = R.len + Rv.len;
            for (int k = 0; k <= Lsum; k++) Fp[k] = 0;
            for (int pi2 = 0; pi2 < n_rr_p; pi2++) {
                if (rr_grp[pi2] != gi) continue;
                d_eval_ray_1d(R, swa_c, ba_c, swd_c, bd_c, rr_p1[pi2], rr_c1[pi2], -1, 0, p, c, F1);
                d_eval_ray_1d(Rv, swa_c, ba_c, swd_c, bd_c, rr_p2[pi2], rr_c2[pi2], -1, 0, p, c, F2);
                for (int k1 = 1; k1 <= R.len; k1++) if (F1[k1])
                    for (int k2 = 1; k2 <= Rv.len; k2++) if (F2[k2])
                        Fp[k1 + k2] = red64(Fp[k1 + k2] + uint64_t(F1[k1]) * F2[k2], p, c);
            }
            d_mul_add_1d(q1_out, T1, Mmax - 2, Fp, Lsum, 0, sP.w_fixed, p, c);
        }
    }

    int slot = wbm * 32 + bbm;
    for (int oi = 0; oi < 3; oi++) {
        int m = (24 + oi) - sP.w_fixed;
        uint32_t v0 = red64(uint64_t(Q0[m]) * cmult, p, c);
        uint32_t v1 = red64(uint64_t(q1_out[oi]) * cmult, p, c);
        if (v0) atomicAdd(&out_N0[oi * 1024 + slot], (unsigned long long)(s_odd ? (p - v0) : v0));
        if (v1) atomicAdd(&out_N1[oi * 1024 + slot], (unsigned long long)(s_odd ? (p - v1) : v1));
    }
}

static inline uint32_t h_subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }
static void mobius_32x32(uint32_t *T, uint32_t p) {
    for (int b = 0; b < 32; b++)
        for (int bit = 0; bit < 5; bit++)
            for (int w = 0; w < 32; w++)
                if (w & (1 << bit)) T[w*32+b] = h_subm(T[w*32+b], T[(w^(1<<bit))*32+b], p);
    for (int w = 0; w < 32; w++)
        for (int bit = 0; bit < 5; bit++)
            for (int b = 0; b < 32; b++)
                if (b & (1 << bit)) T[w*32+b] = h_subm(T[w*32+b], T[w*32+(b^(1<<bit))], p);
}

static void run_scalar_1d_gpu(
    const vector<FlatPlan> &plans, uint32_t p, uint32_t c, uint32_t mult_factor,
    vector<uint32_t> &h_N0, vector<uint32_t> &h_N1
) {
    size_t out_elems = (size_t)N_OUT * 1024;
    vector<SubsetTask> tasks; tasks.reserve(plans.size() * 16);
    for (uint32_t pi = 0; pi < (uint32_t)plans.size(); pi++) {
        int nsub = 1 << plans[pi].n_esc;
        for (int m = 0; m < nsub; m++) tasks.push_back({pi, (uint8_t)m});
    }
    FlatPlan *d_plans = nullptr; SubsetTask *d_tasks = nullptr; unsigned long long *d_N0 = nullptr, *d_N1 = nullptr;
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
        scalar_1d_pin_kernel<<<dim3(cnt, 32), 32>>>(d_plans, d_tasks + off, cnt, p, c, mult_factor, d_N0, d_N1);
    }
    CUDA_CHECK(cudaDeviceSynchronize());

    vector<unsigned long long> raw0(out_elems), raw1(out_elems);
    CUDA_CHECK(cudaMemcpy(raw0.data(), d_N0, out_elems * sizeof(unsigned long long), cudaMemcpyDeviceToHost));
    CUDA_CHECK(cudaMemcpy(raw1.data(), d_N1, out_elems * sizeof(unsigned long long), cudaMemcpyDeviceToHost));
    for (size_t i = 0; i < out_elems; i++) {
        h_N0[i] = (uint32_t)((h_N0[i] + raw0[i]) % p);
        h_N1[i] = (uint32_t)((h_N1[i] + raw1[i]) % p);
    }
    CUDA_CHECK(cudaFree(d_plans)); CUDA_CHECK(cudaFree(d_tasks));
    CUDA_CHECK(cudaFree(d_N0)); CUDA_CHECK(cudaFree(d_N1));
}

int main(int argc, char **argv) {
    init_tables();
    cudaDeviceProp prop; CUDA_CHECK(cudaGetDeviceProperties(&prop, 0));
    cerr << "GPU: " << prop.name << " (SMs=" << prop.multiProcessorCount << ")\n";
    string mode = (argc > 1) ? argv[1] : "--verify-kl";
    size_t out_elems = (size_t)N_OUT * 1024;

    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]);
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> hN0(out_elems, 0), hN1(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_scalar_1d_gpu(plans, p, c, 1, hN0, hN1);
        for (int oi = 0; oi < 3; oi++) { mobius_32x32(&hN0[oi*1024], p); mobius_32x32(&hN1[oi*1024], p); }
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "CUDA-1D-32x32-PIN (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
        for (int oi = 0; oi < 3; oi++) {
            uint64_t s0 = 0, s1 = 0;
            for (int s = 0; s < 1024; s++) { s0 = (s0 + hN0[oi*1024+s]) % p; s1 = (s1 + hN1[oi*1024+s]) % p; }
            cout << "  men=" << (26 + oi) << " tot0=" << s0 << " tot1=" << s1 << "\n";
        }
        return 0;
    }
    if (mode == "--bench-k") {
        int K = atoi(argv[2]), pi = atoi(argv[3]);
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans;
        for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, plans);
        long long nsub = 0; for (auto &pl : plans) nsub += (1LL << pl.n_esc);
        vector<uint32_t> hN0(out_elems, 0), hN1(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_scalar_1d_gpu(plans, p, c, 2, hN0, hN1);
        for (int oi = 0; oi < 3; oi++) { mobius_32x32(&hN0[oi*1024], p); mobius_32x32(&hN1[oi*1024], p); }
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "CUDA-1D-32x32-PIN K=" << K << " subs=" << nsub << " time=" << sec
             << "s (est full 32K 1-prime=" << (sec * 6586580.0 / nsub) << "s)\n";
        return 0;
    }
    if (mode == "--full") {
        int p_lo = atoi(argv[2]), p_hi = atoi(argv[3]);
        string pref = argv[4];
        vector<vector<FlatPlan>> K_plans(32);
        for (int ki = 0; ki < 32; ki++) {
            int K = sq(ki & 3, ki >> 2);
            for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, K_plans[ki]);
        }
        for (int pi = p_lo; pi <= p_hi; pi++) {
            uint32_t p = P29[pi], c = C29[pi];
            vector<uint32_t> hN0(out_elems, 0), hN1(out_elems, 0);
            auto t0 = chrono::steady_clock::now();
            for (int ki = 0; ki < 32; ki++) {
                run_scalar_1d_gpu(K_plans[ki], p, c, 2, hN0, hN1);
                if ((ki & 7) == 7) cerr << "  s1d p" << pi << ": " << (ki+1) << "/32 K in " << chrono::duration<double>(chrono::steady_clock::now()-t0).count() << "s\n";
            }
            for (int oi = 0; oi < 3; oi++) { mobius_32x32(&hN0[oi*1024], p); mobius_32x32(&hN1[oi*1024], p); }
            double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
            cerr << "DONE s1d p" << pi << " (" << p << ") in " << sec << "s\n";
            string fname = pref + "_p" + to_string(pi) + ".bin";
            ofstream ofs(fname, ios::binary);
            ofs.write(reinterpret_cast<const char*>(hN0.data()), out_elems * sizeof(uint32_t));
            ofs.write(reinterpret_cast<const char*>(hN1.data()), out_elems * sizeof(uint32_t));
            ofs.close();
        }
        return 0;
    }
    return 1;
}
