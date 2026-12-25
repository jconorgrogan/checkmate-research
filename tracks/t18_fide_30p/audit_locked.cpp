// Audit exact quiet clocks in Checkmate-30-Proof/erasure/locked.cpp and qxp.cpp
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B b(int i) { return B(1) << i; }
int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }
int H[] = {56, 63, 0, 7}, M[] = {1, 5, 25, 125};
int dig(int r, int j) { return r / M[j] % 5; }
B kn[64];
int rook(int j, int v) { return H[j] ^ (v == 4 ? 8 : v == 1 || v == 3 ? 1 : 0); }
int key(int r, int t, int x, int y) { return (((r << 1) | t) << 12) | (x << 6) | y; }
struct Cell {
    B room = 0, can[2];
    int mask = 0;
    vector<tuple<int, int, bool>> moves[2];
    int king;
};

int main() {
    for (int x = 0; x < 64; x++)
        for (int y = 0; y < 64; y++)
            if (abs(x % 8 - y % 8) * abs(x / 8 - y / 8) == 2) kn[x] |= b(y);

    long long grand_all = 0, grand_miss = 0, grand_zero = 0;
    long long grand_hist[256] = {};
    int grand_max = 0;
    long long seed_zero_A_eq_T = 0, seed_one_A_ne_T = 0;

    for (int J = 0; J < 4; J++)
    for (int D = 17; D <= 46; D++) if (D != 23 && D != 40)
    for (int z : {0, 1}) {
        int A = J / 2, C = H[J], X = C ^ 8, Y = C ^ 17, T = (D < 32), S = (T ? 8 : 48) + D % 8;
        if (S == X || S == (X ^ 1)) continue;
        int first = A, second = 1 - z;
        Cell q[1250];
        vector<uint8_t> dist(1250 * 8192, 255);
        B avoid = b(S);
        if (abs(S - D) == 16) {
            avoid |= b((S + D) / 2);
            if (D % 8 == 0 || D % 8 == 7) avoid ^= b(S);
        }
        // NOTE on seed clocks in locked.cpp:
        // "If A pushed (A == T), that rook returns BEFORE A captures (so A's pawn capture is LAST -> clock = 0!)."
        // "Otherwise (A != T), A captures first and the rook returns LAST -> clock = 1!"
        uint8_t seed_clk = (A == T) ? 0 : 1;

        for (int r = 0; r < 1250; r++) {
            if (dig(r, J) != 3) continue;
            Cell& o = q[r]; o.king = 4 - r / 625; o.mask = 0;
            B fixed = b(o.king) | b(60) | b(2) | b(5) | b(58) | b(59) | b(61) | b(C) | b(Y);
            B pawns = 0x00ff00000000ff00ULL ^ b(S) ^ b(X);
            pawns |= b(D);
            bool ok = true;
            for (int j = 0; j < 4; j++) if (j != J) {
                int p = H[j] ^ 8, i = dig(r, j);
                if (p == S) { if (i < 2) ok = false; }
                else if (i >= 2) { pawns ^= b(p); pawns |= b(H[j] ^ 16); o.mask |= 1 << j; }
            }
            if (!ok) continue;
            for (int j = 0; j < 4; j++) {
                int t = j / 2, k = dig(r, j), h = H[j], a = rook(j, k);
                fixed |= b(a);
                if (j == J) continue;
                auto link = [&](int n, bool pawn) { o.moves[t].emplace_back(r + M[j] * (n - k), pawn ? (h ^ 16) : rook(j, n), pawn); };
                link(k == 0 ? 1 : k == 1 ? 0 : k == 2 ? 3 : 2, false);
                if (k == 2) link(4, false);
                if (k <= 1) link(k + 2, true);
            }
            o.room = ~(fixed | pawns);
            o.can[0] = o.room & ~kn[o.king]; o.can[1] = o.room & ~kn[60];
            B xset = o.can[first] & ~(avoid | b(X));
            while (xset) {
                int x = pop(xset); B yset = o.can[second] & ~(avoid | b(X) | b(x));
                while (yset) {
                    int y = pop(yset);
                    bool free_w = false;
                    for (int j = 2 * (1 - A); j < 2 * (1 - A) + 2; j++) {
                        int k = dig(r, j), a = rook(j, k == 0 ? 1 : k == 1 ? 0 : k == 2 ? 3 : 2);
                        if (a != x && a != y) free_w = true;
                    }
                    if (free_w) {
                        dist[key(r, 1 - T, x, y)] = seed_clk;
                        if (seed_clk == 0) seed_zero_A_eq_T++; else seed_one_A_ne_T++;
                    }
                }
            }
        }
        // BFS per pawn mask (pawn steps reset to 0!)
        for (int pm = 0; pm < 16; pm++) {
            // Two-bucket BFS since mask starts can have dist 0 or 1!
            deque<int> q0, q1;
            for (int r = 0; r < 1250; r++) if (q[r].room && q[r].mask == pm) {
                int base = r << 13;
                for (int off = 0; off < 8192; off++) {
                    uint8_t d = dist[base + off];
                    if (d == 0) q0.push_back(base + off);
                    else if (d == 1) q1.push_back(base + off);
                }
            }
            // Merge into single BFS queue in nondecreasing order
            deque<int> bfs;
            while (!q0.empty()) { bfs.push_back(q0.front()); q0.pop_front(); }
            int cur_d = 0;
            while (!bfs.empty() || !q1.empty()) {
                if (bfs.empty() || (!q1.empty() && dist[bfs.front()] > 1)) {
                    while (!q1.empty()) { bfs.push_back(q1.front()); q1.pop_front(); }
                }
                int k = bfs.front(); bfs.pop_front();
                uint8_t d0 = dist[k];
                int y = k & 63, x = (k >> 6) & 63, t = (k >> 12) & 1, r = k >> 13;
                auto& o = q[r]; B occ = b(x) | b(y);
                auto relax = [&](int nr, int nt, int nx, int ny, uint8_t nd, bool same_mask) {
                    int nk = key(nr, nt, nx, ny);
                    if (nd < dist[nk]) {
                        dist[nk] = nd;
                        if (same_mask) bfs.push_back(nk);
                    }
                };
                if (t == first) { B a = kn[x] & o.can[t] & ~occ; while (a) relax(r, 1 - t, pop(a), y, d0 + 1, true); }
                if (t == second) { B a = kn[y] & o.can[t] & ~occ; while (a) relax(r, 1 - t, x, pop(a), d0 + 1, true); }
                if (t && !(occ & b(o.king ^ 7))) {
                    int rr = r >= 625 ? r - 625 : r + 625;
                    if ((q[rr].can[first] & b(x)) && (q[rr].can[second] & b(y))) relax(rr, 0, x, y, d0 + 1, true);
                }
                for (auto [rr, to, pawn] : o.moves[t]) if (!(occ & b(to)))
                    relax(rr, 1 - t, x, y, pawn ? 0 : d0 + 1, !pawn);
            }
        }
        for (int r = 0; r < 1250; r++) {
            auto& o = q[r]; if (!o.room) continue;
            B xset = o.can[first] & ~avoid;
            while (xset) {
                int x = pop(xset); B yset = o.can[second] & ~(avoid | b(x));
                while (yset) {
                    int y = pop(yset); grand_all++;
                    uint8_t d = dist[key(r, 1 - T, x, y)];
                    if (d == 255) grand_miss++;
                    else {
                        grand_hist[d]++;
                        if (d == 0) grand_zero++;
                        grand_max = max(grand_max, (int)d);
                    }
                }
            }
        }
    }
    cout << "LOCKED total=" << grand_all << " miss=" << grand_miss << " zero=" << grand_zero
         << " max_clk=" << grand_max << " (seeds0=" << seed_zero_A_eq_T << ", seeds1=" << seed_one_A_ne_T << ")\n";
    cout << "HIST:";
    for (int i = 0; i <= grand_max; i++) if (grand_hist[i]) cout << " " << i << ":" << grand_hist[i];
    cout << "\n";
}
