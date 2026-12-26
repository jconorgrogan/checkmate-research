#pragma once
/*
 * clean_chess.hpp — Zero-dependency, clean-room C++20 FIDE Chess Engine
 *
 * Written completely from scratch (SA-20, Clean-Room Verification Track) with
 * zero external dependencies beyond the C++20 standard library.
 *
 * Implements complete FIDE chess rules:
 *   - Bitboard + mailbox board state (LERF: a1=0, b1=1, ..., h1=7, ..., h8=63)
 *   - Exact legal move generation: pins, single/double checks, en passant
 *     (including horizontal and diagonal pins), castling (rights, empty path,
 *     king not in/through/into check), and all four promotions (q/r/b/n)
 *   - Effective (strictly legal) en passant detection for FIDE repetition keys
 *   - 50-move / 75-move quiet halfmove clock (with checkmate/stalemate precedence)
 *   - Exact 3-fold / 5-fold repetition tracking (with checkmate/stalemate precedence)
 *   - FIDE insufficient material / dead position check
 *   - Strict FEN parser/serializer, UCI parser/formatter, SAN parser, PGN reader
 *   - Rank-mirror (color swap) and horizontal-flip board transformations
 *
 * Usage:
 *   #include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
 *   clean_chess::Position pos = clean_chess::Position::startpos();
 *   auto moves = pos.legal_moves();
 */

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace clean_chess {

enum Color : uint8_t { WHITE = 0, BLACK = 1 };

inline constexpr Color operator!(Color c) noexcept {
    return c == WHITE ? BLACK : WHITE;
}

enum PieceType : uint8_t {
    NONE   = 0,
    PAWN   = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK   = 4,
    QUEEN  = 5,
    KING   = 6
};

enum CastlingRight : uint8_t {
    CR_NONE = 0,
    CR_WK   = 1 << 0, // White kingside  (h1)
    CR_WQ   = 1 << 1, // White queenside (a1)
    CR_BK   = 1 << 2, // Black kingside  (h8)
    CR_BQ   = 1 << 3, // Black queenside (a8)
    CR_ALL  = CR_WK | CR_WQ | CR_BK | CR_BQ
};

// Standard LERF square constants (a1=0 .. h8=63)
enum Square : int {
    A1 = 0,  B1 = 1,  C1 = 2,  D1 = 3,  E1 = 4,  F1 = 5,  G1 = 6,  H1 = 7,
    A2 = 8,  B2 = 9,  C2 = 10, D2 = 11, E2 = 12, F2 = 13, G2 = 14, H2 = 15,
    A3 = 16, B3 = 17, C3 = 18, D3 = 19, E3 = 20, F3 = 21, G3 = 22, H3 = 23,
    A4 = 24, B4 = 25, C4 = 26, D4 = 27, E4 = 28, F4 = 29, G4 = 30, H4 = 31,
    A5 = 32, B5 = 33, C5 = 34, D5 = 35, E5 = 36, F5 = 37, G5 = 38, H5 = 39,
    A6 = 40, B6 = 41, C6 = 42, D6 = 43, E6 = 44, F6 = 45, G6 = 46, H6 = 47,
    A7 = 48, B7 = 49, C7 = 50, D7 = 51, E7 = 52, F7 = 53, G7 = 54, H7 = 55,
    A8 = 56, B8 = 57, C8 = 58, D8 = 59, E8 = 60, F8 = 61, G8 = 62, H8 = 63,
    NO_SQ = -1
};

inline constexpr uint64_t bb_sq(int sq) noexcept { return 1ULL << sq; }
inline constexpr int sq_file(int sq) noexcept { return sq & 7; }
inline constexpr int sq_rank(int sq) noexcept { return sq >> 3; }
inline constexpr int make_sq(int file, int rank) noexcept { return (rank << 3) | file; }

inline constexpr uint64_t BB_RANK_1 = 0x00000000000000FFULL;
inline constexpr uint64_t BB_RANK_2 = 0x000000000000FF00ULL;
inline constexpr uint64_t BB_RANK_3 = 0x0000000000FF0000ULL;
inline constexpr uint64_t BB_RANK_4 = 0x00000000FF000000ULL;
inline constexpr uint64_t BB_RANK_5 = 0x000000FF00000000ULL;
inline constexpr uint64_t BB_RANK_6 = 0x0000FF0000000000ULL;
inline constexpr uint64_t BB_RANK_7 = 0x00FF000000000000ULL;
inline constexpr uint64_t BB_RANK_8 = 0xFF00000000000000ULL;
inline constexpr uint64_t BB_FILE_A = 0x0101010101010101ULL;
inline constexpr uint64_t BB_FILE_H = 0x8080808080808080ULL;
inline constexpr uint64_t BB_CORNERS = bb_sq(A1) | bb_sq(H1) | bb_sq(A8) | bb_sq(H8);
// Standard chessboard: a1 is dark, b1/a2 are light -> (rank + file) % 2 == 1
inline constexpr uint64_t BB_LIGHT_SQUARES = 0x55AA55AA55AA55AAULL;
inline constexpr uint64_t BB_DARK_SQUARES  = 0xAA55AA55AA55AA55ULL;

inline std::string square_name(int sq) {
    assert(sq >= 0 && sq < 64);
    std::string s(2, ' ');
    s[0] = static_cast<char>('a' + sq_file(sq));
    s[1] = static_cast<char>('1' + sq_rank(sq));
    return s;
}

inline int parse_square(std::string_view sv) {
    if (sv.size() != 2) return NO_SQ;
    int f = sv[0] - 'a';
    int r = sv[1] - '1';
    if (f < 0 || f > 7 || r < 0 || r > 7) return NO_SQ;
    return make_sq(f, r);
}

inline char piece_char(Color c, PieceType pt) noexcept {
    static constexpr char W[7] = {'.', 'P', 'N', 'B', 'R', 'Q', 'K'};
    static constexpr char B[7] = {'.', 'p', 'n', 'b', 'r', 'q', 'k'};
    return c == WHITE ? W[pt] : B[pt];
}

struct Move {
    uint8_t from  = 0;
    uint8_t to    = 0;
    uint8_t promo = NONE; // NONE, KNIGHT, BISHOP, ROOK, QUEEN

    constexpr Move() noexcept = default;
    constexpr Move(int f, int t, PieceType p = NONE) noexcept
        : from(static_cast<uint8_t>(f)),
          to(static_cast<uint8_t>(t)),
          promo(static_cast<uint8_t>(p)) {}

    constexpr bool operator==(const Move& o) const noexcept {
        return from == o.from && to == o.to && promo == o.promo;
    }
    constexpr bool operator!=(const Move& o) const noexcept { return !(*this == o); }
    constexpr bool operator<(const Move& o) const noexcept {
        if (from != o.from) return from < o.from;
        if (to != o.to) return to < o.to;
        return promo < o.promo;
    }

    std::string to_uci() const {
        std::string s = square_name(from) + square_name(to);
        if (promo != NONE) {
            static constexpr char P[7] = {0, 0, 'n', 'b', 'r', 'q', 0};
            s.push_back(P[promo]);
        }
        return s;
    }

    static Move from_uci(std::string_view sv) {
        if (sv.size() != 4 && sv.size() != 5) {
            throw std::invalid_argument("Invalid UCI move: " + std::string(sv));
        }
        int f = parse_square(sv.substr(0, 2));
        int t = parse_square(sv.substr(2, 2));
        if (f == NO_SQ || t == NO_SQ) {
            throw std::invalid_argument("Invalid UCI square: " + std::string(sv));
        }
        PieceType p = NONE;
        if (sv.size() == 5) {
            switch (std::tolower(static_cast<unsigned char>(sv[4]))) {
                case 'n': p = KNIGHT; break;
                case 'b': p = BISHOP; break;
                case 'r': p = ROOK; break;
                case 'q': p = QUEEN; break;
                default: throw std::invalid_argument("Invalid promotion char: " + std::string(sv));
            }
        }
        return Move(f, t, p);
    }

    Move mirror() const noexcept {
        return Move(from ^ 56, to ^ 56, static_cast<PieceType>(promo));
    }
};

// Precomputed attack tables initialized once via static singleton
struct Tables {
    enum Dir : int { NORTH = 0, EAST = 1, NE = 2, NW = 3, SOUTH = 4, WEST = 5, SE = 6, SW = 7 };

    std::array<uint64_t, 64> knight_atk{};
    std::array<uint64_t, 64> king_atk{};
    // pawn_atk[color][sq] = squares attacked BY a pawn of `color` standing on `sq`
    std::array<std::array<uint64_t, 64>, 2> pawn_atk{};
    std::array<std::array<uint64_t, 64>, 8> rays{};
    std::array<uint8_t, 64> castle_mask{};

    Tables() {
        static constexpr int KD[8][2] = {
            {-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}
        };
        static constexpr int RDIR[8][2] = {
            {0, 1},   // NORTH (+8)
            {1, 0},   // EAST  (+1)
            {1, 1},   // NE    (+9)
            {-1, 1},  // NW    (+7)
            {0, -1},  // SOUTH (-8)
            {-1, 0},  // WEST  (-1)
            {1, -1},  // SE    (-7)
            {-1, -1}  // SW    (-9)
        };
        for (int sq = 0; sq < 64; ++sq) {
            int f = sq_file(sq), r = sq_rank(sq);
            // Knight
            uint64_t ka = 0;
            for (auto& d : KD) {
                int nf = f + d[0], nr = r + d[1];
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) ka |= bb_sq(make_sq(nf, nr));
            }
            knight_atk[sq] = ka;
            // King
            uint64_t ki = 0;
            for (int df = -1; df <= 1; ++df) {
                for (int dr = -1; dr <= 1; ++dr) {
                    if (df == 0 && dr == 0) continue;
                    int nf = f + df, nr = r + dr;
                    if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) ki |= bb_sq(make_sq(nf, nr));
                }
            }
            king_atk[sq] = ki;
            // Pawns
            uint64_t wp = 0, bp = 0;
            if (r + 1 < 8) {
                if (f - 1 >= 0) wp |= bb_sq(make_sq(f - 1, r + 1));
                if (f + 1 < 8)  wp |= bb_sq(make_sq(f + 1, r + 1));
            }
            if (r - 1 >= 0) {
                if (f - 1 >= 0) bp |= bb_sq(make_sq(f - 1, r - 1));
                if (f + 1 < 8)  bp |= bb_sq(make_sq(f + 1, r - 1));
            }
            pawn_atk[WHITE][sq] = wp;
            pawn_atk[BLACK][sq] = bp;
            // Rays
            for (int d = 0; d < 8; ++d) {
                uint64_t ray = 0;
                int nf = f + RDIR[d][0], nr = r + RDIR[d][1];
                while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    ray |= bb_sq(make_sq(nf, nr));
                    nf += RDIR[d][0];
                    nr += RDIR[d][1];
                }
                rays[d][sq] = ray;
            }
            castle_mask[sq] = CR_ALL;
        }
        castle_mask[A1] &= ~CR_WQ;
        castle_mask[E1] &= ~(CR_WK | CR_WQ);
        castle_mask[H1] &= ~CR_WK;
        castle_mask[A8] &= ~CR_BQ;
        castle_mask[E8] &= ~(CR_BK | CR_BQ);
        castle_mask[H8] &= ~CR_BK;
    }

    static const Tables& get() noexcept {
        static const Tables inst;
        return inst;
    }
};

inline uint64_t knight_attacks(int sq) noexcept { return Tables::get().knight_atk[sq]; }
inline uint64_t king_attacks(int sq) noexcept { return Tables::get().king_atk[sq]; }
inline uint64_t pawn_attacks(Color c, int sq) noexcept { return Tables::get().pawn_atk[c][sq]; }

inline uint64_t rook_attacks(int sq, uint64_t occ) noexcept {
    const auto& T = Tables::get();
    uint64_t atk = 0;
    // Positive directions: NORTH, EAST
    {
        uint64_t r = T.rays[Tables::NORTH][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::NORTH][std::countr_zero(b)];
        atk |= r;
    }
    {
        uint64_t r = T.rays[Tables::EAST][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::EAST][std::countr_zero(b)];
        atk |= r;
    }
    // Negative directions: SOUTH, WEST
    {
        uint64_t r = T.rays[Tables::SOUTH][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::SOUTH][63 - std::countl_zero(b)];
        atk |= r;
    }
    {
        uint64_t r = T.rays[Tables::WEST][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::WEST][63 - std::countl_zero(b)];
        atk |= r;
    }
    return atk;
}

inline uint64_t bishop_attacks(int sq, uint64_t occ) noexcept {
    const auto& T = Tables::get();
    uint64_t atk = 0;
    // Positive directions: NE, NW
    {
        uint64_t r = T.rays[Tables::NE][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::NE][std::countr_zero(b)];
        atk |= r;
    }
    {
        uint64_t r = T.rays[Tables::NW][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::NW][std::countr_zero(b)];
        atk |= r;
    }
    // Negative directions: SE, SW
    {
        uint64_t r = T.rays[Tables::SE][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::SE][63 - std::countl_zero(b)];
        atk |= r;
    }
    {
        uint64_t r = T.rays[Tables::SW][sq];
        uint64_t b = r & occ;
        if (b) r ^= T.rays[Tables::SW][63 - std::countl_zero(b)];
        atk |= r;
    }
    return atk;
}

inline uint64_t queen_attacks(int sq, uint64_t occ) noexcept {
    return rook_attacks(sq, occ) | bishop_attacks(sq, occ);
}

// Exact FIDE repetition key (zero hash-collision risk)
struct StateKey {
    std::array<uint64_t, 6> w_bb{};
    std::array<uint64_t, 6> b_bb{};
    uint8_t turn = 0;
    uint8_t castling = 0;
    int8_t  eff_ep = NO_SQ; // Only set if a strictly legal en passant capture exists!

    bool operator==(const StateKey& o) const noexcept {
        return w_bb == o.w_bb && b_bb == o.b_bb &&
               turn == o.turn && castling == o.castling && eff_ep == o.eff_ep;
    }
};

struct StateKeyHash {
    size_t operator()(const StateKey& k) const noexcept {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        auto mix = [&](uint64_t v) {
            v += 0x9e3779b97f4a7c15ULL;
            v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ULL;
            v = (v ^ (v >> 27)) * 0x94d049bb133111ebULL;
            h ^= (v ^ (v >> 31)) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        };
        for (uint64_t x : k.w_bb) mix(x);
        for (uint64_t x : k.b_bb) mix(x);
        mix((static_cast<uint64_t>(k.turn) << 16) |
            (static_cast<uint64_t>(k.castling) << 8) |
            static_cast<uint64_t>(static_cast<uint8_t>(k.eff_ep)));
        return static_cast<size_t>(h);
    }
};

struct Position {
    // bb[color][pt - 1] for pt in PAWN(1)..KING(6)
    std::array<std::array<uint64_t, 6>, 2> bb{};
    std::array<uint64_t, 2> occ{};
    uint64_t occ_all = 0;
    // mailbox[sq]: 0 = empty, +1..+6 = White P..K, -1..-6 = Black p..k
    std::array<int8_t, 64> mailbox{};

    Color turn = WHITE;
    uint8_t castling = CR_NONE;
    int8_t ep_square = NO_SQ;
    uint16_t halfmove_clock = 0;
    uint32_t fullmove_number = 1;

    static constexpr const char* START_FEN =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    void clear() noexcept {
        bb = {};
        occ = {};
        occ_all = 0;
        mailbox.fill(0);
        turn = WHITE;
        castling = CR_NONE;
        ep_square = NO_SQ;
        halfmove_clock = 0;
        fullmove_number = 1;
    }

    static Position empty() noexcept {
        Position p;
        p.clear();
        return p;
    }

    static Position startpos() {
        return from_fen(START_FEN);
    }

    void put_piece(int sq, Color c, PieceType pt) noexcept {
        assert(sq >= 0 && sq < 64 && pt >= PAWN && pt <= KING);
        remove_piece(sq);
        uint64_t m = bb_sq(sq);
        bb[c][pt - 1] |= m;
        occ[c] |= m;
        occ_all |= m;
        mailbox[sq] = static_cast<int8_t>(c == WHITE ? int(pt) : -int(pt));
    }

    void remove_piece(int sq) noexcept {
        assert(sq >= 0 && sq < 64);
        int8_t v = mailbox[sq];
        if (v == 0) return;
        Color c = v > 0 ? WHITE : BLACK;
        int idx = (v > 0 ? v : -v) - 1;
        uint64_t nm = ~bb_sq(sq);
        bb[c][idx] &= nm;
        occ[c] &= nm;
        occ_all &= nm;
        mailbox[sq] = 0;
    }

    PieceType piece_type_at(int sq) const noexcept {
        int8_t v = mailbox[sq];
        return static_cast<PieceType>(v >= 0 ? v : -v);
    }

    bool has_piece(int sq) const noexcept { return mailbox[sq] != 0; }

    Color color_at(int sq) const noexcept {
        assert(mailbox[sq] != 0);
        return mailbox[sq] > 0 ? WHITE : BLACK;
    }

    uint64_t pieces(Color c, PieceType pt) const noexcept { return bb[c][pt - 1]; }
    uint64_t pieces(PieceType pt) const noexcept { return bb[WHITE][pt - 1] | bb[BLACK][pt - 1]; }

    int king_square(Color c) const noexcept {
        uint64_t k = bb[c][KING - 1];
        return k ? std::countr_zero(k) : NO_SQ;
    }

    int piece_count() const noexcept { return std::popcount(occ_all); }

    // Convert castling rights <-> 64-bit corner-square bitmask (python-chess compatible)
    uint64_t castling_corners_bb() const noexcept {
        uint64_t m = 0;
        if (castling & CR_WK) m |= bb_sq(H1);
        if (castling & CR_WQ) m |= bb_sq(A1);
        if (castling & CR_BK) m |= bb_sq(H8);
        if (castling & CR_BQ) m |= bb_sq(A8);
        return m;
    }

    void set_castling_corners_bb(uint64_t m) noexcept {
        castling = CR_NONE;
        if (m & bb_sq(H1)) castling |= CR_WK;
        if (m & bb_sq(A1)) castling |= CR_WQ;
        if (m & bb_sq(H8)) castling |= CR_BK;
        if (m & bb_sq(A8)) castling |= CR_BQ;
    }

    uint8_t clean_castling_rights() const noexcept {
        uint8_t cr = castling;
        if (mailbox[E1] != int(KING)) cr &= ~(CR_WK | CR_WQ);
        if (mailbox[H1] != int(ROOK)) cr &= ~CR_WK;
        if (mailbox[A1] != int(ROOK)) cr &= ~CR_WQ;
        if (mailbox[E8] != -int(KING)) cr &= ~(CR_BK | CR_BQ);
        if (mailbox[H8] != -int(ROOK)) cr &= ~CR_BK;
        if (mailbox[A8] != -int(ROOK)) cr &= ~CR_BQ;
        return cr;
    }

    // Attack queries
    uint64_t attackers_to(int sq, uint64_t occupied, Color by) const noexcept {
        uint64_t atk = 0;
        // Pawns of color `by` attack `sq` iff a pawn of color `!by` on `sq` attacks them
        atk |= pawn_attacks(!by, sq) & bb[by][PAWN - 1];
        atk |= knight_attacks(sq) & bb[by][KNIGHT - 1];
        atk |= king_attacks(sq) & bb[by][KING - 1];
        uint64_t diag = bb[by][BISHOP - 1] | bb[by][QUEEN - 1];
        if (diag) atk |= bishop_attacks(sq, occupied) & diag;
        uint64_t orth = bb[by][ROOK - 1] | bb[by][QUEEN - 1];
        if (orth) atk |= rook_attacks(sq, occupied) & orth;
        return atk;
    }

    bool is_square_attacked(int sq, Color by) const noexcept {
        if (pawn_attacks(!by, sq) & bb[by][PAWN - 1]) return true;
        if (knight_attacks(sq) & bb[by][KNIGHT - 1]) return true;
        if (king_attacks(sq) & bb[by][KING - 1]) return true;
        uint64_t diag = bb[by][BISHOP - 1] | bb[by][QUEEN - 1];
        if (diag && (bishop_attacks(sq, occ_all) & diag)) return true;
        uint64_t orth = bb[by][ROOK - 1] | bb[by][QUEEN - 1];
        if (orth && (rook_attacks(sq, occ_all) & orth)) return true;
        return false;
    }

    bool in_check(Color c) const noexcept {
        int ks = king_square(c);
        return ks != NO_SQ && is_square_attacked(ks, !c);
    }

    bool in_check() const noexcept { return in_check(turn); }

    uint64_t checkers_mask() const noexcept {
        int ks = king_square(turn);
        return ks == NO_SQ ? 0ULL : attackers_to(ks, occ_all, !turn);
    }

    bool is_capture(Move m) const noexcept {
        if (mailbox[m.to] != 0) return true;
        return piece_type_at(m.from) == PAWN && m.to == ep_square && ep_square != NO_SQ;
    }

    bool is_en_passant(Move m) const noexcept {
        return piece_type_at(m.from) == PAWN && m.to == ep_square && ep_square != NO_SQ &&
               mailbox[m.to] == 0;
    }

    bool is_castling(Move m) const noexcept {
        return piece_type_at(m.from) == KING &&
               (m.from - m.to == 2 || m.to - m.from == 2);
    }

    bool is_zeroing(Move m) const noexcept {
        return piece_type_at(m.from) == PAWN || is_capture(m);
    }

    // Apply a pseudo-legal move without legality checking (internal fast path)
    Position make_move_unchecked(Move m) const noexcept {
        Position next = *this;
        const Color us = turn;
        const Color them = !us;
        const PieceType pt = piece_type_at(m.from);
        const bool is_ep = (pt == PAWN && m.to == ep_square && ep_square != NO_SQ && mailbox[m.to] == 0);
        const bool is_cap = (mailbox[m.to] != 0) || is_ep;

        // Remove moving piece
        next.remove_piece(m.from);

        // Handle capture (normal or en passant)
        if (is_ep) {
            int cap_sq = (us == WHITE) ? (m.to - 8) : (m.to + 8);
            next.remove_piece(cap_sq);
        } else if (next.mailbox[m.to] != 0) {
            next.remove_piece(m.to);
        }

        // Place moved/promoted piece
        PieceType placed = (m.promo != NONE) ? static_cast<PieceType>(m.promo) : pt;
        next.put_piece(m.to, us, placed);

        // Handle castling rook shift
        if (pt == KING) {
            if (m.from == E1 && m.to == G1) {
                next.remove_piece(H1);
                next.put_piece(F1, WHITE, ROOK);
            } else if (m.from == E1 && m.to == C1) {
                next.remove_piece(A1);
                next.put_piece(D1, WHITE, ROOK);
            } else if (m.from == E8 && m.to == G8) {
                next.remove_piece(H8);
                next.put_piece(F8, BLACK, ROOK);
            } else if (m.from == E8 && m.to == C8) {
                next.remove_piece(A8);
                next.put_piece(D8, BLACK, ROOK);
            }
        }

        // Update castling rights
        const auto& T = Tables::get();
        next.castling &= T.castle_mask[m.from] & T.castle_mask[m.to];

        // Update en passant square
        if (pt == PAWN && (m.to - m.from == 16 || m.from - m.to == 16)) {
            next.ep_square = static_cast<int8_t>((m.from + m.to) >> 1);
        } else {
            next.ep_square = NO_SQ;
        }

        // Clocks & turn
        if (pt == PAWN || is_cap) {
            next.halfmove_clock = 0;
        } else {
            next.halfmove_clock = static_cast<uint16_t>(halfmove_clock + 1);
        }
        if (us == BLACK) next.fullmove_number = fullmove_number + 1;
        next.turn = them;
        return next;
    }

    // Generate all strictly legal moves (optionally captures only)
    void generate_legal_moves(std::vector<Move>& out, bool captures_only = false) const {
        out.clear();
        const Color us = turn;
        const Color them = !us;
        const uint64_t own = occ[us];
        const uint64_t enemy = occ[them];
        const uint64_t empty_bb = ~occ_all;

        auto try_add = [&](Move m) {
            Position q = make_move_unchecked(m);
            if (!q.in_check(us)) out.push_back(m);
        };

        // 1. Pawns
        uint64_t pawns = bb[us][PAWN - 1];
        const int push_dir = (us == WHITE) ? 8 : -8;
        const int start_rank = (us == WHITE) ? 1 : 6;
        const int promo_rank = (us == WHITE) ? 7 : 0;

        while (pawns) {
            int from = std::countr_zero(pawns);
            pawns &= pawns - 1;
            int r = sq_rank(from);

            // Pushes
            if (!captures_only) {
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
            }

            // Captures (including promotions)
            uint64_t caps = pawn_attacks(us, from) & enemy;
            while (caps) {
                int to = std::countr_zero(caps);
                caps &= caps - 1;
                if (sq_rank(to) == promo_rank) {
                    for (PieceType pr : {QUEEN, ROOK, BISHOP, KNIGHT}) try_add(Move(from, to, pr));
                } else {
                    try_add(Move(from, to));
                }
            }

            // En passant capture
            if (ep_square != NO_SQ && (pawn_attacks(us, from) & bb_sq(ep_square))) {
                // Verify target square is empty and enemy pawn stands behind it
                int cap_sq = (us == WHITE) ? (ep_square - 8) : (ep_square + 8);
                if (mailbox[ep_square] == 0 && cap_sq >= 0 && cap_sq < 64 &&
                    mailbox[cap_sq] == (them == WHITE ? int(PAWN) : -int(PAWN))) {
                    try_add(Move(from, ep_square));
                }
            }
        }

        const uint64_t target_mask = captures_only ? enemy : ~own;

        // 2. Knights
        uint64_t knights = bb[us][KNIGHT - 1];
        while (knights) {
            int from = std::countr_zero(knights);
            knights &= knights - 1;
            uint64_t dst = knight_attacks(from) & target_mask;
            while (dst) {
                int to = std::countr_zero(dst);
                dst &= dst - 1;
                try_add(Move(from, to));
            }
        }

        // 3. Bishops
        uint64_t bishops = bb[us][BISHOP - 1];
        while (bishops) {
            int from = std::countr_zero(bishops);
            bishops &= bishops - 1;
            uint64_t dst = bishop_attacks(from, occ_all) & target_mask;
            while (dst) {
                int to = std::countr_zero(dst);
                dst &= dst - 1;
                try_add(Move(from, to));
            }
        }

        // 4. Rooks
        uint64_t rooks = bb[us][ROOK - 1];
        while (rooks) {
            int from = std::countr_zero(rooks);
            rooks &= rooks - 1;
            uint64_t dst = rook_attacks(from, occ_all) & target_mask;
            while (dst) {
                int to = std::countr_zero(dst);
                dst &= dst - 1;
                try_add(Move(from, to));
            }
        }

        // 5. Queens
        uint64_t queens = bb[us][QUEEN - 1];
        while (queens) {
            int from = std::countr_zero(queens);
            queens &= queens - 1;
            uint64_t dst = queen_attacks(from, occ_all) & target_mask;
            while (dst) {
                int to = std::countr_zero(dst);
                dst &= dst - 1;
                try_add(Move(from, to));
            }
        }

        // 6. King + Castling
        int ks = king_square(us);
        if (ks != NO_SQ) {
            uint64_t dst = king_attacks(ks) & target_mask;
            while (dst) {
                int to = std::countr_zero(dst);
                dst &= dst - 1;
                try_add(Move(ks, to));
            }
            if (!captures_only) {
                if (us == WHITE && ks == E1) {
                    if ((castling & CR_WK) && mailbox[H1] == int(ROOK) &&
                        !(occ_all & (bb_sq(F1) | bb_sq(G1))) &&
                        !is_square_attacked(E1, BLACK) &&
                        !is_square_attacked(F1, BLACK) &&
                        !is_square_attacked(G1, BLACK)) {
                        out.push_back(Move(E1, G1));
                    }
                    if ((castling & CR_WQ) && mailbox[A1] == int(ROOK) &&
                        !(occ_all & (bb_sq(B1) | bb_sq(C1) | bb_sq(D1))) &&
                        !is_square_attacked(E1, BLACK) &&
                        !is_square_attacked(D1, BLACK) &&
                        !is_square_attacked(C1, BLACK)) {
                        out.push_back(Move(E1, C1));
                    }
                } else if (us == BLACK && ks == E8) {
                    if ((castling & CR_BK) && mailbox[H8] == -int(ROOK) &&
                        !(occ_all & (bb_sq(F8) | bb_sq(G8))) &&
                        !is_square_attacked(E8, WHITE) &&
                        !is_square_attacked(F8, WHITE) &&
                        !is_square_attacked(G8, WHITE)) {
                        out.push_back(Move(E8, G8));
                    }
                    if ((castling & CR_BQ) && mailbox[A8] == -int(ROOK) &&
                        !(occ_all & (bb_sq(B8) | bb_sq(C8) | bb_sq(D8))) &&
                        !is_square_attacked(E8, WHITE) &&
                        !is_square_attacked(D8, WHITE) &&
                        !is_square_attacked(C8, WHITE)) {
                        out.push_back(Move(E8, C8));
                    }
                }
            }
        }
    }

    std::vector<Move> legal_moves(bool captures_only = false) const {
        std::vector<Move> out;
        out.reserve(64);
        generate_legal_moves(out, captures_only);
        return out;
    }

    bool is_legal(Move m) const {
        if (m.from >= 64 || m.to >= 64 || m.from == m.to) return false;
        int8_t v = mailbox[m.from];
        if (v == 0) return false;
        Color c = v > 0 ? WHITE : BLACK;
        if (c != turn) return false;
        // Fast exact check against generated moves or direct check
        std::vector<Move> moves;
        moves.reserve(64);
        generate_legal_moves(moves, false);
        for (const Move& lm : moves) {
            if (lm == m) return true;
        }
        return false;
    }

    bool has_any_legal_move() const {
        std::vector<Move> moves;
        moves.reserve(64);
        generate_legal_moves(moves, false);
        return !moves.empty();
    }

    // Strict FIDE effective en passant (only if a legal EP capture exists)
    bool has_legal_en_passant() const noexcept {
        if (ep_square == NO_SQ || mailbox[ep_square] != 0) return false;
        const Color us = turn;
        const Color them = !us;
        int cap_sq = (us == WHITE) ? (ep_square - 8) : (ep_square + 8);
        if (cap_sq < 0 || cap_sq >= 64) return false;
        if (mailbox[cap_sq] != (them == WHITE ? int(PAWN) : -int(PAWN))) return false;
        uint64_t cand = pawn_attacks(them, ep_square) & bb[us][PAWN - 1];
        while (cand) {
            int from = std::countr_zero(cand);
            cand &= cand - 1;
            Position q = make_move_unchecked(Move(from, ep_square));
            if (!q.in_check(us)) return true;
        }
        return false;
    }

    int8_t effective_ep_square() const noexcept {
        return has_legal_en_passant() ? ep_square : static_cast<int8_t>(NO_SQ);
    }

    // FIDE termination helpers
    bool is_checkmate() const { return in_check(turn) && !has_any_legal_move(); }
    bool is_stalemate() const { return !in_check(turn) && !has_any_legal_move(); }

    // FIDE dead-position insufficient material (matching python-chess & FIDE 5.2.2):
    // True iff neither side has pawns, rooks, or queens, AND:
    //   - total pieces <= 3 (K vs K, K+N vs K, K+B vs K), OR
    //   - zero knights on board and all bishops (both colors) lie on the same square color.
    // Note: K+N vs K+N and K+N+N vs K are NOT insufficient (helpmate exists!).
    bool is_insufficient_material() const noexcept {
        if (pieces(PAWN) | pieces(ROOK) | pieces(QUEEN)) return false;
        int n_all = std::popcount(occ_all);
        if (n_all <= 3) return true; // K vs K, KN vs K, KB vs K
        if (pieces(KNIGHT)) return false; // >= 2 minor pieces with at least one knight -> helpmate possible
        uint64_t bishops = pieces(BISHOP);
        bool has_light = (bishops & BB_LIGHT_SQUARES) != 0;
        bool has_dark  = (bishops & BB_DARK_SQUARES)  != 0;
        return !(has_light && has_dark);
    }

    // FIDE 75-move automatic draw (checkmate & stalemate take precedence)
    bool is_seventyfive_moves() const {
        return halfmove_clock >= 150 && has_any_legal_move();
    }

    // Validity check (matching python-chess Board.is_valid() core invariants)
    bool is_valid() const noexcept {
        if (std::popcount(bb[WHITE][KING - 1]) != 1) return false;
        if (std::popcount(bb[BLACK][KING - 1]) != 1) return false;
        if (in_check(!turn)) return false;
        if (pieces(PAWN) & (BB_RANK_1 | BB_RANK_8)) return false;
        if (clean_castling_rights() != castling) return false;
        if (std::popcount(occ[WHITE]) > 16 || std::popcount(occ[BLACK]) > 16) return false;
        if (std::popcount(bb[WHITE][PAWN - 1]) > 8 || std::popcount(bb[BLACK][PAWN - 1]) > 8) return false;
        return true;
    }

    StateKey state_key() const noexcept {
        StateKey k;
        k.w_bb = bb[WHITE];
        k.b_bb = bb[BLACK];
        k.turn = static_cast<uint8_t>(turn);
        k.castling = castling;
        k.eff_ep = effective_ep_square();
        return k;
    }

    // Rank flip + color swap (exact match to python-chess Board.mirror())
    Position mirror() const noexcept {
        Position m = empty();
        for (int sq = 0; sq < 64; ++sq) {
            int8_t v = mailbox[sq];
            if (v == 0) continue;
            Color c = v > 0 ? WHITE : BLACK;
            PieceType pt = static_cast<PieceType>(v > 0 ? v : -v);
            m.put_piece(sq ^ 56, !c, pt);
        }
        m.turn = !turn;
        m.castling = static_cast<uint8_t>(((castling & 3) << 2) | ((castling >> 2) & 3));
        m.ep_square = (ep_square != NO_SQ) ? static_cast<int8_t>(ep_square ^ 56) : static_cast<int8_t>(NO_SQ);
        m.halfmove_clock = halfmove_clock;
        m.fullmove_number = fullmove_number;
        return m;
    }

    Position flip_horizontal() const noexcept {
        Position f = empty();
        for (int sq = 0; sq < 64; ++sq) {
            int8_t v = mailbox[sq];
            if (v == 0) continue;
            Color c = v > 0 ? WHITE : BLACK;
            PieceType pt = static_cast<PieceType>(v > 0 ? v : -v);
            f.put_piece(sq ^ 7, c, pt);
        }
        f.turn = turn;
        f.castling = CR_NONE; // horizontal flip invalidates standard castling
        f.ep_square = (ep_square != NO_SQ) ? static_cast<int8_t>(ep_square ^ 7) : static_cast<int8_t>(NO_SQ);
        f.halfmove_clock = halfmove_clock;
        f.fullmove_number = fullmove_number;
        return f;
    }

    // FEN serialization & parsing
    std::string board_fen() const {
        std::string s;
        s.reserve(72);
        for (int r = 7; r >= 0; --r) {
            int empty_run = 0;
            for (int f = 0; f < 8; ++f) {
                int8_t v = mailbox[make_sq(f, r)];
                if (v == 0) {
                    ++empty_run;
                } else {
                    if (empty_run) { s.push_back(static_cast<char>('0' + empty_run)); empty_run = 0; }
                    s.push_back(piece_char(v > 0 ? WHITE : BLACK, static_cast<PieceType>(v > 0 ? v : -v)));
                }
            }
            if (empty_run) s.push_back(static_cast<char>('0' + empty_run));
            if (r > 0) s.push_back('/');
        }
        return s;
    }

    std::string castling_fen() const {
        std::string s;
        if (castling & CR_WK) s.push_back('K');
        if (castling & CR_WQ) s.push_back('Q');
        if (castling & CR_BK) s.push_back('k');
        if (castling & CR_BQ) s.push_back('q');
        return s.empty() ? "-" : s;
    }

    void set_castling_fen(std::string_view sv) {
        castling = CR_NONE;
        if (sv == "-") return;
        for (char ch : sv) {
            switch (ch) {
                case 'K': castling |= CR_WK; break;
                case 'Q': castling |= CR_WQ; break;
                case 'k': castling |= CR_BK; break;
                case 'q': castling |= CR_BQ; break;
                default: throw std::invalid_argument("Invalid castling FEN: " + std::string(sv));
            }
        }
    }

    std::string fen4(bool legal_ep = true) const {
        int ep = legal_ep ? effective_ep_square() : ep_square;
        return board_fen() + (turn == WHITE ? " w " : " b ") + castling_fen() + " " +
               (ep == NO_SQ ? "-" : square_name(ep));
    }

    std::string fen(bool legal_ep = true) const {
        return fen4(legal_ep) + " " + std::to_string(halfmove_clock) + " " +
               std::to_string(fullmove_number);
    }

    static Position from_fen(std::string_view fen_str) {
        Position p = empty();
        std::istringstream iss{std::string(fen_str)};
        std::string board, side, cast, ep;
        if (!(iss >> board)) throw std::invalid_argument("Empty FEN");

        int r = 7, f = 0;
        for (char ch : board) {
            if (ch == '/') {
                if (f != 8) throw std::invalid_argument("Bad FEN rank width");
                --r;
                f = 0;
            } else if (ch >= '1' && ch <= '8') {
                f += (ch - '0');
            } else {
                Color c = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
                PieceType pt = NONE;
                switch (std::tolower(static_cast<unsigned char>(ch))) {
                    case 'p': pt = PAWN; break;
                    case 'n': pt = KNIGHT; break;
                    case 'b': pt = BISHOP; break;
                    case 'r': pt = ROOK; break;
                    case 'q': pt = QUEEN; break;
                    case 'k': pt = KING; break;
                    default: throw std::invalid_argument("Bad FEN piece char");
                }
                if (r < 0 || f >= 8) throw std::invalid_argument("FEN out of bounds");
                p.put_piece(make_sq(f, r), c, pt);
                ++f;
            }
        }
        if (r != 0 || f != 8) throw std::invalid_argument("Incomplete FEN board");

        if (iss >> side) {
            if (side == "w") p.turn = WHITE;
            else if (side == "b") p.turn = BLACK;
            else throw std::invalid_argument("Bad FEN turn");
        }
        if (iss >> cast) p.set_castling_fen(cast);
        if (iss >> ep) {
            if (ep == "-") p.ep_square = NO_SQ;
            else {
                int sq = parse_square(ep);
                if (sq == NO_SQ) throw std::invalid_argument("Bad FEN ep square");
                p.ep_square = static_cast<int8_t>(sq);
            }
        }
        int hm = 0, fm = 1;
        if (iss >> hm) p.halfmove_clock = static_cast<uint16_t>(hm);
        if (iss >> fm) p.fullmove_number = static_cast<uint32_t>(fm);
        return p;
    }

    // Strict push (throws if illegal)
    Position push(Move m) const {
        if (!is_legal(m)) {
            throw std::runtime_error("Illegal move " + m.to_uci() + " in " + fen());
        }
        return make_move_unchecked(m);
    }

    Position push_uci(std::string_view uci) const {
        return push(Move::from_uci(uci));
    }

    // Full FIDE SAN parser (e.g. Nf3, exd5, O-O, O-O-O, R1e2, Qh4xe1+, a8=Q#)
    Move parse_san(std::string_view raw) const {
        std::string s(raw);
        while (!s.empty() && (s.back() == '+' || s.back() == '#' || s.back() == '!' || s.back() == '?')) {
            s.pop_back();
        }
        if (s == "O-O" || s == "0-0") {
            Move m = (turn == WHITE) ? Move(E1, G1) : Move(E8, G8);
            if (!is_legal(m)) throw std::runtime_error("Illegal O-O in " + fen());
            return m;
        }
        if (s == "O-O-O" || s == "0-0-0") {
            Move m = (turn == WHITE) ? Move(E1, C1) : Move(E8, C8);
            if (!is_legal(m)) throw std::runtime_error("Illegal O-O-O in " + fen());
            return m;
        }

        PieceType promo = NONE;
        size_t eq = s.find('=');
        if (eq != std::string::npos) {
            if (eq + 1 >= s.size()) throw std::invalid_argument("Bad SAN promo: " + std::string(raw));
            switch (std::toupper(static_cast<unsigned char>(s[eq + 1]))) {
                case 'Q': promo = QUEEN; break;
                case 'R': promo = ROOK; break;
                case 'B': promo = BISHOP; break;
                case 'N': promo = KNIGHT; break;
                default: throw std::invalid_argument("Bad SAN promo piece: " + std::string(raw));
            }
            s.erase(eq);
        } else if (s.size() >= 3 && (s.back() == 'Q' || s.back() == 'R' || s.back() == 'B' || s.back() == 'N')) {
            // Optional promotion without '='
            switch (s.back()) {
                case 'Q': promo = QUEEN; break;
                case 'R': promo = ROOK; break;
                case 'B': promo = BISHOP; break;
                case 'N': promo = KNIGHT; break;
            }
            s.pop_back();
        }

        PieceType pt = PAWN;
        size_t idx = 0;
        if (!s.empty() && std::isupper(static_cast<unsigned char>(s[0]))) {
            switch (s[0]) {
                case 'N': pt = KNIGHT; idx = 1; break;
                case 'B': pt = BISHOP; idx = 1; break;
                case 'R': pt = ROOK; idx = 1; break;
                case 'Q': pt = QUEEN; idx = 1; break;
                case 'K': pt = KING; idx = 1; break;
                default: throw std::invalid_argument("Bad SAN piece: " + std::string(raw));
            }
        }

        // Remove capture 'x'
        std::string rest;
        bool expect_cap = false;
        for (size_t i = idx; i < s.size(); ++i) {
            if (s[i] == 'x') expect_cap = true;
            else rest.push_back(s[i]);
        }
        if (rest.size() < 2) throw std::invalid_argument("Bad SAN destination: " + std::string(raw));
        int to = parse_square(rest.substr(rest.size() - 2));
        if (to == NO_SQ) throw std::invalid_argument("Bad SAN square: " + std::string(raw));

        int from_file = -1, from_rank = -1;
        for (size_t i = 0; i + 2 < rest.size(); ++i) {
            char ch = rest[i];
            if (ch >= 'a' && ch <= 'h') from_file = ch - 'a';
            else if (ch >= '1' && ch <= '8') from_rank = ch - '1';
            else throw std::invalid_argument("Bad SAN disambig: " + std::string(raw));
        }

        auto moves = legal_moves(false);
        Move found{};
        int matches = 0;
        for (Move m : moves) {
            if (m.to != to || m.promo != promo) continue;
            if (piece_type_at(m.from) != pt) continue;
            if (is_castling(m)) continue;
            if (from_file != -1 && sq_file(m.from) != from_file) continue;
            if (from_rank != -1 && sq_rank(m.from) != from_rank) continue;
            if (expect_cap != is_capture(m)) continue;
            found = m;
            ++matches;
        }
        if (matches != 1) {
            throw std::runtime_error("SAN '" + std::string(raw) + "' matched " +
                                     std::to_string(matches) + " legal moves in " + fen());
        }
        return found;
    }

    // Fast recursive perft node counter
    uint64_t perft(int depth) const {
        if (depth == 0) return 1;
        std::vector<Move> moves;
        moves.reserve(64);
        generate_legal_moves(moves, false);
        if (depth == 1) return moves.size();
        uint64_t nodes = 0;
        for (Move m : moves) {
            nodes += make_move_unchecked(m).perft(depth - 1);
        }
        return nodes;
    }
};

// Full FIDE Game Tracker (enforces 75-move rule, 5-fold repetition, insufficient material, mate/stalemate)
struct Game {
    Position pos;
    std::unordered_map<StateKey, int, StateKeyHash> rep_counts;
    int ply_count = 0;
    int max_rep_seen = 1;
    uint16_t max_clock_seen = 0;

    explicit Game(const Position& start = Position::startpos()) : pos(start) {
        rep_counts[pos.state_key()] = 1;
        max_clock_seen = pos.halfmove_clock;
    }

    int current_repetition_count() const {
        auto it = rep_counts.find(pos.state_key());
        return it == rep_counts.end() ? 0 : it->second;
    }

    bool is_fivefold_repetition() const {
        return current_repetition_count() >= 5 && pos.has_any_legal_move();
    }

    bool is_threefold_repetition() const {
        return current_repetition_count() >= 3 && pos.has_any_legal_move();
    }

    // Automatic FIDE game-over (equivalent to python-chess Board.is_game_over(claim_draw=False))
    bool is_automatic_game_over() const {
        if (!pos.has_any_legal_move()) return true; // checkmate or stalemate
        if (pos.is_insufficient_material()) return true;
        if (pos.halfmove_clock >= 150) return true; // 75-move rule (mate/stalemate checked above)
        if (current_repetition_count() >= 5) return true; // 5-fold (mate/stalemate checked above)
        return false;
    }

    std::string outcome_string() const {
        if (pos.is_checkmate()) return pos.turn == WHITE ? "0-1" : "1-0";
        if (is_automatic_game_over()) return "1/2-1/2";
        return "*";
    }

    void push(Move m) {
        pos = pos.push(m);
        ++ply_count;
        int cnt = ++rep_counts[pos.state_key()];
        if (cnt > max_rep_seen) max_rep_seen = cnt;
        if (pos.halfmove_clock > max_clock_seen) max_clock_seen = pos.halfmove_clock;
    }

    void push_uci(std::string_view uci) { push(Move::from_uci(uci)); }
    void push_san(std::string_view san) { push(pos.parse_san(san)); }
};

// Lightweight PGN parser (headers + mainline SAN tokens)
struct PgnGame {
    std::unordered_map<std::string, std::string> headers;
    std::vector<std::string> san_moves;
    std::string termination_token;
};

inline std::vector<PgnGame> parse_pgn_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open PGN file: " + path);
    std::vector<PgnGame> games;
    PgnGame cur;
    bool in_game = false;
    bool seen_moves = false;
    std::string line;

    auto flush_game = [&]() {
        if (in_game) {
            games.push_back(std::move(cur));
            cur = PgnGame{};
            in_game = false;
            seen_moves = false;
        }
    };

    auto parse_movetext = [&](const std::string& text) {
        size_t i = 0, n = text.size();
        while (i < n) {
            while (i < n && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
            if (i >= n) break;
            if (text[i] == '{') {
                while (i < n && text[i] != '}') ++i;
                if (i < n) ++i;
                continue;
            }
            if (text[i] == ';') break; // rest of line comment
            size_t j = i;
            while (j < n && !std::isspace(static_cast<unsigned char>(text[j])) && text[j] != '{') ++j;
            std::string tok = text.substr(i, j - i);
            i = j;
            if (tok == "1-0" || tok == "0-1" || tok == "1/2-1/2" || tok == "*") {
                cur.termination_token = tok;
                continue;
            }
            // Strip leading move number like "1." or "12..."
            size_t dot = tok.rfind('.');
            if (dot != std::string::npos) {
                bool all_digits_dots = true;
                for (size_t k = 0; k <= dot; ++k) {
                    if (!std::isdigit(static_cast<unsigned char>(tok[k])) && tok[k] != '.') {
                        all_digits_dots = false;
                        break;
                    }
                }
                if (all_digits_dots) {
                    tok = tok.substr(dot + 1);
                    if (tok.empty()) continue;
                }
            }
            if (!tok.empty() && tok[0] != '$') {
                cur.san_moves.push_back(std::move(tok));
                seen_moves = true;
            }
        }
    };

    while (std::getline(in, line)) {
        // Trim trailing \r
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        if (line[first] == '[') {
            if (seen_moves || !cur.termination_token.empty()) flush_game();
            in_game = true;
            size_t q1 = line.find('"', first);
            size_t q2 = line.rfind('"');
            size_t sp = line.find_first_of(" \t", first);
            if (sp != std::string::npos && q1 != std::string::npos && q2 > q1) {
                std::string k = line.substr(first + 1, sp - (first + 1));
                std::string v = line.substr(q1 + 1, q2 - q1 - 1);
                cur.headers[k] = v;
            }
        } else {
            in_game = true;
            parse_movetext(line);
        }
    }
    flush_game();
    return games;
}

} // namespace clean_chess
