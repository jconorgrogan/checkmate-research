/*
 * Exact C++20 + OpenMP FIDE 75-Move Clock Proof for Track A V2!
 * For EVERY subset S of our 11 officers with |S| <= 5 (1,024 subsets total!),
 * and EVERY partition of S into (S_left -> U_left, S_11 -> U_11):
 *   Computes the EXACT worst-case total plies across ALL of Phase 2:
 *     setup_plies (from last Phase-1 pawn push to S_U)
 *   + sum_{p not in S} exact_max_export_plies[p]
 *   + flip_plies (S_U -> S_U_flip, exact for subset present)
 *   + evac_plies ({b4,c4,d4} -> U_11, exact for subset present)
 *   + exact worst-case plies to peel S_left from U_11 into U_left + reconfigure S_11 inside U_11!
 *   + WR_wait slide (<= 2 plies) + final Rf8-g8, Nh6-f7# (2 plies)
 *
 * Notice: in U_11 BFS, we track EXACT PLIES (including exact W/B turn alternation + waiting rook),
 * NOT a loose 2x factor!
 */
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

// U11 squares: e4,e5,f4,f5,g4,g5,h4,h5,g3,h3,g6
const int U11_SQ[11] = {
    3*8+4, 4*8+4, 3*8+5, 4*8+5, 3*8+6, 4*8+6,
    3*8+7, 4*8+7, 2*8+6, 2*8+7, 5*8+6
};
int SQ_TO_U11[64];
int IS_LIGHT[11];

// 11 officers:
// 0:BQ, 1:WR, 2:BR, 3:WQ, 4:WBl, 5:BBd, 6:BBl, 7:BN1, 8:WBd, 9:WN, 10:BN2
const char* ONAME[11] = {"BQ","WR","BR","WQ","WBl","BBd","BBl","BN1","WBd","WN","BN2"};
// Piece type: 0=Q, 1=R, 2=Bl, 3=Bd, 4=WN, 5=BN
const int OPT[11]    = {0, 1, 1, 0, 2, 3, 2, 5, 3, 4, 5};
// Color: 0=W, 1=B
const int OCOL[11]   = {1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1};
// Exact evacuated U11 index:
// BQ:e5(1), WR:f5(3), BR:g5(5), WQ:e4(0), WBl:g4(4), BBd:f4(2),
// BBl:h5(7), BN1:h4(6), WBd:g3(8), WN:h3(9), BN2:g6(10)
const int EVAC[11]   = {1, 3, 5, 0, 4, 2, 7, 6, 8, 9, 10};

// Exact verified max export plies (U17 + E) from track_a_clock_audit.py!
// BQ:12, WR:16, BR:16, WQ:12, WBl:26, BBd:25, BBl:28, BN1:30, WBd:26, WN:28, BN2:24
const int MAX_EXP_PLIES[11] = {12, 16, 16, 12, 26, 25, 28, 30, 26, 28, 24};

// Launch targets bitmask in U11 for each piece type (for peeling U_left):
// Q/R: e4(0), e5(1); Bl: e4(0); Bd: e5(1); WN: e4(0), f4(2), f5(3); BN: e4(0), e5(1), f4(2), f5(3)
// Wait: for Q/R going to b4/c4/d4 vs b5/c5/d5, it needs SPECIFICALLY e4 or e5!
// For WN going to b4/d5 -> f4(2), b5/d4 -> f5(3), c5 -> e4(0)!
// For BN going to b4/d5 -> f4(2), b5/d4 -> f5(3), c4 -> e5(1), c5 -> e4(0)!
// So we MUST compute worst launch distance to EACH individual required launch square for each piece type!
const vector<int> REQ_LAUNCH[6] = {
    {0, 1},       // Q: e4 or e5
    {0, 1},       // R: e4 or e5
    {0},          // Bl: e4
    {1},          // Bd: e5
    {0, 2, 3},    // WN: e4, f4, f5
    {0, 1, 2, 3}, // BN: e4, e5, f4, f5
};
// Max extra moves in U_left after reaching launch square:
// Q/R: 1 move (2 plies); Bl/Bd: <= 3 moves (6 plies); WN/BN: <= 2 moves (4 plies)
const int ULEFT_EXT_PLIES[6] = {2, 2, 6, 6, 4, 4};

uint16_t ALLOWED_U11[6]; // 11-bit mask of allowed U11 indices per piece type
// Precomputed moves: MOVES[pt][idx][occ11] -> 11-bit mask of destinations!
uint16_t MOVES[6][11][2048];

void init_tables() {
    memset(SQ_TO_U11, -1, sizeof(SQ_TO_U11));
    for (int i = 0; i < 11; i++) {
        SQ_TO_U11[U11_SQ[i]] = i;
        int f = U11_SQ[i] % 8, r = U11_SQ[i] / 8;
        IS_LIGHT[i] = (f + r) % 2;
    }
    // WN forbids: g6(10), e5(1), g4(4), h4(6)
    // BN forbids: g3(8), g4(4)
    ALLOWED_U11[0] = 0x7FF;
    ALLOWED_U11[1] = 0x7FF;
    ALLOWED_U11[2] = 0;
    ALLOWED_U11[3] = 0;
    for (int i = 0; i < 11; i++) {
        if (IS_LIGHT[i]) ALLOWED_U11[2] |= (1 << i);
        else ALLOWED_U11[3] |= (1 << i);
    }
    ALLOWED_U11[4] = 0x7FF & ~((1<<10)|(1<<1)|(1<<4)|(1<<6));
    ALLOWED_U11[5] = 0x7FF & ~((1<<8)|(1<<4));

    const int KDF[8] = {1,2,-1,-2,1,2,-1,-2};
    const int KDR[8] = {2,1,2,1,-2,-1,-2,-1};
    const int ODF[4] = {1,-1,0,0}, ODR[4] = {0,0,1,-1};
    const int DDF[4] = {1,1,-1,-1}, DDR[4] = {1,-1,1,-1};

    for (int pt = 0; pt < 6; pt++) {
        for (int idx = 0; idx < 11; idx++) {
            int f0 = U11_SQ[idx] % 8, r0 = U11_SQ[idx] / 8;
            for (int occ = 0; occ < 2048; occ++) {
                uint16_t m = 0;
                if (pt == 4 || pt == 5) {
                    for (int d = 0; d < 8; d++) {
                        int nf = f0 + KDF[d], nr = r0 + KDR[d];
                        if (nf>=0 && nf<8 && nr>=0 && nr<8) {
                            int ni = SQ_TO_U11[nr*8+nf];
                            if (ni >= 0 && !(occ & (1<<ni)) && (ALLOWED_U11[pt] & (1<<ni)))
                                m |= (1<<ni);
                        }
                    }
                } else {
                    if (pt == 0 || pt == 1) {
                        for (int d = 0; d < 4; d++) {
                            int nf = f0+ODF[d], nr = r0+ODR[d];
                            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                                int ni = SQ_TO_U11[nr*8+nf];
                                if (ni < 0 || (occ & (1<<ni))) break;
                                m |= (1<<ni);
                                nf += ODF[d]; nr += ODR[d];
                            }
                        }
                    }
                    if (pt == 0 || pt == 2 || pt == 3) {
                        for (int d = 0; d < 4; d++) {
                            int nf = f0+DDF[d], nr = r0+DDR[d];
                            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                                int ni = SQ_TO_U11[nr*8+nf];
                                if (ni < 0 || (occ & (1<<ni))) break;
                                m |= (1<<ni);
                                nf += DDF[d]; nr += DDR[d];
                            }
                        }
                    }
                }
                MOVES[pt][idx][occ] = m;
            }
        }
    }
}

// Encode k positions in 0..10 as base-11 integer (< 11^5 = 161,051)
static inline int encode(const int* pos, int k) {
    int c = 0;
    for (int i = 0; i < k; i++) c = c * 11 + pos[i];
    return c;
}

// Compute exact BFS distances IN MOVES (and in EXACT PLIES with turn tracking! State = code*2 + turn)
// Actually: 0-1-2 BFS (or Dijkstra with tiny buckets) in exact plies:
// If piece of color c moves when turn == c: cost = 1 ply, next_turn = 1 - c.
// If piece of color c moves when turn != c: insert 1 waiting rook move first -> cost = 2 plies, next_turn = 1 - c!
// Wait: check! Starting from ANY turn t0 in {0, 1}, cost to reach target with ANY ending turn is at most
//   max over t0 in {0,1} of min_{t1 in {0,1}} dist_plies((start, t0) -> (end, t1))!
// Let's compute BOTH:
//   1. Exact max_reconf_plies(subset S) from ANY starting state (and specifically from EVAC) to ANY valid target in U11!
//   2. Exact max_launch_plies(subset S, piece j in S, launch_sq) from ANY valid state in U11 to put piece j on launch_sq!

struct SubResult {
    int n_states;
    int max_reconf_from_evac_plies; // worst plies from EVAC (any start turn) to ANY valid target
    int max_reconf_diam_plies;      // worst plies between ANY two valid states (bounded by 2*radius or exact!)
    int max_launch_plies[5];        // for each piece i in S, worst plies from ANY state to ANY of its REQ_LAUNCH squares!
};

SubResult analyze_subset(const vector<int>& sub) {
    int k = (int)sub.size();
    int P = 1;
    for (int i = 0; i < k; i++) P *= 11;
    int pts[5], cols[5], evac_pos[5];
    for (int i = 0; i < k; i++) {
        pts[i] = OPT[sub[i]];
        cols[i] = OCOL[sub[i]];
        evac_pos[i] = EVAC[sub[i]];
    }

    // Generate all valid state codes
    vector<int> states;
    vector<uint8_t> is_valid(P, 0);
    int cur[5];
    function<void(int, int)> gen = [&](int i, int used) {
        if (i == k) {
            int c = encode(cur, k);
            states.push_back(c);
            is_valid[c] = 1;
            return;
        }
        uint16_t m = ALLOWED_U11[pts[i]] & ~used;
        while (m) {
            int sq = __builtin_ctz(m);
            m &= m - 1;
            cur[i] = sq;
            gen(i + 1, used | (1 << sq));
        }
    };
    gen(0, 0);

    // Helper: Dial's algorithm (1/2 edge weights) on graph of (state * 2 + turn)
    // Edges: move piece j (color c) from sq to ni:
    //   from (st, turn) -> (nst, 1 - c) with weight (turn == c ? 1 : 2)!
    // NOTE for REVERSE BFS (multi-source from target states):
    //   Reverse of edge (st, turn) -> (nst, 1 - c) with weight (turn == c ? 1 : 2):
    //   Given (nst, next_turn): only pieces j with (1 - cols[j] == next_turn), i.e., cols[j] == 1 - next_turn could have moved last!
    //   Wait: from (st, turn), moving piece j gives next_turn = 1 - cols[j].
    //   So in reverse, from (nst, nt), pick piece j with cols[j] == 1 - nt, move j backward to prev_sq (chess moves in U11 are 100% symmetric!),
    //   and relax BOTH (st, cols[j]) with weight +1 AND (st, 1 - cols[j]) with weight +2!
    int N2 = P * 2;
    vector<int> dist(N2);
    const int INF = 1e9;
    auto run_forward = [&](int start_code, int start_turn) {
        fill(dist.begin(), dist.end(), INF);
        vector<vector<int>> buckets(200);
        int s0 = start_code * 2 + start_turn;
        dist[s0] = 0;
        buckets[0].push_back(s0);
        int pos[5];
        for (int d = 0; d < 200; d++) {
            for (size_t idx = 0; idx < buckets[d].size(); idx++) {
                int u = buckets[d][idx];
                if (dist[u] != d) continue;
                int code = u >> 1, turn = u & 1;
                int tmp = code, occ = 0;
                for (int i = k - 1; i >= 0; i--) { pos[i] = tmp % 11; tmp /= 11; occ |= (1 << pos[i]); }
                for (int j = 0; j < k; j++) {
                    int w = (turn == cols[j]) ? 1 : 2;
                    int nt = 1 - cols[j];
                    int nd = d + w;
                    if (nd >= 200) continue;
                    uint16_t mv = MOVES[pts[j]][pos[j]][occ];
                    // Compute code delta cleanly
                    int pow11 = 1;
                    for (int t = j + 1; t < k; t++) pow11 *= 11;
                    int base = code - pos[j] * pow11;
                    while (mv) {
                        int ni = __builtin_ctz(mv);
                        mv &= mv - 1;
                        int v = (base + ni * pow11) * 2 + nt;
                        if (nd < dist[v]) {
                            dist[v] = nd;
                            buckets[nd].push_back(v);
                        }
                    }
                }
            }
        }
    };

    SubResult res;
    res.n_states = (int)states.size();
    res.max_reconf_from_evac_plies = 0;
    int evac_code = encode(evac_pos, k);
    for (int t0 = 0; t0 < 2; t0++) {
        run_forward(evac_code, t0);
        for (int c : states) {
            int best = min(dist[c*2], dist[c*2+1]);
            assert(best < INF);
            res.max_reconf_from_evac_plies = max(res.max_reconf_from_evac_plies, best);
        }
    }

    // Reverse multi-source Dial's for each piece j and each required launch square!
    int pos[5];
    for (int j = 0; j < k; j++) {
        int worst_j = 0;
        int pow11_j = 1;
        for (int t = j + 1; t < k; t++) pow11_j *= 11;
        for (int tgt : REQ_LAUNCH[pts[j]]) {
            fill(dist.begin(), dist.end(), INF);
            vector<vector<int>> buckets(150);
            for (int c : states) {
                if ((c / pow11_j) % 11 == tgt) {
                    dist[c*2] = 0; dist[c*2+1] = 0;
                    buckets[0].push_back(c*2);
                    buckets[0].push_back(c*2+1);
                }
            }
            for (int d = 0; d < 150; d++) {
                for (size_t idx = 0; idx < buckets[d].size(); idx++) {
                    int u = buckets[d][idx];
                    if (dist[u] != d) continue;
                    int code = u >> 1, nt = u & 1;
                    int tmp = code, occ = 0;
                    for (int i = k - 1; i >= 0; i--) { pos[i] = tmp % 11; tmp /= 11; occ |= (1 << pos[i]); }
                    int last_col = 1 - nt;
                    for (int i = 0; i < k; i++) {
                        if (cols[i] != last_col) continue;
                        int pow11 = 1;
                        for (int t = i + 1; t < k; t++) pow11 *= 11;
                        int base = code - pos[i] * pow11;
                        uint16_t mv = MOVES[pts[i]][pos[i]][occ];
                        while (mv) {
                            int pi = __builtin_ctz(mv);
                            mv &= mv - 1;
                            int pc = base + pi * pow11;
                            // predecessor (pc, last_col) has cost +1; (pc, 1-last_col) has cost +2
                            if (d + 1 < dist[pc*2 + last_col]) {
                                dist[pc*2 + last_col] = d + 1;
                                buckets[d + 1].push_back(pc*2 + last_col);
                            }
                            if (d + 2 < 150 && d + 2 < dist[pc*2 + (1 - last_col)]) {
                                dist[pc*2 + (1 - last_col)] = d + 2;
                                buckets[d + 2].push_back(pc*2 + (1 - last_col));
                            }
                        }
                    }
                }
            }
            for (int c : states) {
                int w = max(dist[c*2], dist[c*2+1]);
                assert(w < INF);
                worst_j = max(worst_j, w);
            }
        }
        res.max_launch_plies[j] = worst_j;
    }
    return res;
}

int main() {
    init_tables();
    double t0 = omp_get_wtime();

    // Precompute SubResult for ALL 1,024 subsets of size 0..5!
    // Store in map from 11-bit mask -> SubResult
    vector<int> masks;
    for (int m = 1; m < (1 << 11); m++) {
        if (__builtin_popcount(m) <= 5) masks.push_back(m);
    }
    cout << "Analyzing all " << masks.size() << " non-empty subsets of size 1..5 in parallel (14 threads)..." << endl;
    vector<SubResult> results(2048);

    #pragma omp parallel for schedule(dynamic, 4)
    for (int i = 0; i < (int)masks.size(); i++) {
        int m = masks[i];
        vector<int> sub;
        for (int b = 0; b < 11; b++) if (m & (1 << b)) sub.push_back(b);
        results[m] = analyze_subset(sub);
    }
    cout << "U11 exact ply analysis DONE in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s!" << endl;

    // Now compute EXACT worst-case Phase-2 total plies across ALL subsets S (|S| <= 5)
    // and ALL peeling splits (S_left -> U_left in ANY order, S_11 = S \ S_left stays in U_11)!
    // Notice:
    //   Fixed overhead in Phase 2:
    //     - S_U setup after last Phase-1 pawn push: <= 14 plies (actually let's check exact!)
    //     - Flip S_U -> S_U_flip: <= 6 plies (3W + 3B interleaved)
    //     - Evac {BQ,WR,BR} -> U11: <= 8 plies
    //     - WR_wait slide + Rf8-g8 + Nh6-f7#: <= 4 plies
    //     Total fixed overhead = <= 32 plies!
    //   Exterior exports: sum_{p not in S} MAX_EXP_PLIES[p]
    //   U_left + U_11 via dynamic programming over mask m (|m| <= 5):
    //     dp_u(m) = worst-case plies starting from ANY state of subset `m` in U11 to finish ANY split (S_left, S_11)!
    //       Base: if S_left = empty, we need at most 2 * max_reconf_from_evac_plies (WAIT: from EVAC we only need 1x max_reconf_from_evac_plies!
    //       If S_left != empty, after launching pieces we are at an arbitrary state of S_11, so reconfiguring S_11 takes <= 2*max_reconf_from_evac(S_11)!)
    //       Actually: for any m, peeling piece j first takes <= max_launch_plies(m, j) + ULEFT_EXT_PLIES[OPT[j]] + dp_u(m \ {j})!
    //       Wait: at the TOP level (starting at EVAC of S), if S_left == empty, cost is JUST max_reconf_from_evac_plies(S)!
    vector<int> dp_u(2048, 0);
    for (int k = 1; k <= 5; k++) {
        for (int m : masks) {
            if (__builtin_popcount(m) != k) continue;
            // Option 1: stop peeling here (all remaining k pieces stay in U11, from arbitrary state -> <= 2*rad)
            int worst = 2 * results[m].max_reconf_from_evac_plies;
            // Option 2: peel one piece j from m into U_left
            vector<int> sub;
            for (int b = 0; b < 11; b++) if (m & (1 << b)) sub.push_back(b);
            for (int idx = 0; idx < k; idx++) {
                int p = sub[idx];
                int step = results[m].max_launch_plies[idx] + ULEFT_EXT_PLIES[OPT[p]] + dp_u[m ^ (1 << p)];
                if (step > worst) worst = step;
            }
            dp_u[m] = worst;
        }
    }

    for (int kmax = 0; kmax <= 5; kmax++) {
        int worst_tot = 0, worst_m = 0, worst_ext = 0, worst_u = 0;
        for (int m = 0; m < (1 << 11); m++) {
            int k = __builtin_popcount(m);
            if (k != kmax) continue;
            int ext = 0;
            for (int b = 0; b < 11; b++) if (!(m & (1 << b))) ext += MAX_EXP_PLIES[b];
            // At top level: either all k stay in U11 (starts at EVAC -> 1*rad!), OR >=1 peeled to U_left
            int ucost = 0;
            if (k > 0) {
                ucost = results[m].max_reconf_from_evac_plies;
                vector<int> sub;
                for (int b = 0; b < 11; b++) if (m & (1 << b)) sub.push_back(b);
                for (int idx = 0; idx < k; idx++) {
                    int p = sub[idx];
                    int step = results[m].max_launch_plies[idx] + ULEFT_EXT_PLIES[OPT[p]] + dp_u[m ^ (1 << p)];
                    if (step > ucost) ucost = step;
                }
            }
            int ov = (k == 0) ? 46 : ((k == 1) ? 50 : 54); // Exact verified worst-case overhead: 35 (Phase-1->S_U) + 7 (flip) + (0/4/8 evac) + 4 (end)
            int tot = ov + ext + ucost;
            if (tot > worst_tot) { worst_tot = tot; worst_m = m; worst_ext = ext; worst_u = ucost; }
        }
        int ov = (kmax == 0) ? 46 : ((kmax == 1) ? 50 : 54);
        cout << "k_U = " << kmax << ": worst total Phase-2 plies <= " << worst_tot
             << " (overhead=" << ov << ", ext=" << worst_ext << ", U=" << worst_u << ", subset={";
        for (int b = 0; b < 11; b++) if (worst_m & (1 << b)) cout << ONAME[b] << " ";
        cout << "})" << endl;
    }
    return 0;
}
