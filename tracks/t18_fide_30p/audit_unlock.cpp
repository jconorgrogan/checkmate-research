// Audit exact quiet clocks in Four-Diagonals/wave4/unlock/both.cpp
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return B(1) << i; }
int pop(B& m) { int i = __builtin_ctzll(m); m &= m - 1; return i; }
constexpr int K = 630, Size = K * 36;
B pairs[K], jump[64];
int id[36][36], a[K], b[K], dest, col, excl;
int home[] = {56, 63, 0, 7}, step[] = {1, 5, 25, 125};
int get(int m, int j) { return m / step[j] % 5; }
int protect[2], code0[2500], modes[2500], M;
int index4(int m, int j, int n) { return m + (n - get(m, j)) * step[j]; }
struct Loc {
    int fslot[2], fnext[2], slot[36], code[64], mask, blk[4], mid[4], link[4][3], lock[4][3], count[4];
    B adj[36], ok[2], used, r;
    void init(int m, int off) {
        mask = 0; r = used = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        slot[off - 16] = 48 + col;
        for (int t = 0; t < 2; t++) {
            int x = t ? 21 : 45;
            int f = (off && !t && col == 5) ? off - 16 : x - 16;
            fslot[t] = x - 16; fnext[t] = -1;
            if (m / 625 >> t & 1) { slot[f] = t ? 13 : 53; mask |= 16 << t; }
            else if (protect[t] && (t || (off != 45 && col != 5))) fnext[t] = code0[m + (625 << t)];
        }
        for (int j = 0; j < 4; j++) {
            int n = get(m, j), h = home[j], pawn = h ^ 8, x = h ^ 16;
            int f = (off && col == h % 8 && j < 2) ? off - 16 : x - 16;
            slot[32 + j] = h ^ 1;
            blk[j] = f; mid[j] = x - 16;
            if (n >= 2) { mask |= 1 << j; slot[f] = pawn; }
            bool side = n == 1 || n == 3;
            if (side) slot[32 + j] = h;
            if (n == 4) slot[f] = h;
            r |= bit(side ? h ^ 1 : n == 4 ? pawn : h);
            count[j] = 0;
            auto edge = [&](int k, int d) {
                int z = count[j]++; link[j][z] = code0[index4(m, j, k)]; lock[j][z] = d;
            };
            if (n < 2 && off != x) edge(n + 2, x - 16);
            if (protect[j / 2] == 1 + j % 2) continue;
            if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j);
            if (n == 2) edge(4, f);
            if (n == 4) edge(2, f);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]);
            adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(used) == 36);
    }
    B board(int i) { return bit(slot[a[i]]) | bit(slot[b[i]]); }
    int idx(B z) { assert(!(z & ~used)); int i = pop(z); return id[code[i]][code[pop(z)]]; }
} w[1300];
int key3(int m, int t, int u, int v) { return (m * 2 + t) * Size + u * 36 + v; }

int main(int argc, char** argv) {
    assert(argc == 4);
    int src = atoi(argv[3]), landing = atoi(argv[1]);
    int extra = src == 0 ? 2 : src == 7 ? 10 : 0;
    protect[0] = argv[2][0] - 48; protect[1] = argv[2][1] - 48;
    fill(code0, code0 + 2500, -1);
    for (int m = 0; m < 2500; m++) {
        bool valid = true;
        if (src == 0 && get(m, 0) < 2) valid = false;
        if (src == 7 && get(m, 1) < 2) valid = false;
        if (src == 5 && (m / 625 & 1)) valid = false;
        if (landing == 40 && get(m, 0) >= 2) valid = false;
        if (landing == 47 && get(m, 1) >= 2) valid = false;
        if (landing == 45 && (m / 625 & 1)) valid = false;
        for (int t = 0; t < 2; t++) {
            if (!protect[t]) { if (m / 625 >> t & 1) valid = false; }
            else { int k = get(m, t * 2 + protect[t] - 1); if (k != 0 && k != 2) valid = false; }
        }
        if (valid) { modes[M] = m; code0[m] = M++; }
    }
    dest = landing; col = src;
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int c = 0;
    for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) { a[c] = i; b[c] = j; id[i][j] = id[j][i] = c; pairs[c++] = bit(i) | bit(j); }
    for (int m = 0; m < M; m++) w[m].init(modes[m], dest);

    vector<uint8_t> h(M * 2 * Size, 255);
    string p; int j, z, kind, raw; B upper, lower;
    int cnt = 0;
    while (cin >> p >> j >> z >> kind >> raw >> upper >> lower) {
        if (p != argv[2] || z != landing || src != j) continue;
        int m = code0[raw + extra]; assert(m >= 0);
        auto& o = w[m];
        int v = o.code[__builtin_ctzll(lower)];
        for (int t : {0, 1}) h[key3(m, t, o.idx(upper), v)] = 0;
        cnt++;
    }
    assert(cnt);
    int maxd = 0;
    for (int ma = 0; ma < 64; ma++) {
        vector<int> q;
        for (int m = 0; m < M; m++) if (w[m].mask == ma)
            for (int i = 0; i < 2 * Size; i++) if (!h[m * 2 * Size + i]) q.push_back(m * 2 * Size + i);
        for (int j = 0; j < (int)q.size(); j++) {
            int y = q[j], v = y % 36, u = y / 36 % K, t = y / Size % 2, m = y / (2 * Size);
            int dep = h[y] + 1; maxd = max(maxd, dep - 1);
            auto& o = w[m];
            B occ = pairs[u] | bit(v);
            auto add = [&](int MM, int U, int V) {
                int zz = key3(MM, 1 - t, U, V);
                if (h[zz] == 255) {
                    if (w[MM].mask == o.mask) { h[zz] = dep; q.push_back(zz); }
                    else h[zz] = 0;
                }
            };
            if (t) { B dst = o.adj[v] & o.ok[1] & ~occ; while (dst) add(m, u, pop(dst)); }
            else for (int x : {a[u], b[u]}) { B dst = o.adj[x] & o.ok[0] & ~occ; while (dst) add(m, id[pop(dst)][x ^ a[u] ^ b[u]], v); }
            if (o.fnext[t] >= 0 && !(occ & bit(o.fslot[t]))) add(o.fnext[t], u, v);
            for (int pp = 2 * t; pp < 2 * t + 2; pp++)
                for (int k = 0; k < o.count[pp]; k++) if (!(occ & bit(o.lock[pp][k]))) add(o.link[pp][k], u, v);
        }
    }
    long long tot = 0, left = 0, hist[64] = {};
    int tmax = 0;
    for (int m = 0; m < M; m++) {
        auto& o = w[m];
        for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
            B vv = o.ok[1] & ~pairs[u];
            while (vv) {
                int v = pop(vv);
                if (!(modes[m] / 625 & 1) || get(modes[m], 1) != 3 || !((o.board(u) | bit(o.slot[v])) & bit(53)) || ((o.board(u) | bit(o.slot[v])) & bit(63))) continue;
                if (landing >= 40 && ((src == 0 && get(modes[m], 0) == 4) || (src == 7 && get(modes[m], 1) == 4))) continue;
                tot++;
                int d = h[key3(m, o.slot[v] == 53 ? 0 : 1, u, v)];
                if (d == 255) left++;
                else { tmax = max(tmax, d); if (d < 64) hist[d]++; }
            }
        }
    }
    cout << "UNLOCK tag=" << argv[2] << " tot=" << tot << " left=" << left << " max_graph_d=" << maxd << " max_target_d=" << tmax << " HIST:";
    for (int i = 0; i <= tmax; i++) if (hist[i]) cout << " " << i << ":" << hist[i];
    cout << "\n";
}
