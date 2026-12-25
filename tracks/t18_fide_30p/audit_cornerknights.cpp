// Audit exact quiet clocks in Checkmate-30-Proof/cornerknights (pre + post)
// AND check d==0 seed coverage + free-rook quiet-closed extension!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int s) { return 1ULL << s; }
int pop(B& b) { int s = __builtin_ctzll(b); b &= b - 1; return s; }
int corner[] = {56, 63, 0, 7}, width[] = {1, 5, 25, 125}, king[] = {60, 4};
B jump[64];
int digit(int m, int j) { return m / width[j] % 5; }
struct State { int m, t, a, b; };
int key(State s) { return (((s.m * 2 + s.t) * 64 + s.a) * 64 + s.b); }

int main(int argc, char** argv) {
    assert(argc == 3);
    int wing = atoi(argv[1]), mixed = atoi(argv[2]);
    int C = corner[wing], Y = (C ^ 16) ^ 1;
    B free_sq[625] = {};
    int pmask[625] = {};
    vector<tuple<int, int, bool>> steps[625][2];
    for (int a = 0; a < 64; a++)
        for (int b = 0; b < 64; b++)
            if (abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2) jump[a] |= bit(b);
    for (int m = 0; m < 625; m++) {
        if (digit(m, wing) >= 3) continue;
        B fixed = 0xffff00000000ffffULL;
        for (int j = 0; j < 4; j++) fixed &= ~(bit(corner[j]) | bit(corner[j] ^ 1) | bit(corner[j] ^ 8));
        for (int j = 0; j < 4; j++) {
            int d = digit(m, j), c = corner[j], rx = d == 4 || (j == wing && d == 2) ? c ^ 8 : d % 2 ? c ^ 1 : c;
            fixed |= bit(rx);
            if (j == wing) fixed |= bit(Y);
            else {
                fixed |= bit(c ^ (d < 2 ? 8 : 16));
                if (d >= 2) pmask[m] |= 1 << j;
            }
            auto edge = [&](int nd, int dest, bool pawn) {
                steps[m][j / 2].emplace_back(m + (nd - d) * width[j], dest, pawn);
            };
            if (j == wing) {
                if (d == 0) { edge(1, c ^ 1, false); edge(2, c ^ 8, false); }
                if (d == 1) edge(0, c, false);
                if (d == 2) edge(0, c, false);
            } else {
                if (d < 2) edge(d + 2, c ^ 16, true);
                if (d == 0 || d == 2) edge(d + 1, c ^ 1, false);
                if (d == 1 || d == 3) edge(d - 1, c, false);
                if (d == 2) edge(4, c ^ 8, false);
                if (d == 4) edge(2, c, false);
            }
        }
        free_sq[m] = ~fixed;
    }

    vector<uint8_t> dist(625 * 2 * 64 * 64, 255);
    int m, t; B u, l;
    long long seeds = 0;
    while (cin >> m >> t >> u >> l) {
        if (mixed) {
            if (t != 1 || !(u & bit(Y ^ 56))) continue;
            m = m / 25 + (m % 25) * 25;
            if (digit(m, wing) > 1) continue;
            u = __builtin_bswap64(u) & ~bit(Y);
            l = __builtin_bswap64(l);
            int aa = pop(l), bb = pop(u);
            int k = key({m, 1, aa, bb});
            if (dist[k] == 255) { dist[k] = 0; seeds++; }
        } else {
            if (t != 0 || l != bit(Y) || digit(m, wing) > 1) continue;
            int aa = pop(u), bb = pop(u);
            if (aa > bb) swap(aa, bb);
            int k = key({m, 1, aa, bb});
            if (dist[k] == 255) { dist[k] = 0; seeds++; }
        }
    }

    int max_noncheck = 0;
    for (int pm = 0; pm < 16; pm++) {
        deque<State> q;
        for (int mm = 0; mm < 625; mm++) if (digit(mm, wing) < 3 && pmask[mm] == pm) {
            for (int tt : {0, 1})
            for (B as = free_sq[mm]; as; ) {
                int a = pop(as);
                for (B bs = free_sq[mm] & ~bit(a); bs; ) {
                    int b = pop(bs);
                    if (!mixed && a > b) continue;
                    if (dist[key({mm, tt, a, b})] == 0) q.push_back({mm, tt, a, b});
                }
            }
        }
        while (!q.empty()) {
            auto s = q.front(); q.pop_front();
            uint8_t d0 = dist[key(s)];
            max_noncheck = max(max_noncheck, (int)d0);
            auto [mm, tt, a, b] = s;
            auto relax = [&](State ns, uint8_t nd, bool same_mask) {
                if (!mixed && ns.a > ns.b) swap(ns.a, ns.b);
                if (!(free_sq[ns.m] & bit(ns.a)) || !(free_sq[ns.m] & bit(ns.b)) || ns.a == ns.b) return;
                if (jump[king[1]] & bit(ns.a)) return;
                if (jump[king[mixed ? 0 : 1]] & bit(ns.b)) return;
                int kk = key(ns);
                if (nd < dist[kk]) {
                    dist[kk] = nd;
                    if (same_mask) q.push_back(ns);
                }
            };
            if (!tt || mixed) {
                auto mv = [&](int src, int other, int which) {
                    B dst = jump[src] & free_sq[mm] & ~bit(other) & ~jump[king[1 - tt]];
                    while (dst) {
                        int dd = pop(dst);
                        if (which == 0) relax({mm, 1 - tt, dd, other}, d0 + 1, true);
                        else relax({mm, 1 - tt, other, dd}, d0 + 1, true);
                    }
                };
                if (!tt) mv(a, b, 0);
                if (mixed ? tt == 1 : tt == 0) mv(b, a, 1);
            }
            for (auto [nmm, dd, pawn] : steps[mm][tt]) if (dd != a && dd != b)
                relax({nmm, 1 - tt, a, b}, pawn ? 0 : d0 + 1, !pawn);
        }
    }

    long long d0_tot = 0, d0_zero = 0, d1_tot = 0, d1_zero = 0, miss = 0;
    int d0_max = 0, d1_max = 0;
    long long d0_hist[64] = {}, d1_hist[64] = {};
    for (int mm = 0; mm < 625; mm++) if (digit(mm, wing) < 2)
        for (B as = free_sq[mm]; as; ) {
            int a = pop(as);
            for (B bs = free_sq[mm] & ~bit(a); bs; ) {
                int b = pop(bs);
                if (!mixed && a > b) continue;
                for (int tt = 0; tt < 2; tt++) {
                    if (tt == 0 && !mixed) continue;
                    int dg = digit(mm, wing);
                    if (dg == 1 && a != C && b != C) continue;
                    if (dg == 0 && tt != 1) continue;
                    if ((tt == 0 && (bit(a) & jump[king[1]])) ||
                        (tt == 1 && mixed && (bit(b) & jump[king[0]]))) continue;
                    bool checked = tt == 0 ? (mixed && (bit(b) & jump[king[0]])) : ((bit(a) | (!mixed ? bit(b) : 0)) & jump[king[1]]);
                    int best = dist[key({mm, tt, a, b})];
                    if (checked) {
                        if (dg == 0) continue;
                        B chk = (tt == 0 ? bit(b) : bit(a) | (!mixed ? bit(b) : 0)) & jump[king[tt]];
                        if (__builtin_popcountll(chk) != 1) continue;
                        int cc = pop(chk);
                        B back = jump[cc] & free_sq[mm] & ~(bit(a) | bit(b) | bit(C)) & ~jump[king[tt]];
                        if (!back) continue;
                        while (back) {
                            int e = pop(back), aa = a == cc ? e : a, bb = b == cc ? e : b;
                            if (!mixed && aa > bb) swap(aa, bb);
                            int dd = dist[key({mm, 1 - tt, aa, bb})];
                            if (dd < 255) best = min(best, dd + 1);
                        }
                    }
                    if (best == 255) { miss++; continue; }
                    if (dg == 0) {
                        d0_tot++; if (best == 0) d0_zero++; d0_max = max(d0_max, best);
                        if (best < 64) d0_hist[best]++;
                    } else {
                        d1_tot++; if (best == 0) d1_zero++; d1_max = max(d1_max, best);
                        if (best < 64) d1_hist[best]++;
                    }
                }
            }
        }
    cout << "CORNERKNIGHTS wing=" << wing << " mixed=" << mixed << " seeds=" << seeds
         << " max_noncheck=" << max_noncheck << " miss=" << miss
         << " | d0(Rb8xa8): tot=" << d0_tot << " zero=" << d0_zero << " max=" << d0_max
         << " | d1(trapped): tot=" << d1_tot << " zero=" << d1_zero << " max=" << d1_max << "\n";
    cout << "  d0_hist:"; for (int i = 0; i <= d0_max; i++) if (d0_hist[i]) cout << " " << i << ":" << d0_hist[i];
    cout << " | d1_hist:"; for (int i = 0; i <= d1_max; i++) if (d1_hist[i]) cout << " " << i << ":" << d1_hist[i];
    cout << "\n";
}
