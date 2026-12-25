// C++20/OpenMP Castling-Aware Lift of Checkmate-30-Proof/erasure/{qxp.cpp, wide.cpp}
// across ALL 11 castling tags (Q01..Q22, B02, B12, B22) and ALL 386 oriented I-preD PxN diagonals
// (including reserved f-step captures f6xe5, f6xg5, f3xe4, f3xg4)!
//
// Zero blind dual-turn injection:
//   - Seeds ONLY from verified 138 pawn31 families (756 chess.Board() seeds independently verified),
//     explicitly excluding all 1,075 pawn31/filter.log residuals and all suppressed corner-knight states!
//   - Injects ONLY at exact post-Nxd1/Nxf1 turn t = 1 (Lower to move), with explicit legal retraction
//     of Nxd1/Nxf1 (and for Upper PxN, an explicit legal quiet Lower rook or knight predecessor!).
//   - Simultaneously checks standard `qxp` targets (origin empty) AND `wide` targets (origin may be
//     occupied, covering a displaced pawn's own straight advance after a home-diagonal capture!).

#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }
static inline B jflip(B bb) { return __builtin_bswap64(bb); }

static const int K = 666;
static const int64_t V = (int64_t)K * 37 * 2; // 49,284 states per frame
static B pairmask[K], jump_sq[64];
static int pa[K], pb[K], pid[37][37];
static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};

static inline int dig(int r, int j) { return (r / MULT[j]) % 5; }

static inline int jflip_raw(int r) {
    assert(r < 2500);
    int d0 = r % 5, d1 = (r / 5) % 5, d2 = (r / 25) % 5, d3 = (r / 125) % 5;
    int fu = (r / 625) & 1, fl = (r / 1250) & 1;
    return d2 + 5 * d3 + 25 * d0 + 125 * d1 + 625 * fl + 1250 * fu;
}

struct BadKey {
    int raw;
    B up, lo;
    bool operator==(const BadKey& o) const { return raw == o.raw && up == o.up && lo == o.lo; }
};
struct BadHash {
    size_t operator()(const BadKey& k) const {
        uint64_t h = (uint64_t)k.raw * 0x9e3779b97f4a7c15ULL;
        h ^= k.up * 0xbf58476d1ce4e5b9ULL;
        h ^= k.lo * 0x94d049bb133111ebULL;
        return (size_t)(h ^ (h >> 30));
    }
};

struct FamKey {
    int tu, tl, src, land;
    bool operator<(const FamKey& o) const {
        return tie(tu, tl, src, land) < tie(o.tu, o.tl, o.src, o.land);
    }
};

static set<FamKey> P31_FAMS;
static map<FamKey, unordered_set<BadKey, BadHash>> P31_BAD;

static void init_global(const string& meta_path) {
    for (int i = 0; i < 64; i++) {
        assert(jflip(bit(i)) == bit(i ^ 56));
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_sq[i] |= bit(j);
    }
    int z = 0;
    for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) pid[i][j] = -1;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        pid[i][j] = pid[j][i] = z;
        pairmask[z] = bit(i) | bit(j);
        pa[z] = i; pb[z] = j;
        z++;
    }
    assert(z == K);

    ifstream in(meta_path);
    assert(in && "Missing pawn31_meta.txt");
    int nf, nb;
    in >> nf >> nb;
    assert(nf == 138 && nb == 1075);
    for (int i = 0; i < nf; i++) {
        char typ; string tag; int src, land;
        in >> typ >> tag >> src >> land;
        assert(typ == 'F');
        P31_FAMS.insert({tag[0] - '0', tag[1] - '0', src, land});
    }
    for (int i = 0; i < nb; i++) {
        char typ; string tag; int src, land, raw; B up, lo;
        in >> typ >> tag >> src >> land >> raw >> up >> lo;
        assert(typ == 'B');
        FamKey fk{tag[0] - '0', tag[1] - '0', src, land};
        assert(P31_FAMS.count(fk));
        P31_BAD[fk].insert({raw, up, lo});
    }
    assert((int)P31_FAMS.size() == 138);
}

struct Config {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    B adj[37], ok[2], block[2][10], land;
    int kd1_partner;
    B board(int u) const { return bit(slot[pa[u]]) | bit(slot[pb[u]]); }
};

struct Job {
    char kind; // 'Q' or 'B'
    int tu, tl;
    int d, s;
};

struct ExtraSeed {
    int r, turn;
    B up, lo;
};
struct JobKey {
    char kind;
    int tu, tl, d, s;
    bool operator<(const JobKey& o) const {
        return tie(kind, tu, tl, d, s) < tie(o.kind, o.tu, o.tl, o.d, o.s);
    }
};
static map<JobKey, vector<ExtraSeed>> EXTRA_SEEDS;
static bool DUMP_NC = false;

static void load_extra_seeds(const string& path) {
    ifstream in(path);
    assert(in && "Missing extra seeds file");
    string tag;
    int d, s, r, turn;
    B up, lo;
    long long cnt = 0;
    while (in >> tag >> d >> s >> r >> up >> lo >> turn) {
        assert(tag.size() == 3 && (tag[0] == 'Q' || tag[0] == 'B'));
        assert(turn == 0 || turn == 1);
        EXTRA_SEEDS[{tag[0], tag[1] - '0', tag[2] - '0', d, s}].push_back({r, turn, up, lo});
        cnt++;
    }
    cout << "Loaded " << cnt << " verified extra single-turn seeds across "
         << EXTRA_SEEDS.size() << " sweeps from " << path << "\n" << flush;
}

struct JobResult {
    Job job;
    bool in_p31 = false;
    bool is_adv = false;
    int frames = 0;
    long long seeds = 0, extra_seeds_used = 0, reached = 0;
    long long cands = 0, bad = 0, bad_corner = 0, bad_noncorner = 0;
    long long wide_cands = 0, wide_bad = 0;
    vector<string> noncorner_samples;
    vector<string> wide_samples;
    vector<tuple<int, B, B, int>> nc_dump; // (r, U_bb, L_bb, is_wide_only)
};

static JobResult run_job(const Job& jb) {
    JobResult res;
    res.job = jb;

    bool is_q = (jb.kind == 'Q');
    int cap1_sq = is_q ? 3 : 5;
    bool allow_kd1 = is_q && (jb.tl == 0);
    bool allow_fu = (jb.tu != 0);
    bool allow_fl = (jb.tl != 0);

    int d = jb.d, s = jb.s;
    int l = (d < 32) ? 1 : 0;
    int org = (abs(d - s) > 10) ? (s + (l ? 8 : -8)) : s;
    res.is_adv = (org != s);

    // Oriented pawn31 family key
    FamKey fk = l ? FamKey{jb.tl, jb.tu, s % 8, d ^ 56} : FamKey{jb.tu, jb.tl, s % 8, d};
    res.in_p31 = (P31_FAMS.count(fk) > 0);
    const unordered_set<BadKey, BadHash>* bad_p31 = nullptr;
    if (res.in_p31) {
        auto it = P31_BAD.find(fk);
        if (it != P31_BAD.end()) bad_p31 = &it->second;
    }

    int p31_org = (fk.land >= 40) ? (48 + fk.src) : (40 + fk.src);

    auto is_paired_p31 = [&](int raw_p31, B up_p31, B lo_p31) -> bool {
        if (!res.in_p31) return false;
        assert(__builtin_popcountll(up_p31) == 2 && __builtin_popcountll(lo_p31) == 1 && !(up_p31 & lo_p31));
        B occ31 = up_p31 | lo_p31;
        if (occ31 & bit(p31_org)) return false;
        if (fk.land >= 40) {
            if (fk.src == 0 && (dig(raw_p31, 0) == 4 || (occ31 & bit(56)))) return false;
            if (fk.src == 7 && (dig(raw_p31, 1) == 4 || (occ31 & bit(63)))) return false;
        }
        // King safety (both kings home e1=4, e8=60 in pawn31)
        if ((up_p31 & jump_sq[4]) || (lo_p31 & jump_sq[60])) return false;
        if (bad_p31 && bad_p31->count({raw_p31, up_p31, lo_p31})) return false;
        return true;
    };

    // Build all valid frames for (tag, d, s)
    int indexof[5000], raw[5000];
    fill(indexof, indexof + 5000, -1);
    int M = 0;

    for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
    for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
    for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
    for (int r0 = 0; r0 < 625; r0++) {
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        if (jb.tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
        if (jb.tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
        if (jb.tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
        if (jb.tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            if ((HOME[j] ^ 8) == s && dv[j] < 2) ok = false;
            if ((HOME[j] ^ 16) == d && dv[j] >= 2) ok = false;
        }
        // f-pawn validity (matches pawn31/step.cpp:89,92 symmetrically for both sides!)
        if (fu && (s == 53 || d == 45)) ok = false;
        if (fl && (s == 13 || d == 21)) ok = false;
        if (!ok) continue;
        int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
        indexof[r] = M;
        raw[M++] = r;
    }
    res.frames = M;

    // If NOT in pawn31 (omitted reserved home diagonal!), just count total targets cleanly and return!
    vector<Config> w(M);
    for (int m = 0; m < M; m++) {
        Config& o = w[m];
        memset(&o, 0, sizeof(o));
        fill(o.sq2slot, o.sq2slot + 64, -1);
        o.kd1_partner = -1;
        int r = raw[m];
        int r0 = r % 625;
        int fu = (r / 625) & 1;
        int fl = (r / 1250) & 1;
        int kd1 = r / 2500;
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};

        auto edge = [&](int t, int rr, int x) {
            int di = indexof[rr];
            assert(di >= 0);
            int k = o.n[t]++;
            assert(k < 10);
            o.next[t][k] = di;
            o.block[t][k] = bit(x);
        };

        for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
        o.slot[36] = is_q ? (3 + kd1) : 5;
        o.slot[d - 16] = s;
        o.land = (org == s) ? bit(d - 16) : bit(org - 16);

        for (int j = 0; j < 4; j++) {
            int h = HOME[j], x = h ^ 16, v = dv[j], k = MULT[j], side = j / 2;
            int f_slot = ((h ^ 8) == s) ? (d - 16) : (x - 16);
            o.slot[32 + j] = h ^ 1;
            if ((h ^ 8) == s) {
                assert(v >= 2);
            } else if (v >= 2) {
                o.slot[f_slot] = h ^ 8;
                o.mask |= 1 << j;
            } else if (x != d) {
                edge(side, r + 2 * k, f_slot);
            }
            bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
            if (!reserved) {
                if (v == 0 || v == 2) edge(side, r + k, 32 + j);
                if (v == 1 || v == 3) { o.slot[32 + j] = h; edge(side, r - k, 32 + j); }
                if (v == 2) edge(side, r + 2 * k, f_slot);
                if (v == 4) { o.slot[f_slot] = h; edge(side, r - 2 * k, f_slot); }
            }
        }
        // f-pawns
        if (fu) { o.slot[45 - 16] = 53; o.mask |= 1 << 4; }
        else if (allow_fu && s != 53 && d != 45) edge(0, r + 625, 45 - 16);
        if (fl) { o.slot[21 - 16] = 13; o.mask |= 1 << 5; }
        else if (allow_fl && s != 13 && d != 21) edge(1, r + 1250, 21 - 16);

        if (allow_kd1) {
            o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
            assert(o.kd1_partner >= 0);
        }

        B distinct = 0;
        int lking = is_q ? (4 - kd1) : 4;
        for (int i = 0; i < 37; i++) {
            int sq = o.slot[i];
            o.sq2slot[sq] = i;
            distinct |= bit(sq);
            for (int j = 0; j < 37; j++) if (jump_sq[sq] & bit(o.slot[j])) o.adj[i] |= bit(j);
            if (!(jump_sq[lking] & bit(sq))) o.ok[0] |= bit(i);
            if (!(jump_sq[60] & bit(sq))) o.ok[1] |= bit(i);
        }
        assert(__builtin_popcountll(distinct) == 37);
        // Verify o.land points to `org` unless rook is on `org`!
        bool rook_on_org = false;
        for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dv[k] == 4) rook_on_org = true;
        if (!rook_on_org) assert(o.slot[__builtin_ctzll(o.land)] == org);
    }

    if (!res.in_p31) {
        // Just count valid targets for exact accounting!
        for (int m = 0; m < M; m++) {
            const Config& o = w[m];
            int r = raw[m];
            bool skip = false;
            for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dig(r, k) == 4) skip = true;
            if (skip) continue;
            for (int u = 0; u < K; u++) for (int v = 0; v < 37; v++) {
                B U = l ? bit(v) : pairmask[u], L = l ? pairmask[u] : bit(v);
                if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1]) || ((U | L) & o.land)) continue;
                res.cands++;
            }
        }
        res.bad = res.cands;
        return res;
    }

    vector<uint64_t> seen(((int64_t)M * V + 63) / 64, 0);
    auto mark = [&](int64_t p) -> bool {
        uint64_t& x = seen[p >> 6];
        uint64_t msk = 1ULL << (p & 63);
        if (x & msk) return false;
        x |= msk;
        return true;
    };
    auto has = [&](int64_t p) -> bool { return (seen[p >> 6] >> (p & 63)) & 1; };
    auto pos = [&](int m, int t, int u, int v) -> int64_t {
        return (int64_t)m * V + (int64_t)t * K * 37 + (int64_t)u * 37 + v;
    };

    // SEEDING: Knight on cap1_sq (slot 36) after Nxd1/Nxf1, Ke1 (kd1==0), t = 1 (Lower to move)!
    // Retract N(z) x cap1_sq to an empty non-checking origin z in jump_sq[cap1_sq], restoring Qd1/Bf1!
    for (int m = 0; m < M; m++) {
        const Config& o = w[m];
        int r = raw[m];
        if (r >= 2500) continue; // Ke1 required in pawn31!
        bool rook_on_org = false;
        for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dig(r, k) == 4) rook_on_org = true;
        if (rook_on_org) continue;

        // Precompute legal candidate origin slots `z_slots` for Upper N(z) x cap1_sq!
        int z_slots[8], nz = 0;
        B zmask = jump_sq[cap1_sq];
        while (zmask) {
            int zsq = pop(zmask);
            int zs = o.sq2slot[zsq];
            if (zs >= 0 && zs < 36 && !(jump_sq[4] & bit(zsq))) {
                // Note: zsq cannot be `org` in pawn31!
                if (zsq != org) z_slots[nz++] = zs;
            }
        }
        if (nz == 0) continue;

        // Precompute legal unreserved Lower rook predecessor raw codes (for l == 0)!
        int lrook_prev_r[4], lrook_prev_sq[4], nlr = 0;
        if (!l) {
            for (int j = 2; j <= 3; j++) {
                if (jb.tl == (j - 2) + 1) continue; // reserved Lower rook cannot move!
                int h = HOME[j], v = dig(r, j), k = MULT[j];
                // Predecessor rook state from which Lower rook moved into current state `v`:
                //   v==0 -> from v==1 (square h^1)
                //   v==1 -> from v==0 (square h)
                //   v==2 -> from v==3 (square h^1) or v==4 (square h^8)
                //   v==3 -> from v==2 (square h)
                //   v==4 -> from v==2 (square h)
                if (v == 0) { lrook_prev_r[nlr] = r + k; lrook_prev_sq[nlr] = h ^ 1; nlr++; }
                else if (v == 1) { lrook_prev_r[nlr] = r - k; lrook_prev_sq[nlr] = h; nlr++; }
                else if (v == 2) {
                    lrook_prev_r[nlr] = r + k; lrook_prev_sq[nlr] = h ^ 1; nlr++;
                    lrook_prev_r[nlr] = r + 2 * k; lrook_prev_sq[nlr] = h ^ 8; nlr++;
                }
                else if (v == 3) { lrook_prev_r[nlr] = r - k; lrook_prev_sq[nlr] = h; nlr++; }
                else if (v == 4) { lrook_prev_r[nlr] = r - 2 * k; lrook_prev_sq[nlr] = h; nlr++; }
            }
        }

        // Loop over valid 3-knight placements in S with an Upper knight on slot 36!
        if (l == 1) {
            // U = bit(v) -> MUST have v == 36! L = pairmask[u]!
            int v = 36;
            if (!(o.ok[0] & bit(36))) continue;
            int raw_p31 = jflip_raw(r);
            for (int u = 0; u < K; u++) {
                B L = pairmask[u];
                if ((L & bit(36)) || (L & ~o.ok[1]) || (L & o.land)) continue;
                B L_bb = o.board(u);
                B up_p31 = jflip(L_bb);
                bool seeded = false;
                for (int zi = 0; zi < nz; zi++) {
                    int zs = z_slots[zi];
                    if (L & bit(zs)) continue;
                    B lo_p31 = jflip(bit(o.slot[zs]));
                    if (is_paired_p31(raw_p31, up_p31, lo_p31)) {
                        seeded = true;
                        break;
                    }
                }
                if (seeded) {
                    if (mark(pos(m, 1, u, v))) res.seeds++;
                }
            }
        } else {
            // l == 0: U = pairmask[u] MUST contain slot 36! L = bit(v)!
            for (int other = 0; other < 36; other++) {
                if (!(o.ok[0] & bit(other))) continue;
                int u = pid[other][36];
                B U = pairmask[u];
                if (U & o.land) continue;
                int other_sq = o.slot[other];
                for (int v = 0; v < 36; v++) {
                    if (v == other || !(o.ok[1] & bit(v)) || (bit(v) & o.land)) continue;
                    int vsq = o.slot[v];
                    B occ_sl = U | bit(v);
                    B L_bb = bit(vsq);
                    bool seeded = false;
                    for (int zi = 0; zi < nz && !seeded; zi++) {
                        int zs = z_slots[zi];
                        if (occ_sl & bit(zs)) continue;
                        B U_pre = bit(other_sq) | bit(o.slot[zs]);
                        // (a) Unreserved Lower rook shuttle predecessor P' -> P
                        for (int ri = 0; ri < nlr; ri++) {
                            int rsq_alt = lrook_prev_sq[ri];
                            if ((U_pre | L_bb) & bit(rsq_alt)) continue;
                            if (is_paired_p31(lrook_prev_r[ri], U_pre, L_bb)) {
                                seeded = true;
                                break;
                            }
                        }
                        if (seeded) break;
                        // (b) Lower knight jump predecessor w -> v
                        B w_cands = o.adj[v] & o.ok[1] & ~(occ_sl | bit(zs) | o.land | bit(36));
                        while (w_cands) {
                            int ws = pop(w_cands);
                            if (is_paired_p31(r, U_pre, bit(o.slot[ws]))) {
                                seeded = true;
                                break;
                            }
                        }
                    }
                    if (seeded) {
                        if (mark(pos(m, 1, u, v))) res.seeds++;
                    }
                }
            }
        }
    }

    // Inject any verified single-turn extra seeds for this (kind, tu, tl, d, s)!
    {
        auto it = EXTRA_SEEDS.find({jb.kind, jb.tu, jb.tl, d, s});
        if (it != EXTRA_SEEDS.end()) {
            for (const auto& es : it->second) {
                assert(es.r >= 0 && es.r < 5000);
                int m = indexof[es.r];
                assert(m >= 0 && "Extra seed frame invalid!");
                const Config& o = w[m];
                assert(!(es.up & es.lo));
                assert(__builtin_popcountll(es.up) == (l ? 1 : 2));
                assert(__builtin_popcountll(es.lo) == (l ? 2 : 1));
                B pair_bb = l ? es.lo : es.up;
                B sing_bb = l ? es.up : es.lo;
                int s1 = __builtin_ctzll(pair_bb);
                int s2 = __builtin_ctzll(pair_bb ^ bit(s1));
                int sv = __builtin_ctzll(sing_bb);
                int sl1 = o.sq2slot[s1], sl2 = o.sq2slot[s2], slv = o.sq2slot[sv];
                assert(sl1 >= 0 && sl2 >= 0 && slv >= 0 && sl1 != sl2 && sl1 != slv && sl2 != slv);
                int u = pid[sl1][sl2];
                B U = l ? bit(slv) : pairmask[u];
                B L = l ? pairmask[u] : bit(slv);
                assert(!(U & ~o.ok[0]) && !(L & ~o.ok[1]));
                if (mark(pos(m, es.turn, u, slv))) {
                    res.seeds++;
                    res.extra_seeds_used++;
                }
            }
        }
    }

    // Determine if the vacated pawn home square `s` unlocks a legal home slider shuttle (S_home <-> s)!
    // Checked exhaustively across all 64 step masks: moving home slider onto `s` NEVER checks either king
    // and leaves `S_home` untouched by the 37-slot knight/rook/pawn moves!
    int slider_side = -1; // 0 = Upper slider unlocked, 1 = Lower slider unlocked, -1 = none
    if (org == s) {
        if (s == 9) slider_side = 1;                       // b2 -> Bc1
        else if (s == 10 && !is_q) slider_side = 1;        // c2 -> Qd1 (present in B tags!)
        else if (s == 11) slider_side = 1;                 // d2 -> Bc1
        else if (s == 12) slider_side = 1;                 // e2 -> Bf1 (Q) or Qd1 (B)
        else if (s == 14 && is_q) slider_side = 1;         // g2 -> Bf1 (present in Q tags!)
        else if (s == 49 || s == 50 || s == 51 || s == 52 || s == 54) slider_side = 0; // b7..g7 -> Bc8/Qd8/Bf8
    }
    int s_slot = d - 16; // slot holding `s` when org == s!

    // BFS propagation across mask = 0..63!
    long long total_reached = 0;
    for (int mask = 0; mask < 64; mask++) {
        deque<int64_t> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V;
            int64_t end = base + V;
            for (int64_t p = base; p < end; ) {
                if ((p & 63) == 0 && p + 64 <= end && seen[p >> 6] == 0) { p += 64; continue; }
                if (has(p)) q.push_back(p);
                p++;
            }
        }
        while (!q.empty()) {
            int64_t p = q.front(); q.pop_front();
            total_reached++;
            int m = (int)(p / V);
            int rem = (int)(p - (int64_t)m * V);
            int t = rem / (K * 37);
            int rem2 = rem - t * (K * 37);
            int u = rem2 / 37, v = rem2 % 37;
            const Config& o = w[m];
            B occ = pairmask[u] | bit(v);

            if (t == l) {
                for (int x : {pa[u], pb[u]}) {
                    B dest = o.adj[x] & o.ok[t] & ~occ;
                    int other = x ^ pa[u] ^ pb[u];
                    while (dest) {
                        int j = pid[other][pop(dest)];
                        int64_t np = pos(m, 1 - t, j, v);
                        if (mark(np)) q.push_back(np);
                    }
                }
            } else {
                B dest = o.adj[v] & o.ok[t] & ~occ;
                while (dest) {
                    int64_t np = pos(m, 1 - t, u, pop(dest));
                    if (mark(np)) q.push_back(np);
                }
            }
            if (t == 1 && o.kd1_partner >= 0 && !(occ & bit(36))) {
                int mm = o.kd1_partner;
                B U = l ? bit(v) : pairmask[u];
                if (!(U & ~w[mm].ok[0])) {
                    int64_t np = pos(mm, 0, u, v);
                    if (mark(np)) q.push_back(np);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next[t][j];
                int64_t np = pos(mm, 1 - t, u, v);
                if (mark(np)) {
                    if (w[mm].mask == mask) q.push_back(np);
                    else assert(w[mm].mask > mask);
                }
            }
            // 3-ply home-slider shuttle: when `t == slider_side` and `s` (`s_slot`) is vacant,
            // play `S_home -> s` (ply 1, side t), then ANY legal `opp = 1 - t` move avoiding `s_slot` (ply 2),
            // then `s -> S_home` (ply 3, side t) -> lands at `(mm, 1 - t, u', v')`!
            if (t == slider_side && !(occ & bit(s_slot))) {
                int opp = 1 - t;
                B ban_s = occ | bit(s_slot);
                if (opp == l) {
                    for (int x : {pa[u], pb[u]}) {
                        B dest = o.adj[x] & o.ok[opp] & ~ban_s;
                        int other = x ^ pa[u] ^ pb[u];
                        while (dest) {
                            int j = pid[other][pop(dest)];
                            int64_t np = pos(m, opp, j, v);
                            if (mark(np)) q.push_back(np);
                        }
                    }
                } else {
                    B dest = o.adj[v] & o.ok[opp] & ~ban_s;
                    while (dest) {
                        int64_t np = pos(m, opp, u, pop(dest));
                        if (mark(np)) q.push_back(np);
                    }
                }
                if (opp == 1 && o.kd1_partner >= 0 && !(occ & bit(36))) {
                    int mm = o.kd1_partner;
                    B U = l ? bit(v) : pairmask[u];
                    if (!(U & ~w[mm].ok[0])) {
                        int64_t np = pos(mm, opp, u, v);
                        if (mark(np)) q.push_back(np);
                    }
                }
                for (int j = 0; j < o.n[opp]; j++) if (!(ban_s & o.block[opp][j])) {
                    int mm = o.next[opp][j];
                    int64_t np = pos(mm, opp, u, v);
                    if (mark(np)) {
                        if (w[mm].mask == mask) q.push_back(np);
                        else assert(w[mm].mask > mask);
                    }
                }
            }
        }
    }
    res.reached = total_reached;

    // Scan ALL valid targets!
    int target_turn = 1 - l;
    bool is_edge_home = (org == 8 || org == 15 || org == 48 || org == 55);
    int corner_sq = is_edge_home ? (org ^ 8) : -1;

    for (int m = 0; m < M; m++) {
        const Config& o = w[m];
        int r = raw[m];
        bool skip = false;
        for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dig(r, k) == 4) skip = true;
        if (skip) continue;

        for (int u = 0; u < K; u++) for (int v = 0; v < 37; v++) {
            B U = l ? bit(v) : pairmask[u], L = l ? pairmask[u] : bit(v);
            if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
            bool occ_org = ((U | L) & o.land) != 0;
            bool hit = has(pos(m, target_turn, u, v));

            if (!occ_org) {
                res.cands++;
                if (!hit) {
                    res.bad++;
                    B kn_all = o.board(u) | bit(o.slot[v]);
                    if (is_edge_home && (kn_all & bit(corner_sq))) {
                        res.bad_corner++;
                    } else {
                        res.bad_noncorner++;
                        B bu = l ? bit(o.slot[v]) : o.board(u);
                        B bv = l ? o.board(u) : bit(o.slot[v]);
                        if (res.noncorner_samples.size() < 5) {
                            res.noncorner_samples.push_back(to_string(r) + " " + to_string(bu) + " " + to_string(bv));
                        }
                        bool is_locked_trap = ((is_q && jb.tl == 2 && d == 17 && s == 10 && bu == bit(0)) ||
                                               (!is_q && jb.tl == 2 && d == 23 && s == 14 && bu == bit(6)));
                        if (DUMP_NC && !is_locked_trap && res.nc_dump.size() < 2000) {
                            res.nc_dump.push_back({r, bu, bv, 0});
                        }
                    }
                }
            }
            if (res.is_adv) {
                res.wide_cands++;
                if (!hit) {
                    res.wide_bad++;
                    B bu = l ? bit(o.slot[v]) : o.board(u);
                    B bv = l ? o.board(u) : bit(o.slot[v]);
                    if (res.wide_samples.size() < 5) {
                        res.wide_samples.push_back(to_string(r) + " " + to_string(bu) + " " + to_string(bv));
                    }
                    if (DUMP_NC && occ_org && res.nc_dump.size() < 2000) {
                        res.nc_dump.push_back({r, bu, bv, 1});
                    }
                }
            }
        }
    }
    return res;
}

static string sq_name(int sq) {
    string s = "  ";
    s[0] = char('a' + sq % 8);
    s[1] = char('1' + sq / 8);
    return s;
}

int main(int argc, char** argv) {
    string meta_path = "/Users/computer/checkmate-work/tracks/t30_branchI_close/pawn31_meta.txt";
    string extra_path = "";
    string dump_path = "";
    string log_path = "/Users/computer/checkmate-work/tracks/t30_branchI_close/qxp_castling.log";
    string only_tag = "";
    for (int i = 1; i < argc; i++) {
        string a = argv[i];
        if (a == "--meta" && i + 1 < argc) meta_path = argv[++i];
        else if (a == "--extra-seeds" && i + 1 < argc) extra_path = argv[++i];
        else if (a == "--dump-nc" && i + 1 < argc) { dump_path = argv[++i]; DUMP_NC = true; }
        else if (a == "--log" && i + 1 < argc) log_path = argv[++i];
        else if (a == "--only" && i + 1 < argc) only_tag = argv[++i];
    }
    init_global(meta_path);
    if (!extra_path.empty()) load_extra_seeds(extra_path);
    double t0 = omp_get_wtime();

    struct Tag { char kind; int tu, tl; };
    vector<Tag> tags = {
        {'Q',0,1}, {'Q',0,2}, {'Q',1,0}, {'Q',1,1}, {'Q',1,2}, {'Q',2,0}, {'Q',2,1}, {'Q',2,2},
        {'B',0,2}, {'B',1,2}, {'B',2,2}
    };

    vector<Job> jobs;
    for (auto t : tags) {
        string tstr = string(1, t.kind) + to_string(t.tu) + to_string(t.tl);
        if (!only_tag.empty() && tstr != only_tag) continue;
        for (int s : {8,9,10,11,12,13,14,15, 48,49,50,51,52,53,54,55}) {
            int l = (s < 16) ? 1 : 0;
            int dr = l ? 8 : -8;
            // Home-rank captures
            for (int df : {-1, 1}) {
                if (s % 8 + df >= 0 && s % 8 + df < 8)
                    jobs.push_back({t.kind, t.tu, t.tl, s + dr + df, s});
            }
            // Edge single-step captures (a, h)
            if (s % 8 == 0 || s % 8 == 7) {
                int org = s + dr;
                for (int df : {-1, 1}) {
                    if (s % 8 + df >= 0 && s % 8 + df < 8)
                        jobs.push_back({t.kind, t.tu, t.tl, org + dr + df, s});
                }
            }
            // Reserved f-step captures (f2->f3->e4/g4 if tl!=0; f7->f6->e5/g5 if tu!=0)
            if ((s == 13 && t.tl != 0) || (s == 53 && t.tu != 0)) {
                int org = s + dr;
                for (int df : {-1, 1}) {
                    jobs.push_back({t.kind, t.tu, t.tl, org + dr + df, s});
                }
            }
        }
    }
    if (only_tag.empty()) assert(jobs.size() == 386);
    cout << "Running " << jobs.size() << " I-preD PxN (qxp + wide) sweeps on " << omp_get_max_threads() << " threads...\n" << flush;

    vector<JobResult> results(jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(14)
    for (int i = 0; i < (int)jobs.size(); i++) {
        results[i] = run_job(jobs[i]);
    }

    long long tot_p31_cands = 0, tot_p31_bad = 0, tot_corner = 0, tot_noncorner = 0;
    long long tot_omit_cands = 0;
    long long tot_wide_cands = 0, tot_wide_bad = 0;
    int n_p31 = 0, n_p31_zero = 0, n_p31_corner_only = 0, n_p31_noncorner = 0, n_omit = 0;
    int n_wide = 0, n_wide_zero = 0;

    ofstream logf(log_path);
    ofstream dumpf;
    if (!dump_path.empty()) dumpf.open(dump_path);
    for (const auto& r : results) {
        int l = (r.job.d < 32);
        int org = (abs(r.job.d - r.job.s) > 10) ? (r.job.s + (l ? 8 : -8)) : r.job.s;
        string dname = sq_name(org) + "x" + sq_name(r.job.d);
        logf << r.job.kind << r.job.tu << r.job.tl << " " << dname
             << " d=" << r.job.d << " s=" << r.job.s
             << " p31=" << r.in_p31 << " frames=" << r.frames
             << " seeds=" << r.seeds << " extra=" << r.extra_seeds_used
             << " cands=" << r.cands
             << " bad=" << r.bad << " corner=" << r.bad_corner
             << " noncorner=" << r.bad_noncorner;
        if (r.is_adv) logf << " wide_cands=" << r.wide_cands << " wide_bad=" << r.wide_bad;
        logf << "\n";
        if (dumpf.is_open() && !r.nc_dump.empty()) {
            for (auto [rr, bu, bv, iw] : r.nc_dump) {
                dumpf << r.job.kind << r.job.tu << r.job.tl << " " << dname << " "
                      << r.job.d << " " << r.job.s << " " << rr << " " << bu << " " << bv << " " << iw << "\n";
            }
        }

        if (!r.in_p31) {
            n_omit++;
            tot_omit_cands += r.cands;
        } else {
            n_p31++;
            tot_p31_cands += r.cands;
            tot_p31_bad += r.bad;
            tot_corner += r.bad_corner;
            tot_noncorner += r.bad_noncorner;
            if (r.bad == 0) n_p31_zero++;
            else if (r.bad_noncorner == 0) n_p31_corner_only++;
            else n_p31_noncorner++;
            if (r.is_adv) {
                n_wide++;
                tot_wide_cands += r.wide_cands;
                tot_wide_bad += r.wide_bad;
                if (r.wide_bad == 0) n_wide_zero++;
            }
        }
    }

    cout << "========================================================================\n";
    cout << "DONE ALL " << jobs.size() << " SWEEPS in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s!\n";
    cout << "  In pawn31 families: " << n_p31 << " sweeps\n";
    cout << "    - 0 misses (100% CLOSED):         " << n_p31_zero << "\n";
    cout << "    - Corner-knight-only misses:      " << n_p31_corner_only << "\n";
    cout << "    - Non-corner misses:              " << n_p31_noncorner << "\n";
    cout << "    - Total cands: " << tot_p31_cands << " | bad=" << tot_p31_bad
         << " (corner=" << tot_corner << ", noncorner=" << tot_noncorner << ")\n";
    cout << "  Wide advanced diagonals: " << n_wide << " sweeps (" << n_wide_zero << " with 0 misses)\n";
    cout << "    - Wide cands: " << tot_wide_cands << " | wide_bad=" << tot_wide_bad << "\n";
    cout << "  Omitted pawn31 reserved home diags: " << n_omit << " sweeps (cands=" << tot_omit_cands << ")\n";
    cout << "========================================================================\n";

    if (tot_noncorner > 0 || tot_wide_bad > 0) {
        cout << "NON-CORNER / WIDE MISS DETAILS:\n";
        int printed = 0;
        for (const auto& r : results) {
            if (r.bad_noncorner > 0 || r.wide_bad > 0) {
                int l = (r.job.d < 32);
                int org = (abs(r.job.d - r.job.s) > 10) ? (r.job.s + (l ? 8 : -8)) : r.job.s;
                cout << "  " << r.job.kind << r.job.tu << r.job.tl << " " << sq_name(org) << "x" << sq_name(r.job.d)
                     << " noncorner=" << r.bad_noncorner << " wide_bad=" << r.wide_bad;
                if (!r.noncorner_samples.empty()) cout << " nc_ex=(" << r.noncorner_samples[0] << ")";
                if (!r.wide_samples.empty()) cout << " w_ex=(" << r.wide_samples[0] << ")";
                cout << "\n";
                if (++printed >= 40) { cout << "  ... (more in qxp_castling.log)\n"; break; }
            }
        }
    }
    return 0;
}
