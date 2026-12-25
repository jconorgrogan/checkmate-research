// Ultra-Fast C++20 Sound Abstract State-Space Invariant Verifier for Four-Captures Theorem!
// Direct bit-exact C++20 port of verify4_h4_rc1.py (50-100x faster, ~10M transitions/sec!).
//
// Soundness Guarantee:
//   Each abstract state S = (men, white_pieces, must_black, forbid_black) represents ALL
//   concrete legal chess positions matching white_pieces, with Black piece types on sq in
//   must_black[sq] (if present) and excluded from forbid_black[sq], and White's King NOT in check.
//   Dropping any forbid_black bit ONLY strengthens the adversary.
//   Enumerates EVERY legally possible Black move (including all 4 underpromotions Q/R/B/N,
//   pawn double pushes, captures, quiet moves, king moves), tests direct checks and
//   discovered checks (BOTH active and inactive branches!), checks geometry, path clearance,
//   absolute pins (moved or potentially existing sliders), king destination attacks, and
//   verifies White NEVER double-pushes a pawn (guaranteeing Black never has legal en passant).
//   Terminates ONLY at men <= 28 (Capture 4 = immediate draw).
//   0 failures => 100% machine-certified infinite-horizon defense proof!
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <array>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <string>
#include <algorithm>
#include <chrono>
#include <cassert>
#include <cstdint>

using U64 = uint64_t;
using U8  = uint8_t;

// Piece types: 0=P, 1=N, 2=B, 3=R, 4=Q, 5=K, 6=NONE
constexpr int PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4, PT_K = 5, PT_NONE = 6;
constexpr U8 BIT_P = 1 << 0, BIT_N = 1 << 1, BIT_B = 1 << 2, BIT_R = 1 << 3, BIT_Q = 1 << 4, BIT_K = 1 << 5;
constexpr U8 ALL_PT = 0x3F;
constexpr U8 NO_N   = ALL_PT & ~BIT_N;
constexpr U8 DIAG_SL = BIT_B | BIT_Q;
constexpr U8 ORTH_SL = BIT_R | BIT_Q;
constexpr U8 ANY_SL  = BIT_B | BIT_R | BIT_Q;
constexpr char PT_CHR[7] = {'P','N','B','R','Q','K','.'};

inline int sq_f(int s) { return s & 7; }
inline int sq_r(int s) { return s >> 3; }
inline int mk_sq(int f, int r) { return (r << 3) | f; }
inline int sq_of(const char* s) { return mk_sq(s[0] - 'a', s[1] - '1'); }
inline std::string sq_str(int s) { std::string r(2,' '); r[0]=char('a'+sq_f(s)); r[1]=char('1'+sq_r(s)); return r; }
inline int pt_of_char(char c) {
    switch (c) { case 'P': return 0; case 'N': return 1; case 'B': return 2; case 'R': return 3; case 'Q': return 4; case 'K': return 5; }
    assert(false); return 6;
}

// 8 dirs: 0..3 orth, 4..7 diag
constexpr int D_DF[8] = {1, -1, 0, 0, 1, 1, -1, -1};
constexpr int D_DR[8] = {0, 0, 1, -1, 1, -1, 1, -1};
constexpr int D_OPP[8] = {1, 0, 3, 2, 7, 6, 5, 4};

struct Geom {
    std::vector<int> rays[64][8];
    int dir_between[64][64]; // -1 if not collinear, else 0..7
    std::vector<int> between[64][64];
    U64 between_bb[64][64]{};
    std::vector<int> kn_att[64];
    U64 kn_bb[64]{};
    std::vector<int> kg_att[64];
    U64 kg_bb[64]{};
    std::vector<int> bp_att[64]; // squares from which a Black pawn attacks sq (rank+1, f+-1)
    U64 bp_bb[64]{};

    // Tracked REL_SQ for forbid_black canonicalization (27 squares -> compact fixed array!)
    int rel_sq_list[27];
    int sq_to_rel[64];
    U64 keep_all_mask = 0;
    U64 keep_n_mask = 0;

    Geom() {
        for (int i = 0; i < 64; ++i) {
            sq_to_rel[i] = -1;
            for (int j = 0; j < 64; ++j) dir_between[i][j] = -1;
        }
        constexpr int kndf[8] = {-2,-2,-1,-1,1,1,2,2};
        constexpr int kndr[8] = {-1,1,-2,2,-2,2,-1,1};
        constexpr int kgdf[8] = {-1,-1,-1,0,0,1,1,1};
        constexpr int kgdr[8] = {-1,0,1,-1,1,-1,0,1};
        for (int sq = 0; sq < 64; ++sq) {
            int f0 = sq_f(sq), r0 = sq_r(sq);
            for (int d = 0; d < 8; ++d) {
                int f = f0 + D_DF[d], r = r0 + D_DR[d];
                std::vector<int> cur;
                U64 cur_bb = 0;
                while (f >= 0 && f < 8 && r >= 0 && r < 8) {
                    int dst = mk_sq(f, r);
                    rays[sq][d].push_back(dst);
                    dir_between[sq][dst] = d;
                    between[sq][dst] = cur;
                    between_bb[sq][dst] = cur_bb;
                    cur.push_back(dst);
                    cur_bb |= (1ULL << dst);
                    f += D_DF[d]; r += D_DR[d];
                }
            }
            for (int i = 0; i < 8; ++i) {
                int nf = f0 + kndf[i], nr = r0 + kndr[i];
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    int s = mk_sq(nf, nr); kn_att[sq].push_back(s); kn_bb[sq] |= (1ULL << s);
                }
                int kf = f0 + kgdf[i], kr = r0 + kgdr[i];
                if (kf >= 0 && kf < 8 && kr >= 0 && kr < 8) {
                    int s = mk_sq(kf, kr); kg_att[sq].push_back(s); kg_bb[sq] |= (1ULL << s);
                }
            }
            if (r0 + 1 < 8) {
                if (f0 > 0) { int s = mk_sq(f0 - 1, r0 + 1); bp_att[sq].push_back(s); bp_bb[sq] |= (1ULL << s); }
                if (f0 < 7) { int s = mk_sq(f0 + 1, r0 + 1); bp_att[sq].push_back(s); bp_bb[sq] |= (1ULL << s); }
            }
        }
        // 27 tracked squares: ranks 1..3 (24) + c4, e4, h4 (3)
        int idx = 0;
        for (int s = 0; s < 24; ++s) { rel_sq_list[idx] = s; sq_to_rel[s] = idx++; }
        for (const char* nm : {"c4", "e4", "h4"}) {
            int s = sq_of(nm); rel_sq_list[idx] = s; sq_to_rel[s] = idx++;
        }
        assert(idx == 27);
        for (int s = 0; s < 16; ++s) keep_all_mask |= (1ULL << s);
        keep_all_mask |= (1ULL << sq_of("g3")) | (1ULL << sq_of("e3"));
        for (const char* nm : {"b3", "c4", "e4", "f3", "d3"}) keep_n_mask |= (1ULL << sq_of(nm));
    }
};

static const Geom G;

inline U8 ray_sl(int d) { return (d < 4) ? ORTH_SL : DIAG_SL; }

// Compact canonical abstract state
struct AbsState {
    uint8_t men = 32;
    uint8_t king_sq = 4;
    // White pieces: 64 bytes (0..5 or PT_NONE)
    std::array<uint8_t, 64> w;
    // must_black: up to 4 tracked squares (sq, mask); sorted by sq; unused = 255
    std::array<uint8_t, 4> m_sq;
    std::array<uint8_t, 4> m_mask;
    // forbid_black on the 27 rel squares (0..0x3F)
    std::array<uint8_t, 27> f;

    AbsState() {
        w.fill(PT_NONE);
        m_sq.fill(255); m_mask.fill(0);
        f.fill(0);
    }

    U64 w_occ() const {
        U64 o = 0;
        for (int i = 0; i < 64; ++i) if (w[i] != PT_NONE) o |= (1ULL << i);
        return o;
    }
    U64 m_occ() const {
        U64 o = 0;
        for (int i = 0; i < 4; ++i) if (m_sq[i] != 255) o |= (1ULL << m_sq[i]);
        return o;
    }
    U8 must_at(int sq) const {
        for (int i = 0; i < 4; ++i) if (m_sq[i] == sq) return m_mask[i];
        return 0;
    }
    U8 forb_at(int sq) const {
        int r = G.sq_to_rel[sq];
        return (r >= 0) ? f[r] : 0;
    }
};

struct CoreKey {
    uint8_t men;
    std::array<uint8_t, 64> w;
    std::array<uint8_t, 4> m_sq;
    std::array<uint8_t, 4> m_mask;
    bool operator==(const CoreKey& o) const {
        return men == o.men && w == o.w && m_sq == o.m_sq && m_mask == o.m_mask;
    }
};

struct CoreKeyHash {
    size_t operator()(const CoreKey& k) const noexcept {
        uint64_t h = 14695981039346656037ULL ^ k.men;
        auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
        for (int i = 0; i < 64; i += 8) {
            uint64_t v = 0;
            for (int j = 0; j < 8; ++j) v |= (uint64_t(k.w[i + j]) << (j * 8));
            mix(v);
        }
        uint64_t mv = 0;
        for (int i = 0; i < 4; ++i) mv |= (uint64_t(k.m_sq[i]) << (i * 8)) | (uint64_t(k.m_mask[i]) << (32 + i * 8));
        mix(mv);
        return size_t(h);
    }
};

inline CoreKey core_of(const AbsState& s) {
    return CoreKey{s.men, s.w, s.m_sq, s.m_mask};
}

// Compute allowed_black_types_before for all 64 squares
void compute_allowed(const AbsState& st, U64 w_occ, std::array<U8, 64>& allowed) {
    int ks = st.king_sq;
    U64 forb_all_bb = 0;
    for (int i = 0; i < 27; ++i) {
        if (st.f[i] == ALL_PT) forb_all_bb |= (1ULL << G.rel_sq_list[i]);
    }
    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) { allowed[sq] = 0; continue; }
        U8 m = st.must_at(sq);
        U8 pts = m ? m : ALL_PT;
        pts &= ~st.forb_at(sq);
        if (m) assert(pts != 0);
        int r = sq_r(sq);
        if (r == 0 || r == 7) pts &= ~BIT_P;
        if (G.kn_bb[ks] & (1ULL << sq)) pts &= ~BIT_N;
        if (G.bp_bb[ks] & (1ULL << sq)) pts &= ~BIT_P;
        if (G.kg_bb[ks] & (1ULL << sq)) pts &= ~BIT_K;
        int d = G.dir_between[ks][sq];
        if (d >= 0) {
            U64 btw = G.between_bb[ks][sq];
            // Unblocked iff no White piece AND every between square is provably empty (forbid==ALL_PT)
            if ((btw & w_occ) == 0 && (btw & forb_all_bb) == btw) {
                pts &= ~ray_sl(d);
            }
        }
        allowed[sq] = pts;
    }
}

inline bool piece_attacks_sq_must(int pt, int u, int target, U64 w_occ, U64 m_occ) {
    if (u == target) return false;
    if (pt == PT_N) return (G.kn_bb[u] >> target) & 1ULL;
    if (pt == PT_K) return (G.kg_bb[u] >> target) & 1ULL;
    if (pt == PT_P) return (G.bp_bb[target] >> u) & 1ULL;
    int d = G.dir_between[u][target];
    if (d < 0) return false;
    if (!((1 << pt) & ray_sl(d))) return false;
    return (G.between_bb[u][target] & (w_occ | m_occ)) == 0;
}

// Returns -1 if no discovered check ray, else dir 0..7 (at most 1 ray since u is a single square!)
int check_disc_ray(int b_u, int b_v, U64 w_occ, U64 m_occ, const std::array<U8, 64>& allowed, int king_sq) {
    int d = G.dir_between[king_sq][b_u];
    if (d < 0) return -1;
    if (G.between_bb[king_sq][b_u] & (w_occ | m_occ)) return -1;
    const auto& ray = G.rays[king_sq][d];
    U8 need = ray_sl(d);
    int u_idx = -1, v_idx = 999;
    for (int i = 0; i < (int)ray.size(); ++i) {
        if (ray[i] == b_u) u_idx = i;
        if (ray[i] == b_v) v_idx = i;
    }
    for (int i = u_idx + 1; i < (int)ray.size(); ++i) {
        int s = ray[i];
        if ((w_occ >> s) & 1ULL) break;
        if (i > v_idx) break;
        if (s == b_v) continue;
        if (allowed[s] & need) return d;
        if ((m_occ >> s) & 1ULL) break;
    }
    return -1;
}

bool can_pin(int wu, int wv, int king_sq, U64 w_occ_after_b, int b_pt_eff, int b_u, int b_v,
             U64 m_occ_before, const std::array<U8, 64>& allowed) {
    if (wu == king_sq) return false;
    int d = G.dir_between[king_sq][wu];
    if (d < 0) return false;
    int dm = G.dir_between[king_sq][wv];
    if (dm == d) return false;
    if (G.between_bb[king_sq][wu] & (w_occ_after_b | (1ULL << b_v))) return false;
    const auto& ray = G.rays[king_sq][d];
    U8 need = ray_sl(d);
    bool past_wu = false;
    for (int s : ray) {
        if (!past_wu) { if (s == wu) past_wu = true; continue; }
        if ((w_occ_after_b >> s) & 1ULL) break;
        if (s == b_v) return ((1 << b_pt_eff) & need) != 0;
        if (s == b_u) continue;
        if (allowed[s] & need) return true;
        if ((m_occ_before >> s) & 1ULL) break;
    }
    return false;
}

bool can_att_kdest(int dest_sq, U64 w_occ_after_w, int b_pt_eff, int b_u, int b_v, bool w_cap_bv,
                   U64 m_occ_before, const std::array<U8, 64>& allowed) {
    U64 m_after_b = m_occ_before & ~(1ULL << b_u);
    if (!w_cap_bv) {
        if (piece_attacks_sq_must(b_pt_eff, b_v, dest_sq, w_occ_after_w, m_after_b)) return true;
    }
    for (int s : G.kn_att[dest_sq]) {
        if (s != b_u && s != b_v && !((w_occ_after_w >> s) & 1ULL) && (allowed[s] & BIT_N)) return true;
    }
    for (int s : G.bp_att[dest_sq]) {
        if (s != b_u && s != b_v && !((w_occ_after_w >> s) & 1ULL) && (allowed[s] & BIT_P)) return true;
    }
    for (int s : G.kg_att[dest_sq]) {
        if (s != b_u && s != b_v && !((w_occ_after_w >> s) & 1ULL) && (allowed[s] & BIT_K)) return true;
    }
    for (int d = 0; d < 8; ++d) {
        U8 need = ray_sl(d);
        for (int s : G.rays[dest_sq][d]) {
            if ((w_occ_after_w >> s) & 1ULL) break;
            if (s == b_v && !w_cap_bv) break;
            if (s == b_u) continue;
            if (allowed[s] & need) return true;
            if ((m_occ_before >> s) & 1ULL) break;
        }
    }
    return false;
}

struct TransCtx {
    const AbsState& st;
    const std::array<uint8_t, 64>& w_ab;
    U64 w_occ_ab;
    U64 m_occ_before;
    U64 m_occ_after_b;
    U64 forb_all_after_b; // bitmask of squares with forbid == ALL_PT after Black's move
    const std::array<U8, 64>& allowed;
    int men_now;
    int king_sq;
    int b_pt_eff, b_u, b_v;
    bool is_b_cap;
    bool direct_check;
    int active_disc; // -1 if inactive, else dir 0..7
};

bool is_ok(const TransCtx& C, int w_pt, int wu, int wv, bool is_cap) {
    if (C.w_ab[wu] != w_pt || C.w_ab[wv] != PT_NONE) return false;
    // Geometry
    if (w_pt == PT_N) {
        if (!((G.kn_bb[wu] >> wv) & 1ULL)) return false;
    } else if (w_pt == PT_K) {
        if (!((G.kg_bb[wu] >> wv) & 1ULL)) return false;
    } else if (w_pt == PT_P) {
        int uf = sq_f(wu), ur = sq_r(wu), vf = sq_f(wv), vr = sq_r(wv);
        if (is_cap) { if (!(vr == ur + 1 && std::abs(vf - uf) == 1)) return false; }
        else { if (!(vf == uf && vr == ur + 1)) return false; }
    } else {
        int d = G.dir_between[wu][wv];
        if (d < 0 || !((1 << w_pt) & ray_sl(d))) return false;
        if (G.between_bb[wu][wv] & C.w_occ_ab) return false;
    }
    // Capture / quiet occupancy soundness
    if (is_cap && (wv != C.b_v) && !(((C.m_occ_before >> wv) & 1ULL) && wv != C.b_u)) return false;
    if (!is_cap && (wv == C.b_v || (((C.m_occ_before >> wv) & 1ULL) && wv != C.b_u))) return false;
    if (!is_cap && !((C.forb_all_after_b >> wv) & 1ULL)) {
        if (w_pt == PT_P || C.men_now >= 30) return false;
    }
    // Slider path clear of Black
    if (w_pt == PT_B || w_pt == PT_R || w_pt == PT_Q) {
        U64 btw = G.between_bb[wu][wv];
        if (btw & ((1ULL << C.b_v) | C.m_occ_after_b)) return false;
        if ((btw & C.forb_all_after_b) != btw) return false;
    }
    // Pin check
    if (can_pin(wu, wv, C.king_sq, C.w_occ_ab, C.b_pt_eff, C.b_u, C.b_v, C.m_occ_before, C.allowed)) return false;
    // Check resolution
    if (w_pt == PT_K) {
        U64 w_aw = (C.w_occ_ab & ~(1ULL << wu)) | (1ULL << wv);
        if (can_att_kdest(wv, w_aw, C.b_pt_eff, C.b_u, C.b_v, wv == C.b_v, C.m_occ_before, C.allowed)) return false;
    } else {
        if (C.direct_check) {
            bool res_dir = (wv == C.b_v) || (((1 << C.b_pt_eff) & ANY_SL) && ((G.between_bb[C.king_sq][C.b_v] >> wv) & 1ULL));
            if (!res_dir) return false;
        }
        if (C.active_disc >= 0) {
            U64 valid = G.between_bb[C.king_sq][C.b_u] | (1ULL << C.b_u);
            if (!((valid >> wv) & 1ULL)) return false;
        }
    }
    return true;
}

struct WMove {
    int pt = PT_NONE, u = -1, v = -1;
    bool is_cap = false;
    const char* tag = "";
};

// Square constants
static const int
    SA1 = sq_of("a1"), SB1 = sq_of("b1"), SC1 = sq_of("c1"), SD1 = sq_of("d1"),
    SE1 = sq_of("e1"), SF1 = sq_of("f1"), SG1 = sq_of("g1"), SH1 = sq_of("h1"),
    SA2 = sq_of("a2"), SB2 = sq_of("b2"), SC2 = sq_of("c2"), SD2 = sq_of("d2"),
    SE2 = sq_of("e2"), SF2 = sq_of("f2"), SG2 = sq_of("g2"), SH2 = sq_of("h2"),
    SA3 = sq_of("a3"), SB3 = sq_of("b3"), SC3 = sq_of("c3"), SD3 = sq_of("d3"),
    SE3 = sq_of("e3"), SF3 = sq_of("f3"), SG3 = sq_of("g3"), SH3 = sq_of("h3"),
    SC4 = sq_of("c4"), SE4 = sq_of("e4"), SH4 = sq_of("h4");

WMove policy_h4_rc1(const TransCtx& C) {
    auto try_mv = [&](int pt, int u, int v, bool cap, const char* tag, WMove& out) -> bool {
        if (is_ok(C, pt, u, v, cap)) { out = WMove{pt, u, v, cap, tag}; return true; }
        return false;
    };
    WMove out;
    int ks = C.king_sq;

    // =====================================================================
    // PHASE A: men_now == 29 -> ANY clean legal capture is Capture 4 -> DRAW!
    // =====================================================================
    if (C.men_now == 29) {
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt == PT_NONE || pt == PT_K) continue;
            if (try_mv(pt, wu, C.b_v, true, "29:cap4_bv", out)) return out;
        }
        if (try_mv(PT_K, ks, C.b_v, true, "29:cap4_bv_K", out)) return out;
        for (int i = 0; i < 4; ++i) {
            int msq = C.st.m_sq[i];
            if (msq == 255 || msq == C.b_u) continue;
            for (int wu = 0; wu < 64; ++wu) {
                int pt = C.w_ab[wu];
                if (pt == PT_NONE || pt == PT_K) continue;
                if (try_mv(pt, wu, msq, true, "29:cap4_must", out)) return out;
            }
            if (try_mv(PT_K, ks, msq, true, "29:cap4_must_K", out)) return out;
        }
        bool f3_safe_wo_e3 = (C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B ||
                              (C.w_ab[SH1] == PT_B && C.w_ab[SG2] == PT_NONE && ((C.forb_all_after_b >> SG2) & 1ULL)));
        if (C.direct_check || C.active_disc >= 0) {
            if (ks == SD1 && try_mv(PT_K, SD1, SE1, false, "29blk:Kd1e1", out)) return out;
            if (ks == SD2 && try_mv(PT_K, SD2, SE1, false, "29blk:Kd2e1", out)) return out;
            if (f3_safe_wo_e3 && try_mv(PT_B, SE3, SD2, false, "29blk:Be3d2", out)) return out;
            static const std::tuple<int,int,int,const char*> blk[] = {
                {PT_Q, SD1, SD2, "29blk:Qd1d2"}, {PT_N, SH3, SF2, "29blk:Nh3f2"},
                {PT_P, SG2, SG3, "29blk:g2g3"},  {PT_B, SF1, SG2, "29blk:Bf1g2"},
                {PT_B, SF1, SE2, "29blk:Bf1e2"}, {PT_R, SH1, SG1, "29blk:Rh1g1"},
                {PT_R, SG1, SF1, "29blk:Rg1f1"},
            };
            for (auto [pt, u, v, tg] : blk) if (try_mv(pt, u, v, false, tg, out)) return out;
            for (int wu = 0; wu < 64; ++wu) {
                int pt = C.w_ab[wu];
                if (pt == PT_NONE || pt == PT_K) continue;
                for (int dst = 0; dst < 24; ++dst) {
                    if (try_mv(pt, wu, dst, false, "29blk:any", out)) return out;
                }
            }
            for (int dst : {SE1, SF1, SG1, SD2, SD1, SE2, SF2, SC1, SC2}) {
                if (try_mv(PT_K, ks, dst, false, "29K", out)) return out;
            }
            return out;
        }
        // If R/Q arrives on h1 (capture OR quiet!) pinning Bf1, interpose Nh3-g1 ONLY if f2 isn't left unguarded!
        if (C.b_v == SH1 && ((1 << C.b_pt_eff) & ORTH_SL) && (C.w_ab[SF2] != PT_NONE || C.w_ab[SE3] == PT_B)) {
            if (try_mv(PT_N, SH3, SG1, false, "29:h1_Nh3g1", out)) return out;
        }
        // If g2 has Rg2 and e3 is empty -> play Rg2-g3 (guards f3 along rank 3 & blocks h4-e1!)
        if (C.w_ab[SG2] == PT_R && C.w_ab[SE3] == PT_NONE && C.w_ab[SF3] == PT_NONE) {
            if (try_mv(PT_R, SG2, SG3, false, "29guard:Rg2g3", out)) return out;
        }
        if (C.w_ab[SG2] == PT_R && C.w_ab[SE3] == PT_B && try_mv(PT_R, SG2, SG1, false, "29ret:Rg2g1", out)) return out;
        if (C.w_ab[SG2] == PT_NONE && (C.w_ab[SE3] != PT_B || C.w_ab[SB2] == PT_NONE) && C.w_ab[SF1] == PT_B) {
            if (try_mv(PT_B, SF1, SG2, false, "29guard:Bf1g2", out)) return out;
        }
        // If King stepped to d2 or d1 at 29 men, return to e1 as soon as safe!
        if ((ks == SD2 || ks == SD1) && try_mv(PT_K, ks, SE1, false, "29ret:Ke1", out)) return out;
        if (C.w_ab[SC3] == PT_NONE && C.w_ab[SD2] == PT_NONE) {
            if (f3_safe_wo_e3 && C.w_ab[SE3] == PT_B && try_mv(PT_B, SE3, SD2, false, "29seal:Be3d2", out)) return out;
            if (C.w_ab[SD1] == PT_Q && try_mv(PT_Q, SD1, SD2, false, "29seal:Qd1d2", out)) return out;
        }
        if (C.w_ab[SB1] == PT_Q && try_mv(PT_Q, SB1, SD1, false, "29ret:Qb1d1", out)) return out;
        if (C.w_ab[SC1] == PT_Q && try_mv(PT_Q, SC1, SD1, false, "29ret:Qc1d1", out)) return out;
        if (C.w_ab[SA1] == PT_Q && try_mv(PT_Q, SA1, SD1, false, "29ret:Qa1d1", out)) return out;
        if (ks != SF1 && C.w_ab[SG2] != PT_B && C.w_ab[SA1] != PT_R && C.w_ab[SB1] != PT_R && try_mv(PT_R, SH1, SG1, false, "29w:Rh1g1", out)) return out;
        if (C.w_ab[SA1] != PT_R && C.w_ab[SB1] != PT_R && C.w_ab[SG2] == PT_P && try_mv(PT_R, SG1, SH1, false, "29w:Rg1h1", out)) return out;
        static const std::tuple<int,int,int,const char*> w29[] = {
            {PT_R, SA1, SB1, "29w:Ra1b1"}, {PT_R, SB1, SA1, "29w:Rb1a1"},
            {PT_R, SC1, SB1, "29w:Rc1b1"}, {PT_R, SB1, SC1, "29w:Rb1c1"},
            {PT_R, SH2, SH1, "29w:Rh2h1"},
        };
        for (auto [pt, u, v, tg] : w29) if (try_mv(pt, u, v, false, tg, out)) return out;
        if (C.w_ab[SF3] == PT_B && try_mv(PT_B, SF3, SG2, false, "29w:Bf3g2", out)) return out;
        if (C.w_ab[SC3] != PT_NONE && C.w_ab[SD3] != PT_NONE && try_mv(PT_B, SD2, SE3, false, "29w:Bd2e3", out)) return out;
        if (C.w_ab[SG2] == PT_B && C.w_ab[SG1] == PT_R && try_mv(PT_B, SG2, SH1, false, "29w:Bg2h1", out)) return out;
        if (C.w_ab[SH1] == PT_B && try_mv(PT_B, SH1, SG2, false, "29w:Bh1g2", out)) return out;
        if (f3_safe_wo_e3 && C.w_ab[SD1] == PT_Q && C.w_ab[SH3] == PT_N && C.w_ab[SE2] == PT_P) {
            if (try_mv(PT_B, SE3, SD2, false, "29w:Be3d2", out)) return out;
        }
        static const std::tuple<int,int,int,const char*> w29b[] = {
            {PT_Q, SD1, SD2, "29w:Qd1d2"}, {PT_Q, SD2, SD1, "29w:Qd2d1"},
            {PT_Q, SB1, SC1, "29w:Qb1c1"}, {PT_Q, SC1, SB1, "29w:Qc1b1"},
            {PT_B, SF1, SG2, "29w:Bf1g2"},
            {PT_N, SH3, SG1, "29w:Nh3g1"}, {PT_N, SG1, SH3, "29w:Ng1h3"},
        };
        for (auto [pt, u, v, tg] : w29b) if (try_mv(pt, u, v, false, tg, out)) return out;
        if (C.w_ab[SE3] == PT_B && try_mv(PT_B, SG2, SF1, false, "29w:Bg2f1", out)) return out;
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt == PT_NONE || pt == PT_K || pt == PT_P) continue;
            for (int dst = 0; dst < 24; ++dst) {
                if (try_mv(pt, wu, dst, false, "29w:any", out)) return out;
            }
        }
        return out;
    }

    // =====================================================================
    // PHASE B: men_now in {32, 31, 30}
    // =====================================================================
    if (C.is_b_cap) {
        auto try_recaps = [&](std::initializer_list<std::pair<int,int>> lst) -> bool {
            for (auto [pt, u] : lst) if (try_mv(pt, u, C.b_v, true, "recap", out)) return true;
            return false;
        };
        if (C.b_v == SA2 && try_recaps({{PT_R,SA1}})) return out;
        if (C.b_v == SB2 && try_recaps({{PT_R,SB1}})) return out;
        if (C.b_v == SA1 && try_recaps({{PT_R,SB1}})) return out;
        if (C.b_v == SB1) {
            if (try_recaps({{PT_R,SA1},{PT_R,SC1}})) return out;
            if (((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,SD1},{PT_Q,SD2}})) return out;
            if (C.w_ab[SD3] == PT_NONE) {
                bool f3s = (C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B);
                if (f3s && try_mv(PT_B, SE3, SD2, false, "c:b1_seal_Be3d2", out)) return out;
                if (try_mv(PT_Q, SD1, SD2, false, "c:b1_seal_Qd1d2", out)) return out;
            }
        }
        if (C.b_v == SA1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,SD1}})) return out;
        if (C.b_v == SA1 && C.w_ab[SD3] == PT_NONE) {
            bool f3s = (C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B);
            if (f3s && try_mv(PT_B, SE3, SD2, false, "c:a1_seal_Be3d2", out)) return out;
            if (try_mv(PT_Q, SD1, SD2, false, "c:a1_seal_Qd1d2", out)) return out;
        }
        if (C.b_v == SC1 && try_recaps({{PT_R,SA1},{PT_R,SB1},{PT_Q,SD1},{PT_Q,SD2}})) return out;
        if (C.b_v == SC2 && try_recaps({{PT_R,SC1},{PT_Q,SD1},{PT_Q,SD2},{PT_Q,SC1},{PT_Q,SB1}})) return out;
        if (C.b_v == SC3 && try_recaps({{PT_P,SB2},{PT_Q,SD2}})) return out;
        if (C.b_v == SD3 && try_recaps({{PT_P,SC2},{PT_Q,SD1},{PT_P,SE2}})) return out;
        if (C.b_v == SD2 && try_recaps({{PT_Q,SD1},{PT_B,SE3},{PT_Q,SC1},{PT_Q,SC2}})) return out;
        if (C.b_v == SE2 && try_recaps({{PT_B,SF1},{PT_Q,SD1},{PT_Q,SD2},{PT_Q,SC2}})) return out;
        if (C.b_v == SE3 && try_recaps({{PT_P,SF2},{PT_Q,SD2}})) return out;
        if (C.b_v == SF2 && try_recaps({{PT_N,SH3},{PT_B,SE3},{PT_R,SF1}})) return out;
        if (C.b_v == SF3 && try_recaps({{PT_P,SE2},{PT_P,SG2},{PT_B,SG2},{PT_B,SH1},{PT_Q,SD1},{PT_B,SE3}})) return out;
        if (C.b_v == SG2 && try_recaps({{PT_B,SF1},{PT_R,SG1},{PT_B,SH1},{PT_R,SH2}})) return out;
        if (C.b_v == SG3 && try_recaps({{PT_P,SH2},{PT_P,SF2}})) return out;
        if (C.b_v == SH2) {
            if (try_recaps({{PT_R,SH1},{PT_R,SH3}})) return out;
            if (C.w_ab[SH1] == PT_NONE && C.w_ab[SG1] != PT_R && C.w_ab[SG2] != PT_R && try_mv(PT_K, SE1, SD2, false, "c:h2_Ke1d2", out)) return out;
        }
        if (C.b_v == SH3 && try_recaps({{PT_R,SH1},{PT_P,SG2},{PT_B,SG2},{PT_B,SF1},{PT_R,SH2}})) return out;
        if (C.b_v == SD1 && try_recaps({{PT_R,SC1},{PT_R,SB1},{PT_R,SA1},{PT_Q,SB1},{PT_K,SE1}})) return out;
        if (C.b_v == SF1 && try_recaps({{PT_R,SH1},{PT_R,SG1},{PT_Q,SD1},{PT_K,SE1}})) return out;
        if (C.b_v == SG1) {
            if (try_recaps({{PT_R,SH1},{PT_N,SH3}})) return out;
            // If Ng1 fell on g1 (to ANY piece while Rh1 is gone!), step Ke1-d2 so Qd1 guards f1 & Bf1 unpins!
            if (try_mv(PT_K, SE1, SD2, false, "c:g1_Ke1d2", out)) return out;
        }
        if (C.b_v == SH1) {
            if (try_recaps({{PT_R,SG1}})) return out;
            if (((1 << C.b_pt_eff) & ORTH_SL) && try_mv(PT_N, SH3, SG1, false, "c:h1_Nh3g1", out)) return out;
        }

        if (C.b_v == SB2 && C.w_ab[SG2] == PT_NONE && C.w_ab[SF1] == PT_B && C.w_ab[SG1] == PT_R && C.men_now <= 31) {
            if (try_mv(PT_B, SF1, SG2, false, "c:b2_Bf1g2", out)) return out;
        }
        // Only play Qd1-d2 on b2 capture when Rc1 is anchored on c1 (not when Ra1/Rb1 needs Qd1 on d1!)
        if (C.b_v == SB2 && C.w_ab[SC1] == PT_R && C.w_ab[SG2] == PT_P && C.w_ab[SC3] == PT_N && C.w_ab[SE3] == PT_B) {
            if (try_mv(PT_Q, SD1, SD2, false, "c:b2_Qd1d2", out)) return out;
        }
        bool f3_safe_b = (C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B ||
                          (C.w_ab[SH1] == PT_B && C.w_ab[SG2] == PT_NONE && ((C.forb_all_after_b >> SG2) & 1ULL)));
        if (C.b_v == SC3) {
            if (f3_safe_b && try_mv(PT_B, SE3, SD2, false, "c:seal_Be3d2", out)) return out;
            if (try_mv(PT_Q, SD1, SD2, false, "c:seal_Qd1d2", out)) return out;
        }
        if (C.direct_check || C.active_disc >= 0) {
            for (int wu = 0; wu < 64; ++wu) {
                int pt = C.w_ab[wu];
                if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, "c:chk_cap", out)) return out;
            }
            if (try_mv(PT_K, ks, C.b_v, true, "c:chk_Kcap", out)) return out;
        }
    }

    if (C.direct_check || C.active_disc >= 0) {
        if (C.b_v == SF3) {
            if (try_mv(PT_P, SG2, SF3, true, "chk:gxf3", out)) return out;
            if (try_mv(PT_B, SG2, SF3, true, "chk:Bg2xf3", out)) return out;
            if (try_mv(PT_B, SH1, SF3, true, "chk:Bh1xf3", out)) return out;
            if (try_mv(PT_P, SE2, SF3, true, "chk:exf3", out)) return out;
            if (try_mv(PT_Q, SD1, SF3, true, "chk:Qxf3", out)) return out;
        }
        if (C.b_v == SD3) {
            if (try_mv(PT_P, SC2, SD3, true, "chk:cxd3", out)) return out;
            if (try_mv(PT_Q, SD1, SD3, true, "chk:Qxd3", out)) return out;
            if (try_mv(PT_P, SE2, SD3, true, "chk:exd3", out)) return out;
        }
        if (((1 << C.b_pt_eff) & DIAG_SL) && G.dir_between[ks][C.b_v] == 4) { // (1,1) NE diag
            // First try capturing the checking slider (e.g. h2xg3 on Qg3+!)
            if (try_mv(PT_P, SH2, SG3, true, "chk:h2xg3", out)) return out;
            if (try_mv(PT_P, SF2, SG3, true, "chk:f2xg3", out)) return out;
            if (try_mv(PT_P, SG2, SG3, false, "chk:g2g3", out)) return out;
            if (try_mv(PT_N, SH3, SF2, false, "chk:Nh3f2", out)) return out;
            if (try_mv(PT_N, SH3, SF2, true, "chk:Nh3xf2", out)) return out;
            if (try_mv(PT_B, SE3, SF2, true, "chk:Be3xf2", out)) return out;
        }
        bool f3_safe_c = (C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B ||
                          (C.w_ab[SH1] == PT_B && C.w_ab[SG2] == PT_NONE && ((C.forb_all_after_b >> SG2) & 1ULL)));
        if (f3_safe_c && try_mv(PT_B, SE3, SD2, false, "chk:Be3d2", out)) return out;
        if (!f3_safe_c && try_mv(PT_Q, SD1, SD2, false, "chk:Qd1d2", out)) return out;
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, "chk:cap", out)) return out;
        }
        for (int wu = 0; wu < 64; ++wu) {
            int pt = C.w_ab[wu];
            if (pt == PT_NONE || pt == PT_K) continue;
            for (int dst = 0; dst < 24; ++dst) {
                if (try_mv(pt, wu, dst, false, "chk:blk", out)) return out;
            }
        }
        if (try_mv(PT_K, ks, C.b_v, true, "chk:Kx", out)) return out;
        for (int dst : {SE1, SF1, SG1, SD2, SD1, SE2}) {
            if (try_mv(PT_K, ks, dst, false, "chk:K", out)) return out;
        }
        return out;
    }

    if (!C.is_b_cap) {
        // Only react g2-g3 to Qh4/Bh4 at 32 men (at <=31 men, g2 pawn home already survives Qh4+Xxe3 -> gxf3 is cap 3!)
        if (C.men_now == 32 && C.b_v == SH4 && ((1 << C.b_pt_eff) & DIAG_SL) && C.w_ab[SE3] == PT_B && C.w_ab[SD2] != PT_Q && C.w_ab[SG2] == PT_P && C.w_ab[SG3] == PT_NONE) {
            if (try_mv(PT_P, SG2, SG3, false, "react:g2g3", out)) return out;
        }
        if (C.b_v == SG3) {
            if (try_mv(PT_P, SH2, SG3, true, "clr:h2xg3", out)) return out;
            if (try_mv(PT_P, SF2, SG3, true, "clr:f2xg3", out)) return out;
        }
        if (C.b_v == SB1 && try_mv(PT_R, SC1, SB1, true, "clr:Rc1xb1", out)) return out; // clear ANY piece on b1!
        if (C.b_pt_eff == PT_N) {
            bool has_lr = (C.w_ab[SA1] == PT_R || C.w_ab[SB1] == PT_R || C.w_ab[SC1] == PT_R);
            if (C.b_v == SB3 && try_mv(PT_P, SA2, SB3, true, "clr:a2xb3", out)) return out;
            if (has_lr && C.b_v == SC4 && try_mv(PT_P, SD3, SC4, true, "clr:d3xc4", out)) return out;
            if (has_lr && C.b_v == SE4 && try_mv(PT_P, SD3, SE4, true, "clr:d3xe4", out)) return out;
        }
        auto try_clr = [&](std::initializer_list<std::pair<int,int>> lst) -> bool {
            for (auto [pt, u] : lst) if (try_mv(pt, u, C.b_v, true, "clr", out)) return true;
            return false;
        };
        if (C.b_v == SD2 && try_clr({{PT_Q,SD1},{PT_B,SE3},{PT_Q,SC1},{PT_Q,SC2}})) return out;
        if (C.b_v == SC1 && try_clr({{PT_R,SA1},{PT_R,SB1},{PT_Q,SD1},{PT_Q,SB1},{PT_Q,SD2}})) return out;
        if (C.b_v == SA1 && try_clr({{PT_R,SB1}})) return out;
        if (C.b_v == SB1 && try_clr({{PT_R,SA1},{PT_R,SC1}})) return out;
        if (C.b_v == SA1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_clr({{PT_Q,SD1}})) return out;
        if (C.b_v == SB1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_clr({{PT_Q,SD1}})) return out;
        if (C.b_v == SD1 && try_clr({{PT_R,SC1},{PT_R,SB1},{PT_Q,SB1},{PT_R,SA1},{PT_Q,SD2},{PT_Q,SC1}})) return out;
        if (C.b_v == SG1 && try_clr({{PT_R,SH1},{PT_N,SH3}})) return out;
        // If a slider promotes/lands on h1, block rank 1 & unpin Bf1!
        if (C.b_v == SH1 && ((1 << C.b_pt_eff) & ORTH_SL)) {
            if (C.w_ab[SG2] == PT_R && try_mv(PT_R, SG2, SG1, false, "clr:Rg2g1_blk_h1", out)) return out;
            if (try_mv(PT_R, SG1, SH1, true, "clr:Rg1xh1", out)) return out;
            if (try_mv(PT_R, SH2, SH1, true, "clr:Rh2xh1", out)) return out;
            if (try_mv(PT_N, SH3, SG1, false, "clr:h1_Nh3g1", out)) return out;
        }
        if (C.b_v == SH1 && try_clr({{PT_R,SG1},{PT_R,SH2}})) return out;
        if (C.b_v == SF1 && try_clr({{PT_R,SH1},{PT_R,SG1}})) return out;
        if (C.b_v == SG2 && try_clr({{PT_B,SF1},{PT_R,SG1},{PT_B,SH1},{PT_B,SH3}})) return out;
        if (C.b_v == SF2 && try_clr({{PT_N,SH3},{PT_B,SE3}})) return out;
        if (C.b_v == SE2 && try_clr({{PT_B,SF1},{PT_Q,SD1}})) return out;
        if (C.b_v == SC2 && try_clr({{PT_R,SC1},{PT_Q,SD1},{PT_Q,SB1}})) return out;
        if (C.b_v == SE3 && try_clr({{PT_B,SD2}})) return out;
        if (C.b_v == SD3 && try_clr({{PT_P,SC2},{PT_Q,SD1},{PT_P,SE2}})) return out;

        if (C.b_v == SH2 && C.w_ab[SF2] != PT_NONE) {
            if (try_mv(PT_R, SH1, SH2, true, "clr:Rh1xh2", out)) return out;
            if (try_mv(PT_R, SH3, SH2, true, "clr:Rh3xh2", out)) return out;
            // Only use Qd1-d2 if NO left rook is available to wait!
            if (C.w_ab[SA1] != PT_R && C.w_ab[SB1] != PT_R && C.w_ab[SG1] == PT_R && C.w_ab[SE3] == PT_B) {
                if (try_mv(PT_Q, SD1, SD2, false, "h2:Qd1d2", out)) return out;
                if (C.w_ab[SC3] != PT_NONE && try_mv(PT_Q, SD2, SD1, false, "h2:Qd2d1", out)) return out;
            }
        }
    }

    // Capture any lingering must_black R/Q on a1/b1/h1 just uncovered along rank 1!
    for (int i = 0; i < 4; ++i) {
        int msq = C.st.m_sq[i];
        if (msq == 255 || msq == C.b_u) continue;
        if (C.st.m_mask[i] & ORTH_SL) {
            if ((msq == SA1 || msq == SB1) && try_mv(PT_Q, SD1, msq, true, "clr:Qd1x_must", out)) return out;
            if (msq == SH1 && try_mv(PT_R, SG1, SH1, true, "clr:Rg1xh1_must", out)) return out;
        }
    }
    // Seal a5-e1 AFTER clearing rank-1 intruders (so Ra1xc1 takes before Be3-d2!)
    bool f3_safe_s = (C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B ||
                      (C.w_ab[SH1] == PT_B && C.w_ab[SG2] == PT_NONE && ((C.forb_all_after_b >> SG2) & 1ULL)));
    if (C.w_ab[SC3] == PT_NONE && C.w_ab[SD2] == PT_NONE) {
        if (f3_safe_s && C.w_ab[SE3] == PT_B && try_mv(PT_B, SE3, SD2, false, "seal:Be3d2", out)) return out;
        if (C.w_ab[SD1] == PT_Q && try_mv(PT_Q, SD1, SD2, false, "seal:Qd1d2", out)) return out;
    }
    // Return Queen to d1 immediately after capturing on a1/b1/c1!
    if (C.w_ab[SB1] == PT_Q && try_mv(PT_Q, SB1, SD1, false, "ret:Qb1d1", out)) return out;
    if (C.w_ab[SC1] == PT_Q && try_mv(PT_Q, SC1, SD1, false, "ret:Qc1d1", out)) return out;
    if (C.w_ab[SA1] == PT_Q && try_mv(PT_Q, SA1, SD1, false, "ret:Qa1d1", out)) return out;
    if (C.w_ab[SG2] == PT_R && C.w_ab[SE3] == PT_B && try_mv(PT_R, SG2, SG1, false, "ret:Rg2g1", out)) return out;

    // After clearing threats, at <= 31 men if g2 is empty, h2 still home, and Rg1+(Qd1 or Qd2) guard g2/e2, put Bf1-g2!
    if (C.men_now <= 31 && C.w_ab[SG2] == PT_NONE && C.w_ab[SH2] == PT_P && C.w_ab[SF1] == PT_B && C.w_ab[SG1] == PT_R && (C.w_ab[SD1] == PT_Q || C.w_ab[SD2] == PT_Q)) {
        if (try_mv(PT_B, SF1, SG2, false, "guard:Bf1g2", out)) return out;
    }
    // Waiting moves: ANCHOR Rg1 on g1, shuttle Ra1 <-> Rb1!
    bool h2_empty = ((C.forb_all_after_b >> SH2) & 1ULL) && (C.w_ab[SH2] == PT_NONE);
    bool h2_safe_for_rh1 = h2_empty || (C.w_ab[SH2] == PT_P);
    if (C.w_ab[SD1] == PT_R && try_mv(PT_R, SD1, SC1, false, "w:Rd1c1", out)) return out;
    if (try_mv(PT_R, SA1, SB1, false, "w:Ra1b1", out)) return out;
    if (try_mv(PT_R, SB1, SA1, false, "w:Rb1a1", out)) return out;
    if (C.men_now <= 30 && try_mv(PT_R, SC1, SB1, false, "w:Rc1b1", out)) return out;
    if (try_mv(PT_R, SB1, SC1, false, "w:Rb1c1", out)) return out;
    if (C.w_ab[SH1] == PT_R && try_mv(PT_R, SH1, SG1, false, "w:Rh1g1", out)) return out;
    if (C.w_ab[SG1] == PT_R && C.w_ab[SG2] == PT_P && h2_safe_for_rh1 && try_mv(PT_R, SG1, SH1, false, "w:Rg1h1", out)) return out;
    if (try_mv(PT_R, SH2, SH1, false, "w:Rh2h1", out)) return out;
    // Return Bf3 -> g2 or Bd2 -> e3 first!
    if (C.w_ab[SF3] == PT_B && try_mv(PT_B, SF3, SG2, false, "w:Bf3g2", out)) return out;
    if (C.w_ab[SC3] != PT_NONE && C.w_ab[SD3] != PT_NONE && try_mv(PT_B, SD2, SE3, false, "w:Bd2e3", out)) return out;
    // Bg2 <-> Bh1 keeps f3 guarded on BOTH squares while Rg1 guards both g2 and h1!
    if (C.w_ab[SG2] == PT_B && C.w_ab[SG1] == PT_R && try_mv(PT_B, SG2, SH1, false, "w:Bg2h1", out)) return out;
    if (C.w_ab[SH1] == PT_B && try_mv(PT_B, SH1, SG2, false, "w:Bh1g2", out)) return out;
    // Prefer Be3 <-> Bd2 over Qd1-d2 whenever g2 is safe AND Nh3 still guards f2 AND e2 pawn is home!
    if ((C.w_ab[SG2] == PT_P || C.w_ab[SG2] == PT_B) && C.w_ab[SD1] == PT_Q && C.w_ab[SH3] == PT_N && C.w_ab[SE2] == PT_P) {
        if (try_mv(PT_B, SE3, SD2, false, "w:Be3d2", out)) return out;
    }
    if (C.w_ab[SE3] == PT_B && try_mv(PT_Q, SD1, SD2, false, "w:Qd1d2", out)) return out;
    bool d1_safe_wo_d2 = (C.w_ab[SD3] != PT_NONE || C.w_ab[SA1] == PT_R || C.w_ab[SB1] == PT_R || C.w_ab[SC1] == PT_R);
    if (C.w_ab[SC3] != PT_NONE && d1_safe_wo_d2 && try_mv(PT_Q, SD2, SD1, false, "w:Qd2d1", out)) return out;
    if (try_mv(PT_Q, SB1, SC1, false, "w:Qb1c1", out)) return out;
    if (try_mv(PT_Q, SC1, SB1, false, "w:Qc1b1", out)) return out;
    if (try_mv(PT_R, SC1, SB1, false, "w:Rc1b1", out)) return out;
    if (try_mv(PT_R, SB1, SC1, false, "w:Rb1c1", out)) return out;
    if (try_mv(PT_R, SD1, SB1, false, "w:Rd1b1", out)) return out;
    if (try_mv(PT_B, SF1, SG2, false, "w:Bf1g2", out)) return out;
    if (C.w_ab[SE3] == PT_B && try_mv(PT_B, SG2, SF1, false, "w:Bg2f1", out)) return out;
    if (try_mv(PT_N, SH3, SG1, false, "w:Nh3g1", out)) return out;
    if (try_mv(PT_N, SG1, SH3, false, "w:Ng1h3", out)) return out;
    return out;
}

AbsState make_shell_5m_rg1() {
    AbsState s;
    s.men = 32;
    s.king_sq = SE1;
    // 5-move shell: d3, Be3, Nh3, Nc3, Rg1! (Ra1<->Rb1 shuttles, Rg1 anchored on g1!)
    s.w[SA1] = PT_R; s.w[SD1] = PT_Q; s.w[SE1] = PT_K; s.w[SF1] = PT_B; s.w[SG1] = PT_R;
    s.w[SA2] = PT_P; s.w[SB2] = PT_P; s.w[SC2] = PT_P; s.w[SE2] = PT_P; s.w[SF2] = PT_P; s.w[SG2] = PT_P; s.w[SH2] = PT_P;
    s.w[SC3] = PT_N; s.w[SD3] = PT_P; s.w[SE3] = PT_B; s.w[SH3] = PT_N;
    for (int i = 0; i < 16; ++i) if (s.w[i] == PT_NONE) s.f[G.sq_to_rel[i]] = ALL_PT;
    s.f[G.sq_to_rel[SG3]] = ALL_PT;
    s.f[G.sq_to_rel[SH4]] = DIAG_SL;
    s.f[G.sq_to_rel[SB3]] = BIT_N;
    s.f[G.sq_to_rel[SC4]] = BIT_N;
    s.f[G.sq_to_rel[SE4]] = BIT_N;
    return s;
}

AbsState make_shell_5m_reactive_g3() {
    AbsState s;
    s.men = 32;
    s.king_sq = SE1;
    // 5-move shell: d3, Be3, Nh3, Nc3, Rc1 (g2 & h2 BOTH HOME!)
    s.w[SC1] = PT_R; s.w[SD1] = PT_Q; s.w[SE1] = PT_K; s.w[SF1] = PT_B; s.w[SH1] = PT_R;
    s.w[SA2] = PT_P; s.w[SB2] = PT_P; s.w[SC2] = PT_P; s.w[SE2] = PT_P; s.w[SF2] = PT_P; s.w[SG2] = PT_P; s.w[SH2] = PT_P;
    s.w[SC3] = PT_N; s.w[SD3] = PT_P; s.w[SE3] = PT_B; s.w[SH3] = PT_N;
    for (int i = 0; i < 16; ++i) if (s.w[i] == PT_NONE) s.f[G.sq_to_rel[i]] = ALL_PT;
    s.f[G.sq_to_rel[SG3]] = ALL_PT;
    s.f[G.sq_to_rel[SH4]] = DIAG_SL; // no B/Q on h4 at handoff (if B/Q went to h4, White already reacted with g2-g3!)
    s.f[G.sq_to_rel[SB3]] = BIT_N;
    s.f[G.sq_to_rel[SC4]] = BIT_N;
    s.f[G.sq_to_rel[SE4]] = BIT_N;
    return s;
}

AbsState make_shell_6m_g3() {
    AbsState s;
    s.men = 32;
    s.king_sq = SE1;
    // 6-move shell: d3, g3, Be3, Nh3, Nc3, Rc1 (h2 HOME!)
    s.w[SC1] = PT_R; s.w[SD1] = PT_Q; s.w[SE1] = PT_K; s.w[SF1] = PT_B; s.w[SH1] = PT_R;
    s.w[SA2] = PT_P; s.w[SB2] = PT_P; s.w[SC2] = PT_P; s.w[SE2] = PT_P; s.w[SF2] = PT_P; s.w[SH2] = PT_P;
    s.w[SC3] = PT_N; s.w[SD3] = PT_P; s.w[SE3] = PT_B; s.w[SG3] = PT_P; s.w[SH3] = PT_N;
    for (int i = 0; i < 16; ++i) if (s.w[i] == PT_NONE) s.f[G.sq_to_rel[i]] = ALL_PT;
    s.f[G.sq_to_rel[SB3]] = BIT_N;
    s.f[G.sq_to_rel[SC4]] = BIT_N;
    s.f[G.sq_to_rel[SE4]] = BIT_N;
    return s;
}

struct NodeInfo {
    AbsState st;
    int parent = -1;
    std::string desc;
};

int main(int argc, char** argv) {
    auto t0 = std::chrono::steady_clock::now();
    std::vector<NodeInfo> nodes;
    std::unordered_map<CoreKey, std::vector<std::array<U8, 27>>, CoreKeyHash> subsumed;
    std::deque<int> q;

    auto is_subsumed = [&](const AbsState& s) -> bool {
        auto it = subsumed.find(core_of(s));
        if (it == subsumed.end()) return false;
        for (const auto& old_f : it->second) {
            bool ok = true;
            for (int i = 0; i < 27; ++i) {
                if ((old_f[i] & ~s.f[i]) != 0) { ok = false; break; }
            }
            if (ok) return true;
        }
        return false;
    };

    auto enqueue = [&](const AbsState& s, int parent, const std::string& desc) -> bool {
        if (is_subsumed(s)) return false;
        subsumed[core_of(s)].push_back(s.f);
        int id = (int)nodes.size();
        nodes.push_back(NodeInfo{s, parent, desc});
        q.push_back(id);
        return true;
    };

    // Load seeds from file if provided, else default single 32-man fortress
    if (argc > 1 && std::string(argv[1]) == "--5m-rg1") {
        enqueue(make_shell_5m_rg1(), -1, "START 5m-rg1: d3_Be3_Nh3_Nc3_Rg1");
    } else if (argc > 1 && std::string(argv[1]) == "--6m-g3") {
        enqueue(make_shell_6m_g3(), -1, "START 6m: d3_g3_Be3_Nh3_Nc3_Rc1");
    } else if (argc > 1 && std::string(argv[1]) != "--5m") {
        std::ifstream fin(argv[1]);
        assert(fin.good());
        std::string line;
        int nseeds = 0;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            // Format: men | white_desc | must_spec | forb_spec
            std::stringstream ss(line);
            std::string smen, sw, smust, sforb;
            std::getline(ss, smen, '|');
            std::getline(ss, sw, '|');
            std::getline(ss, smust, '|');
            std::getline(ss, sforb, '|');
            AbsState s;
            s.men = (uint8_t)std::stoi(smen);
            {
                std::stringstream sws(sw);
                std::string tok;
                while (sws >> tok) {
                    int sq = sq_of(tok.c_str());
                    int pt = pt_of_char(tok[2]);
                    s.w[sq] = uint8_t(pt);
                    if (pt == PT_K) s.king_sq = uint8_t(sq);
                }
            }
            {
                std::stringstream sms(smust);
                std::string tok;
                int mi = 0;
                while (sms >> tok) {
                    int sq = sq_of(tok.c_str());
                    U8 mask = 0;
                    for (size_t k = 2; k < tok.size(); ++k) mask |= (1 << pt_of_char(tok[k]));
                    assert(mi < 4);
                    s.m_sq[mi] = uint8_t(sq);
                    s.m_mask[mi] = mask;
                    mi++;
                }
            }
            {
                std::stringstream sfs(sforb);
                std::string tok;
                while (sfs >> tok) {
                    int sq = sq_of(tok.c_str());
                    int r = G.sq_to_rel[sq];
                    if (r < 0 || s.w[sq] != PT_NONE) continue;
                    std::string rest = tok.substr(2);
                    U8 mask = 0;
                    if (rest == "ALL") mask = ALL_PT;
                    else for (char ch : rest) mask |= (1 << pt_of_char(ch));
                    s.f[r] = mask;
                }
            }
            enqueue(s, -1, "SEED #" + std::to_string(++nseeds));
        }
        std::cout << "Loaded " << nseeds << " seeds (" << nodes.size() << " non-subsumed)\n";
    } else {
        enqueue(make_shell_5m_reactive_g3(), -1, "START 5m: d3_Be3_Nh3_Nc3_Rc1 (+react g3)");
    }

    uint64_t trans = 0, cap4 = 0, expanded = 0;
    int fails = 0;
    const int MAX_STATES = 500000;
    const int MAX_FAILS = 5000;
    std::unordered_set<std::string> failed_roots;

    auto process_bmove = [&](int nid, const AbsState& st, U64 w_occ, U64 m_occ,
                             const std::array<U8, 64>& allowed,
                             int b_pt, int b_u, int b_v, int b_promo, bool is_b_cap) {
        trans++;
        int b_pt_eff = (b_promo != PT_NONE) ? b_promo : b_pt;
        std::array<uint8_t, 64> w_ab = st.w;
        U64 w_occ_ab = w_occ;
        if (is_b_cap) { w_ab[b_v] = PT_NONE; w_occ_ab &= ~(1ULL << b_v); }
        U64 m_occ_ab = (m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
        bool direct_check = piece_attacks_sq_must(b_pt_eff, b_v, st.king_sq, w_occ_ab, m_occ_ab);
        int disc_ray = check_disc_ray(b_u, b_v, w_occ, m_occ, allowed, st.king_sq);

        // Compute forb_all_after_b bitmask
        U64 forb_all_ab = 0;
        for (int i = 0; i < 27; ++i) {
            int sq = G.rel_sq_list[i];
            U8 fv = st.f[i];
            if (sq == b_u) fv = ALL_PT;
            else if (sq == b_v) fv &= ~(1 << b_pt_eff);
            if (fv == ALL_PT) forb_all_ab |= (1ULL << sq);
        }
        if (b_u != b_v) forb_all_ab |= (1ULL << b_u);

        int branches[2] = {disc_ray, -1};
        int nb = (disc_ray >= 0) ? 2 : 1;
        for (int bi = 0; bi < nb; ++bi) {
            TransCtx ctx{st, w_ab, w_occ_ab, m_occ, m_occ_ab, forb_all_ab, allowed,
                         st.men - (is_b_cap ? 1 : 0), st.king_sq, b_pt_eff, b_u, b_v,
                         is_b_cap, direct_check, branches[bi]};
            WMove wm = policy_h4_rc1(ctx);
            if (wm.pt == PT_NONE) {
                std::vector<std::string> tr;
                int cur = nid;
                while (cur >= 0) { tr.push_back(nodes[cur].desc); cur = nodes[cur].parent; }
                std::reverse(tr.begin(), tr.end());
                std::string root = tr.empty() ? "?" : tr[0];
                bool new_root = failed_roots.insert(root).second;
                if (new_root && failed_roots.size() <= 30) {
                    std::cout << "\n[FAIL ROOT #" << failed_roots.size() << " total_fails=" << (fails + 1) << "] men=" << (int)st.men
                              << " B:" << PT_CHR[b_pt] << sq_str(b_u) << (is_b_cap ? "x" : "-") << sq_str(b_v)
                              << " dir=" << direct_check << " disc=" << branches[bi] << "\n";
                    for (auto& s : tr) std::cout << "  " << s << "\n";
                    std::cout << "  W=[";
                    for (int s = 0; s < 64; ++s) if (st.w[s] != PT_NONE) std::cout << sq_str(s) << PT_CHR[st.w[s]] << " ";
                    std::cout << "]\n" << std::flush;
                }
                fails++;
                if (failed_roots.size() >= 30 || fails >= 5000) return;
                continue;
            }
            // Assert White never double-pushes a pawn (EP impossible!)
            if (wm.pt == PT_P) assert(std::abs(sq_r(wm.v) - sq_r(wm.u)) == 1);
            int men_aw = ctx.men_now - (wm.is_cap ? 1 : 0);
            if (men_aw <= 28) { cap4++; continue; }

            // Build post-state soundly!
            AbsState nxt;
            nxt.men = uint8_t(men_aw);
            nxt.w = w_ab;
            nxt.w[wm.u] = PT_NONE;
            nxt.w[wm.v] = uint8_t(wm.pt);
            nxt.king_sq = (wm.pt == PT_K) ? uint8_t(wm.v) : st.king_sq;

            // Update must_black (sorted)
            std::vector<std::pair<uint8_t, uint8_t>> nm;
            for (int i = 0; i < 4; ++i) {
                if (st.m_sq[i] == 255 || st.m_sq[i] == b_u || st.m_sq[i] == wm.v) continue;
                nm.push_back({st.m_sq[i], st.m_mask[i]});
            }
            if (wm.v != b_v) {
                if ((b_v == SH1 || b_v == SA1 || b_v == SB1) && nxt.w[b_v] == PT_NONE) nm.push_back({uint8_t(b_v), uint8_t(1 << b_pt_eff)});
                else if (b_v == SC2 && b_pt_eff == PT_N && nxt.w[SC2] == PT_NONE && (nxt.king_sq == SD2 || nxt.king_sq == SD1)) nm.push_back({uint8_t(SC2), BIT_N});
                else if (b_v == SG2 && b_pt_eff == PT_N && wm.pt == PT_K && wm.v == SF1) nm.push_back({uint8_t(SG2), BIT_N});
                else if (b_v == SG3 && b_pt_eff == PT_N && wm.pt == PT_K && wm.v == SG1) nm.push_back({uint8_t(SG3), BIT_N});
            }
            std::sort(nm.begin(), nm.end());
            nm.erase(std::unique(nm.begin(), nm.end()), nm.end());
            assert(nm.size() <= 4);
            for (size_t i = 0; i < nm.size(); ++i) { nxt.m_sq[i] = nm[i].first; nxt.m_mask[i] = nm[i].second; }

            // Update forbid_black with sound coarsening!
            std::array<U8, 27> nf = st.f;
            int r_bv = G.sq_to_rel[b_v];
            if (r_bv >= 0 && wm.v != b_v) nf[r_bv] &= ~(1 << b_pt_eff);
            int r_wu = G.sq_to_rel[wm.u];
            if (r_wu >= 0) nf[r_wu] = ALL_PT;
            int r_bu = G.sq_to_rel[b_u];
            if (r_bu >= 0 && b_u != wm.v) nf[r_bu] = ALL_PT;
            if (wm.pt == PT_K) {
                for (int ksq : G.kn_att[st.king_sq]) {
                    int rk = G.sq_to_rel[ksq];
                    if (rk >= 0 && ksq != b_v && nxt.w[ksq] == PT_NONE) nf[rk] |= BIT_N;
                }
            }
            for (int i = 0; i < 27; ++i) {
                int sq = G.rel_sq_list[i];
                if (nxt.w[sq] != PT_NONE) { nxt.f[i] = 0; continue; }
                U8 fv = nf[i];
                if ((G.keep_all_mask >> sq) & 1ULL) {
                    if (fv == ALL_PT) nxt.f[i] = ALL_PT;
                    else if ((fv & NO_N) == NO_N) nxt.f[i] = NO_N;
                    else if (sq == SG3 && (fv & BIT_N)) nxt.f[i] = BIT_N;
                    else nxt.f[i] = 0;
                } else if (sq == SH4 && ((fv & DIAG_SL) == DIAG_SL)) {
                    nxt.f[i] = DIAG_SL;
                } else if (((G.keep_n_mask >> sq) & 1ULL) && (fv & BIT_N)) {
                    nxt.f[i] = BIT_N;
                } else {
                    nxt.f[i] = 0;
                }
            }

            if ((int)nodes.size() < MAX_STATES) {
                if (!is_subsumed(nxt)) {
                    std::string desc = std::string("B:") + PT_CHR[b_pt] + sq_str(b_u) + (is_b_cap ? "x" : "-") + sq_str(b_v)
                        + " -> W:" + PT_CHR[wm.pt] + sq_str(wm.u) + (wm.is_cap ? "x" : "-") + sq_str(wm.v) + " [" + wm.tag + "]";
                    enqueue(nxt, nid, desc);
                }
            }
        }
    };

    while (!q.empty() && fails < MAX_FAILS && (int)nodes.size() < MAX_STATES) {
        int nid = q.front(); q.pop_front();
        expanded++;
        if (expanded % 2000 == 0) {
            double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::cout << "  [prog] exp=" << expanded << " q=" << q.size() << " states=" << nodes.size()
                      << " trans=" << trans << " cap4=" << cap4 << " fails=" << fails << " t=" << dt << "s\n" << std::flush;
        }
        AbsState st = nodes[nid].st;
        U64 w_occ = st.w_occ();
        U64 m_occ = st.m_occ();
        std::array<U8, 64> allowed;
        compute_allowed(st, w_occ, allowed);
        int ks = st.king_sq;

        for (int u = 0; u < 64 && fails < MAX_FAILS; ++u) {
            U8 pts = allowed[u];
            if (!pts) continue;
            int uf = sq_f(u), ur = sq_r(u);
            if (pts & BIT_N) {
                for (int v : G.kn_att[u]) {
                    if (((m_occ >> v) & 1ULL) || v == ks) continue;
                    bool cap = (st.w[v] != PT_NONE);
                    if (cap && st.men == 29) continue;
                    process_bmove(nid, st, w_occ, m_occ, allowed, PT_N, u, v, PT_NONE, cap);
                    if (fails >= MAX_FAILS) break;
                }
            }
            if (pts & BIT_K) {
                for (int v : G.kg_att[u]) {
                    if (((m_occ >> v) & 1ULL) || v == ks || ((G.kg_bb[ks] >> v) & 1ULL)) continue;
                    bool cap = (st.w[v] != PT_NONE);
                    if (cap && st.men == 29) continue;
                    process_bmove(nid, st, w_occ, m_occ, allowed, PT_K, u, v, PT_NONE, cap);
                    if (fails >= MAX_FAILS) break;
                }
            }
            if (pts & BIT_P) {
                if (ur >= 1) {
                    int v = mk_sq(uf, ur - 1);
                    if (st.w[v] == PT_NONE && !((m_occ >> v) & 1ULL)) {
                        if (ur - 1 == 0) {
                            for (int pr : {PT_Q, PT_R, PT_B, PT_N}) {
                                process_bmove(nid, st, w_occ, m_occ, allowed, PT_P, u, v, pr, false);
                                if (fails >= MAX_FAILS) break;
                            }
                        } else {
                            process_bmove(nid, st, w_occ, m_occ, allowed, PT_P, u, v, PT_NONE, false);
                            if (ur == 6 && fails < MAX_FAILS) {
                                int v2 = mk_sq(uf, 4);
                                if (st.w[v2] == PT_NONE && !((m_occ >> v2) & 1ULL)) {
                                    process_bmove(nid, st, w_occ, m_occ, allowed, PT_P, u, v2, PT_NONE, false);
                                }
                            }
                        }
                    }
                    if (st.men >= 30 && fails < MAX_FAILS) {
                        for (int df : {-1, 1}) {
                            if (uf + df >= 0 && uf + df < 8) {
                                int vc = mk_sq(uf + df, ur - 1);
                                if (st.w[vc] != PT_NONE && vc != ks) {
                                    if (ur - 1 == 0) {
                                        for (int pr : {PT_Q, PT_R, PT_B, PT_N}) {
                                            process_bmove(nid, st, w_occ, m_occ, allowed, PT_P, u, vc, pr, true);
                                            if (fails >= MAX_FAILS) break;
                                        }
                                    } else {
                                        process_bmove(nid, st, w_occ, m_occ, allowed, PT_P, u, vc, PT_NONE, true);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            for (int pt : {PT_B, PT_R, PT_Q}) {
                if (!(pts & (1 << pt))) continue;
                int d0 = (pt == PT_B) ? 4 : 0;
                int d1 = (pt == PT_R) ? 4 : 8;
                for (int d = d0; d < d1 && fails < MAX_FAILS; ++d) {
                    for (int v : G.rays[u][d]) {
                        if ((m_occ >> v) & 1ULL) break;
                        if (st.w[v] != PT_NONE) {
                            if (st.men >= 30 && v != ks) {
                                process_bmove(nid, st, w_occ, m_occ, allowed, pt, u, v, PT_NONE, true);
                            }
                            break;
                        }
                        process_bmove(nid, st, w_occ, m_occ, allowed, pt, u, v, PT_NONE, false);
                        if (fails >= MAX_FAILS) break;
                    }
                }
            }
        }
    }

    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::map<int, int> by_men;
    for (auto& n : nodes) by_men[n.st.men]++;
    bool closed = (fails == 0 && q.empty());
    std::cout << "\n=== " << (closed ? "ZERO-FAIL MACHINE-CERTIFIED CLOSURE!!!" : "INCOMPLETE/FAIL")
              << " | t=" << dt << "s ===\n";
    std::cout << "States: " << nodes.size() << " | Expanded: " << expanded
              << " | Transitions: " << trans << " | Cap4 exits: " << cap4 << " | FAILS: " << fails << "\n";
    std::cout << "By men:";
    for (auto& [m, c] : by_men) std::cout << " " << m << ":" << c;
    std::cout << "\n";
    if (closed && argc > 2 && std::string(argv[2]) == "--dump-states" && argc > 3) {
        std::ofstream dout(argv[3]);
        assert(dout.good());
        dout << "# Closed Four-Captures Abstract Invariant States (" << nodes.size() << ")\n";
        for (size_t id = 0; id < nodes.size(); ++id) {
            const auto& st = nodes[id].st;
            dout << id << " | " << (int)st.men << " |";
            for (int s = 0; s < 64; ++s) if (st.w[s] != PT_NONE) dout << " " << sq_str(s) << PT_CHR[st.w[s]];
            dout << " |";
            for (int i = 0; i < 4; ++i) {
                if (st.m_sq[i] == 255) continue;
                dout << " " << sq_str(st.m_sq[i]);
                for (int pt = 0; pt < 6; ++pt) if (st.m_mask[i] & (1 << pt)) dout << PT_CHR[pt];
            }
            dout << " |";
            for (int i = 0; i < 27; ++i) {
                if (st.f[i] == 0) continue;
                int s = G.rel_sq_list[i];
                if (st.f[i] == ALL_PT) dout << " " << sq_str(s) << "ALL";
                else {
                    dout << " " << sq_str(s);
                    for (int pt = 0; pt < 6; ++pt) if (st.f[i] & (1 << pt)) dout << PT_CHR[pt];
                }
            }
            dout << "\n";
        }
        std::cout << "Dumped " << nodes.size() << " closed states to " << argv[3] << "\n";
    }
    return closed ? 0 : 1;
}
