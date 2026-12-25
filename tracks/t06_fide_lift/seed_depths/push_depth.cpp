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
    int stage0 = orient(3);
    vector<int> sq;
    for (int s = 16; s < 48; ++s) sq.push_back(s);
    for (int s : {57, 62, 1, 6, 5, 56, 63, 0, origin, stage0}) sq.push_back(s);
    int N = sq.size(), K = N*(N-1)/2, V = K*K;
    int ix[64]; fill(ix, ix + 64, -1);
    for (int x = 0; x < N; ++x) ix[sq[x]] = x;
    int s0 = ix[stage0];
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
    auto key = [&](int r, int h, int t, int u, int v) {
        return ((r * 2 + h) * 2 + t) * V + u*K + v;
    };
    vector<uint8_t> post_d[2];
    post_d[0].assign(size_t(32)*V, 255);
    post_d[1].assign(size_t(32)*V, 255);
    auto run_layer = [&](vector<uint8_t> &seen, int block_pawn, vector<uint8_t> *next_push1, int target1, vector<uint8_t> *next_push2, int target2) {
        vector<int> q;
        // Phase h=0
        for (int k = 0; k < (int)seen.size(); ++k) if (seen[k] == 0 && (k/(2*V)%2)==0) q.push_back(k);
        for (size_t i = 0; i < q.size(); ++i) {
            int k = q[i], c = seen[k];
            int u = k/K%K, v = k%K, t = k/V%2, r = k/(4*V);
            U bishop = bit(ix[5]);
            U free = ~(masks[u] | masks[v] | rookmask[r] | bit(ix[block_pawn]) | bit(s0) | bishop);
            int z = t ? v : u;
            for (int x : {a[z], b[z]}) {
                U dst = adj[x] & safe[t] & (free | (t ? 0 : bishop));
                while (dst) {
                    int d = pop(dst), j = pi[a[z]^b[z]^x][d];
                    bool cap = (bit(d) & bishop) != 0;
                    int nk = key(r, cap ? 1 : 0, 1-t, t ? u : j, t ? j : v);
                    if (cap) seen[nk] = 0;
                    else if (c + 1 < seen[nk]) { seen[nk] = c + 1; q.push_back(nk); }
                }
            }
            for (int qk = 0; qk < 3; ++qk) if (((qk == 2) == t) && !(bit(qk) & frozen)) {
                int d = ix[(r >> qk) & 1 ? corner[qk] : home[qk]];
                if (free & bit(d)) {
                    int nk = key(r ^ (1 << qk), 0, 1-t, u, v);
                    if (c + 1 < seen[nk]) { seen[nk] = c + 1; q.push_back(nk); }
                }
            }
            if (next_push1 && t == side && (free & bit(ix[target1]))) (*next_push1)[key(r, 0, 1-t, u, v)] = 0;
            if (next_push2 && t == side && (free & bit(ix[target2])) && (free & bit(ix[target1]))) (*next_push2)[key(r, 0, 1-t, u, v)] = 0;
        }
        q.clear();
        // Phase h=1
        for (int k = 0; k < (int)seen.size(); ++k) if (seen[k] == 0 && (k/(2*V)%2)==1) q.push_back(k);
        for (size_t i = 0; i < q.size(); ++i) {
            int k = q[i], c = seen[k];
            int u = k/K%K, v = k%K, t = k/V%2, r = k/(4*V);
            U free = ~(masks[u] | masks[v] | rookmask[r] | bit(ix[block_pawn]) | bit(s0));
            int z = t ? v : u;
            for (int x : {a[z], b[z]}) {
                U dst = adj[x] & safe[t] & free;
                while (dst) {
                    int d = pop(dst), j = pi[a[z]^b[z]^x][d];
                    int nk = key(r, 1, 1-t, t ? u : j, t ? j : v);
                    if (c + 1 < seen[nk]) { seen[nk] = c + 1; q.push_back(nk); }
                }
            }
            for (int qk = 0; qk < 3; ++qk) if (((qk == 2) == t) && !(bit(qk) & frozen)) {
                int d = ix[(r >> qk) & 1 ? corner[qk] : home[qk]];
                if (free & bit(d)) {
                    int nk = key(r ^ (1 << qk), 1, 1-t, u, v);
                    if (c + 1 < seen[nk]) { seen[nk] = c + 1; q.push_back(nk); }
                }
            }
            if (next_push1 && t == side && (free & bit(ix[target1]))) (*next_push1)[key(r, 1, 1-t, u, v)] = 0;
            if (next_push2 && t == side && (free & bit(ix[target2])) && (free & bit(ix[target1]))) (*next_push2)[key(r, 1, 1-t, u, v)] = 0;
        }
    };
    for (int si : {0, 1}) {
        vector<uint8_t> pre(size_t(32)*V, 255), mid(size_t(32)*V, 255);
        pre[key(0, 0, si == 1, pi[ix[57]][ix[62]], pi[ix[1]][ix[6]])] = 0;
        run_layer(pre, origin, &mid, through, &post_d[si], goal);
        vector<uint8_t>().swap(pre);
        run_layer(mid, through, &post_d[si], goal, nullptr, -1);
        vector<uint8_t>().swap(mid);
        run_layer(post_d[si], goal, nullptr, -1, nullptr, -1);
    }
    int max_c[2] = {0, 0};
    long long paired[2] = {0, 0}, miss[2] = {0, 0};
    int t = 1 - side;
    for (int h : {0, 1}) for (int r = 0; r < 8; ++r) if (!(r & frozen)) {
        U block = rookmask[r] | bit(ix[origin]) | bit(ix[through]) | bit(ix[goal]) | bit(s0) | (h ? 0 : bit(ix[5]));
        for (int u = 0; u < K; ++u) if (!(masks[u] & (block | ~safe[0])))
        for (int v = 0; v < K; ++v) if (!(masks[v] & (block | masks[u] | ~safe[1]))) {
            int k = key(r, h, t, u, v);
            int d0 = post_d[0][k], d1 = post_d[1][k];
            if (d0 < 255 && d1 < 255) { paired[h]++; max_c[h] = max(max_c[h], max(d0, d1)); }
            else miss[h]++;
        }
    }
    cout << "twostep " << side << " " << argv[2] << " " << step << " " << reserve
         << " paired_h1=" << paired[1] << " miss_h1=" << miss[1]
         << " max_c_h0=" << max_c[0] << " max_c_h1=" << max_c[1] << "\n";
}
