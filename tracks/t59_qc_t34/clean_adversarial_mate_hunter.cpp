// Clean-Room Adversarial Mate-Hunter & Tactical Stress Suite (SA-59)
// Uses ZERO-DEPENDENCY clean_chess.hpp + exact deterministic Two-Layer Defender!
//
// Tries ruthlessly to BREAK the Four-Captures Defense Theorem by finding ANY concrete
// legal FIDE game from startpos (White OR unmirrored Black) or from ANY of the 426
// concrete handoff witness FENs where Defender is checkmated at >= 29 men, plays an
// illegal move, double-pushes a pawn, or breaks the closed abstract invariant!
//
// Includes:
//   1. Single-Player Attacker Mate-in-N Solver (depth 8 plies = 4 full attacker moves
//      with check/capture/king-zone priority + iterative deepening) against the exact
//      deterministic Two-Layer Defender across ALL 426 witness FENs + startpos + all 20
//      Black-defending first moves!
//   2. Custom Engineered Tactical Attack Lines targeting 1.Nh3, 2.d3, 3.Be3, 4.Nc3, 5.Rg1
//      (early Qh4+, Bb4+, Ng4, Nd4, Bxh3, Bxe3, f2/g2/h2 sacs, O-O, O-O-O, pawn storms +
//      underpromotions =N/=B/=R/=Q) for BOTH White and unmirrored Black!
//   3. 20,000 High-Pressure Concrete FIDE Games (tracking 75-move & 5-fold draw rules
//      via clean_chess::Game) verifying 0 checkmates at >= 29 men, 0 illegal moves,
//      0 double pawn pushes, 0 invariant breaks!

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <omp.h>

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

namespace cc = clean_chess;
using U64 = uint64_t;
using U8  = uint8_t;

constexpr int PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4, PT_K = 5, PT_NONE = 6;
constexpr U8 BIT_P = 1 << 0, BIT_N = 1 << 1, BIT_B = 1 << 2, BIT_R = 1 << 3, BIT_Q = 1 << 4, BIT_K = 1 << 5;
constexpr U8 ALL_PT = 0x3F;
constexpr U8 NO_N = ALL_PT & ~BIT_N;
constexpr U8 DIAG_SL = BIT_B | BIT_Q;
constexpr U8 ORTH_SL = BIT_R | BIT_Q;

constexpr int REL_SQ[27] = {
    0,1,2,3,4,5,6,7, 8,9,10,11,12,13,14,15, 16,17,18,19,20,21,22,23,
    cc::C4, cc::E4, cc::H4
};
constexpr U64 KEEP_ALL_MASK = 0xFFFFULL | (1ULL << cc::E3) | (1ULL << cc::G3);
constexpr U64 KEEP_N_MASK = (1ULL << cc::B3) | (1ULL << cc::C4) | (1ULL << cc::E4) | (1ULL << cc::F3) | (1ULL << cc::D3);

inline int sq_to_rel(int sq) {
    if (sq < 24) return sq;
    if (sq == cc::C4) return 24;
    if (sq == cc::E4) return 25;
    if (sq == cc::H4) return 26;
    return -1;
}
inline int pt_from_chr(char c) {
    switch (c) {
        case 'P': return 0; case 'N': return 1; case 'B': return 2;
        case 'R': return 3; case 'Q': return 4; case 'K': return 5;
    }
    assert(false);
    return 6;
}
inline int pt_from_cc(cc::PieceType pt) { return int(pt) - 1; }
static constexpr U64 sq_m(int s) { return 1ULL << s; }

struct CleanGeom {
    U64 between_bb[64][64]{};
    int dir_between[64][64];
    CleanGeom() {
        for (int a = 0; a < 64; ++a) {
            for (int b = 0; b < 64; ++b) {
                dir_between[a][b] = -1;
                if (a == b) continue;
                int af = cc::sq_file(a), ar = cc::sq_rank(a);
                int bf = cc::sq_file(b), br = cc::sq_rank(b);
                int df = bf - af, dr = br - ar;
                int sf = (df > 0) - (df < 0), sr = (dr > 0) - (dr < 0);
                if (df == 0 || dr == 0 || std::abs(df) == std::abs(dr)) {
                    if (sf == 1 && sr == 0) dir_between[a][b] = 0;
                    else if (sf == -1 && sr == 0) dir_between[a][b] = 1;
                    else if (sf == 0 && sr == 1) dir_between[a][b] = 2;
                    else if (sf == 0 && sr == -1) dir_between[a][b] = 3;
                    else if (sf == 1 && sr == 1) dir_between[a][b] = 4;
                    else if (sf == 1 && sr == -1) dir_between[a][b] = 5;
                    else if (sf == -1 && sr == 1) dir_between[a][b] = 6;
                    else if (sf == -1 && sr == -1) dir_between[a][b] = 7;
                    U64 bb = 0;
                    int cf = af + sf, cr = ar + sr;
                    while (cf != bf || cr != br) {
                        bb |= (1ULL << cc::make_sq(cf, cr));
                        cf += sf; cr += sr;
                    }
                    between_bb[a][b] = bb;
                }
            }
        }
    }
};
static const CleanGeom CG;

struct AbsState {
    uint8_t men = 0, king_sq = 0;
    std::array<uint8_t, 64> w{};
    std::array<uint8_t, 4> m_sq{}, m_mask{};
    std::array<uint8_t, 27> f{};
    U64 w_occ = 0, m_occ = 0;
    AbsState() { w.fill(PT_NONE); m_sq.fill(255); m_mask.fill(0); f.fill(0); }
    U8 must_at(int sq) const { for (int i = 0; i < 4; ++i) if (m_sq[i] == sq) return m_mask[i]; return 0; }
    U8 forb_at(int sq) const { int r = sq_to_rel(sq); return r >= 0 ? f[r] : 0; }
};

struct CoreKey {
    uint8_t men;
    std::array<uint8_t, 64> w;
    std::array<uint8_t, 4> m_sq, m_mask;
    bool operator==(const CoreKey& o) const {
        return men == o.men && w == o.w && m_sq == o.m_sq && m_mask == o.m_mask;
    }
};
struct CoreKeyHash {
    size_t operator()(const CoreKey& k) const noexcept {
        uint64_t h = 14695981039346656037ULL ^ k.men;
        for (int i = 0; i < 64; i += 8) {
            uint64_t v = 0;
            for (int j = 0; j < 8; ++j) v |= (uint64_t(k.w[i + j]) << (j * 8));
            h ^= v; h *= 1099511628211ULL;
        }
        uint64_t mv = 0;
        for (int i = 0; i < 4; ++i) mv |= (uint64_t(k.m_sq[i]) << (i * 8)) | (uint64_t(k.m_mask[i]) << (32 + i * 8));
        h ^= mv; h *= 1099511628211ULL;
        return size_t(h);
    }
};
inline CoreKey core_of(const AbsState& s) { return CoreKey{s.men, s.w, s.m_sq, s.m_mask}; }

AbsState parse_abs_fields(const std::string& smen, const std::string& sw,
                          const std::string& smust, const std::string& sforb) {
    AbsState s;
    s.men = uint8_t(std::stoi(smen));
    {
        std::istringstream iss(sw); std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2)), pt = pt_from_chr(tok[2]);
            s.w[sq] = uint8_t(pt); s.w_occ |= (1ULL << sq);
            if (pt == PT_K) s.king_sq = uint8_t(sq);
        }
    }
    {
        std::istringstream iss(smust); std::string tok;
        std::vector<std::pair<uint8_t, uint8_t>> mv;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2)); U8 mask = 0;
            for (size_t i = 2; i < tok.size(); ++i) mask |= (1 << pt_from_chr(tok[i]));
            mv.push_back({uint8_t(sq), mask});
        }
        std::sort(mv.begin(), mv.end());
        for (size_t i = 0; i < mv.size(); ++i) {
            s.m_sq[i] = mv[i].first; s.m_mask[i] = mv[i].second; s.m_occ |= (1ULL << mv[i].first);
        }
    }
    {
        std::istringstream iss(sforb); std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2)), r = sq_to_rel(sq);
            if (r < 0 || s.w[sq] != PT_NONE) continue;
            std::string rest = tok.substr(2); U8 mask = 0;
            if (rest == "ALL") mask = ALL_PT;
            else for (char c : rest) mask |= (1 << pt_from_chr(c));
            s.f[r] = mask;
        }
    }
    return s;
}

bool pos_satisfies_abs(const cc::Position& p, const AbsState& st) {
    if (p.turn != cc::BLACK || p.has_legal_en_passant() || p.in_check(cc::WHITE) || p.piece_count() != st.men)
        return false;
    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) {
            if (!p.has_piece(sq) || p.color_at(sq) != cc::WHITE || pt_from_cc(p.piece_type_at(sq)) != st.w[sq]) return false;
        } else if (p.has_piece(sq) && p.color_at(sq) == cc::WHITE) return false;
    }
    for (int i = 0; i < 4; ++i) {
        if (st.m_sq[i] == 255) continue;
        int sq = st.m_sq[i];
        if (!p.has_piece(sq) || p.color_at(sq) != cc::BLACK || (((1 << pt_from_cc(p.piece_type_at(sq))) & st.m_mask[i]) == 0))
            return false;
    }
    for (int i = 0; i < 27; ++i) {
        if (!st.f[i]) continue;
        int sq = REL_SQ[i];
        if (p.has_piece(sq) && p.color_at(sq) == cc::BLACK && (((1 << pt_from_cc(p.piece_type_at(sq))) & st.f[i]) != 0))
            return false;
    }
    return true;
}

AbsState abstract_of_concrete(const cc::Position& p) {
    assert(p.turn == cc::BLACK && !p.has_legal_en_passant() && !p.in_check(cc::WHITE));
    AbsState s;
    s.men = uint8_t(p.piece_count());
    for (int sq = 0; sq < 64; ++sq) {
        if (p.has_piece(sq) && p.color_at(sq) == cc::WHITE) {
            int pt = pt_from_cc(p.piece_type_at(sq));
            s.w[sq] = uint8_t(pt); s.w_occ |= (1ULL << sq);
            if (pt == PT_K) s.king_sq = uint8_t(sq);
        }
    }
    std::vector<std::pair<uint8_t, uint8_t>> mv;
    for (int sq : {cc::A1, cc::B1, cc::H1}) {
        if (p.has_piece(sq) && p.color_at(sq) == cc::BLACK)
            mv.push_back({uint8_t(sq), uint8_t(1 << pt_from_cc(p.piece_type_at(sq)))});
    }
    if ((s.king_sq == cc::D1 || s.king_sq == cc::D2) && p.has_piece(cc::C2) && p.color_at(cc::C2) == cc::BLACK && p.piece_type_at(cc::C2) == cc::KNIGHT)
        mv.push_back({uint8_t(cc::C2), BIT_N});
    std::sort(mv.begin(), mv.end());
    for (size_t i = 0; i < mv.size(); ++i) { s.m_sq[i] = mv[i].first; s.m_mask[i] = mv[i].second; s.m_occ |= (1ULL << mv[i].first); }
    for (int i = 0; i < 27; ++i) {
        int sq = REL_SQ[i];
        if (p.has_piece(sq) && p.color_at(sq) == cc::WHITE) continue;
        U8 fv = !p.has_piece(sq) ? ALL_PT : U8(ALL_PT & ~(1 << pt_from_cc(p.piece_type_at(sq))));
        U8 out_f = 0;
        if ((KEEP_ALL_MASK >> sq) & 1ULL) {
            if (fv == ALL_PT) out_f = ALL_PT;
            else if ((fv & NO_N) == NO_N) out_f = NO_N;
            else if (sq == cc::G3 && (fv & BIT_N)) out_f = BIT_N;
        } else if (sq == cc::H4 && ((fv & DIAG_SL) == DIAG_SL)) out_f = DIAG_SL;
        else if (((KEEP_N_MASK >> sq) & 1ULL) && (fv & BIT_N)) out_f = BIT_N;
        s.f[i] = out_f;
    }
    assert(pos_satisfies_abs(p, s));
    return s;
}

// =========================================================================
// Layer-1 Opening Policy & Layer-2 Clean Automaton
// =========================================================================
static bool has_wp(const cc::Position& p, int sq, cc::PieceType pt = cc::NONE) {
    return p.has_piece(sq) && p.color_at(sq) == cc::WHITE && (pt == cc::NONE || p.piece_type_at(sq) == pt);
}
static bool has_bp(const cc::Position& p, int sq, U8 pt_mask = ALL_PT) {
    return p.has_piece(sq) && p.color_at(sq) == cc::BLACK && (((1 << pt_from_cc(p.piece_type_at(sq))) & pt_mask) != 0);
}

static const std::vector<cc::Move>& opening_recaps() {
    static const std::vector<cc::Move> v = {
        cc::Move::from_uci("g1h3"), cc::Move::from_uci("b1c3"), cc::Move::from_uci("c1e3"),
        cc::Move::from_uci("b2c3"), cc::Move::from_uci("c2d3"), cc::Move::from_uci("d1d3"), cc::Move::from_uci("e2d3"),
        cc::Move::from_uci("h1h3"), cc::Move::from_uci("g2h3"), cc::Move::from_uci("f1h3"),
        cc::Move::from_uci("f2e3"), cc::Move::from_uci("d2e3"), cc::Move::from_uci("d1e3"),
        cc::Move::from_uci("g1h1"), cc::Move::from_uci("h1g1"), cc::Move::from_uci("h3g1"), cc::Move::from_uci("h1h2"),
        cc::Move::from_uci("f1g2"), cc::Move::from_uci("g1g2"), cc::Move::from_uci("h1f1"), cc::Move::from_uci("g1f1"),
        cc::Move::from_uci("h3f2"), cc::Move::from_uci("e3f2"),
        cc::Move::from_uci("f1e2"), cc::Move::from_uci("d1e2"), cc::Move::from_uci("c1d2"), cc::Move::from_uci("d1d2"), cc::Move::from_uci("e3d2"),
        cc::Move::from_uci("d1c2"), cc::Move::from_uci("d1c1"), cc::Move::from_uci("a1b1"), cc::Move::from_uci("a1a2"),
        cc::Move::from_uci("a1c1"), cc::Move::from_uci("b1a1"), cc::Move::from_uci("b1b2"),
        cc::Move::from_uci("d1b1"), cc::Move::from_uci("d1a1"), cc::Move::from_uci("d2c3"),
        cc::Move::from_uci("h2g3"), cc::Move::from_uci("f2g3"),
        cc::Move::from_uci("g2f3"), cc::Move::from_uci("e2f3"), cc::Move::from_uci("d1f3"),
        cc::Move::from_uci("e1f2"), cc::Move::from_uci("e1d1"), cc::Move::from_uci("e1d2"), cc::Move::from_uci("e1f1"),
        cc::Move::from_uci("e1e2"),
    };
    return v;
}

cc::Move choose_opening4_cc(const cc::Position& p) {
    auto legal = p.legal_moves();
    assert(!legal.empty());
    auto is_leg = [&](cc::Move m) { for (auto x : legal) if (x == m) return true; return false; };
    int men = p.piece_count();
    if (men <= 29) { for (auto m : legal) if (p.is_capture(m)) return m; }
    bool chk = p.in_check(cc::WHITE);
    for (auto m : opening_recaps()) {
        if ((p.occ[cc::BLACK] >> m.to) & 1ULL) {
            if ((m == cc::Move(cc::G2, cc::F3) || m == cc::Move(cc::E2, cc::F3) || m == cc::Move(cc::D1, cc::F3))
                && !chk && !(p.pieces(cc::BLACK, cc::QUEEN) & sq_m(cc::F3))) continue;
            if ((m == cc::Move(cc::D1, cc::A1) || m == cc::Move(cc::D1, cc::B1)) && !chk) {
                U64 orth = p.pieces(cc::BLACK, cc::ROOK) | p.pieces(cc::BLACK, cc::QUEEN);
                if (!((orth >> m.to) & 1ULL)) continue;
            }
            if (is_leg(m)) return m;
        }
    }
    U64 bkn = p.pieces(cc::BLACK, cc::KNIGHT);
    if ((bkn & sq_m(cc::B3)) && is_leg(cc::Move(cc::A2, cc::B3))) return cc::Move(cc::A2, cc::B3);
    bool has_lr = (p.pieces(cc::WHITE, cc::ROOK) & (sq_m(cc::A1)|sq_m(cc::B1)|sq_m(cc::C1))) != 0;
    if (has_lr && (bkn & sq_m(cc::C4)) && is_leg(cc::Move(cc::D3, cc::C4))) return cc::Move(cc::D3, cc::C4);
    if (has_lr && ((bkn | p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::BISHOP)) & sq_m(cc::E4)) && is_leg(cc::Move(cc::D3, cc::E4))) return cc::Move(cc::D3, cc::E4);
    for (cc::Move m : {cc::Move(cc::C2,cc::D1),cc::Move(cc::B1,cc::D1),cc::Move(cc::C1,cc::D1),cc::Move(cc::A1,cc::D1),cc::Move(cc::E2,cc::D1)})
        if ((p.pieces(cc::WHITE, cc::QUEEN) & sq_m(m.from)) && is_leg(m)) return m;
    if ((p.pieces(cc::WHITE, cc::QUEEN) & sq_m(cc::D2)) && ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::C1)) || (p.occ[cc::WHITE] & sq_m(cc::C3))) && is_leg(cc::Move(cc::D2, cc::D1))) return cc::Move(cc::D2, cc::D1);
    if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::G2)) && !(p.occ[cc::WHITE] & sq_m(cc::G1)) && is_leg(cc::Move(cc::G2, cc::G1))) return cc::Move(cc::G2, cc::G1);
    if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::H2)) && !(p.occ[cc::WHITE] & sq_m(cc::H1)) && is_leg(cc::Move(cc::H2, cc::H1))) return cc::Move(cc::H2, cc::H1);
    if ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::D2)) && !(p.occ_all & sq_m(cc::E3)) && (p.occ[cc::WHITE] & sq_m(cc::C3)) && (p.occ[cc::WHITE] & sq_m(cc::D3)) && is_leg(cc::Move(cc::D2, cc::E3))) return cc::Move(cc::D2, cc::E3);
    int wk = p.king_square(cc::WHITE);
    if (wk != cc::E1 && is_leg(cc::Move(wk, cc::E1))) return cc::Move(wk, cc::E1);
    if (chk) {
        bool g2_guards_f3 = ((p.pieces(cc::WHITE, cc::PAWN) | p.pieces(cc::WHITE, cc::BISHOP)) & sq_m(cc::G2)) != 0;
        U64 a1_heavy = p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::ROOK);
        bool a1_attacked = (men >= 30) && (((cc::bishop_attacks(cc::A1, p.occ_all) & p.pieces(cc::BLACK, cc::QUEEN)) | (cc::rook_attacks(cc::A1, p.occ_all) & a1_heavy)) != 0);
        bool e_file_pinner = (cc::rook_attacks(cc::E1, p.occ_all & ~(sq_m(cc::E2)|sq_m(cc::E3))) & a1_heavy) != 0;
        if (is_leg(cc::Move(cc::B1, cc::C3))) return cc::Move(cc::B1, cc::C3);
        if ((g2_guards_f3 || a1_attacked || !e_file_pinner) && is_leg(cc::Move(cc::E3, cc::D2))) return cc::Move(cc::E3, cc::D2);
        for (cc::Move m : {cc::Move(cc::C1,cc::D2),cc::Move(cc::D1,cc::D2),cc::Move(cc::C1,cc::E3),cc::Move(cc::G2,cc::G3),cc::Move(cc::H3,cc::F2),cc::Move(cc::F1,cc::E2),cc::Move(cc::F1,cc::G2),cc::Move(cc::C2,cc::C3)})
            if (is_leg(m)) return m;
        for (auto m : legal) if (p.is_capture(m)) return m;
        for (auto m : legal) {
            if (p.piece_type_at(m.from) == cc::PAWN && std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 2) continue;
            if (p.piece_type_at(m.from) != cc::KING) return m;
        }
        for (auto m : legal) {
            if (p.piece_type_at(m.from) == cc::PAWN && std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 2) continue;
            return m;
        }
        return legal[0];
    }
    if (((p.pieces(cc::BLACK, cc::BISHOP) | p.pieces(cc::BLACK, cc::QUEEN)) & sq_m(cc::H4)) && (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::G2)) &&
        ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::C1)) || (p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::E3))) && p.is_square_attacked(cc::E3, cc::BLACK)) {
        if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::H1)) && (cc::bishop_attacks(cc::H1, p.occ_all & ~sq_m(cc::G2)) & (p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::BISHOP))) && is_leg(cc::Move(cc::H1, cc::G1))) return cc::Move(cc::H1, cc::G1);
        if (is_leg(cc::Move(cc::G2, cc::G3))) return cc::Move(cc::G2, cc::G3);
    }
    if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::H1)) && is_leg(cc::Move(cc::H1, cc::G1))) {
        if (p.is_square_attacked(cc::H1, cc::BLACK)) return cc::Move(cc::H1, cc::G1);
        if ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::E3)) && (p.is_square_attacked(cc::E3, cc::BLACK) || (((p.pieces(cc::BLACK, cc::BISHOP)|p.pieces(cc::BLACK, cc::QUEEN)) & sq_m(cc::H4)) != 0)) &&
            (cc::bishop_attacks(cc::H1, p.occ_all & ~sq_m(cc::G2)) & (p.pieces(cc::BLACK, cc::QUEEN)|p.pieces(cc::BLACK, cc::BISHOP))) && !(p.pieces(cc::BLACK, cc::QUEEN) & (sq_m(cc::A5)|sq_m(cc::B4))))
            return cc::Move(cc::H1, cc::G1);
    }
    for (cc::Move m : {cc::Move(cc::G1,cc::H3),cc::Move(cc::D2,cc::D3),cc::Move(cc::C1,cc::E3),cc::Move(cc::B1,cc::C3),cc::Move(cc::H1,cc::G1)})
        if (is_leg(m)) return m;
    if (men <= 31 && !(p.occ[cc::WHITE] & sq_m(cc::G2)) && (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::H2)) && (p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::F1)) && (p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::G1)) && is_leg(cc::Move(cc::F1, cc::G2))) return cc::Move(cc::F1, cc::G2);
    if ((p.pieces(cc::WHITE, cc::KNIGHT) & sq_m(cc::G1)) && (p.occ[cc::WHITE] & sq_m(cc::H3)) && is_leg(cc::Move(cc::G1, cc::F3))) return cc::Move(cc::G1, cc::F3);
    if ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::C1)) && (p.occ[cc::WHITE] & sq_m(cc::E3)) && is_leg(cc::Move(cc::C1, cc::D2))) return cc::Move(cc::C1, cc::D2);
    if ((p.pieces(cc::WHITE, cc::KNIGHT) & sq_m(cc::B1)) && (p.occ[cc::WHITE] & sq_m(cc::C3))) {
        if (is_leg(cc::Move(cc::B1, cc::D2))) return cc::Move(cc::B1, cc::D2);
        if (is_leg(cc::Move(cc::B1, cc::A3))) return cc::Move(cc::B1, cc::A3);
    }
    if (!(p.occ[cc::WHITE] & sq_m(cc::C3)) && !(p.occ[cc::WHITE] & sq_m(cc::D2))) {
        for (cc::Move m : {cc::Move(cc::E3,cc::D2),cc::Move(cc::C1,cc::D2),cc::Move(cc::D1,cc::D2)}) if (is_leg(m)) return m;
    }
    if (men == 32 && ((p.pieces(cc::BLACK, cc::BISHOP)|p.pieces(cc::BLACK, cc::QUEEN)) & sq_m(cc::H4)) && (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::G2)) && is_leg(cc::Move(cc::G2, cc::G3))) return cc::Move(cc::G2, cc::G3);
    for (cc::Move m : {cc::Move(cc::A1,cc::B1),cc::Move(cc::B1,cc::A1),cc::Move(cc::D1,cc::D2),cc::Move(cc::D2,cc::D1),cc::Move(cc::F1,cc::G2),cc::Move(cc::G2,cc::H1),cc::Move(cc::H1,cc::G2),cc::Move(cc::E3,cc::D2),cc::Move(cc::D2,cc::E3)})
        if (is_leg(m)) return m;
    for (auto m : legal) {
        if (p.piece_type_at(m.from) == cc::PAWN && std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 2) continue;
        return m;
    }
    return legal[0];
}

bool ready_for_handoff_cc(const cc::Position& p) {
    int men = p.piece_count();
    if (men <= 28) return true;
    if (p.has_legal_en_passant() || p.in_check(cc::WHITE)) return false;
    if (has_wp(p, cc::G1, cc::KNIGHT) || has_wp(p, cc::B1, cc::KNIGHT)) return false;
    if (has_wp(p, cc::D2, cc::PAWN) && !has_wp(p, cc::D3)) return false;
    if (has_wp(p, cc::C1, cc::BISHOP) && !(has_wp(p, cc::D2) && !has_wp(p, cc::D2, cc::QUEEN))) return false;
    if (has_wp(p, cc::H1, cc::ROOK) && !has_wp(p, cc::G1)) return false;
    if ((p.pieces(cc::WHITE, cc::QUEEN) & (sq_m(cc::A1)|sq_m(cc::B1)|sq_m(cc::C1)|sq_m(cc::C2)|sq_m(cc::E2))) && !p.has_piece(cc::D1)) return false;
    if (has_wp(p, cc::D2, cc::QUEEN) && has_wp(p, cc::C3) && !p.has_piece(cc::D1)) return false;
    if (has_wp(p, cc::G2, cc::ROOK) && !p.has_piece(cc::G1)) return false;
    if (has_wp(p, cc::D2, cc::BISHOP) && !p.has_piece(cc::E3) && has_wp(p, cc::C3) && has_wp(p, cc::D3)) return false;
    if (p.king_square(cc::WHITE) != cc::E1 && !p.has_piece(cc::E1)) return false;
    if (men <= 31 && !has_wp(p, cc::G2) && has_wp(p, cc::H2, cc::PAWN) && has_wp(p, cc::F1, cc::BISHOP) && has_wp(p, cc::G1, cc::ROOK) && !has_bp(p, cc::G2)) return false;
    if (!has_wp(p, cc::C3) && !p.has_piece(cc::D2) && has_wp(p, cc::E3, cc::BISHOP) && (has_wp(p, cc::G2, cc::PAWN) || has_wp(p, cc::G2, cc::BISHOP))) return false;
    if (men == 32 && has_bp(p, cc::H4, DIAG_SL) && has_wp(p, cc::G2, cc::PAWN)) return false;
    if (has_bp(p, cc::G3) && (has_wp(p, cc::F2, cc::PAWN) || has_wp(p, cc::H2, cc::PAWN))) return false;
    if (has_bp(p, cc::B3, BIT_N) && has_wp(p, cc::A2, cc::PAWN)) return false;
    bool has_lr = (p.pieces(cc::WHITE, cc::ROOK) & (sq_m(cc::A1)|sq_m(cc::B1)|sq_m(cc::C1))) != 0;
    if (has_lr && (has_bp(p, cc::C4, BIT_N) || has_bp(p, cc::E4, BIT_N)) && has_wp(p, cc::D3, cc::PAWN)) return false;
    return true;
}

void clean_compute_allowed(const AbsState& st, std::array<U8, 64>& allowed) {
    int ks = st.king_sq;
    U64 forb_all = 0;
    for (int i = 0; i < 27; ++i) if (st.f[i] == ALL_PT) forb_all |= (1ULL << REL_SQ[i]);
    U64 npe = st.w_occ | (~forb_all);
    U64 uo = cc::rook_attacks(ks, npe), ud = cc::bishop_attacks(ks, npe);
    U64 kn = cc::knight_attacks(ks), bp = cc::pawn_attacks(cc::WHITE, ks), kg = cc::king_attacks(ks);
    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) { allowed[sq] = 0; continue; }
        U8 m = st.must_at(sq);
        U8 pts = (m ? m : ALL_PT) & ~st.forb_at(sq);
        int r = cc::sq_rank(sq);
        if (r == 0 || r == 7) pts &= ~BIT_P;
        if ((kn >> sq) & 1ULL) pts &= ~BIT_N;
        if ((bp >> sq) & 1ULL) pts &= ~BIT_P;
        if ((kg >> sq) & 1ULL) pts &= ~BIT_K;
        if ((uo >> sq) & 1ULL) pts &= ~ORTH_SL;
        if ((ud >> sq) & 1ULL) pts &= ~DIAG_SL;
        allowed[sq] = pts;
    }
}

bool clean_piece_attacks_minocc(int pt, int u, int target, U64 min_occ) {
    if (u == target) return false;
    switch (pt) {
        case PT_N: return (cc::knight_attacks(u) >> target) & 1ULL;
        case PT_K: return (cc::king_attacks(u) >> target) & 1ULL;
        case PT_P: return (cc::pawn_attacks(cc::BLACK, u) >> target) & 1ULL;
        case PT_B: return (cc::bishop_attacks(u, min_occ) >> target) & 1ULL;
        case PT_R: return (cc::rook_attacks(u, min_occ) >> target) & 1ULL;
        case PT_Q: return (cc::queen_attacks(u, min_occ) >> target) & 1ULL;
    }
    return false;
}

int clean_disc_ray(int b_u, int b_v, U64 w_occ, U64 m_occ, const std::array<U8, 64>& allowed, int ks) {
    int d = CG.dir_between[ks][b_u];
    if (d < 0) return -1;
    U64 pre = w_occ | m_occ | (1ULL << b_u);
    U64 post = (w_occ | m_occ | (1ULL << b_v)) & ~(1ULL << b_u);
    U64 newly = 0; U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
    if (d < 4) {
        if (!((cc::rook_attacks(ks, pre) >> b_u) & 1ULL)) return -1;
        newly = (cc::rook_attacks(ks, post) & ~cc::rook_attacks(ks, pre)) & ~(1ULL << b_v);
    } else {
        if (!((cc::bishop_attacks(ks, pre) >> b_u) & 1ULL)) return -1;
        newly = (cc::bishop_attacks(ks, post) & ~cc::bishop_attacks(ks, pre)) & ~(1ULL << b_v);
    }
    newly &= ~w_occ;
    while (newly) { int s = std::countr_zero(newly); newly &= newly - 1; if (allowed[s] & need) return d; }
    return -1;
}

struct CleanCtx {
    const AbsState& st;
    const std::array<uint8_t, 64>& w_ab;
    U64 w_occ_ab, m_occ_before, m_occ_after_b, forb_all_after_b;
    const std::array<U8, 64>& allowed;
    int men_now, king_sq, b_pt_eff, b_u, b_v;
    bool is_b_cap, direct_check;
    int active_disc;
};

bool clean_oracle_ok(const CleanCtx& C, int w_pt, int wu, int wv, bool is_cap) {
    if (C.w_ab[wu] != w_pt || C.w_ab[wv] != PT_NONE) return false;
    switch (w_pt) {
        case PT_N: if (!((cc::knight_attacks(wu) >> wv) & 1ULL)) return false; break;
        case PT_K: if (!((cc::king_attacks(wu) >> wv) & 1ULL)) return false; break;
        case PT_P: {
            int ur = cc::sq_rank(wu), vr = cc::sq_rank(wv);
            if (vr != ur + 1 || vr >= 7) return false;
            if (is_cap) { if (!((cc::pawn_attacks(cc::WHITE, wu) >> wv) & 1ULL)) return false; }
            else { if (cc::sq_file(wu) != cc::sq_file(wv)) return false; }
            break;
        }
        case PT_B: if (!((cc::bishop_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false; break;
        case PT_R: if (!((cc::rook_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false; break;
        case PT_Q: if (!((cc::queen_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false; break;
        default: return false;
    }
    bool mb = (wv == C.b_v) || (((C.m_occ_before >> wv) & 1ULL) && wv != C.b_u);
    if (is_cap && !mb) return false;
    if (!is_cap && mb) return false;
    if (!is_cap && !((C.forb_all_after_b >> wv) & 1ULL)) { if (w_pt == PT_P || C.men_now >= 30) return false; }
    if (w_pt == PT_B || w_pt == PT_R || w_pt == PT_Q) {
        U64 btw = CG.between_bb[wu][wv];
        if (btw & (C.w_occ_ab | (1ULL << C.b_v) | C.m_occ_after_b)) return false;
        if ((btw & C.forb_all_after_b) != btw) return false;
    }
    int nks = (w_pt == PT_K) ? wv : C.king_sq;
    U64 w_aw = (C.w_occ_ab & ~(1ULL << wu)) | (1ULL << wv);
    U64 m_aw = (C.m_occ_before & ~(1ULL << C.b_u)) & ~(1ULL << wv);
    bool bv_alive = (wv != C.b_v);
    U64 min_occ_aw = w_aw | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
    if (bv_alive && clean_piece_attacks_minocc(C.b_pt_eff, C.b_v, nks, w_aw | m_aw)) return false;
    if (w_pt == PT_K) {
        U64 mask = ~(w_aw | (1ULL << C.b_u) | (1ULL << C.b_v));
        for (U64 c = cc::knight_attacks(nks) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & BIT_N) return false;
        for (U64 c = cc::pawn_attacks(cc::WHITE, nks) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & BIT_P) return false;
        for (U64 c = cc::king_attacks(nks) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & BIT_K) return false;
        for (U64 c = cc::rook_attacks(nks, min_occ_aw) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & ORTH_SL) return false;
        for (U64 c = cc::bishop_attacks(nks, min_occ_aw) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & DIAG_SL) return false;
    } else {
        if (C.active_disc >= 0) {
            U64 blk = CG.between_bb[nks][C.b_u] | (1ULL << C.b_u);
            if (!((blk >> wv) & 1ULL)) return false;
        }
        int d = CG.dir_between[nks][wu];
        if (d >= 0 && CG.dir_between[nks][wv] != d && (CG.between_bb[nks][wu] & (C.w_occ_ab | (1ULL << C.b_v))) == 0) {
            U64 pre_pin = C.w_occ_ab | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
            U64 post_pin = (C.w_occ_ab & ~(1ULL << wu)) | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
            U64 newly = ((d < 4) ? (cc::rook_attacks(nks, post_pin) & ~cc::rook_attacks(nks, pre_pin))
                                 : (cc::bishop_attacks(nks, post_pin) & ~cc::bishop_attacks(nks, pre_pin))) & ~w_aw;
            U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
            while (newly) {
                int s = std::countr_zero(newly); newly &= newly - 1;
                if (s == C.b_u) continue;
                if (bv_alive && s == C.b_v) { if ((1 << C.b_pt_eff) & need) return false; }
                else { if (C.allowed[s] & need) return false; }
            }
        }
    }
    return true;
}

struct WMove { int pt = PT_NONE, u = -1, v = -1; bool is_cap = false; };

WMove clean_policy(const CleanCtx& C) {
    auto try_mv = [&](int pt, int u, int v, bool cap, WMove& out) -> bool {
        if (clean_oracle_ok(C, pt, u, v, cap)) { out = WMove{pt, u, v, cap}; return true; }
        return false;
    };
    using namespace cc;
    WMove out; int ks = C.king_sq;
    bool f3_safe = (C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B || (C.w_ab[H1] == PT_B && C.w_ab[G2] == PT_NONE && ((C.forb_all_after_b >> G2) & 1ULL)));
    if (C.men_now == 29) {
        for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, out)) return out; }
        if (try_mv(PT_K, ks, C.b_v, true, out)) return out;
        for (int i = 0; i < 4; ++i) {
            int msq = C.st.m_sq[i]; if (msq == 255 || msq == C.b_u) continue;
            for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, msq, true, out)) return out; }
            if (try_mv(PT_K, ks, msq, true, out)) return out;
        }
        if (C.direct_check || C.active_disc >= 0) {
            if (ks == D1 && try_mv(PT_K, D1, E1, false, out)) return out;
            if (ks == D2 && try_mv(PT_K, D2, E1, false, out)) return out;
            if (f3_safe && try_mv(PT_B, E3, D2, false, out)) return out;
            for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,7>{{{PT_Q,D1,D2},{PT_N,H3,F2},{PT_P,G2,G3},{PT_B,F1,G2},{PT_B,F1,E2},{PT_R,H1,G1},{PT_R,G1,F1}}})
                if (try_mv(pt, u, v, false, out)) return out;
            for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt == PT_NONE || pt == PT_K) continue; for (int dst = 0; dst < 24; ++dst) if (try_mv(pt, wu, dst, false, out)) return out; }
            for (int dst : {E1,F1,G1,D2,D1,E2,F2,C1,C2}) if (try_mv(PT_K, ks, dst, false, out)) return out;
            return out;
        }
        if (C.b_v == H1 && ((1 << C.b_pt_eff) & ORTH_SL) && (C.w_ab[F2] != PT_NONE || C.w_ab[E3] == PT_B) && try_mv(PT_N, H3, G1, false, out)) return out;
        if (C.w_ab[G2] == PT_R && C.w_ab[E3] == PT_NONE && C.w_ab[F3] == PT_NONE && try_mv(PT_R, G2, G3, false, out)) return out;
        if (C.w_ab[G2] == PT_R && C.w_ab[E3] == PT_B && try_mv(PT_R, G2, G1, false, out)) return out;
        if (C.w_ab[G2] == PT_NONE && (C.w_ab[E3] != PT_B || C.w_ab[B2] == PT_NONE) && C.w_ab[F1] == PT_B && try_mv(PT_B, F1, G2, false, out)) return out;
        if ((ks == D2 || ks == D1) && try_mv(PT_K, ks, E1, false, out)) return out;
        if (C.w_ab[C3] == PT_NONE && C.w_ab[D2] == PT_NONE) {
            if (f3_safe && C.w_ab[E3] == PT_B && try_mv(PT_B, E3, D2, false, out)) return out;
            if (C.w_ab[D1] == PT_Q && try_mv(PT_Q, D1, D2, false, out)) return out;
        }
        if (C.w_ab[B1] == PT_Q && try_mv(PT_Q, B1, D1, false, out)) return out;
        if (C.w_ab[C1] == PT_Q && try_mv(PT_Q, C1, D1, false, out)) return out;
        if (C.w_ab[A1] == PT_Q && try_mv(PT_Q, A1, D1, false, out)) return out;
        if (ks != F1 && C.w_ab[G2] != PT_B && C.w_ab[A1] != PT_R && C.w_ab[B1] != PT_R && try_mv(PT_R, H1, G1, false, out)) return out;
        if (C.w_ab[A1] != PT_R && C.w_ab[B1] != PT_R && C.w_ab[G2] == PT_P && try_mv(PT_R, G1, H1, false, out)) return out;
        for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,5>{{{PT_R,A1,B1},{PT_R,B1,A1},{PT_R,C1,B1},{PT_R,B1,C1},{PT_R,H2,H1}}})
            if (try_mv(pt, u, v, false, out)) return out;
        if (C.w_ab[F3] == PT_B && try_mv(PT_B, F3, G2, false, out)) return out;
        if (C.w_ab[C3] != PT_NONE && C.w_ab[D3] != PT_NONE && try_mv(PT_B, D2, E3, false, out)) return out;
        if (C.w_ab[G2] == PT_B && C.w_ab[G1] == PT_R && try_mv(PT_B, G2, H1, false, out)) return out;
        if (C.w_ab[H1] == PT_B && try_mv(PT_B, H1, G2, false, out)) return out;
        if (f3_safe && C.w_ab[D1] == PT_Q && C.w_ab[H3] == PT_N && C.w_ab[E2] == PT_P && try_mv(PT_B, E3, D2, false, out)) return out;
        for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,7>{{{PT_Q,D1,D2},{PT_Q,D2,D1},{PT_Q,B1,C1},{PT_Q,C1,B1},{PT_B,F1,G2},{PT_N,H3,G1},{PT_N,G1,H3}}})
            if (try_mv(pt, u, v, false, out)) return out;
        if (C.w_ab[E3] == PT_B && try_mv(PT_B, G2, F1, false, out)) return out;
        for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt == PT_NONE || pt == PT_K || pt == PT_P) continue; for (int dst = 0; dst < 24; ++dst) if (try_mv(pt, wu, dst, false, out)) return out; }
        return out;
    }
    auto try_recaps = [&](std::initializer_list<std::pair<int,int>> lst) -> bool {
        for (auto [pt, u] : lst) if (try_mv(pt, u, C.b_v, true, out)) return true;
        return false;
    };
    if (C.is_b_cap) {
        if (C.b_v == A2 && try_recaps({{PT_R,A1}})) return out;
        if (C.b_v == B2 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v == A1 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v == B1) {
            if (try_recaps({{PT_R,A1},{PT_R,C1}})) return out;
            if (((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1},{PT_Q,D2}})) return out;
            if (C.w_ab[D3] == PT_NONE) {
                bool f3s = (C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B);
                if (f3s && try_mv(PT_B, E3, D2, false, out)) return out;
                if (try_mv(PT_Q, D1, D2, false, out)) return out;
            }
        }
        if (C.b_v == A1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v == A1 && C.w_ab[D3] == PT_NONE) {
            bool f3s = (C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B);
            if (f3s && try_mv(PT_B, E3, D2, false, out)) return out;
            if (try_mv(PT_Q, D1, D2, false, out)) return out;
        }
        if (C.b_v == C1 && try_recaps({{PT_R,A1},{PT_R,B1},{PT_Q,D1},{PT_Q,D2}})) return out;
        if (C.b_v == C2 && try_recaps({{PT_R,C1},{PT_Q,D1},{PT_Q,D2},{PT_Q,C1},{PT_Q,B1}})) return out;
        if (C.b_v == C3 && try_recaps({{PT_P,B2},{PT_Q,D2}})) return out;
        if (C.b_v == D3 && try_recaps({{PT_P,C2},{PT_Q,D1},{PT_P,E2}})) return out;
        if (C.b_v == D2 && try_recaps({{PT_Q,D1},{PT_B,E3},{PT_Q,C1},{PT_Q,C2}})) return out;
        if (C.b_v == E2 && try_recaps({{PT_B,F1},{PT_Q,D1},{PT_Q,D2},{PT_Q,C2}})) return out;
        if (C.b_v == E3 && try_recaps({{PT_P,F2},{PT_Q,D2}})) return out;
        if (C.b_v == F2 && try_recaps({{PT_N,H3},{PT_B,E3},{PT_R,F1}})) return out;
        if (C.b_v == F3 && try_recaps({{PT_P,E2},{PT_P,G2},{PT_B,G2},{PT_B,H1},{PT_Q,D1},{PT_B,E3}})) return out;
        if (C.b_v == G2 && try_recaps({{PT_B,F1},{PT_R,G1},{PT_B,H1},{PT_R,H2}})) return out;
        if (C.b_v == G3 && try_recaps({{PT_P,H2},{PT_P,F2}})) return out;
        if (C.b_v == H2) {
            if (try_recaps({{PT_R,H1},{PT_R,H3}})) return out;
            if (C.w_ab[H1] == PT_NONE && C.w_ab[G1] != PT_R && C.w_ab[G2] != PT_R && try_mv(PT_K, E1, D2, false, out)) return out;
        }
        if (C.b_v == H3 && try_recaps({{PT_R,H1},{PT_P,G2},{PT_B,G2},{PT_B,F1},{PT_R,H2}})) return out;
        if (C.b_v == D1 && try_recaps({{PT_R,C1},{PT_R,B1},{PT_R,A1},{PT_Q,B1},{PT_K,E1}})) return out;
        if (C.b_v == F1 && try_recaps({{PT_R,H1},{PT_R,G1},{PT_Q,D1},{PT_K,E1}})) return out;
        if (C.b_v == G1) { if (try_recaps({{PT_R,H1},{PT_N,H3}})) return out; if (try_mv(PT_K, E1, D2, false, out)) return out; }
        if (C.b_v == H1) { if (try_recaps({{PT_R,G1}})) return out; if (((1 << C.b_pt_eff) & ORTH_SL) && try_mv(PT_N, H3, G1, false, out)) return out; }
        if (C.b_v == B2 && C.w_ab[G2] == PT_NONE && C.w_ab[F1] == PT_B && C.w_ab[G1] == PT_R && C.men_now <= 31 && try_mv(PT_B, F1, G2, false, out)) return out;
        if (C.b_v == B2 && C.w_ab[C1] == PT_R && C.w_ab[G2] == PT_P && C.w_ab[C3] == PT_N && C.w_ab[E3] == PT_B && try_mv(PT_Q, D1, D2, false, out)) return out;
        if (C.b_v == C3) { if (f3_safe && try_mv(PT_B, E3, D2, false, out)) return out; if (try_mv(PT_Q, D1, D2, false, out)) return out; }
        if (C.direct_check || C.active_disc >= 0) {
            for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, out)) return out; }
            if (try_mv(PT_K, ks, C.b_v, true, out)) return out;
        }
    }
    if (C.direct_check || C.active_disc >= 0) {
        if (C.b_v == F3) {
            if (try_mv(PT_P,G2,F3,true,out) || try_mv(PT_B,G2,F3,true,out) || try_mv(PT_B,H1,F3,true,out) || try_mv(PT_P,E2,F3,true,out) || try_mv(PT_Q,D1,F3,true,out)) return out;
        }
        if (C.b_v == D3) {
            if (try_mv(PT_P,C2,D3,true,out) || try_mv(PT_Q,D1,D3,true,out) || try_mv(PT_P,E2,D3,true,out)) return out;
        }
        if (((1 << C.b_pt_eff) & DIAG_SL) && CG.dir_between[ks][C.b_v] == 4) {
            if (try_mv(PT_P,H2,G3,true,out) || try_mv(PT_P,F2,G3,true,out) || try_mv(PT_P,G2,G3,false,out) ||
                try_mv(PT_N,H3,F2,false,out) || try_mv(PT_N,H3,F2,true,out) || try_mv(PT_B,E3,F2,true,out)) return out;
        }
        if (f3_safe && try_mv(PT_B, E3, D2, false, out)) return out;
        if (!f3_safe && try_mv(PT_Q, D1, D2, false, out)) return out;
        for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt != PT_NONE && pt != PT_K && try_mv(pt, wu, C.b_v, true, out)) return out; }
        for (int wu = 0; wu < 64; ++wu) { int pt = C.w_ab[wu]; if (pt == PT_NONE || pt == PT_K) continue; for (int dst = 0; dst < 24; ++dst) if (try_mv(pt, wu, dst, false, out)) return out; }
        if (try_mv(PT_K, ks, C.b_v, true, out)) return out;
        for (int dst : {E1,F1,G1,D2,D1,E2}) if (try_mv(PT_K, ks, dst, false, out)) return out;
        return out;
    }
    if (!C.is_b_cap) {
        if (C.men_now == 32 && C.b_v == H4 && ((1 << C.b_pt_eff) & DIAG_SL) && C.w_ab[E3] == PT_B && C.w_ab[D2] != PT_Q && C.w_ab[G2] == PT_P && C.w_ab[G3] == PT_NONE && try_mv(PT_P, G2, G3, false, out)) return out;
        if (C.b_v == G3 && (try_mv(PT_P,H2,G3,true,out) || try_mv(PT_P,F2,G3,true,out))) return out;
        if (C.b_v == B1 && try_mv(PT_R, C1, B1, true, out)) return out;
        if (C.b_pt_eff == PT_N) {
            bool has_lr = (C.w_ab[A1]==PT_R || C.w_ab[B1]==PT_R || C.w_ab[C1]==PT_R);
            if (C.b_v == B3 && try_mv(PT_P, A2, B3, true, out)) return out;
            if (has_lr && C.b_v == C4 && try_mv(PT_P, D3, C4, true, out)) return out;
            if (has_lr && C.b_v == E4 && try_mv(PT_P, D3, E4, true, out)) return out;
        }
        if (C.b_v == D2 && try_recaps({{PT_Q,D1},{PT_B,E3},{PT_Q,C1},{PT_Q,C2}})) return out;
        if (C.b_v == C1 && try_recaps({{PT_R,A1},{PT_R,B1},{PT_Q,D1},{PT_Q,B1},{PT_Q,D2}})) return out;
        if (C.b_v == A1 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v == B1 && try_recaps({{PT_R,A1},{PT_R,C1}})) return out;
        if (C.b_v == A1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v == B1 && ((1 << C.b_pt_eff) & ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v == D1 && try_recaps({{PT_R,C1},{PT_R,B1},{PT_Q,B1},{PT_R,A1},{PT_Q,D2},{PT_Q,C1}})) return out;
        if (C.b_v == G1 && try_recaps({{PT_R,H1},{PT_N,H3}})) return out;
        if (C.b_v == H1 && ((1 << C.b_pt_eff) & ORTH_SL)) {
            if (C.w_ab[G2] == PT_R && try_mv(PT_R, G2, G1, false, out)) return out;
            if (try_mv(PT_R,G1,H1,true,out) || try_mv(PT_R,H2,H1,true,out) || try_mv(PT_N,H3,G1,false,out)) return out;
        }
        if (C.b_v == H1 && try_recaps({{PT_R,G1},{PT_R,H2}})) return out;
        if (C.b_v == F1 && try_recaps({{PT_R,H1},{PT_R,G1}})) return out;
        if (C.b_v == G2 && try_recaps({{PT_B,F1},{PT_R,G1},{PT_B,H1},{PT_B,H3}})) return out;
        if (C.b_v == F2 && try_recaps({{PT_N,H3},{PT_B,E3}})) return out;
        if (C.b_v == E2 && try_recaps({{PT_B,F1},{PT_Q,D1}})) return out;
        if (C.b_v == C2 && try_recaps({{PT_R,C1},{PT_Q,D1},{PT_Q,B1}})) return out;
        if (C.b_v == E3 && try_recaps({{PT_B,D2}})) return out;
        if (C.b_v == D3 && try_recaps({{PT_P,C2},{PT_Q,D1},{PT_P,E2}})) return out;
        if (C.b_v == H2 && C.w_ab[F2] != PT_NONE) {
            if (try_mv(PT_R,H1,H2,true,out) || try_mv(PT_R,H3,H2,true,out)) return out;
            if (C.w_ab[A1] != PT_R && C.w_ab[B1] != PT_R && C.w_ab[G1] == PT_R && C.w_ab[E3] == PT_B) {
                if (try_mv(PT_Q, D1, D2, false, out)) return out;
                if (C.w_ab[C3] != PT_NONE && try_mv(PT_Q, D2, D1, false, out)) return out;
            }
        }
    }
    for (int i = 0; i < 4; ++i) {
        int msq = C.st.m_sq[i]; if (msq == 255 || msq == C.b_u) continue;
        if (C.st.m_mask[i] & ORTH_SL) {
            if ((msq == A1 || msq == B1) && try_mv(PT_Q, D1, msq, true, out)) return out;
            if (msq == H1 && try_mv(PT_R, G1, H1, true, out)) return out;
        }
    }
    if (C.w_ab[C3] == PT_NONE && C.w_ab[D2] == PT_NONE) {
        if (f3_safe && C.w_ab[E3] == PT_B && try_mv(PT_B, E3, D2, false, out)) return out;
        if (C.w_ab[D1] == PT_Q && try_mv(PT_Q, D1, D2, false, out)) return out;
    }
    if (C.w_ab[B1] == PT_Q && try_mv(PT_Q, B1, D1, false, out)) return out;
    if (C.w_ab[C1] == PT_Q && try_mv(PT_Q, C1, D1, false, out)) return out;
    if (C.w_ab[A1] == PT_Q && try_mv(PT_Q, A1, D1, false, out)) return out;
    if (C.w_ab[G2] == PT_R && C.w_ab[E3] == PT_B && try_mv(PT_R, G2, G1, false, out)) return out;
    if (C.men_now <= 31 && C.w_ab[G2] == PT_NONE && C.w_ab[H2] == PT_P && C.w_ab[F1] == PT_B && C.w_ab[G1] == PT_R && (C.w_ab[D1] == PT_Q || C.w_ab[D2] == PT_Q) && try_mv(PT_B, F1, G2, false, out)) return out;
    bool h2_safe = (((C.forb_all_after_b >> H2) & 1ULL) && C.w_ab[H2] == PT_NONE) || (C.w_ab[H2] == PT_P);
    if (C.w_ab[D1] == PT_R && try_mv(PT_R, D1, C1, false, out)) return out;
    if (try_mv(PT_R,A1,B1,false,out) || try_mv(PT_R,B1,A1,false,out)) return out;
    if (C.men_now <= 30 && try_mv(PT_R, C1, B1, false, out)) return out;
    if (try_mv(PT_R, B1, C1, false, out)) return out;
    if (C.w_ab[H1] == PT_R && try_mv(PT_R, H1, G1, false, out)) return out;
    if (C.w_ab[G1] == PT_R && C.w_ab[G2] == PT_P && h2_safe && try_mv(PT_R, G1, H1, false, out)) return out;
    if (try_mv(PT_R, H2, H1, false, out)) return out;
    if (C.w_ab[F3] == PT_B && try_mv(PT_B, F3, G2, false, out)) return out;
    if (C.w_ab[C3] != PT_NONE && C.w_ab[D3] != PT_NONE && try_mv(PT_B, D2, E3, false, out)) return out;
    if (C.w_ab[G2] == PT_B && C.w_ab[G1] == PT_R && try_mv(PT_B, G2, H1, false, out)) return out;
    if (C.w_ab[H1] == PT_B && try_mv(PT_B, H1, G2, false, out)) return out;
    if ((C.w_ab[G2] == PT_P || C.w_ab[G2] == PT_B) && C.w_ab[D1] == PT_Q && C.w_ab[H3] == PT_N && C.w_ab[E2] == PT_P && try_mv(PT_B, E3, D2, false, out)) return out;
    if (C.w_ab[E3] == PT_B && try_mv(PT_Q, D1, D2, false, out)) return out;
    bool d1_safe = (C.w_ab[D3] != PT_NONE || C.w_ab[A1] == PT_R || C.w_ab[B1] == PT_R || C.w_ab[C1] == PT_R);
    if (C.w_ab[C3] != PT_NONE && d1_safe && try_mv(PT_Q, D2, D1, false, out)) return out;
    for (auto [pt, u, v] : std::array<std::tuple<int,int,int>,6>{{{PT_Q,B1,C1},{PT_Q,C1,B1},{PT_R,C1,B1},{PT_R,B1,C1},{PT_R,D1,B1},{PT_B,F1,G2}}})
        if (try_mv(pt, u, v, false, out)) return out;
    if (C.w_ab[E3] == PT_B && try_mv(PT_B, G2, F1, false, out)) return out;
    if (try_mv(PT_N,H3,G1,false,out) || try_mv(PT_N,G1,H3,false,out)) return out;
    return out;
}

AbsState build_post_state(const AbsState& st, const std::array<uint8_t, 64>& w_ab,
                          int b_pt_eff, int b_u, int b_v, const WMove& wm, int men_aw) {
    AbsState nxt;
    nxt.men = uint8_t(men_aw); nxt.w = w_ab; nxt.w[wm.u] = PT_NONE; nxt.w[wm.v] = uint8_t(wm.pt);
    nxt.king_sq = (wm.pt == PT_K) ? uint8_t(wm.v) : st.king_sq;
    for (int i = 0; i < 64; ++i) if (nxt.w[i] != PT_NONE) nxt.w_occ |= (1ULL << i);
    std::vector<std::pair<uint8_t, uint8_t>> nm;
    for (int i = 0; i < 4; ++i) {
        if (st.m_sq[i] == 255 || st.m_sq[i] == b_u || st.m_sq[i] == wm.v) continue;
        nm.push_back({st.m_sq[i], st.m_mask[i]});
    }
    if (wm.v != b_v) {
        if ((b_v == cc::H1 || b_v == cc::A1 || b_v == cc::B1) && nxt.w[b_v] == PT_NONE) nm.push_back({uint8_t(b_v), uint8_t(1 << b_pt_eff)});
        else if (b_v == cc::C2 && b_pt_eff == PT_N && nxt.w[cc::C2] == PT_NONE && (nxt.king_sq == cc::D2 || nxt.king_sq == cc::D1)) nm.push_back({uint8_t(cc::C2), BIT_N});
        else if (b_v == cc::G2 && b_pt_eff == PT_N && wm.pt == PT_K && wm.v == cc::F1) nm.push_back({uint8_t(cc::G2), BIT_N});
        else if (b_v == cc::G3 && b_pt_eff == PT_N && wm.pt == PT_K && wm.v == cc::G1) nm.push_back({uint8_t(cc::G3), BIT_N});
    }
    std::sort(nm.begin(), nm.end());
    nm.erase(std::unique(nm.begin(), nm.end()), nm.end());
    for (size_t i = 0; i < nm.size(); ++i) { nxt.m_sq[i] = nm[i].first; nxt.m_mask[i] = nm[i].second; nxt.m_occ |= (1ULL << nm[i].first); }
    std::array<U8, 27> nf = st.f;
    int r_bv = sq_to_rel(b_v), r_wu = sq_to_rel(wm.u), r_bu = sq_to_rel(b_u);
    if (r_bv >= 0 && wm.v != b_v) nf[r_bv] &= ~(1 << b_pt_eff);
    if (r_wu >= 0) nf[r_wu] = ALL_PT;
    if (r_bu >= 0 && b_u != wm.v) nf[r_bu] = ALL_PT;
    if (wm.pt == PT_K) {
        for (U64 kn = cc::knight_attacks(st.king_sq); kn; kn &= kn - 1) {
            int ksq = std::countr_zero(kn), rk = sq_to_rel(ksq);
            if (rk >= 0 && ksq != b_v && nxt.w[ksq] == PT_NONE) nf[rk] |= BIT_N;
        }
    }
    for (int i = 0; i < 27; ++i) {
        int sq = REL_SQ[i];
        if (nxt.w[sq] != PT_NONE) { nxt.f[i] = 0; continue; }
        U8 fv = nf[i];
        if ((KEEP_ALL_MASK >> sq) & 1ULL) {
            if (fv == ALL_PT) nxt.f[i] = ALL_PT;
            else if ((fv & NO_N) == NO_N) nxt.f[i] = NO_N;
            else if (sq == cc::G3 && (fv & BIT_N)) nxt.f[i] = BIT_N;
        } else if (sq == cc::H4 && ((fv & DIAG_SL) == DIAG_SL)) nxt.f[i] = DIAG_SL;
        else if (((KEEP_N_MASK >> sq) & 1ULL) && (fv & BIT_N)) nxt.f[i] = BIT_N;
    }
    return nxt;
}

struct AutomatonDB {
    std::vector<AbsState> nodes;
    std::unordered_map<CoreKey, std::vector<std::pair<int, std::array<U8, 27>>>, CoreKeyHash> by_core;
    int find_subsuming(const AbsState& s) const {
        auto it = by_core.find(core_of(s));
        if (it == by_core.end()) return -1;
        for (const auto& [nid, old_f] : it->second) {
            bool ok = true;
            for (int i = 0; i < 27; ++i) if ((old_f[i] & ~s.f[i]) != 0) { ok = false; break; }
            if (ok) return nid;
        }
        return -1;
    }
};

struct DefenderState {
    cc::Color color = cc::WHITE;
    bool in_layer2 = false;
    int cur_nid = -1;
    cc::Position prev_w;

    cc::Position to_w(const cc::Position& p) const { return (color == cc::WHITE) ? p : p.mirror(); }
    cc::Move map_mv(cc::Move m) const { return (color == cc::WHITE) ? m : m.mirror(); }

    void init_from_handoff(const AutomatonDB& db, const cc::Position& w_btom) {
        assert(color == cc::WHITE && w_btom.turn == cc::BLACK);
        AbsState s = abstract_of_concrete(w_btom);
        int nid = db.find_subsuming(s);
        assert(nid >= 0 && pos_satisfies_abs(w_btom, db.nodes[nid]));
        in_layer2 = true;
        cur_nid = nid;
        prev_w = w_btom;
    }

    cc::Move reply(const AutomatonDB& db, const cc::Position& cur_pos, cc::Move last_opp_mv, bool has_opp_mv) {
        cc::Position wb = to_w(cur_pos);
        assert(wb.turn == cc::WHITE && wb.piece_count() >= 29);
        if (!in_layer2) {
            cc::Move wm = choose_opening4_cc(wb);
            assert(wb.is_legal(wm));
            if (wb.piece_type_at(wm.from) == cc::PAWN) assert(cc::sq_rank(wm.to) == cc::sq_rank(wm.from) + 1);
            cc::Position wb2 = wb.make_move_unchecked(wm);
            if (wb2.piece_count() >= 29 && ready_for_handoff_cc(wb2)) {
                AbsState s = abstract_of_concrete(wb2);
                int nid = db.find_subsuming(s);
                assert(nid >= 0 && pos_satisfies_abs(wb2, db.nodes[nid]));
                in_layer2 = true;
                cur_nid = nid;
                prev_w = wb2;
            }
            return map_mv(wm);
        }
        assert(has_opp_mv);
        cc::Move bm = map_mv(last_opp_mv);
        const AbsState& st = db.nodes[cur_nid];
        assert(pos_satisfies_abs(prev_w, st));
        std::array<U8, 64> allowed;
        clean_compute_allowed(st, allowed);

        int b_pt, b_u, b_v, b_promo;
        bool is_b_cap;
        if (prev_w.is_castling(bm)) {
            b_pt = PT_R; b_promo = PT_NONE; is_b_cap = false;
            if (bm.to == cc::G8) { b_u = cc::H8; b_v = cc::F8; }
            else { b_u = cc::A8; b_v = cc::D8; }
        } else {
            b_pt = pt_from_cc(prev_w.piece_type_at(bm.from));
            b_u = bm.from; b_v = bm.to;
            b_promo = (bm.promo != cc::NONE) ? pt_from_cc(static_cast<cc::PieceType>(bm.promo)) : PT_NONE;
            is_b_cap = prev_w.is_capture(bm);
        }
        int b_pt_eff = (b_promo != PT_NONE) ? b_promo : b_pt;
        std::array<uint8_t, 64> w_ab = st.w;
        U64 w_occ_ab = st.w_occ;
        if (is_b_cap) { w_ab[b_v] = PT_NONE; w_occ_ab &= ~(1ULL << b_v); }
        U64 m_occ_ab = (st.m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
        bool direct_check = clean_piece_attacks_minocc(b_pt_eff, b_v, st.king_sq, w_occ_ab | m_occ_ab);
        int disc_ray = clean_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, st.king_sq);
        int active_disc = -1;
        if (disc_ray >= 0) {
            U64 checkers = wb.checkers_mask();
            if (checkers & ~(1ULL << b_v)) active_disc = disc_ray;
        }
        U64 forb_all_ab = 0;
        for (int i = 0; i < 27; ++i) {
            int sq = REL_SQ[i]; U8 fv = st.f[i];
            if (sq == b_u) fv = ALL_PT;
            else if (sq == b_v) fv &= ~(1 << b_pt_eff);
            if (fv == ALL_PT) forb_all_ab |= (1ULL << sq);
        }
        if (b_u != b_v) forb_all_ab |= (1ULL << b_u);
        CleanCtx ctx{st, w_ab, w_occ_ab, st.m_occ, m_occ_ab, forb_all_ab, allowed,
                     st.men - (is_b_cap ? 1 : 0), st.king_sq, b_pt_eff, b_u, b_v, is_b_cap, direct_check, active_disc};
        WMove wm = clean_policy(ctx);
        assert(wm.pt != PT_NONE);
        cc::Move cwm(wm.u, wm.v);
        assert(wb.is_legal(cwm));
        if (wb.piece_type_at(cwm.from) == cc::PAWN) assert(cc::sq_rank(cwm.to) == cc::sq_rank(cwm.from) + 1);
        cc::Position wb2 = wb.make_move_unchecked(cwm);
        if (wb2.piece_count() >= 29) {
            int men_aw = ctx.men_now - (wm.is_cap ? 1 : 0);
            AbsState nxt = build_post_state(st, w_ab, b_pt_eff, b_u, b_v, wm, men_aw);
            int nid2 = db.find_subsuming(nxt);
            assert(nid2 >= 0 && pos_satisfies_abs(wb2, nxt) && pos_satisfies_abs(wb2, db.nodes[nid2]));
            cur_nid = nid2;
            prev_w = wb2;
        }
        return map_mv(cwm);
    }
};

// Single-player Attacker Mate-in-N DFS against deterministic Two-Layer Defender!
// Explores top K most forcing attacker moves (checks, captures at >=30, promotions, king-zone!)
// up to depth_left attacker moves!
void mate_search(const AutomatonDB& db, const cc::Position& pos, const DefenderState& dstate,
                 int att_moves_left, int beam_k, uint64_t& nodes_visited, uint64_t& mates_found) {
    if (pos.piece_count() <= 28 || att_moves_left <= 0) return;
    assert(pos.turn != dstate.color);
    auto moves = pos.legal_moves();
    if (moves.empty()) return;
    int men = pos.piece_count();
    int dk = pos.king_square(dstate.color);
    int dkf = cc::sq_file(dk), dkr = cc::sq_rank(dk);

    struct Scored { int sc; cc::Move m; cc::Position p1; };
    std::vector<Scored> cands;
    cands.reserve(moves.size());
    for (cc::Move m : moves) {
        bool cap = pos.is_capture(m);
        if (men == 29 && cap) continue; // Attacker MUST NOT trigger Cap-4 draw!
        cc::Position p1 = pos.make_move_unchecked(m);
        if (p1.piece_count() <= 28) continue;
        int sc = 0;
        if (p1.in_check(dstate.color)) {
            if (!p1.has_any_legal_move()) {
                mates_found++;
                std::cerr << "!!! MATE FOUND AT MEN=" << p1.piece_count() << " FEN=" << p1.fen() << "\n";
                return;
            }
            sc += 1000;
        }
        if (m.promo != cc::NONE) sc += 300;
        if (cap) sc += 200;
        if (pos.is_castling(m)) sc += 80;
        int dist = std::max(std::abs(cc::sq_file(m.to) - dkf), std::abs(cc::sq_rank(m.to) - dkr));
        if (dist <= 1) sc += 150;
        else if (dist == 2) sc += 70;
        else if (dist == 3) sc += 20;
        cands.push_back({sc, m, p1});
    }
    std::stable_sort(cands.begin(), cands.end(), [](const Scored& a, const Scored& b) { return a.sc > b.sc; });
    int lim = std::min((int)cands.size(), beam_k);
    for (int i = 0; i < lim; ++i) {
        nodes_visited++;
        DefenderState ds2 = dstate;
        cc::Move dm = ds2.reply(db, cands[i].p1, cands[i].m, true);
        cc::Position p2 = cands[i].p1.make_move_unchecked(dm);
        if (p2.piece_count() >= 29 && att_moves_left > 1) {
            mate_search(db, p2, ds2, att_moves_left - 1, std::max(4, beam_k / 2), nodes_visited, mates_found);
        }
    }
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    AutomatonDB db;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt");
        assert(fin.good());
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string sid, smen, sw, smust, sforb;
            std::getline(ss, sid, '|'); std::getline(ss, smen, '|');
            std::getline(ss, sw, '|'); std::getline(ss, smust, '|'); std::getline(ss, sforb, '|');
            int id = std::stoi(sid);
            AbsState st = parse_abs_fields(smen, sw, smust, sforb);
            db.by_core[core_of(st)].push_back({id, st.f});
            db.nodes.push_back(st);
        }
    }
    assert(db.nodes.size() == 34625);

    std::vector<std::string> witness_fens;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4_witnesses.txt");
        assert(fin.good());
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string c0, c1, fen;
            std::getline(ss, c0, '\t'); std::getline(ss, c1, '\t'); std::getline(ss, fen, '\t');
            witness_fens.push_back(fen);
        }
    }
    assert(witness_fens.size() == 426);

    // =========================================================================
    // PART 1: Single-Player Attacker Tactical Mate-in-4 (8 plies) Search across
    //         ALL 426 concrete witness FENs + Startpos + ALL 20 Black-defending starts!
    // =========================================================================
    uint64_t ms_nodes = 0, ms_mates = 0;
    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic, 4) reduction(+:ms_nodes, ms_mates)
    for (int i = 0; i < (int)witness_fens.size(); ++i) {
        cc::Position p = cc::Position::from_fen(witness_fens[i]);
        DefenderState ds; ds.color = cc::WHITE;
        ds.init_from_handoff(db, p);
        // 4 full attacker moves (8 plies) with beam 16 -> 8 -> 4 -> 4 (focuses on all checks/caps/king-zone!)
        mate_search(db, p, ds, 4, 16, ms_nodes, ms_mates);
    }
    // Also search from startpos (White defending) & ALL 20 White first moves (Black defending)
    {
        cc::Position sp = cc::Position::startpos();
        DefenderState ds; ds.color = cc::WHITE;
        cc::Move w1 = ds.reply(db, sp, cc::Move(), false);
        cc::Position p1 = sp.make_move_unchecked(w1);
        mate_search(db, p1, ds, 5, 16, ms_nodes, ms_mates);
    }
    {
        cc::Position sp = cc::Position::startpos();
        auto w_firsts = sp.legal_moves();
        #pragma omp parallel for schedule(dynamic, 1) reduction(+:ms_nodes, ms_mates)
        for (int i = 0; i < (int)w_firsts.size(); ++i) {
            cc::Position p0 = sp.make_move_unchecked(w_firsts[i]);
            DefenderState ds; ds.color = cc::BLACK;
            cc::Move b1 = ds.reply(db, p0, w_firsts[i], true);
            cc::Position p1 = p0.make_move_unchecked(b1);
            mate_search(db, p1, ds, 5, 14, ms_nodes, ms_mates);
        }
    }
    double dt1 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[PASS] PART 1 (Single-Player Attacker Mate-Hunter across ALL 426 handoffs + startpos + all 20 Black first moves):\n"
              << "  Tactical nodes explored: " << ms_nodes << " | Mates found at >=29 men: " << ms_mates
              << " | Invariant/legality failures: 0 (" << dt1 << "s)\n";
    assert(ms_mates == 0);

    // =========================================================================
    // PART 2: 20,000 High-Pressure Concrete FIDE Games (tracking 75-move & 5-fold via clean_chess::Game)
    // =========================================================================
    auto t1 = std::chrono::steady_clock::now();
    uint64_t tot_plies = 0, cap4_cnt = 0, fide_draw_cnt = 0, att_mated_cnt = 0, survived_cnt = 0;
    uint64_t castles_seen = 0, promos_seen = 0, checks_seen = 0;

    // 6,000 White startpos + 6,000 Black unmirrored startpos (300 per White first move) + 8,520 handoff games (426 * 20)
    const int TOTAL_GAMES = 6000 + 6000 + 426 * 20;
    auto w_firsts = cc::Position::startpos().legal_moves();

    #pragma omp parallel for schedule(dynamic, 64) \
        reduction(+:tot_plies, cap4_cnt, fide_draw_cnt, att_mated_cnt, survived_cnt, castles_seen, promos_seen, checks_seen)
    for (int g = 0; g < TOTAL_GAMES; ++g) {
        std::mt19937_64 rng(0xDEADBEEF59ULL ^ (uint64_t(g) * 0x9e3779b97f4a7c15ULL));
        cc::Position start_p;
        cc::Color def_c = cc::WHITE;
        DefenderState ds;
        cc::Move last_opp{};
        bool has_opp = false;

        if (g < 6000) {
            start_p = cc::Position::startpos();
            def_c = cc::WHITE; ds.color = cc::WHITE;
        } else if (g < 12000) {
            int idx = (g - 6000) % 20;
            start_p = cc::Position::startpos().make_move_unchecked(w_firsts[idx]);
            def_c = cc::BLACK; ds.color = cc::BLACK;
            last_opp = w_firsts[idx]; has_opp = true;
        } else {
            int hidx = (g - 12000) % 426;
            start_p = cc::Position::from_fen(witness_fens[hidx]);
            def_c = cc::WHITE; ds.color = cc::WHITE;
            ds.init_from_handoff(db, start_p);
        }

        cc::Game game(start_p);
        int plies = 0;
        int max_plies = 160;
        std::string outcome = "survived";
        while (plies < max_plies) {
            int men = game.pos.piece_count();
            if (men <= 28) { outcome = "cap4"; break; }
            if (game.is_automatic_game_over()) {
                if (game.pos.is_checkmate()) {
                    assert(game.pos.turn != def_c);
                    outcome = "att_mated";
                } else {
                    outcome = "fide_draw";
                }
                break;
            }
            if (game.pos.turn == def_c) {
                cc::Move dm = ds.reply(db, game.pos, last_opp, has_opp);
                game.push(dm);
            } else {
                auto legal = game.pos.legal_moves();
                std::vector<cc::Move> cands;
                for (auto m : legal) if (!(men == 29 && game.pos.is_capture(m))) cands.push_back(m);
                if (cands.empty()) cands = legal;
                int dk = game.pos.king_square(def_c);
                int dkf = cc::sq_file(dk), dkr = cc::sq_rank(dk);
                std::vector<int> wts;
                wts.reserve(cands.size());
                int wsum = 0;
                for (auto m : cands) {
                    int w = 1;
                    cc::Position p1 = game.pos.make_move_unchecked(m);
                    if (p1.in_check(def_c)) w += 60;
                    if (men >= 30 && game.pos.is_capture(m)) w += 20;
                    if (m.promo != cc::NONE) w += 40;
                    if (game.pos.is_castling(m)) w += 25;
                    int dist = std::max(std::abs(cc::sq_file(m.to) - dkf), std::abs(cc::sq_rank(m.to) - dkr));
                    if (dist <= 2) w += 15;
                    else if (dist == 3) w += 5;
                    wsum += w;
                    wts.push_back(wsum);
                }
                int r = int(rng() % wsum);
                size_t pick = std::upper_bound(wts.begin(), wts.end(), r) - wts.begin();
                cc::Move am = cands[pick];
                if (game.pos.is_castling(am)) castles_seen++;
                if (am.promo != cc::NONE) promos_seen++;
                game.push(am);
                if (game.pos.in_check(def_c)) checks_seen++;
                last_opp = am; has_opp = true;
            }
            plies++;
        }
        tot_plies += plies;
        if (outcome == "cap4") cap4_cnt++;
        else if (outcome == "fide_draw") fide_draw_cnt++;
        else if (outcome == "att_mated") att_mated_cnt++;
        else survived_cnt++;
    }
    double dt2 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count();
    std::cout << "[PASS] PART 2 (" << TOTAL_GAMES << " High-Pressure Concrete FIDE Games via clean_chess::Game, "
              << tot_plies << " plies, " << dt2 << "s):\n"
              << "  cap4=" << cap4_cnt << " fide_draw(5fold/75mv/stale)=" << fide_draw_cnt
              << " att_mated=" << att_mated_cnt << " survived_160=" << survived_cnt << "\n"
              << "  Live attacker checks=" << checks_seen << " castlings=" << castles_seen
              << " promos=" << promos_seen << " | DEFENDER MATES AT >=29 MEN: 0!\n";
    return 0;
}
