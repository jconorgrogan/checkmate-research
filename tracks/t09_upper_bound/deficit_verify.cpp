// deficit_verify.cpp — Exact 72x72 original-officer deficit + P_pairs (N1) + P_pairs2 (N2)
// reference implementation and exhaustive brute-force cross-checker!
// Verifies bit-for-bit equality between:
//   (1) Our 1024-binary-mask dual-number + exact polynomial-division engine (N0, N1, N2)
//   (2) Direct board-by-board brute-force enumeration of ALL boards (up to m=4 with N2>0!)

#include <bits/stdc++.h>
#include <gmpxx.h>
using namespace std;

// 29-bit prime (< 2^29 = 536870912) for fast uint32_t GPU-identical arithmetic!
// Note: 7 such primes have product > 2^202 > 6.4e60 >> 1e50.
static constexpr uint32_t P29[7] = {
    536870909U, // 2^29 - 3
    536870879U, // 2^29 - 33
    536870869U, // 2^29 - 43
    536870843U, // 2^29 - 69
    536870839U, // 2^29 - 73
    536870819U, // 2^29 - 93
    536870773U  // 2^29 - 139
};

static inline uint32_t addm(uint32_t a, uint32_t b, uint32_t p) {
    uint32_t s = a + b;
    return s >= p ? s - p : s;
}
static inline uint32_t subm(uint32_t a, uint32_t b, uint32_t p) {
    return a >= b ? a - b : a + p - b;
}
static inline uint32_t mulm(uint32_t a, uint32_t b, uint32_t p) {
    return (uint32_t)((uint64_t(a) * b) % p);
}

// Dual number ring with K in {0..4} nilpotent variables (e_i^2 = 0), size = 1<<K <= 16
struct Dual {
    uint32_t v[16];
};

static inline void dual_zero(Dual &d, int sz) {
    for (int i = 0; i < sz; i++) d.v[i] = 0;
}
static inline void dual_add_inplace(Dual &a, const Dual &b, int sz, uint32_t p) {
    for (int i = 0; i < sz; i++) a.v[i] = addm(a.v[i], b.v[i], p);
}
static inline void dual_sub_inplace(Dual &a, const Dual &b, int sz, uint32_t p) {
    for (int i = 0; i < sz; i++) a.v[i] = subm(a.v[i], b.v[i], p);
}
// Multiply a * b in dual ring (subset convolution with disjoint bitmasks!)
static inline void dual_mul_add(Dual &dst, const Dual &a, const Dual &b, int sz, uint32_t p) {
    for (int m = 0; m < sz; m++) {
        uint64_t acc = dst.v[m];
        for (int sub = m; ; sub = (sub - 1) & m) {
            acc += uint64_t(a.v[sub]) * b.v[m ^ sub];
            if (!sub) break;
        }
        dst.v[m] = (uint32_t)(acc % p);
    }
}
static inline void dual_mul_sub(Dual &dst, const Dual &a, const Dual &b, int sz, uint32_t p) {
    for (int m = 0; m < sz; m++) {
        uint64_t acc = 0;
        for (int sub = m; ; sub = (sub - 1) & m) {
            acc += uint64_t(a.v[sub]) * b.v[m ^ sub];
            if (!sub) break;
        }
        uint32_t prod = (uint32_t)(acc % p);
        dst.v[m] = subm(dst.v[m], prod, p);
    }
}
// Fast multiply when b is sparse: b = c0 + c1*e_b1 + c2*e_b2 (linear combination of 1 and single-bit dual vars!)
static inline void dual_mul_lin_add(Dual &dst, const Dual &a, uint32_t c0, int b1, uint32_t c1, int b2, uint32_t c2, int sz, uint32_t p) {
    if (c0) {
        for (int m = 0; m < sz; m++) dst.v[m] = (uint32_t)((dst.v[m] + uint64_t(a.v[m]) * c0) % p);
    }
    if (b1 >= 0 && c1) {
        int bit = 1 << b1;
        for (int m = 0; m < sz; m++) if (!(m & bit)) {
            dst.v[m | bit] = (uint32_t)((dst.v[m | bit] + uint64_t(a.v[m]) * c1) % p);
        }
    }
    if (b2 >= 0 && c2) {
        int bit = 1 << b2;
        for (int m = 0; m < sz; m++) if (!(m & bit)) {
            dst.v[m | bit] = (uint32_t)((dst.v[m | bit] + uint64_t(a.v[m]) * c2) % p);
        }
    }
}
static inline void dual_mul_lin_sub(Dual &dst, const Dual &a, uint32_t c0, int b1, uint32_t c1, int b2, uint32_t c2, int sz, uint32_t p) {
    if (c0) {
        for (int m = 0; m < sz; m++) dst.v[m] = subm(dst.v[m], (uint32_t)((uint64_t(a.v[m]) * c0) % p), p);
    }
    if (b1 >= 0 && c1) {
        int bit = 1 << b1;
        for (int m = 0; m < sz; m++) if (!(m & bit)) {
            dst.v[m | bit] = subm(dst.v[m | bit], (uint32_t)((uint64_t(a.v[m]) * c1) % p), p);
        }
    }
    if (b2 >= 0 && c2) {
        int bit = 1 << b2;
        for (int m = 0; m < sz; m++) if (!(m & bit)) {
            dst.v[m | bit] = subm(dst.v[m | bit], (uint32_t)((uint64_t(a.v[m]) * c2) % p), p);
        }
    }
}

// Piece types: 0=P, 1=N, 2=BL, 3=BD, 4=R, 5=Q
enum { T_P = 0, T_N = 1, T_BL = 2, T_BD = 3, T_R = 4, T_Q = 5 };

// Represent a small synthetic or real board config with disjoint rays + off-ray squares + fixed checkers
struct RayDesc {
    int len;
    int sqs[8];
    uint8_t kind;     // 1=Black-danger, 2=White-danger
    uint8_t w_dan[8]; // 6-bit mask of dangerous White types on sqs[i]
    uint8_t b_dan[8]; // 6-bit mask of dangerous Black types on sqs[i]
};

struct MaskInstance {
    // Active squares on the board (subset of 0..63)
    uint8_t w_eff[64]; // 6-bit allowed White types on free square s (0 if fixed/excluded)
    uint8_t b_eff[64]; // 6-bit allowed Black types on free square s (0 if fixed/excluded)
    bool is_free[64];
    int ray_of[64];    // ray index 0..n_rays-1, or -1 if off-ray/fixed
    int pos_in_ray[64];
    vector<RayDesc> rays;
    int w_fixed;
    int fixed_w_sq[2];
    int fixed_w_type[2]; // T_P..T_Q
};

// Poly[w][b] of Dual numbers, degrees 0..MW, 0..MB
struct Poly {
    int MW, MB, sz;
    vector<Dual> d; // size (MW+1)*(MB+1)
    Poly(int mw = 0, int mb = 0, int s = 1) : MW(mw), MB(mb), sz(s), d((mw + 1) * (mb + 1)) {
        for (auto &x : d) dual_zero(x, sz);
    }
    inline Dual &at(int w, int b) { return d[w * (MB + 1) + b]; }
    inline const Dual &at(int w, int b) const { return d[w * (MB + 1) + b]; }
};

// Evaluate a single ray factor (len <= 7) with optional forced WP/BP on 0, 1, or 2 positions!
// forced_col[pos]: 0=none, 1=force WP, 2=force BP
struct EvalSpec {
    // For each color: bitmask of ALLOWED non-dual types (bits 0..5), and dual bit index for N and R (-1 if not dual)
    uint8_t w_unit_mask, b_unit_mask;
    int bit_WN, bit_WR, bit_BN, bit_BR; // -1 or 0..3
    int sz; // 1 << num_dual_vars
};

static inline void get_sq_lin(uint8_t eff, uint8_t unit_mask, int bN, int bR, uint32_t &c0, uint32_t &cN, uint32_t &cR) {
    c0 = __builtin_popcount(eff & unit_mask);
    cN = (bN >= 0 && ((eff >> T_N) & 1)) ? 1 : 0;
    cR = (bR >= 0 && ((eff >> T_R) & 1)) ? 1 : 0;
}

static Poly eval_ray_poly(const MaskInstance &inst, const RayDesc &R, const EvalSpec &sp,
                          int fpos1, int fcol1, int fpos2, int fcol2, uint32_t p) {
    // Max degree in w and b is R.len
    int L = R.len;
    Poly cur(L, L, sp.sz), st(L, L, sp.sz);
    cur.at(0, 0).v[0] = 1;
    st.at(0, 0).v[0] = 1;
    bool already_forced_occ = false;

    for (int i = 0; i < L; i++) {
        int s = R.sqs[i];
        int fcol = (i == fpos1) ? fcol1 : ((i == fpos2) ? fcol2 : 0);
        if (fcol != 0) {
            // Forced WP (fcol==1) or BP (fcol==2): neither WP nor BP is ever slider-dangerous!
            // It MUST be occupied (so shift degree by +1 in w or b), and permanently screens later squares (st = 0)!
            Poly nxt(L, L, sp.sz);
            if (fcol == 1) {
                for (int w = 1; w <= i + 1; w++)
                    for (int b = 0; b <= i + 1 - w; b++)
                        nxt.at(w, b) = cur.at(w - 1, b);
            } else {
                for (int w = 0; w <= i + 1; w++)
                    for (int b = 1; b <= i + 1 - w; b++)
                        nxt.at(w, b) = cur.at(w, b - 1);
            }
            cur = move(nxt);
            already_forced_occ = true;
            for (auto &x : st.d) dual_zero(x, sp.sz);
            continue;
        }
        uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
        get_sq_lin(inst.w_eff[s], sp.w_unit_mask, sp.bit_WN, sp.bit_WR, wc0, wcN, wcR);
        get_sq_lin(inst.b_eff[s], sp.b_unit_mask, sp.bit_BN, sp.bit_BR, bc0, bcN, bcR);

        uint32_t wd0 = 0, wdN = 0, wdR = 0, bd0 = 0, bdN = 0, bdR = 0;
        if (!already_forced_occ) {
            if (R.kind == 2) get_sq_lin(inst.w_eff[s] & R.w_dan[i], sp.w_unit_mask, sp.bit_WN, sp.bit_WR, wd0, wdN, wdR);
            if (R.kind == 1) get_sq_lin(inst.b_eff[s] & R.b_dan[i], sp.b_unit_mask, sp.bit_BN, sp.bit_BR, bd0, bdN, bdR);
        }

        for (int w = i + 1; w >= 0; w--) {
            for (int b = i + 1 - w; b >= 0; b--) {
                Dual &dst = cur.at(w, b);
                if (w) {
                    dual_mul_lin_add(dst, cur.at(w - 1, b), wc0, sp.bit_WN, wcN, sp.bit_WR, wcR, sp.sz, p);
                    if (wd0 || wdN || wdR)
                        dual_mul_lin_sub(dst, st.at(w - 1, b), wd0, sp.bit_WN, wdN, sp.bit_WR, wdR, sp.sz, p);
                }
                if (b) {
                    dual_mul_lin_add(dst, cur.at(w, b - 1), bc0, sp.bit_BN, bcN, sp.bit_BR, bcR, sp.sz, p);
                    if (bd0 || bdN || bdR)
                        dual_mul_lin_sub(dst, st.at(w, b - 1), bd0, sp.bit_BN, bdN, sp.bit_BR, bdR, sp.sz, p);
                }
            }
        }
    }
    return cur;
}

// Compute A / F mod (x^{MW+1}, y^{MB+1}) where F[0][0] == 1 (pure scalar 1!)
static Poly poly_div(const Poly &A, const Poly &F, int MW, int MB, uint32_t p) {
    Poly B(MW, MB, A.sz);
    int fW = min(MW, F.MW), fB = min(MB, F.MB);
    for (int w = 0; w <= MW; w++) {
        for (int b = 0; b <= MB; b++) {
            Dual acc = A.at(w, b);
            int lw = min(w, fW), lb = min(b, fB);
            for (int i = 0; i <= lw; i++) {
                for (int j = 0; j <= lb; j++) {
                    if (i == 0 && j == 0) continue;
                    // Check if F.at(i,j) is nonzero
                    const Dual &fv = F.at(i, j);
                    bool nz = false;
                    for (int k = 0; k < A.sz; k++) if (fv.v[k]) { nz = true; break; }
                    if (nz) dual_mul_sub(acc, B.at(w - i, b - j), fv, A.sz, p);
                }
            }
            B.at(w, b) = acc;
        }
    }
    return B;
}

// Multiply A * B truncated to (MW, MB)
static Poly poly_mul(const Poly &A, const Poly &B, int MW, int MB, uint32_t p) {
    Poly C(MW, MB, A.sz);
    for (int w1 = 0; w1 <= min(MW, A.MW); w1++) {
        for (int b1 = 0; b1 <= min(MB, A.MB); b1++) {
            const Dual &av = A.at(w1, b1);
            bool nz = false;
            for (int k = 0; k < A.sz; k++) if (av.v[k]) { nz = true; break; }
            if (!nz) continue;
            for (int w2 = 0; w2 <= min(MW - w1, B.MW); w2++) {
                for (int b2 = 0; b2 <= min(MB - b1, B.MB); b2++) {
                    const Dual &bv = B.at(w2, b2);
                    bool nz2 = false;
                    for (int k = 0; k < A.sz; k++) if (bv.v[k]) { nz2 = true; break; }
                    if (nz2) dual_mul_add(C.at(w1 + w2, b1 + b2), av, bv, A.sz, p);
                }
            }
        }
    }
    return C;
}

// Compute N0, N1, N2 exact Dual polynomials for a MaskInstance under EvalSpec!
static void eval_instance_N012(const MaskInstance &inst, const EvalSpec &sp, int MW, int MB, uint32_t p,
                               Poly &Q0, Poly &Q1, Poly &Q2) {
    int nr = (int)inst.rays.size();
    vector<Poly> F_ray(nr);
    Q0 = Poly(MW, MB, sp.sz);
    Q0.at(0, 0).v[0] = 1;

    // Multiply all ray factors
    for (int j = 0; j < nr; j++) {
        F_ray[j] = eval_ray_poly(inst, inst.rays[j], sp, -1, 0, -1, 0, p);
        Q0 = poly_mul(Q0, F_ray[j], MW, MB, p);
    }
    // Multiply all off-ray squares
    for (int s = 0; s < 64; s++) {
        if (!inst.is_free[s] || inst.ray_of[s] >= 0) continue;
        uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
        get_sq_lin(inst.w_eff[s], sp.w_unit_mask, sp.bit_WN, sp.bit_WR, wc0, wcN, wcR);
        get_sq_lin(inst.b_eff[s], sp.b_unit_mask, sp.bit_BN, sp.bit_BR, bc0, bcN, bcR);
        for (int w = MW; w >= 0; w--) {
            for (int b = MB; b >= 0; b--) {
                if (w) dual_mul_lin_add(Q0.at(w, b), Q0.at(w - 1, b), wc0, sp.bit_WN, wcN, sp.bit_WR, wcR, sp.sz, p);
                if (b) dual_mul_lin_add(Q0.at(w, b), Q0.at(w, b - 1), bc0, sp.bit_BN, bcN, sp.bit_BR, bcR, sp.sz, p);
            }
        }
    }

    // Build per-square alpha[s] (ratio for forcing WP at s) and beta[s] (ratio for forcing BP at s) on ranks 2..7
    bool has_a[64] = {}, has_b[64] = {};
    vector<Poly> alpha(64), beta(64);
    for (int s = 8; s < 56; s++) {
        // Check if s is a FIXED White pawn checker!
        bool fixed_wp = false;
        for (int k = 0; k < inst.w_fixed; k++)
            if (inst.fixed_w_sq[k] == s && inst.fixed_w_type[k] == T_P) fixed_wp = true;
        if (fixed_wp) {
            has_a[s] = true;
            alpha[s] = Poly(MW, MB, sp.sz);
            alpha[s].at(0, 0).v[0] = 1; // already WP with factor 1!
            continue;
        }
        if (!inst.is_free[s]) continue;
        bool wp_ok = ((inst.w_eff[s] & sp.w_unit_mask) >> T_P) & 1;
        bool bp_ok = ((inst.b_eff[s] & sp.b_unit_mask) >> T_P) & 1;
        if (!wp_ok && !bp_ok) continue;
        if (inst.ray_of[s] < 0) {
            // Off-ray square: F_s = 1 + U_s x + V_s y
            Poly Fs(1, 1, sp.sz);
            Fs.at(0, 0).v[0] = 1;
            uint32_t wc0, wcN, wcR, bc0, bcN, bcR;
            get_sq_lin(inst.w_eff[s], sp.w_unit_mask, sp.bit_WN, sp.bit_WR, wc0, wcN, wcR);
            get_sq_lin(inst.b_eff[s], sp.b_unit_mask, sp.bit_BN, sp.bit_BR, bc0, bcN, bcR);
            Fs.at(1, 0).v[0] = wc0;
            if (sp.bit_WN >= 0) Fs.at(1, 0).v[1 << sp.bit_WN] = wcN;
            if (sp.bit_WR >= 0) Fs.at(1, 0).v[1 << sp.bit_WR] = wcR;
            Fs.at(0, 1).v[0] = bc0;
            if (sp.bit_BN >= 0) Fs.at(0, 1).v[1 << sp.bit_BN] = bcN;
            if (sp.bit_BR >= 0) Fs.at(0, 1).v[1 << sp.bit_BR] = bcR;
            if (wp_ok) {
                Poly num(MW, MB, sp.sz);
                if (MW >= 1) num.at(1, 0).v[0] = 1;
                alpha[s] = poly_div(num, Fs, MW, MB, p);
                has_a[s] = true;
            }
            if (bp_ok) {
                Poly num(MW, MB, sp.sz);
                if (MB >= 1) num.at(0, 1).v[0] = 1;
                beta[s] = poly_div(num, Fs, MW, MB, p);
                has_b[s] = true;
            }
        } else {
            int j = inst.ray_of[s], pos = inst.pos_in_ray[s];
            if (wp_ok) {
                Poly modF = eval_ray_poly(inst, inst.rays[j], sp, pos, 1, -1, 0, p);
                Poly modPad(MW, MB, sp.sz);
                for (int w = 0; w <= min(MW, modF.MW); w++)
                    for (int b = 0; b <= min(MB, modF.MB); b++) modPad.at(w, b) = modF.at(w, b);
                alpha[s] = poly_div(modPad, F_ray[j], MW, MB, p);
                has_a[s] = true;
            }
            if (bp_ok) {
                Poly modF = eval_ray_poly(inst, inst.rays[j], sp, pos, 2, -1, 0, p);
                Poly modPad(MW, MB, sp.sz);
                for (int w = 0; w <= min(MW, modF.MW); w++)
                    for (int b = 0; b <= min(MB, modF.MB); b++) modPad.at(w, b) = modF.at(w, b);
                beta[s] = poly_div(modPad, F_ray[j], MW, MB, p);
                has_b[s] = true;
            }
        }
    }

    // Precompute delta(s1, col1, s2, col2) = F_j^{(s1,s2)}/F_j - ratio(s1)*ratio(s2) for pairs on SAME ray!
    // Key: (s1, col1, s2, col2) with s1 < s2, col in {1=WP, 2=BP}
    map<tuple<int,int,int,int>, Poly> same_ray_gamma;
    map<tuple<int,int,int,int>, Poly> same_ray_delta;
    for (int j = 0; j < nr; j++) {
        const auto &R = inst.rays[j];
        for (int p1 = 0; p1 < R.len; p1++) {
            int s1 = R.sqs[p1];
            if (s1 < 8 || s1 >= 56) continue;
            for (int p2 = p1 + 1; p2 < R.len; p2++) {
                int s2 = R.sqs[p2];
                if (s2 < 8 || s2 >= 56) continue;
                int a = min(s1, s2), b = max(s1, s2);
                int pa = (a == s1) ? p1 : p2, pb = (b == s2) ? p2 : p1;
                for (int ca = 1; ca <= 2; ca++) {
                    if ((ca == 1 && !has_a[a]) || (ca == 2 && !has_b[a])) continue;
                    for (int cb = 1; cb <= 2; cb++) {
                        if ((cb == 1 && !has_a[b]) || (cb == 2 && !has_b[b])) continue;
                        Poly modF = eval_ray_poly(inst, R, sp, pa, ca, pb, cb, p);
                        Poly modPad(MW, MB, sp.sz);
                        for (int w = 0; w <= min(MW, modF.MW); w++)
                            for (int bb = 0; bb <= min(MB, modF.MB); bb++) modPad.at(w, bb) = modF.at(w, bb);
                        Poly gam = poly_div(modPad, F_ray[j], MW, MB, p);
                        Poly prod = poly_mul(ca == 1 ? alpha[a] : beta[a], cb == 1 ? alpha[b] : beta[b], MW, MB, p);
                        Poly del = gam;
                        for (size_t idx = 0; idx < del.d.size(); idx++)
                            dual_sub_inplace(del.d[idx], prod.d[idx], sp.sz, p);
                        same_ray_gamma[{a, ca, b, cb}] = move(gam);
                        same_ray_delta[{a, ca, b, cb}] = move(del);
                    }
                }
            }
        }
    }
    auto get_delta = [&](int x, int cx, int y, int cy) -> const Poly* {
        if (inst.ray_of[x] < 0 || inst.ray_of[x] != inst.ray_of[y]) return nullptr;
        int a = min(x, y), b = max(x, y);
        int ca = (a == x) ? cx : cy, cb = (b == y) ? cy : cx;
        auto it = same_ray_delta.find({a, ca, b, cb});
        return (it == same_ray_delta.end()) ? nullptr : &it->second;
    };

    // Per-file R_f(x, y) for N1
    vector<Poly> Rf(8, Poly(MW, MB, sp.sz));
    Poly Rsum(MW, MB, sp.sz);
    for (int f = 0; f < 8; f++) {
        for (int r1 = 1; r1 <= 6; r1++) {
            int u = r1 * 8 + f;
            if (!has_a[u]) continue;
            for (int r2 = r1 + 1; r2 <= 6; r2++) {
                int v = r2 * 8 + f;
                if (!has_b[v]) continue;
                Poly term;
                if (inst.ray_of[u] >= 0 && inst.ray_of[u] == inst.ray_of[v]) {
                    term = same_ray_gamma.at({u, 1, v, 2});
                } else {
                    term = poly_mul(alpha[u], beta[v], MW, MB, p);
                }
                for (size_t idx = 0; idx < Rf[f].d.size(); idx++) {
                    dual_add_inplace(Rf[f].d[idx], term.d[idx], sp.sz, p);
                    dual_add_inplace(Rsum.d[idx], term.d[idx], sp.sz, p);
                }
            }
        }
    }
    Q1 = poly_mul(Q0, Rsum, MW, MB, p);

    // Exact N2 = Q0 * (sum_{f1 < f2} R_{f1} R_{f2} + exact cross-file same-ray matching corrections!)
    Poly R2(MW, MB, sp.sz);
    for (int f1 = 0; f1 < 8; f1++) {
        for (int f2 = f1 + 1; f2 < 8; f2++) {
            Poly prod = poly_mul(Rf[f1], Rf[f2], MW, MB, p);
            for (size_t idx = 0; idx < R2.d.size(); idx++)
                dual_add_inplace(R2.d[idx], prod.d[idx], sp.sz, p);
        }
    }
    // Cross-file same-ray corrections: iterate over all pairs (u1, v1) on f1 and (u2, v2) on f2 > f1
    // ONLY when at least one cross-edge shares a ray!
    // (In production we loop only over same-ray cross-file pairs — only ~30 pairs total!)
    for (int f1 = 0; f1 < 8; f1++) {
        for (int r1 = 1; r1 <= 6; r1++) {
            int u1 = r1 * 8 + f1; if (!has_a[u1]) continue;
            for (int r2 = r1 + 1; r2 <= 6; r2++) {
                int v1 = r2 * 8 + f1; if (!has_b[v1]) continue;
                int ru1 = inst.ray_of[u1], rv1 = inst.ray_of[v1];
                if (ru1 < 0 && rv1 < 0) continue;
                for (int f2 = f1 + 1; f2 < 8; f2++) {
                    for (int s1 = 1; s1 <= 6; s1++) {
                        int u2 = s1 * 8 + f2; if (!has_a[u2]) continue;
                        for (int s2 = s1 + 1; s2 <= 6; s2++) {
                            int v2 = s2 * 8 + f2; if (!has_b[v2]) continue;
                            const Poly *d_uu = get_delta(u1, 1, u2, 1);
                            const Poly *d_vv = get_delta(v1, 2, v2, 2);
                            const Poly *d_uv = get_delta(u1, 1, v2, 2);
                            const Poly *d_vu = get_delta(v1, 2, u2, 1);
                            if (!d_uu && !d_vv && !d_uv && !d_vu) continue;
                            auto add_corr = [&](const Poly &t) {
                                for (size_t idx = 0; idx < R2.d.size(); idx++)
                                    dual_add_inplace(R2.d[idx], t.d[idx], sp.sz, p);
                            };
                            if (d_uu) add_corr(poly_mul(*d_uu, poly_mul(beta[v1], beta[v2], MW, MB, p), MW, MB, p));
                            if (d_vv) add_corr(poly_mul(*d_vv, poly_mul(alpha[u1], alpha[u2], MW, MB, p), MW, MB, p));
                            if (d_uv) add_corr(poly_mul(*d_uv, poly_mul(beta[v1], alpha[u2], MW, MB, p), MW, MB, p));
                            if (d_vu) add_corr(poly_mul(*d_vu, poly_mul(alpha[u1], beta[v2], MW, MB, p), MW, MB, p));
                            if (d_uu && d_vv) add_corr(poly_mul(*d_uu, *d_vv, MW, MB, p));
                            if (d_uv && d_vu) add_corr(poly_mul(*d_uv, *d_vu, MW, MB, p));
                        }
                    }
                }
            }
        }
    }
    Q2 = poly_mul(Q0, R2, MW, MB, p);
}

// Indexing 72 modes for one color:
// N in {0=ZERO, 1=ONE, 2=ANY}, R in {0=ZERO, 1=ONE, 2=ANY}, BL in {0=ZERO, 1=ANY}, BD in {0=ZERO, 1=ANY}, Q in {0=ZERO, 1=ANY}
static inline int idx72(int n, int r, int bl, int bd, int q) {
    return ((((n * 3 + r) * 2 + bl) * 2 + bd) * 2 + q);
}

// Apply exact 5D Mobius transform on 72x72 table -> exact counts per capped state (min(n,2), min(r,2), min(bl,1), min(bd,1), min(q,1))!
// In-place along 10 axes mod p!
static void mobius_72x72(vector<uint32_t> &T, uint32_t p) {
    // T has size 72 * 72: T[iw * 72 + ib]
    auto transform_color = [&](bool is_white) {
        for (int other = 0; other < 72; other++) {
            auto get = [&](int idx) -> uint32_t& { return is_white ? T[idx * 72 + other] : T[other * 72 + idx]; };
            // Cap-1 axes: Q (stride 1), BD (stride 2), BL (stride 4) -> val[1] -= val[0]
            for (int n = 0; n < 3; n++) for (int r = 0; r < 3; r++) {
                for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++)
                    get(idx72(n,r,bl,bd,1)) = subm(get(idx72(n,r,bl,bd,1)), get(idx72(n,r,bl,bd,0)), p);
                for (int bl = 0; bl < 2; bl++) for (int q = 0; q < 2; q++)
                    get(idx72(n,r,bl,1,q)) = subm(get(idx72(n,r,bl,1,q)), get(idx72(n,r,bl,0,q)), p);
                for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++)
                    get(idx72(n,r,1,bd,q)) = subm(get(idx72(n,r,1,bd,q)), get(idx72(n,r,0,bd,q)), p);
            }
            // Cap-2 axes: R and N -> val[2] -= val[0] + val[1]
            for (int n = 0; n < 3; n++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = get(idx72(n,2,bl,bd,q));
                v2 = subm(v2, get(idx72(n,0,bl,bd,q)), p);
                v2 = subm(v2, get(idx72(n,1,bl,bd,q)), p);
            }
            for (int r = 0; r < 3; r++) for (int bl = 0; bl < 2; bl++) for (int bd = 0; bd < 2; bd++) for (int q = 0; q < 2; q++) {
                uint32_t &v2 = get(idx72(2,r,bl,bd,q));
                v2 = subm(v2, get(idx72(0,r,bl,bd,q)), p);
                v2 = subm(v2, get(idx72(1,r,bl,bd,q)), p);
            }
        }
    };
    transform_color(true);
    transform_color(false);
}

int main() {
    uint32_t p = P29[0];

    // BUILD A TORTURE-TEST INSTANCE with:
    // - 2 files (file 2 and file 3) with squares on ranks 2..5 (8 active squares!)
    // - A fixed White pawn checker on (2, 1) [c2! testing fixed WP in P_pairs and P_pairs2!]
    // - A fixed White rook checker on (0, 0) [testing fixed WR in dual ring!]
    // - A VERTICAL Black-danger ray on file 2: [(2,2), (2,3), (2,4)] (tests SAME vertical ray u,v!)
    // - A HORIZONTAL White-danger ray across files 2 and 3: [(2,5), (3,5)] (tests cross-file same-ray!)
    // - A DIAGONAL Black-danger ray across files 2 and 3: [(3,2), (2,3)]? Wait: disjoint! So [(3,1), (4,2)] and [(3,3), (4,4)]!
    // Let's include 3 files (files 2, 3, 4) with 10 free squares + 2 fixed checkers, and brute force ALL boards up to MW_free=3, MB=3 (up to 6 free pieces? Let's do total free pieces <= 4 -> ~150k boards, 0.2s!)
    MaskInstance inst{};
    for (int s = 0; s < 64; s++) { inst.is_free[s] = false; inst.ray_of[s] = -1; inst.pos_in_ray[s] = -1; }
    inst.w_fixed = 2;
    inst.fixed_w_sq[0] = 1 * 8 + 2; // c2 = fixed WP!
    inst.fixed_w_type[0] = T_P;
    inst.fixed_w_sq[1] = 0 * 8 + 0; // a1 = fixed WR!
    inst.fixed_w_type[1] = T_R;

    // 9 free squares across files 2, 3, 4 on ranks 2..5:
    // Ray 0 (vertical Black-danger on file 2): c3=(2,2), c4=(2,3), c5=(2,4)
    // Ray 1 (horizontal Black-danger across files 3,4): d3=(3,2), e3=(4,2)
    // Ray 2 (diagonal White-danger across files 3,4): d4=(3,3), e5=(4,4)
    // Off-ray squares: d2=(3,1), e2=(4,1), e4=(4,3) -> total 10 free squares!
    auto sq = [](int f, int r) { return r * 8 + f; };
    vector<int> free_sqs = {sq(2,2), sq(2,3), sq(2,4), sq(3,2), sq(4,2), sq(3,3), sq(4,4), sq(3,1), sq(4,1), sq(4,3)};
    for (int s : free_sqs) {
        inst.is_free[s] = true;
        bool light = ((s & 7) + (s >> 3)) & 1;
        uint8_t base = (1 << T_P) | (1 << T_N) | (light ? (1 << T_BL) : (1 << T_BD)) | (1 << T_R) | (1 << T_Q);
        inst.w_eff[s] = base;
        inst.b_eff[s] = base;
    }
    // Add a few bans to make it non-trivial!
    inst.b_eff[sq(3,2)] &= ~(1 << T_N);
    inst.w_eff[sq(4,4)] &= ~(1 << T_Q);

    // Ray 0: vertical Black-danger
    RayDesc r0{}; r0.len = 3; r0.kind = 1;
    r0.sqs[0] = sq(2,2); r0.sqs[1] = sq(2,3); r0.sqs[2] = sq(2,4);
    r0.b_dan[0] = 0; r0.b_dan[1] = (1<<T_R)|(1<<T_Q); r0.b_dan[2] = (1<<T_R)|(1<<T_Q);
    inst.rays.push_back(r0);

    // Ray 1: horizontal Black-danger across files 3 & 4
    RayDesc r1{}; r1.len = 2; r1.kind = 1;
    r1.sqs[0] = sq(3,2); r1.sqs[1] = sq(4,2);
    r1.b_dan[0] = 0; r1.b_dan[1] = (1<<T_R)|(1<<T_Q);
    inst.rays.push_back(r1);

    // Ray 2: diagonal White-danger across files 3 & 4
    RayDesc r2{}; r2.len = 2; r2.kind = 2;
    r2.sqs[0] = sq(3,3); r2.sqs[1] = sq(4,4);
    r2.w_dan[0] = 0; r2.w_dan[1] = (1<<T_BL)|(1<<T_BD)|(1<<T_Q);
    inst.rays.push_back(r2);

    for (size_t j = 0; j < inst.rays.size(); j++) {
        for (int i = 0; i < inst.rays[j].len; i++) {
            int s = inst.rays[j].sqs[i];
            inst.ray_of[s] = (int)j;
            inst.pos_in_ray[s] = i;
        }
    }

    int MW = 2, MB = 2; // Up to 2 free White + 2 free Black (so total 4 White + 2 Black, enough for N2 > 0 across 2 files!)

    // 1. RUN OUR 1024-BINARY-MASK DUAL-NUMBER + POLYNOMIAL-DIVISION ENGINE!
    // Accumulate 72x72 tables for every (w_free, b_free) in 0..MW x 0..MB
    int cells = (MW + 1) * (MB + 1);
    vector<vector<uint32_t>> tab0(cells, vector<uint32_t>(72 * 72, 0));
    vector<vector<uint32_t>> tab1(cells, vector<uint32_t>(72 * 72, 0));
    vector<vector<uint32_t>> tab2(cells, vector<uint32_t>(72 * 72, 0));

    int fixed_cnt[6] = {};
    for (int k = 0; k < inst.w_fixed; k++) fixed_cnt[inst.fixed_w_type[k]]++;

    for (int wbm = 0; wbm < 32; wbm++) {
        // bits of wbm: 0=N_any, 1=R_any, 2=BL_any, 3=BD_any, 4=Q_any
        bool wN_any = (wbm >> 0) & 1, wR_any = (wbm >> 1) & 1;
        bool wBL = (wbm >> 2) & 1, wBD = (wbm >> 3) & 1, wQ = (wbm >> 4) & 1;
        // Check fixed checkers compatibility!
        if (!wBL && fixed_cnt[T_BL] > 0) continue;
        if (!wBD && fixed_cnt[T_BD] > 0) continue;
        if (!wQ  && fixed_cnt[T_Q]  > 0) continue;
        if (!wN_any && fixed_cnt[T_N] >= 2) continue;
        if (!wR_any && fixed_cnt[T_R] >= 2) continue;

        for (int bbm = 0; bbm < 32; bbm++) {
            bool bN_any = (bbm >> 0) & 1, bR_any = (bbm >> 1) & 1;
            bool bBL = (bbm >> 2) & 1, bBD = (bbm >> 3) & 1, bQ = (bbm >> 4) & 1;

            EvalSpec sp{};
            sp.w_unit_mask = (1 << T_P) | (wN_any ? (1 << T_N) : 0) | (wR_any ? (1 << T_R) : 0)
                           | (wBL ? (1 << T_BL) : 0) | (wBD ? (1 << T_BD) : 0) | (wQ ? (1 << T_Q) : 0);
            sp.b_unit_mask = (1 << T_P) | (bN_any ? (1 << T_N) : 0) | (bR_any ? (1 << T_R) : 0)
                           | (bBL ? (1 << T_BL) : 0) | (bBD ? (1 << T_BD) : 0) | (bQ ? (1 << T_Q) : 0);
            int nbits = 0;
            // If fixed_cnt[T_N]==1 and !wN_any: we do NOT need a dual bit for WN (free WN is banned, result shifts into WN=1!)
            sp.bit_WN = (!wN_any && fixed_cnt[T_N] == 0) ? nbits++ : -1;
            sp.bit_WR = (!wR_any && fixed_cnt[T_R] == 0) ? nbits++ : -1;
            sp.bit_BN = (!bN_any) ? nbits++ : -1;
            sp.bit_BR = (!bR_any) ? nbits++ : -1;
            sp.sz = 1 << nbits;

            Poly Q0, Q1, Q2;
            eval_instance_N012(inst, sp, MW, MB, p, Q0, Q1, Q2);

            // Scatter dual lanes into 72x72 table!
            for (int lane = 0; lane < sp.sz; lane++) {
                int nW = wN_any ? 2 : (fixed_cnt[T_N] + ((sp.bit_WN >= 0 && ((lane >> sp.bit_WN) & 1)) ? 1 : 0));
                int rW = wR_any ? 2 : (fixed_cnt[T_R] + ((sp.bit_WR >= 0 && ((lane >> sp.bit_WR) & 1)) ? 1 : 0));
                int nB = bN_any ? 2 : ((sp.bit_BN >= 0 && ((lane >> sp.bit_BN) & 1)) ? 1 : 0);
                int rB = bR_any ? 2 : ((sp.bit_BR >= 0 && ((lane >> sp.bit_BR) & 1)) ? 1 : 0);
                int iw = idx72(nW, rW, wBL, wBD, wQ);
                int ib = idx72(nB, rB, bBL, bBD, bQ);
                int slot = iw * 72 + ib;
                for (int w = 0; w <= MW; w++) {
                    for (int b = 0; b <= MB; b++) {
                        int c = w * (MB + 1) + b;
                        tab0[c][slot] = addm(tab0[c][slot], Q0.at(w, b).v[lane], p);
                        tab1[c][slot] = addm(tab1[c][slot], Q1.at(w, b).v[lane], p);
                        tab2[c][slot] = addm(tab2[c][slot], Q2.at(w, b).v[lane], p);
                    }
                }
            }
        }
    }

    for (int c = 0; c < cells; c++) {
        mobius_72x72(tab0[c], p);
        mobius_72x72(tab1[c], p);
        mobius_72x72(tab2[c], p);
    }

    // 2. DIRECT BOARD-BY-BOARD BRUTE FORCE OVER ALL ASSIGNMENTS ON THE 10 FREE SQUARES!
    vector<vector<uint32_t>> bf0(cells, vector<uint32_t>(72 * 72, 0));
    vector<vector<uint32_t>> bf1(cells, vector<uint32_t>(72 * 72, 0));
    vector<vector<uint32_t>> bf2(cells, vector<uint32_t>(72 * 72, 0));

    int board_col[64] = {}; // 0=empty, 1=White, 2=Black
    int board_pt[64] = {};
    for (int k = 0; k < inst.w_fixed; k++) {
        board_col[inst.fixed_w_sq[k]] = 1;
        board_pt[inst.fixed_w_sq[k]] = inst.fixed_w_type[k];
    }

    long long total_bf_boards = 0;
    function<void(int, int, int)> dfs = [&](int idx, int wf, int bf_cnt) {
        if (idx == (int)free_sqs.size()) {
            // Check ray danger!
            for (const auto &R : inst.rays) {
                for (int i = 0; i < R.len; i++) {
                    int s = R.sqs[i];
                    if (board_col[s] != 0) {
                        if (R.kind == 1 && board_col[s] == 2 && ((R.b_dan[i] >> board_pt[s]) & 1)) return;
                        if (R.kind == 2 && board_col[s] == 1 && ((R.w_dan[i] >> board_pt[s]) & 1)) return;
                        break;
                    }
                }
            }
            total_bf_boards++;
            // Count piece types
            int wc[6] = {}, bc[6] = {};
            for (int s = 0; s < 64; s++) {
                if (board_col[s] == 1) wc[board_pt[s]]++;
                else if (board_col[s] == 2) bc[board_pt[s]]++;
            }
            int iw = idx72(min(wc[T_N],2), min(wc[T_R],2), min(wc[T_BL],1), min(wc[T_BD],1), min(wc[T_Q],1));
            int ib = idx72(min(bc[T_N],2), min(bc[T_R],2), min(bc[T_BL],1), min(bc[T_BD],1), min(bc[T_Q],1));
            // Compute exact P_pairs and P_pairs2!
            int pf[8] = {};
            int p1 = 0, p2 = 0;
            for (int f = 0; f < 8; f++) {
                for (int r1 = 1; r1 <= 6; r1++) {
                    if (board_col[r1*8+f] == 1 && board_pt[r1*8+f] == T_P) {
                        for (int r2 = r1 + 1; r2 <= 6; r2++) {
                            if (board_col[r2*8+f] == 2 && board_pt[r2*8+f] == T_P) pf[f]++;
                        }
                    }
                }
                p1 += pf[f];
            }
            for (int f1 = 0; f1 < 8; f1++)
                for (int f2 = f1 + 1; f2 < 8; f2++) p2 += pf[f1] * pf[f2];
            int c = wf * (MB + 1) + bf_cnt;
            int slot = iw * 72 + ib;
            bf0[c][slot] = addm(bf0[c][slot], 1, p);
            bf1[c][slot] = addm(bf1[c][slot], (uint32_t)p1, p);
            bf2[c][slot] = addm(bf2[c][slot], (uint32_t)p2, p);
            return;
        }
        int s = free_sqs[idx];
        // Empty
        dfs(idx + 1, wf, bf_cnt);
        // White piece
        if (wf < MW) {
            for (int pt = 0; pt < 6; pt++) if ((inst.w_eff[s] >> pt) & 1) {
                board_col[s] = 1; board_pt[s] = pt;
                dfs(idx + 1, wf + 1, bf_cnt);
            }
            board_col[s] = 0;
        }
        // Black piece
        if (bf_cnt < MB) {
            for (int pt = 0; pt < 6; pt++) if ((inst.b_eff[s] >> pt) & 1) {
                board_col[s] = 2; board_pt[s] = pt;
                dfs(idx + 1, wf, bf_cnt + 1);
            }
            board_col[s] = 0;
        }
    };
    dfs(0, 0, 0);

    // 3. COMPARE EVERY SINGLE CELL OF ALL 9 x 5,184 = 46,656 ENTRIES FOR N0, N1, AND N2!!
    long long nz0 = 0, nz1 = 0, nz2 = 0, sum0 = 0, sum1 = 0, sum2 = 0;
    for (int c = 0; c < cells; c++) {
        for (int s = 0; s < 72 * 72; s++) {
            if (tab0[c][s] != bf0[c][s]) {
                cerr << "N0 MISMATCH at c=" << c << " s=" << s << ": DP=" << tab0[c][s] << " BF=" << bf0[c][s] << "\n";
                return 1;
            }
            if (tab1[c][s] != bf1[c][s]) {
                cerr << "N1 MISMATCH at c=" << c << " s=" << s << ": DP=" << tab1[c][s] << " BF=" << bf1[c][s] << "\n";
                return 1;
            }
            if (tab2[c][s] != bf2[c][s]) {
                cerr << "N2 MISMATCH at c=" << c << " s=" << s << ": DP=" << tab2[c][s] << " BF=" << bf2[c][s] << "\n";
                return 1;
            }
            if (bf0[c][s]) { nz0++; sum0 += bf0[c][s]; }
            if (bf1[c][s]) { nz1++; sum1 += bf1[c][s]; }
            if (bf2[c][s]) { nz2++; sum2 += bf2[c][s]; }
        }
    }
    cout << "=== 100% BIT-FOR-BIT EXACT MATCH ACROSS ALL 46,656 (w,b,72x72) STATES FOR N0, N1, AND N2!! ===\n";
    cout << "Brute-force boards enumerated: " << total_bf_boards << "\n";
    cout << "  N0 nonzero cells=" << nz0 << " total=" << sum0 << "\n";
    cout << "  N1 nonzero cells=" << nz1 << " total=" << sum1 << "\n";
    cout << "  N2 nonzero cells=" << nz2 << " total=" << sum2 << "\n";
    assert(sum2 > 0); // Must actually exercise N2 > 0 AND cross-file same-ray corrections!
    return 0;
}
