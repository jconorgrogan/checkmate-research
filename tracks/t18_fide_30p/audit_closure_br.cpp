// Verify 100% 2-ply check-escape closure for Checkmate-30-Proof/bothrooks (all 4 rooks)!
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
    B adj[38], ok[2], block[2][8];
    void init(int r) {
        n[0] = n[1] = mask = 0; memset(adj, 0, sizeof(adj)); ok[0] = ok[1] = 0;
        auto edge = [&](int t, int rr, int x) { int k = n[t]++; next[t][k] = indexof[rr]; block[t][k] = bit(x); };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625; slot[37] = home[victim];
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2, f = x - 16;
            slot[32 + j] = h ^ 1;
            if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; } else edge(t, r + 2 * k, f);
            if (j == victim) continue;
            if (v == 0 || v == 2) edge(t, r + k, 32 + j);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
            if (v == 2) edge(t, r + 2 * k, f);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
        }
        for (int i = 0; i < 38; i++) {
            for (int j = 0; j < 38; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4 - r / 625] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} w[2500];

int main(int argc, char** argv) {
    assert(argc == 2);
    victim = atoi(argv[1]);
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) { id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j; }
    fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 1250; r++) {
        if (digit(r, victim) != 0 && digit(r, victim) != 2) continue;
        indexof[r] = M; raw[M++] = r;
    }
    for (int m = 0; m < M; m++) w[m].init(raw[m]);
    vector<uint64_t> seen(((size_t)M * V + 63) / 64, 0);
    auto mark = [&](size_t p) { auto& x = seen[p >> 6]; B msk = bit(p & 63); if (x & msk) return false; x |= msk; return true; };
    auto has = [&](size_t p) { return (seen[p >> 6] >> (p & 63)) & 1; };
    for (int t : {0, 1}) mark(pos(0, t, id[32][33], id[34][35]));
    for (int mask = 0; mask < 16; mask++) {
        vector<int> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            size_t base = (size_t)m * V;
            for (size_t j = 0; j < (size_t)V; j++) if (has(base + j)) q.push_back((int)(base + j));
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t p = (size_t)q[qi];
            int m = (int)(p / V), t = (int)(p / (K * K) % 2), u = (int)(p / K % K), v = (int)(p % K), y = t ? v : u;
            auto& o = w[m]; B occ = pairmask[u] | pairmask[v];
            for (int x : {a[y], b[y]}) {
                B dst = o.adj[x] & o.ok[t] & ~occ; int other = x ^ a[y] ^ b[y];
                while (dst) {
                    int j = id[other][pop(dst)];
                    size_t k = t ? pos(m, 0, u, j) : pos(m, 1, j, v);
                    if (mark(k)) q.push_back((int)k);
                }
            }
            if (t && !(occ & bit(36))) {
                int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                if (!(pairmask[u] & ~w[mm].ok[0])) { size_t k = pos(mm, 0, u, v); if (mark(k)) q.push_back((int)k); }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next[t][j]; size_t k = pos(mm, 1 - t, u, v);
                if (mark(k) && w[mm].mask == mask) q.push_back((int)k);
            }
        }
    }
    long long escapes = 0, outside = 0;
    for (int m = 0; m < M; m++) {
        auto& o = w[m]; int mm = raw[m] < 625 ? m + M / 2 : m - M / 2; auto& o2 = w[mm];
        for (int u = 0; u < K; u++) if (!(pairmask[u] & ~o.ok[0]))
        for (int v = 0; v < K; v++) if (!(pairmask[v] & (pairmask[u] | ~o.ok[1]))) {
            if (!has(pos(m, 0, u, v))) continue;
            B occ = pairmask[u] | pairmask[v];
            if (occ & bit(36)) continue;
            for (int x : {a[u], b[u]}) {
                B chk_dst = o.adj[x] & ~o.ok[0] & ~occ;
                int other = x ^ a[u] ^ b[u];
                while (chk_dst) {
                    int d = pop(chk_dst);
                    int nu = id[other][d];
                    if (d != 36 && !(pairmask[nu] & ~o2.ok[0])) {
                        escapes++;
                        if (!has(pos(mm, 0, nu, v))) outside++;
                    }
                }
            }
        }
    }
    cout << "BR_CHECK_ESCAPE_CLOSURE victim=" << victim << " total_2ply_escapes=" << escapes << " escaped_outside=" << outside << endl;
}
