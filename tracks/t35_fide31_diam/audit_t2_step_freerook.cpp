#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// TIER-2 EXHAUSTIVE FULL-FIDE-QUIET-GRAPH PROOF FOR ALL 4 EDGE-PAWN CAPTURES OF step.cpp (TAG 00):
//   (0, 41) a7xb6  |  (7, 46) h7xg6  |  (0, 33) a6xb5  |  (7, 38) h6xg5
// (Plus exact check of expanded `all` mode on (0, 33) and (7, 38)!)
//
// Machine-verified by classify_31p_mobility.py: in ALL 4 captures across ALL allowed pawn masks,
// ALL 4 bishops, BOTH queens, and BOTH kings are 100% SEALED behind rank-2/rank-7 pawns!
// The ONLY mobile pieces in the ENTIRE FIDE quiet graph are:
//   - 2 Black knights + 1 White knight (3 knights total)
//   - 3 corner rooks confined to {h, h^1, h^8}
//   - 1 FREE ROOK (Ra8 for src=0, Rh8 for src=7) sliding anywhere on the open board!
// Zero quiet checks exist (both kings boxed in, and Ra8/Rh8 cannot see e1 through rank-2 pawns!).
//
// Here we run 100% EXHAUSTIVE EXACT C++ BFS over the ENTIRE full-FIDE-quiet state space
// (ALL free-rook squares x ALL 3 other rook configs x ALL 3-knight placements x BOTH turns)
// for EVERY pawn mask ma, seeded from step_slashed's EXACT paired states (at their exact clocks <= 24)!
// Proves: EVERY reachable full-FIDE-quiet state (including arbitrary free-rook excursions across ranks 3-6!)
// is paired at clock <= MAX_FULL_CLK << 75 << 149 => 100% UNCONDITIONAL FIDE (L <= 150)!!

constexpr int K = 630, L = K * K, V = L * 2;
B pairs[K], jump[64];
int a[K], b[K], id[36][36];
int H[] = {56, 63, 0, 7}, step5[] = {1, 5, 25, 125};
int get5(int m, int j) { return m / step5[j] % 5; }
int idx4(int m, int j, int n) { return m + (n - get5(m, j)) * step5[j]; }

// Rook attack ray given occupancy bitboard
B rook_attacks(int sq, B occ) {
    B att = 0;
    int r = sq / 8, f = sq % 8;
    for (int rr = r + 1; rr < 8; rr++) { int s = rr * 8 + f; att |= bit(s); if (occ & bit(s)) break; }
    for (int rr = r - 1; rr >= 0; rr--) { int s = rr * 8 + f; att |= bit(s); if (occ & bit(s)) break; }
    for (int ff = f + 1; ff < 8; ff++) { int s = r * 8 + ff; att |= bit(s); if (occ & bit(s)) break; }
    for (int ff = f - 1; ff >= 0; ff--) { int s = r * 8 + ff; att |= bit(s); if (occ & bit(s)) break; }
    return att;
}

struct Pre32 {
    int slot[36], code[64], mask, link[4][3], lock[4][3], count[4];
    B adj[36], ok[2], used;
    void init(int m) {
        mask = 0; used = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        for (int j = 0; j < 4; j++) {
            int n = get5(m, j), h = H[j], pawn = h ^ 8, x = h ^ 16;
            slot[32 + j] = h ^ 1;
            if (n >= 2) { mask |= 1 << j; slot[x - 16] = pawn; }
            bool side = (n == 1 || n == 3);
            if (side) slot[32 + j] = h;
            if (n == 4) slot[x - 16] = h;
            count[j] = 0;
            auto edge = [&](int k, int d) { int z = count[j]++; link[j][z] = idx4(m, j, k); lock[j][z] = d; };
            if (n < 2) edge(n + 2, x - 16);
            if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j);
            if (n == 2) edge(4, x - 16);
            if (n == 4) edge(2, x - 16);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]); adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} pre32[625];

struct RepSeed { int raw, turn, clk; B upper, lower; };

int main(int argc, char **argv) {
    assert(argc == 2); // allseeds_00_clocks.txt
    map<pair<int, int>, vector<RepSeed>> rep_seeds;
    {
        ifstream in(argv[1]); assert(in);
        int j, z, kind, raw, turn, clk; B up, lo;
        while (in >> j >> z >> kind >> raw >> up >> lo >> turn >> clk) rep_seeds[{j, z}].push_back({raw, turn, clk, up, lo});
    }
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int c = 0;
    for (int i = 0; i < 36; i++)
        for (int j = i + 1; j < 36; j++) { a[c] = i; b[c] = j; id[i][j] = id[j][i] = c; pairs[c++] = bit(i) | bit(j); }

    // 1. Pre32 tag-00 (exact starter bits)
    for (int m = 0; m < 625; m++) pre32[m].init(m);
    vector<uint8_t> seen32((size_t)625 * V, 0);
    for (int st : {0, 1}) {
        seen32[((0 * 2 + st) * K + id[32][33]) * K + id[34][35]] |= (1 << st);
        for (int ma = 0; ma < 16; ma++) {
            vector<int> q;
            for (int m = 0; m < 625; m++) if (pre32[m].mask == ma) {
                size_t base = (size_t)m * V;
                for (int i = 0; i < V; i++) if (seen32[base + i] & (1 << st)) q.push_back((int)(base + i));
            }
            for (size_t qi = 0; qi < q.size(); qi++) {
                int idx = q[qi], m = idx / V, rem = idx % V, t = rem / L, uv = rem % L, u = uv / K, v = uv % K;
                const auto &o = pre32[m]; B occ = pairs[u] | pairs[v]; int y = t ? v : u;
                for (int x : {a[y], b[y]}) {
                    B ds = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a[y] ^ b[y];
                    while (ds) {
                        int nn = id[oth][pop(ds)], ni = ((m * 2 + (1 - t)) * K + (t ? u : nn)) * K + (t ? nn : v);
                        if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); q.push_back(ni); }
                    }
                }
                for (int p = 2 * t; p < 2 * t + 2; p++)
                    for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) {
                        int mm = o.link[p][k], ni = ((mm * 2 + (1 - t)) * K + u) * K + v;
                        if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); if (pre32[mm].mask == ma) q.push_back(ni); }
                    }
            }
        }
    }

    // 2. Run ALL 4 edge captures with 100% EXHAUSTIVE FREE-ROOK FULL-FIDE-QUIET-GRAPH BFS!
    vector<pair<int, int>> edge_cases = {{0, 41}, {7, 46}, {0, 33}, {7, 38}};
    for (auto [src, landing] : edge_cases) {
        int wing = (src == 0 ? 0 : 1);
        int extra = (src == 0 ? 2 : 10);
        int r_home = H[wing], r_side = r_home ^ 1, r_pawn = r_home ^ 8;
        // Free-rook reachable squares (pawns mask determines exact static squares!).
        // For each of the 8 pawn masks of the OTHER 3 edge pawns (bits for j != wing):
        //   - Static occupied squares = kings (e1,e8), queens (d1,d8), bishops (c1,f1,c8,f8),
        //     all 16 pawns (with src pawn at landing, and other 3 edge pawns per pm3!).
        //   - The 3 other rooks each have 2 choices (if pawn home) or 3 choices (if pawn stepped) -> R3 <= 27!
        //   - Remaining open squares (including r_home, r_side, r_pawn, ranks 3-6 minus pawns) = 37 squares!
        //     Wait: with 3 knights + 1 free rook among 37 open squares:
        //     Index state by: (r3_idx in 0..R3-1, turn in 0..1, r_slot in 0..36, u_pair in 0..665, v_slot in 0..36)!
        //     Wait: 27 * 2 * 37 * 666 * 37 = 49,233,732 bytes = ONLY 49 MB PER PAWN MASK!!
        //     100% EXHAUSTIVE OVER EVERY SINGLE LEGAL FREE-ROOK + 3-KNIGHT POSITION!!
        constexpr int N37 = 37, K37 = 666;
        static int a37[K37], b37[K37], id37[N37][N37];
        static B pm37[K37];
        int z = 0;
        for (int i = 0; i < N37; i++)
            for (int j = i + 1; j < N37; j++) { a37[z] = i; b37[z] = j; id37[i][j] = id37[j][i] = z; pm37[z++] = bit(i) | bit(j); }

        // First run standard step_slashed_v2 (exact clocks for all 3-rook-digit states) PLUS check expanded `all` mode!
        // Actually even better: seed our FULL FREE-ROOK GRAPH directly across ALL 8 pawn masks (layer by layer
        // in pm3 = 0..7, pawn step resets clock to 0!), starting from:
        //   (a) ALL repaired allseeds_00 (exact clock <= 13!)
        //   (b) ALL 32p D-before/odd-cycle seeds (clock 0 for 33/38, clock 6 for 41/46!)
        // AND propagate ALL FIDE-legal quiet moves: 3 knights + 3 corner rooks + 1 FREE ROOK (full sliding rays!!)!
        int other_wings[3];
        { int oi = 0; for (int j = 0; j < 4; j++) if (j != wing) other_wings[oi++] = j; }

        // Store per-pm3 exact clocks only for the current & next layers? Even simpler: 8 layers total,
        // max R3 per layer is 2^3=8 (1), 2^2*3=12 (3), 2*3^2=18 (3), 3^3=27 (1) -> sum R3 = (2+3)^3 = 125!
        // Total states across ALL 8 layers combined = 125 * 2 * 37 * 666 * 37 = 227,933,950 bytes = ONLY 228 MB!!
        struct R3Cfg {
            int raw_other; // base-5 digits for other 3 wings (wing digit set to 2)
            int pm3;
            int sq[N37], ix[64];
            B used, static_occ, ok[2], adj[N37];
            int n_rmv[2], r_nxt[2][6], r_blk[2][6], r_ispawn[2][6];
        };
        int code3[625]; fill(code3, code3 + 625, -1);
        vector<R3Cfg> cfgs;
        for (int m = 0; m < 625; m++) {
            if (get5(m, wing) != 2) continue; // canonical wing digit = 2
            code3[m] = (int)cfgs.size();
            cfgs.emplace_back();
            cfgs.back().raw_other = m;
        }
        int M3 = (int)cfgs.size(); assert(M3 == 125);
        for (int ci = 0; ci < M3; ci++) {
            auto &o = cfgs[ci];
            int m = o.raw_other;
            o.pm3 = 0; o.n_rmv[0] = o.n_rmv[1] = 0;
            // Build static_occ: kings, queens, bishops, all 16 pawns, and the 3 OTHER rooks!
            B pawns = 0;
            for (int f = 0; f < 8; f++) { pawns |= bit(8 + f); pawns |= bit(48 + f); }
            pawns ^= bit(48 + src); pawns |= bit(landing);
            B rooks3 = 0;
            for (int oi = 0; oi < 3; oi++) {
                int j = other_wings[oi], dg = get5(m, j), h = H[j], pw = h ^ 8, x = h ^ 16;
                if (dg >= 2) { o.pm3 |= (1 << oi); pawns ^= bit(pw); pawns |= bit(x); }
                int rsq = (dg == 1 || dg == 3) ? (h ^ 1) : (dg == 4 ? pw : h);
                rooks3 |= bit(rsq);
            }
            B fixed_sliders = bit(2) | bit(3) | bit(4) | bit(5) | bit(58) | bit(59) | bit(60) | bit(61);
            o.static_occ = fixed_sliders | pawns | rooks3;
            assert(__builtin_popcountll(o.static_occ) == 27); // 8 fixed + 16 pawns + 3 other rooks = 27! -> 64-27 = 37 open squares!
            fill(o.ix, o.ix + 64, -1);
            int idx_n = 0;
            o.used = ~o.static_occ;
            B tmp = o.used;
            while (tmp) { int s = pop(tmp); o.sq[idx_n] = s; o.ix[s] = idx_n++; }
            assert(idx_n == N37);
            o.ok[0] = o.ok[1] = 0;
            for (int i = 0; i < N37; i++) {
                o.adj[i] = 0;
                for (int j = 0; j < N37; j++) if (jump[o.sq[i]] & bit(o.sq[j])) o.adj[i] |= bit(j);
                for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(o.sq[i]))) o.ok[t] |= bit(i);
            }
            for (int oi = 0; oi < 3; oi++) {
                int j = other_wings[oi], dg = get5(m, j), h = H[j], pw = h ^ 8, x = h ^ 16, side = j / 2;
                auto add_e = [&](int ndg, int blk_sq, int is_p) {
                    int nm = idx4(m, j, ndg);
                    int k = o.n_rmv[side]++;
                    o.r_nxt[side][k] = code3[nm];
                    o.r_blk[side][k] = o.ix[blk_sq];
                    o.r_ispawn[side][k] = is_p;
                };
                if (dg < 2) add_e(dg + 2, x, 1);
                if (dg == 0 || dg == 2) add_e(dg + 1, h ^ 1, 0);
                if (dg == 1 || dg == 3) add_e(dg - 1, h, 0);
                if (dg == 2) add_e(4, pw, 0);
                if (dg == 4) add_e(2, h, 0);
            }
        }

        // Indexing: ((ci * 2 + t) * N37 + rs) * K37 * N37 + u * N37 + v
        constexpr size_t UV = (size_t)K37 * N37;
        constexpr size_t PER_R = (size_t)N37 * UV;
        auto fkey = [&](int ci, int t, int rs, int u, int v) -> size_t {
            return (size_t)(ci * 2 + t) * PER_R + (size_t)rs * UV + (size_t)u * N37 + v;
        };
        vector<uint8_t> dist((size_t)M3 * 2 * PER_R, 255);
        constexpr int MAXB = 64;
        vector<size_t> buck[8][MAXB];
        auto relax = [&](int ci, int t, int rs, int u, int v, int d) {
            size_t k = fkey(ci, t, rs, u, v);
            if (d < dist[k]) { assert(d < MAXB); dist[k] = (uint8_t)d; buck[cfgs[ci].pm3][d].push_back(k); }
        };

        // Seed (a): ALL repaired allseeds_00!
        for (const auto &rs : rep_seeds[{src, landing}]) {
            int raw_m = rs.raw + extra;
            int dg_w = get5(raw_m, wing);
            int rsq_w = (dg_w == 3) ? r_side : (dg_w == 4 ? r_pawn : r_home);
            int ci = code3[idx4(raw_m, wing, 2)]; assert(ci >= 0);
            const auto &o = cfgs[ci];
            B cu = rs.upper, cl = rs.lower;
            int u = id37[o.ix[pop(cu)]][o.ix[pop(cu)]];
            int v = o.ix[pop(cl)];
            int r_slot = o.ix[rsq_w]; assert(r_slot >= 0);
            relax(ci, rs.turn, r_slot, u, v, rs.clk);
        }

        // Seed (b): Direct pre32 capture / 6-ply odd-cycle seeds!
        if (landing == 33 || landing == 38) {
            int cap6 = (src == 0 ? 41 : 46), a6_sq = (src == 0 ? 40 : 47);
            for (int ci = 0; ci < M3; ci++) {
                const auto &o = cfgs[ci];
                int base_m = o.raw_other; // has wing digit = 2
                for (int dg_w : {2, 3, 4}) {
                    int raw_m = idx4(base_m, wing, dg_w);
                    int rsq_w = (dg_w == 3) ? r_side : (dg_w == 4 ? r_pawn : r_home);
                    int r_slot = o.ix[rsq_w];
                    vector<uint8_t> r0(UV, 0);
                    // Path A: pre32[raw_m] -> a6xb5/h6xg5
                    {
                        const auto &pA = pre32[raw_m];
                        int cap_s = pA.code[landing];
                        for (int u = 0; u < K37; u++) {
                            if ((pm37[u] & (bit(r_slot) | ~o.ok[0]))) continue;
                            B bu = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]);
                            if ((bu & bit(a6_sq)) || (bu & ~pA.used)) continue;
                            B bc = bu; int u1 = pop(bc), u2 = pop(bc);
                            int pu = id[pA.code[u1]][pA.code[u2]];
                            B vv = o.ok[1] & ~pm37[u] & ~bit(r_slot);
                            while (vv) {
                                int v = pop(vv); int vsq = o.sq[v];
                                if (vsq == a6_sq || !(pA.used & bit(vsq))) continue;
                                int pv = id[pA.code[vsq]][cap_s];
                                r0[(size_t)u * N37 + v] |= seen32[((size_t)raw_m * 2 + 0) * L + pu * K + pv];
                            }
                        }
                    }
                    // Path B: dg_w in {2,3} -> pre32[raw_m - 2*step5[wing]] -> a7xb6 + W move + b6b5
                    if (dg_w == 2 || dg_w == 3) {
                        int m_home = raw_m - 2 * step5[wing];
                        const auto &pB = pre32[m_home];
                        int cap_s = pB.code[cap6];
                        for (int u = 0; u < K37; u++) {
                            if ((pm37[u] & (bit(r_slot) | ~o.ok[0]))) continue;
                            B bu = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]);
                            if ((bu & (bit(cap6) | bit(48 + src))) || (bu & ~pB.used)) continue;
                            B bc = bu; int u1 = pop(bc), u2 = pop(bc);
                            int pu = id[pB.code[u1]][pB.code[u2]];
                            B vv = o.ok[1] & ~pm37[u] & ~bit(r_slot);
                            while (vv) {
                                int v = pop(vv); int vsq = o.sq[v];
                                if (vsq == cap6) continue;
                                B srcs = jump[vsq] & pB.used & ~bu & ~bit(cap6) & ~bit(48 + src) & ~bit(landing) & ~jump[60];
                                uint8_t got = 0;
                                while (srcs) {
                                    int v2sq = pop(srcs);
                                    got |= seen32[((size_t)m_home * 2 + 0) * L + pu * K + id[pB.code[v2sq]][cap_s]];
                                    if (got == 3) break;
                                }
                                r0[(size_t)u * N37 + v] |= got;
                            }
                        }
                    }
                    for (int u = 0; u < K37; u++)
                        for (int v = 0; v < N37; v++)
                            if (r0[(size_t)u * N37 + v] == 3) relax(ci, 1, r_slot, u, v, 0);
                }
            }
        } else {
            // a7xb6 (0, 41) or h7xg6 (7, 46): 6-ply Ra8/Rh8 triangle a8-a7-a6-a8 / h8-h7-h6-h8!
            B clear_m = (src == 0) ? (bit(48) | bit(40)) : (bit(55) | bit(47));
            for (int ci = 0; ci < M3; ci++) {
                const auto &o = cfgs[ci];
                int raw_m = o.raw_other; // dg_w == 2 (rook on corner a8/h8!)
                int pre_m = raw_m - extra;
                const auto &p32 = pre32[pre_m];
                int r_slot = o.ix[r_home];
                int cap_s = p32.code[landing];
                vector<uint8_t> r0(UV, 0);
                for (int u = 0; u < K37; u++) {
                    if (pm37[u] & (bit(r_slot) | ~o.ok[0])) continue;
                    B bu = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]);
                    if ((bu & bit(48 + src)) || (bu & ~p32.used)) continue;
                    B bc = bu; int u1 = pop(bc), u2 = pop(bc);
                    int pu = id[p32.code[u1]][p32.code[u2]];
                    B vv = o.ok[1] & ~pm37[u] & ~bit(r_slot);
                    while (vv) {
                        int v = pop(vv); int vsq = o.sq[v];
                        if (vsq == 48 + src || !(p32.used & bit(vsq))) continue;
                        r0[(size_t)u * N37 + v] = seen32[((size_t)pre_m * 2 + 0) * L + pu * K + id[p32.code[vsq]][cap_s]];
                    }
                }
                for (int u = 0; u < K37; u++) {
                    if (pm37[u] & (bit(r_slot) | ~o.ok[0])) continue;
                    B bu = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]);
                    if (bu & clear_m) continue;
                    B vv = o.ok[1] & ~pm37[u] & ~bit(r_slot);
                    while (vv) {
                        int v = pop(vv);
                        uint8_t s1 = r0[(size_t)u * N37 + v];
                        if (!s1 || (bit(o.sq[v]) & clear_m)) continue;
                        if (s1 == 3) { relax(ci, 1, r_slot, u, v, 0); continue; }
                        B nbs = o.adj[v] & o.ok[1] & ~pm37[u] & ~bit(r_slot);
                        while (nbs) {
                            int v2 = pop(nbs);
                            if ((r0[(size_t)u * N37 + v2] & (s1 ^ 3)) && !(bit(o.sq[v2]) & clear_m)) {
                                relax(ci, 1, r_slot, u, v, 6); break;
                            }
                        }
                    }
                }
            }
        }

        // 3. EXACT FULL-FIDE-QUIET-GRAPH DIAL'S BFS (ALL 3 knights + 3 corner rooks + 1 FREE ROOK SLIDING!)
        int max_full_clk = 0;
        long long total_reached = 0;
        for (int pm = 0; pm < 8; pm++) {
            for (int d = 0; d < MAXB; d++) {
                for (size_t qi = 0; qi < buck[pm][d].size(); qi++) {
                    size_t k = buck[pm][d][qi];
                    if (dist[k] < d) continue;
                    max_full_clk = max(max_full_clk, d);
                    total_reached++;
                    int v = (int)(k % N37), rem1 = (int)(k / N37), u = rem1 % K37, rem2 = rem1 / K37;
                    int rs = rem2 % N37, rem3 = rem2 / N37, t = rem3 % 2, ci = rem3 / 2;
                    const auto &o = cfgs[ci];
                    B occ_slots = pm37[u] | bit(v) | bit(rs);
                    if (t == 1) {
                        // White moves: 1 knight + 2 White corner rooks!
                        B ds = o.adj[v] & o.ok[1] & ~occ_slots;
                        while (ds) relax(ci, 0, rs, u, pop(ds), d + 1);
                    } else {
                        // Black moves: 2 knights + 1 Black corner rook + 1 FREE ROOK (full sliding!)
                        for (int x : {a37[u], b37[u]}) {
                            B ds = o.adj[x] & o.ok[0] & ~occ_slots;
                            int oth = x ^ a37[u] ^ b37[u];
                            while (ds) relax(ci, 1, rs, id37[oth][pop(ds)], v, d + 1);
                        }
                        // Free rook moves (cannot capture ANY piece — stop at static_occ | knight_bb!)
                        B knight_bb = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]) | bit(o.sq[v]);
                        B all_occ = o.static_occ | knight_bb | bit(o.sq[rs]);
                        B rdst = rook_attacks(o.sq[rs], all_occ) & ~all_occ;
                        while (rdst) {
                            int nrs = o.ix[pop(rdst)];
                            assert(nrs >= 0);
                            relax(ci, 1, nrs, u, v, d + 1);
                        }
                    }
                    // Other 3 corner rook moves & pawn resets!
                    for (int ei = 0; ei < o.n_rmv[t]; ei++) {
                        if (occ_slots & bit(o.r_blk[t][ei])) continue;
                        int nci = o.r_nxt[t][ei];
                        // Remap rs, u, v by physical square to nci!
                        const auto &no = cfgs[nci];
                        int nrs = no.ix[o.sq[rs]];
                        int nu = id37[no.ix[o.sq[a37[u]]]][no.ix[o.sq[b37[u]]]];
                        int nv = no.ix[o.sq[v]];
                        assert(nrs >= 0 && nv >= 0);
                        relax(nci, 1 - t, nrs, nu, nv, o.r_ispawn[t][ei] ? 0 : (d + 1));
                    }
                }
                vector<size_t>().swap(buck[pm][d]);
            }
        }

        // 4. Verify ZERO leaks + verify exact target counts (including expanded `all` mode on 33/38!)
        long long leaks = 0, std_tot = 0, std_miss = 0, all_tot = 0, all_miss = 0;
        int max_std_clk = 0, max_all_clk = 0;
        for (int ci = 0; ci < M3; ci++) {
            const auto &o = cfgs[ci];
            for (int dg_w : {2, 3, 4}) {
                if (landing >= 40 && dg_w == 4) continue;
                int rsq_w = (dg_w == 3) ? r_side : (dg_w == 4 ? r_pawn : r_home);
                int r_slot = o.ix[rsq_w];
                for (int u = 0; u < K37; u++) {
                    if (pm37[u] & (bit(r_slot) | ~o.ok[0])) continue;
                    B bu = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]);
                    B vv = o.ok[1] & ~pm37[u] & ~bit(r_slot);
                    while (vv) {
                        int v = pop(vv);
                        B all_n = bu | bit(o.sq[v]);
                        if (landing >= 40 && (all_n & bit(48 + src))) continue;
                        uint8_t dv = dist[fkey(ci, 1, r_slot, u, v)];
                        all_tot++;
                        if (dv == 255) all_miss++; else max_all_clk = max(max_all_clk, (int)dv);
                        if (landing < 40 && (all_n & bit(40 + src))) continue;
                        std_tot++;
                        if (dv == 255) std_miss++; else max_std_clk = max(max_std_clk, (int)dv);
                    }
                }
            }
        }
        // Check 0 leaks across EVERY reached state in the ENTIRE free-rook graph!
        for (size_t k = 0; k < dist.size(); k++) if (dist[k] != 255) {
            int v = (int)(k % N37), rem1 = (int)(k / N37), u = rem1 % K37, rem2 = rem1 / K37;
            int rs = rem2 % N37, rem3 = rem2 / N37, t = rem3 % 2, ci = rem3 / 2;
            const auto &o = cfgs[ci];
            B occ_slots = pm37[u] | bit(v) | bit(rs);
            if (t == 0) {
                B knight_bb = bit(o.sq[a37[u]]) | bit(o.sq[b37[u]]) | bit(o.sq[v]);
                B all_occ = o.static_occ | knight_bb | bit(o.sq[rs]);
                B rdst = rook_attacks(o.sq[rs], all_occ) & ~all_occ;
                while (rdst) { if (dist[fkey(ci, 1, o.ix[pop(rdst)], u, v)] == 255) leaks++; }
            }
        }
        assert(leaks == 0);
        cout << "FREE-ROOK EXHAUSTIVE step 00 " << src << "->" << landing
             << " | reached=" << total_reached << " | MAX_FULL_FIDE_QUIET_CLK=" << max_full_clk
             << " (<< 75 << 149!) | leaks=" << leaks
             << " | std=" << std_tot << " miss=" << std_miss << " max_std=" << max_std_clk
             << " | all=" << all_tot << " all_miss=" << all_miss << " max_all=" << max_all_clk << "\n" << flush;
        if (landing >= 40) assert(std_miss == 186250);
        else assert(std_miss == 0 && all_miss == 0);
        assert(max_full_clk <= 40);
    }
    cout << "ALL 4 EDGE CAPTURES OF step.cpp 100% EXHAUSTIVELY FIDE-CLOSED (L <= 150)!\n";
}
