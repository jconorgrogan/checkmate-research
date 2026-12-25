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
    int X, Y;      // Capture 1: Upper home X -> Y
    int Z_home;    // Capture 2 pawn home square (a2/f2/h2 or a7/f7/h7)
    int Z_src;     // Capture 2 stepped square (a3/f3/h3 or a6/f6/h6)
    int W;         // Capture 2 landing square (b4/e4/g4 or b5/e5/g5)
    int col2;      // 1 = Lower, 0 = Upper
};

struct FrameA {
    U free = 0;
    bool mark[2][64][64] = {};
    vector<pair<int, int>> edges[2];
};

struct FrameB {
    U free = 0;
    vector<uint8_t> mark; // [2][64][64]
    vector<pair<int, int>> edges[2];
};

struct Res {
    string label;
    int col2;
    long long target_cnt = 0;
    long long miss_cnt = 0;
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

    // ALL 12 STEPPED_CAP2 III-preD templates reaching 28p/4p & 27p/0-1p!
    vector<Template> templates = {
        // 6 Lower stepped Cap2 (col2=1, target turn=0)
        {"a7xb6_L_f3xe4", 48, 41, 13, 21, 28, 1},
        {"a7xb6_L_f3xg4", 48, 41, 13, 21, 30, 1},
        {"a7xb6_L_h3xg4", 48, 41, 15, 23, 30, 1},
        {"f7xe6_L_a3xb4", 53, 44,  8, 16, 25, 1},
        {"f7xg6_L_a3xb4", 53, 46,  8, 16, 25, 1},
        {"h7xg6_L_a3xb4", 55, 46,  8, 16, 25, 1},
        // 6 Upper stepped Cap2 (col2=0, target turn=1)
        {"a7xb6_U_f6xe5", 48, 41, 53, 45, 36, 0},
        {"a7xb6_U_f6xg5", 48, 41, 53, 45, 38, 0},
        {"a7xb6_U_h6xg5", 48, 41, 55, 47, 38, 0},
        {"f7xe6_U_a6xb5", 53, 44, 48, 40, 33, 0},
        {"f7xg6_U_a6xb5", 53, 46, 48, 40, 33, 0},
        {"h7xg6_U_a6xb5", 55, 46, 48, 40, 33, 0},
    };
    assert(templates.size() == 12);

    vector<string> all_tags = {"01", "02", "10", "11", "12", "20", "21", "22"};
    vector<pair<int, string>> jobs;
    for (int ti = 0; ti < (int)templates.size(); ti++) {
        const auto &T = templates[ti];
        for (auto &tag : all_tags) {
            int p[2] = {tag[0] - '0', tag[1] - '0'};
            if (T.X == 53 && p[0] == 0) continue; // f7 Cap1 requires tU != 0
            if (T.Z_home == 53 && p[0] == 0) continue; // f7-f6 step requires tU != 0
            if (T.Z_home == 13 && p[1] == 0) continue; // f2-f3 step requires tL != 0
            jobs.push_back({ti, tag});
        }
    }

    vector<Res> results(jobs.size());

    #pragma omp parallel for schedule(dynamic, 1)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        auto [ti, tag] = jobs[ji];
        const auto &T = templates[ti];
        int X = T.X, Y = T.Y, Zh = T.Z_home, Zs = T.Z_src, W = T.W;
        int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
        int wing_z = (Zh == 48) ? 0 : (Zh == 55 ? 1 : (Zh == 8 ? 2 : (Zh == 15 ? 3 : -1)));
        int p[2] = {tag[0] - '0', tag[1] - '0'};
        bool corner = (wing_x >= 0) && (p[0] != wing_x + 1);

        // If wing_z >= 0 and that rook is NOT reserved, allow rook on Zs (rank 3/6) as ext=1 for a 3-cycle {H[wing_z], Zh, Zs}!
        bool has_rook_ext = (wing_z >= 0) && (p[wing_z / 2] != 1 + (wing_z % 2));
        int n_ext = has_rook_ext ? 2 : 1;

        Res res;
        res.label = T.label + "_" + tag;
        res.col2 = T.col2;

        auto build_occ = [&](int ext, int r, bool &ok) -> U {
            U occ = 0xffff00000000ffffULL;
            for (int k : {1, 6, 57, 62, X, Zh}) occ ^= bit(k);
            occ |= bit(Y) | bit(W);
            ok = true;
            for (int i = 0; i < 4; i++) {
                int d = dig(r, i), h = H[i];
                if (p[i / 2] == 1 + (i % 2) && d != 0 && d != 2) ok = false;
                if (i == wing_x) {
                    if (d >= 2) ok = false;
                } else if (i == wing_z) {
                    // Z_home already stepped & captured onto W! So d MUST be in {2, 3, 4} (matching export_holes.py!).
                    if (d < 2) ok = false;
                    // Note: pawn already removed from Zh and placed on W (not on Zs!).
                } else if (d >= 2) {
                    if (occ & bit(h ^ 16)) ok = false;
                    occ ^= bit(h ^ 8); occ |= bit(h ^ 16);
                }
                if (d % 2) occ ^= bit(h) | bit(h ^ 1);
                if (d == 4) occ ^= bit(h) | bit(h ^ 8);
            }
            for (int j : {0, 1}) {
                int f_home = j ? 13 : 53;
                int fbit = (r / 625 >> j) & 1;
                if (f_home == X) {
                    if (fbit) ok = false;
                } else if (f_home == Zh) {
                    // export_holes.py sets fbit = 1 when f7/f2 stepped and captured! Require fbit == 1!
                    if (!fbit) ok = false;
                } else if (fbit) {
                    if (!p[j] || (occ & bit(f_home ^ 24))) ok = false;
                    occ ^= bit(f_home) | bit(f_home ^ 24);
                }
            }
            if (!ok) return 0;
            assert(__builtin_popcountll(occ) == 28);
            if (ext == 1) {
                // Rook on wing_z sits on Zs (rank 3/6); require d == 2 (rook came from H[wing_z] or Zh)!
                if (dig(r, wing_z) != 2) { ok = false; return 0; }
                int h = H[wing_z];
                assert((occ & bit(h)) && !(occ & bit(Zs)));
                occ ^= bit(h) | bit(Zs);
            }
            return occ;
        };

        if (T.col2 == 1) {
            // === Lower stepped Cap2 (1 Black N u, 1 White N v; target turn=0) ===
            string tag_rev(tag.rbegin(), tag.rend());
            map<int, FrameA> F;
            for (int ext = 0; ext < n_ext; ext++) {
                for (int r = 0; r < 2500; r++) {
                    bool ok;
                    U occ = build_occ(ext, r, ok);
                    if (ok) F[ext * 2500 + r].free = ~occ;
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
                int id = kv.first; auto &f = kv.second;
                int ext = id / 2500, r = id % 2500;
                // Rook ext edges on wing_z: {H[wing_z] (ext=0,d=2), Zh (ext=0,d=4), Zs (ext=1,d=2)} mutually connected!
                // Wait: H[wing_z] <-> Zs passes through Zh (must be empty!); Zh <-> Zs is 1 square!
                // Let's handle 1-square edges + 2-square edge (requiring Zh empty via edge sq check? No, only 1 square check in edge!):
                // Wait: if we store a BITMASK of squares that must be empty on each edge, H <-> Zs checks bit(Zh)|bit(Zs)!
                // Even simpler: use 1-square edges (d=2 <-> d=4 <-> ext=1) AND check H<->Zs in BFS!
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    if (ext == 1 && i == wing_z) continue;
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
                if (has_rook_ext) {
                    int d = dig(r, wing_z), h = H[wing_z];
                    if (ext == 0 && d == 4) {
                        int nid = 2500 + r - 2 * P5[wing_z]; // ext=1, d=2 (rook on Zs)
                        if (F.count(nid)) f.edges[wing_z / 2].push_back({nid, Zs});
                    } else if (ext == 1 && d == 2) {
                        int nid = r + 2 * P5[wing_z]; // ext=0, d=4 (rook on Zh)
                        if (F.count(nid)) f.edges[wing_z / 2].push_back({nid, Zh});
                    }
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
                    if (!(f.free & bit(u)) || jump(u, 4) || u == X || u == Zs) continue;
                    for (int v = 0; v < 64; v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60) || v == X || v == Zs) continue;
                        U u_ref = bit(v ^ 56) | bit(Y ^ 56);
                        U v_ref = bit(u ^ 56);
                        if (!bad_exact.count({tag_rev, Zs ^ 56, W ^ 56, r_ref, u_ref, v_ref})) {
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
                // Direct 2-square rook move H[wing_z] <-> Zs (requires BOTH Zh and dest empty of knights!)
                if (has_rook_ext && k == wing_z / 2) {
                    int ext = id / 2500, r = id % 2500;
                    if (ext == 0 && dig(r, wing_z) == 2 && u != Zh && v != Zh && u != Zs && v != Zs) {
                        int nid = 2500 + r;
                        if (F.count(nid)) visit(nid, 1 - k, u, v);
                    } else if (ext == 1 && dig(r, wing_z) == 2 && u != Zh && v != Zh && u != H[wing_z] && v != H[wing_z]) {
                        int nid = r;
                        if (F.count(nid)) visit(nid, 1 - k, u, v);
                    }
                }
            }
            for (auto &kv : F) {
                int id = kv.first; auto &f = kv.second;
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
                        bool ok_cor = valid_cor;
                        if (ok_cor && corner) {
                            int csq = H[wing_x];
                            if (u != csq && v != csq) ok_cor = false;
                        }
                        if (ok_cor) {
                            res.target_cnt++;
                            if (!f.mark[0][u][v]) {
                                res.miss_cnt++;
                                if (res.miss_lines.size() < 10)
                                    res.miss_lines.push_back(res.label + " r=" + to_string(r) + " u=" + to_string(u) + " v=" + to_string(v));
                            }
                        }
                    }
                }
            }
        } else {
            // === Upper stepped Cap2 (2 Black N u1<u2, 0 White N; target turn=1) ===
            map<int, FrameB> F;
            for (int ext = 0; ext < n_ext; ext++) {
                for (int r = 0; r < 2500; r++) {
                    bool ok;
                    U occ = build_occ(ext, r, ok);
                    if (ok) {
                        auto &fr = F[ext * 2500 + r];
                        fr.free = ~occ;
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
                int id = kv.first; auto &f = kv.second;
                int ext = id / 2500, r = id % 2500;
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    if (ext == 1 && i == wing_z) continue;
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
                if (has_rook_ext) {
                    int d = dig(r, wing_z);
                    if (ext == 0 && d == 4) {
                        int nid = 2500 + r - 2 * P5[wing_z];
                        if (F.count(nid)) f.edges[wing_z / 2].push_back({nid, Zs});
                    } else if (ext == 1 && d == 2) {
                        int nid = r + 2 * P5[wing_z];
                        if (F.count(nid)) f.edges[wing_z / 2].push_back({nid, Zh});
                    }
                }
                for (int k : {0, 1}) {
                    if (!((r / 625 >> k) & 1)) {
                        int nid = id + (625 << k);
                        if (F.count(nid)) f.edges[k].push_back({nid, k ? 21 : 45});
                    }
                }
                if (ext != 0) continue;
                for (int u1 = 0; u1 < 64; u1++) {
                    if (!(f.free & bit(u1)) || jump(u1, 4) || u1 == X || u1 == Zs) continue;
                    for (int u2 = u1 + 1; u2 < 64; u2++) {
                        if (!(f.free & bit(u2)) || jump(u2, 4) || u2 == X || u2 == Zs) continue;
                        U um = bit(u1) | bit(u2);
                        for (int v0 : jumps[Y]) {
                            if (v0 == u1 || v0 == u2 || v0 == X || v0 == Zs) continue;
                            if (!(f.free & bit(v0)) || jump(v0, 60)) continue;
                            if (!bad_exact.count({tag, Zs, W, r, um, bit(v0)})) {
                                visit(id, 1, u1, u2);
                                break;
                            }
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
                if (has_rook_ext && k == wing_z / 2) {
                    int ext = id / 2500, r = id % 2500;
                    if (ext == 0 && dig(r, wing_z) == 2 && u1 != Zh && u2 != Zh && u1 != Zs && u2 != Zs) {
                        int nid = 2500 + r;
                        if (F.count(nid)) visit(nid, 1 - k, u1, u2);
                    } else if (ext == 1 && dig(r, wing_z) == 2 && u1 != Zh && u2 != Zh && u1 != H[wing_z] && u2 != H[wing_z]) {
                        int nid = r;
                        if (F.count(nid)) visit(nid, 1 - k, u1, u2);
                    }
                }
            }
            for (auto &kv : F) {
                int id = kv.first; auto &f = kv.second;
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
                        bool ok_cor = valid_cor;
                        if (ok_cor && corner) {
                            int csq = H[wing_x];
                            if (u1 != csq && u2 != csq) ok_cor = false;
                        }
                        if (ok_cor) {
                            res.target_cnt++;
                            if (!f.mark[(1 * 64 + u1) * 64 + u2]) {
                                res.miss_cnt++;
                                if (res.miss_lines.size() < 10)
                                    res.miss_lines.push_back(res.label + " r=" + to_string(r) + " u1=" + to_string(u1) + " u2=" + to_string(u2));
                            }
                        }
                    }
                }
            }
        }
        results[ji] = std::move(res);
    }

    long long lo_tot = 0, lo_miss = 0, up_tot = 0, up_miss = 0;
    for (auto &res : results) {
        if (res.col2 == 1) { lo_tot += res.target_cnt; lo_miss += res.miss_cnt; }
        else { up_tot += res.target_cnt; up_miss += res.miss_cnt; }
        if (res.miss_cnt > 0) {
            cout << "MISS_GROUP " << res.label << " targets=" << res.target_cnt << " miss=" << res.miss_cnt << "\n";
            for (auto &ml : res.miss_lines) cout << "  " << ml << "\n";
        }
    }
    cout << "SUMMARY_12_STEPPED_CAP2:\n";
    cout << "  Lower stepped (6 tmpl): targets=" << lo_tot << " miss=" << lo_miss << "\n";
    cout << "  Upper stepped (6 tmpl): targets=" << up_tot << " miss=" << up_miss << "\n";
    return 0;
}
