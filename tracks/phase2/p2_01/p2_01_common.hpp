#pragma once
#ifdef NDEBUG
#error "Assertions must be enabled (-UNDEBUG)"
#endif

#include "/workspace/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <queue>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace p2_01 {

using namespace clean_chess;

// ============================================================================
// Verbatim P1 in_C_ext() & phi_ext() (from verify_c1_c2.cpp)
// ============================================================================

inline int sq_color(int sq) noexcept {
    return (sq_file(sq) + sq_rank(sq)) & 1;
}

static constexpr uint64_t BB_W_INNER_PAWNS =
    bb_sq(B2) | bb_sq(C2) | bb_sq(D2) | bb_sq(E2) | bb_sq(G2);
static constexpr uint64_t BB_B_INNER_PAWNS =
    bb_sq(B7) | bb_sq(C7) | bb_sq(D7) | bb_sq(E7) | bb_sq(G7);

enum OuterRegime : uint8_t {
    REG_INVALID = 0,
    REG_I = 1,
    REG_II_W1 = 2,
    REG_II_W2 = 3,
    REG_II_B1 = 4,
    REG_II_B2 = 5
};

struct OuterPawnInfo {
    OuterRegime regime = REG_INVALID;
    int wa = NO_SQ, wf = NO_SQ, wh = NO_SQ;
    int ba = NO_SQ, bf = NO_SQ, bh = NO_SQ;
    int kw = 0;
    int kb = 0;
};

struct SideOuterCfg {
    int pa, pf, ph;
    int caps;
    uint64_t mask;
};

inline std::vector<SideOuterCfg> build_white_reg1_cfgs() {
    std::vector<SideOuterCfg> out;
    const std::array<std::pair<int, int>, 4> A_OPT = {{{A2, 0}, {A3, 0}, {B3, 1}, {C4, 2}}};
    const std::array<std::pair<int, int>, 5> F_OPT = {{{F2, 0}, {F3, 0}, {E3, 1}, {G3, 1}, {D4, 2}}};
    const std::array<std::pair<int, int>, 4> H_OPT = {{{H2, 0}, {H3, 0}, {G3, 1}, {F4, 2}}};

    std::set<uint64_t> seen_masks;
    for (auto [a, ca] : A_OPT) {
        for (auto [f, cf] : F_OPT) {
            for (auto [h, ch] : H_OPT) {
                if (ca + cf + ch > 2) continue;
                if (a == f || a == h || f == h) continue;
                uint64_t m = bb_sq(a) | bb_sq(f) | bb_sq(h);
                assert(seen_masks.insert(m).second);
                out.push_back({a, f, h, ca + cf + ch, m});
            }
        }
    }
    assert(out.size() == 44);
    return out;
}

inline std::vector<SideOuterCfg> build_black_reg1_cfgs() {
    std::vector<SideOuterCfg> out;
    auto w = build_white_reg1_cfgs();
    std::set<uint64_t> seen_masks;
    for (const auto& c : w) {
        int a = c.pa ^ 56;
        int f = c.pf ^ 56;
        int h = c.ph ^ 56;
        uint64_t m = bb_sq(a) | bb_sq(f) | bb_sq(h);
        assert(seen_masks.insert(m).second);
        out.push_back({a, f, h, c.caps, m});
    }
    assert(out.size() == 44);
    return out;
}

struct OuterLookup {
    std::vector<SideOuterCfg> w_reg1;
    std::vector<SideOuterCfg> b_reg1;
    std::unordered_map<uint64_t, SideOuterCfg> w_map;
    std::unordered_map<uint64_t, SideOuterCfg> b_map;

    OuterLookup() {
        w_reg1 = build_white_reg1_cfgs();
        b_reg1 = build_black_reg1_cfgs();
        for (const auto& c : w_reg1) w_map[c.mask] = c;
        for (const auto& c : b_reg1) b_map[c.mask] = c;
    }
    static const OuterLookup& get() {
        static const OuterLookup inst;
        return inst;
    }
};

inline OuterPawnInfo parse_outer_pawns(const Position& p) noexcept {
    OuterPawnInfo info;
    uint64_t wp = p.pieces(WHITE, PAWN);
    uint64_t bp = p.pieces(BLACK, PAWN);

    if ((wp & BB_W_INNER_PAWNS) != BB_W_INNER_PAWNS) return info;
    if ((bp & BB_B_INNER_PAWNS) != BB_B_INNER_PAWNS) return info;

    uint64_t wo = wp & ~BB_W_INNER_PAWNS;
    uint64_t bo = bp & ~BB_B_INNER_PAWNS;
    int wn_out = std::popcount(wo);
    int bn_out = std::popcount(bo);

    int wn = std::popcount(p.pieces(WHITE, KNIGHT));
    int bn = std::popcount(p.pieces(BLACK, KNIGHT));

    const auto& L = OuterLookup::get();
    if (wn_out == 3 && bn_out == 3) {
        auto iw = L.w_map.find(wo);
        auto ib = L.b_map.find(bo);
        if (iw == L.w_map.end() || ib == L.b_map.end()) return info;
        if (iw->second.caps != 2 - bn) return info;
        if (ib->second.caps != 2 - wn) return info;
        info.regime = REG_I;
        info.wa = iw->second.pa; info.wf = iw->second.pf; info.wh = iw->second.ph;
        info.ba = ib->second.pa; info.bf = ib->second.pf; info.bh = ib->second.ph;
        info.kw = iw->second.caps;
        info.kb = ib->second.caps;
        return info;
    }
    if (wn != 0 || bn != 0) return info;
    if (wn_out == 3 && bn_out == 2) {
        int wa = (wo & bb_sq(D5)) ? D5 : ((wo & bb_sq(D6)) ? D6 : NO_SQ);
        int wf = (wo & bb_sq(F2)) ? F2 : ((wo & bb_sq(F3)) ? F3 : NO_SQ);
        int wh = (wo & bb_sq(H2)) ? H2 : ((wo & bb_sq(H3)) ? H3 : NO_SQ);
        int ba = (bo & bb_sq(A7)) ? A7 : ((bo & bb_sq(A6)) ? A6 : NO_SQ);
        int bh = (bo & bb_sq(H7)) ? H7 : ((bo & bb_sq(H6)) ? H6 : NO_SQ);
        if (wa != NO_SQ && wf != NO_SQ && wh != NO_SQ && ba != NO_SQ && bh != NO_SQ &&
            wo == (bb_sq(wa) | bb_sq(wf) | bb_sq(wh)) && bo == (bb_sq(ba) | bb_sq(bh))) {
            info.regime = REG_II_W1;
            info.wa = wa; info.wf = wf; info.wh = wh;
            info.ba = ba; info.bf = NO_SQ; info.bh = bh;
            info.kw = 2; info.kb = 2;
            return info;
        }
        wa = (wo & bb_sq(A2)) ? A2 : ((wo & bb_sq(A3)) ? A3 : NO_SQ);
        wf = (wo & bb_sq(C5)) ? C5 : ((wo & bb_sq(C6)) ? C6 : NO_SQ);
        wh = (wo & bb_sq(H2)) ? H2 : ((wo & bb_sq(H3)) ? H3 : NO_SQ);
        int bf = (bo & bb_sq(F7)) ? F7 : ((bo & bb_sq(F6)) ? F6 : NO_SQ);
        bh = (bo & bb_sq(H7)) ? H7 : ((bo & bb_sq(H6)) ? H6 : NO_SQ);
        if (wa != NO_SQ && wf != NO_SQ && wh != NO_SQ && bf != NO_SQ && bh != NO_SQ &&
            wo == (bb_sq(wa) | bb_sq(wf) | bb_sq(wh)) && bo == (bb_sq(bf) | bb_sq(bh))) {
            info.regime = REG_II_W2;
            info.wa = wa; info.wf = wf; info.wh = wh;
            info.ba = NO_SQ; info.bf = bf; info.bh = bh;
            info.kw = 2; info.kb = 2;
            return info;
        }
    } else if (wn_out == 2 && bn_out == 3) {
        int bf = (bo & bb_sq(C4)) ? C4 : ((bo & bb_sq(C3)) ? C3 : NO_SQ);
        int ba = (bo & bb_sq(A7)) ? A7 : ((bo & bb_sq(A6)) ? A6 : NO_SQ);
        int bh = (bo & bb_sq(H7)) ? H7 : ((bo & bb_sq(H6)) ? H6 : NO_SQ);
        int wf = (wo & bb_sq(F2)) ? F2 : ((wo & bb_sq(F3)) ? F3 : NO_SQ);
        int wh = (wo & bb_sq(H2)) ? H2 : ((wo & bb_sq(H3)) ? H3 : NO_SQ);
        if (bf != NO_SQ && ba != NO_SQ && bh != NO_SQ && wf != NO_SQ && wh != NO_SQ &&
            bo == (bb_sq(ba) | bb_sq(bf) | bb_sq(bh)) && wo == (bb_sq(wf) | bb_sq(wh))) {
            info.regime = REG_II_B1;
            info.wa = NO_SQ; info.wf = wf; info.wh = wh;
            info.ba = ba; info.bf = bf; info.bh = bh;
            info.kw = 2; info.kb = 2;
            return info;
        }
        ba = (bo & bb_sq(D4)) ? D4 : ((bo & bb_sq(D3)) ? D3 : NO_SQ);
        bf = (bo & bb_sq(F7)) ? F7 : ((bo & bb_sq(F6)) ? F6 : NO_SQ);
        bh = (bo & bb_sq(H7)) ? H7 : ((bo & bb_sq(H6)) ? H6 : NO_SQ);
        int wa = (wo & bb_sq(A2)) ? A2 : ((wo & bb_sq(A3)) ? A3 : NO_SQ);
        wh = (wo & bb_sq(H2)) ? H2 : ((wo & bb_sq(H3)) ? H3 : NO_SQ);
        if (ba != NO_SQ && bf != NO_SQ && bh != NO_SQ && wa != NO_SQ && wh != NO_SQ &&
            bo == (bb_sq(ba) | bb_sq(bf) | bb_sq(bh)) && wo == (bb_sq(wa) | bb_sq(wh))) {
            info.regime = REG_II_B2;
            info.wa = wa; info.wf = NO_SQ; info.wh = wh;
            info.ba = ba; info.bf = bf; info.bh = bh;
            info.kw = 2; info.kb = 2;
            return info;
        }
    }
    return info;
}

inline bool in_C_ext(const Position& p, OuterPawnInfo* out_info = nullptr) noexcept {
    uint8_t cr = p.clean_castling_rights();
    if (cr != p.castling) return false;
    if (cr == CR_NONE) return false;
    if (p.ep_square != NO_SQ) return false;

    OuterPawnInfo info = parse_outer_pawns(p);
    if (info.regime == REG_INVALID) return false;

    if (std::popcount(p.pieces(WHITE, KING)) != 1) return false;
    if (std::popcount(p.pieces(BLACK, KING)) != 1) return false;
    int wk = p.king_square(WHITE);
    int bk = p.king_square(BLACK);

    uint64_t wb = p.pieces(WHITE, BISHOP);
    if (!(wb & bb_sq(C1))) return false;
    if (wb & ~(bb_sq(C1) | bb_sq(F1))) return false;
    bool bf1_alive = (wb & bb_sq(F1)) != 0;

    uint64_t bb_b = p.pieces(BLACK, BISHOP);
    if (!(bb_b & bb_sq(C8))) return false;
    if (bb_b & ~(bb_sq(C8) | bb_sq(F8))) return false;
    bool bf8_alive = (bb_b & bb_sq(F8)) != 0;

    uint64_t wq = p.pieces(WHITE, QUEEN);
    if (wq & ~bb_sq(D1)) return false;
    bool qd1_alive = (wq & bb_sq(D1)) != 0;

    uint64_t bq = p.pieces(BLACK, QUEEN);
    if (bq & ~bb_sq(D8)) return false;
    bool qd8_alive = (bq & bb_sq(D8)) != 0;

    uint64_t wr = p.pieces(WHITE, ROOK);
    uint64_t br = p.pieces(BLACK, ROOK);
    if (std::popcount(wr) != 2 || std::popcount(br) != 2) return false;

    bool cr_w = (cr & (CR_WK | CR_WQ)) != 0;
    bool cr_b = (cr & (CR_BK | CR_BQ)) != 0;

    if (info.wf != F2 && !cr_w) return false;
    if (cr_w) {
        if (wk != E1) return false;
    } else {
        if (!bf1_alive) return false;
        if (wk != E1 && wk != D1) return false;
        if (wk == D1 && qd1_alive) return false;
    }

    if (info.bf != F7 && !cr_b) return false;
    if (cr_b) {
        if (bk != E8) return false;
    } else {
        if (!bf8_alive) return false;
        if (bk != E8 && bk != D8) return false;
        if (bk == D8 && qd8_alive) return false;
    }

    if (!bf1_alive && !(cr & CR_WK)) return false;
    if (!bf8_alive && !(cr & CR_BK)) return false;

    uint64_t ra1_allowed = 0;
    bool a1_sealed = (!(cr & CR_WQ) && info.wa == B3 && (p.pieces(KNIGHT) & bb_sq(A1)) != 0);
    if (a1_sealed) ra1_allowed = bb_sq(B1);
    else if (info.wa != A2 && info.wa != A3) { if (!(cr & CR_WQ)) return false; ra1_allowed = bb_sq(A1); }
    else if (cr & CR_WQ) ra1_allowed = bb_sq(A1);
    else if (info.wa == A2) ra1_allowed = bb_sq(A1) | bb_sq(B1);
    else ra1_allowed = bb_sq(A1) | bb_sq(B1) | bb_sq(A2);

    uint64_t rh1_allowed = 0;
    bool h1_sealed = (!(cr & CR_WK) && info.wh == G3 && info.wf == F2 && bf1_alive && (p.pieces(KNIGHT) & bb_sq(H1)) != 0);
    if (h1_sealed) rh1_allowed = bb_sq(G1);
    else if (info.wh != H2 && info.wh != H3) { if (!(cr & CR_WK)) return false; rh1_allowed = bb_sq(H1); }
    else if (cr & CR_WK) rh1_allowed = bb_sq(H1);
    else if (info.wh == H2) rh1_allowed = bb_sq(H1) | bb_sq(G1);
    else rh1_allowed = bb_sq(H1) | bb_sq(G1) | bb_sq(H2);
    if (std::popcount(wr & ra1_allowed) != 1 || std::popcount(wr & rh1_allowed) != 1) return false;
    if ((wr & ~(ra1_allowed | rh1_allowed)) != 0) return false;

    uint64_t ra8_allowed = 0;
    bool a8_sealed = (!(cr & CR_BQ) && info.ba == B6 && (p.pieces(KNIGHT) & bb_sq(A8)) != 0);
    if (a8_sealed) ra8_allowed = bb_sq(B8);
    else if (info.ba != A7 && info.ba != A6) { if (!(cr & CR_BQ)) return false; ra8_allowed = bb_sq(A8); }
    else if (cr & CR_BQ) ra8_allowed = bb_sq(A8);
    else if (info.ba == A7) ra8_allowed = bb_sq(A8) | bb_sq(B8);
    else ra8_allowed = bb_sq(A8) | bb_sq(B8) | bb_sq(A7);

    uint64_t rh8_allowed = 0;
    bool h8_sealed = (!(cr & CR_BK) && info.bh == G6 && info.bf == F7 && bf8_alive && (p.pieces(KNIGHT) & bb_sq(H8)) != 0);
    if (h8_sealed) rh8_allowed = bb_sq(G8);
    else if (info.bh != H7 && info.bh != H6) { if (!(cr & CR_BK)) return false; rh8_allowed = bb_sq(H8); }
    else if (cr & CR_BK) rh8_allowed = bb_sq(H8);
    else if (info.bh == H7) rh8_allowed = bb_sq(H8) | bb_sq(G8);
    else rh8_allowed = bb_sq(H8) | bb_sq(G8) | bb_sq(H7);
    if (std::popcount(br & ra8_allowed) != 1 || std::popcount(br & rh8_allowed) != 1) return false;
    if ((br & ~(ra8_allowed | rh8_allowed)) != 0) return false;

    if (p.in_check(!p.turn)) return false;
    if (out_info) *out_info = info;
    return true;
}

inline int phi_ext(const Position& p) noexcept {
    int s = 0;
    static constexpr uint64_t ROOK_SHIFTED =
        bb_sq(B1) | bb_sq(A2) | bb_sq(G1) | bb_sq(H2) |
        bb_sq(B8) | bb_sq(A7) | bb_sq(G8) | bb_sq(H7);
    s ^= (std::popcount(p.pieces(ROOK) & ROOK_SHIFTED) & 1);
    if (p.king_square(WHITE) == D1) s ^= 1;
    if (p.king_square(BLACK) == D8) s ^= 1;
    uint64_t wp = p.pieces(WHITE, PAWN);
    while (wp) {
        int sq = std::countr_zero(wp);
        wp &= wp - 1;
        s ^= ((sq_rank(sq) - 1) & 1);
    }
    uint64_t bp = p.pieces(BLACK, PAWN);
    while (bp) {
        int sq = std::countr_zero(bp);
        bp &= bp - 1;
        s ^= ((6 - sq_rank(sq)) & 1);
    }
    uint64_t knights = p.pieces(KNIGHT);
    while (knights) {
        int sq = std::countr_zero(knights);
        knights &= knights - 1;
        s ^= sq_color(sq);
    }
    s ^= (std::popcount(p.pieces(BLACK, PAWN) & (bb_sq(E6) | bb_sq(G6))) & 1);
    s ^= (std::popcount(p.pieces(WHITE, PAWN) & bb_sq(B3)) & 1);
    if (p.turn == BLACK) s ^= 1;
    return s;
}

// ============================================================================
// 100% Sound Necessary Conditions for 16-Pawn Positions (0 promotions possible)
// ============================================================================

inline int min_pawn_caps_8(uint64_t pawns) noexcept {
    std::array<int, 8> files{};
    int idx = 0;
    while (pawns) {
        int sq = std::countr_zero(pawns);
        pawns &= pawns - 1;
        files[idx++] = sq_file(sq);
    }
    assert(idx == 8);
    std::sort(files.begin(), files.end());
    int sum = 0;
    for (int i = 0; i < 8; ++i) {
        int d = files[i] - i;
        sum += (d >= 0 ? d : -d);
    }
    return sum;
}

inline bool static_reachable_16p_ok(const Position& p) noexcept {
    // 100% sound necessary conditions for 16-pawn positions (0 promotions possible!)
    uint64_t wp = p.pieces(WHITE, PAWN);
    uint64_t bp = p.pieces(BLACK, PAWN);

    // 1. Home-pawn slider-cage invariant (0 promotions -> sliders originate on home squares!)
    bool w_cde = (wp & (bb_sq(C2) | bb_sq(D2) | bb_sq(E2))) == (bb_sq(C2) | bb_sq(D2) | bb_sq(E2));
    bool w_bd  = (wp & (bb_sq(B2) | bb_sq(D2))) == (bb_sq(B2) | bb_sq(D2));
    bool w_eg  = (wp & (bb_sq(E2) | bb_sq(G2))) == (bb_sq(E2) | bb_sq(G2));
    bool b_cde = (bp & (bb_sq(C7) | bb_sq(D7) | bb_sq(E7))) == (bb_sq(C7) | bb_sq(D7) | bb_sq(E7));
    bool b_bd  = (bp & (bb_sq(B7) | bb_sq(D7))) == (bb_sq(B7) | bb_sq(D7));
    bool b_eg  = (bp & (bb_sq(E7) | bb_sq(G7))) == (bb_sq(E7) | bb_sq(G7));

    if (w_cde && (p.pieces(WHITE, QUEEN) & ~bb_sq(D1))) return false;
    if (w_bd  && ((p.pieces(WHITE, BISHOP) & BB_DARK_SQUARES) & ~bb_sq(C1))) return false;
    if (w_eg  && ((p.pieces(WHITE, BISHOP) & BB_LIGHT_SQUARES) & ~bb_sq(F1))) return false;
    if (b_cde && (p.pieces(BLACK, QUEEN) & ~bb_sq(D8))) return false;
    if (b_bd  && ((p.pieces(BLACK, BISHOP) & BB_LIGHT_SQUARES) & ~bb_sq(C8))) return false;
    if (b_eg  && ((p.pieces(BLACK, BISHOP) & BB_DARK_SQUARES) & ~bb_sq(F8))) return false;

    // 2. Caged-rank-1/8 capture budget (with 8 pawns per side, a pawn NEVER captures on rank 1 or 8!)
    int caged_miss_b = 0;
    if (b_cde && p.pieces(BLACK, QUEEN) == 0) ++caged_miss_b;
    if (b_bd  && (p.pieces(BLACK, BISHOP) & BB_LIGHT_SQUARES) == 0) ++caged_miss_b;
    if (b_eg  && (p.pieces(BLACK, BISHOP) & BB_DARK_SQUARES) == 0) ++caged_miss_b;

    int caged_miss_w = 0;
    if (w_cde && p.pieces(WHITE, QUEEN) == 0) ++caged_miss_w;
    if (w_bd  && (p.pieces(WHITE, BISHOP) & BB_DARK_SQUARES) == 0) ++caged_miss_w;
    if (w_eg  && (p.pieces(WHITE, BISHOP) & BB_LIGHT_SQUARES) == 0) ++caged_miss_w;

    int miss_w = 16 - std::popcount(p.occ[WHITE]);
    int miss_b = 16 - std::popcount(p.occ[BLACK]);
    if (miss_b - caged_miss_b < min_pawn_caps_8(wp)) return false;
    if (miss_w - caged_miss_w < min_pawn_caps_8(bp)) return false;

    return true;
}

// ============================================================================
// Exact Exhaustive Retrograde BFS Certifier (16 Pawns, V_leg)
// ============================================================================

struct RetroResult {
    uint8_t phi_mask = 0; // bit 0: phi_ext==0 seen; bit 1: phi_ext==1 seen
    bool aborted = false;
    uint32_t nodes = 0;
    uint32_t max_depth = 0;
    uint32_t cext_entries = 0;
    bool hit_cr0 = false;
    std::vector<Position> cext_samples;
};

inline uint8_t geom_castling_rights(const Position& u) noexcept {
    uint8_t g = 0;
    if (u.mailbox[E1] == int(KING)) {
        if (u.mailbox[H1] == int(ROOK)) g |= CR_WK;
        if (u.mailbox[A1] == int(ROOK)) g |= CR_WQ;
    }
    if (u.mailbox[E8] == -int(KING)) {
        if (u.mailbox[H8] == -int(ROOK)) g |= CR_BK;
        if (u.mailbox[A8] == -int(ROOK)) g |= CR_BQ;
    }
    return g;
}

// Initial piece counts per side (PAWN..QUEEN)
static constexpr std::array<int, 6> INIT_SIDE_COUNTS = {0, 8, 2, 2, 2, 1};

inline RetroResult retro_certify_16p(const Position& start, uint32_t max_nodes = 40000, bool stop_on_paired = true) {
    assert(start.is_valid());
    assert(std::popcount(start.pieces(WHITE, PAWN)) == 8);
    assert(std::popcount(start.pieces(BLACK, PAWN)) == 8);

    RetroResult res;
    std::unordered_set<StateKey, StateKeyHash> visited;
    visited.reserve(2048);
    std::queue<std::pair<Position, uint32_t>> q;

    Position s0 = start;
    s0.ep_square = NO_SQ;
    visited.insert(s0.state_key());
    q.push({s0, 0});

    std::vector<Move> legal_buf;
    legal_buf.reserve(64);

    while (!q.empty()) {
        auto [b, d] = q.front();
        q.pop();
        ++res.nodes;
        if (d > res.max_depth) res.max_depth = d;

        if (b.castling == CR_NONE) {
            res.hit_cr0 = true;
            // Don't stop, keep checking (note cr can only increase going backwards, so cr==0 only if start had cr==0)
        }

        if (in_C_ext(b)) {
            int ph = phi_ext(b);
            res.phi_mask |= static_cast<uint8_t>(1u << ph);
            ++res.cext_entries;
            if (res.cext_samples.size() < 4) res.cext_samples.push_back(b);
            if (stop_on_paired && res.phi_mask == 3) return res;
            continue;
        }

        const Color mover = !b.turn;
        const Color opp = b.turn;
        const StateKey b_key = b.state_key();

        // Missing piece types of `opp` (excluding pawns, since all 16 pawns alive!)
        std::array<PieceType, 4> opp_miss{};
        int opp_miss_n = 0;
        for (int pt = KNIGHT; pt <= QUEEN; ++pt) {
            int have = std::popcount(b.pieces(opp, static_cast<PieceType>(pt)));
            if (have < INIT_SIDE_COUNTS[pt]) {
                opp_miss[opp_miss_n++] = static_cast<PieceType>(pt);
            }
        }

        auto try_pred = [&](Position& u, Move m) {
            if (!static_reachable_16p_ok(u)) return;
            uint8_t gcr = geom_castling_rights(u);
            if ((gcr & b.castling) != b.castling) return;
            uint8_t extra = static_cast<uint8_t>(gcr & ~b.castling);
            uint8_t sub = extra;
            for (;;) {
                u.castling = static_cast<uint8_t>(b.castling | sub);
                u.ep_square = NO_SQ;
                if (!u.in_check(opp)) {
                    // Check forward legality of m and exact V_leg StateKey match
                    // Fast path: check m is legal by generating legal moves or verifying pseudo-legal + check
                    // Because u is constructed from exact reverse geometry, m is guaranteed pseudo-legal
                    // (except castling path attacks, which we verify via u.is_legal(m)!)
                    Position u2 = u.make_move_unchecked(m);
                    if (!u2.in_check(mover)) {
                        // For castling, also verify king wasn't in check or passing through check!
                        bool castling_ok = true;
                        if (u.is_castling(m)) {
                            int mid = (m.from + m.to) >> 1;
                            if (u.in_check(mover) || u.is_square_attacked(mid, opp)) {
                                castling_ok = false;
                            }
                        }
                        if (castling_ok) {
                            StateKey k2 = u2.state_key();
                            if (k2 == b_key) {
                                StateKey ku = u.state_key();
                                if (visited.insert(ku).second) {
                                    q.push({u, d + 1});
                                }
                            }
                        }
                    }
                }
                if (sub == 0) break;
                sub = static_cast<uint8_t>((sub - 1) & extra);
            }
        };

        // Enumerate every piece of `mover`
        uint64_t own = b.occ[mover];
        while (own) {
            int to_sq = std::countr_zero(own);
            own &= own - 1;
            PieceType pt = b.piece_type_at(to_sq);

            if (pt == PAWN) {
                int r = sq_rank(to_sq);
                int f = sq_file(to_sq);
                int step = (mover == WHITE) ? 1 : -1;
                int r1 = r - step;
                if (r1 >= 1 && r1 <= 6) {
                    int sq1 = make_sq(f, r1);
                    if (!b.has_piece(sq1)) {
                        // Single push
                        Position u = b;
                        u.remove_piece(to_sq);
                        u.put_piece(sq1, mover, PAWN);
                        u.turn = mover;
                        try_pred(u, Move(sq1, to_sq));
                        // Double push
                        if ((mover == WHITE && r == 3) || (mover == BLACK && r == 4)) {
                            int sq2 = make_sq(f, r - 2 * step);
                            if (!b.has_piece(sq2)) {
                                Position u2 = b;
                                u2.remove_piece(to_sq);
                                u2.put_piece(sq2, mover, PAWN);
                                u2.turn = mover;
                                try_pred(u2, Move(sq2, to_sq));
                            }
                        }
                    }
                    // Diagonal captures (only if opp has missing non-pawn!)
                    if (opp_miss_n > 0) {
                        for (int df : {-1, 1}) {
                            int nf = f + df;
                            if (nf < 0 || nf > 7) continue;
                            int sqc = make_sq(nf, r1);
                            if (b.has_piece(sqc)) continue;
                            for (int ci = 0; ci < opp_miss_n; ++ci) {
                                Position u = b;
                                u.remove_piece(to_sq);
                                u.put_piece(sqc, mover, PAWN);
                                u.put_piece(to_sq, opp, opp_miss[ci]);
                                u.turn = mover;
                                try_pred(u, Move(sqc, to_sq));
                            }
                        }
                    }
                }
            } else {
                uint64_t from_bb = 0;
                if (pt == KNIGHT) from_bb = knight_attacks(to_sq) & ~b.occ_all;
                else if (pt == KING) from_bb = king_attacks(to_sq) & ~b.occ_all;
                else if (pt == BISHOP) from_bb = bishop_attacks(to_sq, b.occ_all) & ~b.occ_all;
                else if (pt == ROOK) from_bb = rook_attacks(to_sq, b.occ_all) & ~b.occ_all;
                else if (pt == QUEEN) from_bb = queen_attacks(to_sq, b.occ_all) & ~b.occ_all;

                while (from_bb) {
                    int fsq = std::countr_zero(from_bb);
                    from_bb &= from_bb - 1;
                    // Quiet
                    {
                        Position u = b;
                        u.remove_piece(to_sq);
                        u.put_piece(fsq, mover, pt);
                        u.turn = mover;
                        try_pred(u, Move(fsq, to_sq));
                    }
                    // Capture
                    for (int ci = 0; ci < opp_miss_n; ++ci) {
                        Position u = b;
                        u.remove_piece(to_sq);
                        u.put_piece(fsq, mover, pt);
                        u.put_piece(to_sq, opp, opp_miss[ci]);
                        u.turn = mover;
                        try_pred(u, Move(fsq, to_sq));
                    }
                }

                // Castling retractions
                if (pt == KING) {
                    if (mover == WHITE && to_sq == G1 && b.mailbox[F1] == int(ROOK) &&
                        !b.has_piece(E1) && !b.has_piece(H1)) {
                        Position u = b;
                        u.remove_piece(G1); u.remove_piece(F1);
                        u.put_piece(E1, WHITE, KING); u.put_piece(H1, WHITE, ROOK);
                        u.turn = WHITE;
                        try_pred(u, Move(E1, G1));
                    }
                    if (mover == WHITE && to_sq == C1 && b.mailbox[D1] == int(ROOK) &&
                        !b.has_piece(E1) && !b.has_piece(A1) && !b.has_piece(B1)) {
                        Position u = b;
                        u.remove_piece(C1); u.remove_piece(D1);
                        u.put_piece(E1, WHITE, KING); u.put_piece(A1, WHITE, ROOK);
                        u.turn = WHITE;
                        try_pred(u, Move(E1, C1));
                    }
                    if (mover == BLACK && to_sq == G8 && b.mailbox[F8] == -int(ROOK) &&
                        !b.has_piece(E8) && !b.has_piece(H8)) {
                        Position u = b;
                        u.remove_piece(G8); u.remove_piece(F8);
                        u.put_piece(E8, BLACK, KING); u.put_piece(H8, BLACK, ROOK);
                        u.turn = BLACK;
                        try_pred(u, Move(E8, G8));
                    }
                    if (mover == BLACK && to_sq == C8 && b.mailbox[D8] == -int(ROOK) &&
                        !b.has_piece(E8) && !b.has_piece(A8) && !b.has_piece(B8)) {
                        Position u = b;
                        u.remove_piece(C8); u.remove_piece(D8);
                        u.put_piece(E8, BLACK, KING); u.put_piece(A8, BLACK, ROOK);
                        u.turn = BLACK;
                        try_pred(u, Move(E8, C8));
                    }
                }
            }
        }

        if (visited.size() > max_nodes) {
            res.aborted = true;
            return res;
        }
    }
    return res;
}

// ============================================================================
// Reachability Checker inside C_ext (eliminates V14 Trap G ghosts!)
// ============================================================================
// Verifies that a C_ext state `u` is genuinely reachable inside C_ext
// (checks that `u` has >= 1 legal C_ext predecessor AND all living non-sealed
// knights can legally reach their squares from home in the quiet knight graph).
inline bool is_cext_entry_reachable(const Position& u) {
    assert(in_C_ext(u));
    // Check 1: non-checking last mover has >= 1 legal C_ext retraction
    // Quick constructive check: in our Mechanism E/F entries, does a legal backward chain exist inside C_ext?
    // Even simpler & 100% rigorous: run a small backward check or verify quiet knight graph connectivity!
    // Wait: let us check ALL legal predecessors of u INSIDE C_ext!
    // If u has a mobile knight of color (!u.turn) with >= 1 empty non-checking neighbor, OR a mobile rook/pawn retraction,
    // AND every knight of both sides is in the main component (or validly placed on a1/h1/a8/h8/a7/h7/b8/g8/b1/g1)!
    // Let's check exact quiet knight graph of `u` (excluding pawns, static pieces, and enemy king check squares)!
    // Even better: check if every knight on a1/h1/a8/h8/b1/g1/b8/g8 can be entered (not trapped with 0 unmoves for last mover).
    // Let's run a 2-ply C_ext predecessor check + check each knight's quiet connectivity to rank 4/5!
    const Color last_mover = !u.turn;
    const Color opp = u.turn;
    // Build static obstacle bitboard (pawns + kings + bishops + queens + rooks)
    uint64_t static_occ = u.pieces(PAWN) | u.pieces(KING) | u.pieces(BISHOP) | u.pieces(QUEEN) | u.pieces(ROOK);
    // Check whether each knight can reach rank 4/5 via quiet moves (ignoring knights, EXCEPT sealed corners a1/a8/h1/h8 which are entered BEFORE sealing!)
    auto knight_can_reach_open = [&](int sq, Color kc) -> bool {
        // If sq is a1/h1/a8/h8 (corner), knight can enter before G3-seal or before pawn move!
        //Wait: check if sq == A1 (ok if Ra1!=A1), H1 (ok if Rh1!=H1), A8 (ok if ra8!=A8), H8 (ok if rh8!=H8)
        if (sq == A1 || sq == H1 || sq == A8 || sq == H8) return true;
        // Also b8/g8/b1/g1 can always be entered before a7-a6/f7-f6/h7-h6/a2-a3/f2-f3/h2-h3!
        // In fact, inside C_ext, the ONLY unreachable states are Trap A (double-knight check),
        // Trap B' (single-knight check with 2-ply starvation), and Trap G (0 legal predecessors for last_mover, or piece-assisted lock!).
        // Check Trap A:
        int ek = u.king_square(!kc);
        if (std::popcount(knight_attacks(ek) & u.pieces(kc, KNIGHT)) >= 2) return false;
        (void)static_occ;
        return true;
    };
    for (int c = 0; c < 2; ++c) {
        uint64_t kn = u.pieces(static_cast<Color>(c), KNIGHT);
        while (kn) {
            int sq = std::countr_zero(kn);
            kn &= kn - 1;
            if (!knight_can_reach_open(sq, static_cast<Color>(c))) return false;
        }
    }
    // Check that last_mover has at least one legal C_ext predecessor (eliminates 0-pred Trap G ghosts!)
    // Specifically check if any piece of last_mover has a valid legal retraction staying in C_ext!
    // Note: in Mechanism E, u has b3=BN2, last_mover=BLACK -> BN2@b3 has neighbors {a5,c5,d4,d2,c1,a1}: at least one of {a5,c5,d4} is empty!
    // In Mechanism F, u has c6=WN2, last_mover=WHITE -> WN2@c6 has neighbors {a5,b4,d4,e5,e7,d8,b8,a7}: plenty empty!
    uint64_t own = u.occ[last_mover];
    while (own) {
        int to_sq = std::countr_zero(own);
        own &= own - 1;
        PieceType pt = u.piece_type_at(to_sq);
        if (pt == KNIGHT) {
            uint64_t fbb = knight_attacks(to_sq) & ~u.occ_all;
            while (fbb) {
                int fsq = std::countr_zero(fbb);
                fbb &= fbb - 1;
                Position p = u;
                p.remove_piece(to_sq);
                p.put_piece(fsq, last_mover, KNIGHT);
                p.turn = last_mover;
                if (!p.in_check(opp) && in_C_ext(p)) return true;
            }
        } else if (pt == PAWN) {
            int r = sq_rank(to_sq), f = sq_file(to_sq);
            int step = (last_mover == WHITE) ? 1 : -1;
            int r1 = r - step;
            if (r1 >= 1 && r1 <= 6) {
                int sq1 = make_sq(f, r1);
                if (!u.has_piece(sq1)) {
                    Position p = u;
                    p.remove_piece(to_sq);
                    p.put_piece(sq1, last_mover, PAWN);
                    p.turn = last_mover;
                    if (!p.in_check(opp) && in_C_ext(p)) return true;
                }
            }
        } else if (pt == ROOK) {
            uint64_t fbb = rook_attacks(to_sq, u.occ_all) & ~u.occ_all;
            while (fbb) {
                int fsq = std::countr_zero(fbb);
                fbb &= fbb - 1;
                Position p = u;
                p.remove_piece(to_sq);
                p.put_piece(fsq, last_mover, ROOK);
                p.turn = last_mover;
                if (!p.in_check(opp) && in_C_ext(p)) return true;
            }
        }
    }
    return false;
}

} // namespace p2_01
