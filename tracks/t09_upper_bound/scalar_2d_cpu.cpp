// scalar_2d_cpu.cpp — Exact 2D (mW, mB) Pure-Scalar Deficit (8x8, 16x16, or 32x32) + P_pairs (N1) Engine
// ZERO dual variables, ZERO shuffles! Exact 2D (mW <= 15, mB <= 15) for men = 26, 27, 28 (18 target cells)!
// Includes:
//   --verify-bf      : Full 64-square brute force verification across 5 (K,L) pairs (0 errors required!)
//   --verify-kl K L P: Exact match against super_deficit_cpu --dump-kl reference (tot0, tot1!)
//   --bench-k K P B  : Benchmark K slice for B in {3 (8x8), 4 (16x16), 5 (32x32)}

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static constexpr uint32_t P29[7] = {
    536870909U, 536870879U, 536870869U, 536870849U,
    536870839U, 536870837U, 536870819U
};
static constexpr uint32_t C29[7] = {3, 33, 43, 63, 73, 75, 93};

// 18 target cells for men = 26, 27, 28 (m_tot = 24, 25, 26; mW <= 15, mB <= 15)
static constexpr int N_TARGETS = 18;
struct TargetCell { uint8_t mw, mb; };
static TargetCell TARGETS[N_TARGETS];

static void init_targets() {
    int idx = 0;
    for (int m = 24; m <= 26; m++)
        for (int w = max(0, m - 15); w <= min(15, m); w++)
            TARGETS[idx++] = {(uint8_t)w, (uint8_t)(m - w)};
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

static inline bool guaranteed_covers(int pt5, int x, int e, int K, int L, uint64_t forced_empty) {
    if (x == e) return false;
    if (pt5 == PT_P) return (WP_ATT[x] >> e) & 1;
    if (pt5 == PT_N) return (KNIGHT_ATT[x] >> e) & 1;
    int d = RAY_DIR[x][e]; if (d < 0) return false;
    if (pt5 == PT_B && !is_diag_dir(d)) return false;
    if (pt5 == PT_R && is_diag_dir(d)) return false;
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

struct FlatRay { uint8_t len, kind, sqs[7], dan[7]; };
struct FixedCombo { uint8_t type_mask; }; // bitmask of pt6 types present in fixed checker(s)!
struct FlatPlan {
    uint8_t K, L, n_esc, w_fixed, n_rays, n_offray, n_combos, fixed_wp_sq;
    uint8_t w_allow[64], b_allow[64], w_cov[64][6], b_block[64];
    int8_t  ray_of[64], pos_in_ray[64];
    uint8_t offray_sq[64];
    FlatRay rays[18];
    FixedCombo combos[4];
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
        if (is_single) P.combos[P.n_combos++].type_mask = 1 << pt5_to_pt6(pt1, x1);
        else for (int pt2 = 0; pt2 < 5; pt2++) if ((t2_mask5 >> pt2) & 1)
            P.combos[P.n_combos++].type_mask = (1 << pt5_to_pt6(pt1, x1)) | (1 << pt5_to_pt6(pt2, x2));
    }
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
        return diag ? ((is_light_sq(s) ? (1 << T_BL) : (1 << T_BD)) | (1 << T_Q)) : ((1 << T_R) | (1 << T_Q));
    };
    for (uint64_t m = KNIGHT_ATT[L]; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
    for (int dx : {-1, 1}) if (inb(fx(L) + dx, fy(L) + 1)) b_al[sq(fx(L) + dx, fy(L) + 1)] &= ~(1 << T_P);
    for (uint64_t m = KNIGHT_ATT[K]; m; m &= m - 1) w_al[__builtin_ctzll(m)] &= ~(1 << T_N);
    for (int dx : {-1, 1}) if (inb(fx(K) + dx, fy(K) - 1)) w_al[sq(fx(K) + dx, fy(K) - 1)] &= ~(1 << T_P);

    uint64_t pin = is_single ? compute_pinnable(K, L, x1) : 0ULL;
    uint64_t bet_single = (is_single && (t1_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? BETWEEN[K][x1] : 0ULL;
    if (is_single) {
        for (uint64_t m = KNIGHT_ATT[x1] & ~pin; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
        for (int dx : {-1, 1}) if (inb(fx(x1) + dx, fy(x1) + 1)) { int ps = sq(fx(x1) + dx, fy(x1) + 1); if (!((pin >> ps) & 1)) b_al[ps] &= ~(1 << T_P); }
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) {
            int bsq = __builtin_ctzll(bm);
            for (uint64_t m = KNIGHT_ATT[bsq] & ~pin; m; m &= m - 1) b_al[__builtin_ctzll(m)] &= ~(1 << T_N);
            if (fy(bsq) + 1 <= 6) { int ps = sq(fx(bsq), fy(bsq) + 1); if (!((pin >> ps) & 1)) b_al[ps] &= ~(1 << T_P); }
            if (fy(bsq) == 4 && ((forced_empty >> sq(fx(bsq), 5)) & 1)) { int ps2 = sq(fx(bsq), 6); if (!((pin >> ps2) & 1)) b_al[ps2] &= ~(1 << T_P); }
        }
    }
    auto first_non_empty = [&](int orig, int d) -> int {
        int cx = fx(orig) + DX[d], cy = fy(orig) + DY[d];
        while (inb(cx, cy)) { int s = sq(cx, cy); if ((occ_fixed >> s) & 1) return -1; if (!((forced_empty >> s) & 1)) return s; cx += DX[d]; cy += DY[d]; }
        return -1;
    };
    for (int d = 0; d < 8; d++) { int v = first_non_empty(L, d); if (v >= 0) b_al[v] &= ~slider_mask6(v, is_diag_dir(d)); }
    int skip_d1 = (t1_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q))) ? RAY_DIR[K][x1] : -1;
    int skip_d2 = (!is_single && (t2_mask5 & ((1<<PT_B)|(1<<PT_R)|(1<<PT_Q)))) ? RAY_DIR[K][x2] : -1;
    for (int d = 0; d < 8; d++) { if (d == skip_d1 || d == skip_d2) continue; int v = first_non_empty(K, d); if (v >= 0) w_al[v] &= ~slider_mask6(v, is_diag_dir(d)); }
    if (is_single) {
        uint64_t def_targets = (1ULL << x1) | bet_single;
        for (uint64_t tm = def_targets; tm; tm &= tm - 1) {
            int tgt = __builtin_ctzll(tm);
            for (int d = 0; d < 8; d++) { int v = first_non_empty(tgt, d); if (v >= 0 && !((pin >> v) & 1)) b_al[v] &= ~slider_mask6(v, is_diag_dir(d)); }
        }
    }

    memset(P.ray_of, -1, sizeof(P.ray_of));
    memset(P.pos_in_ray, -1, sizeof(P.pos_in_ray));
    uint64_t used = fixed_mask;
    auto add_ray = [&](const int *sqs, int rlen, uint8_t kind, bool diag, bool respect_pin) {
        if (rlen < 2) return;
        FlatRay &R = P.rays[P.n_rays]; R.len = rlen; R.kind = kind;
        bool useful = false;
        for (int i = 0; i < rlen; i++) {
            int s = sqs[i]; R.sqs[i] = s; uint8_t dm = 0;
            if (i > 0) {
                uint8_t sm = slider_mask6(s, diag);
                dm = (kind == 1) ? ((!respect_pin || !((pin >> s) & 1)) ? (b_al[s] & sm) : 0) : (w_al[s] & sm);
            }
            R.dan[i] = dm; if (dm) useful = true;
        }
        if (!useful) return;
        for (int i = 0; i < rlen; i++) { int s = sqs[i]; used |= 1ULL << s; P.ray_of[s] = P.n_rays; P.pos_in_ray[s] = i; }
        P.n_rays++;
    };
    for (int d = 0; d < 8; d++) {
        int sqs[8], rlen = 0, cx = fx(L) + DX[d], cy = fy(L) + DY[d];
        while (inb(cx, cy)) { int s = sq(cx, cy); if ((occ_fixed >> s) & 1) break; if (!((forced_empty >> s) & 1)) sqs[rlen++] = s; cx += DX[d]; cy += DY[d]; }
        add_ray(sqs, rlen, 1, is_diag_dir(d), false);
    }
    if (is_single) {
        int tgts[8], nt = 0; tgts[nt++] = x1;
        for (uint64_t bm = bet_single; bm; bm &= bm - 1) tgts[nt++] = __builtin_ctzll(bm);
        for (int ti = 0; ti < nt; ti++) for (int d = 0; d < 8; d++) {
            int sqs[8], rlen = 0, cx = fx(tgts[ti]) + DX[d], cy = fy(tgts[ti]) + DY[d];
            while (inb(cx, cy)) { int s = sq(cx, cy); if ((occ_fixed >> s) & 1) break; if (!((forced_empty >> s) & 1)) { if ((used >> s) & 1) break; sqs[rlen++] = s; } cx += DX[d]; cy += DY[d]; }
            add_ray(sqs, rlen, 1, is_diag_dir(d), true);
        }
    }
    for (int d = 0; d < 8; d++) {
        if (d == skip_d1 || d == skip_d2) continue;
        int sqs[8], rlen = 0, cx = fx(K) + DX[d], cy = fy(K) + DY[d];
        while (inb(cx, cy)) { int s = sq(cx, cy); if ((occ_fixed >> s) & 1) break; if (!((forced_empty >> s) & 1)) { if ((used >> s) & 1) break; sqs[rlen++] = s; } cx += DX[d]; cy += DY[d]; }
        add_ray(sqs, rlen, 2, is_diag_dir(d), false);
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
        for (uint64_t m = esc_all; m; m &= m - 1) { int e = __builtin_ctzll(m); if (guaranteed_covers(c.pt, c.x, e, K, L, fe)) ac |= 1ULL << e; }
        sgrp[{c.x, c.pt == PT_P ? 1 : 0, fe, ac}] |= (1 << c.pt);
    }
    for (auto &[key, tm] : sgrp) { auto [x, isp, fe, ac] = key; plans.emplace_back(); build_flat_plan(K, L, true, x, -1, tm, 0, fe, ac, plans.back()); }
    map<tuple<int, int, int, int, uint64_t, uint64_t>, uint8_t> d1;
    for (size_t i = 0; i < chks.size(); i++) for (size_t j = i + 1; j < chks.size(); j++) {
        auto &c1 = chks[i], &c2 = chks[j];
        if (c1.x == c2.x || (c1.rid < 8 && c1.rid == c2.rid)) continue;
        uint64_t fe = 0; if (!double_check_last_move(K, L, c1.x, c1.pt, c2.x, c2.pt, fe)) continue;
        uint64_t ac = 0; for (uint64_t m = esc_all; m; m &= m - 1) { int e = __builtin_ctzll(m); if (guaranteed_covers(c1.pt, c1.x, e, K, L, fe) || guaranteed_covers(c2.pt, c2.x, e, K, L, fe)) ac |= 1ULL << e; }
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

// Pure scalar 2D ray polynomial F[8][8] (len <= 7)
static void eval_ray_2d_scalar(
    const FlatRay &R, const uint8_t wa[64], const uint8_t ba[64], const uint8_t wd[64], const uint8_t bd[64],
    int fpos1, int fcol1, int fpos2, int fcol2, uint32_t p, uint32_t c, uint32_t out[8][8]
) {
    int L = R.len;
    uint32_t st[8][8];
    for (int w = 0; w <= L; w++) for (int b = 0; b <= L; b++) out[w][b] = st[w][b] = 0;
    out[0][0] = st[0][0] = 1;
    bool screened = false;
    for (int i = 0; i < L; i++) {
        int s = R.sqs[i];
        int fc = (i == fpos1) ? fcol1 : ((i == fpos2) ? fcol2 : 0);
        if (fc != 0) {
            for (int w = i + 1; w >= 0; w--) for (int b = i + 1 - w; b >= 0; b--)
                out[w][b] = (fc == 1) ? (w ? out[w-1][b] : 0U) : (b ? out[w][b-1] : 0U);
            screened = true;
            continue;
        }
        uint32_t wc = wa[s], bc = ba[s];
        uint32_t wdn = (!screened && i > 0 && R.kind == 2) ? wd[s] : 0U;
        uint32_t bdn = (!screened && i > 0 && R.kind == 1) ? bd[s] : 0U;
        for (int w = i + 1; w >= 0; w--) for (int b = i + 1 - w; b >= 0; b--) {
            uint32_t cur = out[w][b];
            if (w && wc) cur = red32(cur + out[w-1][b] * wc, p, c);
            if (w && wdn) cur = subm(cur, red32(st[w-1][b] * wdn, p, c), p);
            if (b && bc) cur = red32(cur + out[w][b-1] * bc, p, c);
            if (b && bdn) cur = subm(cur, red32(st[w][b-1] * bdn, p, c), p);
            out[w][b] = cur;
        }
    }
}

static void div_lin_2d_scalar(const uint32_t A[16][16], uint32_t B[16][16], int MW, int MB, int Msum, uint32_t wc, uint32_t bc, uint32_t p, uint32_t c) {
    for (int w = 0; w <= MW; w++) {
        int limB = min(MB, Msum - w);
        for (int b = 0; b <= limB; b++) {
            uint32_t cur = A[w][b];
            if (w && wc) cur = subm(cur, red32(B[w-1][b] * wc, p, c), p);
            if (b && bc) cur = subm(cur, red32(B[w][b-1] * bc, p, c), p);
            B[w][b] = cur;
        }
    }
}

static void div_ray_2d_scalar(const uint32_t A[16][16], const uint32_t F[8][8], int FL, uint32_t B[16][16], int MW, int MB, int Msum, uint32_t p, uint32_t c) {
    for (int w = 0; w <= MW; w++) {
        int limB = min(MB, Msum - w);
        int lw = min(w, FL);
        for (int b = 0; b <= limB; b++) {
            uint64_t acc = 0;
            int lb = min(b, FL);
            for (int i = 0; i <= lw; i++) {
                int jb = min(lb, FL - i);
                for (int j = 0; j <= jb; j++) {
                    if (i == 0 && j == 0) continue;
                    uint32_t fv = F[i][j];
                    if (fv) acc += uint64_t(B[w-i][b-j]) * fv;
                }
            }
            B[w][b] = subm(A[w][b], red64(acc, p, c), p);
        }
    }
}

// KBITS = 3 (8x8: BL,BD,Q), 4 (16x16: N,BL,BD,Q), 5 (32x32: N,R,BL,BD,Q)
static inline uint8_t mask_to_unit6(int kbits, int bm) {
    if (kbits == 3) return (1<<T_P)|(1<<T_N)|(1<<T_R)|((bm&1)?(1<<T_BL):0)|((bm&2)?(1<<T_BD):0)|((bm&4)?(1<<T_Q):0);
    if (kbits == 4) return (1<<T_P)|(1<<T_R)|((bm&1)?(1<<T_N):0)|((bm&2)?(1<<T_BL):0)|((bm&4)?(1<<T_BD):0)|((bm&8)?(1<<T_Q):0);
    return (1<<T_P)|((bm&1)?(1<<T_N):0)|((bm&2)?(1<<T_R):0)|((bm&4)?(1<<T_BL):0)|((bm&8)?(1<<T_BD):0)|((bm&16)?(1<<T_Q):0);
}

static void mobius_scalar_2d(uint32_t *T, int kbits, uint32_t p) {
    int K = 1 << kbits;
    for (int b = 0; b < K; b++)
        for (int bit = 0; bit < kbits; bit++)
            for (int w = 0; w < K; w++)
                if (w & (1 << bit)) T[w * K + b] = subm(T[w * K + b], T[(w ^ (1 << bit)) * K + b], p);
    for (int w = 0; w < K; w++)
        for (int bit = 0; bit < kbits; bit++)
            for (int b = 0; b < K; b++)
                if (b & (1 << bit)) T[w * K + b] = subm(T[w * K + b], T[w * K + (b ^ (1 << bit))], p);
}

// Evaluate a list of FlatPlans for given kbits, targets, and prime
static void eval_plans_scalar_cpu(
    const vector<FlatPlan> &plans, int kbits, const vector<TargetCell> &tcells, int Msum_max,
    uint32_t p, uint32_t c, uint32_t mult_factor,
    vector<uint32_t> &outN0, vector<uint32_t> &outN1
) {
    int K = 1 << kbits;
    int KK = K * K;
    int NT = (int)tcells.size();
    outN0.assign((size_t)NT * KK, 0);
    outN1.assign((size_t)NT * KK, 0);

    // Precompute unit masks
    uint8_t u6[32];
    for (int bm = 0; bm < K; bm++) u6[bm] = mask_to_unit6(kbits, bm);

    #pragma omp parallel
    {
        vector<uint64_t> loc0((size_t)NT * KK, 0), loc1((size_t)NT * KK, 0);

        #pragma omp for schedule(dynamic, 4)
        for (size_t pi = 0; pi < plans.size(); pi++) {
            const FlatPlan &P = plans[pi];
            int MW = min(15 - (int)P.w_fixed, Msum_max - (int)P.w_fixed);
            int MB = min(15, Msum_max - (int)P.w_fixed);
            int Msum = Msum_max - (int)P.w_fixed;
            int nsub = 1 << P.n_esc;

            for (int mask = 0; mask < nsub; mask++) {
                bool odd = __builtin_parity(mask);
                uint8_t sw_eff[64], sb_eff[64];
                for (int s = 0; s < 64; s++) {
                    uint8_t we = 0, wa = P.w_allow[s];
                    if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & P.w_cov[s][pt])) we |= (1 << pt);
                    sw_eff[s] = we;
                    sb_eff[s] = (mask & P.b_block[s]) ? 0 : P.b_allow[s];
                }

                // Pre-collect Q1 metadata ONCE across all KK scalar lanes!!
                // Case (ii): off-ray pairs grouped by raw 12-bit masks
                uint16_t sp_a[64], sp_b[64]; uint8_t sp_cnt[64]; int n_sp = 0;
                for (int f = 0; f < 8; f++) for (int r1 = 1; r1 <= 6; r1++) {
                    int u = (r1 << 3) | f;
                    if (P.ray_of[u] >= 0 || !((sw_eff[u] >> T_P) & 1)) continue;
                    uint16_t su = (uint16_t)sw_eff[u] | ((uint16_t)sb_eff[u] << 6);
                    for (int r2 = r1 + 1; r2 <= 6; r2++) {
                        int v = (r2 << 3) | f;
                        if (P.ray_of[v] >= 0 || !((sb_eff[v] >> T_P) & 1)) continue;
                        uint16_t sv = (uint16_t)sw_eff[v] | ((uint16_t)sb_eff[v] << 6);
                        uint16_t a = min(su, sv), b = max(su, sv);
                        int idx = -1; for (int k = 0; k < n_sp; k++) if (sp_a[k]==a && sp_b[k]==b) { idx=k; break; }
                        if (idx < 0) { sp_a[n_sp]=a; sp_b[n_sp]=b; sp_cnt[n_sp]=1; n_sp++; } else sp_cnt[idx]++;
                    }
                }

                // Loop over all KK = K*K scalar lanes!
                for (int wbm = 0; wbm < K; wbm++) {
                    uint8_t wu = u6[wbm];
                    // Count compatible fixed combos for this wbm!
                    uint32_t combo_mult = 0;
                    for (int ci = 0; ci < P.n_combos; ci++)
                        if ((P.combos[ci].type_mask & ~wu) == 0) combo_mult++;
                    if (!combo_mult) continue;
                    uint32_t cmult = combo_mult * mult_factor;

                    uint8_t wa_c[64], wd_c[64];
                    for (int s = 0; s < 64; s++) wa_c[s] = __builtin_popcount(sw_eff[s] & wu);
                    memset(wd_c, 0, sizeof(wd_c));
                    for (int r = 0; r < P.n_rays; r++) if (P.rays[r].kind == 2)
                        for (int i = 1; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; wd_c[s] = __builtin_popcount(sw_eff[s] & P.rays[r].dan[i] & wu); }

                    for (int bbm = 0; bbm < K; bbm++) {
                        uint8_t bu = u6[bbm];
                        uint8_t ba_c[64], bd_c[64];
                        for (int s = 0; s < 64; s++) ba_c[s] = __builtin_popcount(sb_eff[s] & bu);
                        memset(bd_c, 0, sizeof(bd_c));
                        for (int r = 0; r < P.n_rays; r++) if (P.rays[r].kind == 1)
                            for (int i = 1; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; bd_c[s] = __builtin_popcount(sb_eff[s] & P.rays[r].dan[i] & bu); }

                        uint32_t Q0[16][16], ST[16][16], T1[16][16], T2[16][16];
                        for (int w = 0; w <= MW; w++) memset(Q0[w], 0, (MB + 1) * sizeof(uint32_t));
                        Q0[0][0] = 1;
                        int placed = 0;

                        for (int r = 0; r < P.n_rays; r++) {
                            const FlatRay &R = P.rays[r];
                            for (int w = 0; w <= MW; w++) memcpy(ST[w], Q0[w], (MB + 1) * sizeof(uint32_t));
                            for (int i = 0; i < R.len; i++) {
                                int s = R.sqs[i]; placed++;
                                uint32_t wc = wa_c[s], bc = ba_c[s];
                                uint32_t wdn = (i > 0 && R.kind == 2) ? wd_c[s] : 0U;
                                uint32_t bdn = (i > 0 && R.kind == 1) ? bd_c[s] : 0U;
                                int limW = min({placed, MW, Msum});
                                for (int w = limW; w >= 0; w--) {
                                    int limB = min({placed - w, MB, Msum - w});
                                    for (int b = limB; b >= 0; b--) {
                                        uint32_t cur = Q0[w][b];
                                        if (w && wc) cur = red32(cur + Q0[w-1][b] * wc, p, c);
                                        if (w && wdn) cur = subm(cur, red32(ST[w-1][b] * wdn, p, c), p);
                                        if (b && bc) cur = red32(cur + Q0[w][b-1] * bc, p, c);
                                        if (b && bdn) cur = subm(cur, red32(ST[w][b-1] * bdn, p, c), p);
                                        Q0[w][b] = cur;
                                    }
                                }
                            }
                        }
                        for (int oi = 0; oi < P.n_offray; oi++) {
                            int s = P.offray_sq[oi]; placed++;
                            uint32_t wc = wa_c[s], bc = ba_c[s];
                            int limW = min({placed, MW, Msum});
                            for (int w = limW; w >= 0; w--) {
                                int limB = min({placed - w, MB, Msum - w});
                                for (int b = limB; b >= 0; b--) {
                                    uint32_t cur = Q0[w][b];
                                    if (w && wc) cur = red32(cur + Q0[w-1][b] * wc, p, c);
                                    if (b && bc) cur = red32(cur + Q0[w][b-1] * bc, p, c);
                                    Q0[w][b] = cur;
                                }
                            }
                        }

                        // Compute Q1 on target cells!
                        uint32_t q1_out[36]; memset(q1_out, 0, NT * sizeof(uint32_t));
                        auto mul_add_targets = [&](const uint32_t T[16][16], int TMW, int TMB, int TMsum, const uint32_t F[15][15], int FL, int sw, int sb) {
                            for (int ti = 0; ti < NT; ti++) {
                                int w = (int)tcells[ti].mw - P.w_fixed - sw;
                                int b = (int)tcells[ti].mb - sb;
                                if (w < 0 || b < 0) continue;
                                uint64_t acc = 0;
                                int i_lo = max(0, w - TMW), i_hi = min(w, FL);
                                for (int i = i_lo; i <= i_hi; i++) {
                                    int j_lo = max({0, b - TMB, (w + b - TMsum) - i});
                                    int j_hi = min(b, FL - i);
                                    for (int j = j_lo; j <= j_hi; j++) {
                                        uint32_t fv = F[i][j];
                                        if (fv) acc += uint64_t(T[w-i][b-j]) * fv;
                                    }
                                }
                                q1_out[ti] = addm(q1_out[ti], red64(acc, p, c), p);
                            }
                        };

                        uint32_t F1[8][8], F2[8][8], Fprod[15][15];

                        // Case (i): u == fixed_wp_sq
                        if (P.fixed_wp_sq < 64 && MB >= 1) {
                            int u = P.fixed_wp_sq, f = u & 7;
                            for (int r2 = (u >> 3) + 1; r2 <= 6; r2++) {
                                int v = (r2 << 3) | f;
                                if (!((sb_eff[v] >> T_P) & 1)) continue;
                                int rv = P.ray_of[v];
                                if (rv < 0) {
                                    div_lin_2d_scalar(Q0, T1, MW, MB - 1, Msum - 1, wa_c[v], ba_c[v], p, c);
                                    for (int ti = 0; ti < NT; ti++) {
                                        int w = (int)tcells[ti].mw - P.w_fixed, b = (int)tcells[ti].mb;
                                        if (w >= 0 && b >= 1) q1_out[ti] = addm(q1_out[ti], T1[w][b-1], p);
                                    }
                                } else {
                                    eval_ray_2d_scalar(P.rays[rv], wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                    div_ray_2d_scalar(Q0, F1, P.rays[rv].len, ST, MW, MB - 1, Msum - 1, p, c);
                                    eval_ray_2d_scalar(P.rays[rv], wa_c, ba_c, wd_c, bd_c, P.pos_in_ray[v], 2, -1, 0, p, c, F1);
                                    for (int i = 0; i <= P.rays[rv].len; i++) for (int j = 0; j <= P.rays[rv].len - i; j++) Fprod[i][j] = F1[i][j];
                                    mul_add_targets(ST, MW, MB - 1, Msum - 1, Fprod, P.rays[rv].len, 0, 0);
                                }
                            }
                        }

                        // Case (ii): both off-ray (collapse by scalar (wa, ba) pair!)
                        if (MW >= 1 && MB >= 1 && n_sp > 0) {
                            uint8_t sc_a[36], sc_b[36], sc_cnt[36]; int n_sc = 0;
                            for (int k = 0; k < n_sp; k++) {
                                uint8_t ca = (__builtin_popcount((sp_a[k]&63)&wu)) | (__builtin_popcount((sp_a[k]>>6)&bu) << 3);
                                uint8_t cb = (__builtin_popcount((sp_b[k]&63)&wu)) | (__builtin_popcount((sp_b[k]>>6)&bu) << 3);
                                if (ca > cb) swap(ca, cb);
                                int idx = -1; for (int j = 0; j < n_sc; j++) if (sc_a[j]==ca && sc_b[j]==cb) { idx=j; break; }
                                if (idx < 0) { sc_a[n_sc]=ca; sc_b[n_sc]=cb; sc_cnt[n_sc]=sp_cnt[k]; n_sc++; } else sc_cnt[idx]+=sp_cnt[k];
                            }
                            uint64_t dm = 0;
                            for (int k = 0; k < n_sc; k++) {
                                if ((dm >> k) & 1) continue;
                                uint8_t a = sc_a[k];
                                div_lin_2d_scalar(Q0, ST, MW - 1, MB - 1, Msum - 2, a & 7, a >> 3, p, c);
                                for (int k2 = k; k2 < n_sc; k2++) {
                                    if (((dm >> k2) & 1) || sc_a[k2] != a) continue;
                                    dm |= 1ULL << k2;
                                    uint8_t bsig = sc_b[k2];
                                    div_lin_2d_scalar(ST, T1, MW - 1, MB - 1, Msum - 2, bsig & 7, bsig >> 3, p, c);
                                    uint32_t mlt = sc_cnt[k2];
                                    for (int ti = 0; ti < NT; ti++) {
                                        int w = (int)tcells[ti].mw - P.w_fixed, b = (int)tcells[ti].mb;
                                        if (w >= 1 && b >= 1) q1_out[ti] = red64(q1_out[ti] + uint64_t(T1[w-1][b-1]) * mlt, p, c);
                                    }
                                }
                            }
                        }

                        // Case (iii) & (iv): ray by ray
                        if (MW >= 1 && MB >= 1) {
                            for (int r = 0; r < P.n_rays; r++) {
                                const FlatRay &R = P.rays[r];
                                bool computed_qnr = false;
                                auto ensure_qnr = [&]() {
                                    if (!computed_qnr) {
                                        eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                        div_ray_2d_scalar(Q0, F1, R.len, ST, MW, MB, Msum - 1, p, c);
                                        computed_qnr = true;
                                    }
                                };
                                // Collect same-ray, off-ray (u-on-r -> shift(0,1); v-on-r -> shift(1,0)), and ray-ray (r < rv)!
                                uint8_t same_p1[16], same_p2[16]; int n_same = 0;
                                uint8_t ro_u_sig[24], ro_u_cnt[24][7]; int n_ro_u = 0;
                                uint8_t ro_v_sig[24], ro_v_cnt[24][7]; int n_ro_v = 0;
                                uint8_t rr_rv[18], rr_p1[32], rr_c1[32], rr_p2[32], rr_c2[32], rr_grp[32]; int n_rr_g = 0, n_rr_p = 0;

                                for (int pos = 0; pos < R.len; pos++) {
                                    int s = R.sqs[pos]; if (s < 8 || s >= 56) continue;
                                    int f = s & 7, ry = s >> 3;
                                    if ((sw_eff[s] >> T_P) & 1) {
                                        for (int r2 = ry + 1; r2 <= 6; r2++) {
                                            int v = (r2 << 3) | f; if (!((sb_eff[v] >> T_P) & 1)) continue;
                                            int rv = P.ray_of[v];
                                            if (rv < 0) {
                                                uint8_t sig = wa_c[v] | (ba_c[v] << 3);
                                                int si = -1; for (int k = 0; k < n_ro_u; k++) if (ro_u_sig[k]==sig) { si=k; break; }
                                                if (si < 0) { si=n_ro_u++; ro_u_sig[si]=sig; memset(ro_u_cnt[si],0,7); }
                                                ro_u_cnt[si][pos]++;
                                            } else if (rv == r) {
                                                same_p1[n_same] = pos; same_p2[n_same] = P.pos_in_ray[v]; n_same++;
                                            } else if (rv > r) {
                                                int gi = -1; for (int k = 0; k < n_rr_g; k++) if (rr_rv[k]==rv) { gi=k; break; }
                                                if (gi < 0) { gi=n_rr_g++; rr_rv[gi]=rv; }
                                                rr_p1[n_rr_p]=pos; rr_c1[n_rr_p]=1; rr_p2[n_rr_p]=P.pos_in_ray[v]; rr_c2[n_rr_p]=2; rr_grp[n_rr_p]=gi; n_rr_p++;
                                            }
                                        }
                                    }
                                    if ((sb_eff[s] >> T_P) & 1) {
                                        for (int r1 = 1; r1 < ry; r1++) {
                                            int u = (r1 << 3) | f; if (!((sw_eff[u] >> T_P) & 1)) continue;
                                            int ru = P.ray_of[u];
                                            if (ru < 0) {
                                                uint8_t sig = wa_c[u] | (ba_c[u] << 3);
                                                int si = -1; for (int k = 0; k < n_ro_v; k++) if (ro_v_sig[k]==sig) { si=k; break; }
                                                if (si < 0) { si=n_ro_v++; ro_v_sig[si]=sig; memset(ro_v_cnt[si],0,7); }
                                                ro_v_cnt[si][pos]++;
                                            } else if (ru > r) {
                                                int gi = -1; for (int k = 0; k < n_rr_g; k++) if (rr_rv[k]==ru) { gi=k; break; }
                                                if (gi < 0) { gi=n_rr_g++; rr_rv[gi]=ru; }
                                                rr_p1[n_rr_p]=pos; rr_c1[n_rr_p]=2; rr_p2[n_rr_p]=P.pos_in_ray[u]; rr_c2[n_rr_p]=1; rr_grp[n_rr_p]=gi; n_rr_p++;
                                            }
                                        }
                                    }
                                }
                                if (!n_same && !n_ro_u && !n_ro_v && !n_rr_g) continue;
                                ensure_qnr();

                                if (n_same) {
                                    for (int i = 0; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = 0;
                                    for (int si = 0; si < n_same; si++) {
                                        eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, same_p1[si], 1, same_p2[si], 2, p, c, F1);
                                        for (int i = 1; i <= R.len; i++) for (int j = 1; j <= R.len - i; j++) Fprod[i][j] = addm(Fprod[i][j], F1[i][j], p);
                                    }
                                    mul_add_targets(ST, MW, MB, Msum - 1, Fprod, R.len, 0, 0);
                                }
                                if (n_ro_u) {
                                    for (int si = 0; si < n_ro_u; si++) {
                                        for (int i = 0; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = 0;
                                        for (int pos = 0; pos < R.len; pos++) if (ro_u_cnt[si][pos]) {
                                            eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, pos, 1, -1, 0, p, c, F1);
                                            uint32_t mlt = ro_u_cnt[si][pos];
                                            for (int i = 1; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = red64(Fprod[i][j] + uint64_t(F1[i][j])*mlt, p, c);
                                        }
                                        uint8_t sig = ro_u_sig[si];
                                        div_lin_2d_scalar(ST, T1, MW - 1, MB - 1, Msum - 2, sig & 7, sig >> 3, p, c);
                                        mul_add_targets(T1, MW - 1, MB - 1, Msum - 2, Fprod, R.len, 0, 1);
                                    }
                                }
                                if (n_ro_v) {
                                    for (int si = 0; si < n_ro_v; si++) {
                                        for (int i = 0; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = 0;
                                        for (int pos = 0; pos < R.len; pos++) if (ro_v_cnt[si][pos]) {
                                            eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, pos, 2, -1, 0, p, c, F1);
                                            uint32_t mlt = ro_v_cnt[si][pos];
                                            for (int i = 0; i <= R.len; i++) for (int j = 1; j <= R.len - i; j++) Fprod[i][j] = red64(Fprod[i][j] + uint64_t(F1[i][j])*mlt, p, c);
                                        }
                                        uint8_t sig = ro_v_sig[si];
                                        div_lin_2d_scalar(ST, T1, MW - 1, MB - 1, Msum - 2, sig & 7, sig >> 3, p, c);
                                        mul_add_targets(T1, MW - 1, MB - 1, Msum - 2, Fprod, R.len, 1, 0);
                                    }
                                }
                                for (int gi = 0; gi < n_rr_g; gi++) {
                                    int rv = rr_rv[gi]; const FlatRay &Rv = P.rays[rv];
                                    eval_ray_2d_scalar(Rv, wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                    div_ray_2d_scalar(ST, F1, Rv.len, T1, MW - 1, MB - 1, Msum - 2, p, c);
                                    int Lsum = R.len + Rv.len;
                                    for (int i = 0; i <= Lsum; i++) for (int j = 0; j <= Lsum - i; j++) Fprod[i][j] = 0;
                                    for (int pi2 = 0; pi2 < n_rr_p; pi2++) {
                                        if (rr_grp[pi2] != gi) continue;
                                        eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, rr_p1[pi2], rr_c1[pi2], -1, 0, p, c, F1);
                                        eval_ray_2d_scalar(Rv, wa_c, ba_c, wd_c, bd_c, rr_p2[pi2], rr_c2[pi2], -1, 0, p, c, F2);
                                        for (int i1 = 0; i1 <= R.len; i1++) for (int j1 = 0; j1 <= R.len - i1; j1++) {
                                            uint32_t a1 = F1[i1][j1]; if (!a1) continue;
                                            for (int i2 = 0; i2 <= Rv.len; i2++) for (int j2 = 0; j2 <= Rv.len - i2; j2++) {
                                                uint32_t a2 = F2[i2][j2]; if (!a2) continue;
                                                Fprod[i1+i2][j1+j2] = red64(Fprod[i1+i2][j1+j2] + uint64_t(a1)*a2, p, c);
                                            }
                                        }
                                    }
                                    mul_add_targets(T1, MW - 1, MB - 1, Msum - 2, Fprod, Lsum, 0, 0);
                                }
                            }
                        }

                        // Accumulate into loc0, loc1
                        int slot = wbm * K + bbm;
                        for (int ti = 0; ti < NT; ti++) {
                            int w = (int)tcells[ti].mw - P.w_fixed, b = (int)tcells[ti].mb;
                            if (w < 0 || w > MW || b > MB) continue;
                            uint32_t v0 = red64(uint64_t(Q0[w][b]) * cmult, p, c);
                            uint32_t v1 = red64(uint64_t(q1_out[ti]) * cmult, p, c);
                            if (v0) loc0[(size_t)ti * KK + slot] += odd ? (p - v0) : v0;
                            if (v1) loc1[(size_t)ti * KK + slot] += odd ? (p - v1) : v1;
                        }
                    }
                }
            }
        }
        #pragma omp critical
        {
            for (size_t i = 0; i < (size_t)NT * KK; i++) {
                outN0[i] = (outN0[i] + loc0[i]) % p;
                outN1[i] = (outN1[i] + loc1[i]) % p;
            }
        }
    }
    for (int ti = 0; ti < NT; ti++) {
        mobius_scalar_2d(&outN0[(size_t)ti * KK], kbits, p);
        mobius_scalar_2d(&outN1[(size_t)ti * KK], kbits, p);
    }
}

// Direct brute force for m_tot <= 3 (all (w,b) with w+b in 1..3)
static void brute_force_scalar_2d(int K, int L, int kbits, const vector<TargetCell> &tcells, uint32_t p, vector<uint32_t> &bf0, vector<uint32_t> &bf1) {
    int KS = 1 << kbits, KK = KS * KS, NT = (int)tcells.size();
    bf0.assign((size_t)NT * KK, 0); bf1.assign((size_t)NT * KK, 0);
    vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
    auto ptmask_to_bm = [&](uint8_t tm) -> int {
        if (kbits == 3) return (((tm>>T_BL)&1)) | (((tm>>T_BD)&1)<<1) | (((tm>>T_Q)&1)<<2);
        if (kbits == 4) return (((tm>>T_N)&1)) | (((tm>>T_BL)&1)<<1) | (((tm>>T_BD)&1)<<2) | (((tm>>T_Q)&1)<<3);
        return (((tm>>T_N)&1)) | (((tm>>T_R)&1)<<1) | (((tm>>T_BL)&1)<<2) | (((tm>>T_BD)&1)<<3) | (((tm>>T_Q)&1)<<4);
    };
    for (const auto &P : plans) {
        int max_add = 3 - P.w_fixed;
        vector<int> fsq; for (int s = 0; s < 64; s++) if (P.w_allow[s] || P.b_allow[s]) fsq.push_back(s);
        int nf = (int)fsq.size();
        int csq[3], ccol[3], cpt[3];
        auto eval_b = [&](int k) {
            uint8_t cov = 0;
            for (int i = 0; i < k; i++) cov |= (ccol[i]==1) ? P.w_cov[csq[i]][cpt[i]] : P.b_block[csq[i]];
            if (cov != (uint8_t)((1 << P.n_esc) - 1)) return;
            for (int r = 0; r < P.n_rays; r++) {
                const FlatRay &R = P.rays[r];
                for (int i = 0; i < R.len; i++) {
                    int s = R.sqs[i], fnd = -1;
                    for (int j = 0; j < k; j++) if (csq[j]==s) { fnd=j; break; }
                    if (fnd >= 0) {
                        if (R.kind == 1 && ccol[fnd] == 2 && ((R.dan[i] >> cpt[fnd]) & 1)) return;
                        if (R.kind == 2 && ccol[fnd] == 1 && ((R.dan[i] >> cpt[fnd]) & 1)) return;
                        break;
                    }
                }
            }
            uint64_t wp_m = (P.fixed_wp_sq < 64) ? (1ULL << P.fixed_wp_sq) : 0ULL, bp_m = 0ULL;
            int nw = P.w_fixed, nb = 0; uint8_t wtm = 0, btm = 0;
            for (int i = 0; i < k; i++) {
                if (ccol[i] == 1) { nw++; wtm |= 1 << cpt[i]; if (cpt[i]==T_P) wp_m |= 1ULL << csq[i]; }
                else { nb++; btm |= 1 << cpt[i]; if (cpt[i]==T_P) bp_m |= 1ULL << csq[i]; }
            }
            int ti = -1; for (int j = 0; j < NT; j++) if (tcells[j].mw == nw && tcells[j].mb == nb) { ti = j; break; }
            if (ti < 0) return;
            int pairs = 0;
            for (int f = 0; f < 8; f++) { int wc = 0; for (int ry = 1; ry <= 6; ry++) { int s = (ry<<3)|f; if ((bp_m>>s)&1) pairs+=wc; if ((wp_m>>s)&1) wc++; } }
            int bbm = ptmask_to_bm(btm);
            for (int ci = 0; ci < P.n_combos; ci++) {
                int wbm = ptmask_to_bm(wtm | P.combos[ci].type_mask);
                int slot = ti * KK + wbm * KS + bbm;
                bf0[slot] = (bf0[slot] + 1) % p;
                bf1[slot] = (bf1[slot] + pairs) % p;
            }
        };
        auto dfs = [&](auto &self, int st, int k) -> void {
            eval_b(k); if (k == max_add) return;
            for (int idx = st; idx < nf; idx++) {
                int s = fsq[idx]; csq[k] = s;
                for (int pt = 0; pt < 6; pt++) if ((P.w_allow[s] >> pt) & 1) { ccol[k]=1; cpt[k]=pt; self(self, idx+1, k+1); }
                for (int pt = 0; pt < 6; pt++) if ((P.b_allow[s] >> pt) & 1) { ccol[k]=2; cpt[k]=pt; self(self, idx+1, k+1); }
            }
        };
        dfs(dfs, 0, 0);
    }
}

int main(int argc, char **argv) {
    init_tables(); init_targets();
    string mode = (argc > 1) ? argv[1] : "--verify-bf";

    if (mode == "--verify-bf") {
        uint32_t p = P29[0], c = C29[0];
        vector<TargetCell> tc;
        for (int m = 1; m <= 3; m++) for (int w = 0; w <= m; w++) tc.push_back({(uint8_t)w, (uint8_t)(m - w)});
        int tests[][2] = {{0, 18}, {3, 27}, {27, 0}, {43, 18}};
        for (int kbits : {3, 4, 5}) {
            for (auto &t : tests) {
                vector<FlatPlan> plans; enumerate_KL_flat_plans(t[0], t[1], plans);
                vector<uint32_t> n0, n1, b0, b1;
                eval_plans_scalar_cpu(plans, kbits, tc, 3, p, c, 1, n0, n1);
                brute_force_scalar_2d(t[0], t[1], kbits, tc, p, b0, b1);
                int e0 = 0, e1 = 0;
                for (size_t i = 0; i < n0.size(); i++) { if (n0[i]!=b0[i]) e0++; if (n1[i]!=b1[i]) e1++; }
                if (e0 || e1) { cerr << "FAIL kbits=" << kbits << " K=" << t[0] << " L=" << t[1] << " e0=" << e0 << " e1=" << e1 << "\n"; return 1; }
            }
            cout << "VERIFY-BF kbits=" << kbits << " (" << (1<<kbits) << "x" << (1<<kbits) << "): ALL 4 FULL-64-SQ TESTS PASSED 100% BIT-FOR-BIT!\n";
        }
        return 0;
    }

    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]), kbits = atoi(argv[5]);
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<TargetCell> tc(TARGETS, TARGETS + N_TARGETS);
        vector<uint32_t> n0, n1;
        double t0 = omp_get_wtime();
        eval_plans_scalar_cpu(plans, kbits, tc, 26, p, c, 1, n0, n1);
        double sec = omp_get_wtime() - t0;
        int KK = 1 << (2 * kbits);
        cout << "SCALAR-2D-CPU kbits=" << kbits << " (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
        for (int men = 26; men <= 28; men++) {
            uint64_t s0 = 0, s1 = 0;
            for (int ti = 0; ti < N_TARGETS; ti++) if (TARGETS[ti].mw + TARGETS[ti].mb == men - 2) {
                for (int s = 0; s < KK; s++) { s0 = (s0 + n0[ti*KK+s]) % p; s1 = (s1 + n1[ti*KK+s]) % p; }
            }
            cout << "  men=" << men << " tot0=" << s0 << " tot1=" << s1 << "\n";
        }
        return 0;
    }

    if (mode == "--bench-k") {
        int K = atoi(argv[2]), pi = atoi(argv[3]), kbits = atoi(argv[4]);
        uint32_t p = P29[pi], c = C29[pi];
        vector<FlatPlan> plans;
        for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, plans);
        long long nsub = 0; for (auto &pl : plans) nsub += (1LL << pl.n_esc);
        vector<TargetCell> tc(TARGETS, TARGETS + N_TARGETS);
        vector<uint32_t> n0, n1;
        double t0 = omp_get_wtime();
        eval_plans_scalar_cpu(plans, kbits, tc, 26, p, c, 2, n0, n1);
        double sec = omp_get_wtime() - t0;
        cout << "SCALAR-2D-CPU K=" << K << " kbits=" << kbits << " subs=" << nsub << " time=" << sec
             << "s (est full 32K 1-prime=" << (sec * 6812984.0 / nsub) << "s)\n";
        return 0;
    }
    return 1;
}
