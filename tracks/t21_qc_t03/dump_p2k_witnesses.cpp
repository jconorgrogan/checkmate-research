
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
inline int reflect_r(int r) {
    int d0 = dig(r, 0), d1 = dig(r, 1), d2 = dig(r, 2), d3 = dig(r, 3);
    int f0 = (r / 625) & 1, f1 = (r / 1250) & 1;
    return d2 * 1 + d3 * 5 + d0 * 25 + d1 * 125 + f1 * 625 + f0 * 1250;
}
struct Parent { int pid, pturn, pu, pv, mv_from, mv_to; };
struct Frame {
    U free = 0;
    int16_t dist[2][64][64];
    Parent par[2][64][64];
    vector<tuple<int, int, int, int>> edges[2]; // (nid, dest_must_be_empty, from_sq, to_sq)
    Frame() { memset(dist, -1, sizeof(dist)); }
};
struct Node { int id, turn, u, v; };
struct Template { string label; int X, Y, Z, W; };

int main(int argc, char **argv) {
    assert(argc == 2);
    set<tuple<string, int, int, int, U, U>> bad_exact;
    {
        ifstream in(argv[1]);
        assert(in);
        string tag; int x, y, r; U um, vm;
        while (in >> tag >> x >> y >> r >> um >> vm) bad_exact.emplace(tag, x, y, r, um, vm);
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
    for (auto &T : templates) {
        int X = T.X, Y = T.Y, Z = T.Z, W = T.W;
        int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
        vector<int> sliders = (Z == 9) ? vector<int>{2} : ((Z == 12) ? vector<int>{3, 5} : vector<int>{5});
        int n_ext = 1 + (int)sliders.size();
        for (auto &tag : all_tags) {
            int p[2] = {tag[0] - '0', tag[1] - '0'};
            if (X == 53 && p[0] == 0) continue;
            bool corner = (wing_x >= 0) && (p[0] != wing_x + 1);
            string tag_rev(tag.rbegin(), tag.rend());
            map<int, Frame> F;
            for (int ext = 0; ext < n_ext; ext++) {
                for (int r = 0; r < 2500; r++) {
                    U occ = 0xffff00000000ffffULL;
                    for (int k : {1, 6, 57, 62, X, Z}) occ ^= bit(k);
                    occ |= bit(Y) | bit(W);
                    bool ok = true;
                    for (int i = 0; i < 4; i++) {
                        int d = dig(r, i), h = H[i];
                        if (p[i / 2] == 1 + (i % 2) && d != 0 && d != 2) ok = false;
                        if ((h ^ 8) == X) { if (d >= 2) ok = false; }
                        else if (d >= 2) {
                            if (occ & bit(h ^ 16)) ok = false;
                            occ ^= bit(h ^ 8); occ |= bit(h ^ 16);
                        }
                        if (d % 2) occ ^= bit(h) | bit(h ^ 1);
                        if (d == 4) occ ^= bit(h) | bit(h ^ 8);
                    }
                    for (int j : {0, 1}) {
                        if ((r / 625 >> j) & 1) {
                            int fh = j ? 13 : 53;
                            if (fh == X || !p[j] || (occ & bit(fh ^ 24))) ok = false;
                            occ ^= bit(fh) | bit(fh ^ 24);
                        }
                    }
                    if (ok) {
                        U fm = ~occ;
                        if (ext > 0) fm ^= (bit(sliders[ext - 1]) | bit(Z));
                        F[ext * 2500 + r].free = fm;
                    }
                }
            }
            deque<Node> q;
            auto visit = [&](int id, int turn, int u, int v, int16_t dval, Parent pr) {
                auto &f = F.at(id);
                if (u == v || !(f.free & bit(u)) || !(f.free & bit(v)) ||
                    jump(u, 4) || jump(v, 60) || f.dist[turn][u][v] >= 0) return;
                f.dist[turn][u][v] = dval;
                f.par[turn][u][v] = pr;
                q.push_back({id, turn, u, v});
            };
            for (auto &[id, f] : F) {
                int ext = id / 2500, r = id % 2500;
                if (ext == 0) {
                    for (int e = 1; e < n_ext; e++) f.edges[1].push_back({e * 2500 + r, Z, sliders[e - 1], Z});
                } else {
                    f.edges[1].push_back({r, sliders[ext - 1], Z, sliders[ext - 1]});
                }
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    auto link = [&](int nd, int frm, int dst) {
                        int nid = ext * 2500 + r + (nd - d) * P5[i];
                        if (F.count(nid)) f.edges[i / 2].push_back({nid, dst, frm, dst});
                    };
                    if (d == 0 || d == 2) link(d + 1, h, h ^ 1);
                    if (d == 1 || d == 3) link(d - 1, h ^ 1, h);
                    if (d == 4) link(2, h ^ 8, h);
                    if (d == 2) link(4, h, h ^ 8);
                    if (d < 2) link(d + 2, h ^ 8, h ^ 16);
                }
                for (int k : {0, 1}) {
                    if (!((r / 625 >> k) & 1)) {
                        int nid = id + (625 << k);
                        if (F.count(nid)) f.edges[k].push_back({nid, k ? 21 : 45, k ? 13 : 53, k ? 21 : 45});
                    }
                }
                if (ext != 0) continue;
                int r_ref = reflect_r(r);
                for (int u = 0; u < 64; u++) {
                    if (!(f.free & bit(u)) || jump(u, 4) || u == X || u == Z) continue;
                    for (int v = 0; v < 64; v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60) || v == X || v == Z) continue;
                        U u_ref = bit(v ^ 56) | bit(Y ^ 56), v_ref = bit(u ^ 56);
                        if (!bad_exact.count({tag_rev, Z ^ 56, W ^ 56, r_ref, u_ref, v_ref}))
                            visit(id, 1, u, v, 0, {-1, -1, -1, -1, -1, -1});
                    }
                }
            }
            while (!q.empty()) {
                auto [id, k, u, v] = q.front(); q.pop_front();
                auto &f = F.at(id);
                int16_t nd = f.dist[k][u][v] + 1;
                for (int z : jumps[k ? v : u])
                    visit(id, 1 - k, k ? u : z, k ? z : v, nd, {id, k, u, v, k ? v : u, z});
                for (auto &[nid, sq, frm, dst] : f.edges[k])
                    if (sq != u && sq != v)
                        visit(nid, 1 - k, u, v, nd, {id, k, u, v, frm, dst});
            }
            // Dump up to 3 depth-3 witnesses (preferring slider paths!) and 2 depth-1 witnesses per group!
            int got1 = 0, got3 = 0, got3_slider = 0;
            for (auto &[id, f] : F) {
                if (id >= 2500) continue;
                int r = id;
                bool vp = true;
                if (wing_x >= 0) {
                    int dx = dig(r, wing_x);
                    if (corner && dx != 1) vp = false;
                    if (!corner && dx != 0) vp = false;
                }
                if (!vp) continue;
                for (int u = 0; u < 64 && (got1 < 2 || got3 < 3 || got3_slider < 3); u++) {
                    if (!(f.free & bit(u)) || jump(u, 4)) continue;
                    for (int v = 0; v < 64 && (got1 < 2 || got3 < 3 || got3_slider < 3); v++) {
                        if (v == u || !(f.free & bit(v)) || jump(v, 60)) continue;
                        if (corner && u != H[wing_x] && v != H[wing_x]) continue;
                        int d0 = f.dist[0][u][v];
                        assert(d0 >= 0);
                        // Reconstruct path
                        if (d0 == 1 && got1 < 2) {
                            got1++;
                        } else if (d0 == 3) {
                            // Check if it uses slider
                            bool uses_sl = false;
                            int ci = id, ck = 0, cu = u, cv = v;
                            while (F.at(ci).dist[ck][cu][cv] > 0) {
                                if (ci >= 2500) uses_sl = true;
                                auto pr = F.at(ci).par[ck][cu][cv];
                                ci = pr.pid; ck = pr.pturn; cu = pr.pu; cv = pr.pv;
                            }
                            if (uses_sl && got3_slider < 3) got3_slider++;
                            else if (!uses_sl && got3 < 3) got3++;
                            else continue;
                        } else continue;
                        vector<pair<int,int>> mvs;
                        int ci = id, ck = 0, cu = u, cv = v;
                        while (F.at(ci).dist[ck][cu][cv] > 0) {
                            auto pr = F.at(ci).par[ck][cu][cv];
                            mvs.push_back({pr.mv_from, pr.mv_to});
                            ci = pr.pid; ck = pr.pturn; cu = pr.pu; cv = pr.pv;
                        }
                        reverse(mvs.begin(), mvs.end());
                        assert(ci < 2500 && ck == 1);
                        cout << T.label << " " << tag << " " << X << " " << Y << " " << Z << " " << W
                             << " d=" << d0 << " seed=" << ci << "," << cu << "," << cv
                             << " tgt=" << r << "," << u << "," << v << " mvs=";
                        for (size_t i = 0; i < mvs.size(); i++) {
                            if (i) cout << ",";
                            cout << mvs[i].first << "-" << mvs[i].second;
                        }
                        cout << "\n";
                    }
                }
            }
        }
    }
    return 0;
}
