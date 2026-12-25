#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using U = uint64_t;
inline U bit(int i) { return U(1) << i; }
inline bool jump(int a, int b) { return abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2; }

int H[4] = {56, 63, 0, 7};
int P5[4] = {1, 5, 25, 125};
inline int dig(int r, int j) { return r / P5[j] % 5; }

// Reflect r (wing digits [a8, h8, a1, h1] and f-bits [f7, f2]) across ranks (J):
// wing 0 (a8) <-> wing 2 (a1), wing 1 (h8) <-> wing 3 (h1), f-bit 0 (f7) <-> f-bit 1 (f2)!
inline int reflect_r(int r) {
    int d0 = dig(r, 0), d1 = dig(r, 1), d2 = dig(r, 2), d3 = dig(r, 3);
    int f0 = (r / 625) & 1, f1 = (r / 1250) & 1;
    return d2 * 1 + d3 * 5 + d0 * 25 + d1 * 125 + f1 * 625 + f0 * 1250;
}

struct Frame {
    U free = 0;
    bool mark[2][64][64] = {};
    vector<pair<int, int>> edges[2]; // (next_state_id, square_that_must_be_empty)
};

struct Node {
    int id, turn, u, v;
};

struct Template {
    string label;
    int X, Y; // Capture 1: Upper pawn X -> Y
    int Z, W; // Capture 2: Lower pawn Z -> W
};

int main(int argc, char **argv) {
    assert(argc == 2);
    // Load exact 1,075 pawn31 residuals
    set<tuple<string, int, int, int, U, U>> bad_exact;
    {
        ifstream in(argv[1]);
        assert(in);
        string tag;
        int x, y, r;
        U um, vm;
        while (in >> tag >> x >> y >> r >> um >> vm) {
            bad_exact.emplace(tag, x, y, r, um, vm);
        }
        assert(bad_exact.size() == 1075);
    }

    vector<int> jumps[64];
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (jump(i, j)) jumps[i].push_back(j);

    vector<Template> templates = {
        {"1c_f7xe6_g2xf3", 53, 44, 14, 21},
        {"1c_f7xg6_e2xf3", 53, 46, 12, 21},
        {"2_a7xb6_b2xc3",  48, 41,  9, 18},
        {"2_f7xe6_e2xd3",  53, 44, 12, 19},
        {"2_f7xg6_g2xh3",  53, 46, 14, 23},
        {"2_h7xg6_g2xf3",  55, 46, 14, 21},
    };

    vector<string> all_tags = {"01", "02", "10", "11", "12", "20", "21", "22"};

    long long grand_total_all = 0, grand_miss_all = 0;
    long long grand_total_turn0 = 0, grand_miss_turn0 = 0;
    long long grand_total_turn0_corner = 0, grand_miss_turn0_corner = 0;

    for (auto &T : templates) {
        int X = T.X, Y = T.Y, Z = T.Z, W = T.W;
        int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
        // Sliders released by vacating Z (Lower home pawn b2=9, e2=12, g2=14):
        //   Z=9 (b2):  Bc1 (2)
        //   Z=12 (e2): Qd1 (3) and Bf1 (5)
        //   Z=14 (g2): Bf1 (5)
        vector<int> sliders;
        if (Z == 9) sliders = {2};
        else if (Z == 12) sliders = {3, 5};
        else if (Z == 14) sliders = {5};
        else assert(false);

        int n_ext = 1 + (int)sliders.size(); // ext=0: base; ext=1..: slider[ext-1] sits on Z!

        for (auto &tag : all_tags) {
            int p[2] = {tag[0] - '0', tag[1] - '0'};
            if (X == 53 && p[0] == 0) continue; // f7 only active for tU != 0!
            bool corner = (wing_x >= 0) && (p[0] != wing_x + 1);
            string tag_rev(tag.rbegin(), tag.rend());

            map<int, Frame> F;
            // State id = ext * 2500 + r
            for (int ext = 0; ext < n_ext; ext++) {
                for (int r = 0; r < 2500; r++) {
                    U occ = 0xffff00000000ffffULL;
                    for (int k : {1, 6, 57, 62, X, Z}) occ ^= bit(k);
                    occ |= bit(Y) | bit(W);
                    bool ok = true;
                    for (int i = 0; i < 4; i++) {
                        int d = dig(r, i), h = H[i];
                        if (p[i / 2] == 1 + (i % 2) && d != 0 && d != 2) ok = false;
                        if ((h ^ 8) == X) {
                            // Upper X-pawn left home (to Y): no edge step on X!
                            if (d >= 2) ok = false;
                        } else {
                            if (d >= 2) {
                                if (occ & bit(h ^ 16)) ok = false; // e.g., W == h3 blocks h2-h3!
                                occ ^= bit(h ^ 8);
                                occ |= bit(h ^ 16);
                            }
                        }
                        if (d % 2) occ ^= bit(h) | bit(h ^ 1);
                        if (d == 4) occ ^= bit(h) | bit(h ^ 8);
                    }
                    for (int j : {0, 1}) {
                        if ((r / 625 >> j) & 1) {
                            int f_home = j ? 13 : 53;
                            if (f_home == X || !p[j] || (occ & bit(f_home ^ 24))) ok = false;
                            occ ^= bit(f_home) | bit(f_home ^ 24);
                        }
                    }
                    if (ok) {
                        assert(__builtin_popcountll(occ) == 28); // 30 pieces minus 2 knights!
                        U free_mask = ~occ;
                        if (ext > 0) {
                            int sl = sliders[ext - 1];
                            assert((occ & bit(sl)) && !(occ & bit(Z)));
                            free_mask ^= (bit(sl) | bit(Z));
                        }
                        F[ext * 2500 + r].free = free_mask;
                    }
                }
            }

            deque<Node> q;
            auto visit = [&](int id, int turn, int u, int v) {
                auto &f = F.at(id);
                if (u == v || !(f.free & bit(u)) || !(f.free & bit(v)) ||
                    jump(u, 4) || jump(v, 60) || f.mark[turn][u][v])
                    return;
                f.mark[turn][u][v] = true;
                q.push_back({id, turn, u, v});
            };

            // Build frame edges and insert reversed-order seeds!
            for (auto &[id, f] : F) {
                int ext = id / 2500;
                int r = id % 2500;

                // Slider edges (Lower moves slider between home square and vacated Z!)
                if (ext == 0) {
                    for (int e = 1; e < n_ext; e++) {
                        f.edges[1].push_back({e * 2500 + r, Z});
                    }
                } else {
                    int sl = sliders[ext - 1];
                    f.edges[1].push_back({r, sl});
                }

                // Rook & edge pawn moves
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    auto link = [&](int nd, int dest) {
                        int nid = ext * 2500 + r + (nd - d) * P5[i];
                        if (F.count(nid)) f.edges[i / 2].push_back({nid, dest});
                    };
                    if (d == 0 || d == 2) link(d + 1, h ^ 1);
                    if (d == 1 || d == 3) link(d - 1, h);
                    if (d == 4) link(2, h);
                    if (d == 2) link(4, h ^ 8);
                    if (d < 2) link(d + 2, h ^ 16);
                }

                // Reserved f-pawn single steps
                for (int k : {0, 1}) {
                    if (!((r / 625 >> k) & 1)) {
                        int nid = id + (625 << k);
                        if (F.count(nid)) f.edges[k].push_back({nid, k ? 21 : 45});
                    }
                }

                // Seeds ONLY in base frame (ext == 0)!
                if (ext != 0) continue;

                int r_ref = reflect_r(r);
                for (int u = 0; u < 64; u++) {
                    if (!(f.free & bit(u)) || jump(u, 4) || u == X || u == Z) continue;
                    for (int v = 0; v < 64; v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60) || v == X || v == Z) continue;
                        // Reversed Capture 1: Lower plays Z -> W (in J-reflected view: Upper plays Z^56 -> W^56).
                        // Extra Lower knight sits on Y (so Y^56 is an Upper knight in J-reflected view!).
                        // Upper pawn is still on X.
                        assert(!jump(Y, 60)); // b6, e6, g6 never attack e8!
                        U u_ref = bit(v ^ 56) | bit(Y ^ 56);
                        U v_ref = bit(u ^ 56);
                        if (!bad_exact.count({tag_rev, Z ^ 56, W ^ 56, r_ref, u_ref, v_ref})) {
                            // After Z->W (paired, Upper to move), Upper plays X->Y, leaving Lower to move (turn = 1)!
                            visit(id, 1, u, v);
                        }
                    }
                }
            }

            // Run BFS!
            while (!q.empty()) {
                auto [id, k, u, v] = q.front();
                q.pop_front();
                auto &f = F.at(id);
                for (int z : jumps[k ? v : u]) {
                    visit(id, 1 - k, k ? u : z, k ? z : v);
                }
                for (auto &[nid, sq] : f.edges[k]) {
                    if (sq != u && sq != v) {
                        visit(nid, 1 - k, u, v);
                    }
                }
            }

            // Tally targets & misses in base frame (ext == 0)!
            long long c_all = 0, m_all = 0;
            long long c_t0 = 0, m_t0 = 0;
            long long c_t0_cor = 0, m_t0_cor = 0;
            for (auto &[id, f] : F) {
                if (id >= 2500) continue; // base frame only
                int r = id;
                bool valid_preD_corner = true;
                if (wing_x >= 0) {
                    int dx = dig(r, wing_x);
                    if (corner && dx != 1) valid_preD_corner = false;
                    if (!corner && dx != 0) valid_preD_corner = false;
                }
                for (int u = 0; u < 64; u++) {
                    if (!(f.free & bit(u)) || jump(u, 4)) continue;
                    for (int v = 0; v < 64; v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60)) continue;
                        for (int k : {0, 1}) {
                            c_all++;
                            if (!f.mark[k][u][v]) { m_all++; if (k == 1) cout << "MISS_T1 " << T.label << " " << tag << " r=" << r << " u=" << u << " v=" << v << "\n"; }
                            if (k == 0) {
                                c_t0++;
                                if (!f.mark[0][u][v]) m_t0++;
                                bool ok_cor = valid_preD_corner;
                                if (ok_cor && corner) {
                                    int csq = H[wing_x];
                                    if (u != csq && v != csq) ok_cor = false;
                                }
                                if (ok_cor) {
                                    c_t0_cor++;
                                    if (!f.mark[0][u][v]) {
                                        m_t0_cor++;
                                        cout << "MISS_T0 " << T.label << " " << tag << " "
                                             << X << " " << Y << " " << Z << " " << W << " "
                                             << r << " " << u << " " << v << "\n";
                                    }
                                }
                            }
                        }
                    }
                }
            }
            grand_total_all += c_all;
            grand_miss_all += m_all;
            grand_total_turn0 += c_t0;
            grand_miss_turn0 += m_t0;
            grand_total_turn0_corner += c_t0_cor;
            grand_miss_turn0_corner += m_t0_cor;
            cerr << T.label << " " << tag
                 << " all=" << c_all << " miss_all=" << m_all
                 << " t0=" << c_t0 << " miss_t0=" << m_t0
                 << " t0_preD=" << c_t0_cor << " miss_t0_preD=" << m_t0_cor << "\n";
        }
    }
    cout << "SUMMARY"
         << " grand_all=" << grand_total_all << " miss_all=" << grand_miss_all
         << " grand_t0=" << grand_total_turn0 << " miss_t0=" << grand_miss_turn0
         << " grand_t0_preD=" << grand_total_turn0_corner
         << " miss_t0_preD=" << grand_miss_turn0_corner << "\n";
    return 0;
}
