// q0_1d_pin_metal.mm — Native Apple Silicon Metal 3 Port of q0_1d_pin.cu!
// Exact 72x72 Q0-1D WITH 100%-Sound auto_cov + 3-State K-Ray Pin Automaton (ord=3)!
//
// Compile:
//   clang++ -std=c++17 -O3 -framework Foundation -framework Metal q0_1d_pin_metal.mm -o q0_1d_pin_metal
// Usage:
//   ./q0_1d_pin_metal --verify-kl 0 18 0
//   ./q0_1d_pin_metal --bench-k 0 0
//   ./q0_1d_pin_metal --full 3 6 q0_1d_pin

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
static constexpr int MAX_M = 26;
static constexpr int N_OUT = 3;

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
static_assert(sizeof(FlatPlan) % 4 == 0, "4-byte aligned");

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
static LaneInfo h_LANES[5184];

static inline int idx72_h(int n, int r, int bl, int bd, int q) {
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
                    h_LANES[out++] = {(uint8_t)wbm, (uint8_t)bbm, w_u, b_u, bit_WN, bit_WR, bit_BN, bit_BR, (uint8_t)sz, (uint8_t)lane, (uint8_t)gbase, (uint8_t)idx72_h(nB, rB, bBL, bBD, bQ)};
                }
            }
        }
    }
    assert(out == 5184);
}

struct SubsetTask { uint32_t plan_idx; uint32_t mask; };
struct Params { uint32_t num_tasks, p, c, mult_factor; };

static const char *MSL_SOURCE = R"MSL(
#include <metal_stdlib>
using namespace metal;

constant int T_P = 0, T_N = 1, T_BL = 2, T_BD = 3, T_R = 4, T_Q = 5;
constant int MAX_M = 26;

struct FlatRay { uchar len, kind, true_end, sqs[7], w_dan[7], b_dan[7]; };
struct FixedCombo { uchar cnt[6]; };
struct FlatPlan {
    uchar K, L, n_esc, w_fixed, n_rays, n_offray, n_combos, n_free;
    uchar w_allow[64], b_allow[64], w_cov[64][6], b_block[64];
    uchar offray_sq[64];
    FlatRay rays[24];
    FixedCombo combos[4];
};
struct LaneInfo {
    uchar wbm, bbm, w_unit, b_unit;
    char  bit_WN, bit_WR, bit_BN, bit_BR;
    uchar sz, lane, grp_base, ib_slot;
};
struct SubsetTask { uint plan_idx; uint mask; };
struct Params { uint num_tasks, p, c, mult_factor; };

inline uint red32(uint t, uint p, uint c) { t = (t & 0x1fffffffu) + (t >> 29) * c; return t >= p ? t - p : t; }
inline uint d_addm(uint a, uint b, uint p) { uint s = a + b; return s >= p ? s - p : s; }
inline uint d_subm(uint a, uint b, uint p) { return a >= b ? a - b : a + p - b; }

inline uint warp_lin_add_wb(
    uint dst, uint prev,
    uint wc0, uint bc0, uint cWN, uint cWR, uint cBN, uint cBR,
    LaneInfo li, uint p, uint c
) {
    uint acc = dst + prev * wc0;
    if (li.bit_WN >= 0) { uint v = simd_shuffle_xor(prev, (ushort)(1u << li.bit_WN)); if (cWN && (li.lane & (1u << li.bit_WN))) acc += v; }
    if (li.bit_WR >= 0) { uint v = simd_shuffle_xor(prev, (ushort)(1u << li.bit_WR)); if (cWR && (li.lane & (1u << li.bit_WR))) acc += v; }
    acc = red32(acc, p, c) + prev * bc0;
    if (li.bit_BN >= 0) { uint v = simd_shuffle_xor(prev, (ushort)(1u << li.bit_BN)); if (cBN && (li.lane & (1u << li.bit_BN))) acc += v; }
    if (li.bit_BR >= 0) { uint v = simd_shuffle_xor(prev, (ushort)(1u << li.bit_BR)); if (cBR && (li.lane & (1u << li.bit_BR))) acc += v; }
    return red32(acc, p, c);
}
inline uint warp_lin_add_1c(uint dst, uint a, uint c0, char b1, uint c1, char b2, uint c2, uchar lane, uint p, uint c) {
    uint acc = dst + a * c0;
    if (b1 >= 0) { uint v = simd_shuffle_xor(a, (ushort)(1u << b1)); if (c1 && (lane & (1u << b1))) acc += v; }
    if (b2 >= 0) { uint v = simd_shuffle_xor(a, (ushort)(1u << b2)); if (c2 && (lane & (1u << b2))) acc += v; }
    return red32(acc, p, c);
}
inline uint warp_lin_sub_1c(uint dst, uint a, uint c0, char b1, uint c1, char b2, uint c2, uchar lane, uint p, uint c) {
    uint sub_v = a * c0;
    if (b1 >= 0) { uint v = simd_shuffle_xor(a, (ushort)(1u << b1)); if (c1 && (lane & (1u << b1))) sub_v += v; }
    if (b2 >= 0) { uint v = simd_shuffle_xor(a, (ushort)(1u << b2)); if (c2 && (lane & (1u << b2))) sub_v += v; }
    return d_subm(dst, red32(sub_v, p, c), p);
}
inline void d_sq_lin_wb(
    uchar we, uchar be, LaneInfo li,
    thread uint &wc0, thread uint &bc0, thread uint &cWN, thread uint &cWR, thread uint &cBN, thread uint &cBR
) {
    wc0 = popcount((uint)(we & li.w_unit));
    bc0 = popcount((uint)(be & li.b_unit));
    cWN = (li.bit_WN >= 0 && ((we >> T_N) & 1)) ? 1u : 0u;
    cWR = (li.bit_WR >= 0 && ((we >> T_R) & 1)) ? 1u : 0u;
    cBN = (li.bit_BN >= 0 && ((be >> T_N) & 1)) ? 1u : 0u;
    cBR = (li.bit_BR >= 0 && ((be >> T_R) & 1)) ? 1u : 0u;
}
inline void d_sq_lin_1c(uchar eff, uchar unit, char bN, char bR, thread uint &c0, thread uint &cN, thread uint &cR) {
    c0 = popcount((uint)(eff & unit));
    cN = (bN >= 0 && ((eff >> T_N) & 1)) ? 1u : 0u;
    cR = (bR >= 0 && ((eff >> T_R) & 1)) ? 1u : 0u;
}
inline int idx72_d(int n, int r, int bl, int bd, int q) {
    return ((((n * 3 + r) * 2 + bl) * 2 + bd) * 2 + q);
}

kernel void q0_1d_pin_metal_kernel(
    device const FlatPlan *plans [[buffer(0)]],
    device const SubsetTask *tasks [[buffer(1)]],
    constant LaneInfo *d_LANES [[buffer(2)]],
    constant Params &par [[buffer(3)]],
    device atomic_uint *out_lo [[buffer(4)]],
    device atomic_uint *out_hi [[buffer(5)]],
    uint2 tgid [[threadgroup_position_in_grid]],
    uint tid [[thread_index_in_threadgroup]]
) {
    uint task_idx = tgid.x;
    if (task_idx >= par.num_tasks) return;
    uint wid = tid >> 5;
    uint lx  = tid & 31u;
    uint global_lane_tid = tgid.y * 64u + tid;

    threadgroup FlatPlan sP;
    threadgroup uchar sw_eff[64], sb_eff[64];
    threadgroup uchar s_mask, s_odd;
    threadgroup uint sm_ST[2][MAX_M * 32];
    threadgroup uint sm_PN[2][MAX_M * 32];

    {
        device const uint *src = (device const uint *)(&plans[tasks[task_idx].plan_idx]);
        threadgroup uint *dst = (threadgroup uint *)(&sP);
        uint nwords = (uint)(sizeof(FlatPlan) / 4);
        for (uint i = tid; i < nwords; i += 64u) dst[i] = src[i];
        if (tid == 0) { s_mask = (uchar)tasks[task_idx].mask; s_odd = (uchar)(popcount(tasks[task_idx].mask) & 1u); }
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);

    {
        uint s = tid;
        uchar we = 0, wa = sP.w_allow[s], mask = s_mask;
        if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & sP.w_cov[s][pt])) we |= (uchar)(1u << pt);
        sw_eff[s] = we;
        sb_eff[s] = (mask & sP.b_block[s]) ? 0 : sP.b_allow[s];
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);

    LaneInfo li = d_LANES[global_lane_tid];
    uint p = par.p, c = par.c;
    uint Q0[MAX_M];
    for (int m = 0; m < MAX_M; m++) Q0[m] = 0;
    if (li.lane == 0) Q0[0] = 1;

    int min_need = 24 - (int)sP.w_fixed;
    int tot_free = (int)sP.n_free;
    int placed = 0;

    for (int r = 0; r < (int)sP.n_rays; r++) {
        FlatRay R = sP.rays[r];
        if (R.kind == 1 || R.kind == 2) {
            for (int m = 0; m < MAX_M; m++) sm_ST[wid][m * 32 + lx] = Q0[m];
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i];
                placed++;
                int lo_m = min_need - (tot_free - placed); if (lo_m < 1) lo_m = 1;
                int hi_m = (placed < MAX_M - 1) ? placed : (MAX_M - 1);
                uint wc0, bc0, cWN, cWR, cBN, cBR;
                d_sq_lin_wb(sw_eff[s], sb_eff[s], li, wc0, bc0, cWN, cWR, cBN, cBR);
                uint d0 = 0, dN = 0, dR = 0;
                if (i > 0) {
                    if (R.kind == 2) d_sq_lin_1c(sw_eff[s] & R.w_dan[i], li.w_unit, li.bit_WN, li.bit_WR, d0, dN, dR);
                    else             d_sq_lin_1c(sb_eff[s] & R.b_dan[i], li.b_unit, li.bit_BN, li.bit_BR, d0, dN, dR);
                }
                for (int m = MAX_M - 1; m >= 1; m--) {
                    if (m >= lo_m && m <= hi_m) {
                        uint cur = warp_lin_add_wb(Q0[m], Q0[m - 1], wc0, bc0, cWN, cWR, cBN, cBR, li, p, c);
                        if (i > 0) {
                            if (R.kind == 2) cur = warp_lin_sub_1c(cur, sm_ST[wid][(m - 1) * 32 + lx], d0, li.bit_WN, dN, li.bit_WR, dR, li.lane, p, c);
                            else             cur = warp_lin_sub_1c(cur, sm_ST[wid][(m - 1) * 32 + lx], d0, li.bit_BN, dN, li.bit_BR, dR, li.lane, p, c);
                        }
                        Q0[m] = cur;
                    }
                }
            }
        } else {
            for (int m = 0; m < MAX_M; m++) {
                sm_ST[wid][m * 32 + lx] = Q0[m];
                sm_PN[wid][m * 32 + lx] = 0;
            }
            for (int i = 0; i < (int)R.len; i++) {
                int s = R.sqs[i];
                placed++;
                int lo_m = min_need - (tot_free - placed); if (lo_m < 1) lo_m = 1;
                int hi_m = (placed < MAX_M - 1) ? placed : (MAX_M - 1);
                uchar we = sw_eff[s], be = sb_eff[s];
                uchar wpin = (i > 0) ? (we & R.w_dan[i]) : 0;
                uchar bpin = be & R.b_dan[i];
                uchar bsafe = be & (uchar)(~bpin);

                uint wc0, bc0, cWN, cWR, cBN, cBR;
                d_sq_lin_wb(we, bsafe, li, wc0, bc0, cWN, cWR, cBN, cBR);
                uint wp0 = 0, wpN = 0, wpR = 0, bp0 = 0, bpN = 0, bpR = 0;
                if (wpin) d_sq_lin_1c(wpin, li.w_unit, li.bit_WN, li.bit_WR, wp0, wpN, wpR);
                if (bpin) d_sq_lin_1c(bpin, li.b_unit, li.bit_BN, li.bit_BR, bp0, bpN, bpR);

                for (int m = MAX_M - 1; m >= 1; m--) {
                    if (m >= lo_m && m <= hi_m) {
                        uint cur = warp_lin_add_wb(Q0[m], Q0[m - 1], wc0, bc0, cWN, cWR, cBN, cBR, li, p, c);
                        if (wpin) {
                            uint diff = d_subm(sm_PN[wid][(m - 1) * 32 + lx], sm_ST[wid][(m - 1) * 32 + lx], p);
                            cur = warp_lin_add_1c(cur, diff, wp0, li.bit_WN, wpN, li.bit_WR, wpR, li.lane, p, c);
                        }
                        Q0[m] = cur;
                        if (bpin) {
                            uint pn = sm_PN[wid][m * 32 + lx];
                            sm_PN[wid][m * 32 + lx] = warp_lin_add_1c(pn, sm_ST[wid][(m - 1) * 32 + lx], bp0, li.bit_BN, bpN, li.bit_BR, bpR, li.lane, p, c);
                        }
                    }
                }
            }
            if (!R.true_end) {
                for (int m = 0; m < MAX_M; m++) Q0[m] = d_addm(Q0[m], sm_PN[wid][m * 32 + lx], p);
            }
        }
    }

    for (int oi = 0; oi < (int)sP.n_offray; oi++) {
        int s = sP.offray_sq[oi];
        placed++;
        int lo_m = min_need - (tot_free - placed); if (lo_m < 1) lo_m = 1;
        int hi_m = (placed < MAX_M - 1) ? placed : (MAX_M - 1);
        uint wc0, bc0, cWN, cWR, cBN, cBR;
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

    uint outs[3] = {0, 0, 0};
    int m0 = 24 - (int)sP.w_fixed;
    for (int m = 22; m <= 25; m++) {
        if (m == m0)     outs[0] = Q0[m];
        if (m == m0 + 1) outs[1] = Q0[m];
        if (m == m0 + 2) outs[2] = Q0[m];
    }

    for (int ci = 0; ci < (int)sP.n_combos; ci++) {
        FixedCombo fc = sP.combos[ci];
        if ((!wBL && fc.cnt[T_BL]) || (!wBD && fc.cnt[T_BD]) || (!wQ && fc.cnt[T_Q])) continue;
        int nW = wN ? 2 : (fc.cnt[T_N] + nW_free);
        int rW = wR ? 2 : (fc.cnt[T_R] + rW_free);
        if (!wN && nW >= 2) continue;
        if (!wR && rW >= 2) continue;
        int slot = idx72_d(nW, rW, wBL, wBD, wQ) * 72 + (int)li.ib_slot;
        for (int oi = 0; oi < 3; oi++) {
            uint v0 = outs[oi];
            if (par.mult_factor == 2) v0 = d_addm(v0, v0, p);
            if (v0) {
                uint addv = s_odd ? (p - v0) : v0;
                uint idx = oi * 5184 + slot;
                uint old_lo = atomic_fetch_add_explicit(&out_lo[idx], addv, memory_order_relaxed);
                if (old_lo + addv < old_lo) atomic_fetch_add_explicit(&out_hi[idx], 1u, memory_order_relaxed);
            }
        }
    }
}
)MSL";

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

struct MetalCtx {
    id<MTLDevice> dev;
    id<MTLCommandQueue> q;
    id<MTLComputePipelineState> pso;
    id<MTLBuffer> b_lanes;
};

static void run_q0_1d_metal(
    MetalCtx &ctx, const vector<FlatPlan> &plans, uint32_t p, uint32_t c, uint32_t mult_factor, vector<uint32_t> &h_N0
) {
    @autoreleasepool {
        vector<SubsetTask> tasks;
        tasks.reserve(plans.size() * 16);
        for (uint32_t pi = 0; pi < (uint32_t)plans.size(); pi++) {
            int nsub = 1 << plans[pi].n_esc;
            for (int m = 0; m < nsub; m++) tasks.push_back({pi, (uint32_t)m});
        }
        size_t out_elems = (size_t)N_OUT * 5184;
        id<MTLBuffer> b_plans = [ctx.dev newBufferWithBytes:plans.data() length:plans.size()*sizeof(FlatPlan) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_lo    = [ctx.dev newBufferWithLength:out_elems*sizeof(uint32_t) options:MTLResourceStorageModeShared];
        id<MTLBuffer> b_hi    = [ctx.dev newBufferWithLength:out_elems*sizeof(uint32_t) options:MTLResourceStorageModeShared];
        memset([b_lo contents], 0, out_elems * sizeof(uint32_t));
        memset([b_hi contents], 0, out_elems * sizeof(uint32_t));

        const int CHUNK = 16384;
        for (int off = 0; off < (int)tasks.size(); off += CHUNK) {
            int cnt = min(CHUNK, (int)tasks.size() - off);
            id<MTLBuffer> b_tasks = [ctx.dev newBufferWithBytes:&tasks[off] length:cnt*sizeof(SubsetTask) options:MTLResourceStorageModeShared];
            Params par{(uint32_t)cnt, p, c, mult_factor};
            id<MTLCommandBuffer> cb = [ctx.q commandBuffer];
            id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
            [enc setComputePipelineState:ctx.pso];
            [enc setBuffer:b_plans offset:0 atIndex:0];
            [enc setBuffer:b_tasks offset:0 atIndex:1];
            [enc setBuffer:ctx.b_lanes offset:0 atIndex:2];
            [enc setBytes:&par length:sizeof(par) atIndex:3];
            [enc setBuffer:b_lo offset:0 atIndex:4];
            [enc setBuffer:b_hi offset:0 atIndex:5];
            [enc dispatchThreadgroups:MTLSizeMake(cnt, 81, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
            [enc endEncoding];
            [cb commit];
            [cb waitUntilCompleted];
            if ([cb status] == MTLCommandBufferStatusError) {
                fprintf(stderr, "Metal error: %s\n", [[[cb error] localizedDescription] UTF8String]);
                exit(1);
            }
        }
        uint32_t *lo = (uint32_t*)[b_lo contents];
        uint32_t *hi = (uint32_t*)[b_hi contents];
        for (size_t i = 0; i < out_elems; i++) {
            uint64_t raw = ((uint64_t)hi[i] << 32) | lo[i];
            h_N0[i] = (uint32_t)((h_N0[i] + raw) % p);
        }
    }
}

int main(int argc, char **argv) {
    init_tables(); init_lanes();
    MetalCtx ctx;
    ctx.dev = MTLCreateSystemDefaultDevice();
    ctx.q = [ctx.dev newCommandQueue];
    NSError *err = nil;
    MTLCompileOptions *opts = [[MTLCompileOptions alloc] init];
    opts.languageVersion = MTLLanguageVersion3_0;
    id<MTLLibrary> lib = [ctx.dev newLibraryWithSource:[NSString stringWithUTF8String:MSL_SOURCE] options:opts error:&err];
    if (!lib) { fprintf(stderr, "Metal compile err:\n%s\n", [[err localizedDescription] UTF8String]); return 1; }
    id<MTLFunction> fn = [lib newFunctionWithName:@"q0_1d_pin_metal_kernel"];
    ctx.pso = [ctx.dev newComputePipelineStateWithFunction:fn error:&err];
    if (!ctx.pso) { fprintf(stderr, "PSO err: %s\n", [[err localizedDescription] UTF8String]); return 1; }
    ctx.b_lanes = [ctx.dev newBufferWithBytes:h_LANES length:sizeof(h_LANES) options:MTLResourceStorageModeShared];
    cerr << "Metal GPU: " << [[ctx.dev name] UTF8String] << " (maxThreadsPerTG=" << [ctx.pso maxTotalThreadsPerThreadgroup] << ")\n";

    string mode = (argc > 1) ? argv[1] : "--bench-k";
    size_t out_elems = (size_t)N_OUT * 5184;

    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]);
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> hN0(out_elems, 0);
        auto t0 = chrono::steady_clock::now();
        run_q0_1d_metal(ctx, plans, p, c, 1, hN0);
        for (int oi = 0; oi < N_OUT; oi++) mobius_72x72_host(&hN0[oi * 5184], p);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "METAL-Q0-1D-PIN (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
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
        run_q0_1d_metal(ctx, plans, p, c, 2, hN0);
        for (int oi = 0; oi < N_OUT; oi++) mobius_72x72_host(&hN0[oi * 5184], p);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        cout << "METAL-Q0-1D-PIN K=" << K << " plans=" << plans.size() << " subs=" << nsub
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
                run_q0_1d_metal(ctx, K_plans[ki], p, c, 2, hN0);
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
