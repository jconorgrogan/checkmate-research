#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &m) { int i = __builtin_ctzll(m); m &= m - 1; return i; }
string sqn(int s) { return string(1, 'a' + s % 8) + char('1' + s / 8); }
// Copy minimal step_slashed_v2 for ONLY (2, 41) and (6, 47) to print worst-clock target states!
constexpr int K = 630, L = K * K, V = L * 2, Size = K * 36;
B pairs[K], jump[64]; int id[36][36], a[K], b[K];
int home[] = {56, 63, 0, 7}, step5[] = {1, 5, 25, 125};
int get5(int m, int j) { return m / step5[j] % 5; }
int index4(int m, int j, int n) { return m + (n - get5(m, j)) * step5[j]; }
struct Pre32 {
    int slot[36], code[64], mask, link[4][3], lock[4][3], count[4]; B adj[36], ok[2], used;
    void init(int m) {
        mask = 0; used = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        for (int j = 0; j < 4; j++) {
            int n = get5(m, j), h = home[j], pawn = h ^ 8, x = h ^ 16;
            slot[32 + j] = h ^ 1; if (n >= 2) { mask |= 1 << j; slot[x - 16] = pawn; }
            bool side = (n == 1 || n == 3); if (side) slot[32 + j] = h; if (n == 4) slot[x - 16] = h;
            count[j] = 0; auto edge = [&](int k, int d) { int z = count[j]++; link[j][z] = index4(m, j, k); lock[j][z] = d; };
            if (n < 2) edge(n + 2, x - 16); if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j); if (n == 2) edge(4, x - 16); if (n == 4) edge(2, x - 16);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]); adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} pre32[625];
struct Loc {
    int slot[36], code[64], mask, link[4][3], lock[4][3], count[4]; B adj[36], ok[2], used;
    void init(int m, int off, int col, const int *code0) {
        mask = 0; used = 0; for (int i = 0; i < 32; i++) slot[i] = 16 + i; slot[off - 16] = 48 + col;
        for (int j = 0; j < 4; j++) {
            int n = get5(m, j), h = home[j], pawn = h ^ 8, x = h ^ 16;
            int f = (col == h % 8 && j < 2) ? off - 16 : x - 16;
            slot[32 + j] = h ^ 1; if (n >= 2) { mask |= 1 << j; slot[f] = pawn; }
            bool side = (n == 1 || n == 3); if (side) slot[32 + j] = h; if (n == 4) slot[f] = h;
            count[j] = 0; auto edge = [&](int k, int d) { int z = count[j]++; link[j][z] = code0[index4(m, j, k)]; lock[j][z] = d; };
            if (n < 2 && off != x) edge(n + 2, x - 16); if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j); if (n == 2) edge(4, f); if (n == 4) edge(2, f);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]); adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
    B board(int i) const { return bit(slot[a[i]]) | bit(slot[b[i]]); }
    int idx(B z) const { int i = pop(z); return id[code[i]][code[pop(z)]]; }
};
inline int key3(int m, int t, int u, int v) { return (m * 2 + t) * Size + u * 36 + v; }

int main(int argc, char **argv) {
    assert(argc == 2);
    struct RepSeed { int raw, turn, clk; B up, lo; };
    map<pair<int,int>, vector<RepSeed>> rep;
    ifstream in(argv[1]); int j, z, kind, raw, turn, clk; B up, lo;
    while (in >> j >> z >> kind >> raw >> up >> lo >> turn >> clk) rep[{j, z}].push_back({raw, turn, clk, up, lo});
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int c = 0; for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) { a[c] = i; b[c] = j; id[i][j] = id[j][i] = c; pairs[c++] = bit(i) | bit(j); }
    for (int m = 0; m < 625; m++) pre32[m].init(m);
    vector<uint8_t> seen32((size_t)625 * V, 0);
    for (int st : {0, 1}) {
        seen32[((0 * 2 + st) * K + id[32][33]) * K + id[34][35]] |= (1 << st);
        for (int ma = 0; ma < 16; ma++) {
            vector<int> q;
            for (int m = 0; m < 625; m++) if (pre32[m].mask == ma) for (int i = 0; i < V; i++) if (seen32[(size_t)m * V + i] & (1 << st)) q.push_back(m * V + i);
            for (size_t qi = 0; qi < q.size(); qi++) {
                int idx = q[qi], m = idx / V, rem = idx % V, t = rem / L, uv = rem % L, u = uv / K, v = uv % K;
                const auto &o = pre32[m]; B occ = pairs[u] | pairs[v]; int y = t ? v : u;
                for (int x : {a[y], b[y]}) { B ds = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a[y] ^ b[y]; while (ds) { int nn = id[oth][pop(ds)], ni = ((m * 2 + (1 - t)) * K + (t ? u : nn)) * K + (t ? nn : v); if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); q.push_back(ni); } } }
                for (int p = 2 * t; p < 2 * t + 2; p++) for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) { int mm = o.link[p][k], ni = ((mm * 2 + (1 - t)) * K + u) * K + v; if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); if (pre32[mm].mask == ma) q.push_back(ni); } }
            }
        }
    }
    for (auto [src, landing] : vector<pair<int,int>>{{2, 41}, {6, 47}}) {
        int code0[625], modes[625], M = 0; fill(code0, code0 + 625, -1);
        for (int m = 0; m < 625; m++) {
            if (landing == 47 && get5(m, 1) >= 2) continue;
            modes[M] = m; code0[m] = M++;
        }
        vector<Loc> w(M); for (int m = 0; m < M; m++) w[m].init(modes[m], landing, src, code0);
        vector<uint8_t> h((size_t)M * 2 * Size, 255);
        for (auto &rs : rep[{src, landing}]) {
            int m = code0[rs.raw]; const auto &o = w[m];
            int k = key3(m, rs.turn, o.idx(rs.up), o.code[__builtin_ctzll(rs.lo)]);
            if (rs.clk < h[k]) h[k] = rs.clk;
        }
        B cm = (src == 2) ? (bit(50) | bit(42) | bit(34)) : (bit(54) | bit(45) | bit(36));
        for (int m = 0; m < M; m++) {
            int raw_m = modes[m]; const auto &o = w[m]; const auto &p32 = pre32[raw_m]; int cap = p32.code[landing];
            vector<uint8_t> r0(Size, 0);
            for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                B bu = o.board(u); if ((bu & bit(48 + src)) || (bu & ~p32.used)) continue;
                B bc = bu; int u1 = pop(bc), u2 = pop(bc), pu = id[p32.code[u1]][p32.code[u2]];
                B vv = o.ok[1] & ~pairs[u];
                while (vv) { int v = pop(vv), vsq = o.slot[v]; if (vsq == 48 + src || !(p32.used & bit(vsq))) continue; r0[u * 36 + v] = seen32[((size_t)raw_m * 2 + 0) * L + pu * K + id[p32.code[vsq]][cap]]; }
            }
            for (int u = 0; u < K; u++) if (!(o.board(u) & cm)) for (int v = 0; v < 36; v++) {
                uint8_t s1 = r0[u * 36 + v]; if (!s1 || (bit(o.slot[v]) & cm)) continue;
                if (s1 == 3) { h[key3(m, 1, u, v)] = 0; continue; }
                B nbs = o.adj[v] & o.ok[1] & ~pairs[u];
                while (nbs) { int v2 = pop(nbs); if ((r0[u * 36 + v2] & (s1 ^ 3)) && !(bit(o.slot[v2]) & cm)) { if (10 < h[key3(m, 1, u, v)]) h[key3(m, 1, u, v)] = 10; break; } }
            }
        }
        for (int ma = 0; ma < 16; ma++) {
            vector<int> buck[64];
            for (int m = 0; m < M; m++) if (w[m].mask == ma) for (int i = 0; i < 2 * Size; i++) if (h[m * 2 * Size + i] < 64) buck[h[m * 2 * Size + i]].push_back(m * 2 * Size + i);
            for (int d = 0; d < 64; d++) for (size_t qi = 0; qi < buck[d].size(); qi++) {
                int y = buck[d][qi]; if (h[y] < d) continue;
                int v = y % 36, u = y / 36 % K, t = y / Size % 2, m = y / (2 * Size); const auto &o = w[m]; B occ = pairs[u] | bit(v);
                auto relax = [&](int MM, int U, int VV) { int z = key3(MM, 1 - t, U, VV), nd = (w[MM].mask == o.mask) ? (d + 1) : 0; if (nd < h[z]) { h[z] = nd; if (w[MM].mask == o.mask) buck[nd].push_back(z); } };
                if (t) { B ds = o.adj[v] & o.ok[1] & ~occ; while (ds) relax(m, u, pop(ds)); }
                else for (int x : {a[u], b[u]}) { B ds = o.adj[x] & o.ok[0] & ~occ; while (ds) relax(m, id[pop(ds)][x ^ a[u] ^ b[u]], v); }
                for (int p = 2 * t; p < 2 * t + 2; p++) for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) relax(o.link[p][k], u, v);
            }
        }
        // Print histogram by mask and worst witness!
        int mx_by_ma[16] = {}; int best = 0; string info;
        for (int m = 0; m < M; m++) {
            const auto &o = w[m];
            for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                B vv = o.ok[1] & ~pairs[u];
                while (vv) {
                    int v = pop(vv); if ((o.board(u) | bit(o.slot[v])) & bit(48 + src)) continue;
                    int dv = h[key3(m, 1, u, v)];
                    mx_by_ma[o.mask] = max(mx_by_ma[o.mask], dv);
                    if (dv > best) {
                        best = dv; ostringstream os;
                        os << "raw=" << modes[m] << " d=(" << get5(modes[m],0) << "," << get5(modes[m],1) << "," << get5(modes[m],2) << "," << get5(modes[m],3)
                           << ") mask=" << o.mask << " U={" << sqn(o.slot[a[u]]) << "," << sqn(o.slot[b[u]]) << "} V=" << sqn(o.slot[v]);
                        info = os.str();
                    }
                }
            }
        }
        cout << "DIAG (" << src << "," << landing << ") max=" << best << " worst: " << info << "\n  by_mask:";
        for (int ma = 0; ma < 16; ma++) if (mx_by_ma[ma]) cout << " m" << ma << "=" << mx_by_ma[ma];
        cout << "\n" << flush;
    }
}
