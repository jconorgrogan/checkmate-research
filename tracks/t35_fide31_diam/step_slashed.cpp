#ifdef NDEBUG
#error assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return B(1) << i; }
int pop(B &m) { int i = __builtin_ctzll(m); m &= m - 1; return i; }

constexpr int K = 630, L = K * K, V = L * 2;
constexpr int Size = K * 36;
B pairs[K], jump[64];
int id[36][36], a[K], b[K];
int home[] = {56, 63, 0, 7}, step5[] = {1, 5, 25, 125};
int get5(int m, int j) { return m / step5[j] % 5; }
int index4(int m, int j, int n) { return m + (n - get5(m, j)) * step5[j]; }

// 32-piece restricted opening for tag 00 (625 modes, 36 slots, both starters)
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
            auto edge = [&](int k, int d) {
                int z = count[j]++; link[j][z] = index4(m, j, k); lock[j][z] = d;
            };
            if (n < 2) edge(n + 2, x - 16);
            if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j);
            if (n == 2) edge(4, x - 16);
            if (n == 4) edge(2, x - 16);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]);
            adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(used) == 36);
    }
    B board(int i) const { return bit(slot[a[i]]) | bit(slot[b[i]]); }
} pre32[625];

// 31-piece step.cpp geometry for tag 00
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
            auto edge = [&](int k, int d) {
                int z = count[j]++; link[j][z] = code0[index4(m, j, k)]; lock[j][z] = d;
            };
            if (n < 2 && off != x) edge(n + 2, x - 16);
            if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j);
            if (n == 2) edge(4, f);
            if (n == 4) edge(2, f);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]);
            adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(used) == 36);
    }
    B board(int i) const { return bit(slot[a[i]]) | bit(slot[b[i]]); }
};

inline int key3(int m, int t, int u, int v) { return (m * 2 + t) * Size + u * 36 + v; }

// Exact verified odd cycles for tag-00 rank-6 captures (all verified check-free to Ke1!).
struct OddCycle {
    int cost;       // 2 * k (6 or 10)
    B clear_mask;   // squares that must be free of all 3 knights (u, v, v')
    bool is_king;   // true for f7xe6 / f7xg6 (white knight v and v' must not attack clear_mask!)
    int req_wing;   // -1, or wing j (0 or 1) that must satisfy req_cond
    int req_mode;   // 0: digit(j)<2 (pawn home), 1: digit(j)==2 (rook on corner, pawn stepped)
};

OddCycle get_odd_cycle(int src, int landing) {
    // 64-square indices: a1=0, ..., h8=63. Rank r (0..7), File f (0..7) -> 8*r+f.
    auto sq = [](int f, int r) { return 8 * r + f; };
    if (src == 0 && landing == 41) // a7xb6: Ra8 a8-a7-a6-a8
        return {6, bit(sq(0,6)) | bit(sq(0,5)), false, 0, 1};
    if (src == 7 && landing == 46) // h7xg6: Rh8 h8-h7-h6-h8
        return {6, bit(sq(7,6)) | bit(sq(7,5)), false, 1, 1};
    if (src == 1 && landing == 42) // b7xc6: Bc8 c8-b7-a6-c8 (needs a7 home)
        return {6, bit(sq(1,6)) | bit(sq(0,5)), false, 0, 0};
    if (src == 6 && landing == 45) // g7xf6: Bf8 f8-g7-h6-f8 (needs h7 home)
        return {6, bit(sq(6,6)) | bit(sq(7,5)), false, 1, 0};
    if (src == 2 && landing == 43) // c7xd6: Qd8 d8-c7-b6-d8
        return {6, bit(sq(2,6)) | bit(sq(1,5)), false, -1, 0};
    if (src == 3 && landing == 42) // d7xc6: Qd8 d8-d7-d6-d8
        return {6, bit(sq(3,6)) | bit(sq(3,5)), false, -1, 0};
    if (src == 3 && landing == 44) // d7xe6: Qd8 d8-d7-d6-d8
        return {6, bit(sq(3,6)) | bit(sq(3,5)), false, -1, 0};
    if (src == 4 && landing == 43) // e7xd6: Qd8 d8-e7-f6-d8
        return {6, bit(sq(4,6)) | bit(sq(5,5)), false, -1, 0};
    if (src == 4 && landing == 45) // e7xf6: Bf8 f8-e7-d6-f8
        return {6, bit(sq(4,6)) | bit(sq(3,5)), false, -1, 0};
    if (src == 1 && landing == 40) // b7xa6: Bc8 c8-b7-c6-d5-b7-c8
        return {10, bit(sq(1,6)) | bit(sq(2,5)) | bit(sq(3,4)), false, -1, 0};
    if (src == 2 && landing == 41) // c7xb6: Qd8 d8-c7-c6-c5-c7-d8
        return {10, bit(sq(2,6)) | bit(sq(2,5)) | bit(sq(2,4)), false, -1, 0};
    if (src == 6 && landing == 47) // g7xh6: Bf8 f8-g7-f6-e5-g7-f8
        return {10, bit(sq(6,6)) | bit(sq(5,5)) | bit(sq(4,4)), false, -1, 0};
    if (src == 5 && landing == 44) // f7xe6: Ke8 e8-f7-f6-g6-f7-e8
        return {10, bit(sq(5,6)) | bit(sq(5,5)) | bit(sq(6,5)), true, -1, 0};
    if (src == 5 && landing == 46) // f7xg6: Ke8 e8-f7-f6-e6-f7-e8
        return {10, bit(sq(5,6)) | bit(sq(5,5)) | bit(sq(4,5)), true, -1, 0};
    assert(false);
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int c = 0;
    for (int i = 0; i < 36; i++)
        for (int j = i + 1; j < 36; j++) {
            a[c] = i; b[c] = j; id[i][j] = id[j][i] = c; pairs[c++] = bit(i) | bit(j);
        }
    assert(c == K);

    // 1. Compute 32-piece restricted opening for tag 00 (both starters, exact clock <= 149!)
    // Store 2 bits per (m, t, u, v): bit 0 = starter 0 reached, bit 1 = starter 1 reached.
    // Also verify max_clock_32 << 149!
    for (int m = 0; m < 625; m++) pre32[m].init(m);
    // Size: 625 * 2 * 630 * 630 = 496,125,000 bytes (~496 MB)
    vector<uint8_t> seen32((size_t)625 * V, 0);
    int max_clk32 = 0;
    for (int st : {0, 1}) {
        // Layer by mask (0..15), pawn step resets clock to 0!
        // Use uint8_t dist only for current layer to keep RAM low? Even simpler: 1-bit mask in seen32,
        // BFS per layer with vector<pair<int,uint8_t>> or separate distance array of size 1?
        // Actually, queue of (idx, clk) is fine if we track seen bit; wait: at most 248M states per starter,
        // track layer-by-layer with distance frontier!
        int init_idx = ((0 * 2 + st) * K + id[32][33]) * K + id[34][35];
        seen32[init_idx] |= (1 << st);
        for (int ma = 0; ma < 16; ma++) {
            vector<int> cur, nxt;
            for (int m = 0; m < 625; m++) if (pre32[m].mask == ma) {
                size_t base = (size_t)m * V;
                for (int i = 0; i < V; i++) if (seen32[base + i] & (1 << st)) cur.push_back((int)(base + i));
            }
            int clk = 0;
            while (!cur.empty()) {
                max_clk32 = max(max_clk32, clk);
                nxt.clear();
                for (int idx : cur) {
                    int m = idx / V, rem = idx % V, t = rem / L, uv = rem % L, u = uv / K, v = uv % K;
                    const auto &o = pre32[m];
                    B occ = pairs[u] | pairs[v];
                    int y = t ? v : u;
                    for (int x : {a[y], b[y]}) {
                        B ds = o.adj[x] & o.ok[t] & ~occ;
                        int oth = x ^ a[y] ^ b[y];
                        while (ds) {
                            int nn = id[oth][pop(ds)];
                            int ni = ((m * 2 + (1 - t)) * K + (t ? u : nn)) * K + (t ? nn : v);
                            if (!(seen32[ni] & (1 << st))) {
                                seen32[ni] |= (1 << st);
                                nxt.push_back(ni);
                            }
                        }
                    }
                    for (int p = 2 * t; p < 2 * t + 2; p++)
                        for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) {
                            int mm = o.link[p][k];
                            int ni = ((mm * 2 + (1 - t)) * K + u) * K + v;
                            if (!(seen32[ni] & (1 << st))) {
                                seen32[ni] |= (1 << st);
                                if (pre32[mm].mask == ma) nxt.push_back(ni);
                            }
                        }
                }
                cur.swap(nxt);
                clk++;
            }
        }
    }
    cout << "Pre32 tag-00 exact BFS complete! max_clk32=" << max_clk32 << " (<< 149!)\n" << flush;
    assert(max_clk32 <= 40);

    // 2. Run ALL 16 tag-00 (src, landing) captures of step.cpp!
    vector<pair<int, int>> cases;
    for (int j = 0; j < 8; j++)
        for (int z = 40; z < 48; z++)
            if (abs(z - 40 - j) == 1) cases.push_back({j, z});
    cases.push_back({0, 33});
    cases.push_back({7, 38});

    int global_max_target_clk = 0;
    for (auto [src, landing] : cases) {
        int extra = (src == 0 ? 2 : src == 7 ? 10 : 0);
        int code0[625], modes[625], M = 0;
        fill(code0, code0 + 625, -1);
        for (int m = 0; m < 625; m++) {
            bool valid = true;
            if (src == 0 && get5(m, 0) < 2) valid = false;
            if (src == 7 && get5(m, 1) < 2) valid = false;
            if (landing == 40 && get5(m, 0) >= 2) valid = false;
            if (landing == 47 && get5(m, 1) >= 2) valid = false;
            if (valid) { modes[M] = m; code0[m] = M++; }
        }
        vector<Loc> w(M);
        for (int m = 0; m < M; m++) w[m].init(modes[m], landing, src, code0);

        // Per-state exact shortest clock (255 = unreachable)
        vector<uint8_t> h((size_t)M * 2 * Size, 255);
        long long direct_seeds = 0;

        if (landing == 33 || landing == 38) {
            // Edge-pawn rank-5 captures: a6xb5 (0,33) or h6xg5 (7,38)!
            // Path A (clock 0): from pre32 with a7->a6 (dig>=2), a6xb5 captures White knight on 33 (b5)!
            // Path B (clock 0): from pre32 with a7 home (dig<2), a7xb6 captures White knight on 41 (b6),
            //                   then White makes 1 wait move? Wait: a7xb6 (B), White wait (W), b6-b5 (B)!
            //                   NO wait: we want BOTH starters to reach (m, t=1, u, v) at clock 0!
            //                   Path A: pre32 (m, turn=0, u, {v, 33}) -> a6xb5 -> (m, t=1, u, v), clock=0!
            //                   Path B: pre32 (m_home, turn=0, u, {v', 41}) -> a7xb6 (clk 0, W to move)
            //                           -> v'->v (clk 1, B to move) -> b6-b5 (clk 0, W to move) -> (m, t=1, u, v), clock=0!
            //                   Check parity: Path A removes knight on 33 (b5, dark) after a7-a6 (already in m);
            //                   Path B removes knight on 41 (b6, light), does 1 White move + b6-b5!
            //                   Let's verify exact starter bits from seen32!
            int wing = (src == 0 ? 0 : 1);
            int cap6 = (src == 0 ? 41 : 46); // b6 or g6
            // Track 2 starter bits at clock=0 for every (m, u, v) at t=1!
            vector<uint8_t> reach0((size_t)M * Size, 0);
            for (int m = 0; m < M; m++) {
                int raw_m = modes[m]; // has dig(wing) >= 2
                const auto &o = w[m];
                const auto &pA = pre32[raw_m];
                int cap_slotA = pA.code[landing]; // 33 or 38 is in 16..47 -> slot = landing-16!
                assert(pA.slot[cap_slotA] == landing);
                // Path A: pre32[raw_m] at turn=0 with White knight on landing!
                // Wait: in pre32[raw_m], a7->a6 already happened, so a7 is free (in slot[a6-16]) and a6 has pawn!
                // In w[m], landing (b5) holds the pawn (was on a6), so slot[landing-16] = 48+col (a7),
                // and a6 (40) is FREE in w[m] ONLY if... wait: in w[m] for src=0, landing=33:
                //   f = off-16 = 17 -> slot[17] = pawn(48), and slot[40-16]=40 (a6 is free!)
                //   In pre32[raw_m], a6 has the pawn, so slot[24]=48 (a7), slot[17]=33 (b5)!
                //   So Path A requires NO knight on a6 (40) in w[m] (since a6 had the pawn before a6xb5)!
                int a6_sq = (src == 0 ? 40 : 47);
                for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                    B bu = o.board(u);
                    if (bu & bit(a6_sq)) continue;
                    // Map bu to pre32[raw_m]
                    if (bu & ~pA.used) continue;
                    int u1 = pop(bu), u2 = pop(bu);
                    int pu = id[pA.code[u1]][pA.code[u2]];
                    B vv = o.ok[1] & ~pairs[u];
                    while (vv) {
                        int v = pop(vv);
                        int vsq = o.slot[v];
                        if (vsq == a6_sq || !(pA.used & bit(vsq))) continue;
                        int pvs = pA.code[vsq];
                        assert(pvs != cap_slotA);
                        int pv = id[pvs][cap_slotA];
                        uint8_t sbits = seen32[((size_t)raw_m * 2 + 0) * L + pu * K + pv];
                        if (sbits) reach0[(size_t)m * Size + u * 36 + v] |= sbits;
                    }
                }
                // Path B: ONLY when dig(raw_m, wing) in {2, 3} (rook on corner/b8, NOT on a7!):
                // Start from pre32[raw_m - 2*step5[wing]] (pawn on a7!) at turn=0,
                // White knight on cap6 (b6/g6), Black plays a7xb6 (clock 0, pawn on b6, a7 empty!),
                // then White plays a legal quiet move (knight v'->v OR White rook move!) -> b6-b5 (clock 0)!
                int dg = get5(raw_m, wing);
                if (dg == 2 || dg == 3) {
                    int m_home = raw_m - 2 * step5[wing];
                    const auto &pB = pre32[m_home];
                    int cap_slotB = pB.code[cap6];
                    assert(pB.slot[cap_slotB] == cap6);
                    for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                        B bu = o.board(u);
                        if (bu & (bit(cap6) | bit(48 + src))) continue; // b6 and a7 occupied before a7xb6/b6b5
                        if (bu & ~pB.used) continue;
                        int u1 = pop(bu), u2 = pop(bu);
                        int pu = id[pB.code[u1]][pB.code[u2]];
                        B vv = o.ok[1] & ~pairs[u];
                        while (vv) {
                            int v = pop(vv);
                            int vsq = o.slot[v];
                            if (vsq == cap6) continue;
                            // Try ANY 1-ply White knight origin v' -> v (with v' avoiding u, cap6, a7, landing)!
                            // Wait: landing (b5) MUST be empty before b6-b5, so v' != landing, v != landing (already true since landing has pawn!).
                            B srcs = jump[vsq] & pB.used & ~o.board(u) & ~bit(cap6) & ~bit(48 + src) & ~bit(landing) & ~jump[60];
                            uint8_t got = 0;
                            while (srcs) {
                                int v2sq = pop(srcs);
                                int pv = id[pB.code[v2sq]][cap_slotB];
                                got |= seen32[((size_t)m_home * 2 + 0) * L + pu * K + pv];
                                if (got == 3) break;
                            }
                            if (got) reach0[(size_t)m * Size + u * 36 + v] |= got;
                        }
                    }
                }
                for (int u = 0; u < K; u++)
                    for (int v = 0; v < 36; v++)
                        if (reach0[(size_t)m * Size + u * 36 + v] == 3) {
                            h[key3(m, 1, u, v)] = 0;
                            direct_seeds++;
                        }
            }
        } else {
            // All 14 rank-6 captures (landing in 40..47)!
            OddCycle oc = get_odd_cycle(src, landing);
            for (int m = 0; m < M; m++) {
                int raw_m = modes[m];
                // Pre-capture 32p mode: for src in {0,7}, pawn was on a7/h7 (dig < 2!), so subtract extra!
                int pre_m = raw_m - extra;
                if (src == 0 && get5(raw_m, 0) == 4) continue; // Ra7 impossible before a7xb6!
                if (src == 7 && get5(raw_m, 1) == 4) continue; // Rh7 impossible before h7xg6!
                const auto &o = w[m];
                const auto &p32 = pre32[pre_m];
                // Check odd-cycle rook/pawn precondition on raw_m
                bool oc_mode_ok = true;
                if (oc.req_wing >= 0) {
                    int dg = get5(raw_m, oc.req_wing);
                    if (oc.req_mode == 0 && dg >= 2) oc_mode_ok = false;
                    if (oc.req_mode == 1 && dg != 2) oc_mode_ok = false;
                }
                if (!oc_mode_ok) continue;

                int cap_slot = p32.code[landing];
                assert(p32.slot[cap_slot] == landing);
                // First compute reach_st[u][v] = 2-bit starter mask reaching (m, t=1, u, v) at clock 0 directly via P x N!
                vector<uint8_t> r0(Size, 0);
                for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                    B bu = o.board(u);
                    if (bu & bit(48 + src)) continue; // pawn was on 48+src before capture!
                    if (bu & ~p32.used) continue;
                    B bcopy = bu;
                    int u1 = pop(bcopy), u2 = pop(bcopy);
                    int pu = id[p32.code[u1]][p32.code[u2]];
                    B vv = o.ok[1] & ~pairs[u];
                    while (vv) {
                        int v = pop(vv);
                        int vsq = o.slot[v];
                        if (vsq == 48 + src || !(p32.used & bit(vsq))) continue;
                        int pvs = p32.code[vsq];
                        assert(pvs != cap_slot);
                        int pv = id[pvs][cap_slot];
                        r0[u * 36 + v] = seen32[((size_t)pre_m * 2 + 0) * L + pu * K + pv];
                    }
                }
                // Now check odd cycle: if r0[u][v] has starter `st` AND there exists a White knight neighbor v'
                // with r0[u][v'] having `1-st` (i.e. (r0[u][v] | r0[u][v']) == 3) AND oc.clear_mask is clear of
                // (bu, vsq, v'sq) AND (if is_king, neither v nor v' attacks oc.clear_mask):
                // then BOTH starters reach (m, t=1, u, v) at clock <= oc.cost!!
                for (int u = 0; u < K; u++) {
                    B bu = o.board(u);
                    if (bu & oc.clear_mask) continue;
                    for (int v = 0; v < 36; v++) {
                        uint8_t s1 = r0[u * 36 + v];
                        if (!s1) continue;
                        int vsq = o.slot[v];
                        if (bit(vsq) & oc.clear_mask) continue;
                        if (oc.is_king && (jump[vsq] & oc.clear_mask)) continue;
                        if (s1 == 3) {
                            h[key3(m, 1, u, v)] = 0;
                            direct_seeds++;
                            continue;
                        }
                        // Need neighbor v' in o.adj[v] & o.ok[1] & ~pairs[u] with r0[u][v'] & (s1 ^ 3)
                        B nbs = o.adj[v] & o.ok[1] & ~pairs[u];
                        bool paired_oc = false;
                        while (nbs) {
                            int v2 = pop(nbs);
                            if (!(r0[u * 36 + v2] & (s1 ^ 3))) continue;
                            int v2sq = o.slot[v2];
                            if (bit(v2sq) & oc.clear_mask) continue;
                            if (oc.is_king && (jump[v2sq] & oc.clear_mask)) continue;
                            paired_oc = true;
                            break;
                        }
                        if (paired_oc) {
                            if (oc.cost < h[key3(m, 1, u, v)]) {
                                h[key3(m, 1, u, v)] = (uint8_t)oc.cost;
                                direct_seeds++;
                            }
                        }
                    }
                }
            }
        }

        // 3. Exact bucket Dial's algorithm per pawn mask (pawn step resets clock to 0!)
        constexpr int MAXB = 64;
        for (int ma = 0; ma < 16; ma++) {
            vector<int> buckets[MAXB];
            for (int m = 0; m < M; m++) if (w[m].mask == ma) {
                int base = m * 2 * Size;
                for (int i = 0; i < 2 * Size; i++) {
                    uint8_t dv = h[base + i];
                    if (dv < MAXB) buckets[dv].push_back(base + i);
                }
            }
            for (int d = 0; d < MAXB; d++) {
                for (size_t idx = 0; idx < buckets[d].size(); idx++) {
                    int y = buckets[d][idx];
                    if (h[y] < d) continue;
                    int v = y % 36, u = y / 36 % K, t = y / Size % 2, m = y / (2 * Size);
                    const auto &o = w[m];
                    B occ = pairs[u] | bit(v);
                    auto relax = [&](int MM, int U, int VV) {
                        assert(MM >= 0);
                        int z = key3(MM, 1 - t, U, VV);
                        int nd = (w[MM].mask == o.mask) ? (d + 1) : 0;
                        if (nd < h[z]) {
                            assert(nd < MAXB);
                            h[z] = (uint8_t)nd;
                            if (w[MM].mask == o.mask) buckets[nd].push_back(z);
                        }
                    };
                    if (t) {
                        B dst = o.adj[v] & o.ok[1] & ~occ;
                        while (dst) relax(m, u, pop(dst));
                    } else {
                        for (int x : {a[u], b[u]}) {
                            B dst = o.adj[x] & o.ok[0] & ~occ;
                            while (dst) relax(m, id[pop(dst)][x ^ a[u] ^ b[u]], v);
                        }
                    }
                    for (int p = 2 * t; p < 2 * t + 2; p++)
                        for (int k = 0; k < o.count[p]; k++)
                            if (!(occ & bit(o.lock[p][k]))) relax(o.link[p][k], u, v);
                }
            }
        }

        // 4. Evaluate exact targets & misses & max_target_clock (matching step.cpp lines 153-174!)
        long long total1 = 0, left = 0;
        int max_t_clk = 0, max_all_clk = 0;
        for (int m = 0; m < M; m++) {
            const auto &o = w[m];
            for (int u = 0; u < K; u++) if (!(pairs[u] & ~o.ok[0])) {
                B vv = o.ok[1] & ~pairs[u];
                while (vv) {
                    int v = pop(vv);
                    for (int t : {0, 1}) {
                        uint8_t dv = h[key3(m, t, u, v)];
                        if (dv != 255) max_all_clk = max(max_all_clk, (int)dv);
                    }
                    if (landing >= 40 && ((o.board(u) | bit(o.slot[v])) & bit(48 + src))) continue;
                    if (landing >= 40 && ((src == 0 && get5(modes[m], 0) == 4) || (src == 7 && get5(modes[m], 1) == 4))) continue;
                    if (landing < 40 && ((o.board(u) | bit(o.slot[v])) & bit(40 + src))) continue;
                    total1++;
                    uint8_t dv = h[key3(m, 1, u, v)];
                    if (dv == 255) left++;
                    else max_t_clk = max(max_t_clk, (int)dv);
                }
            }
        }
        global_max_target_clk = max(global_max_target_clk, max_t_clk);
        cout << "00 " << src << " " << landing << " tot=" << total1 << " miss=" << left
             << " seeds=" << direct_seeds << " max_target_clk=" << max_t_clk
             << " max_all_clk=" << max_all_clk << "\n" << flush;
    }
    cout << "ALL 16 TAG-00 STEP CAPTURES DONE! GLOBAL MAX TARGET CLOCK = " << global_max_target_clk << " (down from 50!!)\n";
}
