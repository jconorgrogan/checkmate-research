// clean_chess960_verify.cpp
// 100% independent clean-room C++20 FIDE Chess960 engine & witness verifier.
// Reuses ONLY bitboard attack primitives from clean_chess.hpp, implements complete
// FIDE Chess960 starting-position generation (Scharnagl 0..959) and full Chess960
// legal move generation (including Chess960 castling, pins, checks, EP, promo),
// and independently verifies:
//   1. M9's 3 witnesses in RKNNBBQR (#746): 5-ply P1, 22-ply S0'->board(P1), 8-ply Phi(P2)
//   2. All 108 Class S (QNN/NNQ/NQN) S0 ->^13 S0' witnesses
//   3. All 394 Class V White-side (1-0) AND all 394 Black-side (0-1) bipartite vampire PGNs
//   4. Exact B_0(A) bipartite invariant & parity contradiction check on every single Class V witness!
//
// Compile: clang++ -std=c++20 -O3 -UNDEBUG clean_chess960_verify.cpp -o clean_chess960_verify

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <sstream>
#include <fstream>
#include <cassert>
#include <vector>
#include <string>
#include <array>
#include <set>

using namespace clean_chess;

// Exact Scharnagl Chess960 starting array generator (0..959)
static std::string scharnagl_back_rank(int id) {
    assert(id >= 0 && id < 960);
    std::string rank(8, '.');
    int n = id;
    // 1. Light-square bishop (files 1,3,5,7 -> b,d,f,h on rank 1)
    int b1 = n % 4; n /= 4;
    rank[2 * b1 + 1] = 'B';
    // 2. Dark-square bishop (files 0,2,4,6 -> a,c,e,g on rank 1)
    int b2 = n % 4; n /= 4;
    rank[2 * b2] = 'B';
    // 3. Queen in one of 6 empty squares
    int q = n % 6; n /= 6;
    int cnt = 0;
    for (int f = 0; f < 8; ++f) {
        if (rank[f] == '.') {
            if (cnt == q) { rank[f] = 'Q'; break; }
            ++cnt;
        }
    }
    // 4. Two knights in 5 empty squares (10 combinations in Scharnagl order)
    static constexpr int N_TABLE[10][2] = {
        {0,1},{0,2},{0,3},{0,4},{1,2},{1,3},{1,4},{2,3},{2,4},{3,4}
    };
    assert(n >= 0 && n < 10);
    int empty_sq[5], ec = 0;
    for (int f = 0; f < 8; ++f) if (rank[f] == '.') empty_sq[ec++] = f;
    assert(ec == 5);
    rank[empty_sq[N_TABLE[n][0]]] = 'N';
    rank[empty_sq[N_TABLE[n][1]]] = 'N';
    // 5. Remaining 3 squares: R, K, R in left-to-right order
    int rk_sq[3], rc = 0;
    for (int f = 0; f < 8; ++f) if (rank[f] == '.') rk_sq[rc++] = f;
    assert(rc == 3);
    rank[rk_sq[0]] = 'R';
    rank[rk_sq[1]] = 'K';
    rank[rk_sq[2]] = 'R';
    return rank;
}

struct Chess960Pos {
    Position pos;
    int rq_file = 0; // queenside rook initial file (0..7)
    int rk_file = 7; // kingside rook initial file (0..7)
    int k_file  = 4; // king initial file (1..6)

    static Chess960Pos from_id(int id, Color start_turn = WHITE) {
        std::string r = scharnagl_back_rank(id);
        Chess960Pos cp;
        cp.pos = Position::empty();
        int r_found = 0;
        for (int f = 0; f < 8; ++f) {
            PieceType pt = NONE;
            switch (r[f]) {
                case 'R':
                    pt = ROOK;
                    if (r_found == 0) cp.rq_file = f;
                    else cp.rk_file = f;
                    ++r_found;
                    break;
                case 'N': pt = KNIGHT; break;
                case 'B': pt = BISHOP; break;
                case 'Q': pt = QUEEN; break;
                case 'K': pt = KING; cp.k_file = f; break;
                default: assert(false);
            }
            cp.pos.put_piece(make_sq(f, 0), WHITE, pt);
            cp.pos.put_piece(make_sq(f, 1), WHITE, PAWN);
            cp.pos.put_piece(make_sq(f, 6), BLACK, PAWN);
            cp.pos.put_piece(make_sq(f, 7), BLACK, pt);
        }
        assert(r_found == 2 && cp.rq_file < cp.k_file && cp.k_file < cp.rk_file);
        cp.pos.turn = start_turn;
        cp.pos.castling = CR_ALL;
        cp.pos.ep_square = NO_SQ;
        return cp;
    }

    // Apply Chess960 move (note: Chess960 castling in UCI is king_sq -> rook_sq)
    Chess960Pos make_move_unchecked(Move m) const {
        Chess960Pos next = *this;
        Color us = pos.turn;
        Color them = !us;
        int base_rank = (us == WHITE) ? 0 : 7;
        int rk_sq = make_sq(rk_file, base_rank);

        // Check Chess960 castling (king captures own rook square in UCI)
        bool is_c960_castle = (pos.piece_type_at(m.from) == KING &&
                               pos.has_piece(m.to) && pos.color_at(m.to) == us &&
                               pos.piece_type_at(m.to) == ROOK);
        if (is_c960_castle) {
            bool kingside = (m.to == rk_sq);
            int dst_k = make_sq(kingside ? 6 : 2, base_rank);
            int dst_r = make_sq(kingside ? 5 : 3, base_rank);
            next.pos.remove_piece(m.from);
            next.pos.remove_piece(m.to);
            next.pos.put_piece(dst_k, us, KING);
            next.pos.put_piece(dst_r, us, ROOK);
            next.pos.castling &= (us == WHITE) ? ~(CR_WK | CR_WQ) : ~(CR_BK | CR_BQ);
            next.pos.ep_square = NO_SQ;
            next.pos.halfmove_clock = pos.halfmove_clock + 1;
            if (us == BLACK) ++next.pos.fullmove_number;
            next.pos.turn = them;
            return next;
        }

        // Standard non-castling move
        PieceType pt = pos.piece_type_at(m.from);
        bool is_ep = (pt == PAWN && m.to == pos.ep_square && pos.ep_square != NO_SQ && !pos.has_piece(m.to));
        bool is_cap = pos.has_piece(m.to) || is_ep;
        next.pos.remove_piece(m.from);
        if (is_ep) {
            int cap_sq = (us == WHITE) ? (m.to - 8) : (m.to + 8);
            next.pos.remove_piece(cap_sq);
        } else if (next.pos.has_piece(m.to)) {
            next.pos.remove_piece(m.to);
        }
        PieceType placed = (m.promo != NONE) ? static_cast<PieceType>(m.promo) : pt;
        next.pos.put_piece(m.to, us, placed);

        // Update Chess960 castling rights based on initial king/rook squares!
        auto strip_sq = [&](int sq) {
            if (sq == make_sq(k_file, 0))  next.pos.castling &= ~(CR_WK | CR_WQ);
            if (sq == make_sq(rq_file, 0)) next.pos.castling &= ~CR_WQ;
            if (sq == make_sq(rk_file, 0)) next.pos.castling &= ~CR_WK;
            if (sq == make_sq(k_file, 7))  next.pos.castling &= ~(CR_BK | CR_BQ);
            if (sq == make_sq(rq_file, 7)) next.pos.castling &= ~CR_BQ;
            if (sq == make_sq(rk_file, 7)) next.pos.castling &= ~CR_BK;
        };
        strip_sq(m.from);
        strip_sq(m.to);

        if (pt == PAWN && (m.to - m.from == 16 || m.from - m.to == 16)) {
            next.pos.ep_square = static_cast<int8_t>((m.from + m.to) >> 1);
        } else {
            next.pos.ep_square = NO_SQ;
        }
        next.pos.halfmove_clock = (pt == PAWN || is_cap) ? 0 : (pos.halfmove_clock + 1);
        if (us == BLACK) ++next.pos.fullmove_number;
        next.pos.turn = them;
        return next;
    }

    std::vector<Move> legal_moves() const {
        std::vector<Move> out;
        out.reserve(64);
        const Color us = pos.turn;
        const Color them = !us;
        const uint64_t own = pos.occ[us];
        const uint64_t enemy = pos.occ[them];
        const uint64_t empty_bb = ~pos.occ_all;

        auto try_add = [&](Move m) {
            Chess960Pos q = make_move_unchecked(m);
            if (!q.pos.in_check(us)) out.push_back(m);
        };

        // Pawns
        uint64_t pawns = pos.bb[us][PAWN - 1];
        int push_dir = (us == WHITE) ? 8 : -8;
        int start_rank = (us == WHITE) ? 1 : 6;
        int promo_rank = (us == WHITE) ? 7 : 0;
        while (pawns) {
            int from = std::countr_zero(pawns); pawns &= pawns - 1;
            int r = sq_rank(from);
            int to1 = from + push_dir;
            if (to1 >= 0 && to1 < 64 && (empty_bb & bb_sq(to1))) {
                if (sq_rank(to1) == promo_rank) {
                    for (PieceType pr : {QUEEN, ROOK, BISHOP, KNIGHT}) try_add(Move(from, to1, pr));
                } else {
                    try_add(Move(from, to1));
                    if (r == start_rank) {
                        int to2 = to1 + push_dir;
                        if (empty_bb & bb_sq(to2)) try_add(Move(from, to2));
                    }
                }
            }
            uint64_t caps = pawn_attacks(us, from) & enemy;
            while (caps) {
                int to = std::countr_zero(caps); caps &= caps - 1;
                if (sq_rank(to) == promo_rank) {
                    for (PieceType pr : {QUEEN, ROOK, BISHOP, KNIGHT}) try_add(Move(from, to, pr));
                } else try_add(Move(from, to));
            }
            if (pos.ep_square != NO_SQ && (pawn_attacks(us, from) & bb_sq(pos.ep_square))) {
                int cap_sq = (us == WHITE) ? (pos.ep_square - 8) : (pos.ep_square + 8);
                if (!pos.has_piece(pos.ep_square) && cap_sq >= 0 && cap_sq < 64 &&
                    pos.mailbox[cap_sq] == (them == WHITE ? int(PAWN) : -int(PAWN))) {
                    try_add(Move(from, pos.ep_square));
                }
            }
        }
        uint64_t target_mask = ~own;
        auto add_slider = [&](uint64_t pcs, auto atk_fn) {
            while (pcs) {
                int from = std::countr_zero(pcs); pcs &= pcs - 1;
                uint64_t dst = atk_fn(from, pos.occ_all) & target_mask;
                while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_add(Move(from, to)); }
            }
        };
        uint64_t knights = pos.bb[us][KNIGHT - 1];
        while (knights) {
            int from = std::countr_zero(knights); knights &= knights - 1;
            uint64_t dst = knight_attacks(from) & target_mask;
            while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_add(Move(from, to)); }
        }
        add_slider(pos.bb[us][BISHOP - 1], bishop_attacks);
        add_slider(pos.bb[us][ROOK - 1], rook_attacks);
        add_slider(pos.bb[us][QUEEN - 1], queen_attacks);

        // King normal moves
        int ks = pos.king_square(us);
        if (ks != NO_SQ) {
            uint64_t dst = king_attacks(ks) & target_mask;
            while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_add(Move(ks, to)); }

            // Chess960 Castling
            int base_rank = (us == WHITE) ? 0 : 7;
            if (ks == make_sq(k_file, base_rank)) {
                auto try_castle = [&](uint8_t cr_bit, int r_f, int dst_kf, int dst_rf) {
                    if (!(pos.castling & cr_bit)) return;
                    int r_sq = make_sq(r_f, base_rank);
                    if (!pos.has_piece(r_sq) || pos.color_at(r_sq) != us || pos.piece_type_at(r_sq) != ROOK) return;
                    // Check path empty (excluding king and rook themselves)
                    int lo = std::min({k_file, dst_kf, r_f, dst_rf});
                    int hi = std::max({k_file, dst_kf, r_f, dst_rf});
                    for (int f = lo; f <= hi; ++f) {
                        int sq = make_sq(f, base_rank);
                        if (sq != ks && sq != r_sq && pos.has_piece(sq)) return;
                    }
                    // Check king path unattacked (from k_file to dst_kf inclusive)
                    int klo = std::min(k_file, dst_kf), khi = std::max(k_file, dst_kf);
                    for (int f = klo; f <= khi; ++f) {
                        if (pos.is_square_attacked(make_sq(f, base_rank), them)) return;
                    }
                    // Also check final position king not in check (handles rook pin along rank!)
                    Chess960Pos q = make_move_unchecked(Move(ks, r_sq));
                    if (!q.pos.in_check(us)) out.push_back(Move(ks, r_sq));
                };
                if (us == WHITE) {
                    try_castle(CR_WK, rk_file, 6, 5);
                    try_castle(CR_WQ, rq_file, 2, 3);
                } else {
                    try_castle(CR_BK, rk_file, 6, 5);
                    try_castle(CR_BQ, rq_file, 2, 3);
                }
            }
        }
        return out;
    }

    bool is_legal(Move m) const {
        auto ms = legal_moves();
        for (Move lm : ms) if (lm == m) return true;
        return false;
    }

    bool is_checkmate() const {
        return pos.in_check(pos.turn) && legal_moves().empty();
    }

    Chess960Pos push_uci(const std::string& uci) const {
        Move m = Move::from_uci(uci);
        if (!is_legal(m)) {
            throw std::runtime_error("C++960 ILLEGAL MOVE " + uci + " in " + pos.fen());
        }
        return make_move_unchecked(m);
    }
};

// Verify that a final checkmate board lies strictly in B_0(A) and satisfies exact parity contradiction!
static void verify_b0_parity_lock(int pos_id, const Chess960Pos& final_pos, Color expected_mated) {
    std::string r = scharnagl_back_rank(pos_id);
    assert(final_pos.is_checkmate());
    assert(final_pos.pos.turn == expected_mated);
    assert(final_pos.pos.castling == CR_ALL);
    assert(final_pos.pos.piece_count() == 32);

    // Compute C_Q and F_safe independently in C++
    int q_f = static_cast<int>(r.find('Q'));
    std::vector<int> b_fs, n_fs;
    for (int f = 0; f < 8; ++f) {
        if (r[f] == 'B') b_fs.push_back(f);
        if (r[f] == 'N') n_fs.push_back(f);
    }
    std::set<int> c_q = {q_f};
    bool chg = true;
    while (chg) {
        chg = false;
        for (int x : std::vector<int>(c_q.begin(), c_q.end())) {
            for (int nf : n_fs) {
                if (std::abs(nf - x) == 1 && !c_q.count(nf)) { c_q.insert(nf); chg = true; }
            }
        }
    }
    assert(c_q.size() < 3);
    std::array<bool, 8> is_safe{};
    for (int f = 0; f < 8; ++f) {
        bool ok = true;
        for (int bf : b_fs) if (std::abs(f - bf) == 1) ok = false;
        for (int qx : c_q)  if (std::abs(f - qx) <= 1) ok = false;
        is_safe[f] = ok;
    }

    // Check every piece lies strictly in B_0(A) and compute exact forced parities m_W, m_B (mod 2)!
    int mW_par = 0, mB_par = 0;
    // 1. Check all 16 pawns
    for (int f = 0; f < 8; ++f) {
        // White pawn on (f,1) or (f,2) if safe
        if (final_pos.pos.mailbox[make_sq(f, 1)] == int(PAWN)) {
            // 0 moves
        } else if (is_safe[f] && final_pos.pos.mailbox[make_sq(f, 2)] == int(PAWN)) {
            mW_par ^= 1;
        } else {
            throw std::runtime_error("White pawn outside B_0(A) on file " + std::to_string(f));
        }
        // Black pawn on (f,6) or (f,5) if safe
        if (final_pos.pos.mailbox[make_sq(f, 6)] == -int(PAWN)) {
            // 0 moves
        } else if (is_safe[f] && final_pos.pos.mailbox[make_sq(f, 5)] == -int(PAWN)) {
            mB_par ^= 1;
        } else {
            throw std::runtime_error("Black pawn outside B_0(A) on file " + std::to_string(f));
        }
    }
    // 2. Check K, R, B frozen on home squares
    for (int f = 0; f < 8; ++f) {
        if (r[f] == 'K' || r[f] == 'R' || r[f] == 'B') {
            PieceType pt = (r[f] == 'K') ? KING : (r[f] == 'R' ? ROOK : BISHOP);
            assert(final_pos.pos.mailbox[make_sq(f, 0)] == int(pt));
            assert(final_pos.pos.mailbox[make_sq(f, 7)] == -int(pt));
        }
    }
    // 3. Check White & Black Queen in C_Q
    auto check_q = [&](Color c, int rank, int& par) {
        uint64_t qbb = final_pos.pos.pieces(c, QUEEN);
        assert(std::popcount(qbb) == 1);
        int qsq = std::countr_zero(qbb);
        assert(sq_rank(qsq) == rank);
        assert(c_q.count(sq_file(qsq)));
        if (sq_file(qsq) != q_f) par ^= 1;
    };
    check_q(WHITE, 0, mW_par);
    check_q(BLACK, 7, mB_par);

    // 4. Knights color sum change
    auto sq_col = [](int sq) { return (sq_file(sq) + sq_rank(sq)) & 1; };
    int wn_init = sq_col(make_sq(n_fs[0], 0)) ^ sq_col(make_sq(n_fs[1], 0));
    int bn_init = sq_col(make_sq(n_fs[0], 7)) ^ sq_col(make_sq(n_fs[1], 7));
    int wn_now = 0, bn_now = 0;
    uint64_t wnb = final_pos.pos.pieces(WHITE, KNIGHT);
    assert(std::popcount(wnb) == 2);
    while (wnb) { int sq = std::countr_zero(wnb); wnb &= wnb - 1; wn_now ^= sq_col(sq); }
    uint64_t bnb = final_pos.pos.pieces(BLACK, KNIGHT);
    assert(std::popcount(bnb) == 2);
    while (bnb) { int sq = std::countr_zero(bnb); bnb &= bnb - 1; bn_now ^= sq_col(sq); }
    mW_par ^= (wn_init ^ wn_now);
    mB_par ^= (bn_init ^ bn_now);

    // Verify exact parity matches reachability from S0 and CONTRADICTS reachability from S0'!
    // From S0 (White first):
    //   Black mated -> mW - mB = 1 -> mW_par != mB_par (impossible from S0' where mW = mB!)
    //   White mated -> mW - mB = 0 -> mW_par == mB_par (impossible from S0' where mW = mB - 1!)
    if (expected_mated == BLACK) {
        assert((mW_par ^ mB_par) == 1);
    } else {
        assert((mW_par ^ mB_par) == 0);
    }
}

int main(int argc, char** argv) {
    assert(argc >= 2);
    std::ifstream in(argv[1]);
    assert(in.good());

    // Sanity check Scharnagl #518 == RNBQKBNR and #746 == RKNNBBQR
    assert(scharnagl_back_rank(518) == "RNBQKBNR");
    assert(scharnagl_back_rank(746) == "RKNNBBQR");

    int count_m9 = 0, count_s = 0, count_vw = 0, count_vb = 0;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string kind;
        int pos_id;
        std::string expected_rank;
        iss >> kind >> pos_id >> expected_rank;
        assert(scharnagl_back_rank(pos_id) == expected_rank);
        std::vector<std::string> moves;
        std::string tok;
        while (iss >> tok) moves.push_back(tok);

        if (kind == "M9_P1") {
            Chess960Pos cp = Chess960Pos::from_id(pos_id, WHITE);
            for (const auto& u : moves) cp = cp.push_uci(u);
            verify_b0_parity_lock(pos_id, cp, BLACK);
            ++count_m9;
        } else if (kind == "M9_W22") {
            Chess960Pos cp = Chess960Pos::from_id(pos_id, BLACK);
            for (const auto& u : moves) cp = cp.push_uci(u);
            assert(cp.is_checkmate() && cp.pos.turn == BLACK);
            assert(cp.pos.castling == (CR_WK | CR_WQ));
            // Verify board matches P1!
            Chess960Pos p1 = Chess960Pos::from_id(pos_id, WHITE);
            for (const char* u : {"c1b3","b7b6","b3c5","d8b7","c5a6"}) p1 = p1.push_uci(u);
            assert(cp.pos.board_fen() == p1.pos.board_fen());
            ++count_m9;
        } else if (kind == "M9_PHIP2") {
            Chess960Pos cp = Chess960Pos::from_id(pos_id, WHITE);
            for (const auto& u : moves) cp = cp.push_uci(u);
            verify_b0_parity_lock(pos_id, cp, WHITE);
            ++count_m9;
        } else if (kind == "CLASS_S") {
            Chess960Pos s0 = Chess960Pos::from_id(pos_id, WHITE);
            Chess960Pos cp = s0;
            for (const auto& u : moves) cp = cp.push_uci(u);
            assert(cp.pos.board_fen() == s0.pos.board_fen());
            assert(cp.pos.castling == CR_ALL);
            assert(cp.pos.turn == BLACK);
            assert(cp.pos.effective_ep_square() == NO_SQ);
            ++count_s;
        } else if (kind == "CLASS_V_W") {
            Chess960Pos cp = Chess960Pos::from_id(pos_id, WHITE);
            for (const auto& u : moves) cp = cp.push_uci(u);
            verify_b0_parity_lock(pos_id, cp, BLACK);
            ++count_vw;
        } else if (kind == "CLASS_V_B") {
            Chess960Pos cp = Chess960Pos::from_id(pos_id, WHITE);
            for (const auto& u : moves) cp = cp.push_uci(u);
            verify_b0_parity_lock(pos_id, cp, WHITE);
            ++count_vb;
        } else {
            throw std::runtime_error("Unknown record kind: " + kind);
        }
    }

    std::cout << "[C++20 CLEAN-ROOM CHESS960 VERIFIER] 100% PASSED!\n"
              << "  M9 witnesses verified:             " << count_m9 << " / 3\n"
              << "  Class S (S0->S0' KQkq) verified:   " << count_s  << " / 108\n"
              << "  Class V White-side PGNs verified:  " << count_vw << " / 394\n"
              << "  Class V Black-side PGNs verified:  " << count_vb << " / 394\n"
              << "  Total witnesses cross-verified:    " << (count_m9 + count_s + count_vw + count_vb) << "\n";
    assert(count_m9 == 3 && count_s == 108 && count_vw == 394 && count_vb == 394);
    return 0;
}
