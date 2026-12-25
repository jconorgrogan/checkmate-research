// Track t32 (SA-32): Exact Castling-Tag Lift of Checkmate-Layers "same pawn takes another knight"
// for the 10 unreserved-corner (diag, tag) jobs of 3b_same_pawn_nonboom:
//   - a7xb6 + b6xc5 for tag in {01, 02, 20, 21, 22} (tU != 1, corner a8 = Upper knight!)
//   - h7xg6 + g6xf5 for tag in {01, 02, 10, 11, 12} (tU != 2, corner h8 = Upper knight!)
//
// Method (Checkmate-Layers.md lines 60-64):
//   Start from paired pawn31 after X7 x Y6 (with corner a8/h8 EMPTY so NOT suppressed in pawn31!),
//   staging the Upper corner knight on q in {a4, c4, d5} (for b6) or {h4, f4, e5} (for g6),
//   and the 2nd Lower knight on W (c5 or f5).
//   From pawn31 (paired, Lower to move):
//     1. Lower plays a free rook wait (out), 2. Upper plays Y6 x W,
//     3. Lower rook back, 4. Upper N: q -> Y6, 5. Lower rook out, 6. Upper N: Y6 -> corner (a8/h8)!
//   Wait: check turn! 6 plies from Lower-to-move -> Lower-to-move (turn = 1) with rook OUT,
//   so start with Lower rook ALREADY on its alternate square (step 1 = return, step 3 = out, step 5 = back ->
//   wait: 1. L: alt->cur, 2. U: Y6xW, 3. L: cur->alt, 4. U: N q->Y6, 5. L: alt->cur, 6. U: N Y6->corner ==>
//   EXACT target board AND turn = Lower (1)!!).
//   Then propagate 2-knight quiet BFS (Upper knights, wing rooks, edge/f-pawns)!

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
    int r;
    U free_mask = 0;
    U wp = 0, bp = 0, wr = 0, br = 0;
    bool mark[2][64][64] = {};
    vector<pair<int,int>> edges[2];
};

int main(int argc, char **argv) {
    assert(argc == 2);
    double t0 = omp_get_wtime();

    set<HoleKey> bad_exact;
    {
        ifstream in(argv[1]);
        assert(in);
        HoleKey k;
        while (in >> k.tag >> k.wp >> k.bp >> k.wr >> k.br >> k.uk >> k.vk) bad_exact.insert(k);
        assert(bad_exact.size() == 1075);
    }

    vector<int> jumps[64];
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (jump(i, j)) jumps[i].push_back(j);

    struct Job { string name, tag; int X, Y, W, wing_x; vector<int> stage_qs; };
    vector<Job> jobs;
    for (string t : {"01", "02", "20", "21", "22"})
        jobs.push_back({"a7xb6_b6xc5", t, 48, 41, 34, 0, {24, 26, 35}}); // a4=24, c4=26, d5=35
    for (string t : {"01", "02", "10", "11", "12"})
        jobs.push_back({"h7xg6_g6xf5", t, 55, 46, 37, 1, {31, 29, 36}}); // h4=31, f4=29, e5=36

    long long grand_tar = 0, grand_miss = 0;
    for (auto &J : jobs) {
        int p[2] = {J.tag[0] - '0', J.tag[1] - '0'};
        int csq = H[J.wing_x];
        vector<Frame> F;
        vector<int> r2fi(2500, -1);

        for (int r = 0; r < 2500; r++) {
            bool ok = true;
            for (int i = 0; i < 4; i++) {
                int d = dig(r, i);
                if (p[i / 2] == 1 + (i % 2) && d != 0 && d != 2) ok = false;
                if (i == J.wing_x && d != 1) ok = false; // rook on adj behind trapped corner knight
            }
            for (int s : {0, 1}) {
                if ((r / 625 >> s) & 1 && !p[s]) ok = false;
            }
            if (!ok) continue;
            U wp = 0x000000000000FF00ULL;
            U bp = 0x00FF000000000000ULL;
            U wr = bit(0) | bit(7);
            U br = bit(56) | bit(63);
            U static_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
            bp ^= bit(J.X); bp |= bit(J.W);
            for (int i = 0; i < 4; i++) {
                int d = dig(r, i), h = H[i];
                U &rk = (i < 2) ? br : wr;
                U &pw = (i < 2) ? bp : wp;
                if (i == J.wing_x) {
                    rk ^= bit(h) | bit(h ^ 1);
                } else {
                    if (d >= 2) pw ^= bit(h ^ 8) | bit(h ^ 16);
                    if (d == 1 || d == 3) rk ^= bit(h) | bit(h ^ 1);
                    if (d == 4) rk ^= bit(h) | bit(h ^ 8);
                }
            }
            for (int s : {0, 1}) {
                if ((r / 625 >> s) & 1) {
                    int fh = s ? 13 : 53, fs = s ? 21 : 45;
                    (s ? wp : bp) ^= bit(fh) | bit(fs);
                }
            }
            U occ = static_other | wp | bp | wr | br;
            assert(__builtin_popcountll(occ) == 28);
            r2fi[r] = (int)F.size();
            Frame fr; fr.r = r; fr.free_mask = ~occ;
            fr.wp = wp; fr.bp = bp; fr.wr = wr; fr.br = br;
            F.push_back(std::move(fr));
        }

        for (int fi = 0; fi < (int)F.size(); fi++) {
            auto &f = F[fi]; int r = f.r;
            for (int i = 0; i < 4; i++) {
                if (i == J.wing_x) continue;
                int d = dig(r, i), h = H[i], side = i / 2;
                auto link = [&](int nd, int dsq) {
                    int ni = r2fi[r + (nd - d) * P5[i]];
                    if (ni >= 0) f.edges[side].push_back({ni, dsq});
                };
                if (d < 2) link(d + 2, h ^ 16);
                if (p[side] != 1 + (i % 2)) {
                    if (d == 0 || d == 2) link(d + 1, h ^ 1);
                    if (d == 1 || d == 3) link(d - 1, h);
                    if (d == 2) link(4, h ^ 8);
                    if (d == 4) link(2, h);
                }
            }
            for (int s : {0, 1}) {
                if (!((r / 625 >> s) & 1) && p[s]) {
                    int ni = r2fi[r + (625 << s)];
                    if (ni >= 0) f.edges[s].push_back({ni, s ? 21 : 45});
                }
            }
        }

        struct Node { int fi, t, u1, u2; };
        deque<Node> q;
        auto visit = [&](int fi, int t, int u1, int u2) {
            if (u1 > u2) swap(u1, u2);
            auto &f = F[fi];
            if (u1 == u2 || !(f.free_mask & bit(u1)) || !(f.free_mask & bit(u2)) ||
                jump(u1, 4) || jump(u2, 4) || f.mark[t][u1][u2]) return;
            f.mark[t][u1][u2] = true;
            q.push_back({fi, t, u1, u2});
        };

        // Direct 6-ply seeds from pawn31 (X7 x Y6 with corner EMPTY, Lower rook on alternate square):
        // Target has u_cor == csq, u_oth != csq, X7 empty!
        for (int fi = 0; fi < (int)F.size(); fi++) {
            auto &f = F[fi]; int r = f.r;
            // Find unreserved Lower rook alternates (i in {2, 3}, p[1] != 1+(i-2)):
            vector<pair<int, U>> l_alts; // (alt_sq_must_be_free, wr_with_rook_on_alt)
            for (int i : {2, 3}) {
                if (p[1] == 1 + (i - 2)) continue;
                int d = dig(r, i), h = H[i];
                int cur_r = (d == 0 || d == 2) ? h : ((d == 1 || d == 3) ? (h ^ 1) : (h ^ 8));
                vector<int> alts;
                if (d == 0 || d == 2) alts.push_back(h ^ 1);
                if (d == 2) alts.push_back(h ^ 8);
                if (d == 1 || d == 3 || d == 4) alts.push_back(h);
                for (int alt : alts) {
                    l_alts.push_back({alt, (f.wr ^ bit(cur_r)) | bit(alt)});
                }
            }
            if (l_alts.empty()) continue;

            // Pre-board pawn bitmask after X7 x Y6 (before Y6 x W):
            U bp_pre = (f.bp ^ bit(J.W)) | bit(J.Y);

            for (int u_oth = 0; u_oth < 64; u_oth++) {
                if (u_oth == csq || !(f.free_mask & bit(u_oth)) || jump(u_oth, 4) || u_oth == J.X || u_oth == J.Y)
                    continue;
                // Find a free staging square q in J.stage_qs (distinct from u_oth, not occupied by pawns!)
                // and a free Lower rook alt (distinct from u_oth)!
                bool ok_seed = false;
                for (auto &[alt_sq, wr_alt] : l_alts) {
                    if (u_oth == alt_sq) continue;
                    for (int qs : J.stage_qs) {
                        if (qs == u_oth || !(f.free_mask & bit(qs)) || jump(qs, 4)) continue;
                        // Check pawn31 (X7 x Y6): u = {qs, u_oth}, v = {W}, corner csq EMPTY!
                        if (!bad_exact.count({J.tag, f.wp, bp_pre, wr_alt, f.br, bit(qs) | bit(u_oth), bit(J.W)})) {
                            // 1. L: alt->cur, 2. U: Y6xW, 3. L: cur->alt, 4. U: N qs->Y6, 5. L: alt->cur, 6. U: N Y6->csq!
                            visit(fi, 1, csq, u_oth);
                            ok_seed = true;
                            break;
                        }
                    }
                    if (ok_seed) break;
                }
            }
        }

        while (!q.empty()) {
            Node cur = q.front(); q.pop_front();
            auto &f = F[cur.fi];
            if (cur.t == 0) {
                // Note: csq has no free jumps (b6/c7 or g6/f7: wait, Y6 is now EMPTY after Y6xW!
                // Wait: can corner knight move to Y6? YES, Y6 is empty now!)
                for (int d : jumps[cur.u1]) visit(cur.fi, 1, d, cur.u2);
                for (int d : jumps[cur.u2]) visit(cur.fi, 1, cur.u1, d);
            }
            for (auto &[ni, sq] : f.edges[cur.t]) {
                if (sq != cur.u1 && sq != cur.u2) visit(ni, 1 - cur.t, cur.u1, cur.u2);
            }
        }

        // Check targets: turn == 1 (Lower to move after Y6 x W), one knight on csq!
        long long c_tar = 0, c_miss = 0;
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto &f = F[fi];
            for (int u_oth = 0; u_oth < 64; u_oth++) {
                if (u_oth == csq || !(f.free_mask & bit(u_oth)) || jump(u_oth, 4) || u_oth == J.Y) continue;
                int a = min(csq, u_oth), b = max(csq, u_oth);
                c_tar++;
                if (!f.mark[1][a][b]) c_miss++;
            }
        }
        grand_tar += c_tar; grand_miss += c_miss;
        cout << J.name << " " << J.tag << " frames=" << F.size()
             << " targets=" << c_tar << " miss=" << c_miss << "\n";
    }
    cout << "========================================================================\n";
    cout << "3b_same_pawn_nonboom UNRESERVED-CORNER TOTALS (10 jobs, time="
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  targets=" << grand_tar << " MISS=" << grand_miss << "\n";
    cout << "========================================================================\n";
    return 0;
}
