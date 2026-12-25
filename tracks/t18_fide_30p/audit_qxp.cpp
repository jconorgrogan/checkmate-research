// Audit exact quiet clocks in Checkmate-30-Proof/erasure/qxp.cpp (32 diagonals) and wide.cpp (4 diagonals)
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }
const int K = 666, V = K * 37 * 2;
B pairmask[K], jump[64];
int a[K], b[K], id[37][37], home[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125}, indexof[2500], raw[2500], M;
int digit(int m, int j) { return m / mult[j] % 5; }
int pos(int m, int t, int u, int v) { return m * V + t * K * 37 + u * 37 + v; }

struct Config {
    int slot[37], n[2], next[2][8], mask;
    bool is_pawn[2][8];
    B adj[37], ok[2], block[2][8], land;
    void init(int r, int d, int s, int l) {
        n[0] = n[1] = mask = 0;
        memset(adj, 0, sizeof(adj));
        ok[0] = ok[1] = 0;
        auto edge = [&](int t, int rr, int x, bool pawn) {
            int k = n[t]++;
            assert(k < 8 && indexof[rr] >= 0);
            next[t][k] = indexof[rr]; block[t][k] = bit(x); is_pawn[t][k] = pawn;
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625;
        slot[d - 16] = s;
        land = bit(d - 16);
        if (abs(d - s) > 10) land = bit((s + (l ? 8 : -8)) - 16);
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = (h ^ 8) == s ? d - 16 : x - 16;
            slot[32 + j] = h ^ 1;
            if ((h ^ 8) == s) {
                assert(v >= 2);
            } else if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
            else if (x != d) edge(t, r + 2 * k, f, true);
            if (v == 0 || v == 2) edge(t, r + k, 32 + j, false);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j, false); }
            if (v == 2) edge(t, r + 2 * k, f, false);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f, false); }
        }
        B distinct = 0;
        for (int i = 0; i < 37; i++) {
            distinct |= bit(slot[i]);
            for (int j = 0; j < 37; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4 - r / 625] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(distinct) == 37);
    }
    B board(int u) { return bit(slot[a[u]]) | bit(slot[b[u]]); }
} w[2500];

int main(int argc, char** argv) {
    assert(argc == 4); // d s wide_flag(0/1)
    int d = atoi(argv[1]), s = atoi(argv[2]), is_wide = atoi(argv[3]);
    int l = d < 32, org = abs(d - s) > 10 ? s + (l ? 8 : -8) : s;
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j;
    }
    fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 1250; r++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) if ((home[j] ^ 8) == s && digit(r, j) < 2) ok = false;
        for (int j = 0; j < 4; j++) if ((home[j] ^ 16) == d && digit(r, j) >= 2) ok = false;
        if (ok) { indexof[r] = M; raw[M++] = r; }
    }
    for (int m = 0; m < M; m++) w[m].init(raw[m], d, s, l);

    // Every seed in qxp.cpp / wide.cpp ends IMMEDIATELY on Nxd1 (a CAPTURE -> clock = 0!)
    vector<uint8_t> dist((size_t)M * V, 255);
    long long seeds = 0;
    for (int m = 0; m < M; m++) {
        auto& o = w[m]; int r = raw[m];
        if (r >= 625) continue;
        int blocked = -1;
        for (int k = 0; k < 4; k++) if ((home[k] ^ 8) == org) {
            if (digit(r, k) == 4) blocked = -2;
            else if (digit(r, k) == 3) blocked = 32 + k;
        }
        if (blocked == -2) continue;
        for (int u = 0; u < K; u++) for (int v = 0; v < 37; v++) {
            B U = l ? bit(v) : pairmask[u], L = l ? pairmask[u] : bit(v);
            B occ = U | L;
            if (!(U & bit(36)) || (U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1]) || (occ & o.land) || (blocked >= 0 && (occ & bit(blocked)))) continue;
            B used = o.board(u) | bit(o.slot[v]);
            if (((used | bit(d)) & bit(18)) && ((used | bit(d)) & bit(20))) continue;
            if (!l && (used & bit(digit(r, 2) == 4 ? 0 : o.slot[34])) && (used & bit(digit(r, 3) == 4 ? 7 : o.slot[35]))) continue;
            dist[pos(m, 1, u, v)] = 0;
            seeds++;
        }
    }

    int max_all = 0;
    for (int mask = 0; mask < 16; mask++) {
        vector<int> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            for (int j = m * V; j < (m + 1) * V; j++) if (dist[j] == 0) q.push_back(j);
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            int p = q[qi];
            uint8_t d0 = dist[p];
            max_all = max(max_all, (int)d0);
            int m = p / V, t = p / (K * 37) % 2, u = p / 37 % K, v = p % 37, y = t == l ? u : v;
            auto& o = w[m];
            B occ = pairmask[u] | bit(v);
            auto relax = [&](int k, uint8_t nd, bool same_mask) {
                if (nd < dist[k]) { dist[k] = nd; if (same_mask) q.push_back(k); }
            };
            if (t == l) for (int x : {a[y], b[y]}) {
                B dest = o.adj[x] & o.ok[t] & ~occ;
                int other = x ^ a[y] ^ b[y];
                while (dest) {
                    int j = id[other][pop(dest)], k = t ? pos(m, 0, j, v) : pos(m, 1, j, v);
                    relax(k, d0 + 1, true);
                }
            } else {
                B dest = o.adj[v] & o.ok[t] & ~occ;
                while (dest) relax(pos(m, 1 - t, u, pop(dest)), d0 + 1, true);
            }
            if (t && !(occ & bit(36))) {
                int mm = raw[m] < 625 ? m + M / 2 : m - M / 2;
                if (!((l ? bit(v) : pairmask[u]) & ~w[mm].ok[0]))
                    relax(pos(mm, 0, u, v), d0 + 1, true);
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next[t][j], k = pos(mm, 1 - t, u, v);
                if (o.is_pawn[t][j]) relax(k, 0, false);
                else relax(k, d0 + 1, true);
            }
        }
    }

    long long cands = 0, bad = 0, zero = 0, hist[64] = {};
    int max_t = 0;
    for (int m = 0; m < M; m++) {
        auto& o = w[m]; int r = raw[m]; bool skip = false;
        for (int k = 0; k < 4; k++) if ((home[k] ^ 8) == org && digit(r, k) == 4) skip = true;
        if (skip) continue;
        for (int u = 0; u < K; u++) for (int v = 0; v < 37; v++) {
            B U = l ? bit(v) : pairmask[u], L = l ? pairmask[u] : bit(v);
            if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
            if (!is_wide && ((U | L) & o.land)) continue;
            cands++;
            uint8_t dd = dist[pos(m, 1 - l, u, v)];
            if (dd == 255) bad++;
            else {
                if (dd == 0) zero++;
                max_t = max(max_t, (int)dd);
                if (dd < 64) hist[dd]++;
            }
        }
    }
    cout << (is_wide ? "WIDE" : "QXP") << " d=" << d << " s=" << s << " seeds=" << seeds
         << " cands=" << cands << " bad=" << bad << " zero=" << zero << " max_t=" << max_t << " max_all=" << max_all << " HIST:";
    for (int i = 0; i <= max_t; i++) if (hist[i]) cout << " " << i << ":" << hist[i];
    cout << "\n";
}
