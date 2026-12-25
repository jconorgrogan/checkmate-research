// C++20/OpenMP Complete Closure of B02, B12, B22 Pre-D O-O after Nxf1 + PxN!
//
// Builds the EXACT verified 31-piece paired O-O bitset of Checkmate-30-Proof/expandf/last.cpp
// (asserting exact totals 217,611,920 / 87,044,680 / 87,044,720 for reserve = 0, 1, 2!),
// then runs an EXACT single-turn-seeded 30-piece post-O-O BFS (Kg1, Rf1) across ALL 29 surviving
// pre-D PxN classes in B02, B12, B22:
//   - All 15 omitted reserved home diagonals (3 in B02, 6 in B12, 6 in B22)
//   - All 7 unreserved corner-trapped home-edge diagonals x 2 knight colors (14 classes)
//   (B*2 g2xh3 with U=g1 CANNOT castle O-O because g1 is occupied by Upper's knight!)
//
// Zero blind dual-turn injection:
//   - A == 1 (Lower PxN): B31_OO (t=0, expandf) --(Upper Nw->Y)--> (t=1) --(Lower XxY)--> B30_OO at t = 0!
//   - A == 0 (Upper PxN): B31_OO (t=0, expandf) --(Upper XxY)--> B30_OO at t = 1!
//   - Post-O-O BFS moves on B30_OO (Kg1, Rf1):
//       1. Knight jumps (Upper in castle_safe, Lower in base_safe[1])
//       2. Unreserved rook moves (Ra8, Rh8, Ra1 respecting `reserve`)
//       3. Lower 5-move post-O-O cycle Kh1-Re1-Rg1-Rf1-Kg1 (or Kh2-Re1-Rg1-Rf1-Kg1 when h2 empty)
//          paired with Upper wait round trips (flips t <-> 1-t cleanly!)
//       4. expandf col-10 Nf2+ check-and-answer cycle (u_pre -> f2+, Kg1!) for u == f2!
//
// Uses 6 OpenMP threads (polite to sibling agents), #ifdef NDEBUG #error!

#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U = uint64_t;
static inline U bit(int sq) { return U(1) << sq; }
static inline int pop(U& s) { int i = __builtin_ctzll(s); s &= s - 1; return i; }

constexpr int N = 47, K = N * (N - 1) / 2, V = K * K;
static int first_n[K], second_n[K], pair_id[N][N], index_of[64], square_n[N];
static U pairs[K], adj_n[N], base_safe[2], castle_safe, h1_safe, h2_safe;
static const int PAWN_HOME[6] = {48, 55, 53, 8, 15, 13};
static const int ROOK_HOME[3] = {56, 63, 0};
static const int ROOK_HORIZ[3] = {57, 62, 1};
static const int ROOK_PAWN[3] = {0, 1, 3};

static bool is_jump(int s, int t) { return abs(s / 8 - t / 8) * abs(s % 8 - t % 8) == 2; }
static int rook_state(int code, int r) { while (r--) code /= 3; return code % 3; }
static int rook_square(int r, int st) {
    if (st == 0) return ROOK_HOME[r];
    if (st == 1) return ROOK_HORIZ[r];
    return PAWN_HOME[ROOK_PAWN[r]];
}

static void init_expandf() {
    fill(index_of, index_of + 64, -1);
    int n = 0;
    auto inc = [&](int s) { square_n[n] = s; index_of[s] = n++; };
    for (int s = 16; s < 48; s++) inc(s);
    for (int s : {57, 62, 1, 6, 5, 48, 55, 53, 8, 15, 13, 56, 63, 0, 7}) inc(s);
    assert(n == N);
    int k = 0;
    for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
        first_n[k] = i; second_n[k] = j;
        pairs[k] = bit(i) | bit(j);
        pair_id[i][j] = pair_id[j][i] = k++;
    }
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (is_jump(square_n[i], square_n[j])) adj_n[i] |= bit(j);
        for (int t = 0; t < 2; t++) if (!is_jump(square_n[i], t ? 60 : 4)) base_safe[t] |= bit(i);
        if (!is_jump(square_n[i], 4) && !is_jump(square_n[i], 5) && !is_jump(square_n[i], 6))
            castle_safe |= bit(i);
        if (!is_jump(square_n[i], 7)) h1_safe |= bit(i);
        if (!is_jump(square_n[i], 15)) h2_safe |= bit(i);
    }
}

struct RooksEF {
    U blocked = 0;
    int next[3][3];
    vector<uint8_t> seen;
};
struct LayerEF {
    U blocked = 0;
    array<RooksEF, 27> rooks;
};

struct DiagCase {
    int mode; // 0 = 3K (omitted reserved diag), 1 = 2K-corner
    int X, Y, x_pidx, C, z;
};

static void verify_reserve_tag(int reserve) {
    double t0 = omp_get_wtime();
    int freeze = reserve ? (1 << (reserve - 1)) : 0;
    array<LayerEF, 64> layers;
    const int bishop = index_of[5], g1 = index_of[6], ix_f2 = index_of[13], ix_h2 = index_of[15];
    const int power[3] = {1, 3, 9};

    for (int m = 0; m < 64; m++) {
        auto& layer = layers[m];
        layer.blocked = bit(index_of[7]);
        for (int p = 0; p < 6; p++) {
            int s = PAWN_HOME[p];
            if (m & bit(p)) s += (p >= 3 ? 8 : -8);
            layer.blocked |= bit(index_of[s]);
        }
        for (int r = 0; r < 27; r++) {
            auto& row = layer.rooks[r];
            bool valid = true;
            for (int w = 0; w < 3; w++) {
                int q = rook_state(r, w);
                bool vertical = (m & bit(ROOK_PAWN[w])) != 0;
                bool frozen = (freeze & bit(w)) != 0;
                if ((q == 2 && !vertical) || (q && frozen)) valid = false;
                row.blocked |= bit(index_of[rook_square(w, q)]);
                for (int c = 0; c < 3; c++)
                    row.next[w][c] = (c == q || (c && q) || (c == 2 && !vertical) || frozen) ? -1 : r + (c - q) * power[w];
            }
            if (valid) row.seen.resize(V, 0);
        }
    }

    auto get_ef = [](const RooksEF& row, int spent, int t, int u, int v) {
        return (row.seen[(size_t)u * K + v] >> (4 * spent + 2 * t)) & 3;
    };

    for (int start = 0; start < 2; start++) {
        auto& cell = layers[0].rooks[0].seen[(size_t)pair_id[index_of[57]][index_of[62]] * K + pair_id[index_of[1]][index_of[6]]];
        cell |= 1 << (2 * start + start); // wait: spent=0, t=start, flag=1<<(4*0+2*start+start)
    }
    // Reset cleanly using exact formula:
    layers[0].rooks[0].seen[(size_t)pair_id[index_of[57]][index_of[62]] * K + pair_id[index_of[1]][index_of[6]]] = 0;
    for (int start = 0; start < 2; start++) {
        layers[0].rooks[0].seen[(size_t)pair_id[index_of[57]][index_of[62]] * K + pair_id[index_of[1]][index_of[6]]] |= (1 << (2 * start + start));
    }

    vector<DiagCase> cases;
    cases.push_back({0, 15, 22, 4, -1, -1}); // h2xg3
    cases.push_back({0, 13, 20, 5, -1, -1}); // f2xe3
    cases.push_back({0, 13, 22, 5, -1, -1}); // f2xg3
    if (reserve == 1) {
        cases.push_back({0, 48, 41, 0, -1, -1});
        cases.push_back({0, 53, 44, 2, -1, -1});
        cases.push_back({0, 53, 46, 2, -1, -1});
    } else if (reserve == 2) {
        cases.push_back({0, 55, 46, 1, -1, -1});
        cases.push_back({0, 53, 44, 2, -1, -1});
        cases.push_back({0, 53, 46, 2, -1, -1});
    }
    for (int z : {0, 1}) cases.push_back({1, 8, 17, 3, 0, z});
    if (reserve != 1) for (int z : {0, 1}) cases.push_back({1, 48, 41, 0, 56, z});
    if (reserve != 2) for (int z : {0, 1}) cases.push_back({1, 55, 46, 1, 63, z});

    vector<long long> case_cands(cases.size(), 0), case_miss(cases.size(), 0);
    long long ef_total = 0;

    for (int m = 0; m < 64; m++) {
        auto& layer = layers[m];
        // Run both starters of expandf BFS for mask m!
        for (int start = 0; start < 2; start++) {
            vector<int> q;
            for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
                const auto& seen = layer.rooks[r].seen;
                for (int i = 0; i < V; i++) if (seen[i] & (0x55 << start))
                    for (int group = 0; group < 4; group++)
                        if (seen[i] & (1 << (2 * group + start))) q.push_back((4 * r + group) * V + i);
            }
            auto ins = [&](int nm, int r, int spent, int t, int u, int v, bool enq) {
                auto& cell = layers[nm].rooks[r].seen[(size_t)u * K + v];
                int flag = 1 << (4 * spent + 2 * t + start);
                if (cell & flag) return;
                cell |= flag;
                if (enq) q.push_back(((r * 2 + spent) * 2 + t) * V + u * K + v);
            };
            for (size_t i = 0; i < q.size(); i++) {
                int key = q[i], r = key / (4 * V), spent = (key / (2 * V)) % 2, t = (key / V) % 2;
                int u = (key / K) % K, v = key % K, y = t ? v : u;
                auto& row = layer.rooks[r];
                U occ = pairs[u] | pairs[v], free_m = ~(occ | row.blocked | layer.blocked);
                for (int x : {first_n[y], second_n[y]}) {
                    U dest = adj_n[x] & base_safe[t] & free_m;
                    while (dest) {
                        int d = pop(dest);
                        if (!spent && d == bishop && t) continue;
                        int nn = pair_id[x ^ first_n[y] ^ second_n[y]][d];
                        ins(m, r, spent || d == bishop, 1 - t, t ? u : nn, t ? nn : v, true);
                    }
                }
                for (int w = 0; w < 3; w++) if ((w == 2) == t) for (int c = 0; c < 3; c++) {
                    int rr = row.next[w][c];
                    if (rr >= 0 && (free_m & bit(index_of[rook_square(w, c)])))
                        ins(m, rr, spent, 1 - t, u, v, true);
                }
                for (int p = t * 3; p < t * 3 + 3; p++) if (!(m & bit(p))) {
                    int next_m = m | bit(p), d = index_of[PAWN_HOME[p] + (t ? 8 : -8)];
                    if (free_m & bit(d)) ins(next_m, r, spent, 1 - t, u, v, false);
                }
            }
        }

        // Parallelize expandf count check across 27 rooks (6 threads)!
        long long m_ef = 0;
        #pragma omp parallel for reduction(+:m_ef) schedule(dynamic) num_threads(4)
        for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
            const auto& row = layer.rooks[r];
            U open = ~(row.blocked | layer.blocked | bit(bishop) | bit(g1));
            for (int u = 0; u < K; u++) if (!(pairs[u] & ~(open & castle_safe)))
            for (int v = 0; v < K; v++) if (!(pairs[v] & ~(open & ~pairs[u]))) {
                if (get_ef(row, 1, 1, u, v)) m_ef++;
            }
        }
        ef_total += m_ef;

        // Run EXACT 30-piece post-O-O BFS for each DiagCase at mask m across 6 threads!
        #pragma omp parallel for schedule(dynamic) num_threads(4)
        for (int ci = 0; ci < (int)cases.size(); ci++) {
            const auto& dc = cases[ci];
            if (m & bit(dc.x_pidx)) continue;
            int A = (dc.Y < 32) ? 1 : 0;
            int ix_X = index_of[dc.X], ix_Y = index_of[dc.Y];
            int ix_C = (dc.mode == 1) ? index_of[dc.C] : -1;
            int x_rook_w = (dc.x_pidx == 0) ? 0 : (dc.x_pidx == 1) ? 1 : (dc.x_pidx == 3) ? 2 : -1;

            auto ef_paired = [&](int rr, int u31, int v31) -> bool {
                if (layer.rooks[rr].seen.empty()) return false;
                return get_ef(layer.rooks[rr], 1, 1, u31, v31) != 0;
            };

            if (dc.mode == 0) {
                // 3 moving knights on N=47 indices: state = (r, t, pair_A_id, sing_id)!
                // 27 * 2 * K(1081) * N(47) = 2,743,578 states -> 2.7 MB byte array!
                const int STRIDE_R = 2 * K * N;
                const int STRIDE_T = K * N;
                vector<uint8_t> vis(27 * STRIDE_R, 0);
                vector<int> q;
                auto add = [&](int r, int t, int p_id, int s_ix) {
                    int idx = r * STRIDE_R + t * STRIDE_T + p_id * N + s_ix;
                    if (!vis[idx]) { vis[idx] = 1; q.push_back(idx); }
                };

                // Precompute open30, okU30, okL30 per rook state r
                U open30[27] = {}, okU30[27] = {}, okL30[27] = {}, open31[27] = {};
                bool rvalid[27] = {};
                for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
                    const auto& row = layer.rooks[r];
                    if ((row.blocked | (layer.blocked ^ bit(ix_X))) & bit(ix_Y)) continue;
                    rvalid[r] = true;
                    open30[r] = ~(row.blocked | (layer.blocked ^ bit(ix_X)) | bit(ix_Y) | bit(bishop) | bit(g1));
                    okU30[r] = open30[r] & castle_safe;
                    okL30[r] = open30[r] & base_safe[1];
                    open31[r] = ~(row.blocked | layer.blocked | bit(bishop) | bit(g1));
                }

                // SEEDING at exact single turn (t=0 for A==1, t=1 for A==0)!
                for (int r = 0; r < 27; r++) if (rvalid[r]) {
                    if (A == 1) {
                        // pair is Lower (v1 < v2), sing is Upper (u1)!
                        U us = okU30[r] & ~bit(ix_X);
                        while (us) {
                            int u1 = pop(us);
                            U ws_base = adj_n[ix_Y] & open31[r] & castle_safe & ~bit(u1);
                            if (!ws_base) continue;
                            for (int vp = 0; vp < K; vp++) {
                                U pbb = pairs[vp];
                                if ((pbb & ~(okL30[r] & ~bit(ix_X) & ~bit(u1)))) continue;
                                U ws = ws_base & ~pbb;
                                while (ws) {
                                    int ww = pop(ws);
                                    if (ef_paired(r, pair_id[u1][ww], vp)) {
                                        add(r, 0, vp, u1);
                                        break;
                                    }
                                }
                            }
                        }
                    } else {
                        // A == 0: pair is Upper (u1 < u2), sing is Lower (v1)!
                        if (!(open31[r] & base_safe[1] & bit(ix_Y))) continue;
                        for (int up = 0; up < K; up++) {
                            U pbb = pairs[up];
                            if ((pbb & ~(okU30[r] & ~bit(ix_X)))) continue;
                            U vs = okL30[r] & ~(pbb | bit(ix_X) | bit(ix_Y));
                            while (vs) {
                                int v1 = pop(vs);
                                if (ef_paired(r, up, pair_id[v1][ix_Y])) add(r, 1, up, v1);
                            }
                        }
                    }
                }

                // BFS on castled 30-piece board!
                for (size_t qi = 0; qi < q.size(); qi++) {
                    int idx = q[qi];
                    int r = idx / STRIDE_R, rem = idx - r * STRIDE_R;
                    int t = rem / STRIDE_T, rem2 = rem - t * STRIDE_T;
                    int p_id = rem2 / N, s_ix = rem2 % N;
                    const auto& row = layer.rooks[r];
                    U occ = pairs[p_id] | bit(s_ix);
                    U u_bb = A ? bit(s_ix) : pairs[p_id];
                    U l_bb = A ? pairs[p_id] : bit(s_ix);

                    // 1) Knight jumps
                    if (t == A) {
                        U ok = t ? okL30[r] : okU30[r];
                        for (int x : {first_n[p_id], second_n[p_id]}) {
                            int oth = x ^ first_n[p_id] ^ second_n[p_id];
                            U dest = adj_n[x] & ok & ~occ;
                            while (dest) add(r, 1 - t, pair_id[oth][pop(dest)], s_ix);
                        }
                    } else {
                        U ok = t ? okL30[r] : okU30[r];
                        U dest = adj_n[s_ix] & ok & ~occ;
                        while (dest) add(r, 1 - t, p_id, pop(dest));
                    }

                    // 2) Unreserved rook moves
                    for (int w = 0; w < 3; w++) if ((w == 2) == t) for (int c = 0; c < 3; c++) {
                        int rr = row.next[w][c];
                        if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) {
                            if ((u_bb & ~okU30[rr]) == 0 && (l_bb & ~okL30[rr]) == 0)
                                add(rr, 1 - t, p_id, s_ix);
                        }
                    }

                    // 3) Lower 5-move post-O-O parity cycle (Kh1-Re1-Rg1-Rf1-Kg1 OR Kh2-Re1-Rg1-Rf1-Kg1) -> flips t <-> 1-t!
                    if (!vis[r * STRIDE_R + (1 - t) * STRIDE_T + p_id * N + s_ix]) {
                        bool can_flip = false;
                        // Kh1 cycle: requires u_bb in h1_safe AND Upper has 1 wait move in h1_safe!
                        if (!(u_bb & ~h1_safe)) {
                            U u_adj = A ? adj_n[s_ix] : (adj_n[first_n[p_id]] | adj_n[second_n[p_id]]);
                            if (u_adj & okU30[r] & h1_safe & ~occ) can_flip = true;
                            else for (int w = 0; w < 2 && !can_flip; w++) for (int c = 0; c < 3; c++) {
                                int rr = row.next[w][c];
                                if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) { can_flip = true; break; }
                            }
                        }
                        // Kh2 cycle: requires h2 empty in open30 & ~occ AND u_bb in h2_safe AND Upper wait avoiding h2!
                        if (!can_flip && (open30[r] & ~occ & bit(ix_h2)) && !(u_bb & ~h2_safe)) {
                            U u_adj = A ? adj_n[s_ix] : (adj_n[first_n[p_id]] | adj_n[second_n[p_id]]);
                            if (u_adj & okU30[r] & h2_safe & ~occ & ~bit(ix_h2)) can_flip = true;
                            else for (int w = 0; w < 2 && !can_flip; w++) for (int c = 0; c < 3; c++) {
                                int rr = row.next[w][c];
                                if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) { can_flip = true; break; }
                            }
                        }
                        if (can_flip) add(r, 1 - t, p_id, s_ix);
                    }

                    // 4) expandf col-10 Nf2+ check-and-answer cycle (from t=0 with u_bb in h1_safe -> jump u_pre -> f2+ & Kg1 -> lands at t=0!)
                    if (t == 0 && (okU30[r] & ~occ & bit(ix_f2)) && !(u_bb & ~h1_safe)) {
                        // Need Upper to have at least 1 wait move keeping h1_safe!
                        bool has_u_wait = false;
                        U u_adj = A ? adj_n[s_ix] : (adj_n[first_n[p_id]] | adj_n[second_n[p_id]]);
                        if (u_adj & okU30[r] & h1_safe & ~occ) has_u_wait = true;
                        else for (int w = 0; w < 2 && !has_u_wait; w++) for (int c = 0; c < 3; c++) {
                            int rr = row.next[w][c];
                            if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) { has_u_wait = true; break; }
                        }
                        if (has_u_wait) {
                            if (A == 1) {
                                if (adj_n[s_ix] & bit(ix_f2)) add(r, 0, p_id, ix_f2);
                            } else {
                                for (int x : {first_n[p_id], second_n[p_id]}) {
                                    if (adj_n[x] & bit(ix_f2)) {
                                        int oth = x ^ first_n[p_id] ^ second_n[p_id];
                                        add(r, 0, pair_id[oth][ix_f2], s_ix);
                                    }
                                }
                            }
                        }
                    }
                }

                // Target scan at t = 0 (immediately after O-O, Upper to move)!
                for (int r = 0; r < 27; r++) if (rvalid[r]) {
                    U p_ok = A ? okL30[r] : okU30[r];
                    U s_ok = A ? okU30[r] : okL30[r];
                    for (int p_id = 0; p_id < K; p_id++) {
                        if (pairs[p_id] & ~p_ok) continue;
                        U ss = s_ok & ~pairs[p_id];
                        while (ss) {
                            int s_ix = pop(ss);
                            case_cands[ci]++;
                            if (!vis[r * STRIDE_R + p_id * N + s_ix]) case_miss[ci]++;
                        }
                    }
                }
            } else {
                // Mode 1: Corner-trapped knight on ix_C (color dc.z), 2 moving knights!
                // State = (r, t, x, y) -> 27 * 2 * 47 * 47 = 119,286 states (120 KB!)
                int first_c = A, second_c = 1 - dc.z;
                const int SR = 2 * N * N, ST = N * N;
                vector<uint8_t> vis(27 * SR, 0);
                vector<int> q;
                auto add = [&](int r, int t, int x, int y) {
                    int idx = r * SR + t * ST + x * N + y;
                    if (!vis[idx]) { vis[idx] = 1; q.push_back(idx); }
                };

                U open30[27] = {}, okU30[27] = {}, okL30[27] = {}, open31[27] = {};
                bool rvalid[27] = {};
                for (int r = 0; r < 27; r++) if (!layer.rooks[r].seen.empty()) {
                    if (rook_state(r, x_rook_w) != 1) continue;
                    const auto& row = layer.rooks[r];
                    if ((row.blocked | (layer.blocked ^ bit(ix_X))) & bit(ix_Y)) continue;
                    U op = ~(row.blocked | (layer.blocked ^ bit(ix_X)) | bit(ix_Y) | bit(bishop) | bit(g1));
                    if (!(op & bit(ix_C))) continue;
                    if (dc.z == 0 && !(op & castle_safe & bit(ix_C))) continue;
                    if (dc.z == 1 && !(op & base_safe[1] & bit(ix_C))) continue;
                    rvalid[r] = true;
                    open30[r] = op & ~bit(ix_C);
                    okU30[r] = open30[r] & castle_safe;
                    okL30[r] = open30[r] & base_safe[1];
                    open31[r] = ~(row.blocked | layer.blocked | bit(bishop) | bit(g1));
                }

                // Seeding from expandf!
                for (int r = 0; r < 27; r++) if (rvalid[r]) {
                    U s1_set = (first_c ? okL30[r] : okU30[r]) & ~bit(ix_X);
                    U s2_set = (second_c ? okL30[r] : okU30[r]) & ~bit(ix_X);
                    U xs = s1_set;
                    while (xs) {
                        int x = pop(xs);
                        U ys = s2_set & ~bit(x);
                        while (ys) {
                            int y = pop(ys);
                            if (A == 1) {
                                int u1 = (dc.z == 0) ? ix_C : y;
                                int v1 = (dc.z == 0) ? x : ix_C;
                                int v2 = (dc.z == 0) ? y : x;
                                U ws = adj_n[ix_Y] & open31[r] & castle_safe & ~(bit(ix_C) | bit(x) | bit(y));
                                int vp = pair_id[v1][v2];
                                while (ws) {
                                    int ww = pop(ws);
                                    if (ef_paired(r, pair_id[u1][ww], vp)) { add(r, 0, x, y); break; }
                                }
                            } else {
                                if (!(open31[r] & base_safe[1] & bit(ix_Y))) continue;
                                if (x == ix_Y || y == ix_Y) continue;
                                int u1 = (dc.z == 0) ? ix_C : x;
                                int u2 = (dc.z == 0) ? x : y;
                                int v1 = (dc.z == 0) ? y : ix_C;
                                if (ef_paired(r, pair_id[u1][u2], pair_id[v1][ix_Y])) add(r, 1, x, y);
                            }
                        }
                    }
                }

                // BFS on castled 30-piece board (2 moving knights + C)!
                for (size_t qi = 0; qi < q.size(); qi++) {
                    int idx = q[qi];
                    int r = idx / SR, rem = idx - r * SR;
                    int t = rem / ST, rem2 = rem - t * ST;
                    int x = rem2 / N, y = rem2 % N;
                    const auto& row = layer.rooks[r];
                    U occ = bit(x) | bit(y);
                    U u_bb = (dc.z == 0 ? bit(ix_C) : 0) | (first_c == 0 ? bit(x) : 0) | (second_c == 0 ? bit(y) : 0);
                    U l_bb = (dc.z == 1 ? bit(ix_C) : 0) | (first_c == 1 ? bit(x) : 0) | (second_c == 1 ? bit(y) : 0);

                    if (t == first_c) {
                        U dest = adj_n[x] & (t ? okL30[r] : okU30[r]) & ~occ;
                        while (dest) add(r, 1 - t, pop(dest), y);
                    }
                    if (t == second_c) {
                        U dest = adj_n[y] & (t ? okL30[r] : okU30[r]) & ~occ;
                        while (dest) add(r, 1 - t, x, pop(dest));
                    }
                    for (int w = 0; w < 3; w++) if ((w == 2) == t && w != x_rook_w) for (int c = 0; c < 3; c++) {
                        int rr = row.next[w][c];
                        if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) {
                            if (((u_bb & ~bit(ix_C)) & ~okU30[rr]) == 0 && ((l_bb & ~bit(ix_C)) & ~okL30[rr]) == 0)
                                add(rr, 1 - t, x, y);
                        }
                    }
                    // Lower 5-move cycle (Kh1/Kh2)!
                    if (!vis[r * SR + (1 - t) * ST + x * N + y]) {
                        bool can_flip = false;
                        U u_mov_adj = (first_c == 0 ? adj_n[x] : 0) | (second_c == 0 ? adj_n[y] : 0);
                        if (!(u_bb & ~h1_safe)) {
                            if (u_mov_adj & okU30[r] & h1_safe & ~occ) can_flip = true;
                            else for (int w = 0; w < 2 && !can_flip; w++) if (w != x_rook_w) for (int c = 0; c < 3; c++) {
                                int rr = row.next[w][c];
                                if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) { can_flip = true; break; }
                            }
                        }
                        if (!can_flip && (open30[r] & ~occ & bit(ix_h2)) && !(u_bb & ~h2_safe)) {
                            if (u_mov_adj & okU30[r] & h2_safe & ~occ & ~bit(ix_h2)) can_flip = true;
                            else for (int w = 0; w < 2 && !can_flip; w++) if (w != x_rook_w) for (int c = 0; c < 3; c++) {
                                int rr = row.next[w][c];
                                if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) { can_flip = true; break; }
                            }
                        }
                        if (can_flip) add(r, 1 - t, x, y);
                    }
                    // col-10 Nf2+ cycle
                    if (t == 0 && (okU30[r] & ~occ & bit(ix_f2)) && !(u_bb & ~h1_safe)) {
                        bool has_u_wait = false;
                        U u_mov_adj = (first_c == 0 ? adj_n[x] : 0) | (second_c == 0 ? adj_n[y] : 0);
                        if (u_mov_adj & okU30[r] & h1_safe & ~occ) has_u_wait = true;
                        else for (int w = 0; w < 2 && !has_u_wait; w++) if (w != x_rook_w) for (int c = 0; c < 3; c++) {
                            int rr = row.next[w][c];
                            if (rr >= 0 && rvalid[rr] && !(occ & bit(index_of[rook_square(w, c)]))) { has_u_wait = true; break; }
                        }
                        if (has_u_wait) {
                            if (first_c == 0 && (adj_n[x] & bit(ix_f2))) add(r, 0, ix_f2, y);
                            if (second_c == 0 && (adj_n[y] & bit(ix_f2))) add(r, 0, x, ix_f2);
                        }
                    }
                }

                // Target scan at t = 0!
                for (int r = 0; r < 27; r++) if (rvalid[r]) {
                    U s1_set = first_c ? okL30[r] : okU30[r];
                    U s2_set = second_c ? okL30[r] : okU30[r];
                    U xs = s1_set;
                    while (xs) {
                        int x = pop(xs);
                        U ys = s2_set & ~bit(x);
                        while (ys) {
                            int y = pop(ys);
                            if (first_c == second_c && x > y) continue;
                            case_cands[ci]++;
                            if (!vis[r * SR + x * N + y] && !(first_c == second_c && vis[r * SR + y * N + x]))
                                case_miss[ci]++;
                        }
                    }
                }
            }
        }
        for (auto& row : layer.rooks) vector<uint8_t>().swap(row.seen);
    }

    long long exp_ef[3] = {217611920LL, 87044680LL, 87044720LL};
    assert(ef_total == exp_ef[reserve]);
    long long tot_c = 0, tot_m = 0;
    cout << "B" << reserve << "2 expandf verified (" << ef_total << " 31p O-O states!) in "
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s:\n";
    for (size_t i = 0; i < cases.size(); i++) {
        tot_c += case_cands[i]; tot_m += case_miss[i];
        cout << "  B" << reserve << "2 mode=" << cases[i].mode
             << " X=" << cases[i].X << " Y=" << cases[i].Y
             << " C=" << cases[i].C << " z=" << cases[i].z
             << " cands=" << case_cands[i] << " miss=" << case_miss[i] << "\n";
    }
    cout << "  B" << reserve << "2 TOTAL: cands=" << tot_c << " miss=" << tot_m << "\n" << flush;
}

int main() {
    init_expandf();
    for (int r : {0, 1, 2}) verify_reserve_tag(r);
    return 0;
}
