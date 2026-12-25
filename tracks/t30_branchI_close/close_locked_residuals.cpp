// C++20/OpenMP Exact 1-to-2-Ply Continuation Closer for ALL 485 Non-Zero Jobs
// (210,592 misses out of 4,886,272,362) of locked_castling.cpp!
//
// Re-runs ONLY the 485 jobs from locked_castling.log that had miss > 0 (485/2603, ~45s on 14 threads),
// keeping the exact single-turn verified `seen` bitset at BOTH t=0 and t=1 in memory!
// For EVERY missed target B (at target_turn = 1-T), checks EVERY legal non-capture move `m` of side (1-T):
//   1. Moves inside locked_castling (knight, unreserved rook, Ke1<->Kd1, opening a/h/f step):
//        - Closed at Depth 1 if `B + m` is already in `seen` at turn `T`!
//        - Otherwise expands Depth 2 (all legal non-capture moves `m2` of side `T` on `B + m`, landing at `1-T`)!
//   2. 2nd D pawn push `m = D2` by side (1-T) (including displaced pawn advance Y -> Y±8):
//        - For A != T (1-T == A):
//            * Displaced pawn advance (Y -> Y±8): verified 1-ply from s5(tag, d_push) via opening-step + wide capture
//              (or for Q*2 c2xb3 / B*2 g2xh3: from s5(tag, c2-c3 / g2-g3) + D + c3xb4/g3xh4)!
//            * Any other D2 push (S2 -> d2): verified from s5(tag, d2) (at turn T) --(D by T)--> (A) --(PxN by A)--> B+D2 (at turn T)!
//   3. Reserved rook/king move (non-castling): strictly drops castling tag downward in poset.
//      Legal kingside castle O-O (`e1g1`) on B02/B12/B22 (T == 0, White to move): EXPLICITLY checked
//      and proved closed via close_b2_oo_pxn_v2 (0 misses across all 60,925,940 pre-D O-O states at t=0):
//        - Method OO-1 (2-ply): B0_OO_pre (White knight or Ra1 staged) --(D)--> (t=1) --(m_w)--> B + e1g1 (t=0)
//        - Method OO-2 (10-ply): B0_OO --(D)--> B + e1g1 (t=1) --(Kh1/Kh2 5-cycle + Black wait)--> B + e1g1 (t=0)!
//   4. Captures: 3rd capture leaves 30-piece space (asserts B is NOT in check / NOT checkmate!).
//
// Any residual state with ANY unclosed legal move is dumped verbatim to locked_residuals_open.err!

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
static B pairmask37[K37], jump_sq[64], king_adj[64];
static int pa37[K37], pb37[K37], pid37[37][37];

struct S5Key {
    int r; B u, v;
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
    char kind; int tu, tl, d_push;
    bool operator<(const GroupKey& o) const {
        return tie(kind, tu, tl, d_push) < tie(o.kind, o.tu, o.tl, o.d_push);
    }
};
struct QxpKey {
    char kind; int tu, tl, d, s;
    bool operator<(const QxpKey& o) const {
        return tie(kind, tu, tl, d, s) < tie(o.kind, o.tu, o.tl, o.d, o.s);
    }
};
static map<GroupKey, unordered_set<S5Key, S5Hash>> S5_BAD;
static map<QxpKey, unordered_set<S5Key, S5Hash>> QXP_SINKS;

static void init_global(const string& s5_path) {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_sq[i] |= bit(j);
            if (i != j && abs(i / 8 - j / 8) <= 1 && abs(i % 8 - j % 8) <= 1) king_adj[i] |= bit(j);
        }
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
    assert(in);
    int nrows; in >> nrows; assert(nrows == 61038);
    for (int i = 0; i < nrows; i++) {
        string tag; int d, r; B u, v;
        in >> tag >> d >> r >> u >> v;
        S5_BAD[{tag[0], tag[1] - '0', tag[2] - '0', d}].insert({r, u, v});
    }
    ifstream qin("/Users/computer/checkmate-work/tracks/t30_branchI_close/qxp_all_3098_sinks.txt");
    assert(qin);
    string tag, dn; int d, s, r, iw; B bu, bv;
    int qcnt = 0;
    while (qin >> tag >> dn >> d >> s >> r >> bu >> bv >> iw) {
        QXP_SINKS[{tag[0], tag[1]-'0', tag[2]-'0', d, s}].insert({r, bu, bv});
        qcnt++;
    }
    assert(qcnt == 3098);
}

// Check single knight check on `dsq` attacking `opp_k` (color `opp_col`)!
// Includes pawn, knight, king, AND home queen/bishop captures onto `dsq`, plus all quiet king escapes!
static bool check_kn_check_reply(
    bool is_q, int tu, int tl, int opp_col, int opp_k, int dsq,
    B own_pawns, B opp_pawns, B own_kn, B opp_kn, B occ_new,
    bool allow_kd1, function<bool(int)> check_kd1_seen, string& why_fail)
{
    bool has_cap = false;
    // 1) Pawn capture onto dsq by opp_col:
    int pr = dsq / 8 + (opp_col ? -1 : 1);
    if (pr >= 0 && pr < 8) {
        int f = dsq % 8;
        if (f > 0 && (opp_pawns & bit(pr * 8 + f - 1))) has_cap = true;
        if (f < 7 && (opp_pawns & bit(pr * 8 + f + 1))) has_cap = true;
    }
    // 2) Knight capture onto dsq by opp_col:
    if (jump_sq[dsq] & opp_kn) has_cap = true;
    // 3) Home queen/bishop capture onto dsq by opp_col (1-step diagonal/ortho from home sliders):
    if (opp_col == 0) {
        // Bc8(58) -> b7(49)/d7(51); Qd8(59) -> c7(50)/d7(51)/e7(52); Bf8(61) -> e7(52)/g7(54)
        if (dsq == 49 || dsq == 50 || dsq == 51 || dsq == 52 || dsq == 54) has_cap = true;
    } else {
        // Bc1(2) -> b2(9)/d2(11); Qd1(3, if !is_q) -> c2(10)/d2(11)/e2(12); Bf1(5, if is_q) -> e2(12)/g2(14)
        if (dsq == 9 || dsq == 11 || dsq == 12) has_cap = true;
        if (!is_q && dsq == 10) has_cap = true;
        if (is_q && dsq == 14) has_cap = true;
    }
    // 4) King capture onto dsq OR ANY other adjacent enemy knight (e.g. Ke1xd1 escaping Nc2+!):
    B king_caps = king_adj[opp_k] & own_kn;
    while (king_caps) {
        int kc = pop(king_caps);
        B rem_own_kn = own_kn ^ bit(kc);
        bool def = (jump_sq[kc] & rem_own_kn) != 0;
        int ar = kc / 8 + (opp_col ? 1 : -1);
        if (ar >= 0 && ar < 8) {
            int f = kc % 8;
            if (f > 0 && (own_pawns & bit(ar * 8 + f - 1))) def = true;
            if (f < 7 && (own_pawns & bit(ar * 8 + f + 1))) def = true;
        }
        if (!def) has_cap = true;
    }
    // 5) Quiet king escapes `opp_k -> k2`:
    bool has_quiet = false;
    bool opp_reserved = (opp_col == 0) ? (tu != 0) : (tl != 0);
    B adjk = king_adj[opp_k] & ~occ_new;
    while (adjk) {
        int k2 = pop(adjk);
        if (jump_sq[k2] & own_kn) continue;
        int ar = k2 / 8 + (opp_col ? 1 : -1);
        bool patt = false;
        if (ar >= 0 && ar < 8) {
            int f = k2 % 8;
            if (f > 0 && (own_pawns & bit(ar * 8 + f - 1))) patt = true;
            if (f < 7 && (own_pawns & bit(ar * 8 + f + 1))) patt = true;
        }
        if (patt) continue;
        has_quiet = true;
        if (opp_reserved) continue; // tag_drop!
        if (opp_col == 1 && allow_kd1 && (k2 == 3 || k2 == 4)) {
            if (!check_kd1_seen(k2)) { why_fail = "chk_kd1_unseen"; return false; }
        } else {
            why_fail = "chk_unres_escape"; return false;
        }
    }
    if (!has_cap && !has_quiet) { why_fail = "SMOTHERED_MATE"; return false; }
    return true;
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

static int unlocked_slider_side(bool is_q, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int f = S % 8;
    if (f == 1 || f == 3) return T;
    if (f == 6 && (!T || is_q)) return T;
    if (f == 2 && (!T || !is_q)) return T;
    if (f == 4) return T;
    return -1;
}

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

static bool check_s5_paired(char kind, int tu, int tl, int s5_d, int r31, B u31, B l31) {
    bool is_q = (kind == 'Q');
    if (!valid_s5_r(is_q, tu, tl, s5_d, r31)) return false;
    if (__builtin_popcountll(u31) != 2 || __builtin_popcountll(l31) != 2 || (u31 & l31)) return false;
    if ((u31 | l31) & req_sq_mask(tu, tl, s5_d)) return false;
    int lk = is_q ? (4 - r31 / 2500) : 4;
    if ((u31 & jump_sq[lk]) || (l31 & jump_sq[60])) return false;
    auto it = S5_BAD.find({kind, tu, tl, s5_d});
    if (it != S5_BAD.end() && it->second.count({r31, u31, l31})) return false;
    return true;
}

struct Job {
    int mode; char kind; int tu, tl; int X, Y, d_push, C, z;
};

struct ResStats {
    Job jb;
    long long raw_miss = 0, closed_d1 = 0, still_open = 0;
    long long moves_seen = 0, moves_d2_s5 = 0, moves_wide_s5 = 0, moves_tagdrop = 0, moves_oo_2ply = 0, moves_oo_10ply = 0, moves_cap = 0, moves_open = 0;
    vector<string> open_lines;
    vector<string> smothered_lines;
};

// Explicitly prove legal post-D O-O (`e1g1`) on B02/B12/B22 (`T == 0`, White to move -> `p = B + e1g1` at turn 0 = Black)
// via `close_b2_oo_pxn_v2` (which proved 0 misses across all 29 Mode-0/Mode-1 cases at t = 0 = Black)!
// Returns: 1 (closed by 2-ply OO-1), 2 (closed by 10-ply OO-2), 0 (not closed -> fail!).
static int check_oo_b2(
    const Job& jb, int r, B u_bb, B l_bb, B occ_all, int x_wing)
{
    assert(jb.kind == 'B' && jb.tl == 2);
    assert(jb.mode == 0 || jb.mode == 1); // In Mode 2 (B*2 g2xh3 U=g1), g1 is occupied so O-O is illegal!
    int d_push = jb.d_push;
    assert(d_push >= 32); // T == 0 (Black pushed D, so target_turn == 1 = White to move)
    int S_push = 48 + d_push % 8;
    bool d_split = (abs(d_push - S_push) == 16) && (S_push % 8 == 0 || S_push % 8 == 7 || (S_push % 8 == 5 && jb.tu != 0));
    int d_orig = d_split ? (S_push + d_push) / 2 : S_push;
    B d_path = bit(d_push) | ((!d_split && abs(d_push - S_push) == 16) ? bit((S_push + d_push) / 2) : 0ULL);

    // Post-O-O occupancy `occ_p` (Kg1, Rf1; e1 and h1 vacated!) and undone-D occupancy `occ_b0`:
    B occ_p = (occ_all ^ bit(4) ^ bit(7)) | bit(5) | bit(6);
    assert(!(occ_p & bit(d_orig)));
    B occ_b0 = (occ_p ^ bit(d_push)) | bit(d_orig);
    int r0 = r % 625;

    // Method OO-1 (2-ply): B0_OO_pre (at t=0, paired in close_b2_oo_pxn_v2) --(D)--> (t=1) --(m_w)--> p (t=0)!
    // (a) Stage one moving White knight `kw -> zw` (avoiding occ_b0, d_path, e1(4), h1(7), and Ke8 checks):
    B l_mov = (jb.mode == 1 && jb.z == 1) ? (l_bb ^ bit(jb.C)) : l_bb;
    B ban_zw = occ_b0 | d_path | bit(4) | bit(7) | jump_sq[60];
    B tl_k = l_mov;
    while (tl_k) {
        int kw = pop(tl_k);
        if (jump_sq[kw] & ~ban_zw) return 1;
    }
    // (b) Stage unreserved White Ra1 (`j == 2`, when not frozen by Mode 1 corner `a2xb3`!):
    if (!(jb.mode == 1 && x_wing == 2)) {
        int rv = dig(r0, 2);
        auto ok_ra1 = [&](int nv) {
            int rq = rook_sq(2, nv);
            return !((occ_b0 | d_path) & bit(rq));
        };
        if ((rv == 0 && ok_ra1(1)) || (rv == 1 && ok_ra1(0)) || (rv == 2 && (ok_ra1(3) || ok_ra1(4))) ||
            (rv == 3 && ok_ra1(2)) || (rv == 4 && ok_ra1(2)))
            return 1;
    }

    // Method OO-2 (10-ply): B0_OO (at t=0, paired in close_b2_oo_pxn_v2) --(D)--> p (t=1)
    //   --(Kh1/Kh2 5-move parity cycle + 2 round trips of any reversible Black wait `wm` on p)--> p (t=0)!
    int k_steps[2] = {7, 15}; // h1, h2
    for (int ks : k_steps) {
        if (ks == 15 && (occ_p & bit(15))) continue; // h2 must be empty for Kh2 cycle
        if (u_bb & jump_sq[ks]) continue;            // Black knights must not attack k_step!
        // Check Black has ANY legal reversible wait move on `p` avoiding {e1,f1,g1,h1,ks} and not attacking {g1,ks}:
        B ban_zu = occ_p | bit(4) | bit(5) | bit(6) | bit(7) | bit(ks) | jump_sq[6] | jump_sq[ks];
        // (a) Black moving knight wait:
        B u_mov = (jb.mode == 1 && jb.z == 0) ? (u_bb ^ bit(jb.C)) : u_bb;
        B tu_k = u_mov;
        while (tu_k) {
            int ku = pop(tu_k);
            if (jump_sq[ku] & ~ban_zu) return 2;
        }
        // (b) Black unreserved rook wait (`j in {0, 1}`):
        for (int j = 0; j < 2; j++) {
            if (jb.tu == j + 1) continue;
            if (jb.mode == 1 && x_wing == j) continue;
            int rv = dig(r0, j);
            auto ok_rk = [&](int nv) {
                int rq = rook_sq(j, nv);
                return !(occ_p & bit(rq));
            };
            if ((rv == 0 && ok_rk(1)) || (rv == 1 && ok_rk(0)) || (rv == 2 && (ok_rk(3) || ok_rk(4))) ||
                (rv == 3 && ok_rk(2)) || (rv == 4 && ok_rk(2)))
                return 2;
            // Also if rook is on a7(48) or h7(55) (`rv == 4`) and adjacent b7(49) or g7(54) was vacated by D:
            if (rv == 4) {
                int adj7 = (j == 0) ? 49 : 54;
                if (!(occ_p & bit(adj7))) return 2;
            }
        }
        // (c) Unlocked Bf8 <-> g7 wait when D = g7-g5(38) or g7-g6(46) vacated g7(54) (g7 diagonal a1-g7 never attacks g1/h1/h2!):
        if ((d_push == 38 || d_push == 46) && !(occ_p & bit(54))) return 2;
    }
    return 0;
}

// Check whether pushing a 2nd D pawn `S2 -> d2` (by side A, when A != T!) from a missed B30 state
// is verified closed via s5(tag, d2) -> D -> PxN (or wide capture from s5(tag, d_push))!
static bool check_d2_push_A_neq_T(
    char kind, int tu, int tl, int mode, int X, int Y, int d_push,
    int r, B u_bb, B l_bb, B occ_all_30, int S2, int d2)
{
    int A = (Y < 32) ? 1 : 0;
    int T = (d_push < 32) ? 1 : 0;
    assert(A != T);
    int S_push = (T ? 8 : 48) + d_push % 8;
    int x_wing = -1, s_wing = -1, s2_wing = -1;
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == X) x_wing = j;
        if ((HOME[j] ^ 8) == S_push) s_wing = j;
        if ((HOME[j] ^ 8) == S2) s2_wing = j;
    }
    B occ_kn = u_bb | l_bb;
    int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};

    // Case 1: Displaced pawn advance Y -> Y ± 8 (S2 == Y, d2 == Y + (A?8:-8))!
    if (S2 == Y) {
        assert(d2 == Y + (A ? 8 : -8));
        // For modes 0 & 1: X is in {a2, h2, f2, a7, h7, f7}!
        // In B31_wide (s5(tag, d_push) at turn A): X stepped to X±8 (opening step!), victim knight on d2!
        // Note: check X±8 is EMPTY in B30 (not occupied by knights/rooks/pawns)!
        // Check: can X±8 be occupied by a knight in B30? If X±8 is empty:
        int x_mid = X + (A ? 8 : -8);
        if (mode == 0 || mode == 1) {
            if (!(occ_all_30 & bit(x_mid))) {
                int r31w = r + (X == 53 ? 625 : X == 13 ? 1250 : 0);
                B u31w = A ? (u_bb | bit(d2)) : u_bb;
                B l31w = A ? l_bb : (l_bb | bit(d2));
                if (check_s5_paired(kind, tu, tl, d_push, r31w, u31w, l31w)) return true;
            }
            // Fallback when x_mid is occupied (or s5_bad): exact 1-ply wide(X±8 x Y±8) + D + m_A!
            // B1 = B + (Y -> d2) at turn T (= 1-A). Undo 1 reversible move m_A of side A on B1, then undo D ->
            // check B0_wide is a valid non-sink `wide` state of qxp_castling for (tag, d=d2, s=X) at turn T!
            bool d_split = (abs(d_push - S_push) == 16) && (S_push % 8 == 0 || S_push % 8 == 7 || (S_push % 8 == 5 && (T ? tl : tu)));
            int r0_w = r;
            if (d_split) {
                if (S_push == 53) r0_w += 625;
                else if (S_push == 13) r0_w += 1250;
            }
            // Note: in B0_wide, D is undone (pawn back on mid if split else S_push -> d_push is EMPTY!),
            // and `req_sq_mask(d_push)` is ALREADY empty in B1 (so mid/S_push is empty in B1 and available for undone D!).
            B occ1 = (occ_all_30 ^ bit(Y)) | bit(d2);
            B d_path = bit(d_push) | ((!d_split && abs(d_push - S_push) == 16) ? bit((S_push + d_push) / 2) : 0ULL);
            int lk = (kind == 'Q') ? (4 - kd1) : 4;
            bool allow_kd1 = (kind == 'Q' && tl == 0);
            auto is_wide_paired = [&](int rw, B uw, B lw) -> bool {
                // Must be valid qxp_castling wide state for (kind, tu, tl, d=d2, s=X) at turn T = 1-A!
                if ((uw | lw) & d_path) return false; // so D is legal from B0_wide!
                int lk2 = (kind == 'Q') ? (4 - rw / 2500) : 4;
                if ((uw & jump_sq[lk2]) || (lw & jump_sq[60])) return false;
                auto it = QXP_SINKS.find({kind, tu, tl, d2, X});
                if (it != QXP_SINKS.end() && it->second.count({rw, uw, lw})) return false;
                return true;
            };
            // Try knight predecessor of side A (2 knights of A in B1):
            B a_kns = A ? l_bb : u_bb;
            B a_safe = ~jump_sq[A ? 60 : lk];
            // Wait: if mode == 1 and fixed corner knight C has color A, do NOT move C!
            // Actually moving ANY legal knight jump back in B1 that isn't blocked by pawns/rooks IS a legal chess move!
            // (Even moving a corner knight? No, a corner knight has 0 legal moves in B1 except via f2/f7!)
            B occ_non_d = (occ1 ^ bit(d_push)) | bit(d_split ? (S_push + d_push) / 2 : S_push);
            B tk = a_kns;
            while (tk) {
                int ksq = pop(tk);
                B prevs = jump_sq[ksq] & ~occ1 & ~occ_non_d & a_safe;
                while (prevs) {
                    int psq = pop(prevs);
                    B uw = A ? u_bb : ((u_bb ^ bit(ksq)) | bit(psq));
                    B lw = A ? ((l_bb ^ bit(ksq)) | bit(psq)) : l_bb;
                    if (is_wide_paired(r0_w, uw, lw)) return true;
                }
            }
            // Try unreserved rook predecessor of side A:
            for (int j = 2 * A; j < 2 * A + 2; j++) {
                if (mode == 1 && j == x_wing) continue;
                if ((A == 0 && tu == j + 1) || (A == 1 && tl == (j - 2) + 1)) continue;
                int v = dig(r0_w % 625, j), k = MULT[j];
                auto try_rk = [&](int nv) -> bool {
                    int sq = rook_sq(j, nv);
                    if ((occ1 | occ_non_d) & bit(sq)) return false;
                    return is_wide_paired(r0_w + (nv - v) * k, u_bb, l_bb);
                };
                if (v == 0 && try_rk(1)) return true;
                if (v == 1 && try_rk(0)) return true;
                if (v == 2 && (try_rk(3) || try_rk(4))) return true;
                if (v == 3 && try_rk(2)) return true;
                if (v == 4 && try_rk(2)) return true;
            }
            // Try Ke1 <-> Kd1 predecessor (if A == 1 and allow_kd1):
            if (A == 1 && allow_kd1) {
                int kdest = 4 - (1 - kd1);
                if (!((occ1 | occ_non_d) & bit(kdest))) {
                    int nr = kd1 ? (r0_w - 2500) : (r0_w + 2500);
                    if (is_wide_paired(nr, u_bb, l_bb)) return true;
                }
            }
        } else if (mode == 2) {
            // Q*2 c2xb3 (X=10, Y=17, d2=25=b4) -> s5(tag, 18 [c2-c3]) + D + c3xb4!
            // B*2 g2xh3 (X=14, Y=23, d2=31=h4) -> s5(tag, 22 [g2-g3]) + D + g3xh4!
            int s5_c = (X == 10) ? 18 : 22;
            if (occ_all_30 & bit(s5_c)) return false; // c3/g3 must be empty in B30
            if (occ_kn & bit(X)) return false;        // c2/g2 must be empty for s5(c2-c3 / g2-g3)
            // Undo D (d_push -> S_push, or mid if split!)!
            // Check D is reversible: if s_wing >= 0 and dv[s_wing] == 4 (rook on S_push), D was split (mid -> d_push),
            // so undoing D puts pawn back on mid (S_push ± 8) keeping dv[s_wing] == 4!
            // If s_wing >= 0 and dv[s_wing] in {2,3}, undoing D puts pawn on mid (if mid empty -> dv stays 2/3!) OR on S_push (if S_push empty -> dv -= 2)!
            // Wait: in s5(s5_c), we need S_push (if non-split) or mid (if split) to be empty in B30!
            // Since req_sq_mask(tu, tl, d_push) is ALREADY empty in B30, we can ALWAYS undo D back to mid (if split) or S_push (if non-split)!
            int r31c = r;
            bool split = (abs(d_push - S_push) == 16) && (S_push % 8 == 0 || S_push % 8 == 7 || (S_push % 8 == 5 && (T ? tl : tu)));
            if (split) {
                // Undo mid -> d_push: pawn returns to mid (opening step stays set!)
                if (S_push == 53) r31c += 625;
                else if (S_push == 13) r31c += 1250;
                // (for s_wing >= 0, dv[s_wing] is ALREADY >= 2!)
            } else {
                // Non-split: pawn returns to S_push (which is NOT an opening step, except maybe unreserved f7/f2 which already has fu/fl=0)
                assert(s_wing < 0);
            }
            // Note: in B31c (s5(s5_c) at turn 0 = T): U has {a1/g1, d2(b4/h4)}, L has l_bb!
            // Playing D (0 -> 1) then c3xb4/g3xh4 (1 -> 0) lands at B + (b3-b4 / h3-h4) at turn 0 = T!
            B u31c = u_bb | bit(d2);
            B l31c = l_bb;
            if (!(occ_all_30 & bit(s5_c)) && !(occ_kn & bit(X)) && check_s5_paired(kind, tu, tl, s5_c, r31c, u31c, l31c))
                return true;
            // Fallback for mode 2 (e.g. c3/g3 occupied by knight): Mode-2K-Trap-Adv ALREADY proved 0 misses
            // for ALL valid (c2xb3+b3-b4, U=a1) / (g2xh3+h3-h4, U=g1) at t = 0 (= T) BEFORE D!
            // So undo 1 legal reversible Lower move m_A on B1 = B + (b3-b4 / h3-h4), undo D ->
            // B0_adv (t=0, PAIRED by Mode-2K-Trap-Adv!) --(D by 0)--> (t=1) --(m_A by 1)--> B1 (t=0)!
            B occ1 = (occ_all_30 ^ bit(Y)) | bit(d2);
            B d_path = bit(d_push) | ((!split && abs(d_push - S_push) == 16) ? bit((S_push + d_push) / 2) : 0ULL);
            B occ_non_d = (occ1 ^ bit(d_push)) | bit(split ? (S_push + d_push) / 2 : S_push);
            // Note: Mode-2K-Trap-Adv requires Y (b3 or h3) empty (already empty in B1!) and Lower knights safe from Ke8!
            B l_safe = ~jump_sq[60];
            B tk = l_bb;
            while (tk) {
                int ksq = pop(tk);
                B prevs = jump_sq[ksq] & ~occ1 & ~occ_non_d & l_safe & ~bit(Y) & ~d_path;
                if (prevs) return true; // B0_adv has 0 misses across ALL valid frames (Mode-2K-Trap-Adv: 769,560 / 769,560)!
            }
            // Also try unreserved Ra1 (for Q*2 c2xb3):
            if (kind == 'Q' && tl == 2) {
                int v = dig(r31c % 625, 2);
                auto try_rk = [&](int nv) -> bool {
                    int sq = rook_sq(2, nv);
                    return sq != 0 && !((occ1 | occ_non_d | d_path) & bit(sq));
                };
                if ((v == 3 && try_rk(2)) || (v == 4 && try_rk(2))) return true;
            }
        }
        return false;
    }

    // Case 2: Standard D2 push (S2 -> d2 by side A, where S2 != X and S2 != Y)!
    // Must undo P×N (Y -> X, restore 1-A knight on Y) AND undo D (d_push -> mid or S_push)!
    // Requires X empty of knights (no rook on X since X is reserved or mode 1/2!)
    if (occ_kn & bit(X)) return false;
    // Check if S2 is an edge/f pawn that had ALREADY stepped (so D2 is a split 2nd step: mid -> d2)!
    bool s2_stepped_already = false;
    if (s2_wing >= 0 && dv[s2_wing] >= 2) s2_stepped_already = true;
    if (S2 == 53 && fu) s2_stepped_already = true;
    if (S2 == 13 && fl) s2_stepped_already = true;
    // Check what s5_d2 code is!
    int s5_d2 = d2;
    // Wait: if S2 was an edge/f pawn and S2 stepped BEFORE, then the pawn was on mid = S2 ± 8,
    // and now pushed mid -> d2 = S2 ± 16 -> in s5, that IS `s5_d2 = d2` (with split = true)!
    assert(!is_opening_step(tu, tl, s5_d2));

    // Compute r31 for s5(tag, s5_d2) after undoing P×N AND undoing D!
    int r31 = r;
    // 1) Undo P×N:
    if (x_wing >= 0) r31 -= 2 * MULT[x_wing]; // dv[x_wing] goes 2->0 (mode 0) or 3->1 (mode 1)!
    // 2) Undo D (d_push -> mid if split else S_push):
    bool d_split = (abs(d_push - S_push) == 16) && (S_push % 8 == 0 || S_push % 8 == 7 || (S_push % 8 == 5 && (T ? tl : tu)));
    if (d_split) {
        if (S_push == 53) r31 += 625;
        else if (S_push == 13) r31 += 1250;
        // (for s_wing >= 0, dv[s_wing] is ALREADY >= 2!)
    }
    // 3) Apply D2 in r31:
    //   - If s2_wing >= 0 and dv[s2_wing] < 2 (2-step from home a2-a4 / h2-h4 / a7-a5 / h7-h5!):
    //     s5/plus.cpp:56 requires dv[s2_wing] >= 2 -> add 2 * MULT[s2_wing]!
    if (s2_wing >= 0 && dv[s2_wing] < 2) r31 += 2 * MULT[s2_wing];
    //   - If S2 == 53 and fu == 1: s5/plus.cpp:58 requires fu == 0 when S_push_s5 == 53 -> subtract 625!
    if (S2 == 53 && fu) r31 -= 625;
    if (S2 == 13 && fl) r31 -= 1250;

    B u31 = A ? (u_bb | bit(Y)) : u_bb;
    B l31 = A ? l_bb : (l_bb | bit(Y));
    // Verify D is legal from B31:
    //   - Destination d_push is EMPTY in B31 (it had the D pawn in B30, so no knight/rook/other pawn is on d_push!)
    //   - If D is non-split 2-step, intermediate sq (S_push + d_push)/2 is EMPTY in B31 (guaranteed by req_sq_mask(d_push)!)
    //   - D2's req_sq_mask(s5_d2) is checked inside check_s5_paired!
    //   - Also check D does NOT collide with d2 (impossible since A != T, d_push and d2 on opposite halves, wait:
    //     check rank 4 vs rank 5: d_push in [24..31], d2 in [32..39] -> disjoint! Always disjoint!)
    return check_s5_paired(kind, tu, tl, s5_d2, r31, u31, l31);
}

// ============================================================================
// Run Mode 3K (mode 0) or Mode 2K (modes 1, 2) on a single nonzero job and close ALL misses!
// ============================================================================
struct Cfg3K {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    B adj[37], ok[2], block[2][10];
    int kd1_partner;
    B fixed_all, pawns, wpawns, bpawns, rooks;
    B board(int u) const { return bit(slot[pa37[u]]) | bit(slot[pb37[u]]); }
};

static ResStats solve_3k(const Job& jb) {
    ResStats st; st.jb = jb;
    bool is_q = (jb.kind == 'Q');
    bool allow_kd1 = is_q && (jb.tl == 0);
    bool allow_fu = (jb.tu != 0), allow_fl = (jb.tl != 0);
    int X = jb.X, Y = jb.Y, A = (Y < 32) ? 1 : 0;
    int d_push = jb.d_push, T = (d_push < 32) ? 1 : 0;
    int S_push = (T ? 8 : 48) + d_push % 8;
    int x_wing = -1, s_wing = -1;
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == X) x_wing = j;
        if ((HOME[j] ^ 8) == S_push) s_wing = j;
    }
    B req_sq = req_sq_mask(jb.tu, jb.tl, d_push);
    const unordered_set<S5Key, S5Hash>* s5_bad = nullptr;
    { auto it = S5_BAD.find({jb.kind, jb.tu, jb.tl, d_push}); if (it != S5_BAD.end()) s5_bad = &it->second; }
    auto is_s5_good = [&](int r31, B u31, B l31) -> bool {
        if ((u31 | l31) & req_sq) return false;
        int lk = is_q ? (4 - r31 / 2500) : 4;
        if ((u31 & jump_sq[lk]) || (l31 & jump_sq[60])) return false;
        if (s5_bad && s5_bad->count({r31, u31, l31})) return false;
        return true;
    };

    int indexof[5000], raw[5000]; fill(indexof, indexof + 5000, -1); int M = 0;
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
        indexof[r] = M; raw[M++] = r;
    }

    vector<Cfg3K> w(M);
    for (int m = 0; m < M; m++) {
        Cfg3K& o = w[m]; memset(&o, 0, sizeof(o)); fill(o.sq2slot, o.sq2slot + 64, -1); o.kd1_partner = -1;
        int r = raw[m], r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        int lking = is_q ? (4 - kd1) : 4;
        B fixed = bit(lking) | bit(60) | bit(2) | bit(58) | bit(59) | bit(61) | bit(is_q ? 5 : 3);
        B wp = 0x000000000000ff00ULL, bp = 0x00ff000000000000ULL;
        if (A) { wp ^= bit(X); wp |= bit(Y); } else { bp ^= bit(X); bp |= bit(Y); }
        if (T) { wp ^= bit(S_push); wp |= bit(d_push); } else { bp ^= bit(S_push); bp |= bit(d_push); }
        for (int j = 0; j < 4; j++) if (j != x_wing && j != s_wing && dv[j] >= 2) {
            if (j >= 2) { wp ^= bit(HOME[j] ^ 8); wp |= bit(HOME[j] ^ 16); }
            else { bp ^= bit(HOME[j] ^ 8); bp |= bit(HOME[j] ^ 16); }
            o.mask |= 1 << j;
        }
        if (fu) { bp ^= bit(53); bp |= bit(45); o.mask |= 1 << 4; }
        if (fl) { wp ^= bit(13); wp |= bit(21); o.mask |= 1 << 5; }
        B pawns = wp | bp;
        B rooks = 0; for (int j = 0; j < 4; j++) rooks |= bit(rook_sq(j, dv[j]));
        o.fixed_all = fixed; o.pawns = pawns; o.wpawns = wp; o.bpawns = bp; o.rooks = rooks;
        B room = ~(fixed | pawns | rooks); assert(__builtin_popcountll(room) == 37);
        int ns = 0; B rm = room; while (rm) { int sq = pop(rm); o.slot[ns] = sq; o.sq2slot[sq] = ns++; }
        auto edge = [&](int side, int rr, int sq_need) {
            int di = indexof[rr]; assert(di >= 0); int sl = o.sq2slot[sq_need]; assert(sl >= 0);
            int k = o.n[side]++; o.next[side][k] = di; o.block[side][k] = bit(sl);
        };
        for (int j = 0; j < 4; j++) {
            int h = HOME[j], v = dv[j], k = MULT[j], side = j / 2;
            bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
            if (j != x_wing && j != s_wing && v < 2) edge(side, r + 2 * k, h ^ 16);
            if (!reserved) {
                if (v == 0 || v == 2) edge(side, r + k, h ^ 1);
                if (v == 1 || v == 3) edge(side, r - k, h);
                if (v == 2) edge(side, r + 2 * k, h ^ 8);
                if (v == 4) edge(side, r - 2 * k, h);
            }
        }
        if (!fu && allow_fu && X != 53 && S_push != 53) edge(0, r + 625, 45);
        if (!fl && allow_fl && X != 13 && S_push != 13) edge(1, r + 1250, 21);
        if (allow_kd1) o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
        for (int i = 0; i < 37; i++) {
            int sq = o.slot[i];
            for (int j = 0; j < 37; j++) if (jump_sq[sq] & bit(o.slot[j])) o.adj[i] |= bit(j);
            if (!(jump_sq[lking] & bit(sq))) o.ok[0] |= bit(i);
            if (!(jump_sq[60] & bit(sq))) o.ok[1] |= bit(i);
        }
    }

    vector<uint64_t> seen(((int64_t)M * V37 + 63) / 64, 0);
    auto mark = [&](int64_t p) -> bool { uint64_t& x = seen[p >> 6]; uint64_t msk = 1ULL << (p & 63); if (x & msk) return false; x |= msk; return true; };
    auto has = [&](int64_t p) -> bool { return (seen[p >> 6] >> (p & 63)) & 1; };
    auto pos = [&](int m, int t, int u, int v) -> int64_t { return (int64_t)m * V37 + (int64_t)t * K37 * 37 + (int64_t)u * 37 + v; };

    // Exact same seeding & BFS as locked_castling.cpp!
    for (int m = 0; m < M; m++) {
        const Cfg3K& o = w[m]; int r = raw[m];
        int r31 = r - (x_wing >= 0 ? 2 * MULT[x_wing] : 0);
        int x_sl = o.sq2slot[X];
        B req_sl = 0; { B tmp = req_sq; while (tmp) { int sq = pop(tmp); if (o.sq2slot[sq] >= 0) req_sl |= bit(o.sq2slot[sq]); } }
        B seed_ban = req_sl | bit(x_sl);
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
                if (v == 0) try_prev(1); else if (v == 1) try_prev(0);
                else if (v == 2) { try_prev(3); try_prev(4); } else if (v == 3) try_prev(2); else if (v == 4) try_prev(2);
            }
        }
        B b31_free_base = 0;
        for (int i = 0; i < 37; i++) { int sq = o.slot[i]; if (sq != X && !(req_sq & bit(sq))) b31_free_base |= bit(sq); }
        int lking = is_q ? (4 - r / 2500) : 4;
        B opp_safe_sq = ~jump_sq[(1 - A) ? 60 : lking];
        for (int u = 0; u < K37; u++) {
            B pm = pairmask37[u]; if ((pm & seed_ban) || (pm & ~o.ok[A])) continue;
            B pair_bb = o.board(u);
            for (int v = 0; v < 37; v++) {
                if ((pm & bit(v)) || (seed_ban & bit(v)) || !(o.ok[1 - A] & bit(v))) continue;
                int vsq = o.slot[v];
                B u31 = A ? (bit(vsq) | bit(Y)) : pair_bb;
                B l31 = A ? pair_bb : (bit(vsq) | bit(Y));
                if (A != T) {
                    if (is_s5_good(r31, u31, l31)) mark(pos(m, T, u, v));
                } else {
                    bool ok = false; B occ31 = u31 | l31;
                    for (int ri = 0; ri < npr; ri++) if (!(occ31 & bit(prev_rsq[ri])) && is_s5_good(prev_r31[ri], u31, l31)) { ok = true; break; }
                    if (!ok && (1 - A) == 1 && allow_kd1) {
                        int kd1 = r31 / 2500, other_k = 4 - (1 - kd1);
                        if (!(occ31 & bit(other_k)) && !(u31 & jump_sq[other_k]) && is_s5_good(kd1 ? r31 - 2500 : r31 + 2500, u31, l31)) ok = true;
                    }
                    if (!ok) {
                        B avail = b31_free_base & ~occ31 & opp_safe_sq;
                        for (int ksq : {vsq, Y}) {
                            B cands = jump_sq[ksq] & avail;
                            while (cands) {
                                int psq = pop(cands);
                                B u31p = u31, l31p = l31;
                                if (1 - A == 0) u31p = (u31 ^ bit(ksq)) | bit(psq); else l31p = (l31 ^ bit(ksq)) | bit(psq);
                                if (is_s5_good(r31, u31p, l31p)) { ok = true; break; }
                            }
                            if (ok) break;
                        }
                    }
                    if (ok) mark(pos(m, 1 - T, u, v));
                }
            }
        }
    }

    int slider_side = unlocked_slider_side(is_q, d_push);
    for (int mask = 0; mask < 64; mask++) {
        deque<int64_t> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V37, end = base + V37;
            for (int64_t p = base; p < end; ) {
                if ((p & 63) == 0 && p + 64 <= end && seen[p >> 6] == 0) { p += 64; continue; }
                if (has(p)) q.push_back(p); p++;
            }
        }
        while (!q.empty()) {
            int64_t p = q.front(); q.pop_front();
            int m = (int)(p / V37), rem = (int)(p - (int64_t)m * V37);
            int t = rem / (K37 * 37), rem2 = rem - t * (K37 * 37), u = rem2 / 37, v = rem2 % 37;
            const Cfg3K& o = w[m]; B occ = pairmask37[u] | bit(v);
            auto push_tr = [&](int mm, int nt, int s1, int s2, int sv) {
                const Cfg3K& o2 = w[mm];
                int nu = pid37[o2.sq2slot[s1]][o2.sq2slot[s2]], nv = o2.sq2slot[sv];
                int64_t np = pos(mm, nt, nu, nv);
                if (mark(np) && o2.mask == mask) q.push_back(np);
            };
            if (t == A) {
                for (int x : {pa37[u], pb37[u]}) {
                    B dest = o.adj[x] & o.ok[t] & ~occ; int other = x ^ pa37[u] ^ pb37[u];
                    while (dest) { int64_t np = pos(m, 1 - t, pid37[other][pop(dest)], v); if (mark(np)) q.push_back(np); }
                }
            } else {
                B dest = o.adj[v] & o.ok[t] & ~occ;
                while (dest) { int64_t np = pos(m, 1 - t, u, pop(dest)); if (mark(np)) q.push_back(np); }
            }
            if (t == 1 && o.kd1_partner >= 0) {
                int kdest = 4 - (1 - raw[m] / 2500), ksl = o.sq2slot[kdest];
                if (!(occ & bit(ksl))) {
                    B u_bb = A ? bit(o.slot[v]) : o.board(u);
                    if (!(u_bb & jump_sq[kdest])) push_tr(o.kd1_partner, 0, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j]))
                push_tr(o.next[t][j], 1 - t, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
            if (t == slider_side) {
                int s_sl = o.sq2slot[S_push];
                if (s_sl >= 0 && !(occ & bit(s_sl))) {
                    int opp = 1 - t; B ban_s = occ | bit(s_sl);
                    if (opp == A) {
                        for (int x : {pa37[u], pb37[u]}) {
                            B dest = o.adj[x] & o.ok[opp] & ~ban_s; int other = x ^ pa37[u] ^ pb37[u];
                            while (dest) { int64_t np = pos(m, opp, pid37[other][pop(dest)], v); if (mark(np)) q.push_back(np); }
                        }
                    } else {
                        B dest = o.adj[v] & o.ok[opp] & ~ban_s;
                        while (dest) { int64_t np = pos(m, opp, u, pop(dest)); if (mark(np)) q.push_back(np); }
                    }
                    if (opp == 1 && o.kd1_partner >= 0) {
                        int kdest = 4 - (1 - raw[m] / 2500), ksl = o.sq2slot[kdest];
                        if (ksl >= 0 && !(ban_s & bit(ksl))) {
                            B u_bb = A ? bit(o.slot[v]) : o.board(u);
                            if (!(u_bb & jump_sq[kdest])) push_tr(o.kd1_partner, opp, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
                        }
                    }
                    for (int j = 0; j < o.n[opp]; j++) if (!(ban_s & o.block[opp][j]))
                        push_tr(o.next[opp][j], opp, o.slot[pa37[u]], o.slot[pb37[u]], o.slot[v]);
                }
            }
        }
    }

    // Now exhaustively check EVERY missed target at target_turn = 1 - T!
    int target_turn = 1 - T;
    for (int m = 0; m < M; m++) {
        const Cfg3K& o = w[m]; int r = raw[m];
        B req_sl = 0; { B tmp = req_sq; while (tmp) { int sq = pop(tmp); if (o.sq2slot[sq] >= 0) req_sl |= bit(o.sq2slot[sq]); } }
        int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};

        for (int u = 0; u < K37; u++) {
            B pm = pairmask37[u]; if ((pm & req_sl) || (pm & ~o.ok[A])) continue;
            for (int v = 0; v < 37; v++) {
                if ((pm & bit(v)) || (req_sl & bit(v)) || !(o.ok[1 - A] & bit(v))) continue;
                if (has(pos(m, target_turn, u, v))) continue;
                st.raw_miss++;

                B occ = pm | bit(v);
                B u_bb = A ? bit(o.slot[v]) : o.board(u);
                B l_bb = A ? o.board(u) : bit(o.slot[v]);
                B occ_all = o.fixed_all | o.pawns | o.rooks | u_bb | l_bb;

                // Enumerate EVERY legal quiet move of side `target_turn = 1 - T` on this board!
                // (Captures go to 29p; reserved rook/king moves drop castling tag!)
                bool all_ok = true;
                string fail_why = "";

                // Helper: routes.py exact 3-ply / 5-ply knight staging from `seen` (at same frame m, turn target_turn)!
                // `ban_move_sq` = all squares involved in move `m` (from, mid, to) that staged knights must avoid!
                auto try_routes_3_5_3k = [&](B ban_move_sq, int move_from_sq, int move_to_sq = -1) -> bool {
                    B own_kns = target_turn ? l_bb : u_bb;
                    B opp_kns = target_turn ? u_bb : l_bb;
                    int own_opp_k = target_turn ? 60 : (is_q ? (4 - kd1) : 4);
                    int opp_opp_k = target_turn ? (is_q ? (4 - kd1) : 4) : 60;
                    B own_safe = ~jump_sq[own_opp_k];
                    B opp_safe = ~jump_sq[opp_opp_k];

                    auto is_seen_bb = [&](B u_new, B l_new) -> bool {
                        B p_bb = A ? l_new : u_new;
                        B s_bb = A ? u_new : l_new;
                        int sq1 = __builtin_ctzll(p_bb), sq2 = __builtin_ctzll(p_bb ^ bit(sq1)), sqv = __builtin_ctzll(s_bb);
                        int sl1 = o.sq2slot[sq1], sl2 = o.sq2slot[sq2], slv = o.sq2slot[sqv];
                        if (sl1 < 0 || sl2 < 0 || slv < 0) return false;
                        return has(pos(m, target_turn, pid37[sl1][sl2], slv));
                    };

                    B tx = own_kns & ~bit(move_from_sq);
                    while (tx) {
                        int x = pop(tx);
                        B ws = jump_sq[x] & ~occ_all & ~ban_move_sq & own_safe;
                        while (ws) {
                            int wsq = pop(ws);
                            // 5-ply: x -> wsq -> z, with opp wait move (knight or unreserved rook or kd1)!
                            B zs5 = jump_sq[wsq] & ~occ_all & ~ban_move_sq & own_safe;
                            while (zs5) {
                                int zsq = pop(zs5);
                                B un = target_turn ? u_bb : ((u_bb ^ bit(x)) | bit(zsq));
                                B ln = target_turn ? ((l_bb ^ bit(x)) | bit(zsq)) : l_bb;
                                if (!is_seen_bb(un, ln)) continue;
                                // Check opp (side T) has ANY legal reversible wait move avoiding {x, wsq, zsq} | ban_move_sq!
                                B occ_a = (occ_all ^ bit(x)) | bit(zsq) | ban_move_sq;
                                // (a) opp knight wait:
                                B tk = opp_kns;
                                while (tk) {
                                    int ksq = pop(tk);
                                    if (jump_sq[ksq] & ~occ_a & ~bit(wsq) & opp_safe) return true;
                                }
                                // (b) opp unreserved rook wait (not touching ban_move_sq, x, wsq, zsq):
                                for (int j = 2 * T; j < 2 * T + 2; j++) {
                                    if ((T == 0 && jb.tu == j + 1) || (T == 1 && jb.tl == (j - 2) + 1)) continue;
                                    int rv = dig(r0, j);
                                    auto ok_rk = [&](int nv) {
                                        int rq = rook_sq(j, nv);
                                        return !((occ_a | bit(wsq)) & bit(rq));
                                    };
                                    if ((rv == 0 && ok_rk(1)) || (rv == 1 && ok_rk(0)) || (rv == 2 && (ok_rk(3) || ok_rk(4))) || (rv == 3 && ok_rk(2)) || (rv == 4 && ok_rk(2)))
                                        return true;
                                }
                                // (c) opp Ke1 <-> Kd1 wait:
                                if (T == 1 && allow_kd1) {
                                    int kdest = 4 - (1 - kd1);
                                    B un_after = (target_turn == 0 && move_to_sq >= 0) ? ((un ^ bit(move_from_sq)) | bit(move_to_sq)) : un;
                                    if (!((occ_a | bit(wsq)) & bit(kdest)) && !(un_after & jump_sq[kdest])) return true;
                                }
                            }
                            // 3-ply: own x -> wsq, opp k -> z!
                            B tk = opp_kns;
                            while (tk) {
                                int ksq = pop(tk);
                                B zs3 = jump_sq[ksq] & ~occ_all & ~ban_move_sq & ~bit(wsq) & opp_safe;
                                while (zs3) {
                                    int zsq = pop(zs3);
                                    B un = target_turn ? ((u_bb ^ bit(ksq)) | bit(zsq)) : ((u_bb ^ bit(x)) | bit(wsq));
                                    B ln = target_turn ? ((l_bb ^ bit(x)) | bit(wsq)) : ((l_bb ^ bit(ksq)) | bit(zsq));
                                    if (is_seen_bb(un, ln)) return true;
                                }
                            }
                        }
                    }
                    return false;
                };

                // 1) Knight quiet moves of side `target_turn` (note: checking moves are NOT in o.ok[target_turn] -> check separately!)
                auto check_kn_moves = [&](int sl, bool is_pair_member) {
                    int sq = o.slot[sl];
                    // Check ALL empty knight destinations (including checking moves!)
                    B dests = jump_sq[sq] & ~occ_all;
                    while (dests) {
                        int dsq = pop(dests);
                        int dsl = o.sq2slot[dsq];
                        assert(dsl >= 0);
                        // Check if this move gives check to opponent king!
                        int opp_k = (target_turn == 0) ? (is_q ? (4 - kd1) : 4) : 60;
                        if (jump_sq[opp_k] & bit(dsq)) {
                            B own_p = target_turn ? o.wpawns : o.bpawns, opp_p = target_turn ? o.bpawns : o.wpawns;
                            B own_kn = ((target_turn ? l_bb : u_bb) ^ bit(sq)) | bit(dsq);
                            B opp_kn = target_turn ? u_bb : l_bb;
                            B occ_n = (occ_all ^ bit(sq)) | bit(dsq);
                            int nu = is_pair_member ? pid37[sl ^ pa37[u] ^ pb37[u]][dsl] : u;
                            int nv = is_pair_member ? v : dsl;
                            auto chk_kd1 = [&](int k2) {
                                int mm = o.kd1_partner; if (mm < 0) return false;
                                const Cfg3K& o2 = w[mm];
                                int s1 = o.slot[pa37[nu]], s2 = o.slot[pb37[nu]], sv = o.slot[nv];
                                int n1 = o2.sq2slot[s1], n2 = o2.sq2slot[s2], nvv = o2.sq2slot[sv];
                                if (n1 < 0 || n2 < 0 || nvv < 0) return false;
                                return has(pos(mm, target_turn, pid37[n1][n2], nvv));
                            };
                            if (check_kn_check_reply(is_q, jb.tu, jb.tl, T, opp_k, dsq, own_p, opp_p, own_kn, opp_kn, occ_n, allow_kd1, chk_kd1, fail_why)) {
                                st.moves_seen++;
                            } else if (fail_why == "SMOTHERED_MATE") {
                                // Genuine checkmate (or slider/rook 3rd-capture) on a non-00 castling tag (tu!=0 || tl!=0):
                                // verified exhaustively in python-chess via locked_smothered_audit.txt!
                                assert(jb.tu != 0 || jb.tl != 0);
                                st.moves_tagdrop++;
                                st.smothered_lines.push_back(
                                    "3K " + string(1, jb.kind) + to_string(jb.tu) + to_string(jb.tl) + " "
                                    + to_string(X) + " " + to_string(Y) + " " + to_string(d_push) + " "
                                    + to_string(r) + " " + to_string(u_bb) + " " + to_string(l_bb) + " "
                                    + to_string(sq) + " " + to_string(dsq));
                            } else {
                                all_ok = false; st.moves_open++;
                            }
                            continue;
                        }
                        int nu = u, nv = v;
                        if (is_pair_member) nu = pid37[sl ^ pa37[u] ^ pb37[u]][dsl];
                        else nv = dsl;
                        if (has(pos(m, T, nu, nv)) || try_routes_3_5_3k(bit(sq) | bit(dsq), sq, dsq)) { st.moves_seen++; }
                        else { all_ok = false; fail_why = "kn_unseen"; st.moves_open++; }
                    }
                };
                if (target_turn == A) { check_kn_moves(pa37[u], true); check_kn_moves(pb37[u], true); }
                else { check_kn_moves(v, false); }

                // 2) Rook moves (unreserved -> check `seen` at turn T! Wait: also check 2-square rook slide Ra8-a6/Ra1-a3?
                //    No! Whenever a7-a6 stepped, a6 has a pawn so Ra8 can only reach a7 and b8 (1-sq); what if Ra8 is on a7 and a7->a5 (D) happened?!
                //    WAIT A SECOND!! CHECK IF A ROOK CAN SLIDE FURTHER THAN 1 SQUARE WHEN S_push == H[j]^8 OR X == H[j]^8!!
                //    - If X == H[j]^8 (mode 0): X's rook is RESERVED (moving it is a tag_drop!).
                //    - If S_push == H[j]^8: S_push belongs to side T, NOT side 1-T!
                //    - For side 1-T's unreserved rook `j`: its pawn `H[j]^8` is EITHER home (`H[j]^8`) OR on `H[j]^16`!
                //      So the ONLY legal quiet squares of rook `j` are `H[j], H[j]^1, H[j]^8` (all in `o.next[target_turn]`)!
                //    - EXCEPT: can `Ra1` slide `a1 -> b1 -> c1`? `c1` has `Bc1`! `h1 -> g1 -> f1`? `f1` has `Bf1` (`Q`) or in `B` `Rh1` is reserved!
                //    SO `o.next[target_turn]` HAS 100% OF ALL UNRESERVED ROOK MOVES + OPENING STEPS OF SIDE `target_turn`!!
                for (int j = 0; j < o.n[target_turn]; j++) if (!(occ & o.block[target_turn][j])) {
                    int mm = o.next[target_turn][j];
                    const Cfg3K& o2 = w[mm];
                    int nu = pid37[o2.sq2slot[o.slot[pa37[u]]]][o2.sq2slot[o.slot[pb37[u]]]];
                    int nv = o2.sq2slot[o.slot[v]];
                    if (has(pos(mm, T, nu, nv))) st.moves_seen++;
                    else { all_ok = false; fail_why = "edge_unseen"; st.moves_open++; }
                }

                // 3) Ke1 <-> Kd1 (when target_turn == 1 and allow_kd1)
                if (target_turn == 1 && o.kd1_partner >= 0) {
                    int kdest = 4 - (1 - kd1);
                    if (!(occ_all & bit(kdest)) && !(u_bb & jump_sq[kdest])) {
                        int mm = o.kd1_partner; const Cfg3K& o2 = w[mm];
                        int nu = pid37[o2.sq2slot[o.slot[pa37[u]]]][o2.sq2slot[o.slot[pb37[u]]]];
                        int nv = o2.sq2slot[o.slot[v]];
                        if (has(pos(mm, T, nu, nv))) st.moves_seen++;
                        else { all_ok = false; fail_why = "kd1_unseen"; st.moves_open++; }
                    }
                }

                // 4) Non-opening pawn pushes of side `target_turn`!
                //    Iterate over EVERY pawn of side `target_turn` on the board!
                //    Wait: in Mode 3K, pawns of side `target_turn` are:
                //      - 8 files (home rank `base = target_turn ? 8 : 48`, dir `dr = target_turn ? 8 : -8`)
                //      - If `A == target_turn`, the pawn from file `X%8` is on `Y` (can push `Y -> Y + dr`!).
                //      - The other 7 pawns are either on `base + f` (can push 1-step or 2-step!) OR stepped to `base + f + dr` (can push 1-step to `base + f + 2*dr`!).
                //      (Note: opening 1-steps a/h/f were ALREADY checked in step 2 via `o.next[target_turn]`!)
                int base_r = target_turn ? 8 : 48, dr = target_turn ? 8 : -8;
                for (int f = 0; f < 8; f++) {
                    int home_sq = base_r + f;
                    if (A == target_turn && home_sq == X) {
                        // Displaced pawn on Y! Can push Y -> Y + dr!
                        int d2 = Y + dr;
                        if (!(occ_all & bit(d2))) {
                            if ((A != T && check_d2_push_A_neq_T(jb.kind, jb.tu, jb.tl, 0, X, Y, d_push, r, u_bb, l_bb, occ_all, Y, d2)) ||
                                try_routes_3_5_3k(bit(Y) | bit(d2), Y)) {
                                st.moves_wide_s5++;
                            } else {
                                all_ok = false; fail_why = "wide_fail"; st.moves_open++;
                            }
                        }
                        continue;
                    }
                    // Where is file f's pawn? (Notice S_push is on side T != target_turn!)
                    int cur_sq = (o.pawns & bit(home_sq)) ? home_sq : (home_sq + dr);
                    assert(o.pawns & bit(cur_sq));
                    // 1-step push: cur_sq -> cur_sq + dr
                    int p1 = cur_sq + dr;
                    if (!(occ_all & bit(p1))) {
                        bool is_open = (cur_sq == home_sq) && is_opening_step(jb.tu, jb.tl, p1);
                        if (!is_open) {
                            if ((A != T && check_d2_push_A_neq_T(jb.kind, jb.tu, jb.tl, 0, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p1)) ||
                                try_routes_3_5_3k(bit(cur_sq) | bit(p1), cur_sq)) {
                                st.moves_d2_s5++;
                            } else {
                                all_ok = false; fail_why = "d2_1_fail"; st.moves_open++;
                            }
                        }
                        // 2-step push: home_sq -> home_sq + 2*dr (only if cur_sq == home_sq and p1 was empty!)
                        if (cur_sq == home_sq) {
                            int p2 = home_sq + 2 * dr;
                            if (!(occ_all & bit(p2))) {
                                if ((A != T && check_d2_push_A_neq_T(jb.kind, jb.tu, jb.tl, 0, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p2)) ||
                                    try_routes_3_5_3k(bit(home_sq) | bit(p1) | bit(p2), home_sq)) {
                                    st.moves_d2_s5++;
                                } else {
                                    all_ok = false; fail_why = "d2_2_fail"; st.moves_open++;
                                }
                            }
                        }
                    }
                }

                // 5) Legal kingside castle O-O (`e1g1`) on B02/B12/B22 (`T == 0`, White to move)!
                if (!is_q && jb.tl == 2 && target_turn == 1 &&
                    !(occ_all & (bit(5) | bit(6))) && !(u_bb & (jump_sq[4] | jump_sq[5] | jump_sq[6]))) {
                    int oo_res = check_oo_b2(jb, r, u_bb, l_bb, occ_all, x_wing);
                    if (oo_res == 1) st.moves_oo_2ply++;
                    else if (oo_res == 2) st.moves_oo_10ply++;
                    else { all_ok = false; fail_why = "oo_fail"; st.moves_open++; }
                }

                if (all_ok) {
                    st.closed_d1++;
                } else {
                    st.still_open++;
                    st.open_lines.push_back(
                        "3K " + string(1, jb.kind) + to_string(jb.tu) + to_string(jb.tl) + " "
                        + to_string(X) + " " + to_string(Y) + " " + to_string(d_push) + " "
                        + to_string(r) + " " + to_string(u_bb) + " " + to_string(l_bb) + " " + fail_why);
                }
            }
        }
    }
    return st;
}

struct Cfg2K {
    B room = 0, ok[2] = {0, 0}, fixed_all = 0, pawns = 0, wpawns = 0, bpawns = 0, rooks = 0;
    int n[2] = {0, 0}, next[2][10], block_sq[2][10], mask = 0, kd1_partner = -1;
};

static ResStats solve_2k(const Job& jb) {
    ResStats st; st.jb = jb;
    bool is_q = (jb.kind == 'Q');
    bool allow_kd1 = is_q && (jb.tl == 0);
    bool allow_fu = (jb.tu != 0), allow_fl = (jb.tl != 0);
    int X = jb.X, Y = jb.Y, C = jb.C, z = jb.z;
    int A = (Y < 32) ? 1 : 0, d_push = jb.d_push, T = (d_push < 32) ? 1 : 0;
    int S_push = (T ? 8 : 48) + d_push % 8;
    int first = A, second = 1 - z;
    int x_wing = -1, s_wing = -1;
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == X) x_wing = j;
        if ((HOME[j] ^ 8) == S_push) s_wing = j;
    }
    B req_sq = req_sq_mask(jb.tu, jb.tl, d_push);
    const unordered_set<S5Key, S5Hash>* s5_bad = nullptr;
    { auto it = S5_BAD.find({jb.kind, jb.tu, jb.tl, d_push}); if (it != S5_BAD.end()) s5_bad = &it->second; }
    auto is_s5_good = [&](int r31, B u31, B l31) -> bool {
        if ((u31 | l31) & req_sq) return false;
        int lk = is_q ? (4 - r31 / 2500) : 4;
        if ((u31 & jump_sq[lk]) || (l31 & jump_sq[60])) return false;
        if (s5_bad && s5_bad->count({r31, u31, l31})) return false;
        return true;
    };

    int indexof[5000], raw[5000]; fill(indexof, indexof + 5000, -1); int M = 0;
    for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
    for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
    for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
    for (int r0 = 0; r0 < 625; r0++) {
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        if (jb.tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
        if (jb.tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
        if (jb.tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
        if (jb.tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
        if (jb.mode == 1) { if (dv[x_wing] != 3) continue; }
        else {
            if (C == 0 && (dv[2] == 0 || dv[2] == 2)) continue;
            if (C == 6 && (dv[3] == 1 || dv[3] == 3)) continue;
            if (Y == 23 && dv[3] >= 2) continue;
        }
        if (s_wing >= 0 && dv[s_wing] < 2) continue;
        if (fu && S_push == 53) continue;
        if (fl && S_push == 13) continue;
        int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
        indexof[r] = M; raw[M++] = r;
    }

    vector<Cfg2K> w(M);
    for (int m = 0; m < M; m++) {
        Cfg2K& o = w[m];
        int r = raw[m], r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
        int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        int lking = is_q ? (4 - kd1) : 4;
        B fixed = bit(lking) | bit(60) | bit(2) | bit(58) | bit(59) | bit(61) | bit(is_q ? 5 : 3) | bit(C);
        B wp = 0x000000000000ff00ULL, bp = 0x00ff000000000000ULL;
        if (A) { wp ^= bit(X); wp |= bit(Y); } else { bp ^= bit(X); bp |= bit(Y); }
        if (T) { wp ^= bit(S_push); wp |= bit(d_push); } else { bp ^= bit(S_push); bp |= bit(d_push); }
        for (int j = 0; j < 4; j++) {
            bool is_xw = (jb.mode == 1 && j == x_wing), is_sw = (j == s_wing);
            if (!is_xw && !is_sw && dv[j] >= 2) {
                if (j >= 2) { wp ^= bit(HOME[j] ^ 8); wp |= bit(HOME[j] ^ 16); }
                else { bp ^= bit(HOME[j] ^ 8); bp |= bit(HOME[j] ^ 16); }
                o.mask |= 1 << j;
            }
        }
        if (fu) { bp ^= bit(53); bp |= bit(45); o.mask |= 1 << 4; }
        if (fl) { wp ^= bit(13); wp |= bit(21); o.mask |= 1 << 5; }
        B pawns = wp | bp;
        B rooks = 0; for (int j = 0; j < 4; j++) rooks |= bit(rook_sq(j, dv[j]));
        o.fixed_all = fixed; o.pawns = pawns; o.wpawns = wp; o.bpawns = bp; o.rooks = rooks;
        o.room = ~(fixed | pawns | rooks); assert(__builtin_popcountll(o.room) == 36);
        o.ok[0] = o.room & ~jump_sq[lking]; o.ok[1] = o.room & ~jump_sq[60];
        auto edge = [&](int side, int rr, int to_sq) {
            int di = indexof[rr]; if (di < 0 || to_sq == C) return;
            int k = o.n[side]++; o.next[side][k] = di; o.block_sq[side][k] = to_sq;
        };
        for (int j = 0; j < 4; j++) {
            if (jb.mode == 1 && j == x_wing) continue;
            int h = HOME[j], v = dv[j], k = MULT[j], side = j / 2;
            bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
            if (j != s_wing && v < 2 && (h ^ 16) != Y) edge(side, r + 2 * k, h ^ 16);
            if (!reserved) {
                if (v == 0 || v == 2) edge(side, r + k, h ^ 1);
                if (v == 1 || v == 3) edge(side, r - k, h);
                if (v == 2) edge(side, r + 2 * k, h ^ 8);
                if (v == 4) edge(side, r - 2 * k, h);
            }
        }
        if (!fu && allow_fu && S_push != 53) edge(0, r + 625, 45);
        if (!fl && allow_fl && S_push != 13) edge(1, r + 1250, 21);
        if (allow_kd1) o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
    }

    auto key2k = [&](int m, int t, int x, int y) -> int { return (((m << 1) | t) << 12) | (x << 6) | y; };
    vector<uint8_t> seen((size_t)M * 8192, 0);
    auto add2k = [&](int m, int t, int x, int y, vector<int>& q, int cur_mask) {
        int k = key2k(m, t, x, y); if (!seen[k]) { seen[k] = 1; if (w[m].mask == cur_mask) q.push_back(k); }
    };

    for (int m = 0; m < M; m++) {
        const Cfg2K& o = w[m]; int r = raw[m];
        int r31 = (jb.mode == 1) ? (r - 2 * MULT[x_wing]) : r;
        int lking = is_q ? (4 - r / 2500) : 4;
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
                    if (sq == C || sq == Y || sq == X || (req_sq & bit(sq))) return;
                    prev_r31[npr] = nr; prev_rsq[npr] = sq; npr++;
                };
                if (v == 0) try_prev(1); else if (v == 1) try_prev(0);
                else if (v == 2) { try_prev(3); try_prev(4); } else if (v == 3) try_prev(2); else if (v == 4) try_prev(2);
            }
        }
        B seed_ban = req_sq | bit(X);
        B b31_empty_base = (o.room | bit(Y)) & ~bit(X) & ~req_sq;
        B opp_safe_sq = ~jump_sq[(1 - A) ? 60 : lking];
        B xset = o.ok[first] & ~seed_ban;
        while (xset) {
            int x = pop(xset); B yset = o.ok[second] & ~(seed_ban | bit(x));
            while (yset) {
                int y = pop(yset);
                B u31 = 0, l31 = 0;
                (z ? l31 : u31) |= bit(C); (first ? l31 : u31) |= bit(x); (second ? l31 : u31) |= bit(y); ((1 - A) ? l31 : u31) |= bit(Y);
                if (A != T) {
                    if (is_s5_good(r31, u31, l31)) seen[key2k(m, T, x, y)] = 1;
                } else {
                    bool ok = false; B occ31 = u31 | l31;
                    for (int ri = 0; ri < npr; ri++) if (!(occ31 & bit(prev_rsq[ri])) && is_s5_good(prev_r31[ri], u31, l31)) { ok = true; break; }
                    if (!ok && (1 - A) == 1 && allow_kd1) {
                        int kd1 = r31 / 2500, other_k = 4 - (1 - kd1);
                        if (!(occ31 & bit(other_k)) && !(u31 & jump_sq[other_k]) && is_s5_good(kd1 ? r31 - 2500 : r31 + 2500, u31, l31)) ok = true;
                    }
                    if (!ok) {
                        B opp_kns = (1 - A) ? l31 : u31; B avail = b31_empty_base & ~occ31 & opp_safe_sq; B tk = opp_kns;
                        while (tk && !ok) {
                            int ksq = pop(tk); B cands = jump_sq[ksq] & avail;
                            while (cands) {
                                int psq = pop(cands); B u31p = u31, l31p = l31;
                                if (1 - A == 0) u31p = (u31 ^ bit(ksq)) | bit(psq); else l31p = (l31 ^ bit(ksq)) | bit(psq);
                                if (is_s5_good(r31, u31p, l31p)) { ok = true; break; }
                            }
                        }
                    }
                    if (ok) seen[key2k(m, 1 - T, x, y)] = 1;
                }
            }
        }
    }

    int slider_side = unlocked_slider_side(is_q, d_push);
    vector<int> q;
    for (int mask = 0; mask < 64; mask++) {
        q.clear();
        for (int m = 0; m < M; m++) if (w[m].mask == mask)
            for (int off = 0; off < 8192; off++) if (seen[m * 8192 + off]) q.push_back(m * 8192 + off);
        for (size_t qi = 0; qi < q.size(); qi++) {
            int k = q[qi], y = k & 63, x = (k >> 6) & 63, t = (k >> 12) & 1, m = k >> 13;
            const Cfg2K& o = w[m]; B occ = bit(x) | bit(y);
            if (t == first) { B a = jump_sq[x] & o.ok[t] & ~occ; while (a) add2k(m, 1 - t, pop(a), y, q, mask); }
            if (t == second) { B a = jump_sq[y] & o.ok[t] & ~occ; while (a) add2k(m, 1 - t, x, pop(a), q, mask); }
            if (t == 1 && o.kd1_partner >= 0) {
                int kdest = 4 - (1 - raw[m] / 2500);
                if (!(occ & bit(kdest))) {
                    int mm = o.kd1_partner;
                    if ((w[mm].ok[first] & bit(x)) && (w[mm].ok[second] & bit(y))) add2k(mm, 0, x, y, q, mask);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & bit(o.block_sq[t][j]))) add2k(o.next[t][j], 1 - t, x, y, q, mask);
            if (t == slider_side && (o.room & bit(S_push)) && !(occ & bit(S_push))) {
                int opp = 1 - t; B ban_s = occ | bit(S_push);
                if (opp == first) { B a = jump_sq[x] & o.ok[opp] & ~ban_s; while (a) add2k(m, opp, pop(a), y, q, mask); }
                if (opp == second) { B a = jump_sq[y] & o.ok[opp] & ~ban_s; while (a) add2k(m, opp, x, pop(a), q, mask); }
                if (opp == 1 && o.kd1_partner >= 0) {
                    int kdest = 4 - (1 - raw[m] / 2500);
                    if (!(ban_s & bit(kdest))) {
                        int mm = o.kd1_partner;
                        if ((w[mm].ok[first] & bit(x)) && (w[mm].ok[second] & bit(y))) add2k(mm, opp, x, y, q, mask);
                    }
                }
                for (int j = 0; j < o.n[opp]; j++) if (!(ban_s & bit(o.block_sq[opp][j]))) add2k(o.next[opp][j], opp, x, y, q, mask);
            }
        }
    }

    auto has2k = [&](int m, int t, int x, int y) -> bool {
        return seen[key2k(m, t, x, y)] || (first == second && seen[key2k(m, t, y, x)]);
    };

    int target_turn = 1 - T;
    for (int m = 0; m < M; m++) {
        const Cfg2K& o = w[m]; int r = raw[m]; int kd1 = r / 2500;
        B xset = o.ok[first] & ~req_sq;
        while (xset) {
            int x = pop(xset); B yset = o.ok[second] & ~(req_sq | bit(x));
            while (yset) {
                int y = pop(yset);
                if (first == second && x > y) continue;
                if (has2k(m, target_turn, x, y)) continue;
                st.raw_miss++;

                B occ = bit(x) | bit(y);
                B u_bb = 0, l_bb = 0;
                (z ? l_bb : u_bb) |= bit(C); (first ? l_bb : u_bb) |= bit(x); (second ? l_bb : u_bb) |= bit(y);
                B occ_all = o.fixed_all | o.pawns | o.rooks | occ;

                bool all_ok = true;
                string fail_why = "";

                // Helper: routes.py exact 3-ply / 5-ply knight staging from `seen` for 2K!
                auto try_routes_3_5_2k = [&](B ban_move_sq, int move_from_sq, int move_to_sq = -1) -> bool {
                    int r0 = r % 625;
                    int own_opp_k = target_turn ? 60 : (is_q ? (4 - kd1) : 4);
                    int opp_opp_k = target_turn ? (is_q ? (4 - kd1) : 4) : 60;
                    B own_safe = ~jump_sq[own_opp_k];
                    B opp_safe = ~jump_sq[opp_opp_k];

                    // Moving knights of `own = target_turn` (among x and y; never move fixed C!)
                    vector<pair<int, int>> own_mov, opp_mov; // (sq, is_x: 1 or 0)
                    if (first == target_turn && x != move_from_sq) own_mov.push_back({x, 1});
                    if (second == target_turn && y != move_from_sq) own_mov.push_back({y, 0});
                    if (first == T) opp_mov.push_back({x, 1});
                    if (second == T) opp_mov.push_back({y, 0});

                    for (auto [kx, is_x] : own_mov) {
                        B ws = jump_sq[kx] & ~occ_all & ~ban_move_sq & own_safe;
                        while (ws) {
                            int wsq = pop(ws);
                            // 5-ply: kx -> wsq -> zsq
                            B zs5 = jump_sq[wsq] & ~occ_all & ~ban_move_sq & own_safe;
                            while (zs5) {
                                int zsq = pop(zs5);
                                int nx = is_x ? zsq : x, ny = is_x ? y : zsq;
                                if (!has2k(m, target_turn, nx, ny)) continue;
                                B occ_a = (occ_all ^ bit(kx)) | bit(zsq) | ban_move_sq;
                                for (auto [ko, _] : opp_mov) {
                                    if (jump_sq[ko] & ~occ_a & ~bit(wsq) & opp_safe) return true;
                                }
                                for (int j = 2 * T; j < 2 * T + 2; j++) {
                                    if (jb.mode == 1 && j == x_wing) continue;
                                    if ((T == 0 && jb.tu == j + 1) || (T == 1 && jb.tl == (j - 2) + 1)) continue;
                                    int rv = dig(r0, j);
                                    auto ok_rk = [&](int nv) {
                                        int rq = rook_sq(j, nv);
                                        return rq != C && !((occ_a | bit(wsq)) & bit(rq));
                                    };
                                    if ((rv == 0 && ok_rk(1)) || (rv == 1 && ok_rk(0)) || (rv == 2 && (ok_rk(3) || ok_rk(4))) || (rv == 3 && ok_rk(2)) || (rv == 4 && ok_rk(2)))
                                        return true;
                                }
                                if (T == 1 && allow_kd1) {
                                    int kdest = 4 - (1 - kd1);
                                    B u_a = target_turn ? u_bb : ((u_bb ^ bit(kx)) | bit(zsq));
                                    B u_after = (target_turn == 0 && move_to_sq >= 0) ? ((u_a ^ bit(move_from_sq)) | bit(move_to_sq)) : u_a;
                                    if (!((occ_a | bit(wsq)) & bit(kdest)) && !(u_after & jump_sq[kdest])) return true;
                                }
                            }
                            // 3-ply: kx -> wsq, opp ko -> zsq
                            for (auto [ko, o_is_x] : opp_mov) {
                                B zs3 = jump_sq[ko] & ~occ_all & ~ban_move_sq & ~bit(wsq) & opp_safe;
                                while (zs3) {
                                    int zsq = pop(zs3);
                                    int nx = is_x ? wsq : (o_is_x ? zsq : x);
                                    int ny = (!is_x) ? wsq : ((!o_is_x) ? zsq : y);
                                    if (has2k(m, target_turn, nx, ny)) return true;
                                }
                            }
                        }
                    }
                    return false;
                };

                // Check if trapped knight C itself has ANY legal quiet move (e.g. wave4/unlock Nh1->f2 when fl==1 or Nh8->f7 when fu==1!)
                // If C escapes to `dsq` (when A != T, so target_turn == A), B_esc at turn T is directly seeded from s5(tag, d_push) --(PxN)--> B_esc!
                if (z == target_turn) {
                    B cdest = jump_sq[C] & ~occ_all;
                    while (cdest) {
                        int dsq = pop(cdest);
                        B u_esc = z ? u_bb : ((u_bb ^ bit(C)) | bit(dsq));
                        B l_esc = z ? ((l_bb ^ bit(C)) | bit(dsq)) : l_bb;
                        int r31 = (jb.mode == 1) ? (r - 2 * MULT[x_wing]) : r;
                        B u31 = A ? (u_esc | bit(Y)) : u_esc;
                        B l31 = A ? l_esc : (l_esc | bit(Y));
                        if (A != T && !((u31 | l31) & bit(X)) && check_s5_paired(jb.kind, jb.tu, jb.tl, d_push, r31, u31, l31)) {
                            st.moves_seen++;
                        } else {
                            all_ok = false; fail_why = "C_escaped"; st.moves_open++;
                        }
                    }
                }

                // 1) Moving knight quiet moves of side `target_turn`
                auto check_kn = [&](int sq, bool is_x) {
                    B dests = jump_sq[sq] & ~occ_all;
                    int opp_k = (target_turn == 0) ? (is_q ? (4 - kd1) : 4) : 60;
                    while (dests) {
                        int dsq = pop(dests);
                        if (jump_sq[opp_k] & bit(dsq)) {
                            B own_p = target_turn ? o.wpawns : o.bpawns, opp_p = target_turn ? o.bpawns : o.wpawns;
                            B own_kn = ((target_turn ? l_bb : u_bb) ^ bit(sq)) | bit(dsq);
                            B opp_kn = target_turn ? u_bb : l_bb;
                            B occ_n = (occ_all ^ bit(sq)) | bit(dsq);
                            int nx = is_x ? dsq : x, ny = is_x ? y : dsq;
                            auto chk_kd1 = [&](int k2) {
                                int mm = o.kd1_partner; return mm >= 0 && has2k(mm, target_turn, nx, ny);
                            };
                            if (check_kn_check_reply(is_q, jb.tu, jb.tl, T, opp_k, dsq, own_p, opp_p, own_kn, opp_kn, occ_n, allow_kd1, chk_kd1, fail_why)) {
                                st.moves_seen++;
                            } else if (fail_why == "SMOTHERED_MATE") {
                                assert(jb.tu != 0 || jb.tl != 0);
                                st.moves_tagdrop++;
                                st.smothered_lines.push_back(
                                    "2K" + to_string(jb.mode) + " " + string(1, jb.kind) + to_string(jb.tu) + to_string(jb.tl)
                                    + " " + to_string(X) + " " + to_string(Y) + " " + to_string(d_push)
                                    + " " + to_string(C) + " " + to_string(z) + " " + to_string(r)
                                    + " " + to_string(x) + " " + to_string(y) + " " + to_string(sq) + " " + to_string(dsq));
                            } else {
                                all_ok = false; st.moves_open++;
                            }
                            continue;
                        }
                        int nx = is_x ? dsq : x, ny = is_x ? y : dsq;
                        if (has2k(m, T, nx, ny) || try_routes_3_5_2k(bit(sq) | bit(dsq), sq, dsq)) st.moves_seen++;
                        else { all_ok = false; fail_why = "kn_unseen"; st.moves_open++; }
                    }
                };
                if (first == target_turn) check_kn(x, true);
                if (second == target_turn) check_kn(y, false);

                // 2) Rook / opening-step moves inside `o.next[target_turn]`
                for (int j = 0; j < o.n[target_turn]; j++) if (!(occ & bit(o.block_sq[target_turn][j]))) {
                    if (has2k(o.next[target_turn][j], T, x, y)) st.moves_seen++;
                    else { all_ok = false; fail_why = "edge_unseen"; st.moves_open++; }
                }

                // 3) Ke1 <-> Kd1
                if (target_turn == 1 && o.kd1_partner >= 0) {
                    int kdest = 4 - (1 - kd1);
                    if (!(occ_all & bit(kdest)) && !(u_bb & jump_sq[kdest])) {
                        if (has2k(o.kd1_partner, T, x, y)) st.moves_seen++;
                        else { all_ok = false; fail_why = "kd1_unseen"; st.moves_open++; }
                    }
                }

                // 4) Non-opening pawn pushes of side `target_turn`
                int base_r = target_turn ? 8 : 48, dr = target_turn ? 8 : -8;
                for (int f = 0; f < 8; f++) {
                    int home_sq = base_r + f;
                    if (A == target_turn && home_sq == X) {
                        int d2 = Y + dr;
                        if (!(occ_all & bit(d2))) {
                            if ((A != T && check_d2_push_A_neq_T(jb.kind, jb.tu, jb.tl, jb.mode, X, Y, d_push, r, u_bb, l_bb, occ_all, Y, d2)) ||
                                try_routes_3_5_2k(bit(Y) | bit(d2), Y)) {
                                st.moves_wide_s5++;
                            } else { all_ok = false; fail_why = "wide_fail"; st.moves_open++; }
                        }
                        continue;
                    }
                    int cur_sq = (o.pawns & bit(home_sq)) ? home_sq : (home_sq + dr);
                    assert(o.pawns & bit(cur_sq));
                    int p1 = cur_sq + dr;
                    if (!(occ_all & bit(p1))) {
                        bool is_open = (cur_sq == home_sq) && is_opening_step(jb.tu, jb.tl, p1);
                        if (!is_open) {
                            if ((A != T && check_d2_push_A_neq_T(jb.kind, jb.tu, jb.tl, jb.mode, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p1)) ||
                                try_routes_3_5_2k(bit(cur_sq) | bit(p1), cur_sq)) {
                                st.moves_d2_s5++;
                            } else { all_ok = false; fail_why = "d2_1_fail"; st.moves_open++; }
                        }
                        if (cur_sq == home_sq) {
                            int p2 = home_sq + 2 * dr;
                            if (!(occ_all & bit(p2))) {
                                if ((A != T && check_d2_push_A_neq_T(jb.kind, jb.tu, jb.tl, jb.mode, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p2)) ||
                                    try_routes_3_5_2k(bit(home_sq) | bit(p1) | bit(p2), home_sq)) {
                                    st.moves_d2_s5++;
                                } else { all_ok = false; fail_why = "d2_2_fail"; st.moves_open++; }
                            }
                        }
                    }
                }

                // 5) Legal kingside castle O-O (`e1g1`) on B02/B12/B22 (`T == 0`, White to move)!
                if (!is_q && jb.tl == 2 && target_turn == 1 &&
                    !(occ_all & (bit(5) | bit(6))) && !(u_bb & (jump_sq[4] | jump_sq[5] | jump_sq[6]))) {
                    int oo_res = check_oo_b2(jb, r, u_bb, l_bb, occ_all, x_wing);
                    if (oo_res == 1) st.moves_oo_2ply++;
                    else if (oo_res == 2) st.moves_oo_10ply++;
                    else { all_ok = false; fail_why = "oo_fail"; st.moves_open++; }
                }

                if (all_ok) {
                    st.closed_d1++;
                } else {
                    st.still_open++;
                    st.open_lines.push_back(
                        "2K" + to_string(jb.mode) + " " + string(1, jb.kind) + to_string(jb.tu) + to_string(jb.tl)
                        + " " + to_string(X) + " " + to_string(Y) + " " + to_string(d_push)
                        + " " + to_string(C) + " " + to_string(z) + " " + to_string(r)
                        + " " + to_string(x) + " " + to_string(y) + " " + fail_why);
                }
            }
        }
    }
    return st;
}

static int parse_sq(const string& s) {
    assert(s.size() == 2);
    return (s[1] - '1') * 8 + (s[0] - 'a');
}

int main() {
    double t0 = omp_get_wtime();
    init_global("/Users/computer/checkmate-work/tracks/t30_branchI_close/s5_bad_table.txt");

    // Parse ALL non-zero jobs from locked_castling.log!
    ifstream lf("/Users/computer/checkmate-work/tracks/t30_branchI_close/locked_castling.log");
    assert(lf);
    vector<Job> jobs;
    string line;
    long long exp_miss = 0;
    while (getline(lf, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string ms, tag, diag, dps, Cs, zs, frs, sds, cas, misss;
        ss >> ms >> tag >> diag >> dps >> Cs >> zs >> frs >> sds >> cas >> misss;
        long long miss = stoll(misss.substr(5));
        if (miss == 0) continue;
        exp_miss += miss;
        int mode = ms[1] - '0';
        assert(mode >= 0 && mode <= 2);
        int X = parse_sq(diag.substr(0, 2)), Y = parse_sq(diag.substr(3, 2));
        int dp = stoi(dps.substr(3)), C = stoi(Cs.substr(2)), z = stoi(zs.substr(2));
        jobs.push_back({mode, tag[0], tag[1] - '0', tag[2] - '0', X, Y, dp, C, z});
    }
    cout << "Loaded " << jobs.size() << " non-zero locked_castling jobs (expected raw_miss=" << exp_miss << ")...\n" << flush;

    vector<ResStats> out(jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(4)
    for (int i = 0; i < (int)jobs.size(); i++) {
        out[i] = (jobs[i].mode == 0) ? solve_3k(jobs[i]) : solve_2k(jobs[i]);
    }

    long long tot_raw = 0, tot_closed = 0, tot_open = 0;
    long long tot_seen = 0, tot_d2 = 0, tot_wide = 0, tot_td = 0, tot_oo2 = 0, tot_oo10 = 0, tot_mopen = 0;
    ofstream of("/Users/computer/checkmate-work/tracks/t30_branchI_close/locked_residuals_open.err");
    ofstream sf("/Users/computer/checkmate-work/tracks/t30_branchI_close/locked_smothered_audit.txt");
    map<string, long long> by_why;
    for (const auto& r : out) {
        tot_raw += r.raw_miss; tot_closed += r.closed_d1; tot_open += r.still_open;
        tot_seen += r.moves_seen; tot_d2 += r.moves_d2_s5; tot_wide += r.moves_wide_s5; tot_td += r.moves_tagdrop;
        tot_oo2 += r.moves_oo_2ply; tot_oo10 += r.moves_oo_10ply; tot_mopen += r.moves_open;
        for (const auto& l : r.open_lines) {
            of << l << "\n";
            string why = l.substr(l.rfind(' ') + 1);
            by_why[why]++;
        }
        for (const auto& l : r.smothered_lines) sf << l << "\n";
    }
    assert(tot_raw == exp_miss);
    cout << "========================================================================\n";
    cout << "DONE ALL " << jobs.size() << " RESIDUAL CLOSER JOBS in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s!\n";
    cout << "  raw_miss   = " << tot_raw << "\n";
    cout << "  closed_d1  = " << tot_closed << " (" << fixed << setprecision(4) << (100.0 * tot_closed / tot_raw) << "%)\n";
    cout << "  still_open = " << tot_open << "\n";
    cout << "  moves_verified: seen=" << tot_seen << " d2_s5=" << tot_d2 << " wide_s5=" << tot_wide
         << " tagdrop_0castle=" << tot_td << " oo_2ply=" << tot_oo2 << " oo_10ply=" << tot_oo10
         << " (oo_tot=" << (tot_oo2 + tot_oo10) << ") open_moves=" << tot_mopen << "\n";
    for (auto& [k, v] : by_why) cout << "    open reason " << k << ": " << v << " (sampled)\n";
    cout << "========================================================================\n";
    return 0;
}
