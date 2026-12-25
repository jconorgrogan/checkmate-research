#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace c6 {

using U = uint64_t;
constexpr U PAWN_MASK = 0x00ffffffffffff00ULL;

enum Piece : int { EMPTY = 0, P = 1, N = 2, B = 3, R = 4, Q = 5, K = 6, p = 7, n = 8, b = 9, r = 10, q = 11, k = 12 };
const std::string TYPES = ".PNBRQKpnbrqk";

inline constexpr U bit(int s) { return 1ULL << s; }
inline int pop(U &x) { int v = __builtin_ctzll(x); x &= x - 1; return v; }
inline constexpr int col(int z) { return z > 6; }
inline constexpr int typ(int z) { return z > 6 ? z - 6 : z; }
inline std::string sq_name(int s) { return std::string(1, char('a' + (s & 7))) + char('1' + (s >> 3)); }
inline int parse_sq(const std::string &s, size_t off = 0) {
    int f = s.at(off) - 'a', rk = s.at(off + 1) - '1';
    assert(f >= 0 && f < 8 && rk >= 0 && rk < 8);
    return (rk << 3) | f;
}

inline U att[13][64];
inline U lineTo[64][64];
inline U ray[64][64];
inline U checks[13][64];
inline bool tables_ready = false;

inline void setup_tables() {
    if (tables_ready) return;
    std::memset(att, 0, sizeof(att));
    std::memset(lineTo, 0, sizeof(lineTo));
    std::memset(ray, 0, sizeof(ray));
    std::memset(checks, 0, sizeof(checks));
    for (int a = 0; a < 64; a++) {
        for (int d = 0; d < 64; d++) {
            if (d == a) continue;
            int df = (d & 7) - (a & 7);
            int dr = (d >> 3) - (a >> 3);
            if (std::abs(df) == 1 && std::abs(dr) == 1) att[dr > 0 ? P : p][a] |= bit(d);
            if (std::abs(df * dr) == 2) att[N][a] |= bit(d);
            if (std::max(std::abs(df), std::abs(dr)) == 1) att[K][a] |= bit(d);
            if (df * dr == 0 || std::abs(df) == std::abs(dr)) {
                att[df * dr ? B : R][a] |= bit(d);
                att[Q][a] |= bit(d);
                int step = ((df > 0) - (df < 0)) + 8 * ((dr > 0) - (dr < 0));
                for (int i = a + step; i != d; i += step) lineTo[a][d] |= bit(i);
            }
        }
        for (int i = N; i <= K; i++) att[i + 6][a] = att[i][a];
    }
    for (int i = 1; i <= 12; i++) {
        for (int a = 0; a < 64; a++) {
            U mv = att[i][a];
            while (mv) {
                int t = pop(mv);
                checks[i][t] |= bit(a);
            }
        }
    }
    for (int a = 0; a < 64; a++) {
        for (int t = 0; t < 64; t++) {
            for (int i = 0; i < 64; i++) {
                if (lineTo[a][i] & bit(t)) ray[a][t] |= bit(i);
            }
        }
    }
    tables_ready = true;
}

inline bool hits(int piece, int s, int t, U occ) {
    return (att[piece][s] & bit(t)) && !(lineTo[s][t] & occ);
}

inline U cover_mask(int piece, int s, U blockers) {
    U ans = att[piece][s];
    if (typ(piece) >= B) {
        while (blockers) ans &= ~ray[s][pop(blockers)];
    }
    return ans;
}

inline int piece_rights(int wk, int bk, int piece, int sq) {
    if (piece == R && wk == 4) return sq == 0 ? 1 : (sq == 7 ? 2 : 0);
    if (piece == r && bk == 60) return sq == 56 ? 4 : (sq == 63 ? 8 : 0);
    return 0;
}

struct Position {
    int t = 1;       // side to move: 0 = White, 1 = Black
    int n0 = 6;      // total pieces including both kings (s[0]=K, s[1]=k)
    int rights = 0;  // 1=WQ, 2=WK, 4=BQ, 8=BK
    int ep = -1;     // index of pawn that MUST undo double step on next retraction, or -1
    int h[18] = {K, k};
    int s[18] = {};

    inline U occ() const {
        U o = 0;
        for (int j = 0; j < n0; j++) o |= bit(s[j]);
        return o;
    }

    inline bool chk(int side) const {
        U o = occ();
        int ks = s[side];
        for (int j = 0; j < n0; j++) {
            if (col(h[j]) != side && hits(h[j], s[j], ks, o)) return true;
        }
        return false;
    }

    inline bool chk_with_occ(int side, U o) const {
        int ks = s[side];
        for (int j = 0; j < n0; j++) {
            if (col(h[j]) != side && hits(h[j], s[j], ks, o)) return true;
        }
        return false;
    }

    std::string show() const {
        std::string z;
        for (int j = 0; j < n0; j++) z += TYPES[h[j]] + sq_name(s[j]);
        return z + " " + std::to_string(rights) + " " + (t ? "B" : "W");
    }

    std::string to_fen() const {
        char b[64];
        std::memset(b, 0, sizeof(b));
        for (int j = 0; j < n0; j++) b[s[j]] = TYPES[h[j]];
        std::string fen;
        for (int rk = 7; rk >= 0; rk--) {
            int empty = 0;
            for (int fl = 0; fl < 8; fl++) {
                char c = b[(rk << 3) | fl];
                if (!c) empty++;
                else {
                    if (empty) { fen += char('0' + empty); empty = 0; }
                    fen += c;
                }
            }
            if (empty) fen += char('0' + empty);
            if (rk > 0) fen += '/';
        }
        fen += (t ? " b " : " w ");
        std::string cr;
        if (rights & 2) cr += 'K';
        if (rights & 1) cr += 'Q';
        if (rights & 8) cr += 'k';
        if (rights & 4) cr += 'q';
        if (cr.empty()) cr = "-";
        fen += cr + " - 0 1";
        return fen;
    }

    // Ordinary checkmate test (White delivered mate, Black to move, ignoring en passant reply).
    inline bool mating() const {
        U o = occ();
        if (!chk_with_occ(1, o) || chk_with_occ(0, o)) return false;
        U def = 0;
        for (int j = 1; j < n0; j++) if (col(h[j])) def |= bit(s[j]);
        for (int j = 1; j < n0; j++) {
            if (!col(h[j])) continue;
            U moves = att[h[j]][s[j]] & ~def;
            if (h[j] == p) {
                moves &= o;
                if (!(bit(s[j] - 8) & o)) {
                    moves |= bit(s[j] - 8);
                    if ((s[j] >> 3) == 6 && !(o & bit(s[j] - 16))) moves |= bit(s[j] - 16);
                }
            }
            if (j == 1) moves &= ~att[K][s[0]];
            while (moves) {
                int z = pop(moves);
                if (lineTo[s[j]][z] & o) continue;
                U m = (o ^ bit(s[j])) | bit(z);
                int bk = (j == 1) ? z : s[1];
                bool ok = true;
                for (int l = 0; l < n0; l++) {
                    if (col(h[l]) == 0 && s[l] != z && hits(h[l], s[l], bk, m)) {
                        ok = false;
                        break;
                    }
                }
                if (ok) return false;
            }
        }
        return true;
    }

    inline bool locked(int j) const {
        if (j < 2) return (rights & (3 << (2 * j))) != 0;
        return (rights & piece_rights(s[0], s[1], h[j], s[j])) != 0;
    }

    // Check if Black has a legal en passant reply in *this after White double-pushed pawn `moved_idx` from `from_sq`.
    inline bool has_ep_reply(int moved_idx, int from_sq) const {
        if (t != 1 || h[moved_idx] != P) return false;
        int to_sq = s[moved_idx];
        if (to_sq - from_sq != 16) return false;
        int ep_sq = to_sq - 8;
        U o = occ();
        for (int j = 2; j < n0; j++) {
            if (h[j] == p && (s[j] >> 3) == 3 && std::abs((s[j] & 7) - (to_sq & 7)) == 1) {
                // Black pawn j captures moved_idx en passant to ep_sq.
                U m = (o ^ bit(s[j]) ^ bit(to_sq)) | bit(ep_sq);
                bool safe = true;
                for (int l = 0; l < n0; l++) {
                    if (l != moved_idx && col(h[l]) == 0 && hits(h[l], s[l], s[1], m)) {
                        safe = false;
                        break;
                    }
                }
                if (safe) return true;
            }
        }
        return false;
    }

    // Full bishop obstruction test (Checkmate-Five + Guard-Proof):
    // 1) Own back rank away from c/f: at least one inward diagonal neighbor free of own home pawns.
    // 2) Enemy back rank: at least one inward neighbor (straight or diagonal) free of enemy home pawns.
    inline bool bishop_trap() const {
        U wp_home = 0, bp_home = 0;
        for (int j = 2; j < n0; j++) {
            if (h[j] == P && (s[j] >> 3) == 1) wp_home |= bit(s[j]);
            else if (h[j] == p && (s[j] >> 3) == 6) bp_home |= bit(s[j]);
        }
        for (int i = 2; i < n0; i++) {
            if (typ(h[i]) != B) continue;
            int sq = s[i], rk = sq >> 3, fl = sq & 7, c = col(h[i]);
            int own_back = c ? 7 : 0;
            int opp_back = c ? 0 : 7;
            if (rk == own_back && fl != 2 && fl != 5) {
                int in_rk = c ? 6 : 1;
                U own_hp = c ? bp_home : wp_home;
                U need = 0;
                if (fl > 0) need |= bit((in_rk << 3) | (fl - 1));
                if (fl < 7) need |= bit((in_rk << 3) | (fl + 1));
                if ((own_hp & need) == need) return true;
            } else if (rk == opp_back) {
                int in_rk = c ? 1 : 6;
                U opp_hp = c ? wp_home : bp_home;
                U need = bit((in_rk << 3) | fl);
                if (fl > 0) need |= bit((in_rk << 3) | (fl - 1));
                if (fl < 7) need |= bit((in_rk << 3) | (fl + 1));
                if ((opp_hp & need) == need) return true;
            }
        }
        return false;
    }

    // Exact Checkmate-Five corner-only trap (for exact 5-piece calibration comparison).
    inline bool corner_trap_only() const {
        for (int i = 2; i < n0; i++) {
            int a = s[i], pc = h[i];
            if (typ(pc) != B) continue;
            int v = a ^ (col(pc) ? 56 : 0);
            if (v != 0 && v != 7) continue;
            for (int j = 2; j < n0; j++) {
                if (h[j] == P + 6 * col(pc) && s[j] == (a ^ 9)) return true;
            }
        }
        return false;
    }

    // Distinct home-file assignment check for pawns of both colors (Guard-Proof).
    static inline bool match_pawns(const uint8_t *masks, int cnt, int idx, uint8_t used) {
        if (idx == cnt) return true;
        uint8_t avail = masks[idx] & ~used;
        while (avail) {
            int f = __builtin_ctz(avail);
            avail &= avail - 1;
            if (match_pawns(masks, cnt, idx + 1, used | (1u << f))) return true;
        }
        return false;
    }

    inline bool pawn_origins_ok() const {
        for (int c = 0; c < 2; c++) {
            uint8_t masks[10];
            int cnt = 0;
            for (int j = 2; j < n0; j++) {
                if (h[j] != (c ? p : P)) continue;
                int fl = s[j] & 7, rk = s[j] >> 3;
                int d = c ? (6 - rk) : (rk - 1);
                if (d < 0) return false;
                int lo = std::max(0, fl - d), hi = std::min(7, fl + d);
                uint8_t m = 0;
                for (int f = lo; f <= hi; f++) m |= (1u << f);
                masks[cnt++] = m;
                if (cnt > 8) return false;
            }
            if (cnt >= 2 && !match_pawns(masks, cnt, 0, 0)) return false;
        }
        return true;
    }

    // Static global check (bishop trap + pawn origins).
    inline bool static_ok() const {
        return !bishop_trap() && pawn_origins_ok();
    }

    // Full permissive retraction generator (matching Checkmate-Five/state.h + optional top-level e.p. reply rejection).
    template <class Visitor>
    bool reverse(Visitor visit, bool reject_ep_reply = false) const {
        U o = occ();
        int mover = 1 - t;
        if (ep != -1) {
            int j = ep;
            Position f = *this;
            f.s[j] += mover ? 16 : -16;
            f.ep = -1;
            f.t = mover;
            return !f.chk(t) && visit(f);
        }
        int tag = 0;
        for (int i = 2; i < n0; i++) {
            if (col(h[i]) == mover && hits(h[i], s[i], s[t], o)) tag |= (1 << i);
        }
        for (int j = 0; j < n0; j++) {
            if (col(h[j]) != mover || locked(j)) continue;
            U good = ~o;
            for (unsigned bits = tag & ~(1u << j); bits; bits &= bits - 1) {
                int l = __builtin_ctz(bits);
                good &= lineTo[s[l]][s[t]];
            }
            bool maybe_ep = (typ(h[j]) == P && (s[j] >> 3) == (mover ? 2 : 5));
            if (!good && !maybe_ep) continue;
            int end = s[j], piece = h[j];
            int max_pm = (typ(piece) != K && typ(piece) != P && (end >> 3) == (mover ? 0 : 7)) ? 1 : 0;
            for (int pm = 0; pm <= max_pm; pm++) {
                int z = pm ? (P + 6 * mover) : piece;
                int back = mover ? 8 : -8;
                U from = att[z][end];
                if (typ(z) == P) {
                    from = att[t * 6 + P][end] | bit(end + back);
                    if ((end >> 3) == (mover ? 4 : 3)) from |= bit(end + 2 * back);
                    from &= PAWN_MASK;
                }
                from &= ~o;
                if (!maybe_ep) from &= good;
                while (from) {
                    int a = pop(from);
                    if (lineTo[end][a] & o) continue;
                    // Check if double pawn push allowed a legal en passant escape at the mating position.
                    if (reject_ep_reply && typ(z) == P && std::abs(end - a) == 16 && has_ep_reply(j, a)) {
                        continue;
                    }
                    Position f = *this;
                    f.t = mover;
                    f.s[j] = a;
                    f.h[j] = z;
                    if (typ(z) != P || (a & 7) == (end & 7)) {
                        if (!f.chk(t) && visit(f)) return true;
                        if (typ(z) == P) continue;
                    }
                    // Restoring a captured enemy non-king piece on `end`
                    f.s[n0] = end;
                    f.n0++;
                    for (int take : {N, R, B, Q, P}) {
                        if (take == P && !(bit(end) & PAWN_MASK)) continue;
                        f.h[n0] = take + 6 * t;
                        if (f.chk(t)) break;
                        if (visit(f)) return true;
                    }
                    // En passant capture retraction
                    if (typ(z) == P && (end >> 3) == (mover ? 2 : 5) && !(o & (bit(end + back) | bit(end - back)))) {
                        f.s[n0] = end + back;
                        f.h[n0] = P + 6 * t;
                        f.ep = n0;
                        if (!f.chk(t) && visit(f)) return true;
                    }
                }
            }
        }
        // Un-castling retraction
        int base = mover ? 56 : 0;
        if (!locked(mover) && (s[mover] == base + 2 || s[mover] == base + 6)) {
            bool ks = (s[mover] == base + 6);
            int mid = base + (ks ? 5 : 3);
            int home = base + (ks ? 7 : 0);
            if (!(o & (bit(home) | bit(base + 4) | (ks ? U(0) : bit(base + 1))))) {
                for (int j = 2; j < n0; j++) {
                    if (h[j] == R + mover * 6 && s[j] == mid) {
                        Position f = *this;
                        f.t = mover;
                        f.s[j] = home;
                        f.s[mover] = mid;
                        if (f.chk(mover)) continue;
                        f.s[mover] = base + 4;
                        f.rights |= piece_rights(f.s[0], f.s[1], f.h[j], home);
                        if (!f.chk(mover) && !f.chk(t) && visit(f)) return true;
                    }
                }
            }
        }
        return false;
    }

    bool chain_pure(int len, bool top_reject_ep = false) const {
        if (len == 0) return true;
        return reverse([&](const Position &g) { return g.chain_pure(len - 1, false); }, top_reject_ep);
    }

    bool chain_with_static(int len, bool top_reject_ep = false) const {
        if (!static_ok()) return false;
        if (len == 0) return true;
        return reverse([&](const Position &g) { return g.chain_with_static(len - 1, false); }, top_reject_ep);
    }

    bool viable_corner(int d) const {
        if (corner_trap_only()) return false;
        if (d == 0) return true;
        return reverse([&](const Position &g) { return g.viable_corner(d - 1); }, false);
    }
};

}  // namespace c6
