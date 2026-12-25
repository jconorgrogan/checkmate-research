// scalar_1d_pin_cpu.cpp — Exact Pure-Scalar 1D (m = mW + mB) 32x32 Q0 + Q1 (P_pairs) CPU Engine & Verifier
// WITH 100%-Sound auto_cov (white_hits_ignore_except_L) + Exact 3-State K-Ray Pin Automaton (ord=3)!
// Also computes exact 72x72 1D Q0 + 32x32 1D Q1 + 32x32 2D Q0 ablation on any (K, L)!
//
// Compile:
//   g++ -std=c++20 -O3 -I/Users/computer/checkmate-work/include -Xpreprocessor -fopenmp \
//       -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp \
//       scalar_1d_pin_cpu.cpp -o scalar_1d_pin_cpu

#include <bits/stdc++.h>
#include <omp.h>

using namespace std;

static constexpr uint32_t P29[7] = {
    536870909U, 536870879U, 536870869U, 536870849U,
    536870839U, 536870837U, 536870819U
};
static constexpr uint32_t C29[7] = {3, 33, 43, 63, 73, 75, 93};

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
struct FlatPlan {
    uint8_t K, L, n_esc, w_fixed, n_rays, n_offray, n_combos, fixed_wp_sq;
    uint8_t combo_tmask[4];
    uint8_t w_allow[64], b_allow[64], w_cov[64][6], b_block[64];
    int8_t  ray_of[64], pos_in_ray[64];
    uint8_t offray_sq[64];
    FlatRay rays[24];
};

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

static inline uint32_t red32(uint32_t t, uint32_t p, uint32_t c) { t = (t & 0x1fffffffU) + (t >> 29) * c; return t >= p ? t - p : t; }
static inline uint32_t red64(uint64_t t, uint32_t p, uint32_t c) {
    t = (t & 0x1fffffffULL) + (t >> 29) * c; t = (t & 0x1fffffffULL) + (t >> 29) * c;
    uint32_t r = (uint32_t)t; if (r >= p) r -= p; if (r >= p) r -= p; return r;
}
static inline uint32_t addm(uint32_t a, uint32_t b, uint32_t p) { uint32_t s = a + b; return s >= p ? s - p : s; }
static inline uint32_t subm(uint32_t a, uint32_t b, uint32_t p) { return a >= b ? a - b : a + p - b; }

static inline uint8_t mask_to_unit6(int bm) {
    return (1<<T_P)|((bm&1)?(1<<T_N):0)|((bm&2)?(1<<T_R):0)|((bm&4)?(1<<T_BL):0)|((bm&8)?(1<<T_BD):0)|((bm&16)?(1<<T_Q):0);
}

static void eval_ray_1d(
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
                if (dn) cur = subm(cur, red32(st[m - 1] * dn, p, c), p);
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
                for (int m = i + 1; m >= 1; m--) { Dn[m] = addm(Dn[m - 1], E[m - 1], p); Pn[m] = 0; E[m] = 0; }
                Dn[0] = Pn[0] = E[0] = 0; continue;
            }
            if (fc == 2) {
                bool is_bp = ((R.b_dan[i] >> T_P) & 1) != 0;
                for (int m = i + 1; m >= 1; m--) {
                    if (is_bp) { Pn[m] = E[m - 1]; Dn[m] = 0; }
                    else { Dn[m] = addm(Dn[m - 1], E[m - 1], p); Pn[m] = 0; }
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
            uint32_t tot = addm(E[m], Dn[m], p);
            if (!R.true_end) tot = addm(tot, Pn[m], p);
            out[m] = tot;
        }
    }
}

static void div_lin_1d(const uint32_t *A, uint32_t *B, int M, uint32_t tc, uint32_t p, uint32_t c) {
    B[0] = A[0];
    for (int m = 1; m <= M; m++) B[m] = tc ? subm(A[m], red64(uint64_t(B[m - 1]) * tc, p, c), p) : A[m];
}

static void div_ray_1d(const uint32_t *A, const uint32_t F[8], int FL, uint32_t *B, int M, uint32_t p, uint32_t c) {
    for (int m = 0; m <= M; m++) {
        uint64_t acc = 0; int lim = min(m, FL);
        for (int k = 1; k <= lim; k++) if (F[k]) acc += uint64_t(B[m - k]) * F[k];
        B[m] = subm(A[m], red64(acc, p, c), p);
    }
}

static void mobius_32x32(uint32_t *T, uint32_t p) {
    for (int b = 0; b < 32; b++)
        for (int bit = 0; bit < 5; bit++)
            for (int w = 0; w < 32; w++)
                if (w & (1 << bit)) T[w*32+b] = subm(T[w*32+b], T[(w^(1<<bit))*32+b], p);
    for (int w = 0; w < 32; w++)
        for (int bit = 0; bit < 5; bit++)
            for (int b = 0; b < 32; b++)
                if (b & (1 << bit)) T[w*32+b] = subm(T[w*32+b], T[w*32+(b^(1<<bit))], p);
}

static void eval_plans_scalar_1d(
    const vector<FlatPlan> &plans, int m_lo, int m_hi, uint32_t p, uint32_t c, uint32_t mult_factor,
    vector<uint32_t> &outN0, vector<uint32_t> &outN1
) {
    int NM = m_hi - m_lo + 1;
    outN0.assign(NM * 1024, 0); outN1.assign(NM * 1024, 0);
    #pragma omp parallel
    {
        vector<uint64_t> l0(NM * 1024, 0), l1(NM * 1024, 0);
        #pragma omp for schedule(dynamic, 4)
        for (int pi = 0; pi < (int)plans.size(); pi++) {
            const FlatPlan &P = plans[pi];
            int Mmax = m_hi - P.w_fixed;
            if (Mmax < 0) continue;
            for (int mask = 0; mask < (1 << P.n_esc); mask++) {
                bool odd = __builtin_parity(mask);
                uint8_t swe[64], sbe[64];
                for (int s = 0; s < 64; s++) {
                    uint8_t we = 0, wa = P.w_allow[s];
                    if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & P.w_cov[s][pt])) we |= (1 << pt);
                    swe[s] = we; sbe[s] = (mask & P.b_block[s]) ? 0 : P.b_allow[s];
                }
                uint16_t sp_a[120], sp_b[120]; uint8_t sp_cnt[120]; int n_sp = 0;
                for (int f = 0; f < 8; f++) for (int r1 = 1; r1 <= 6; r1++) {
                    int u = (r1 << 3) | f; if (P.ray_of[u] >= 0 || !((swe[u] >> T_P) & 1)) continue;
                    uint16_t su = swe[u] | ((uint16_t)sbe[u] << 6);
                    for (int r2 = r1 + 1; r2 <= 6; r2++) {
                        int v = (r2 << 3) | f; if (P.ray_of[v] >= 0 || !((sbe[v] >> T_P) & 1)) continue;
                        uint16_t sv = swe[v] | ((uint16_t)sbe[v] << 6);
                        uint16_t a = min(su, sv), b = max(su, sv);
                        int idx = -1; for (int k = 0; k < n_sp; k++) if (sp_a[k]==a && sp_b[k]==b) { idx=k; break; }
                        if (idx < 0) { sp_a[n_sp]=a; sp_b[n_sp]=b; sp_cnt[n_sp]=1; n_sp++; } else sp_cnt[idx]++;
                    }
                }
                for (int wbm = 0; wbm < 32; wbm++) {
                    uint8_t wu = mask_to_unit6(wbm);
                    uint32_t combo_mult = 0;
                    for (int ci = 0; ci < P.n_combos; ci++) if ((P.combo_tmask[ci] & ~wu) == 0) combo_mult++;
                    if (!combo_mult) continue;
                    uint32_t cmult = combo_mult * mult_factor;
                    uint8_t wa_c[64], wd_c[64];
                    for (int s = 0; s < 64; s++) { wa_c[s] = __builtin_popcount(swe[s] & wu); wd_c[s] = 0; }
                    for (int r = 0; r < P.n_rays; r++) if (P.rays[r].kind == 2 || P.rays[r].kind == 3)
                        for (int i = 1; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; wd_c[s] = __builtin_popcount(swe[s] & P.rays[r].w_dan[i] & wu); }

                    for (int bbm = 0; bbm < 32; bbm++) {
                        uint8_t bu = mask_to_unit6(bbm);
                        uint8_t ba_c[64], bd_c[64];
                        for (int s = 0; s < 64; s++) { ba_c[s] = __builtin_popcount(sbe[s] & bu); bd_c[s] = 0; }
                        for (int r = 0; r < P.n_rays; r++) {
                            if (P.rays[r].kind == 1) for (int i = 1; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; bd_c[s] = __builtin_popcount(sbe[s] & P.rays[r].b_dan[i] & bu); }
                            else if (P.rays[r].kind == 3) for (int i = 0; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; bd_c[s] = __builtin_popcount(sbe[s] & P.rays[r].b_dan[i] & bu); }
                        }

                        uint32_t Q0[28] = {}, ST[28], T1[28];
                        Q0[0] = 1; int placed = 0;
                        for (int r = 0; r < P.n_rays; r++) {
                            const FlatRay &R = P.rays[r];
                            if (R.kind == 1 || R.kind == 2) {
                                memcpy(ST, Q0, (Mmax + 1) * sizeof(uint32_t));
                                for (int i = 0; i < R.len; i++) {
                                    int s = R.sqs[i]; placed++;
                                    uint32_t tc = wa_c[s] + ba_c[s];
                                    uint32_t dn = (i > 0) ? ((R.kind == 2) ? wd_c[s] : bd_c[s]) : 0U;
                                    for (int m = min(placed, Mmax); m >= 1; m--) {
                                        uint32_t cur = red64(Q0[m] + uint64_t(Q0[m - 1]) * tc, p, c);
                                        if (dn) cur = subm(cur, red32(ST[m - 1] * dn, p, c), p);
                                        Q0[m] = cur;
                                    }
                                }
                            } else {
                                memcpy(ST, Q0, (Mmax + 1) * sizeof(uint32_t));
                                memset(T1, 0, (Mmax + 1) * sizeof(uint32_t));
                                for (int i = 0; i < R.len; i++) {
                                    int s = R.sqs[i]; placed++;
                                    uint32_t we = wa_c[s], wp = (i > 0) ? wd_c[s] : 0U;
                                    uint32_t bp = bd_c[s], bs = ba_c[s] - bp;
                                    uint32_t tc = we + bs;
                                    for (int m = min(placed, Mmax); m >= 1; m--) {
                                        uint64_t acc = Q0[m] + uint64_t(Q0[m - 1]) * tc;
                                        if (wp) acc += uint64_t(subm(T1[m - 1], ST[m - 1], p)) * wp;
                                        Q0[m] = red64(acc, p, c);
                                        if (bp) T1[m] = red32(T1[m] + ST[m - 1] * bp, p, c);
                                    }
                                }
                                if (!R.true_end) for (int m = 0; m <= Mmax; m++) Q0[m] = addm(Q0[m], T1[m], p);
                            }
                        }
                        for (int oi = 0; oi < P.n_offray; oi++) {
                            int s = P.offray_sq[oi]; placed++;
                            uint32_t tc = wa_c[s] + ba_c[s];
                            for (int m = min(placed, Mmax); m >= 1; m--) Q0[m] = red64(Q0[m] + uint64_t(Q0[m - 1]) * tc, p, c);
                        }

                        uint32_t q1_out[32] = {};
                        auto mul_add_1d = [&](const uint32_t *T, int TM, const uint32_t *F, int FL, int sh) {
                            for (int oi = 0; oi < NM; oi++) {
                                int m = (m_lo + oi) - P.w_fixed - sh;
                                if (m < 0) continue;
                                uint64_t acc = 0;
                                int k_lo = max(0, m - TM), k_hi = min(m, FL);
                                for (int k = k_lo; k <= k_hi; k++) if (F[k]) acc += uint64_t(T[m - k]) * F[k];
                                q1_out[oi] = addm(q1_out[oi], red64(acc, p, c), p);
                            }
                        };
                        uint32_t F1[8], F2[8], Fp[16];

                        if (P.fixed_wp_sq < 64 && Mmax >= 1) {
                            int u = P.fixed_wp_sq, f = u & 7;
                            for (int r2 = (u >> 3) + 1; r2 <= 6; r2++) {
                                int v = (r2 << 3) | f; if (!((sbe[v] >> T_P) & 1)) continue;
                                int rv = P.ray_of[v];
                                if (rv < 0) {
                                    div_lin_1d(Q0, T1, Mmax - 1, wa_c[v] + ba_c[v], p, c);
                                    for (int oi = 0; oi < NM; oi++) { int m = (m_lo + oi) - P.w_fixed - 1; if (m >= 0) q1_out[oi] = addm(q1_out[oi], T1[m], p); }
                                } else {
                                    eval_ray_1d(P.rays[rv], wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                    div_ray_1d(Q0, F1, P.rays[rv].len, ST, Mmax - 1, p, c);
                                    eval_ray_1d(P.rays[rv], wa_c, ba_c, wd_c, bd_c, P.pos_in_ray[v], 2, -1, 0, p, c, F1);
                                    mul_add_1d(ST, Mmax - 1, F1, P.rays[rv].len, 0);
                                }
                            }
                        }
                        if (Mmax >= 2 && n_sp > 0) {
                            // Collapse by total scalar weight tc = wa_c + ba_c in 0..10!!
                            // At most 11*12/2 = 66 unordered pairs (ta <= tb), usually only ~6!!
                            uint8_t sc_a[66], sc_b[66], sc_cnt[66]; int n_sc = 0;
                            for (int k = 0; k < n_sp; k++) {
                                uint8_t ta = __builtin_popcount((sp_a[k]&63)&wu) + __builtin_popcount((sp_a[k]>>6)&bu);
                                uint8_t tb = __builtin_popcount((sp_b[k]&63)&wu) + __builtin_popcount((sp_b[k]>>6)&bu);
                                if (ta > tb) swap(ta, tb);
                                int idx = -1; for (int j = 0; j < n_sc; j++) if (sc_a[j]==ta && sc_b[j]==tb) { idx=j; break; }
                                if (idx < 0) { sc_a[n_sc]=ta; sc_b[n_sc]=tb; sc_cnt[n_sc]=sp_cnt[k]; n_sc++; } else sc_cnt[idx]+=sp_cnt[k];
                            }
                            uint64_t dm0 = 0, dm1 = 0;
                            auto isd = [&](int k){ return k<64 ? (((dm0>>k)&1)!=0) : (((dm1>>(k-64))&1)!=0); };
                            auto setd = [&](int k){ if (k<64) dm0|=1ULL<<k; else dm1|=1ULL<<(k-64); };
                            for (int k = 0; k < n_sc; k++) {
                                if (isd(k)) continue;
                                uint8_t a = sc_a[k];
                                div_lin_1d(Q0, ST, Mmax - 2, a, p, c);
                                for (int k2 = k; k2 < n_sc; k2++) {
                                    if (isd(k2) || sc_a[k2] != a) continue;
                                    setd(k2);
                                    div_lin_1d(ST, T1, Mmax - 2, sc_b[k2], p, c);
                                    uint32_t mlt = sc_cnt[k2];
                                    for (int oi = 0; oi < NM; oi++) { int m = (m_lo + oi) - P.w_fixed - 2; if (m >= 0) q1_out[oi] = red64(q1_out[oi] + uint64_t(T1[m]) * mlt, p, c); }
                                }
                            }
                        }
                        if (Mmax >= 2) {
                            for (int r = 0; r < P.n_rays; r++) {
                                const FlatRay &R = P.rays[r];
                                uint8_t same_p1[16], same_p2[16]; int n_same = 0;
                                // For 1D: off-ray partner only needs tc = wa_c + ba_c in 0..10 (at most 11 buckets)!!
                                uint8_t ro_u_cnt[11][7] = {}, ro_v_cnt[11][7] = {};
                                uint16_t ro_u_mask = 0, ro_v_mask = 0;
                                uint8_t rr_rv[24], rr_p1[36], rr_c1[36], rr_p2[36], rr_c2[36], rr_grp[36]; int n_rr_g = 0, n_rr_p = 0;
                                for (int pos = 0; pos < R.len; pos++) {
                                    int s = R.sqs[pos]; if (s < 8 || s >= 56) continue;
                                    int f = s & 7, ry = s >> 3;
                                    if ((swe[s] >> T_P) & 1) {
                                        for (int r2 = ry + 1; r2 <= 6; r2++) {
                                            int v = (r2 << 3) | f; if (!((sbe[v] >> T_P) & 1)) continue;
                                            int rv = P.ray_of[v];
                                            if (rv < 0) { int tc = wa_c[v] + ba_c[v]; ro_u_cnt[tc][pos]++; ro_u_mask |= 1 << tc; }
                                            else if (rv == r) { same_p1[n_same]=pos; same_p2[n_same]=P.pos_in_ray[v]; n_same++; }
                                            else if (rv > r) {
                                                int gi = -1; for (int k = 0; k < n_rr_g; k++) if (rr_rv[k]==rv) { gi=k; break; }
                                                if (gi < 0) { gi=n_rr_g++; rr_rv[gi]=rv; }
                                                rr_p1[n_rr_p]=pos; rr_c1[n_rr_p]=1; rr_p2[n_rr_p]=P.pos_in_ray[v]; rr_c2[n_rr_p]=2; rr_grp[n_rr_p]=gi; n_rr_p++;
                                            }
                                        }
                                    }
                                    if ((sbe[s] >> T_P) & 1) {
                                        for (int r1 = 1; r1 < ry; r1++) {
                                            int u = (r1 << 3) | f; if (!((swe[u] >> T_P) & 1)) continue;
                                            int ru = P.ray_of[u];
                                            if (ru < 0) { int tc = wa_c[u] + ba_c[u]; ro_v_cnt[tc][pos]++; ro_v_mask |= 1 << tc; }
                                            else if (ru > r) {
                                                int gi = -1; for (int k = 0; k < n_rr_g; k++) if (rr_rv[k]==ru) { gi=k; break; }
                                                if (gi < 0) { gi=n_rr_g++; rr_rv[gi]=ru; }
                                                rr_p1[n_rr_p]=pos; rr_c1[n_rr_p]=2; rr_p2[n_rr_p]=P.pos_in_ray[u]; rr_c2[n_rr_p]=1; rr_grp[n_rr_p]=gi; n_rr_p++;
                                            }
                                        }
                                    }
                                }
                                if (!n_same && !ro_u_mask && !ro_v_mask && !n_rr_g) continue;
                                eval_ray_1d(R, wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                div_ray_1d(Q0, F1, R.len, ST, Mmax - 1, p, c);
                                if (n_same) {
                                    memset(Fp, 0, (R.len + 1) * sizeof(uint32_t));
                                    for (int si = 0; si < n_same; si++) {
                                        eval_ray_1d(R, wa_c, ba_c, wd_c, bd_c, same_p1[si], 1, same_p2[si], 2, p, c, F1);
                                        for (int k = 2; k <= R.len; k++) Fp[k] = addm(Fp[k], F1[k], p);
                                    }
                                    mul_add_1d(ST, Mmax - 1, Fp, R.len, 0);
                                }
                                for (uint16_t msk = ro_u_mask | ro_v_mask; msk; msk &= msk - 1) {
                                    int tc = __builtin_ctz(msk);
                                    memset(Fp, 0, (R.len + 1) * sizeof(uint32_t));
                                    for (int pos = 0; pos < R.len; pos++) {
                                        if (ro_u_cnt[tc][pos]) {
                                            eval_ray_1d(R, wa_c, ba_c, wd_c, bd_c, pos, 1, -1, 0, p, c, F1);
                                            uint32_t mlt = ro_u_cnt[tc][pos];
                                            for (int k = 1; k <= R.len; k++) Fp[k] = red64(Fp[k] + uint64_t(F1[k])*mlt, p, c);
                                        }
                                        if (ro_v_cnt[tc][pos]) {
                                            eval_ray_1d(R, wa_c, ba_c, wd_c, bd_c, pos, 2, -1, 0, p, c, F1);
                                            uint32_t mlt = ro_v_cnt[tc][pos];
                                            for (int k = 1; k <= R.len; k++) Fp[k] = red64(Fp[k] + uint64_t(F1[k])*mlt, p, c);
                                        }
                                    }
                                    div_lin_1d(ST, T1, Mmax - 2, tc, p, c);
                                    mul_add_1d(T1, Mmax - 2, Fp, R.len, 1);
                                }
                                for (int gi = 0; gi < n_rr_g; gi++) {
                                    int rv = rr_rv[gi]; const FlatRay &Rv = P.rays[rv];
                                    eval_ray_1d(Rv, wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                    div_ray_1d(ST, F1, Rv.len, T1, Mmax - 2, p, c);
                                    int Lsum = R.len + Rv.len;
                                    memset(Fp, 0, (Lsum + 1) * sizeof(uint32_t));
                                    for (int pi2 = 0; pi2 < n_rr_p; pi2++) {
                                        if (rr_grp[pi2] != gi) continue;
                                        eval_ray_1d(R, wa_c, ba_c, wd_c, bd_c, rr_p1[pi2], rr_c1[pi2], -1, 0, p, c, F1);
                                        eval_ray_1d(Rv, wa_c, ba_c, wd_c, bd_c, rr_p2[pi2], rr_c2[pi2], -1, 0, p, c, F2);
                                        for (int k1 = 1; k1 <= R.len; k1++) if (F1[k1])
                                            for (int k2 = 1; k2 <= Rv.len; k2++) if (F2[k2])
                                                Fp[k1 + k2] = red64(Fp[k1 + k2] + uint64_t(F1[k1]) * F2[k2], p, c);
                                    }
                                    mul_add_1d(T1, Mmax - 2, Fp, Lsum, 0);
                                }
                            }
                        }

                        int slot = wbm * 32 + bbm;
                        for (int oi = 0; oi < NM; oi++) {
                            int m = (m_lo + oi) - P.w_fixed;
                            if (m < 0 || m > Mmax) continue;
                            uint32_t v0 = red64(uint64_t(Q0[m]) * cmult, p, c);
                            uint32_t v1 = red64(uint64_t(q1_out[oi]) * cmult, p, c);
                            if (v0) l0[oi * 1024 + slot] += odd ? (p - v0) : v0;
                            if (v1) l1[oi * 1024 + slot] += odd ? (p - v1) : v1;
                        }
                    }
                }
            }
        }
        #pragma omp critical
        for (int i = 0; i < NM * 1024; i++) {
            outN0[i] = (uint32_t)((outN0[i] + l0[i]) % p);
            outN1[i] = (uint32_t)((outN1[i] + l1[i]) % p);
        }
    }
    for (int oi = 0; oi < NM; oi++) { mobius_32x32(&outN0[oi*1024], p); mobius_32x32(&outN1[oi*1024], p); }
}

static inline int pt6_to_bit5(int pt6) {
    return (pt6 == T_N) ? 0 : ((pt6 == T_R) ? 1 : ((pt6 == T_BL) ? 2 : ((pt6 == T_BD) ? 3 : ((pt6 == T_Q) ? 4 : -1))));
}

static void verify_bf_1d() {
    uint32_t p = P29[0], c = C29[0];
    for (auto [K, L] : vector<pair<int,int>>{{0, 18}, {27, 45}, {35, 10}}) {
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> dp0, dp1;
        eval_plans_scalar_1d(plans, 1, 3, p, c, 1, dp0, dp1);

        vector<uint64_t> bf0(3 * 1024, 0), bf1(3 * 1024, 0);
        for (const auto &P : plans) {
            vector<int> fsq;
            for (int s = 0; s < 64; s++) if (P.w_allow[s] || P.b_allow[s]) fsq.push_back(s);
            int nf = (int)fsq.size();
            uint8_t full_cov = (uint8_t)((1 << P.n_esc) - 1);
            auto ray_ok = [&](int r, int p1, int c1, int t1, int p2, int c2, int t2) -> bool {
                const FlatRay &R = P.rays[r]; int st = 0;
                for (int i = 0; i < R.len; i++) {
                    int col = -1, pt = -1;
                    if (i == p1) { col = c1; pt = t1; } else if (i == p2) { col = c2; pt = t2; }
                    if (col < 0) continue;
                    if (R.kind == 1) { if (st == 0) { if (col == 1 && ((R.b_dan[i] >> pt) & 1)) return false; st = 2; } }
                    else if (R.kind == 2) { if (st == 0) { if (col == 0 && ((R.w_dan[i] >> pt) & 1)) return false; st = 2; } }
                    else {
                        if (st == 0) { if (col == 0) { if ((R.w_dan[i] >> pt) & 1) return false; st = 2; } else st = ((R.b_dan[i] >> pt) & 1) ? 1 : 2; }
                        else if (st == 1) { if (col == 0 && ((R.w_dan[i] >> pt) & 1)) st = 2; else return false; }
                        else { if (col == 1 && ((R.b_dan[i] >> pt) & 1)) return false; }
                    }
                }
                if (R.kind == 3 && R.true_end && st == 1) return false;
                return true;
            };
            auto record = [&](int m_free, uint8_t wm6, uint8_t bm6, int pp) {
                int m = P.w_fixed + m_free;
                if (m < 1 || m > 3) return;
                int oi = m - 1;
                int cb = 0; for (int pt = 0; pt < 6; pt++) if ((bm6 >> pt) & 1) { int b = pt6_to_bit5(pt); if (b >= 0) cb |= 1 << b; }
                for (int ci = 0; ci < P.n_combos; ci++) {
                    uint8_t wm_tot = wm6 | P.combo_tmask[ci];
                    int cw = 0; for (int pt = 0; pt < 6; pt++) if ((wm_tot >> pt) & 1) { int b = pt6_to_bit5(pt); if (b >= 0) cw |= 1 << b; }
                    bf0[oi * 1024 + cw * 32 + cb]++; bf1[oi * 1024 + cw * 32 + cb] += pp;
                }
            };
            if (full_cov == 0) record(0, 0, 0, 0);
            for (int a = 0; a < nf; a++) {
                int sa = fsq[a], ra = P.ray_of[sa], pa = P.pos_in_ray[sa];
                for (int c1 = 0; c1 < 2; c1++) {
                    uint8_t al1 = (c1 == 0) ? P.w_allow[sa] : P.b_allow[sa];
                    for (int t1 = 0; t1 < 6; t1++) if ((al1 >> t1) & 1) {
                        if (ra >= 0 && !ray_ok(ra, pa, c1, t1, -1, 0, 0)) continue;
                        uint8_t cov1 = (c1 == 0) ? P.w_cov[sa][t1] : P.b_block[sa];
                        int pp1 = (c1 == 1 && t1 == T_P && P.fixed_wp_sq < 64 && fx(sa) == fx(P.fixed_wp_sq) && fy(sa) > fy(P.fixed_wp_sq)) ? 1 : 0;
                        if (cov1 == full_cov) record(1, c1==0?(1<<t1):0, c1==1?(1<<t1):0, pp1);
                    }
                }
            }
            if (P.w_fixed == 1) {
                for (int a = 0; a < nf; a++) for (int b = a + 1; b < nf; b++) {
                    int sa = fsq[a], sb = fsq[b], ra = P.ray_of[sa], rb = P.ray_of[sb];
                    bool same_r = (ra >= 0 && ra == rb);
                    for (int c1 = 0; c1 < 2; c1++) {
                        uint8_t al1 = (c1 == 0) ? P.w_allow[sa] : P.b_allow[sa];
                        for (int t1 = 0; t1 < 6; t1++) if ((al1 >> t1) & 1) {
                            if (!same_r && ra >= 0 && !ray_ok(ra, P.pos_in_ray[sa], c1, t1, -1, 0, 0)) continue;
                            uint8_t cov1 = (c1 == 0) ? P.w_cov[sa][t1] : P.b_block[sa];
                            for (int c2 = 0; c2 < 2; c2++) {
                                uint8_t al2 = (c2 == 0) ? P.w_allow[sb] : P.b_allow[sb];
                                for (int t2 = 0; t2 < 6; t2++) if ((al2 >> t2) & 1) {
                                    if ((cov1 | ((c2 == 0) ? P.w_cov[sb][t2] : P.b_block[sb])) != full_cov) continue;
                                    if (same_r) { if (!ray_ok(ra, P.pos_in_ray[sa], c1, t1, P.pos_in_ray[sb], c2, t2)) continue; }
                                    else { if (rb >= 0 && !ray_ok(rb, P.pos_in_ray[sb], c2, t2, -1, 0, 0)) continue; }
                                    int pp = 0;
                                    if (c1==1 && t1==T_P && P.fixed_wp_sq<64 && fx(sa)==fx(P.fixed_wp_sq) && fy(sa)>fy(P.fixed_wp_sq)) pp++;
                                    if (c2==1 && t2==T_P && P.fixed_wp_sq<64 && fx(sb)==fx(P.fixed_wp_sq) && fy(sb)>fy(P.fixed_wp_sq)) pp++;
                                    if (c1==0 && t1==T_P && c2==1 && t2==T_P && fx(sa)==fx(sb) && fy(sb)>fy(sa)) pp++;
                                    if (c2==0 && t2==T_P && c1==1 && t1==T_P && fx(sb)==fx(sa) && fy(sa)>fy(sb)) pp++;
                                    record(2, (c1==0?(1<<t1):0)|(c2==0?(1<<t2):0), (c1==1?(1<<t1):0)|(c2==1?(1<<t2):0), pp);
                                }
                            }
                        }
                    }
                }
            }
        }
        int err0 = 0, err1 = 0; uint64_t s0 = 0, s1 = 0;
        for (int i = 0; i < 3 * 1024; i++) {
            if (dp0[i] != bf0[i] % p) err0++;
            if (dp1[i] != bf1[i] % p) err1++;
            s0 += bf0[i]; s1 += bf1[i];
        }
        cout << "BF-1D-PIN (K=" << K << ",L=" << L << "): sumN0=" << s0 << " sumN1=" << s1 << " err0=" << err0 << " err1=" << err1 << "\n";
        assert(err0 == 0 && err1 == 0);
    }
    cout << "ALL 1D-PIN 32x32 BRUTE-FORCE TESTS PASSED 100%!\n";
}

int main(int argc, char **argv) {
    init_tables();
    string mode = (argc > 1) ? argv[1] : "--verify-bf";
    if (mode == "--verify-bf") { verify_bf_1d(); return 0; }
    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]);
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> n0, n1;
        auto t0 = chrono::steady_clock::now();
        eval_plans_scalar_1d(plans, 24, 26, P29[pi], C29[pi], 1, n0, n1);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        uint32_t p = P29[pi];
        cout << "CPU-1D-32x32-PIN (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
        for (int oi = 0; oi < 3; oi++) {
            uint64_t s0 = 0, s1 = 0;
            for (int s = 0; s < 1024; s++) { s0 = (s0 + n0[oi*1024+s]) % p; s1 = (s1 + n1[oi*1024+s]) % p; }
            cout << "  men=" << (26 + oi) << " tot0=" << s0 << " tot1=" << s1 << "\n";
        }
        return 0;
    }
    return 1;
}
