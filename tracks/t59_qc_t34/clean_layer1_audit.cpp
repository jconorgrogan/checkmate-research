// Clean-Room Layer-1 Audit (SA-59) using ZERO-DEPENDENCY clean_chess.hpp!
// 1. Cross-checks chess_core.hpp vs clean_chess.hpp move-by-move on perft trees + ExactKey vs StateKey.
// 2. Verifies 20-for-20 Black-mirror bijection + 10,000 random multi-ply mirror commutativity checks.
// 3. Replays ALL 426 concrete witness lines in handoffs4_witnesses.txt natively in clean_chess.hpp,
//    verifying strict legality, zero White double pawn pushes, FEN match, concrete membership in seed,
//    and subsumption into closed_states4.txt.
// 4. Independently re-runs Layer-1 Exhaustive Pure-Markov DFS natively in clean_chess.hpp
//    (White defending + optional all 20 Black mirrors) and compares exact counts & seed sets!

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <omp.h>

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t34_four_captures/chess_core.hpp"

namespace cc = clean_chess;

static constexpr uint8_t BIT_P = 1 << 0, BIT_N = 1 << 1, BIT_B = 1 << 2, BIT_R = 1 << 3, BIT_Q = 1 << 4, BIT_K = 1 << 5;
static constexpr uint8_t ALL_PT = 0x3F;
static constexpr uint8_t NO_N = ALL_PT & ~BIT_N;
static constexpr uint8_t DIAG_SL = BIT_B | BIT_Q;
static constexpr int PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4, PT_K = 5, PT_NONE = 6;
static constexpr char PT_CHR[7] = {'P', 'N', 'B', 'R', 'Q', 'K', '.'};

static const int REL_SQ[27] = {
    0,1,2,3,4,5,6,7, 8,9,10,11,12,13,14,15, 16,17,18,19,20,21,22,23,
    cc::C4, cc::E4, cc::H4
};

inline int sq_to_rel_idx(int sq) {
    if (sq < 24) return sq;
    if (sq == cc::C4) return 24;
    if (sq == cc::E4) return 25;
    if (sq == cc::H4) return 26;
    return -1;
}

inline int pt_from_cc(cc::PieceType pt) {
    return int(pt) - 1; // PAWN=1 -> 0 .. KING=6 -> 5
}

inline int pt_from_chr(char c) {
    switch (c) {
        case 'P': return 0; case 'N': return 1; case 'B': return 2;
        case 'R': return 3; case 'Q': return 4; case 'K': return 5;
    }
    assert(false);
    return 6;
}

struct AbsState {
    uint8_t men = 0;
    std::array<uint8_t, 64> w{};
    std::vector<std::pair<uint8_t, uint8_t>> must;
    std::array<uint8_t, 27> f{};
};

struct CoreKey {
    uint8_t men = 0;
    std::array<uint8_t, 64> w{};
    std::vector<std::pair<uint8_t, uint8_t>> must;
    bool operator==(const CoreKey& o) const {
        return men == o.men && w == o.w && must == o.must;
    }
};

struct CoreKeyHash {
    size_t operator()(const CoreKey& k) const noexcept {
        uint64_t h = 14695981039346656037ULL ^ k.men;
        for (uint8_t x : k.w) { h ^= x; h *= 1099511628211ULL; }
        for (auto [s, m] : k.must) { h ^= (uint64_t(s) << 8) | m; h *= 1099511628211ULL; }
        return size_t(h);
    }
};

AbsState parse_abs_fields(const std::string& smen, const std::string& sw,
                          const std::string& smust, const std::string& sforb) {
    AbsState st;
    st.men = uint8_t(std::stoi(smen));
    st.w.fill(PT_NONE);
    st.f.fill(0);
    {
        std::istringstream iss(sw);
        std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2));
            assert(sq >= 0);
            st.w[sq] = uint8_t(pt_from_chr(tok[2]));
        }
    }
    {
        std::istringstream iss(smust);
        std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2));
            assert(sq >= 0);
            uint8_t mask = 0;
            for (size_t i = 2; i < tok.size(); ++i) mask |= (1 << pt_from_chr(tok[i]));
            st.must.push_back({uint8_t(sq), mask});
        }
        std::sort(st.must.begin(), st.must.end());
    }
    {
        std::istringstream iss(sforb);
        std::string tok;
        while (iss >> tok) {
            int sq = cc::parse_square(tok.substr(0, 2));
            int r = sq_to_rel_idx(sq);
            assert(r >= 0);
            if (st.w[sq] != PT_NONE) continue;
            std::string rest = tok.substr(2);
            uint8_t mask = 0;
            if (rest == "ALL") mask = ALL_PT;
            else for (char c : rest) mask |= (1 << pt_from_chr(c));
            st.f[r] = mask;
        }
    }
    return st;
}

bool pos_satisfies_abs(const cc::Position& pos, const AbsState& st) {
    if (pos.turn != cc::BLACK) return false;
    if (pos.has_legal_en_passant()) return false;
    if (pos.in_check(cc::WHITE)) return false;
    if (pos.piece_count() != st.men) return false;
    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) {
            if (!pos.has_piece(sq) || pos.color_at(sq) != cc::WHITE || pt_from_cc(pos.piece_type_at(sq)) != st.w[sq])
                return false;
        } else {
            if (pos.has_piece(sq) && pos.color_at(sq) == cc::WHITE) return false;
        }
    }
    for (auto [sq, mask] : st.must) {
        if (!pos.has_piece(sq) || pos.color_at(sq) != cc::BLACK) return false;
        if (((1 << pt_from_cc(pos.piece_type_at(sq))) & mask) == 0) return false;
    }
    for (int i = 0; i < 27; ++i) {
        uint8_t fm = st.f[i];
        if (!fm) continue;
        int sq = REL_SQ[i];
        if (pos.has_piece(sq) && pos.color_at(sq) == cc::BLACK) {
            if (((1 << pt_from_cc(pos.piece_type_at(sq))) & fm) != 0) return false;
        }
    }
    return true;
}

// =========================================================================
// Test A: Cross-check chess_core.hpp vs clean_chess.hpp + ExactKey bijection
// =========================================================================
struct KeyCheckStats {
    uint64_t positions = 0;
    uint64_t moves_matched = 0;
    std::unordered_map<cc::StateKey, chess4::ExactKey, cc::StateKeyHash> cc_to_c4;
    std::unordered_map<chess4::ExactKey, cc::StateKey, chess4::ExactKeyHash> c4_to_cc;
};

void cross_check_tree(const cc::Position& p, chess4::Board& b, int depth, KeyCheckStats& st) {
    st.positions++;
    // Verify FEN4 (with effective EP vs raw EP: check exact piece placement, turn, castling, legal_ep)
    assert(p.has_legal_en_passant() == b.has_legal_ep());
    assert(p.in_check(cc::WHITE) == b.in_check(chess4::WHITE));
    assert(p.in_check(cc::BLACK) == b.in_check(chess4::BLACK));
    assert(p.piece_count() == b.men());

    // Verify ExactKey <-> StateKey exact bijection!
    cc::StateKey sk = p.state_key();
    chess4::ExactKey ek = b.exact_key();
    auto it1 = st.cc_to_c4.find(sk);
    if (it1 == st.cc_to_c4.end()) st.cc_to_c4.emplace(sk, ek);
    else assert(it1->second == ek);
    auto it2 = st.c4_to_cc.find(ek);
    if (it2 == st.c4_to_cc.end()) st.c4_to_cc.emplace(ek, sk);
    else assert(it2->second == sk);

    auto cc_moves = p.legal_moves();
    chess4::Move c4_buf[256];
    int c4_n = b.gen_legal(c4_buf);
    assert((int)cc_moves.size() == c4_n);

    std::vector<std::string> s1, s2;
    s1.reserve(cc_moves.size());
    s2.reserve(c4_n);
    for (auto m : cc_moves) s1.push_back(m.to_uci());
    for (int i = 0; i < c4_n; ++i) s2.push_back(c4_buf[i].uci());
    std::sort(s1.begin(), s1.end());
    std::sort(s2.begin(), s2.end());
    assert(s1 == s2);
    st.moves_matched += cc_moves.size();

    if (depth <= 1) return;
    chess4::Undo u;
    for (auto m : cc_moves) {
        cc::Position p2 = p.make_move_unchecked(m);
        chess4::Move cm = chess4::Move::from_uci(m.to_uci());
        assert(p.is_capture(m) == b.is_capture(cm));
        b.push(cm, u);
        cross_check_tree(p2, b, depth - 1, st);
        b.pop(cm, u);
    }
}

void run_test_A() {
    auto t0 = std::chrono::steady_clock::now();
    KeyCheckStats st;
    const std::vector<std::pair<std::string, int>> fens = {
        {cc::Position::START_FEN, 4},
        {"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3},
        {"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4},
        {"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3},
        {"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3},
    };
    for (const auto& [fen, d] : fens) {
        cc::Position p = cc::Position::from_fen(fen);
        chess4::Board b;
        b.set_fen(fen);
        cross_check_tree(p, b, d, st);
    }
    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[PASS] Test A (clean_chess vs chess_core move-gen & ExactKey bijection): "
              << st.positions << " positions, " << st.moves_matched << " legal moves, "
              << st.cc_to_c4.size() << " unique keys, 0 mismatches, 0 collisions (" << dt << "s)\n";
}

// =========================================================================
// Test B: 20-for-20 Black-Mirror Bijection + 10,000 random commutativity checks
// =========================================================================
void run_test_B() {
    auto t0 = std::chrono::steady_clock::now();
    cc::Position sp = cc::Position::startpos();
    cc::Position spm = sp.mirror();
    assert(spm.board_fen() == sp.board_fen());
    assert(spm.turn == cc::BLACK);
    assert(spm.castling == sp.castling);
    assert(spm.ep_square == cc::NO_SQ);

    auto w_first = sp.legal_moves();
    auto b_first = spm.legal_moves();
    assert(w_first.size() == 20 && b_first.size() == 20);
    std::set<std::string> m_w, m_b;
    for (auto m : w_first) {
        cc::Move mm = m.mirror();
        m_w.insert(mm.to_uci());
        cc::Position p1 = sp.push(m).mirror();
        cc::Position p2 = spm.push(mm);
        assert(p1.state_key() == p2.state_key());
        assert(p1.fen4(false) == p2.fen4(false));
    }
    for (auto m : b_first) m_b.insert(m.to_uci());
    assert(m_w == m_b);

    // 10,000 random multi-ply mirror commutativity checks (incl. castling, EP, promo, mate!)
    std::mt19937_64 rng(20261225ULL);
    uint64_t checked = 0;
    for (int g = 0; g < 400; ++g) {
        cc::Position p = sp;
        for (int ply = 0; ply < 40; ++ply) {
            cc::Position pm = p.mirror();
            assert(pm.mirror().state_key() == p.state_key());
            assert(p.in_check() == pm.in_check());
            assert(p.is_checkmate() == pm.is_checkmate());
            assert(p.is_stalemate() == pm.is_stalemate());
            assert(p.has_legal_en_passant() == pm.has_legal_en_passant());
            auto lm = p.legal_moves();
            auto lmm = pm.legal_moves();
            assert(lm.size() == lmm.size());
            std::vector<std::string> a, b;
            for (auto m : lm) a.push_back(m.mirror().to_uci());
            for (auto m : lmm) b.push_back(m.to_uci());
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            assert(a == b);
            checked++;
            if (lm.empty()) break;
            cc::Move pick = lm[rng() % lm.size()];
            cc::Position p2 = p.make_move_unchecked(pick);
            cc::Position pm2 = pm.make_move_unchecked(pick.mirror());
            assert(p2.mirror().state_key() == pm2.state_key());
            p = p2;
        }
    }
    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[PASS] Test B (20-for-20 mirror bijection + " << checked
              << " multi-ply FIDE mirror commutativity checks, 0 failures, " << dt << "s)\n";
}

// =========================================================================
// Clean-room implementation of choose_opening4 and ready_for_handoff on clean_chess::Position
// =========================================================================
static constexpr uint64_t sq_m(int s) { return 1ULL << s; }

static bool has_wp(const cc::Position& p, int sq, cc::PieceType pt = cc::NONE) {
    if (!p.has_piece(sq) || p.color_at(sq) != cc::WHITE) return false;
    return pt == cc::NONE || p.piece_type_at(sq) == pt;
}
static bool has_bp(const cc::Position& p, int sq, uint8_t pt_mask = ALL_PT) {
    if (!p.has_piece(sq) || p.color_at(sq) != cc::BLACK) return false;
    return ((1 << pt_from_cc(p.piece_type_at(sq))) & pt_mask) != 0;
}

static const std::vector<cc::Move>& opening_recaps_cc() {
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

cc::Move choose_opening4_cc(const cc::Position& p, bool& ok_out) {
    assert(p.turn == cc::WHITE);
    auto legal = p.legal_moves();
    if (legal.empty()) { ok_out = false; return cc::Move(); }
    auto is_leg = [&](cc::Move m) {
        for (auto x : legal) if (x == m) return true;
        return false;
    };
    int men = p.piece_count();
    if (men <= 29) {
        for (auto m : legal) if (p.is_capture(m)) { ok_out = true; return m; }
    }
    bool chk = p.in_check(cc::WHITE);
    for (auto m : opening_recaps_cc()) {
        if ((p.occ[cc::BLACK] >> m.to) & 1ULL) {
            if ((m == cc::Move(cc::G2, cc::F3) || m == cc::Move(cc::E2, cc::F3) || m == cc::Move(cc::D1, cc::F3))
                && !chk && !(p.pieces(cc::BLACK, cc::QUEEN) & sq_m(cc::F3))) continue;
            if ((m == cc::Move(cc::D1, cc::A1) || m == cc::Move(cc::D1, cc::B1)) && !chk) {
                uint64_t orth = p.pieces(cc::BLACK, cc::ROOK) | p.pieces(cc::BLACK, cc::QUEEN);
                if (!((orth >> m.to) & 1ULL)) continue;
            }
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }
    uint64_t bkn = p.pieces(cc::BLACK, cc::KNIGHT);
    if ((bkn & sq_m(cc::B3)) && is_leg(cc::Move(cc::A2, cc::B3))) { ok_out = true; return cc::Move(cc::A2, cc::B3); }
    bool has_lr = (p.pieces(cc::WHITE, cc::ROOK) & (sq_m(cc::A1) | sq_m(cc::B1) | sq_m(cc::C1))) != 0;
    if (has_lr && (bkn & sq_m(cc::C4)) && is_leg(cc::Move(cc::D3, cc::C4))) { ok_out = true; return cc::Move(cc::D3, cc::C4); }
    if (has_lr && ((bkn | p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::BISHOP)) & sq_m(cc::E4))
        && is_leg(cc::Move(cc::D3, cc::E4))) { ok_out = true; return cc::Move(cc::D3, cc::E4); }

    for (cc::Move m : {cc::Move(cc::C2, cc::D1), cc::Move(cc::B1, cc::D1), cc::Move(cc::C1, cc::D1),
                       cc::Move(cc::A1, cc::D1), cc::Move(cc::E2, cc::D1)}) {
        if ((p.pieces(cc::WHITE, cc::QUEEN) & sq_m(m.from)) && is_leg(m)) { ok_out = true; return m; }
    }
    if ((p.pieces(cc::WHITE, cc::QUEEN) & sq_m(cc::D2)) &&
        ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::C1)) || (p.occ[cc::WHITE] & sq_m(cc::C3))) &&
        is_leg(cc::Move(cc::D2, cc::D1))) { ok_out = true; return cc::Move(cc::D2, cc::D1); }
    if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::G2)) && !(p.occ[cc::WHITE] & sq_m(cc::G1)) &&
        is_leg(cc::Move(cc::G2, cc::G1))) { ok_out = true; return cc::Move(cc::G2, cc::G1); }
    if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::H2)) && !(p.occ[cc::WHITE] & sq_m(cc::H1)) &&
        is_leg(cc::Move(cc::H2, cc::H1))) { ok_out = true; return cc::Move(cc::H2, cc::H1); }
    if ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::D2)) && !(p.occ_all & sq_m(cc::E3)) &&
        (p.occ[cc::WHITE] & sq_m(cc::C3)) && (p.occ[cc::WHITE] & sq_m(cc::D3)) &&
        is_leg(cc::Move(cc::D2, cc::E3))) { ok_out = true; return cc::Move(cc::D2, cc::E3); }

    int wk = p.king_square(cc::WHITE);
    if (wk != cc::E1) {
        cc::Move ret(wk, cc::E1);
        if (is_leg(ret)) { ok_out = true; return ret; }
    }

    if (chk) {
        bool g2_guards_f3 = ((p.pieces(cc::WHITE, cc::PAWN) | p.pieces(cc::WHITE, cc::BISHOP)) & sq_m(cc::G2)) != 0;
        uint64_t a1_heavy = p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::ROOK);
        bool a1_attacked = (men >= 30) && (
            ((cc::bishop_attacks(cc::A1, p.occ_all) & p.pieces(cc::BLACK, cc::QUEEN)) |
             (cc::rook_attacks(cc::A1, p.occ_all) & a1_heavy)) != 0);
        bool e_file_pinner = (cc::rook_attacks(cc::E1, p.occ_all & ~(sq_m(cc::E2) | sq_m(cc::E3))) & a1_heavy) != 0;
        if (is_leg(cc::Move(cc::B1, cc::C3))) { ok_out = true; return cc::Move(cc::B1, cc::C3); }
        if ((g2_guards_f3 || a1_attacked || !e_file_pinner) && is_leg(cc::Move(cc::E3, cc::D2))) { ok_out = true; return cc::Move(cc::E3, cc::D2); }
        for (cc::Move m : {cc::Move(cc::C1, cc::D2), cc::Move(cc::D1, cc::D2), cc::Move(cc::C1, cc::E3),
                           cc::Move(cc::G2, cc::G3), cc::Move(cc::H3, cc::F2), cc::Move(cc::F1, cc::E2),
                           cc::Move(cc::F1, cc::G2), cc::Move(cc::C2, cc::C3)}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
        for (auto m : legal) if (p.is_capture(m)) { ok_out = true; return m; }
        for (auto m : legal) {
            if (p.piece_type_at(m.from) == cc::PAWN && std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 2) continue;
            if (p.piece_type_at(m.from) != cc::KING) { ok_out = true; return m; }
        }
        for (auto m : legal) {
            if (p.piece_type_at(m.from) == cc::PAWN && std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 2) continue;
            ok_out = true; return m;
        }
        ok_out = true; return legal[0];
    }

    if (((p.pieces(cc::BLACK, cc::BISHOP) | p.pieces(cc::BLACK, cc::QUEEN)) & sq_m(cc::H4)) &&
        (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::G2)) &&
        ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::C1)) || (p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::E3))) &&
        p.is_square_attacked(cc::E3, cc::BLACK)) {
        if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::H1)) &&
            (cc::bishop_attacks(cc::H1, p.occ_all & ~sq_m(cc::G2)) & (p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::BISHOP))) &&
            is_leg(cc::Move(cc::H1, cc::G1))) { ok_out = true; return cc::Move(cc::H1, cc::G1); }
        if (is_leg(cc::Move(cc::G2, cc::G3))) { ok_out = true; return cc::Move(cc::G2, cc::G3); }
    }

    if ((p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::H1)) && is_leg(cc::Move(cc::H1, cc::G1))) {
        if (p.is_square_attacked(cc::H1, cc::BLACK)) { ok_out = true; return cc::Move(cc::H1, cc::G1); }
        if ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::E3)) &&
            (p.is_square_attacked(cc::E3, cc::BLACK) || (((p.pieces(cc::BLACK, cc::BISHOP) | p.pieces(cc::BLACK, cc::QUEEN)) & sq_m(cc::H4)) != 0)) &&
            (cc::bishop_attacks(cc::H1, p.occ_all & ~sq_m(cc::G2)) & (p.pieces(cc::BLACK, cc::QUEEN) | p.pieces(cc::BLACK, cc::BISHOP))) &&
            !(p.pieces(cc::BLACK, cc::QUEEN) & (sq_m(cc::A5) | sq_m(cc::B4)))) {
            ok_out = true; return cc::Move(cc::H1, cc::G1);
        }
    }

    for (cc::Move m : {cc::Move(cc::G1, cc::H3), cc::Move(cc::D2, cc::D3), cc::Move(cc::C1, cc::E3),
                       cc::Move(cc::B1, cc::C3), cc::Move(cc::H1, cc::G1)}) {
        if (is_leg(m)) { ok_out = true; return m; }
    }
    if (men <= 31 && !(p.occ[cc::WHITE] & sq_m(cc::G2)) && (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::H2)) &&
        (p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::F1)) && (p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::G1)) &&
        is_leg(cc::Move(cc::F1, cc::G2))) { ok_out = true; return cc::Move(cc::F1, cc::G2); }
    if ((p.pieces(cc::WHITE, cc::KNIGHT) & sq_m(cc::G1)) && (p.occ[cc::WHITE] & sq_m(cc::H3)) &&
        is_leg(cc::Move(cc::G1, cc::F3))) { ok_out = true; return cc::Move(cc::G1, cc::F3); }
    if ((p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::C1)) && (p.occ[cc::WHITE] & sq_m(cc::E3)) &&
        is_leg(cc::Move(cc::C1, cc::D2))) { ok_out = true; return cc::Move(cc::C1, cc::D2); }
    if ((p.pieces(cc::WHITE, cc::KNIGHT) & sq_m(cc::B1)) && (p.occ[cc::WHITE] & sq_m(cc::C3))) {
        if (is_leg(cc::Move(cc::B1, cc::D2))) { ok_out = true; return cc::Move(cc::B1, cc::D2); }
        if (is_leg(cc::Move(cc::B1, cc::A3))) { ok_out = true; return cc::Move(cc::B1, cc::A3); }
    }
    if (men <= 31 && !(p.occ[cc::WHITE] & sq_m(cc::G2)) && (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::H2)) &&
        (p.pieces(cc::WHITE, cc::BISHOP) & sq_m(cc::F1)) && (p.pieces(cc::WHITE, cc::ROOK) & sq_m(cc::G1)) &&
        is_leg(cc::Move(cc::F1, cc::G2))) { ok_out = true; return cc::Move(cc::F1, cc::G2); }
    if (!(p.occ[cc::WHITE] & sq_m(cc::C3)) && !(p.occ[cc::WHITE] & sq_m(cc::D2))) {
        for (cc::Move m : {cc::Move(cc::E3, cc::D2), cc::Move(cc::C1, cc::D2), cc::Move(cc::D1, cc::D2)}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }
    if (men == 32 && ((p.pieces(cc::BLACK, cc::BISHOP) | p.pieces(cc::BLACK, cc::QUEEN)) & sq_m(cc::H4)) &&
        (p.pieces(cc::WHITE, cc::PAWN) & sq_m(cc::G2)) && is_leg(cc::Move(cc::G2, cc::G3))) {
        ok_out = true; return cc::Move(cc::G2, cc::G3);
    }
    for (cc::Move m : {cc::Move(cc::A1, cc::B1), cc::Move(cc::B1, cc::A1), cc::Move(cc::D1, cc::D2),
                       cc::Move(cc::D2, cc::D1), cc::Move(cc::F1, cc::G2), cc::Move(cc::G2, cc::H1),
                       cc::Move(cc::H1, cc::G2), cc::Move(cc::E3, cc::D2), cc::Move(cc::D2, cc::E3)}) {
        if (is_leg(m)) { ok_out = true; return m; }
    }
    for (auto m : legal) {
        if (p.piece_type_at(m.from) == cc::PAWN && std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 2) continue;
        ok_out = true; return m;
    }
    ok_out = false;
    return cc::Move();
}

bool ready_for_handoff_cc(const cc::Position& p) {
    int men = p.piece_count();
    if (men <= 28) return true;
    if (p.has_legal_en_passant()) return false;
    if (p.in_check(cc::WHITE)) return false;
    if (has_wp(p, cc::G1, cc::KNIGHT)) return false;
    if (has_wp(p, cc::B1, cc::KNIGHT)) return false;
    if (has_wp(p, cc::D2, cc::PAWN) && !has_wp(p, cc::D3)) return false;
    if (has_wp(p, cc::C1, cc::BISHOP) && !(has_wp(p, cc::D2) && !has_wp(p, cc::D2, cc::QUEEN))) return false;
    if (has_wp(p, cc::H1, cc::ROOK) && !has_wp(p, cc::G1)) return false;
    if ((p.pieces(cc::WHITE, cc::QUEEN) & (sq_m(cc::A1)|sq_m(cc::B1)|sq_m(cc::C1)|sq_m(cc::C2)|sq_m(cc::E2))) && !p.has_piece(cc::D1)) return false;
    if (has_wp(p, cc::D2, cc::QUEEN) && has_wp(p, cc::C3) && !p.has_piece(cc::D1)) return false;
    if (has_wp(p, cc::G2, cc::ROOK) && !p.has_piece(cc::G1)) return false;
    if (has_wp(p, cc::D2, cc::BISHOP) && !p.has_piece(cc::E3) && has_wp(p, cc::C3) && has_wp(p, cc::D3)) return false;
    if (p.king_square(cc::WHITE) != cc::E1 && !p.has_piece(cc::E1)) return false;
    if (men <= 31 && !has_wp(p, cc::G2) && has_wp(p, cc::H2, cc::PAWN) && has_wp(p, cc::F1, cc::BISHOP) &&
        has_wp(p, cc::G1, cc::ROOK) && !has_bp(p, cc::G2)) return false;
    if (!has_wp(p, cc::C3) && !p.has_piece(cc::D2) && has_wp(p, cc::E3, cc::BISHOP) &&
        (has_wp(p, cc::G2, cc::PAWN) || has_wp(p, cc::G2, cc::BISHOP))) return false;
    if (men == 32 && has_bp(p, cc::H4, DIAG_SL) && has_wp(p, cc::G2, cc::PAWN)) return false;
    if (has_bp(p, cc::G3) && (has_wp(p, cc::F2, cc::PAWN) || has_wp(p, cc::H2, cc::PAWN))) return false;
    if (has_bp(p, cc::B3, BIT_N) && has_wp(p, cc::A2, cc::PAWN)) return false;
    bool has_lr = (p.pieces(cc::WHITE, cc::ROOK) & (sq_m(cc::A1)|sq_m(cc::B1)|sq_m(cc::C1))) != 0;
    if (has_lr && (has_bp(p, cc::C4, BIT_N) || has_bp(p, cc::E4, BIT_N)) && has_wp(p, cc::D3, cc::PAWN)) return false;
    return true;
}

std::string export_abs_seed_cc(const cc::Position& p) {
    assert(p.turn == cc::BLACK);
    assert(!p.has_legal_en_passant());
    assert(!p.in_check(cc::WHITE));
    static constexpr uint64_t KEEP_ALL_MASK = 0xFFFFULL | (1ULL << cc::E3) | (1ULL << cc::G3);
    static constexpr uint64_t KEEP_N_MASK = (1ULL << cc::B3) | (1ULL << cc::C4) | (1ULL << cc::E4) | (1ULL << cc::F3) | (1ULL << cc::D3);

    std::ostringstream os;
    os << p.piece_count() << " |";
    for (int sq = 0; sq < 64; ++sq) {
        if (p.has_piece(sq) && p.color_at(sq) == cc::WHITE) {
            os << " " << cc::square_name(sq) << PT_CHR[pt_from_cc(p.piece_type_at(sq))];
        }
    }
    os << " |";
    int wk = p.king_square(cc::WHITE);
    for (int sq : {cc::A1, cc::B1, cc::H1}) {
        if (p.has_piece(sq) && p.color_at(sq) == cc::BLACK) {
            os << " " << cc::square_name(sq) << PT_CHR[pt_from_cc(p.piece_type_at(sq))];
        }
    }
    if ((wk == cc::D1 || wk == cc::D2) && has_bp(p, cc::C2, BIT_N)) os << " c2N";
    os << " |";
    for (int i = 0; i < 27; ++i) {
        int sq = REL_SQ[i];
        if (p.has_piece(sq) && p.color_at(sq) == cc::WHITE) continue;
        uint8_t fv = !p.has_piece(sq) ? ALL_PT : uint8_t(ALL_PT & ~(1 << pt_from_cc(p.piece_type_at(sq))));
        uint8_t out_f = 0;
        if ((KEEP_ALL_MASK >> sq) & 1ULL) {
            if (fv == ALL_PT) out_f = ALL_PT;
            else if ((fv & NO_N) == NO_N) out_f = NO_N;
            else if (sq == cc::G3 && (fv & BIT_N)) out_f = BIT_N;
        } else if (sq == cc::H4 && ((fv & DIAG_SL) == DIAG_SL)) {
            out_f = DIAG_SL;
        } else if (((KEEP_N_MASK >> sq) & 1ULL) && (fv & BIT_N)) {
            out_f = BIT_N;
        }
        if (p.has_piece(sq) && p.color_at(sq) == cc::BLACK) {
            assert((out_f & (1 << pt_from_cc(p.piece_type_at(sq)))) == 0);
        }
        if (out_f == ALL_PT) os << " " << cc::square_name(sq) << "ALL";
        else if (out_f != 0) {
            os << " " << cc::square_name(sq);
            for (int pt = 0; pt < 6; ++pt) if (out_f & (1 << pt)) os << PT_CHR[pt];
        }
    }
    return os.str();
}

// =========================================================================
// Test C: Replay ALL 426 witness lines natively in clean_chess.hpp
// =========================================================================
void run_test_C(const std::unordered_map<CoreKey, std::vector<std::array<uint8_t, 27>>, CoreKeyHash>& closed_by_core) {
    auto t0 = std::chrono::steady_clock::now();
    std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4_witnesses.txt");
    assert(fin.good());
    std::string line;
    int count = 0;
    int white_side = 0, black_side = 0;
    while (std::getline(fin, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cols;
        {
            std::stringstream ss(line);
            std::string col;
            while (std::getline(ss, col, '\t')) cols.push_back(col);
        }
        assert(cols.size() == 5);
        int idx = std::stoi(cols[0]);
        assert(idx == count + 1);
        std::string exp_fen = cols[2];
        std::string move_line = cols[3];
        std::string seed = cols[4];

        std::istringstream mss(move_line);
        std::vector<std::string> toks;
        std::string tok;
        while (mss >> tok) toks.push_back(tok);
        assert(!toks.empty());

        cc::Position pos = cc::Position::startpos();
        if (toks[0].rfind("B:", 0) == 0) {
            pos = pos.mirror();
            black_side++;
        } else {
            white_side++;
        }

        for (const auto& t : toks) {
            char side = t[0];
            assert(t[1] == ':');
            cc::Move m = cc::Move::from_uci(t.substr(2));
            assert(pos.is_legal(m));
            if (side == 'W') {
                assert(pos.turn == cc::WHITE);
                bool ok = false;
                cc::Move got = choose_opening4_cc(pos, ok);
                assert(ok && got == m);
                if (pos.piece_type_at(m.from) == cc::PAWN) {
                    assert(std::abs(cc::sq_rank(m.to) - cc::sq_rank(m.from)) == 1);
                }
            } else {
                assert(side == 'B' && pos.turn == cc::BLACK);
            }
            pos = pos.make_move_unchecked(m);
        }

        // Check FEN4 matches exactly (strip halfmove/fullmove from exp_fen)
        std::istringstream fss(exp_fen);
        std::string f1, f2, f3, f4;
        fss >> f1 >> f2 >> f3 >> f4;
        std::string exp_fen4 = f1 + " " + f2 + " " + f3 + " " + f4;
        // Note: chess_core prints raw ep_sq; check board, turn, castling, and no legal EP
        assert(pos.board_fen() == f1);
        assert((pos.turn == cc::WHITE ? "w" : "b") == f2);
        assert(pos.castling_fen() == f3);
        assert(!pos.has_legal_en_passant());
        assert(pos.fen4(false) == exp_fen4);
        assert(!pos.in_check(cc::WHITE));
        assert(ready_for_handoff_cc(pos));

        std::string got_seed = export_abs_seed_cc(pos);
        assert(got_seed == seed);

        std::stringstream sss(seed);
        std::string smen, sw, smust, sforb;
        std::getline(sss, smen, '|');
        std::getline(sss, sw, '|');
        std::getline(sss, smust, '|');
        std::getline(sss, sforb, '|');
        AbsState st = parse_abs_fields(smen, sw, smust, sforb);
        assert(pos_satisfies_abs(pos, st));

        // Verify subsumption into closed_states4.txt!
        CoreKey ck{st.men, st.w, st.must};
        auto it = closed_by_core.find(ck);
        assert(it != closed_by_core.end());
        bool sub = false;
        for (const auto& old_f : it->second) {
            bool ok = true;
            for (int i = 0; i < 27; ++i) if ((old_f[i] & ~st.f[i]) != 0) { ok = false; break; }
            if (ok) { sub = true; break; }
        }
        assert(sub);
        count++;
    }
    assert(count == 426);
    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[PASS] Test C (ALL 426 witness lines replayed natively in clean_chess.hpp: "
              << white_side << " White-side + " << black_side
              << " Black-side, 100% policy/FEN/seed/subsumption match, 0 double-pushes, " << dt << "s)\n";
}

// =========================================================================
// Test D: Clean-room Layer-1 Exhaustive DFS natively in clean_chess.hpp (White + all 20 Black!)
// =========================================================================
void run_test_D(bool all21) {
    auto t0 = std::chrono::steady_clock::now();
    struct Task { std::string label; bool has_bm; cc::Move bm; };
    std::vector<Task> tasks;
    tasks.push_back({"WHITE_DEFENDING", false, cc::Move()});
    if (all21) {
        cc::Position spm = cc::Position::startpos().mirror();
        for (auto m : spm.legal_moves()) {
            tasks.push_back({"BLACK_MIRROR(" + m.to_uci() + ")", true, m});
        }
    }

    struct BRes {
        uint64_t unique_nodes = 0, dup_hits = 0, cap4 = 0, b_nomove = 0, handoffs = 0, fails = 0;
        int max_ply = 0;
        std::set<std::string> seeds;
    };
    std::vector<BRes> results(tasks.size());

    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic, 1)
    for (int ti = 0; ti < (int)tasks.size(); ++ti) {
        cc::Position root = cc::Position::startpos();
        if (tasks[ti].has_bm) {
            root = root.mirror().push(tasks[ti].bm);
        }
        BRes r;
        std::unordered_set<cc::StateKey, cc::StateKeyHash> seen;
        seen.reserve(1 << 18);
        std::unordered_set<cc::StateKey, cc::StateKeyHash> on_stack;
        on_stack.reserve(64);

        auto dfs = [&](auto& self, const cc::Position& p, int ply) -> void {
            if (ply > r.max_ply) r.max_ply = ply;
            if (p.piece_count() <= 28) { r.cap4++; return; }
            if (ply > 26) { r.fails++; return; }
            cc::StateKey k = p.state_key();
            if (on_stack.count(k)) { r.fails++; return; }
            if (!seen.insert(k).second) { r.dup_hits++; return; }
            r.unique_nodes++;

            bool ok = false;
            cc::Move wm = choose_opening4_cc(p, ok);
            if (!ok) { r.fails++; return; }
            if (p.piece_type_at(wm.from) == cc::PAWN) {
                assert(std::abs(cc::sq_rank(wm.to) - cc::sq_rank(wm.from)) == 1);
            }
            on_stack.insert(k);
            cc::Position p1 = p.make_move_unchecked(wm);
            assert(!p1.in_check(cc::WHITE));
            if (p1.piece_count() <= 28) {
                r.cap4++;
            } else if (ready_for_handoff_cc(p1)) {
                r.handoffs++;
                r.seeds.insert(export_abs_seed_cc(p1));
            } else {
                auto bm = p1.legal_moves();
                if (bm.empty()) {
                    r.b_nomove++;
                } else {
                    for (auto m : bm) {
                        self(self, p1.make_move_unchecked(m), ply + 2);
                    }
                }
            }
            on_stack.erase(k);
        };
        dfs(dfs, root, 0);
        results[ti] = std::move(r);
    }

    uint64_t tot_nodes = 0, tot_dups = 0, tot_cap4 = 0, tot_ho = 0, tot_fail = 0, tot_bnm = 0;
    int max_ply = 0;
    std::set<std::string> all_seeds;
    for (const auto& r : results) {
        tot_nodes += r.unique_nodes;
        tot_dups += r.dup_hits;
        tot_cap4 += r.cap4;
        tot_bnm += r.b_nomove;
        tot_ho += r.handoffs;
        tot_fail += r.fails;
        max_ply = std::max(max_ply, r.max_ply);
        all_seeds.insert(r.seeds.begin(), r.seeds.end());
    }
    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[PASS] Test D (Clean-room clean_chess.hpp Layer-1 DFS " << (all21 ? "ALL 21 BRANCHES" : "WHITE-ONLY")
              << "): nodes=" << tot_nodes << " dups=" << tot_dups << " cap4=" << tot_cap4
              << " b_nomove=" << tot_bnm << " handoffs=" << tot_ho << " seeds=" << all_seeds.size()
              << " max_ply=" << max_ply << " FAILS=" << tot_fail << " (" << dt << "s)\n";
    assert(tot_fail == 0);
    if (all21) {
        // Compare exact seed set against handoffs4.txt!
        std::set<std::string> file_seeds;
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4.txt");
        std::string line;
        while (std::getline(fin, line)) {
            if (!line.empty() && line[0] != '#') file_seeds.insert(line);
        }
        assert(all_seeds == file_seeds);
        assert(tot_nodes == 11891086ULL);
        assert(tot_dups == 23169324ULL);
        assert(tot_cap4 == 3023130ULL);
        assert(tot_ho == 7887570ULL);
        assert(all_seeds.size() == 426);
        std::cout << "[PASS] Test D BIT-EXACT MATCH with SA-34 Layer-1 report counts & ALL 426 seeds in handoffs4.txt!\n";
    }
}

int main(int argc, char** argv) {
    bool all21 = (argc > 1 && std::string(argv[1]) == "--all21");
    // Load closed_states4.txt cores
    std::unordered_map<CoreKey, std::vector<std::array<uint8_t, 27>>, CoreKeyHash> closed_by_core;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt");
        assert(fin.good());
        std::string line;
        int n = 0;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string sid, smen, sw, smust, sforb;
            std::getline(ss, sid, '|');
            std::getline(ss, smen, '|');
            std::getline(ss, sw, '|');
            std::getline(ss, smust, '|');
            std::getline(ss, sforb, '|');
            AbsState st = parse_abs_fields(smen, sw, smust, sforb);
            closed_by_core[CoreKey{st.men, st.w, st.must}].push_back(st.f);
            n++;
        }
        assert(n == 34625);
        std::cout << "Loaded " << n << " closed states (" << closed_by_core.size() << " unique cores).\n";
    }
    run_test_A();
    run_test_B();
    run_test_C(closed_by_core);
    run_test_D(all21);
    std::cout << "=== CLEAN-ROOM LAYER-1 AUDIT COMPLETE: 0 FAILURES ===\n";
    return 0;
}
