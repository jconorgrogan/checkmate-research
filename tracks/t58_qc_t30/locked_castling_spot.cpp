// C++20/OpenMP Castling-Aware Universal Lift of Checkmate-30-Proof/erasure/locked.cpp
// across ALL 11 castling tags (Q01..Q22, B02, B12, B22)!
//
// Closes ALL pre-D PxN classes not closed directly before D by qxp_castling.cpp:
//   - Mode 3K: ALL 51 omitted pawn31 reserved home-diagonal sweeps (a2xb3, h2xg3, f2xe3, f2xg3,
//              a7xb6, h7xg6, f7xe6, f7xg6) across ALL valid post-PxN first pawn pushes D!
//   - Mode 2K-Corner: ALL 27 unreserved home-edge corner-trapped diagonals (a2xb3+Na1, h2xg3+Nh1,
//              a7xb6+Na8, h7xg6+Nh8, both knight colors z in {0,1}) across ALL valid D!
//   - Mode 2K-Trap: ALL 6 genuinely parity-locked trapped-knight sweeps:
//              Q02/Q12/Q22 c2xb3 (U=a1) + B02/B12/B22 g2xh3 (U=g1) across ALL valid D,
//              INCLUDING their displaced-pawn advances (b3-b4 via s5 c2-c3+c3xb4, and
//              h3-h4 via s5 g2-g3+g3xh4)!
//
// Zero blind dual-turn injection:
//   - Seeds ONLY from verified 31-piece Checkmate-31-Equality s5 + wave4/bishop (B02 d=45)
//     paired states (explicitly excluding all 61,038 rows of s5_bad_table.txt!).
//   - Injects ONLY at exact single turn:
//       * A != T: B31 (s5 turn A) --(PxN by A)--> B30 at exact turn t = T.
//       * A == T: B31_prev (s5 turn 1-A) --(1 legal reversible move by 1-A)--> B31 --(PxN by A)--> B30 at exact turn t = 1-T.
//   - Every non-zero miss is logged to locked_castling.err for exact residual repair/audit.

#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return (r / MULT[j]) % 5; }
static inline int rook_sq(int j, int v) {
    return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}

static const int K37 = 666;
static const int64_t V37 = (int64_t)K37 * 37 * 2;
static B pairmask37[K37], jump_sq[64];
static int pa37[K37], pb37[K37], pid37[37][37];

struct S5Key {
    int r;
    B u, v;
    bool operator==(const S5Key& o) const { return r == o.r && u == o.u && v == o.v; }
};
struct S5Hash {
    size_t operator()(const S5Key& k) const {
        uint64_t h = (uint64_t)k.r * 0x9e3779b97f4a7c15ULL;
        h ^= k.u * 0xbf58476d1ce4e5b9ULL;
        h ^= k.v * 0x94d049bb133111ebULL;
        return (size_t)(h ^ (h >> 30));
    }
};
struct GroupKey {
    char kind;
    int tu, tl, d_push;
    bool operator<(const GroupKey& o) const {
        return tie(kind, tu, tl, d_push) < tie(o.kind, o.tu, o.tl, o.d_push);
    }
};

static map<GroupKey, unordered_set<S5Key, S5Hash>> S5_BAD;

static void init_global(const string& s5_path) {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_sq[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) pid37[i][j] = -1;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        pid37[i][j] = pid37[j][i] = z;
        pairmask37[z] = bit(i) | bit(j);
        pa37[z] = i; pb37[z] = j;
        z++;
    }
    assert(z == K37);

    ifstream in(s5_path);
    assert(in && "Missing s5_bad_table.txt");
    int nrows;
    in >> nrows;
    assert(nrows == 61038);
    for (int i = 0; i < nrows; i++) {
        string tag; int d, r; B u, v;
        in >> tag >> d >> r >> u >> v;
        assert(tag.size() == 3);
        S5_BAD[{tag[0], tag[1] - '0', tag[2] - '0', d}].insert({r, u, v});
    }
    cout << "Loaded " << nrows << " s5 + wave4/bishop bad rows across " << S5_BAD.size() << " groups.\n" << flush;
}

static bool is_opening_step(int tu, int tl, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int t_side = T ? tl : tu;
    return (abs(d_push - S) == 8) && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
}

static B req_sq_mask(int tu, int tl, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int t_side = T ? tl : tu;
    bool split = (abs(d_push - S) == 16) && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
    if (abs(d_push - S) == 8) return bit(S);
    int mid = (S + d_push) / 2;
    return split ? bit(mid) : (bit(S) | bit(mid));
}

// Unlocked home slider on S_push (identical to s5/plus.cpp:40-44; using Bf8 for e7!)
static int unlocked_slider_side(bool is_q, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int f = S % 8;
    if (f == 1 || f == 3) return T;              // b2/d2->Bc1, b7/d7->Bc8
    if (f == 6 && (!T || is_q)) return T;        // g7->Bf8, g2->Bf1 (Q only)
    if (f == 2 && (!T || !is_q)) return T;       // c7->Qd8, c2->Qd1 (B only)
    if (f == 4) return T;                        // e7->Bf8, e2->Bf1(Q)/Qd1(B) (e-file screened by opp e-pawn!)
    return -1;
}

static string sq_name(int sq) {
    string s = "  ";
    s[0] = char('a' + sq % 8);
    s[1] = char('1' + sq / 8);
    return s;
}

struct Job {
    int mode; // 0 = 3K (51 omitted reserved home diags), 1 = 2K-corner, 2 = 2K-trap, 3 = 2K-trap-adv (b3-b4 / h3-h4)
    char kind;
    int tu, tl;
    int X, Y;      // PxN: X -> Y (by side A = Y < 32)
    int d_push;    // D push (for mode 3: s5 d_push is 18 [c2-c3] or 22 [g2-g3], actual pawn on Y+8!)
    int C, z;      // For modes 1,2,3: fixed knight square C and its color z (0=Upper, 1=Lower)
};

struct JobOut {
    Job jb;
    int frames = 0;
    long long seeds = 0, reached = 0, cands = 0, miss = 0;
    vector<string> err_lines;
};

// Check whether r31 is a valid s5 frame code for (kind, tu, tl, s5_d_push)
static bool valid_s5_r(bool is_q, int tu, int tl, int s5_d, int r31) {
    if (r31 < 0 || r31 >= 5000) return false;
    bool allow_kd1 = is_q && (tl == 0);
    int kd1 = r31 / 2500;
    if (kd1 && !allow_kd1) return false;
    int r0 = r31 % 625;
    int fu = (r31 / 625) & 1, fl = (r31 / 1250) & 1;
    int T = (s5_d < 32);
    int S = (T ? 8 : 48) + s5_d % 8;
    if (fu && (!tu || S == 53)) return false;
    if (fl && (!tl || S == 13)) return false;
    for (int j = 0; j < 4; j++) {
        int v = dig(r0, j);
        int side = j / 2;
        if ((side == 0 && tu == j + 1) || (side == 1 && tl == (j - 2) + 1)) {
            if (v != 0 && v != 2) return false;
        }
        if ((HOME[j] ^ 8) == S && v < 2) return false;
    }
    return true;
}

// ============================================================================
// MODE 3K: 3 moving knights (37 empty slots) for the 51 omitted reserved diags!
// ============================================================================
struct Cfg3K {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    B adj[37], ok[2], block[2][10];
    int kd1_partner;
    B board(int u) const { return bit(slot[pa37[u]]) | bit(slot[pb37[u]]); }
};

static JobOut run_3k(const Job& jb) {
    JobOut out;
    out.jb = jb;
    bool is_q = (jb.kind == 'Q');
    bool allow_kd1 = is_q && (jb.tl == 0);
    bool allow_fu = (jb.tu != 0);
    bool allow_fl = (jb.tl != 0);

    int X = jb.X, Y = jb.Y;
    int A = (Y < 32) ? 1 : 0;
    int d_push = jb.d_push;
    int T = (d_push < 32) ? 1 : 0;
    int S_push = (T ? 8 : 48) + d_push % 8;
    assert(S_push != X && S_push != (A ? Y - 8 : Y + 8));

    int x_wing = -1;
    for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) == X) x_wing = j;
    // All 51 omitted sweeps have X in {a2, h2, f2, a7, h7, f7} and reserved!
    if (x_wing >= 0) {
        int side = x_wing / 2;
        assert((side == 0 && jb.tu == x_wing + 1) || (side == 1 && jb.tl == (x_wing - 2) + 1));
    } else {
        assert((X == 53 && jb.tu != 0) || (X == 13 && jb.tl != 0));
    }

    int s_wing = -1;
    for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) == S_push) s_wing = j;

    B req_sq = req_sq_mask(jb.tu, jb.tl, d_push);

    const unordered_set<S5Key, S5Hash>* s5_bad = nullptr;
    {
        auto it = S5_BAD.find({jb.kind, jb.tu, jb.tl, d_push});
        if (it != S5_BAD.end()) s5_bad = &it->second;
    }
    auto is_s5_good = [&](int r31, B u31, B l31) -> bool {
        assert(__builtin_popcountll(u31) == 2 && __builtin_popcountll(l31) == 2 && !(u31 & l31));
        if ((u31 | l31) & req_sq) return false;
        int lk = is_q ? (4 - r31 / 2500) : 4;
        if ((u31 & jump_sq[lk]) || (l31 & jump_sq[60])) return false;
        if (s5_bad && s5_bad->count({r31, u31, l31})) return false;
        return true;
    };

    // Enumerate valid 30-piece frames!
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
        if (x_wing >= 0 && dv[x_wing] != 2) continue;
        if (s_wing >= 0 && dv[s_wing] < 2) continue;
        if (fu && (X == 53 || S_push == 53)) continue;
        if (fl && (X == 13 || S_push == 13)) continue;
        int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
        indexof[r] = M;
        raw[M++] = r;
    }
    out.frames = M;

    vector<Cfg3K> w(M);
    for (int m = 0; m < M; m++) {
        Cfg3K& o = w[m];
        memset(&o, 0, sizeof(o));
        fill(o.sq2slot, o.sq2slot + 64, -1);
        o.kd1_partner = -1;
        int r = raw[m];
        int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        int lking = is_q ? (4 - kd1) : 4;

        B fixed = bit(lking) | bit(60) | bit(2) | bit(58) | bit(59) | bit(61) | bit(is_q ? 5 : 3);
        B pawns = (0x00ff00000000ff00ULL ^ bit(X) ^ bit(S_push)) | bit(Y) | bit(d_push);
        for (int j = 0; j < 4; j++) {
            if (j != x_wing && j != s_wing && dv[j] >= 2) {
                pawns ^= bit(HOME[j] ^ 8);
                pawns |= bit(HOME[j] ^ 16);
                o.mask |= 1 << j;
            }
        }
        if (fu) { pawns ^= bit(53); pawns |= bit(45); o.mask |= 1 << 4; }
        if (fl) { pawns ^= bit(13); pawns |= bit(21); o.mask |= 1 << 5; }

        B rooks = 0;
        for (int j = 0; j < 4; j++) {
            int rq = rook_sq(j, dv[j]);
            assert(!((fixed | pawns | rooks) & bit(rq)));
            rooks |= bit(rq);
        }
        B room = ~(fixed | pawns | rooks);
        assert(__builtin_popcountll(room) == 37);
        int ns = 0;
        B rm = room;
        while (rm) {
            int sq = pop(rm);
            o.slot[ns] = sq;
            o.sq2slot[sq] = ns;
            ns++;
        }
        assert(ns == 37);

        auto edge = [&](int side, int rr, int sq_need) {
            int di = indexof[rr];
            assert(di >= 0);
            int sl = o.sq2slot[sq_need];
            assert(sl >= 0);
            int k = o.n[side]++;
            assert(k < 10);
            o.next[side][k] = di;
            o.block[side][k] = bit(sl);
        };

        for (int j = 0; j < 4; j++) {
            int h = HOME[j], v = dv[j], k = MULT[j], side = j / 2;
            bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
            if (j != x_wing && j != s_wing && v < 2) {
                edge(side, r + 2 * k, h ^ 16);
            }
            if (!reserved) {
                if (v == 0 || v == 2) edge(side, r + k, h ^ 1);
                if (v == 1 || v == 3) edge(side, r - k, h);
                if (v == 2) edge(side, r + 2 * k, h ^ 8);
                if (v == 4) edge(side, r - 2 * k, h);
            }
        }
        if (!fu && allow_fu && X != 53 && S_push != 53) edge(0, r + 625, 45);
        if (!fl && allow_fl && X != 13 && S_push != 13) edge(1, r + 1250, 21);

        if (allow_kd1) {
            o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
            assert(o.kd1_partner >= 0);
        }

        for (int i = 0; i < 37; i++) {
            int sq = o.slot[i];
            for (int j = 0; j < 37; j++) if (jump_sq[sq] & bit(o.slot[j])) o.adj[i] |= bit(j);
            if (!(jump_sq[lking] & bit(sq))) o.ok[0] |= bit(i);
            if (!(jump_sq[60] & bit(sq))) o.ok[1] |= bit(i);
        }
    }

    // Notice slot ordering in Mode 3K can vary across frames `m`!
    // Wait: we must translate (u, v) by SQUARE bitboards across frame transitions `m -> mm`!
    // EVEN CLEANER: in Mode 3K, keep a helper `map_state(o, o2, u, v)` or precompute slot map `smap[m][edge]`!
    // Actually, for EVERY frame transition `m -> mm`, AT MOST ONE square changes in `room` (the moving rook or pawn or king)!
    // And in Mode 3K, `occ & block` guarantees NO knight occupies the changed square, so ALL 3 knight squares are in BOTH `o.slot` and `o2.slot`!
    // Let's write a fast inline remap via `o2.sq2slot[o.slot[i]]` (3 array lookups — takes 2 nanoseconds!).

    vector<uint64_t> seen(((int64_t)M * V37 + 63) / 64, 0);
    auto mark = [&](int64_t p) -> bool {
        uint64_t& x = seen[p >> 6];
        uint64_t msk = 1ULL << (p & 63);
        if (x & msk) return false;
        x |= msk;
        return true;
    };
    auto has = [&](int64_t p) -> bool { return (seen[p >> 6] >> (p & 63)) & 1; };
    auto pos = [&](int m, int t, int u, int v) -> int64_t {
        return (int64_t)m * V37 + (int64_t)t * K37 * 37 + (int64_t)u * 37 + v;
    };

    // SEEDING from s5 at exact single turn!
    for (int m = 0; m < M; m++) {
        const Cfg3K& o = w[m];
        int r = raw[m];
        int r31 = r - (x_wing >= 0 ? 2 * MULT[x_wing] : 0);
        assert(valid_s5_r(is_q, jb.tu, jb.tl, d_push, r31));
        int x_sl = o.sq2slot[X];
        assert(x_sl >= 0);

        B req_sl = 0;
        { B tmp = req_sq; while (tmp) { int sq = pop(tmp); if (o.sq2slot[sq] >= 0) req_sl |= bit(o.sq2slot[sq]); } }
        B seed_ban = req_sl | bit(x_sl);

        // Precompute reversible rook predecessors of side (1-A) in B31 (for A == T)
        int prev_r31[4], prev_rsq[4], npr = 0;
        if (A == T) {
            int opp = 1 - A;
            for (int j = 2 * opp; j < 2 * opp + 2; j++) {
                if ((opp == 0 && jb.tu == j + 1) || (opp == 1 && jb.tl == (j - 2) + 1)) continue;
                int v = dig(r31, j), k = MULT[j];
                auto try_prev = [&](int nv) {
                    int nr = r31 + (nv - v) * k;
                    if (!valid_s5_r(is_q, jb.tu, jb.tl, d_push, nr)) return;
                    int sq = rook_sq(j, nv);
                    if (sq == X || sq == Y || (req_sq & bit(sq))) return;
                    prev_r31[npr] = nr; prev_rsq[npr] = sq; npr++;
                };
                if (v == 0) try_prev(1);
                else if (v == 1) try_prev(0);
                else if (v == 2) { try_prev(3); try_prev(4); }
                else if (v == 3) try_prev(2);
                else if (v == 4) try_prev(2);
            }
        }

        // Precompute empty non-X non-req squares in B31 for knight jump retraction of side (1-A)
        B b31_free_base = 0;
        for (int i = 0; i < 37; i++) {
            int sq = o.slot[i];
            if (sq != X && !(req_sq & bit(sq))) b31_free_base |= bit(sq);
        }
        int lking = is_q ? (4 - r / 2500) : 4;
        B opp_safe_sq = ~jump_sq[(1 - A) ? 60 : lking];

        for (int u = 0; u < K37; u++) {
            B pm = pairmask37[u];
            if ((pm & seed_ban) || (pm & ~o.ok[A])) continue;
            B pair_bb = o.board(u);
            for (int v = 0; v < 37; v++) {
                if ((pm & bit(v)) || (seed_ban & bit(v)) || !(o.ok[1 - A] & bit(v))) continue;
                int vsq = o.slot[v];
                B sing_bb = bit(vsq);
                B u31 = A ? (sing_bb | bit(Y)) : pair_bb;
                B l31 = A ? pair_bb : (sing_bb | bit(Y));
                if (A != T) {
                    if (is_s5_good(r31, u31, l31)) {
                        if (mark(pos(m, T, u, v))) out.seeds++;
                    }
                } else {
                    bool ok = false;
                    B occ31 = u31 | l31;
                    // 1) Unreserved rook predecessor of side (1-A)
                    for (int ri = 0; ri < npr; ri++) {
                        if (occ31 & bit(prev_rsq[ri])) continue;
                        if (is_s5_good(prev_r31[ri], u31, l31)) { ok = true; break; }
                    }
                    // 2) Ke1 <-> Kd1 predecessor (if 1-A == 1 and allow_kd1)
                    if (!ok && (1 - A) == 1 && allow_kd1) {
                        int kd1 = r31 / 2500;
                        int other_k = 4 - (1 - kd1);
                        if (!(occ31 & bit(other_k)) && !(u31 & jump_sq[other_k])) {
                            int nr = kd1 ? (r31 - 2500) : (r31 + 2500);
                            if (is_s5_good(nr, u31, l31)) ok = true;
                        }
                    }
                    // 3) Knight jump predecessor of side (1-A) (either vsq OR victim knight on Y!)
                    if (!ok) {
                        B avail = b31_free_base & ~occ31 & opp_safe_sq;
                        for (int ksq : {vsq, Y}) {
                            B cands = jump_sq[ksq] & avail;
                            while (cands) {
                                int psq = pop(cands);
                                B u31p = u31, l31p = l31;
                                if (1 - A == 0) u31p = (u31 ^ bit(ksq)) | bit(psq);
                                else l31p = (l31 ^ bit(ksq)) | bit(psq);
                                if (is_s5_good(r31, u31p, l31p)) { ok = true; break; }
                            }
                            if (ok) break;
                        }
                    }
                    if (ok) {
                        if (mark(pos(m, 1 - T, u, v))) out.seeds++;
                    }
                }
            }
        }
    }

    int slider_side = unlocked_slider_side(is_q, d_push);

    // BFS across mask = 0..63!
    long long total_reached = 0;
    for (int mask = 0; mask < 64; mask++) {
        deque<int64_t> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V37, end = base + V37;
            for (int64_t p = base; p < end; ) {
                if ((p & 63) == 0 && p + 64 <= end && seen[p >> 6] == 0) { p += 64; continue; }
                if (has(p)) q.push_back(p);
                p++;
            }
        }
        while (!q.empty()) {
            int64_t p = q.front(); q.pop_front();
            total_reached++;
            int m = (int)(p / V37);
            int rem = (int)(p - (int64_t)m * V37);
            int t = rem / (K37 * 37);
            int rem2 = rem - t * (K37 * 37);
            int u = rem2 / 37, v = rem2 % 37;
            const Cfg3K& o = w[m];
            B occ = pairmask37[u] | bit(v);

            auto push_transition = [&](int mm, int nt, int s1, int s2, int sv) {
                const Cfg3K& o2 = w[mm];
                int n1 = o2.sq2slot[s1], n2 = o2.sq2slot[s2], nv = o2.sq2slot[sv];
                assert(n1 >= 0 && n2 >= 0 && nv >= 0 && n1 != n2 && n1 != nv && n2 != nv);
                int nu = pid37[n1][n2];
                int64_t np = pos(mm, nt, nu, nv);
                if (mark(np)) {
                    if (o2.mask == mask) q.push_back(np);
                    else assert(o2.mask > mask);
                }
            };

            if (t == A) {
                for (int x : {pa37[u], pb37[u]}) {
                    B dest = o.adj[x] & o.ok[t] & ~occ;
                    int other = x ^ pa37[u] ^ pb37[u];
                    while (dest) {
                        int64_t np = pos(m, 1 - t, pid37[other][pop(dest)], v);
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
            if (t == 1 && o.kd1_partner >= 0) {
                int kd1 = raw[m] / 2500;
                int kdest_sq = 4 - (1 - kd1);
                int ksl = o.sq2slot[kdest_sq];
                assert(ksl >= 0);
                if (!(occ & bit(ksl))) {
                    int mm = o.kd1_partner;
                    B u_bb = A ? bit(o.slot[v]) : o.board(u);
                    if (!(u_bb & jump_sq[kdest_sq])) {
                        push_transition(mm, 0, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
                    }
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                push_transition(o.next[t][j], 1 - t, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
            }
            // 3-ply slider shuttle unlocked by D (when S_push is vacant!)
            if (t == slider_side) {
                int s_sl = o.sq2slot[S_push];
                if (s_sl >= 0 && !(occ & bit(s_sl))) {
                    int opp = 1 - t;
                    B ban_s = occ | bit(s_sl);
                    if (opp == A) {
                        for (int x : {pa37[u], pb37[u]}) {
                            B dest = o.adj[x] & o.ok[opp] & ~ban_s;
                            int other = x ^ pa37[u] ^ pb37[u];
                            while (dest) {
                                int64_t np = pos(m, opp, pid37[other][pop(dest)], v);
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
                    if (opp == 1 && o.kd1_partner >= 0) {
                        int kd1 = raw[m] / 2500;
                        int kdest_sq = 4 - (1 - kd1);
                        int ksl = o.sq2slot[kdest_sq];
                        if (ksl >= 0 && !(ban_s & bit(ksl))) {
                            int mm = o.kd1_partner;
                            B u_bb = A ? bit(o.slot[v]) : o.board(u);
                            if (!(u_bb & jump_sq[kdest_sq])) {
                                push_transition(mm, opp, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
                            }
                        }
                    }
                    for (int j = 0; j < o.n[opp]; j++) if (!(ban_s & o.block[opp][j])) {
                        push_transition(o.next[opp][j], opp, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
                    }
                }
            }
        }
    }
    out.reached = total_reached;

    // Scan ALL valid targets at target_turn = 1 - T!
    int target_turn = 1 - T;
    for (int m = 0; m < M; m++) {
        const Cfg3K& o = w[m];
        B req_sl = 0;
        { B tmp = req_sq; while (tmp) { int sq = pop(tmp); if (o.sq2slot[sq] >= 0) req_sl |= bit(o.sq2slot[sq]); } }
        for (int u = 0; u < K37; u++) {
            B pm = pairmask37[u];
            if ((pm & req_sl) || (pm & ~o.ok[A])) continue;
            for (int v = 0; v < 37; v++) {
                if ((pm & bit(v)) || (req_sl & bit(v)) || !(o.ok[1 - A] & bit(v))) continue;
                out.cands++;
                if (!has(pos(m, target_turn, u, v))) {
                    out.miss++;
                    if (out.err_lines.size() < 500) {
                        B u_bb = A ? bit(o.slot[v]) : o.board(u);
                        B l_bb = A ? o.board(u) : bit(o.slot[v]);
                        out.err_lines.push_back(
                            "3K " + string(1, jb.kind) + to_string(jb.tu) + to_string(jb.tl) + " "
                            + to_string(X) + " " + to_string(Y) + " " + to_string(d_push) + " "
                            + to_string(raw[m]) + " " + to_string(u_bb) + " " + to_string(l_bb));
                    }
                }
            }
        }
    }
    return out;
}

// ============================================================================
// MODE 2K: 2 moving knights (36 empty slots) + 1 fixed trapped knight on C (color z)!
// Handles:
//   - mode 1: 27 unreserved corner-trapped home-edge diagonals (z in {0,1})
//   - mode 2: Q02/Q12/Q22 c2xb3 (U=a1) & B02/B12/B22 g2xh3 (U=g1) for all D != b3-b4/h3-h4
//   - mode 3: Q02/Q12/Q22 c2xb3+b3-b4 (U=a1) via s5(c2-c3)+c3xb4 & B02/B12/B22 g2xh3+h3-h4 (U=g1) via s5(g2-g3)+g3xh4
// ============================================================================
struct Cfg2K {
    B room = 0, ok[2] = {0, 0};
    int n[2] = {0, 0}, next[2][10], block_sq[2][10], mask = 0;
    int kd1_partner = -1;
};

static JobOut run_2k(const Job& jb) {
    JobOut out;
    out.jb = jb;
    bool is_q = (jb.kind == 'Q');
    bool allow_kd1 = is_q && (jb.tl == 0);
    bool allow_fu = (jb.tu != 0);
    bool allow_fl = (jb.tl != 0);

    int X = jb.X, Y = jb.Y, C = jb.C, z = jb.z;
    int A = (Y < 32) ? 1 : 0;
    int d_push = jb.d_push; // For mode 3: d_push is 18 (c2-c3) or 22 (g2-g3); actual pawn lands on Y+8!
    int T = (d_push < 32) ? 1 : 0;
    int S_push = (T ? 8 : 48) + d_push % 8;
    int first = A, second = 1 - z;

    int x_wing = -1, s_wing = -1;
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == X) x_wing = j;
        if ((HOME[j] ^ 8) == S_push) s_wing = j;
    }

    B req_sq = (jb.mode == 3) ? bit(Y) : req_sq_mask(jb.tu, jb.tl, d_push);
    // Note for mode 3 (c2xb3+b3-b4 or g2xh3+h3-h4):
    //   After b3-b4, b3 (=Y) MUST be empty! (And in s5(c2-c3), req_sq_s5 = bit(X) [c2 empty]!)
    B req_sq_s5 = req_sq_mask(jb.tu, jb.tl, d_push);

    const unordered_set<S5Key, S5Hash>* s5_bad = nullptr;
    {
        auto it = S5_BAD.find({jb.kind, jb.tu, jb.tl, d_push});
        if (it != S5_BAD.end()) s5_bad = &it->second;
    }
    auto is_s5_good = [&](int r31, B u31, B l31) -> bool {
        assert(__builtin_popcountll(u31) == 2 && __builtin_popcountll(l31) == 2 && !(u31 & l31));
        if ((u31 | l31) & req_sq_s5) return false;
        int lk = is_q ? (4 - r31 / 2500) : 4;
        if ((u31 & jump_sq[lk]) || (l31 & jump_sq[60])) return false;
        if (s5_bad && s5_bad->count({r31, u31, l31})) return false;
        return true;
    };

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
        if (jb.mode == 1) {
            // Corner trapped on C = HOME[x_wing]: rook MUST be on HOME[x_wing]^1, pawn moved -> dv[x_wing] == 3!
            assert(x_wing >= 0);
            if (dv[x_wing] != 3) continue;
        } else if (jb.mode == 2 || jb.mode == 3) {
            // Q*2 c2xb3 (C=a1=0): Ra1 must NOT be on a1 -> dv[2] in {1, 3, 4}!
            // B*2 g2xh3 (C=g1=6): Rh1 reserved on h1 -> dv[3] in {0, 2} (already enforced by tl==2)!
            if (C == 0 && (dv[2] == 0 || dv[2] == 2)) continue;
            if (C == 6 && (dv[3] == 1 || dv[3] == 3)) continue;
            // In mode 2/3, Y=b3(17) or Y=h3(23): if Y==h3 (g2xh3), h2-h3 CANNOT step (dv[3] < 2)!
            if (Y == 23 && dv[3] >= 2) continue;
        }
        if (jb.mode != 3) {
            if (s_wing >= 0 && dv[s_wing] < 2) continue;
            if (fu && S_push == 53) continue;
            if (fl && S_push == 13) continue;
        }
        // Check C does not collide with any rook or pawn (done via assertions below too)
        int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
        indexof[r] = M;
        raw[M++] = r;
    }
    out.frames = M;

    vector<Cfg2K> w(M);
    for (int m = 0; m < M; m++) {
        Cfg2K& o = w[m];
        int r = raw[m];
        int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        int lking = is_q ? (4 - kd1) : 4;

        B fixed = bit(lking) | bit(60) | bit(2) | bit(58) | bit(59) | bit(61) | bit(is_q ? 5 : 3) | bit(C);
        B pawns;
        if (jb.mode == 3) {
            // Pawn from X captured onto Y then pushed to Y+8!
            pawns = (0x00ff00000000ff00ULL ^ bit(X)) | bit(Y + 8);
        } else {
            pawns = (0x00ff00000000ff00ULL ^ bit(X) ^ bit(S_push)) | bit(Y) | bit(d_push);
        }
        for (int j = 0; j < 4; j++) {
            bool is_xw = (jb.mode == 1 && j == x_wing);
            bool is_sw = (jb.mode != 3 && j == s_wing);
            if (!is_xw && !is_sw && dv[j] >= 2) {
                pawns ^= bit(HOME[j] ^ 8);
                pawns |= bit(HOME[j] ^ 16);
                o.mask |= 1 << j;
            }
        }
        if (fu) { pawns ^= bit(53); pawns |= bit(45); o.mask |= 1 << 4; }
        if (fl) { pawns ^= bit(13); pawns |= bit(21); o.mask |= 1 << 5; }

        B rooks = 0;
        for (int j = 0; j < 4; j++) {
            int rq = rook_sq(j, dv[j]);
            assert(!((fixed | pawns | rooks) & bit(rq)));
            rooks |= bit(rq);
        }
        o.room = ~(fixed | pawns | rooks);
        assert(__builtin_popcountll(o.room) == 36);
        assert(!(jump_sq[z ? 60 : lking] & bit(C)));
        o.ok[0] = o.room & ~jump_sq[lking];
        o.ok[1] = o.room & ~jump_sq[60];

        auto edge = [&](int side, int rr, int to_sq) {
            int di = indexof[rr];
            if (di < 0) return; // e.g., moving Ra1 onto C=a1 is blocked by C!
            if (to_sq == C) return;
            int k = o.n[side]++;
            assert(k < 10);
            o.next[side][k] = di;
            o.block_sq[side][k] = to_sq;
        };

        for (int j = 0; j < 4; j++) {
            if (jb.mode == 1 && j == x_wing) continue; // rook stuck on H[j]^1
            int h = HOME[j], v = dv[j], k = MULT[j], side = j / 2;
            bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
            bool is_sw = (jb.mode != 3 && j == s_wing);
            if (!is_sw && v < 2 && (h ^ 16) != Y) {
                edge(side, r + 2 * k, h ^ 16);
            }
            if (!reserved) {
                if (v == 0 || v == 2) edge(side, r + k, h ^ 1);
                if (v == 1 || v == 3) edge(side, r - k, h);
                if (v == 2) edge(side, r + 2 * k, h ^ 8);
                if (v == 4) edge(side, r - 2 * k, h);
            }
        }
        if (!fu && allow_fu && (jb.mode == 3 || S_push != 53)) edge(0, r + 625, 45);
        if (!fl && allow_fl && (jb.mode == 3 || S_push != 13)) edge(1, r + 1250, 21);

        if (allow_kd1) {
            o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
            assert(o.kd1_partner >= 0);
        }
    }

    auto key2k = [&](int m, int t, int x, int y) -> int {
        return (((m << 1) | t) << 12) | (x << 6) | y;
    };
    vector<uint8_t> seen((size_t)M * 8192, 0);
    auto add2k = [&](int m, int t, int x, int y, vector<int>& q, int cur_mask) {
        int k = key2k(m, t, x, y);
        if (!seen[k]) {
            seen[k] = 1;
            if (w[m].mask == cur_mask) q.push_back(k);
        }
    };

    // SEEDING from s5 at EXACT single turn!
    for (int m = 0; m < M; m++) {
        const Cfg2K& o = w[m];
        int r = raw[m];
        int r31 = (jb.mode == 1) ? (r - 2 * MULT[x_wing]) : r;
        assert(valid_s5_r(is_q, jb.tu, jb.tl, d_push, r31));
        int lking = is_q ? (4 - r / 2500) : 4;

        // Precompute reversible rook predecessors of side (1-A) in B31 (for A == T, including mode 3!)
        int prev_r31[4], prev_rsq[4], npr = 0;
        if (A == T) {
            int opp = 1 - A;
            for (int j = 2 * opp; j < 2 * opp + 2; j++) {
                if ((opp == 0 && jb.tu == j + 1) || (opp == 1 && jb.tl == (j - 2) + 1)) continue;
                int v = dig(r31, j), k = MULT[j];
                auto try_prev = [&](int nv) {
                    int nr = r31 + (nv - v) * k;
                    if (!valid_s5_r(is_q, jb.tu, jb.tl, d_push, nr)) return;
                    int sq = rook_sq(j, nv);
                    int cap_sq = (jb.mode == 3) ? (Y + 8) : Y;
                    int src_sq = (jb.mode == 3) ? (X + 8) : X;
                    if (sq == C || sq == cap_sq || sq == src_sq || (req_sq_s5 & bit(sq))) return;
                    prev_r31[npr] = nr; prev_rsq[npr] = sq; npr++;
                };
                if (v == 0) try_prev(1);
                else if (v == 1) try_prev(0);
                else if (v == 2) { try_prev(3); try_prev(4); }
                else if (v == 3) try_prev(2);
                else if (v == 4) try_prev(2);
            }
        }

        int cap_sq = (jb.mode == 3) ? (Y + 8) : Y;
        int src_sq = (jb.mode == 3) ? (X + 8) : X; // Pawn origin in B31 (c3 or g3 for mode 3; X for mode 1/2!)
        B seed_ban = req_sq_s5 | bit(src_sq);
        // For mode 3: s5(c2-c3) has pawn on c3 (src_sq), so c3 must be empty in B30 AND c2 (req_sq_s5) empty in B30!
        // Note: in B30 of mode 3, Y=b3 is empty (no pawn on b3), and in B31 of mode 3, b3 IS ALSO EMPTY (available for Na1->b3!).
        B b31_empty_base = (o.room | bit(cap_sq)) & ~bit(src_sq) & ~req_sq_s5;
        B opp_safe_sq = ~jump_sq[(1 - A) ? 60 : lking];

        B xset = o.ok[first] & ~seed_ban;
        while (xset) {
            int x = pop(xset);
            B yset = o.ok[second] & ~(seed_ban | bit(x));
            while (yset) {
                int y = pop(yset);
                B u31 = 0, l31 = 0;
                (z ? l31 : u31) |= bit(C);
                (first ? l31 : u31) |= bit(x);
                (second ? l31 : u31) |= bit(y);
                ((1 - A) ? l31 : u31) |= bit(cap_sq);

                if (A != T) {
                    assert(jb.mode != 3);
                    if (is_s5_good(r31, u31, l31)) {
                        int k = key2k(m, T, x, y);
                        if (!seen[k]) { seen[k] = 1; out.seeds++; }
                    }
                } else {
                    bool ok = false;
                    B occ31 = u31 | l31;
                    // 1) Unreserved rook predecessor of side (1-A)
                    for (int ri = 0; ri < npr; ri++) {
                        if (occ31 & bit(prev_rsq[ri])) continue;
                        if (is_s5_good(prev_r31[ri], u31, l31)) { ok = true; break; }
                    }
                    // 2) Ke1 <-> Kd1 predecessor
                    if (!ok && (1 - A) == 1 && allow_kd1) {
                        int kd1 = r31 / 2500;
                        int other_k = 4 - (1 - kd1);
                        if (!(occ31 & bit(other_k)) && !(u31 & jump_sq[other_k])) {
                            int nr = kd1 ? (r31 - 2500) : (r31 + 2500);
                            if (is_s5_good(nr, u31, l31)) ok = true;
                        }
                    }
                    // 3) Knight jump predecessor of side (1-A) in B31 (BOTH knights of side 1-A!)
                    if (!ok) {
                        B opp_kns = (1 - A) ? l31 : u31;
                        B avail = b31_empty_base & ~occ31 & opp_safe_sq;
                        B tk = opp_kns;
                        while (tk && !ok) {
                            int ksq = pop(tk);
                            B cands = jump_sq[ksq] & avail;
                            while (cands) {
                                int psq = pop(cands);
                                B u31p = u31, l31p = l31;
                                if (1 - A == 0) u31p = (u31 ^ bit(ksq)) | bit(psq);
                                else l31p = (l31 ^ bit(ksq)) | bit(psq);
                                if (is_s5_good(r31, u31p, l31p)) { ok = true; break; }
                            }
                        }
                    }
                    if (ok) {
                        int k = key2k(m, 1 - T, x, y);
                        if (!seen[k]) { seen[k] = 1; out.seeds++; }
                    }
                }
            }
        }
    }

    int slider_side = (jb.mode == 3) ? -1 : unlocked_slider_side(is_q, d_push);
    // Note: in mode 3 (c2xb3+b3-b4 in Q*2 or g2xh3+h3-h4 in B*2), c2 has Qd1 gone, g2 has Bf1 gone -> no slider!

    long long total_reached = 0;
    vector<int> q;
    for (int mask = 0; mask < 64; mask++) {
        q.clear();
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int base = m * 8192;
            for (int off = 0; off < 8192; off++) if (seen[base + off]) q.push_back(base + off);
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            total_reached++;
            int k = q[qi];
            int y = k & 63, x = (k >> 6) & 63, t = (k >> 12) & 1, m = k >> 13;
            const Cfg2K& o = w[m];
            B occ = bit(x) | bit(y);

            if (t == first) {
                B a = jump_sq[x] & o.ok[t] & ~occ;
                while (a) add2k(m, 1 - t, pop(a), y, q, mask);
            }
            if (t == second) {
                B a = jump_sq[y] & o.ok[t] & ~occ;
                while (a) add2k(m, 1 - t, x, pop(a), q, mask);
            }
            if (t == 1 && o.kd1_partner >= 0) {
                int kd1 = raw[m] / 2500;
                int kdest = 4 - (1 - kd1);
                if (!(occ & bit(kdest))) {
                    int mm = o.kd1_partner;
                    if ((w[mm].ok[first] & bit(x)) && (w[mm].ok[second] & bit(y)))
                        add2k(mm, 0, x, y, q, mask);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & bit(o.block_sq[t][j]))) {
                add2k(o.next[t][j], 1 - t, x, y, q, mask);
            }
            // 3-ply slider shuttle unlocked by D (when S_push is vacant!)
            if (t == slider_side && (o.room & bit(S_push)) && !(occ & bit(S_push))) {
                int opp = 1 - t;
                B ban_s = occ | bit(S_push);
                if (opp == first) {
                    B a = jump_sq[x] & o.ok[opp] & ~ban_s;
                    while (a) add2k(m, opp, pop(a), y, q, mask);
                }
                if (opp == second) {
                    B a = jump_sq[y] & o.ok[opp] & ~ban_s;
                    while (a) add2k(m, opp, x, pop(a), q, mask);
                }
                if (opp == 1 && o.kd1_partner >= 0) {
                    int kd1 = raw[m] / 2500;
                    int kdest = 4 - (1 - kd1);
                    if (!(ban_s & bit(kdest))) {
                        int mm = o.kd1_partner;
                        if ((w[mm].ok[first] & bit(x)) && (w[mm].ok[second] & bit(y)))
                            add2k(mm, opp, x, y, q, mask);
                    }
                }
                for (int j = 0; j < o.n[opp]; j++) if (!(ban_s & bit(o.block_sq[opp][j]))) {
                    add2k(o.next[opp][j], opp, x, y, q, mask);
                }
            }
        }
    }
    out.reached = total_reached;

    int target_turn = 1 - T;
    for (int m = 0; m < M; m++) {
        const Cfg2K& o = w[m];
        B xset = o.ok[first] & ~req_sq;
        while (xset) {
            int x = pop(xset);
            B yset = o.ok[second] & ~(req_sq | bit(x));
            while (yset) {
                int y = pop(yset);
                // When first == second, avoid double counting unordered pair? Wait: check BOTH (x,y) and (y,x)
                // or enforce x < y when first == second! Enforcing x < y is cleaner and exact!
                if (first == second && x > y) continue;
                out.cands++;
                if (!seen[key2k(m, target_turn, x, y)] && !(first == second && seen[key2k(m, target_turn, y, x)])) {
                    out.miss++;
                    if (out.err_lines.size() < 500) {
                        out.err_lines.push_back(
                            "2K" + to_string(jb.mode) + " " + string(1, jb.kind) + to_string(jb.tu) + to_string(jb.tl)
                            + " " + to_string(X) + " " + to_string(Y) + " " + to_string(d_push)
                            + " " + to_string(C) + " " + to_string(z) + " " + to_string(raw[m])
                            + " " + to_string(x) + " " + to_string(y));
                    }
                }
            }
        }
    }
    return out;
}

int main() {
    double t0 = omp_get_wtime();
    init_global("/Users/computer/checkmate-work/tracks/t30_branchI_close/s5_bad_table.txt");

    struct Tag { char kind; int tu, tl; };
    vector<Tag> tags = {
        {'Q',0,1}, {'Q',0,2}, {'Q',1,0}, {'Q',1,1}, {'Q',1,2}, {'Q',2,0}, {'Q',2,1}, {'Q',2,2},
        {'B',0,2}, {'B',1,2}, {'B',2,2}
    };

    vector<Job> jobs;
    int n3k = 0, n2k_c = 0, n2k_t = 0, n2k_ta = 0;

    for (auto t : tags) {
        // Collect all valid s5 d_push values for this tag!
        vector<int> pushes;
        for (int dp = 16; dp < 48; dp++) {
            if (!is_opening_step(t.tu, t.tl, dp)) pushes.push_back(dp);
        }

        // 1) Mode 3K: ALL omitted pawn31 reserved home diagonals for this tag!
        vector<pair<int, int>> omit_diags;
        if (t.tl == 1) omit_diags.push_back({8, 17});  // a2xb3
        if (t.tl == 2) omit_diags.push_back({15, 22}); // h2xg3
        if (t.tl != 0) { omit_diags.push_back({13, 20}); omit_diags.push_back({13, 22}); } // f2xe3, f2xg3
        if (t.tu == 1) omit_diags.push_back({48, 41}); // a7xb6
        if (t.tu == 2) omit_diags.push_back({55, 46}); // h7xg6
        if (t.tu != 0) { omit_diags.push_back({53, 44}); omit_diags.push_back({53, 46}); } // f7xe6, f7xg6

        for (auto [X, Y] : omit_diags) {
            int A = (Y < 32);
            int blk_S = A ? (Y - 8) : (Y + 8);
            for (int dp : pushes) {
                int S = ((dp < 32) ? 8 : 48) + dp % 8;
                if (S == X || S == blk_S) continue;
                jobs.push_back({0, t.kind, t.tu, t.tl, X, Y, dp, -1, -1});
                n3k++;
            }
        }

        // 2) Mode 2K-Corner: ALL unreserved home-edge diagonals!
        struct EdgeSpec { int X, Y, C, res_side, res_val; };
        vector<EdgeSpec> edges = {
            {8, 17, 0, 1, 1},   // a2xb3, C=a1, reserved if tl==1
            {15, 22, 7, 1, 2},  // h2xg3, C=h1, reserved if tl==2
            {48, 41, 56, 0, 1}, // a7xb6, C=a8, reserved if tu==1
            {55, 46, 63, 0, 2}, // h7xg6, C=h8, reserved if tu==2
        };
        for (auto e : edges) {
            bool reserved = (e.res_side == 0) ? (t.tu == e.res_val) : (t.tl == e.res_val);
            if (reserved) continue;
            int A = (e.Y < 32);
            int blk_S = A ? (e.Y - 8) : (e.Y + 8);
            for (int dp : pushes) {
                int S = ((dp < 32) ? 8 : 48) + dp % 8;
                if (S == e.X || S == blk_S) continue;
                for (int z : {0, 1}) {
                    jobs.push_back({1, t.kind, t.tu, t.tl, e.X, e.Y, dp, e.C, z});
                    n2k_c++;
                }
            }
        }

        // 3) Mode 2K-Trap & 2K-Trap-Adv: Q*2 c2xb3 (U=a1) and B*2 g2xh3 (U=g1)!
        if (t.kind == 'Q' && t.tl == 2) {
            int X = 10, Y = 17, C = 0, z = 0; // c2xb3, U=a1
            for (int dp : pushes) {
                int S = ((dp < 32) ? 8 : 48) + dp % 8;
                if (S == X || S == 9) continue; // c2 already moved, b2 blocked by b3
                jobs.push_back({2, t.kind, t.tu, t.tl, X, Y, dp, C, z});
                n2k_t++;
            }
            // Displaced pawn advance b3-b4 via s5(c2-c3, d=18) + c3xb4!
            jobs.push_back({3, t.kind, t.tu, t.tl, X, Y, 18, C, z});
            n2k_ta++;
        }
        if (t.kind == 'B' && t.tl == 2) {
            int X = 14, Y = 23, C = 6, z = 0; // g2xh3, U=g1
            for (int dp : pushes) {
                int S = ((dp < 32) ? 8 : 48) + dp % 8;
                if (S == X || S == 15) continue; // g2 already moved, h2 blocked by h3
                jobs.push_back({2, t.kind, t.tu, t.tl, X, Y, dp, C, z});
                n2k_t++;
            }
            // Displaced pawn advance h3-h4 via s5(g2-g3, d=22) + g3xh4!
            jobs.push_back({3, t.kind, t.tu, t.tl, X, Y, 22, C, z});
            n2k_ta++;
        }
    }


    vector<Job> sub_jobs;
    for (const auto& jb : jobs) {
        if (jb.mode == 3) sub_jobs.push_back(jb);
        else if (jb.mode == 0 && jb.kind == 'B' && jb.tu == 0 && jb.tl == 2 && jb.X == 15 && jb.Y == 22 && jb.d_push == 37) sub_jobs.push_back(jb);
        else if (jb.mode == 0 && jb.kind == 'Q' && jb.tu == 0 && jb.tl == 1 && jb.X == 8 && jb.Y == 17 && jb.d_push == 37) sub_jobs.push_back(jb);
        else if (jb.mode == 0 && jb.kind == 'Q' && jb.tu == 1 && jb.tl == 0 && jb.X == 48 && jb.Y == 41 && jb.d_push == 24) sub_jobs.push_back(jb);
        else if (jb.mode == 1 && jb.kind == 'Q' && jb.tu == 1 && jb.tl == 1 && jb.X == 15 && jb.Y == 22 && jb.d_push == 38 && jb.z == 1) sub_jobs.push_back(jb);
        else if (jb.mode == 1 && jb.kind == 'B' && jb.tu == 2 && jb.tl == 2 && jb.X == 8 && jb.Y == 17 && jb.d_push == 38 && jb.z == 0) sub_jobs.push_back(jb);
        else if (jb.mode == 2 && jb.kind == 'B' && jb.tu == 0 && jb.tl == 2 && jb.X == 14 && jb.Y == 23 && jb.d_push == 36) sub_jobs.push_back(jb);
        else if (jb.mode == 2 && jb.kind == 'Q' && jb.tu == 0 && jb.tl == 2 && jb.X == 10 && jb.Y == 17 && jb.d_push == 36) sub_jobs.push_back(jb);
    }
    jobs = sub_jobs;
    
    cout << "Launching " << jobs.size() << " locked_castling jobs ("
         << n3k << " Mode-3K, " << n2k_c << " Mode-2K-Corner, "
         << n2k_t << " Mode-2K-Trap, " << n2k_ta << " Mode-2K-Trap-Adv) on 14 threads...\n" << flush;

    vector<JobOut> res(jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(4)
    for (int i = 0; i < (int)jobs.size(); i++) {
        res[i] = (jobs[i].mode == 0) ? run_3k(jobs[i]) : run_2k(jobs[i]);
    }

    long long cands_by[4] = {}, miss_by[4] = {};
    int jobs_by[4] = {}, zero_by[4] = {};
    ofstream logf("/Users/computer/checkmate-work/tracks/t58_qc_t30/locked_spot.log");
    ofstream errf("/Users/computer/checkmate-work/tracks/t58_qc_t30/locked_spot.err");
    for (const auto& r : res) {
        int m = r.jb.mode;
        jobs_by[m]++;
        cands_by[m] += r.cands;
        miss_by[m] += r.miss;
        if (r.miss == 0) zero_by[m]++;
        logf << "M" << m << " " << r.jb.kind << r.jb.tu << r.jb.tl << " "
             << sq_name(r.jb.X) << "x" << sq_name(r.jb.Y) << " dp=" << r.jb.d_push
             << " C=" << r.jb.C << " z=" << r.jb.z
             << " frames=" << r.frames << " seeds=" << r.seeds
             << " cands=" << r.cands << " miss=" << r.miss << "\n";
        for (const auto& el : r.err_lines) errf << el << "\n";
    }

    const char* names[4] = {"Mode-3K (51 omit)", "Mode-2K-Corner (27x2)", "Mode-2K-Trap (6)", "Mode-2K-Trap-Adv (6)"};
    cout << "========================================================================\n";
    cout << "DONE ALL " << jobs.size() << " LOCKED_CASTLING JOBS in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s!\n";
    long long tot_c = 0, tot_m = 0;
    for (int m = 0; m < 4; m++) {
        tot_c += cands_by[m]; tot_m += miss_by[m];
        cout << "  " << setw(24) << left << names[m]
             << ": jobs=" << jobs_by[m] << " (zero=" << zero_by[m] << ")"
             << " cands=" << cands_by[m] << " miss=" << miss_by[m] << "\n";
    }
    cout << "  TOTAL: cands=" << tot_c << " | miss=" << tot_m << "\n";
    cout << "========================================================================\n";
    return 0;
}
