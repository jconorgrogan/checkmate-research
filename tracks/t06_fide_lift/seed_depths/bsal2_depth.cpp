#include <bits/stdc++.h>
using namespace std;
using U = uint64_t;
U bit(int i) { return U(1) << i; }
int pop(U &bits) { int i = __builtin_ctzll(bits); bits &= bits - 1; return i; }
bool jump(int x, int y) { return abs(x/8-y/8)*abs(x%8-y%8)==2; }

int main(int argc, char **argv) {
    assert(argc == 5);
    int side = atoi(argv[1]), file = argv[2][0] - 'a', step = atoi(argv[3]), reserve = atoi(argv[4]);
    int frozen = reserve ? 1 << (reserve - 1) : 0;
    auto orient = [&](int s) { return side ? s : s ^ 56; };
    int origin = orient(8 + file), through = orient(16 + file), goal = orient(8 + 8 * step + file);
    vector<int> stages;
    if (file == 1) stages = {orient(2), orient(9), orient(16)};
    if (file == 2) stages = {orient(3), orient(10), orient(17), orient(24)};
    if (file == 3) stages = {orient(2), orient(11), orient(20), orient(29), orient(38), orient(47)};
    if (file == 4) stages = {orient(3), orient(12), orient(21), orient(30), orient(39)};
    if (file == 6) stages = {orient(5), orient(14), orient(23)};
    int H = stages.size();
    vector<int> sq;
    for (int s = 16; s < 48; ++s) sq.push_back(s);
    for (int s : {57, 62, 1, 6, 5, 56, 63, 0, origin, stages[0]}) sq.push_back(s);
    int N = sq.size(), K = N*(N-1)/2, V = K*K;
    int ix[64]; fill(ix, ix + 64, -1);
    for (int x = 0; x < N; ++x) ix[sq[x]] = x;
    for (int &s : stages) s = ix[s];
    vector<int> a, b; vector<U> masks, adj(N); vector<vector<int>> pi(N, vector<int>(N));
    U safe[2]{}, rookmask[8]{};
    for (int x = 0; x < N; ++x) {
        for (int y = 0; y < N; ++y) if (jump(sq[x], sq[y])) adj[x] |= bit(y);
        for (int t = 0; t < 2; ++t) if (!jump(sq[x], t ? 60 : 4)) safe[t] |= bit(x);
        for (int y = x + 1; y < N; ++y) {
            pi[x][y] = pi[y][x] = a.size();
            a.push_back(x); b.push_back(y); masks.push_back(bit(x) | bit(y));
        }
    }
    int corner[] = {56, 63, 0}, home[] = {57, 62, 1};
    for (int r = 0; r < 8; ++r) for (int k = 0; k < 3; ++k)
        rookmask[r] |= bit(ix[(r >> k) & 1 ? home[k] : corner[k]]);
    auto key = [&](int r, int h, int stage, int t, int u, int v, int sc) {
        return (((r * sc + stage) * 2 + h) * 2 + t) * V + u*K + v;
    };
    vector<uint8_t> pre(size_t(32)*V);
    vector<uint8_t> post_d[2];
    post_d[0].assign(size_t(32)*H*V, 255);
    post_d[1].assign(size_t(32)*H*V, 255);
    vector<int> queue;
    int max_pre_depth[2] = {0, 0};
    for (int st : {1, 2}) {
        int si = st - 1;
        vector<uint8_t> pd(size_t(32)*V, 255);
        auto putp = [&](int at, int c) {
            if (c < pd[at]) { pd[at] = c; queue.push_back(at); }
        };
        int start_k = key(0, 0, 0, st == 2, pi[ix[57]][ix[62]], pi[ix[1]][ix[6]], 1);
        // 2-phase in pre too? Just track reachability + max depth before/after capture:
        putp(start_k, 0);
        // First BFS h=0
        for (size_t i = 0; i < queue.size(); ++i) {
            int k = queue[i], c = pd[k];
            int u = k/K%K, v = k%K, t = k/V%2, h = k/(2*V)%2, r = k/(4*V);
            max_pre_depth[si] = max(max_pre_depth[si], c);
            U bishop = h ? 0 : bit(ix[5]);
            U free = ~(masks[u] | masks[v] | rookmask[r] | bit(ix[origin]) | bit(stages[0]) | bishop);
            int z = t ? v : u;
            for (int x : {a[z], b[z]}) {
                U dst = adj[x] & safe[t] & (free | (t ? 0 : bishop));
                while (dst) {
                    int d = pop(dst), j = pi[a[z]^b[z]^x][d];
                    bool cap = (!h && (bit(d) & bishop));
                    int nk = key(r, h || cap, 0, 1-t, t ? u : j, t ? j : v, 1);
                    if (cap) { if (pd[nk] == 255) pd[nk] = 0; }
                    else putp(nk, c + 1);
                }
            }
            for (int q = 0; q < 3; ++q) if (((q == 2) == t) && !(bit(q) & frozen)) {
                int d = ix[(r >> q) & 1 ? corner[q] : home[q]];
                if (free & bit(d)) putp(key(r ^ (1 << q), h, 0, 1-t, u, v, 1), c + 1);
            }
            if (t == side && (free & bit(ix[goal])) && (free & bit(ix[through])))
                post_d[si][key(r, h, 0, 1-t, u, v, H)] = 0;
        }
        // Second BFS h=1 in pre
        queue.clear();
        for (int k = 0; k < (int)pd.size(); ++k) if (pd[k] == 0 && (k/(2*V)%2)==1) queue.push_back(k);
        for (size_t i = 0; i < queue.size(); ++i) {
            int k = queue[i], c = pd[k];
            int u = k/K%K, v = k%K, t = k/V%2, h = 1, r = k/(4*V);
            max_pre_depth[si] = max(max_pre_depth[si], c);
            U free = ~(masks[u] | masks[v] | rookmask[r] | bit(ix[origin]) | bit(stages[0]));
            int z = t ? v : u;
            for (int x : {a[z], b[z]}) {
                U dst = adj[x] & safe[t] & free;
                while (dst) {
                    int d = pop(dst), j = pi[a[z]^b[z]^x][d];
                    putp(key(r, 1, 0, 1-t, t ? u : j, t ? j : v, 1), c + 1);
                }
            }
            for (int q = 0; q < 3; ++q) if (((q == 2) == t) && !(bit(q) & frozen)) {
                int d = ix[(r >> q) & 1 ? corner[q] : home[q]];
                if (free & bit(d)) putp(key(r ^ (1 << q), 1, 0, 1-t, u, v, 1), c + 1);
            }
            if (t == side && (free & bit(ix[goal])) && (free & bit(ix[through])))
                post_d[si][key(r, 1, 0, 1-t, u, v, H)] = 0;
        }
        queue.clear();
    }
    // 2-phase BFS in post: first h=0 (capture seeds h=1 at clock 0!), then h=1!
    for (int si : {0, 1}) {
        // Phase 1: h == 0
        for (int k = 0; k < (int)post_d[si].size(); ++k) if (post_d[si][k] == 0 && (k/(2*V)%2)==0) queue.push_back(k);
        for (size_t i = 0; i < queue.size(); ++i) {
            int k = queue[i], c = post_d[si][k];
            int u = k/K%K, v = k%K, t = k/V%2, stage = k/(4*V)%H, r = k/(4*V*H);
            U bishop = bit(ix[5]);
            U free = ~(masks[u] | masks[v] | rookmask[r] | bit(ix[goal]) | bit(stages[stage]) | bishop);
            int z = t ? v : u;
            for (int x : {a[z], b[z]}) {
                U dst = adj[x] & safe[t] & (free | (t ? 0 : bishop));
                while (dst) {
                    int d = pop(dst), j = pi[a[z]^b[z]^x][d];
                    bool cap = (bit(d) & bishop) != 0;
                    int nk = key(r, cap ? 1 : 0, stage, 1-t, t ? u : j, t ? j : v, H);
                    if (cap) { post_d[si][nk] = 0; }
                    else if (c + 1 < post_d[si][nk]) { post_d[si][nk] = c + 1; queue.push_back(nk); }
                }
            }
            for (int q = 0; q < 3; ++q) if (((q == 2) == t) && !(bit(q) & frozen)) {
                int d = ix[(r >> q) & 1 ? corner[q] : home[q]];
                if (free & bit(d)) {
                    int nk = key(r ^ (1 << q), 0, stage, 1-t, u, v, H);
                    if (c + 1 < post_d[si][nk]) { post_d[si][nk] = c + 1; queue.push_back(nk); }
                }
            }
            if (t == side) for (int j = 0; j < H; ++j) if (j != stage) {
                U path = 0;
                for (int q = min(j, stage) + 1; q < max(j, stage); ++q) path |= bit(stages[q]);
                if ((free & (bit(stages[j]) | path)) == (bit(stages[j]) | path)) {
                    int nk = key(r, 0, j, 1-t, u, v, H);
                    if (c + 1 < post_d[si][nk]) { post_d[si][nk] = c + 1; queue.push_back(nk); }
                }
            }
        }
        queue.clear();
        // Phase 2: h == 1
        for (int k = 0; k < (int)post_d[si].size(); ++k) if (post_d[si][k] == 0 && (k/(2*V)%2)==1) queue.push_back(k);
        for (size_t i = 0; i < queue.size(); ++i) {
            int k = queue[i], c = post_d[si][k];
            int u = k/K%K, v = k%K, t = k/V%2, stage = k/(4*V)%H, r = k/(4*V*H);
            U free = ~(masks[u] | masks[v] | rookmask[r] | bit(ix[goal]) | bit(stages[stage]));
            int z = t ? v : u;
            for (int x : {a[z], b[z]}) {
                U dst = adj[x] & safe[t] & free;
                while (dst) {
                    int d = pop(dst), j = pi[a[z]^b[z]^x][d];
                    int nk = key(r, 1, stage, 1-t, t ? u : j, t ? j : v, H);
                    if (c + 1 < post_d[si][nk]) { post_d[si][nk] = c + 1; queue.push_back(nk); }
                }
            }
            for (int q = 0; q < 3; ++q) if (((q == 2) == t) && !(bit(q) & frozen)) {
                int d = ix[(r >> q) & 1 ? corner[q] : home[q]];
                if (free & bit(d)) {
                    int nk = key(r ^ (1 << q), 1, stage, 1-t, u, v, H);
                    if (c + 1 < post_d[si][nk]) { post_d[si][nk] = c + 1; queue.push_back(nk); }
                }
            }
            if (t == side) for (int j = 0; j < H; ++j) if (j != stage) {
                U path = 0;
                for (int q = min(j, stage) + 1; q < max(j, stage); ++q) path |= bit(stages[q]);
                if ((free & (bit(stages[j]) | path)) == (bit(stages[j]) | path)) {
                    int nk = key(r, 1, j, 1-t, u, v, H);
                    if (c + 1 < post_d[si][nk]) { post_d[si][nk] = c + 1; queue.push_back(nk); }
                }
            }
        }
        queue.clear();
    }
    int max_c[2] = {0, 0};
    long long paired[2] = {0, 0}, miss[2] = {0, 0};
    int t = 1 - side;
    for (int h : {0, 1}) for (int r = 0; r < 8; ++r) if (!(r & frozen)) {
        U block = rookmask[r] | bit(ix[origin]) | bit(ix[through]) | bit(ix[goal]) | bit(stages[0]) | (h ? 0 : bit(ix[5]));
        for (int u = 0; u < K; ++u) if (!(masks[u] & (block | ~safe[0])))
        for (int v = 0; v < K; ++v) if (!(masks[v] & (block | masks[u] | ~safe[1]))) {
            int k = key(r, h, 0, t, u, v, H);
            int d0 = post_d[0][k], d1 = post_d[1][k];
            if (d0 < 255 && d1 < 255) { paired[h]++; max_c[h] = max(max_c[h], max(d0, d1)); }
            else miss[h]++;
        }
    }
    cout << "bsal2 " << side << " " << argv[2] << " " << step << " " << reserve
         << " paired_h1=" << paired[1] << " miss_h1=" << miss[1]
         << " max_c_h0=" << max_c[0] << " max_c_h1=" << max_c[1]
         << " max_pre=" << max(max_pre_depth[0], max_pre_depth[1]) << "\n";
}
