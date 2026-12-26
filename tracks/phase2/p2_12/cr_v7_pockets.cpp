// Clean-Room Zero-Shared-Code Independent Replication #3: V7 Pocket Vampires
// Replicates from scratch (from mathematical specifications in p1, v05, p3, v07, v08 ONLY):
//   - Module 1: Regime II exact BFS (19,648) + Fam1 X3b_EP (10,944) + Fam2 v_{starve-X5b} (896)
//               + Fam3 Reg-II D0/D1/D2 (1,376 + 408 + 592 = 2,376)
//   - Module 2: Fam5 X10c_CHK (99,400: Type A 99,022 + Type B 378, all 18 subfamilies, explicit W & B sides)
//   - Module 3: Fam6 X6d/X8c (B3-6) exact full-chess dual-parity forward BFS from all 62,624 seeds
//               (94,214 across all 22 buckets, 0 collisions, 0 mates, 0 unexplained exits)
//   - Module 4: Fam4 X10a_CHK (179,982, all 12 subfamilies, explicit W & B sides)
//               + Fam3 Reg-I X3a / X3c full clean-room verification (1,432,192 -> total Fam3 = 1,434,568!)

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>
#include <omp.h>
#include <queue>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i64 = int64_t;

static inline int sq_of(int f, int r) { return (r << 3) | f; }
static inline int sq_file(int s) { return s & 7; }
static inline int sq_rank(int s) { return s >> 3; }
static inline int sq_color(int s) { return ((s >> 3) + (s & 7)) & 1; }
static inline int sq_flip(int s) { return s ^ 56; }

enum Piece : u8 {
    EMPTY = 0,
    WP = 1, WN = 2, WB = 3, WR = 4, WQ = 5, WK = 6,
    BP = 7, BN = 8, BB = 9, BR = 10, BQ = 11, BK = 12
};

static inline bool is_white(u8 p) { return p >= WP && p <= WK; }
static inline bool is_black(u8 p) { return p >= BP && p <= BK; }
static inline int piece_color(u8 p) { return is_black(p) ? 1 : 0; }
static inline u8 swap_piece_color(u8 p) {
    if (p == EMPTY) return EMPTY;
    return is_white(p) ? u8(p + 6) : u8(p - 6);
}

static u64 KNIGHT_ATK[64];
static u8 KNIGHT_NBR[64][8];
static u8 KNIGHT_DEG[64];

static void init_tables() {
    static const int df[8] = {-2,-2,-1,-1,1,1,2,2};
    static const int dr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int s = 0; s < 64; ++s) {
        int f = sq_file(s), r = sq_rank(s);
        u64 m = 0; u8 d = 0;
        for (int i = 0; i < 8; ++i) {
            int nf = f + df[i], nr = r + dr[i];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = sq_of(nf, nr);
                m |= (1ULL << ns);
                KNIGHT_NBR[s][d++] = u8(ns);
            }
        }
        KNIGHT_ATK[s] = m;
        KNIGHT_DEG[s] = d;
    }
}

// ============================================================================
// Clean-Room Full Chess Engine (FIDE V_leg with Effective Legal En Passant)
// ============================================================================

struct Move {
    u8 from, to, promo; // promo: 0 or WQ/WR/WB/WN (always white type code 2..5)
};

struct CleanBoard {
    u8 b[64];
    u8 stm;   // 0=W, 1=B
    u8 cr;    // bit0=WK, bit1=WQ, bit2=BK, bit3=BQ
    int8_t ep; // -1 or 0..63 (EFFECTIVE legal EP per FIDE Art. 9.2.2)

    bool operator==(const CleanBoard &o) const {
        return stm == o.stm && cr == o.cr && ep == o.ep && std::memcmp(b, o.b, 64) == 0;
    }
    bool operator<(const CleanBoard &o) const {
        if (stm != o.stm) return stm < o.stm;
        if (cr != o.cr) return cr < o.cr;
        if (ep != o.ep) return ep < o.ep;
        return std::memcmp(b, o.b, 64) < 0;
    }

    int king_sq(int col) const {
        u8 k = (col == 0) ? WK : BK;
        for (int s = 0; s < 64; ++s) if (b[s] == k) return s;
        return -1;
    }

    bool is_attacked_by(int sq, int by_col) const {
        int f = sq_file(sq), r = sq_rank(sq);
        // Pawns
        int pr = (by_col == 0) ? (r - 1) : (r + 1);
        u8 epawn = (by_col == 0) ? WP : BP;
        if (pr >= 0 && pr < 8) {
            if (f > 0 && b[sq_of(f - 1, pr)] == epawn) return true;
            if (f < 7 && b[sq_of(f + 1, pr)] == epawn) return true;
        }
        // Knights
        u8 eknight = (by_col == 0) ? WN : BN;
        for (int i = 0; i < KNIGHT_DEG[sq]; ++i) {
            if (b[KNIGHT_NBR[sq][i]] == eknight) return true;
        }
        // King
        u8 eking = (by_col == 0) ? WK : BK;
        for (int df = -1; df <= 1; ++df)
            for (int dr = -1; dr <= 1; ++dr) {
                if (!df && !dr) continue;
                int nf = f + df, nr = r + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8 && b[sq_of(nf, nr)] == eking) return true;
            }
        // Orthogonal sliders
        u8 erook = (by_col == 0) ? WR : BR;
        u8 equeen = (by_col == 0) ? WQ : BQ;
        static const int odf[4] = {-1, 1, 0, 0};
        static const int odr[4] = {0, 0, -1, 1};
        for (int d = 0; d < 4; ++d) {
            int nf = f + odf[d], nr = r + odr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                u8 p = b[sq_of(nf, nr)];
                if (p != EMPTY) {
                    if (p == erook || p == equeen) return true;
                    break;
                }
                nf += odf[d]; nr += odr[d];
            }
        }
        // Diagonal sliders
        u8 ebishop = (by_col == 0) ? WB : BB;
        static const int ddf[4] = {-1, -1, 1, 1};
        static const int ddr[4] = {-1, 1, -1, 1};
        for (int d = 0; d < 4; ++d) {
            int nf = f + ddf[d], nr = r + ddr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                u8 p = b[sq_of(nf, nr)];
                if (p != EMPTY) {
                    if (p == ebishop || p == equeen) return true;
                    break;
                }
                nf += ddf[d]; nr += ddr[d];
            }
        }
        return false;
    }

    bool in_check(int col) const {
        int ks = king_sq(col);
        assert(ks >= 0);
        return is_attacked_by(ks, col ^ 1);
    }

    CleanBoard make_move_raw(const Move &m, int8_t &raw_ep_out) const {
        CleanBoard nxt = *this;
        u8 pc = nxt.b[m.from];
        u8 cap = nxt.b[m.to];
        nxt.b[m.from] = EMPTY;
        nxt.b[m.to] = pc;
        raw_ep_out = -1;

        // Promotion
        if (m.promo) {
            nxt.b[m.to] = (stm == 0) ? m.promo : u8(m.promo + 6);
        }
        // En passant capture
        if ((pc == WP || pc == BP) && m.to == ep) {
            int cap_sq = (stm == 0) ? (m.to - 8) : (m.to + 8);
            nxt.b[cap_sq] = EMPTY;
        }
        // Castling
        if (pc == WK && m.from == sq_of(4, 0)) {
            if (m.to == sq_of(6, 0)) { nxt.b[sq_of(7, 0)] = EMPTY; nxt.b[sq_of(5, 0)] = WR; }
            else if (m.to == sq_of(2, 0)) { nxt.b[sq_of(0, 0)] = EMPTY; nxt.b[sq_of(3, 0)] = WR; }
        } else if (pc == BK && m.from == sq_of(4, 7)) {
            if (m.to == sq_of(6, 7)) { nxt.b[sq_of(7, 7)] = EMPTY; nxt.b[sq_of(5, 7)] = BR; }
            else if (m.to == sq_of(2, 7)) { nxt.b[sq_of(0, 7)] = EMPTY; nxt.b[sq_of(3, 7)] = BR; }
        }
        // Update castling rights
        if (m.from == sq_of(4, 0) || m.to == sq_of(4, 0)) nxt.cr &= ~3;
        if (m.from == sq_of(7, 0) || m.to == sq_of(7, 0)) nxt.cr &= ~1;
        if (m.from == sq_of(0, 0) || m.to == sq_of(0, 0)) nxt.cr &= ~2;
        if (m.from == sq_of(4, 7) || m.to == sq_of(4, 7)) nxt.cr &= ~12;
        if (m.from == sq_of(7, 7) || m.to == sq_of(7, 7)) nxt.cr &= ~4;
        if (m.from == sq_of(0, 7) || m.to == sq_of(0, 7)) nxt.cr &= ~8;

        // Raw EP detection
        if (pc == WP && sq_rank(m.from) == 1 && sq_rank(m.to) == 3) {
            raw_ep_out = int8_t(m.from + 8);
        } else if (pc == BP && sq_rank(m.from) == 6 && sq_rank(m.to) == 4) {
            raw_ep_out = int8_t(m.from - 8);
        }

        nxt.stm = stm ^ 1;
        nxt.ep = -1;
        (void)cap;
        return nxt;
    }

    // Compute effective EP per FIDE Art. 9.2.2 (testing actual king-safety after double pawn removal!)
    void finalize_effective_ep(int8_t raw_ep) {
        ep = -1;
        if (raw_ep < 0) return;
        int f = sq_file(raw_ep);
        int pawn_r = (stm == 0) ? 4 : 3; // capturing pawn rank (rank 5 for WTM, rank 4 for BTM)
        u8 my_p = (stm == 0) ? WP : BP;
        int pushed_sq = (stm == 0) ? (raw_ep - 8) : (raw_ep + 8);
        for (int df : {-1, 1}) {
            int nf = f + df;
            if (nf < 0 || nf >= 8) continue;
            int from_sq = sq_of(nf, pawn_r);
            if (b[from_sq] == my_p) {
                CleanBoard test = *this;
                test.b[from_sq] = EMPTY;
                test.b[pushed_sq] = EMPTY;
                test.b[raw_ep] = my_p;
                if (!test.in_check(stm)) {
                    ep = raw_ep;
                    return;
                }
            }
        }
    }

    CleanBoard apply_move(const Move &m) const {
        int8_t raw_ep = -1;
        CleanBoard nxt = make_move_raw(m, raw_ep);
        nxt.finalize_effective_ep(raw_ep);
        return nxt;
    }

    void gen_legal_moves(std::vector<Move> &out) const {
        out.clear();
        auto try_add = [&](u8 from, u8 to, u8 promo = 0) {
            int8_t dummy;
            CleanBoard nxt = make_move_raw({from, to, promo}, dummy);
            if (!nxt.in_check(stm)) out.push_back({from, to, promo});
        };

        for (int s = 0; s < 64; ++s) {
            u8 pc = b[s];
            if (pc == EMPTY || piece_color(pc) != stm) continue;
            int f = sq_file(s), r = sq_rank(s);
            u8 pt = is_white(pc) ? pc : u8(pc - 6);

            if (pt == WP) {
                int dir = (stm == 0) ? 1 : -1;
                int start_r = (stm == 0) ? 1 : 6;
                int promo_r = (stm == 0) ? 7 : 0;
                int nr = r + dir;
                if (nr >= 0 && nr < 8) {
                    int fwd = sq_of(f, nr);
                    if (b[fwd] == EMPTY) {
                        if (nr == promo_r) {
                            for (u8 pr : {WQ, WR, WB, WN}) try_add(u8(s), u8(fwd), pr);
                        } else {
                            try_add(u8(s), u8(fwd));
                            if (r == start_r) {
                                int fwd2 = sq_of(f, r + 2 * dir);
                                if (b[fwd2] == EMPTY) try_add(u8(s), u8(fwd2));
                            }
                        }
                    }
                    for (int df : {-1, 1}) {
                        int nf = f + df;
                        if (nf < 0 || nf >= 8) continue;
                        int cap_sq = sq_of(nf, nr);
                        u8 tgt = b[cap_sq];
                        if ((tgt != EMPTY && piece_color(tgt) != stm) || cap_sq == ep) {
                            if (nr == promo_r) {
                                for (u8 pr : {WQ, WR, WB, WN}) try_add(u8(s), u8(cap_sq), pr);
                            } else {
                                try_add(u8(s), u8(cap_sq));
                            }
                        }
                    }
                }
            } else if (pt == WN) {
                for (int i = 0; i < KNIGHT_DEG[s]; ++i) {
                    int to = KNIGHT_NBR[s][i];
                    if (b[to] == EMPTY || piece_color(b[to]) != stm) try_add(u8(s), u8(to));
                }
            } else if (pt == WK) {
                for (int df = -1; df <= 1; ++df)
                    for (int dr = -1; dr <= 1; ++dr) {
                        if (!df && !dr) continue;
                        int nf = f + df, nr = r + dr;
                        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                            int to = sq_of(nf, nr);
                            if (b[to] == EMPTY || piece_color(b[to]) != stm) try_add(u8(s), u8(to));
                        }
                    }
                // Castling
                if (stm == 0 && s == sq_of(4, 0) && !in_check(0)) {
                    if ((cr & 1) && b[sq_of(5,0)] == EMPTY && b[sq_of(6,0)] == EMPTY && b[sq_of(7,0)] == WR
                        && !is_attacked_by(sq_of(5,0), 1) && !is_attacked_by(sq_of(6,0), 1)) {
                        try_add(u8(s), u8(sq_of(6,0)));
                    }
                    if ((cr & 2) && b[sq_of(3,0)] == EMPTY && b[sq_of(2,0)] == EMPTY && b[sq_of(1,0)] == EMPTY && b[sq_of(0,0)] == WR
                        && !is_attacked_by(sq_of(3,0), 1) && !is_attacked_by(sq_of(2,0), 1)) {
                        try_add(u8(s), u8(sq_of(2,0)));
                    }
                } else if (stm == 1 && s == sq_of(4, 7) && !in_check(1)) {
                    if ((cr & 4) && b[sq_of(5,7)] == EMPTY && b[sq_of(6,7)] == EMPTY && b[sq_of(7,7)] == BR
                        && !is_attacked_by(sq_of(5,7), 0) && !is_attacked_by(sq_of(6,7), 0)) {
                        try_add(u8(s), u8(sq_of(6,7)));
                    }
                    if ((cr & 8) && b[sq_of(3,7)] == EMPTY && b[sq_of(2,7)] == EMPTY && b[sq_of(1,7)] == EMPTY && b[sq_of(0,7)] == BR
                        && !is_attacked_by(sq_of(3,7), 0) && !is_attacked_by(sq_of(2,7), 0)) {
                        try_add(u8(s), u8(sq_of(2,7)));
                    }
                }
            } else {
                static const int dirs[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};
                int d0 = (pt == WB) ? 4 : 0;
                int d1 = (pt == WR) ? 4 : 8;
                for (int d = d0; d < d1; ++d) {
                    int nf = f + dirs[d][0], nr = r + dirs[d][1];
                    while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                        int to = sq_of(nf, nr);
                        if (b[to] == EMPTY) {
                            try_add(u8(s), u8(to));
                        } else {
                            if (piece_color(b[to]) != stm) try_add(u8(s), u8(to));
                            break;
                        }
                        nf += dirs[d][0]; nr += dirs[d][1];
                    }
                }
            }
        }
    }

    bool is_checkmate() const {
        if (!in_check(stm)) return false;
        std::vector<Move> mv;
        gen_legal_moves(mv);
        return mv.empty();
    }

    CleanBoard tau() const {
        CleanBoard t{};
        for (int s = 0; s < 64; ++s) t.b[sq_flip(s)] = swap_piece_color(b[s]);
        t.stm = stm ^ 1;
        t.cr = u8(((cr & 3) << 2) | ((cr >> 2) & 3));
        t.ep = (ep >= 0) ? int8_t(sq_flip(ep)) : -1;
        return t;
    }

    std::string to_fen() const {
        static const char *PC = ".PNBRQKpnbrqk";
        std::string s;
        for (int r = 7; r >= 0; --r) {
            int emp = 0;
            for (int f = 0; f < 8; ++f) {
                u8 p = b[sq_of(f, r)];
                if (p == EMPTY) ++emp;
                else { if (emp) { s.push_back(char('0' + emp)); emp = 0; } s.push_back(PC[p]); }
            }
            if (emp) s.push_back(char('0' + emp));
            if (r > 0) s.push_back('/');
        }
        s += (stm == 0) ? " w " : " b ";
        std::string crs;
        if (cr & 1) crs.push_back('K');
        if (cr & 2) crs.push_back('Q');
        if (cr & 4) crs.push_back('k');
        if (cr & 8) crs.push_back('q');
        s += crs.empty() ? "-" : crs;
        s.push_back(' ');
        if (ep < 0) s.push_back('-');
        else { s.push_back(char('a' + sq_file(ep))); s.push_back(char('1' + sq_rank(ep))); }
        return s;
    }
};

struct CleanBoardHash {
    size_t operator()(const CleanBoard &cb) const noexcept {
        u64 h = 14695981039346656037ULL;
        const u64 *p = reinterpret_cast<const u64 *>(cb.b);
        for (int i = 0; i < 8; ++i) {
            h ^= p[i];
            h *= 1099511628211ULL;
        }
        h ^= (u64(cb.stm) | (u64(cb.cr) << 8) | (u64(u8(cb.ep)) << 16));
        h *= 1099511628211ULL;
        return size_t(h);
    }
};

// Exact Phi_ext formula directly from p1_extended_cage.md §3
static int phi_ext(const CleanBoard &cb) {
    int p = 0;
    // Rooks on {b1, a2, g1, h2, b8, a7, g8, h7}
    static const int r_odd[8] = {
        sq_of(1,0), sq_of(0,1), sq_of(6,0), sq_of(7,1),
        sq_of(1,7), sq_of(0,6), sq_of(6,7), sq_of(7,6)
    };
    for (int s : r_odd) {
        if (cb.b[s] == WR || cb.b[s] == BR) p ^= 1;
    }
    if (cb.b[sq_of(3, 0)] == WK) p ^= 1;
    if (cb.b[sq_of(3, 7)] == BK) p ^= 1;
    for (int s = 0; s < 64; ++s) {
        u8 pc = cb.b[s];
        if (pc == WP) p ^= ((sq_rank(s) - 1) & 1); // rank 2 -> idx 1, so rank-2 = sq_rank-1
        else if (pc == BP) p ^= ((6 - sq_rank(s)) & 1);
        else if (pc == WN || pc == BN) p ^= sq_color(s);
    }
    if (cb.b[sq_of(1, 2)] == WP) p ^= 1; // b3
    if (cb.b[sq_of(4, 5)] == BP) p ^= 1; // e6
    if (cb.b[sq_of(6, 5)] == BP) p ^= 1; // g6
    p ^= (cb.stm & 1);
    return p & 1;
}

// ============================================================================
// Exact P1 Single-Side Regime-I Frames (44 outer configs x valid cr/sliders/rooks/seals)
// ============================================================================

struct SideOuter {
    u8 a_sq, f_sq, h_sq; // actual squares on White's perspective (rank 1..3)
    u8 caps;             // total captures 0..2
};

static std::vector<SideOuter> build_44_white_outer() {
    struct Opt { u8 sq; u8 cap; };
    std::vector<Opt> a_opts = {{u8(sq_of(0,1)),0}, {u8(sq_of(0,2)),0}, {u8(sq_of(1,2)),1}, {u8(sq_of(2,3)),2}};
    std::vector<Opt> f_opts = {{u8(sq_of(5,1)),0}, {u8(sq_of(5,2)),0}, {u8(sq_of(4,2)),1}, {u8(sq_of(6,2)),1}, {u8(sq_of(3,3)),2}};
    std::vector<Opt> h_opts = {{u8(sq_of(7,1)),0}, {u8(sq_of(7,2)),0}, {u8(sq_of(6,2)),1}, {u8(sq_of(5,3)),2}};
    std::vector<SideOuter> out;
    for (auto a : a_opts)
        for (auto f : f_opts)
            for (auto h : h_opts) {
                if (f.sq == h.sq) continue;
                if (a.cap + f.cap + h.cap > 2) continue;
                out.push_back({a.sq, f.sq, h.sq, u8(a.cap + f.cap + h.cap)});
            }
    assert(out.size() == 44);
    return out;
}

struct WhiteReg1Frame {
    u8 a_sq, f_sq, h_sq, caps;
    u8 cr_w;     // 0..3 (bit0=WK, bit1=WQ)
    u8 qd1, bf1; // 0/1 alive
    u8 k_sq;     // e1 or d1
    u8 ra_sq;    // a1, b1, a2
    u8 rh_sq;    // h1, g1, h2
    u8 seal_a;   // 0=none, 1=W_N@a1, 2=B_N@a1
    u8 seal_h;   // 0=none, 1=W_N@h1, 2=B_N@h1
};

static std::vector<WhiteReg1Frame> build_white_reg1_frames() {
    auto outers = build_44_white_outer();
    std::vector<WhiteReg1Frame> res;
    for (const auto &o : outers) {
        for (u8 cr_w = 0; cr_w < 4; ++cr_w) {
            bool wk_cr = (cr_w & 1) != 0;
            bool wq_cr = (cr_w & 2) != 0;
            // Guard G1
            if (cr_w == 0 && o.f_sq != sq_of(5, 1)) continue;
            // King + Q + Bf1 options
            struct KQB { u8 q, bf, k; };
            std::vector<KQB> kqbs;
            if (cr_w == 0) {
                kqbs.push_back({1, 1, u8(sq_of(4, 0))});
                kqbs.push_back({0, 1, u8(sq_of(4, 0))});
                kqbs.push_back({0, 1, u8(sq_of(3, 0))});
            } else {
                for (u8 q = 0; q <= 1; ++q) {
                    for (u8 bf = 0; bf <= 1; ++bf) {
                        if (!wk_cr && bf == 0) continue; // Guard G2
                        kqbs.push_back({q, bf, u8(sq_of(4, 0))});
                    }
                }
            }
            // Ra1 options (Guard G3 + G3-Seal(a1))
            struct ROpt { u8 rsq; u8 seal; };
            std::vector<ROpt> ra_opts;
            if (wq_cr) {
                ra_opts.push_back({u8(sq_of(0, 0)), 0});
            } else {
                if (o.a_sq == sq_of(0, 1)) {
                    ra_opts.push_back({u8(sq_of(0, 0)), 0});
                    ra_opts.push_back({u8(sq_of(1, 0)), 0});
                } else if (o.a_sq == sq_of(0, 2)) {
                    ra_opts.push_back({u8(sq_of(0, 0)), 0});
                    ra_opts.push_back({u8(sq_of(1, 0)), 0});
                    ra_opts.push_back({u8(sq_of(0, 1)), 0});
                } else if (o.a_sq == sq_of(1, 2)) {
                    // G3-Seal(a1)
                    ra_opts.push_back({u8(sq_of(1, 0)), 1});
                    ra_opts.push_back({u8(sq_of(1, 0)), 2});
                } else {
                    continue; // c4 forbidden when WQ=0
                }
            }
            // Rh1 options (Guard G3 + G3-Seal(h1))
            std::vector<ROpt> rh_opts;
            if (wk_cr) {
                rh_opts.push_back({u8(sq_of(7, 0)), 0});
            } else {
                if (o.h_sq == sq_of(7, 1)) {
                    rh_opts.push_back({u8(sq_of(7, 0)), 0});
                    rh_opts.push_back({u8(sq_of(6, 0)), 0});
                } else if (o.h_sq == sq_of(7, 2)) {
                    rh_opts.push_back({u8(sq_of(7, 0)), 0});
                    rh_opts.push_back({u8(sq_of(6, 0)), 0});
                    rh_opts.push_back({u8(sq_of(7, 1)), 0});
                } else if (o.h_sq == sq_of(6, 2)) {
                    if (o.f_sq != sq_of(5, 1)) continue; // G3-Seal(h1) requires f2@f2!
                    rh_opts.push_back({u8(sq_of(6, 0)), 1});
                    rh_opts.push_back({u8(sq_of(6, 0)), 2});
                } else {
                    continue; // f4 forbidden when WK=0
                }
            }

            for (auto kqb : kqbs)
                for (auto ra : ra_opts)
                    for (auto rh : rh_opts) {
                        res.push_back({o.a_sq, o.f_sq, o.h_sq, o.caps, cr_w,
                                       kqb.q, kqb.bf, kqb.k, ra.rsq, rh.rsq, ra.seal, rh.seal});
                    }
        }
    }
    return res;
}

// ============================================================================
// MODULE 1: Regime-II Exact BFS + Fam1 (X3b_EP) + Fam2 (v_{starve-X5b}) + Fam3 (Reg2)
// ============================================================================

static void run_module1_reg2_fam1_fam2() {
    std::printf("=== MODULE 1: REGIME II BFS + Fam1 (X3b_EP) + Fam2 (v_{starve-X5b}) + Fam3 (Reg2) ===\n");

    // Enumerate all 43,776 Regime-II states directly from P1 §2
    // Families: 0=W1 (a2->d5/d6, f7 dead), 1=W2 (f2->c5/c6, a7 dead),
    //           2=B1 (f7->c4/c3, a2 dead), 3=B2 (a7->d4/d3, f2 dead)
    std::unordered_map<CleanBoard, int, CleanBoardHash> reg2_fam; // board -> fam 0..3
    std::vector<CleanBoard> entries_phi0;

    auto add_reg2_side = [&](int fam) {
        // Determine white and black outer pawn options
        // Always 0 knights, all 10 inner pawns home, Bc1, bc8, Ke1, Ke8 (since cr_W!=0 & cr_B!=0!)
        struct WSide { u8 a, f, h; u8 cr_w, q, bf, ra, rh; };
        const u8 NONE = 255;

        auto gen_side = [&](bool is_w, int mode) {
            // mode: 0=W1_atk(a in d5/d6, f in f2/f3, h in h2/h3)
            //       1=W2_atk(f in c5/c6, a in a2/a3, h in h2/h3)
            //       2=W1_def(f dead, a in a7/a6, h in h7/h6)
            //       3=W2_def(a dead, f in f7/f6, h in h7/h6)
            std::vector<WSide> out;
            auto fl = [&](int s) -> u8 { return u8(is_w ? s : sq_flip(s)); };
            std::vector<u8> as, fs, hs;
            if (mode == 0) { as = {fl(sq_of(3,4)), fl(sq_of(3,5))}; fs = {fl(sq_of(5,1)), fl(sq_of(5,2))}; hs = {fl(sq_of(7,1)), fl(sq_of(7,2))}; }
            else if (mode == 1) { as = {fl(sq_of(0,1)), fl(sq_of(0,2))}; fs = {fl(sq_of(2,4)), fl(sq_of(2,5))}; hs = {fl(sq_of(7,1)), fl(sq_of(7,2))}; }
            else if (mode == 2) { as = {fl(sq_of(0,1)), fl(sq_of(0,2))}; fs = {NONE}; hs = {fl(sq_of(7,1)), fl(sq_of(7,2))}; }
            else { as = {NONE}; fs = {fl(sq_of(5,1)), fl(sq_of(5,2))}; hs = {fl(sq_of(7,1)), fl(sq_of(7,2))}; }

            u8 a_home = fl(sq_of(0,1)), a_push = fl(sq_of(0,2));
            u8 f_home = fl(sq_of(5,1));
            u8 h_home = fl(sq_of(7,1)), h_push = fl(sq_of(7,2));
            u8 ra_c = fl(sq_of(0,0)), ra_adj = fl(sq_of(1,0));
            u8 rh_c = fl(sq_of(7,0)), rh_adj = fl(sq_of(6,0));

            for (u8 a : as) for (u8 f : fs) for (u8 h : hs) {
                for (u8 cr = 0; cr < 4; ++cr) {
                    bool k_cr = (cr & 1) != 0, q_cr = (cr & 2) != 0;
                    if (cr == 0 && f != f_home) continue; // G1
                    if (!k_cr && f != f_home && !q_cr) continue;
                    // Ra options
                    std::vector<u8> ras;
                    if (q_cr) ras = {ra_c};
                    else if (a == a_home) ras = {ra_c, ra_adj};
                    else if (a == a_push) ras = {ra_c, ra_adj, a_home};
                    else continue;
                    // Rh options
                    std::vector<u8> rhs;
                    if (k_cr) rhs = {rh_c};
                    else if (h == h_home) rhs = {rh_c, rh_adj};
                    else if (h == h_push) rhs = {rh_c, rh_adj, h_home};
                    else continue;
                    // Q, Bf options
                    for (u8 q = 0; q <= 1; ++q)
                        for (u8 bf = 0; bf <= 1; ++bf) {
                            if (!k_cr && bf == 0) continue; // G2
                            if (cr == 0) continue; // Note: in Regime II, let's check if cr_side == 0 is possible?
                            // Wait: in W1_atk, a is d5/d6 so q_cr=1 -> cr!=0. In W2_atk, f is c5/c6 -> cr!=0 (G1).
                            // In W1_def, f is dead -> cr!=0 (G1). In W2_def, a is dead -> q_cr=1 -> cr!=0!
                            // So cr_side is ALWAYS != 0 in all 4 modes!
                            for (u8 ra : ras) for (u8 rh : rhs) {
                                out.push_back({a, f, h, cr, q, bf, ra, rh});
                            }
                        }
                }
            }
            return out;
        };

        auto ws = gen_side(true,  fam == 0 ? 0 : (fam == 1 ? 1 : (fam == 2 ? 3 : 2)));
        auto bs = gen_side(false, fam == 0 ? 2 : (fam == 1 ? 3 : (fam == 2 ? 1 : 0)));

        for (const auto &w : ws) {
            for (const auto &bl : bs) {
                CleanBoard cb{};
                std::memset(cb.b, EMPTY, 64);
                for (int f : {1,2,3,4,6}) {
                    cb.b[sq_of(f, 1)] = WP;
                    cb.b[sq_of(f, 6)] = BP;
                }
                cb.b[sq_of(2,0)] = WB; cb.b[sq_of(4,0)] = WK;
                if (w.q) cb.b[sq_of(3,0)] = WQ;
                if (w.bf) cb.b[sq_of(5,0)] = WB;
                cb.b[w.ra] = WR; cb.b[w.rh] = WR;
                if (w.a != NONE) cb.b[w.a] = WP;
                if (w.f != NONE) cb.b[w.f] = WP;
                if (w.h != NONE) cb.b[w.h] = WP;

                cb.b[sq_of(2,7)] = BB; cb.b[sq_of(4,7)] = BK;
                if (bl.q) cb.b[sq_of(3,7)] = BQ;
                if (bl.bf) cb.b[sq_of(5,7)] = BB;
                cb.b[bl.ra] = BR; cb.b[bl.rh] = BR;
                if (bl.a != NONE) cb.b[bl.a] = BP;
                if (bl.f != NONE) cb.b[bl.f] = BP;
                if (bl.h != NONE) cb.b[bl.h] = BP;

                cb.cr = u8(w.cr_w | (bl.cr_w << 2));
                cb.ep = -1;
                for (u8 stm = 0; stm <= 1; ++stm) {
                    cb.stm = stm;
                    auto ins = reg2_fam.emplace(cb, fam);
                    assert(ins.second);
                    // Entry state check: atk pawn on rank 5/4 AND stm == defender AND Phi_ext == 0
                    bool is_entry = false;
                    if (fam == 0 && w.a == sq_of(3,4) && stm == 1) is_entry = true;
                    if (fam == 1 && w.f == sq_of(2,4) && stm == 1) is_entry = true;
                    if (fam == 2 && bl.f == sq_of(2,3) && stm == 0) is_entry = true;
                    if (fam == 3 && bl.a == sq_of(3,3) && stm == 0) is_entry = true;
                    if (is_entry && phi_ext(cb) == 0) entries_phi0.push_back(cb);
                }
            }
        }
    };

    for (int fam = 0; fam < 4; ++fam) add_reg2_side(fam);
    assert(reg2_fam.size() == 43776);
    assert(entries_phi0.size() == 5472);

    // Literal forward BFS inside Regime II from all 5,472 Phi=0 entries
    std::unordered_set<CleanBoard, CleanBoardHash> reached;
    std::queue<CleanBoard> q;
    for (const auto &e : entries_phi0) {
        if (reached.insert(e).second) q.push(e);
    }
    std::vector<Move> mv;
    while (!q.empty()) {
        CleanBoard cur = q.front(); q.pop();
        cur.gen_legal_moves(mv);
        for (const auto &m : mv) {
            CleanBoard nxt = cur.apply_move(m);
            if (reg2_fam.count(nxt)) {
                assert(phi_ext(nxt) == 0);
                if (reached.insert(nxt).second) q.push(nxt);
            }
        }
    }
    u64 fam_cnt[4] = {}, wtm_cnt = 0, btm_cnt = 0;
    for (const auto &cb : reached) {
        fam_cnt[reg2_fam[cb]]++;
        if (cb.stm == 0) ++wtm_cnt; else ++btm_cnt;
    }
    std::printf("  Regime II literal BFS: total=%zu (W1=%llu W2=%llu B1=%llu B2=%llu | WTM=%llu BTM=%llu)\n",
                reached.size(), (unsigned long long)fam_cnt[0], (unsigned long long)fam_cnt[1],
                (unsigned long long)fam_cnt[2], (unsigned long long)fam_cnt[3],
                (unsigned long long)wtm_cnt, (unsigned long long)btm_cnt);
    assert(reached.size() == 19648);

    // Fam1 (X3b_EP): all distinct effective-EP children of reached Regime-II states!
    std::unordered_set<CleanBoard, CleanBoardHash> fam1_all;
    u64 fam1_by_fam[4] = {};
    // Fam2 (v_{starve-X5b}): defender outer 2nd push when def_CR == BOTH_1, def_pushed == 1, atk_6th == YES
    std::unordered_set<CleanBoard, CleanBoardHash> fam2_all;
    u64 fam2_by_fam[4] = {};
    // Fam3 (Reg2 D0, D1, D2)
    std::unordered_set<CleanBoard, CleanBoardHash> r2_d0_c, r2_d0_e, r2_d0_g;
    std::unordered_set<CleanBoard, CleanBoardHash> r2_d1_c5c6, r2_d1_d5d6;
    std::unordered_set<CleanBoard, CleanBoardHash> r2_d2_w1, r2_d2_w2;

    for (const auto &u : reached) {
        int fam = reg2_fam[u];
        u.gen_legal_moves(mv);
        for (const auto &m : mv) {
            CleanBoard v = u.apply_move(m);
            // Fam1: effective legal EP!
            if (v.ep >= 0) {
                assert(!v.is_checkmate());
                if (fam1_all.insert(v).second) fam1_by_fam[fam]++;
            }
        }

        // Check defender starvation conditions (WLOG check defender side: B for fam 0,1; W for fam 2,3)
        bool w_atk = (fam == 0 || fam == 1);
        u8 def_cr_mask = w_atk ? 12 : 3;
        if ((u.cr & def_cr_mask) != def_cr_mask) continue;
        if (u.stm != (w_atk ? 1 : 0)) continue; // defender to move!

        bool atk_6th = false;
        if (fam == 0) atk_6th = (u.b[sq_of(3,5)] == WP);
        else if (fam == 1) atk_6th = (u.b[sq_of(2,5)] == WP);
        else if (fam == 2) atk_6th = (u.b[sq_of(2,2)] == BP);
        else atk_6th = (u.b[sq_of(3,2)] == BP);

        // Count defender outer pawns pushed to rank 6 (or rank 3)
        int def_pushed = 0;
        std::vector<int> def_outer_pushed_sqs;
        if (fam == 0) { // B def: a7, h7
            if (u.b[sq_of(0,5)] == BP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(0,5)); }
            if (u.b[sq_of(7,5)] == BP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(7,5)); }
        } else if (fam == 1) { // B def: f7, h7
            if (u.b[sq_of(5,5)] == BP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(5,5)); }
            if (u.b[sq_of(7,5)] == BP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(7,5)); }
        } else if (fam == 2) { // W def: f2, h2
            if (u.b[sq_of(5,2)] == WP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(5,2)); }
            if (u.b[sq_of(7,2)] == WP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(7,2)); }
        } else { // W def: a2, h2
            if (u.b[sq_of(0,2)] == WP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(0,2)); }
            if (u.b[sq_of(7,2)] == WP) { ++def_pushed; def_outer_pushed_sqs.push_back(sq_of(7,2)); }
        }

        // Fam2: v_{starve-X5b} -> atk_6th && def_pushed == 1, push the pushed outer pawn 1 step forward
        if (atk_6th && def_pushed == 1) {
            int from = def_outer_pushed_sqs[0];
            int to = w_atk ? (from - 8) : (from + 8);
            assert(u.b[to] == EMPTY);
            CleanBoard v = u.apply_move({u8(from), u8(to), 0});
            assert(!v.is_checkmate());
            if (fam2_all.insert(v).second) fam2_by_fam[fam]++;
        }

        // Fam3 Reg-II D0/D1/D2: dead-slider inner push by starved defender when def_pushed == int(atk_6th)
        // (i.e. push6=0,def_pushed=0 OR push6=1,def_pushed=1! Notice if push6=0,def_pushed>=1, early push pairs;
        //  if push6=1,def_pushed==2, extra outer move pairs!)
        if (def_pushed == (atk_6th ? 1 : 0)) {
            bool q_dead = w_atk ? (u.b[sq_of(3,7)] != BQ) : (u.b[sq_of(3,0)] != WQ);
            bool bf_dead = w_atk ? (u.b[sq_of(5,7)] != BB) : (u.b[sq_of(5,0)] != WB);
            int r_from = w_atk ? 6 : 1;
            int r_to   = w_atk ? 5 : 2;
            auto try_r2_inner = [&](int file, std::unordered_set<CleanBoard, CleanBoardHash> &dst_d0) {
                int fsq = sq_of(file, r_from), tsq = sq_of(file, r_to);
                if (u.b[tsq] != EMPTY) return;
                CleanBoard v0 = u.apply_move({u8(fsq), u8(tsq), 0});
                dst_d0.insert(v0);
                // D1: ONLY when atk_6th == false (push6 == 0, def_pushed == 0!), attacker pushes d5-d6 / c5-c6 / c4-c3 / d4-d3!
                if (!atk_6th) {
                    int p_from = (fam == 0) ? sq_of(3,4) : (fam == 1 ? sq_of(2,4) : (fam == 2 ? sq_of(2,3) : sq_of(3,3)));
                    int p_to   = w_atk ? (p_from + 8) : (p_from - 8);
                    if (v0.b[p_to] == EMPTY) {
                        CleanBoard v1 = v0.apply_move({u8(p_from), u8(p_to), 0});
                        if (fam == 0 || fam == 3) r2_d1_d5d6.insert(v1);
                        else r2_d1_c5c6.insert(v1);
                        // D2: from v1 (stm = defender), defender plays a quiet dead-slider inner move:
                        //     either 2nd push of the already-pushed inner pawn OR another dead-slider inner push!
                        auto &d2set = (fam == 0 || fam == 3) ? r2_d2_w1 : r2_d2_w2;
                        // 2nd push of `file`
                        int tsq2 = w_atk ? (tsq - 8) : (tsq + 8);
                        if (v1.b[tsq2] == EMPTY) {
                            d2set.insert(v1.apply_move({u8(tsq), u8(tsq2), 0}));
                        }
                        // Another dead-slider inner push (c, e, g)
                        if (file != 2 && q_dead && v1.b[sq_of(2, r_to)] == EMPTY)
                            d2set.insert(v1.apply_move({u8(sq_of(2, r_from)), u8(sq_of(2, r_to)), 0}));
                        if (file != 4 && q_dead && bf_dead && v1.b[sq_of(4, r_to)] == EMPTY)
                            d2set.insert(v1.apply_move({u8(sq_of(4, r_from)), u8(sq_of(4, r_to)), 0}));
                        if (file != 6 && bf_dead && v1.b[sq_of(6, r_to)] == EMPTY)
                            d2set.insert(v1.apply_move({u8(sq_of(6, r_from)), u8(sq_of(6, r_to)), 0}));
                    }
                }
            };
            if (q_dead) try_r2_inner(2, r2_d0_c);
            if (q_dead && bf_dead) try_r2_inner(4, r2_d0_e);
            if (bf_dead) try_r2_inner(6, r2_d0_g);
        }
    }

    std::printf("  Fam1 (X3b_EP):        Total=%zu (W1=%llu W2=%llu B1=%llu B2=%llu) [V7 target: 10944]\n",
                fam1_all.size(), (unsigned long long)fam1_by_fam[0], (unsigned long long)fam1_by_fam[1],
                (unsigned long long)fam1_by_fam[2], (unsigned long long)fam1_by_fam[3]);
    std::printf("  Fam2 (v_starve-X5b):  Total=%zu (W1=%llu W2=%llu B1=%llu B2=%llu | W1+B2=%llu W2+B1=%llu) [V7 target: 896]\n",
                fam2_all.size(), (unsigned long long)fam2_by_fam[0], (unsigned long long)fam2_by_fam[1],
                (unsigned long long)fam2_by_fam[2], (unsigned long long)fam2_by_fam[3],
                (unsigned long long)(fam2_by_fam[0] + fam2_by_fam[3]),
                (unsigned long long)(fam2_by_fam[1] + fam2_by_fam[2]));
    std::printf("  Fam3 (Reg2 D0):       c7c6=%zu e7e6=%zu g7g6=%zu sum=%zu [V7 target: 368/336/672 = 1376]\n",
                r2_d0_c.size(), r2_d0_e.size(), r2_d0_g.size(), r2_d0_c.size() + r2_d0_e.size() + r2_d0_g.size());
    std::printf("  Fam3 (Reg2 D1):       c5c6=%zu d5d6=%zu sum=%zu [V7 target: 228/180 = 408]\n",
                r2_d1_c5c6.size(), r2_d1_d5d6.size(), r2_d1_c5c6.size() + r2_d1_d5d6.size());
    std::printf("  Fam3 (Reg2 D2):       W1/B2=%zu W2/B1=%zu sum=%zu [V7 target: 288/304 = 592]\n\n",
                r2_d2_w1.size(), r2_d2_w2.size(), r2_d2_w1.size() + r2_d2_w2.size());
}

// ============================================================================
// WhiteB36Frame (54 frames: 31 k0 + 19 k1 + 4 k2) used in Fam5 Type B & Fam6
// ============================================================================

struct WhiteB36Frame {
    u8 kind;     // 0=P_a1_b3xc4, 1=P_h1_g3xf4, 2=P_h1_f2xe3
    u8 cr_w;     // 0..3
    u8 qd1, bf1;
    u8 k_sq;
    u8 ra_sq, rh_sq;
    u8 a_sq, f_sq, h_sq;
    u8 seal_sq;  // a1 (k0) or h1 (k1,k2) holding WN1
    u8 plug_sq;  // b3 (k0), g3 (k1), f2 (k2)
};

static std::vector<WhiteB36Frame> build_54_white_b36_frames() {
    std::vector<WhiteB36Frame> res;
    // k0: P_a1_b3xc4 -> WQ=0, Ra1@b1, WN1@a1, a2@c4, plug=b3
    //   WK=1: 16 frames (Qd1, Bf1, f2 in f2/f3, h2 in h2/h3)
    for (u8 q = 0; q <= 1; ++q)
    for (u8 bf = 0; bf <= 1; ++bf)
    for (u8 fp : {u8(sq_of(5,1)), u8(sq_of(5,2))})
    for (u8 hp : {u8(sq_of(7,1)), u8(sq_of(7,2))}) {
        res.push_back({0, 1, q, bf, u8(sq_of(4,0)), u8(sq_of(1,0)), u8(sq_of(7,0)),
                       u8(sq_of(2,3)), fp, hp, u8(sq_of(0,0)), u8(sq_of(1,2))});
    }
    //   WK=0 (cr_W=0): f2@f2, Bf1@f1, (Qd1,Ke1) 3 states, (h2,Rh1) 5 states = 15 frames
    for (auto [q, k] : std::vector<std::pair<u8,u8>>{{1,u8(sq_of(4,0))},{0,u8(sq_of(4,0))},{0,u8(sq_of(3,0))}})
    for (auto [hp, rh] : std::vector<std::pair<u8,u8>>{
            {u8(sq_of(7,1)),u8(sq_of(7,0))},{u8(sq_of(7,1)),u8(sq_of(6,0))},
            {u8(sq_of(7,2)),u8(sq_of(7,0))},{u8(sq_of(7,2)),u8(sq_of(6,0))},{u8(sq_of(7,2)),u8(sq_of(7,1))}}) {
        res.push_back({0, 0, q, 1, k, u8(sq_of(1,0)), rh,
                       u8(sq_of(2,3)), u8(sq_of(5,1)), hp, u8(sq_of(0,0)), u8(sq_of(1,2))});
    }
    // k1: P_h1_g3xf4 -> WK=0, Rh1@g1, WN1@h1, h2@f4, f2@f2, Bf1@f1, plug=g3
    //   WQ=1: 4 frames (Qd1, a2 in a2/a3)
    for (u8 q = 0; q <= 1; ++q)
    for (u8 ap : {u8(sq_of(0,1)), u8(sq_of(0,2))}) {
        res.push_back({1, 2, q, 1, u8(sq_of(4,0)), u8(sq_of(0,0)), u8(sq_of(6,0)),
                       ap, u8(sq_of(5,1)), u8(sq_of(5,3)), u8(sq_of(7,0)), u8(sq_of(6,2))});
    }
    //   WQ=0 (cr_W=0): 3 * 5 = 15 frames
    for (auto [q, k] : std::vector<std::pair<u8,u8>>{{1,u8(sq_of(4,0))},{0,u8(sq_of(4,0))},{0,u8(sq_of(3,0))}})
    for (auto [ap, ra] : std::vector<std::pair<u8,u8>>{
            {u8(sq_of(0,1)),u8(sq_of(0,0))},{u8(sq_of(0,1)),u8(sq_of(1,0))},
            {u8(sq_of(0,2)),u8(sq_of(0,0))},{u8(sq_of(0,2)),u8(sq_of(1,0))},{u8(sq_of(0,2)),u8(sq_of(0,1))}}) {
        res.push_back({1, 0, q, 1, k, ra, u8(sq_of(6,0)),
                       ap, u8(sq_of(5,1)), u8(sq_of(5,3)), u8(sq_of(7,0)), u8(sq_of(6,2))});
    }
    // k2: P_h1_f2xe3 -> WK=0, WQ=1, Ra1@a1, Rh1@g1, WN1@h1, h2@g3, f2@e3, Bf1@f1, plug=f2 (4 frames)
    for (u8 q = 0; q <= 1; ++q)
    for (u8 ap : {u8(sq_of(0,1)), u8(sq_of(0,2))}) {
        res.push_back({2, 2, q, 1, u8(sq_of(4,0)), u8(sq_of(0,0)), u8(sq_of(6,0)),
                       ap, u8(sq_of(4,2)), u8(sq_of(6,2)), u8(sq_of(7,0)), u8(sq_of(5,1))});
    }
    assert(res.size() == 54);
    return res;
}

// ============================================================================
// MODULE 2: Fam5 (X10c_CHK = 99,400) — Type A + Type B, explicit W & B sides!
// ============================================================================

static void run_module2_fam5_x10c_chk() {
    std::printf("=== MODULE 2: Fam5 (X10c_CHK = 99,400: Type A + Type B, explicit W & B sides) ===\n");
    auto wframes = build_white_reg1_frames();

    // Count BOTH Phi_ext(u)==0 (W-side s0) and Phi_ext(u)==1 (B-side s0 via mirror!)
    // Also independently construct actual B-side boards to verify 100% identity!
    u64 ta_d0[3][2] = {}, ta_e7[3][2] = {}, ta_g7[3][2] = {}; // [bn][side: 0=W, 1=B]

    for (const auto &wf : wframes) {
        int bn = 2 - wf.caps;
        assert(bn >= 0 && bn <= 2);
        // Count trapped knights in wf's seals
        int trap_w = (wf.seal_a == 1) + (wf.seal_h == 1);
        int trap_b = (wf.seal_a == 2) + (wf.seal_h == 2);
        int free_w = 2 - trap_w; // |W_N| = 2; one of the free W knights MUST land on f6!
        int free_b = bn - trap_b;
        if (free_w < 1 || free_b < 0) continue; // need at least 1 free W knight for WN2@f6+!

        for (u8 qd8 = 0; qd8 <= 1; ++qd8)
        for (u8 bf8 = 0; bf8 <= 1; ++bf8) {
            // Build base board v \ {WN2@f6} (with f6 EMPTY, f7 EMPTY, a7/h7 home, BK=BQ=1)
            CleanBoard base{};
            std::memset(base.b, EMPTY, 64);
            for (int f : {1,2,3,4,6}) {
                base.b[sq_of(f, 1)] = WP;
                base.b[sq_of(f, 6)] = BP;
            }
            base.b[sq_of(2,0)] = WB; base.b[wf.k_sq] = WK;
            if (wf.qd1) base.b[sq_of(3,0)] = WQ;
            if (wf.bf1) base.b[sq_of(5,0)] = WB;
            base.b[wf.ra_sq] = WR; base.b[wf.rh_sq] = WR;
            base.b[wf.a_sq] = WP; base.b[wf.f_sq] = WP; base.b[wf.h_sq] = WP;
            if (wf.seal_a == 1) base.b[sq_of(0,0)] = WN;
            else if (wf.seal_a == 2) base.b[sq_of(0,0)] = BN;
            if (wf.seal_h == 1) base.b[sq_of(7,0)] = WN;
            else if (wf.seal_h == 2) base.b[sq_of(7,0)] = BN;

            base.b[sq_of(2,7)] = BB; base.b[sq_of(4,7)] = BK;
            base.b[sq_of(0,7)] = BR; base.b[sq_of(7,7)] = BR;
            base.b[sq_of(0,6)] = BP; base.b[sq_of(7,6)] = BP; // a7, h7 home; f7 captured on f6!
            if (qd8) base.b[sq_of(3,7)] = BQ;
            if (bf8) base.b[sq_of(5,7)] = BB;
            base.cr = u8(wf.cr_w | 12);
            base.ep = -1;
            base.stm = 1; // BTM after WN2xf6+

            u64 base_occ = 0;
            for (int s = 0; s < 64; ++s) if (base.b[s] != EMPTY) base_occ |= (1ULL << s);
            const int F6 = sq_of(5, 5), D6 = sq_of(3, 5), F7 = sq_of(5, 6);
            assert(!((base_occ >> F6) & 1));
            assert(!((base_occ >> F7) & 1));
            u64 wk_atk = KNIGHT_ATK[wf.k_sq];

            // Candidate empty squares for free_w - 1 remaining White knight (WN1) and free_b Black knights
            // Note: f7 MUST be empty in u (otherwise Black's sole retraction f7-f6 is blocked -> u is GoE!)
            std::vector<int> emp_w, emp_b;
            for (int s = 0; s < 64; ++s) {
                if ((base_occ >> s) & 1) continue;
                if (s == F6 || s == F7) continue;
                if (s != D6) emp_w.push_back(s); // WN1 cannot also check Ke8!
                if (!((wk_atk >> s) & 1)) emp_b.push_back(s); // BN cannot check White king!
            }

            // Check if a set of free_b Black knights + free_w-1 WN1 is retrograde-trapped in v \ {WN2@f6}
            // Note: f6 is EMPTY in occ_no_f6!
            auto eval_placement = [&](int wn1_sq, int bn_cnt, const int *bn_sq) {
                u64 occ_no_f6 = base_occ;
                if (wn1_sq >= 0) occ_no_f6 |= (1ULL << wn1_sq);
                for (int i = 0; i < bn_cnt; ++i) occ_no_f6 |= (1ULL << bn_sq[i]);

                // Every free Black knight MUST be trapped in occ_no_f6 (all knight neighbors occupied or in wk_atk!)
                for (int i = 0; i < bn_cnt; ++i) {
                    int bsq = bn_sq[i];
                    if (KNIGHT_ATK[bsq] & ~(occ_no_f6 | wk_atk)) return;
                }
                // Wait: also check if any sealed B_N (on a1 or h1) is trapped (always true since c2,b3 or f2,g3 occupied!)
                // Compute Phi_ext of predecessor u (which equals phi_ext(v with WN2@f6) with WN2 on neighbor p (c=1) + f6 pawn (+1) + stm=W(0))
                // Let's construct actual u_test (replacing WN2@f6 with BP@f6 and WN2 on any empty neighbor of f6!)
                int orig_p = -1;
                for (int j = 0; j < KNIGHT_DEG[F6]; ++j) {
                    int cand = KNIGHT_NBR[F6][j];
                    if (!((occ_no_f6 >> cand) & 1)) { orig_p = cand; break; }
                }
                assert(orig_p >= 0);
                CleanBoard u = base;
                if (wn1_sq >= 0) u.b[wn1_sq] = WN;
                for (int i = 0; i < bn_cnt; ++i) u.b[bn_sq[i]] = BN;
                u.b[F6] = BP;
                u.b[orig_p] = WN;
                u.stm = 0; // WTM before WN2xf6+
                int ph = phi_ext(u); // 0 => W-side s0; 1 => B-side s0 (via tau!)

                // Verify literal B-side mirror has opposite phi!
                if (bn == 2) {
                    CleanBoard ut = u.tau();
                    assert(phi_ext(ut) == (ph ^ 1));
                }

                // Count Depth 0 (WN2 x f6+)
                ta_d0[bn][ph]++;
                // Count Depth 1: e7xf6 (qd8==0 && bf8==0) and g7xf6 (bf8==0)
                if (qd8 == 0 && bf8 == 0) {
                    // Check no BN gets untrapped by vacating e7 (asserted!)
                    u64 occ_e7 = (occ_no_f6 ^ (1ULL << sq_of(4, 6))) | (1ULL << F6);
                    for (int i = 0; i < bn_cnt; ++i) assert((KNIGHT_ATK[bn_sq[i]] & ~(occ_e7 | wk_atk)) == 0);
                    ta_e7[bn][ph]++;
                }
                if (bf8 == 0) {
                    u64 occ_g7 = (occ_no_f6 ^ (1ULL << sq_of(6, 6))) | (1ULL << F6);
                    for (int i = 0; i < bn_cnt; ++i) assert((KNIGHT_ATK[bn_sq[i]] & ~(occ_g7 | wk_atk)) == 0);
                    ta_g7[bn][ph]++;
                }
            };

            if (free_w == 1) {
                // WN1 is trapped in a seal; only place free_b Black knights
                if (free_b == 0) {
                    eval_placement(-1, 0, nullptr);
                } else if (free_b == 1) {
                    for (int b0 : emp_b) eval_placement(-1, 1, &b0);
                } else {
                    for (size_t i = 0; i < emp_b.size(); ++i)
                        for (size_t j = i + 1; j < emp_b.size(); ++j) {
                            int bs[2] = {emp_b[i], emp_b[j]};
                            eval_placement(-1, 2, bs);
                        }
                }
            } else { // free_w == 2 -> 1 free WN1 to place
                if (free_b == 0) {
                    for (int w1 : emp_w) eval_placement(w1, 0, nullptr);
                } else if (free_b == 1) {
                    // Fast necessary filter: a free BN can only be trapped if deg_free(bsq) <= 1 in base_occ | wk_atk!
                    for (int b0 : emp_b) {
                        u64 free_n = KNIGHT_ATK[b0] & ~(base_occ | wk_atk);
                        int deg = __builtin_popcountll(free_n);
                        if (deg == 0) {
                            for (int w1 : emp_w) if (w1 != b0) eval_placement(w1, 1, &b0);
                        } else if (deg == 1) {
                            int w1 = __builtin_ctzll(free_n);
                            if (w1 != F6 && w1 != F7 && w1 != D6 && w1 != b0) eval_placement(w1, 1, &b0);
                        }
                    }
                } else { // free_b == 2
                    // Each BN must have deg_free <= 2 in base_occ | wk_atk (at most 1 other BN + 1 WN1 blocking it!)
                    std::vector<int> cand_b;
                    for (int b0 : emp_b) {
                        if (__builtin_popcountll(KNIGHT_ATK[b0] & ~(base_occ | wk_atk)) <= 2) cand_b.push_back(b0);
                    }
                    for (size_t i = 0; i < cand_b.size(); ++i)
                        for (size_t j = i + 1; j < cand_b.size(); ++j) {
                            int b0 = cand_b[i], b1 = cand_b[j];
                            u64 occ_b = base_occ | (1ULL << b0) | (1ULL << b1) | wk_atk;
                            u64 f0 = KNIGHT_ATK[b0] & ~occ_b;
                            u64 f1 = KNIGHT_ATK[b1] & ~occ_b;
                            u64 need = f0 | f1;
                            int nd = __builtin_popcountll(need);
                            if (nd == 0) {
                                int bs[2] = {b0, b1};
                                for (int w1 : emp_w) if (w1 != b0 && w1 != b1) eval_placement(w1, 2, bs);
                            } else if (nd == 1) {
                                int w1 = __builtin_ctzll(need);
                                if (w1 != F6 && w1 != F7 && w1 != D6 && w1 != b0 && w1 != b1) {
                                    int bs[2] = {b0, b1};
                                    eval_placement(w1, 2, bs);
                                }
                            }
                        }
                }
            }
        }
    }

    // Type B: 54 WhiteB36Frames + f7-f6 + WN2 x f6+ (and e7xf6, g7xf6)
    auto b36 = build_54_white_b36_frames();
    u64 tb_d0[3][2] = {}, tb_e7[3][2] = {}, tb_g7[3][2] = {}; // [kind 0..2][side 0..1]
    for (const auto &fr : b36) {
        for (u8 qd8 = 0; qd8 <= 1; ++qd8)
        for (u8 bf8 = 0; bf8 <= 1; ++bf8) {
            CleanBoard u{};
            std::memset(u.b, EMPTY, 64);
            for (int f : {1,2,3,4,6}) { u.b[sq_of(f,1)] = WP; u.b[sq_of(f,6)] = BP; }
            u.b[sq_of(2,0)] = WB; u.b[fr.k_sq] = WK;
            if (fr.qd1) u.b[sq_of(3,0)] = WQ;
            if (fr.bf1) u.b[sq_of(5,0)] = WB;
            u.b[fr.ra_sq] = WR; u.b[fr.rh_sq] = WR;
            u.b[fr.a_sq] = WP; u.b[fr.f_sq] = WP; u.b[fr.h_sq] = WP;
            u.b[fr.seal_sq] = WN;
            u.b[sq_of(2,7)] = BB; u.b[sq_of(4,7)] = BK;
            u.b[sq_of(0,7)] = BR; u.b[sq_of(7,7)] = BR;
            u.b[sq_of(0,6)] = BP; u.b[sq_of(5,5)] = BP; u.b[sq_of(7,6)] = BP; // f7-f6!
            if (qd8) u.b[sq_of(3,7)] = BQ;
            if (bf8) u.b[sq_of(5,7)] = BB;
            // Put WN2 on d5 (knight neighbor of f6, c=1) before WN2 x f6+
            u.b[sq_of(3,4)] = WN;
            u.cr = u8(fr.cr_w | 12);
            u.ep = -1;
            u.stm = 0;
            int ph = phi_ext(u);
            tb_d0[fr.kind][ph]++;
            if (qd8 == 0 && bf8 == 0) tb_e7[fr.kind][ph]++;
            if (bf8 == 0) tb_g7[fr.kind][ph]++;
        }
    }

    u64 f5_w = 0, f5_b = 0, ta_tot = 0, tb_tot = 0;
    for (int bn = 0; bn < 3; ++bn) {
        u64 d0 = ta_d0[bn][0] + ta_d0[bn][1];
        u64 e7 = ta_e7[bn][0] + ta_e7[bn][1];
        u64 g7 = ta_g7[bn][0] + ta_g7[bn][1];
        ta_tot += d0 + e7 + g7;
        f5_w += ta_d0[bn][0] + ta_e7[bn][0] + ta_g7[bn][0];
        f5_b += ta_d0[bn][1] + ta_e7[bn][1] + ta_g7[bn][1];
        std::printf("  TypeA bn=%d: D0=%llu (W=%llu B=%llu) | e7xf6=%llu (W=%llu B=%llu) | g7xf6=%llu (W=%llu B=%llu)\n",
                    bn,
                    (unsigned long long)d0, (unsigned long long)ta_d0[bn][0], (unsigned long long)ta_d0[bn][1],
                    (unsigned long long)e7, (unsigned long long)ta_e7[bn][0], (unsigned long long)ta_e7[bn][1],
                    (unsigned long long)g7, (unsigned long long)ta_g7[bn][0], (unsigned long long)ta_g7[bn][1]);
    }
    for (int k = 0; k < 3; ++k) {
        u64 d0 = tb_d0[k][0] + tb_d0[k][1];
        u64 e7 = tb_e7[k][0] + tb_e7[k][1];
        u64 g7 = tb_g7[k][0] + tb_g7[k][1];
        tb_tot += d0 + e7 + g7;
        f5_w += tb_d0[k][0] + tb_e7[k][0] + tb_g7[k][0];
        f5_b += tb_d0[k][1] + tb_e7[k][1] + tb_g7[k][1];
        std::printf("  TypeB k%d:   D0=%llu | e7xf6=%llu | g7xf6=%llu\n",
                    k, (unsigned long long)d0, (unsigned long long)e7, (unsigned long long)g7);
    }
    std::printf("  Fam5 TOTAL: %llu (TypeA=%llu + TypeB=%llu | W-side=%llu, B-side=%llu, mod2=%llu) [V7 target: 99400 = 99022 + 378 | W=49818 B=49582]\n\n",
                (unsigned long long)(ta_tot + tb_tot), (unsigned long long)ta_tot, (unsigned long long)tb_tot,
                (unsigned long long)f5_w, (unsigned long long)f5_b, (unsigned long long)((ta_tot + tb_tot) & 1ULL));
}

// ============================================================================
// MODULE 3: Fam6 (X6d/X8c (B3-6) Exact Full-Chess Dual-Parity Forward BFS = 94,214)
// ============================================================================

static void run_module3_fam6_b36_bfs() {
    std::printf("=== MODULE 3: Fam6 (X6d/X8c (B3-6) Exact Dual-Parity Forward BFS = 94,214) ===\n");
    auto b36 = build_54_white_b36_frames();

    // Map each WhiteB36Frame's white-piece signature to (kind, w33_bf8_paired_flag)
    // Wait: we can classify directly from CleanBoard!
    auto detect_white_b36_kind = [](const CleanBoard &cb, int &plug_sq_out, bool &w33_rh1_kills_bf8) -> int {
        // Must preserve all 5 White inner pawns b2,c2,d2,e2,g2, Bc1@c1, both W rooks, WK in {e1,d1}
        for (int f : {1,2,3,4,6}) if (cb.b[sq_of(f,1)] != WP) return -1;
        if (cb.b[sq_of(2,0)] != WB) return -1;
        int w_rooks = 0;
        for (int s = 0; s < 64; ++s) if (cb.b[s] == WR) ++w_rooks;
        if (w_rooks != 2) return -1;
        // Must have exact 8 W pawns (no W pawn captured, no W pawn pushed beyond B36 frame)
        int w_pawns = 0;
        for (int s = 0; s < 64; ++s) if (cb.b[s] == WP) ++w_pawns;
        if (w_pawns != 8) return -1;

        u8 cr_w = cb.cr & 3;
        int wk = cb.king_sq(0);
        bool qd1 = (cb.b[sq_of(3,0)] == WQ);
        bool bf1 = (cb.b[sq_of(5,0)] == WB);
        int wq_cnt = 0, wb_cnt = 0;
        for (int s = 0; s < 64; ++s) {
            if (cb.b[s] == WQ) ++wq_cnt;
            if (cb.b[s] == WB) ++wb_cnt;
        }
        if (wq_cnt != (qd1 ? 1 : 0)) return -1;
        if (wb_cnt != (bf1 ? 2 : 1)) return -1; // Bc1 + Bf1
        if (cr_w != 0 && wk != sq_of(4,0)) return -1;
        if (cr_w == 0 && (wk != sq_of(4,0) && wk != sq_of(3,0))) return -1;
        if (cr_w == 0 && qd1 && wk != sq_of(4,0)) return -1;
        if (!(cr_w & 1) && !bf1) return -1; // G2

        w33_rh1_kills_bf8 = false;

        // Check k0: P_a1_b3xc4 -> WQ=0, Ra1@b1, WN1@a1, a2@c4, f2 in {f2,f3}, h2 in {h2,h3}
        if (!(cr_w & 2) && cb.b[sq_of(1,0)] == WR && cb.b[sq_of(0,0)] == WN && cb.b[sq_of(2,3)] == WP) {
            bool f_ok = (cb.b[sq_of(5,1)] == WP) || ((cr_w & 1) && cb.b[sq_of(5,2)] == WP);
            if (!f_ok) return -1;
            bool h_home = (cb.b[sq_of(7,1)] == WP), h_push = (cb.b[sq_of(7,2)] == WP);
            if (!h_home && !h_push) return -1;
            if (cr_w & 1) {
                if (cb.b[sq_of(7,0)] != WR) return -1;
            } else {
                if (h_home) {
                    if (cb.b[sq_of(7,0)] != WR && cb.b[sq_of(6,0)] != WR) return -1;
                } else {
                    if (cb.b[sq_of(7,0)] != WR && cb.b[sq_of(6,0)] != WR && cb.b[sq_of(7,1)] != WR) return -1;
                    // W33: WK==0, h2==h3, rh1 in {h2, g1} -> Rh1 x Bf8(h2/g1) pairs!
                    if (cb.b[sq_of(7,1)] == WR || cb.b[sq_of(6,0)] == WR) w33_rh1_kills_bf8 = true;
                }
            }
            plug_sq_out = sq_of(1, 2); // b3
            return 0;
        }
        // Check k1: P_h1_g3xf4 -> WK=0, Rh1@g1, WN1@h1, h2@f4, f2@f2, Bf1@f1, a2 in {a2,a3}
        if (!(cr_w & 1) && cb.b[sq_of(6,0)] == WR && cb.b[sq_of(7,0)] == WN
            && cb.b[sq_of(5,3)] == WP && cb.b[sq_of(5,1)] == WP && bf1) {
            bool a_home = (cb.b[sq_of(0,1)] == WP), a_push = (cb.b[sq_of(0,2)] == WP);
            if (!a_home && !a_push) return -1;
            if (cr_w & 2) {
                if (cb.b[sq_of(0,0)] != WR) return -1;
            } else {
                if (a_home) {
                    if (cb.b[sq_of(0,0)] != WR && cb.b[sq_of(1,0)] != WR) return -1;
                } else {
                    if (cb.b[sq_of(0,0)] != WR && cb.b[sq_of(1,0)] != WR && cb.b[sq_of(0,1)] != WR) return -1;
                }
            }
            plug_sq_out = sq_of(6, 2); // g3
            return 1;
        }
        // Check k2: P_h1_f2xe3 -> WK=0, WQ=1, Ra1@a1, Rh1@g1, WN1@h1, h2@g3, f2@e3, Bf1@f1, a2 in {a2,a3}
        if (cr_w == 2 && cb.b[sq_of(0,0)] == WR && cb.b[sq_of(6,0)] == WR && cb.b[sq_of(7,0)] == WN
            && cb.b[sq_of(6,2)] == WP && cb.b[sq_of(4,2)] == WP && bf1) {
            bool a_home = (cb.b[sq_of(0,1)] == WP), a_push = (cb.b[sq_of(0,2)] == WP);
            if (!a_home && !a_push) return -1;
            plug_sq_out = sq_of(5, 1); // f2
            return 2;
        }
        return -1;
    };

    // Analyze Black's pocket state & check whether `cb` is PAIRED by any verified V7 boundary rule!
    struct B36Info {
        bool in_pocket;
        bool is_fam5_handoff;
        int kind;       // 0..2
        int k_B;        // total Black pawn moves
        int k_inner;    // count of moved dead-slider inner pawns (0 or 1+)
        int role;       // 0=open, 1=vac7, 2=wn2dead, 3=chk, 4=plug
        std::string bucket;
    };

    auto classify_b36_state = [&](const CleanBoard &cb, int depth) -> B36Info {
        B36Info info{false, false, -1, 0, 0, 0, ""};
        if (cb.ep >= 0) return info; // double push -> paired!
        // Black castling rights MUST remain BK=BQ=1, Ke8@e8, ra8@a8, rh8@h8, bc8@c8, 0 B knights!
        if ((cb.cr & 12) != 12) return info;
        if (cb.b[sq_of(4,7)] != BK || cb.b[sq_of(0,7)] != BR || cb.b[sq_of(7,7)] != BR || cb.b[sq_of(2,7)] != BB) return info;
        int bn_cnt = 0, br_cnt = 0, bb_cnt = 0, bq_cnt = 0, bp_cnt = 0;
        for (int s = 0; s < 64; ++s) {
            if (cb.b[s] == BN) ++bn_cnt;
            else if (cb.b[s] == BR) ++br_cnt;
            else if (cb.b[s] == BB) ++bb_cnt;
            else if (cb.b[s] == BQ) ++bq_cnt;
            else if (cb.b[s] == BP) ++bp_cnt;
        }
        if (bn_cnt != 0 || br_cnt != 2) return info;
        bool qd8 = (cb.b[sq_of(3,7)] == BQ);
        bool bf8 = (cb.b[sq_of(5,7)] == BB);
        if (bq_cnt != (qd8 ? 1 : 0)) return info;
        if (bb_cnt != (bf8 ? 2 : 1)) return info;

        int plug_sq = -1;
        bool w33_rh1_kills_bf8 = false;
        int kind = detect_white_b36_kind(cb, plug_sq, w33_rh1_kills_bf8);
        if (kind < 0) return info;
        info.kind = kind;

        // Check Black pawns: b7, d7 MUST stay home (alive bc8!)
        if (cb.b[sq_of(1,6)] != BP || cb.b[sq_of(3,6)] != BP) return info;

        // Check WN2 location
        int seal_sq = (kind == 0) ? sq_of(0,0) : sq_of(7,0);
        int wn2 = -1;
        int wn_cnt = 0;
        for (int s = 0; s < 64; ++s) {
            if (cb.b[s] == WN) {
                ++wn_cnt;
                if (s != seal_sq) wn2 = s;
            }
        }
        assert(wn_cnt == 1 || wn_cnt == 2);
        bool wn2_dead = (wn_cnt == 1);

        // Check Fam5 Type B handoff: WN2 captured f6 pawn (7 Black pawns, a7/h7/c7/e7/g7 home, WN2@f6+, stm=B)!
        if (bp_cnt == 7) {
            if (!wn2_dead && wn2 == sq_of(5,5) && cb.stm == 1
                && cb.b[sq_of(0,6)] == BP && cb.b[sq_of(7,6)] == BP
                && cb.b[sq_of(2,6)] == BP && cb.b[sq_of(4,6)] == BP && cb.b[sq_of(6,6)] == BP) {
                info.is_fam5_handoff = true;
            }
            return info; // any other Black pawn capture (W31 WN2xa6/h6) is paired!
        }
        if (bp_cnt != 8) return info;

        // Parse the 6 remaining Black pawns ({a7,c7,e7,f7,g7,h7}) strictly:
        // Wait: alive sliders forbid moving c7 (if qd8), g7 (if bf8), e7 (if qd8 || bf8)!
        if (qd8 && cb.b[sq_of(2,6)] != BP) return info;
        if (bf8 && cb.b[sq_of(6,6)] != BP) return info;
        if ((qd8 || bf8) && cb.b[sq_of(4,6)] != BP) return info;

        // Match the 6 pawns to their home files {0, 2, 4, 5, 6, 7}, allowing at most 1 capture (if wn2_dead!)
        int bp_home[6] = {0, 2, 4, 5, 6, 7};
        std::vector<int> bp_sqs;
        for (int s = 0; s < 64; ++s) {
            if (cb.b[s] == BP && s != sq_of(1,6) && s != sq_of(3,6)) bp_sqs.push_back(s);
        }
        assert(bp_sqs.size() == 6);

        // Each pawn can only move forward (rank <= 6) and at most 1 file sideways ONLY if wn2_dead (total sideways == int(wn2_dead))!
        // Compute exact move count & which home pawns moved
        int total_rank_drop = 0;
        for (int s : bp_sqs) total_rank_drop += (6 - sq_rank(s));

        // Find exact valid assignment from home files {0,2,4,5,6,7} to bp_sqs
        // (unique since at most 1 capture -> at most 1 file changes by +-1!)
        bool has_cap_on_rank5_or_less = false;
        int moved_mask = 0; // bit i for bp_home[i]
        int rank5_cnt = 0;
        bool valid_assign = false;
        int c_moved = 0, e_moved = 0, g_moved = 0;

        int fixed_mask = 0;
        std::vector<int> rem_home, rem_sq;
        for (int i = 0; i < 6; ++i) {
            int hs = sq_of(bp_home[i], 6);
            if (cb.b[hs] == BP) fixed_mask |= (1 << i);
            else rem_home.push_back(i);
        }
        for (int s : bp_sqs) {
            if (sq_rank(s) == 6) continue;
            rem_sq.push_back(s);
        }
        assert(rem_home.size() == rem_sq.size());
        int m = int(rem_home.size());
        std::vector<int> p(m);
        for (int i = 0; i < m; ++i) p[i] = i;
        do {
            int caps = 0;
            bool ok = true;
            bool cap_r5 = false;
            int r5 = 0;
            for (int i = 0; i < m; ++i) {
                int hf = bp_home[rem_home[i]];
                int sq = rem_sq[p[i]];
                int sf = sq_file(sq), sr = sq_rank(sq);
                int df = std::abs(sf - hf);
                int dr = 6 - sr;
                if (df > 1 || dr < 1 || df > dr) { ok = false; break; }
                // For dead-slider check: inner pawns {c,e,g} can't move if slider alive (already checked home!)
                if (df == 1) {
                    ++caps;
                    if (sr <= 4) cap_r5 = true; // rank 5 or lower! (PAIR_OPP_COLOR_CAP, W36!)
                }
                if (dr >= 2) ++r5;
            }
            if (ok && caps == (wn2_dead ? 1 : 0)) {
                valid_assign = true;
                has_cap_on_rank5_or_less = cap_r5;
                rank5_cnt = r5;
                for (int idx : rem_home) moved_mask |= (1 << idx);
                break;
            }
        } while (std::next_permutation(p.begin(), p.end()));

        if (!valid_assign) return info;

        // PAIR_OPP_COLOR_CAP (W36): WN2 dead & capturing pawn reached rank <= 5 -> PAIRED!
        if (wn2_dead && has_cap_on_rank5_or_less) return info;

        // Any Black pawn reaching rank <= 4 (3+ pushes of one pawn) or double rank-5 -> check compression!
        for (int s : rem_sq) if (sq_rank(s) <= 3) return info; // rank 4 or lower -> paired!

        c_moved = (moved_mask >> 1) & 1;
        e_moved = (moved_mask >> 2) & 1;
        g_moved = (moved_mask >> 4) & 1;
        int inner_cnt = c_moved + e_moved + g_moved;
        int k_B = total_rank_drop; // each pawn step drops rank by 1!

        // Check double-push compression (if any pawn dropped 2 ranks to rank 5):
        // Wait: if rank5_cnt >= 1:
        //   - At stm == B: compressing a7-a6-a5 to a7-a5 flips parity with same/less need -> PAIRED!
        //   - At stm == W: if k_B >= 3 (there is at least 1 other Black move!), compressing pairs -> PAIRED!
        //     (Wait: unless `wn2` sits on `vac7` of the OTHER move?! Let's check!)
        bool r_plug = (!wn2_dead && wn2 == plug_sq);
        bool r_chk  = (!wn2_dead && (wn2 == sq_of(3,5) || wn2 == sq_of(5,5)));
        bool r_vac7 = false;
        if (!wn2_dead && sq_rank(wn2) == 6) {
            // Check if wn2 sits on a vacated rank-7 square (any of {a7,c7,e7,f7,g7,h7} whose pawn moved!)
            int wf = sq_file(wn2);
            if (wf == 0 || wf == 2 || wf == 4 || wf == 5 || wf == 6 || wf == 7) r_vac7 = true;
        }

        if (rank5_cnt >= 1) {
            if (cb.stm == 1) return info; // BTM with rank-5 pawn -> paired!
            // WTM with rank-5 pawn:
            // Only survives if k_B == 2 (single pawn moved 2 ranks -> compressing leaves stm=B != W!)
            // OR k_B == 3 with r_vac7 (wn2 sits on the vacated square of the rank-5 pawn itself -> wait: a7-a6 -> WN2@a7 -> a6-a5!
            // Notice v07 line 63: "including a7-a6 -> WN2@a7 -> a6-a5 where a7-a5 double push cannot land stm=W"!)
            if (r_vac7) {
                // If WN2 sits on the vacated square of a rank-5 pawn, a7-a5 CANNOT be played while WN2 sits on a7,
                // wait: if WN2 sits on a7 AND another pawn moved (k_B == 3), a7-a5 BEFORE WN2->a7 still drops 1 move -> wait!
                // Check: `b3xc4` (B), `a7-a5` (W), `WN2->a7` (B), `h7-h6` (W)!! That lands on `a5, h6, WN2@a7, stm=W` WITH OPPOSITE PARITY!
                // Whereas with `a5` alone (`k_B == 2`, `WN2@a7`): `b3xc4, a7-a5, WN2->a7` lands `stm=B != W`!
                // What if `a5` + `h6` + `WN2@h7` (`k_B == 3`)? `b3xc4, h7-h6, WN2->h7, a7-a5` lands `stm=W` WITH OPPOSITE PARITY!
                // So `rank5_cnt >= 1 && k_B >= 3` ALWAYS pairs!!
                if (k_B >= 3) return info;
            } else {
                // Without vac7: if `!r_plug` and `k_B == 2` (`a7-a6, a6-a5`), Wait:
                // `b3xc4, a7-a6, WN2->x, a6-a5` (stm=W) vs `b3xc4, a7-a5` (stm=W, `WN2` ALREADY on `x` at D0!) -> PAIRED!!
                // ONLY when `r_plug` (`WN2` moved to `plug` at D2, NOT allowed at D0!) or `r_vac7` (`WN2` moved to `a7` at D2, NOT allowed before `a7-a6`!)
                // does `a7-a6 -> WN2@plug/a7 -> a6-a5` survive!
                if (!r_plug) return info;
                if (k_B >= 3) return info;
            }
        }

        // Channel 2: PAIR_CH2_UNSEAL
        int delay = (r_plug || r_chk || r_vac7) ? 1 : 0;
        int need_B = (cb.stm == 1 ? 2 : 3) + delay;
        if (k_B >= need_B) return info;

        // Channel 1: PAIR_CH1_PRECAP (when inner_cnt >= 1)
        // Exact unified budget: Pre-Death Slider 3-Cycle saves 1 post-capture move relative to Channel 2:
        //   need_B_ch1 = (stm == B ? 1 : 2) + (r_plug || r_vac7 ? 1 : 0)
        //   (plus r_chk with inner_cnt >= 1 always pairs by W16!)
        if (inner_cnt >= 1) {
            if (r_chk) return info; // W16
            int need_B_ch1 = (cb.stm == 1 ? 1 : 2) + ((r_plug || r_vac7) ? 1 : 0);
            if (k_B >= need_B_ch1) return info;
            if (r_plug) {
                // W32: Qd8 unlocked (c7 or e7 moved) -> Qd8 reaches ANY plug_sq -> PAIRED!
                if (c_moved || e_moved) return info;
                // Only g7 moved (Bf8 dark-squared):
                if (kind == 1) return info; // g3 Dark -> WN2 x Bf8(g3) PAIRED!
                if (kind == 0 && w33_rh1_kills_bf8) return info; // W33 Rh1 x Bf8(h2/g1) PAIRED!
            }
            if (inner_cnt >= 2) return info;
            if (r_vac7 && (wn2 == sq_of(2,6) || wn2 == sq_of(4,6) || wn2 == sq_of(6,6))) return info;
        }

        // Survived all pairing rules -> TRUE VAMPIRE IN Fam6!
        info.in_pocket = true;
        info.k_B = k_B;
        info.k_inner = inner_cnt;
        const char *role_str = "open";
        if (wn2_dead) { info.role = 2; role_str = "wn2dead"; }
        else if (r_plug) { info.role = 4; role_str = "plug"; }
        else if (r_chk) { info.role = 3; role_str = "chk"; }
        else if (r_vac7) { info.role = 1; role_str = "vac7"; }
        else { info.role = 0; role_str = "open"; }

        char buf[64];
        std::snprintf(buf, sizeof(buf), "D%d_B%d_in%d_%s_%c", depth, k_B, inner_cnt, role_str, cb.stm == 0 ? 'W' : 'B');
        info.bucket = buf;
        return info;
    };

    // Build all 62,624 exact Depth-0 seeds
    struct NodeData {
        u8 reach_mask; // bit0 = Phi=0 (W-side s0), bit1 = Phi=1 (B-side s0 via tau)
        int min_depth;
        int kind;
        std::string bucket;
    };
    std::unordered_map<CleanBoard, NodeData, CleanBoardHash> visited;
    std::queue<CleanBoard> q;

    u64 total_seeds = 0, pruned_seeds = 0;
    const int D6 = sq_of(3,5), F6 = sq_of(5,5);

    auto add_seed = [&](const CleanBoard &cb) {
        ++total_seeds;
        auto info = classify_b36_state(cb, 0);
        if (!info.in_pocket) {
            ++pruned_seeds;
            return;
        }
        int ph = phi_ext(cb);
        u8 bit = u8(1 << ph);
        auto it = visited.find(cb);
        if (it == visited.end()) {
            visited.emplace(cb, NodeData{bit, 0, info.kind, info.bucket});
            q.push(cb);
        } else {
            assert((it->second.reach_mask & bit) == 0);
            it->second.reach_mask |= bit;
        }
    };

    for (const auto &fr : b36) {
        for (u8 qd8 = 0; qd8 <= 1; ++qd8)
        for (u8 bf8 = 0; bf8 <= 1; ++bf8) {
            CleanBoard base{};
            std::memset(base.b, EMPTY, 64);
            for (int f : {1,2,3,4,6}) { base.b[sq_of(f,1)] = WP; base.b[sq_of(f,6)] = BP; }
            base.b[sq_of(2,0)] = WB; base.b[fr.k_sq] = WK;
            if (fr.qd1) base.b[sq_of(3,0)] = WQ;
            if (fr.bf1) base.b[sq_of(5,0)] = WB;
            base.b[fr.ra_sq] = WR; base.b[fr.rh_sq] = WR;
            base.b[fr.a_sq] = WP; base.b[fr.f_sq] = WP; base.b[fr.h_sq] = WP;
            base.b[fr.seal_sq] = WN;
            base.b[sq_of(2,7)] = BB; base.b[sq_of(4,7)] = BK;
            base.b[sq_of(0,7)] = BR; base.b[sq_of(7,7)] = BR;
            if (qd8) base.b[sq_of(3,7)] = BQ;
            if (bf8) base.b[sq_of(5,7)] = BB;
            base.cr = u8(fr.cr_w | 12);
            base.ep = -1;
            base.stm = 1; // BTM right after b3xc4 / g3xf4 / f2xe3

            // (A) WN2 alive: 8 subsets of {a7-a6, f7-f6, h7-h6}
            for (int mask = 0; mask < 8; ++mask) {
                CleanBoard cb = base;
                cb.b[(mask & 1) ? sq_of(0,5) : sq_of(0,6)] = BP;
                cb.b[(mask & 2) ? sq_of(5,5) : sq_of(5,6)] = BP;
                cb.b[(mask & 4) ? sq_of(7,5) : sq_of(7,6)] = BP;
                for (int s = 0; s < 64; ++s) {
                    if (cb.b[s] != EMPTY) continue;
                    if (s == fr.plug_sq || s == D6 || s == F6) continue;
                    cb.b[s] = WN;
                    add_seed(cb);
                    cb.b[s] = EMPTY;
                }
            }
            // (B) WN2 dead: 16 1-capture Black outer configs
            struct BCap { int a, f, h; };
            std::vector<BCap> bcaps;
            // a7xb6
            for (int fp : {sq_of(5,6), sq_of(5,5)}) for (int hp : {sq_of(7,6), sq_of(7,5)})
                bcaps.push_back({sq_of(1,5), fp, hp});
            // f7xe6
            for (int ap : {sq_of(0,6), sq_of(0,5)}) for (int hp : {sq_of(7,6), sq_of(7,5)})
                bcaps.push_back({ap, sq_of(4,5), hp});
            // f7xg6
            for (int ap : {sq_of(0,6), sq_of(0,5)}) for (int hp : {sq_of(7,6), sq_of(7,5)})
                bcaps.push_back({ap, sq_of(6,5), hp});
            // h7xg6
            for (int ap : {sq_of(0,6), sq_of(0,5)}) for (int fp : {sq_of(5,6), sq_of(5,5)})
                bcaps.push_back({ap, fp, sq_of(6,5)});
            for (auto bc : bcaps) {
                CleanBoard cb = base;
                cb.b[bc.a] = BP; cb.b[bc.f] = BP; cb.b[bc.h] = BP;
                add_seed(cb);
            }
        }
    }

    std::printf("  Seeds: total=%llu, pruned=%llu, surviving D0=%zu [V7 target: 62624, 31096, 31528]\n",
                (unsigned long long)total_seeds, (unsigned long long)pruned_seeds, visited.size());
    assert(total_seeds == 62624);

    // Exhaustive literal full-chess forward BFS!
    u64 dual_collisions = 0, mates = 0, fam5_edges = 0, total_edges = 0;
    int max_depth = 0;
    std::vector<Move> mv;

    while (!q.empty()) {
        CleanBoard cur = q.front(); q.pop();
        NodeData nd = visited[cur];
        if (cur.is_checkmate()) ++mates;
        cur.gen_legal_moves(mv);
        for (const auto &m : mv) {
            ++total_edges;
            CleanBoard nxt = cur.apply_move(m);
            int ndepth = nd.min_depth + 1;
            auto info = classify_b36_state(nxt, ndepth);
            if (info.is_fam5_handoff) { ++fam5_edges; continue; }
            if (!info.in_pocket) continue;

            // Compute nxt's propagated parity mask (same reach_mask since legal move preserves starting parity!)
            auto it = visited.find(nxt);
            if (it == visited.end()) {
                max_depth = std::max(max_depth, ndepth);
                visited.emplace(nxt, NodeData{nd.reach_mask, ndepth, info.kind, info.bucket});
                q.push(nxt);
            } else {
                u8 old_mask = it->second.reach_mask;
                u8 new_mask = u8(old_mask | nd.reach_mask);
                if (new_mask == 3 && old_mask != 3) ++dual_collisions;
                if (new_mask != old_mask) {
                    it->second.reach_mask = new_mask;
                    q.push(nxt);
                }
            }
        }
    }

    // Aggregate exact bucket table!
    std::map<std::string, std::array<u64, 3>> bkt;
    u64 kind_tot[3] = {}, w_side = 0, b_side = 0, depth_tot[10] = {};
    for (const auto &[cb, nd] : visited) {
        if (nd.reach_mask == 3) continue; // auto-paired by dual-parity collision!
        bkt[nd.bucket][nd.kind]++;
        kind_tot[nd.kind]++;
        if (nd.reach_mask == 1) ++w_side;
        else if (nd.reach_mask == 2) ++b_side;
        if (nd.min_depth < 10) depth_tot[nd.min_depth]++;
    }

    std::printf("  BFS complete: edges=%llu, max_depth=%d, dual_collisions=%llu, mates=%llu, fam5_handoffs=%llu\n",
                (unsigned long long)total_edges, max_depth, (unsigned long long)dual_collisions,
                (unsigned long long)mates, (unsigned long long)fam5_edges);
    for (const auto &[name, arr] : bkt) {
        u64 rtot = arr[0] + arr[1] + arr[2];
        std::printf("    %-22s: k0=%6llu  k1=%6llu  k2=%5llu  tot=%6llu\n",
                    name.c_str(), (unsigned long long)arr[0], (unsigned long long)arr[1],
                    (unsigned long long)arr[2], (unsigned long long)rtot);
    }
    u64 grand = kind_tot[0] + kind_tot[1] + kind_tot[2];
    std::printf("  Fam6 TOTAL: %llu (k0=%llu k1=%llu k2=%llu | W-side=%llu B-side=%llu | D0=%llu D1=%llu D2=%llu D3=%llu)\n",
                (unsigned long long)grand, (unsigned long long)kind_tot[0], (unsigned long long)kind_tot[1],
                (unsigned long long)kind_tot[2], (unsigned long long)w_side, (unsigned long long)b_side,
                (unsigned long long)depth_tot[0], (unsigned long long)depth_tot[1],
                (unsigned long long)depth_tot[2], (unsigned long long)depth_tot[3]);
    std::printf("  [V7 target: 94214 (k0=54296 k1=32954 k2=6964 | W=47128 B=47086 | D0=31528 D1=57644 D2=3298 D3=1744)]\n\n");
}

// ============================================================================
// MODULE 4: Fam4 (X10a_CHK = 179,982) + Fam3 Reg-I (X3a/X3c = 1,432,192)
// ============================================================================

static void run_module4_fam4_and_fam3_reg1() {
    std::printf("=== MODULE 4: Fam4 (X10a_CHK = 179,982) & Fam3 Reg-I (X3a/X3c = 1,432,192) ===\n");
    auto wframes = build_white_reg1_frames();

    // --- PART 4A: Fam4 (X10a_CHK: WN2 x BN2(d6/f6)+, all 3 Black outer pawns home, BK=BQ=1) ---
    u64 f4_d0[2][2][2] = {}; // [sq_idx: 0=d6,1=f6][bn: 0,1][side: 0=W,1=B]
    u64 f4_c7d6[2][2] = {}, f4_e7d6[2][2] = {}, f4_e7f6[2][2] = {}, f4_g7f6[2][2] = {};

    for (const auto &wf : wframes) {
        // In u, |B_N(u)| = 2 - wf.caps >= 1 (since BN2 is captured!), so wf.caps <= 1, bn_rem = 1 - wf.caps in {0, 1}!
        if (wf.caps > 1) continue;
        int bn_rem = 1 - wf.caps;
        int trap_w = (wf.seal_a == 1) + (wf.seal_h == 1);
        int trap_b = (wf.seal_a == 2) + (wf.seal_h == 2);
        int free_w = 2 - trap_w;
        int free_b = bn_rem - trap_b;
        if (free_w < 1 || free_b < 0) continue;

        for (u8 qd8 = 0; qd8 <= 1; ++qd8)
        for (u8 bf8 = 0; bf8 <= 1; ++bf8) {
            CleanBoard base{};
            std::memset(base.b, EMPTY, 64);
            for (int f : {1,2,3,4,6}) { base.b[sq_of(f,1)] = WP; base.b[sq_of(f,6)] = BP; }
            base.b[sq_of(2,0)] = WB; base.b[wf.k_sq] = WK;
            if (wf.qd1) base.b[sq_of(3,0)] = WQ;
            if (wf.bf1) base.b[sq_of(5,0)] = WB;
            base.b[wf.ra_sq] = WR; base.b[wf.rh_sq] = WR;
            base.b[wf.a_sq] = WP; base.b[wf.f_sq] = WP; base.b[wf.h_sq] = WP;
            if (wf.seal_a == 1) base.b[sq_of(0,0)] = WN;
            else if (wf.seal_a == 2) base.b[sq_of(0,0)] = BN;
            if (wf.seal_h == 1) base.b[sq_of(7,0)] = WN;
            else if (wf.seal_h == 2) base.b[sq_of(7,0)] = BN;

            base.b[sq_of(2,7)] = BB; base.b[sq_of(4,7)] = BK;
            base.b[sq_of(0,7)] = BR; base.b[sq_of(7,7)] = BR;
            base.b[sq_of(0,6)] = BP; base.b[sq_of(5,6)] = BP; base.b[sq_of(7,6)] = BP; // a7, f7, h7 all home!
            if (qd8) base.b[sq_of(3,7)] = BQ;
            if (bf8) base.b[sq_of(5,7)] = BB;
            base.cr = u8(wf.cr_w | 12);
            base.ep = -1;
            base.stm = 1;

            u64 base_occ = 0;
            for (int s = 0; s < 64; ++s) if (base.b[s] != EMPTY) base_occ |= (1ULL << s);
            u64 wk_atk = KNIGHT_ATK[wf.k_sq];
            const int D6 = sq_of(3,5), F6 = sq_of(5,5);

            std::vector<int> emp_w, emp_b;
            for (int s = 0; s < 64; ++s) {
                if ((base_occ >> s) & 1) continue;
                if (s != D6 && s != F6) emp_w.push_back(s);
                if (!((wk_atk >> s) & 1)) emp_b.push_back(s);
            }

            for (int ci = 0; ci < 2; ++ci) {
                int chk_sq = (ci == 0) ? D6 : F6;
                auto eval_f4 = [&](int wn1_sq, int bn1_sq) {
                    u64 occ_no_chk = base_occ;
                    if (wn1_sq >= 0) occ_no_chk |= (1ULL << wn1_sq);
                    if (bn1_sq >= 0) occ_no_chk |= (1ULL << bn1_sq);
                    if (bn1_sq >= 0) {
                        if (KNIGHT_ATK[bn1_sq] & ~(occ_no_chk | wk_atk)) return;
                    }
                    // Build predecessor u (BN2 on chk_sq, WN2 on empty neighbor of chk_sq, stm=0)
                    int orig_p = -1;
                    for (int j = 0; j < KNIGHT_DEG[chk_sq]; ++j) {
                        int cand = KNIGHT_NBR[chk_sq][j];
                        if (!((occ_no_chk >> cand) & 1)) { orig_p = cand; break; }
                    }
                    assert(orig_p >= 0);
                    CleanBoard u = base;
                    if (wn1_sq >= 0) u.b[wn1_sq] = WN;
                    if (bn1_sq >= 0) u.b[bn1_sq] = BN;
                    u.b[chk_sq] = BN;
                    u.b[orig_p] = WN;
                    u.stm = 0;
                    int ph = phi_ext(u);

                    f4_d0[ci][bn_rem][ph]++;
                    if (ci == 0) {
                        if (qd8 == 0) f4_c7d6[bn_rem][ph]++;
                        if (qd8 == 0 && bf8 == 0) f4_e7d6[bn_rem][ph]++;
                    } else {
                        if (bf8 == 0) f4_g7f6[bn_rem][ph]++;
                        if (qd8 == 0 && bf8 == 0) f4_e7f6[bn_rem][ph]++;
                    }
                };

                if (free_w == 1) {
                    if (free_b == 0) eval_f4(-1, -1);
                    else {
                        for (int b0 : emp_b) if (b0 != chk_sq) eval_f4(-1, b0);
                    }
                } else {
                    if (free_b == 0) {
                        for (int w1 : emp_w) eval_f4(w1, -1);
                    } else {
                        for (int b0 : emp_b) {
                            if (b0 == chk_sq) continue;
                            u64 free_n = KNIGHT_ATK[b0] & ~(base_occ | wk_atk);
                            int deg = __builtin_popcountll(free_n);
                            if (deg == 0) {
                                for (int w1 : emp_w) if (w1 != b0) eval_f4(w1, b0);
                            } else if (deg == 1) {
                                int w1 = __builtin_ctzll(free_n);
                                if (w1 != D6 && w1 != F6 && w1 != b0) eval_f4(w1, b0);
                            }
                        }
                    }
                }
            }
        }
    }

    u64 f4_w = 0, f4_b = 0;
    for (int bn = 0; bn < 2; ++bn) {
        f4_w += f4_d0[0][bn][0] + f4_d0[1][bn][0] + f4_c7d6[bn][0] + f4_e7d6[bn][0] + f4_e7f6[bn][0] + f4_g7f6[bn][0];
        f4_b += f4_d0[0][bn][1] + f4_d0[1][bn][1] + f4_c7d6[bn][1] + f4_e7d6[bn][1] + f4_e7f6[bn][1] + f4_g7f6[bn][1];
    }
    std::printf("  Fam4 D0_d6:   bn0=%llu  bn1=%llu [V7: 35216 / 15812]\n",
                (unsigned long long)(f4_d0[0][0][0]+f4_d0[0][0][1]), (unsigned long long)(f4_d0[0][1][0]+f4_d0[0][1][1]));
    std::printf("  Fam4 D0_f6:   bn0=%llu  bn1=%llu [V7: 35216 / 15812]\n",
                (unsigned long long)(f4_d0[1][0][0]+f4_d0[1][0][1]), (unsigned long long)(f4_d0[1][1][0]+f4_d0[1][1][1]));
    std::printf("  Fam4 c7xd6:   bn0=%llu  bn1=%llu [V7: 17852 / 8008]\n",
                (unsigned long long)(f4_c7d6[0][0]+f4_c7d6[0][1]), (unsigned long long)(f4_c7d6[1][0]+f4_c7d6[1][1]));
    std::printf("  Fam4 e7xd6:   bn0=%llu  bn1=%llu [V7: 9048 / 4055]\n",
                (unsigned long long)(f4_e7d6[0][0]+f4_e7d6[0][1]), (unsigned long long)(f4_e7d6[1][0]+f4_e7d6[1][1]));
    std::printf("  Fam4 e7xf6:   bn0=%llu  bn1=%llu [V7: 9048 / 4055]\n",
                (unsigned long long)(f4_e7f6[0][0]+f4_e7f6[0][1]), (unsigned long long)(f4_e7f6[1][0]+f4_e7f6[1][1]));
    std::printf("  Fam4 g7xf6:   bn0=%llu  bn1=%llu [V7: 17852 / 8008]\n",
                (unsigned long long)(f4_g7f6[0][0]+f4_g7f6[0][1]), (unsigned long long)(f4_g7f6[1][0]+f4_g7f6[1][1]));
    std::printf("  Fam4 TOTAL:   %llu (W-side=%llu B-side=%llu) [V7 target: 179982 | W=89900 B=90082]\n\n",
                (unsigned long long)(f4_w + f4_b), (unsigned long long)f4_w, (unsigned long long)f4_b);

    // --- PART 4B: Fam3 Reg-I (X3a: c7c6, e7e6, g7g6; X3c: c7xb6, g7xh6, check-evasion e7xd6/e7xf6/g7xf6) ---
    // Black is starved in v (BK=BQ=1, all surviving B_N trapped in v AFTER the inner pawn move! Including self-sealing!),
    // AND Black outer pawns {a7,f7,h7} are all HOME (if Black moved an outer pawn, early inner push pairs!).
    // Wait: can Black have captured a White knight (`|W_N| < 2`)? NO, because Black outer pawns are ALL HOME (`0` B caps => `|W_N| = 2`)!
    // Wait: in X3a (`c7c6, e7e6, g7g6`), `|W_N| = 2` in v!
    // In X3c (`c7xb6, g7xh6, e7xd6, e7xf6, g7xf6`), Black's inner pawn CAPTURED a White knight, so `|W_N(v)| = 1`!
    // Check: in X3a/X3c, `v` has `stm = W` (Black just moved!), and we need `u` (before Black's move, `stm = B`) to be REACHABLE!
    // Wait: in `u`, `stm = B`, so White moved LAST to reach `u` (White must have >= 1 legal retraction in `u`, i.e., `u` is not a C_ext GoE!).
    u64 x3a[3][3][2] = {}; // [move: 0=c7c6, 1=e7e6, 2=g7g6][bn: 0,1,2][side: 0=W,1=B]
    u64 x3c_nb[2][3][2] = {}; // [0=c7b6, 1=g7h6][bn: 0,1,2][side]
    u64 x3c_chk[4][3][2] = {}; // [0=c7d6, 1=e7d6, 2=e7f6, 3=g7f6][bn: 0,1,2][side]

    #pragma omp parallel
    {
        u64 lx3a[3][3][2] = {};
        u64 lx3c_nb[2][3][2] = {};
        u64 lx3c_chk[4][3][2] = {};

        #pragma omp for schedule(dynamic, 1)
        for (size_t wi = 0; wi < wframes.size(); ++wi) {
            const auto &wf = wframes[wi];
            int bn = 2 - wf.caps;
            int trap_w = (wf.seal_a == 1) + (wf.seal_h == 1);
            int trap_b = (wf.seal_a == 2) + (wf.seal_h == 2);
            int free_w_x3a = 2 - trap_w;
            int free_b = bn - trap_b;
            if (free_b < 0) continue;

            for (u8 qd8 = 0; qd8 <= 1; ++qd8)
            for (u8 bf8 = 0; bf8 <= 1; ++bf8) {
                if (qd8 && bf8) continue; // at least 1 dead Black slider required!

                CleanBoard base_u{};
                std::memset(base_u.b, EMPTY, 64);
                for (int f : {1,2,3,4,6}) { base_u.b[sq_of(f,1)] = WP; base_u.b[sq_of(f,6)] = BP; }
                base_u.b[sq_of(2,0)] = WB; base_u.b[wf.k_sq] = WK;
                if (wf.qd1) base_u.b[sq_of(3,0)] = WQ;
                if (wf.bf1) base_u.b[sq_of(5,0)] = WB;
                base_u.b[wf.ra_sq] = WR; base_u.b[wf.rh_sq] = WR;
                base_u.b[wf.a_sq] = WP; base_u.b[wf.f_sq] = WP; base_u.b[wf.h_sq] = WP;
                if (wf.seal_a == 1) base_u.b[sq_of(0,0)] = WN;
                else if (wf.seal_a == 2) base_u.b[sq_of(0,0)] = BN;
                if (wf.seal_h == 1) base_u.b[sq_of(7,0)] = WN;
                else if (wf.seal_h == 2) base_u.b[sq_of(7,0)] = BN;

                base_u.b[sq_of(2,7)] = BB; base_u.b[sq_of(4,7)] = BK;
                base_u.b[sq_of(0,7)] = BR; base_u.b[sq_of(7,7)] = BR;
                base_u.b[sq_of(0,6)] = BP; base_u.b[sq_of(5,6)] = BP; base_u.b[sq_of(7,6)] = BP;
                if (qd8) base_u.b[sq_of(3,7)] = BQ;
                if (bf8) base_u.b[sq_of(5,7)] = BB;
                base_u.cr = u8(wf.cr_w | 12);
                base_u.ep = -1;
                base_u.stm = 1; // BTM in u (before Black's X3a/X3c move)

                u64 wk_atk = KNIGHT_ATK[wf.k_sq];
                const int D6 = sq_of(3,5), F6 = sq_of(5,5);

                // Helper: check if White has >= 1 legal retraction into u (not a White-frozen GoE in C_ext!)
                // Wait: in u (stm=B), White just moved! If White has a mobile free knight (not checking Ke8? wait: if check-free, any empty neighbor not checking Ke8; if in-check, checking knight has an empty non-chk neighbor!), OR unsealed rook/king/pawn/seal retraction, u is NOT InDeg0!
                auto white_has_retraction_in_u = [&](u64 occ_u, int wn_cnt, const int *wn_sq, int chk_wn_sq) -> bool {
                    u64 bk_atk = KNIGHT_ATK[sq_of(4, 7)];
                    if (chk_wn_sq >= 0) {
                        for (int j = 0; j < KNIGHT_DEG[chk_wn_sq]; ++j) {
                            int to = KNIGHT_NBR[chk_wn_sq][j];
                            if (!((occ_u >> to) & 1) && !((bk_atk >> to) & 1)) return true;
                        }
                        return false;
                    }
                    // Free W knights
                    for (int i = 0; i < wn_cnt; ++i) {
                        int sq = wn_sq[i];
                        for (int j = 0; j < KNIGHT_DEG[sq]; ++j) {
                            int to = KNIGHT_NBR[sq][j];
                            if (!((occ_u >> to) & 1) && !((bk_atk >> to) & 1)) return true;
                        }
                    }
                    // White outer pawns moved off home -> can retract if home square (or previous diag square) empty!
                    if (wf.a_sq != sq_of(0,1)) {
                        int prev = (wf.a_sq == sq_of(0,2) || wf.a_sq == sq_of(1,2)) ? sq_of(0,1) : sq_of(1,2);
                        if (!((occ_u >> prev) & 1)) return true;
                    }
                    if (wf.f_sq != sq_of(5,1)) {
                        int prev = (wf.f_sq == sq_of(3,3)) ? sq_of(4,2) : sq_of(5,1);
                        if (!((occ_u >> prev) & 1)) return true;
                    }
                    if (wf.h_sq != sq_of(7,1)) {
                        int prev = (wf.h_sq == sq_of(5,3)) ? sq_of(6,2) : sq_of(7,1);
                        if (!((occ_u >> prev) & 1)) return true;
                    }
                    // Unsealed rooks if cr_w bit is 0
                    if (!(wf.cr_w & 2) && wf.seal_a == 0) {
                        if (wf.ra_sq == sq_of(0,0)) {
                            if (!((occ_u >> sq_of(1,0)) & 1)) return true;
                            if (wf.a_sq == sq_of(0,2) && !((occ_u >> sq_of(0,1)) & 1)) return true;
                        } else {
                            if (!((occ_u >> sq_of(0,0)) & 1)) return true;
                        }
                    }
                    if (!(wf.cr_w & 1) && wf.seal_h == 0) {
                        if (wf.rh_sq == sq_of(7,0)) {
                            if (!((occ_u >> sq_of(6,0)) & 1)) return true;
                            if (wf.h_sq == sq_of(7,2) && !((occ_u >> sq_of(7,1)) & 1)) return true;
                        } else {
                            if (!((occ_u >> sq_of(7,0)) & 1)) return true;
                        }
                    }
                    // King if cr_w == 0 and Qd1 dead
                    if (wf.cr_w == 0 && wf.qd1 == 0) {
                        int ok = (wf.k_sq == sq_of(4,0)) ? sq_of(3,0) : sq_of(4,0);
                        // check ok not occupied and not attacked by BN (note in u stm=B so BN can't be on ok's atk unless... check!)
                        if (!((occ_u >> ok) & 1)) return true;
                    }
                    return false;
                };

                // --- X3a: 0=c7c6 (qd8==0), 1=e7e6 (qd8==0 && bf8==0), 2=g7g6 (bf8==0) ---
                static const int x3a_from[3] = {sq_of(2,6), sq_of(4,6), sq_of(6,6)};
                static const int x3a_to[3]   = {sq_of(2,5), sq_of(4,5), sq_of(6,5)};
                for (int mi = 0; mi < 3; ++mi) {
                    if (mi == 0 && qd8 != 0) continue;
                    if (mi == 1 && (qd8 != 0 || bf8 != 0)) continue;
                    if (mi == 2 && bf8 != 0) continue;

                    CleanBoard base_v = base_u;
                    base_v.b[x3a_from[mi]] = EMPTY;
                    base_v.b[x3a_to[mi]] = BP;
                    base_v.stm = 0; // WTM in v

                    u64 occ_v0 = 0;
                    for (int s = 0; s < 64; ++s) if (base_v.b[s] != EMPTY) occ_v0 |= (1ULL << s);
                    // Wait: in u (before move), x3a_to[mi] MUST be empty (already occupied by BP in v),
                    // AND x3a_from[mi] was occupied by BP in u (so no knight can sit on x3a_from[mi] in v!).
                    // Also in u (stm=B), no WN can check Ke8 ({d6, f6}) because X3a is a QUIET push (can't evade knight check!).
                    u64 forbid_k = occ_v0 | (1ULL << x3a_from[mi]);

                    std::vector<int> emp_w, emp_b;
                    for (int s = 0; s < 64; ++s) {
                        if ((forbid_k >> s) & 1) continue;
                        if (s != D6 && s != F6) emp_w.push_back(s);
                        if (!((wk_atk >> s) & 1)) emp_b.push_back(s);
                    }

                    auto test_x3a = [&](int nw, const int *wsq, int nb, const int *bsq) {
                        u64 occ_v = occ_v0;
                        for (int i = 0; i < nw; ++i) occ_v |= (1ULL << wsq[i]);
                        for (int i = 0; i < nb; ++i) occ_v |= (1ULL << bsq[i]);
                        // All free BNs MUST be trapped in v (occ_v | wk_atk)!
                        for (int i = 0; i < nb; ++i) {
                            if (KNIGHT_ATK[bsq[i]] & ~(occ_v | wk_atk)) return;
                        }
                        // Check u is not a White-frozen GoE!
                        u64 occ_u = (occ_v ^ (1ULL << x3a_to[mi])) | (1ULL << x3a_from[mi]);
                        if (!white_has_retraction_in_u(occ_u, nw, wsq, -1)) return;
                        // Compute Phi_ext(u)
                        CleanBoard u = base_u;
                        for (int i = 0; i < nw; ++i) u.b[wsq[i]] = WN;
                        for (int i = 0; i < nb; ++i) u.b[bsq[i]] = BN;
                        int ph = phi_ext(u);
                        lx3a[mi][bn][ph]++;
                    };

                    if (free_b == 0) {
                        if (free_w_x3a == 0) test_x3a(0, nullptr, 0, nullptr);
                        else if (free_w_x3a == 1) {
                            for (int w0 : emp_w) test_x3a(1, &w0, 0, nullptr);
                        } else {
                            for (size_t i = 0; i < emp_w.size(); ++i)
                                for (size_t j = i + 1; j < emp_w.size(); ++j) {
                                    int ws[2] = {emp_w[i], emp_w[j]};
                                    test_x3a(2, ws, 0, nullptr);
                                }
                        }
                    } else if (free_b == 1) {
                        for (int b0 : emp_b) {
                            u64 need = KNIGHT_ATK[b0] & ~(occ_v0 | wk_atk);
                            int nd = __builtin_popcountll(need);
                            if (nd > free_w_x3a) continue;
                            if (free_w_x3a == 0) {
                                test_x3a(0, nullptr, 1, &b0);
                            } else if (free_w_x3a == 1) {
                                if (nd == 0) {
                                    for (int w0 : emp_w) if (w0 != b0) test_x3a(1, &w0, 1, &b0);
                                } else {
                                    int w0 = __builtin_ctzll(need);
                                    if (!((forbid_k >> w0) & 1) && w0 != D6 && w0 != F6 && w0 != b0)
                                        test_x3a(1, &w0, 1, &b0);
                                }
                            } else { // free_w_x3a == 2
                                if (nd == 0) {
                                    for (size_t i = 0; i < emp_w.size(); ++i) if (emp_w[i] != b0)
                                        for (size_t j = i + 1; j < emp_w.size(); ++j) if (emp_w[j] != b0) {
                                            int ws[2] = {emp_w[i], emp_w[j]};
                                            test_x3a(2, ws, 1, &b0);
                                        }
                                } else if (nd == 1) {
                                    int req = __builtin_ctzll(need);
                                    if (!((forbid_k >> req) & 1) && req != D6 && req != F6 && req != b0) {
                                        for (int w1 : emp_w) if (w1 != b0 && w1 != req) {
                                            int ws[2] = {req, w1};
                                            test_x3a(2, ws, 1, &b0);
                                        }
                                    }
                                } else { // nd == 2
                                    int r0 = __builtin_ctzll(need);
                                    int r1 = __builtin_ctzll(need & (need - 1));
                                    if (!((forbid_k >> r0) & 1) && !((forbid_k >> r1) & 1)
                                        && r0 != D6 && r0 != F6 && r1 != D6 && r1 != F6 && r0 != b0 && r1 != b0) {
                                        int ws[2] = {r0, r1};
                                        test_x3a(2, ws, 1, &b0);
                                    }
                                }
                            }
                        }
                    } else { // free_b == 2 (wf.caps == 0 => trap_w == 0, free_w_x3a == 2!)
                        assert(free_w_x3a == 2);
                        std::vector<int> cand_b;
                        for (int b0 : emp_b) {
                            if (__builtin_popcountll(KNIGHT_ATK[b0] & ~(occ_v0 | wk_atk)) <= 3) cand_b.push_back(b0);
                        }
                        for (size_t i = 0; i < cand_b.size(); ++i)
                            for (size_t j = i + 1; j < cand_b.size(); ++j) {
                                int b0 = cand_b[i], b1 = cand_b[j];
                                u64 occ_b = occ_v0 | (1ULL << b0) | (1ULL << b1) | wk_atk;
                                u64 need = (KNIGHT_ATK[b0] | KNIGHT_ATK[b1]) & ~occ_b;
                                int nd = __builtin_popcountll(need);
                                if (nd > 2) continue;
                                int bs[2] = {b0, b1};
                                if (nd == 0) {
                                    for (size_t a = 0; a < emp_w.size(); ++a) if (emp_w[a] != b0 && emp_w[a] != b1)
                                        for (size_t c = a + 1; c < emp_w.size(); ++c) if (emp_w[c] != b0 && emp_w[c] != b1) {
                                            int ws[2] = {emp_w[a], emp_w[c]};
                                            test_x3a(2, ws, 2, bs);
                                        }
                                } else if (nd == 1) {
                                    int req = __builtin_ctzll(need);
                                    if (!((forbid_k >> req) & 1) && req != D6 && req != F6 && req != b0 && req != b1) {
                                        for (int w1 : emp_w) if (w1 != b0 && w1 != b1 && w1 != req) {
                                            int ws[2] = {req, w1};
                                            test_x3a(2, ws, 2, bs);
                                        }
                                    }
                                } else {
                                    int r0 = __builtin_ctzll(need);
                                    int r1 = __builtin_ctzll(need & (need - 1));
                                    if (!((forbid_k >> r0) & 1) && !((forbid_k >> r1) & 1)
                                        && r0 != D6 && r0 != F6 && r1 != D6 && r1 != F6
                                        && r0 != b0 && r0 != b1 && r1 != b0 && r1 != b1) {
                                        int ws[2] = {r0, r1};
                                        test_x3a(2, ws, 2, bs);
                                    }
                                }
                            }
                    }
                }

                // --- X3c non-check: 0=c7xb6 (qd8==0), 1=g7xh6 (bf8==0) ---
                // Black captures 1 free White knight on b6/h6, leaving free_w_x3c = free_w_x3a - 1 >= 0!
                int free_w_x3c = free_w_x3a - 1;
                if (free_w_x3c >= 0) {
                    static const int nb_from[2] = {sq_of(2,6), sq_of(6,6)};
                    static const int nb_to[2]   = {sq_of(1,5), sq_of(7,5)};
                    for (int ci = 0; ci < 2; ++ci) {
                        if (ci == 0 && qd8 != 0) continue;
                        if (ci == 1 && bf8 != 0) continue;
                        CleanBoard base_v = base_u;
                        base_v.b[nb_from[ci]] = EMPTY;
                        base_v.b[nb_to[ci]] = BP;
                        base_v.stm = 0;

                        u64 occ_v0 = 0;
                        for (int s = 0; s < 64; ++s) if (base_v.b[s] != EMPTY) occ_v0 |= (1ULL << s);
                        u64 forbid_k = occ_v0 | (1ULL << nb_from[ci]);

                        std::vector<int> emp_w, emp_b;
                        for (int s = 0; s < 64; ++s) {
                            if ((forbid_k >> s) & 1) continue;
                            if (s != D6 && s != F6) emp_w.push_back(s);
                            if (!((wk_atk >> s) & 1)) emp_b.push_back(s);
                        }

                        auto test_x3c_nb = [&](int nw, const int *wsq, int nb, const int *bsq) {
                            u64 occ_v = occ_v0;
                            for (int i = 0; i < nw; ++i) occ_v |= (1ULL << wsq[i]);
                            for (int i = 0; i < nb; ++i) occ_v |= (1ULL << bsq[i]);
                            for (int i = 0; i < nb; ++i) {
                                if (KNIGHT_ATK[bsq[i]] & ~(occ_v | wk_atk)) return;
                            }
                            u64 occ_u = occ_v | (1ULL << nb_from[ci]); // nb_to[ci] had WN in u, so same occupancy + nb_from!
                            int u_wsq[2];
                            int u_nw = 0;
                            for (int i = 0; i < nw; ++i) u_wsq[u_nw++] = wsq[i];
                            u_wsq[u_nw++] = nb_to[ci];
                            if (!white_has_retraction_in_u(occ_u, u_nw, u_wsq, -1)) return;
                            CleanBoard u = base_u;
                            for (int i = 0; i < u_nw; ++i) u.b[u_wsq[i]] = WN;
                            for (int i = 0; i < nb; ++i) u.b[bsq[i]] = BN;
                            int ph = phi_ext(u);
                            lx3c_nb[ci][bn][ph]++;
                        };

                        if (free_b == 0) {
                            if (free_w_x3c == 0) test_x3c_nb(0, nullptr, 0, nullptr);
                            else { for (int w0 : emp_w) test_x3c_nb(1, &w0, 0, nullptr); }
                        } else if (free_b == 1) {
                            for (int b0 : emp_b) {
                                u64 need = KNIGHT_ATK[b0] & ~(occ_v0 | wk_atk);
                                int nd = __builtin_popcountll(need);
                                if (nd > free_w_x3c) continue;
                                if (free_w_x3c == 0) test_x3c_nb(0, nullptr, 1, &b0);
                                else if (nd == 0) { for (int w0 : emp_w) if (w0 != b0) test_x3c_nb(1, &w0, 1, &b0); }
                                else {
                                    int w0 = __builtin_ctzll(need);
                                    if (!((forbid_k >> w0) & 1) && w0 != D6 && w0 != F6 && w0 != b0) test_x3c_nb(1, &w0, 1, &b0);
                                }
                            }
                        } else { // free_b == 2, free_w_x3c == 1
                            std::vector<int> cand_b;
                            for (int b0 : emp_b) if (__builtin_popcountll(KNIGHT_ATK[b0] & ~(occ_v0 | wk_atk)) <= 2) cand_b.push_back(b0);
                            for (size_t i = 0; i < cand_b.size(); ++i)
                                for (size_t j = i + 1; j < cand_b.size(); ++j) {
                                    int b0 = cand_b[i], b1 = cand_b[j];
                                    u64 occ_b = occ_v0 | (1ULL << b0) | (1ULL << b1) | wk_atk;
                                    u64 need = (KNIGHT_ATK[b0] | KNIGHT_ATK[b1]) & ~occ_b;
                                    int nd = __builtin_popcountll(need);
                                    if (nd > 1) continue;
                                    int bs[2] = {b0, b1};
                                    if (nd == 0) { for (int w0 : emp_w) if (w0 != b0 && w0 != b1) test_x3c_nb(1, &w0, 2, bs); }
                                    else {
                                        int w0 = __builtin_ctzll(need);
                                        if (!((forbid_k >> w0) & 1) && w0 != D6 && w0 != F6 && w0 != b0 && w0 != b1) test_x3c_nb(1, &w0, 2, bs);
                                    }
                                }
                        }
                    }

                    // --- X3c check-evasion: 0=c7xd6 (qd8==0), 1=e7xd6 (qd8==0&&bf8==0), 2=e7xf6 (qd8==0&&bf8==0), 3=g7xf6 (bf8==0) ---
                    // Note: in u, WN2 just moved quietly onto d6+/f6+! So in u_prev (before WN2->d6+/f6+, stm=W),
                    // Black had just moved! Because all Black outer pawns are home & BK=BQ=1, Black MUST have had a mobile BN in u_prev!
                    // Specifically: either (a) a BN moved in u_prev AND was then trapped by WN2->d6+/f6+ or by c7xd6/e7xd6/e7xf6/g7xf6!
                    // That requires bn >= 1 AND in u_prev (with d6/f6 vacated AND pawn still on rank 7!), at least 1 BN was NOT trapped!
                    if (bn >= 1) {
                        static const int ck_from[4] = {sq_of(2,6), sq_of(4,6), sq_of(4,6), sq_of(6,6)};
                        static const int ck_to[4]   = {sq_of(3,5), sq_of(3,5), sq_of(5,5), sq_of(5,5)};
                        for (int ci = 0; ci < 4; ++ci) {
                            if (ci == 0 && qd8 != 0) continue;
                            if ((ci == 1 || ci == 2) && (qd8 != 0 || bf8 != 0)) continue;
                            if (ci == 3 && bf8 != 0) continue;
                            CleanBoard base_v = base_u;
                            base_v.b[ck_from[ci]] = EMPTY;
                            base_v.b[ck_to[ci]] = BP;
                            base_v.stm = 0;
                            u64 occ_v0 = 0;
                            for (int s = 0; s < 64; ++s) if (base_v.b[s] != EMPTY) occ_v0 |= (1ULL << s);
                            u64 forbid_k = occ_v0 | (1ULL << ck_from[ci]);

                            std::vector<int> emp_w, emp_b;
                            for (int s = 0; s < 64; ++s) {
                                if ((forbid_k >> s) & 1) continue;
                                if (s != D6 && s != F6) emp_w.push_back(s);
                                if (!((wk_atk >> s) & 1)) emp_b.push_back(s);
                            }

                            auto test_x3c_chk = [&](int nw, const int *wsq, int nb, const int *bsq) {
                                u64 occ_v = occ_v0;
                                for (int i = 0; i < nw; ++i) occ_v |= (1ULL << wsq[i]);
                                for (int i = 0; i < nb; ++i) occ_v |= (1ULL << bsq[i]);
                                // All free BNs MUST be trapped in v!
                                for (int i = 0; i < nb; ++i) {
                                    if (KNIGHT_ATK[bsq[i]] & ~(occ_v | wk_atk)) return;
                                }
                                // In u_prev (before WN2 -> ck_to[ci], so ck_to[ci] is EMPTY and ck_from[ci] has BP),
                                // we MUST have: (1) WN2 has an empty non-checking origin p adjacent to ck_to[ci], AND
                                // (2) at least one BN had a legal retraction in u_prev (otherwise u is unreachable from s0!)
                                u64 occ_u = occ_v | (1ULL << ck_from[ci]);
                                u64 occ_u_no_chk = occ_u ^ (1ULL << ck_to[ci]);
                                bool u_reachable = false;
                                u64 bk_atk = KNIGHT_ATK[sq_of(4, 7)];
                                for (int j = 0; j < KNIGHT_DEG[ck_to[ci]]; ++j) {
                                    int p_orig = KNIGHT_NBR[ck_to[ci]][j];
                                    if (((occ_u_no_chk >> p_orig) & 1) || ((bk_atk >> p_orig) & 1)) continue;
                                    u64 occ_uprev = occ_u_no_chk | (1ULL << p_orig);
                                    // Check if at least one free BN can retract in occ_uprev (to an empty sq not in wk_atk!)
                                    for (int i = 0; i < nb; ++i) {
                                        if (KNIGHT_ATK[bsq[i]] & ~(occ_uprev | wk_atk)) {
                                            u_reachable = true;
                                            break;
                                        }
                                    }
                                    if (u_reachable) break;
                                }
                                if (!u_reachable) return;

                                CleanBoard u = base_u;
                                for (int i = 0; i < nw; ++i) u.b[wsq[i]] = WN;
                                u.b[ck_to[ci]] = WN;
                                for (int i = 0; i < nb; ++i) u.b[bsq[i]] = BN;
                                int ph = phi_ext(u);
                                lx3c_chk[ci][bn][ph]++;
                            };

                            if (free_b == 1) {
                                for (int b0 : emp_b) {
                                    u64 need = KNIGHT_ATK[b0] & ~(occ_v0 | wk_atk);
                                    int nd = __builtin_popcountll(need);
                                    if (nd > free_w_x3c) continue;
                                    if (free_w_x3c == 0) test_x3c_chk(0, nullptr, 1, &b0);
                                    else if (nd == 0) { for (int w0 : emp_w) if (w0 != b0) test_x3c_chk(1, &w0, 1, &b0); }
                                    else {
                                        int w0 = __builtin_ctzll(need);
                                        if (!((forbid_k >> w0) & 1) && w0 != D6 && w0 != F6 && w0 != b0) test_x3c_chk(1, &w0, 1, &b0);
                                    }
                                }
                            } else if (free_b == 2) {
                                std::vector<int> cand_b;
                                for (int b0 : emp_b) if (__builtin_popcountll(KNIGHT_ATK[b0] & ~(occ_v0 | wk_atk)) <= 2) cand_b.push_back(b0);
                                for (size_t i = 0; i < cand_b.size(); ++i)
                                    for (size_t j = i + 1; j < cand_b.size(); ++j) {
                                        int b0 = cand_b[i], b1 = cand_b[j];
                                        u64 occ_b = occ_v0 | (1ULL << b0) | (1ULL << b1) | wk_atk;
                                        u64 need = (KNIGHT_ATK[b0] | KNIGHT_ATK[b1]) & ~occ_b;
                                        int nd = __builtin_popcountll(need);
                                        if (nd > 1) continue;
                                        int bs[2] = {b0, b1};
                                        if (nd == 0) { for (int w0 : emp_w) if (w0 != b0 && w0 != b1) test_x3c_chk(1, &w0, 2, bs); }
                                        else {
                                            int w0 = __builtin_ctzll(need);
                                            if (!((forbid_k >> w0) & 1) && w0 != D6 && w0 != F6 && w0 != b0 && w0 != b1) test_x3c_chk(1, &w0, 2, bs);
                                        }
                                    }
                            }
                        }
                    }
                }
            }
        }

        #pragma omp critical
        {
            for (int m = 0; m < 3; ++m) for (int bn = 0; bn < 3; ++bn) for (int s = 0; s < 2; ++s)
                x3a[m][bn][s] += lx3a[m][bn][s];
            for (int m = 0; m < 2; ++m) for (int bn = 0; bn < 3; ++bn) for (int s = 0; s < 2; ++s)
                x3c_nb[m][bn][s] += lx3c_nb[m][bn][s];
            for (int m = 0; m < 4; ++m) for (int bn = 0; bn < 3; ++bn) for (int s = 0; s < 2; ++s)
                x3c_chk[m][bn][s] += lx3c_chk[m][bn][s];
        }
    }

    const char *mnames[3] = {"c7c6", "e7e6", "g7g6"};
    u64 f3_r1_w = 0, f3_r1_b = 0;
    for (int m = 0; m < 3; ++m) {
        u64 b0 = x3a[m][0][0]+x3a[m][0][1], b1 = x3a[m][1][0]+x3a[m][1][1], b2 = x3a[m][2][0]+x3a[m][2][1];
        u64 mw = x3a[m][0][0]+x3a[m][1][0]+x3a[m][2][0], mb = x3a[m][0][1]+x3a[m][1][1]+x3a[m][2][1];
        f3_r1_w += mw; f3_r1_b += mb;
        std::printf("  Fam3 X3a_%s: bn0=%llu bn1=%llu bn2=%llu (W=%llu B=%llu)\n",
                    mnames[m], (unsigned long long)b0, (unsigned long long)b1, (unsigned long long)b2,
                    (unsigned long long)mw, (unsigned long long)mb);
    }
    const char *nbnames[2] = {"c7b6", "g7h6"};
    for (int m = 0; m < 2; ++m) {
        u64 b0 = x3c_nb[m][0][0]+x3c_nb[m][0][1], b1 = x3c_nb[m][1][0]+x3c_nb[m][1][1], b2 = x3c_nb[m][2][0]+x3c_nb[m][2][1];
        u64 mw = x3c_nb[m][0][0]+x3c_nb[m][1][0]+x3c_nb[m][2][0], mb = x3c_nb[m][0][1]+x3c_nb[m][1][1]+x3c_nb[m][2][1];
        f3_r1_w += mw; f3_r1_b += mb;
        std::printf("  Fam3 X3c_%s: bn0=%llu bn1=%llu bn2=%llu (W=%llu B=%llu)\n",
                    nbnames[m], (unsigned long long)b0, (unsigned long long)b1, (unsigned long long)b2,
                    (unsigned long long)mw, (unsigned long long)mb);
    }
    const char *cknames[4] = {"c7d6", "e7d6", "e7f6", "g7f6"};
    for (int m = 0; m < 4; ++m) {
        u64 b1 = x3c_chk[m][1][0]+x3c_chk[m][1][1], b2 = x3c_chk[m][2][0]+x3c_chk[m][2][1];
        u64 mw = x3c_chk[m][1][0]+x3c_chk[m][2][0], mb = x3c_chk[m][1][1]+x3c_chk[m][2][1];
        f3_r1_w += mw; f3_r1_b += mb;
        std::printf("  Fam3 X3c_%s: bn1=%llu bn2=%llu (W=%llu B=%llu)\n",
                    cknames[m], (unsigned long long)b1, (unsigned long long)b2,
                    (unsigned long long)mw, (unsigned long long)mb);
    }
    std::printf("  Fam3 Reg-I TOTAL: %llu (W=%llu B=%llu) | + Reg-II (2376) = %llu [V7 target: 1434568 (W=717610 B=716958)]\n",
                (unsigned long long)(f3_r1_w + f3_r1_b), (unsigned long long)f3_r1_w, (unsigned long long)f3_r1_b,
                (unsigned long long)(f3_r1_w + f3_r1_b + 2376));
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    init_tables();
    std::printf("Clean-Room Replication #3: V7 Pocket Vampires (OMP threads = %d)\n\n", omp_get_max_threads());
    run_module1_reg2_fam1_fam2();
    run_module2_fam5_x10c_chk();
    run_module3_fam6_b36_bfs();
    run_module4_fam4_and_fam3_reg1();
    auto t1 = std::chrono::steady_clock::now();
    std::printf("\nTotal elapsed: %.2fs\n", std::chrono::duration<double>(t1 - t0).count());
    return 0;
}
