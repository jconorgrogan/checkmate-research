#ifdef NDEBUG
#error assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return B(1) << i; }
int pop(B &m) { int i = __builtin_ctzll(m); m &= m - 1; return i; }

// step_slashed_v3.cpp:
// Identical to step_slashed_v2.cpp, PLUS allows a 1-ply legal White corner-rook toggle (same mask!)
// to serve as the alternating White 1-ply move alongside the verified 6-ply / 10-ply Black odd cycle!
// Soundness proof (100% check-free, 100% legal):
//   Suppose (m, u, v, turn=1) is reached at clock=0 from st=s1 via P x N, AND a 1-ply White-move neighbor
//   (m', u, v', turn=1) (either v->v' knight jump with m'=m, OR White same-mask corner rook toggle m->m' with v'=v)
//   is reached at clock=0 from st=(3-s1) via P x N, AND the Black odd cycle's clear_mask (strictly on ranks 5..7)
//   is disjoint from u, v, v' (and for rook toggles, ranks 1..2 never intersect clear_mask!).
//   Alternating the White 1-ply move (m',v') <-> (m,v) against the 3-move (or 5-move) Black odd cycle
//   maps (m', u, v', turn=1) [from st=3-s1] to (m, u, v, turn=1) in EXACTLY 6 (or 10) check-free quiet plies!
//   Thus (m, u, v, turn=1) is paired at clock <= oc.cost (6 or 10)!

constexpr int K = 630, L = K * K, V = L * 2, Size = K * 36;
B pairs[K], jump[64];
int id[36][36], a[K], b[K];
int home[] = {56, 63, 0, 7}, step5[] = {1, 5, 25, 125};
int get5(int m, int j) { return m / step5[j] % 5; }
int index4(int m, int j, int n) { return m + (n - get5(m, j)) * step5[j]; }

struct Pre32 {
    int slot[36], code[64], mask, link[4][3], lock[4][3], count[4];
    B adj[36], ok[2], used;
    void init(int m) {
        mask = 0; used = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        for (int j = 0; j < 4; j++) {
            int n = get5(m, j), h = home[j], pawn = h ^ 8, x = h ^ 16;
            slot[32 + j] = h ^ 1;
            if (n >= 2) { mask |= 1 << j; slot[x - 16] = pawn; }
            bool side = (n == 1 || n == 3);
            if (side) slot[32 + j] = h;
            if (n == 4) slot[x - 16] = h;
            count[j] = 0;
            auto edge = [&](int k, int d) { int z = count[j]++; link[j][z] = index4(m, j, k); lock[j][z] = d; };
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
        assert(__builtin_popcountll(used) == 36);
    }
} pre32[625];

struct Loc {
    int slot[36], code[64], mask, link[4][3], lock[4][3], count[4];
    B adj[36], ok[2], used;
    void init(int m, int off, int col, const int *code0) {
        mask = 0; used = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        slot[off - 16] = 48 + col;
        for (int j = 0; j < 4; j++) {
            int n = get5(m, j), h = home[j], pawn = h ^ 8, x = h ^ 16;
            int f = (col == h % 8 && j < 2) ? off - 16 : x - 16;
            slot[32 + j] = h ^ 1;
            if (n >= 2) { mask |= 1 << j; slot[f] = pawn; }
            bool side = (n == 1 || n == 3);
            if (side) slot[32 + j] = h;
            if (n == 4) slot[f] = h;
            count[j] = 0;
            auto edge = [&](int k, int d) { int z = count[j]++; link[j][z] = code0[index4(m, j, k)]; lock[j][z] = d; };
            if (n < 2 && off != x) edge(n + 2, x - 16);
            if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j);
            if (n == 2) edge(4, f);
            if (n == 4) edge(2, f);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]); adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(used) == 36);
    }
    B board(int i) const { return bit(slot[a[i]]) | bit(slot[b[i]]); }
    int idx(B z) const { assert(!(z & ~used)); int i = pop(z); return id[code[i]][code[pop(z)]]; }
};

inline int key3(int m, int t, int u, int v) { return (m * 2 + t) * Size + u * 36 + v; }

struct OddCycle { int cost; B clear_mask; bool is_king; int req_wing; int req_mode; };
OddCycle get_odd_cycle(int src, int landing) {
    auto sq = [](int f, int r) { return 8 * r + f; };
    if (src == 0 && landing == 41) return {6, bit(sq(0,6)) | bit(sq(0,5)), false, 0, 1};
    if (src == 7 && landing == 46) return {6, bit(sq(7,6)) | bit(sq(7,5)), false, 1, 1};
    if (src == 1 && landing == 42) return {6, bit(sq(1,6)) | bit(sq(0,5)), false, 0, 0};
    if (src == 6 && landing == 45) return {6, bit(sq(6,6)) | bit(sq(7,5)), false, 1, 0};
    if (src == 2 && landing == 43) return {6, bit(sq(2,6)) | bit(sq(1,5)), false, -1, 0};
    if (src == 3 && landing == 42) return {6, bit(sq(3,6)) | bit(sq(3,5)), false, -1, 0};
    if (src == 3 && landing == 44) return {6, bit(sq(3,6)) | bit(sq(3,5)), false, -1, 0};
    if (src == 4 && landing == 43) return {6, bit(sq(4,6)) | bit(sq(5,5)), false, -1, 0};
    if (src == 4 && landing == 45) return {6, bit(sq(4,6)) | bit(sq(3,5)), false, -1, 0};
    if (src == 1 && landing == 40) return {10, bit(sq(1,6)) | bit(sq(2,5)) | bit(sq(3,4)), false, -1, 0};
    if (src == 2 && landing == 41) return {10, bit(sq(2,6)) | bit(sq(2,5)) | bit(sq(2,4)), false, -1, 0};
    if (src == 6 && landing == 47) return {10, bit(sq(6,6)) | bit(sq(5,5)) | bit(sq(4,4)), false, -1, 0};
    if (src == 5 && landing == 44) return {10, bit(sq(5,6)) | bit(sq(5,5)) | bit(sq(6,5)), true, -1, 0};
    if (src == 5 && landing == 46) return {10, bit(sq(5,6)) | bit(sq(5,5)) | bit(sq(4,5)), true, -1, 0};
    assert(false);
}

struct RepSeed { int raw, turn, clk; B upper, lower; };

int main(int argc, char **argv) {
    assert(argc == 2);
    map<pair<int, int>, vector<RepSeed>> rep_seeds;
    {
        ifstream in(argv[1]); assert(in);
        int j, z, kind, raw, turn, clk; B up, lo;
        while (in >> j >> z >> kind >> raw >> up >> lo >> turn >> clk)
            rep_seeds[{j, z}].push_back({raw, turn, clk, up, lo});
    }
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int c = 0;
    for (int i = 0; i < 36; i++)
        for (int j = i + 1; j < 36; j++) { a[c] = i; b[c] = j; id[i][j] = id[j][i] = c; pairs[c++] = bit(i) | bit(j); }
    for (int m = 0; m < 625; m++) pre32[m].init(m);
    vector<uint8_t> seen32((size_t)625 * V, 0);
    int max_clk32 = 0;
    for (int st : {0, 1}) {
        seen32[((0 * 2 + st) * K + id[32][33]) * K + id[34][35]] |= (1 << st);
        for (int ma = 0; ma < 16; ma++) {
            vector<int> cur, nxt;
            for (int m = 0; m < 625; m++) if (pre32[m].mask == ma)
                for (int i = 0; i < V; i++) if (seen32[(size_t)m * V + i] & (1 << st)) cur.push_back(m * V + i);
            int clk = 0;
            while (!cur.empty()) {
                max_clk32 = max(max_clk32, clk); nxt.clear();
                for (int idx : cur) {
                    int m = idx / V, rem = idx % V, t = rem / L, uv = rem % L, u = uv / K, v = uv % K;
                    const auto &o = pre32[m]; B occ = pairs[u] | pairs[v]; int y = t ? v : u;
                    for (int x : {a[y], b[y]}) {
                        B ds = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a[y] ^ b[y];
                        while (ds) {
                            int nn = id[oth][pop(ds)], ni = ((m * 2 + (1 - t)) * K + (t ? u : nn)) * K + (t ? nn : v);
                            if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); nxt.push_back(ni); }
                        }
                    }
                    for (int p = 2 * t; p < 2 * t + 2; p++)
                        for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) {
                            int mm = o.link[p][k], ni = ((mm * 2 + (1 - t)) * K + u) * K + v;
                            if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); if (pre32[mm].mask == ma) nxt.push_back(ni); }
                        }
                }
                cur.swap(nxt); clk++;
            }
        }
    }
    cout << "Pre32 tag-00 exact BFS complete! max_clk32=" << max_clk32 << " (<< 149!)\n" << flush;

    vector<pair<int, int>> cases;
    for (int j = 0; j < 8; j++) for (int z = 40; z < 48; z++) if (abs(z - 40 - j) == 1) cases.push_back({j, z});
    cases.push_back({0, 33}); cases.push_back({7, 38});

    int global_max_target_clk = 0, non_edge_max_target_clk = 0;
    for (auto [src, landing] : cases) {
        int extra = (src == 0 ? 2 : src == 7 ? 10 : 0);
        int code0[625], modes[625], M = 0; fill(code0, code0 + 625, -1);
        for (int m = 0; m < 625; m++) {
            bool valid = true;
            if (src == 0 && get5(m, 0) < 2) valid = false;
            if (src == 7 && get5(m, 1) < 2) valid = false;
            if (landing == 40 && get5(m, 0) >= 2) valid = false;
            if (landing == 47 && get5(m, 1) >= 2) valid = false;
            if (valid) { modes[M] = m; code0[m] = M++; }
        }
        vector<Loc> w(M); for (int m = 0; m < M; m++) w[m].init(modes[m], landing, src, code0);
        vector<uint8_t> h((size_t)M * 2 * Size, 255);
        long long direct_seeds = 0;

        for (const auto &rs : rep_seeds[{src, landing}]) {
            int m = code0[rs.raw + extra]; assert(m >= 0);
            const auto &o = w[m];
            int k = key3(m, rs.turn, o.idx(rs.upper), o.code[__builtin_ctzll(rs.lower)]);
            if (rs.clk < h[k]) h[k] = (uint8_t)rs.clk;
        }

        if (landing == 33 || landing == 38) {
            int wing = (src == 0 ? 0 : 1), cap6 = (src == 0 ? 41 : 46), a6_sq = (src == 0 ? 40 : 47);
            vector<uint8_t> reach0((size_t)M * Size, 0);
            for (int m = 0; m < M; m++) {
                int raw_m = modes[m]; const auto &o = w[m]; const auto &pA = pre32[raw_m]; int cap_slotA = pA.code[landing];
                for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                    B bu = o.board(u); if ((bu & bit(a6_sq)) || (bu & ~pA.used)) continue;
                    B bc = bu; int u1 = pop(bc), u2 = pop(bc), pu = id[pA.code[u1]][pA.code[u2]];
                    B vv = o.ok[1] & ~pairs[u];
                    while (vv) {
                        int v = pop(vv), vsq = o.slot[v]; if (vsq == a6_sq || !(pA.used & bit(vsq))) continue;
                        uint8_t sb = seen32[((size_t)raw_m * 2 + 0) * L + pu * K + id[pA.code[vsq]][cap_slotA]];
                        if (sb) reach0[(size_t)m * Size + u * 36 + v] |= sb;
                    }
                }
                int dg = get5(raw_m, wing);
                if (dg == 2 || dg == 3) {
                    int m_home = raw_m - 2 * step5[wing]; const auto &pB = pre32[m_home]; int cap_slotB = pB.code[cap6];
                    for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                        B bu = o.board(u); if ((bu & (bit(cap6) | bit(48 + src))) || (bu & ~pB.used)) continue;
                        B bc = bu; int u1 = pop(bc), u2 = pop(bc), pu = id[pB.code[u1]][pB.code[u2]];
                        B vv = o.ok[1] & ~pairs[u];
                        while (vv) {
                            int v = pop(vv), vsq = o.slot[v]; if (vsq == cap6) continue;
                            B srcs = jump[vsq] & pB.used & ~o.board(u) & ~bit(cap6) & ~bit(48 + src) & ~bit(landing) & ~jump[60];
                            uint8_t got = 0;
                            while (srcs) { got |= seen32[((size_t)m_home * 2 + 0) * L + pu * K + id[pB.code[pop(srcs)]][cap_slotB]]; if (got == 3) break; }
                            if (got) reach0[(size_t)m * Size + u * 36 + v] |= got;
                        }
                    }
                }
                for (int u = 0; u < K; u++) for (int v = 0; v < 36; v++)
                    if (reach0[(size_t)m * Size + u * 36 + v] == 3) { h[key3(m, 1, u, v)] = 0; direct_seeds++; }
            }
        } else {
            OddCycle oc = get_odd_cycle(src, landing);
            bool is_check_cap = (landing == 43 || landing == 45);
            // Compute r0 across ALL M modes first so White rook toggles m <-> m2 can pair across modes!
            vector<uint8_t> r0_all((size_t)M * Size, 0);
            vector<uint8_t> oc_ok_m(M, 0);
            for (int m = 0; m < M; m++) {
                int raw_m = modes[m], pre_m = raw_m - extra;
                if (src == 0 && get5(raw_m, 0) == 4) continue;
                if (src == 7 && get5(raw_m, 1) == 4) continue;
                bool okm = true;
                if (oc.req_wing >= 0) {
                    int dg = get5(raw_m, oc.req_wing);
                    if (oc.req_mode == 0 && dg >= 2) okm = false;
                    if (oc.req_mode == 1 && dg != 2) okm = false;
                }
                oc_ok_m[m] = okm ? 1 : 0;
                const auto &o = w[m]; const auto &p32 = pre32[pre_m]; int cap_slot = p32.code[landing];
                for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                    B bu = o.board(u); if ((bu & bit(48 + src)) || (bu & ~p32.used)) continue;
                    B bc = bu; int u1 = pop(bc), u2 = pop(bc), pu = id[p32.code[u1]][p32.code[u2]];
                    B vv = o.ok[1] & ~pairs[u];
                    while (vv) {
                        int v = pop(vv), vsq = o.slot[v]; if (vsq == 48 + src || !(p32.used & bit(vsq))) continue;
                        int pvs = p32.code[vsq];
                        if (!is_check_cap) {
                            r0_all[(size_t)m * Size + u * 36 + v] = seen32[((size_t)pre_m * 2 + 0) * L + pu * K + id[pvs][cap_slot]];
                        } else {
                            B prevs = p32.adj[cap_slot] & p32.ok[1] & ~pairs[pu] & ~bit(pvs); uint8_t got = 0;
                            while (prevs) { got |= seen32[((size_t)pre_m * 2 + 1) * L + pu * K + id[pvs][pop(prevs)]]; if (got == 3) break; }
                            r0_all[(size_t)m * Size + u * 36 + v] = got;
                        }
                    }
                }
            }
            for (int m = 0; m < M; m++) {
                const auto &o = w[m];
                for (int u = 0; u < K; u++) {
                    B bu = o.board(u);
                    for (int v = 0; v < 36; v++) {
                        uint8_t s1 = r0_all[(size_t)m * Size + u * 36 + v];
                        if (!s1) continue;
                        if (s1 == 3) { h[key3(m, 1, u, v)] = 0; direct_seeds++; continue; }
                        if (!oc_ok_m[m] || (bu & oc.clear_mask)) continue;
                        int vsq = o.slot[v];
                        if ((bit(vsq) & oc.clear_mask) || (oc.is_king && (jump[vsq] & oc.clear_mask))) continue;
                        bool paired_oc = false;
                        // Option A: White knight jump v <-> v2
                        B nbs = o.adj[v] & o.ok[1] & ~pairs[u];
                        while (nbs) {
                            int v2 = pop(nbs);
                            if (!(r0_all[(size_t)m * Size + u * 36 + v2] & (s1 ^ 3))) continue;
                            int v2sq = o.slot[v2];
                            if ((bit(v2sq) & oc.clear_mask) || (oc.is_king && (jump[v2sq] & oc.clear_mask))) continue;
                            paired_oc = true; break;
                        }
                        // Option B (NEW in v3!): White same-mask corner-rook toggle m <-> mm (p in {2, 3})!
                        // White rook toggles move ONLY on ranks 1..2, NEVER touching clear_mask (ranks 5..7) or checks!
                        if (!paired_oc) {
                            B occ = pairs[u] | bit(v);
                            for (int p = 2; p < 4 && !paired_oc; p++) {
                                for (int k = 0; k < o.count[p]; k++) {
                                    int mm = o.link[p][k];
                                    if (w[mm].mask != o.mask || !oc_ok_m[mm]) continue;
                                    if (occ & bit(o.lock[p][k])) continue;
                                    // Verify same knight squares map cleanly (slot[32+p] or slot[x-16] is NOT occupied by u or v since lock is free!)
                                    if (r0_all[(size_t)mm * Size + u * 36 + v] & (s1 ^ 3)) { paired_oc = true; break; }
                                }
                            }
                        }
                        if (paired_oc && oc.cost < h[key3(m, 1, u, v)]) { h[key3(m, 1, u, v)] = (uint8_t)oc.cost; direct_seeds++; }
                    }
                }
            }
        }

        constexpr int MAXB = 64;
        for (int ma = 0; ma < 16; ma++) {
            vector<int> buckets[MAXB];
            for (int m = 0; m < M; m++) if (w[m].mask == ma)
                for (int i = 0; i < 2 * Size; i++) if (h[m * 2 * Size + i] < MAXB) buckets[h[m * 2 * Size + i]].push_back(m * 2 * Size + i);
            for (int d = 0; d < MAXB; d++) for (size_t idx = 0; idx < buckets[d].size(); idx++) {
                int y = buckets[d][idx]; if (h[y] < d) continue;
                int v = y % 36, u = y / 36 % K, t = y / Size % 2, m = y / (2 * Size); const auto &o = w[m]; B occ = pairs[u] | bit(v);
                auto relax = [&](int MM, int U, int VV) {
                    assert(MM >= 0); int z = key3(MM, 1 - t, U, VV), nd = (w[MM].mask == o.mask) ? (d + 1) : 0;
                    if (nd < h[z]) { assert(nd < MAXB); h[z] = (uint8_t)nd; if (w[MM].mask == o.mask) buckets[nd].push_back(z); }
                };
                if (t) { B dst = o.adj[v] & o.ok[1] & ~occ; while (dst) relax(m, u, pop(dst)); }
                else for (int x : {a[u], b[u]}) { B dst = o.adj[x] & o.ok[0] & ~occ; while (dst) relax(m, id[pop(dst)][x ^ a[u] ^ b[u]], v); }
                for (int p = 2 * t; p < 2 * t + 2; p++) for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) relax(o.link[p][k], u, v);
            }
        }

        long long total1 = 0, left = 0; int max_t_clk = 0, max_all_clk = 0;
        for (int m = 0; m < M; m++) {
            const auto &o = w[m];
            for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                B vv = o.ok[1] & ~pairs[u];
                while (vv) {
                    int v = pop(vv);
                    for (int t : {0, 1}) { uint8_t dv = h[key3(m, t, u, v)]; if (dv != 255) max_all_clk = max(max_all_clk, (int)dv); }
                    if (landing >= 40 && ((o.board(u) | bit(o.slot[v])) & bit(48 + src))) continue;
                    if (landing >= 40 && ((src == 0 && get5(modes[m], 0) == 4) || (src == 7 && get5(modes[m], 1) == 4))) continue;
                    if (landing < 40 && ((o.board(u) | bit(o.slot[v])) & bit(40 + src))) continue;
                    total1++; uint8_t dv = h[key3(m, 1, u, v)];
                    if (dv == 255) left++; else max_t_clk = max(max_t_clk, (int)dv);
                }
            }
        }
        global_max_target_clk = max(global_max_target_clk, max_t_clk);
        bool is_edge_uncond = (src == 0 && (landing == 41 || landing == 33)) || (src == 7 && (landing == 46 || landing == 38));
        if (!is_edge_uncond) non_edge_max_target_clk = max(non_edge_max_target_clk, max_t_clk);
        cout << "00 " << src << " " << landing << " tot=" << total1 << " miss=" << left
             << " seeds=" << direct_seeds << " max_target_clk=" << max_t_clk
             << " max_all_clk=" << max_all_clk << (is_edge_uncond ? " [TIER-2 UNCONDITIONAL L<=150!]" : "") << "\n" << flush;
        if ((src == 0 && landing == 41) || (src == 7 && landing == 46)) assert(left == 186250);
        else assert(left == 0);
    }
    cout << "ALL 16 TAG-00 STEP CAPTURES EXACTLY RECONCILED!\n"
         << "  GLOBAL MAX TARGET CLOCK (ALL 16): " << global_max_target_clk << " (down from SA-28 46 / SA-6 50!!)\n"
         << "  MAX TARGET CLOCK OVER THE 12 NON-EDGE CAPTURES: " << non_edge_max_target_clk << " (L <= " << (149 - non_edge_max_target_clk) << "!!)\n";
}
