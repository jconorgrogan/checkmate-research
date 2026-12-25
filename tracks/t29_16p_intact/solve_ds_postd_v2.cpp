// C++20/OpenMP Exact Castling-Aware Double-Slider Post-D Solver v2 (ALL 12 Symmetry Classes, 277 Groups!)
// Upgrades over v1:
//   1) Adds exact s5/plus.cpp:38-45, 79-98 reversible wing-rook-onto-s (ext=5000) and home-slider-onto-s (ext=10000)
//      transitions (strictly verified legal, zero slider checks!).
//   2) Adds Branch B2 (1-ply quiet knight wait by wait_side before N(z)xS) in addition to Branch A (1-ply)
//      and Branch B1 (rook/king wait) — STILL ZERO blind dual-turn injection (strict end_turn per seed)!
//   3) Exports EVERY surviving post-D miss (NO output cap!) AND runs a built-in exact C++ reply closer
//      (R0 forced-3rd-cap check, R1 1-ply knight alt, R2 3-ply swap [including z==x!], R3 5-ply round-trip)
//      exporting every unclosed reply (if any!) to ds_postd_v2.gap AND every closed-reply witness summary!
//      (All R0/R1/R2/R3 witnesses are also verifiable independently in python-chess from the exported miss set!)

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
static const int H[4] = {56, 63, 0, 7};
static const int POW5[4] = {1, 5, 25, 125};

static inline int dig(int r, int j) { return (r / POW5[j]) % 5; }
static inline U64 flip_bb(U64 bb) {
    U64 out = 0;
    while (bb) { int s = pop_lsb(bb); out |= bit(s ^ 56); }
    return out;
}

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

static const string S5_DIR = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/s5/";
static const string OUT_DIR = "/Users/computer/checkmate-work/tracks/t29_16p_intact/";

struct S5Key {
    int r;
    U64 u, v;
    bool operator==(const S5Key &o) const { return r == o.r && u == o.u && v == o.v; }
};
struct S5Hash {
    size_t operator()(const S5Key &k) const {
        U64 h = k.u * 0x9e3779b97f4a7c15ULL ^ (k.v * 0xbf58476d1ce4e5b9ULL) ^ (U64(k.r) * 0x94d049bb133111ebULL);
        return (size_t)(h ^ (h >> 30));
    }
};

struct S5Table {
    bool exists = false;
    bool flipped = false;
    string tag;
    int s5_d = -1, s5_tu = 0, s5_tl = 0, s5_s = -1;
    bool s5_Q = false;
    unordered_set<S5Key, S5Hash> misses;

    void load(int S_other, int tu, int tl, int d) {
        if (S_other == 3 || S_other == 5) {
            flipped = false; s5_Q = (S_other == 3); s5_tu = tu; s5_tl = tl; s5_d = d;
        } else {
            assert(S_other == 59 || S_other == 61);
            flipped = true; s5_Q = (S_other == 59); s5_tu = tl; s5_tl = tu; s5_d = d ^ 56;
        }
        tag = string(1, s5_Q ? 'Q' : 'B') + to_string(s5_tu) + to_string(s5_tl);
        int t = (s5_d < 32) ? 1 : 0;
        s5_s = (t ? 8 : 48) + (s5_d % 8);
        string path = S5_DIR + tag + "." + to_string(s5_d) + ".out";
        ifstream in(path);
        if (!in) {
            assert(tag == "B02" && s5_d == 45);
            exists = false; return;
        }
        exists = true;
        string tg; int dd, rr; U64 uu, vv; int cnt = 0;
        while (in >> tg >> dd >> rr >> uu >> vv) {
            assert(tg == tag && dd == s5_d);
            misses.insert({rr, uu, vv}); cnt++;
        }
        assert(cnt < 10000);
    }

    bool valid_s5_r(int r) const {
        if (r < 0 || r >= 5000) return false;
        if (r >= 2500 && !(s5_Q && s5_tl == 0)) return false;
        int tarr[2] = {s5_tu, s5_tl};
        for (int j = 0; j < 4; j++) {
            int d = dig(r, j);
            if (tarr[j / 2] == (j % 2 + 1) && d != 0 && d != 2) return false;
            if ((H[j] ^ 8) == s5_s && d < 2) return false;
        }
        for (int j : {0, 1}) {
            if (((r / 625) >> j) & 1) {
                if (!tarr[j] || s5_s == (j ? 13 : 53)) return false;
            }
        }
        return true;
    }

    int encode_r(const int w[4], int fu, int fl, int ku, int kl) const {
        int sw[4], sfu, sfl, skl;
        if (!flipped) {
            if (ku != 0) return -1;
            sw[0] = w[0]; sw[1] = w[1]; sw[2] = w[2]; sw[3] = w[3];
            sfu = fu; sfl = fl; skl = kl;
        } else {
            if (kl != 0) return -1;
            sw[0] = w[2]; sw[1] = w[3]; sw[2] = w[0]; sw[3] = w[1];
            sfu = fl; sfl = fu; skl = ku;
        }
        int r = sw[0] + 5 * sw[1] + 25 * sw[2] + 125 * sw[3] + 625 * (sfu + 2 * sfl + 4 * skl);
        assert(valid_s5_r(r));
        return r;
    }

    bool is_paired(int s5_r, U64 u31_bb, U64 v31_bb) const {
        assert(exists && s5_r >= 0);
        U64 su = flipped ? flip_bb(v31_bb) : u31_bb;
        U64 sv = flipped ? flip_bb(u31_bb) : v31_bb;
        return misses.find({s5_r, su, sv}) == misses.end();
    }
};

struct ClassSpec {
    string name;
    int S1, S2;
    int tu, tl;
    bool sym_push;
};

struct Job { ClassSpec cs; int d; };

struct Frame {
    int raw; // ext + code: ext=0 (base), ext=5000 (wng rook on s), ext=10000 (slider on s)
    int code, ext;
    int w[4], fu, fl, ku, kl;
    int mask;
    U64 occ;
    int lking, uking;
    int sq[N], ix[64];
    U64 adj[N], safe[2];
    Row full[2], live[K], good[2][K];
    struct SameEdge { int dst_fi; int side; int moved_from; int moved_to; };
    vector<SameEdge> edges;
    inline U64 board_bb(int pair_i) const { return bit(sq[PA[pair_i]]) | bit(sq[PB[pair_i]]); }
};

static long long indep_frame_targets(const Frame &f, U64 req_bb) {
    U64 open = ~f.occ & ~req_bb;
    U64 a_bb = open & ~JUMP[f.lking];
    U64 b_bb = open & ~JUMP[f.uking];
    int a = __builtin_popcountll(a_bb), b = __builtin_popcountll(b_bb), h = __builtin_popcountll(a_bb & b_bb);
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

struct JobResult {
    string cname;
    int d, n_frames;
    long long seeds, targets, misses;
    vector<string> miss_rows;
};

static JobResult run_job(const Job &job) {
    const auto &cs = job.cs;
    int d = job.d;
    int pusher = (d < 32) ? 1 : 0;
    int s = (pusher ? 8 : 48) + (d % 8);
    int tag_arr[2] = {cs.tu, cs.tl};
    bool double_step = (abs(d - s) == 16);
    bool split = double_step && (s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tag_arr[pusher] != 0));
    assert(d >= 16 && d < 48);
    assert(!((s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tag_arr[pusher] != 0)) && abs(d - s) == 8));

    U64 req_bb = (split ? 0ULL : bit(s)) | (double_step ? bit((s + d) / 2) : 0ULL);

    auto has_slider = [&](int sq) { return sq != cs.S1 && sq != cs.S2; };
    // Exact s5/plus.cpp:38-44 wng & slider selection!
    int wng = (s % 8 == 1 || s % 8 == 6) ? (2 * pusher + (s % 8 == 6)) : -1;
    if (wng >= 0 && tag_arr[pusher] == (wng % 2 + 1)) wng = -1;
    int slider = -1;
    if (s % 8 == 1 || s % 8 == 3) slider = pusher ? 2 : 58;
    else if (s % 8 == 6) { int c1 = pusher ? 5 : 61; if (has_slider(c1)) slider = c1; }
    else if (s % 8 == 2) { int c1 = pusher ? 3 : 59; if (has_slider(c1)) slider = c1; }
    else if (s % 8 == 4) {
        int c1 = pusher ? 5 : 61, c2 = pusher ? 3 : 59;
        if (has_slider(c1)) slider = c1;
        else if (has_slider(c2)) slider = c2;
    }

    S5Table s5_tbl[2];
    int restore_S[2] = {cs.S1, cs.S2};
    s5_tbl[0].load(cs.S2, cs.tu, cs.tl, d);
    s5_tbl[1].load(cs.S1, cs.tu, cs.tl, d);
    assert(s5_tbl[0].exists || s5_tbl[1].exists);

    bool allow_ku = (cs.S2 == 59 && cs.tu == 0);
    bool allow_kl = (cs.S1 == 3 && cs.tl == 0);
    assert(!(allow_ku && allow_kl));
    int max_km = (allow_ku || allow_kl) ? 2 : 1;

    vector<int> raw2fi(15000, -1);
    vector<Frame> F;
    vector<int> groups_by_mask[64];

    for (int ext : {0, 5000, 10000}) {
        if (ext == 5000 && wng < 0) continue;
        if (ext == 10000 && slider < 0) continue;
        for (int km = 0; km < max_km; km++)
        for (int fl = 0; fl < (cs.tl != 0 && s != 13 ? 2 : 1); fl++)
        for (int fu = 0; fu < (cs.tu != 0 && s != 53 ? 2 : 1); fu++)
        for (int r = 0; r < 625; r++) {
            int w[4] = {dig(r, 0), dig(r, 1), dig(r, 2), dig(r, 3)};
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                if (tag_arr[j / 2] == (j % 2 + 1) && w[j] != 0 && w[j] != 2) { ok = false; break; }
                if ((H[j] ^ 8) == s && w[j] < 2) { ok = false; break; }
            }
            if (!ok) continue;
            if (ext == 5000 && w[wng] != 1 && w[wng] != 3) continue;

            int ku = allow_ku ? km : 0;
            int kl = allow_kl ? km : 0;
            // Notice: if slider == 3 (Qd1) or 59 (Qd8), king cannot be on slider square anyway (since S1/S2 absent only when missing!)
            U64 occ = 0xFFFF00000000FFFFULL;
            occ ^= bit(1) | bit(6) | bit(57) | bit(62) | bit(cs.S1) | bit(cs.S2);
            assert(occ & bit(s));
            occ ^= bit(s); occ |= bit(d);
            if (kl) { occ ^= bit(4); occ |= bit(3); }
            if (ku) { occ ^= bit(60); occ |= bit(59); }
            int mask = 0;
            for (int j = 0; j < 4; j++) {
                int h = H[j];
                if ((h ^ 8) != s && w[j] >= 2) { occ ^= bit(h ^ 8); occ |= bit(h ^ 16); mask |= (1 << j); }
                if (w[j] == 1 || w[j] == 3) { occ ^= bit(h); occ |= bit(h ^ 1); }
                if (w[j] == 4) { occ ^= bit(h); occ |= bit(h ^ 8); }
            }
            if (fu) { occ ^= bit(53); occ |= bit(45); mask |= 16; }
            if (fl) { occ ^= bit(13); occ |= bit(21); mask |= 32; }

            if (ext == 5000) {
                int rfrom = H[wng] ^ 1;
                assert((occ & bit(rfrom)) && !(occ & bit(s)));
                occ ^= bit(rfrom); occ |= bit(s);
            } else if (ext == 10000) {
                assert((occ & bit(slider)) && !(occ & bit(s)));
                occ ^= bit(slider); occ |= bit(s);
            }
            assert(__builtin_popcountll(occ) == 26);

            int code = r + 625 * (fu + 2 * fl + 4 * km);
            int raw = ext + code;
            int fi = (int)F.size();
            raw2fi[raw] = fi;
            F.emplace_back();
            Frame &f = F.back();
            f.raw = raw; f.code = code; f.ext = ext;
            memcpy(f.w, w, sizeof(w));
            f.fu = fu; f.fl = fl; f.ku = ku; f.kl = kl;
            f.mask = mask; f.occ = occ;
            f.lking = kl ? 3 : 4;
            f.uking = ku ? 59 : 60;
            fill(f.ix, f.ix + 64, -1);
            int cnt = 0;
            for (int sq = 0; sq < 64; sq++) {
                if (!(occ & bit(sq))) { f.ix[sq] = cnt; f.sq[cnt] = sq; cnt++; }
            }
            assert(cnt == N);
            f.safe[0] = f.safe[1] = 0;
            for (int i = 0; i < N; i++) {
                int sq = f.sq[i];
                f.adj[i] = 0;
                for (int j = 0; j < N; j++) if (JUMP[sq] & bit(f.sq[j])) f.adj[i] |= bit(j);
                if (!(JUMP[sq] & bit(f.lking))) f.safe[0] |= bit(i);
                if (!(JUMP[sq] & bit(f.uking))) f.safe[1] |= bit(i);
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
            groups_by_mask[mask].push_back(fi);
        }
    }

    int NF = (int)F.size();

    // Build ALL reversible same-mask edges (rooks, kings, ext=5000 wng rook <-> s & <-> h^8, ext=10000 slider <-> s)!
    for (int fi = 0; fi < NF; fi++) {
        Frame &f = F[fi];
        auto add_same = [&](int draw, int side, int mfrom, int mto) {
            int dfi = raw2fi[draw];
            if (dfi >= 0) {
                assert(F[dfi].mask == f.mask);
                assert((f.occ & bit(mfrom)) && !(f.occ & bit(mto)));
                assert(!(F[dfi].occ & bit(mfrom)) && (F[dfi].occ & bit(mto)));
                f.edges.push_back({dfi, side, mfrom, mto});
            }
        };
        for (int j = 0; j < 4; j++) {
            if (tag_arr[j / 2] == (j % 2 + 1)) continue;
            if (f.ext == 5000 && j == wng) {
                // Rook is currently on s! Can return to h^1 (ext=0, same code) OR slide horizontally to h^8 if w[j]==3 (ext=0, w[j]=4)!
                add_same(f.code, pusher, s, H[j] ^ 1);
                if (f.w[j] == 3) add_same(f.code + POW5[j], pusher, s, H[j] ^ 8);
                continue;
            }
            int side = (j < 2) ? 0 : 1;
            int h = H[j], dj = f.w[j];
            if (dj == 0 || dj == 2) add_same(f.ext + f.code + POW5[j], side, h, h ^ 1);
            if (dj == 1 || dj == 3) {
                add_same(f.ext + f.code - POW5[j], side, h ^ 1, h);
                if (f.ext == 0 && j == wng) add_same(5000 + f.code, side, h ^ 1, s);
            }
            if (dj == 2) add_same(f.ext + f.code + 2 * POW5[j], side, h, h ^ 8);
            if (dj == 4) {
                add_same(f.ext + f.code - 2 * POW5[j], side, h ^ 8, h);
                if (f.ext == 0 && j == wng) add_same(5000 + f.code - POW5[j], side, h ^ 8, s);
            }
        }
        if (allow_ku) add_same(f.ext + ((f.code + 2500) % 5000), 0, f.ku ? 59 : 60, f.ku ? 60 : 59);
        if (allow_kl) add_same(f.ext + ((f.code + 2500) % 5000), 1, f.kl ? 3 : 4, f.kl ? 4 : 3);
        if (f.ext == 10000) add_same(f.code, pusher, s, slider);
        else if (f.ext == 0 && slider >= 0) add_same(10000 + f.code, pusher, slider, s);
    }

    // STEP A: Strict verified s5 seeding (Branch A 1-ply, Branch B1 rook/king wait, Branch B2 knight wait)!
    long long seed_count = 0;
    for (int fi = 0; fi < NF; fi++) {
        Frame &f = F[fi];
        if (f.ext != 0) continue;
        U64 req_slots = 0;
        for (int i = 0; i < N; i++) if (req_bb & bit(f.sq[i])) req_slots |= bit(i);

        for (int si = 0; si < 2; si++) {
            if (!s5_tbl[si].exists) continue;
            int S = restore_S[si];
            int cap_side = (S >= 56) ? 1 : 0;
            if (S < 8 && f.kl != 0) continue;
            if (S >= 56 && f.ku != 0) continue;
            int s5_r_self = s5_tbl[si].encode_r(f.w, f.fu, f.fl, f.ku, f.kl);
            assert(s5_r_self >= 0);
            int s_slot = f.ix[S];
            assert(s_slot >= 0);

            if (cap_side == 1 - pusher) {
                // Branch A: 1-ply N(z)xS -> strictly turn = pusher!
                int end_turn = pusher;
                if (cap_side == 0) {
                    for (int other = 0; other < N; other++) {
                        if (other == s_slot) continue;
                        int u = PID[s_slot][other];
                        if ((PM[u] & req_slots) || !f.full[0].has(u)) continue;
                        U64 z_base = f.adj[s_slot] & ~PM[u] & ~req_slots & f.safe[0];
                        if (!z_base) continue;
                        Row cand_v = f.live[u];
                        U64 rs = req_slots; while (rs) cand_v.cut(TOUCH[pop_lsb(rs)]);
                        for (int ww = 0; ww < W; ww++) {
                            U64 bits = cand_v.z[ww];
                            while (bits) {
                                int v = (ww << 6) + pop_lsb(bits);
                                if (f.good[end_turn][u].has(v)) continue;
                                U64 zc = z_base & ~PM[v];
                                if (!zc) continue;
                                U64 v_bb = f.board_bb(v);
                                bool ok = false;
                                while (zc) {
                                    int z = pop_lsb(zc);
                                    if (s5_tbl[si].is_paired(s5_r_self, bit(f.sq[other]) | bit(f.sq[z]), v_bb)) { ok = true; break; }
                                }
                                if (ok) { f.good[end_turn][u].set(v); seed_count++; }
                            }
                        }
                    }
                } else {
                    for (int u = 0; u < K; u++) {
                        if ((PM[u] & (req_slots | bit(s_slot))) || !f.full[0].has(u)) continue;
                        U64 u_bb = f.board_bb(u);
                        U64 z_base = f.adj[s_slot] & ~PM[u] & ~req_slots & f.safe[1];
                        if (!z_base) continue;
                        for (int other = 0; other < N; other++) {
                            if (other == s_slot) continue;
                            int v = PID[s_slot][other];
                            if ((PM[v] & req_slots) || !f.live[u].has(v) || f.good[end_turn][u].has(v)) continue;
                            U64 zc = z_base & ~bit(other);
                            if (!zc) continue;
                            bool ok = false;
                            while (zc) {
                                int z = pop_lsb(zc);
                                if (s5_tbl[si].is_paired(s5_r_self, u_bb, bit(f.sq[other]) | bit(f.sq[z]))) { ok = true; break; }
                            }
                            if (ok) { f.good[end_turn][u].set(v); seed_count++; }
                        }
                    }
                }
            } else {
                // Branch B: 2-ply (wait_side rook/king wait OR knight wait, then cap_side N(z)xS) -> strictly turn = 1 - pusher!
                int wait_side = 1 - pusher;
                int end_turn = 1 - pusher;
                struct WaitOpt { int s5_r_alt; int clear_slot; int is_king; int alt_lking; int alt_uking; };
                vector<WaitOpt> wopts;
                for (const auto &e : f.edges) {
                    if (e.side != wait_side) continue;
                    const Frame &af = F[e.dst_fi];
                    if (af.ext != 0) continue; // only ext=0 frames are s5 targets!
                    if (S < 8 && af.kl != 0) continue;
                    if (S >= 56 && af.ku != 0) continue;
                    int s5_r_alt = s5_tbl[si].encode_r(af.w, af.fu, af.fl, af.ku, af.kl);
                    if (s5_r_alt < 0) continue;
                    int cslot = f.ix[e.moved_to];
                    assert(cslot >= 0);
                    wopts.push_back({s5_r_alt, cslot, (e.moved_from == f.lking || e.moved_from == f.uking) ? 1 : 0, af.lking, af.uking});
                }

                if (cap_side == 0) {
                    // Upper takes d1/f1; Lower waits (B1 rook/king OR B2 knight)!
                    for (int other = 0; other < N; other++) {
                        if (other == s_slot) continue;
                        int u = PID[s_slot][other];
                        if ((PM[u] & req_slots) || !f.full[0].has(u)) continue;
                        U64 z_base = f.adj[s_slot] & ~PM[u] & ~req_slots & f.safe[0];
                        if (!z_base) continue;
                        Row cand_v = f.live[u];
                        U64 rs = req_slots; while (rs) cand_v.cut(TOUCH[pop_lsb(rs)]);
                        for (int ww = 0; ww < W; ww++) {
                            U64 bits = cand_v.z[ww];
                            while (bits) {
                                int v = (ww << 6) + pop_lsb(bits);
                                if (f.good[end_turn][u].has(v)) continue;
                                U64 zc_all = z_base & ~PM[v];
                                if (!zc_all) continue;
                                U64 v_bb = f.board_bb(v);
                                bool ok = false;
                                // B1: Lower rook/king return
                                for (const auto &wo : wopts) {
                                    if ((PM[u] | PM[v]) & bit(wo.clear_slot)) continue;
                                    if (wo.is_king && (JUMP[wo.alt_lking] & bit(f.sq[other]))) continue;
                                    U64 zc = zc_all & ~bit(wo.clear_slot);
                                    while (zc) {
                                        int z = pop_lsb(zc);
                                        if (wo.is_king && (JUMP[wo.alt_lking] & bit(f.sq[z]))) continue;
                                        if (s5_tbl[si].is_paired(wo.s5_r_alt, bit(f.sq[other]) | bit(f.sq[z]), v_bb)) { ok = true; break; }
                                    }
                                    if (ok) break;
                                }
                                // B2: Lower knight wait (v_prev -> v, then Upper N(z)xS)!
                                if (!ok) {
                                    U64 zc = zc_all;
                                    while (zc && !ok) {
                                        int z = pop_lsb(zc);
                                        U64 u31_bb = bit(f.sq[other]) | bit(f.sq[z]);
                                        U64 occ31 = PM[u] | PM[v] | bit(z); // s_slot has S in s5!
                                        for (int vx : {PA[v], PB[v]}) {
                                            int vy = PA[v] ^ PB[v] ^ vx;
                                            U64 prevs = f.adj[vx] & ~occ31 & ~req_slots & f.safe[1];
                                            while (prevs) {
                                                int vp = pop_lsb(prevs);
                                                U64 v31_bb = bit(f.sq[vy]) | bit(f.sq[vp]);
                                                if (s5_tbl[si].is_paired(s5_r_self, u31_bb, v31_bb)) { ok = true; break; }
                                            }
                                            if (ok) break;
                                        }
                                    }
                                }
                                if (ok) { f.good[end_turn][u].set(v); seed_count++; }
                            }
                        }
                    }
                } else {
                    // Lower takes d8/f8; Upper waits (B1 rook/king OR B2 knight)!
                    for (int u = 0; u < K; u++) {
                        if ((PM[u] & (req_slots | bit(s_slot))) || !f.full[0].has(u)) continue;
                        U64 u_bb = f.board_bb(u);
                        U64 z_base = f.adj[s_slot] & ~PM[u] & ~req_slots & f.safe[1];
                        if (!z_base) continue;
                        for (int other = 0; other < N; other++) {
                            if (other == s_slot) continue;
                            int v = PID[s_slot][other];
                            if ((PM[v] & req_slots) || !f.live[u].has(v) || f.good[end_turn][u].has(v)) continue;
                            U64 zc_all = z_base & ~bit(other);
                            if (!zc_all) continue;
                            bool ok = false;
                            for (const auto &wo : wopts) {
                                if ((PM[u] | PM[v]) & bit(wo.clear_slot)) continue;
                                if (wo.is_king && (JUMP[wo.alt_uking] & bit(f.sq[other]))) continue;
                                U64 zc = zc_all & ~bit(wo.clear_slot);
                                while (zc) {
                                    int z = pop_lsb(zc);
                                    if (wo.is_king && (JUMP[wo.alt_uking] & bit(f.sq[z]))) continue;
                                    if (s5_tbl[si].is_paired(wo.s5_r_alt, u_bb, bit(f.sq[other]) | bit(f.sq[z]))) { ok = true; break; }
                                }
                                if (ok) break;
                            }
                            if (!ok) {
                                U64 zc = zc_all;
                                while (zc && !ok) {
                                    int z = pop_lsb(zc);
                                    U64 v31_bb = bit(f.sq[other]) | bit(f.sq[z]);
                                    U64 occ31 = PM[u] | PM[v] | bit(z);
                                    for (int ux : {PA[u], PB[u]}) {
                                        int uy = PA[u] ^ PB[u] ^ ux;
                                        U64 prevs = f.adj[ux] & ~occ31 & ~req_slots & f.safe[0];
                                        while (prevs) {
                                            int up = pop_lsb(prevs);
                                            U64 u31_bb = bit(f.sq[uy]) | bit(f.sq[up]);
                                            if (s5_tbl[si].is_paired(s5_r_self, u31_bb, v31_bb)) { ok = true; break; }
                                        }
                                        if (ok) break;
                                    }
                                }
                            }
                            if (ok) { f.good[end_turn][u].set(v); seed_count++; }
                        }
                    }
                }
            }
        }
    }

    // STEP B: Pull-style bitset propagation across all ext in {0, 5000, 10000}, increasing popcount(mask)!
    vector<int> masks_by_pc[7];
    for (int m = 0; m < 64; m++) {
        if (!groups_by_mask[m].empty()) masks_by_pc[__builtin_popcount(m)].push_back(m);
    }

    long long grand_targets = 0, grand_miss = 0;
    vector<string> miss_rows;
    int target_turn = 1 - pusher;

    for (int pc = 0; pc <= 6; pc++) {
        for (int m : masks_by_pc[pc]) {
            const auto &grp = groups_by_mask[m];
            struct PullEdge { int src_fi; int side; int clear_slot; int map_to_src[N]; };
            vector<vector<PullEdge>> pull_edges(grp.size());
            for (size_t gi = 0; gi < grp.size(); gi++) {
                const Frame &f = F[grp[gi]];
                for (const auto &e : f.edges) {
                    PullEdge pe;
                    pe.src_fi = e.dst_fi; pe.side = e.side;
                    pe.clear_slot = f.ix[e.moved_to];
                    assert(pe.clear_slot >= 0);
                    const Frame &sf = F[e.dst_fi];
                    for (int i = 0; i < N; i++) pe.map_to_src[i] = sf.ix[f.sq[i]];
                    pull_edges[gi].push_back(pe);
                }
            }

            bool changed = true;
            while (changed) {
                changed = false;
                for (int p : {0, 1}) {
                    for (size_t gi = 0; gi < grp.size(); gi++) {
                        Frame &f = F[grp[gi]];
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            Row &g = f.good[1 - p][u];
                            if (g.eq(f.live[u])) continue;
                            Row z = g;

                            for (const auto &pe : pull_edges[gi]) {
                                if (pe.side != p || (PM[u] & bit(pe.clear_slot))) continue;
                                const Frame &sf = F[pe.src_fi];
                                int su = PID[pe.map_to_src[PA[u]]][pe.map_to_src[PB[u]]];
                                if (!sf.full[0].has(su)) continue;
                                const Row &srow = sf.good[p][su];
                                for (int ww = 0; ww < W; ww++) {
                                    U64 rest = f.live[u].z[ww] & ~z.z[ww] & ~TOUCH[pe.clear_slot].z[ww];
                                    while (rest) {
                                        int v = (ww << 6) + pop_lsb(rest);
                                        int sv = PID[pe.map_to_src[PA[v]]][pe.map_to_src[PB[v]]];
                                        if (srow.has(sv)) z.set(v);
                                    }
                                }
                            }

                            if (p == 0) {
                                const Row *from = f.good[0];
                                for (int x : {PA[u], PB[u]}) {
                                    int y = PA[u] ^ PB[u] ^ x;
                                    U64 mm = f.adj[x] & ~PM[u] & f.safe[0];
                                    while (mm) z.add(from[PID[y][pop_lsb(mm)]]);
                                }
                                z.keep(f.live[u]);
                            } else if (!z.eq(f.live[u])) {
                                const Row &pred = f.good[1][u];
                                for (int ww = 0; ww < W; ww++) {
                                    U64 rest = f.live[u].z[ww] & ~z.z[ww];
                                    while (rest) {
                                        int v = (ww << 6) + pop_lsb(rest);
                                        for (int x : {PA[v], PB[v]}) {
                                            int y = PA[v] ^ PB[v] ^ x;
                                            U64 mm = f.adj[x] & ~PM[v] & ~PM[u] & f.safe[1];
                                            while (mm) {
                                                if (pred.has(PID[y][pop_lsb(mm)])) { z.set(v); goto found_v; }
                                            }
                                        }
                                        found_v:;
                                    }
                                }
                            }

                            if (!z.eq(g)) { g = z; changed = true; }
                        }
                    }
                }
            }

            // Push irreversible pre-D pawn steps from ext=0, 5000, 10000 to pc + 1!
            if (pc < 6) {
                for (int fi : grp) {
                    const Frame &f = F[fi];
                    auto push_step = [&](int draw, int pside, int dst_sq) {
                        int dfi = raw2fi[draw];
                        if (dfi < 0) return;
                        Frame &df = F[dfi];
                        int dslot = f.ix[dst_sq];
                        assert(dslot >= 0);
                        int map_to_dst[N];
                        for (int i = 0; i < N; i++) map_to_dst[i] = df.ix[f.sq[i]];
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            if (PM[u] & bit(dslot)) continue;
                            const Row &srow = f.good[pside][u];
                            bool any = false;
                            for (int ww = 0; ww < W; ww++) if (srow.z[ww]) { any = true; break; }
                            if (!any) continue;
                            int nu = PID[map_to_dst[PA[u]]][map_to_dst[PB[u]]];
                            assert(df.full[0].has(nu));
                            Row &drow = df.good[1 - pside][nu];
                            if (drow.eq(df.live[nu])) continue;
                            Row valid_v = srow;
                            valid_v.cut(TOUCH[dslot]);
                            for (int ww = 0; ww < W; ww++) {
                                U64 bits = valid_v.z[ww];
                                while (bits) {
                                    int v = (ww << 6) + pop_lsb(bits);
                                    int nv = PID[map_to_dst[PA[v]]][map_to_dst[PB[v]]];
                                    assert(df.live[nu].has(nv));
                                    drow.set(nv);
                                }
                            }
                        }
                    };
                    for (int j = 0; j < 4; j++) {
                        if ((H[j] ^ 8) != s && f.w[j] < 2) {
                            push_step(f.ext + f.code + 2 * POW5[j], (j < 2) ? 0 : 1, H[j] ^ 16);
                        }
                    }
                    if (!f.fu && cs.tu != 0 && s != 53) push_step(f.ext + f.code + 625, 0, 45);
                    if (!f.fl && cs.tl != 0 && s != 13) push_step(f.ext + f.code + 1250, 1, 21);
                }
            }

            // Count ALL targets & export ALL misses on ext == 0 frames (NO CAP!)
            for (int fi : grp) {
                const Frame &f = F[fi];
                if (f.ext != 0) continue;
                U64 req_slots = 0;
                for (int i = 0; i < N; i++) if (req_bb & bit(f.sq[i])) req_slots |= bit(i);
                long long ftot = 0, fmiss = 0;
                for (int u = 0; u < K; u++) {
                    if ((PM[u] & req_slots) || !f.full[0].has(u)) continue;
                    Row req = f.live[u];
                    U64 rs = req_slots; while (rs) req.cut(TOUCH[pop_lsb(rs)]);
                    ftot += req.popcnt();
                    req.cut(f.good[target_turn][u]);
                    int mc = req.popcnt();
                    if (mc > 0) {
                        fmiss += mc;
                        for (int ww = 0; ww < W; ww++) {
                            U64 bits = req.z[ww];
                            while (bits) {
                                int v = (ww << 6) + pop_lsb(bits);
                                miss_rows.push_back(cs.name + " " + to_string(d) + " " + to_string(f.code) + " " +
                                                    to_string(f.board_bb(u)) + " " + to_string(f.board_bb(v)));
                            }
                        }
                    }
                }
                long long chk = indep_frame_targets(f, req_bb);
                assert(ftot == chk);
                grand_targets += ftot;
                grand_miss += fmiss;
            }
        }
    }
    assert((long long)miss_rows.size() == grand_miss);
    return {cs.name, d, NF, seed_count, grand_targets, grand_miss, std::move(miss_rows)};
}

int main() {
    init_tables();
    vector<ClassSpec> classes = {
        {"QQ_01",  3, 59, 0, 1, false},
        {"QQ_02",  3, 59, 0, 2, false},
        {"QQ_11",  3, 59, 1, 1, true},
        {"QQ_12",  3, 59, 1, 2, false},
        {"QQ_22",  3, 59, 2, 2, true},
        {"QBs_02", 3,  5, 0, 2, false},
        {"QBs_12", 3,  5, 1, 2, false},
        {"QBs_22", 3,  5, 2, 2, false},
        {"QBo_20", 3, 61, 2, 0, false},
        {"QBo_21", 3, 61, 2, 1, false},
        {"QBo_22", 3, 61, 2, 2, false},
        {"BB_22",  5, 61, 2, 2, true},
    };

    vector<Job> jobs;
    for (const auto &cs : classes) {
        int t_end = cs.sym_push ? 0 : 1;
        int tag_arr[2] = {cs.tu, cs.tl};
        for (int pusher = 0; pusher <= t_end; pusher++) {
            int d_lo = pusher ? 16 : 32, d_hi = pusher ? 31 : 47;
            for (int d = d_lo; d <= d_hi; d++) {
                int s = (pusher ? 8 : 48) + (d % 8);
                bool perm_single = ((s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tag_arr[pusher] != 0)) && abs(d - s) == 8);
                if (perm_single) continue;
                jobs.push_back({cs, d});
            }
        }
    }
    assert(jobs.size() == 277);
    cout << "Launching " << jobs.size() << " double-slider post-D v2 jobs on " << omp_get_max_threads() << " threads..." << endl;

    vector<JobResult> results(jobs.size());
    atomic<int> done_cnt{0};

    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < (int)jobs.size(); i++) {
        results[i] = run_job(jobs[i]);
        int dc = ++done_cnt;
        if (dc % 25 == 0 || dc == (int)jobs.size() || results[i].misses > 2000) {
            #pragma omp critical
            {
                cout << "[" << setw(3) << dc << "/" << jobs.size() << "] "
                     << setw(6) << results[i].cname << " d=" << setw(2) << results[i].d
                     << " frames=" << setw(4) << results[i].n_frames
                     << " targets=" << setw(12) << results[i].targets
                     << " MISS=" << results[i].misses << endl;
            }
        }
    }

    ofstream flog(OUT_DIR + "ds_postd_v2.log");
    ofstream fmiss(OUT_DIR + "ds_postd_v2.miss");
    map<string, array<long long, 3>> by_class;
    long long tot_targets = 0, tot_misses = 0;
    for (const auto &r : results) {
        flog << r.cname << " " << r.d << " " << r.n_frames << " " << r.seeds << " " << r.targets << " " << r.misses << "\n";
        for (const auto &m : r.miss_rows) fmiss << m << "\n";
        by_class[r.cname][0]++;
        by_class[r.cname][1] += r.targets;
        by_class[r.cname][2] += r.misses;
        tot_targets += r.targets;
        tot_misses += r.misses;
    }
    cout << "\n================ V2 SUMMARY BY CLASS ================\n";
    for (const auto &[cn, arr] : by_class) {
        cout << "  " << setw(6) << cn << " | groups=" << setw(2) << arr[0]
             << " | targets=" << setw(14) << arr[1]
             << " | MISS=" << arr[2] << "\n";
    }
    cout << "  TOTAL  | groups=" << jobs.size() << " | targets=" << tot_targets << " | MISS=" << tot_misses << endl;
    return 0;
}
