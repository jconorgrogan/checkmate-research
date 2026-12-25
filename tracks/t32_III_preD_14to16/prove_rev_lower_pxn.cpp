// Track t32 (SA-32): Exact Reversed-Order BFS Prover for ALL III-preD Lower P x N Templates
// (Capture 1 = Upper home diag X7 x Y6, Capture 2 = Lower pawn Z x W taking an Upper knight)
// across ALL 4 home diagonals x ALL 8 castling tags whenever J(Z x W, tag) is in pawn31/full.log!
//
// Uses exact 1,075 bitmask exclusion set (holes_bitmasks.txt: tag, wp, bp, wr, br, uk, vk)
// AND exact pawn31/step.cpp S1-S4 rules (including landing < 40 stepped captures and corner suppression).

#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U = uint64_t;
static inline U bit(int i) { return U(1) << i; }
static inline bool jump(int a, int b) { return abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2; }
static inline U reflect_mask(U m) { return __builtin_bswap64(m); }

static const int H[4] = {56, 63, 0, 7};
static const int P5[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return r / P5[j] % 5; }

struct HoleKey {
    string tag;
    U wp, bp, wr, br, uk, vk;
    bool operator<(const HoleKey &o) const {
        return tie(tag, wp, bp, wr, br, uk, vk) < tie(o.tag, o.wp, o.bp, o.wr, o.br, o.uk, o.vk);
    }
};

struct Frame {
    int id; // ext * 2500 + r
    U free_mask = 0;
    U wp = 0, bp = 0, wr = 0, br = 0; // exact piece bitmasks in base frame (ext == 0)
    bool mark[2][64][64] = {};
    vector<pair<int,int>> edges[2]; // (next_frame_idx, dest_sq_that_must_be_empty)
};

struct Job {
    string diag, tag, label;
    int X, Y, Z, W;
    bool z_stepped; // true if Z is on rank 3 (a3=16, f3=21, h3=23)
    int z_home;     // home square of Z (Z if rank 2, Z-8 if rank 3)
};

int main(int argc, char **argv) {
    assert(argc == 3);
    double t0 = omp_get_wtime();

    set<HoleKey> bad_exact;
    {
        ifstream in(argv[1]);
        assert(in);
        HoleKey k;
        while (in >> k.tag >> k.wp >> k.bp >> k.wr >> k.br >> k.uk >> k.vk) {
            bad_exact.insert(k);
        }
        assert(bad_exact.size() == 1075);
    }
    set<tuple<string,int,int>> p31_fams;
    {
        ifstream in(argv[2]);
        assert(in);
        string t; int s, d;
        while (in >> t >> s >> d) p31_fams.emplace(t, s, d);
        assert(p31_fams.size() == 138);
    }

    vector<int> jumps[64];
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (jump(i, j)) jumps[i].push_back(j);

    vector<tuple<string,int,int>> diags = {
        {"a7xb6", 48, 41},
        {"f7xe6", 53, 44},
        {"f7xg6", 53, 46},
        {"h7xg6", 55, 46},
    };
    vector<string> all_tags = {"01", "02", "10", "11", "12", "20", "21", "22"};

    // Enumerate ALL Lower P x N Capture-2 templates (both home rank 2 and stepped a3/f3/h3)!
    // Skip <= 13 blocked pawns (already 100% closed by Checkmate-47 + SA-3!).
    auto sqname = [](int s) {
        return string(1, 'a' + s % 8) + char('1' + s / 8);
    };

    vector<Job> jobs;
    int skipped_not_in_p31 = 0;
    vector<string> not_in_p31_list;

    for (auto &[dname, X, Y] : diags) {
        int xf = X % 8, yf = Y % 8;
        // All Lower pawn captures: rank 2 (8..15) + stepped (a3=16, f3=21, h3=23)
        vector<pair<int,bool>> z_cands;
        for (int s = 8; s < 16; s++) z_cands.push_back({s, false});
        for (int s : {16, 21, 23}) z_cands.push_back({s, true});

        for (auto [Z, z_stepped] : z_cands) {
            int zf = Z % 8, zr = Z / 8;
            int z_home = z_stepped ? (Z - 8) : Z;
            for (int df : {-1, 1}) {
                int wf = zf + df;
                if (wf < 0 || wf > 7) continue;
                int W = (zr + 1) * 8 + wf;
                // Compute min_blocked to skip <= 13 (already closed by C47 + SA-3)
                int mb = 0;
                for (int f = 0; f < 8; f++) {
                    vector<int> ws, bs;
                    if (f != zf) ws.push_back(1);
                    if (f == wf) ws.push_back(W / 8);
                    if (f != xf) bs.push_back(6);
                    if (f == yf) bs.push_back(5);
                    if (!ws.empty() && !bs.empty()) {
                        int maxb = *max_element(bs.begin(), bs.end());
                        int minw = *min_element(ws.begin(), ws.end());
                        for (int r : ws) if (r < maxb) mb++;
                        for (int r : bs) if (r > minw) mb++;
                    }
                }
                if (mb <= 13) continue; // Already closed by SA-3 + C47!

                for (auto &tag : all_tags) {
                    int tU = tag[0] - '0', tL = tag[1] - '0';
                    if (X == 53 && tU == 0) continue;
                    if (z_stepped && z_home == 13 && tL == 0) continue; // f2-f3 requires tL != 0!
                    string tag_rev(tag.rbegin(), tag.rend());
                    int w_ref = W ^ 56;
                    if (!p31_fams.count({tag_rev, zf, w_ref})) {
                        skipped_not_in_p31++;
                        not_in_p31_list.push_back(dname + " " + tag + " L_" + sqname(Z) + "x" + sqname(W));
                        continue;
                    }
                    jobs.push_back({dname, tag, dname + "_L_" + sqname(Z) + "x" + sqname(W),
                                    X, Y, Z, W, z_stepped, z_home});
                }
            }
        }
    }

    cerr << "Lower P x N jobs in pawn31: " << jobs.size()
         << " (not in pawn31 / double-home reserved: " << skipped_not_in_p31 << ")\n";

    long long grand_t0_preD = 0, grand_miss_t0_preD = 0;
    long long grand_miss_corner_p31 = 0, grand_miss_other = 0;
    vector<string> job_logs(jobs.size());
    vector<string> sample_misses;

    #pragma omp parallel for schedule(dynamic) reduction(+:grand_t0_preD,grand_miss_t0_preD,grand_miss_corner_p31,grand_miss_other)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        const auto &J = jobs[ji];
        int X = J.X, Y = J.Y, Z = J.Z, W = J.W;
        int z_home = J.z_home, zf = Z % 8;
        int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
        int wing_z = (z_home == 8) ? 2 : (z_home == 15 ? 3 : -1);
        int p[2] = {J.tag[0] - '0', J.tag[1] - '0'};
        bool corner_x = (wing_x >= 0) && (p[0] != wing_x + 1);
        string tag_rev(J.tag.rbegin(), J.tag.rend());
        int w_ref = W ^ 56;
        // Does J(Z x W) have pawn31 corner suppression?
        bool z_p31_corner_supp = (!J.z_stepped) && ((Z == 8 && W == 17) || (Z == 15 && W == 22));
        int z_corner_sq = (Z == 8) ? 0 : ((Z == 15) ? 7 : -1);

        // Lower sliders released by vacating z_home (when z_home in b2..g2; a2/h2 use rook wing digits):
        vector<int> sliders;
        if (z_home == 9) sliders = {2};          // b2: Bc1
        else if (z_home == 10) sliders = {3};    // c2: Qd1
        else if (z_home == 11) sliders = {2, 3}; // d2: Bc1, Qd1
        else if (z_home == 12) sliders = {3, 5}; // e2: Qd1, Bf1
        else if (z_home == 14) sliders = {5};    // g2: Bf1
        int n_ext = 1 + (int)sliders.size();

        // Build frames: id = ext * 2500 + r
        vector<Frame> F;
        map<int, int> id2fi;

        for (int ext = 0; ext < n_ext; ext++) {
            for (int r = 0; r < 2500; r++) {
                // Canonical frame constraints:
                bool ok = true;
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    if (p[i / 2] == 1 + (i % 2) && d != 0 && d != 2) ok = false;
                    if ((h ^ 8) == X) {
                        // X pawn left home (to Y): d in {0, 1} (wait: d=0 or 1; if corner_x, can rook be on a8 in seed? YES in general, d in {0,1}!)
                        if (d >= 2) ok = false;
                    } else if ((h ^ 8) == z_home) {
                        // Z pawn left home (to W)!
                        if (J.z_stepped) {
                            // Z was stepped (a3 or h3 -> b4 or g4): pawn already absent from a2/a3,
                            // rook can be at h (d=2), h^1 (d=3), or h^8 (d=4)!
                            if (d < 2) ok = false;
                        } else {
                            // Z was home (a2->b3 or h2->g3): pawn left home, rook at h (d=0), h^1 (d=1), or h^8 (d=4)
                            // Wait: in pawn31 step.cpp, for home capture a2xb3, rook cannot be on a2 (d=4) at seed,
                            // and can move to a2 after! Let's allow d in {0, 1, 4} (or just {0, 1} + d=4 edge!).
                            if (d == 2 || d == 3) ok = false;
                        }
                    }
                }
                for (int s : {0, 1}) {
                    if ((r / 625 >> s) & 1) {
                        int fh = s ? 13 : 53;
                        if (fh == X || fh == z_home || !p[s]) ok = false;
                    }
                }
                if (!ok) continue;

                // Construct exact piece bitmasks!
                U wp = 0x000000000000FF00ULL;
                U bp = 0x00FF000000000000ULL;
                U wr = bit(0) | bit(7);
                U br = bit(56) | bit(63);
                U static_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);

                bp ^= bit(X); bp |= bit(Y);
                wp ^= bit(z_home); wp |= bit(W);

                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    U &rk = (i < 2) ? br : wr;
                    U &pw = (i < 2) ? bp : wp;
                    if ((h ^ 8) == X) {
                        if (d == 1) { rk ^= bit(h) | bit(h ^ 1); }
                    } else if ((h ^ 8) == z_home) {
                        if (d == 1 || d == 3) { rk ^= bit(h) | bit(h ^ 1); }
                        if (d == 4) { rk ^= bit(h) | bit(h ^ 8); }
                    } else {
                        if (d >= 2) {
                            if ((wp | bp) & bit(h ^ 16)) { ok = false; break; } // e.g., W == a3/h3 blocks edge step!
                            pw ^= bit(h ^ 8) | bit(h ^ 16);
                        }
                        if (d == 1 || d == 3) { rk ^= bit(h) | bit(h ^ 1); }
                        if (d == 4) { rk ^= bit(h) | bit(h ^ 8); }
                    }
                }
                if (!ok) continue;
                for (int s : {0, 1}) {
                    if ((r / 625 >> s) & 1) {
                        int fh = s ? 13 : 53, fs = s ? 21 : 45;
                        U &pw = s ? wp : bp;
                        if ((wp | bp) & bit(fs)) { ok = false; break; } // e.g., W == f3 blocks f2-f3!
                        pw ^= bit(fh) | bit(fs);
                    }
                }
                if (!ok) continue;

                // Ensure no two piece bitmasks overlap!
                U occ = static_other | wp | bp | wr | br;
                if (__builtin_popcountll(occ) != 28) continue;

                U free_m = ~occ;
                if (ext > 0) {
                    int sl = sliders[ext - 1];
                    assert((occ & bit(sl)) && !(occ & bit(z_home)));
                    free_m ^= (bit(sl) | bit(z_home));
                }
                int id = ext * 2500 + r;
                id2fi[id] = (int)F.size();
                Frame fr;
                fr.id = id; fr.free_mask = free_m;
                fr.wp = wp; fr.bp = bp; fr.wr = wr; fr.br = br;
                F.push_back(std::move(fr));
            }
        }

        // Build frame edges
        for (int fi = 0; fi < (int)F.size(); fi++) {
            auto &f = F[fi];
            int ext = f.id / 2500, r = f.id % 2500;
            // Slider shuttles into z_home (Lower moves, side = 1)
            if (ext == 0) {
                for (int e = 1; e < n_ext; e++) {
                    auto it = id2fi.find(e * 2500 + r);
                    if (it != id2fi.end()) f.edges[1].push_back({it->second, z_home});
                }
            } else {
                int sl = sliders[ext - 1];
                auto it = id2fi.find(r);
                if (it != id2fi.end()) f.edges[1].push_back({it->second, sl});
            }
            for (int i = 0; i < 4; i++) {
                int d = dig(r, i), h = H[i], side = i / 2;
                auto link = [&](int nd, int dest_sq) {
                    int nid = ext * 2500 + r + (nd - d) * P5[i];
                    auto it = id2fi.find(nid);
                    if (it != id2fi.end()) f.edges[side].push_back({it->second, dest_sq});
                };
                if ((h ^ 8) == z_home && !J.z_stepped) {
                    // Home edge capture (a2xb3 or h2xg3): d in {0, 1, 4}
                    if (p[side] != 1 + (i % 2)) {
                        if (d == 0) { link(1, h ^ 1); link(4, h ^ 8); }
                        if (d == 1) { link(0, h); }
                        if (d == 4) { link(0, h); }
                    }
                } else {
                    if (p[side] != 1 + (i % 2)) {
                        if (d == 0 || d == 2) link(d + 1, h ^ 1);
                        if (d == 1 || d == 3) link(d - 1, h);
                        if (d == 4) link(2, h);
                        if (d == 2) link(4, h ^ 8);
                    }
                    if ((h ^ 8) != X && (h ^ 8) != z_home && d < 2) {
                        link(d + 2, h ^ 16);
                    }
                }
            }
            for (int s : {0, 1}) {
                if (!((r / 625 >> s) & 1)) {
                    int nid = f.id + (625 << s);
                    auto it = id2fi.find(nid);
                    if (it != id2fi.end()) f.edges[s].push_back({it->second, s ? 21 : 45});
                }
            }
        }

        // BFS!
        struct Node { int fi, turn, u, v; };
        deque<Node> q;
        auto visit = [&](int fi, int turn, int u, int v) {
            auto &f = F[fi];
            if (u == v || !(f.free_mask & bit(u)) || !(f.free_mask & bit(v)) ||
                jump(u, 4) || jump(v, 60) || f.mark[turn][u][v]) return;
            f.mark[turn][u][v] = true;
            q.push_back({fi, turn, u, v});
        };

        // Insert verified pawn31 seeds in base frames (ext == 0)!
        for (int fi = 0; fi < (int)F.size(); fi++) {
            auto &f = F[fi];
            if (f.id >= 2500) continue;
            int r = f.id;
            // S2 rook condition for home a2/h2 capture: Ra1/Rh1 cannot sit on a2/h2 (d==4) at seed!
            if (wing_z >= 0 && !J.z_stepped && dig(r, wing_z) == 4) continue;
            // Restore X7 -> Y6 to form the 31-man pre-X7xY6 board:
            // X7 must be unoccupied by pawns/rooks (automatic since d(wing_x) in {0,1}!)
            U bp_pre = (f.bp ^ bit(Y)) | bit(X);
            U wp_pre = f.wp;
            // J-reflect the 31-man board to pawn31 orientation!
            U wp_ref = reflect_mask(bp_pre);
            U bp_ref = reflect_mask(wp_pre);
            U wr_ref = reflect_mask(f.br);
            U br_ref = reflect_mask(f.wr);

            for (int u = 0; u < 64; u++) {
                if (!(f.free_mask & bit(u)) || jump(u, 4) || u == X || u == Z) continue;
                for (int v = 0; v < 64; v++) {
                    if (v == u || !(f.free_mask & bit(v)) || jump(v, 60) || v == X || v == Z) continue;
                    // S3: pawn31 corner suppression check!
                    if (z_p31_corner_supp && (u == z_corner_sq || v == z_corner_sq)) continue;
                    // S4: exact 1,075 filter.log exclusion check!
                    U uk_ref = bit(v ^ 56) | bit(Y ^ 56);
                    U vk_ref = bit(u ^ 56);
                    if (!bad_exact.count({tag_rev, wp_ref, bp_ref, wr_ref, br_ref, uk_ref, vk_ref})) {
                        // After Lower Z x W (paired, Upper to move), Upper plays X7 x Y6 -> Lower to move (turn = 1)!
                        visit(fi, 1, u, v);
                    }
                }
            }
        }

        while (!q.empty()) {
            Node cur = q.front(); q.pop_front();
            auto &f = F[cur.fi];
            for (int z : jumps[cur.turn ? cur.v : cur.u]) {
                visit(cur.fi, 1 - cur.turn, cur.turn ? cur.u : z, cur.turn ? z : cur.v);
            }
            for (auto &[nfi, sq] : f.edges[cur.turn]) {
                if (sq != cur.u && sq != cur.v) visit(nfi, 1 - cur.turn, cur.u, cur.v);
            }
        }

        // Tally pre-D turn=0 targets (Upper to move right after Lower's Z x W)!
        // Note: immediately after Z x W, Z itself MUST be EMPTY! (And if !z_stepped & wing_z>=0, rook not on Z!)
        long long c_tar = 0, m_tar = 0, m_cor = 0, m_oth = 0;
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto &f = F[fi];
            if (f.id >= 2500) continue;
            int r = f.id;
            if (wing_x >= 0) {
                int dx = dig(r, wing_x);
                if (corner_x && dx != 1) continue;
                if (!corner_x && dx != 0) continue;
            }
            if (wing_z >= 0 && !J.z_stepped && dig(r, wing_z) == 4) continue; // Rook can't sit on Z right after Z x W!
            int csq = (wing_x >= 0) ? H[wing_x] : -1;
            for (int u = 0; u < 64; u++) {
                if (!(f.free_mask & bit(u)) || jump(u, 4) || u == Z) continue;
                for (int v = 0; v < 64; v++) {
                    if (v == u || !(f.free_mask & bit(v)) || jump(v, 60) || v == Z) continue;
                    if (corner_x && u != csq && v != csq) continue;
                    c_tar++;
                    if (!f.mark[0][u][v]) {
                        m_tar++;
                        bool is_z_cor = z_p31_corner_supp && (u == z_corner_sq || v == z_corner_sq);
                        if (is_z_cor) m_cor++; else m_oth++;
                        #pragma omp critical
                        {
                            if (!is_z_cor) {
                                sample_misses.push_back(J.diag + " " + J.tag + " " + to_string(X) + " " + to_string(Y)
                                    + " " + to_string(Z) + " " + to_string(W) + " " + to_string(int(J.z_stepped))
                                    + " " + to_string(r) + " " + to_string(u) + " " + to_string(v));
                            }
                        }
                    }
                }
            }
        }
        grand_t0_preD += c_tar; grand_miss_t0_preD += m_tar;
        grand_miss_corner_p31 += m_cor; grand_miss_other += m_oth;
        if (m_tar > 0) {
            ostringstream os;
            os << "OPEN " << J.label << " " << J.tag << " tar=" << c_tar
               << " miss=" << m_tar << " (z_corner=" << m_cor << ", other=" << m_oth << ")";
            job_logs[ji] = os.str();
        }
    }

    for (auto &l : job_logs) if (!l.empty()) cout << l << "\n";
    for (auto &s : sample_misses) cerr << "MISS_LPXN " << s << "\n";
    cout << "========================================================================\n";
    cout << "III-preD REVERSED LOWER P x N TOTALS (" << jobs.size() << " jobs, time="
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  Pre-D turn=0 targets: " << grand_t0_preD << "\n";
    cout << "  TOTAL MISSES:         " << grand_miss_t0_preD
         << "  (z_corner_double_home=" << grand_miss_corner_p31
         << ", non_double_home_OTHER=" << grand_miss_other << ")\n";
    cout << "========================================================================\n";
    return 0;
}
