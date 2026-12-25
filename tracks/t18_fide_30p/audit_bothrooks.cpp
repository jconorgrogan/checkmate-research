// Audit exact quiet clocks in Checkmate-30-Proof/bothrooks/coverage.cpp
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
int victim;

struct Config {
    int slot[38], n[2], next[2][8], mask;
    bool is_pawn[2][8];
    B adj[38], ok[2], block[2][8], land;
    void init(int r) {
        n[0] = n[1] = mask = 0;
        memset(adj, 0, sizeof(adj));
        ok[0] = ok[1] = 0;
        auto edge = [&](int t, int rr, int x, bool pawn) {
            int k = n[t]++;
            assert(k < 8 && indexof[rr] >= 0);
            next[t][k] = indexof[rr]; block[t][k] = bit(x); is_pawn[t][k] = pawn;
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625; slot[37] = home[victim];
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = x - 16;
            slot[32 + j] = h ^ 1;
            if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
            else edge(t, r + 2 * k, f, true);
            if (j == victim) {
                land = bit(37) | bit(32 + j);
                if (v >= 2) land |= bit(f);
                continue;
            }
            if (v == 0 || v == 2) edge(t, r + k, 32 + j, false);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j, false); }
            if (v == 2) edge(t, r + 2 * k, f, false);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f, false); }
        }
        B distinct = 0;
        for (int i = 0; i < 38; i++) {
            distinct |= bit(slot[i]);
            for (int j = 0; j < 38; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4 - r / 625] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(distinct) == 38);
    }
} w[2500];

int main(int argc, char** argv) {
    assert(argc == 3);
    victim = atoi(argv[1]);
    int seed_clk = atoi(argv[2]); // max seed clock for this victim (11)
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) {
        id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j;
    }
    fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 1250; r++) {
        if (digit(r, victim) != 0 && digit(r, victim) != 2) continue;
        indexof[r] = M; raw[M++] = r;
    }
    for (int m = 0; m < M; m++) w[m].init(raw[m]);

    vector<uint8_t> dist((size_t)M * V, 255);
    for (int t : {0, 1}) dist[pos(0, t, id[32][33], id[34][35])] = seed_clk;

    long long total = 0;
    int max_all = 0, max_mask0 = 0, max_maskgt0 = 0;
    for (int mask = 0; mask < 16; mask++) {
        vector<int> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            size_t base = (size_t)m * V;
            for (size_t j = 0; j < (size_t)V; j++)
                if (dist[base + j] != 255) q.push_back((int)(base + j));
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            int p = q[qi];
            uint8_t d0 = dist[p];
            total++;
            max_all = max(max_all, (int)d0);
            if (mask == 0) max_mask0 = max(max_mask0, (int)d0);
            else max_maskgt0 = max(max_maskgt0, (int)d0);
            int m = p / V, t = p / (K * K) % 2, u = p / K % K, v = p % K, y = t ? v : u;
            auto& o = w[m];
            B occ = pairmask[u] | pairmask[v];
            auto relax = [&](size_t k, uint8_t nd, bool same_mask) {
                if (nd < dist[k]) {
                    dist[k] = nd;
                    if (same_mask) q.push_back((int)k);
                }
            };
            for (int x : {a[y], b[y]}) {
                B dest = o.adj[x] & o.ok[t] & ~occ;
                int other = x ^ a[y] ^ b[y];
                while (dest) {
                    int j = id[other][pop(dest)];
                    size_t k = t ? pos(m, 0, u, j) : pos(m, 1, j, v);
                    relax(k, d0 + 1, true);
                }
            }
            if (t && !(occ & bit(36))) {
                int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                if (!(pairmask[u] & ~w[mm].ok[0]))
                    relax(pos(mm, 0, u, v), d0 + 1, true);
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next[t][j];
                size_t k = pos(mm, 1 - t, u, v);
                if (o.is_pawn[t][j]) relax(k, 0, false);
                else relax(k, d0 + 1, true);
            }
        }
    }

    int attacker = 1 - victim / 2;
    long long cands = 0, bad = 0;
    int max_target = 0;
    for (int m = 0; m < M; m++) {
        auto& o = w[m];
        for (int u = 0; u < K; u++) if (!(pairmask[u] & ~o.ok[0]))
        for (int v = 0; v < K; v++) if (!(pairmask[v] & (pairmask[u] | ~o.ok[1]))) {
            B land = (attacker ? pairmask[v] : pairmask[u]) & o.land;
            B occupied = pairmask[u] | pairmask[v];
            bool has_origin = false;
            while (land) {
                int x = pop(land);
                if (o.adj[x] & o.ok[attacker] & ~occupied) has_origin = true;
            }
            if (!has_origin) continue;
            cands++;
            uint8_t d = dist[pos(m, 1 - attacker, u, v)];
            if (d == 255) bad++;
            else max_target = max(max_target, (int)d);
        }
    }
    cout << "BOTHROOKS victim=" << victim << " seed_clk=" << seed_clk << " reached=" << total
         << " cands=" << cands << " bad=" << bad
         << " max_all=" << max_all << " (mask0=" << max_mask0 << ", mask>0=" << max_maskgt0
         << ") max_target=" << max_target << endl;
}
