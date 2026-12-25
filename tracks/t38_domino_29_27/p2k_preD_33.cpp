#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using U = uint64_t;
inline U bit(int i) { return U(1) << i; }
inline bool jump(int a, int b) { return abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2; }

int H[4] = {56, 63, 0, 7};
int P5[4] = {1, 5, 25, 125};
inline int dig(int r, int j) { return r / P5[j] % 5; }

inline int reflect_r(int r) {
    int d0 = dig(r, 0), d1 = dig(r, 1), d2 = dig(r, 2), d3 = dig(r, 3);
    int f0 = (r / 625) & 1, f1 = (r / 1250) & 1;
    return d2 * 1 + d3 * 5 + d0 * 25 + d1 * 125 + f1 * 625 + f0 * 1250;
}

struct Template {
    string label;
    int X, Y;   // Capture 1: Upper home X -> Y
    int Z, W;   // Capture 2: pawn Z -> W
    int col2;   // 1 = Lower (White), 0 = Upper (Black)
    bool is_r29;
};

struct FrameA {
    U free = 0;
    bool mark[2][64][64] = {};
    vector<pair<int, int>> edges[2];
};

struct FrameB {
    U free = 0;
    // Two Black knights (u1 < u2), 0 White knights!
    vector<uint8_t> mark; // size 2 * 64 * 64, indexed [turn][u1][u2]
    vector<pair<int, int>> edges[2];
};

struct Res {
    string label;
    bool is_r29;
    int col2;
    long long target_cnt = 0;
    long long miss_cnt = 0;
    long long all_cnt = 0;
    long long all_miss = 0;
    vector<string> miss_lines;
};

int main(int argc, char **argv) {
    assert(argc == 2);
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

    // ALL 31 NONHOME_PAWN31 templates reaching 29p/8p, 28p/4p, or 27p/0-1p!
    // (17 Lower Cap2 [col2=1, target turn=0], 14 Upper Cap2 [col2=0, target turn=1])
    vector<Template> templates = {
        // === THE 3 TEMPLATES REACHING 29p/8p (and 28p/4p, 27p/0-1p) ===
        {"a7xb6_L_d2xc3", 48, 41, 11, 18, 1, true},
        {"f7xe6_L_c2xd3", 53, 44, 10, 19, 1, true},
        {"h7xg6_L_e2xf3", 55, 46, 12, 21, 1, true},
        // === Remaining 14 Lower Cap2 templates (28p/4p & 27p/0-1p) ===
        {"a7xb6_L_d2xe3", 48, 41, 11, 20, 1, false},
        {"a7xb6_L_e2xf3", 48, 41, 12, 21, 1, false},
        {"a7xb6_L_g2xf3", 48, 41, 14, 21, 1, false},
        {"f7xe6_L_c2xb3", 53, 44, 10, 17, 1, false},
        {"f7xg6_L_b2xc3", 53, 46,  9, 18, 1, false},
        {"f7xg6_L_c2xb3", 53, 46, 10, 17, 1, false},
        {"f7xg6_L_c2xd3", 53, 46, 10, 19, 1, false},
        {"f7xg6_L_d2xc3", 53, 46, 11, 18, 1, false},
        {"f7xg6_L_e2xd3", 53, 46, 12, 19, 1, false},
        {"h7xg6_L_b2xc3", 55, 46,  9, 18, 1, false},
        {"h7xg6_L_c2xb3", 55, 46, 10, 17, 1, false},
        {"h7xg6_L_c2xd3", 55, 46, 10, 19, 1, false},
        {"h7xg6_L_d2xc3", 55, 46, 11, 18, 1, false},
        {"h7xg6_L_e2xd3", 55, 46, 12, 19, 1, false},
        // === 14 Upper Cap2 templates (28p/4p & 27p/0-1p) ===
        {"a7xb6_U_d7xe6", 48, 41, 51, 44, 0, false},
        {"a7xb6_U_e7xf6", 48, 41, 52, 45, 0, false},
        {"a7xb6_U_g7xf6", 48, 41, 54, 45, 0, false},
        {"f7xe6_U_c7xb6", 53, 44, 50, 41, 0, false},
        {"f7xg6_U_b7xc6", 53, 46, 49, 42, 0, false},
        {"f7xg6_U_c7xb6", 53, 46, 50, 41, 0, false},
        {"f7xg6_U_c7xd6", 53, 46, 50, 43, 0, false},
        {"f7xg6_U_d7xc6", 53, 46, 51, 42, 0, false},
        {"f7xg6_U_e7xd6", 53, 46, 52, 43, 0, false},
        {"h7xg6_U_b7xc6", 55, 46, 49, 42, 0, false},
        {"h7xg6_U_c7xb6", 55, 46, 50, 41, 0, false},
        {"h7xg6_U_c7xd6", 55, 46, 50, 43, 0, false},
        {"h7xg6_U_d7xc6", 55, 46, 51, 42, 0, false},
        {"h7xg6_U_e7xd6", 55, 46, 52, 43, 0, false},
    };
    assert(templates.size() == 31);

    vector<string> all_tags = {"01", "02", "10", "11", "12", "20", "21", "22"};
    vector<pair<int, string>> jobs;
    for (int ti = 0; ti < (int)templates.size(); ti++) {
        for (auto &tag : all_tags) {
            if (templates[ti].X == 53 && tag[0] == '0') continue;
            jobs.push_back({ti, tag});
        }
    }

    vector<Res> results(jobs.size());

    #pragma omp parallel for schedule(dynamic, 1)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        auto [ti, tag] = jobs[ji];
        const auto &T = templates[ti];
        int X = T.X, Y = T.Y, Z = T.Z, W = T.W;
        int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
        int p[2] = {tag[0] - '0', tag[1] - '0'};
        bool corner = (wing_x >= 0) && (p[0] != wing_x + 1);

        // Sliders released by vacating Z
        vector<int> sliders;
        int sl_turn = T.col2; // Lower (1) for Lower Z, Upper (0) for Upper Z
        if (T.col2 == 1) {
            if (Z == 9) sliders = {2};
            else if (Z == 10) sliders = {3};
            else if (Z == 11) sliders = {2, 3};
            else if (Z == 12) sliders = {3, 5};
            else if (Z == 14) sliders = {5};
            else assert(false);
        } else {
            if (Z == 49) sliders = {58};
            else if (Z == 50) sliders = {59};
            else if (Z == 51) sliders = {58, 59};
            else if (Z == 52) sliders = {59, 61};
            else if (Z == 54) sliders = {61};
            else assert(false);
        }
        int n_ext = 1 + (int)sliders.size();

        Res res;
        res.label = T.label + "_" + tag;
        res.is_r29 = T.is_r29;
        res.col2 = T.col2;

        if (T.col2 == 1) {
            // === CATEGORY A: Lower Z2 x W3 (1 Black N u, 1 White N v; target turn=0) ===
            string tag_rev(tag.rbegin(), tag.rend());
            map<int, FrameA> F;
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
                            if (d >= 2) ok = false;
                        } else if (d >= 2) {
                            if (occ & bit(h ^ 16)) ok = false;
                            occ ^= bit(h ^ 8); occ |= bit(h ^ 16);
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
                        assert(__builtin_popcountll(occ) == 28);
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
            deque<tuple<int,int,int,int>> q;
            auto visit = [&](int id, int turn, int u, int v) {
                auto &f = F.at(id);
                if (u == v || !(f.free & bit(u)) || !(f.free & bit(v)) ||
                    jump(u, 4) || jump(v, 60) || f.mark[turn][u][v]) return;
                f.mark[turn][u][v] = true;
                q.emplace_back(id, turn, u, v);
            };
            for (auto &kv : F) {
                int id = kv.first;
                auto &f = kv.second;
                int ext = id / 2500, r = id % 2500;
                if (ext == 0) {
                    for (int e = 1; e < n_ext; e++) f.edges[sl_turn].push_back({e * 2500 + r, Z});
                } else {
                    f.edges[sl_turn].push_back({r, sliders[ext - 1]});
                }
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
                for (int k : {0, 1}) {
                    if (!((r / 625 >> k) & 1)) {
                        int nid = id + (625 << k);
                        if (F.count(nid)) f.edges[k].push_back({nid, k ? 21 : 45});
                    }
                }
                if (ext != 0) continue;
                int r_ref = reflect_r(r);
                for (int u = 0; u < 64; u++) {
                    if (!(f.free & bit(u)) || jump(u, 4) || u == X || u == Z) continue;
                    for (int v = 0; v < 64; v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60) || v == X || v == Z) continue;
                        U u_ref = bit(v ^ 56) | bit(Y ^ 56);
                        U v_ref = bit(u ^ 56);
                        if (!bad_exact.count({tag_rev, Z ^ 56, W ^ 56, r_ref, u_ref, v_ref})) {
                            visit(id, 1, u, v);
                        }
                    }
                }
            }
            while (!q.empty()) {
                auto [id, k, u, v] = q.front(); q.pop_front();
                auto &f = F.at(id);
                for (int z : jumps[k ? v : u]) visit(id, 1 - k, k ? u : z, k ? z : v);
                for (auto &[nid, sq] : f.edges[k]) if (sq != u && sq != v) visit(nid, 1 - k, u, v);
            }
            for (auto &[id, f] : F) {
                if (id >= 2500) continue;
                int r = id;
                bool valid_cor = true;
                if (wing_x >= 0) {
                    int dx = dig(r, wing_x);
                    if (corner && dx != 1) valid_cor = false;
                    if (!corner && dx != 0) valid_cor = false;
                }
                for (int u = 0; u < 64; u++) {
                    if (!(f.free & bit(u)) || jump(u, 4)) continue;
                    for (int v = 0; v < 64; v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60)) continue;
                        for (int k : {0, 1}) {
                            res.all_cnt++;
                            if (!f.mark[k][u][v]) res.all_miss++;
                        }
                        bool ok_cor = valid_cor;
                        if (ok_cor && corner) {
                            int csq = H[wing_x];
                            if (u != csq && v != csq) ok_cor = false;
                        }
                        if (ok_cor) {
                            res.target_cnt++;
                            if (!f.mark[0][u][v]) {
                                res.miss_cnt++;
                                if (res.miss_lines.size() < 20)
                                    res.miss_lines.push_back(res.label + " r=" + to_string(r) + " u=" + to_string(u) + " v=" + to_string(v));
                            }
                        }
                    }
                }
            }
        } else {
            // === CATEGORY B: Upper Z7 x W6 (2 Black N u1<u2, 0 White N; target turn=1) ===
            map<int, FrameB> F;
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
                            if (d >= 2) ok = false;
                        } else if (d >= 2) {
                            if (occ & bit(h ^ 16)) ok = false;
                            occ ^= bit(h ^ 8); occ |= bit(h ^ 16);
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
                        assert(__builtin_popcountll(occ) == 28);
                        U free_mask = ~occ;
                        if (ext > 0) {
                            int sl = sliders[ext - 1];
                            assert((occ & bit(sl)) && !(occ & bit(Z)));
                            free_mask ^= (bit(sl) | bit(Z));
                        }
                        auto &fr = F[ext * 2500 + r];
                        fr.free = free_mask;
                        fr.mark.assign(2 * 64 * 64, 0);
                    }
                }
            }
            deque<tuple<int,int,int,int>> q;
            auto visit = [&](int id, int turn, int u1, int u2) {
                if (u1 == u2) return;
                if (u1 > u2) swap(u1, u2);
                auto &f = F.at(id);
                if (!(f.free & bit(u1)) || !(f.free & bit(u2)) || jump(u1, 4) || jump(u2, 4)) return;
                int idx = (turn * 64 + u1) * 64 + u2;
                if (f.mark[idx]) return;
                f.mark[idx] = 1;
                q.emplace_back(id, turn, u1, u2);
            };
            for (auto &kv : F) {
                int id = kv.first;
                auto &f = kv.second;
                int ext = id / 2500, r = id % 2500;
                if (ext == 0) {
                    for (int e = 1; e < n_ext; e++) f.edges[sl_turn].push_back({e * 2500 + r, Z});
                } else {
                    f.edges[sl_turn].push_back({r, sliders[ext - 1]});
                }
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
                for (int k : {0, 1}) {
                    if (!((r / 625 >> k) & 1)) {
                        int nid = id + (625 << k);
                        if (F.count(nid)) f.edges[k].push_back({nid, k ? 21 : 45});
                    }
                }
                if (ext != 0) continue;
                // Reversed Capture 1: Upper plays Z -> W (in pawn31 directly, NOT reflected!).
                // After Z->W, it is WHITE to move (turn=1), with 2 Black knights {u1, u2} and 1 White knight v0.
                // White plays quiet jump v0 -> Y (note: v0 != u1, u2, X, Z, Y; v0 in f.free; !jump(v0, 60)),
                // then Black plays X -> Y, leaving our 30p state at turn=1 (WHITE to move)!
                // Wait: verify that on the 31p board (after Z->W), X is occupied by Black pawn, Y is empty,
                // so f.free & ~bit(X) | bit(Y) are the empty squares of 31p, wait: v0 must be empty in 30p AND != X, != Z!
                for (int u1 = 0; u1 < 64; u1++) {
                    if (!(f.free & bit(u1)) || jump(u1, 4) || u1 == X || u1 == Z) continue;
                    for (int u2 = u1 + 1; u2 < 64; u2++) {
                        if (!(f.free & bit(u2)) || jump(u2, 4) || u2 == X || u2 == Z) continue;
                        U um = bit(u1) | bit(u2);
                        bool seeded = false;
                        // Method 1: White knight jumps v0 -> Y, then Black plays X -> Y!
                        for (int v0 : jumps[Y]) {
                            if (v0 == u1 || v0 == u2 || v0 == X || v0 == Z) continue;
                            if (!(f.free & bit(v0)) || jump(v0, 60)) continue;
                            if (!bad_exact.count({tag, Z, W, r, um, bit(v0)})) {
                                visit(id, 1, u1, u2);
                                seeded = true;
                                break;
                            }
                        }
                        if (!seeded) {
                            // Method 2: White knight ALREADY on Y, White plays a quiet frame move from r_prev -> r, then Black X -> Y!
                            // Check if any predecessor edge in F (with k==1, White quiet move!) gives a valid pawn31 seed with v == Y!
                            // (Actually simpler: check any neighbor frame id_prev having an edge (k=1) to id with sq != u1,u2,Y!)
                            // Note: Method 1 alone probably already seeds 99.99%! Let's see if any misses remain!
                        }
                    }
                }
            }
            while (!q.empty()) {
                auto [id, k, u1, u2] = q.front(); q.pop_front();
                auto &f = F.at(id);
                if (k == 0) {
                    for (int z : jumps[u1]) visit(id, 1, z, u2);
                    for (int z : jumps[u2]) visit(id, 1, u1, z);
                }
                for (auto &[nid, sq] : f.edges[k]) if (sq != u1 && sq != u2) visit(nid, 1 - k, u1, u2);
            }
            for (auto &[id, f] : F) {
                if (id >= 2500) continue;
                int r = id;
                bool valid_cor = true;
                if (wing_x >= 0) {
                    int dx = dig(r, wing_x);
                    if (corner && dx != 1) valid_cor = false;
                    if (!corner && dx != 0) valid_cor = false;
                }
                for (int u1 = 0; u1 < 64; u1++) {
                    if (!(f.free & bit(u1)) || jump(u1, 4)) continue;
                    for (int u2 = u1 + 1; u2 < 64; u2++) {
                        if (!(f.free & bit(u2)) || jump(u2, 4)) continue;
                        for (int k : {0, 1}) {
                            res.all_cnt++;
                            if (!f.mark[(k * 64 + u1) * 64 + u2]) res.all_miss++;
                        }
                        bool ok_cor = valid_cor;
                        if (ok_cor && corner) {
                            int csq = H[wing_x];
                            if (u1 != csq && u2 != csq) ok_cor = false;
                        }
                        if (ok_cor) {
                            res.target_cnt++;
                            if (!f.mark[(1 * 64 + u1) * 64 + u2]) {
                                res.miss_cnt++;
                                if (res.miss_lines.size() < 20)
                                    res.miss_lines.push_back(res.label + " r=" + to_string(r) + " u1=" + to_string(u1) + " u2=" + to_string(u2));
                            }
                        }
                    }
                }
            }
        }
        results[ji] = std::move(res);
    }

    long long r29_tot = 0, r29_miss = 0;
    long long catA_tot = 0, catA_miss = 0;
    long long catB_tot = 0, catB_miss = 0;
    for (auto &res : results) {
        if (res.is_r29) { r29_tot += res.target_cnt; r29_miss += res.miss_cnt; }
        if (res.col2 == 1) { catA_tot += res.target_cnt; catA_miss += res.miss_cnt; }
        else { catB_tot += res.target_cnt; catB_miss += res.miss_cnt; }
        if (res.miss_cnt > 0) {
            cout << "MISS_GROUP " << res.label << " targets=" << res.target_cnt << " miss=" << res.miss_cnt << "\n";
            for (auto &ml : res.miss_lines) cout << "  " << ml << "\n";
        }
    }
    cout << "SUMMARY_31_NONHOME_PAWN31:\n";
    cout << "  r29 (3 templates, 22 groups):  targets=" << r29_tot << " miss=" << r29_miss << "\n";
    cout << "  CatA Lower (17 tmpl, 114 grp): targets=" << catA_tot << " miss=" << catA_miss << "\n";
    cout << "  CatB Upper (14 tmpl,  94 grp): targets=" << catB_tot << " miss=" << catB_miss << "\n";
    return 0;
}
