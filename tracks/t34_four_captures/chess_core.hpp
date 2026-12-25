#pragma once
// Self-contained, perft-verified C++20 bitboard chess core for Four-Captures Theorem.
// Full FIDE legality: castling, en passant (with horizontal pin check), all 4 promotions.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <cassert>

namespace chess4 {

using U64 = uint64_t;

enum Color : int { WHITE = 0, BLACK = 1 };
enum PieceType : int { PAWN = 0, KNIGHT = 1, BISHOP = 2, ROOK = 3, QUEEN = 4, KING = 5, NO_PT = 6 };
// Piece index 0..11: 0..5 = White P,N,B,R,Q,K; 6..11 = Black p,n,b,r,q,k; 12 = EMPTY
constexpr int EMPTY = 12;

// Castling flags
constexpr uint8_t WK_CASTLE = 1;
constexpr uint8_t WQ_CASTLE = 2;
constexpr uint8_t BK_CASTLE = 4;
constexpr uint8_t BQ_CASTLE = 8;

inline int sq_file(int sq) { return sq & 7; }
inline int sq_rank(int sq) { return sq >> 3; }
inline int make_sq(int f, int r) { return (r << 3) | f; }
inline U64 sq_bb(int sq) { return 1ULL << sq; }
inline int popcnt(U64 x) { return __builtin_popcountll(x); }
inline int ctz(U64 x) { return __builtin_ctzll(x); }
inline int pop_lsb(U64& x) { int s = ctz(x); x &= x - 1; return s; }

inline int parse_sq(const char* s) {
    return make_sq(s[0] - 'a', s[1] - '1');
}
inline std::string sq_name(int sq) {
    std::string r(2, ' ');
    r[0] = char('a' + sq_file(sq));
    r[1] = char('1' + sq_rank(sq));
    return r;
}

struct Move {
    uint16_t data = 0; // bits 0..5: from, 6..11: to, 12..14: promo (0=none, 1=N,2=B,3=R,4=Q), 15: flag
    constexpr Move() = default;
    constexpr Move(int from, int to, int promo = 0)
        : data(uint16_t(from | (to << 6) | (promo << 12))) {}
    int from() const { return data & 63; }
    int to() const { return (data >> 6) & 63; }
    int promo() const { return (data >> 12) & 7; } // 0=none, 1=KNIGHT, 2=BISHOP, 3=ROOK, 4=QUEEN
    bool operator==(const Move& o) const { return data == o.data; }
    bool operator!=(const Move& o) const { return data != o.data; }
    std::string uci() const {
        std::string s = sq_name(from()) + sq_name(to());
        static constexpr char pc[] = {' ', 'n', 'b', 'r', 'q'};
        if (promo()) s.push_back(pc[promo()]);
        return s;
    }
    static Move from_uci(const std::string& u) {
        int f = parse_sq(u.c_str());
        int t = parse_sq(u.c_str() + 2);
        int pr = 0;
        if (u.size() == 5) {
            switch (u[4]) {
                case 'n': pr = KNIGHT; break;
                case 'b': pr = BISHOP; break;
                case 'r': pr = ROOK; break;
                case 'q': pr = QUEEN; break;
            }
        }
        return Move(f, t, pr);
    }
};

struct Tables {
    U64 knight_att[64]{};
    U64 king_att[64]{};
    U64 pawn_att[2][64]{}; // pawn_att[c][sq] = squares attacked BY a pawn of color c at sq
    U64 ray[64][8]{};      // 8 dirs: N,S,E,W,NE,NW,SE,SW
    uint8_t castle_mask[64]{};

    Tables() {
        constexpr int kn_df[8] = {-2,-2,-1,-1,1,1,2,2};
        constexpr int kn_dr[8] = {-1,1,-2,2,-2,2,-1,1};
        constexpr int kg_df[8] = {-1,-1,-1,0,0,1,1,1};
        constexpr int kg_dr[8] = {-1,0,1,-1,1,-1,0,1};
        constexpr int dir_df[8] = {0, 0, 1, -1, 1, -1, 1, -1};
        constexpr int dir_dr[8] = {1, -1, 0, 0, 1, 1, -1, -1};

        for (int sq = 0; sq < 64; ++sq) {
            int f = sq_file(sq), r = sq_rank(sq);
            for (int i = 0; i < 8; ++i) {
                int nf = f + kn_df[i], nr = r + kn_dr[i];
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) knight_att[sq] |= sq_bb(make_sq(nf, nr));
                int kf = f + kg_df[i], kr = r + kg_dr[i];
                if (kf >= 0 && kf < 8 && kr >= 0 && kr < 8) king_att[sq] |= sq_bb(make_sq(kf, kr));
            }
            if (r < 7) {
                if (f > 0) pawn_att[WHITE][sq] |= sq_bb(make_sq(f - 1, r + 1));
                if (f < 7) pawn_att[WHITE][sq] |= sq_bb(make_sq(f + 1, r + 1));
            }
            if (r > 0) {
                if (f > 0) pawn_att[BLACK][sq] |= sq_bb(make_sq(f - 1, r - 1));
                if (f < 7) pawn_att[BLACK][sq] |= sq_bb(make_sq(f + 1, r - 1));
            }
            for (int d = 0; d < 8; ++d) {
                U64 bb = 0;
                int cf = f + dir_df[d], cr = r + dir_dr[d];
                while (cf >= 0 && cf < 8 && cr >= 0 && cr < 8) {
                    bb |= sq_bb(make_sq(cf, cr));
                    cf += dir_df[d];
                    cr += dir_dr[d];
                }
                ray[sq][d] = bb;
            }
            castle_mask[sq] = 15;
        }
        castle_mask[parse_sq("a1")] &= ~WQ_CASTLE;
        castle_mask[parse_sq("e1")] &= ~(WK_CASTLE | WQ_CASTLE);
        castle_mask[parse_sq("h1")] &= ~WK_CASTLE;
        castle_mask[parse_sq("a8")] &= ~BQ_CASTLE;
        castle_mask[parse_sq("e8")] &= ~(BK_CASTLE | BQ_CASTLE);
        castle_mask[parse_sq("h8")] &= ~BK_CASTLE;
    }
};

inline const Tables& T() {
    static const Tables t;
    return t;
}

inline U64 bishop_attacks(int sq, U64 occ) {
    const auto& t = T();
    U64 att = 0;
    // NE (4), NW (5): positive rays (lsb is first blocker)
    for (int d : {4, 5}) {
        U64 r = t.ray[sq][d];
        U64 blk = r & occ;
        if (blk) {
            int bsq = ctz(blk);
            r ^= t.ray[bsq][d];
        }
        att |= r;
    }
    // SE (6), SW (7): negative rays (msb is first blocker)
    for (int d : {6, 7}) {
        U64 r = t.ray[sq][d];
        U64 blk = r & occ;
        if (blk) {
            int bsq = 63 - __builtin_clzll(blk);
            r ^= t.ray[bsq][d];
        }
        att |= r;
    }
    return att;
}

inline U64 rook_attacks(int sq, U64 occ) {
    const auto& t = T();
    U64 att = 0;
    // N (0), E (2): positive rays
    for (int d : {0, 2}) {
        U64 r = t.ray[sq][d];
        U64 blk = r & occ;
        if (blk) {
            int bsq = ctz(blk);
            r ^= t.ray[bsq][d];
        }
        att |= r;
    }
    // S (1), W (3): negative rays
    for (int d : {1, 3}) {
        U64 r = t.ray[sq][d];
        U64 blk = r & occ;
        if (blk) {
            int bsq = 63 - __builtin_clzll(blk);
            r ^= t.ray[bsq][d];
        }
        att |= r;
    }
    return att;
}

struct Undo {
    uint8_t captured = EMPTY;
    uint8_t castle = 0;
    int8_t ep_sq = -1;
};

// Exact lossless 40-byte board key (ZERO collisions!)
struct ExactKey {
    uint64_t w[5]{};
    bool operator==(const ExactKey& o) const {
        return w[0] == o.w[0] && w[1] == o.w[1] && w[2] == o.w[2] && w[3] == o.w[3] && w[4] == o.w[4];
    }
};

struct ExactKeyHash {
    size_t operator()(const ExactKey& k) const noexcept {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        for (int i = 0; i < 5; ++i) {
            uint64_t x = k.w[i] + 0x9e3779b97f4a7c15ULL;
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
            h ^= x ^ (x >> 31);
            h *= 0x9e3779b97f4a7c15ULL;
        }
        return size_t(h);
    }
};

struct Board {
    U64 bb[12]{};
    U64 occ[2]{};
    U64 occ_all = 0;
    uint8_t sq_piece[64]{};
    int turn = WHITE;
    uint8_t castle = WK_CASTLE | WQ_CASTLE | BK_CASTLE | BQ_CASTLE;
    int8_t ep_sq = -1;

    Board() { set_startpos(); }

    void clear() {
        std::memset(bb, 0, sizeof(bb));
        occ[0] = occ[1] = occ_all = 0;
        std::memset(sq_piece, EMPTY, sizeof(sq_piece));
        turn = WHITE;
        castle = 0;
        ep_sq = -1;
    }

    void put(int sq, int pc) {
        U64 b = sq_bb(sq);
        bb[pc] |= b;
        occ[pc >= 6 ? BLACK : WHITE] |= b;
        occ_all |= b;
        sq_piece[sq] = uint8_t(pc);
    }

    void remove(int sq) {
        int pc = sq_piece[sq];
        if (pc == EMPTY) return;
        U64 b = sq_bb(sq);
        bb[pc] &= ~b;
        occ[pc >= 6 ? BLACK : WHITE] &= ~b;
        occ_all &= ~b;
        sq_piece[sq] = EMPTY;
    }

    void set_fen(const std::string& fen) {
        clear();
        size_t i = 0;
        int r = 7, f = 0;
        while (i < fen.size() && fen[i] != ' ') {
            char ch = fen[i++];
            if (ch == '/') { r--; f = 0; continue; }
            if (ch >= '1' && ch <= '8') { f += ch - '0'; continue; }
            int pc = EMPTY;
            switch (ch) {
                case 'P': pc = 0; break; case 'N': pc = 1; break; case 'B': pc = 2; break;
                case 'R': pc = 3; break; case 'Q': pc = 4; break; case 'K': pc = 5; break;
                case 'p': pc = 6; break; case 'n': pc = 7; break; case 'b': pc = 8; break;
                case 'r': pc = 9; break; case 'q': pc = 10; break; case 'k': pc = 11; break;
            }
            put(make_sq(f, r), pc);
            f++;
        }
        while (i < fen.size() && fen[i] == ' ') i++;
        if (i < fen.size()) turn = (fen[i++] == 'w') ? WHITE : BLACK;
        while (i < fen.size() && fen[i] == ' ') i++;
        while (i < fen.size() && fen[i] != ' ') {
            char ch = fen[i++];
            if (ch == 'K') castle |= WK_CASTLE;
            else if (ch == 'Q') castle |= WQ_CASTLE;
            else if (ch == 'k') castle |= BK_CASTLE;
            else if (ch == 'q') castle |= BQ_CASTLE;
        }
        while (i < fen.size() && fen[i] == ' ') i++;
        if (i < fen.size() && fen[i] != '-') {
            ep_sq = int8_t(parse_sq(fen.c_str() + i));
        }
    }

    void set_startpos() {
        set_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    }

    int men() const { return popcnt(occ_all); }
    int king_sq(int c) const { return ctz(bb[c * 6 + KING]); }

    bool is_attacked_by(int sq, int by_color) const {
        const auto& t = T();
        int off = by_color * 6;
        // Pawns attacking sq: reverse pawn_att!
        if (t.pawn_att[by_color ^ 1][sq] & bb[off + PAWN]) return true;
        if (t.knight_att[sq] & bb[off + KNIGHT]) return true;
        if (t.king_att[sq] & bb[off + KING]) return true;
        U64 diag = bb[off + BISHOP] | bb[off + QUEEN];
        if (diag && (bishop_attacks(sq, occ_all) & diag)) return true;
        U64 orth = bb[off + ROOK] | bb[off + QUEEN];
        if (orth && (rook_attacks(sq, occ_all) & orth)) return true;
        return false;
    }

    bool in_check(int c) const {
        return is_attacked_by(king_sq(c), c ^ 1);
    }

    bool is_capture(Move m) const {
        if (sq_piece[m.to()] != EMPTY) return true;
        int pc = sq_piece[m.from()];
        return ((pc == PAWN || pc == 6 + PAWN) && m.to() == ep_sq);
    }

    void push(Move m, Undo& u) {
        u.castle = castle;
        u.ep_sq = ep_sq;
        int from = m.from(), to = m.to();
        int pc = sq_piece[from];
        int cap = sq_piece[to];
        u.captured = uint8_t(cap);
        int us = turn;
        int pt = pc % 6;

        ep_sq = -1;
        castle &= T().castle_mask[from] & T().castle_mask[to];

        remove(from);
        if (cap != EMPTY) remove(to);

        if (pt == PAWN) {
            if (to == u.ep_sq) {
                int cap_sq = (us == WHITE) ? (to - 8) : (to + 8);
                remove(cap_sq);
            } else if ((to - from) == 16) {
                ep_sq = int8_t(from + 8);
            } else if ((from - to) == 16) {
                ep_sq = int8_t(from - 8);
            }
            if (m.promo()) {
                put(to, us * 6 + m.promo());
            } else {
                put(to, pc);
            }
        } else if (pt == KING && std::abs(to - from) == 2) {
            put(to, pc);
            if (to > from) { // Kingside
                int rf = (us == WHITE) ? 7 : 63;
                int rt = (us == WHITE) ? 5 : 61;
                int rpc = sq_piece[rf];
                remove(rf);
                put(rt, rpc);
            } else { // Queenside
                int rf = (us == WHITE) ? 0 : 56;
                int rt = (us == WHITE) ? 3 : 59;
                int rpc = sq_piece[rf];
                remove(rf);
                put(rt, rpc);
            }
        } else {
            put(to, pc);
        }
        turn ^= 1;
    }

    void pop(Move m, const Undo& u) {
        turn ^= 1;
        int us = turn;
        int from = m.from(), to = m.to();
        int moved_pc = sq_piece[to];
        int pt = m.promo() ? PAWN : (moved_pc % 6);

        remove(to);
        put(from, us * 6 + pt);

        if (u.captured != EMPTY) {
            put(to, u.captured);
        } else if (pt == PAWN && to == u.ep_sq) {
            int cap_sq = (us == WHITE) ? (to - 8) : (to + 8);
            put(cap_sq, (us ^ 1) * 6 + PAWN);
        } else if (pt == KING && std::abs(to - from) == 2) {
            if (to > from) {
                int rf = (us == WHITE) ? 7 : 63;
                int rt = (us == WHITE) ? 5 : 61;
                int rpc = sq_piece[rt];
                remove(rt);
                put(rf, rpc);
            } else {
                int rf = (us == WHITE) ? 0 : 56;
                int rt = (us == WHITE) ? 3 : 59;
                int rpc = sq_piece[rt];
                remove(rt);
                put(rf, rpc);
            }
        }
        castle = u.castle;
        ep_sq = u.ep_sq;
    }

    void gen_pseudo(Move* out, int& n) const {
        const auto& t = T();
        int us = turn, them = turn ^ 1;
        int off = us * 6;
        U64 us_occ = occ[us], them_occ = occ[them];
        n = 0;

        // Pawns
        U64 pawns = bb[off + PAWN];
        while (pawns) {
            int f = pop_lsb(pawns);
            int r = sq_rank(f);
            int push_sq = (us == WHITE) ? (f + 8) : (f - 8);
            bool is_promo = (us == WHITE) ? (r == 6) : (r == 1);
            if (!(occ_all & sq_bb(push_sq))) {
                if (is_promo) {
                    out[n++] = Move(f, push_sq, QUEEN);
                    out[n++] = Move(f, push_sq, ROOK);
                    out[n++] = Move(f, push_sq, BISHOP);
                    out[n++] = Move(f, push_sq, KNIGHT);
                } else {
                    out[n++] = Move(f, push_sq);
                    if ((us == WHITE && r == 1) || (us == BLACK && r == 6)) {
                        int dbl = (us == WHITE) ? (f + 16) : (f - 16);
                        if (!(occ_all & sq_bb(dbl))) out[n++] = Move(f, dbl);
                    }
                }
            }
            U64 caps = t.pawn_att[us][f] & them_occ;
            while (caps) {
                int to = pop_lsb(caps);
                if (is_promo) {
                    out[n++] = Move(f, to, QUEEN);
                    out[n++] = Move(f, to, ROOK);
                    out[n++] = Move(f, to, BISHOP);
                    out[n++] = Move(f, to, KNIGHT);
                } else {
                    out[n++] = Move(f, to);
                }
            }
            if (ep_sq >= 0 && (t.pawn_att[us][f] & sq_bb(ep_sq))) {
                out[n++] = Move(f, ep_sq);
            }
        }

        // Knights
        U64 kn = bb[off + KNIGHT];
        while (kn) {
            int f = pop_lsb(kn);
            U64 att = t.knight_att[f] & ~us_occ;
            while (att) out[n++] = Move(f, pop_lsb(att));
        }
        // Bishops
        U64 bi = bb[off + BISHOP];
        while (bi) {
            int f = pop_lsb(bi);
            U64 att = bishop_attacks(f, occ_all) & ~us_occ;
            while (att) out[n++] = Move(f, pop_lsb(att));
        }
        // Rooks
        U64 rk = bb[off + ROOK];
        while (rk) {
            int f = pop_lsb(rk);
            U64 att = rook_attacks(f, occ_all) & ~us_occ;
            while (att) out[n++] = Move(f, pop_lsb(att));
        }
        // Queens
        U64 qn = bb[off + QUEEN];
        while (qn) {
            int f = pop_lsb(qn);
            U64 att = (bishop_attacks(f, occ_all) | rook_attacks(f, occ_all)) & ~us_occ;
            while (att) out[n++] = Move(f, pop_lsb(att));
        }
        // King
        int kf = king_sq(us);
        U64 katt = t.king_att[kf] & ~us_occ;
        while (katt) out[n++] = Move(kf, pop_lsb(katt));

        // Castling
        if (us == WHITE) {
            if ((castle & WK_CASTLE) && !(occ_all & ((1ULL << 5) | (1ULL << 6)))) {
                if (!is_attacked_by(4, BLACK) && !is_attacked_by(5, BLACK) && !is_attacked_by(6, BLACK))
                    out[n++] = Move(4, 6);
            }
            if ((castle & WQ_CASTLE) && !(occ_all & ((1ULL << 1) | (1ULL << 2) | (1ULL << 3)))) {
                if (!is_attacked_by(4, BLACK) && !is_attacked_by(3, BLACK) && !is_attacked_by(2, BLACK))
                    out[n++] = Move(4, 2);
            }
        } else {
            if ((castle & BK_CASTLE) && !(occ_all & ((1ULL << 61) | (1ULL << 62)))) {
                if (!is_attacked_by(60, WHITE) && !is_attacked_by(61, WHITE) && !is_attacked_by(62, WHITE))
                    out[n++] = Move(60, 62);
            }
            if ((castle & BQ_CASTLE) && !(occ_all & ((1ULL << 57) | (1ULL << 58) | (1ULL << 59)))) {
                if (!is_attacked_by(60, WHITE) && !is_attacked_by(59, WHITE) && !is_attacked_by(58, WHITE))
                    out[n++] = Move(60, 58);
            }
        }
    }

    int gen_legal(Move* out) {
        Move pseudo[256];
        int np = 0, nl = 0;
        gen_pseudo(pseudo, np);
        int us = turn;
        Undo u;
        for (int i = 0; i < np; ++i) {
            push(pseudo[i], u);
            if (!in_check(us)) out[nl++] = pseudo[i];
            pop(pseudo[i], u);
        }
        return nl;
    }

    bool is_legal_move(Move m) {
        Move legal[256];
        int nl = gen_legal(legal);
        for (int i = 0; i < nl; ++i) if (legal[i] == m) return true;
        return false;
    }

    bool has_legal_ep() {
        if (ep_sq < 0) return false;
        const auto& t = T();
        int us = turn;
        U64 cand = t.pawn_att[us ^ 1][ep_sq] & bb[us * 6 + PAWN];
        Undo u;
        while (cand) {
            int f = pop_lsb(cand);
            Move m(f, ep_sq);
            push(m, u);
            bool ok = !in_check(us);
            pop(m, u);
            if (ok) return true;
        }
        return false;
    }

    ExactKey exact_key() {
        ExactKey k{};
        for (int sq = 0; sq < 64; ++sq) {
            k.w[sq >> 4] |= (uint64_t(sq_piece[sq]) << ((sq & 15) * 4));
        }
        int8_t leg_ep = has_legal_ep() ? ep_sq : -1;
        k.w[4] = uint64_t(turn) | (uint64_t(castle) << 1) | (uint64_t(uint8_t(leg_ep + 1)) << 8);
        return k;
    }

    std::string white_desc() const {
        static constexpr char pc[] = {'P', 'N', 'B', 'R', 'Q', 'K'};
        std::string s;
        U64 w = occ[WHITE];
        while (w) {
            int sq = pop_lsb(w);
            if (!s.empty()) s.push_back(' ');
            s += sq_name(sq);
            s.push_back(pc[sq_piece[sq]]);
        }
        return s;
    }

    std::string fen() const {
        static constexpr char pc[] = {'P','N','B','R','Q','K','p','n','b','r','q','k'};
        std::string out;
        for (int r = 7; r >= 0; --r) {
            int emp = 0;
            for (int f = 0; f < 8; ++f) {
                int p = sq_piece[make_sq(f, r)];
                if (p == EMPTY) emp++;
                else {
                    if (emp) { out.push_back(char('0' + emp)); emp = 0; }
                    out.push_back(pc[p]);
                }
            }
            if (emp) out.push_back(char('0' + emp));
            if (r > 0) out.push_back('/');
        }
        out += (turn == WHITE) ? " w " : " b ";
        if (!castle) out += '-';
        else {
            if (castle & WK_CASTLE) out += 'K';
            if (castle & WQ_CASTLE) out += 'Q';
            if (castle & BK_CASTLE) out += 'k';
            if (castle & BQ_CASTLE) out += 'q';
        }
        out += ' ';
        out += (ep_sq >= 0) ? sq_name(ep_sq) : "-";
        out += " 0 1";
        return out;
    }
};

} // namespace chess4
