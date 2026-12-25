#ifdef NDEBUG
#error Keep assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using U = uint64_t;
U bit(int v) { return 1ULL << v; }
int pop(U &u) { int k = __builtin_ctzll(u); u &= u - 1; return k; }

constexpr int K32 = 630, K31 = 666;
U pairs32[K32], adj32[16][36], ok32[16][2];
int a32[K32], b32[K32], id32[36][36], sq32[16][36], slot32[16][64];

U pairs[K31], adj[32][37], ok[32][2];
int a[K31], b[K31], id[37][37], sq[32][37], slot[32][64];
int corner[] = {56, 63, 0, 7};

bool jump(int i, int j) { return abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2; }
inline int key32(int m, int t, int u, int v) { return ((m * 2 + t) * K32 + u) * K32 + v; }
inline int key31(int m, int t, int u, int v) { return ((m * 2 + t) * K31 + u) * K31 + v; }
int idx31(int m, U mask) {
    int i = slot[m][pop(mask)], j = slot[m][pop(mask)];
    assert(i >= 0 && j >= 0 && !mask);
    return id[i][j];
}

int main(int argc, char **argv) {
    // Args: tag (e.g. "00".."22") qseed_file doublemoves_file excludes_file
    assert(argc == 5);
    string tag_s = argv[1];
    int x = tag_s[0] - '0', y = tag_s[1] - '0';
    int tag_int = atoi(argv[1]);
    int frozen32 = (x ? 1 << (x - 1) : 0) | (y ? 1 << (y + 1) : 0);
    int frozen31 = frozen32 | (y ? 16 : 0);

    // Init pair tables
    int z = 0;
    for (int i = 0; i < 36; i++)
        for (int j = i + 1; j < 36; j++) {
            pairs32[z] = bit(i) | bit(j); id32[i][j] = id32[j][i] = z; a32[z] = i; b32[z++] = j;
        }
    assert(z == K32);
    z = 0;
    for (int i = 0; i < 37; i++)
        for (int j = i + 1; j < 37; j++) {
            pairs[z] = bit(i) | bit(j); id[i][j] = id[j][i] = z; a[z] = i; b[z++] = j;
        }
    assert(z == K31);

    // Init 32-piece mask=0 geometry (16 rook masks, 36 slots: 16..47 + 4 rook vacants)
    for (int m = 0; m < 16; m++) if (!(m & frozen32)) {
        auto q = sq32[m];
        for (int k = 0; k < 32; k++) q[k] = 16 + k;
        for (int j = 0; j < 4; j++) q[32 + j] = corner[j] ^ 1 ^ ((m >> j) & 1);
        fill(slot32[m], slot32[m] + 64, -1);
        for (int k = 0; k < 36; k++) {
            assert(slot32[m][q[k]] < 0); slot32[m][q[k]] = k;
            for (int t : {0, 1}) if (!jump(q[k], t ? 60 : 4)) ok32[m][t] |= bit(k);
            for (int j = 0; j < 36; j++) if (jump(q[k], q[j])) adj32[m][k] |= bit(j);
        }
    }

    // BFS 32-piece mask=0 restricted opening (starts from both starters; verify max_clk32 <= 30)
    vector<uint8_t> seen32(16 * 2 * K32 * K32, 0);
    vector<int> q32;
    q32.reserve(6000000);
    for (int t : {0, 1}) {
        int k = key32(0, t, id32[32][33], id32[34][35]);
        seen32[k] = 1;
        q32.push_back(k);
    }
    for (size_t idx = 0; idx < q32.size(); idx++) {
        int w = q32[idx];
        int m = w / (2 * K32 * K32), t = w / (K32 * K32) % 2, u = w / K32 % K32, v = w % K32;
        int n = t ? v : u;
        U occ = pairs32[u] | pairs32[v];
        for (int j : {a32[n], b32[n]}) {
            U mvs = adj32[m][j] & ok32[m][t] & ~occ;
            while (mvs) {
                int nn = id32[pop(mvs)][a32[n] ^ b32[n] ^ j];
                int nk = key32(m, 1 - t, t ? u : nn, t ? nn : v);
                if (!seen32[nk]) { seen32[nk] = 1; q32.push_back(nk); }
            }
        }
        for (int i = 2 * t; i < 2 * t + 2; i++)
            if (!(frozen32 & bit(i)) && !(occ & bit(32 + i))) {
                int nk = key32(m ^ bit(i), 1 - t, u, v);
                if (!seen32[nk]) { seen32[nk] = 1; q32.push_back(nk); }
            }
    }

    // Load original qseed2 + doublemoves for this tag
    map<int, vector<tuple<int, U, U>>> orig_seeds;
    for (const char *fn : {argv[2], argv[3]}) {
        ifstream in(fn); assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            string tg; int dd, mm; U up, lo;
            if (!(ss >> tg >> dd >> mm >> up >> lo)) continue;
            if (tg == tag_s) orig_seeds[dd].push_back({mm, up, lo});
        }
    }

    // Load excludes (465 forced.csv exceptions!) for this tag
    map<int, set<pair<U, U>>> excl;
    {
        ifstream in(argv[4]); assert(in);
        int aa, dd; U hi, lo;
        while (in >> aa >> dd >> hi >> lo) if (aa == tag_int) excl[dd].emplace(hi, lo);
    }

    // Determine all valid dests for this tag (matching queen_depths.txt!)
    vector<int> dests;
    for (auto &[d, _] : orig_seeds) dests.push_back(d);

    int tag_max_target = 0, tag_max_all = 0;
    for (int d : dests) {
        int l = d < 32, s = (l ? 8 : 48) + d % 8;
        // Init 31-piece geometry for this d
        for (int m = 0; m < 32; m++) if (!(m & frozen31)) {
            auto q = sq[m];
            for (int k = 0; k < 32; k++) q[k] = 16 + k;
            q[d - 16] = s;
            for (int j = 0; j < 4; j++) q[32 + j] = corner[j] ^ 1 ^ ((m >> j) & 1);
            q[36] = (m & 16) ? 4 : 3;
            fill(slot[m], slot[m] + 64, -1);
            ok[m][0] = ok[m][1] = 0;
            for (int k = 0; k < 37; k++) {
                assert(slot[m][q[k]] < 0); slot[m][q[k]] = k;
                adj[m][k] = 0;
            }
            for (int k = 0; k < 37; k++) {
                for (int t : {0, 1}) if (!jump(q[k], t ? 60 : ((m & 16) ? 3 : 4))) ok[m][t] |= bit(k);
                for (int j = 0; j < 37; j++) if (jump(q[k], q[j])) adj[m][k] |= bit(j);
            }
        }

        vector<uint8_t> dist(32 * 2 * K31 * K31, 255);
        vector<int> q;
        q.reserve(24000000);
        auto add = [&](int m, int t, int u, int v, int c) {
            int k = key31(m, t, u, v);
            if (dist[k] == 255) { dist[k] = (uint8_t)c; q.push_back(k); }
        };

        // 1. Seed ALL original qseed2 + doublemoves (clock == 0!)
        for (auto [m, up, lo] : orig_seeds[d]) {
            assert(!(m & frozen31) && !(up & lo));
            int u = idx31(m, up), v = idx31(m, lo);
            assert(!(pairs[u] & ~ok[m][0]) && !(pairs[v] & ~ok[m][1]));
            add(m, 1, u, v, 0);
        }

        // 2. Seed ALL D-before-Nxd1 states from 32-piece paired opening (clock == 0 after Nxd1!!)!
        // Wait: Check! D must be an ordinary 32p boundary (i.e. NOT a7-a6/h7-h6/a2-a3/h2-h3, and NOT f7-f6 if x>0,
        // NOT f2-f3 if y>0 — which is ALWAYS true for all dests in orig_seeds!).
        U ban32 = bit(d - 16);
        if (abs(d - s) == 16) ban32 |= bit((s + d) / 2 - 16);
        const auto &ex_set = excl[d];
        long long nxd1_seeds = 0;

        for (int m = 0; m < 16; m++) if (!(m & frozen32)) {
            // In 31p mode `m` (bit 16 == 0, so Ke1 on e1, slot 36 = d1!):
            // For any Upper knight at p31 (in 0..35, not in ban32, safe for Upper):
            //   u_post = id[p31][36] (one Upper knight just captured on d1!).
            //   Before Nxd1, that capturing knight was at q31 in adj[m][36] \ ({p31} U ban32) & ok[m][0]!
            //   Note: q31 must be in 0..35 (Wait: slot[m][d-16] = s! If s == b2(9) or f2(13), could q31 == d-16?
            //   NO! Before D, pawn was on s, so knight could NOT be on s before D! After D, pawn moved to d,
            //   so s IS empty — STILL knight could NOT be on s immediately after D unless it moved there AFTER D!
            //   So q31 != d-16, which is ALREADY enforced by `~(ban32)` since `bit(d-16) & ban32` is true!).
            //   Wait: check that sq[m][i] == sq32[m][i] for ALL i in 0..35 EXCEPT i == d-16 (which is banned in ban32)!
            //   YES!! Because for all i != d-16, sq[m][i] == sq32[m][i]! So slot indices 0..35 (excluding d-16)
            //   are IDENTICAL between 32p and 31p!!
            for (int p = 0; p < 36; p++) {
                if ((bit(p) & ban32) || !(ok[m][0] & bit(p))) continue;
                int u_post = id[p][36];
                U srcs = adj[m][36] & ~(pairs[u_post] | ban32) & ok[m][0];
                if (!srcs) continue;
                while (srcs) {
                    int q_slot = pop(srcs);
                    assert(q_slot < 36 && q_slot != (d - 16));
                    int pu32 = id32[p][q_slot];
                    U up_bb = bit(sq[m][p]) | bit(sq[m][q_slot]);
                    // Iterate all valid Lower knight pairs v32 (avoiding ban32, p, q_slot)
                    for (int v32 = 0; v32 < K32; v32++) {
                        if (pairs32[v32] & (ban32 | bit(p) | bit(q_slot) | ~ok32[m][1])) continue;
                        // Must be reachable in 32p BEFORE D with turn = l (side pushing D)!
                        if (!seen32[key32(m, l, pu32, v32)]) continue;
                        U lo_bb = bit(sq32[m][a32[v32]]) | bit(sq32[m][b32[v32]]);
                        if (!ex_set.empty() && ex_set.count({up_bb, lo_bb})) continue;
                        int v_post = id[a32[v32]][b32[v32]];
                        if (l == 1) {
                            // Lower pushed D -> Upper immediately plays Nxd1 -> (m, t=1, u_post, v_post) at clock 0!
                            int k = key31(m, 1, u_post, v_post);
                            if (dist[k] == 255) { dist[k] = 0; q.push_back(k); nxd1_seeds++; }
                        } else {
                            // Upper pushed D -> Lower plays 1 legal quiet move (knight or unreserved Lower rook!)
                            // keeping q_slot empty, then Upper plays Nxd1 -> (m, t=1, u_post, v_new) at clock 0!
                            // 1) Lower knight moves (avoiding p, q_slot, d1(36), and checking Ke8):
                            U occ_mid = pairs[u_post] | bit(q_slot) | pairs[v_post]; // note: slot 36 = d1 has Qd1 before Nxd1, so Lower knight cannot land on 36 either!
                            for (int kx : {a[v_post], b[v_post]}) {
                                int oth = a[v_post] ^ b[v_post] ^ kx;
                                U ds = adj[m][kx] & ok[m][1] & ~occ_mid;
                                while (ds) {
                                    int v_new = id[oth][pop(ds)];
                                    int k = key31(m, 1, u_post, v_new);
                                    if (dist[k] == 255) { dist[k] = 0; q.push_back(k); nxd1_seeds++; }
                                }
                            }
                            // 2) Unreserved Lower rook moves (i in {2, 3}):
                            for (int ri : {2, 3}) {
                                if (!(frozen32 & bit(ri)) && !(occ_mid & bit(32 + ri))) {
                                    int nm = m ^ bit(ri);
                                    int k = key31(nm, 1, u_post, v_post);
                                    if (dist[k] == 255) { dist[k] = 0; q.push_back(k); nxd1_seeds++; }
                                }
                            }
                        }
                    }
                }
            }
        }

        // 3. Exact BFS from all clock == 0 seeds!
        int max_all = 0;
        for (size_t k = 0; k < q.size(); k++) {
            int w = q[k], c = dist[w], m = w / (K31 * K31 * 2), t = w / (K31 * K31) % 2, u = w / K31 % K31, v = w % K31, n = t ? v : u;
            max_all = max(max_all, c);
            U occ = pairs[u] | pairs[v];
            for (int j : {a[n], b[n]}) {
                U moves = adj[m][j] & ok[m][t] & ~occ;
                while (moves) {
                    int nn = id[pop(moves)][a[n] ^ b[n] ^ j];
                    add(m, 1 - t, t ? u : nn, t ? nn : v, c + 1);
                }
            }
            for (int i = 2 * t; i < 2 * t + 2; i++)
                if (!(frozen31 & bit(i)) && !(occ & bit(32 + i))) add(m ^ bit(i), 1 - t, u, v, c + 1);
            if (t && !y && !(occ & bit(36)) && !(pairs[u] & ~ok[m ^ 16][0])) add(m ^ 16, 0, u, v, c + 1);
        }

        long long count = 0, miss = 0;
        int max_target = 0;
        U exclude = bit(d - 16);
        if (abs(d - s) == 16) exclude |= bit((s + d) / 2 - 16);
        for (int m = 0; m < 32; m++) if (!(m & frozen31))
            for (int u = 0; u < K31; u++) if (!(pairs[u] & (exclude | ~ok[m][0])))
                for (int v = 0; v < K31; v++) if (!(pairs[v] & (exclude | ~ok[m][1] | pairs[u]))) {
                    count++;
                    uint8_t dv = dist[key31(m, 1 - l, u, v)];
                    if (dv == 255) miss++;
                    else max_target = max(max_target, (int)dv);
                }
        tag_max_target = max(tag_max_target, max_target);
        tag_max_all = max(tag_max_all, max_all);
        cout << tag_s << " " << d << " reach=" << q.size() << " nxd1_seeds=" << nxd1_seeds
             << " tot=" << count << " miss=" << miss << " max_all=" << max_all << " max_target=" << max_target << "\n" << flush;
    }
    cerr << "TAG " << tag_s << " DONE! max_target=" << tag_max_target << " max_all=" << tag_max_all << "\n";
}
