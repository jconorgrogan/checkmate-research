#pragma once
#include "engine.h"

#ifdef NDEBUG
#error Assertions MUST be enabled for soundness!
#endif

// Independent coordinate-based verifier (file-major indexing: a1=0, a2=1, ..., h8=63).
// Completely separate movement/attack logic from bitboard engine.h!
namespace check6 {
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

// Replays a prefix line AND independently verifies the Black-first starter-swap join!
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
    while (in >> m) a.play(m);
    return a;
}
} // namespace check6

inline Position read_prefix_game(const string &ln, int &out_clock) {
    auto a = check6::replay(ln);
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

namespace audit6 {
using check6::Board;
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

inline void ordinary(const Position &f, int j, int origin, uint64_t &edges) {
    ++edges;
    int t = 1 - f.t, v = cv(f.s[j]), a = cv(origin);
    char h = TYPES[f.h[j]];
    assert(check6::black(h) == t);
    if (h == 'P' || h == 'p') assert(v - a == (t ? -1 : 1) && v / 8 == a / 8 && v % 8 >= 1 && v % 8 <= 6);
    else assert(check6::geometric(h, a, v));
    if (h == 'K' || h == 'k') assert(!(f.rights & (3 << (t * 2))));
    assert(!(f.rights & (check6::wing(a) | check6::wing(v))));
    Board w = convert(f);
    assert(!w.b[a]);
    if (h != 'N' && h != 'n') assert(w.clear(a, v));
    for (int i = 0; i < f.n0; i++) {
        if (check6::black(TYPES[f.h[i]]) != t) assert(!w.attacks(cv(f.s[i]), w.king[t]));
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
} // namespace audit6

inline int token6(const Position &f, int j) {
    int h = f.h[j], s = f.s[j];
    return h * 16 + (typ(h) == P ? (s & 7) : (typ(h) == B ? (((s >> 3) + (s & 7)) & 1) : (f.locked(j) ? ((s & 7) + 1) : 0)));
}

inline uint64_t sig6(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = token6(f, j);
        for (int i = j; i > 2 && tags[i] < tags[i - 1]; i--) {
            swap(tags[i], tags[i - 1]);
            swap(f.s[i], f.s[i - 1]);
            swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = (uint64_t(f.n0) << 4) | uint64_t(f.rights);
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) ^ uint64_t(tags[i]); // wait: pack cleanly or hash?
    // Wait: for n0 <= 9 (7 non-kings), 7*8 = 56 bits + 4 rights bits = 60 bits -> EXACT lossless packing!
    // Include n0 via separate map or 4-bit header? Wait: tags[i] is in [16..207] (nonzero!), so packing
    // (ans << 8) + tags[i] starting from rights (0..15) is 100% injective for n0 <= 9 (<= 60 bits)!
    uint64_t exact = f.rights;
    for (int i = 2; i < f.n0; i++) exact = (exact << 8) | uint64_t(tags[i]);
    return exact;
}
