// Track t32 (SA-32): Exact Reversed-Order BFS Prover for ALL III-preD Upper P x N Templates
// (Capture 1 = Upper home diag X7 x Y6, Capture 2 = DIFFERENT Upper pawn Z x W taking the 2nd Lower knight)
// across ALL 4 home diagonals x ALL 8 castling tags whenever (tag, Z_file, W) is in pawn31/full.log!
//
// Target has 2 Upper knights (u1 < u2), 0 Lower knights, turn = 1 (Lower to move after Upper's Z x W!).
// Direct 2-ply seed from pawn31 (paired, Lower to move):
//   Stage extra Lower knight on a free non-checking square q (1 jump from Y6), X7 restored:
//   1. Lower: N q -> Y6,  2. Upper: X7 x Y6  ==> EXACT target at turn = 1!
// Then propagate 2-knight quiet BFS (Upper knights, wing rooks, edge/f-pawns, Upper slider shuttles into Z)
// to also cover targets where an Upper knight occupies X7!

#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U = uint64_t;
static inline U bit(int i) { return U(1) << i; }
static inline bool jump(int a, int b) { return abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2; }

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
    U wp = 0, bp = 0, wr = 0, br = 0;
    bool mark[2][64][64] = {}; // mark[turn][u1][u2] with u1 < u2
    vector<pair<int,int>> edges[2];
};

struct Job {
    string diag, tag, label;
    int X, Y, Z, W;
    bool z_stepped; // true if Z is on rank 6 (a6=40, f6=45, h6=47)
    int z_home;     // Z if rank 7, Z+8 if rank 6
};

int main(int argc, char **argv) {
    assert(argc == 3);
    double t0 = omp_get_wtime();

    set<HoleKey> bad_exact;
    {
        ifstream in(argv[1]);
        assert(in);
        HoleKey k;
        while (in >> k.tag >> k.wp >> k.bp >> k.wr >> k.br >> k.uk >> k.vk) bad_exact.insert(k);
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
    auto sqname = [](int s) { return string(1, 'a' + s % 8) + char('1' + s / 8); };

    vector<Job> jobs;
    int skipped_not_in_p31 = 0;

    for (auto &[dname, X, Y] : diags) {
        int xf = X % 8, yf = Y % 8;
        vector<pair<int,bool>> z_cands;
        for (int s = 48; s < 56; s++) if (s != X) z_cands.push_back({s, false});
        for (int s : {40, 45, 47}) if (s + 8 != X) z_cands.push_back({s, true});

        for (auto [Z, z_stepped] : z_cands) {
            int zf = Z % 8, zr = Z / 8;
            int z_home = z_stepped ? (Z + 8) : Z;
            for (int df : {-1, 1}) {
                int wf = zf + df;
                if (wf < 0 || wf > 7) continue;
                int W = (zr - 1) * 8 + wf;
                if (W == Y) continue; // Impossible! Y already occupied by displaced X-pawn!
                // Skip 8-intact boomerangs (already closed by SA-7: e.g. b7xa6 after a7xb6)
                if (zf == yf && wf == xf && !z_stepped) continue;

                for (auto &tag : all_tags) {
                    int tU = tag[0] - '0';
                    if (X == 53 && tU == 0) continue;
                    if (z_stepped && z_home == 53 && tU == 0) continue; // f7-f6 requires tU != 0!
                    if (!p31_fams.count({tag, zf, W})) {
                        skipped_not_in_p31++;
                        continue;
                    }
                    jobs.push_back({dname, tag, dname + "_U_" + sqname(Z) + "x" + sqname(W),
                                    X, Y, Z, W, z_stepped, z_home});
                }
            }
        }
    }

    cerr << "Upper P x N jobs in pawn31: " << jobs.size()
         << " (not in pawn31 / double-home reserved: " << skipped_not_in_p31 << ")\n";

    long long grand_tar = 0, grand_miss = 0, grand_miss_zcor = 0, grand_miss_other = 0;
    vector<string> job_logs(jobs.size());
    vector<string> sample_misses;

    #pragma omp parallel for schedule(dynamic) reduction(+:grand_tar,grand_miss,grand_miss_zcor,grand_miss_other)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        const auto &J = jobs[ji];
        int X = J.X, Y = J.Y, Z = J.Z, W = J.W;
        int z_home = J.z_home;
        int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
        int wing_z = (z_home == 48) ? 0 : (z_home == 55 ? 1 : -1);
        int p[2] = {J.tag[0] - '0', J.tag[1] - '0'};
        bool corner_x = (wing_x >= 0) && (p[0] != wing_x + 1);
        bool z_p31_corner_supp = (!J.z_stepped) && ((Z == 48 && W == 41) || (Z == 55 && W == 46));
        int z_corner_sq = (Z == 48) ? 56 : ((Z == 55) ? 63 : -1);

        // Upper sliders released by vacating z_home (b7..g7):
        vector<int> sliders;
        if (z_home == 49) sliders = {58};          // b7: Bc8
        else if (z_home == 50) sliders = {59};     // c7: Qd8
        else if (z_home == 51) sliders = {58, 59}; // d7: Bc8, Qd8
        else if (z_home == 52) sliders = {59, 61}; // e7: Qd8, Bf8
        else if (z_home == 54) sliders = {61};     // g7: Bf8
        int n_ext = 1 + (int)sliders.size();

        vector<Frame> F;
        map<int, int> id2fi;

        for (int ext = 0; ext < n_ext; ext++) {
            for (int r = 0; r < 2500; r++) {
                bool ok = true;
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    if (p[i / 2] == 1 + (i % 2) && d != 0 && d != 2) ok = false;
                    if ((h ^ 8) == X) {
                        if (d >= 2) ok = false;
                    } else if ((h ^ 8) == z_home) {
                        if (J.z_stepped) {
                            if (d < 2) ok = false;
                        } else {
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

                U wp = 0x000000000000FF00ULL;
                U bp = 0x00FF000000000000ULL;
                U wr = bit(0) | bit(7);
                U br = bit(56) | bit(63);
                U static_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);

                bp ^= bit(X); bp |= bit(Y);
                if (bp & bit(W)) continue; // W collision
                bp ^= bit(z_home); bp |= bit(W);

                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = H[i];
                    U &rk = (i < 2) ? br : wr;
                    U &pw = (i < 2) ? bp : wp;
                    if ((h ^ 8) == X) {
                        if (d == 1) rk ^= bit(h) | bit(h ^ 1);
                    } else if ((h ^ 8) == z_home) {
                        if (d == 1 || d == 3) rk ^= bit(h) | bit(h ^ 1);
                        if (d == 4) rk ^= bit(h) | bit(h ^ 8);
                    } else {
                        if (d >= 2) {
                            if ((wp | bp) & bit(h ^ 16)) { ok = false; break; }
                            pw ^= bit(h ^ 8) | bit(h ^ 16);
                        }
                        if (d == 1 || d == 3) rk ^= bit(h) | bit(h ^ 1);
                        if (d == 4) rk ^= bit(h) | bit(h ^ 8);
                    }
                }
                if (!ok) continue;
                for (int s : {0, 1}) {
                    if ((r / 625 >> s) & 1) {
                        int fh = s ? 13 : 53, fs = s ? 21 : 45;
                        U &pw = s ? wp : bp;
                        if ((wp | bp) & bit(fs)) { ok = false; break; }
                        pw ^= bit(fh) | bit(fs);
                    }
                }
                if (!ok) continue;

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
            if (ext == 0) {
                for (int e = 1; e < n_ext; e++) {
                    auto it = id2fi.find(e * 2500 + r);
                    if (it != id2fi.end()) f.edges[0].push_back({it->second, z_home});
                }
            } else {
                int sl = sliders[ext - 1];
                auto it = id2fi.find(r);
                if (it != id2fi.end()) f.edges[0].push_back({it->second, sl});
            }
            for (int i = 0; i < 4; i++) {
                int d = dig(r, i), h = H[i], side = i / 2;
                auto link = [&](int nd, int dest_sq) {
                    int nid = ext * 2500 + r + (nd - d) * P5[i];
                    auto it = id2fi.find(nid);
                    if (it != id2fi.end()) f.edges[side].push_back({it->second, dest_sq});
                };
                if ((h ^ 8) == z_home && !J.z_stepped) {
                    if (p[side] != 1 + (i % 2)) {
                        if (d == 0) { link(1, h ^ 1); link(4, h ^ 8); }
                        if (d == 1) link(0, h);
                        if (d == 4) link(0, h);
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

        struct Node { int fi, turn, u1, u2; };
        deque<Node> q;
        auto visit = [&](int fi, int turn, int u1, int u2) {
            if (u1 > u2) swap(u1, u2);
            auto &f = F[fi];
            if (u1 == u2 || !(f.free_mask & bit(u1)) || !(f.free_mask & bit(u2)) ||
                jump(u1, 4) || jump(u2, 4) || f.mark[turn][u1][u2]) return;
            f.mark[turn][u1][u2] = true;
            q.push_back({fi, turn, u1, u2});
        };

        // Direct 2-ply seeds from pawn31 in base frames (ext == 0)!
        // For any (u1 < u2) with u1, u2 != X, Z: try staging Lower knight on q in jumps[Y] (free, != X, Z, u1, u2, not checking e8)!
        for (int fi = 0; fi < (int)F.size(); fi++) {
            auto &f = F[fi];
            if (f.id >= 2500) continue;
            int r = f.id;
            if (wing_z >= 0 && !J.z_stepped && dig(r, wing_z) == 4) continue;
            U bp_pre = (f.bp ^ bit(Y)) | bit(X);
            U free_pre = (f.free_mask ^ bit(X)) | bit(Y);

            // Candidate Lower knight staging squares q (1 jump from Y, free in pre-board, != Z, not checking e8):
            vector<int> q_cands;
            for (int qs : jumps[Y]) {
                if ((free_pre & bit(qs)) && qs != Z && qs != Y && !jump(qs, 60)) {
                    q_cands.push_back(qs);
                }
            }
            if (q_cands.empty()) continue;

            for (int u1 = 0; u1 < 64; u1++) {
                if (!(f.free_mask & bit(u1)) || jump(u1, 4) || u1 == X || u1 == Z) continue;
                for (int u2 = u1 + 1; u2 < 64; u2++) {
                    if (!(f.free_mask & bit(u2)) || jump(u2, 4) || u2 == X || u2 == Z) continue;
                    if (z_p31_corner_supp && (u1 == z_corner_sq || u2 == z_corner_sq)) continue;
                    U uk = bit(u1) | bit(u2);
                    bool seeded = false;
                    for (int qs : q_cands) {
                        if (qs == u1 || qs == u2) continue;
                        if (z_p31_corner_supp && qs == z_corner_sq) continue;
                        if (!bad_exact.count({J.tag, f.wp, bp_pre, f.wr, f.br, uk, bit(qs)})) {
                            // 1. Lower: N qs -> Y, 2. Upper: X7 x Y6 -> exact board at turn = 1 (Lower to move)!
                            visit(fi, 1, u1, u2);
                            seeded = true;
                            break;
                        }
                    }
                    (void)seeded;
                }
            }
        }

        // Propagate 2-knight quiet BFS!
        while (!q.empty()) {
            Node cur = q.front(); q.pop_front();
            auto &f = F[cur.fi];
            if (cur.turn == 0) {
                for (int d : jumps[cur.u1]) visit(cur.fi, 1, d, cur.u2);
                for (int d : jumps[cur.u2]) visit(cur.fi, 1, cur.u1, d);
            }
            for (auto &[nfi, sq] : f.edges[cur.turn]) {
                if (sq != cur.u1 && sq != cur.u2) visit(nfi, 1 - cur.turn, cur.u1, cur.u2);
            }
        }

        // Check ALL pre-D targets at turn = 1 (Lower to move right after Upper's Z x W)!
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
            if (wing_z >= 0 && !J.z_stepped && dig(r, wing_z) == 4) continue;
            int csq = (wing_x >= 0) ? H[wing_x] : -1;
            for (int u1 = 0; u1 < 64; u1++) {
                if (!(f.free_mask & bit(u1)) || jump(u1, 4) || u1 == Z) continue;
                for (int u2 = u1 + 1; u2 < 64; u2++) {
                    if (!(f.free_mask & bit(u2)) || jump(u2, 4) || u2 == Z) continue;
                    if (corner_x && u1 != csq && u2 != csq) continue;
                    c_tar++;
                    if (!f.mark[1][u1][u2]) {
                        m_tar++;
                        bool is_z_cor = z_p31_corner_supp && (u1 == z_corner_sq || u2 == z_corner_sq);
                        if (is_z_cor) m_cor++; else m_oth++;
                        #pragma omp critical
                        {
                            if (!is_z_cor && sample_misses.size() < 100) {
                                sample_misses.push_back(J.label + " " + J.tag + " r=" + to_string(r)
                                    + " u1=" + to_string(u1) + " u2=" + to_string(u2));
                            }
                        }
                    }
                }
            }
        }
        grand_tar += c_tar; grand_miss += m_tar;
        grand_miss_zcor += m_cor; grand_miss_other += m_oth;
        if (m_tar > 0) {
            ostringstream os;
            os << "OPEN " << J.label << " " << J.tag << " tar=" << c_tar
               << " miss=" << m_tar << " (z_corner=" << m_cor << ", other=" << m_oth << ")";
            job_logs[ji] = os.str();
        }
    }

    for (auto &l : job_logs) if (!l.empty()) cout << l << "\n";
    for (auto &s : sample_misses) cerr << "MISS_UPXN " << s << "\n";
    cout << "========================================================================\n";
    cout << "III-preD REVERSED UPPER P x N TOTALS (" << jobs.size() << " jobs, time="
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  Pre-D turn=1 targets: " << grand_tar << "\n";
    cout << "  TOTAL MISSES:         " << grand_miss
         << "  (z_corner_double_home=" << grand_miss_zcor
         << ", non_double_home_OTHER=" << grand_miss_other << ")\n";
    cout << "========================================================================\n";
    return 0;
}
