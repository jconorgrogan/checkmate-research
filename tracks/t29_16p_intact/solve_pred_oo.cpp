// C++20/OpenMP Exact Pre-D Short-Castle (O-O) Double-Slider Solver!
// Closes ALL 7 pre-D O-O double-slider classes:
//   - QBs_02, QBs_12, QBs_22  (missing f1 + d1, Lower just castled O-O -> Kg1/Rf1, Upper res tu in {0,1,2})
//   - QBo_20, QBo_21, QBo_22  (J-reflected Qd1 + Bf8 + o-o -> missing f1 + d8, Lower O-O, Upper res tu in {0,1,2};
//                              for QBo_20, tu=0 so Upper king can also occupy d8!)
//   - BB_22                   (missing f1 + f8, Lower just castled O-O -> Kg1/Rf1, Upper res tu = 2; J-symmetric!)
//
// Seeds: ONLY the 12 directly chess.Board()-verified, FIDE-draw-free full games in oo_seeds.json
//        (missing f1 + second_sq, Kg1/Rf1, all 16 pawns home, Ra8/Rh8/Ra1 home, Ke8 home,
//         u={b8,g8}, v={b1,h3}, BOTH starters, BOTH turns 0 and 1, ALL Upper rights kq intact!).
// Every graph edge is an exact legal 1-ply quiet chess move preserving Upper's reserved right and king safety.
//
// Targets: ALL geometric positions right after Lower plays O-O before D:
//   cs=0 (Kg1, Rf1), turn=0 (Upper to move), e1 & h1 empty, u does not attack {e1,f1,g1}, v does not attack uking.
// Independent inclusion-exclusion count cross-checked per (class, mask, rook, uk)!

#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U64 = uint64_t;
static inline U64 bit(int s) { return U64(1) << s; }
static inline int pop_lsb(U64 &x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }

static constexpr int N = 38;
static constexpr int K = N * (N - 1) / 2; // 703
static constexpr int W = 11;              // 11 * 64 = 704 >= 703

static int PA[K], PB[K], PID[N][N];
static U64 PM[K], JUMP[64];

struct Row {
    U64 z[W] = {};
    inline void set(int x) { z[x >> 6] |= bit(x & 63); }
    inline bool has(int x) const { return (z[x >> 6] & bit(x & 63)) != 0; }
    inline void add(const Row &o) { for (int i = 0; i < W; i++) z[i] |= o.z[i]; }
    inline void cut(const Row &o) { for (int i = 0; i < W; i++) z[i] &= ~o.z[i]; }
    inline void keep(const Row &o) { for (int i = 0; i < W; i++) z[i] &= o.z[i]; }
    inline bool eq(const Row &o) const { return memcmp(z, o.z, sizeof(z)) == 0; }
    inline int popcnt() const { int c = 0; for (int i = 0; i < W; i++) c += __builtin_popcountll(z[i]); return c; }
};
static Row TOUCH[N];

static void init_tables() {
    for (int i = 0; i < 64; i++) {
        U64 m = 0;
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) m |= bit(j);
        JUMP[i] = m;
    }
    int n = 0;
    for (int i = 0; i < N; i++) {
        for (int j = i + 1; j < N; j++) {
            PA[n] = i; PB[n] = j;
            PM[n] = bit(i) | bit(j);
            TOUCH[i].set(n); TOUCH[j].set(n);
            PID[i][j] = PID[j][i] = n++;
        }
    }
    assert(n == K);
}

// 6 pre-D pawns: 0=a7(48), 1=h7(55), 2=f7(53), 3=a2(8), 4=h2(15), 5=f2(13)
static const int PHOME[6] = {48, 55, 53, 8, 15, 13};
static const int PSTEP[6] = {40, 47, 45, 16, 23, 21};
// 3 non-castled rooks: 0=a8(56), 1=h8(63), 2=a1(0)
static const int RHOME[3] = {56, 63, 0};
static const int RHORIZ[3] = {57, 62, 1};
static const int RPAWN_IDX[3] = {0, 1, 3}; // a7, h7, a2
static const int RPOW[3] = {1, 3, 9};

// 5 Lower castled (K, R) states on {e1(4), f1(5), g1(6), h1(7)}:
//   0: (Kg1=6, Rf1=5)  -- target state!
//   1: (Kh1=7, Rf1=5)  -- Kg1 <-> Kh1
//   2: (Kh1=7, Re1=4)  -- Rf1 <-> Re1
//   3: (Kh1=7, Rg1=6)  -- Re1 <-> Rg1 and Rf1 <-> Rg1
//   4: (Kg1=6, Re1=4)  -- Rf1 <-> Re1 while Kg1
static const int CK_SQ[5] = {6, 7, 7, 7, 6};
static const int CR_SQ[5] = {5, 5, 4, 6, 4};

struct ClassSpec {
    string name;
    int second_sq; // 3(d1), 59(d8), 61(f8)
    int tu;        // 0, 1, 2
};

struct Frame {
    int r, cs, uk; // r in 0..26, cs in 0..4, uk in 0..1 (0=e8, 1=d8)
    U64 occ;       // 26 non-knight pieces
    int lking, uking;
    int sq[N];
    int ix[64];
    U64 adj[N];
    U64 safe[2]; // safe[0]: Upper knight doesn't check lking; safe[1]: Lower knight doesn't check uking
    Row full[2], live[K];
    Row good[2][K]; // good[turn][u] = set of v paired with (turn, u, v)
    struct MoveEdge { int dst; int side; int moved_from; int moved_to; int is_king; };
    vector<MoveEdge> edges; // within same pawn mask m!
};

static inline int rdig(int r, int w) { return (r / RPOW[w]) % 3; }
static inline int rsq(int w, int d) {
    if (d == 0) return RHOME[w];
    if (d == 1) return RHORIZ[w];
    return PHOME[RPAWN_IDX[w]];
}

// Independent inclusion-exclusion count of target (u, v) pairs for a given target frame
static long long indep_target_count(const Frame &f) {
    // Target: cs==0 (Kg1, Rf1), e1(4) & h1(7) empty, u safe vs e1,f1,g1, v safe vs uking
    U64 open = ~f.occ & ~(bit(4) | bit(7));
    U64 a_bb = open & ~(JUMP[4] | JUMP[5] | JUMP[6]);
    U64 b_bb = open & ~JUMP[f.uking];
    int a = __builtin_popcountll(a_bb);
    int b = __builtin_popcountll(b_bb);
    int h = __builtin_popcountll(a_bb & b_bb);
    auto C = [](int n, int k) -> long long {
        if (k < 0 || k > n) return 0;
        if (k == 0) return 1;
        if (k == 1) return n;
        return 1LL * n * (n - 1) / 2;
    };
    long long tot = 0;
    for (int j = 0; j <= 2; j++) tot += C(h, j) * C(a - h, 2 - j) * C(b - j, 2);
    return tot;
}

static void solve_class(const ClassSpec &cspec, const string &miss_out_path) {
    int allowed_mask = (cspec.tu != 0) ? 63 : (63 ^ bit(2)); // f7 (bit 2) only if tu != 0
    bool allow_uk_d8 = (cspec.second_sq == 59 && cspec.tu == 0);
    int max_uk = allow_uk_d8 ? 2 : 1;

    // Build layer frames for each mask m in 0..63 (filtered by allowed_mask)
    // Process in increasing popcount(m) order so we can free previous layers when done!
    vector<int> masks_by_pop[7];
    for (int m = 0; m < 64; m++) {
        if (m & ~allowed_mask) continue;
        masks_by_pop[__builtin_popcount(m)].push_back(m);
    }

    auto build_layer = [&](int m, vector<Frame> &F, array<int, 27 * 5 * 2> &fidx) {
        fidx.fill(-1);
        U64 base_occ = 0x00FF00000000FF00ULL; // all 16 pawns home
        for (int p = 0; p < 6; p++) {
            if (m & bit(p)) { base_occ ^= bit(PHOME[p]) | bit(PSTEP[p]); }
        }
        // Stationary non-knight, non-king, non-rook pieces:
        // Bc1(2), Qd1(3), Bc8(58), Qd8(59), Bf8(61) minus second_sq (Bf1=5 already removed!)
        U64 sliders = bit(2) | bit(3) | bit(58) | bit(59) | bit(61);
        assert(sliders & bit(cspec.second_sq));
        sliders ^= bit(cspec.second_sq);
        base_occ |= sliders;

        for (int uk = 0; uk < max_uk; uk++)
        for (int cs = 0; cs < 5; cs++)
        for (int r = 0; r < 27; r++) {
            bool valid = true;
            U64 rocc = 0;
            for (int w = 0; w < 3; w++) {
                int d = rdig(r, w);
                bool frozen = (w == 0 && cspec.tu == 1) || (w == 1 && cspec.tu == 2);
                bool pstep = (m & bit(RPAWN_IDX[w])) != 0;
                if (frozen && d != 0) { valid = false; break; }
                if (d == 2 && !pstep) { valid = false; break; }
                rocc |= bit(rsq(w, d));
            }
            if (!valid) continue;
            U64 occ = base_occ | rocc | bit(CK_SQ[cs]) | bit(CR_SQ[cs]) | bit(uk ? 59 : 60);
            assert(__builtin_popcountll(occ) == 26);

            int id = (int)F.size();
            fidx[(uk * 5 + cs) * 27 + r] = id;
            F.emplace_back();
            Frame &f = F.back();
            f.r = r; f.cs = cs; f.uk = uk;
            f.occ = occ;
            f.lking = CK_SQ[cs];
            f.uking = uk ? 59 : 60;
            fill(f.ix, f.ix + 64, -1);
            int cnt = 0;
            for (int s = 0; s < 64; s++) {
                if (!(occ & bit(s))) { f.ix[s] = cnt; f.sq[cnt] = s; cnt++; }
            }
            assert(cnt == N);
            f.safe[0] = f.safe[1] = 0;
            for (int i = 0; i < N; i++) {
                int s = f.sq[i];
                f.adj[i] = 0;
                for (int j = 0; j < N; j++) if (JUMP[s] & bit(f.sq[j])) f.adj[i] |= bit(j);
                if (!(JUMP[s] & bit(f.lking))) f.safe[0] |= bit(i);
                if (!(JUMP[s] & bit(f.uking))) f.safe[1] |= bit(i);
            }
            for (int u = 0; u < K; u++) {
                if (!(PM[u] & ~f.safe[0])) f.full[0].set(u);
                if (!(PM[u] & ~f.safe[1])) f.full[1].set(u);
            }
            for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                f.live[u] = f.full[1];
                f.live[u].cut(TOUCH[PA[u]]);
                f.live[u].cut(TOUCH[PB[u]]);
            }
        }

        // Build within-mask 1-ply legal move edges between frames!
        for (int i = 0; i < (int)F.size(); i++) {
            Frame &f = F[i];
            auto add_e = [&](int n_uk, int n_cs, int n_r, int side, int mfrom, int mto, int isk) {
                int di = fidx[(n_uk * 5 + n_cs) * 27 + n_r];
                if (di >= 0) f.edges.push_back({di, side, mfrom, mto, isk});
            };
            // 1) Unreserved wing rook moves (side 0 for w=0,1; side 1 for w=2)
            for (int w = 0; w < 3; w++) {
                int d = rdig(f.r, w);
                int side = (w < 2) ? 0 : 1;
                for (int nd = 0; nd < 3; nd++) {
                    if (nd == d || (d != 0 && nd != 0)) continue; // must step through home corner
                    int nr = f.r + (nd - d) * RPOW[w];
                    add_e(f.uk, f.cs, nr, side, rsq(w, d), rsq(w, nd), 0);
                }
            }
            // 2) Lower castled (K, R) moves (side = 1):
            //   0(g1,f1) <-> 1(h1,f1): K g1<->h1
            //   1(h1,f1) <-> 2(h1,e1): R f1<->e1
            //   2(h1,e1) <-> 3(h1,g1): R e1<->g1 (Note: f1 is empty in both 2 and 3, so unobstructed!)
            //   1(h1,f1) <-> 3(h1,g1): R f1<->g1
            //   0(g1,f1) <-> 4(g1,e1): R f1<->e1
            //   4(g1,e1) <-> 2(h1,e1): K g1<->h1
            if (f.cs == 0) {
                add_e(f.uk, 1, f.r, 1, 6, 7, 1);
                add_e(f.uk, 4, f.r, 1, 5, 4, 0);
            } else if (f.cs == 1) {
                add_e(f.uk, 0, f.r, 1, 7, 6, 1);
                add_e(f.uk, 2, f.r, 1, 5, 4, 0);
                add_e(f.uk, 3, f.r, 1, 5, 6, 0);
            } else if (f.cs == 2) {
                add_e(f.uk, 1, f.r, 1, 4, 5, 0);
                add_e(f.uk, 3, f.r, 1, 4, 6, 0); // f1 empty, checked below!
                add_e(f.uk, 4, f.r, 1, 7, 6, 1);
            } else if (f.cs == 3) {
                add_e(f.uk, 1, f.r, 1, 6, 5, 0);
                add_e(f.uk, 2, f.r, 1, 6, 4, 0); // f1 empty, checked below!
            } else if (f.cs == 4) {
                add_e(f.uk, 0, f.r, 1, 4, 5, 0);
                add_e(f.uk, 2, f.r, 1, 6, 7, 1);
            }
            // 3) Upper king switch e8 <-> d8 (if allow_uk_d8, side = 0)
            if (allow_uk_d8) {
                add_e(1 - f.uk, f.cs, f.r, 0, f.uk ? 59 : 60, f.uk ? 60 : 59, 1);
            }
        }
    };

    // We store active layers only for current popcount and next popcount!
    map<int, vector<Frame>> layer_F;
    map<int, array<int, 27 * 5 * 2>> layer_idx;

    // Initialize mask 0 and inject ONLY the verified oo_seeds.json seed (both turns 0 & 1)!
    {
        vector<Frame> F0;
        array<int, 27 * 5 * 2> idx0;
        build_layer(0, F0, idx0);
        int fi0 = idx0[0]; // uk=0 (e8), cs=0 (Kg1,Rf1), r=0 (a8,h8,a1 home)
        assert(fi0 >= 0);
        Frame &f0 = F0[fi0];
        // Verified seed knights: u={b8(57), g8(62)}, v={b1(1), h3(23)}
        int u0 = PID[f0.ix[57]][f0.ix[62]];
        int v0 = PID[f0.ix[1]][f0.ix[23]];
        assert(f0.ix[57] >= 0 && f0.ix[62] >= 0 && f0.ix[1] >= 0 && f0.ix[23] >= 0);
        assert(f0.live[u0].has(v0));
        f0.good[0][u0].set(v0);
        f0.good[1][u0].set(v0);
        layer_F[0] = std::move(F0);
        layer_idx[0] = idx0;
    }

    long long grand_targets = 0, grand_miss = 0;
    vector<string> miss_lines;

    for (int pc = 0; pc <= 6; pc++) {
        // Pre-allocate next popcount layers
        if (pc < 6) {
            for (int nm : masks_by_pop[pc + 1]) {
                vector<Frame> Fn;
                array<int, 27 * 5 * 2> idxn;
                build_layer(nm, Fn, idxn);
                layer_F[nm] = std::move(Fn);
                layer_idx[nm] = idxn;
            }
        }

        // Propagate each mask m at popcount pc to fixed point!
        for (int m : masks_by_pop[pc]) {
            auto &F = layer_F[m];
            auto &fidx = layer_idx[m];
            int NF = (int)F.size();

            // Fixed-point propagation within mask m!
            bool changed = true;
            while (changed) {
                changed = false;
                for (int turn : {0, 1}) {
                    // Moves by `turn` go from good[turn] -> good[1 - turn]
                    for (int fi = 0; fi < NF; fi++) {
                        Frame &f = F[fi];
                        // 1) Knight jumps within frame fi
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            const Row &src_row = f.good[turn][u];
                            bool any = false;
                            for (int w = 0; w < W; w++) if (src_row.z[w]) { any = true; break; }
                            if (!any) continue;

                            if (turn == 0) {
                                // Upper knight jumps: u -> nu, keeping v disjoint from nu
                                for (int x : {PA[u], PB[u]}) {
                                    int y = PA[u] ^ PB[u] ^ x;
                                    U64 dest = f.adj[x] & ~PM[u] & f.safe[0];
                                    while (dest) {
                                        int d = pop_lsb(dest);
                                        int nu = PID[y][d];
                                        Row &dst_row = f.good[1][nu];
                                        Row add_r = src_row;
                                        add_r.cut(TOUCH[d]);
                                        add_r.keep(f.live[nu]);
                                        Row before = dst_row;
                                        dst_row.add(add_r);
                                        if (!dst_row.eq(before)) changed = true;
                                    }
                                }
                            } else {
                                // Lower knight jumps: v -> nv (for each set v in src_row)
                                Row &dst_row = f.good[0][u];
                                if (dst_row.eq(f.live[u])) continue;
                                Row next_r = dst_row;
                                for (int w = 0; w < W; w++) {
                                    U64 bits = src_row.z[w];
                                    while (bits) {
                                        int v = (w << 6) + pop_lsb(bits);
                                        for (int x : {PA[v], PB[v]}) {
                                            int y = PA[v] ^ PB[v] ^ x;
                                            U64 dest = f.adj[x] & ~PM[v] & ~PM[u] & f.safe[1];
                                            while (dest) {
                                                next_r.set(PID[y][pop_lsb(dest)]);
                                            }
                                        }
                                    }
                                }
                                next_r.keep(f.live[u]);
                                if (!next_r.eq(dst_row)) { dst_row = next_r; changed = true; }
                            }
                        }

                        // 2) Frame edges (rook, castle K/R, uk) for `side == turn`
                        for (const auto &e : f.edges) {
                            if (e.side != turn) continue;
                            Frame &df = F[e.dst];
                            // Square e.moved_to must be empty in f (no knight on it);
                            // for Re1<->Rg1 (2<->3), f1(5) MUST ALSO be empty in f!
                            U64 must_clear_f = bit(f.ix[e.moved_to]);
                            if ((f.cs == 2 && df.cs == 3) || (f.cs == 3 && df.cs == 2)) {
                                assert(f.ix[5] >= 0);
                                must_clear_f |= bit(f.ix[5]);
                            }
                            // Notice: mapping slot_in_f -> slot_in_df:
                            // Every square s != moved_to in f.sq[] is STILL empty in df!
                            // Specifically, e.moved_from becomes empty in df (not occupied by any knight in f!),
                            // and e.moved_to becomes occupied in df (must be empty of knights in f!).
                            int map_slot[N];
                            for (int s = 0; s < N; s++) {
                                map_slot[s] = df.ix[f.sq[s]]; // -1 ONLY for s == f.ix[e.moved_to]
                            }
                            for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                                if (PM[u] & must_clear_f) continue;
                                const Row &src_row = f.good[turn][u];
                                bool any = false;
                                for (int w = 0; w < W; w++) if (src_row.z[w]) { any = true; break; }
                                if (!any) continue;
                                int nu = PID[map_slot[PA[u]]][map_slot[PB[u]]];
                                // Check king safety in destination frame df!
                                // (If Lower king moved, u might now check df.lking; if Upper king moved, v might now check df.uking!)
                                if (!df.full[0].has(nu)) continue;
                                Row &dst_row = df.good[1 - turn][nu];
                                if (dst_row.eq(df.live[nu])) continue;
                                Row next_r = dst_row;
                                // Filter out v touching must_clear_f!
                                Row valid_v = src_row;
                                U64 mc = must_clear_f;
                                while (mc) valid_v.cut(TOUCH[pop_lsb(mc)]);
                                for (int w = 0; w < W; w++) {
                                    U64 bits = valid_v.z[w];
                                    while (bits) {
                                        int v = (w << 6) + pop_lsb(bits);
                                        int nv = PID[map_slot[PA[v]]][map_slot[PB[v]]];
                                        if (df.live[nu].has(nv)) next_r.set(nv);
                                    }
                                }
                                if (!next_r.eq(dst_row)) { dst_row = next_r; changed = true; }
                            }
                        }
                    }
                }
            }

            // Push pawn-step transitions from m -> m | bit(p) (pc + 1)!
            if (pc < 6) {
                for (int p = 0; p < 6; p++) {
                    if (!(allowed_mask & bit(p)) || (m & bit(p))) continue;
                    int nm = m | bit(p);
                    int pside = (p >= 3) ? 1 : 0; // 0=Upper(a7,h7,f7), 1=Lower(a2,h2,f2)
                    int dst_sq = PSTEP[p];
                    auto &nF = layer_F[nm];
                    auto &nidx = layer_idx[nm];
                    for (int fi = 0; fi < NF; fi++) {
                        const Frame &f = F[fi];
                        int nfi = nidx[(f.uk * 5 + f.cs) * 27 + f.r];
                        assert(nfi >= 0);
                        Frame &df = nF[nfi];
                        int dslot = f.ix[dst_sq];
                        assert(dslot >= 0);
                        int map_slot[N];
                        for (int s = 0; s < N; s++) map_slot[s] = df.ix[f.sq[s]];
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            if (PM[u] & bit(dslot)) continue;
                            const Row &src_row = f.good[pside][u];
                            bool any = false;
                            for (int w = 0; w < W; w++) if (src_row.z[w]) { any = true; break; }
                            if (!any) continue;
                            int nu = PID[map_slot[PA[u]]][map_slot[PB[u]]];
                            assert(df.full[0].has(nu));
                            Row &dst_row = df.good[1 - pside][nu];
                            Row valid_v = src_row;
                            valid_v.cut(TOUCH[dslot]);
                            for (int w = 0; w < W; w++) {
                                U64 bits = valid_v.z[w];
                                while (bits) {
                                    int v = (w << 6) + pop_lsb(bits);
                                    int nv = PID[map_slot[PA[v]]][map_slot[PB[v]]];
                                    assert(df.live[nu].has(nv));
                                    dst_row.set(nv);
                                }
                            }
                        }
                    }
                }
            }

            // Count targets and misses in mask m (cs == 0, turn == 0, e1 & h1 empty, u safe vs e1,f1,g1)!
            for (int fi = 0; fi < NF; fi++) {
                const Frame &f = F[fi];
                if (f.cs != 0) continue;
                int s_e1 = f.ix[4], s_h1 = f.ix[7];
                assert(s_e1 >= 0 && s_h1 >= 0);
                U64 ban = bit(s_e1) | bit(s_h1);
                U64 castle_safe_u = 0;
                for (int i = 0; i < N; i++) {
                    if (!(JUMP[f.sq[i]] & (bit(4) | bit(5) | bit(6)))) castle_safe_u |= bit(i);
                }
                long long frame_tot = 0, frame_miss = 0;
                for (int u = 0; u < K; u++) {
                    if ((PM[u] & ban) || (PM[u] & ~castle_safe_u)) continue;
                    Row req = f.live[u];
                    req.cut(TOUCH[s_e1]);
                    req.cut(TOUCH[s_h1]);
                    frame_tot += req.popcnt();
                    req.cut(f.good[0][u]); // turn == 0 (Upper to move right after Lower O-O!)
                    int mc = req.popcnt();
                    if (mc > 0) {
                        frame_miss += mc;
                        for (int w = 0; w < W; w++) {
                            U64 bits = req.z[w];
                            while (bits) {
                                int v = (w << 6) + pop_lsb(bits);
                                if (miss_lines.size() < 50000) {
                                    U64 ubb = bit(f.sq[PA[u]]) | bit(f.sq[PB[u]]);
                                    U64 vbb = bit(f.sq[PA[v]]) | bit(f.sq[PB[v]]);
                                    miss_lines.push_back(cspec.name + " " + to_string(m) + " " + to_string(f.r) + " " +
                                                         to_string(f.uk) + " " + to_string(ubb) + " " + to_string(vbb));
                                }
                            }
                        }
                    }
                }
                long long chk = indep_target_count(f);
                assert(frame_tot == chk);
                grand_targets += frame_tot;
                grand_miss += frame_miss;
            }

            // Free finished layer m!
            layer_F.erase(m);
            layer_idx.erase(m);
        }
    }

    if (!miss_lines.empty()) {
        ofstream fout(miss_out_path);
        for (const auto &s : miss_lines) fout << s << "\n";
    }
    #pragma omp critical
    {
        cout << "CLASS " << setw(6) << cspec.name
             << " | targets=" << setw(13) << grand_targets
             << " | MISS=" << grand_miss << endl;
    }
}

int main() {
    init_tables();
    vector<ClassSpec> classes = {
        {"QBs_02", 3,  0},
        {"QBs_12", 3,  1},
        {"QBs_22", 3,  2},
        {"QBo_20", 59, 0},
        {"QBo_21", 59, 1},
        {"QBo_22", 59, 2},
        {"BB_22",  61, 2},
    };
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < (int)classes.size(); i++) {
        string out = "/Users/computer/checkmate-work/tracks/t29_16p_intact/oo_miss_" + classes[i].name + ".txt";
        solve_class(classes[i], out);
    }
    return 0;
}
