#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using U = uint64_t;
U bit(int square) { return U(1) << square; }
int pop(U &squares) { int i = __builtin_ctzll(squares); squares &= squares - 1; return i; }
constexpr int N = 47, K = N * (N - 1) / 2, V = K * K;
int first[K], second[K], pair_id[N][N], index_of[64];
U pairs[K], adj[N], base_safe[2];
int square[N];
int pawn_home[] = {48, 55, 53, 8, 15, 13};
int rook_home[] = {56, 63, 0};
int rook_horizontal[] = {57, 62, 1};
int rook_pawn[] = {0, 1, 3};
bool jump(int s, int t) { return abs(s / 8 - t / 8) * abs(s % 8 - t % 8) == 2; }
int rook_state(int code, int rook) { while (rook--) code /= 3; return code % 3; }
int rook_square(int rook, int state) {
    if (state == 0) return rook_home[rook];
    if (state == 1) return rook_horizontal[rook];
    return pawn_home[rook_pawn[rook]];
}
void init() {
    fill(index_of, index_of + 64, -1);
    int n = 0;
    auto include = [&](int s) { square[n] = s; index_of[s] = n++; };
    for (int s = 16; s < 48; s++) include(s);
    for (int s : {57, 62, 1, 6, 5, 48, 55, 53, 8, 15, 13, 56, 63, 0, 7}) include(s);
    assert(n == N);
    int k = 0;
    for (int i = 0; i < N; i++)
        for (int j = i + 1; j < N; j++) {
            first[k] = i; second[k] = j;
            pairs[k] = bit(i) | bit(j);
            pair_id[i][j] = pair_id[j][i] = k++;
        }
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump(square[i], square[j])) adj[i] |= bit(j);
        for (int t = 0; t < 2; t++) if (!jump(square[i], t ? 60 : 4)) base_safe[t] |= bit(i);
    }
}
struct Rooks { U blocked = 0; int next[3][3]; vector<uint8_t> seen; };
struct Layer { U blocked = 0; array<Rooks, 27> rooks; };

int main() {
    int allowed = 59;
    init();
    array<Layer, 64> layers;
    const int bishop = index_of[5];
    const int power[] = {1, 3, 9};
    for (int m = 0; m < 64; m++) if (!(m & ~allowed)) {
        auto &layer = layers[m];
        layer.blocked = bit(index_of[7]);
        for (int p = 0; p < 6; p++) {
            int s = pawn_home[p];
            if (m & bit(p)) s += p >= 3 ? 8 : -8;
            layer.blocked |= bit(index_of[s]);
        }
        for (int r = 0; r < 27; r++) {
            auto &row = layer.rooks[r];
            bool valid = true;
            for (int w = 0; w < 3; w++) {
                int q = rook_state(r, w);
                bool vertical = m & bit(rook_pawn[w]);
                if (q == 2 && !vertical) valid = false;
                row.blocked |= bit(index_of[rook_square(w, q)]);
                for (int c = 0; c < 3; c++)
                    row.next[w][c] = (c == q || (c && q) || (c == 2 && !vertical)) ? -1 : r + (c - q) * power[w];
            }
            if (valid) row.seen.resize(V);
        }
    }
    auto get = [](const Rooks &row, int spent, int t, int u, int v) {
        return (row.seen[u * K + v] >> (4 * spent + 2 * t)) & 3;
    };
    vector<int> queue;
    auto insert = [&](int m, int r, int spent, int t, int u, int v, int start, bool enqueue) {
        auto &cell = layers[m].rooks[r].seen[u * K + v];
        int flag = 1 << (4 * spent + 2 * t + start);
        if (cell & flag) return;
        cell |= flag;
        if (enqueue) queue.push_back(((r * 2 + spent) * 2 + t) * V + u * K + v);
    };
    for (int start = 0; start < 2; start++)
        insert(0, 0, 0, start, pair_id[index_of[57]][index_of[62]], pair_id[index_of[1]][index_of[6]], start, false);

    U area = 0, king_adj[N]{};
    for (int i = 0; i < N; i++) if (square[i] >= 32) area |= bit(i);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (i != j && max(abs(square[i] / 8 - square[j] / 8), abs(square[i] % 8 - square[j] % 8)) == 1)
                king_adj[i] |= bit(j);
    U f7 = bit(index_of[53]), f6 = bit(index_of[45]);

    auto king_odd_len = [&](U occupied, int v1, int v2) -> int {
        U unsafe = adj[first[v1]] | adj[second[v1]] | adj[first[v2]] | adj[second[v2]];
        U valid = area & ~(occupied | unsafe);
        if (!(valid & f7)) return -1;
        // Fast check for ks=7 (length 5 cycle from f7, d=5!)
        U vis[2] = {f7, 0}, frontier = f7;
        for (int d = 1; d <= 15; d++) {
            U nxt = 0, cur = frontier;
            while (cur) { int sq = pop(cur); nxt |= king_adj[sq] & valid; }
            nxt &= ~vis[d & 1];
            if ((d & 1) && (nxt & f7)) return d + 2;
            vis[d & 1] |= nxt;
            frontier = nxt;
            if (!frontier) break;
        }
        return -1;
    };

    int max_king_steps = 0, max_post_h0 = 0, max_post_h1 = 0;
    long long tot_paired[2] = {0, 0}, tot_miss[2] = {0, 0};
    long long hist_h1[64] = {}, hist_h0[64] = {};
    vector<vector<uint8_t>> previous[2];

    for (int m = 0; m < 64; m++) if (!(m & ~allowed)) {
        auto &layer = layers[m];
        for (int start = 0; start < 2; start++) {
            queue.clear();
            for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
                const auto &seen = layer.rooks[r].seen;
                for (int i = 0; i < V; i++) if (seen[i] & (0x55 << start))
                    for (int group = 0; group < 4; group++)
                        if (seen[i] & (1 << (2 * group + start))) queue.push_back((4 * r + group) * V + i);
            }
            for (size_t i = 0; i < queue.size(); i++) {
                int key = queue[i], r = key / (4 * V), spent = key / (2 * V) % 2, t = key / V % 2, u = key / K % K, v = key % K, y = t ? v : u;
                auto &row = layer.rooks[r];
                U occ = pairs[u] | pairs[v], free = ~(occ | row.blocked | layer.blocked);
                for (int x : {first[y], second[y]}) {
                    U dest = adj[x] & base_safe[t] & free;
                    while (dest) {
                        int d = pop(dest);
                        if (!spent && d == bishop && t) continue;
                        int nn = pair_id[x ^ first[y] ^ second[y]][d];
                        insert(m, r, spent || d == bishop, 1 - t, t ? u : nn, t ? nn : v, start, true);
                    }
                }
                for (int w = 0; w < 3; w++) if ((w == 2) == t) for (int c = 0; c < 3; c++) {
                    int rr = row.next[w][c];
                    if (rr >= 0 && (free & bit(index_of[rook_square(w, c)]))) insert(m, rr, spent, 1 - t, u, v, start, true);
                }
                for (int p = t * 3; p < t * 3 + 3; p++) if ((allowed & ~m) & bit(p)) {
                    int next = m | bit(p), d = index_of[pawn_home[p] + (t ? 8 : -8)];
                    if (free & bit(d)) insert(next, r, spent, 1 - t, u, v, start, false);
                }
            }
        }

        vector<vector<array<uint8_t, 4>>> dist(27);
        vector<vector<uint8_t>> both(27);
        for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
            dist[r].assign(V, {255, 255, 255, 255});
            both[r].resize(V);
        }
        constexpr int MAXB = 64;
        vector<int> b0[MAXB], b1[MAXB];

        // 1. Seed ALL h7-h6 transitions from prior layer (clock == 0!)
        if ((m & 50) == 50) {
            auto &prior = previous[m & 1];
            for (int r = 0; r < 27; r++) if (!prior[r].empty()) {
                for (int u = 0; u < K; u++) if (!(pairs[u] & bit(index_of[47])))
                    for (int v = 0; v < K; v++) if (!(pairs[v] & bit(index_of[47]))) {
                        int flag = prior[r][u * K + v];
                        if (flag & 1) { dist[r][u * K + v][1] = 0; both[r][u * K + v] |= 2; b0[0].push_back((4 * r + 1) * V + u * K + v); }
                        if (flag & 4) { dist[r][u * K + v][3] = 0; both[r][u * K + v] |= 8; b1[0].push_back((4 * r + 3) * V + u * K + v); }
                    }
            }
            prior.clear();
        }

        // 2. Parallel OpenMP scan for ALL king_odd_len seeds!
        // Note: Only need to scan u where f7 is NOT occupied by u and NOT attacked by any white knight!
        vector<pair<int, int>> seeds0, seeds1;
        #pragma omp parallel
        {
            vector<pair<int, int>> loc0, loc1;
            int loc_max_ks = 0;
            #pragma omp for schedule(dynamic, 1)
            for (int r = 0; r < 27; r++) {
                if (layer.rooks[r].seen.empty()) continue;
                const auto &row = layer.rooks[r];
                U open = ~(row.blocked | layer.blocked);
                for (int spent : {0, 1}) {
                    U legal = open & ~f6 & (spent ? ~U(0) : ~bit(bishop));
                    for (int u = 0; u < K; u++) {
                        if (pairs[u] & ~(legal & base_safe[0])) continue;
                        if (pairs[u] & f7) continue; // f7 must be empty for king_odd_len!
                        U fixed = (~open & ~f7) | pairs[u] | f6;
                        for (int v = 0; v < K; v++) {
                            if (pairs[v] & ~(legal & base_safe[1] & ~pairs[u])) continue;
                            if (pairs[v] & f7) continue;
                            if ((adj[first[v]] | adj[second[v]]) & f7) continue;
                            if (dist[r][u * K + v][2 * spent + 1] == 0) continue; // already seeded at 0!
                            int state = get(row, spent, 0, u, v);
                            if (!state) continue;
                            U free = legal & ~(pairs[u] | pairs[v]);
                            int best_ks = 99;
                            for (int x : {first[v], second[v]}) {
                                U dest = adj[x] & base_safe[1] & free;
                                while (dest) {
                                    int d = pop(dest), y = pair_id[x ^ first[v] ^ second[v]][d];
                                    if (!(get(row, spent, 0, u, y) & (state ^ 3))) continue;
                                    int ks = king_odd_len(fixed | pairs[v] | pairs[y], v, y);
                                    if (ks > 0 && ks < best_ks) {
                                        best_ks = ks;
                                        if (best_ks == 7) break;
                                    }
                                }
                                if (best_ks == 7) break;
                            }
                            if (best_ks < 99) {
                                loc_max_ks = max(loc_max_ks, best_ks);
                                int key = (4 * r + 2 * spent + 1) * V + u * K + v;
                                if (spent == 0) loc0.push_back({key, 2 * best_ks});
                                else loc1.push_back({key, 2 * best_ks});
                            }
                        }
                    }
                }
            }
            #pragma omp critical
            {
                max_king_steps = max(max_king_steps, loc_max_ks);
                seeds0.insert(seeds0.end(), loc0.begin(), loc0.end());
                seeds1.insert(seeds1.end(), loc1.begin(), loc1.end());
            }
        }
        for (auto [key, c] : seeds0) {
            int r = key / (4 * V), g = key / V % 4, uv = key % V;
            if (c < dist[r][uv][g]) { dist[r][uv][g] = (uint8_t)c; both[r][uv] |= (1 << g); b0[c].push_back(key); }
        }
        for (auto [key, c] : seeds1) {
            int r = key / (4 * V), g = key / V % 4, uv = key % V;
            if (c < dist[r][uv][g]) { dist[r][uv][g] = (uint8_t)c; both[r][uv] |= (1 << g); b1[c].push_back(key); }
        }

        // Pass 1: spent == 0
        for (int c = 0; c < MAXB; c++) {
            for (size_t i = 0; i < b0[c].size(); i++) {
                int key = b0[c][i], r = key / (4 * V), g = key / V % 4, t = g % 2, u = key / K % K, v = key % K, y = t ? v : u;
                if (dist[r][u * K + v][g] < c) continue;
                auto &row = layer.rooks[r];
                U occ = pairs[u] | pairs[v], free = ~(occ | row.blocked | ((layer.blocked & ~f7) | f6));
                for (int x : {first[y], second[y]}) {
                    U dest = adj[x] & base_safe[t] & free;
                    while (dest) {
                        int d = pop(dest);
                        if (d == bishop && t) continue;
                        int nn = pair_id[x ^ first[y] ^ second[y]][d];
                        int nu = t ? u : nn, nv = t ? nn : v;
                        if (d == bishop) {
                            int ng = 2 + (1 - t);
                            if (0 < dist[r][nu * K + nv][ng]) {
                                dist[r][nu * K + nv][ng] = 0;
                                both[r][nu * K + nv] |= (1 << ng);
                                b1[0].push_back((4 * r + ng) * V + nu * K + nv);
                            }
                        } else {
                            int ng = 1 - t;
                            if (c + 1 < dist[r][nu * K + nv][ng]) {
                                assert(c + 1 < MAXB);
                                dist[r][nu * K + nv][ng] = (uint8_t)(c + 1);
                                both[r][nu * K + nv] |= (1 << ng);
                                b0[c + 1].push_back((4 * r + ng) * V + nu * K + nv);
                            }
                        }
                    }
                }
                for (int w = 0; w < 3; w++) if ((w == 2) == t) for (int cc = 0; cc < 3; cc++) {
                    int rr = row.next[w][cc];
                    if (rr >= 0 && (free & bit(index_of[rook_square(w, cc)]))) {
                        int ng = 1 - t;
                        if (c + 1 < dist[rr][u * K + v][ng]) {
                            assert(c + 1 < MAXB);
                            dist[rr][u * K + v][ng] = (uint8_t)(c + 1);
                            both[rr][u * K + v] |= (1 << ng);
                            b0[c + 1].push_back((4 * rr + ng) * V + u * K + v);
                        }
                    }
                }
            }
        }
        // Pass 2: spent == 1
        for (int c = 0; c < MAXB; c++) {
            for (size_t i = 0; i < b1[c].size(); i++) {
                int key = b1[c][i], r = key / (4 * V), g = key / V % 4, t = g % 2, u = key / K % K, v = key % K, y = t ? v : u;
                if (dist[r][u * K + v][g] < c) continue;
                auto &row = layer.rooks[r];
                U occ = pairs[u] | pairs[v], free = ~(occ | row.blocked | ((layer.blocked & ~f7) | f6));
                for (int x : {first[y], second[y]}) {
                    U dest = adj[x] & base_safe[t] & free;
                    while (dest) {
                        int d = pop(dest);
                        int nn = pair_id[x ^ first[y] ^ second[y]][d];
                        int nu = t ? u : nn, nv = t ? nn : v;
                        int ng = 2 + (1 - t);
                        if (c + 1 < dist[r][nu * K + nv][ng]) {
                            assert(c + 1 < MAXB);
                            dist[r][nu * K + nv][ng] = (uint8_t)(c + 1);
                            both[r][nu * K + nv] |= (1 << ng);
                            b1[c + 1].push_back((4 * r + ng) * V + nu * K + nv);
                        }
                    }
                }
                for (int w = 0; w < 3; w++) if ((w == 2) == t) for (int cc = 0; cc < 3; cc++) {
                    int rr = row.next[w][cc];
                    if (rr >= 0 && (free & bit(index_of[rook_square(w, cc)]))) {
                        int ng = 2 + (1 - t);
                        if (c + 1 < dist[rr][u * K + v][ng]) {
                            assert(c + 1 < MAXB);
                            dist[rr][u * K + v][ng] = (uint8_t)(c + 1);
                            both[rr][u * K + v] |= (1 << ng);
                            b1[c + 1].push_back((4 * rr + ng) * V + u * K + v);
                        }
                    }
                }
            }
        }

        for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
            const auto &row = layer.rooks[r];
            U open = ~(row.blocked | layer.blocked);
            for (int spent : {0, 1}) {
                U legal = open & ~f6 & (spent ? ~U(0) : ~bit(bishop));
                for (int u = 0; u < K; u++) if (!(pairs[u] & ~(legal & base_safe[0])))
                    for (int v = 0; v < K; v++) if (!(pairs[v] & ~(legal & base_safe[1] & ~pairs[u]))) {
                        int state = get(row, spent, 0, u, v);
                        if (!state) continue;
                        int c = dist[r][u * K + v][2 * spent + 1];
                        if (c < 255) {
                            tot_paired[spent]++;
                            if (spent == 0) { max_post_h0 = max(max_post_h0, c); hist_h0[c]++; }
                            else { max_post_h1 = max(max_post_h1, c); hist_h1[c]++; }
                        } else tot_miss[spent]++;
                    }
            }
        }
        if ((m & 50) == 48) previous[m & 1] = std::move(both);
        for (auto &row : layer.rooks) vector<uint8_t>().swap(row.seen);
    }
    cout << "wave4_slashed_omp DONE! paired=(" << tot_paired[0] << "," << tot_paired[1]
         << ") miss=(" << tot_miss[0] << "," << tot_miss[1] << ")"
         << " max_king_steps=" << max_king_steps
         << " max_post_h0=" << max_post_h0 << " max_post_h1=" << max_post_h1 << "\n";
    cout << "h1 clock hist:";
    for (int c = 0; c <= max_post_h1; c++) if (hist_h1[c]) cout << " " << c << ":" << hist_h1[c];
    cout << "\nh0 clock hist:";
    for (int c = 0; c <= max_post_h0; c++) if (hist_h0[c]) cout << " " << c << ":" << hist_h0[c];
    cout << "\n";
}
