// scalar_2d_pin_cpu.cpp — Exact CPU Reference + Full-64-Square Brute-Force Verifier for:
//   (1) 100%-sound auto_cov + 3-state K-ray pin automaton (ord=3)
//   (2) Pure-scalar KxK (8x8, 16x16, 32x32) 2D (mW, mB) Q0 + Q1 (P_pairs) engine
//   (3) Independent 1D (mW+mB=m) total check for q0_1d_pin_metal / q0_1d_pin.cu!
//
// Compile:
//   g++ -std=c++20 -O3 -I/Users/computer/checkmate-work/include -Xpreprocessor -fopenmp \
//       -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp \
//       scalar_2d_pin_cpu.cpp -o scalar_2d_pin_cpu
// Usage:
//   ./scalar_2d_pin_cpu --verify-bf      (exact 64-sq brute force m=1,2,3 on N0 & N1 for kbits=3,4,5!)
//   ./scalar_2d_pin_cpu --verify-kl 0 18 0 5  (exact 2D N0 & N1 + 1D sumN0 reference!)
//   ./scalar_2d_pin_cpu --verify-1d-k 0 0     (exact 1D sumN0 for K=0 to cross-check q0_1d_pin!)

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

static inline uint8_t mask_to_unit6(int kbits, int bm) {
    if (kbits == 3) return (1<<T_P)|(1<<T_N)|(1<<T_R)|((bm&1)?(1<<T_BL):0)|((bm&2)?(1<<T_BD):0)|((bm&4)?(1<<T_Q):0);
    if (kbits == 4) return (1<<T_P)|(1<<T_R)|((bm&1)?(1<<T_N):0)|((bm&2)?(1<<T_BL):0)|((bm&4)?(1<<T_BD):0)|((bm&8)?(1<<T_Q):0);
    return (1<<T_P)|((bm&1)?(1<<T_N):0)|((bm&2)?(1<<T_R):0)|((bm&4)?(1<<T_BL):0)|((bm&8)?(1<<T_BD):0)|((bm&16)?(1<<T_Q):0);
}

static void eval_ray_2d_scalar(
    const FlatRay &R, const uint8_t wa[64], const uint8_t ba[64], const uint8_t wd[64], const uint8_t bd[64],
    int fpos1, int fcol1, int fpos2, int fcol2, uint32_t p, uint32_t c, uint32_t out[8][8]
) {
    int L = R.len;
    if (R.kind == 1 || R.kind == 2) {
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
                screened = true; continue;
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
    } else { // kind == 3: exact 3-state (E, Pn, Dn) polynomial!
        uint32_t E[8][8], Pn[8][8], Dn[8][8];
        for (int w = 0; w <= L; w++) for (int b = 0; b <= L; b++) E[w][b] = Pn[w][b] = Dn[w][b] = 0;
        E[0][0] = 1;
        for (int i = 0; i < L; i++) {
            int s = R.sqs[i];
            int fc = (i == fpos1) ? fcol1 : ((i == fpos2) ? fcol2 : 0);
            if (fc == 1) { // forced White pawn (safe White, never a slider pinner)
                for (int w = i + 1; w >= 0; w--) for (int b = i + 1 - w; b >= 0; b--) {
                    Dn[w][b] = w ? addm(Dn[w-1][b], E[w-1][b], p) : 0U;
                    Pn[w][b] = 0; E[w][b] = 0;
                }
                continue;
            }
            if (fc == 2) { // forced Black pawn
                bool is_bp = ((R.b_dan[i] >> T_P) & 1) != 0;
                for (int w = i + 1; w >= 0; w--) for (int b = i + 1 - w; b >= 0; b--) {
                    if (is_bp) {
                        Pn[w][b] = b ? E[w][b-1] : 0U;
                        Dn[w][b] = 0;
                    } else {
                        Dn[w][b] = b ? addm(Dn[w][b-1], E[w][b-1], p) : 0U;
                        Pn[w][b] = 0;
                    }
                    E[w][b] = 0;
                }
                continue;
            }
            uint32_t we = wa[s], wp = (i > 0) ? wd[s] : 0U, ws = we - wp;
            uint32_t bp = bd[s], bs = ba[s] - bp;
            for (int w = i + 1; w >= 0; w--) for (int b = i + 1 - w; b >= 0; b--) {
                uint32_t dn = Dn[w][b];
                if (w) {
                    if (we) dn = red32(dn + Dn[w-1][b] * we, p, c);
                    if (ws) dn = red32(dn + E[w-1][b] * ws, p, c);
                    if (wp) dn = red32(dn + Pn[w-1][b] * wp, p, c);
                }
                if (b && bs) {
                    dn = red32(dn + Dn[w][b-1] * bs, p, c);
                    dn = red32(dn + E[w][b-1] * bs, p, c);
                }
                uint32_t pn = Pn[w][b];
                if (b && bp) pn = red32(pn + E[w][b-1] * bp, p, c);
                Dn[w][b] = dn; Pn[w][b] = pn;
            }
        }
        for (int w = 0; w <= L; w++) for (int b = 0; b <= L - w; b++) {
            uint32_t tot = addm(E[w][b], Dn[w][b], p);
            if (!R.true_end) tot = addm(tot, Pn[w][b], p);
            out[w][b] = tot;
        }
    }
}

static void div_lin_2d(const uint32_t A[16][16], uint32_t B[16][16], int MW, int MB, int Msum, uint32_t wc, uint32_t bc, uint32_t p, uint32_t c) {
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

static void div_ray_2d(const uint32_t A[16][16], const uint32_t F[8][8], int FL, uint32_t B[16][16], int MW, int MB, int Msum, uint32_t p, uint32_t c) {
    for (int w = 0; w <= MW; w++) {
        int limB = min(MB, Msum - w), lw = min(w, FL);
        for (int b = 0; b <= limB; b++) {
            uint64_t acc = 0; int lb = min(b, FL);
            for (int i = 0; i <= lw; i++) {
                int jb = min(lb, FL - i);
                for (int j = 0; j <= jb; j++) {
                    if (i == 0 && j == 0) continue;
                    uint32_t fv = F[i][j]; if (fv) acc += uint64_t(B[w-i][b-j]) * fv;
                }
            }
            B[w][b] = subm(A[w][b], red64(acc, p, c), p);
        }
    }
}

static void mobius_scalar_2d(uint32_t *T, int kbits, uint32_t p) {
    int K = 1 << kbits;
    for (int b = 0; b < K; b++)
        for (int bit = 0; bit < kbits; bit++)
            for (int w = 0; w < K; w++)
                if (w & (1 << bit)) T[w*K+b] = subm(T[w*K+b], T[(w^(1<<bit))*K+b], p);
    for (int w = 0; w < K; w++)
        for (int bit = 0; bit < kbits; bit++)
            for (int b = 0; b < K; b++)
                if (b & (1 << bit)) T[w*K+b] = subm(T[w*K+b], T[w*K+(b^(1<<bit))], p);
}

struct TargetCell { uint8_t mw, mb; };

static void eval_plans_scalar_2d(
    const vector<FlatPlan> &plans, int kbits, const vector<TargetCell> &tcells,
    uint32_t p, uint32_t c, uint32_t mult_factor,
    vector<uint32_t> &outN0, vector<uint32_t> &outN1
) {
    int K = 1 << kbits, KK = K * K, NT = (int)tcells.size();
    outN0.assign(NT * KK, 0); outN1.assign(NT * KK, 0);
    int maxMW = 0, maxMB = 0, maxMsum = 0;
    for (auto &tc : tcells) { maxMW = max(maxMW, (int)tc.mw); maxMB = max(maxMB, (int)tc.mb); maxMsum = max(maxMsum, (int)tc.mw + (int)tc.mb); }

    #pragma omp parallel
    {
        vector<uint64_t> l0(NT * KK, 0), l1(NT * KK, 0);
        #pragma omp for schedule(dynamic, 4)
        for (int pi = 0; pi < (int)plans.size(); pi++) {
            const FlatPlan &P = plans[pi];
            int MW = maxMW - P.w_fixed, MB = maxMB, Msum = maxMsum - P.w_fixed;
            if (MW < 0 || Msum < 0) continue;
            for (int mask = 0; mask < (1 << P.n_esc); mask++) {
                bool odd = __builtin_parity(mask);
                uint8_t sw_eff[64], sb_eff[64];
                for (int s = 0; s < 64; s++) {
                    uint8_t we = 0, wa = P.w_allow[s];
                    if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & P.w_cov[s][pt])) we |= (1 << pt);
                    sw_eff[s] = we; sb_eff[s] = (mask & P.b_block[s]) ? 0 : P.b_allow[s];
                }
                uint16_t sp_a[120], sp_b[120]; uint8_t sp_cnt[120]; int n_sp = 0;
                for (int f = 0; f < 8; f++) for (int r1 = 1; r1 <= 6; r1++) {
                    int u = (r1 << 3) | f; if (P.ray_of[u] >= 0 || !((sw_eff[u] >> T_P) & 1)) continue;
                    uint16_t su = sw_eff[u] | ((uint16_t)sb_eff[u] << 6);
                    for (int r2 = r1 + 1; r2 <= 6; r2++) {
                        int v = (r2 << 3) | f; if (P.ray_of[v] >= 0 || !((sb_eff[v] >> T_P) & 1)) continue;
                        uint16_t sv = sw_eff[v] | ((uint16_t)sb_eff[v] << 6);
                        uint16_t a = min(su, sv), b = max(su, sv);
                        int idx = -1; for (int k = 0; k < n_sp; k++) if (sp_a[k]==a && sp_b[k]==b) { idx=k; break; }
                        if (idx < 0) { sp_a[n_sp]=a; sp_b[n_sp]=b; sp_cnt[n_sp]=1; n_sp++; } else sp_cnt[idx]++;
                    }
                }
                for (int wbm = 0; wbm < K; wbm++) {
                    uint8_t wu = mask_to_unit6(kbits, wbm);
                    uint32_t combo_mult = 0;
                    for (int ci = 0; ci < P.n_combos; ci++) if ((P.combo_tmask[ci] & ~wu) == 0) combo_mult++;
                    if (!combo_mult) continue;
                    uint32_t cmult = combo_mult * mult_factor;
                    uint8_t wa_c[64], wd_c[64];
                    for (int s = 0; s < 64; s++) { wa_c[s] = __builtin_popcount(sw_eff[s] & wu); wd_c[s] = 0; }
                    for (int r = 0; r < P.n_rays; r++) if (P.rays[r].kind == 2 || P.rays[r].kind == 3)
                        for (int i = 1; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; wd_c[s] = __builtin_popcount(sw_eff[s] & P.rays[r].w_dan[i] & wu); }

                    for (int bbm = 0; bbm < K; bbm++) {
                        uint8_t bu = mask_to_unit6(kbits, bbm);
                        uint8_t ba_c[64], bd_c[64];
                        for (int s = 0; s < 64; s++) { ba_c[s] = __builtin_popcount(sb_eff[s] & bu); bd_c[s] = 0; }
                        for (int r = 0; r < P.n_rays; r++) {
                            if (P.rays[r].kind == 1)
                                for (int i = 1; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; bd_c[s] = __builtin_popcount(sb_eff[s] & P.rays[r].b_dan[i] & bu); }
                            else if (P.rays[r].kind == 3)
                                for (int i = 0; i < P.rays[r].len; i++) { int s = P.rays[r].sqs[i]; bd_c[s] = __builtin_popcount(sb_eff[s] & P.rays[r].b_dan[i] & bu); }
                        }

                        uint32_t Q0[16][16], ST[16][16], T1[16][16];
                        for (int w = 0; w <= MW; w++) memset(Q0[w], 0, (MB + 1) * sizeof(uint32_t));
                        Q0[0][0] = 1; int placed = 0;

                        for (int r = 0; r < P.n_rays; r++) {
                            const FlatRay &R = P.rays[r];
                            if (R.kind == 1 || R.kind == 2) {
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
                            } else { // kind == 3: T = E + Dn formulation!
                                for (int w = 0; w <= MW; w++) { memcpy(ST[w], Q0[w], (MB + 1) * sizeof(uint32_t)); memset(T1[w], 0, (MB + 1) * sizeof(uint32_t)); }
                                for (int i = 0; i < R.len; i++) {
                                    int s = R.sqs[i]; placed++;
                                    uint32_t we = wa_c[s], wp = (i > 0) ? wd_c[s] : 0U;
                                    uint32_t bp = bd_c[s], bs = ba_c[s] - bp;
                                    int limW = min({placed, MW, Msum});
                                    for (int w = limW; w >= 0; w--) {
                                        int limB = min({placed - w, MB, Msum - w});
                                        for (int b = limB; b >= 0; b--) {
                                            uint32_t cur = Q0[w][b];
                                            if (w && we) cur = red32(cur + Q0[w-1][b] * we, p, c);
                                            if (b && bs) cur = red32(cur + Q0[w][b-1] * bs, p, c);
                                            if (w && wp) {
                                                uint32_t diff = subm(T1[w-1][b], ST[w-1][b], p);
                                                cur = red32(cur + diff * wp, p, c);
                                            }
                                            Q0[w][b] = cur;
                                            if (b && bp) T1[w][b] = red32(T1[w][b] + ST[w][b-1] * bp, p, c);
                                        }
                                    }
                                }
                                if (!R.true_end) {
                                    for (int w = 0; w <= MW; w++) {
                                        int limB = min(MB, Msum - w);
                                        for (int b = 0; b <= limB; b++) Q0[w][b] = addm(Q0[w][b], T1[w][b], p);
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

                        // Q1
                        uint32_t q1_out[36]; memset(q1_out, 0, NT * sizeof(uint32_t));
                        auto mul_add_targets = [&](const uint32_t T[16][16], int TMW, int TMB, int TMsum, const uint32_t F[15][15], int FL, int sw, int sb) {
                            for (int ti = 0; ti < NT; ti++) {
                                int w = (int)tcells[ti].mw - P.w_fixed - sw, b = (int)tcells[ti].mb - sb;
                                if (w < 0 || b < 0) continue;
                                uint64_t acc = 0;
                                int i_lo = max(0, w - TMW), i_hi = min(w, FL);
                                for (int i = i_lo; i <= i_hi; i++) {
                                    int j_lo = max({0, b - TMB, (w + b - TMsum) - i}), j_hi = min(b, FL - i);
                                    for (int j = j_lo; j <= j_hi; j++) { uint32_t fv = F[i][j]; if (fv) acc += uint64_t(T[w-i][b-j]) * fv; }
                                }
                                q1_out[ti] = addm(q1_out[ti], red64(acc, p, c), p);
                            }
                        };
                        uint32_t F1[8][8], F2[8][8], Fprod[15][15];

                        if (P.fixed_wp_sq < 64 && MB >= 1) {
                            int u = P.fixed_wp_sq, f = u & 7;
                            for (int r2 = (u >> 3) + 1; r2 <= 6; r2++) {
                                int v = (r2 << 3) | f; if (!((sb_eff[v] >> T_P) & 1)) continue;
                                int rv = P.ray_of[v];
                                if (rv < 0) {
                                    div_lin_2d(Q0, T1, MW, MB - 1, Msum - 1, wa_c[v], ba_c[v], p, c);
                                    for (int ti = 0; ti < NT; ti++) { int w = (int)tcells[ti].mw - P.w_fixed, b = (int)tcells[ti].mb; if (w >= 0 && b >= 1) q1_out[ti] = addm(q1_out[ti], T1[w][b-1], p); }
                                } else {
                                    eval_ray_2d_scalar(P.rays[rv], wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                    div_ray_2d(Q0, F1, P.rays[rv].len, ST, MW, MB - 1, Msum - 1, p, c);
                                    eval_ray_2d_scalar(P.rays[rv], wa_c, ba_c, wd_c, bd_c, P.pos_in_ray[v], 2, -1, 0, p, c, F1);
                                    for (int i = 0; i <= P.rays[rv].len; i++) for (int j = 0; j <= P.rays[rv].len - i; j++) Fprod[i][j] = F1[i][j];
                                    mul_add_targets(ST, MW, MB - 1, Msum - 1, Fprod, P.rays[rv].len, 0, 0);
                                }
                            }
                        }
                        if (MW >= 1 && MB >= 1 && n_sp > 0) {
                            uint8_t sc_a[120], sc_b[120], sc_cnt[120]; int n_sc = 0;
                            for (int k = 0; k < n_sp; k++) {
                                uint8_t ca = __builtin_popcount((sp_a[k]&63)&wu) | (__builtin_popcount((sp_a[k]>>6)&bu) << 3);
                                uint8_t cb = __builtin_popcount((sp_b[k]&63)&wu) | (__builtin_popcount((sp_b[k]>>6)&bu) << 3);
                                if (ca > cb) swap(ca, cb);
                                int idx = -1; for (int j = 0; j < n_sc; j++) if (sc_a[j]==ca && sc_b[j]==cb) { idx=j; break; }
                                if (idx < 0) { sc_a[n_sc]=ca; sc_b[n_sc]=cb; sc_cnt[n_sc]=sp_cnt[k]; n_sc++; } else sc_cnt[idx]+=sp_cnt[k];
                            }
                            uint64_t dm0 = 0, dm1 = 0;
                            auto isd = [&](int k){ return k<64 ? (((dm0>>k)&1)!=0) : (((dm1>>(k-64))&1)!=0); };
                            auto setd = [&](int k){ if (k<64) dm0|=1ULL<<k; else dm1|=1ULL<<(k-64); };
                            for (int k = 0; k < n_sc; k++) {
                                if (isd(k)) continue;
                                uint8_t a = sc_a[k];
                                div_lin_2d(Q0, ST, MW - 1, MB - 1, Msum - 2, a & 7, a >> 3, p, c);
                                for (int k2 = k; k2 < n_sc; k2++) {
                                    if (isd(k2) || sc_a[k2] != a) continue;
                                    setd(k2); uint8_t bsig = sc_b[k2];
                                    div_lin_2d(ST, T1, MW - 1, MB - 1, Msum - 2, bsig & 7, bsig >> 3, p, c);
                                    uint32_t mlt = sc_cnt[k2];
                                    for (int ti = 0; ti < NT; ti++) { int w = (int)tcells[ti].mw - P.w_fixed, b = (int)tcells[ti].mb; if (w >= 1 && b >= 1) q1_out[ti] = red64(q1_out[ti] + uint64_t(T1[w-1][b-1]) * mlt, p, c); }
                                }
                            }
                        }
                        if (MW >= 1 && MB >= 1) {
                            for (int r = 0; r < P.n_rays; r++) {
                                const FlatRay &R = P.rays[r];
                                uint8_t same_p1[16], same_p2[16]; int n_same = 0;
                                uint8_t ro_u_sig[36], ro_u_cnt[36][7]; int n_ro_u = 0;
                                uint8_t ro_v_sig[36], ro_v_cnt[36][7]; int n_ro_v = 0;
                                uint8_t rr_rv[24], rr_p1[36], rr_c1[36], rr_p2[36], rr_c2[36], rr_grp[36]; int n_rr_g = 0, n_rr_p = 0;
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
                                            } else if (rv == r) { same_p1[n_same]=pos; same_p2[n_same]=P.pos_in_ray[v]; n_same++; }
                                            else if (rv > r) {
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
                                eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                div_ray_2d(Q0, F1, R.len, ST, MW, MB, Msum - 1, p, c);
                                if (n_same) {
                                    for (int i = 0; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = 0;
                                    for (int si = 0; si < n_same; si++) {
                                        eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, same_p1[si], 1, same_p2[si], 2, p, c, F1);
                                        for (int i = 1; i <= R.len; i++) for (int j = 1; j <= R.len - i; j++) Fprod[i][j] = addm(Fprod[i][j], F1[i][j], p);
                                    }
                                    mul_add_targets(ST, MW, MB, Msum - 1, Fprod, R.len, 0, 0);
                                }
                                for (int si = 0; si < n_ro_u; si++) {
                                    for (int i = 0; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = 0;
                                    for (int pos = 0; pos < R.len; pos++) if (ro_u_cnt[si][pos]) {
                                        eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, pos, 1, -1, 0, p, c, F1);
                                        uint32_t mlt = ro_u_cnt[si][pos];
                                        for (int i = 1; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = red64(Fprod[i][j] + uint64_t(F1[i][j])*mlt, p, c);
                                    }
                                    uint8_t sig = ro_u_sig[si];
                                    div_lin_2d(ST, T1, MW - 1, MB - 1, Msum - 2, sig & 7, sig >> 3, p, c);
                                    mul_add_targets(T1, MW - 1, MB - 1, Msum - 2, Fprod, R.len, 0, 1);
                                }
                                for (int si = 0; si < n_ro_v; si++) {
                                    for (int i = 0; i <= R.len; i++) for (int j = 0; j <= R.len - i; j++) Fprod[i][j] = 0;
                                    for (int pos = 0; pos < R.len; pos++) if (ro_v_cnt[si][pos]) {
                                        eval_ray_2d_scalar(R, wa_c, ba_c, wd_c, bd_c, pos, 2, -1, 0, p, c, F1);
                                        uint32_t mlt = ro_v_cnt[si][pos];
                                        for (int i = 0; i <= R.len; i++) for (int j = 1; j <= R.len - i; j++) Fprod[i][j] = red64(Fprod[i][j] + uint64_t(F1[i][j])*mlt, p, c);
                                    }
                                    uint8_t sig = ro_v_sig[si];
                                    div_lin_2d(ST, T1, MW - 1, MB - 1, Msum - 2, sig & 7, sig >> 3, p, c);
                                    mul_add_targets(T1, MW - 1, MB - 1, Msum - 2, Fprod, R.len, 1, 0);
                                }
                                for (int gi = 0; gi < n_rr_g; gi++) {
                                    int rv = rr_rv[gi]; const FlatRay &Rv = P.rays[rv];
                                    eval_ray_2d_scalar(Rv, wa_c, ba_c, wd_c, bd_c, -1, 0, -1, 0, p, c, F1);
                                    div_ray_2d(ST, F1, Rv.len, T1, MW - 1, MB - 1, Msum - 2, p, c);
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

                        int slot = wbm * K + bbm;
                        for (int ti = 0; ti < NT; ti++) {
                            int w = (int)tcells[ti].mw - P.w_fixed, b = (int)tcells[ti].mb;
                            if (w < 0 || w > MW || b > MB) continue;
                            uint32_t v0 = red64(uint64_t(Q0[w][b]) * cmult, p, c);
                            uint32_t v1 = red64(uint64_t(q1_out[ti]) * cmult, p, c);
                            if (v0) l0[ti * KK + slot] += odd ? (p - v0) : v0;
                            if (v1) l1[ti * KK + slot] += odd ? (p - v1) : v1;
                        }
                    }
                }
            }
        }
        #pragma omp critical
        for (int i = 0; i < NT * KK; i++) {
            outN0[i] = (uint32_t)((outN0[i] + l0[i]) % p);
            outN1[i] = (uint32_t)((outN1[i] + l1[i]) % p);
        }
    }
    for (int ti = 0; ti < NT; ti++) { mobius_scalar_2d(&outN0[ti*KK], kbits, p); mobius_scalar_2d(&outN1[ti*KK], kbits, p); }
}

// Independent 1D sumN0 reference (NO 72x72, NO shuffles — just pure scalar 1D mW+mB=m DP!)
static void verify_1d_reference(int K, int L_only, int pi) {
    uint32_t p = P29[pi], c = C29[pi];
    vector<FlatPlan> plans;
    int mult = (L_only >= 0) ? 1 : 2;
    if (L_only >= 0) enumerate_KL_flat_plans(K, L_only, plans);
    else for (int L = 0; L < 64; L++) if (L != K && cheb(L, K) >= 2) enumerate_KL_flat_plans(K, L, plans);

    uint64_t tot[3] = {0, 0, 0};
    #pragma omp parallel
    {
        uint64_t lt[3] = {0, 0, 0};
        #pragma omp for schedule(dynamic, 16)
        for (int pi2 = 0; pi2 < (int)plans.size(); pi2++) {
            const FlatPlan &P = plans[pi2];
            uint32_t cmult = (uint32_t)P.n_combos * mult;
            for (int mask = 0; mask < (1 << P.n_esc); mask++) {
                bool odd = __builtin_parity(mask);
                uint8_t swe[64], sbe[64];
                for (int s = 0; s < 64; s++) {
                    uint8_t we = 0, wa = P.w_allow[s];
                    if (wa) for (int pt = 0; pt < 6; pt++) if (((wa >> pt) & 1) && !(mask & P.w_cov[s][pt])) we |= (1 << pt);
                    swe[s] = we; sbe[s] = (mask & P.b_block[s]) ? 0 : P.b_allow[s];
                }
                uint32_t Q[27] = {}, E[27], Pn[27], Dn[27];
                Q[0] = 1; int pl = 0;
                for (int r = 0; r < P.n_rays; r++) {
                    const FlatRay &R = P.rays[r];
                    if (R.kind == 1 || R.kind == 2) {
                        memcpy(E, Q, sizeof(E));
                        for (int i = 0; i < R.len; i++) {
                            int s = R.sqs[i]; pl++;
                            uint32_t wc = __builtin_popcount(swe[s]), bc = __builtin_popcount(sbe[s]);
                            uint32_t dn = (i > 0) ? ((R.kind == 2) ? __builtin_popcount(swe[s] & R.w_dan[i]) : __builtin_popcount(sbe[s] & R.b_dan[i])) : 0;
                            for (int m = min(pl, 26); m >= 1; m--) {
                                uint32_t cur = red64(Q[m] + uint64_t(Q[m-1]) * (wc + bc), p, c);
                                if (dn) cur = subm(cur, red64(uint64_t(E[m-1]) * dn, p, c), p);
                                Q[m] = cur;
                            }
                        }
                    } else {
                        memcpy(E, Q, sizeof(E)); memset(Pn, 0, sizeof(Pn)); memset(Dn, 0, sizeof(Dn));
                        for (int i = 0; i < R.len; i++) {
                            int s = R.sqs[i]; pl++;
                            uint32_t we = __builtin_popcount(swe[s]), wp = (i > 0) ? __builtin_popcount(swe[s] & R.w_dan[i]) : 0, ws = we - wp;
                            uint32_t bp = __builtin_popcount(sbe[s] & R.b_dan[i]), bs = __builtin_popcount(sbe[s]) - bp;
                            for (int m = min(pl, 26); m >= 1; m--) {
                                uint32_t d = red64(Dn[m] + uint64_t(Dn[m-1]) * (we + bs), p, c);
                                d = red64(d + uint64_t(E[m-1]) * (ws + bs), p, c);
                                if (wp) d = red64(d + uint64_t(Pn[m-1]) * wp, p, c);
                                Dn[m] = d;
                                if (bp) Pn[m] = red64(Pn[m] + uint64_t(E[m-1]) * bp, p, c);
                            }
                        }
                        for (int m = 0; m <= 26; m++) {
                            uint32_t t = addm(E[m], Dn[m], p);
                            if (!R.true_end) t = addm(t, Pn[m], p);
                            Q[m] = t;
                        }
                    }
                }
                for (int oi = 0; oi < P.n_offray; oi++) {
                    int s = P.offray_sq[oi]; pl++;
                    uint32_t totc = __builtin_popcount(swe[s]) + __builtin_popcount(sbe[s]);
                    for (int m = min(pl, 26); m >= 1; m--) Q[m] = red64(Q[m] + uint64_t(Q[m-1]) * totc, p, c);
                }
                for (int oi = 0; oi < 3; oi++) {
                    int m = 24 + oi - P.w_fixed;
                    uint32_t v = red64(uint64_t(Q[m]) * cmult, p, c);
                    if (v) lt[oi] += odd ? (p - v) : v;
                }
            }
        }
        #pragma omp critical
        for (int oi = 0; oi < 3; oi++) tot[oi] = (tot[oi] + lt[oi]) % p;
    }
    cout << "CPU-1D-REF K=" << K << " L=" << L_only << ":\n";
    for (int oi = 0; oi < 3; oi++) cout << "  men=" << (26 + oi) << " sumN0=" << tot[oi] << "\n";
}

static inline int pt6_to_coarse_bit(int kbits, int pt6) {
    if (kbits == 3) return (pt6 == T_BL) ? 0 : ((pt6 == T_BD) ? 1 : ((pt6 == T_Q) ? 2 : -1));
    if (kbits == 4) return (pt6 == T_N) ? 0 : ((pt6 == T_BL) ? 1 : ((pt6 == T_BD) ? 2 : ((pt6 == T_Q) ? 3 : -1)));
    return (pt6 == T_N) ? 0 : ((pt6 == T_R) ? 1 : ((pt6 == T_BL) ? 2 : ((pt6 == T_BD) ? 3 : ((pt6 == T_Q) ? 4 : -1))));
}

// Full-64-square brute-force cross-check of N0 and N1 (m = 1, 2, 3!) for kbits = 3, 4, 5!
static void verify_bf_all() {
    uint32_t p = P29[0], c = C29[0];
    vector<TargetCell> tcells = {{1,0},{2,0},{1,1},{3,0},{2,1},{1,2}};
    int NT = (int)tcells.size();
    for (int kbits : {3, 4, 5}) {
        int Ksz = 1 << kbits, KK = Ksz * Ksz;
        for (auto [K, L] : vector<pair<int,int>>{{0, 18}, {27, 45}, {35, 10}}) {
            vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
            vector<uint32_t> dp0, dp1;
            eval_plans_scalar_2d(plans, kbits, tcells, p, c, 1, dp0, dp1);

            vector<uint64_t> bf0(NT * KK, 0), bf1(NT * KK, 0);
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
                auto record = [&](int w_free, int b_free, uint8_t wm6, uint8_t bm6, int pp) {
                    int mw = P.w_fixed + w_free, mb = b_free;
                    int ti = -1; for (int i = 0; i < NT; i++) if (tcells[i].mw == mw && tcells[i].mb == mb) { ti = i; break; }
                    if (ti < 0) return;
                    int cb = 0; for (int pt = 0; pt < 6; pt++) if ((bm6 >> pt) & 1) { int b = pt6_to_coarse_bit(kbits, pt); if (b >= 0) cb |= 1 << b; }
                    for (int ci = 0; ci < P.n_combos; ci++) {
                        uint8_t wm_tot = wm6 | P.combo_tmask[ci];
                        int cw = 0; for (int pt = 0; pt < 6; pt++) if ((wm_tot >> pt) & 1) { int b = pt6_to_coarse_bit(kbits, pt); if (b >= 0) cw |= 1 << b; }
                        bf0[ti * KK + cw * Ksz + cb]++;
                        bf1[ti * KK + cw * Ksz + cb] += pp;
                    }
                };
                if (full_cov == 0) record(0, 0, 0, 0, 0);
                for (int a = 0; a < nf; a++) {
                    int sa = fsq[a], ra = P.ray_of[sa], pa = P.pos_in_ray[sa];
                    for (int c1 = 0; c1 < 2; c1++) {
                        uint8_t al1 = (c1 == 0) ? P.w_allow[sa] : P.b_allow[sa];
                        for (int t1 = 0; t1 < 6; t1++) if ((al1 >> t1) & 1) {
                            if (ra >= 0 && !ray_ok(ra, pa, c1, t1, -1, 0, 0)) continue;
                            uint8_t cov1 = (c1 == 0) ? P.w_cov[sa][t1] : P.b_block[sa];
                            int pp1 = (c1 == 1 && t1 == T_P && P.fixed_wp_sq < 64 && fx(sa) == fx(P.fixed_wp_sq) && fy(sa) > fy(P.fixed_wp_sq)) ? 1 : 0;
                            if (cov1 == full_cov) record(c1==0, c1==1, c1==0?(1<<t1):0, c1==1?(1<<t1):0, pp1);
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
                                        record((c1==0)+(c2==0), (c1==1)+(c2==1), (c1==0?(1<<t1):0)|(c2==0?(1<<t2):0), (c1==1?(1<<t1):0)|(c2==1?(1<<t2):0), pp);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            int err0 = 0, err1 = 0;
            uint64_t sum0 = 0, sum1 = 0;
            for (int i = 0; i < NT * KK; i++) {
                if (dp0[i] != bf0[i] % p) err0++;
                if (dp1[i] != bf1[i] % p) err1++;
                sum0 += bf0[i]; sum1 += bf1[i];
            }
            cout << "BF-2D-PIN kbits=" << kbits << " (K=" << K << ",L=" << L << "): sumN0=" << sum0 << " sumN1=" << sum1 << " err0=" << err0 << " err1=" << err1 << "\n";
            assert(err0 == 0 && err1 == 0);
        }
    }
    cout << "ALL 2D-PIN BRUTE-FORCE TESTS (N0 & N1, m=1..3, kbits=3,4,5) PASSED 100%!\n";
}

int main(int argc, char **argv) {
    init_tables();
    string mode = (argc > 1) ? argv[1] : "--verify-bf";
    if (mode == "--verify-bf") { verify_bf_all(); return 0; }
    if (mode == "--verify-1d-k") { verify_1d_reference(atoi(argv[2]), -1, atoi(argv[3])); return 0; }
    if (mode == "--verify-kl") {
        int K = atoi(argv[2]), L = atoi(argv[3]), pi = atoi(argv[4]), kbits = atoi(argv[5]);
        verify_1d_reference(K, L, pi);
        vector<TargetCell> tc;
        for (int m = 24; m <= 26; m++) for (int w = max(0, m - 15); w <= min(15, m); w++) tc.push_back({(uint8_t)w, (uint8_t)(m - w)});
        vector<FlatPlan> plans; enumerate_KL_flat_plans(K, L, plans);
        vector<uint32_t> n0, n1;
        auto t0 = chrono::steady_clock::now();
        eval_plans_scalar_2d(plans, kbits, tc, P29[pi], C29[pi], 1, n0, n1);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        int KK = 1 << (2 * kbits); uint32_t p = P29[pi];
        cout << "CPU-2D-PIN kbits=" << kbits << " (K=" << K << ",L=" << L << ") time=" << sec << "s\n";
        for (int men = 26; men <= 28; men++) {
            uint64_t s0 = 0, s1 = 0;
            for (int ti = 0; ti < (int)tc.size(); ti++) if (tc[ti].mw + tc[ti].mb == men - 2)
                for (int s = 0; s < KK; s++) { s0 = (s0 + n0[ti*KK+s]) % p; s1 = (s1 + n1[ti*KK+s]) % p; }
            cout << "  men=" << men << " tot0=" << s0 << " tot1=" << s1 << "\n";
        }
        return 0;
    }
    return 1;
}
