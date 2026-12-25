// Measure exact max quiet clock of cornerknights/pre.cpp (confirm << 149 so a7xb6 resets cleanly!)
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return B(1) << i; }
int pop(B& m) { int i = __builtin_ctzll(m); m &= m - 1; return i; }
constexpr int K = 630, Size = K * 36;
B pairs[K], jump[64];
int id[36][36], a[K], b[K], home[] = {56, 63, 0, 7}, step[] = {1, 5, 25, 125};
int get(int m, int j) { return m / step[j] % 5; }
int code0[2500], modes[2500], M;
int index4(int m, int j, int n) { return m + (n - get(m, j)) * step[j]; }
struct Loc {
    int slot[36], mask, link[4][3], lock[4][3], count[4];
    bool is_pawn[4][3];
    B adj[36], ok[2];
    void init(int m) {
        mask = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        for (int j = 0; j < 4; j++) {
            int n = get(m, j), h = home[j], pawn = h ^ 8, x = h ^ 16, f = x - 16;
            slot[32 + j] = h ^ 1;
            if (n >= 2) { mask |= 1 << j; slot[f] = pawn; }
            bool side = n == 1 || n == 3;
            if (side) slot[32 + j] = h;
            if (n == 4) slot[f] = h;
            count[j] = 0;
            auto edge = [&](int k, int d, bool p) {
                int z = count[j]++; link[j][z] = code0[index4(m, j, k)]; lock[j][z] = d; is_pawn[j][z] = p;
            };
            if (n < 2) edge(n + 2, x - 16, true);
            if (n == 0 || n == 2) edge(n + 1, 32 + j, false);
            if (side) edge(n - 1, 32 + j, false);
            if (n == 2) edge(4, f, false);
            if (n == 4) edge(2, f, false);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} w[625];
int key3(int m, int t, int u, int v) { return (m * 2 + t) * Size + u * 36 + v; }

int main() {
    fill(code0, code0 + 2500, -1);
    for (int m = 0; m < 625; m++) { modes[M] = m; code0[m] = M++; }
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int c = 0;
    for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) { a[c] = i; b[c] = j; id[i][j] = id[j][i] = c; pairs[c++] = bit(i) | bit(j); }
    for (int m = 0; m < M; m++) w[m].init(modes[m]);
    vector<uint8_t> h(M * 2 * Size, 255);
    // Max seed clock from cornerknights/removal.txt is 11!
    for (int t : {0, 1}) h[key3(0, t, id[32][33], 35)] = 11;
    int maxd0 = 0, maxd_gt0 = 0;
    for (int ma = 0; ma < 16; ma++) {
        vector<int> q;
        for (int m = 0; m < M; m++) if (w[m].mask == ma)
            for (int i = 0; i < 2 * Size; i++) if (h[m * 2 * Size + i] != 255) q.push_back(m * 2 * Size + i);
        for (size_t j = 0; j < q.size(); j++) {
            int y = q[j], v = y % 36, u = y / 36 % K, t = y / Size % 2, m = y / (2 * Size);
            int d0 = h[y];
            if (ma == 0) maxd0 = max(maxd0, d0); else maxd_gt0 = max(maxd_gt0, d0);
            auto& o = w[m]; B occ = pairs[u] | bit(v);
            auto add = [&](int MM, int U, int V, int nd, bool same) {
                int z = key3(MM, 1 - t, U, V);
                if (nd < h[z]) { h[z] = nd; if (same) q.push_back(z); }
            };
            if (t) { B dst = o.adj[v] & o.ok[1] & ~occ; while (dst) add(m, u, pop(dst), d0 + 1, true); }
            else for (int x : {a[u], b[u]}) { B dst = o.adj[x] & o.ok[0] & ~occ; while (dst) add(m, id[pop(dst)][x ^ a[u] ^ b[u]], v, d0 + 1, true); }
            for (int pp = 2 * t; pp < 2 * t + 2; pp++)
                for (int k = 0; k < o.count[pp]; k++) if (!(occ & bit(o.lock[pp][k])))
                    add(o.link[pp][k], u, v, o.is_pawn[pp][k] ? 0 : d0 + 1, !o.is_pawn[pp][k]);
        }
    }
    cout << "CK_PRE seed_clk=11 maxd_mask0=" << maxd0 << " maxd_mask>0=" << maxd_gt0 << " (all << 149!)" << endl;
}
