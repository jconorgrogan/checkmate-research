// Check erasure/second.cpp:
// 1. Total valid nonchecking states vs reached states (verify how many unreached pockets exist!)
// 2. 2-ply check-escape closure (with 2-ply escape edges added, verify escaped_outside == 0 and exact MAX_CLOCK!)
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }
const int K = 703, V = K * K * 2;
B pairmask[K], jump[64];
int a[K], b[K], id[38][38], home[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125}, indexof[2500], raw[2500], M;
int digit(int m, int j) { return m / mult[j] % 5; }
inline size_t pos(int m, int t, int u, int v) { return (size_t)m * V + (size_t)t * K * K + (size_t)u * K + v; }
int d, s, l;

struct Config {
    int slot[38], n[2], next[2][8], mask;
    bool is_pawn[2][8];
    B adj[38], ok[2], block[2][8];
    void init(int r) {
        n[0] = n[1] = mask = 0; memset(adj, 0, sizeof(adj)); ok[0] = ok[1] = 0;
        auto edge = [&](int t, int rr, int x, bool p) {
            int k = n[t]++; next[t][k] = indexof[rr]; block[t][k] = bit(x); is_pawn[t][k] = p;
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625; slot[37] = s;
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = (h ^ 8) == s ? 37 : x - 16;
            slot[32 + j] = h ^ 1;
            if ((h ^ 8) == s) { assert(v >= 2); }
            else if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
            else edge(t, r + 2 * k, f, true);
            if (v == 0 || v == 2) edge(t, r + k, 32 + j, false);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j, false); }
            if (v == 2) edge(t, r + 2 * k, f, false);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f, false); }
        }
        for (int i = 0; i < 38; i++) {
            for (int j = 0; j < 38; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4 - r / 625] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} w[2500];

int main(int argc, char** argv) {
    assert(argc == 3); // d seed_clk
    d = atoi(argv[1]); int seed_clk = atoi(argv[2]);
    l = d < 32; s = (l ? 8 : 48) + d % 8;
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) { id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j; }
    fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 1250; r++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) if ((home[j] ^ 8) == s && digit(r, j) < 2) ok = false;
        if (ok) { indexof[r] = M; raw[M++] = r; }
    }
    for (int m = 0; m < M; m++) w[m].init(raw[m]);

    vector<uint8_t> dist((size_t)M * V, 255);
    for (int t : {0, 1}) dist[pos(0, t, id[32][33], id[34][35])] = seed_clk;

    int max_all = 0;
    long long reached = 0;
    for (int mask = 0; mask < 16; mask++) {
        vector<vector<int>> buckets(128);
        int cur = 128;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            size_t base = (size_t)m * V;
            for (size_t j = 0; j < (size_t)V; j++) {
                uint8_t dv = dist[base + j];
                if (dv != 255) { buckets[dv].push_back((int)(base + j)); cur = min(cur, (int)dv); }
            }
        }
        for (; cur < 128; cur++) {
            for (size_t qi = 0; qi < buckets[cur].size(); qi++) {
                size_t p = (size_t)buckets[cur][qi];
                if (dist[p] != cur) continue;
                reached++;
                max_all = max(max_all, cur);
                int m = (int)(p / V), t = (int)(p / (K * K) % 2), u = (int)(p / K % K), v = (int)(p % K), y = t ? v : u;
                auto& o = w[m]; B occ = pairmask[u] | pairmask[v];
                auto relax = [&](size_t k, int nd, bool same_mask) {
                    if (nd < dist[k]) {
                        dist[k] = (uint8_t)nd;
                        if (same_mask) { assert(nd < 128); buckets[nd].push_back((int)k); }
                    }
                };
                for (int x : {a[y], b[y]}) {
                    B dst = o.adj[x] & o.ok[t] & ~occ; int other = x ^ a[y] ^ b[y];
                    while (dst) {
                        int j = id[other][pop(dst)];
                        relax(t ? pos(m, 0, u, j) : pos(m, 1, j, v), cur + 1, true);
                    }
                }
                if (t && !(occ & bit(36))) {
                    int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                    if (!(pairmask[u] & ~w[mm].ok[0])) relax(pos(mm, 0, u, v), cur + 1, true);
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next[t][j];
                    if (o.is_pawn[t][j]) relax(pos(mm, 1 - t, u, v), 0, false);
                    else relax(pos(mm, 1 - t, u, v), cur + 1, true);
                }
                if (!t && !(occ & bit(36))) {
                    int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                    auto& o2 = w[mm];
                    for (int x : {a[u], b[u]}) {
                        B chk_dst = o.adj[x] & ~o.ok[0] & ~occ; int other = x ^ a[u] ^ b[u];
                        while (chk_dst) {
                            int dd = pop(chk_dst); int nu = id[other][dd];
                            if (dd != 36 && !(pairmask[nu] & ~o2.ok[0]))
                                relax(pos(mm, 0, nu, v), cur + 2, true);
                        }
                    }
                }
            }
            buckets[cur].clear(); buckets[cur].shrink_to_fit();
        }
    }

    // Count ALL valid nonchecking states in second.cpp with rook on pawn-home (digit == 4) vs corner (digit == 2)!
    long long valid_all = 0, unreached_all = 0, unreached_d4 = 0, escaped = 0;
    int s_wing = -1;
    for (int j = 0; j < 4; j++) if ((home[j] ^ 8) == s) s_wing = j;
    for (int m = 0; m < M; m++) {
        auto& o = w[m]; int mm = raw[m] < 625 ? m + M / 2 : m - M / 2; auto& o2 = w[mm];
        bool is_d4 = (digit(raw[m], s_wing) == 4);
        for (int u = 0; u < K; u++) if (!(pairmask[u] & ~o.ok[0]))
        for (int v = 0; v < K; v++) if (!(pairmask[v] & (pairmask[u] | ~o.ok[1]))) {
            for (int t : {0, 1}) {
                valid_all++;
                if (dist[pos(m, t, u, v)] == 255) {
                    unreached_all++;
                    if (is_d4) unreached_d4++;
                }
            }
            if (dist[pos(m, 0, u, v)] != 255) {
                B occ = pairmask[u] | pairmask[v];
                if (!(occ & bit(36))) {
                    for (int x : {a[u], b[u]}) {
                        B chk_dst = o.adj[x] & ~o.ok[0] & ~occ; int other = x ^ a[u] ^ b[u];
                        while (chk_dst) {
                            int dd = pop(chk_dst); int nu = id[other][dd];
                            if (dd != 36 && !(pairmask[nu] & ~o2.ok[0]) && dist[pos(mm, 0, nu, v)] == 255) escaped++;
                        }
                    }
                }
            }
        }
    }
    cout << "SECOND_CLOSURE d=" << d << " reached=" << reached << " valid_all=" << valid_all
         << " unreached_all=" << unreached_all << " (at_d4_rook_on_pawn_home=" << unreached_d4
         << ") MAX_CLOCK=" << max_all << " escaped_outside=" << escaped << endl;
}
