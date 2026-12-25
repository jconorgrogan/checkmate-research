#pragma once
#include <bits/stdc++.h>
using namespace std;

using U = uint64_t;
inline constexpr U bit(int s) { return 1ULL << s; }
inline int pop(U &x) { int v = __builtin_ctzll(x); x &= x - 1; return v; }

const string TYPES = ".PNBRQKpnbrqk";
enum Piece { EMPTY = 0, P = 1, N = 2, B = 3, R = 4, Q = 5, K = 6, p = 7, n = 8, b = 9, r = 10, q = 11, k = 12 };
inline int col(int z) { return z > 6; }
inline int typ(int z) { return z > 6 ? z - 6 : z; }

inline string sq_str(int x) { return string(1, char('a' + (x & 7))) + char('1' + (x >> 3)); }
inline int sq_num(const string &s) { return (s[0] - 'a') + 8 * (s[1] - '1'); }

static constexpr U PAWN_MASK = 0x00ffffffffffff00ULL;

struct Tables {
    U att[13][64]{};
    U checks[13][64]{};
    U lineTo[64][64]{};
    U ray[64][64]{};

    Tables() {
        for (int a = 0; a < 64; a++) {
            for (int d = 0; d < 64; d++) {
                if (d == a) continue;
                int f = (d & 7) - (a & 7);
                int h = (d >> 3) - (a >> 3);
                if (abs(f) == 1 && abs(h) == 1) att[h > 0 ? P : p][a] |= bit(d);
                if (abs(f * h) == 2) att[N][a] |= bit(d);
                if (max(abs(f), abs(h)) == 1) att[K][a] |= bit(d);
                if (f * h == 0 || abs(f) == abs(h)) {
                    att[f * h ? B : R][a] |= bit(d);
                    att[Q][a] |= bit(d);
                    int step = (f > 0) - (f < 0) + 8 * ((h > 0) - (h < 0));
                    for (int i = a + step; i != d; i += step) lineTo[a][d] |= bit(i);
                }
            }
            for (int i = N; i <= K; i++) att[i + 6][a] = att[i][a];
        }
        for (int i = 1; i <= 12; i++) {
            for (int a = 0; a < 64; a++) {
                U m = att[i][a];
                while (m) {
                    int t = pop(m);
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
    }
};

inline const Tables &T() {
    static const Tables tbl;
    return tbl;
}

inline bool hits(int piece, int s, int t, U occ) {
    const auto &tb = T();
    return (tb.att[piece][s] & bit(t)) && !(tb.lineTo[s][t] & occ);
}

inline U cover(int piece, int s, U occ) {
    const auto &tb = T();
    U ans = tb.att[piece][s];
    if (typ(piece) >= B && typ(piece) <= Q) {
        U blk = occ & ans;
        while (blk) ans &= ~tb.ray[s][pop(blk)];
    }
    return ans;
}

inline int piece_rights(int wk, int bk, int piece, int sq) {
    if (piece == R && wk == 4) return sq == 0 ? 1 : (sq == 7 ? 2 : 0);
    if (piece == r && bk == 60) return sq == 56 ? 4 : (sq == 63 ? 8 : 0);
    return 0;
}

struct Position {
    int t = 1;       // side to move (1 = Black to move in mated diagram)
    int n0 = 6;      // number of pieces (including kings at 0=K, 1=k)
    int rights = 0;  // castling mask: 1=WQ, 2=WK, 4=BQ, 8=BK
    int ep = -1;     // index of pawn that must undo double step next (during reverse)
    int h[18] = {K, k};
    int s[18] = {};

    inline U occ() const {
        U o = 0;
        for (int j = 0; j < n0; j++) o |= bit(s[j]);
        return o;
    }

    inline bool chk(int side) const {
        U o = occ();
        for (int j = 0; j < n0; j++) {
            if (col(h[j]) != side && hits(h[j], s[j], s[side], o)) return true;
        }
        return false;
    }

    inline bool locked(int j) const {
        if (j < 2) return (rights & (3 << (2 * j))) != 0;
        return (rights & piece_rights(s[0], s[1], h[j], s[j])) != 0;
    }

    string show() const {
        string z;
        for (int j = 0; j < n0; j++) z += TYPES[h[j]] + sq_str(s[j]);
        return z + " " + to_string(rights) + " " + (t ? "B" : "W");
    }

    string fen() const {
        char b[64]{};
        for (int j = 0; j < n0; j++) b[s[j]] = TYPES[h[j]];
        string res;
        for (int rk = 7; rk >= 0; rk--) {
            int emp = 0;
            for (int fl = 0; fl < 8; fl++) {
                char c = b[rk * 8 + fl];
                if (!c) emp++;
                else {
                    if (emp) { res += char('0' + emp); emp = 0; }
                    res += c;
                }
            }
            if (emp) res += char('0' + emp);
            if (rk > 0) res += '/';
        }
        res += (t ? " b " : " w ");
        string cr;
        if (rights & 2) cr += 'K';
        if (rights & 1) cr += 'Q';
        if (rights & 8) cr += 'k';
        if (rights & 4) cr += 'q';
        res += (cr.empty() ? "-" : cr);
        res += " - 0 1";
        return res;
    }

    // Ordinary checkmate geometry (White safe, Black in check, no ordinary Black reply; EP checked at ply 1 retraction).
    bool mating() const {
        const auto &tb = T();
        U o = occ();
        // Check White king safe and Black king in check
        bool bk_chk = false;
        for (int j = 0; j < n0; j++) {
            if (col(h[j]) == 1) {
                if (hits(h[j], s[j], s[0], o)) return false;
            } else {
                if (hits(h[j], s[j], s[1], o)) bk_chk = true;
            }
        }
        if (!bk_chk) return false;

        U def = 0;
        for (int j = 1; j < n0; j++) if (col(h[j]) == 1) def |= bit(s[j]);

        for (int j = 1; j < n0; j++) {
            if (col(h[j]) != 1) continue;
            U moves = tb.att[h[j]][s[j]] & ~def;
            if (h[j] == p) {
                moves &= o;
                if (!(bit(s[j] - 8) & o)) {
                    moves |= bit(s[j] - 8);
                    if ((s[j] >> 3) == 6 && !(o & bit(s[j] - 16))) moves |= bit(s[j] - 16);
                }
            }
            if (j == 1) moves &= ~tb.att[K][s[0]];
            while (moves) {
                int z = pop(moves);
                if (tb.lineTo[s[j]][z] & o) continue;
                U m = (o ^ bit(s[j])) | bit(z);
                int bk_sq = (j == 1 ? z : s[1]);
                bool ok = true;
                for (int l = 0; l < n0; l++) {
                    if (col(h[l]) == 0 && s[l] != z && hits(h[l], s[l], bk_sq, m)) {
                        ok = false;
                        break;
                    }
                }
                if (ok) return false;
            }
        }
        return true;
    }

    // Necessary static tests:
    // 1. Distinct pawn home files for each color + promotion supply <= 8.
    // 2. Own-back-rank bishop trap (non-original back-rank bishop walled by own home pawns).
    // 3. Enemy-back-rank bishop trap (enemy-back-rank bishop walled by enemy home pawns).
    bool static_ok(bool check_enemy_bishop = true) const {
        U wp_home = 0, bp_home = 0;
        int wp_sq[16], bp_sq[16];
        int nwp = 0, nbp = 0;
        int cnt[2][6]{}; // 0:unused, 1:P, 2:N, 3:B_light, 4:R, 5:Q; store B_dark separately
        int b_dark[2]{};

        for (int j = 2; j < n0; j++) {
            int c = col(h[j]), tp = typ(h[j]), sq = s[j];
            if (tp == P) {
                if (c == 0) {
                    wp_sq[nwp++] = sq;
                    if ((sq >> 3) == 1) wp_home |= bit(sq);
                } else {
                    bp_sq[nbp++] = sq;
                    if ((sq >> 3) == 6) bp_home |= bit(sq);
                }
            } else if (tp == B) {
                if (((sq >> 3) + (sq & 7)) & 1) cnt[c][3]++;
                else b_dark[c]++;
            } else if (tp == N) cnt[c][2]++;
            else if (tp == R) cnt[c][4]++;
            else if (tp == Q) cnt[c][5]++;
        }

        // Promotion supply check
        for (int c = 0; c < 2; c++) {
            int np = (c == 0 ? nwp : nbp);
            int promos = max(0, cnt[c][2] - 2) + max(0, cnt[c][4] - 2) + max(0, cnt[c][5] - 1)
                       + max(0, cnt[c][3] - 1) + max(0, b_dark[c] - 1);
            if (np + promos > 8) return false;
        }

        // Pawn distinct home files (greedy by right endpoint - exact for interval matching)
        auto check_pawns = [](const int *sqs, int np, int c) -> bool {
            if (np <= 1) return true;
            if (np > 8) return false;
            int L[8], R[8], ord[8];
            for (int i = 0; i < np; i++) {
                int fl = sqs[i] & 7, rk = sqs[i] >> 3;
                int d = (c == 0) ? (rk - 1) : (6 - rk);
                L[i] = max(0, fl - d);
                R[i] = min(7, fl + d);
                ord[i] = i;
            }
            // Insertion sort by R ascending
            for (int i = 1; i < np; i++) {
                int key = ord[i], j = i - 1;
                while (j >= 0 && R[ord[j]] > R[key]) { ord[j + 1] = ord[j]; j--; }
                ord[j + 1] = key;
            }
            int used = 0;
            for (int i = 0; i < np; i++) {
                int idx = ord[i];
                bool placed = false;
                for (int f = L[idx]; f <= R[idx]; f++) {
                    if (!(used & (1 << f))) {
                        used |= (1 << f);
                        placed = true;
                        break;
                    }
                }
                if (!placed) return false;
            }
            return true;
        };
        if (!check_pawns(wp_sq, nwp, 0)) return false;
        if (!check_pawns(bp_sq, nbp, 1)) return false;

        // Bishop traps
        for (int j = 2; j < n0; j++) {
            if (typ(h[j]) != B) continue;
            int c = col(h[j]), sq = s[j];
            int rk = sq >> 3, fl = sq & 7;
            // Own back rank
            int own_r = (c == 0 ? 0 : 7);
            if (rk == own_r && fl != 2 && fl != 5) {
                int pr = (c == 0 ? 1 : 6);
                U own_hp = (c == 0 ? wp_home : bp_home);
                U need = 0;
                if (fl > 0) need |= bit(pr * 8 + fl - 1);
                if (fl < 7) need |= bit(pr * 8 + fl + 1);
                if ((own_hp & need) == need) return false;
            }
            // Enemy back rank
            if (check_enemy_bishop) {
                int ene_r = (c == 0 ? 7 : 0);
                if (rk == ene_r) {
                    int pr = (c == 0 ? 6 : 1);
                    U ene_hp = (c == 0 ? bp_home : wp_home);
                    U need = bit(pr * 8 + fl);
                    if (fl > 0) need |= bit(pr * 8 + fl - 1);
                    if (fl < 7) need |= bit(pr * 8 + fl + 1);
                    if ((ene_hp & need) == need) return false;
                }
            }
        }
        return true;
    }

    // Check if White's double-push to wp_sq allows a legal Black en passant escape in *this
    bool has_ep_reply(int wp_sq) const {
        for (int j = 2; j < n0; j++) {
            if (h[j] == p && (s[j] >> 3) == 3 && abs(s[j] - wp_sq) == 1) {
                // Find the White pawn index at wp_sq
                int wi = -1;
                for (int i = 2; i < n0; i++) if (h[i] == P && s[i] == wp_sq) { wi = i; break; }
                assert(wi != -1);
                Position x = *this;
                x.s[j] = wp_sq - 8;
                // Remove White pawn wi
                x.s[wi] = x.s[x.n0 - 1];
                x.h[wi] = x.h[x.n0 - 1];
                x.n0--;
                if (!x.chk(1)) return true;
            }
        }
        return false;
    }

    // Reverse move generator (faithful to Checkmate-Five/state.h + optional root EP-reply check)
    template <class Visitor>
    bool reverse(Visitor visit, bool root_check_ep = false) const {
        const auto &tb = T();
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
                good &= tb.lineTo[s[l]][s[t]];
            }
            if (!good && !(typ(h[j]) == P && (s[j] >> 3) == (mover ? 2 : 5))) continue;
            int end = s[j], piece = h[j];
            int can_promo = (typ(piece) != K && typ(piece) != P && (end >> 3) == (mover ? 0 : 7)) ? 1 : 0;
            for (int pm = 0; pm <= can_promo; pm++) {
                int z = pm ? (P + 6 * mover) : piece;
                int back = mover ? 8 : -8;
                U from = tb.att[z][end];
                if (typ(z) == P) {
                    from = tb.att[t * 6 + P][end] | bit(end + back);
                    if ((end >> 3) == (mover ? 4 : 3)) from |= bit(end + 2 * back);
                    from &= PAWN_MASK;
                }
                from &= ~o;
                if (!(typ(piece) == P && (end >> 3) == (mover ? 2 : 5))) from &= good;
                while (from) {
                    int a = pop(from);
                    if (tb.lineTo[end][a] & o) continue;
                    // If root_check_ep and this is a White double push, reject if Black has legal EP reply
                    if (root_check_ep && mover == 0 && z == P && end - a == 16) {
                        if (has_ep_reply(end)) continue;
                    }
                    Position f = *this;
                    f.t = mover;
                    f.s[j] = a;
                    f.h[j] = z;
                    if (typ(z) != P || (a & 7) == (end & 7)) {
                        if (!f.chk(t) && visit(f)) return true;
                        if (typ(z) == P) continue;
                    }
                    f.s[n0] = end;
                    f.n0 = n0 + 1;
                    for (int take : {N, R, B, Q, P}) {
                        if (take == P && !(bit(end) & PAWN_MASK)) continue;
                        f.h[n0] = take + 6 * t;
                        if (f.chk(t)) break;
                        if (visit(f)) return true;
                    }
                    if (typ(z) == P && (end >> 3) == (mover ? 2 : 5) && !(o & (bit(end + back) | bit(end - back)))) {
                        f.s[n0] = end + back;
                        f.h[n0] = P + 6 * t;
                        f.ep = n0;
                        if (!f.chk(t) && visit(f)) return true;
                    }
                }
            }
        }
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

    // Pure retraction depth test (without static_ok, matches Checkmate-Five enum.cpp)
    bool chain(int len, bool root_ep = false) const {
        if (len == 0) return true;
        return reverse([&](const Position &g) { return g.chain(len - 1, false); }, root_ep);
    }

    // Combined retraction + static_ok at every step (necessary condition for reachability)
    bool viable(int len, bool is_root = true, bool check_enemy_bishop = true) const {
        if (!static_ok(check_enemy_bishop)) return false;
        if (len == 0) return true;
        return reverse([&](const Position &g) {
            return g.viable(len - 1, false, check_enemy_bishop);
        }, is_root);
    }
};
