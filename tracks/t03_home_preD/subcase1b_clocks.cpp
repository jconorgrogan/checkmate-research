#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return B(1) << i; }
inline int pop(B &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }

constexpr int NSQ = 37;
constexpr int K = NSQ * (NSQ - 1) / 2; // 666
int a_idx[K], b_idx[K], pair_id[NSQ][NSQ];
B pair_mask[K], jump_mask[64];
int H[4] = {56, 63, 0, 7};
int P5[4] = {1, 5, 25, 125};
inline int dig(int m, int i) { return m / P5[i] % 5; }

struct Frame {
    int raw;
    int sq[NSQ], ix[64];
    B adj[NSQ] = {}, safe[2] = {};
    vector<pair<int,int>> next[2];
};

struct Seed { string tag; int x, y, p_home, r, v_sq, end_turn, hmc; B u_mask; };

int main(int argc, char **argv) {
    assert(argc == 2);
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i % 8 - j % 8) * abs(i / 8 - j / 8) == 2)
                jump_mask[i] |= bit(j);
    int n_p = 0;
    for (int i = 0; i < NSQ; i++)
        for (int j = i + 1; j < NSQ; j++) {
            pair_id[i][j] = pair_id[j][i] = n_p;
            a_idx[n_p] = i; b_idx[n_p] = j;
            pair_mask[n_p] = bit(i) | bit(j);
            n_p++;
        }

    map<tuple<string,int,int,int>, vector<Seed>> seed_map;
    ifstream sin(argv[1]);
    assert(sin);
    string line;
    while (getline(sin, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        Seed s; string cm;
        ss >> s.tag >> s.x >> s.y >> s.p_home >> cm >> s.r >> s.u_mask >> s.v_sq >> s.end_turn >> s.hmc;
        assert(s.end_turn == 0 || s.end_turn == 1);
        assert(s.hmc == (s.end_turn == 1 ? 0 : 1));
        seed_map[{s.tag, s.x, s.y, s.p_home}].push_back(s);
    }

    int global_max_depth = 0;
    long long grand_targets = 0, grand_reached = 0, grand_misses = 0;
    map<int, long long> depth_hist;

    for (auto &[key_t, seeds] : seed_map) {
        auto [tag, x_sq, y_sq, p_home] = key_t;
        int pt[2] = {tag[0] - '0', tag[1] - '0'};
        int wing_x = (x_sq == 48) ? 0 : (x_sq == 55 ? 1 : -1);
        int wing_p = -1;
        for (int j = 0; j < 4; j++) if ((H[j] ^ 8) == p_home) wing_p = j;
        bool corner = (wing_x >= 0) && (pt[0] != wing_x + 1);
        int victim_side = (p_home < 16) ? 1 : 0;
        int p_step = p_home ^ 24;

        vector<Frame> W;
        vector<int> fidx(2500, -1);
        for (int m = 0; m < 2500; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                if (j == wing_p) {
                    if (d > 2) ok = false;
                    if (pt[j / 2] == 1 + (j % 2) && d != 0) ok = false;
                } else if (j == wing_x) {
                    if (d != (corner ? 1 : 0)) ok = false;
                } else {
                    if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
                }
            }
            for (int side = 0; side < 2; side++) {
                if ((m / 625 >> side) & 1) {
                    if (pt[side] == 0 || (side == 0 && x_sq == 53)) ok = false;
                }
            }
            if (ok) { fidx[m] = (int)W.size(); Frame f; f.raw = m; W.push_back(f); }
        }

        for (auto &f : W) {
            int m = f.raw;
            fill(f.ix, f.ix + 64, -1);
            for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
            f.sq[y_sq - 16] = x_sq;
            for (int j = 0; j < 4; j++) f.sq[32 + j] = H[j] ^ 1;
            f.sq[36] = p_home;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), h = H[j], p = h ^ 8, step_sq = h ^ 16;
                if (j == wing_p) {
                    if (d == 1) f.sq[32 + j] = h;
                    if (d == 2) f.sq[36] = h;
                } else if (j == wing_x) {
                    if (d == 1) f.sq[32 + j] = h;
                } else {
                    if (d == 1 || d == 3) f.sq[32 + j] = h;
                    if (d >= 2) f.sq[step_sq - 16] = p;
                    if (d == 4) f.sq[step_sq - 16] = h;
                }
            }
            for (int side = 0; side < 2; side++)
                if ((m / 625 >> side) & 1)
                    f.sq[(side ? 21 : 45) - 16] = side ? 13 : 53;
            for (int i = 0; i < NSQ; i++) f.ix[f.sq[i]] = i;
            for (int i = 0; i < NSQ; i++) {
                int s = f.sq[i];
                for (int j = 0; j < NSQ; j++)
                    if (jump_mask[s] & bit(f.sq[j])) f.adj[i] |= bit(j);
                for (int side = 0; side < 2; side++)
                    if (!(jump_mask[s] & bit(side ? 60 : 4))) f.safe[side] |= bit(i);
            }
        }

        for (int fi = 0; fi < (int)W.size(); fi++) {
            auto &f = W[fi]; int m = f.raw;
            auto add_edge = [&](int side, int next_raw, int slot_idx) {
                f.next[side].push_back({fidx[next_raw], slot_idx});
            };
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), side = j / 2, h = H[j], step_sq = h ^ 16;
                if (j == wing_p) {
                    if (pt[side] == 1 + (j % 2)) continue;
                    if (d == 0) { add_edge(side, m + P5[j], 32 + j); add_edge(side, m + 2 * P5[j], 36); }
                    else if (d == 1) add_edge(side, m - P5[j], 32 + j);
                    else if (d == 2) add_edge(side, m - 2 * P5[j], 36);
                } else if (j == wing_x) continue;
                else {
                    if (d < 2) add_edge(side, m + 2 * P5[j], step_sq - 16);
                    if (pt[side] == 1 + (j % 2)) continue;
                    if (d == 0 || d == 2) add_edge(side, m + P5[j], 32 + j);
                    if (d == 1 || d == 3) add_edge(side, m - P5[j], 32 + j);
                    if (d == 2) add_edge(side, m + 2 * P5[j], step_sq - 16);
                    if (d == 4) add_edge(side, m - 2 * P5[j], step_sq - 16);
                }
            }
            for (int side = 0; side < 2; side++)
                if (pt[side] != 0 && !(side == 0 && x_sq == 53) && !((m / 625 >> side) & 1))
                    add_edge(side, m + (625 << side), (side ? 21 : 45) - 16);
        }

        // Layer-by-layer bitset BFS initialized at each seed's TRUE verified post-Capture-1
        // halfmove_clock (0 for turn=1 seeds, 1 for turn=0 seeds)!
        size_t nF = W.size();
        vector<B> have(nF * 2 * K, 0);
        vector<B> cur(nF * 2 * K, 0), nxt(nF * 2 * K, 0);
        vector<int> cur_list, nxt_list;

        auto push_into = [&](vector<B> &buf, vector<int> &lst, int fi, int turn, int u, B vb) {
            size_t pos = ((size_t)fi * 2 + turn) * K + u;
            vb &= ~have[pos];
            if (!vb) return;
            have[pos] |= vb;
            if (!buf[pos]) lst.push_back((int)pos);
            buf[pos] |= vb;
        };

        // Insert hmc==0 (turn=1) seeds into layer 0 (`cur`), and hmc==1 (turn=0) seeds into layer 1 (`nxt`)!
        for (auto &s : seeds) {
            int fi = fidx[s.r]; auto &f = W[fi];
            B um = s.u_mask; int u1 = pop(um), u2 = pop(um);
            int up = pair_id[f.ix[u1]][f.ix[u2]], iv = f.ix[s.v_sq];
            if (s.hmc == 0) {
                assert(s.end_turn == 1);
                push_into(cur, cur_list, fi, 1, up, bit(iv));
            } else {
                assert(s.hmc == 1 && s.end_turn == 0);
                push_into(nxt, nxt_list, fi, 0, up, bit(iv));
            }
        }

        // Track exact post-Capture-1 halfmove_clock upper bound (depth) for every state!
        vector<uint8_t> tdepth(nF * K * NSQ, 255);
        int depth = 0;
        while (!cur_list.empty() || !nxt_list.empty()) {
            // Process current layer `depth`
            for (int pos : cur_list) {
                int u = pos % K, turn = (pos / K) % 2, fi = pos / (2 * K);
                B vs = cur[pos];
                cur[pos] = 0;
                if (turn == victim_side) {
                    B z = vs;
                    while (z) {
                        int v = pop(z);
                        tdepth[((size_t)fi * K + u) * NSQ + v] = (uint8_t)depth;
                    }
                }
                auto &f = W[fi];
                auto add_nxt = [&](int nfi, int nturn, int nu, B vb) {
                    push_into(nxt, nxt_list, nfi, nturn, nu, vb);
                };
                if (turn == 1) {
                    B dest = 0, z = vs;
                    while (z) dest |= f.adj[pop(z)];
                    add_nxt(fi, 0, u, dest & ~pair_mask[u] & f.safe[1]);
                } else {
                    for (int i : {a_idx[u], b_idx[u]}) {
                        B z = f.adj[i] & ~pair_mask[u] & f.safe[0];
                        int other = a_idx[u] ^ b_idx[u] ^ i;
                        while (z) {
                            int j = pop(z);
                            add_nxt(fi, 1, pair_id[j][other], vs & ~bit(j));
                        }
                    }
                }
                for (auto &[ni, slot_idx] : f.next[turn]) {
                    if (!(pair_mask[u] & bit(slot_idx)))
                        add_nxt(ni, 1 - turn, u, vs & ~bit(slot_idx));
                }
            }
            cur_list.swap(nxt_list);
            cur.swap(nxt);
            nxt_list.clear();
            depth++;
        }

        for (int fi = 0; fi < (int)nF; fi++) {
            auto &f = W[fi];
            int ps = f.ix[p_step];
            int c_slot = corner ? (32 + wing_x) : -1;
            if (victim_side == 1) {
                for (int u = 0; u < K; u++) {
                    if (!(pair_mask[u] & bit(ps)) || (pair_mask[u] & ~f.safe[0])) continue;
                    B vs = f.safe[1] & ~pair_mask[u];
                    if (corner && !(pair_mask[u] & bit(c_slot))) vs &= bit(c_slot);
                    while (vs) {
                        int v = pop(vs);
                        grand_targets++;
                        uint8_t d = tdepth[((size_t)fi * K + u) * NSQ + v];
                        if (d == 255) grand_misses++;
                        else { grand_reached++; global_max_depth = max(global_max_depth, (int)d); depth_hist[d]++; }
                    }
                }
            } else {
                for (int u = 0; u < K; u++) {
                    if (pair_mask[u] & (bit(ps) | ~f.safe[0])) continue;
                    if (corner && !(pair_mask[u] & bit(c_slot))) continue;
                    grand_targets++;
                    uint8_t d = tdepth[((size_t)fi * K + u) * NSQ + ps];
                    if (d == 255) grand_misses++;
                    else { grand_reached++; global_max_depth = max(global_max_depth, (int)d); depth_hist[d]++; }
                }
            }
        }
    }
    cout << "SUBCASE1B_CLOCKS targets=" << grand_targets << " bfs_reached=" << grand_reached
         << " misses=" << grand_misses << " max_bfs_depth_after_cap1=" << global_max_depth << "\n";
    cout << "DEPTH_HIST:";
    for (auto &[d, c] : depth_hist) cout << " " << d << ":" << c;
    cout << "\n";
    return 0;
}
