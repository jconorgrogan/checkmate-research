#pragma once
#include "engine49.h"

#ifdef NDEBUG
#error Assertions MUST be enabled for soundness!
#endif

// Independent coordinate-based verifier (file-major indexing: a1=0, a2=1, ..., h8=63).
// Completely separate movement/attack logic from bitboard engine49.h!
// Includes BOTH SA-44 Cold-Audit hardening upgrades:
//   (1) Prefix replay asserts live material (rejects dead K-vs-K / monochrome-bishop prefixes) & no legal EP at endpoint.
//   (2) audit49::ordinary checks BOTH origin rank (a % 8 in 1..6) AND destination rank (v % 8 in 1..6) for pawn steps!
namespace check49 {
inline int at(const string &w, int i = 0) {
    int a = w.at(i) - 'a', b = w.at(i + 1) - '1';
    assert(a >= 0 && a < 8 && b >= 0 && b < 8);
    return a * 8 + b;
}
inline string sq(int z) { return string(1, char('a' + z / 8)) + char('1' + z % 8); }
inline bool black(char h) { return h >= 'a' && h <= 'z'; }
inline int wing(int d) { return d == 0 ? 1 : (d == 56 ? 2 : (d == 7 ? 4 : (d == 63 ? 8 : 0))); }
inline int sgn(int i) { return (i > 0) - (i < 0); }

inline bool geometric(char h, int s, int d) {
    int f = d / 8 - s / 8, r = d % 8 - s % 8;
    if (s == d) return false;
    switch (h) {
        case 'P': return r == 1 && abs(f) == 1;
        case 'p': return r == -1 && abs(f) == 1;
        case 'N': case 'n': return abs(f * r) == 2;
        case 'B': case 'b': return abs(f) == abs(r);
        case 'R': case 'r': return f * r == 0;
        case 'Q': case 'q': return f * r == 0 || abs(f) == abs(r);
        case 'K': case 'k': return max(abs(f), abs(r)) == 1;
    }
    return false;
}

struct Board {
    char b[64]{};
    int king[2] = {32, 39}; // e1 = 4*8+0 = 32, e8 = 4*8+7 = 39
    int rights = 15, t = 0, clock = 0, plies = 0;

    bool clear(int s, int d) const {
        int hop = 8 * sgn(d / 8 - s / 8) + sgn(d % 8 - s % 8);
        for (int v = s + hop; v != d; v += hop) if (b[v]) return false;
        return true;
    }
    bool attacks(int s, int d) const {
        return geometric(b[s], s, d) && (b[s] == 'n' || b[s] == 'N' || clear(s, d));
    }
    bool check(int side) const {
        for (int j = 0; j < 64; j++) {
            if (b[j] && black(b[j]) != side && attacks(j, king[side])) return true;
        }
        return false;
    }
    bool shape(int s, int d) const {
        if (s == d || !b[s] || (b[d] && (black(b[s]) == black(b[d]) || b[d] == 'k' || b[d] == 'K'))) return false;
        if ((b[s] == 'P' || b[s] == 'p') && !b[d]) {
            int a = (b[s] == 'P') ? 1 : -1;
            return s / 8 == d / 8 && (d - s == a || (s % 8 == (a == 1 ? 1 : 6) && d - s == 2 * a && !b[s + a]));
        }
        return attacks(s, d);
    }
    bool is_dead_material() const {
        int n_other = 0, b_mask = 0;
        for (int i = 0; i < 64; i++) {
            char c = b[i];
            if (!c || c == 'K' || c == 'k') continue;
            if (c == 'B' || c == 'b') {
                b_mask |= 1 << (((i / 8) + (i % 8)) & 1);
            } else {
                n_other++;
            }
        }
        if (n_other == 0 && b_mask != 3) return true; // K vs K or monochrome bishops only!
        return false;
    }
    void play(const string &m, bool finalMate = false) {
        int s = at(m), d = at(m, 2);
        char h = b[s];
        assert(h && black(h) == t);
        clock = (!b[d] && h != 'p' && h != 'P') ? (clock + 1) : 0;
        plies++;
        assert(clock < 150 || (finalMate && clock == 150));
        if ((h == 'K' || h == 'k') && s == 32 + t * 7 && abs(s - d) == 16 && d % 8 == s % 8) {
            int a = (d < s ? 0 : 56) + t * 7, mid = (s + d) / 2;
            assert(b[a] == (t ? 'r' : 'R') && (rights & wing(a)) && clear(a, s) && !check(t));
            b[s] = 0; b[mid] = h; king[t] = mid;
            assert(!check(t));
            b[mid] = b[a]; b[a] = 0;
        } else {
            assert(shape(s, d));
        }
        rights &= ~(wing(s) | wing(d));
        if (h == 'K' || h == 'k') { king[t] = d; rights &= (t ? 3 : 12); }
        if ((h == 'P' || h == 'p') && (d % 8 == 7 || d % 8 == 0)) {
            assert(m.size() == 5 && black(m[4]) == t && string("NBRQnbrq").find(m[4]) != string::npos);
            h = m[4];
        } else {
            assert(m.size() == 4);
        }
        b[s] = 0; b[d] = h;
        assert(!check(t));
        t ^= 1;
    }
    void initial() {
        for (int f = 0; f < 8; f++) {
            b[f * 8] = "RNBQKBNR"[f];
            b[f * 8 + 1] = 'P';
            b[f * 8 + 6] = 'p';
            b[f * 8 + 7] = "rnbqkbnr"[f];
        }
    }
    bool operator==(const Board &o) const {
        return equal(b, b + 64, o.b) && t == o.t && rights == o.rights;
    }
};

// Replays a prefix line AND independently verifies:
//   - Black-first starter-swap join identity
//   - Live material (no dead monochrome-bishop positions)
//   - No legal en passant capture at endpoint
inline Board replay(const string &line) {
    istringstream in(line);
    string m;
    in >> m >> m; // skip label, read first move
    Board a; a.initial();
    Board d = a; d.t = 1;
    int x = at(m);
    assert(x % 8 == 1 && m.substr(2) == sq(x + 2));
    d.play("g8f6");
    d.play(sq(x) + sq(x + 1));
    d.play("f6g8");
    d.play(sq(x + 1) + sq(x + 2));
    a.play(m);
    assert(a == d && a.clock == d.clock);
    string last_m = m;
    while (in >> m) {
        a.play(m);
        last_m = m;
    }
    assert(!a.is_dead_material() && "Prefix ended in dead monochrome/bare-king material!");
    // Ensure no legal en passant at endpoint
    int ls = at(last_m, 0), ld = at(last_m, 2);
    char lh = a.b[ld];
    if ((lh == 'P' || lh == 'p') && abs(ld - ls) == 2 && ld / 8 == ls / 8) {
        int ep_sq = (ls + ld) / 2;
        char opp_p = (lh == 'P') ? 'p' : 'P';
        for (int df : {-1, 1}) {
            int nf = ld / 8 + df;
            if (nf < 0 || nf >= 8) continue;
            int from = nf * 8 + (ld % 8);
            if (a.b[from] == opp_p) {
                Board test = a;
                test.b[from] = 0; test.b[ld] = 0; test.b[ep_sq] = opp_p;
                assert(test.check(a.t) && "Prefix ended with legal en passant!");
            }
        }
    }
    return a;
}
} // namespace check49

inline Position read_prefix_game(const string &ln, int &out_clock) {
    auto a = check49::replay(ln);
    out_clock = a.clock;
    Position f;
    f.t = a.t;
    f.rights = a.rights;
    f.ep = -1;
    f.n0 = 2;
    for (int i = 0; i < 64; i++) {
        if (a.b[i]) {
            int z = TYPES.find(a.b[i]);
            int j = (typ(z) == K) ? col(z) : f.n0++;
            f.s[j] = (i % 8) * 8 + (i / 8);
            f.h[j] = z;
        }
    }
    assert(!f.chk(1 - f.t));
    return f;
}

namespace audit49 {
using check49::Board;
inline int cv(int s) { return (s & 7) * 8 + (s >> 3); }

inline Board convert(const Position &f) {
    Board w;
    w.t = f.t;
    w.rights = f.rights;
    for (int i = 0; i < f.n0; i++) {
        int v = cv(f.s[i]);
        assert(!w.b[v]);
        w.b[v] = TYPES[f.h[i]];
        if (i < 2) w.king[i] = v;
    }
    return w;
}

// Fast zero-memset file-major coordinate clearance check over the n0-piece list (100% independent of bitboards!)
inline bool fm_between(int s, int d, int p) {
    int sf = s / 8, sr = s % 8, df = d / 8, dr = d % 8, pf = p / 8, pr = p % 8;
    int vf = df - sf, vr = dr - sr;
    int wf = pf - sf, wr = pr - sr;
    if (vf * wr != vr * wf) return false; // not collinear
    int dot = vf * wf + vr * wr;
    int len2 = vf * vf + vr * vr;
    return dot > 0 && dot < len2;
}

inline void ordinary(const Position &f, int j, int origin, uint64_t &edges) {
    ++edges;
    int t = 1 - f.t, v = cv(f.s[j]), a = cv(origin);
    char h = TYPES[f.h[j]];
    assert(check49::black(h) == t);
    if (h == 'P' || h == 'p') {
        assert(v - a == (t ? -1 : 1) && v / 8 == a / 8 && a % 8 >= 1 && a % 8 <= 6 && v % 8 >= 1 && v % 8 <= 6);
    } else {
        assert(check49::geometric(h, a, v));
    }
    if (h == 'K' || h == 'k') assert(!(f.rights & (3 << (t * 2))));
    assert(!(f.rights & (check49::wing(a) | check49::wing(v))));
    int pcs[18];
    for (int i = 0; i < f.n0; i++) {
        pcs[i] = cv(f.s[i]);
        assert(pcs[i] != a);
    }
    if (h != 'N' && h != 'n') {
        for (int i = 0; i < f.n0; i++) {
            if (i != j) assert(!fm_between(a, v, pcs[i]));
        }
    }
    int kt = pcs[t];
    for (int i = 0; i < f.n0; i++) {
        char hi = TYPES[f.h[i]];
        if (check49::black(hi) != t) {
            if (check49::geometric(hi, pcs[i], kt)) {
                if (hi == 'N' || hi == 'n') assert(false);
                bool blocked = false;
                for (int m = 0; m < f.n0; m++) {
                    if (m != i && m != t && fm_between(pcs[i], kt, pcs[m])) { blocked = true; break; }
                }
                assert(blocked);
            }
        }
    }
}

inline void link(const Position &u, const Position &v, uint64_t &edges) {
    ++edges;
    int j = 0;
    while (j < v.n0 && u.s[j] == v.s[j]) j++;
    assert(j < v.n0);
    auto w = convert(u);
    int a = cv(u.s[j]), d = cv(v.s[j]);
    string mv = sq_str(u.s[j]) + sq_str(v.s[j]);
    if (u.h[j] != v.h[j]) mv += TYPES[v.h[j]];
    if (u.ep >= 0) {
        int victim = cv(u.s[u.ep]);
        assert(typ(u.h[j]) == P && typ(u.h[u.ep]) == P && col(u.h[u.ep]) != u.t);
        assert(victim % 8 == (u.t ? 3 : 4) && victim == d + (u.t ? 1 : -1) && !w.b[d] && w.attacks(a, d));
        w.b[d] = w.b[victim];
        w.b[victim] = 0;
    }
    if (v.ep >= 0) assert(v.ep == j && typ(u.h[j]) == P && abs(a - d) == 2);
    w.play(mv);
    assert(w == convert(v));
}
} // namespace audit49

inline int token49(const Position &f, int j) {
    int h = f.h[j], s = f.s[j];
    return h * 16 + (typ(h) == P ? (s & 7) : (typ(h) == B ? (((s >> 3) + (s & 7)) & 1) : (f.locked(j) ? ((s & 7) + 1) : 0)));
}

// Lossless injective signature packing for n0 <= 9 (<= 60 bits: 4 rights bits + 8 bits/non-king piece)
inline uint64_t sig49(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = token49(f, j);
        for (int i = j; i > 2 && tags[i] < tags[i - 1]; i--) {
            swap(tags[i], tags[i - 1]);
            swap(f.s[i], f.s[i - 1]);
            swap(f.h[i], f.h[i - 1]);
            if (f.ep == i) f.ep = i - 1;
            else if (f.ep == i - 1) f.ep = i;
        }
    }
    uint64_t exact = f.rights;
    for (int i = 2; i < f.n0; i++) exact = (exact << 8) | uint64_t(tags[i]);
    return exact;
}
