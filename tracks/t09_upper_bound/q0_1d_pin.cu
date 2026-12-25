// q0_1d_pin.cu — Exact 72x72 Q0-1D CUDA Engine WITH 100%-Sound auto_cov + 3-State K-Ray Pin Automaton (ord=3)!
// Computes exact 72x72 original-officer deficit counts N0[men][iw][ib] for men = 26, 27, 28
// modulo 7 verified 29-bit primes P29[0..6].
//
// Compile:
//   nvcc -O3 -std=c++17 -arch=native q0_1d_pin.cu -o q0_1d_pin
// Usage:
//   ./q0_1d_pin --verify-kl 0 18 0
//   ./q0_1d_pin --bench-k 0 0
//   ./q0_1d_pin --full 0 6 q0_1d_pin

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
static constexpr int MAX_M = 26;
static constexpr int N_OUT = 3; // men = 26, 27, 28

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
struct FixedCombo { uint8_t cnt[6]; };
struct alignas(4) FlatPlan {
    uint8_t K, L, n_esc, w_fixed, n_rays, n_offray, n_combos, n_free;
    uint8_t w_allow[64], b_allow[64], w_cov[64][6], b_block[64];
    uint8_t offray_sq[64];
    FlatRay rays[24];
    FixedCombo combos[4];
};
static_assert(sizeof(FlatPlan) % 4 == 0, "FlatPlan 4-byte aligned");

static void build_flat_plan(
    int K, int L, bool is_single, int x1, int x2,
    uint8_t t1_mask5, uint8_t t2_mask5, uint64_t forced_empty, uint64_t auto_cov, FlatPlan &P
) {
    memset(&P, 0, sizeof(P));
    P.K = K; P.L = L; P.w_fixed = is_single ? 1 : 2;
    P.n_combos = 0;
    for (int pt1 = 0; pt1 < 5; pt1++) if ((t1_mask5 >> pt1) & 1) {
        if (is_single) { FixedCombo fc{}; fc.cnt[pt5_to_pt6(pt1, x1)] = 1; P.combos[P.n_combos++] = fc; }
        else for (int pt2 = 0; pt2 < 5; pt2++) if ((t2_mask5 >> pt2) & 1) {
            FixedCombo fc{}; fc.cnt[pt5_to_pt6(pt1, x1)]++; fc.cnt[pt5_to_pt6(pt2, x2)]++; P.combos[P.n_combos++] = fc;
        }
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

    // Ray order = 3 (strictly best for men=25..32!): K-pin (has_bdef) -> L-rays -> K-nopin -> def-rays!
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
            bool diag = is_diag_dir(d);
            bool has_bdef = false, has_wdan = false;
            for (int i = 0; i < rlen; i++) {
                if (b_def[sqs[i]]) has_bdef = true;
                if (i > 0 && (w_al[sqs[i]] & slider_mask6(sqs[i], diag))) has_wdan = true;
            }
            if (!has_bdef && !has_wdan) continue;
            if (want_pin) {
                if (!(has_bdef && is_single)) continue;
                if (rlen < 2 && hit_used) continue;
                assert(P.n_rays < 24);
                FlatRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 3; R.true_end = hit_used ? 0 : 1;
                for (int i = 0; i < rlen; i++) {
                    int s = sqs[i]; used |= 1ULL << s; R.sqs[i] = s;
                    R.w_dan[i] = (i > 0) ? (w_al[s] & slider_mask6(s, diag)) : 0;
                    R.b_dan[i] = b_def[s];
                }
            } else {
                if (has_bdef && is_single) continue;
                if (rlen >= 2 && has_wdan) {
                    assert(P.n_rays < 24);
                    FlatRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 2; R.true_end = 0;
                    for (int i = 0; i < rlen; i++) {
                        int s = sqs[i]; used |= 1ULL << s; R.sqs[i] = s;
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
        assert(P.n_rays < 24);
        FlatRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 1; R.true_end = 0;
        for (int i = 0; i < rlen; i++) {
            int s = sqs[i]; used |= 1ULL << s; R.sqs[i] = s;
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
            assert(P.n_rays < 24);
            FlatRay &R = P.rays[P.n_rays++]; R.len = rlen; R.kind = 1; R.true_end = 0;
            for (int i = 0; i < rlen; i++) {
                int s = sqs[i]; used |= 1ULL << s; R.sqs[i] = s;
                R.w_dan[i] = 0; R.b_dan[i] = (i > 0 && !((pin >> s) & 1)) ? (b_al[s] & slider_mask6(s, diag)) : 0;
            }
        }
    }

    P.n_offray = 0; P.n_free = 0;
    for (int s = 0; s < 64; s++) {
        P.w_allow[s] = w_al[s]; P.b_allow[s] = b_al[s]; P.b_block[s] = 0;
        if ((fixed_mask >> s) & 1) continue;
        P.n_free++;
        if (!((used >> s) & 1)) P.offray_sq[P.n_offray++] = s;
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

struct LaneInfo {
    uint8_t wbm, bbm, w_unit, b_unit;
    int8_t  bit_WN, bit_WR, bit_BN, bit_BR;
    uint8_t sz, lane, grp_base, ib_slot;
};
__constant__ LaneInfo d_LANES[5184];
static LaneInfo h_LANES[5184];

__host__ __device__ static inline int idx72(int n, int r, int bl, int bd, int q) {
    return ((((n * 3 + r) * 2 + bl) * 2 + bd) * 2 + q);
}

static void init_lanes() {
    int out = 0;
    for (int nr_mask = 0; nr_mask < 16; nr_mask++) {
        int wN = (nr_mask >> 0) & 1, wR = (nr_mask >> 1) & 1;
        int bN = (nr_mask >> 2) & 1, bR = (nr_mask >> 3) & 1;
        int nb = (!wN) + (!wR) + (!bN) + (!bR), sz = 1 << nb, b_idx = 0;
        int8_t bit_WN = !wN ? b_idx++ : -1, bit_WR = !wR ? b_idx++ : -1;
        int8_t bit_BN = !bN ? b_idx++ : -1, bit_BR = !bR ? b_idx++ : -1;
        for (int w3 = 0; w3 < 8; w3++) {
            int wBL = (w3>>0)&1, wBD = (w3>>1)&1, wQ = (w3>>2)&1;
            int wbm = wN | (wR<<1) | (wBL<<2) | (wBD<<3) | (wQ<<4);
            uint8_t w_u = (1<<T_P)|(wN?(1<<T_N):0)|(wR?(1<<T_R):0)|(wBL?(1<<T_BL):0)|(wBD?(1<<T_BD):0)|(wQ?(1<<T_Q):0);
            for (int b3 = 0; b3 < 8; b3++) {
                int bBL = (b3>>0)&1, bBD = (b3>>1)&1, bQ = (b3>>2)&1;
                int bbm = bN | (bR<<1) | (bBL<<2) | (bBD<<3) | (bQ<<4);
                uint8_t b_u = (1<<T_P)|(bN?(1<<T_N):0)|(bR?(1<<T_R):0)|(bBL?(1<<T_BL):0)|(bBD?(1<<T_BD):0)|(bQ?(1<<T_Q):0);
                int gbase = out & 31;
                for (int lane = 0; lane < sz; lane++) {
                    int nB = bN ? 2 : ((bit_BN >= 0 && ((lane >> bit_BN) & 1)) ? 1 : 0);
                    int rB = bR ? 2 : ((bit_BR >= 0 && ((lane >> bit_BR) & 1)) ? 1 : 0);
                    h_LANES[out++] = {(uint8_t)wbm, (uint8_t)bbm, w_u, b_u, bit_WN, bit_WR, bit_BN, bit_BR, (uint8_t)sz, (uint8_t)lane, (uint8_t)gbase, (uint8_t)idx72(nB, rB, bBL, bBD, bQ)};
                }
            }
        }
    }
    assert(out == 5184);
}

struct SubsetTask { uint32_t plan_idx; uint8_t mask; };

__device__ __forceinline__ uint32_t red32(uint32_t t, uint32_t p, uint32_t c) {
    t = (t & 0x1fffffffU) + (t >> 29) * c;
    return t >= p ? t - p : t;
}
__device__ __forceinline__ uint32_t d_addm(uint32_t a, uint32_t b, uint32_t p) { uint32_t s = a + b; return s >= p ? s - p : s; }
__device__ __forceinline__ uint32_t d_subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }

__device__ __forceinline__ uint32_t warp_lin_add_wb(
    uint32_t dst, uint32_t prev,
    uint32_t wc0, uint32_t bc0, uint32_t cWN, uint32_t cWR, uint32_t cBN, uint32_t cBR,
    const LaneInfo &li, uint32_t p, uint32_t c
) {
    uint32_t acc = dst + prev * wc0;
    if (li.bit_WN >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_WN); if (cWN && (li.lane & (1 << li.bit_WN))) acc += v; }
    if (li.bit_WR >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_WR); if (cWR && (li.lane & (1 << li.bit_WR))) acc += v; }
    acc = red32(acc, p, c) + prev * bc0;
    if (li.bit_BN >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_BN); if (cBN && (li.lane & (1 << li.bit_BN))) acc += v; }
    if (li.bit_BR >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, prev, 1 << li.bit_BR); if (cBR && (li.lane & (1 << li.bit_BR))) acc += v; }
    return red32(acc, p, c);
}

__device__ __forceinline__ uint32_t warp_lin_add_1c(
    uint32_t dst, uint32_t a, uint32_t c0, int8_t b1, uint32_t c1, int8_t b2, uint32_t c2,
    uint8_t lane, uint32_t p, uint32_t c
) {
    uint32_t acc = dst + a * c0;
    if (b1 >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, a, 1 << b1); if (c1 && (lane & (1 << b1))) acc += v; }
    if (b2 >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, a, 1 << b2); if (c2 && (lane & (1 << b2))) acc += v; }
    return red32(acc, p, c);
}

__device__ __forceinline__ uint32_t warp_lin_sub_1c(
    uint32_t dst, uint32_t a, uint32_t c0, int8_t b1, uint32_t c1, int8_t b2, uint32_t c2,
    uint8_t lane, uint32_t p, uint32_t c
) {
    uint32_t sub_v = a * c0;
    if (b1 >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, a, 1 << b1); if (c1 && (lane & (1 << b1))) sub_v += v; }
    if (b2 >= 0) { uint32_t v = __shfl_xor_sync(0xffffffffU, a, 1 << b2); if (c2 && (lane & (1 << b2))) sub_v += v; }
    return d_subm(dst, red32(sub_v, p, c), p);
}

__device__ __forceinline__ void d_sq_lin_wb(
    uint8_t we, uint8_t be, const LaneInfo &li,
    uint32_t &wc0, uint32_t &bc0, uint32_t &cWN, uint32_t &cWR, uint32_t &cBN, uint32_t &cBR
) {
    wc0 = __popc(we & li.w_unit); bc0 = __popc(be & li.b_unit);
    cWN = (li.bit_WN >= 0 && ((we >> T_N) & 1)) ? 1U : 0U;
    cWR = (li.bit_WR >= 0 && ((we >> T_R) & 1)) ? 1U : 0U;
    cBN = (li.bit_BN >= 0 && ((be >> T_N) & 1)) ? 1U : 0U;
    cBR = (li.bit_BR >= 0 && ((be >> T_R) & 1)) ? 1U : 0U;
}

__device__ __forceinline__ void d_sq_lin_1c(uint8_t eff, uint8_t unit, int8_t bN, int8_t bR, uint32_t &c0, uint32_t &cN, uint32_t &cR) {
    c0 = __popc(eff & unit);
    cN = (bN >= 0 && ((eff >> T_N) & 1)) ? 1U : 0U;
    cR = (bR >= 0 && ((eff >> T_R) & 1)) ? 1U : 0U;
}

// Grid: (num_tasks, 162) | Block: 32 threads (1 warp) -> 162 * 32 = 5,184 threads! (8.0 KB smem + Cycle-1 block early exit!)
__global__ __launch_bounds__(32, 8) void q0_1d_pin_kernel(
    const FlatPlan * __restrict__ plans,
    const SubsetTask * __restrict__ tasks,
    int num_tasks,
    uint32_t p, uint32_t c,
    uint32_t mult_factor,
    unsigned long long * __restrict__ out_N0
) {
    int task_idx = blockIdx.x;
    if (task_idx >= num_tasks) return;
    int lx = threadIdx.x;
    int global_lane_tid = blockIdx.y * 32 + lx;
    LaneInfo li = d_LANES[global_lane_tid];
    const FlatPlan &gP = plans[tasks[task_idx].plan_idx];

    // INSTANT CYCLE-1 BLOCK-LEVEL EARLY EXIT BEFORE ANY SMEM COPY!
    {
        bool wN = (li.wbm >> 0) & 1, wR = (li.wbm >> 1) & 1;
        bool wBL = (li.wbm >> 2) & 1, wBD = (li.wbm >> 3) & 1, wQ = (li.wbm >> 4) & 1;
        bool dead = true;
        int nc = (int)gP.n_combos;
        for (int ci = 0; ci < nc; ci++) {
            const FixedCombo &fc = gP.combos[ci];
            if ((!wBL && fc.cnt[T_BL]) || (!wBD && fc.cnt[T_BD]) || (!wQ && fc.cnt[T_Q])) continue;
            if (!wN && fc.cnt[T_N] >= 2) continue;
            if (!wR && fc.cnt[T_R] >= 2) continue;
            dead = false; break;
        }
        if (__all_sync(0xffffffffU, dead)) return;
    }

    __shared__ FlatPlan sP;
    __shared__ uint8_t sw_eff[64], sb_eff[64];
    __shared__ uint8_t s_mask, s_odd;
    __shared__ uint32_t sm_ST[MAX_M * 32];
    __shared__ uint32_t sm_PN[MAX_M * 32];

    {
        const uint32_t *src = reinterpret_cast<const uint32_t*>(&gP);
        uint32_t *dst = reinterpret_cast<uint32_t*>(&sP);
        int nwords = (int)(sizeof(FlatPlan) / 4);
        for (int i = lx; i < nwords; i += 32) dst[i] = src[i];
        if (lx == 0) { s_mask = tasks[task_idx].mask; s_odd = __popc((unsigned)s_mask) & 1; }
    }
    __syncwarp();

    {
        uint8_t mask = s_mask;
        for (int s = lx; s < 64; s += 32) {
            uint8_t we = 0, wa = sP.w_allow[s];
            if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & sP.w_cov[s][pt])) we |= (1 << pt);
            sw_eff[s] = we;
            sb_eff[s] = (mask & sP.b_block[s]) ? 0 : sP.b_allow[s];
        }
    }
    __syncwarp();

    uint32_t Q0[MAX_M];
    #pragma unroll
    for (int m = 0; m < MAX_M; m++) Q0[m] = 0;
    if (li.lane == 0) Q0[0] = 1;

    int min_need = 24 - (int)sP.w_fixed;
    int tot_free = (int)sP.n_free;
    int placed = 0;

    for (int r = 0; r < (int)sP.n_rays; r++) {
        const FlatRay &R = sP.rays[r];
        if (R.kind == 1 || R.kind == 2) {
            #pragma unroll
            for (int m = 0; m < MAX_M; m++) sm_ST[m * 32 + lx] = Q0[m];
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i];
                placed++;
                int lo_m = min_need - (tot_free - placed); if (lo_m < 1) lo_m = 1;
                int hi_m = (placed < MAX_M - 1) ? placed : (MAX_M - 1);
                uint32_t wc0, bc0, cWN, cWR, cBN, cBR;
                d_sq_lin_wb(sw_eff[s], sb_eff[s], li, wc0, bc0, cWN, cWR, cBN, cBR);
                uint32_t d0 = 0, dN = 0, dR = 0;
                if (i > 0) {
                    if (R.kind == 2) d_sq_lin_1c(sw_eff[s] & R.w_dan[i], li.w_unit, li.bit_WN, li.bit_WR, d0, dN, dR);
                    else             d_sq_lin_1c(sb_eff[s] & R.b_dan[i], li.b_unit, li.bit_BN, li.bit_BR, d0, dN, dR);
                }
                for (int m = MAX_M - 1; m >= 1; m--) {
                    if (m >= lo_m && m <= hi_m) {
                        uint32_t cur = warp_lin_add_wb(Q0[m], Q0[m - 1], wc0, bc0, cWN, cWR, cBN, cBR, li, p, c);
                        if (i > 0) {
                            if (R.kind == 2) cur = warp_lin_sub_1c(cur, sm_ST[(m - 1) * 32 + lx], d0, li.bit_WN, dN, li.bit_WR, dR, li.lane, p, c);
                            else             cur = warp_lin_sub_1c(cur, sm_ST[(m - 1) * 32 + lx], d0, li.bit_BN, dN, li.bit_BR, dR, li.lane, p, c);
                        }
                        Q0[m] = cur;
                    }
                }
            }
        } else { // kind == 3: Fast T = E + Dn formulation (1 warp_lin_add_wb + conditional wpin/bpin!)
            #pragma unroll
            for (int m = 0; m < MAX_M; m++) {
                sm_ST[m * 32 + lx] = Q0[m]; // E (constant)
                sm_PN[m * 32 + lx] = 0;     // Pn
            }
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i];
                placed++;
                int lo_m = min_need - (tot_free - placed); if (lo_m < 1) lo_m = 1;
                int hi_m = (placed < MAX_M - 1) ? placed : (MAX_M - 1);
                uint8_t we = sw_eff[s], be = sb_eff[s];
                uint8_t wpin = (i > 0) ? (we & R.w_dan[i]) : 0;
                uint8_t bpin = be & R.b_dan[i];
                uint8_t bsafe = be & ~bpin;

                uint32_t wc0, bc0, cWN, cWR, cBN, cBR;
                d_sq_lin_wb(we, bsafe, li, wc0, bc0, cWN, cWR, cBN, cBR);
                uint32_t wp0 = 0, wpN = 0, wpR = 0, bp0 = 0, bpN = 0, bpR = 0;
                if (wpin) d_sq_lin_1c(wpin, li.w_unit, li.bit_WN, li.bit_WR, wp0, wpN, wpR);
                if (bpin) d_sq_lin_1c(bpin, li.b_unit, li.bit_BN, li.bit_BR, bp0, bpN, bpR);

                for (int m = MAX_M - 1; m >= 1; m--) {
                    if (m >= lo_m && m <= hi_m) {
                        uint32_t cur = warp_lin_add_wb(Q0[m], Q0[m - 1], wc0, bc0, cWN, cWR, cBN, cBR, li, p, c);
                        if (wpin) {
                            uint32_t diff = d_subm(sm_PN[(m - 1) * 32 + lx], sm_ST[(m - 1) * 32 + lx], p);
                            cur = warp_lin_add_1c(cur, diff, wp0, li.bit_WN, wpN, li.bit_WR, wpR, li.lane, p, c);
                        }
                        Q0[m] = cur;
                        if (bpin) {
                            uint32_t pn = sm_PN[m * 32 + lx];
                            sm_PN[m * 32 + lx] = warp_lin_add_1c(pn, sm_ST[(m - 1) * 32 + lx], bp0, li.bit_BN, bpN, li.bit_BR, bpR, li.lane, p, c);
                        }
                    }
                }
            }
            if (!R.true_end) {
                #pragma unroll
                for (int m = 0; m < MAX_M; m++) Q0[m] = d_addm(Q0[m], sm_PN[m * 32 + lx], p);
            }
        }
    }

    for (int oi = 0; oi < (int)sP.n_offray; oi++) {
        int s = sP.offray_sq[oi];
        placed++;
        int lo_m = min_need - (tot_free - placed); if (lo_m < 1) lo_m = 1;
        int hi_m = (placed < MAX_M - 1) ? placed : (MAX_M - 1);
        uint32_t wc0, bc0, cWN, cWR, cBN, cBR;
        d_sq_lin_wb(sw_eff[s], sb_eff[s], li, wc0, bc0, cWN, cWR, cBN, cBR);
        for (int m = MAX_M - 1; m >= 1; m--) {
            if (m >= lo_m && m <= hi_m)
                Q0[m] = warp_lin_add_wb(Q0[m], Q0[m - 1], wc0, bc0, cWN, cWR, cBN, cBR, li, p, c);
        }
    }

    bool wN = (li.wbm >> 0) & 1, wR = (li.wbm >> 1) & 1;
    bool wBL = (li.wbm >> 2) & 1, wBD = (li.wbm >> 3) & 1, wQ = (li.wbm >> 4) & 1;
    int nW_free = (li.bit_WN >= 0 && ((li.lane >> li.bit_WN) & 1)) ? 1 : 0;
    int rW_free = (li.bit_WR >= 0 && ((li.lane >> li.bit_WR) & 1)) ? 1 : 0;

    uint32_t outs[3] = {0, 0, 0};
    int m0 = 24 - (int)sP.w_fixed;
    #pragma unroll
    for (int m = 22; m <= 25; m++) {
        if (m == m0)     outs[0] = Q0[m];
        if (m == m0 + 1) outs[1] = Q0[m];
        if (m == m0 + 2) outs[2] = Q0[m];
    }

    for (int ci = 0; ci < (int)sP.n_combos; ci++) {
        const FixedCombo &fc = sP.combos[ci];
        if ((!wBL && fc.cnt[T_BL]) || (!wBD && fc.cnt[T_BD]) || (!wQ && fc.cnt[T_Q])) continue;
        int nW = wN ? 2 : (fc.cnt[T_N] + nW_free);
        int rW = wR ? 2 : (fc.cnt[T_R] + rW_free);
        if (!wN && nW >= 2) continue;
        if (!wR && rW >= 2) continue;
        int slot = idx72(nW, rW, wBL, wBD, wQ) * 72 + (int)li.ib_slot;
        for (int oi = 0; oi < 3; oi++) {
            uint32_t v0 = outs[oi];
            if (mult_factor == 2) v0 = d_addm(v0, v0, p);
            if (v0) atomicAdd(&out_N0[oi * 5184 + slot], (unsigned long long)(s_odd ? (p - v0) : v0));
        }
    }
}

static inline uint32_t h_subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }
static void mobius_72x72_host(uint32_t *T, uint32_t p) {
    auto tf = [&](bool is_w) {
        for (int o = 0; o < 72; o++) {
            auto g = [&](int i) -> uint32_t& { return is_w ? T[i * 72 + o] : T[o * 72 + i]; };
            for (int n = 0; n < 3; n++) for (int r = 0; r < 3; r++) {
                for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) g(idx72(n,r,bl,bd,1)) = h_subm(g(idx72(n,r,bl,bd,1)), g(idx72(n,r,bl,bd,0)), p);
                for (int bl = 0; bl < 2; bl++) for (int q = 0; q < 2; q++) g(idx72(n,r,bl,1,q)) = h_subm(g(idx72(n,r,bl,1,q)), g(idx72(n,r,bl,0,q)), p);
                for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) g(idx72(n,r,1,bd,q)) = h_subm(g(idx72(n,r,1,bd,q)), g(idx72(n,r,0,bd,q)), p);
            }
            for (int n = 0; n < 3; n++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = g(idx72(n,2,bl,bd,q)); v2 = h_subm(v2, g(idx72(n,0,bl,bd,q)), p); v2 = h_subm(v2, g(idx72(n,1,bl,bd,q)), p);
            }
            for (int r = 0; r < 3; r++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = g(idx72(2,r,bl,bd,q)); v2 = h_subm(v2, g(idx72(0,r,bl,bd,q)), p); v2 = h_subm(v2, g(idx72(1,r,bl,bd,q)), p);
            }
        }
    };
    tf(true); tf(false);
}

static void run_q0_1d_gpu(
    const vector<FlatPlan> &plans, uint32_t p, uint32_t c, uint32_t mult_factor, vector<uint32_t> &h_N0
) {
    vector<SubsetTask> tasks;
    tasks.reserve(plans.size() * 16);
    for (uint32_t pi = 0; pi < (uint32_t)plans.size(); pi++) {
        int nsub = 1 << plans[pi].n_esc;
        for (int m = 0; m < nsub; m++) tasks.push_back({pi, (uint8_t)m});
    }
    size_t out_elems = (size_t)N_OUT * 5184;
    FlatPlan *d_plans = nullptr; SubsetTask *d_tasks = nullptr; unsigned long long *d_N0 = nullptr;
    CUDA_CHECK(cudaMalloc(&d_plans, plans.size() * sizeof(FlatPlan)));
    CUDA_CHECK(cudaMalloc(&d_tasks, tasks.size() * sizeof(SubsetTask)));
    CUDA_CHECK(cudaMalloc(&d_N0, out_elems * sizeof(unsigned long long)));
    CUDA_CHECK(cudaMemcpy(d_plans, plans.data(), plans.size() * sizeof(FlatPlan), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d_tasks, tasks.data(), tasks.size() * sizeof(SubsetTask), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemset(d_N0, 0, out_elems * sizeof(unsigned long long)));

    const int CHUNK = 32768;
    for (int off = 0; off < (int)tasks.size(); off += CHUNK) {
        int cnt = min(CHUNK, (int)tasks.size() - off);
        q0_1d_pin_kernel<<<dim3(cnt, 162), 32>>>(d_plans, d_tasks + off, cnt, p, c, mult_factor, d_N0);
    }
    CUDA_CHECK(cudaDeviceSynchronize());

    vector<unsigned long long> raw0(out_elems);
    CUDA_CHECK(cudaMemcpy(raw0.data(), d_N0, out_elems * sizeof(unsigned long long), cudaMemcpyDeviceToHost));
    for (size_t i = 0; i < out_elems; i++) h_N0[i] = (uint32_t)((h_N0[i] + raw0[i]) % p);
    CUDA_CHECK(cudaFree(d_plans)); CUDA_CHECK(cudaFree(d_tasks)); CUDA_CHECK(cudaFree(d_N0));
}

int main(int argc, char **argv) {
    init_tables(); init_lanes();
    CUDA_CHECK(cudaMemcpyToSymbol(d_LANES, h_LANES, sizeof(h_LANES)));
    cudaDeviceProp prop; CUDA_CHECK(cudaGetDeviceProperties(&prop, 0));
    cerr << "GPU: " << prop.name << " (SMs=" << prop.multiProcessorCount << ")\n";

    string mode = (argc > 1) ? argv[1] : "--bench-k";
    size_t out_elems = (size_t)N_OUT * 5184;

    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]);
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> hN0(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_q0_1d_gpu(plans, p, c, 1, hN0);
        for (int oi = 0; oi < N_OUT; oi++) mobius_72x72_host(&hN0[oi * 5184], p);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "CUDA-Q0-1D-PIN (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
        for (int oi = 0; oi < N_OUT; oi++) {
            uint64_t s0 = 0; for (int s = 0; s < 5184; s++) s0 = (s0 + hN0[oi*5184+s]) % p;
            cout << "  men=" << (26 + oi) << " sumN0=" << s0 << "\n";
        }
        return 0;
    }

    if (mode == "--bench-k") {
        int K = (argc > 2) ? atoi(argv[2]) : 0;
        int pi = (argc > 3) ? atoi(argv[3]) : 0;
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans;
        for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, plans);
        long long nsub = 0; for (auto &pl : plans) nsub += (1LL << pl.n_esc);
        vector<uint32_t> hN0(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_q0_1d_gpu(plans, p, c, 2, hN0);
        for (int oi = 0; oi < N_OUT; oi++) mobius_72x72_host(&hN0[oi * 5184], p);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "CUDA-Q0-1D-PIN K=" << K << " plans=" << plans.size() << " subs=" << nsub
             << " time=" << sec << "s (est full 32K 1-prime=" << (sec * 6586580.0 / nsub) << "s)\n";
        for (int oi = 0; oi < N_OUT; oi++) {
            uint64_t s0 = 0; for (int s = 0; s < 5184; s++) s0 = (s0 + hN0[oi*5184+s]) % p;
            cout << "  men=" << (26 + oi) << " sumN0=" << s0 << "\n";
        }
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
            vector<uint32_t> hN0(out_elems, 0);
            auto t0 = chrono::steady_clock::now();
            for (int ki = 0; ki < 32; ki++) {
                run_q0_1d_gpu(K_plans[ki], p, c, 2, hN0);
                if ((ki & 7) == 7) cerr << "  q0p" << pi << ": " << (ki+1) << "/32 K in " << chrono::duration<double>(chrono::steady_clock::now()-t0).count() << "s\n";
            }
            for (int oi = 0; oi < N_OUT; oi++) mobius_72x72_host(&hN0[oi * 5184], p);
            double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
            cerr << "DONE q0p" << pi << " (" << p << ") in " << sec << "s\n";
            string fname = pref + "_p" + to_string(pi) + ".bin";
            ofstream ofs(fname, ios::binary);
            ofs.write(reinterpret_cast<const char*>(hN0.data()), out_elems * sizeof(uint32_t));
            ofs.close();
        }
        return 0;
    }
    return 1;
}
