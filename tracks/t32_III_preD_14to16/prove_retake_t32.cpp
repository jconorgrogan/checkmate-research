// Track t32 (SA-32): Priority 1 — Exact Castling-Tag Lift of erasure/retake.cpp
// Closes ALL 4 home diagonals (a7xb6, h7xg6, f7xe6, f7xg6) x ALL 8 castling tags (01..22; tU!=0 for f7)
// = 28 (diag, tag) groups for III-preD Capture 2 = N x U_Y6 (14-pawn (0,2,2,2,2,2,2,2) retake)!
//
// Starts ONLY from explicitly chess.Board()-verified double-removal seeds A_{-Ng1, -X7}
// (seeds_retake.txt: all 3 X7 in {a7, h7, f7}, BOTH starters, BOTH turns, ALL 4 rights KQkq!).
// 37 empty slots (27 fixed non-knight pieces -> 3 knights: 2 Upper + 1 Lower).
// Uses bitset BFS (uint64_t holds all 37 Lower knight slots simultaneously!).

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
    B safe[2] = {}; // safe[0] = Upper knights (not checking e1=4), safe[1] = Lower knights (not checking e8=60)
    vector<pair<int,int>> next[2]; // (next_frame_idx, slot_swapped)
};

struct Job {
    string diag;
    string tag;
    int x_sq, y_sq;
};

int main() {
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

    vector<string> all_tags = {"01", "02", "10", "11", "12", "20", "21", "22"};
    vector<tuple<string,int,int>> diags = {
        {"a7xb6", 48, 41},
        {"h7xg6", 55, 46},
        {"f7xe6", 53, 44},
        {"f7xg6", 53, 46},
    };

    vector<Job> jobs;
    for (auto &[dname, x, y] : diags) {
        for (auto &tag : all_tags) {
            if (x == 53 && tag[0] == '0') continue;
            jobs.push_back({dname, tag, x, y});
        }
    }
    assert(jobs.size() == 28);

    long long grand_targets_all = 0, grand_miss_all = 0;
    long long grand_targets_preD = 0, grand_miss_preD = 0;
    vector<string> log_lines(jobs.size());
    vector<string> miss_lines;

    #pragma omp parallel for schedule(dynamic) reduction(+:grand_targets_all,grand_miss_all,grand_targets_preD,grand_miss_preD)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        const auto &J = jobs[ji];
        int tU = J.tag[0] - '0', tL = J.tag[1] - '0';
        int pt[2] = {tU, tL};
        int wing_x = (J.x_sq == 48) ? 0 : (J.x_sq == 55 ? 1 : -1);
        bool corner_x = (wing_x >= 0) && (tU != wing_x + 1);

        vector<Frame> W;
        vector<int> fidx(2500, -1);

        // Enumerate all valid frames where pawn X7 is ABSENT!
        // For wing_x >= 0 (a7 or h7 absent): digit d in {0, 1, 2} (rook at H, H^1, H^8); if reserved, d == 0 only!
        // For X7 == f7 (53): fU bit MUST be 0 (f7 already absent!).
        for (int m = 0; m < 2500; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                if (j == wing_x) {
                    if (d > 2) ok = false;
                    if (pt[0] == 1 + j && d != 0) ok = false;
                } else {
                    if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
                }
            }
            for (int side = 0; side < 2; side++) {
                if ((m / 625 >> side) & 1) {
                    if (pt[side] == 0) ok = false;
                    if (side == 0 && J.x_sq == 53) ok = false;
                }
            }
            if (ok) {
                fidx[m] = (int)W.size();
                Frame f; f.raw = m;
                W.push_back(f);
            }
        }
        assert(fidx[0] == 0);

        // Initialize 37 slots per frame:
        //   0..31: squares 16..47 (ranks 3..6)
        //   32..35: H[j]^1 (b8=57, g8=62, b1=1, g1=6)
        //   36: x_sq (a7=48, h7=55, or f7=53 — missing pawn!)
        for (auto &f : W) {
            int m = f.raw;
            fill(f.ix, f.ix + 64, -1);
            for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
            for (int j = 0; j < 4; j++) f.sq[32 + j] = H[j] ^ 1;
            f.sq[36] = J.x_sq;

            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), h = H[j], p = h ^ 8, step_sq = h ^ 16;
                if (j == wing_x) {
                    if (d == 1) f.sq[32 + j] = h;
                    if (d == 2) f.sq[36] = h;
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

        // Build & assert slot-preserving edges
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
                if (j == wing_x) {
                    if (pt[0] == 1 + j) continue;
                    if (d == 0) {
                        add_edge(0, m + P5[j], 32 + j);
                        add_edge(0, m + 2 * P5[j], 36);
                    } else if (d == 1) {
                        add_edge(0, m - P5[j], 32 + j);
                    } else if (d == 2) {
                        add_edge(0, m - 2 * P5[j], 36);
                    }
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
                if (side == 0 && J.x_sq == 53) continue;
                if (!((m / 625 >> side) & 1)) {
                    int f_step = side ? 21 : 45;
                    add_edge(side, m + (625 << side), f_step - 16);
                }
            }
        }

        size_t nF = W.size();
        vector<B> have(nF * 2 * K, 0);
        vector<B> pend(nF * 2 * K, 0);
        vector<int> q;
        q.reserve(200000);

        auto add_bits = [&](int fi, int turn, int u, B vbits) {
            size_t pos = ((size_t)fi * 2 + turn) * K + u;
            vbits &= ~have[pos];
            if (!vbits) return;
            if (!pend[pos]) q.push_back((int)pos);
            have[pos] |= vbits;
            pend[pos] |= vbits;
        };

        // Seed ONLY from verified A_{-Ng1, -X7} (raw=0, u={b8(57), g8(62)}, v=b1(1), BOTH turns 0 and 1 verified!)
        {
            const auto &f0 = W[0];
            int iu1 = f0.ix[57], iu2 = f0.ix[62], iv = f0.ix[1];
            assert(iu1 == 32 && iu2 == 33 && iv == 34);
            int up = pair_id[iu1][iu2];
            add_bits(0, 0, up, bit(iv));
            add_bits(0, 1, up, bit(iv));
        }

        // Exact BFS
        for (size_t qi = 0; qi < q.size(); qi++) {
            int pos = q[qi];
            int u = pos % K;
            int turn = (pos / K) % 2;
            int fi = pos / (2 * K);
            B vs = pend[pos];
            pend[pos] = 0;
            const auto &f = W[fi];
            if (turn == 1) {
                // Lower moves single knight v
                B v_all = 0;
                B tmp = vs;
                while (tmp) {
                    int iv = pop(tmp);
                    v_all |= f.adj[iv];
                }
                v_all &= f.safe[1] & ~pair_mask[u];
                if (v_all) add_bits(fi, 0, u, v_all);
            } else {
                // Upper moves one of the two knights u = (a, b)
                int ua = a_idx[u], ub = b_idx[u];
                for (int which = 0; which < 2; which++) {
                    int src = which ? ub : ua;
                    int oth = which ? ua : ub;
                    B dests = f.adj[src] & f.safe[0] & ~bit(oth);
                    while (dests) {
                        int d = pop(dests);
                        B v_ok = vs & ~bit(d);
                        if (v_ok) add_bits(fi, 1, pair_id[oth][d], v_ok);
                    }
                }
            }
            // Frame edges (rook or edge/f-pawn move by `turn`)
            for (auto &[ni, slot_idx] : f.next[turn]) {
                if (pair_mask[u] & bit(slot_idx)) continue;
                B v_ok = vs & ~bit(slot_idx);
                if (v_ok) add_bits(ni, 1 - turn, u, v_ok);
            }
        }

        // Count targets: turn == 0 (Upper to move right after Lower's N x U_Y6!), v_sq == y_sq!
        long long t_all = 0, m_all = 0, t_preD = 0, m_preD = 0;
        for (int fi = 0; fi < (int)nF; fi++) {
            const auto &f = W[fi];
            int iv = f.ix[J.y_sq];
            assert(iv >= 0 && (f.safe[1] & bit(iv)));
            bool is_preD_frame = true;
            if (wing_x >= 0) {
                int dx = dig(f.raw, wing_x);
                if (corner_x && dx != 1) is_preD_frame = false;
                if (!corner_x && dx != 0) is_preD_frame = false;
            }
            for (int u = 0; u < K; u++) {
                if ((pair_mask[u] & ~f.safe[0]) || (pair_mask[u] & bit(iv))) continue;
                t_all++;
                bool hit = (have[((size_t)fi * 2 + 0) * K + u] >> iv) & 1;
                if (!hit) {
                    m_all++;
                    #pragma omp critical
                    {
                        if (miss_lines.size() < 200) {
                            int u1 = f.sq[a_idx[u]], u2 = f.sq[b_idx[u]];
                            miss_lines.push_back(J.diag + " " + J.tag + " raw=" + to_string(f.raw)
                                + " u=(" + to_string(u1) + "," + to_string(u2) + ") v=" + to_string(J.y_sq)
                                + " preD=" + to_string(is_preD_frame));
                        }
                    }
                }
                if (is_preD_frame) {
                    t_preD++;
                    if (!hit) m_preD++;
                }
            }
        }
        grand_targets_all += t_all;
        grand_miss_all += m_all;
        grand_targets_preD += t_preD;
        grand_miss_preD += m_preD;
        ostringstream os;
        os << J.diag << " " << J.tag << " frames=" << nF
           << " all=" << t_all << " miss_all=" << m_all
           << " preD=" << t_preD << " miss_preD=" << m_preD;
        log_lines[ji] = os.str();
    }

    for (auto &l : log_lines) cout << l << "\n";
    for (auto &ml : miss_lines) cerr << "MISS " << ml << "\n";
    cout << "========================================================================\n";
    cout << "RETAKE (III-preD N x U_Y6) TOTALS across ALL 28 (diag, tag) groups (time="
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  Superset ALL frames:  targets=" << grand_targets_all << " MISS=" << grand_miss_all << "\n";
    cout << "  Exact pre-D frames:   targets=" << grand_targets_preD << " MISS=" << grand_miss_preD << "\n";
    cout << "========================================================================\n";
    return 0;
}
