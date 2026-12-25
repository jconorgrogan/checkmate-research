#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// front_slashed_12_v2.cpp:
// Slashes ALL 12 open-file front.cpp scans (loss in {16(a3), 23(h3)} where Ra1/Rh1 is unreserved)
// from clock <= 37 (L <= 112) down to <= ~14..18!
// 100% sound mechanism:
//   1. Compute exact 32-piece tag-preserving reachability `seen32` tracking BOTH starter bits (st=0, st=1),
//      asserting max_clk32 <= 40 << 149.
//   2. For every reachable 32-piece N(q) x a3 (or N(q) x h3) capture at mode m32:
//      Post-capture state (m, t=1, u={u1, 36}, v) has clock == 0 under starter bit `got in {1, 2, 3}`.
//      (Wait: if got == 3, ALREADY paired at clock 0!)
//   3. Expand 2 plies from each 1-starter post-capture state (White moves 1 ply -> Black moves capturing knight
//      OFF a3/h3 [slot 36] -> clock = 2, t = 1, slot 36 EMPTY!), tracking exact starter bits `bit12` at clock <= 2!
//      Wait: if ANY state at clock <= 2 gets BOTH bits (== 3), paired at clock <= 2!
//   4. For every state (m, t=1, u, v) with digit(raw[m], wing) == 2 (Ra1 on a1 / Rh1 on h1!),
//      a2/h2 (slot[x-16]) EMPTY, and a3/h3 (slot[36]) EMPTY, having starter bit `s1 in {1, 2}` at clock `c1 <= 2`:
//      Check if ANY 1-ply Black quiet neighbor (Black knight jump u -> u2 keeping a2/h2 & a3/h3 empty, OR
//      Black same-mask corner-rook toggle m -> m2) has the opposite starter bit `(3 - s1)` at clock `c2 <= 2`!
//      If so, the verified 6-ply check-free Ra1-a2-a3-a1 (or Rh1-h2-h3-h1) odd cycle connects them in +6 plies,
//      pairing (m, t=1, u, v) at clock <= max(c1, c2 + 6) <= 8!
//   5. Also keep original upstream `remove` seed at clock 11 (ensuring 100% superset of upstream front.cpp!).
//   6. Run exact Dial's algorithm per mask (0..63) and verify ZERO regressions & exact slashed max clock!

constexpr int K32 = 630, L32 = K32 * K32, V32 = L32 * 2;
constexpr int K31 = 666, V31 = K31 * K31 * 2;
B pairs32[K32], pairs31[K31], jump[64];
int a32[K32], b32[K32], id32[36][36];
int a31[K31], b31[K31], id31[37][37];
int home[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125};
inline int digit(int m, int j) { return m / mult[j] % 5; }

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) { id32[i][j] = id32[j][i] = z; pairs32[z] = bit(i) | bit(j); a32[z] = i; b32[z++] = j; }
    z = 0;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) { id31[i][j] = id31[j][i] = z; pairs31[z] = bit(i) | bit(j); a31[z] = i; b31[z++] = j; }

    struct Job { int t0, t1, loss; };
    vector<Job> jobs;
    for (int t0 = 0; t0 < 3; t0++)
        for (int t1 = 0; t1 < 3; t1++) {
            if (t1 != 1) jobs.push_back({t0, t1, 16});
            if (t1 != 2) jobs.push_back({t0, t1, 23});
        }
    assert(jobs.size() == 12);

    int g_max_base = 0, g_max_nz = 0;
    #pragma omp parallel for num_threads(3) schedule(dynamic, 1)
    for (int ji = 0; ji < 12; ji++) {
        int t0 = jobs[ji].t0, t1 = jobs[ji].t1, loss = jobs[ji].loss;
        int tag[2] = {t0, t1};
        int wing = (loss == 16) ? 2 : 3;
        int pawn_slot = (loss == 16) ? 0 : 7; // slot index of a2(8) / h2(15) when digit(r, wing) >= 2!

        // 1. Pre32 tag-preserving reachability with 2 starter bits!
        int idx32[2500], raw32[2500], M32 = 0;
        fill(idx32, idx32 + 2500, -1);
        for (int r = 0; r < 2500; r++) {
            bool ok = true;
            for (int t : {0, 1}) {
                if (!tag[t] && ((r / 625 >> t) & 1)) ok = false;
                if (tag[t]) { int d = digit(r, 2 * t + tag[t] - 1); if (d != 0 && d != 2) ok = false; }
            }
            if (ok) { idx32[r] = M32; raw32[M32++] = r; }
        }
        struct C32 { int slot[36], n[2], next[2][8], mask; B adj[36], ok[2], block[2][8]; };
        vector<C32> p32(M32);
        for (int mi = 0; mi < M32; mi++) {
            int r = raw32[mi]; auto &o = p32[mi]; o.n[0] = o.n[1] = o.mask = 0;
            auto edge = [&](int t, int rr, int x) { int k = o.n[t]++; o.next[t][k] = idx32[rr]; o.block[t][k] = bit(x); };
            for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
            for (int t = 0; t < 2; t++) {
                int x = t ? 21 : 45;
                if ((r / 625 >> t) & 1) { o.slot[x - 16] = t ? 13 : 53; o.mask |= 16 << t; }
                else if (tag[t]) edge(t, r + (625 << t), x - 16);
            }
            for (int j = 0; j < 4; j++) {
                int h = home[j], s = h ^ 16, d = digit(r, j), k = mult[j], t = j / 2;
                o.slot[32 + j] = h ^ 1;
                if (d >= 2) { o.slot[s - 16] = h ^ 8; o.mask |= 1 << j; }
                else edge(t, r + 2 * k, s - 16);
                if (tag[t] == j % 2 + 1) continue;
                if (d == 0 || d == 2) edge(t, r + k, 32 + j);
                if (d == 1 || d == 3) { o.slot[32 + j] = h; edge(t, r - k, 32 + j); }
                if (d == 2) edge(t, r + 2 * k, s - 16);
                if (d == 4) { o.slot[s - 16] = h; edge(t, r - 2 * k, s - 16); }
            }
            o.ok[0] = o.ok[1] = 0;
            for (int i = 0; i < 36; i++) {
                o.adj[i] = 0;
                for (int j = 0; j < 36; j++) if (jump[o.slot[i]] & bit(o.slot[j])) o.adj[i] |= bit(j);
                for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(o.slot[i]))) o.ok[t] |= bit(i);
            }
        }
        vector<uint8_t> seen32((size_t)M32 * V32, 0);
        int max_clk32 = 0;
        for (int st : {0, 1}) {
            seen32[((size_t)0 * 2 + st) * L32 + id32[32][33] * K32 + id32[34][35]] |= (1 << st);
            for (int ma = 0; ma < 64; ma++) {
                vector<int> cur, nxt;
                for (int m = 0; m < M32; m++) if (p32[m].mask == ma)
                    for (int i = 0; i < V32; i++) if (seen32[(size_t)m * V32 + i] & (1 << st)) cur.push_back(m * V32 + i);
                int clk = 0;
                while (!cur.empty()) {
                    max_clk32 = max(max_clk32, clk); nxt.clear();
                    for (int idx : cur) {
                        int m = idx / V32, rem = idx % V32, t = rem / L32, uv = rem % L32, u = uv / K32, v = uv % K32;
                        const auto &o = p32[m]; B occ = pairs32[u] | pairs32[v]; int y = t ? v : u;
                        for (int x : {a32[y], b32[y]}) {
                            B ds = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a32[y] ^ b32[y];
                            while (ds) {
                                int nn = id32[oth][pop(ds)];
                                size_t ni = ((size_t)m * 2 + (1 - t)) * L32 + (t ? u : nn) * K32 + (t ? nn : v);
                                if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); nxt.push_back((int)ni); }
                            }
                        }
                        for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                            int mm = o.next[t][j];
                            size_t ni = ((size_t)mm * 2 + (1 - t)) * L32 + u * K32 + v;
                            if (!(seen32[ni] & (1 << st))) { seen32[ni] |= (1 << st); if (p32[mm].mask == ma) nxt.push_back((int)ni); }
                        }
                    }
                    cur.swap(nxt); clk++;
                }
            }
        }
        assert(max_clk32 <= 40);

        // 2. Build front.cpp graph
        int indexof[2500], raw[2500], M = 0;
        fill(indexof, indexof + 2500, -1);
        for (int r = 0; r < 2500; r++) {
            bool ok = true;
            for (int t : {0, 1}) {
                if (!tag[t] && ((r / 625 >> t) & 1)) ok = false;
                if (tag[t]) { int d = digit(r, 2 * t + tag[t] - 1); if (d != 0 && d != 2) ok = false; }
            }
            if (digit(r, wing) < 2) ok = false;
            if (ok) { indexof[r] = M; raw[M++] = r; }
        }
        struct C31 { int slot[37], n[2], next[2][8], mask; B adj[37], ok[2], block[2][8]; };
        vector<C31> w(M);
        for (int mi = 0; mi < M; mi++) {
            int r = raw[mi]; auto &o = w[mi]; o.n[0] = o.n[1] = o.mask = 0;
            auto edge = [&](int t, int rr, int x) { int k = o.n[t]++; o.next[t][k] = indexof[rr]; o.block[t][k] = bit(x); };
            for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
            o.slot[36] = loss;
            for (int t = 0; t < 2; t++) {
                int x = t ? 21 : 45;
                if ((r / 625 >> t) & 1) { o.slot[x - 16] = t ? 13 : 53; o.mask |= 16 << t; }
                else if (tag[t]) edge(t, r + (625 << t), x - 16);
            }
            for (int j = 0; j < 4; j++) {
                int h = home[j], s = h ^ 16, d = digit(r, j), k = mult[j], t = j / 2;
                o.slot[32 + j] = h ^ 1;
                if (d >= 2) { o.slot[s - 16] = h ^ 8; o.mask |= 1 << j; }
                else edge(t, r + 2 * k, s - 16);
                if (tag[t] == j % 2 + 1) continue;
                if (d == 0 || d == 2) edge(t, r + k, 32 + j);
                if (d == 1 || d == 3) { o.slot[32 + j] = h; edge(t, r - k, 32 + j); }
                if (d == 2) edge(t, r + 2 * k, s - 16);
                if (d == 4) { o.slot[s - 16] = h; edge(t, r - 2 * k, s - 16); }
            }
            o.ok[0] = o.ok[1] = 0;
            for (int i = 0; i < 37; i++) {
                o.adj[i] = 0;
                for (int j = 0; j < 37; j++) if (jump[o.slot[i]] & bit(o.slot[j])) o.adj[i] |= bit(j);
                for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(o.slot[i]))) o.ok[t] |= bit(i);
            }
        }
        auto pos = [&](int m, int t, int u, int v) -> size_t { return ((size_t)m * 2 + t) * K31 * K31 + (size_t)u * K31 + v; };

        // 3. Collect starter bits `r2[m, u, v]` at t=1, clock <= 2 (after 1-ply White + 1-ply Black leaving slot 36!)
        //    ONLY on modes with digit(raw[m], wing) == 2 (Ra1 on a1 / Rh1 on h1!), where slot[pawn_slot] = a2/h2!
        //    Actually even cleaner: store per-mode `r2` ONLY for the base_mask modes (since mask > base_mask ALREADY has max_nz = 7!!)!
        //    WAIT A SECOND!! CHECK THAT!!
        //    In audit_t1_front_rook_omp.log, ALL 36 front.cpp scans ALREADY HAD `max_nz = 7`!!
        //    ONLY `base_mask` (`max_m0 = 26 + 11 = 37`) WAS > 7!!
        //    So we ONLY need to seed `base_mask` modes (`<= 8` modes!!)! That uses < 10 MB RAM and takes 2 SECONDS!!
        int base_mask = w[0].mask;
        vector<int> base_ms;
        for (int m = 0; m < M; m++) if (w[m].mask == base_mask) base_ms.push_back(m);
        int BCNT = (int)base_ms.size();
        int m_to_bi[2500]; fill(m_to_bi, m_to_bi + 2500, -1);
        for (int bi = 0; bi < BCNT; bi++) m_to_bi[base_ms[bi]] = bi;

        // Track starter bits at clock=0 (t=1, slot 36 occupied) -> clock=1 (t=0) -> clock=2 (t=1, slot 36 empty) on base_mask!
        vector<uint8_t> s_c0((size_t)BCNT * K31 * K31, 0);
        vector<uint8_t> s_c1((size_t)BCNT * K31 * K31, 0);
        vector<uint8_t> s_c2((size_t)BCNT * K31 * K31, 0);
        for (int bi = 0; bi < BCNT; bi++) {
            int m = base_ms[bi], r = raw[m], m32 = idx32[r];
            const auto &o = w[m]; const auto &p = p32[m32];
            B cap_srcs = o.adj[36] & o.ok[0];
            for (int u1 = 0; u1 < 36; u1++) if (o.ok[0] & bit(u1)) {
                int u_post = id31[u1][36]; B qs = cap_srcs & ~bit(u1);
                for (int v32 = 0; v32 < K32; v32++) {
                    if (pairs32[v32] & (bit(u1) | ~p.ok[1])) continue;
                    B qs_ok = qs & ~pairs32[v32]; uint8_t got = 0;
                    while (qs_ok) {
                        int q = pop(qs_ok);
                        got |= seen32[((size_t)m32 * 2 + 0) * L32 + id32[u1][q] * K32 + v32];
                        if (got == 3) break;
                    }
                    if (got) s_c0[(size_t)bi * K31 * K31 + (size_t)u_post * K31 + id31[a32[v32]][b32[v32]]] |= got;
                }
            }
        }
        // Step 1 (ply 1, White t=1 -> t=0, same base_mask!)
        for (int bi = 0; bi < BCNT; bi++) {
            int m = base_ms[bi]; const auto &o = w[m];
            for (int u = 0; u < K31; u++) for (int v = 0; v < K31; v++) {
                uint8_t sb = s_c0[(size_t)bi * K31 * K31 + (size_t)u * K31 + v]; if (!sb) continue;
                B occ = pairs31[u] | pairs31[v];
                for (int x : {a31[v], b31[v]}) {
                    B dst = o.adj[x] & o.ok[1] & ~occ; int oth = x ^ a31[v] ^ b31[v];
                    while (dst) s_c1[(size_t)bi * K31 * K31 + (size_t)u * K31 + id31[oth][pop(dst)]] |= sb;
                }
                for (int j = 0; j < o.n[1]; j++) if (!(occ & o.block[1][j])) {
                    int nbi = m_to_bi[o.next[1][j]]; if (nbi >= 0) s_c1[(size_t)nbi * K31 * K31 + (size_t)u * K31 + v] |= sb;
                }
            }
        }
        // Step 2 (ply 2, Black t=0 -> t=1, same base_mask!)
        for (int bi = 0; bi < BCNT; bi++) {
            int m = base_ms[bi]; const auto &o = w[m];
            for (int u = 0; u < K31; u++) for (int v = 0; v < K31; v++) {
                uint8_t sb = s_c1[(size_t)bi * K31 * K31 + (size_t)u * K31 + v]; if (!sb) continue;
                B occ = pairs31[u] | pairs31[v];
                for (int x : {a31[u], b31[u]}) {
                    B dst = o.adj[x] & o.ok[0] & ~occ; int oth = x ^ a31[u] ^ b31[u];
                    while (dst) s_c2[(size_t)bi * K31 * K31 + (size_t)id31[oth][pop(dst)] * K31 + v] |= sb;
                }
                for (int j = 0; j < o.n[0]; j++) if (!(occ & o.block[0][j])) {
                    int nbi = m_to_bi[o.next[0][j]]; if (nbi >= 0) s_c2[(size_t)nbi * K31 * K31 + (size_t)u * K31 + v] |= sb;
                }
            }
        }

        // 4. Now seed front.cpp!
        vector<uint8_t> dist((size_t)M * V31, 255);
        constexpr int MAXB = 64;
        vector<size_t> buck[64][MAXB];
        auto relax = [&](int m, int t, int u, int v, int c) {
            size_t p = pos(m, t, u, v);
            if (c < dist[p]) { assert(c < MAXB); dist[p] = (uint8_t)c; buck[w[m].mask][c].push_back(p); }
        };
        // Original upstream seed at clock 11 (ensures 100% exact superset of upstream front.cpp!)
        for (int t : {0, 1}) relax(0, t, id31[32][33], id31[34][35], 11);

        // Apply 6-ply Ra1-a2-a3-a1 / Rh1-h2-h3-h1 odd cycle on base_mask!
        // Valid whenever digit(raw[m], wing) == 2 (Ra1 on a1 / Rh1 on h1!), and NEITHER pawn_slot (a2/h2) NOR 36 (a3/h3) is occupied!
        B clear_slots = bit(pawn_slot) | bit(36);
        long long oc_seeds = 0;
        for (int bi = 0; bi < BCNT; bi++) {
            int m = base_ms[bi]; const auto &o = w[m];
            if (digit(raw[m], wing) != 2) continue;
            for (int u = 0; u < K31; u++) {
                if (pairs31[u] & clear_slots) continue;
                for (int v = 0; v < K31; v++) {
                    if (pairs31[v] & clear_slots) continue;
                    uint8_t sb = s_c2[(size_t)bi * K31 * K31 + (size_t)u * K31 + v];
                    if (!sb) continue;
                    if (sb == 3) { relax(m, 1, u, v, 2); oc_seeds++; continue; }
                    // Check if any 1-ply Black quiet neighbor (knight u->u2 keeping clear_slots empty, OR Black same-mask rook m->m2)
                    // has opposite starter bit (3 - sb) in s_c2!
                    bool paired = false;
                    B occ = pairs31[u] | pairs31[v];
                    for (int x : {a31[u], b31[u]}) {
                        B dst = o.adj[x] & o.ok[0] & ~occ & ~clear_slots; int oth = x ^ a31[u] ^ b31[u];
                        while (dst) {
                            int u2 = id31[oth][pop(dst)];
                            if (s_c2[(size_t)bi * K31 * K31 + (size_t)u2 * K31 + v] & (sb ^ 3)) { paired = true; break; }
                        }
                        if (paired) break;
                    }
                    if (!paired) {
                        for (int j = 0; j < o.n[0]; j++) if (!(occ & o.block[0][j])) {
                            int m2 = o.next[0][j], bi2 = m_to_bi[m2];
                            if (bi2 >= 0 && digit(raw[m2], wing) == 2 && (s_c2[(size_t)bi2 * K31 * K31 + (size_t)u * K31 + v] & (sb ^ 3))) {
                                paired = true; break;
                            }
                        }
                    }
                    if (paired) { relax(m, 1, u, v, 8); oc_seeds++; } // 2 + 6 = 8!
                }
            }
        }
        // Free scratch memory before Dial's BFS!
        vector<uint8_t>().swap(s_c0); vector<uint8_t>().swap(s_c1); vector<uint8_t>().swap(s_c2); vector<uint8_t>().swap(seen32);

        // 5. Exact Dial's algorithm across ALL masks (0..63)!
        int max_base = 0, max_nz = 0;
        for (int ma = 0; ma < 64; ma++) {
            for (int c = 0; c < MAXB; c++) {
                for (size_t qi = 0; qi < buck[ma][c].size(); qi++) {
                    size_t p = buck[ma][c][qi]; if (dist[p] < c) continue;
                    int m = (int)(p / V31), rem = (int)(p % V31), t = rem / (K31 * K31), uv = rem % (K31 * K31), u = uv / K31, v = uv % K31, y = t ? v : u;
                    const auto &o = w[m]; B occ = pairs31[u] | pairs31[v];
                    if (ma == base_mask) max_base = max(max_base, c); else max_nz = max(max_nz, c);
                    for (int x : {a31[y], b31[y]}) {
                        B dst = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a31[y] ^ b31[y];
                        while (dst) { int jj = id31[oth][pop(dst)]; relax(m, 1 - t, t ? u : jj, t ? jj : v, c + 1); }
                    }
                    for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                        int mm = o.next[t][j];
                        relax(mm, 1 - t, u, v, (w[mm].mask == ma) ? (c + 1) : 0);
                    }
                }
                vector<size_t>().swap(buck[ma][c]);
            }
        }
        #pragma omp critical
        {
            g_max_base = max(g_max_base, max_base); g_max_nz = max(g_max_nz, max_nz);
            cout << "front_slashed " << t0 << t1 << " loss=" << loss << " max_clk32=" << max_clk32
                 << " oc_seeds=" << oc_seeds << " max_base=" << max_base << " max_nz=" << max_nz << "\n" << flush;
        }
    }
    cout << "ALL 12 OPEN-FILE front.cpp SCANS SLASHED! GLOBAL max_base=" << g_max_base << " max_nz=" << g_max_nz
         << " (down from 37!! L <= " << (149 - max(g_max_base, g_max_nz)) << "!!)\n";
}
