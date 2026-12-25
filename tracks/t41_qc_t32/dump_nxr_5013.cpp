// Track t32 (SA-32): Exact 37-slot Bitset BFS for III-preD N x R (unreserved rook)
// across ALL 4 home diagonals x ALL 8 castling tags x ALL unreserved rooks = 68 jobs!
// Inserts ONLY explicitly chess.Board()-verified seeds from seeds_nxr.txt at exact end_turn!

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
    int sq[NSQ], ix[64];
    B adj[NSQ] = {}, safe[2] = {};
    vector<pair<int,int>> next[2];
};

struct Seed {
    string tag;
    int x, y, r_home, r, v_sq, end_turn, hmc;
    B u_mask;
};

int main(int argc, char **argv) {
    assert(argc == 2);
    double t0 = omp_get_wtime();
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i % 8 - j % 8) * abs(i / 8 - j / 8) == 2)
                jump_mask[i] |= bit(j);
    int np = 0;
    for (int i = 0; i < NSQ; i++)
        for (int j = i + 1; j < NSQ; j++) {
            pair_id[i][j] = pair_id[j][i] = np;
            a_idx[np] = i; b_idx[np] = j;
            pair_mask[np] = bit(i) | bit(j);
            np++;
        }
    assert(np == K);

    map<tuple<string,int,int,int>, vector<Seed>> seed_map;
    ifstream sin(argv[1]);
    assert(sin);
    string line;
    while (getline(sin, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        Seed s; string cm;
        ss >> s.tag >> s.x >> s.y >> s.r_home >> cm >> s.r >> s.u_mask >> s.v_sq >> s.end_turn >> s.hmc;
        assert(s.end_turn == 0 || s.end_turn == 1);
        seed_map[{s.tag, s.x, s.y, s.r_home}].push_back(s);
    }

    vector<pair<tuple<string,int,int,int>, vector<Seed>>> groups(seed_map.begin(), seed_map.end());
    assert(groups.size() == 68);

    long long grand_tar = 0, grand_mj = 0, grand_mnj = 0;
    vector<string> logs(groups.size());
    vector<string> misses;

    #pragma omp parallel for schedule(dynamic) reduction(+:grand_tar,grand_mj,grand_mnj)
    for (int gi = 0; gi < (int)groups.size(); gi++) {
        auto [tag, x_sq, y_sq, r_home] = groups[gi].first;
        const auto &seeds = groups[gi].second;
        int tU = tag[0] - '0', tL = tag[1] - '0';
        int pt[2] = {tU, tL};
        int wing_x = (x_sq == 48) ? 0 : (x_sq == 55 ? 1 : -1);
        int wing_r = -1;
        for (int j = 0; j < 4; j++) if (H[j] == r_home) wing_r = j;
        assert(wing_r >= 0);
        bool corner_x = (wing_x >= 0) && (tU != wing_x + 1);
        // Capturer is Lower knight if R is Upper (wing_r < 2) -> target_turn = 0 (Upper to move).
        // Capturer is Upper knight if R is Lower (wing_r >= 2) -> target_turn = 1 (Lower to move).
        int r_side = wing_r / 2; // 0=Upper rook, 1=Lower rook
        int target_turn = r_side; // side that lost R moves next!

        vector<Frame> W;
        vector<int> fidx(2500, -1);
        for (int m = 0; m < 2500; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                if (j == wing_r && j == wing_x) {
                    // Both X7 moved to Y6 AND R absent! Only d == 0!
                    if (d != 0) ok = false;
                } else if (j == wing_r) {
                    // R absent, pawn either home (0) or stepped (2)
                    if (d != 0 && d != 2) ok = false;
                } else if (j == wing_x) {
                    if (d != (corner_x ? 1 : 0)) ok = false;
                } else {
                    if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
                }
            }
            for (int side = 0; side < 2; side++) {
                if (((m / 625) >> side) & 1) {
                    if (pt[side] == 0) ok = false;
                    if (side == 0 && x_sq == 53) ok = false;
                }
            }
            if (ok) {
                fidx[m] = (int)W.size();
                Frame f; f.raw = m;
                W.push_back(f);
            }
        }

        // 37 slots per frame:
        //   0..31: ranks 3..6 (16..47), with slot[y_sq - 16] = x_sq
        //   32..35: H[j]^1
        //   36: r_home (vacated rook corner square!)
        for (auto &f : W) {
            int m = f.raw;
            fill(f.ix, f.ix + 64, -1);
            for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
            f.sq[y_sq - 16] = x_sq;
            for (int j = 0; j < 4; j++) f.sq[32 + j] = H[j] ^ 1;
            f.sq[36] = r_home;

            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), h = H[j], p = h ^ 8, step_sq = h ^ 16;
                if (j == wing_r && j == wing_x) {
                    // R absent, X7 moved to Y6 -> slot[y_sq-16]=x_sq, slot[32+j]=h^1, slot[36]=h!
                } else if (j == wing_r) {
                    if (d == 2) f.sq[step_sq - 16] = p;
                } else if (j == wing_x) {
                    if (d == 1) f.sq[32 + j] = h;
                } else {
                    if (d == 1 || d == 3) f.sq[32 + j] = h;
                    if (d >= 2) f.sq[step_sq - 16] = p;
                    if (d == 4) f.sq[step_sq - 16] = h;
                }
            }
            for (int side = 0; side < 2; side++) {
                if (((m / 625) >> side) & 1) {
                    int fh = side ? 13 : 53, fs = side ? 21 : 45;
                    f.sq[fs - 16] = fh;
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
                    if (jump_mask[s] & bit(f.sq[j])) f.adj[i] |= bit(j);
                for (int side = 0; side < 2; side++)
                    if (!(jump_mask[s] & bit(side ? 60 : 4))) f.safe[side] |= bit(i);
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
                if (j == wing_r && j == wing_x) {
                    continue;
                } else if (j == wing_r) {
                    if (d == 0) add_edge(side, m + 2 * P5[j], step_sq - 16);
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
                if (side == 0 && x_sq == 53) continue;
                if (!(((m / 625) >> side) & 1)) {
                    int fs = side ? 21 : 45;
                    add_edge(side, m + (625 << side), fs - 16);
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
                B vall = 0, tmp = vs;
                while (tmp) vall |= f.adj[pop(tmp)];
                vall &= f.safe[1] & ~pair_mask[u];
                if (vall) add_bits(fi, 0, u, vall);
            } else {
                int ua = a_idx[u], ub = b_idx[u];
                for (int w = 0; w < 2; w++) {
                    int src = w ? ub : ua, oth = w ? ua : ub;
                    B dests = f.adj[src] & f.safe[0] & ~bit(oth);
                    while (dests) {
                        int d = pop(dests);
                        B vok = vs & ~bit(d);
                        if (vok) add_bits(fi, 1, pair_id[oth][d], vok);
                    }
                }
            }
            for (auto &[ni, slot_idx] : f.next[turn]) {
                if (pair_mask[u] & bit(slot_idx)) continue;
                B vok = vs & ~bit(slot_idx);
                if (vok) add_bits(ni, 1 - turn, u, vok);
            }
        }

        // Check targets: capturing knight sits on a valid square of captured R!
        long long loc_tar = 0, loc_mj = 0, loc_mnj = 0;
        for (int fi = 0; fi < (int)nF; fi++) {
            const auto &f = W[fi];
            int dr = dig(f.raw, wing_r);
            vector<int> r_sqs;
            if (wing_r == wing_x) {
                // R was trapped on H^1 behind corner knight on H!
                r_sqs = {r_home ^ 1};
            } else {
                r_sqs = {r_home, r_home ^ 1};
                if (dr == 2) r_sqs.push_back(r_home ^ 8);
            }
            int ic = corner_x ? f.ix[H[wing_x]] : -1;

            for (int rsq : r_sqs) {
                int ir = f.ix[rsq];
                assert(ir >= 0);
                if (r_side == 0) {
                    // Upper rook captured by Lower knight v (v == ir, turn == 0)
                    assert(f.safe[1] & bit(ir));
                    for (int u = 0; u < K; u++) {
                        if ((pair_mask[u] & ~f.safe[0]) || (pair_mask[u] & bit(ir))) continue;
                        if (corner_x && !(pair_mask[u] & bit(ic)) && ir != ic) continue;
                        loc_tar++;
                        if (!((have[((size_t)fi * 2 + 0) * K + u] >> ir) & 1)) {
                            B occ = pair_mask[u] | bit(ir);
                            // Incoming Lower jump must not originate from trapped corner (unless corner_x & wing_r==wing_x where corner has Upper knight)
                            B inc = f.adj[ir] & f.safe[1] & ~occ;
                            if (inc) {
                                loc_mj++;
                                #pragma omp critical
                                {
                                    misses.push_back(tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                        + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                                        + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " " + to_string(rsq));
                                }
                            } else {
                                loc_mnj++;
                                #pragma omp critical
                                {
                                    misses.push_back("NOJUMP " + tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                        + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                                        + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " " + to_string(rsq));
                                }
                            }
                        }
                    }
                } else {
                    // Lower rook captured by Upper knight (ir in pair_mask[u], turn == 1)
                    assert(f.safe[0] & bit(ir));
                    for (int u = 0; u < K; u++) {
                        if ((pair_mask[u] & ~f.safe[0]) || !(pair_mask[u] & bit(ir))) continue;
                        B vcand = f.safe[1] & ~pair_mask[u];
                        while (vcand) {
                            int iv = pop(vcand);
                            if (corner_x && !(pair_mask[u] & bit(ic)) && iv != ic) continue;
                            loc_tar++;
                            if (!((have[((size_t)fi * 2 + 1) * K + u] >> iv) & 1)) {
                                B occ = pair_mask[u] | bit(iv);
                                B inc = f.adj[ir] & f.safe[0] & ~occ;
                                if (inc) {
                                    loc_mj++;
                                    #pragma omp critical
                                    {
                                        misses.push_back(tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                            + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                                            + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " " + to_string(f.sq[iv]));
                                    }
                                } else {
                                    loc_mnj++;
                                    #pragma omp critical
                                    {
                                        misses.push_back("NOJUMP " + tag + " " + to_string(x_sq) + " " + to_string(y_sq) + " "
                                            + to_string(r_home) + " " + to_string(rsq) + " " + to_string(f.raw)
                                            + " " + to_string(f.sq[a_idx[u]]) + " " + to_string(f.sq[b_idx[u]]) + " " + to_string(f.sq[iv]));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        grand_tar += loc_tar; grand_mj += loc_mj; grand_mnj += loc_mnj;
        ostringstream os;
        os << tag << " x=" << x_sq << " y=" << y_sq << " R=" << r_home
           << " frames=" << nF << " targets=" << loc_tar
           << " miss_jump=" << loc_mj << " miss_nojump=" << loc_mnj;
        logs[gi] = os.str();
    }

    for (auto &l : logs) cout << l << "\n";
    for (auto &m : misses) cerr << "MISS_NXR " << m << "\n";
    cout << "========================================================================\n";
    cout << "III-preD N x R (unreserved rook, 68 jobs, time="
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  targets=" << grand_tar << " miss_jump=" << grand_mj << " miss_nojump=" << grand_mnj << "\n";
    cout << "========================================================================\n";
    return 0;
}
