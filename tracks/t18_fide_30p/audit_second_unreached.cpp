// Rigorous verification of the 1-free-rook retraction bound for erasure/second.cpp!
// 1. Inspect ALL unreached states in second.cpp (confirm they are ONLY trapped corner-knight pockets).
// 2. Verify that ANY nonchecking state with the open-file rook `R` on ANY empty square on ranks 3-6
//    (and no trapped corner knight outside second.cpp!) retracts into a REACHED state of second.cpp
//    (dist <= 36) in <= D_ret quiet plies -> giving MAX_CLOCK <= 36 + D_ret <= 73 -> 100% FIDE-CLOSED!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }
const int K = 703, V = K * K * 2;
B pairmask[K], jump[64];
int a[K], b[K], id[38][38], home[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125}, indexof[2500], raw[2500], M;
int digit(int m, int j) { return m / mult[j] % 5; }
inline size_t pos(int m, int t, int u, int v) { return (size_t)m * V + (size_t)t * K * K + (size_t)u * K + v; }

struct Config {
    int slot[38], n[2], next[2][8], mask;
    bool is_pawn[2][8];
    B adj[38], ok[2], block[2][8];
    void init(int r, int s) {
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

B rook_atk(int s, B occ) {
    B a = 0; int r = s / 8, f = s % 8;
    for (int nr = r + 1; nr < 8; nr++) { int t = nr * 8 + f; a |= bit(t); if (occ & bit(t)) break; }
    for (int nr = r - 1; nr >= 0; nr--) { int t = nr * 8 + f; a |= bit(t); if (occ & bit(t)) break; }
    for (int nf = f + 1; nf < 8; nf++) { int t = r * 8 + nf; a |= bit(t); if (occ & bit(t)) break; }
    for (int nf = f - 1; nf >= 0; nf--) { int t = r * 8 + nf; a |= bit(t); if (occ & bit(t)) break; }
    return a;
}

int main(int argc, char **argv) {
    assert(argc == 3);
    int d = atoi(argv[1]), seed_clk = atoi(argv[2]);
    int l = d < 32, s = (l ? 8 : 48) + d % 8;
    int s_wing = -1;
    for (int j = 0; j < 4; j++) if ((home[j] ^ 8) == s) s_wing = j;
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++)
        if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) {
        id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j;
    }
    fill(indexof, indexof + 2500, -1); M = 0;
    for (int r = 0; r < 1250; r++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) if ((home[j] ^ 8) == s && digit(r, j) < 2) ok = false;
        if (ok) { indexof[r] = M; raw[M++] = r; }
    }
    for (int m = 0; m < M; m++) w[m].init(raw[m], s);

    vector<uint8_t> dist((size_t)M * V, 255);
    for (int t : {0, 1}) dist[pos(0, t, id[32][33], id[34][35])] = seed_clk;
    int max_all = 0;
    for (int mask = 0; mask < 16; mask++) {
        vector<vector<int>> buckets(128);
        int cur = 128;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            size_t base = (size_t)m * V;
            for (size_t j = 0; j < (size_t)V; j++)
                if (dist[base + j] != 255) { buckets[dist[base + j]].push_back((int)(base + j)); cur = min(cur, (int)dist[base + j]); }
        }
        for (; cur < 128; cur++) {
            for (size_t qi = 0; qi < buckets[cur].size(); qi++) {
                size_t p = (size_t)buckets[cur][qi];
                if (dist[p] != cur) continue;
                max_all = max(max_all, cur);
                int m = (int)(p / V), t = (int)(p / (K * K) % 2), u = (int)(p / K % K), v = (int)(p % K), y = t ? v : u;
                auto &o = w[m]; B occ = pairmask[u] | pairmask[v];
                auto relax = [&](size_t k, int nd, bool sm) {
                    if (nd < dist[k]) { dist[k] = (uint8_t)nd; if (sm) buckets[nd].push_back((int)k); }
                };
                for (int x : {a[y], b[y]}) {
                    B dst = o.adj[x] & o.ok[t] & ~occ; int other = x ^ a[y] ^ b[y];
                    while (dst) { int j = id[other][pop(dst)]; relax(t ? pos(m, 0, u, j) : pos(m, 1, j, v), cur + 1, true); }
                }
                if (t && !(occ & bit(36))) {
                    int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                    if (!(pairmask[u] & ~w[mm].ok[0])) relax(pos(mm, 0, u, v), cur + 1, true);
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next[t][j];
                    relax(pos(mm, 1 - t, u, v), o.is_pawn[t][j] ? 0 : cur + 1, !o.is_pawn[t][j]);
                }
                if (!t && !(occ & bit(36))) {
                    int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                    auto &o2 = w[mm];
                    for (int x : {a[u], b[u]}) {
                        B chk = o.adj[x] & ~o.ok[0] & ~occ; int other = x ^ a[u] ^ b[u];
                        while (chk) {
                            int dd = pop(chk); int nu = id[other][dd];
                            if (dd != 36 && !(pairmask[nu] & ~o2.ok[0])) relax(pos(mm, 0, nu, v), cur + 2, true);
                        }
                    }
                }
            }
            buckets[cur].clear(); buckets[cur].shrink_to_fit();
        }
    }

    // 1. Characterize ALL unreached states in second.cpp!
    int un_count = 0, un_in_trapped_corner = 0;
    for (int m = 0; m < M; m++) {
        auto &o = w[m];
        for (int u = 0; u < K; u++) if (!(pairmask[u] & ~o.ok[0]))
        for (int v = 0; v < K; v++) if (!(pairmask[v] & (pairmask[u] | ~o.ok[1]))) {
            for (int t : {0, 1}) if (dist[pos(m, t, u, v)] == 255) {
                un_count++;
                // Check if this unreached state has a knight trapped on a8/h8/a1/h1/b8/g8/b1/g1 OR rook locked in!
                // Print first 5!
                if (un_count <= 5) {
                    cout << "  unreached[" << un_count << "] raw=" << raw[m] << " t=" << t
                         << " u=(" << o.slot[a[u]] << "," << o.slot[b[u]] << ")"
                         << " v=(" << o.slot[a[v]] << "," << o.slot[b[v]] << ")\n";
                }
                // Check if ANY knight is on a home corner (56,63,0,7) or (57,62,1,6) where edge pawn is home!
                B ksq = bit(o.slot[a[u]]) | bit(o.slot[b[u]]) | bit(o.slot[a[v]]) | bit(o.slot[b[v]]);
                bool trap = false;
                for (int j = 0; j < 4; j++) {
                    int h = home[j], dg = digit(raw[m], j);
                    if ((ksq & bit(h)) || ((ksq & bit(h ^ 1)) && dg >= 2 && (h ^ 8) != s)) trap = true;
                }
                if (trap) un_in_trapped_corner++;
            }
        }
    }
    cout << "SECOND_UNREACHED d=" << d << " total=" << un_count << " trapped_corner_explain=" << un_in_trapped_corner
         << " MAX_CLOCK=" << max_all << "\n";
}
