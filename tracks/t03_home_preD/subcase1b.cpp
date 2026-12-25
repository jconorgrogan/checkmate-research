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
    int sq[NSQ];
    int ix[64];
    B adj[NSQ] = {};
    B safe[2] = {};
    vector<pair<int,int>> next[2]; // (next_frame_idx, slot_that_must_be_empty_and_is_swapped)
    // Wait: when a rook or pawn moves, does a knight slot's physical square move?
    // CAREFUL! Let's check!
    // If rook moves from s1 to s2 (where s2 was a vacant slot `k`), then after the move,
    // `s2` is occupied by the rook and `s1` is now a vacant slot!
    // If `sq[k]` changes from `s2` to `s1`, then ALL OTHER 36 slots keep the EXACT SAME index!
    // And since `k` had to be empty before the move (`!(occ & bit(k))`), NO knight is at index `k`!
    // Therefore ALL knight indices (u, v) remain 100% IDENTICAL across the edge!
    // We will ASSERT this invariant for EVERY edge!
};

struct Seed {
    string tag;
    int x, y, p_home, r, v_sq, end_turn, hmc;
    B u_mask;
};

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
            a_idx[n_p] = i;
            b_idx[n_p] = j;
            pair_mask[n_p] = bit(i) | bit(j);
            n_p++;
        }
    assert(n_p == K);

    // Load verified seeds
    map<tuple<string,int,int,int>, vector<Seed>> seed_map;
    ifstream sin(argv[1]);
    assert(sin);
    string line;
    while (getline(sin, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        Seed s;
        string cm;
        ss >> s.tag >> s.x >> s.y >> s.p_home >> cm >> s.r >> s.u_mask >> s.v_sq >> s.end_turn >> s.hmc;
        assert(s.end_turn == 0 || s.end_turn == 1);
        assert(s.hmc == (s.end_turn == 1 ? 0 : 1));
        seed_map[{s.tag, s.x, s.y, s.p_home}].push_back(s);
    }

    long long grand_targets = 0, grand_misses = 0, grand_unreachable_jump_misses = 0;
    int groups = 0;

    for (auto &[key_t, seeds] : seed_map) {
        auto [tag, x_sq, y_sq, p_home] = key_t;
        groups++;
        int tU = tag[0] - '0', tL = tag[1] - '0';
        int pt[2] = {tU, tL};
        int wing_x = (x_sq == 48) ? 0 : (x_sq == 55 ? 1 : -1);
        int wing_p = -1;
        for (int j = 0; j < 4; j++) if ((H[j] ^ 8) == p_home) wing_p = j;
        assert(wing_p >= 0 && wing_p != wing_x);
        bool corner = (wing_x >= 0) && (tU != wing_x + 1);
        int victim_side = (p_home < 16) ? 1 : 0; // 1 = Lower pawn (a2/h2), 0 = Upper pawn (a7/h7)
        int p_step = p_home ^ 24; // a3=16, h3=23, a6=40, h6=47

        vector<Frame> W;
        vector<int> fidx(2500, -1);

        // Enumerate all valid frames
        for (int m = 0; m < 2500; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                if (j == wing_p) {
                    // Pawn already absent: rook at corner (0), adj (1), or vacated pawn-home (2)
                    if (d > 2) ok = false;
                    if (pt[j / 2] == 1 + (j % 2) && d != 0) ok = false;
                } else if (j == wing_x) {
                    // X pawn moved to Y: if corner, rook MUST be on adj (1); else reserved on corner (0)
                    if (d != (corner ? 1 : 0)) ok = false;
                } else {
                    if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
                }
            }
            for (int side = 0; side < 2; side++) {
                if ((m / 625 >> side) & 1) {
                    if (pt[side] == 0) ok = false;
                    if (side == 0 && x_sq == 53) ok = false;
                }
            }
            if (ok) {
                fidx[m] = (int)W.size();
                Frame f;
                f.raw = m;
                W.push_back(f);
            }
        }

        // Initialize slot mappings for each frame so single-move transitions only change ONE slot!
        // Base 37 slots:
        //   0..31: ranks 3..6 (squares 16..47), with slot[y_sq - 16] = x_sq!
        //   32..35: knight home squares H[j]^1 (b8=57, g8=62, b1=1, g1=6)
        //   36: p_home (vacated victim pawn home square!)
        // When wing j != wing_p, wing_x moves:
        //   - pawn steps (d >= 2): slot[(H[j]^16) - 16] changes from (H[j]^16) to (H[j]^8)
        //   - rook moves to adj (d==1 or d==3): slot[32+j] changes from (H[j]^1) to H[j]
        //   - rook moves to pawn-home (d==4): slot[(H[j]^16) - 16] changes from (H[j]^8) to H[j]
        // When wing j == wing_p moves (p_home is slot 36!):
        //   - d == 0: rook on H, slot[32+j]=H^1, slot[36]=H^8
        //   - d == 1: rook on H^1, slot[32+j]=H, slot[36]=H^8  (0 <-> 1 swaps slot 32+j!)
        //   - d == 2: rook on H^8, slot[32+j]=H^1, slot[36]=H  (0 <-> 2 swaps slot 36!)
        // When wing j == wing_x:
        //   - corner==false (d==0): rook on H, slot[32+j]=H^1
        //   - corner==true  (d==1): rook on H^1, slot[32+j]=H  (knight trapped on H!)
        // When f-pawn steps (bit `side` set):
        //   - slot[(side ? 21 : 45) - 16] changes from (f3/f6) to (f2/f7)!
        for (auto &f : W) {
            int m = f.raw;
            fill(f.ix, f.ix + 64, -1);
            for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
            f.sq[y_sq - 16] = x_sq;
            for (int j = 0; j < 4; j++) f.sq[32 + j] = H[j] ^ 1;
            f.sq[36] = p_home;

            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                int h = H[j], p = h ^ 8, step_sq = h ^ 16;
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

        // Build and ASSERT slot-preserving edges!
        for (int fi = 0; fi < (int)W.size(); fi++) {
            auto &f = W[fi];
            int m = f.raw;
            auto add_edge = [&](int side, int next_raw, int slot_idx) {
                assert(next_raw >= 0 && next_raw < 2500 && fidx[next_raw] >= 0);
                int ni = fidx[next_raw];
                // ASSERT: EVERY slot except slot_idx has IDENTICAL physical square!
                for (int s = 0; s < NSQ; s++) {
                    if (s != slot_idx) assert(W[ni].sq[s] == f.sq[s]);
                }
                assert(W[ni].sq[slot_idx] != f.sq[slot_idx]);
                f.next[side].push_back({ni, slot_idx});
            };
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), side = j / 2, h = H[j], step_sq = h ^ 16;
                if (j == wing_p) {
                    if (pt[side] == 1 + (j % 2)) continue; // reserved rook
                    if (d == 0) {
                        add_edge(side, m + P5[j], 32 + j);     // R: H -> H^1
                        add_edge(side, m + 2 * P5[j], 36);     // R: H -> H^8
                    } else if (d == 1) {
                        add_edge(side, m - P5[j], 32 + j);     // R: H^1 -> H
                    } else if (d == 2) {
                        add_edge(side, m - 2 * P5[j], 36);     // R: H^8 -> H
                    }
                } else if (j == wing_x) {
                    // Rook either reserved on corner or trapped behind corner knight
                    continue;
                } else {
                    if (d < 2) add_edge(side, m + 2 * P5[j], step_sq - 16); // pawn single step
                    if (pt[side] == 1 + (j % 2)) continue; // reserved rook
                    if (d == 0 || d == 2) add_edge(side, m + P5[j], 32 + j);
                    if (d == 1 || d == 3) add_edge(side, m - P5[j], 32 + j);
                    if (d == 2) add_edge(side, m + 2 * P5[j], step_sq - 16);
                    if (d == 4) add_edge(side, m - 2 * P5[j], step_sq - 16);
                }
            }
            for (int side = 0; side < 2; side++) {
                if (pt[side] == 0) continue;
                if (side == 0 && x_sq == 53) continue;
                if (!((m / 625 >> side) & 1)) {
                    int f_step = side ? 21 : 45;
                    add_edge(side, m + (625 << side), f_step - 16);
                }
            }
        }

        // BFS state: (frame_idx, turn, u_pair_idx, v_slot_idx)
        // Store as vector<uint64_t> bitset: W.size() * 2 * K uint64_t words (bit v)!
        size_t nF = W.size();
        vector<B> have(nF * 2 * K, 0);
        vector<B> pend(nF * 2 * K, 0);
        vector<int> q;
        q.reserve(100000);

        auto add_bits = [&](int fi, int turn, int u, B vbits) {
            size_t pos = ((size_t)fi * 2 + turn) * K + u;
            vbits &= ~have[pos];
            if (!vbits) return;
            if (!pend[pos]) q.push_back((int)pos);
            have[pos] |= vbits;
            pend[pos] |= vbits;
        };

        // Insert each verified seed ONLY at its explicitly verified end_turn!
        for (auto &s : seeds) {
            int fi = fidx[s.r];
            assert(fi >= 0);
            auto &f = W[fi];
            B um = s.u_mask;
            int u1 = pop(um), u2 = pop(um);
            assert(um == 0);
            int iu1 = f.ix[u1], iu2 = f.ix[u2], iv = f.ix[s.v_sq];
            assert(iu1 >= 0 && iu2 >= 0 && iv >= 0 && iu1 != iu2 && iu1 != iv && iu2 != iv);
            int up = pair_id[iu1][iu2];
            assert(!(pair_mask[up] & ~f.safe[0]));
            assert(bit(iv) & f.safe[1]);
            add_bits(fi, s.end_turn, up, bit(iv));
        }

        // Run exact BFS
        for (size_t qi = 0; qi < q.size(); qi++) {
            int pos = q[qi];
            int u = pos % K;
            int turn = (pos / K) % 2;
            int fi = pos / (2 * K);
            B vs = pend[pos];
            pend[pos] = 0;
            auto &f = W[fi];
            if (turn == 1) {
                // Lower moves knight v
                B dest = 0, z = vs;
                while (z) dest |= f.adj[pop(z)];
                add_bits(fi, 0, u, dest & ~pair_mask[u] & f.safe[1]);
            } else {
                // Upper moves one of its two knights
                for (int i : {a_idx[u], b_idx[u]}) {
                    B z = f.adj[i] & ~pair_mask[u] & f.safe[0];
                    int other = a_idx[u] ^ b_idx[u] ^ i;
                    while (z) {
                        int j = pop(z);
                        add_bits(fi, 1, pair_id[j][other], vs & ~bit(j));
                    }
                }
            }
            // Frame edges (rook or restricted pawn moves by `turn`)
            for (auto &[ni, slot_idx] : f.next[turn]) {
                if (!(pair_mask[u] & bit(slot_idx))) {
                    add_bits(ni, 1 - turn, u, vs & ~bit(slot_idx));
                }
            }
        }

        // Check EVERY geometric target state right after N x p_step!
        // Target requirements:
        //   - Capturer knight occupies p_step (slot_p = f.ix[p_step], always p_step - 16!)
        //   - Turn is `victim_side` (1 if Lower a3/h3 taken, 0 if Upper a6/h6 taken)
        //   - If corner == true: one knight (of either color) occupies H[wing_x] (slot 32 + wing_x)
        //   - All knights on distinct non-checking squares
        long long targets = 0, misses = 0, no_jump = 0;
        for (int fi = 0; fi < (int)nF; fi++) {
            auto &f = W[fi];
            int ps = f.ix[p_step];
            assert(ps >= 0 && f.sq[ps] == p_step);
            int c_slot = corner ? (32 + wing_x) : -1;

            if (victim_side == 1) {
                // Upper knight on ps, turn = 1 (Lower to move)
                // Also test: does Upper knight on ps have a legal incoming jump from a vacant non-checking square?
                for (int u = 0; u < K; u++) {
                    if (!(pair_mask[u] & bit(ps))) continue;
                    if (pair_mask[u] & ~f.safe[0]) continue;
                    B vs = f.safe[1] & ~pair_mask[u];
                    if (corner && !(pair_mask[u] & bit(c_slot))) vs &= bit(c_slot);
                    targets += __builtin_popcountll(vs);
                    B miss_vs = vs & ~have[((size_t)fi * 2 + 1) * K + u];
                    while (miss_vs) {
                        int v = pop(miss_vs);
                        // Check if Upper knight on ps had ANY valid pre-capture origin
                        B occ = pair_mask[u] | bit(v);
                        B orig = f.adj[ps] & ~occ & f.safe[0];
                        if (!orig) { no_jump++; continue; }
                        misses++;
                        if (misses <= 20) {
                            int other_u = (a_idx[u] == ps) ? b_idx[u] : a_idx[u];
                            cout << "MISS " << tag << " " << x_sq << " " << y_sq << " " << p_home
                                 << " r=" << f.raw << " u=(" << f.sq[ps] << "," << f.sq[other_u]
                                 << ") v=" << f.sq[v] << "\n";
                        }
                    }
                }
            } else {
                // Lower knight on ps (v == ps), turn = 0 (Upper to move)
                for (int u = 0; u < K; u++) {
                    if (pair_mask[u] & (bit(ps) | ~f.safe[0])) continue;
                    if (corner && !(pair_mask[u] & bit(c_slot))) continue; // v is at ps != c_slot!
                    targets++;
                    if (!(have[((size_t)fi * 2 + 0) * K + u] & bit(ps))) {
                        B occ = pair_mask[u] | bit(ps);
                        B orig = f.adj[ps] & ~occ & f.safe[1];
                        if (!orig) { no_jump++; continue; }
                        misses++;
                        if (misses <= 20) {
                            cout << "MISS " << tag << " " << x_sq << " " << y_sq << " " << p_home
                                 << " r=" << f.raw << " u=(" << f.sq[a_idx[u]] << "," << f.sq[b_idx[u]]
                                 << ") v=" << f.sq[ps] << "\n";
                        }
                    }
                }
            }
        }
        grand_targets += targets;
        grand_misses += misses;
        grand_unreachable_jump_misses += no_jump;
        cerr << tag << " " << x_sq << " " << y_sq << " " << p_home
             << " frames=" << nF << " targets=" << targets
             << " misses=" << misses << " no_jump=" << no_jump << "\n";
    }
    cout << "SUMMARY groups=" << groups
         << " total_targets=" << grand_targets
         << " misses_with_jump=" << grand_misses
         << " misses_no_jump=" << grand_unreachable_jump_misses << "\n";
    return 0;
}
