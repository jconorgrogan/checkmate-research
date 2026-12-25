// Track t32 (SA-32): Exact 37-slot Bitset BFS for 2c_adv_LX
// (a7xb6 + N x a3 and h7xg6 + N x h3 across all 8 castling tags = 16 groups).
// Inserts each verified seed from seeds_2c.txt ONLY at its explicitly verified end_turn!

#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using B = uint64_t;
static inline B bit(int i) { return B(1) << i; }
static inline int pop(B &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }

constexpr int NSQ = 37;
constexpr int K = NSQ * (NSQ - 1) / 2; // 666
static int a_idx[K], b_idx[K], pair_id[NSQ][NSQ];
static B pair_mask[K], jump_mask[64];
static const int H[4] = {56, 63, 0, 7};
static const int P5[4] = {1, 5, 25, 125};
static inline int dig(int m, int i) { return m / P5[i] % 5; }

struct Frame {
    int raw;
    int sq[NSQ];
    int ix[64];
    B adj[NSQ] = {};
    B safe[2] = {};
    vector<pair<int,int>> next[2];
};

struct Seed {
    string tag;
    int x, y, p_home, r, v_sq, end_turn, hmc;
    B u_mask;
};

int main(int argc, char **argv) {
    assert(argc == 2);
    double t0 = omp_get_wtime();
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
    assert(n_p == K);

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

    vector<pair<tuple<string,int,int,int>, vector<Seed>>> groups(seed_map.begin(), seed_map.end());
    assert(groups.size() == 16);

    long long grand_targets = 0, grand_misses_jump = 0, grand_misses_nojump = 0;
    vector<string> out_lines(groups.size());
    vector<string> miss_lines;

    #pragma omp parallel for schedule(dynamic) reduction(+:grand_targets,grand_misses_jump,grand_misses_nojump)
    for (int gi = 0; gi < (int)groups.size(); gi++) {
        auto [tag, x_sq, y_sq, p_home] = groups[gi].first;
        const auto &seeds = groups[gi].second;
        int tU = tag[0] - '0', tL = tag[1] - '0';
        int pt[2] = {tU, tL};
        int wing_x = (x_sq == 48) ? 0 : 1;
        int wing_p = (p_home == 8) ? 2 : 3;
        bool corner = (tU != wing_x + 1);
        int p_step = p_home ^ 24; // a3=16 or h3=23
        // Victim is Lower pawn (a3 or h3), captured by Upper knight -> turn == 1 (Lower to move)!
        int target_turn = 1;

        vector<Frame> W;
        vector<int> fidx(2500, -1);
        for (int m = 0; m < 2500; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                if (j == wing_p) {
                    if (d > 2) ok = false;
                    if (pt[1] == 1 + (j % 2) && d != 0) ok = false;
                } else if (j == wing_x) {
                    if (d != (corner ? 1 : 0)) ok = false;
                } else {
                    if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
                }
            }
            for (int side = 0; side < 2; side++) {
                if ((m / 625 >> side) & 1) {
                    if (pt[side] == 0) ok = false;
                }
            }
            if (ok) {
                fidx[m] = (int)W.size();
                Frame f; f.raw = m;
                W.push_back(f);
            }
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
            for (int side = 0; side < 2; side++) {
                if ((m / 625 >> side) & 1) {
                    int f_home = side ? 13 : 53;
                    int f_step = side ? 21 : 45;
                    f.sq[f_step - 16] = f_home;
                }
            }
            B used = 0;
            for (int i = 0; i < NSQ; i++) {
                int s = f.sq[i];
                assert(s >= 0 && s < 64 && !(used & bit(s)));
                used |= bit(s);
                f.ix[s] = i;
            }
            assert(__builtin_popcountll(used) == NSQ);
            for (int i = 0; i < NSQ; i++) {
                int s = f.sq[i];
                for (int j = 0; j < NSQ; j++)
                    if (jump_mask[s] & bit(f.sq[j]))
                        f.adj[i] |= bit(j);
                for (int side = 0; side < 2; side++)
                    if (!(jump_mask[s] & bit(side ? 60 : 4)))
                        f.safe[side] |= bit(i);
            }
        }

        for (int fi = 0; fi < (int)W.size(); fi++) {
            auto &f = W[fi];
            int m = f.raw;
            auto add_edge = [&](int side, int next_raw, int slot_idx) {
                assert(next_raw >= 0 && next_raw < 2500 && fidx[next_raw] >= 0);
                int ni = fidx[next_raw];
                for (int s = 0; s < NSQ; s++)
                    if (s != slot_idx) assert(W[ni].sq[s] == f.sq[s]);
                assert(W[ni].sq[slot_idx] != f.sq[slot_idx]);
                f.next[side].push_back({ni, slot_idx});
            };
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), side = j / 2, h = H[j], step_sq = h ^ 16;
                if (j == wing_p) {
                    if (pt[side] == 1 + (j % 2)) continue;
                    if (d == 0) {
                        add_edge(side, m + P5[j], 32 + j);
                        add_edge(side, m + 2 * P5[j], 36);
                    } else if (d == 1) add_edge(side, m - P5[j], 32 + j);
                    else if (d == 2) add_edge(side, m - 2 * P5[j], 36);
                } else if (j == wing_x) {
                    continue;
                } else {
                    if (d < 2) add_edge(side, m + 2 * P5[j], step_sq - 16);
                    if (pt[side] == 1 + (j % 2)) continue;
                    if (d == 0 || d == 2) add_edge(side, m + P5[j], 32 + j);
                    if (d == 1 || d == 3) add_edge(side, m - P5[j], 32 + j);
                    if (d == 2) add_edge(side, m + 2 * P5[j], step_sq - 16);
                    if (d == 4) add_edge(side, m - 2 * P5[j], step_sq - 16);
                }
            }
            for (int side = 0; side < 2; side++) {
                if (pt[side] == 0) continue;
                if (!((m / 625 >> side) & 1)) {
                    int f_step = side ? 21 : 45;
                    add_edge(side, m + (625 << side), f_step - 16);
                }
            }
        }

        size_t nF = W.size();
        vector<B> have(nF * 2 * K, 0), pend(nF * 2 * K, 0);
        vector<int> q; q.reserve(100000);
        auto add_bits = [&](int fi, int turn, int u, B vbits) {
            size_t pos = ((size_t)fi * 2 + turn) * K + u;
            vbits &= ~have[pos];
            if (!vbits) return;
            if (!pend[pos]) q.push_back((int)pos);
            have[pos] |= vbits;
            pend[pos] |= vbits;
        };

        for (auto &s : seeds) {
            int fi = fidx[s.r]; assert(fi >= 0);
            const auto &f = W[fi];
            B um = s.u_mask;
            int u1 = pop(um), u2 = pop(um); assert(um == 0);
            int iu1 = f.ix[u1], iu2 = f.ix[u2], iv = f.ix[s.v_sq];
            assert(iu1 >= 0 && iu2 >= 0 && iv >= 0 && iu1 != iu2 && iu1 != iv && iu2 != iv);
            int up = pair_id[iu1][iu2];
            assert(!(pair_mask[up] & ~f.safe[0]));
            assert(bit(iv) & f.safe[1]);
            add_bits(fi, s.end_turn, up, bit(iv));
        }

        for (size_t qi = 0; qi < q.size(); qi++) {
            int pos = q[qi];
            int u = pos % K, turn = (pos / K) % 2, fi = pos / (2 * K);
            B vs = pend[pos]; pend[pos] = 0;
            const auto &f = W[fi];
            if (turn == 1) {
                B v_all = 0, tmp = vs;
                while (tmp) v_all |= f.adj[pop(tmp)];
                v_all &= f.safe[1] & ~pair_mask[u];
                if (v_all) add_bits(fi, 0, u, v_all);
            } else {
                int ua = a_idx[u], ub = b_idx[u];
                for (int w = 0; w < 2; w++) {
                    int src = w ? ub : ua, oth = w ? ua : ub;
                    B dests = f.adj[src] & f.safe[0] & ~bit(oth);
                    while (dests) {
                        int d = pop(dests);
                        B v_ok = vs & ~bit(d);
                        if (v_ok) add_bits(fi, 1, pair_id[oth][d], v_ok);
                    }
                }
            }
            for (auto &[ni, slot_idx] : f.next[turn]) {
                if (pair_mask[u] & bit(slot_idx)) continue;
                B v_ok = vs & ~bit(slot_idx);
                if (v_ok) add_bits(ni, 1 - turn, u, v_ok);
            }
        }

        // Check targets: Upper knight sits on p_step (a3 or h3), Lower to move (turn == 1)
        // Corner condition: if corner, one of {u1, u2, v} sits on H[wing_x]!
        long long loc_tar = 0, loc_mj = 0, loc_mnj = 0;
        for (int fi = 0; fi < (int)nF; fi++) {
            const auto &f = W[fi];
            int ip = f.ix[p_step];
            assert(ip >= 0);
            int ic = corner ? f.ix[H[wing_x]] : -1;
            for (int u = 0; u < K; u++) {
                if ((pair_mask[u] & ~f.safe[0]) || !(pair_mask[u] & bit(ip))) continue;
                B vcand = f.safe[1] & ~pair_mask[u];
                while (vcand) {
                    int iv = pop(vcand);
                    if (corner && !(pair_mask[u] & bit(ic)) && iv != ic) continue;
                    loc_tar++;
                    if (!((have[((size_t)fi * 2 + target_turn) * K + u] >> iv) & 1)) {
                        // Check if capturing Upper knight on p_step had any legal incoming jump!
                        B occ = pair_mask[u] | bit(iv);
                        B incoming = f.adj[ip] & f.safe[0] & ~occ;
                        if (incoming) {
                            loc_mj++;
                            #pragma omp critical
                            {
                                int u1 = f.sq[a_idx[u]], u2 = f.sq[b_idx[u]], vsq = f.sq[iv];
                                miss_lines.push_back(tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                    + to_string(p_home) + " raw=" + to_string(f.raw) + " u=("
                                    + to_string(u1) + "," + to_string(u2) + ") v=" + to_string(vsq));
                            }
                        } else {
                            loc_mnj++;
                        }
                    }
                }
            }
        }
        grand_targets += loc_tar;
        grand_misses_jump += loc_mj;
        grand_misses_nojump += loc_mnj;
        ostringstream os;
        os << tag << " x=" << x_sq << " y=" << y_sq << " p=" << p_home
           << " frames=" << nF << " targets=" << loc_tar
           << " miss_jump=" << loc_mj << " miss_nojump=" << loc_mnj;
        out_lines[gi] = os.str();
    }

    for (auto &l : out_lines) cout << l << "\n";
    for (auto &ml : miss_lines) cerr << "MISS_2C " << ml << "\n";
    cout << "========================================================================\n";
    cout << "2c_adv_LX TOTALS (16 groups, time=" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  targets=" << grand_targets << " miss_jump=" << grand_misses_jump
         << " miss_nojump=" << grand_misses_nojump << "\n";
    cout << "========================================================================\n";
    return 0;
}
