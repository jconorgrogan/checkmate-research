// Fast, 100%-self-verifying C++20 + OpenMP constructive proof-game solver for Six-Pawn 6v0 checkmates!
// Every counted board is certified by an explicit legal FIDE game replayed from the literal standard
// White-first starting array (starting with a 2-square White pawn push so both White-winning and
// Black-winning orientations are simultaneously proved via the Black-first Ng8-f6/Nf6-g8 swap).
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using u64 = uint64_t;
using u16 = uint16_t;

// Piece encoding: 0=empty; 1..6 = WP,WN,WB,WR,WQ,WK; 7..12 = BP,BN,BB,BR,BQ,BK
enum Piece : uint8_t {
    EMPTY=0, WP=1, WN=2, WB=3, WR=4, WQ=5, WK=6,
    BP=7, BN=8, BB=9, BR=10, BQ=11, BK=12
};

static inline bool is_white(uint8_t p) { return p >= 1 && p <= 6; }
static inline bool is_black(uint8_t p) { return p >= 7 && p <= 12; }
static inline bool color_of(uint8_t p) { return p <= 6; } // true=white
static inline int ptype(uint8_t p) { return p == 0 ? 0 : (p <= 6 ? p : p - 6); } // 1..6
static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }
static inline int make_sq(int f, int r) { return (r << 3) | f; }
static inline u64 bit(int s) { return 1ULL << s; }
static inline int sq_color(int s) { return (file_of(s) + rank_of(s)) & 1; }

static u64 KING_ATT[64], KNIGHT_ATT[64], WPAWN_ATT[64], BPAWN_ATT[64];

void init_tables() {
    for (int s = 0; s < 64; s++) {
        int f = file_of(s), r = rank_of(s);
        u64 ka = 0, na = 0, wpa = 0, bpa = 0;
        for (int df = -1; df <= 1; df++)
            for (int dr = -1; dr <= 1; dr++)
                if ((df || dr) && f + df >= 0 && f + df < 8 && r + dr >= 0 && r + dr < 8)
                    ka |= bit(make_sq(f + df, r + dr));
        KING_ATT[s] = ka;
        const int kn[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
        for (auto &d : kn)
            if (f + d[0] >= 0 && f + d[0] < 8 && r + d[1] >= 0 && r + d[1] < 8)
                na |= bit(make_sq(f + d[0], r + d[1]));
        KNIGHT_ATT[s] = na;
        if (r + 1 < 8) {
            if (f > 0) wpa |= bit(make_sq(f - 1, r + 1));
            if (f < 7) wpa |= bit(make_sq(f + 1, r + 1));
        }
        if (r - 1 >= 0) {
            if (f > 0) bpa |= bit(make_sq(f - 1, r - 1));
            if (f < 7) bpa |= bit(make_sq(f + 1, r - 1));
        }
        WPAWN_ATT[s] = wpa;
        BPAWN_ATT[s] = bpa;
    }
}

struct Move {
    uint8_t from, to, promo; // promo: 0 or 2..5 (N,B,R,Q)
    bool operator==(const Move &o) const { return from == o.from && to == o.to && promo == o.promo; }
};

string move_to_uci(Move m) {
    string s;
    s += char('a' + file_of(m.from));
    s += char('1' + rank_of(m.from));
    s += char('a' + file_of(m.to));
    s += char('1' + rank_of(m.to));
    if (m.promo) {
        const char *pc = "  nbrq";
        s += pc[m.promo];
    }
    return s;
}

Move uci_to_move(const string &u) {
    int f1 = u[0] - 'a', r1 = u[1] - '1', f2 = u[2] - 'a', r2 = u[3] - '1';
    uint8_t pr = 0;
    if (u.size() >= 5) {
        char c = tolower(u[4]);
        if (c == 'n') pr = 2;
        else if (c == 'b') pr = 3;
        else if (c == 'r') pr = 4;
        else if (c == 'q') pr = 5;
    }
    return {(uint8_t)make_sq(f1, r1), (uint8_t)make_sq(f2, r2), pr};
}

struct Board {
    uint8_t sq[64];
    bool wtm; // white to move
    uint8_t castling; // 1=WK, 2=WQ, 4=BK, 8=BQ
    int8_t ep_sq; // -1 or 0..63
    int halfmove;
    uint8_t wk, bk;

    void set_start() {
        memset(sq, 0, sizeof(sq));
        const uint8_t back[8] = {WR, WN, WB, WQ, WK, WB, WN, WR};
        for (int f = 0; f < 8; f++) {
            sq[make_sq(f, 0)] = back[f];
            sq[make_sq(f, 1)] = WP;
            sq[make_sq(f, 6)] = BP;
            sq[make_sq(f, 7)] = back[f] + 6;
        }
        wtm = true;
        castling = 15;
        ep_sq = -1;
        halfmove = 0;
        wk = make_sq(4, 0);
        bk = make_sq(4, 7);
    }

    u64 occupied() const {
        u64 o = 0;
        for (int s = 0; s < 64; s++) if (sq[s]) o |= bit(s);
        return o;
    }

    u64 wp_mask() const {
        u64 m = 0;
        for (int s = 0; s < 64; s++) if (sq[s] == WP) m |= bit(s);
        return m;
    }

    bool attacked_by(int s, bool by_w) const {
        int ek = by_w ? wk : bk;
        if (KING_ATT[s] & bit(ek)) return true;
        // Pawns
        u64 pa = by_w ? BPAWN_ATT[s] : WPAWN_ATT[s];
        uint8_t pawn_p = by_w ? WP : BP;
        while (pa) { int q = __builtin_ctzll(pa); pa &= pa - 1; if (sq[q] == pawn_p) return true; }
        // Knights
        u64 na = KNIGHT_ATT[s];
        uint8_t kn_p = by_w ? WN : BN;
        while (na) { int q = __builtin_ctzll(na); na &= na - 1; if (sq[q] == kn_p) return true; }
        // Sliders
        int f = file_of(s), r = rank_of(s);
        uint8_t b_p = by_w ? WB : BB, r_p = by_w ? WR : BR, q_p = by_w ? WQ : BQ;
        const int dd[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
        for (auto &d : dd) {
            for (int ff = f + d[0], rr = r + d[1]; ff >= 0 && ff < 8 && rr >= 0 && rr < 8; ff += d[0], rr += d[1]) {
                uint8_t p = sq[make_sq(ff, rr)];
                if (p) { if (p == b_p || p == q_p) return true; break; }
            }
        }
        const int do_[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        for (auto &d : do_) {
            for (int ff = f + d[0], rr = r + d[1]; ff >= 0 && ff < 8 && rr >= 0 && rr < 8; ff += d[0], rr += d[1]) {
                uint8_t p = sq[make_sq(ff, rr)];
                if (p) { if (p == r_p || p == q_p) return true; break; }
            }
        }
        return false;
    }

    bool in_check(bool side_w) const {
        return attacked_by(side_w ? wk : bk, !side_w);
    }

    bool in_check() const { return in_check(wtm); }

    bool apply_move(Move m) {
        if (m.from == m.to) return false;
        uint8_t p = sq[m.from];
        if (!p || color_of(p) != wtm) return false;
        uint8_t cap = sq[m.to];
        if (cap && (color_of(cap) == wtm || ptype(cap) == 6)) return false;
        int pt = ptype(p);
        int f1 = file_of(m.from), r1 = rank_of(m.from), f2 = file_of(m.to), r2 = rank_of(m.to);
        bool is_ep = (pt == 1 && m.to == ep_sq && cap == 0);
        bool is_castle = (pt == 6 && r1 == r2 && f1 == 4 && ((wtm && r1 == 0) || (!wtm && r1 == 7)) && (f2 == 6 || f2 == 2));
        // Basic geometry check
        if (pt == 1) {
            int dir = wtm ? 1 : -1;
            if (f1 == f2) {
                if (cap != 0) return false;
                if (r2 == r1 + dir) {}
                else if (r2 == r1 + 2 * dir && r1 == (wtm ? 1 : 6) && sq[make_sq(f1, r1 + dir)] == 0) {}
                else return false;
            } else if (abs(f2 - f1) == 1 && r2 == r1 + dir) {
                if (cap == 0 && !is_ep) return false;
            } else return false;
            if ((r2 == 7 || r2 == 0) ? (m.promo < 2 || m.promo > 5) : (m.promo != 0)) return false;
        } else {
            if (m.promo != 0) return false;
            if (pt == 2) { if (!(KNIGHT_ATT[m.from] & bit(m.to))) return false; }
            else if (pt == 6) {
                if (is_castle) {
                    if (in_check(wtm)) return false;
                    int mid = make_sq((f1 + f2) / 2, r1);
                    if (sq[mid] || sq[m.to]) return false;
                    if (attacked_by(mid, !wtm) || attacked_by(m.to, !wtm)) return false;
                    if (wtm && f2 == 6 && !(castling & 1)) return false;
                    if (wtm && f2 == 2 && (!(castling & 2) || sq[make_sq(1,0)])) return false;
                    if (!wtm && f2 == 6 && !(castling & 4)) return false;
                    if (!wtm && f2 == 2 && (!(castling & 8) || sq[make_sq(1,7)])) return false;
                } else if (!(KING_ATT[m.from] & bit(m.to))) return false;
            } else {
                int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
                int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
                bool diag = (abs(f2 - f1) == abs(r2 - r1));
                bool orth = (f1 == f2 || r1 == r2);
                if (pt == 3 && !diag) return false;
                if (pt == 4 && !orth) return false;
                if (pt == 5 && !diag && !orth) return false;
                for (int ff = f1 + df, rr = r1 + dr; ff != f2 || rr != r2; ff += df, rr += dr)
                    if (sq[make_sq(ff, rr)]) return false;
            }
        }
        // Execute move
        sq[m.from] = 0;
        if (is_ep) sq[make_sq(f2, r1)] = 0;
        if (is_castle) {
            if (f2 == 6) { sq[make_sq(5, r1)] = sq[make_sq(7, r1)]; sq[make_sq(7, r1)] = 0; }
            else { sq[make_sq(3, r1)] = sq[make_sq(0, r1)]; sq[make_sq(0, r1)] = 0; }
        }
        sq[m.to] = m.promo ? (wtm ? m.promo : m.promo + 6) : p;
        if (pt == 6) { if (wtm) wk = m.to; else bk = m.to; }
        // Check own king safety!
        if (in_check(wtm)) return false;
        // Update castling rights
        if (m.from == make_sq(4,0) || m.to == make_sq(4,0)) castling &= ~3;
        if (m.from == make_sq(7,0) || m.to == make_sq(7,0)) castling &= ~1;
        if (m.from == make_sq(0,0) || m.to == make_sq(0,0)) castling &= ~2;
        if (m.from == make_sq(4,7) || m.to == make_sq(4,7)) castling &= ~12;
        if (m.from == make_sq(7,7) || m.to == make_sq(7,7)) castling &= ~4;
        if (m.from == make_sq(0,7) || m.to == make_sq(0,7)) castling &= ~8;
        ep_sq = (pt == 1 && abs(r2 - r1) == 2) ? make_sq(f1, (r1 + r2) / 2) : -1;
        halfmove = (pt == 1 || cap != 0 || is_ep) ? 0 : halfmove + 1;
        wtm = !wtm;
        return true;
    }

    bool is_legal(Move m) const {
        Board tmp = *this;
        return tmp.apply_move(m);
    }

    vector<Move> legal_moves() const {
        vector<Move> res;
        res.reserve(40);
        for (int s = 0; s < 64; s++) {
            uint8_t p = sq[s];
            if (!p || color_of(p) != wtm) continue;
            int pt = ptype(p), f = file_of(s), r = rank_of(s);
            auto try_add = [&](int to, uint8_t pr = 0) {
                Move m{(uint8_t)s, (uint8_t)to, pr};
                if (is_legal(m)) res.push_back(m);
            };
            if (pt == 1) {
                int dir = wtm ? 1 : -1, nr = r + dir;
                if (nr >= 0 && nr < 8) {
                    int fwd = make_sq(f, nr);
                    if (!sq[fwd]) {
                        if (nr == 0 || nr == 7) { for (uint8_t pr = 2; pr <= 5; pr++) try_add(fwd, pr); }
                        else {
                            try_add(fwd);
                            if (r == (wtm ? 1 : 6) && !sq[make_sq(f, r + 2 * dir)]) try_add(make_sq(f, r + 2 * dir));
                        }
                    }
                    for (int df : {-1, 1}) {
                        int nf = f + df; if (nf < 0 || nf >= 8) continue;
                        int capsq = make_sq(nf, nr);
                        if ((sq[capsq] && color_of(sq[capsq]) != wtm) || capsq == ep_sq) {
                            if (nr == 0 || nr == 7) { for (uint8_t pr = 2; pr <= 5; pr++) try_add(capsq, pr); }
                            else try_add(capsq);
                        }
                    }
                }
            } else if (pt == 2) {
                u64 a = KNIGHT_ATT[s];
                while (a) { int to = __builtin_ctzll(a); a &= a - 1; if (!sq[to] || color_of(sq[to]) != wtm) try_add(to); }
            } else if (pt == 6) {
                u64 a = KING_ATT[s];
                while (a) { int to = __builtin_ctzll(a); a &= a - 1; if (!sq[to] || color_of(sq[to]) != wtm) try_add(to); }
                if (wtm && s == 4) { if (castling & 1) try_add(6); if (castling & 2) try_add(2); }
                if (!wtm && s == 60) { if (castling & 4) try_add(62); if (castling & 8) try_add(58); }
            } else {
                const int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
                int d0 = (pt == 3) ? 4 : 0, d1 = (pt == 4) ? 4 : 8;
                for (int d = d0; d < d1; d++) {
                    for (int ff = f + dirs[d][0], rr = r + dirs[d][1]; ff >= 0 && ff < 8 && rr >= 0 && rr < 8; ff += dirs[d][0], rr += dirs[d][1]) {
                        int to = make_sq(ff, rr);
                        if (!sq[to]) try_add(to);
                        else { if (color_of(sq[to]) != wtm) try_add(to); break; }
                    }
                }
            }
        }
        return res;
    }

    bool has_any_legal_move() const {
        for (int s = 0; s < 64; s++) {
            uint8_t p = sq[s];
            if (!p || color_of(p) != wtm) continue;
            int pt = ptype(p), f = file_of(s), r = rank_of(s);
            auto ok = [&](int to, uint8_t pr = 0) { return is_legal({(uint8_t)s, (uint8_t)to, pr}); };
            if (pt == 1) {
                int dir = wtm ? 1 : -1, nr = r + dir;
                if (nr >= 0 && nr < 8) {
                    int fwd = make_sq(f, nr);
                    if (!sq[fwd]) {
                        if (nr == 0 || nr == 7) { if (ok(fwd, 5)) return true; }
                        else { if (ok(fwd)) return true; }
                    }
                    for (int df : {-1, 1}) {
                        int nf = f + df; if (nf < 0 || nf >= 8) continue;
                        int capsq = make_sq(nf, nr);
                        if ((sq[capsq] && color_of(sq[capsq]) != wtm) || capsq == ep_sq) {
                            if (nr == 0 || nr == 7) { if (ok(capsq, 5)) return true; }
                            else { if (ok(capsq)) return true; }
                        }
                    }
                }
            } else if (pt == 2) {
                u64 a = KNIGHT_ATT[s];
                while (a) { int to = __builtin_ctzll(a); a &= a - 1; if ((!sq[to] || color_of(sq[to]) != wtm) && ok(to)) return true; }
            } else if (pt == 6) {
                u64 a = KING_ATT[s];
                while (a) { int to = __builtin_ctzll(a); a &= a - 1; if ((!sq[to] || color_of(sq[to]) != wtm) && ok(to)) return true; }
            } else {
                const int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
                int d0 = (pt == 3) ? 4 : 0, d1 = (pt == 4) ? 4 : 8;
                for (int d = d0; d < d1; d++) {
                    for (int ff = f + dirs[d][0], rr = r + dirs[d][1]; ff >= 0 && ff < 8 && rr >= 0 && rr < 8; ff += dirs[d][0], rr += dirs[d][1]) {
                        int to = make_sq(ff, rr);
                        if (!sq[to]) { if (ok(to)) return true; }
                        else { if (color_of(sq[to]) != wtm && ok(to)) return true; break; }
                    }
                }
            }
        }
        return false;
    }
    bool is_checkmate() const { return in_check() && !has_any_legal_move(); }
    bool is_stalemate() const { return !in_check() && !has_any_legal_move(); }

    // Fast 64-bit state hash (placement + wtm + castling + effective ep)
    u64 fast_hash() const {
        u64 h = 14695981039346656037ULL;
        for (int i = 0; i < 64; i++) { h ^= sq[i]; h *= 1099511628211ULL; }
        h ^= (wtm ? 1ULL : 0ULL) | ((u64)castling << 1); h *= 1099511628211ULL;
        int8_t eff_ep = -1;
        if (ep_sq >= 0) {
            int f = file_of(ep_sq), r = rank_of(ep_sq);
            int pr = wtm ? r - 1 : r + 1;
            uint8_t myp = wtm ? WP : BP;
            for (int df : {-1, 1}) {
                int nf = f + df;
                if (nf >= 0 && nf < 8 && sq[make_sq(nf, pr)] == myp && is_legal({(uint8_t)make_sq(nf, pr), (uint8_t)ep_sq, 0}))
                    eff_ep = ep_sq;
            }
        }
        h ^= (u64)(uint8_t)eff_ep; h *= 1099511628211ULL;
        return h;
    }

    // Canonical state hash for loop deletion (placement + wtm + castling + effective ep)
    string state_key() const {
        string k(67, '\0');
        memcpy(&k[0], sq, 64);
        k[64] = wtm ? 1 : 0;
        k[65] = castling;
        // Effective ep: only if an ep capture is actually legal!
        int8_t eff_ep = -1;
        if (ep_sq >= 0) {
            int f = file_of(ep_sq), r = rank_of(ep_sq);
            int pr = wtm ? r - 1 : r + 1;
            uint8_t myp = wtm ? WP : BP;
            for (int df : {-1, 1}) {
                int nf = f + df;
                if (nf >= 0 && nf < 8 && sq[make_sq(nf, pr)] == myp && is_legal({(uint8_t)make_sq(nf, pr), (uint8_t)ep_sq, 0}))
                    eff_ep = ep_sq;
            }
        }
        k[66] = (char)eff_ep;
        return k;
    }
};

// Fast 5-ns greedy check for injective White home-file assignment
static inline bool white_origins_ok(u64 wp) {
    uint8_t iv_hi[8], iv_lo[8];
    int n = 0;
    u64 tmp = wp;
    while (tmp) {
        int s = __builtin_ctzll(tmp); tmp &= tmp - 1;
        int f = file_of(s), d = rank_of(s) - 1;
        iv_lo[n] = (uint8_t)max(0, f - d);
        iv_hi[n] = (uint8_t)min(7, f + d);
        n++;
    }
    for (int i = 1; i < n; i++) {
        uint8_t h = iv_hi[i], l = iv_lo[i];
        int j = i - 1;
        while (j >= 0 && (iv_hi[j] > h || (iv_hi[j] == h && iv_lo[j] > l))) {
            iv_hi[j + 1] = iv_hi[j]; iv_lo[j + 1] = iv_lo[j]; j--;
        }
        iv_hi[j + 1] = h; iv_lo[j + 1] = l;
    }
    int used = 0;
    for (int i = 0; i < n; i++) {
        bool ok = false;
        for (int f = iv_lo[i]; f <= iv_hi[i]; f++) {
            if (!(used & (1 << f))) { used |= (1 << f); ok = true; break; }
        }
        if (!ok) return false;
    }
    return true;
}

// Fast zero-alloc segment verifier & loop-stripper starting from an ALREADY-VERIFIED Board `start_b`!
// Checks: every move legal, halfmove < 150 (or <= 150 on final checkmate), ZERO repetitions within any
// quiet segment (which guarantees ZERO repetitions globally whenever start_b ended in a capture or pawn move!).
bool verify_segment_fast(
    const Board &start_b, const vector<Move> &seg,
    bool expect_mate, int target_wk, int target_bk, u64 target_wp,
    Board *out_end = nullptr
) {
    // Strip quiet-segment loops in-place using a tiny stack buffer (max 256 since last zeroing move)
    Board b = start_b;
    u64 qhashes[512];
    Board qboards[512];
    int qn = 0;
    qhashes[0] = b.fast_hash();
    qboards[0] = b;
    qn = 1;

    for (size_t i = 0; i < seg.size(); i++) {
        Board nb = b;
        bool is_z = (ptype(b.sq[seg[i].from]) == 1 || b.sq[seg[i].to] != 0 || (ptype(b.sq[seg[i].from]) == 6 && abs(file_of(seg[i].to) - file_of(seg[i].from)) == 2));
        if (!nb.apply_move(seg[i])) return false;
        if (is_z || nb.castling != b.castling) {
            if (nb.halfmove > 150) return false;
            qn = 1;
            qhashes[0] = nb.fast_hash();
            qboards[0] = nb;
            b = nb;
        } else {
            u64 h = nb.fast_hash();
            int dup = -1;
            for (int j = 0; j < qn; j++) {
                if (qhashes[j] == h && memcmp(qboards[j].sq, nb.sq, 64) == 0 && qboards[j].wtm == nb.wtm && qboards[j].castling == nb.castling) {
                    dup = j; break;
                }
            }
            if (dup >= 0) {
                qn = dup + 1;
                b = qboards[dup];
            } else {
                if (qn >= 510) return false;
                if (expect_mate && i + 1 == seg.size()) {
                    if (nb.halfmove > 150) return false;
                } else {
                    if (nb.halfmove >= 150) return false;
                }
                qhashes[qn] = h;
                qboards[qn] = nb;
                qn++;
                b = nb;
            }
        }
    }
    if (expect_mate) {
        if (!b.is_checkmate() || b.wtm != false) return false;
        if (b.wk != target_wk || b.bk != target_bk) return false;
        if (b.wp_mask() != target_wp) return false;
        if (__builtin_popcountll(b.occupied()) != 8) return false;
    } else {
        if (b.halfmove != 0 || __builtin_popcountll(b.occupied()) != 9) return false;
    }
    if (out_end) *out_end = b;
    return true;
}

// Verify prefix (opening + sc_log) ONCE per wp_pre group from literal standard start, stripping loops!
bool verify_prefix(const vector<Move> &opening, const vector<Move> &sc_log, Board &out_b9, vector<Move> *out_clean = nullptr) {
    vector<Move> full;
    full.reserve(opening.size() + sc_log.size());
    full.insert(full.end(), opening.begin(), opening.end());
    full.insert(full.end(), sc_log.begin(), sc_log.end());

    Board b; b.set_start();
    vector<Move> clean;
    vector<Board> hist;
    unordered_map<string, size_t> seen;
    seen.reserve(full.size() * 2);
    hist.push_back(b);
    seen[b.state_key()] = 0;

    for (const auto &m : full) {
        Board nb = b;
        if (!nb.apply_move(m)) return false;
        string k = nb.state_key();
        auto it = seen.find(k);
        if (it != seen.end()) {
            size_t pos = it->second;
            for (size_t j = pos + 1; j < hist.size(); j++) seen.erase(hist[j].state_key());
            hist.resize(pos + 1);
            clean.resize(pos);
            b = hist.back();
        } else {
            clean.push_back(m);
            hist.push_back(nb);
            seen[k] = hist.size() - 1;
            b = nb;
        }
    }
    // Second independent replay checking every FIDE rule on `clean`!
    Board v; v.set_start();
    unordered_set<string> uniq;
    uniq.reserve(clean.size() * 2);
    uniq.insert(v.state_key());
    for (const auto &m : clean) {
        if (v.halfmove >= 150) return false;
        if (!v.apply_move(m)) return false;
        if (v.halfmove >= 150) return false;
        if (!uniq.insert(v.state_key()).second) return false;
    }
    if (v.halfmove != 0 || __builtin_popcountll(v.occupied()) != 9) return false;
    out_b9 = v;
    if (out_clean) *out_clean = std::move(clean);
    return true;
}

// Verify tail starting from verified 9-man board `b9` (halfmove == 0, >=10-man earlier positions can never repeat!)
bool verify_tail(
    const Board &b9, const vector<Move> &tail,
    int target_wk, int target_bk, u64 target_wp,
    vector<Move> *out_clean_tail = nullptr
) {
    // Strip loops in tail
    Board b = b9;
    vector<Move> clean;
    vector<Board> hist;
    unordered_map<string, size_t> seen;
    seen.reserve(tail.size() * 2 + 8);
    hist.push_back(b);
    seen[b.state_key()] = 0;
    for (const auto &m : tail) {
        Board nb = b;
        if (!nb.apply_move(m)) return false;
        string k = nb.state_key();
        auto it = seen.find(k);
        if (it != seen.end()) {
            size_t pos = it->second;
            for (size_t j = pos + 1; j < hist.size(); j++) seen.erase(hist[j].state_key());
            hist.resize(pos + 1);
            clean.resize(pos);
            b = hist.back();
        } else {
            clean.push_back(m);
            hist.push_back(nb);
            seen[k] = hist.size() - 1;
            b = nb;
        }
    }
    // Second independent replay on `clean`
    Board v = b9;
    unordered_set<string> uniq;
    uniq.reserve(clean.size() * 2 + 8);
    uniq.insert(v.state_key());
    for (size_t i = 0; i < clean.size(); i++) {
        if (v.halfmove >= 150) return false;
        if (!v.apply_move(clean[i])) return false;
        if (i + 1 < clean.size()) {
            if (v.halfmove >= 150) return false;
            if (!uniq.insert(v.state_key()).second) return false;
        } else {
            if (v.halfmove > 150) return false;
        }
    }
    if (!v.is_checkmate() || v.wtm != false) return false;
    if (v.wk != target_wk || v.bk != target_bk) return false;
    if (v.wp_mask() != target_wp) return false;
    if (__builtin_popcountll(v.occupied()) != 8) return false;
    if (out_clean_tail) *out_clean_tail = std::move(clean);
    return true;
}

// Strip any repeated-position loops and strictly verify full game from literal start!
bool verify_and_compress_game(
    const vector<Move> &opening,
    const vector<Move> &suffix,
    int target_wk, int target_bk, u64 target_wp,
    vector<Move> *out_clean = nullptr
) {
    vector<Move> full;
    full.reserve(opening.size() + suffix.size());
    full.insert(full.end(), opening.begin(), opening.end());
    full.insert(full.end(), suffix.begin(), suffix.end());

    // Replay & strip loops cleanly
    Board b; b.set_start();
    vector<Move> clean;
    vector<Board> hist;
    unordered_map<string, size_t> seen;
    hist.push_back(b);
    seen[b.state_key()] = 0;

    for (size_t i = 0; i < full.size(); i++) {
        Board nb = b;
        if (!nb.apply_move(full[i])) return false;
        string k = nb.state_key();
        auto it = seen.find(k);
        if (it != seen.end()) {
            // Delete loop back to it->second!
            size_t pos = it->second;
            for (size_t j = pos + 1; j < hist.size(); j++) seen.erase(hist[j].state_key());
            hist.resize(pos + 1);
            clean.resize(pos);
            b = hist.back();
        } else {
            clean.push_back(full[i]);
            hist.push_back(nb);
            seen[k] = hist.size() - 1;
            b = nb;
        }
    }

    // Independent second replay from scratch on `clean` checking EVERY FIDE rule!
    Board v; v.set_start();
    unordered_set<string> uniq;
    uniq.insert(v.state_key());
    for (size_t i = 0; i < clean.size(); i++) {
        if (v.halfmove >= 150) return false;
        if (!v.apply_move(clean[i])) return false;
        if (i + 1 < clean.size()) {
            if (v.halfmove >= 150) return false;
            if (!uniq.insert(v.state_key()).second) return false;
        } else {
            if (v.halfmove > 150) return false;
        }
    }
    if (!v.is_checkmate() || v.wtm != false) return false;
    if (v.wk != target_wk || v.bk != target_bk) return false;
    if (v.wp_mask() != target_wp) return false;
    if (__builtin_popcountll(v.occupied()) != 8) return false;
    if (out_clean) *out_clean = move(clean);
    return true;
}

// Helper: assign 6 target squares in wp_pre to 6 distinct home files minimizing captures
struct PawnPlan {
    int cap_sum;
    int u1, u2; // 2 unused files (0 <= u1 < u2 < 8)
    int home_of[6];
    int target_sq[6];
};

bool compute_pawn_plan(u64 wp_pre, PawnPlan &plan) {
    int sqs[6], n = 0;
    u64 t = wp_pre;
    while (t) { sqs[n++] = __builtin_ctzll(t); t &= t - 1; }
    if (n != 6) return false;
    // DP with parent pointers
    int dp[7][256];
    int par_f[7][256];
    for (int i = 0; i <= 6; i++) fill(dp[i], dp[i] + 256, 99);
    dp[0][0] = 0;
    for (int i = 0; i < 6; i++) {
        int f = file_of(sqs[i]), d = rank_of(sqs[i]) - 1;
        int lo = max(0, f - d), hi = min(7, f + d);
        for (int m = 0; m < 256; m++) {
            if (dp[i][m] >= 99) continue;
            for (int hf = lo; hf <= hi; hf++) {
                if (!(m & (1 << hf))) {
                    int nm = m | (1 << hf);
                    int c = dp[i][m] + abs(f - hf);
                    if (c < dp[i + 1][nm]) {
                        dp[i + 1][nm] = c;
                        par_f[i + 1][nm] = hf;
                    }
                }
            }
        }
    }
    int best_m = -1, best_c = 99;
    for (int m = 0; m < 256; m++) {
        if (dp[6][m] < best_c) { best_c = dp[6][m]; best_m = m; }
    }
    if (best_c > 14 || best_m < 0) return false;
    plan.cap_sum = best_c;
    int cur_m = best_m;
    for (int i = 5; i >= 0; i--) {
        plan.target_sq[i] = sqs[i];
        plan.home_of[i] = par_f[i + 1][cur_m];
        cur_m ^= (1 << plan.home_of[i]);
    }
    int unused[2], nu = 0;
    for (int f = 0; f < 8; f++) if (!(best_m & (1 << f))) unused[nu++] = f;
    plan.u1 = unused[0];
    plan.u2 = unused[1];
    return true;
}

// Build a collision-free step-by-step pawn move list from home ranks to target_sq[0..5]
struct PawnStep { uint8_t from, to; bool is_cap; };

bool build_pawn_steps(const PawnPlan &plan, vector<PawnStep> &steps) {
    steps.clear();
    int cur[6], tgt[6];
    for (int i = 0; i < 6; i++) {
        cur[i] = make_sq(plan.home_of[i], 1);
        tgt[i] = plan.target_sq[i];
    }
    // Untangle crossings: if two pawns on the SAME file need to pass each other, swap their targets if still reachable!
    for (int iter = 0; iter < 60; iter++) {
        bool done = true;
        for (int i = 0; i < 6; i++) if (cur[i] != tgt[i]) done = false;
        if (done) return true;

        u64 occ = 0;
        for (int i = 0; i < 6; i++) occ |= bit(cur[i]);

        // Try swapping targets between any pair if one blocks the other?
        // Actually sort candidate moves by (target_rank DESC, cur_rank DESC) so higher pawns clear the way first!
        int best_i = -1, best_to = -1;
        bool best_cap = false;
        tuple<int,int,int> best_score = {-1, -1, -1};

        for (int i = 0; i < 6; i++) {
            if (cur[i] == tgt[i]) continue;
            int cf = file_of(cur[i]), cr = rank_of(cur[i]);
            int tf = file_of(tgt[i]), tr = rank_of(tgt[i]);
            int df = tf - cf, dr = tr - cr;
            if (dr < abs(df)) return false;

            // Candidate next steps for pawn i:
            int cands[3], nc = 0;
            bool ccap[3];
            if (df > 0) { cands[nc] = make_sq(cf + 1, cr + 1); ccap[nc++] = true; }
            if (df < 0) { cands[nc] = make_sq(cf - 1, cr + 1); ccap[nc++] = true; }
            if (dr > abs(df)) { cands[nc] = make_sq(cf, cr + 1); ccap[nc++] = false; }

            for (int k = 0; k < nc; k++) {
                int ns = cands[k];
                if (occ & bit(ns)) continue;
                // Prefer: (1) straight-ahead if it avoids trapping, or diagonal if forced, (2) highest target rank, (3) highest current rank
                int urgency = (dr == abs(df)) ? 2 : 1;
                auto sc = make_tuple(tr, cr, urgency + (ccap[k] ? 0 : 1));
                if (sc > best_score) {
                    best_score = sc; best_i = i; best_to = ns; best_cap = ccap[k];
                }
            }
        }
        if (best_i < 0) {
            // Try swapping targets between two pawns (e.g. both on same file!)
            bool swapped = false;
            for (int i = 0; i < 6 && !swapped; i++) {
                for (int j = i + 1; j < 6 && !swapped; j++) {
                    // Check if cur[i]->tgt[j] and cur[j]->tgt[i] are both valid without increasing total captures!
                    int d1 = rank_of(tgt[j]) - rank_of(cur[i]), f1 = abs(file_of(tgt[j]) - file_of(cur[i]));
                    int d2 = rank_of(tgt[i]) - rank_of(cur[j]), f2 = abs(file_of(tgt[i]) - file_of(cur[j]));
                    int old_c = abs(file_of(tgt[i]) - file_of(cur[i])) + abs(file_of(tgt[j]) - file_of(cur[j]));
                    if (d1 >= f1 && d2 >= f2 && f1 + f2 <= old_c) {
                        swap(tgt[i], tgt[j]);
                        swapped = true;
                    }
                }
            }
            if (!swapped) return false;
            continue;
        }
        steps.push_back({(uint8_t)cur[best_i], (uint8_t)best_to, best_cap});
        cur[best_i] = best_to;
    }
    return false;
}

// Fast arena execution engine (works on Board + move log)
struct ArenaRunner {
    Board b;
    vector<Move> log;
    mt19937 rng;

    ArenaRunner(const Board &init, uint32_t seed) : b(init), rng(seed) {}

    bool push(Move m) {
        if (!b.apply_move(m)) return false;
        log.push_back(m);
        return true;
    }

    // Make a fast, safe non-capturing, non-pawn dummy move for side to move (avoiding frozen squares)
    bool dummy_move(u64 frozen_from, u64 frozen_to = 0) {
        u64 eff_ff = frozen_from;
        if (b.in_check()) eff_ff &= ~bit(b.wtm ? b.wk : b.bk);
        // Collect candidate piece squares (only non-pawns of side to move!)
        int psqs[16], np = 0;
        for (int s = 0; s < 64; s++) {
            uint8_t p = b.sq[s];
            if (p && color_of(p) == b.wtm && ptype(p) != 1 && !(eff_ff & bit(s))) psqs[np++] = s;
        }
        if (np == 0) return false;
        int start_idx = (int)(rng() % np);
        Move fallback{0, 0, 0};
        bool has_fb = false;
        for (int k = 0; k < np; k++) {
            int s = psqs[(start_idx + k) % np];
            uint8_t p = b.sq[s];
            int pt = ptype(p), f = file_of(s), r = rank_of(s);
            u64 targets = 0;
            if (pt == 2) targets = KNIGHT_ATT[s];
            else if (pt == 6) targets = KING_ATT[s];
            else {
                const int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
                int d0 = (pt == 3) ? 4 : 0, d1 = (pt == 4) ? 4 : 8;
                for (int d = d0; d < d1; d++) {
                    for (int ff = f + dirs[d][0], rr = r + dirs[d][1]; ff >= 0 && ff < 8 && rr >= 0 && rr < 8; ff += dirs[d][0], rr += dirs[d][1]) {
                        int to = make_sq(ff, rr);
                        if (b.sq[to]) break;
                        targets |= bit(to);
                    }
                }
            }
            targets &= ~b.occupied() & ~frozen_to;
            if (p == WQ && r > 0) targets &= ~0xFFULL; // keep White Q off rank 1
            while (targets) {
                int to = __builtin_ctzll(targets); targets &= targets - 1;
                Move m{(uint8_t)s, (uint8_t)to, 0};
                Board nb = b;
                if (!nb.apply_move(m)) continue;
                if (!nb.in_check()) {
                    if (nb.has_any_legal_move()) return push(m);
                } else if (!has_fb && nb.has_any_legal_move()) {
                    fallback = m; has_fb = true;
                }
            }
        }
        if (has_fb) return push(fallback);
        return false;
    }

    // BFS shortest path for piece currently on `start_sq` to `target_sq` (empty intermediates, target_sq may be capture if allow_cap)
    bool route_piece(int start_sq, int target_sq, u64 frozen, bool allow_cap, int max_iters = 36) {
        uint8_t p0 = b.sq[start_sq];
        if (!p0) return false;
        bool side = color_of(p0);
        int pt = ptype(p0);
        int cur = start_sq;
        for (int it = 0; it < max_iters; it++) {
            if (pt == 6) cur = side ? b.wk : b.bk;
            if (cur == target_sq) return true;
            if (b.wtm == side) {
                if (b.sq[cur] != p0) return false;
                // Direct move legal?
                Move dm{(uint8_t)cur, (uint8_t)target_sq, 0};
                if ((allow_cap || b.sq[target_sq] == 0) && b.is_legal(dm)) {
                    Board nb = b; nb.apply_move(dm);
                    if (!nb.is_checkmate() && !nb.is_stalemate()) { push(dm); cur = target_sq; return true; }
                }
                // Single-piece BFS on empty squares
                u64 occ = b.occupied() & ~bit(cur) & ~bit(target_sq);
                int par[64]; fill(par, par + 64, -1);
                int q[64], qh = 0, qt = 0;
                q[qt++] = cur; par[cur] = cur;
                int opp_k = side ? b.bk : b.wk;
                bool found = false;
                while (qh < qt && !found) {
                    int s = q[qh++];
                    u64 att = 0;
                    if (pt == 2) att = KNIGHT_ATT[s];
                    else if (pt == 6) att = KING_ATT[s];
                    else {
                        int f = file_of(s), r = rank_of(s);
                        const int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
                        int d0 = (pt == 3) ? 4 : 0, d1 = (pt == 4) ? 4 : 8;
                        for (int d = d0; d < d1; d++) {
                            for (int ff = f + dirs[d][0], rr = r + dirs[d][1]; ff >= 0 && ff < 8 && rr >= 0 && rr < 8; ff += dirs[d][0], rr += dirs[d][1]) {
                                int ns = make_sq(ff, rr);
                                att |= bit(ns);
                                if (occ & bit(ns)) break;
                            }
                        }
                    }
                    while (att) {
                        int ns = __builtin_ctzll(att); att &= att - 1;
                        if (ns == target_sq) {
                            if (allow_cap || b.sq[target_sq] == 0) { par[ns] = s; found = true; break; }
                            continue;
                        }
                        if (par[ns] != -1 || (occ & bit(ns))) continue;
                        if (pt == 6 && (KING_ATT[opp_k] & bit(ns))) continue;
                        if (pt == 2 && (KNIGHT_ATT[opp_k] & bit(ns))) continue;
                        par[ns] = s; q[qt++] = ns;
                    }
                }
                bool stepped = false;
                if (found) {
                    int nxt = target_sq;
                    while (par[nxt] != cur) nxt = par[nxt];
                    Move m{(uint8_t)cur, (uint8_t)nxt, 0};
                    if (b.is_legal(m)) {
                        Board nb = b; nb.apply_move(m);
                        if (!nb.is_checkmate() && !nb.is_stalemate()) {
                            push(m); cur = nxt; stepped = true;
                        }
                    }
                }
                if (!stepped) {
                    if (!dummy_move(frozen | bit(cur), bit(target_sq))) {
                        // Try any safe move of cur
                        auto mvs = b.legal_moves();
                        bool ok = false;
                        for (auto m : mvs) {
                            if (m.from == cur && b.sq[m.to] == 0) {
                                Board nb = b; nb.apply_move(m);
                                if (!nb.is_checkmate() && !nb.is_stalemate()) { push(m); cur = m.to; ok = true; break; }
                            }
                        }
                        if (!ok) return false;
                    }
                }
            } else {
                if (!dummy_move(frozen | bit(cur) | bit(target_sq), bit(target_sq))) return false;
            }
        }
        return cur == target_sq;
    }

    // Vacate square `s` if occupied by a non-pawn piece
    bool vacate(int s, u64 frozen) {
        if (!b.sq[s]) return true;
        if (ptype(b.sq[s]) == 1) return false;
        // Find nearest empty square
        int best = -1, bd = 99;
        for (int t = 0; t < 64; t++) {
            if (b.sq[t] || (frozen & bit(t))) continue;
            int d = max(abs(file_of(t) - file_of(s)), abs(rank_of(t) - rank_of(s)));
            if (d < bd) { bd = d; best = t; }
        }
        if (best < 0) return false;
        return route_piece(s, best, frozen, false, 20);
    }

    // Sculpt the 6 White pawns into `wp_pre` AND liquidate down to 9 men: WK, BK, 1 Black Knight, wp_pre!
    // Optional `pre_bk_sq >= 0`: route BK to `pre_bk_sq` BEFORE pushing pawns so BK starts inside a target pocket/side!
    bool sculpt_and_liquidate_to_9men(const PawnPlan &plan, const vector<PawnStep> &steps, int &out_kn_sq, int pre_bk_sq = -1) {
        if (pre_bk_sq >= 0 && b.bk != pre_bk_sq) {
            if (b.sq[pre_bk_sq] != 0) vacate(pre_bk_sq, 0);
            route_piece(b.bk, pre_bk_sq, 0, false, 24);
        }
        u64 bk_pref_freeze = (pre_bk_sq >= 0) ? bit(b.bk) : 0ULL;
        // Choose ONE Black Knight to keep alive until the end (for Trick B!)
        int keep_n = -1;
        for (int s = 0; s < 64; s++) if (b.sq[s] == BN) { keep_n = s; break; }
        if (keep_n < 0) return false;

        // Track keep_n even if dummy_move moves it? Just keep keep_n in frozen during sacrifices, or locate any BN!
        auto find_keep_n = [&]() -> int {
            for (int s = 0; s < 64; s++) if (b.sq[s] == BN) return s;
            return -1;
        };

        // 1. Execute all pawn steps!
        for (auto &st : steps) {
            if (b.sq[st.from] != WP) return false;
            u64 bf = (pre_bk_sq >= 0 && b.bk == pre_bk_sq) ? bit(b.bk) : 0ULL;
            if (!st.is_cap) {
                if (b.sq[st.to] != 0) {
                    if (!vacate(st.to, bit(st.from) | bf)) return false;
                }
                for (int tries = 0; tries < 6; tries++) {
                    if (b.wtm && b.is_legal({st.from, st.to, 0})) {
                        Board nb = b; nb.apply_move({st.from, st.to, 0});
                        if (!nb.is_checkmate() && !nb.is_stalemate()) { push({st.from, st.to, 0}); break; }
                    }
                    if (!dummy_move(bit(st.from) | bf, bit(st.to))) return false;
                }
                if (b.sq[st.to] != WP) return false;
            } else {
                // Need a disposable Black piece on st.to!
                // Count Black knights so we NEVER sacrifice the last Black Knight!
                int bn_cnt = 0;
                for (int s = 0; s < 64; s++) if (b.sq[s] == BN) bn_cnt++;
                int tc = sq_color(st.to);
                int sac_sq = -1;
                // Priority: extra BN (if bn_cnt > 1), BR, BQ, matching-color BB, then same-file BP above st.to!
                for (int pass = 0; pass < 5 && sac_sq < 0; pass++) {
                    for (int s = 0; s < 64; s++) {
                        uint8_t p = b.sq[s];
                        if (pass == 0 && p == BN && bn_cnt > 1) { sac_sq = s; break; }
                        if (pass == 1 && p == BR) { sac_sq = s; break; }
                        if (pass == 2 && p == BQ) { sac_sq = s; break; }
                        if (pass == 3 && p == BB && sq_color(s) == tc) { sac_sq = s; break; }
                        if (pass == 4 && p == BP && file_of(s) == file_of(st.to) && rank_of(s) > rank_of(st.to)) { sac_sq = s; break; }
                    }
                }
                if (sac_sq < 0) return false;

                if (b.sq[st.to] != 0 && sac_sq != st.to) {
                    if (!vacate(st.to, bit(st.from) | bit(sac_sq))) return false;
                }
                if (b.sq[sac_sq] == BP) {
                    // Push Black pawn straight down to st.to!
                    int cur = sac_sq;
                    while (cur != st.to) {
                        int nxt = make_sq(file_of(cur), rank_of(cur) - 1);
                        if (b.sq[nxt] != 0 && !vacate(nxt, bit(st.from) | bit(cur))) return false;
                        for (int tries = 0; tries < 6; tries++) {
                            if (!b.wtm && b.is_legal({(uint8_t)cur, (uint8_t)nxt, 0})) {
                                push({(uint8_t)cur, (uint8_t)nxt, 0}); cur = nxt; break;
                            }
                            if (!dummy_move(bit(st.from), bit(nxt))) return false;
                        }
                        if (cur != nxt) return false;
                    }
                } else {
                    if (!route_piece(sac_sq, st.to, bit(st.from), false, 32)) return false;
                }
                // Now White captures st.from x st.to!
                for (int tries = 0; tries < 6; tries++) {
                    if (b.wtm && b.is_legal({st.from, st.to, 0})) {
                        Board nb = b; nb.apply_move({st.from, st.to, 0});
                        if (!nb.is_checkmate() && !nb.is_stalemate()) { push({st.from, st.to, 0}); break; }
                    }
                    if (!dummy_move(bit(st.from) | bit(st.to), bit(st.to))) return false;
                }
                if (b.sq[st.to] != WP) return false;
            }
        }

        // 2. Liquidate all remaining Black non-king pieces EXCEPT 1 Black Knight!
        while (true) {
            int bn_cnt = 0;
            for (int s = 0; s < 64; s++) if (b.sq[s] == BN) bn_cnt++;
            int target = -1;
            for (int s = 0; s < 64; s++) {
                uint8_t p = b.sq[s];
                if (!is_black(p) || p == BK) continue;
                if (p == BN && bn_cnt <= 1) continue;
                target = s; break;
            }
            if (target < 0) break;
            int qsq = -1;
            for (int s = 0; s < 64; s++) if (b.sq[s] == WQ) { qsq = s; break; }
            if (qsq < 0) return false;
            int kn = find_keep_n();
            if (!route_piece(qsq, target, bit(target) | (kn >= 0 ? bit(kn) : 0ULL), true, 32)) return false;
        }

        // 3. Sacrifice White's Queen to Black's Knight (or Black's King as fallback!)
        int qsq = -1;
        for (int s = 0; s < 64; s++) if (b.sq[s] == WQ) { qsq = s; break; }
        if (qsq < 0) return false;
        int kn = find_keep_n();
        if (kn < 0) return false;
        // Try up to 3 candidate sacrifice squares in KNIGHT_ATT[kn] (or hop kn once if all occupied!)
        u64 kn_att = KNIGHT_ATT[kn] & ~b.occupied();
        if (!kn_att) {
            // Hop kn to a more open square first!
            if (!dummy_move(bit(qsq), 0)) return false;
            kn = find_keep_n();
            if (kn < 0) return false;
            kn_att = KNIGHT_ATT[kn] & ~b.occupied();
        }
        int sac_dest = -1;
        while (kn_att) {
            int s = __builtin_ctzll(kn_att); kn_att &= kn_att - 1;
            if (!(KING_ATT[b.bk] & bit(s)) && !(KING_ATT[b.wk] & bit(s))) { sac_dest = s; break; }
        }
        if (sac_dest < 0) {
            u64 kn_att2 = KNIGHT_ATT[kn] & ~b.occupied();
            if (kn_att2) sac_dest = __builtin_ctzll(kn_att2);
        }
        if (sac_dest < 0) return false;
        if (!route_piece(qsq, sac_dest, bit(kn), false, 28)) return false;
        kn = find_keep_n();
        for (int tries = 0; tries < 6; tries++) {
            if (!b.wtm && kn >= 0 && b.is_legal({(uint8_t)kn, (uint8_t)sac_dest, 0})) {
                push({(uint8_t)kn, (uint8_t)sac_dest, 0});
                out_kn_sq = sac_dest;
                return __builtin_popcountll(b.occupied()) == 9 && b.sq[sac_dest] == BN;
            }
            if (!dummy_move(bit(kn) | bit(sac_dest), bit(sac_dest))) return false;
        }
        return false;
    }
};

// Given a 9-man board (WK, BK, 1 BN on kn0, 6 WP on wp_pre, White to move, clock 0),
// solve a specific Trick-B target (wk, bk, origc -> chk#) via 2-King BFS + Knight hop!
bool finish_trick_B(
    const Board &b9, int kn0,
    int twk, int tbk, int origc, int chk,
    vector<Move> &tail
) {
    tail.clear();
    u64 wp = b9.wp_mask();
    // CRITICAL INSIGHT: At (twk, tbk) in 6v0, tbk has ZERO safe neighbors once wk is on twk!
    // Therefore, WK MUST be the one to step onto twk LAST -> 2-King BFS MUST target goal_wtm == 0 (Black to move)!
    // For goal_wtm == 0 to match Knight-walk parity, we MUST have L_par == (sq_color(kn) ^ sq_color(chk)) == 1!
    // Since a Knight flips square color on every hop:
    //   - If sq_color(kn0) != sq_color(chk): use kn0 (0 hops) + 2-hop alternates if needed.
    //   - If sq_color(kn0) == sq_color(chk): hop kn0 ONCE to a 1-hop neighbor k1 (guaranteed opposite color!).
    struct Start9 { Board b; int kn; vector<Move> pre; };
    vector<Start9> starts;
    int need_kn_color = sq_color(chk) ^ 1;
    if (sq_color(kn0) == need_kn_color && kn0 != twk && kn0 != tbk && !(KNIGHT_ATT[kn0] & bit(twk))) {
        starts.push_back({b9, kn0, {}});
    }
    if (sq_color(kn0) != need_kn_color) {
        // 1-hop neighbors of kn0 ALL have color == need_kn_color!
        u64 wopts = KING_ATT[b9.wk] & ~b9.occupied() & ~KING_ATT[b9.bk] & ~KNIGHT_ATT[kn0];
        if (wopts) {
            int w1 = __builtin_ctzll(wopts);
            Board bw = b9;
            Move wm{(uint8_t)b9.wk, (uint8_t)w1, 0};
            if (bw.apply_move(wm)) {
                u64 kopts = KNIGHT_ATT[kn0] & ~bw.occupied();
                while (kopts && starts.size() < 4) {
                    int k1 = __builtin_ctzll(kopts); kopts &= kopts - 1;
                    if (k1 == twk || k1 == tbk || (KNIGHT_ATT[k1] & bit(twk)) || (KNIGHT_ATT[k1] & bit(w1))) continue;
                    Board bk1 = bw;
                    Move km{(uint8_t)kn0, (uint8_t)k1, 0};
                    if (bk1.apply_move(km)) starts.push_back({bk1, k1, {wm, km}});
                }
            }
        }
    } else if (starts.empty()) {
        // kn0 had the right color, but sat on twk/tbk or attacked twk -> do 2 hops (preserves color!)
        u64 wopts = KING_ATT[b9.wk] & ~b9.occupied() & ~KING_ATT[b9.bk] & ~KNIGHT_ATT[kn0];
        if (wopts) {
            int w1 = __builtin_ctzll(wopts);
            Board bw1 = b9; Move wm1{(uint8_t)b9.wk, (uint8_t)w1, 0};
            if (bw1.apply_move(wm1)) {
                u64 k1s = KNIGHT_ATT[kn0] & ~bw1.occupied();
                while (k1s && starts.size() < 3) {
                    int k1 = __builtin_ctzll(k1s); k1s &= k1s - 1;
                    if (KNIGHT_ATT[k1] & bit(w1)) continue;
                    Board bk1 = bw1; Move km1{(uint8_t)kn0, (uint8_t)k1, 0};
                    if (!bk1.apply_move(km1)) continue;
                    // White steps back to b9.wk (or any safe neighbor)
                    u64 w2s = KING_ATT[w1] & ~bk1.occupied() & ~KING_ATT[bk1.bk] & ~KNIGHT_ATT[k1];
                    if (!w2s) continue;
                    int w2 = __builtin_ctzll(w2s);
                    Board bw2 = bk1; Move wm2{(uint8_t)w1, (uint8_t)w2, 0};
                    if (!bw2.apply_move(wm2)) continue;
                    u64 k2s = KNIGHT_ATT[k1] & ~bw2.occupied();
                    while (k2s && starts.size() < 3) {
                        int k2 = __builtin_ctzll(k2s); k2s &= k2s - 1;
                        if (k2 == kn0 || k2 == twk || k2 == tbk || (KNIGHT_ATT[k2] & bit(twk)) || (KNIGHT_ATT[k2] & bit(w2))) continue;
                        Board bk2 = bw2; Move km2{(uint8_t)k1, (uint8_t)k2, 0};
                        if (bk2.apply_move(km2)) starts.push_back({bk2, k2, {wm1, km1, wm2, km2}});
                    }
                }
            }
        }
    }

    u64 wp_att = 0;
    { u64 t = wp; while (t) { wp_att |= WPAWN_ATT[__builtin_ctzll(t)]; t &= t - 1; } }

    for (const auto &st9 : starts) {
        Board b = st9.b;
        int kn = st9.kn;
        tail = st9.pre;

        // Exact parity of ANY Knight walk from `kn` to `chk`: Knight graph is bipartite!
        int L_par = (sq_color(kn) ^ sq_color(chk)) & 1;
        // If L is ODD (1, 3, 5): want Black to move at (twk, tbk) -> L Black moves, L-1 (EVEN) White toggles!
        // If L is EVEN (2, 4, 6): want White to move at (twk, tbk) -> L (EVEN) White toggles, L Black moves!
        int goal_wtm = (L_par == 1) ? 0 : 1;

        static thread_local int16_t par[8192];
        static thread_local uint16_t que[8192];
        memset(par, -1, sizeof(par));
        u64 static_occ = wp | bit(kn);
        u64 kn_att = KNIGHT_ATT[kn];

        int start_st = (b.wk << 7) | (b.bk << 1) | (b.wtm ? 1 : 0);
        int goal = (twk << 7) | (tbk << 1) | goal_wtm;
        int qh = 0, qt = 0;
        que[qt++] = start_st;
        par[start_st] = start_st;
        bool reached = false;
        while (qh < qt) {
            int st = que[qh++];
            if (st == goal) { reached = true; break; }
            int cwk = st >> 7, cbk = (st >> 1) & 63, cwtm = st & 1;
            if (cwtm) {
                u64 opts = KING_ATT[cwk] & ~static_occ & ~bit(cbk) & ~KING_ATT[cbk] & ~kn_att;
                while (opts) {
                    int nwk = __builtin_ctzll(opts); opts &= opts - 1;
                    int nst = (nwk << 7) | (cbk << 1) | 0;
                    if (par[nst] == -1) { par[nst] = st; que[qt++] = nst; }
                }
            } else {
                u64 opts = KING_ATT[cbk] & ~static_occ & ~bit(cwk) & ~KING_ATT[cwk] & ~wp_att;
                while (opts) {
                    int nbk = __builtin_ctzll(opts); opts &= opts - 1;
                    int nst = (cwk << 7) | (nbk << 1) | 1;
                    if (par[nst] == -1) { par[nst] = st; que[qt++] = nst; }
                }
            }
        }
        if (!reached) continue;

        vector<int> path;
        for (int s = goal; s != start_st; s = par[s]) path.push_back(s);
        reverse(path.begin(), path.end());
        int prev_st = start_st;
        bool ok_p = true;
        for (int st : path) {
            int pwk = prev_st >> 7, pbk = (prev_st >> 1) & 63, pwtm = prev_st & 1;
            int nwk = st >> 7, nbk = (st >> 1) & 63;
            Move m = pwtm ? Move{(uint8_t)pwk, (uint8_t)nwk, 0} : Move{(uint8_t)pbk, (uint8_t)nbk, 0};
            if (!b.apply_move(m)) { ok_p = false; break; }
            tail.push_back(m);
            prev_st = st;
        }
        if (!ok_p) continue;

        // Fast-path: if kn ALREADY attacks chk and !b.wtm (L == 1), ZERO White toggles needed!
        if (!b.wtm && (KNIGHT_ATT[kn] & bit(chk))) {
            Board b2 = b; vector<Move> t2 = tail;
            Move km{(uint8_t)kn, (uint8_t)chk, 0}, mate{(uint8_t)origc, (uint8_t)chk, 0};
            if (b2.apply_move(km) && b2.apply_move(mate) && b2.is_checkmate()) {
                t2.push_back(km); t2.push_back(mate);
                tail = std::move(t2);
                return true;
            }
        }

        // General Knight BFS kn -> ... -> chk while White toggles twk <-> wk_adj!
        u64 b_occ = wp | bit(twk) | bit(tbk);
        u64 wk_adj_cands = KING_ATT[twk] & ~b_occ & ~KING_ATT[tbk];
        for (u64 ac = wk_adj_cands; ac; ac &= ac - 1) {
            int wk_adj = __builtin_ctzll(ac);
            if (KNIGHT_ATT[kn] & bit(wk_adj)) continue;
            int kpar[64]; fill(kpar, kpar + 64, -1);
            int kq[64], kqh = 0, kqt = 0;
            kq[kqt++] = kn; kpar[kn] = kn;
            bool kfound = false;
            u64 bad_inter = KNIGHT_ATT[twk] | KNIGHT_ATT[wk_adj] | bit(wk_adj);
            while (kqh < kqt && !kfound) {
                int s = kq[kqh++];
                u64 att = KNIGHT_ATT[s];
                while (att) {
                    int ns = __builtin_ctzll(att); att &= att - 1;
                    if (ns == chk) { kpar[ns] = s; kfound = true; break; }
                    if (kpar[ns] != -1 || (b_occ & bit(ns)) || (bad_inter & bit(ns))) continue;
                    kpar[ns] = s; kq[kqt++] = ns;
                }
            }
            if (!kfound) continue;
            vector<int> kpath;
            for (int s = chk; s != kn; s = kpar[s]) kpath.push_back(s);
            reverse(kpath.begin(), kpath.end());
            int L = (int)kpath.size();
            // Parity is GUARANTEED exact by goal_wtm!
            Board b2 = b; vector<Move> t2 = tail;
            bool ok_run = true;
            int cur_kn = kn;
            for (int idx = 0; idx < L && ok_run; idx++) {
                if (b2.wtm) {
                    int wto = (b2.wk == twk) ? wk_adj : twk;
                    Move wm{(uint8_t)b2.wk, (uint8_t)wto, 0};
                    ok_run = b2.apply_move(wm);
                    t2.push_back(wm);
                    if (!ok_run) break;
                }
                Move km{(uint8_t)cur_kn, (uint8_t)kpath[idx], 0};
                ok_run = b2.apply_move(km);
                t2.push_back(km);
                cur_kn = kpath[idx];
            }
            if (!ok_run) continue;
            if (b2.wk != twk || b2.bk != tbk || !b2.wtm || b2.sq[chk] != BN) continue;
            Move mate{(uint8_t)origc, (uint8_t)chk, 0};
            if (!b2.apply_move(mate)) continue;
            t2.push_back(mate);
            if (b2.is_checkmate()) {
                tail = std::move(t2);
                return true;
            }
        }
    }
    return false;
}

int main() {
    init_tables();
    double t0 = omp_get_wtime();

    // Load verified openings_A.txt and openings_B.txt
    vector<Move> openA[8][8], openB[8][8];
    Board boardA[8][8], boardB[8][8];
    auto load_openings = [&](const string &path, vector<Move> ops[8][8], Board bds[8][8]) {
        ifstream fin(path);
        assert(fin.good());
        int u1, u2, len;
        while (fin >> u1 >> u2 >> len) {
            Board b; b.set_start();
            ops[u1][u2].reserve(len);
            for (int i = 0; i < len; i++) {
                string u; fin >> u;
                Move m = uci_to_move(u);
                assert(b.apply_move(m));
                ops[u1][u2].push_back(m);
            }
            bds[u1][u2] = b;
        }
    };
    load_openings("/Users/computer/checkmate-work/tracks/t10_depth_and_6p/openings_A.txt", openA, boardA);
    load_openings("/Users/computer/checkmate-work/tracks/t10_depth_and_6p/openings_B.txt", openB, boardB);
    printf("Loaded 56 verified arena openings.\n"); fflush(stdout);

    // Parallel enumeration of ALL 6v0 Trick-B candidates across all 14 threads!
    struct Target { uint8_t wk, bk, origc, chk; };
    struct Entry { u64 wp_pre; Target tg; };
    vector<vector<Entry>> t_entries(omp_get_max_threads());

    #pragma omp parallel for schedule(dynamic, 1)
    for (int bk = 0; bk < 64; bk++) {
        int tid = omp_get_thread_num();
        auto &out = t_entries[tid];
        int br = rank_of(bk), bf = file_of(bk);
        if (br < 2) continue;
        for (int df : {-1, 1}) {
            int cf = bf + df, cr = br - 1;
            if (cf < 0 || cf >= 8 || cr < 1 || cr > 6) continue;
            int chk = make_sq(cf, cr);
            for (int wk = 0; wk < 64; wk++) {
                if (wk == bk || wk == chk || (KING_ATT[bk] & bit(wk))) continue;
                u64 allowed = 0x00FFFFFFFFFFFF00ULL & ~(bit(wk) | bit(bk) | bit(chk) | BPAWN_ATT[bk]);
                u64 escapes = KING_ATT[bk] & ~KING_ATT[wk] & ~WPAWN_ATT[chk];
                auto dfs = [&](auto &&self, u64 placed, int rem, u64 uncov, u64 avail, int min_sq) -> void {
                    if (uncov == 0) {
                        if (rem == 0) {
                            u64 wp = placed | bit(chk);
                            u64 occ = wp | bit(wk) | bit(bk);
                            u64 wp_wo = wp ^ bit(chk);
                            if (cr >= 2) {
                                // Pick a diagonal origin `origc` that is empty and passes fast white_origins_ok!
                                // Prefer the file with fewer pawns on it in wp_wo (reduces capture count!).
                                int best_origc = -1, best_fpop = 99;
                                u64 best_nwp = 0;
                                for (int d2 : {-1, 1}) {
                                    int nf = cf + d2; if (nf < 0 || nf >= 8) continue;
                                    int origc = make_sq(nf, cr - 1);
                                    if (occ & bit(origc)) continue;
                                    u64 nwp = wp_wo | bit(origc);
                                    if (!white_origins_ok(nwp)) continue;
                                    int fpop = __builtin_popcountll(wp_wo & (0x0101010101010101ULL << nf));
                                    if (fpop < best_fpop) { best_fpop = fpop; best_origc = origc; best_nwp = nwp; }
                                }
                                if (best_origc >= 0) {
                                    out.push_back({best_nwp, {(uint8_t)wk, (uint8_t)bk, (uint8_t)best_origc, (uint8_t)chk}});
                                }
                            }
                            return;
                        }
                        u64 pool = (min_sq >= 64) ? 0ULL : (avail & (~0ULL << min_sq));
                        if (__builtin_popcountll(pool) < rem) return;
                        while (pool) { int s = __builtin_ctzll(pool); pool &= pool - 1; self(self, placed | bit(s), rem - 1, 0, avail, s + 1); }
                        return;
                    }
                    if (rem == 0 || __builtin_popcountll(uncov) > 2 * rem) return;
                    int e = __builtin_ctzll(uncov);
                    u64 opts = BPAWN_ATT[e] & avail, nav = avail;
                    while (opts) { int s = __builtin_ctzll(opts); opts &= opts - 1; nav &= ~bit(s); self(self, placed | bit(s), rem - 1, uncov & ~WPAWN_ATT[s], nav, 0); }
                };
                dfs(dfs, 0ULL, 5, escapes, allowed, 0);
            }
        }
    }

    // Merge and sort entries by wp_pre to build contiguous groups (super fast & cache-friendly!)
    size_t total_trickB_cands = 0;
    for (auto &v : t_entries) total_trickB_cands += v.size();
    vector<Entry> all_entries;
    all_entries.reserve(total_trickB_cands);
    for (auto &v : t_entries) { all_entries.insert(all_entries.end(), v.begin(), v.end()); v.clear(); v.shrink_to_fit(); }
    sort(all_entries.begin(), all_entries.end(), [](const Entry &a, const Entry &b) { return a.wp_pre < b.wp_pre; });

    vector<pair<size_t, size_t>> group_ranges;
    group_ranges.reserve(1 << 20);
    for (size_t i = 0; i < all_entries.size(); ) {
        size_t j = i + 1;
        while (j < all_entries.size() && all_entries[j].wp_pre == all_entries[i].wp_pre) j++;
        group_ranges.push_back({i, j});
        i = j;
    }
    printf("Grouped %zu Trick-B 6v0 targets into %zu distinct wp_pre groups (%.2fs).\n",
           total_trickB_cands, group_ranges.size(), omp_get_wtime() - t0);
    fflush(stdout);

    long long proved = 0, sculpt_ok = 0, sculpt_fail = 0, finish_fail = 0, verify_fail = 0;
    vector<string> sample_games;
    vector<vector<array<u64, 2>>> thread_keys(omp_get_max_threads());
    atomic<size_t> done_groups{0};

    #pragma omp parallel for schedule(dynamic, 128) reduction(+:proved,sculpt_ok,sculpt_fail,finish_fail,verify_fail)
    for (size_t gi = 0; gi < group_ranges.size(); gi++) {
        size_t g_beg = group_ranges[gi].first, g_end = group_ranges[gi].second;
        size_t g_sz = g_end - g_beg;
        int tid = omp_get_thread_num();
        u64 wp_pre = all_entries[g_beg].wp_pre;

        PawnPlan plan;
        vector<PawnStep> steps;
        if (!compute_pawn_plan(wp_pre, plan) || !build_pawn_steps(plan, steps)) {
            sculpt_fail += (long long)g_sz;
            continue;
        }

        bool use_B = (plan.cap_sum >= 4);
        bool ok_sc = false;
        Board b9;
        vector<Move> sc_log;
        int kn0 = -1;
        for (int attempt = 0; attempt < 5 && !ok_sc; attempt++) {
            bool cur_B = use_B || (attempt >= 2);
            const Board &ob = cur_B ? boardB[plan.u1][plan.u2] : boardA[plan.u1][plan.u2];
            ArenaRunner ar(ob, (uint32_t)(gi * 131 + attempt * 17 + 1));
            if (ar.sculpt_and_liquidate_to_9men(plan, steps, kn0, -1)) {
                Board v_b9;
                if (verify_segment_fast(ob, ar.log, false, 0, 0, 0, &v_b9)) {
                    ok_sc = true;
                    b9 = v_b9;
                    sc_log = std::move(ar.log);
                    use_B = cur_B;
                }
            }
        }
        if (!ok_sc) {
            sculpt_fail += (long long)g_sz;
            continue;
        }
        sculpt_ok += (long long)g_sz;
        const auto &final_open = use_B ? openB[plan.u1][plan.u2] : openA[plan.u1][plan.u2];

        // Also allow a lazy second sculpt (with BK pre-parked on rank 3 / target pocket!) for targets that fail Pass 1 BFS!
        bool alt_tried = false;
        bool alt_ok = false;
        Board b9_alt;
        vector<Move> sc_log_alt;
        int kn0_alt = -1;
        bool use_B_alt = use_B;

        for (size_t idx = g_beg; idx < g_end; idx++) {
            const auto &tg = all_entries[idx].tg;
            vector<Move> tail;
            bool used_alt = false;
            bool ok_fin = finish_trick_B(b9, kn0, tg.wk, tg.bk, tg.origc, tg.chk, tail);
            if (!ok_fin) {
                if (!alt_tried) {
                    alt_tried = true;
                    // Pre-park BK right at tg.bk (gets BK below the pawn wall or inside a closed pocket!)
                    for (int att = 0; att < 3 && !alt_ok; att++) {
                        bool cB = use_B || (att >= 1);
                        const Board &ob = cB ? boardB[plan.u1][plan.u2] : boardA[plan.u1][plan.u2];
                        ArenaRunner ar(ob, (uint32_t)(gi * 997 + att * 31 + 7));
                        int kn_tmp = -1;
                        if (ar.sculpt_and_liquidate_to_9men(plan, steps, kn_tmp, tg.bk)) {
                            Board v_b9;
                            if (verify_segment_fast(ob, ar.log, false, 0, 0, 0, &v_b9)) {
                                alt_ok = true;
                                b9_alt = v_b9;
                                sc_log_alt = std::move(ar.log);
                                kn0_alt = kn_tmp;
                                use_B_alt = cB;
                            }
                        }
                    }
                }
                if (alt_ok) {
                    ok_fin = finish_trick_B(b9_alt, kn0_alt, tg.wk, tg.bk, tg.origc, tg.chk, tail);
                    used_alt = ok_fin;
                }
            }
            if (!ok_fin) {
                finish_fail++;
                continue;
            }
            u64 wp_final = (wp_pre ^ bit(tg.origc)) | bit(tg.chk);
            bool want_sample = (gi % 1800 == 0 && idx == g_beg) || (used_alt && gi % 3500 == 0);

            const Board &cur_b9 = used_alt ? b9_alt : b9;
            const auto &cur_sc = used_alt ? sc_log_alt : sc_log;
            const auto &cur_op = (used_alt ? use_B_alt : use_B) ? openB[plan.u1][plan.u2] : openA[plan.u1][plan.u2];

            if (want_sample) {
                vector<Move> suffix;
                suffix.reserve(cur_sc.size() + tail.size());
                suffix.insert(suffix.end(), cur_sc.begin(), cur_sc.end());
                suffix.insert(suffix.end(), tail.begin(), tail.end());
                vector<Move> clean;
                if (verify_and_compress_game(cur_op, suffix, tg.wk, tg.bk, wp_final, &clean)) {
                    proved++;
                    thread_keys[tid].push_back({wp_final, ((u64)tg.wk << 8) | (u64)tg.bk});
                    string line = to_string(tg.wk) + " " + to_string(tg.bk) + " " + to_string(tg.chk) + " " + to_string(plan.cap_sum) + " ";
                    for (size_t k = 0; k < clean.size(); k++) { if (k) line += ' '; line += move_to_uci(clean[k]); }
                    #pragma omp critical
                    if (sample_games.size() < 1000) sample_games.push_back(std::move(line));
                } else verify_fail++;
            } else {
                if (verify_segment_fast(cur_b9, tail, true, tg.wk, tg.bk, wp_final)) {
                    proved++;
                    thread_keys[tid].push_back({wp_final, ((u64)tg.wk << 8) | (u64)tg.bk});
                } else verify_fail++;
            }
        }
        size_t d = ++done_groups;
        if (d % 200000 == 0) {
            printf("  progress: %zu / %zu groups (%.1fs)\n", d, group_ranges.size(), omp_get_wtime() - t0);
            fflush(stdout);
        }
    }

    // Deduplicate all proved keys globally!
    vector<array<u64, 2>> all_keys;
    all_keys.reserve(proved);
    for (auto &tk : thread_keys) all_keys.insert(all_keys.end(), tk.begin(), tk.end());
    sort(all_keys.begin(), all_keys.end());
    all_keys.erase(unique(all_keys.begin(), all_keys.end()), all_keys.end());

    double dt = omp_get_wtime() - t0;
    printf("\n=== 6v0 CONSTRUCTIVE PROOF-GAME SOLVER COMPLETE (%.2fs, %d threads) ===\n", dt, omp_get_max_threads());
    printf("Trick-B candidates targeted : %zu\n", total_trickB_cands);
    printf("  Sculpt OK (targets)       : %lld\n", sculpt_ok);
    printf("  Sculpt fail (targets)     : %lld\n", sculpt_fail);
    printf("  Finish fail               : %lld\n", finish_fail);
    printf("  Verify fail               : %lld\n", verify_fail);
    printf("  PROVED & REPLAY-VERIFIED  : %lld (unique exact boards: %zu per winner!)\n", proved, all_keys.size());
    fflush(stdout);

    ofstream fout("/Users/computer/checkmate-work/tracks/t10_depth_and_6p/sample_6v0_games.txt");
    for (auto &s : sample_games) fout << s << "\n";
    printf("Wrote %zu full sample games to sample_6v0_games.txt for python-chess cross-audit.\n", sample_games.size());
    return 0;
}
