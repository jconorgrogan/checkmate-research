// scalar_2d_pin_metal.mm — Native Apple Silicon Metal 3 Port of scalar_2d_pin.cu!
// Pure-Scalar 2D (mW, mB) Q0 + Q1 (P_pairs) WITH 100%-Sound auto_cov + Exact 3-State K-Ray Pin Automaton (ord=3)!
//
// Compile:
//   clang++ -std=c++17 -O3 -framework Foundation -framework Metal scalar_2d_pin_metal.mm -o scalar_2d_pin_metal
// Usage:
//   ./scalar_2d_pin_metal --verify-kl 0 18 0 5
//   ./scalar_2d_pin_metal --bench-k 0 0 5
//   ./scalar_2d_pin_metal --full 5 4 6 s32_pin

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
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

static constexpr uint32_t P29[7] = {
    536870909U, 536870879U, 536870869U, 536870849U,
    536870839U, 536870837U, 536870819U
};
static constexpr uint32_t C29[7] = {3, 33, 43, 63, 73, 75, 93};

static constexpr int N_TARGETS = 18;
struct TargetCell { uint8_t mw, mb; };
static TargetCell h_TARGETS[N_TARGETS];

static void init_targets() {
    int idx = 0;
    for (int m = 24; m <= 26; m++)
        for (int w = max(0, m - 15); w <= min(15, m); w++)
            h_TARGETS[idx++] = {(uint8_t)w, (uint8_t)(m - w)};
    assert(idx == N_TARGETS);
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

struct SubsetTask { uint32_t plan_idx; uint32_t mask; };
struct Params { uint32_t num_tasks, kbits, p, c, mult_factor; };

static const char *MSL_SOURCE = R"MSL(
#include <metal_stdlib>
using namespace metal;

constant int T_P = 0, T_N = 1, T_BL = 2, T_BD = 3, T_R = 4, T_Q = 5;
constant int N_TARGETS = 18;

struct TargetCell { uchar mw, mb; };
struct FlatRay { uchar len, kind, true_end, sqs[7], w_dan[7], b_dan[7]; };
struct FlatPlan {
    uchar K, L, n_esc, w_fixed, n_rays, n_offray, n_combos, fixed_wp_sq;
    uchar combo_tmask[4];
    uchar w_allow[64], b_allow[64], w_cov[64][6], b_block[64];
    char  ray_of[64], pos_in_ray[64];
    uchar offray_sq[64];
    FlatRay rays[24];
};
struct SubsetTask { uint plan_idx; uint mask; };
struct Params { uint num_tasks, kbits, p, c, mult_factor; };

inline uint red32(uint t, uint p, uint c) { t = (t & 0x1fffffffu) + (t >> 29) * c; return t >= p ? t - p : t; }
inline uint red64(ulong t, uint p, uint c) {
    t = (t & 0x1fffffffUL) + (t >> 29) * c; t = (t & 0x1fffffffUL) + (t >> 29) * c;
    uint r = (uint)t; if (r >= p) r -= p; if (r >= p) r -= p; return r;
}
inline uint d_addm(uint a, uint b, uint p) { uint s = a + b; return s >= p ? s - p : s; }
inline uint d_subm(uint a, uint b, uint p) { return a >= b ? a - b : a + p - b; }

inline uchar d_mask_to_unit6(uint kbits, uint bm) {
    if (kbits == 3u) return (uchar)((1u<<T_P)|(1u<<T_N)|(1u<<T_R)|((bm&1u)?(1u<<T_BL):0u)|((bm&2u)?(1u<<T_BD):0u)|((bm&4u)?(1u<<T_Q):0u));
    if (kbits == 4u) return (uchar)((1u<<T_P)|(1u<<T_R)|((bm&1u)?(1u<<T_N):0u)|((bm&2u)?(1u<<T_BL):0u)|((bm&4u)?(1u<<T_BD):0u)|((bm&8u)?(1u<<T_Q):0u));
    return (uchar)((1u<<T_P)|((bm&1u)?(1u<<T_N):0u)|((bm&2u)?(1u<<T_R):0u)|((bm&4u)?(1u<<T_BL):0u)|((bm&8u)?(1u<<T_BD):0u)|((bm&16u)?(1u<<T_Q):0u));
}

kernel void q0_2d_pin_metal_kernel(
    device const FlatPlan *plans [[buffer(0)]],
    device const SubsetTask *tasks [[buffer(1)]],
    constant TargetCell *d_TARGETS [[buffer(2)]],
    constant Params &par [[buffer(3)]],
    device atomic_uint *out_N0_lo [[buffer(4)]],
    device atomic_uint *out_N0_hi [[buffer(5)]],
    uint2 tgid [[threadgroup_position_in_grid]],
    uint tid [[thread_index_in_threadgroup]]
) {
    uint task_idx = tgid.x;
    if (task_idx >= par.num_tasks) return;
    uint K = 1u << par.kbits;
    uint KK = K * K;
    uint wbm = tgid.y;
    uint bbm = tid;
    uint p = par.p, c = par.c;

    uchar wu = d_mask_to_unit6(par.kbits, wbm);
    device const FlatPlan &gP = plans[tasks[task_idx].plan_idx];

    uint combo_mult = 0;
    for (int ci = 0; ci < (int)gP.n_combos; ci++)
        if ((gP.combo_tmask[ci] & ~wu) == 0) combo_mult++;
    if (!combo_mult) return;
    uint cmult = combo_mult * par.mult_factor;

    threadgroup FlatPlan sP;
    threadgroup uchar sw_eff[64], sb_eff[64];
    threadgroup uchar swa_c[64], swd_c[64];
    threadgroup uchar s_mask, s_odd;

    {
        device const uint *src = (device const uint *)(&gP);
        threadgroup uint *dst = (threadgroup uint *)(&sP);
        uint nwords = (uint)(sizeof(FlatPlan) / 4);
        for (uint i = bbm; i < nwords; i += K) dst[i] = src[i];
        if (bbm == 0u) { s_mask = (uchar)tasks[task_idx].mask; s_odd = (uchar)(popcount(tasks[task_idx].mask) & 1u); }
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);

    {
        uchar mask = s_mask;
        for (uint s = bbm; s < 64u; s += K) {
            uchar we = 0, wa = sP.w_allow[s];
            if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & sP.w_cov[s][pt])) we |= (uchar)(1u << pt);
            sw_eff[s] = we;
            sb_eff[s] = (mask & sP.b_block[s]) ? 0 : sP.b_allow[s];
            swa_c[s] = (uchar)popcount((uint)(we & wu));
            swd_c[s] = 0;
        }
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);

    if (bbm == 0u) {
        for (int r = 0; r < (int)sP.n_rays; r++) if (sP.rays[r].kind == 2 || sP.rays[r].kind == 3)
            for (int i = 1; i < (int)sP.rays[r].len; i++) { int s = sP.rays[r].sqs[i]; swd_c[s] = (uchar)popcount((uint)(sw_eff[s] & sP.rays[r].w_dan[i] & wu)); }
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);

    uchar bu = d_mask_to_unit6(par.kbits, bbm);
    uchar ba_c[64], bd_c[64];
    for (int s = 0; s < 64; s++) { ba_c[s] = (uchar)popcount((uint)(sb_eff[s] & bu)); bd_c[s] = 0; }
    for (int r = 0; r < (int)sP.n_rays; r++) {
        if (sP.rays[r].kind == 1)
            for (int i = 1; i < (int)sP.rays[r].len; i++) { int s = sP.rays[r].sqs[i]; bd_c[s] = (uchar)popcount((uint)(sb_eff[s] & sP.rays[r].b_dan[i] & bu)); }
        else if (sP.rays[r].kind == 3)
            for (int i = 0; i < (int)sP.rays[r].len; i++) { int s = sP.rays[r].sqs[i]; bd_c[s] = (uchar)popcount((uint)(sb_eff[s] & sP.rays[r].b_dan[i] & bu)); }
    }

    int MW = 15 - (int)sP.w_fixed;
    int MB = 15;
    int Msum = 26 - (int)sP.w_fixed;

    uint Q0[15][16], ST[15][16], T1[15][16];
    for (int w = 0; w <= MW; w++) for (int b = 0; b <= MB; b++) Q0[w][b] = 0;
    Q0[0][0] = 1;
    int placed = 0;

    for (int r = 0; r < (int)sP.n_rays; r++) {
        FlatRay R = sP.rays[r];
        if (R.kind == 1 || R.kind == 2) {
            for (int w = 0; w <= MW; w++) {
                int limB = (MB < Msum - w) ? MB : (Msum - w);
                for (int b = 0; b <= limB; b++) ST[w][b] = Q0[w][b];
            }
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i]; placed++;
                uint wc = swa_c[s], bc = ba_c[s];
                uint wdn = (i > 0 && R.kind == 2) ? (uint)swd_c[s] : 0u;
                uint bdn = (i > 0 && R.kind == 1) ? (uint)bd_c[s] : 0u;
                int limW = (placed < MW) ? placed : MW;
                for (int w = limW; w >= 0; w--) {
                    int limB = placed - w; if (limB > MB) limB = MB; if (limB > Msum - w) limB = Msum - w;
                    for (int b = limB; b >= 0; b--) {
                        uint cur = Q0[w][b];
                        if (w && wc) cur = red32(cur + Q0[w-1][b] * wc, p, c);
                        if (w && wdn) cur = d_subm(cur, red32(ST[w-1][b] * wdn, p, c), p);
                        if (b && bc) cur = red32(cur + Q0[w][b-1] * bc, p, c);
                        if (b && bdn) cur = d_subm(cur, red32(ST[w][b-1] * bdn, p, c), p);
                        Q0[w][b] = cur;
                    }
                }
            }
        } else {
            for (int w = 0; w <= MW; w++) {
                int limB = (MB < Msum - w) ? MB : (Msum - w);
                for (int b = 0; b <= limB; b++) { ST[w][b] = Q0[w][b]; T1[w][b] = 0; }
            }
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i]; placed++;
                uint we = swa_c[s], wp = (i > 0) ? (uint)swd_c[s] : 0u;
                uint bp = bd_c[s], bs = ba_c[s] - bp;
                int limW = (placed < MW) ? placed : MW;
                for (int w = limW; w >= 0; w--) {
                    int limB = placed - w; if (limB > MB) limB = MB; if (limB > Msum - w) limB = Msum - w;
                    for (int b = limB; b >= 0; b--) {
                        uint cur = Q0[w][b];
                        if (w && we) cur = red32(cur + Q0[w-1][b] * we, p, c);
                        if (b && bs) cur = red32(cur + Q0[w][b-1] * bs, p, c);
                        if (w && wp) {
                            uint diff = d_subm(T1[w-1][b], ST[w-1][b], p);
                            cur = red32(cur + diff * wp, p, c);
                        }
                        Q0[w][b] = cur;
                        if (b && bp) T1[w][b] = red32(T1[w][b] + ST[w][b-1] * bp, p, c);
                    }
                }
            }
            if (!R.true_end) {
                for (int w = 0; w <= MW; w++) {
                    int limB = (MB < Msum - w) ? MB : (Msum - w);
                    for (int b = 0; b <= limB; b++) Q0[w][b] = d_addm(Q0[w][b], T1[w][b], p);
                }
            }
        }
    }
    for (int oi = 0; oi < (int)sP.n_offray; oi++) {
        int s = sP.offray_sq[oi]; placed++;
        uint wc = swa_c[s], bc = ba_c[s];
        int limW = (placed < MW) ? placed : MW;
        for (int w = limW; w >= 0; w--) {
            int limB = placed - w; if (limB > MB) limB = MB; if (limB > Msum - w) limB = Msum - w;
            for (int b = limB; b >= 0; b--) {
                uint cur = Q0[w][b];
                if (w && wc) cur = red32(cur + Q0[w-1][b] * wc, p, c);
                if (b && bc) cur = red32(cur + Q0[w][b-1] * bc, p, c);
                Q0[w][b] = cur;
            }
        }
    }

    uint slot = wbm * K + bbm;
    for (int ti = 0; ti < N_TARGETS; ti++) {
        int w = (int)d_TARGETS[ti].mw - sP.w_fixed, b = (int)d_TARGETS[ti].mb;
        if (w < 0 || w > MW || b > MB) continue;
        uint v0 = red64(ulong(Q0[w][b]) * cmult, p, c);
        uint idx = (uint)ti * KK + slot;
        if (v0) {
            uint addv = s_odd ? (p - v0) : v0;
            uint old_lo = atomic_fetch_add_explicit(&out_N0_lo[idx], addv, memory_order_relaxed);
            if (old_lo + addv < old_lo) atomic_fetch_add_explicit(&out_N0_hi[idx], 1u, memory_order_relaxed);
        }
    }
}
)MSL";

static inline uint32_t h_subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }
static void mobius_scalar_2d(uint32_t *T, int kbits, uint32_t p) {
    int K = 1 << kbits;
    for (int b = 0; b < K; b++)
        for (int bit = 0; bit < kbits; bit++)
            for (int w = 0; w < K; w++)
                if (w & (1 << bit)) T[w*K+b] = h_subm(T[w*K+b], T[(w^(1<<bit))*K+b], p);
    for (int w = 0; w < K; w++)
        for (int bit = 0; bit < kbits; bit++)
            for (int b = 0; b < K; b++)
                if (b & (1 << bit)) T[w*K+b] = h_subm(T[w*K+b], T[w*K+(b^(1<<bit))], p);
}

struct MetalCtx { id<MTLDevice> dev; id<MTLCommandQueue> q; id<MTLComputePipelineState> pso; id<MTLBuffer> b_targets; };

static void run_scalar_2d_metal(
    MetalCtx &ctx, const vector<FlatPlan> &plans, int kbits, uint32_t p, uint32_t c, uint32_t mult_factor,
    vector<uint32_t> &h_N0
) {
    @autoreleasepool {
        int K = 1 << kbits, KK = K * K;
        size_t out_elems = (size_t)N_TARGETS * KK;
        vector<SubsetTask> tasks; tasks.reserve(plans.size() * 16);
        for (uint32_t pi = 0; pi < (uint32_t)plans.size(); pi++) {
            int nsub = 1 << plans[pi].n_esc;
            for (int m = 0; m < nsub; m++) tasks.push_back({pi, (uint32_t)m});
        }
        id<MTLBuffer> b_plans = [ctx.dev newBufferWithBytes:plans.data() length:plans.size()*sizeof(FlatPlan) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_n0_lo = [ctx.dev newBufferWithLength:out_elems*sizeof(uint32_t) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_n0_hi = [ctx.dev newBufferWithLength:out_elems*sizeof(uint32_t) options:MTLResourceStorageModeShared];
        memset([b_n0_lo contents], 0, out_elems * sizeof(uint32_t));
        memset([b_n0_hi contents], 0, out_elems * sizeof(uint32_t));

        const int CHUNK = 8192;
        for (int off = 0; off < (int)tasks.size(); off += CHUNK) {
            int cnt = min(CHUNK, (int)tasks.size() - off);
            id<MTLBuffer> b_tasks = [ctx.dev newBufferWithBytes:&tasks[off] length:cnt*sizeof(SubsetTask) options:MTLResourceStorageModeShared];
            Params par{(uint32_t)cnt, (uint32_t)kbits, p, c, mult_factor};
            id<MTLCommandBuffer> cb = [ctx.q commandBuffer];
            id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
            [enc setComputePipelineState:ctx.pso];
            [enc setBuffer:b_plans offset:0 atIndex:0];
            [enc setBuffer:b_tasks offset:0 atIndex:1];
            [enc setBuffer:ctx.b_targets offset:0 atIndex:2];
            [enc setBytes:&par length:sizeof(par) atIndex:3];
            [enc setBuffer:b_n0_lo offset:0 atIndex:4];
            [enc setBuffer:b_n0_hi offset:0 atIndex:5];
            [enc dispatchThreadgroups:MTLSizeMake(cnt, K, 1) threadsPerThreadgroup:MTLSizeMake(K, 1, 1)];
            [enc endEncoding];
            [cb commit];
            [cb waitUntilCompleted];
            if ([cb status] == MTLCommandBufferStatusError) {
                fprintf(stderr, "Metal error: %s\n", [[[cb error] localizedDescription] UTF8String]);
                exit(1);
            }
        }
        uint32_t *n0l = (uint32_t*)[b_n0_lo contents], *n0h = (uint32_t*)[b_n0_hi contents];
        for (size_t i = 0; i < out_elems; i++) {
            uint64_t r0 = ((uint64_t)n0h[i] << 32) | n0l[i];
            h_N0[i] = (uint32_t)((h_N0[i] + r0) % p);
        }
    }
}

int main(int argc, char **argv) {
    init_tables(); init_targets();
    MetalCtx ctx;
    ctx.dev = MTLCreateSystemDefaultDevice();
    ctx.q = [ctx.dev newCommandQueue];
    NSError *err = nil;
    MTLCompileOptions *opts = [[MTLCompileOptions alloc] init];
    opts.languageVersion = MTLLanguageVersion3_0;
    id<MTLLibrary> lib = [ctx.dev newLibraryWithSource:[NSString stringWithUTF8String:MSL_SOURCE] options:opts error:&err];
    if (!lib) { fprintf(stderr, "Metal compile err:\n%s\n", [[err localizedDescription] UTF8String]); return 1; }
    id<MTLFunction> fn = [lib newFunctionWithName:@"q0_2d_pin_metal_kernel"];
    ctx.pso = [ctx.dev newComputePipelineStateWithFunction:fn error:&err];
    if (!ctx.pso) { fprintf(stderr, "PSO err: %s\n", [[err localizedDescription] UTF8String]); return 1; }
    ctx.b_targets = [ctx.dev newBufferWithBytes:h_TARGETS length:sizeof(h_TARGETS) options:MTLResourceStorageModeShared];
    cerr << "Metal GPU: " << [[ctx.dev name] UTF8String] << " (maxThreadsPerTG=" << [ctx.pso maxTotalThreadsPerThreadgroup] << ")\n";

    string mode = (argc > 1) ? argv[1] : "--verify-kl";
    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]), kbits = atoi(argv[5]);
        int KK = 1 << (2 * kbits); size_t out_elems = (size_t)N_TARGETS * KK;
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> hN0(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_scalar_2d_metal(ctx, plans, kbits, p, c, 1, hN0);
        for (int ti = 0; ti < N_TARGETS; ti++) { mobius_scalar_2d(&hN0[ti*KK], kbits, p); }
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "METAL-Q0-2D-PIN kbits=" << kbits << " (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
        for (int men = 26; men <= 28; men++) {
            uint64_t s0 = 0;
            for (int ti = 0; ti < N_TARGETS; ti++) if (h_TARGETS[ti].mw + h_TARGETS[ti].mb == men - 2)
                for (int s = 0; s < KK; s++) s0 = (s0 + hN0[ti*KK+s]) % p;
            cout << "  men=" << men << " tot0=" << s0  << "\n";
        }
        return 0;
    }
    if (mode == "--bench-k") {
        int K = atoi(argv[2]), pi = atoi(argv[3]), kbits = atoi(argv[4]);
        int KK = 1 << (2 * kbits); size_t out_elems = (size_t)N_TARGETS * KK;
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans;
        for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, plans);
        long long nsub = 0; for (auto &pl : plans) nsub += (1LL << pl.n_esc);
        vector<uint32_t> hN0(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_scalar_2d_metal(ctx, plans, kbits, p, c, 2, hN0);
        for (int ti = 0; ti < N_TARGETS; ti++) { mobius_scalar_2d(&hN0[ti*KK], kbits, p); }
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "METAL-Q0-2D-PIN K=" << K << " kbits=" << kbits << " subs=" << nsub << " time=" << sec
             << "s (est full 32K 1-prime=" << (sec * 6586580.0 / nsub) << "s)\n";
        return 0;
    }
    if (mode == "--full") {
        int kbits = atoi(argv[2]), p_lo = atoi(argv[3]), p_hi = atoi(argv[4]);
        string pref = argv[5];
        int KK = 1 << (2 * kbits); size_t out_elems = (size_t)N_TARGETS * KK;
        vector<vector<FlatPlan>> K_plans(32);
        for (int ki = 0; ki < 32; ki++) {
            int K = sq(ki & 3, ki >> 2);
            for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, K_plans[ki]);
        }
        for (int pi = p_lo; pi <= p_hi; pi++) {
            uint32_t p = P29[pi], c = C29[pi];
            vector<uint32_t> hN0(out_elems, 0);
            auto t0 = chrono::steady_clock::now();
            for (int ki = 0; ki < 32; ki++) {
                run_scalar_2d_metal(ctx, K_plans[ki], kbits, p, c, 2, hN0);
                if ((ki & 7) == 7) cerr << "  s" << (1<<kbits) << " p" << pi << ": " << (ki+1) << "/32 K in " << chrono::duration<double>(chrono::steady_clock::now()-t0).count() << "s\n";
            }
            for (int ti = 0; ti < N_TARGETS; ti++) { mobius_scalar_2d(&hN0[ti*KK], kbits, p); }
            double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
            cerr << "DONE s" << (1<<kbits) << " p" << pi << " (" << p << ") in " << sec << "s\n";
            string fname = pref + "_p" + to_string(pi) + ".bin";
            ofstream ofs(fname, ios::binary);
            ofs.write(reinterpret_cast<const char*>(hN0.data()), out_elems * sizeof(uint32_t));
            ofs.close();
        }
        return 0;
    }
    return 1;
}
