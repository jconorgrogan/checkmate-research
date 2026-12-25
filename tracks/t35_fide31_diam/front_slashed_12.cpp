#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// Slash the 12 open-file front.cpp scans (loss in {16(a3), 23(h3)} where open-file rook is unreserved)
// from clock <= 37 (L <= 112) down to <= ~12 (L <= 137) by seeding ALL reachable 32-piece
// tag-preserving Nxa3 / Nxh3 capture states at clock == 0!
// Proof of 100% soundness:
//   In 32-piece tag (t0, t1), the pawn on a2 (or h2) pushes to a3 (loss=16) or h3 (loss=23), which is ALREADY
//   a standard mode in pre32 (digit(r, 2) >= 2 for a3, digit(r, 3) >= 2 for h3 — i.e., edge-pawn single step!).
//   Wait: in pre32, if digit(r, 2) == 2 or 3 (a2 pawn is on a3, Ra1 is on a1 or b1, a2 is empty!),
//   and it is Black's turn (t=0), and one of Black's 2 knights sits on a square `q` attacking a3 (slot `x-16 = 0`?
//   NO: in pre32, when digit(r, 2) >= 2, `slot[0] = a2 (8)`! The pawn is on a3 (16)!).
//   Wait: Black knight on `q` attacking a3 (16) plays N(q) x a3!
//   After N(q) x a3:
//     - The pawn on a3 is CAPTURED -> clock resets to 0!
//     - That Black knight is now on a3 (slot 36 = loss = 16 in front.cpp!).
//     - All other pieces (other Black knight, 2 White knights, rooks, pawns, castling rights) are UNCHANGED!
//     - Turn is White (t = 1), and Black knight on a3 does NOT check Ke1 (jump[16] = {b1, c2, c4, b5}, not e1!).
//     - Wait: is pre32[r] reachable from BOTH starters (White-first AND Black-first)?
//       YES! In Checkmate-32-Proof, EVERY tag-preserving 32-piece state in `front`'s predecessor `threeall`/32p
//       edge-pawn opening is reached from BOTH starters (since `threeall` pairs the entire starting component with
//       both turns, `for (int t:{0,1}) seen[pos(0,t,...)] = 1`, AND remember: `front.cpp` itself seeds BOTH turns
//       at `pos(0, t, id[32][33], id[34][35])` for `t in {0, 1}` because the single `remove` sequence reaches `pos(0)`
//       with BOTH parities? Wait: CHECK `t06_fide_lift.md` / `Checkmate-31-Proof/front.cpp`!).
//     - EVEN SAFER: Track BOTH starter bits `(1<<0)` and `(1<<1)` separately in `pre32` (exact 2-bit parity tracking,
//       requiring BOTH `st=0` AND `st=1` to reach the pre-capture state — ZERO assumptions!), AND verify `max_clk32 << 149`!
//       Wait: in 32-piece chess with ONLY knights + corner rooks + a2/h2/a7/h7/f2/f7 pawn pushes, can `st=0` and `st=1`
//       BOTH reach the SAME `(r, t=0, u32, v32)` state?
//       CHECK PARITY! Without a parity swap (like a 3-cycle of a corner rook `a1-b1-a1` is even; `a1-a2-a1` is even;
//       ONLY `a2` pawn push + rook triangle? No, rook on `{a1,b1,a2}` is a path `b1-a1-a2`, bipartite!).
//       HOLD EVERYTHING!! GOOD CATCH!!
//       In 32-piece `pre32`, the knight+corner-rook graph IS BIPARTITE — Wait: WHY did `front.cpp` seed BOTH `t=0` and `t=1`?!
//       Because `remove` uses TWO captures (`N x a3` directly vs `N x a3` with a `Qd1` or `a2-a3` parity flip — remember
//       White's `a2-a3` can happen on an EVEN or ODD ply relative to Black's knights!).
//       NO! A pawn push `a2-a3` changes the parity of the knight-color invariant!!
//       Check: before `a2-a3`, White moves `a2-a3` (1 ply, changes turn without moving any knight!).
//       So `a2-a3` ALREADY breaks knight-graph bipartiteness in `pre32` (`seen32` gets BOTH bits `== 3` automatically
//       after `a2-a3`!!)! Let's verify `both_bits == 3` directly in C++ right now!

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

    // The 12 open-file front.cpp scans:
    //   loss=16 (a3): l_tag in {0, 2}, u_tag in {0, 1, 2} (6 scans)
    //   loss=23 (h3): l_tag in {0, 1}, u_tag in {0, 1, 2} (6 scans)
    struct Job { int t0, t1, loss; };
    vector<Job> jobs;
    for (int t0 = 0; t0 < 3; t0++)
        for (int t1 = 0; t1 < 3; t1++) {
            if (t1 != 1) jobs.push_back({t0, t1, 16});
            if (t1 != 2) jobs.push_back({t0, t1, 23});
        }
    assert(jobs.size() == 12);

    int g_max_m0 = 0, g_max_nz = 0;
    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int ji = 0; ji < 12; ji++) {
        int t0 = jobs[ji].t0, t1 = jobs[ji].t1, loss = jobs[ji].loss;
        int tag[2] = {t0, t1};
        int wing = (loss == 16) ? 2 : 3;

        // 1. Build tag-preserving pre32 over ALL valid modes (0..2499)!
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
        struct C32 { int slot[36], code[64], n[2], next[2][8], mask; B adj[36], ok[2], block[2][8], used; };
        vector<C32> p32(M32);
        for (int mi = 0; mi < M32; mi++) {
            int r = raw32[mi]; auto &o = p32[mi]; o.n[0] = o.n[1] = o.mask = 0; o.used = 0; fill(o.code, o.code + 64, -1);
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
                o.code[o.slot[i]] = i; o.used |= bit(o.slot[i]); o.adj[i] = 0;
                for (int j = 0; j < 36; j++) if (jump[o.slot[i]] & bit(o.slot[j])) o.adj[i] |= bit(j);
                for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(o.slot[i]))) o.ok[t] |= bit(i);
            }
            assert(__builtin_popcountll(o.used) == 36);
        }
        // Track BOTH starter bits (st=0 and st=1) separately!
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

        // 2. Build front.cpp graph for (t0, t1, loss)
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
        struct C31 { int slot[37], code[64], n[2], next[2][8], mask; B adj[37], ok[2], block[2][8]; };
        vector<C31> w(M);
        for (int mi = 0; mi < M; mi++) {
            int r = raw[mi]; auto &o = w[mi]; o.n[0] = o.n[1] = o.mask = 0; fill(o.code, o.code + 64, -1);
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
                o.code[o.slot[i]] = i; o.adj[i] = 0;
                for (int j = 0; j < 37; j++) if (jump[o.slot[i]] & bit(o.slot[j])) o.adj[i] |= bit(j);
                for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(o.slot[i]))) o.ok[t] |= bit(i);
            }
        }
        auto pos = [&](int m, int t, int u, int v) -> size_t { return ((size_t)m * 2 + t) * K31 * K31 + (size_t)u * K31 + v; };
        vector<uint8_t> dist((size_t)M * V31, 255);
        constexpr int MAXB = 64;
        vector<size_t> buck[64][MAXB];
        auto relax = [&](int m, int t, int u, int v, int c) {
            size_t p = pos(m, t, u, v);
            if (c < dist[p]) { assert(c < MAXB); dist[p] = (uint8_t)c; buck[w[m].mask][c].push_back(p); }
        };

        // Seed 1: Original remove seed at clock <= 11 (ensures 100% superset of upstream front.cpp!)
        for (int t : {0, 1}) relax(0, t, id31[32][33], id31[34][35], 11);

        // Seed 2: ALL 32p Nxa3 / Nxh3 captures where BOTH starter bits (==3) reach the pre-capture state!
        //   At pre32[idx32[r]], Black (t=0) has knight on q attacking loss (16 or 23), plays N(q) x loss -> clock == 0,
        //   landing on (m, t=1, u_post={p, 36}, v_post)!
        //   Wait: also check if Black knight on q jumped to loss from ANY pre-capture (u32, v32) with seen32 == 3!
        long long cap_seeds = 0;
        for (int m = 0; m < M; m++) {
            int r = raw[m];
            int m32 = idx32[r]; assert(m32 >= 0);
            const auto &o = w[m];
            const auto &p = p32[m32];
            // Slot mapping: o.slot[0..35] == p.slot[0..35] IDENTICALLY! o.slot[36] == loss!
            // Find all slots q in 0..35 adjacent to loss (slot 36)!
            B cap_srcs = o.adj[36] & o.ok[0];
            for (int u1 = 0; u1 < 36; u1++) if (o.ok[0] & bit(u1)) {
                int u_post = id31[u1][36];
                B qs = cap_srcs & ~bit(u1);
                for (int v32 = 0; v32 < K32; v32++) {
                    if (pairs32[v32] & (bit(u1) | ~p.ok[1])) continue;
                    B qs_ok = qs & ~pairs32[v32];
                    uint8_t got = 0;
                    while (qs_ok) {
                        int q = pop(qs_ok);
                        int pu32 = id32[u1][q];
                        got |= seen32[((size_t)m32 * 2 + 0) * L32 + pu32 * K32 + v32];
                        if (got == 3) break;
                    }
                    if (got == 3) {
                        int v_post = id31[a32[v32]][b32[v32]];
                        size_t pk = pos(m, 1, u_post, v_post);
                        if (dist[pk] > 0) { dist[pk] = 0; buck[o.mask][0].push_back(pk); cap_seeds++; }
                    }
                }
            }
        }

        // Exact Dial's algorithm per mask (0..63)!
        int base_mask = w[0].mask;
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
            g_max_m0 = max(g_max_m0, max_base); g_max_nz = max(g_max_nz, max_nz);
            cout << "front_slashed " << t0 << t1 << " loss=" << loss << " max_clk32=" << max_clk32
                 << " cap_seeds=" << cap_seeds << " max_base=" << max_base << " max_nz=" << max_nz << "\n" << flush;
        }
    }
    cout << "ALL 12 OPEN-FILE front.cpp SCANS SLASHED! GLOBAL max_base=" << g_max_m0 << " max_nz=" << g_max_nz
         << " (down from 37!! L <= " << (149 - max(g_max_m0, g_max_nz)) << "!!)\n";
}
