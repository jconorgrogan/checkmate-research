// Module 5A: Q + Q + C + first ordinary advance D (J in {0:a8, 1:h8}; a1/h1 by J-symmetry!).
// Both Qd1 and Qd8 missing (kl in {0,1}, ku in {0,1} => 2500 configs).
// Seeded from Checkmate-30's proven zero-residual Q+Q+D theorem (qq/full.cpp + repair.cpp + loop.py)!
#ifdef NDEBUG
#error assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B b(int i) { return B(1) << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

int H[4] = {56, 63, 0, 7}, M_mul[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return (r % 625) / M_mul[j] % 5; }
B kn[64];
static inline int rook_sq(int j, int v) { return H[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0); }
static inline int key_st(int r, int t, int x, int y) { return (((r << 1) | t) << 12) | (x << 6) | y; }

struct Cell {
    B room = 0, can[2] = {0, 0};
    vector<pair<int, int>> moves[2];
    int kl = 0, ku = 0, lk = 4, uk = 60;
};

int64_t total_all = 0, total_miss = 0;

void run(int J, int D, int z) {
    // J in {0:a8, 1:h8} => A = 0 (Upper edge pawn captured Lower knight on Y = b6/g6).
    int A = 0, C = H[J], X = C ^ 8, Y = C ^ 17;
    int T = (D < 32); // 0 = Upper pushed D, 1 = Lower pushed D
    int S = (T ? 8 : 48) + D % 8;
    if (S == X || S == (X ^ 1)) return;
    int first = A, second = 1 - z; // free knight x has color A=0; free knight y has color 1-z

    vector<Cell> q(2500);
    vector<uint8_t> seen(2500 * 8192, 0);
    vector<int> v;
    v.reserve(2000000);
    auto add = [&](int r, int t, int x, int y) {
        int k = key_st(r, t, x, y);
        if (!seen[k]) { seen[k] = 1; v.push_back(k); }
    };

    B avoid = b(S);
    if (abs(S - D) == 16) {
        avoid |= b((S + D) / 2);
        if (D % 8 == 0 || D % 8 == 7) avoid ^= b(S);
    }

    for (int r = 0; r < 2500; r++) {
        if (dig(r, J) != 3) continue; // pawn X displaced (v>=2), rook on C^1 (v==3)
        Cell &o = q[r];
        int kstate = r / 625;
        o.kl = kstate & 1;
        o.ku = (kstate >> 1) & 1;
        o.lk = 4 - o.kl;
        o.uk = 60 - o.ku;
        B fixed = b(o.lk) | b(o.uk) | b(2) | b(5) | b(58) | b(61) | b(C) | b(Y);
        B pawns = (0x00ff00000000ff00ULL ^ b(S) ^ b(X)) | b(D);
        bool ok = true;
        for (int j = 0; j < 4; j++) if (j != J) {
            int p = H[j] ^ 8, i = dig(r, j);
            if (p == S) { if (i < 2) ok = false; }
            else if (i >= 2) { pawns ^= b(p); pawns |= b(H[j] ^ 16); }
        }
        if (!ok) continue;
        for (int j = 0; j < 4; j++) {
            int t = j / 2, k = dig(r, j), h = H[j], a = rook_sq(j, k);
            assert(!((fixed | pawns) & b(a)));
            fixed |= b(a);
            if (j == J) continue;
            auto link = [&](int n) { o.moves[t].push_back({r + M_mul[j] * (n - k), rook_sq(j, n)}); };
            link(k == 0 ? 1 : k == 1 ? 0 : k == 2 ? 3 : 2);
            if (k == 2) link(4);
            if (k <= 1) o.moves[t].push_back({r + M_mul[j] * 2, h ^ 16});
        }
        o.room = ~(fixed | pawns);
        assert(__builtin_popcountll(o.room) == 37);
        o.can[0] = o.room & ~kn[o.lk]; // Upper knight safe vs Lower king
        o.can[1] = o.room & ~kn[o.uk]; // Lower knight safe vs Upper king
        assert(!(kn[z ? o.uk : o.lk] & b(C)) && !(kn[o.uk] & b(Y)));

        // Seed from zero-residual Q+Q+D: restore X on a7/h7 and Lower knight on Y=b6/g6.
        // Note: Y is never in avoid (Y is rank 6 on b/g, S is rank 7/2, middle of double is rank 6/3;
        // wait: could D be b2-b4? middle is b3, not b6! Could D be b7-b5? skipped because S == X^1!
        // Could D be a7/h7? skipped! Could D be b6/g6? skipped because S == X^1!).
        assert(!(avoid & b(Y)));
        B xset = o.can[first] & ~(avoid | b(X));
        while (xset) {
            int x = pop(xset);
            B yset = o.can[second] & ~(avoid | b(X) | b(x));
            while (yset) {
                int y = pop(yset);
                // Opponent of A (Lower, j in {2, 3}) returns a rook from its alternate (or switches Lower king!).
                bool free_wait = false;
                for (int j : {2, 3}) {
                    int k = dig(r, j), a = rook_sq(j, k == 0 ? 1 : k == 1 ? 0 : k == 2 ? 3 : 2);
                    if (a != x && a != y) { free_wait = true; break; }
                }
                if (free_wait) add(r, 1 - T, x, y);
            }
        }
    }

    size_t seeds = v.size();
    for (size_t i = 0; i < v.size(); i++) {
        int k = v[i], y = k & 63, x = (k >> 6) & 63, t = (k >> 12) & 1, r = k >> 13;
        const auto &o = q[r];
        B occ = b(x) | b(y);
        if (t == first) { B a = kn[x] & o.can[t] & ~occ; while (a) add(r, 1 - t, pop(a), y); }
        if (t == second) { B a = kn[y] & o.can[t] & ~occ; while (a) add(r, 1 - t, x, pop(a)); }
        // Lower king switch (t == 1)
        if (t == 1 && !(occ & b(o.lk ^ 7))) {
            int rr = (((r / 625) ^ 1) * 625) + (r % 625);
            if ((q[rr].can[first] & b(x)) && (q[rr].can[second] & b(y))) add(rr, 0, x, y);
        }
        // Upper king switch (t == 0)
        if (t == 0 && !(occ & b(o.uk ^ 7))) {
            int rr = (((r / 625) ^ 2) * 625) + (r % 625);
            if ((q[rr].can[first] & b(x)) && (q[rr].can[second] & b(y))) add(rr, 1, x, y);
        }
        for (auto [rr, to] : o.moves[t]) if (!(occ & b(to))) add(rr, 1 - t, x, y);
    }

    int64_t all = 0, miss = 0;
    for (int r = 0; r < 2500; r++) {
        const auto &o = q[r];
        if (!o.room) continue;
        B xset = o.can[first] & ~avoid;
        while (xset) {
            int x = pop(xset);
            B yset = o.can[second] & ~(avoid | b(x));
            while (yset) {
                int y = pop(yset);
                all++;
                if (!seen[key_st(r, 1 - T, x, y)]) {
                    miss++;
                    if (miss <= 2000) cerr << J << " " << D << " " << z << " " << r << " " << x << " " << y << "\n";
                }
            }
        }
    }
    total_all += all;
    total_miss += miss;
    if (miss > 0)
        cout << "qqc_locked J=" << J << " D=" << D << " z=" << z
             << " seeds=" << seeds << " reached=" << v.size() << " all=" << all << " miss=" << miss << endl;
}

int main() {
    for (int x = 0; x < 64; x++)
        for (int y = 0; y < 64; y++)
            if (abs(x % 8 - y % 8) * abs(x / 8 - y / 8) == 2) kn[x] |= b(y);
    for (int j : {0, 1})
        for (int d = 17; d <= 46; d++)
            if (d != 23 && d != 40)
                for (int z : {0, 1}) run(j, d, z);
    cout << "qqc_locked SUMMARY total_all=" << total_all << " total_miss=" << total_miss << endl;
    return total_miss != 0;
}
