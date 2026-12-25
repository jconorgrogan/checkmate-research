#pragma once
#include <bits/stdc++.h>
using namespace std;

// Independent, strict FIDE chess board + move validator + checkmate verifier.
// Square numbering: a1=0, b1=1, ..., h1=7, a2=8, ..., h8=63.
namespace ce {

using U = uint64_t;
static inline U bit(int s) { return 1ULL << s; }
static inline int pop_lsb(U &x) { int v = __builtin_ctzll(x); x &= x - 1; return v; }

enum Piece : uint8_t { EMPTY=0, WP=1, WN=2, WB=3, WR=4, WQ=5, WK=6, BP=7, BN=8, BB=9, BR=10, BQ=11, BK=12 };
static inline int pcol(uint8_t p) { return p >= BP ? 1 : 0; }
static inline int ptyp(uint8_t p) { return p >= BP ? (p - 6) : p; } // 1..6
static inline uint8_t make_piece(int col, int typ) { return (uint8_t)(typ + (col ? 6 : 0)); }
static const char PCHAR[14] = ".PNBRQKpnbrqk";

struct Move {
    uint8_t from, to, promo; // promo: 0 or 2..5 (N,B,R,Q)
    string uci() const {
        string s;
        s += char('a' + (from & 7));
        s += char('1' + (from >> 3));
        s += char('a' + (to & 7));
        s += char('1' + (to >> 3));
        if (promo) {
            static const char pc[6] = {0, 0, 'n', 'b', 'r', 'q'};
            s += pc[promo];
        }
        return s;
    }
};

struct Tables {
    U att[13][64];
    U any_att[64]; // union of WQ + WN attacks from s (super-fast attacker prefilter!)
    U lineTo[64][64];
    U zob_sq[13][64];
    U zob_stm;
    U zob_cr[16];
    U zob_ep[65];

    Tables() {
        memset(att, 0, sizeof(att));
        memset(any_att, 0, sizeof(any_att));
        memset(lineTo, 0, sizeof(lineTo));
        for (int a = 0; a < 64; a++) {
            for (int d = 0; d < 64; d++) if (d != a) {
                int df = (d & 7) - (a & 7), dr = (d >> 3) - (a >> 3);
                if (abs(df) == 1 && abs(dr) == 1) att[dr > 0 ? WP : BP][a] |= bit(d);
                if (abs(df * dr) == 2) att[WN][a] |= bit(d);
                if (max(abs(df), abs(dr)) == 1) att[WK][a] |= bit(d);
                if (df == 0 || dr == 0 || abs(df) == abs(dr)) {
                    att[(df && dr) ? WB : WR][a] |= bit(d);
                    att[WQ][a] |= bit(d);
                    int step = (df > 0) - (df < 0) + 8 * ((dr > 0) - (dr < 0));
                    for (int i = a + step; i != d; i += step) lineTo[a][d] |= bit(i);
                }
                for (int t = WN; t <= WK; t++) att[t + 6][a] = att[t][a];
            }
            any_att[a] = att[WQ][a] | att[WN][a];
        }
        mt19937_64 rng(0x9E3779B97F4A7C15ULL);
        for (int p = 0; p < 13; p++) for (int s = 0; s < 64; s++) zob_sq[p][s] = rng();
        zob_stm = rng();
        for (int i = 0; i < 16; i++) zob_cr[i] = rng();
        for (int i = 0; i < 65; i++) zob_ep[i] = rng();
    }
};

static const Tables T;

struct Board {
    uint8_t sq[64];
    U occ_c[2];
    U occ_all;
    U zob_pieces;
    int king_sq[2];
    int stm;       // 0=White, 1=Black
    int cr;        // bits: 1=WQ(a1), 2=WK(h1), 4=BQ(a8), 8=BK(h8)
    int ep;        // -1 or target ep square (16..23 or 40..47)
    int halfmove;  // quiet ply clock

    void clear() {
        memset(sq, 0, 64);
        occ_c[0] = occ_c[1] = occ_all = zob_pieces = 0;
        king_sq[0] = king_sq[1] = -1;
        stm = 0; cr = 0; ep = -1; halfmove = 0;
    }

    inline void put(int s, uint8_t p) {
        if (sq[s]) remove(s);
        if (!p) return;
        sq[s] = p;
        zob_pieces ^= T.zob_sq[p][s];
        U b = bit(s);
        occ_c[pcol(p)] |= b;
        occ_all |= b;
        if (p == WK) king_sq[0] = s;
        else if (p == BK) king_sq[1] = s;
    }

    inline void remove(int s) {
        uint8_t p = sq[s];
        if (!p) return;
        zob_pieces ^= T.zob_sq[p][s];
        sq[s] = EMPTY;
        U b = ~bit(s);
        occ_c[pcol(p)] &= b;
        occ_all &= b;
    }

    void set_start() {
        clear();
        static const uint8_t back[8] = {WR, WN, WB, WQ, WK, WB, WN, WR};
        for (int f = 0; f < 8; f++) {
            put(f, back[f]);
            put(8 + f, WP);
            put(48 + f, BP);
            put(56 + f, (uint8_t)(back[f] + 6));
        }
        stm = 0; cr = 15; ep = -1; halfmove = 0;
    }

    string fen() const {
        string out;
        for (int r = 7; r >= 0; r--) {
            int emp = 0;
            for (int f = 0; f < 8; f++) {
                uint8_t p = sq[r * 8 + f];
                if (!p) emp++;
                else { if (emp) { out += char('0' + emp); emp = 0; } out += PCHAR[p]; }
            }
            if (emp) out += char('0' + emp);
            if (r) out += '/';
        }
        out += stm ? " b " : " w ";
        string crs;
        if (cr & 2) crs += 'K';
        if (cr & 1) crs += 'Q';
        if (cr & 8) crs += 'k';
        if (cr & 4) crs += 'q';
        out += crs.empty() ? "-" : crs;
        out += ' ';
        if (ep < 0) out += '-';
        else { out += char('a' + (ep & 7)); out += char('1' + (ep >> 3)); }
        out += " " + to_string(halfmove) + " 1";
        return out;
    }

    inline bool attacked_by(int s, int by_col) const {
        return attacked_by_occ(s, by_col, occ_all);
    }

    inline bool attacked_by_occ(int s, int by_col, U o) const {
        U enemies = occ_c[by_col] & o & T.any_att[s];
        while (enemies) {
            int e = pop_lsb(enemies);
            uint8_t p = sq[e];
            if ((T.att[p][e] & bit(s)) && !(T.lineTo[e][s] & o)) return true;
        }
        return false;
    }

    inline bool attacked_by_mask(int s, U enemy_mask, U o) const {
        U enemies = enemy_mask & T.any_att[s];
        while (enemies) {
            int e = pop_lsb(enemies);
            uint8_t p = sq[e];
            if ((T.att[p][e] & bit(s)) && !(T.lineTo[e][s] & o)) return true;
        }
        return false;
    }

    inline bool in_check(int c) const {
        return attacked_by(king_sq[c], 1 - c);
    }

    // Check if an en passant capture is actually legal right now (for exact FIDE Zobrist key)
    bool has_legal_ep() const {
        if (ep < 0) return false;
        int my = stm;
        int cap_sq = my ? (ep + 8) : (ep - 8);
        if (sq[cap_sq] != make_piece(1 - my, 1)) return false;
        U froms = T.att[make_piece(1 - my, 1)][ep] & occ_c[my];
        while (froms) {
            int f = pop_lsb(froms);
            if (sq[f] != make_piece(my, 1)) continue;
            U new_occ = (occ_all ^ bit(f) ^ bit(cap_sq)) | bit(ep);
            if (!attacked_by_mask(king_sq[my], occ_c[1 - my] & ~bit(cap_sq), new_occ)) return true;
        }
        return false;
    }

    inline U key() const {
        U h = zob_pieces;
        if (stm) h ^= T.zob_stm;
        h ^= T.zob_cr[cr];
        int eff_ep = (ep >= 0 && has_legal_ep()) ? ep : 64;
        h ^= T.zob_ep[eff_ep];
        return h;
    }

    // Strict coordinate-based legality check & execution (no castling allowed if allow_castle==false)
    bool try_move(Move m, bool allow_castle = true) {
        int f = m.from, t = m.to;
        if (f < 0 || f >= 64 || t < 0 || t >= 64 || f == t) return false;
        uint8_t p = sq[f];
        if (!p || pcol(p) != stm) return false;
        uint8_t cap = sq[t];
        if (cap && pcol(cap) == stm) return false;
        if (cap && ptyp(cap) == WK) return false;

        int pt = ptyp(p);
        int df = (t & 7) - (f & 7), dr = (t >> 3) - (f >> 3);
        int adf = abs(df), adr = abs(dr);
        bool is_ep = false, is_castle = false;
        int new_ep = -1;

        if (pt == 1) { // Pawn
            int dir = stm ? -1 : 1;
            int start_r = stm ? 6 : 1;
            int promo_r = stm ? 0 : 7;
            if (df == 0) {
                if (cap) return false;
                if (dr == dir) {
                    // ok
                } else if (dr == 2 * dir && (f >> 3) == start_r && !sq[f + 8 * dir]) {
                    new_ep = f + 8 * dir;
                } else return false;
            } else if (adf == 1 && dr == dir) {
                if (cap) {
                    // normal capture
                } else if (t == ep && ep >= 0) {
                    int cap_sq = stm ? (t + 8) : (t - 8);
                    if (sq[cap_sq] != make_piece(1 - stm, 1)) return false;
                    is_ep = true;
                } else return false;
            } else return false;
            if ((t >> 3) == promo_r) {
                if (m.promo < 2 || m.promo > 5) return false;
            } else {
                if (m.promo != 0) return false;
            }
        } else {
            if (m.promo != 0) return false;
            if (pt == 2) { if (adf * adr != 2) return false; }
            else if (pt == 3) { if (adf != adr || (T.lineTo[f][t] & occ_all)) return false; }
            else if (pt == 4) { if ((df && dr) || (T.lineTo[f][t] & occ_all)) return false; }
            else if (pt == 5) { if ((df && dr && adf != adr) || (T.lineTo[f][t] & occ_all)) return false; }
            else if (pt == 6) {
                if (max(adf, adr) == 1) {
                    // normal king move
                } else if (allow_castle && dr == 0 && adf == 2) {
                    int base = stm ? 56 : 0;
                    if (f != base + 4) return false;
                    bool ks = (df == 2);
                    int rbit = stm ? (ks ? 8 : 4) : (ks ? 2 : 1);
                    if (!(cr & rbit)) return false;
                    int rsq = base + (ks ? 7 : 0);
                    if (sq[rsq] != make_piece(stm, 4)) return false;
                    if (T.lineTo[f][rsq] & occ_all) return false;
                    int mid = base + (ks ? 5 : 3);
                    if (attacked_by(f, 1 - stm) || attacked_by(mid, 1 - stm) || attacked_by(t, 1 - stm)) return false;
                    is_castle = true;
                } else return false;
            }
        }

        // Fast zero-copy king-safety check & in-place update!
        int opp = 1 - stm;
        int ep_cap_sq = is_ep ? (stm ? (t + 8) : (t - 8)) : -1;
        U new_occ = (occ_all ^ bit(f)) | bit(t);
        U new_opp = occ_c[opp] & ~bit(t);
        if (is_ep) { new_occ ^= bit(ep_cap_sq); new_opp ^= bit(ep_cap_sq); }
        int my_k = (pt == 6) ? t : king_sq[stm];
        if (!is_castle && attacked_by_mask(my_k, new_opp, new_occ)) return false;

        remove(f);
        if (is_ep) remove(ep_cap_sq);
        uint8_t placed = (pt == 1 && m.promo) ? make_piece(stm, m.promo) : p;
        put(t, placed);
        if (is_castle) {
            int base = stm ? 56 : 0;
            bool ks = (df == 2);
            remove(base + (ks ? 7 : 0));
            put(base + (ks ? 5 : 3), make_piece(stm, 4));
        }

        if (cr) {
            if (f == 4 || t == 4) cr &= ~3;
            if (f == 0 || t == 0) cr &= ~1;
            if (f == 7 || t == 7) cr &= ~2;
            if (f == 60 || t == 60) cr &= ~12;
            if (f == 56 || t == 56) cr &= ~4;
            if (f == 63 || t == 63) cr &= ~8;
        }
        ep = new_ep;
        halfmove = (pt == 1 || cap || is_ep) ? 0 : (halfmove + 1);
        stm = opp;
        return true;
    }

    bool has_any_legal_move() const {
        U mine = occ_c[stm];
        while (mine) {
            int f = pop_lsb(mine);
            uint8_t p = sq[f];
            int pt = ptyp(p);
            if (pt == 1) {
                int dir = stm ? -8 : 8;
                int promo_r = stm ? 0 : 7;
                int t1 = f + dir;
                if (t1 >= 0 && t1 < 64 && !sq[t1]) {
                    uint8_t pr = ((t1 >> 3) == promo_r) ? 5 : 0;
                    Board b = *this; if (b.try_move({(uint8_t)f, (uint8_t)t1, pr})) return true;
                    int start_r = stm ? 6 : 1;
                    int t2 = f + 2 * dir;
                    if ((f >> 3) == start_r && !sq[t2]) {
                        Board b2 = *this; if (b2.try_move({(uint8_t)f, (uint8_t)t2, 0})) return true;
                    }
                }
                U caps = T.att[p][f];
                while (caps) {
                    int tc = pop_lsb(caps);
                    if ((sq[tc] && pcol(sq[tc]) != stm) || tc == ep) {
                        uint8_t pr = ((tc >> 3) == promo_r) ? 5 : 0;
                        Board b = *this; if (b.try_move({(uint8_t)f, (uint8_t)tc, pr})) return true;
                    }
                }
            } else {
                U dests = T.att[p][f] & ~occ_c[stm];
                while (dests) {
                    int t = pop_lsb(dests);
                    if (T.lineTo[f][t] & occ_all) continue;
                    Board b = *this; if (b.try_move({(uint8_t)f, (uint8_t)t, 0}, false)) return true;
                }
            }
        }
        return false;
    }

    bool is_checkmate() const {
        return in_check(stm) && !has_any_legal_move();
    }
};

// Verify a full move list from an initial board (including loop removal check / quiet clock < 150 / mate check).
// Also checks exact final placement matching target (wk, bk, wp_mask, bp_mask).
// Zero-heap reversible-window repetition tracker!
// By FIDE rules, no position can repeat across an irreversible move (pawn move, capture, or castling-rights loss).
// Resetting on halfmove == 0 keeps the window strictly <= 150 entries with 100% exact FIDE repetition counting!
struct SmallSeen {
    U keys[160];
    int len = 0;
    inline void clear() { len = 0; }
    inline int count(U k) const {
        int c = 0;
        for (int i = 0; i < len; i++) if (keys[i] == k) c++;
        return c;
    }
    inline int add(U k) {
        if (len < 160) keys[len++] = k;
        return count(k);
    }
};

struct VerifyResult {
    bool ok = false;
    int max_quiet = 0;
    int plies = 0;
    const char *err = nullptr;
};

static VerifyResult verify_continuation(
    const Board &start_board,
    const Move *moves, int n_moves,
    int target_wk, int target_bk, U target_wp, U target_bp,
    bool forbid_castle = true
) {
    VerifyResult res;
    Board b = start_board;
    if (forbid_castle && b.cr != 0) { res.err = "start has castling rights"; return res; }
    SmallSeen seen;
    seen.clear();
    seen.add(b.key());
    res.max_quiet = b.halfmove;

    for (int i = 0; i < n_moves; i++) {
        int prev_cr = b.cr;
        if (!b.try_move(moves[i], !forbid_castle)) {
            res.err = "illegal move";
            return res;
        }
        if (b.halfmove == 0 || b.cr != prev_cr) seen.clear();
        if (b.halfmove > res.max_quiet) res.max_quiet = b.halfmove;
        bool last = (i + 1 == n_moves);
        if (!last) {
            if (b.halfmove >= 150) { res.err = "75-move draw"; return res; }
            if (seen.add(b.key()) >= 5) { res.err = "5-fold rep"; return res; }
        } else {
            if (b.halfmove > 150) { res.err = "clock > 150 at mate"; return res; }
        }
    }
    if (!b.is_checkmate() || b.stm != 1) {
        res.err = "final position is not White checkmate";
        return res;
    }
    if (b.king_sq[0] != target_wk || b.king_sq[1] != target_bk) {
        res.err = "king square mismatch"; return res;
    }
    U got_wp = 0, got_bp = 0;
    for (int s = 0; s < 64; s++) {
        uint8_t p = b.sq[s];
        if (!p) continue;
        if (p == WP) got_wp |= bit(s);
        else if (p == BP) got_bp |= bit(s);
        else if (p != WK && p != BK) { res.err = "extra non-pawn piece left"; return res; }
    }
    if (got_wp != target_wp || got_bp != target_bp) {
        res.err = "pawn placement mismatch"; return res;
    }
    res.ok = true;
    res.plies = n_moves;
    return res;
}

static VerifyResult verify_continuation(
    const Board &start_board,
    const vector<Move> &moves,
    int target_wk, int target_bk, U target_wp, U target_bp,
    bool forbid_castle = true
) {
    return verify_continuation(start_board, moves.data(), (int)moves.size(), target_wk, target_bk, target_wp, target_bp, forbid_castle);
}

} // namespace ce
