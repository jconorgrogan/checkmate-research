// SA-58 Audit 3: Exhaustive Clean-Room Instrumentation of close_locked_residuals.cpp
// Across ALL 485 Non-Zero Jobs (ALL 210,592 Raw Misses out of 4,886,272,362!) using clean_chess.hpp!
//
// For EVERY SINGLE ONE of the 210,592 raw misses:
//   1. Builds the exact clean_chess::Position and enumerates EVERY legal non-capture move preserving req_cr
//      (PLUS separately counts every legal O-O castling move!).
//   2. Verifies 1-to-1 coverage against close_locked_residuals.cpp's move loop -> catches ANY omitted move type!
//   3. Whenever try_routes_3_5_3k / try_routes_3_5_2k closes a move, ACTUALLY REPLAYS the 3-ply or 5-ply
//      witness sequence in clean_chess::Position::is_legal() + StateKey match -> catches kd1 check bug, EP bug, pin bug!
//   4. Whenever check_kn_check_reply closes a checking move, INDEPENDENTLY verifies in clean_chess::Position
//      that the move is legal, gives check, is NOT checkmate, and every quiet tag-preserving reply is covered!
//   5. Whenever check_d2_push_A_neq_T closes a pawn push, INDEPENDENTLY verifies the s5/wide/mode2 witness
//      in clean_chess::Position (exact legality, exact StateKey, strict s5/plus.cpp:56 edge-D digit>=2)!
//
// Uses 4 OpenMP threads, #ifdef NDEBUG #error!

#ifdef NDEBUG
#error Enable assertions
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return (r / MULT[j]) % 5; }
static inline int rook_sq(int j, int v) {
    return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}
static inline uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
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
static set<QxpKey> QXP_ACTIVE_P31;

static void init_global() {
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
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t30_branchI_close/s5_bad_table.txt");
        assert(in);
        int nrows; in >> nrows; assert(nrows == 61038);
        for (int i = 0; i < nrows; i++) {
            string tag; int d, r; B u, v;
            in >> tag >> d >> r >> u >> v;
            S5_BAD[{tag[0], tag[1] - '0', tag[2] - '0', d}].insert({r, u, v});
        }
    }
    {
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
    {
        ifstream ql("/Users/computer/checkmate-work/tracks/t30_branchI_close/qxp_castling.log");
        assert(ql);
        string ln;
        while (getline(ql, ln)) {
            if (ln.empty() || (ln[0] != 'Q' && ln[0] != 'B')) continue;
            stringstream ss(ln);
            string tag, dn, tok;
            ss >> tag >> dn;
            int d = -1, s = -1, p31 = -1;
            while (ss >> tok) {
                if (tok.rfind("d=", 0) == 0) d = stoi(tok.substr(2));
                else if (tok.rfind("s=", 0) == 0) s = stoi(tok.substr(2));
                else if (tok.rfind("p31=", 0) == 0) p31 = stoi(tok.substr(4));
            }
            if (p31 == 1) QXP_ACTIVE_P31.insert({tag[0], tag[1]-'0', tag[2]-'0', d, s});
        }
        assert(QXP_ACTIVE_P31.size() == 335);
    }
}

static B b2_oo_sq47_mask() {
    B m = 0;
    for (int s = 16; s < 48; s++) m |= bit(s);
    for (int s : {57, 62, 1, 6, 5, 48, 55, 53, 8, 15, 13, 56, 63, 0, 7}) m |= bit(s);
    return m;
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

// Build clean_chess::Position for any locked_castling state!
static Position make_pos(bool is_q, int tu, int tl, int kd1, B wp, B bp, B rooks, int r0, B u_bb, B l_bb, int turn) {
    Position p = Position::empty();
    p.put_piece(is_q ? (4 - kd1) : 4, WHITE, KING);
    p.put_piece(E8, BLACK, KING);
    p.put_piece(C1, WHITE, BISHOP);
    p.put_piece(C8, BLACK, BISHOP);
    p.put_piece(D8, BLACK, QUEEN);
    p.put_piece(F8, BLACK, BISHOP);
    if (is_q) p.put_piece(F1, WHITE, BISHOP);
    else p.put_piece(D1, WHITE, QUEEN);
    B tmp = wp; while (tmp) p.put_piece(pop(tmp), WHITE, PAWN);
    tmp = bp; while (tmp) p.put_piece(pop(tmp), BLACK, PAWN);
    for (int j = 0; j < 4; j++) p.put_piece(rook_sq(j, dig(r0, j)), j >= 2 ? WHITE : BLACK, ROOK);
    tmp = u_bb; while (tmp) p.put_piece(pop(tmp), BLACK, KNIGHT);
    tmp = l_bb; while (tmp) p.put_piece(pop(tmp), WHITE, KNIGHT);
    p.castling = req_cr(tu, tl);
    p.turn = turn ? WHITE : BLACK;
    assert(p.piece_count() == 30 && p.is_valid());
    return p;
}

static bool replay_clean(const Position& start, const vector<Move>& seq, const Position& target) {
    Position q = start;
    for (Move m : seq) {
        if (!q.is_legal(m)) return false;
        q = q.make_move_unchecked(m);
    }
    return q.state_key() == target.state_key();
}

// Strict clean-room verification of a 31-piece s5 state!
static Position make_s5_pos(char kind, int tu, int tl, int s5_d, int r31, B u31, B l31) {
    bool is_q = (kind == 'Q');
    int T = (s5_d < 32) ? 1 : 0;
    int S = (T ? 8 : 48) + s5_d % 8;
    int r0 = r31 % 625, fu = (r31 / 625) & 1, fl = (r31 / 1250) & 1, kd1 = r31 / 2500;
    Position p = Position::empty();
    p.put_piece(is_q ? (4 - kd1) : 4, WHITE, KING);
    p.put_piece(E8, BLACK, KING);
    p.put_piece(C1, WHITE, BISHOP); p.put_piece(C8, BLACK, BISHOP);
    p.put_piece(D8, BLACK, QUEEN); p.put_piece(F8, BLACK, BISHOP);
    if (is_q) p.put_piece(F1, WHITE, BISHOP); else p.put_piece(D1, WHITE, QUEEN);
    for (int f = 0; f < 8; f++) { p.put_piece(8 + f, WHITE, PAWN); p.put_piece(48 + f, BLACK, PAWN); }
    p.remove_piece(S); p.put_piece(s5_d, T ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        int h = HOME[j], v = dig(r0, j);
        if ((h ^ 8) != S && v >= 2) {
            p.remove_piece(h ^ 8); p.put_piece(h ^ 16, j >= 2 ? WHITE : BLACK, PAWN);
        }
        p.put_piece(rook_sq(j, v), j >= 2 ? WHITE : BLACK, ROOK);
    }
    if (fu) { p.remove_piece(F7); p.put_piece(F6, BLACK, PAWN); }
    if (fl) { p.remove_piece(F2); p.put_piece(F3, WHITE, PAWN); }
    B tmp = u31; while (tmp) p.put_piece(pop(tmp), BLACK, KNIGHT);
    tmp = l31; while (tmp) p.put_piece(pop(tmp), WHITE, KNIGHT);
    p.castling = req_cr(tu, tl);
    p.turn = (1 - T) ? WHITE : BLACK;
    return p;
}

static bool check_kn_check_reply(
    bool is_q, int tu, int tl, int opp_col, int opp_k, int dsq,
    B own_pawns, B opp_pawns, B own_kn, B opp_kn, B occ_new,
    bool allow_kd1, function<bool(int)> check_kd1_seen, string& why_fail)
{
    bool has_cap = false;
    int pr = dsq / 8 + (opp_col ? -1 : 1);
    if (pr >= 0 && pr < 8) {
        int f = dsq % 8;
        if (f > 0 && (opp_pawns & bit(pr * 8 + f - 1))) has_cap = true;
        if (f < 7 && (opp_pawns & bit(pr * 8 + f + 1))) has_cap = true;
    }
    if (jump_sq[dsq] & opp_kn) has_cap = true;
    if (opp_col == 0) {
        if (dsq == 49 || dsq == 50 || dsq == 51 || dsq == 52 || dsq == 54) has_cap = true;
    } else {
        if (dsq == 9 || dsq == 11 || dsq == 12) has_cap = true;
        if (!is_q && dsq == 10) has_cap = true;
        if (is_q && dsq == 14) has_cap = true;
    }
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
        if (opp_reserved) continue;
        if (opp_col == 1 && allow_kd1 && (k2 == 3 || k2 == 4)) {
            if (!check_kd1_seen(k2)) { why_fail = "chk_kd1_unseen"; return false; }
        } else {
            why_fail = "chk_unres_escape"; return false;
        }
    }
    if (!has_cap && !has_quiet) { why_fail = "SMOTHERED_MATE"; return false; }
    return true;
}

static bool replay_clean_noncap(const Position& start, const vector<Move>& seq, const Position& target) {
    Position q = start;
    for (Move m : seq) {
        if (!q.is_legal(m) || q.is_capture(m)) return false;
        q = q.make_move_unchecked(m);
    }
    return q.state_key() == target.state_key();
}

struct Job { int mode; char kind; int tu, tl; int X, Y, d_push, C, z; };

struct AuditCounters {
    long long raw_miss = 0, closed_d1 = 0, still_open = 0;
    long long legal_oo_skipped = 0;
    long long other_omitted_quiet = 0;
    long long routes_checked = 0, routes_failed_replay = 0;
    long long routes_kd1_used = 0, routes_kd1_failed = 0;
    long long chk_checked = 0, chk_failed_clean = 0;
    long long d2_s5_checked = 0, d2_s5_failed_clean = 0;
    long long wide_s5_checked = 0, wide_s5_failed_clean = 0;
    long long wide_fallback_checked = 0, wide_fallback_failed_clean = 0;
    long long mode2_fallback_checked = 0, mode2_fallback_failed_clean = 0;
    long long c_esc_checked = 0, c_esc_failed_clean = 0;
    long long oo_2ply_n_checked = 0, oo_2ply_r_checked = 0, oo_10ply_checked = 0;
    long long oo_failed_clean = 0, oo_fail_returned = 0;
    vector<string> samples;
    void add_sample(const string& s) { if (samples.size() < 20) samples.push_back(s); }
};

static bool is_valid_b2_oo_v2_clean(const Position& b0, const Job& jb, string& why) {
    if (jb.kind != 'B' || jb.tl != 2 || (jb.mode != 0 && jb.mode != 1)) { why = "bad_tag_mode"; return false; }
    if (b0.turn != BLACK || b0.piece_count() != 30 || !b0.is_valid()) { why = "turn_cnt_valid"; return false; }
    if (b0.in_check(WHITE) || b0.in_check(BLACK)) { why = "in_check"; return false; }
    if (b0.has_legal_en_passant()) { why = "has_legal_ep"; return false; }
    uint8_t exp_cr = (jb.tu == 1) ? CR_BQ : (jb.tu == 2 ? CR_BK : CR_NONE);
    if (b0.castling != exp_cr) { why = "wrong_cr"; return false; }
    if (b0.mailbox[G1] != int(KING) || b0.mailbox[F1] != int(ROOK) ||
        b0.mailbox[C1] != int(BISHOP) || b0.mailbox[D1] != int(QUEEN) ||
        b0.mailbox[E8] != -int(KING) || b0.mailbox[C8] != -int(BISHOP) ||
        b0.mailbox[D8] != -int(QUEEN) || b0.mailbox[F8] != -int(BISHOP)) {
        why = "fixed_mismatch"; return false;
    }
    int X = jb.X, Y = jb.Y, C = jb.C, z = jb.z, tu = jb.tu;
    if (jb.mode == 0) {
        bool ok = (X == 15 && Y == 22) || (X == 13 && Y == 20) || (X == 13 && Y == 22);
        if (tu == 1) ok = ok || (X == 48 && Y == 41) || (X == 53 && Y == 44) || (X == 53 && Y == 46);
        else if (tu == 2) ok = ok || (X == 55 && Y == 46) || (X == 53 && Y == 44) || (X == 53 && Y == 46);
        if (!ok) { why = "m0_outside_29"; return false; }
    } else {
        bool ok = (X == 8 && Y == 17 && C == 0);
        if (tu != 1) ok = ok || (X == 48 && Y == 41 && C == 56);
        if (tu != 2) ok = ok || (X == 55 && Y == 46 && C == 63);
        if (!ok) { why = "m1_outside_29"; return false; }
        if (b0.mailbox[C] != (z == 1 ? int(KNIGHT) : -int(KNIGHT))) { why = "m1_C_missing"; return false; }
        if (b0.mailbox[C ^ 1] != (C < 32 ? int(ROOK) : -int(ROOK))) { why = "m1_R_not_horiz"; return false; }
    }
    int A = (Y < 32) ? 1 : 0;
    if (b0.mailbox[Y] != (A ? int(PAWN) : -int(PAWN))) { why = "Y_pawn_missing"; return false; }
    uint64_t exp_wp = BB_RANK_2, exp_bp = BB_RANK_7;
    if (A) { exp_wp ^= bb_sq(X); exp_wp |= bb_sq(Y); }
    else { exp_bp ^= bb_sq(X); exp_bp |= bb_sq(Y); }
    const int PH[6] = {48, 55, 53, 8, 15, 13};
    bool stepped[6] = {};
    for (int pi = 0; pi < 6; pi++) {
        int ph = PH[pi];
        if (ph == X) continue;
        bool is_w = (pi >= 3);
        int ps = ph + (is_w ? 8 : -8);
        int pcode = is_w ? int(PAWN) : -int(PAWN);
        if (b0.mailbox[ps] == pcode && b0.mailbox[ph] != pcode) {
            stepped[pi] = true;
            uint64_t& ep = is_w ? exp_wp : exp_bp;
            ep ^= bb_sq(ph); ep |= bb_sq(ps);
        }
    }
    if (b0.pieces(WHITE, PAWN) != exp_wp || b0.pieces(BLACK, PAWN) != exp_bp) { why = "pawns_mismatch"; return false; }
    const int RH[3] = {56, 63, 0}, RP[3] = {0, 1, 3};
    for (int w = 0; w < 3; w++) {
        bool frozen = (tu == 1 && w == 0) || (tu == 2 && w == 1);
        int rcode = (w == 2) ? int(ROOK) : -int(ROOK);
        if (b0.mailbox[RH[w]] == rcode) {}
        else if (!frozen && b0.mailbox[RH[w] ^ 1] == rcode) {}
        else if (!frozen && stepped[RP[w]] && b0.mailbox[RH[w] ^ 8] == rcode) {}
        else { why = "rook_expandf_bad"; return false; }
    }
    uint64_t u_bb = b0.pieces(BLACK, KNIGHT), l_bb = b0.pieces(WHITE, KNIGHT);
    if (__builtin_popcountll(u_bb) != (A ? 1 : 2) || __builtin_popcountll(l_bb) != (A ? 2 : 1)) { why = "kn_cnt_bad"; return false; }
    if (u_bb & (jump_sq[4] | jump_sq[5] | jump_sq[6])) { why = "u_not_castle_safe"; return false; }
    if (l_bb & jump_sq[60]) { why = "l_checks_e8"; return false; }
    static const B SQ47 = b2_oo_sq47_mask() & ~(bit(5) | bit(6) | bit(7));
    if ((u_bb | l_bb) & ~SQ47) { why = "kn_outside_sq47"; return false; }
    return true;
}

// EXACT replica of close_locked_residuals.cpp v5 `check_oo_b2` (lines 253-329),
// instrumented to build the EXACT start state & witness and replay EVERY SINGLE ONE in clean_chess.hpp!
static int check_oo_b2_audited(
    const Job& jb, int r, B u_bb, B l_bb, B occ_all, int x_wing,
    const Position& cur_pos, AuditCounters& ac)
{
    assert(jb.kind == 'B' && jb.tl == 2);
    assert(jb.mode == 0 || jb.mode == 1);
    int d_push = jb.d_push;
    assert(d_push >= 32);
    int S_push = 48 + d_push % 8;
    bool d_split = (abs(d_push - S_push) == 16) && (S_push % 8 == 0 || S_push % 8 == 7 || (S_push % 8 == 5 && jb.tu != 0));
    int d_orig = d_split ? (S_push + d_push) / 2 : S_push;
    B d_path = bit(d_push) | ((!d_split && abs(d_push - S_push) == 16) ? bit((S_push + d_push) / 2) : 0ULL);

    B occ_p = (occ_all ^ bit(4) ^ bit(7)) | bit(5) | bit(6);
    assert(!(occ_p & bit(d_orig)));
    B occ_b0 = (occ_p ^ bit(d_push)) | bit(d_orig);
    int r0 = r % 625;

    assert(cur_pos.is_legal(Move(E1, G1)) && cur_pos.is_castling(Move(E1, G1)));
    Position p = cur_pos.make_move_unchecked(Move(E1, G1));
    Position b0 = p;
    b0.ep_square = NO_SQ;
    b0.remove_piece(d_push);
    b0.put_piece(d_orig, BLACK, PAWN);
    b0.turn = BLACK;

    // Method OO-1 (a): Stage one moving White knight kw -> zw
    B l_mov = (jb.mode == 1 && jb.z == 1) ? (l_bb ^ bit(jb.C)) : l_bb;
    B ban_zw = occ_b0 | d_path | bit(4) | bit(7) | jump_sq[60];
    B tl_k = l_mov;
    while (tl_k) {
        int kw = pop(tl_k);
        B zws = jump_sq[kw] & ~ban_zw;
        if (zws) {
            int zw = pop(zws);
            ac.oo_2ply_n_checked++;
            Position b0_pre = b0;
            b0_pre.remove_piece(kw);
            b0_pre.put_piece(zw, WHITE, KNIGHT);
            string why;
            if (!is_valid_b2_oo_v2_clean(b0_pre, jb, why) ||
                !replay_clean_noncap(b0_pre, {Move(d_orig, d_push), Move(zw, kw)}, p)) {
                ac.oo_failed_clean++;
                ac.add_sample("OO1_N_FAIL(" + why + ") " + cur_pos.fen() + " kw=" + to_string(kw) + " zw=" + to_string(zw));
            }
            return 1;
        }
    }
    // Method OO-1 (b): Stage unreserved White Ra1
    if (!(jb.mode == 1 && x_wing == 2)) {
        int rv = dig(r0, 2);
        int rcur = rook_sq(2, rv);
        auto ok_ra1 = [&](int nv) -> int {
            int rq = rook_sq(2, nv);
            return !((occ_b0 | d_path) & bit(rq)) ? rq : -1;
        };
        int ralt = -1;
        if (rv == 0) ralt = ok_ra1(1);
        else if (rv == 1) ralt = ok_ra1(0);
        else if (rv == 2) { ralt = ok_ra1(3); if (ralt < 0) ralt = ok_ra1(4); }
        else if (rv == 3) ralt = ok_ra1(2);
        else if (rv == 4) ralt = ok_ra1(2);
        if (ralt >= 0) {
            ac.oo_2ply_r_checked++;
            Position b0_pre = b0;
            b0_pre.remove_piece(rcur);
            b0_pre.put_piece(ralt, WHITE, ROOK);
            string why;
            if (!is_valid_b2_oo_v2_clean(b0_pre, jb, why) ||
                !replay_clean_noncap(b0_pre, {Move(d_orig, d_push), Move(ralt, rcur)}, p)) {
                ac.oo_failed_clean++;
                ac.add_sample("OO1_R_FAIL(" + why + ") " + cur_pos.fen() + " rcur=" + to_string(rcur) + " ralt=" + to_string(ralt));
            }
            return 1;
        }
    }

    // Method OO-2 (10-ply): B0_OO --(D)--> p (t=1) --(Kh1/Kh2 5-cycle + Black wait)--> p (t=0)
    int k_steps[2] = {7, 15};
    for (int ks : k_steps) {
        if (ks == 15 && (occ_p & bit(15))) continue;
        if (u_bb & jump_sq[ks]) continue;
        B ban_zu = occ_p | bit(4) | bit(5) | bit(6) | bit(7) | bit(ks) | jump_sq[6] | jump_sq[ks];
        auto verify_oo2 = [&](Move wm) -> int {
            ac.oo_10ply_checked++;
            Move rwm(wm.to, wm.from);
            vector<Move> seq = {
                Move(d_orig, d_push),
                Move(G1, ks), wm, Move(F1, E1), rwm, Move(E1, G1), wm, Move(G1, F1), rwm, Move(ks, G1)
            };
            string why;
            if (!is_valid_b2_oo_v2_clean(b0, jb, why) || !replay_clean_noncap(b0, seq, p)) {
                ac.oo_failed_clean++;
                ac.add_sample("OO2_FAIL(" + why + ") ks=" + to_string(ks) + " wm=" + wm.to_uci() + " " + cur_pos.fen());
            }
            return 2;
        };
        B u_mov = (jb.mode == 1 && jb.z == 0) ? (u_bb ^ bit(jb.C)) : u_bb;
        B tu_k = u_mov;
        while (tu_k) {
            int ku = pop(tu_k);
            B zus = jump_sq[ku] & ~ban_zu;
            if (zus) return verify_oo2(Move(ku, pop(zus)));
        }
        for (int j = 0; j < 2; j++) {
            if (jb.tu == j + 1) continue;
            if (jb.mode == 1 && x_wing == j) continue;
            int rv = dig(r0, j);
            int rcur = rook_sq(j, rv);
            auto ok_rk = [&](int nv) -> int {
                int rq = rook_sq(j, nv);
                return !(occ_p & bit(rq)) ? rq : -1;
            };
            int rq = -1;
            if (rv == 0) rq = ok_rk(1);
            else if (rv == 1) rq = ok_rk(0);
            else if (rv == 2) { rq = ok_rk(3); if (rq < 0) rq = ok_rk(4); }
            else if (rv == 3) rq = ok_rk(2);
            else if (rv == 4) rq = ok_rk(2);
            if (rq >= 0) return verify_oo2(Move(rcur, rq));
            if (rv == 4) {
                int adj7 = (j == 0) ? 49 : 54;
                if (!(occ_p & bit(adj7))) return verify_oo2(Move(rcur, adj7));
            }
        }
        if ((d_push == 38 || d_push == 46) && !(occ_p & bit(54))) {
            return verify_oo2(Move(F8, G7));
        }
    }
    ac.oo_fail_returned++;
    return 0;
}

// Instrumented check_d2_push_A_neq_T with FULL clean_chess.hpp replay verification!
static bool check_d2_push_A_neq_T_audited(
    char kind, int tu, int tl, int mode, int X, int Y, int d_push,
    int r, B u_bb, B l_bb, B occ_all_30, int S2, int d2,
    const Position& target_after_m, AuditCounters& ac)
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
    bool d_split = (abs(d_push - S_push) == 16) && (S_push % 8 == 0 || S_push % 8 == 7 || (S_push % 8 == 5 && (T ? tl : tu)));
    int d_orig = d_split ? (S_push + d_push) / 2 : S_push;

    if (S2 == Y) {
        assert(d2 == Y + (A ? 8 : -8));
        int x_mid = X + (A ? 8 : -8);
        if (mode == 0 || mode == 1) {
            if (!(occ_all_30 & bit(x_mid))) {
                int r31w = r + (X == 53 ? 625 : X == 13 ? 1250 : 0);
                B u31w = A ? (u_bb | bit(d2)) : u_bb;
                B l31w = A ? l_bb : (l_bb | bit(d2));
                if (check_s5_paired(kind, tu, tl, d_push, r31w, u31w, l31w)) {
                    ac.wide_s5_checked++;
                    Position s5p = make_s5_pos(kind, tu, tl, d_push, r31w, u31w, l31w);
                    if (!s5p.is_valid() || s5p.in_check() || !replay_clean(s5p, {Move(x_mid, d2)}, target_after_m)) {
                        ac.wide_s5_failed_clean++;
                        ac.add_sample("WIDE_S5_FAIL " + string(1,kind)+to_string(tu)+to_string(tl) + " dp=" + to_string(d_push));
                    }
                    return true;
                }
            }
            // Fallback: wide qxp_castling
            int r0_w = r;
            if (d_split) {
                if (S_push == 53) r0_w += 625;
                else if (S_push == 13) r0_w += 1250;
            }
            B occ1 = (occ_all_30 ^ bit(Y)) | bit(d2);
            B d_path = bit(d_push) | ((!d_split && abs(d_push - S_push) == 16) ? bit((S_push + d_push) / 2) : 0ULL);
            int lk = (kind == 'Q') ? (4 - kd1) : 4;
            bool allow_kd1 = (kind == 'Q' && tl == 0);
            auto is_wide_paired = [&](int rw, B uw, B lw) -> bool {
                if ((uw | lw) & d_path) return false;
                int lk2 = (kind == 'Q') ? (4 - rw / 2500) : 4;
                if ((uw & jump_sq[lk2]) || (lw & jump_sq[60])) return false;
                auto it = QXP_SINKS.find({kind, tu, tl, d2, X});
                if (it != QXP_SINKS.end() && it->second.count({rw, uw, lw})) return false;
                return true;
            };
            auto verify_wide_fb = [&](int rw, B uw, B lw, Move m_A) {
                ac.wide_fallback_checked++;
                bool ok = QXP_ACTIVE_P31.count({kind, tu, tl, d2, X}) > 0;
                // Build B0_wide from target_after_m by undoing m_A and undoing D!
                Position b0 = target_after_m;
                b0.ep_square = NO_SQ;
                b0.remove_piece(d_push); b0.put_piece(d_orig, T ? WHITE : BLACK, PAWN);
                // Undo m_A (to -> from)
                PieceType mpt = b0.piece_type_at(m_A.to);
                Color mcol = b0.color_at(m_A.to);
                b0.remove_piece(m_A.to); b0.put_piece(m_A.from, mcol, mpt);
                b0.turn = T ? WHITE : BLACK;
                if (!ok || !b0.is_valid() || b0.in_check() || !replay_clean(b0, {Move(d_orig, d_push), m_A}, target_after_m)) {
                    ac.wide_fallback_failed_clean++;
                    ac.add_sample("WIDE_FB_FAIL " + string(1,kind)+to_string(tu)+to_string(tl) + " d2=" + to_string(d2) + " X=" + to_string(X));
                }
            };
            B a_kns = A ? l_bb : u_bb;
            B a_safe = ~jump_sq[A ? 60 : lk];
            B occ_non_d = (occ1 ^ bit(d_push)) | bit(d_orig);
            B tk = a_kns;
            while (tk) {
                int ksq = pop(tk);
                B prevs = jump_sq[ksq] & ~occ1 & ~occ_non_d & a_safe;
                while (prevs) {
                    int psq = pop(prevs);
                    B uw = A ? u_bb : ((u_bb ^ bit(ksq)) | bit(psq));
                    B lw = A ? ((l_bb ^ bit(ksq)) | bit(psq)) : l_bb;
                    if (is_wide_paired(r0_w, uw, lw)) { verify_wide_fb(r0_w, uw, lw, Move(psq, ksq)); return true; }
                }
            }
            for (int j = 2 * A; j < 2 * A + 2; j++) {
                if (mode == 1 && j == x_wing) continue;
                if ((A == 0 && tu == j + 1) || (A == 1 && tl == (j - 2) + 1)) continue;
                int v = dig(r0_w % 625, j), k = MULT[j];
                auto try_rk = [&](int nv) -> bool {
                    int sq = rook_sq(j, nv);
                    if ((occ1 | occ_non_d) & bit(sq)) return false;
                    if (is_wide_paired(r0_w + (nv - v) * k, u_bb, l_bb)) {
                        verify_wide_fb(r0_w + (nv - v) * k, u_bb, l_bb, Move(sq, rook_sq(j, v)));
                        return true;
                    }
                    return false;
                };
                if (v == 0 && try_rk(1)) return true;
                if (v == 1 && try_rk(0)) return true;
                if (v == 2 && (try_rk(3) || try_rk(4))) return true;
                if (v == 3 && try_rk(2)) return true;
                if (v == 4 && try_rk(2)) return true;
            }
            if (A == 1 && allow_kd1) {
                int kdest = 4 - (1 - kd1);
                if (!((occ1 | occ_non_d) & bit(kdest))) {
                    int nr = kd1 ? (r0_w - 2500) : (r0_w + 2500);
                    if (is_wide_paired(nr, u_bb, l_bb)) { verify_wide_fb(nr, u_bb, l_bb, Move(kdest, 4 - kd1)); return true; }
                }
            }
        } else if (mode == 2) {
            int s5_c = (X == 10) ? 18 : 22;
            if (occ_all_30 & bit(s5_c)) return false;
            if (occ_kn & bit(X)) return false;
            int r31c = r;
            if (d_split) {
                if (S_push == 53) r31c += 625;
                else if (S_push == 13) r31c += 1250;
            }
            B u31c = u_bb | bit(d2), l31c = l_bb;
            if (!(occ_all_30 & bit(s5_c)) && !(occ_kn & bit(X)) && check_s5_paired(kind, tu, tl, s5_c, r31c, u31c, l31c)) {
                ac.wide_s5_checked++;
                Position s5p = make_s5_pos(kind, tu, tl, s5_c, r31c, u31c, l31c);
                if (!s5p.is_valid() || s5p.in_check() || !replay_clean(s5p, {Move(d_orig, d_push), Move(s5_c, d2)}, target_after_m)) {
                    ac.wide_s5_failed_clean++;
                    ac.add_sample("MODE2_S5_FAIL " + string(1,kind)+to_string(tu)+to_string(tl));
                }
                return true;
            }
            B occ1 = (occ_all_30 ^ bit(Y)) | bit(d2);
            B d_path = bit(d_push) | ((!d_split && abs(d_push - S_push) == 16) ? bit((S_push + d_push) / 2) : 0ULL);
            B occ_non_d = (occ1 ^ bit(d_push)) | bit(d_orig);
            B l_safe = ~jump_sq[60];
            B tk = l_bb;
            while (tk) {
                int ksq = pop(tk);
                B prevs = jump_sq[ksq] & ~occ1 & ~occ_non_d & l_safe & ~bit(Y) & ~d_path;
                if (prevs) {
                    int psq = pop(prevs);
                    ac.mode2_fallback_checked++;
                    Position b0 = target_after_m; b0.ep_square = NO_SQ;
                    b0.remove_piece(d_push); b0.put_piece(d_orig, BLACK, PAWN);
                    b0.remove_piece(ksq); b0.put_piece(psq, WHITE, KNIGHT);
                    b0.turn = BLACK;
                    if (!b0.is_valid() || b0.in_check() || !replay_clean(b0, {Move(d_orig, d_push), Move(psq, ksq)}, target_after_m)) {
                        ac.mode2_fallback_failed_clean++;
                        ac.add_sample("MODE2_FB_FAIL");
                    }
                    return true;
                }
            }
            if (kind == 'Q' && tl == 2) {
                int v = dig(r31c % 625, 2);
                auto try_rk = [&](int nv) -> bool {
                    int sq = rook_sq(2, nv);
                    if (sq != 0 && !((occ1 | occ_non_d | d_path) & bit(sq))) {
                        ac.mode2_fallback_checked++;
                        Position b0 = target_after_m; b0.ep_square = NO_SQ;
                        b0.remove_piece(d_push); b0.put_piece(d_orig, BLACK, PAWN);
                        b0.remove_piece(rook_sq(2, v)); b0.put_piece(sq, WHITE, ROOK);
                        b0.turn = BLACK;
                        if (!b0.is_valid() || b0.in_check() || !replay_clean(b0, {Move(d_orig, d_push), Move(sq, rook_sq(2, v))}, target_after_m)) {
                            ac.mode2_fallback_failed_clean++;
                            ac.add_sample("MODE2_RK_FB_FAIL");
                        }
                        return true;
                    }
                    return false;
                };
                if ((v == 3 && try_rk(2)) || (v == 4 && try_rk(2))) return true;
            }
        }
        return false;
    }

    // Case 2: Standard D2 push
    if (occ_kn & bit(X)) return false;
    int s5_d2 = d2;
    assert(!is_opening_step(tu, tl, s5_d2));
    int r31 = r;
    if (x_wing >= 0) r31 -= 2 * MULT[x_wing];
    if (d_split) {
        if (S_push == 53) r31 += 625;
        else if (S_push == 13) r31 += 1250;
    }
    if (s2_wing >= 0 && dv[s2_wing] < 2) r31 += 2 * MULT[s2_wing];
    if (S2 == 53 && fu) r31 -= 625;
    if (S2 == 13 && fl) r31 -= 1250;
    B u31 = A ? (u_bb | bit(Y)) : u_bb;
    B l31 = A ? l_bb : (l_bb | bit(Y));
    if (check_s5_paired(kind, tu, tl, s5_d2, r31, u31, l31)) {
        ac.d2_s5_checked++;
        Position s5p = make_s5_pos(kind, tu, tl, s5_d2, r31, u31, l31);
        if (!s5p.is_valid() || s5p.in_check() || !replay_clean(s5p, {Move(d_orig, d_push), Move(X, Y)}, target_after_m)) {
            ac.d2_s5_failed_clean++;
            ac.add_sample("D2_S5_FAIL " + string(1,kind)+to_string(tu)+to_string(tl) + " s5_d2=" + to_string(s5_d2));
        }
        return true;
    }
    return false;
}

struct Cfg3K {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    B adj[37], ok[2], block[2][10];
    int kd1_partner;
    B fixed_all, pawns, wpawns, bpawns, rooks;
    B board(int u) const { return bit(slot[pa37[u]]) | bit(slot[pb37[u]]); }
};

static AuditCounters audit_3k(const Job& jb) {
    AuditCounters ac;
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
        B pawns = wp | bp, rooks = 0;
        for (int j = 0; j < 4; j++) rooks |= bit(rook_sq(j, dv[j]));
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

    int target_turn = 1 - T;
    uint8_t req = req_cr(jb.tu, jb.tl);
    for (int m = 0; m < M; m++) {
        const Cfg3K& o = w[m]; int r = raw[m];
        B req_sl = 0; { B tmp = req_sq; while (tmp) { int sq = pop(tmp); if (o.sq2slot[sq] >= 0) req_sl |= bit(o.sq2slot[sq]); } }
        int r0 = r % 625, kd1 = r / 2500;
        for (int u = 0; u < K37; u++) {
            B pm = pairmask37[u]; if ((pm & req_sl) || (pm & ~o.ok[A])) continue;
            for (int v = 0; v < 37; v++) {
                if ((pm & bit(v)) || (req_sl & bit(v)) || !(o.ok[1 - A] & bit(v))) continue;
                if (has(pos(m, target_turn, u, v))) continue;
                ac.raw_miss++;

                B occ = pm | bit(v);
                B u_bb = A ? bit(o.slot[v]) : o.board(u);
                B l_bb = A ? o.board(u) : bit(o.slot[v]);
                B occ_all = o.fixed_all | o.pawns | o.rooks | u_bb | l_bb;
                Position cur_pos = make_pos(is_q, jb.tu, jb.tl, kd1, o.wpawns, o.bpawns, o.rooks, r0, u_bb, l_bb, target_turn);
                assert(!cur_pos.in_check());

                // Track every legal move enumerated by close_locked_residuals.cpp!
                vector<Move> enum_moves;
                bool all_ok = true;
                string fail_why;

                // Exact try_routes_3_5_3k WITH clean_chess replay of the EXACT witness it accepts!
                auto try_routes_3_5_3k = [&](B ban_move_sq, int move_from_sq, Move actual_mv) -> bool {
                    Position target_after = cur_pos.make_move_unchecked(actual_mv);
                    B own_kns = target_turn ? l_bb : u_bb;
                    B opp_kns = target_turn ? u_bb : l_bb;
                    int own_opp_k = target_turn ? 60 : (is_q ? (4 - kd1) : 4);
                    int opp_opp_k = target_turn ? (is_q ? (4 - kd1) : 4) : 60;
                    B own_safe = ~jump_sq[own_opp_k], opp_safe = ~jump_sq[opp_opp_k];
                    auto is_seen_bb = [&](B u_new, B l_new) -> bool {
                        B p_bb = A ? l_new : u_new, s_bb = A ? u_new : l_new;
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
                            B zs5 = jump_sq[wsq] & ~occ_all & ~ban_move_sq & own_safe;
                            while (zs5) {
                                int zsq = pop(zs5);
                                B un = target_turn ? u_bb : ((u_bb ^ bit(x)) | bit(zsq));
                                B ln = target_turn ? ((l_bb ^ bit(x)) | bit(zsq)) : l_bb;
                                if (!is_seen_bb(un, ln)) continue;
                                B occ_a = (occ_all ^ bit(x)) | bit(zsq) | ban_move_sq;
                                Position seed_p = make_pos(is_q, jb.tu, jb.tl, kd1, o.wpawns, o.bpawns, o.rooks, r0, un, ln, target_turn);
                                B tk = opp_kns;
                                while (tk) {
                                    int ksq = pop(tk);
                                    B dks = jump_sq[ksq] & ~occ_a & ~bit(wsq) & opp_safe;
                                    if (dks) {
                                        int kd = pop(dks);
                                        ac.routes_checked++;
                                        if (!replay_clean(seed_p, {actual_mv, Move(ksq, kd), Move(zsq, wsq), Move(kd, ksq), Move(wsq, x)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.add_sample("R5_KN_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                                for (int j = 2 * T; j < 2 * T + 2; j++) {
                                    if ((T == 0 && jb.tu == j + 1) || (T == 1 && jb.tl == (j - 2) + 1)) continue;
                                    int rv = dig(r0, j);
                                    int rcur = rook_sq(j, rv);
                                    auto ok_rk = [&](int nv) -> int {
                                        int rq = rook_sq(j, nv);
                                        return !((occ_a | bit(wsq)) & bit(rq)) ? rq : -1;
                                    };
                                    int rq = -1;
                                    if (rv == 0) rq = ok_rk(1);
                                    else if (rv == 1) rq = ok_rk(0);
                                    else if (rv == 2) { rq = ok_rk(3); if (rq < 0) rq = ok_rk(4); }
                                    else if (rv == 3) rq = ok_rk(2);
                                    else if (rv == 4) rq = ok_rk(2);
                                    if (rq >= 0) {
                                        ac.routes_checked++;
                                        if (!replay_clean(seed_p, {actual_mv, Move(rcur, rq), Move(zsq, wsq), Move(rq, rcur), Move(wsq, x)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.add_sample("R5_RK_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                                if (T == 1 && allow_kd1) {
                                    int kcur = 4 - kd1, kdest = 4 - (1 - kd1);
                                    bool is_kn_mv = (cur_pos.piece_type_at(actual_mv.from) == KNIGHT);
                                    B un_after = (target_turn == 0 && is_kn_mv) ? ((un ^ bit(actual_mv.from)) | bit(actual_mv.to)) : un;
                                    if (!((occ_a | bit(wsq)) & bit(kdest)) && !(un_after & jump_sq[kdest])) {
                                        ac.routes_checked++;
                                        ac.routes_kd1_used++;
                                        if (!replay_clean(seed_p, {actual_mv, Move(kcur, kdest), Move(zsq, wsq), Move(kdest, kcur), Move(wsq, x)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.routes_kd1_failed++;
                                            ac.add_sample("R5_KD1_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                            }
                            B tk = opp_kns;
                            while (tk) {
                                int ksq = pop(tk);
                                B zs3 = jump_sq[ksq] & ~occ_all & ~ban_move_sq & ~bit(wsq) & opp_safe;
                                while (zs3) {
                                    int zsq = pop(zs3);
                                    B un = target_turn ? ((u_bb ^ bit(ksq)) | bit(zsq)) : ((u_bb ^ bit(x)) | bit(wsq));
                                    B ln = target_turn ? ((l_bb ^ bit(x)) | bit(wsq)) : ((l_bb ^ bit(ksq)) | bit(zsq));
                                    if (is_seen_bb(un, ln)) {
                                        ac.routes_checked++;
                                        Position seed_p = make_pos(is_q, jb.tu, jb.tl, kd1, o.wpawns, o.bpawns, o.rooks, r0, un, ln, target_turn);
                                        if (!replay_clean(seed_p, {actual_mv, Move(zsq, ksq), Move(wsq, x)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.add_sample("R3_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                    return false;
                };

                // 1) Knights
                auto check_kn_moves = [&](int sl, bool is_pair_member) {
                    int sq = o.slot[sl];
                    B dests = jump_sq[sq] & ~occ_all;
                    while (dests) {
                        int dsq = pop(dests);
                        Move mv(sq, dsq);
                        enum_moves.push_back(mv);
                        int dsl = o.sq2slot[dsq];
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
                                int n1 = o2.sq2slot[o.slot[pa37[nu]]], n2 = o2.sq2slot[o.slot[pb37[nu]]], nvv = o2.sq2slot[o.slot[nv]];
                                if (n1 < 0 || n2 < 0 || nvv < 0) return false;
                                return has(pos(mm, target_turn, pid37[n1][n2], nvv));
                            };
                            if (check_kn_check_reply(is_q, jb.tu, jb.tl, T, opp_k, dsq, own_p, opp_p, own_kn, opp_kn, occ_n, allow_kd1, chk_kd1, fail_why)) {
                                // Independent clean_chess audit of accepted check closure!
                                ac.chk_checked++;
                                Position p = cur_pos.make_move_unchecked(mv);
                                if (!p.in_check() || p.is_checkmate()) {
                                    ac.chk_failed_clean++;
                                    ac.add_sample("CHK_BAD_MATE " + mv.to_uci() + " " + cur_pos.fen());
                                } else {
                                    for (Move esc : p.legal_moves()) {
                                        if (p.is_capture(esc)) continue;
                                        Position p2 = p.make_move_unchecked(esc);
                                        if ((p2.castling & req) != req) continue;
                                        bool ok_esc = (p.piece_type_at(esc.from) == KING && allow_kd1 && (esc.to == 3 || esc.to == 4) && chk_kd1(esc.to));
                                        if (!ok_esc) {
                                            ac.chk_failed_clean++;
                                            ac.add_sample("CHK_MISSED_ESC " + mv.to_uci() + "+" + esc.to_uci() + " " + cur_pos.fen());
                                        }
                                    }
                                }
                            } else if (fail_why != "SMOTHERED_MATE") {
                                all_ok = false;
                            }
                            continue;
                        }
                        int nu = is_pair_member ? pid37[sl ^ pa37[u] ^ pb37[u]][dsl] : u;
                        int nv = is_pair_member ? v : dsl;
                        if (!has(pos(m, T, nu, nv)) && !try_routes_3_5_3k(bit(sq) | bit(dsq), sq, mv)) {
                            all_ok = false;
                        }
                    }
                };
                if (target_turn == A) { check_kn_moves(pa37[u], true); check_kn_moves(pb37[u], true); }
                else { check_kn_moves(v, false); }

                // 2) o.next[target_turn] (unreserved rook moves + opening steps)
                for (int j = 0; j < o.n[target_turn]; j++) if (!(occ & o.block[target_turn][j])) {
                    int mm = o.next[target_turn][j];
                    const Cfg3K& o2 = w[mm];
                    // Identify exact Move(from, to) by comparing cur_pos and target!
                    int dr_diff = raw[mm] - r;
                    int fsq = -1, tsq = -1;
                    if (dr_diff == 625) { fsq = 53; tsq = 45; }
                    else if (dr_diff == 1250) { fsq = 13; tsq = 21; }
                    else {
                        for (int wj = 0; wj < 4; wj++) {
                            int v1 = dig(r0, wj), v2 = dig(raw[mm] % 625, wj);
                            if (v1 != v2) {
                                if (v1 < 2 && v2 == v1 + 2) { fsq = HOME[wj] ^ 8; tsq = HOME[wj] ^ 16; }
                                else { fsq = rook_sq(wj, v1); tsq = rook_sq(wj, v2); }
                            }
                        }
                    }
                    enum_moves.push_back(Move(fsq, tsq));
                    int nu = pid37[o2.sq2slot[o.slot[pa37[u]]]][o2.sq2slot[o.slot[pb37[u]]]];
                    int nv = o2.sq2slot[o.slot[v]];
                    if (!has(pos(mm, T, nu, nv))) all_ok = false;
                }

                // 3) Ke1 <-> Kd1
                if (target_turn == 1 && o.kd1_partner >= 0) {
                    int kcur = 4 - kd1, kdest = 4 - (1 - kd1);
                    if (!(occ_all & bit(kdest)) && !(u_bb & jump_sq[kdest])) {
                        enum_moves.push_back(Move(kcur, kdest));
                        int mm = o.kd1_partner; const Cfg3K& o2 = w[mm];
                        int nu = pid37[o2.sq2slot[o.slot[pa37[u]]]][o2.sq2slot[o.slot[pb37[u]]]];
                        int nv = o2.sq2slot[o.slot[v]];
                        if (!has(pos(mm, T, nu, nv))) all_ok = false;
                    }
                }

                // 4) Non-opening pawn pushes
                int base_r = target_turn ? 8 : 48, dr = target_turn ? 8 : -8;
                for (int f = 0; f < 8; f++) {
                    int home_sq = base_r + f;
                    if (A == target_turn && home_sq == X) {
                        int d2 = Y + dr;
                        if (!(occ_all & bit(d2))) {
                            Move mv(Y, d2); enum_moves.push_back(mv);
                            Position target_after = cur_pos.make_move_unchecked(mv);
                            if (!(A != T && check_d2_push_A_neq_T_audited(jb.kind, jb.tu, jb.tl, 0, X, Y, d_push, r, u_bb, l_bb, occ_all, Y, d2, target_after, ac)) &&
                                !try_routes_3_5_3k(bit(Y) | bit(d2), Y, mv)) {
                                all_ok = false;
                            }
                        }
                        continue;
                    }
                    int cur_sq = (o.pawns & bit(home_sq)) ? home_sq : (home_sq + dr);
                    int p1 = cur_sq + dr;
                    if (!(occ_all & bit(p1))) {
                        bool is_open = (cur_sq == home_sq) && is_opening_step(jb.tu, jb.tl, p1);
                        if (!is_open) {
                            Move mv(cur_sq, p1); enum_moves.push_back(mv);
                            Position target_after = cur_pos.make_move_unchecked(mv);
                            if (!(A != T && check_d2_push_A_neq_T_audited(jb.kind, jb.tu, jb.tl, 0, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p1, target_after, ac)) &&
                                !try_routes_3_5_3k(bit(cur_sq) | bit(p1), cur_sq, mv)) {
                                all_ok = false;
                            }
                        }
                        if (cur_sq == home_sq) {
                            int p2 = home_sq + 2 * dr;
                            if (!(occ_all & bit(p2))) {
                                Move mv(home_sq, p2); enum_moves.push_back(mv);
                                Position target_after = cur_pos.make_move_unchecked(mv);
                                if (!(A != T && check_d2_push_A_neq_T_audited(jb.kind, jb.tu, jb.tl, 0, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p2, target_after, ac)) &&
                                    !try_routes_3_5_3k(bit(home_sq) | bit(p1) | bit(p2), home_sq, mv)) {
                                    all_ok = false;
                                }
                            }
                        }
                    }
                }

                // 5) Legal kingside castle O-O (`e1g1`) on B02/B12/B22 (`T == 0`, White to move)!
                if (!is_q && jb.tl == 2 && target_turn == 1 &&
                    !(occ_all & (bit(5) | bit(6))) && !(u_bb & (jump_sq[4] | jump_sq[5] | jump_sq[6]))) {
                    enum_moves.push_back(Move(E1, G1));
                    int oo_res = check_oo_b2_audited(jb, r, u_bb, l_bb, occ_all, x_wing, cur_pos, ac);
                    if (oo_res == 0) all_ok = false;
                }

                // NOW COMPARE AGAINST clean_chess::Position::legal_moves() — ZERO SKIPPED CASTLING!
                for (Move lm : cur_pos.legal_moves()) {
                    if (cur_pos.is_capture(lm)) continue;
                    if (cur_pos.is_castling(lm)) {
                        bool found = false;
                        for (Move em : enum_moves) if (em == lm) { found = true; break; }
                        if (!found) {
                            ac.legal_oo_skipped++;
                            ac.add_sample("SKIPPED_OO_3K " + lm.to_uci() + " " + cur_pos.fen());
                        }
                        continue;
                    }
                    Position np = cur_pos.make_move_unchecked(lm);
                    if ((np.castling & req) != req) continue;
                    bool found = false;
                    for (Move em : enum_moves) if (em == lm) { found = true; break; }
                    if (!found) {
                        ac.other_omitted_quiet++;
                        ac.add_sample("OMITTED_3K " + lm.to_uci() + " " + cur_pos.fen());
                    }
                }

                if (all_ok) ac.closed_d1++; else ac.still_open++;
            }
        }
    }
    return ac;
}

struct Cfg2K {
    B room = 0, ok[2] = {0, 0}, fixed_all = 0, pawns = 0, wpawns = 0, bpawns = 0, rooks = 0;
    int n[2] = {0, 0}, next[2][10], block_sq[2][10], mask = 0, kd1_partner = -1;
};

static AuditCounters audit_2k(const Job& jb) {
    AuditCounters ac;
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
        B pawns = wp | bp, rooks = 0;
        for (int j = 0; j < 4; j++) rooks |= bit(rook_sq(j, dv[j]));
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
    uint8_t req = req_cr(jb.tu, jb.tl);
    for (int m = 0; m < M; m++) {
        const Cfg2K& o = w[m]; int r = raw[m]; int r0 = r % 625, kd1 = r / 2500;
        B xset = o.ok[first] & ~req_sq;
        while (xset) {
            int x = pop(xset); B yset = o.ok[second] & ~(req_sq | bit(x));
            while (yset) {
                int y = pop(yset);
                if (first == second && x > y) continue;
                if (has2k(m, target_turn, x, y)) continue;
                ac.raw_miss++;

                B occ = bit(x) | bit(y);
                B u_bb = 0, l_bb = 0;
                (z ? l_bb : u_bb) |= bit(C); (first ? l_bb : u_bb) |= bit(x); (second ? l_bb : u_bb) |= bit(y);
                B occ_all = o.fixed_all | o.pawns | o.rooks | occ;
                Position cur_pos = make_pos(is_q, jb.tu, jb.tl, kd1, o.wpawns, o.bpawns, o.rooks, r0, u_bb, l_bb, target_turn);
                assert(!cur_pos.in_check());

                vector<Move> enum_moves;
                bool all_ok = true;
                string fail_why;

                auto try_routes_3_5_2k = [&](B ban_move_sq, int move_from_sq, Move actual_mv) -> bool {
                    Position target_after = cur_pos.make_move_unchecked(actual_mv);
                    int own_opp_k = target_turn ? 60 : (is_q ? (4 - kd1) : 4);
                    int opp_opp_k = target_turn ? (is_q ? (4 - kd1) : 4) : 60;
                    B own_safe = ~jump_sq[own_opp_k], opp_safe = ~jump_sq[opp_opp_k];
                    vector<pair<int, int>> own_mov, opp_mov;
                    if (first == target_turn && x != move_from_sq) own_mov.push_back({x, 1});
                    if (second == target_turn && y != move_from_sq) own_mov.push_back({y, 0});
                    if (first == T) opp_mov.push_back({x, 1});
                    if (second == T) opp_mov.push_back({y, 0});

                    for (auto [kx, is_x] : own_mov) {
                        B ws = jump_sq[kx] & ~occ_all & ~ban_move_sq & own_safe;
                        while (ws) {
                            int wsq = pop(ws);
                            B zs5 = jump_sq[wsq] & ~occ_all & ~ban_move_sq & own_safe;
                            while (zs5) {
                                int zsq = pop(zs5);
                                int nx = is_x ? zsq : x, ny = is_x ? y : zsq;
                                if (!has2k(m, target_turn, nx, ny)) continue;
                                B un = 0, ln = 0;
                                (z ? ln : un) |= bit(C); (first ? ln : un) |= bit(nx); (second ? ln : un) |= bit(ny);
                                Position seed_p = make_pos(is_q, jb.tu, jb.tl, kd1, o.wpawns, o.bpawns, o.rooks, r0, un, ln, target_turn);
                                B occ_a = (occ_all ^ bit(kx)) | bit(zsq) | ban_move_sq;
                                for (auto [ko, _] : opp_mov) {
                                    B dks = jump_sq[ko] & ~occ_a & ~bit(wsq) & opp_safe;
                                    if (dks) {
                                        int kd = pop(dks);
                                        ac.routes_checked++;
                                        if (!replay_clean(seed_p, {actual_mv, Move(ko, kd), Move(zsq, wsq), Move(kd, ko), Move(wsq, kx)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.add_sample("R5_2K_KN_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                                for (int j = 2 * T; j < 2 * T + 2; j++) {
                                    if (jb.mode == 1 && j == x_wing) continue;
                                    if ((T == 0 && jb.tu == j + 1) || (T == 1 && jb.tl == (j - 2) + 1)) continue;
                                    int rv = dig(r0, j); int rcur = rook_sq(j, rv);
                                    auto ok_rk = [&](int nv) -> int {
                                        int rq = rook_sq(j, nv);
                                        return (rq != C && !((occ_a | bit(wsq)) & bit(rq))) ? rq : -1;
                                    };
                                    int rq = -1;
                                    if (rv == 0) rq = ok_rk(1);
                                    else if (rv == 1) rq = ok_rk(0);
                                    else if (rv == 2) { rq = ok_rk(3); if (rq < 0) rq = ok_rk(4); }
                                    else if (rv == 3) rq = ok_rk(2);
                                    else if (rv == 4) rq = ok_rk(2);
                                    if (rq >= 0) {
                                        ac.routes_checked++;
                                        if (!replay_clean(seed_p, {actual_mv, Move(rcur, rq), Move(zsq, wsq), Move(rq, rcur), Move(wsq, kx)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.add_sample("R5_2K_RK_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                                if (T == 1 && allow_kd1) {
                                    int kcur = 4 - kd1, kdest = 4 - (1 - kd1);
                                    B u_a = target_turn ? u_bb : ((u_bb ^ bit(kx)) | bit(zsq));
                                    bool is_kn_mv = (cur_pos.piece_type_at(actual_mv.from) == KNIGHT);
                                    B u_after = (target_turn == 0 && is_kn_mv) ? ((u_a ^ bit(actual_mv.from)) | bit(actual_mv.to)) : u_a;
                                    if (!((occ_a | bit(wsq)) & bit(kdest)) && !(u_after & jump_sq[kdest])) {
                                        ac.routes_checked++;
                                        ac.routes_kd1_used++;
                                        if (!replay_clean(seed_p, {actual_mv, Move(kcur, kdest), Move(zsq, wsq), Move(kdest, kcur), Move(wsq, kx)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.routes_kd1_failed++;
                                            ac.add_sample("R5_2K_KD1_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                            }
                            for (auto [ko, o_is_x] : opp_mov) {
                                B zs3 = jump_sq[ko] & ~occ_all & ~ban_move_sq & ~bit(wsq) & opp_safe;
                                while (zs3) {
                                    int zsq = pop(zs3);
                                    int nx = is_x ? wsq : (o_is_x ? zsq : x);
                                    int ny = (!is_x) ? wsq : ((!o_is_x) ? zsq : y);
                                    if (has2k(m, target_turn, nx, ny)) {
                                        ac.routes_checked++;
                                        B un = 0, ln = 0;
                                        (z ? ln : un) |= bit(C); (first ? ln : un) |= bit(nx); (second ? ln : un) |= bit(ny);
                                        Position seed_p = make_pos(is_q, jb.tu, jb.tl, kd1, o.wpawns, o.bpawns, o.rooks, r0, un, ln, target_turn);
                                        if (!replay_clean(seed_p, {actual_mv, Move(zsq, ko), Move(wsq, kx)}, target_after)) {
                                            ac.routes_failed_replay++;
                                            ac.add_sample("R3_2K_FAIL " + actual_mv.to_uci() + " " + cur_pos.fen());
                                        }
                                        return true;
                                    }
                                }
                            }
                        }
                    }
                    return false;
                };

                // C escape
                if (z == target_turn) {
                    B cdest = jump_sq[C] & ~occ_all;
                    while (cdest) {
                        int dsq = pop(cdest);
                        Move mv(C, dsq); enum_moves.push_back(mv);
                        B u_esc = z ? u_bb : ((u_bb ^ bit(C)) | bit(dsq));
                        B l_esc = z ? ((l_bb ^ bit(C)) | bit(dsq)) : l_bb;
                        int r31 = (jb.mode == 1) ? (r - 2 * MULT[x_wing]) : r;
                        B u31 = A ? (u_esc | bit(Y)) : u_esc;
                        B l31 = A ? l_esc : (l_esc | bit(Y));
                        if (A != T && !((u31 | l31) & bit(X)) && check_s5_paired(jb.kind, jb.tu, jb.tl, d_push, r31, u31, l31)) {
                            ac.c_esc_checked++;
                            Position s5p = make_s5_pos(jb.kind, jb.tu, jb.tl, d_push, r31, u31, l31);
                            Position target_after = cur_pos.make_move_unchecked(mv);
                            if (!s5p.is_valid() || s5p.in_check() || !replay_clean(s5p, {Move(X, Y)}, target_after)) {
                                ac.c_esc_failed_clean++;
                                ac.add_sample("C_ESC_FAIL " + mv.to_uci() + " " + cur_pos.fen());
                            }
                        } else {
                            all_ok = false;
                        }
                    }
                }

                // 1) Moving knights
                auto check_kn = [&](int sq, bool is_x) {
                    B dests = jump_sq[sq] & ~occ_all;
                    int opp_k = (target_turn == 0) ? (is_q ? (4 - kd1) : 4) : 60;
                    while (dests) {
                        int dsq = pop(dests);
                        Move mv(sq, dsq); enum_moves.push_back(mv);
                        if (jump_sq[opp_k] & bit(dsq)) {
                            B own_p = target_turn ? o.wpawns : o.bpawns, opp_p = target_turn ? o.bpawns : o.wpawns;
                            B own_kn = ((target_turn ? l_bb : u_bb) ^ bit(sq)) | bit(dsq);
                            B opp_kn = target_turn ? u_bb : l_bb;
                            B occ_n = (occ_all ^ bit(sq)) | bit(dsq);
                            int nx = is_x ? dsq : x, ny = is_x ? y : dsq;
                            auto chk_kd1 = [&](int k2) { int mm = o.kd1_partner; return mm >= 0 && has2k(mm, target_turn, nx, ny); };
                            if (check_kn_check_reply(is_q, jb.tu, jb.tl, T, opp_k, dsq, own_p, opp_p, own_kn, opp_kn, occ_n, allow_kd1, chk_kd1, fail_why)) {
                                ac.chk_checked++;
                                Position p = cur_pos.make_move_unchecked(mv);
                                if (!p.in_check() || p.is_checkmate()) {
                                    ac.chk_failed_clean++;
                                    ac.add_sample("CHK2K_BAD_MATE " + mv.to_uci() + " " + cur_pos.fen());
                                } else {
                                    for (Move esc : p.legal_moves()) {
                                        if (p.is_capture(esc)) continue;
                                        Position p2 = p.make_move_unchecked(esc);
                                        if ((p2.castling & req) != req) continue;
                                        bool ok_esc = (p.piece_type_at(esc.from) == KING && allow_kd1 && (esc.to == 3 || esc.to == 4) && chk_kd1(esc.to));
                                        if (!ok_esc) {
                                            ac.chk_failed_clean++;
                                            ac.add_sample("CHK2K_MISSED_ESC " + mv.to_uci() + "+" + esc.to_uci() + " " + cur_pos.fen());
                                        }
                                    }
                                }
                            } else if (fail_why != "SMOTHERED_MATE") {
                                all_ok = false;
                            }
                            continue;
                        }
                        int nx = is_x ? dsq : x, ny = is_x ? y : dsq;
                        if (!has2k(m, T, nx, ny) && !try_routes_3_5_2k(bit(sq) | bit(dsq), sq, mv)) all_ok = false;
                    }
                };
                if (first == target_turn) check_kn(x, true);
                if (second == target_turn) check_kn(y, false);

                // 2) Rook / opening edges
                for (int j = 0; j < o.n[target_turn]; j++) if (!(occ & bit(o.block_sq[target_turn][j]))) {
                    int mm = o.next[target_turn][j];
                    int dr_diff = raw[mm] - r;
                    int fsq = -1, tsq = -1;
                    if (dr_diff == 625) { fsq = 53; tsq = 45; }
                    else if (dr_diff == 1250) { fsq = 13; tsq = 21; }
                    else {
                        for (int wj = 0; wj < 4; wj++) {
                            int v1 = dig(r0, wj), v2 = dig(raw[mm] % 625, wj);
                            if (v1 != v2) {
                                if (v1 < 2 && v2 == v1 + 2) { fsq = HOME[wj] ^ 8; tsq = HOME[wj] ^ 16; }
                                else { fsq = rook_sq(wj, v1); tsq = rook_sq(wj, v2); }
                            }
                        }
                    }
                    enum_moves.push_back(Move(fsq, tsq));
                    if (!has2k(mm, T, x, y)) all_ok = false;
                }

                // 3) Ke1 <-> Kd1
                if (target_turn == 1 && o.kd1_partner >= 0) {
                    int kcur = 4 - kd1, kdest = 4 - (1 - kd1);
                    if (!(occ_all & bit(kdest)) && !(u_bb & jump_sq[kdest])) {
                        enum_moves.push_back(Move(kcur, kdest));
                        if (!has2k(o.kd1_partner, T, x, y)) all_ok = false;
                    }
                }

                // 4) Non-opening pawn pushes
                int base_r = target_turn ? 8 : 48, dr = target_turn ? 8 : -8;
                for (int f = 0; f < 8; f++) {
                    int home_sq = base_r + f;
                    if (A == target_turn && home_sq == X) {
                        int d2 = Y + dr;
                        if (!(occ_all & bit(d2))) {
                            Move mv(Y, d2); enum_moves.push_back(mv);
                            Position target_after = cur_pos.make_move_unchecked(mv);
                            if (!(A != T && check_d2_push_A_neq_T_audited(jb.kind, jb.tu, jb.tl, jb.mode, X, Y, d_push, r, u_bb, l_bb, occ_all, Y, d2, target_after, ac)) &&
                                !try_routes_3_5_2k(bit(Y) | bit(d2), Y, mv)) all_ok = false;
                        }
                        continue;
                    }
                    int cur_sq = (o.pawns & bit(home_sq)) ? home_sq : (home_sq + dr);
                    int p1 = cur_sq + dr;
                    if (!(occ_all & bit(p1))) {
                        bool is_open = (cur_sq == home_sq) && is_opening_step(jb.tu, jb.tl, p1);
                        if (!is_open) {
                            Move mv(cur_sq, p1); enum_moves.push_back(mv);
                            Position target_after = cur_pos.make_move_unchecked(mv);
                            if (!(A != T && check_d2_push_A_neq_T_audited(jb.kind, jb.tu, jb.tl, jb.mode, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p1, target_after, ac)) &&
                                !try_routes_3_5_2k(bit(cur_sq) | bit(p1), cur_sq, mv)) all_ok = false;
                        }
                        if (cur_sq == home_sq) {
                            int p2 = home_sq + 2 * dr;
                            if (!(occ_all & bit(p2))) {
                                Move mv(home_sq, p2); enum_moves.push_back(mv);
                                Position target_after = cur_pos.make_move_unchecked(mv);
                                if (!(A != T && check_d2_push_A_neq_T_audited(jb.kind, jb.tu, jb.tl, jb.mode, X, Y, d_push, r, u_bb, l_bb, occ_all, home_sq, p2, target_after, ac)) &&
                                    !try_routes_3_5_2k(bit(home_sq) | bit(p1) | bit(p2), home_sq, mv)) all_ok = false;
                            }
                        }
                    }
                }

                // 5) Legal kingside castle O-O (`e1g1`) on B02/B12/B22 (`T == 0`, White to move)!
                if (!is_q && jb.tl == 2 && target_turn == 1 &&
                    !(occ_all & (bit(5) | bit(6))) && !(u_bb & (jump_sq[4] | jump_sq[5] | jump_sq[6]))) {
                    enum_moves.push_back(Move(E1, G1));
                    int oo_res = check_oo_b2_audited(jb, r, u_bb, l_bb, occ_all, x_wing, cur_pos, ac);
                    if (oo_res == 0) all_ok = false;
                }

                // COMPARE AGAINST clean_chess::Position::legal_moves() — ZERO SKIPPED CASTLING!
                for (Move lm : cur_pos.legal_moves()) {
                    if (cur_pos.is_capture(lm)) continue;
                    if (cur_pos.is_castling(lm)) {
                        bool found = false;
                        for (Move em : enum_moves) if (em == lm) { found = true; break; }
                        if (!found) {
                            ac.legal_oo_skipped++;
                            ac.add_sample("SKIPPED_OO_2K " + lm.to_uci() + " " + cur_pos.fen());
                        }
                        continue;
                    }
                    Position np = cur_pos.make_move_unchecked(lm);
                    if ((np.castling & req) != req) continue;
                    bool found = false;
                    for (Move em : enum_moves) if (em == lm) { found = true; break; }
                    if (!found) {
                        ac.other_omitted_quiet++;
                        ac.add_sample("OMITTED_2K " + lm.to_uci() + " " + cur_pos.fen());
                    }
                }

                if (all_ok) ac.closed_d1++; else ac.still_open++;
            }
        }
    }
    return ac;
}

static int parse_sq(const string& s) { return (s[1] - '1') * 8 + (s[0] - 'a'); }

int main() {
    double t0 = omp_get_wtime();
    init_global();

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
        int X = parse_sq(diag.substr(0, 2)), Y = parse_sq(diag.substr(3, 2));
        int dp = stoi(dps.substr(3)), C = stoi(Cs.substr(2)), z = stoi(zs.substr(2));
        jobs.push_back({mode, tag[0], tag[1] - '0', tag[2] - '0', X, Y, dp, C, z});
    }
    assert(jobs.size() == 485 && exp_miss == 210592);
    cout << "Auditing ALL 485 non-zero jobs (210,592 raw misses) in clean_chess.hpp on 4 threads...\n" << flush;

    vector<AuditCounters> out(jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(4)
    for (int i = 0; i < (int)jobs.size(); i++) {
        out[i] = (jobs[i].mode == 0) ? audit_3k(jobs[i]) : audit_2k(jobs[i]);
    }

    AuditCounters tot;
    for (const auto& r : out) {
        tot.raw_miss += r.raw_miss; tot.closed_d1 += r.closed_d1; tot.still_open += r.still_open;
        tot.legal_oo_skipped += r.legal_oo_skipped;
        tot.other_omitted_quiet += r.other_omitted_quiet;
        tot.routes_checked += r.routes_checked; tot.routes_failed_replay += r.routes_failed_replay;
        tot.routes_kd1_used += r.routes_kd1_used; tot.routes_kd1_failed += r.routes_kd1_failed;
        tot.chk_checked += r.chk_checked; tot.chk_failed_clean += r.chk_failed_clean;
        tot.d2_s5_checked += r.d2_s5_checked; tot.d2_s5_failed_clean += r.d2_s5_failed_clean;
        tot.wide_s5_checked += r.wide_s5_checked; tot.wide_s5_failed_clean += r.wide_s5_failed_clean;
        tot.wide_fallback_checked += r.wide_fallback_checked; tot.wide_fallback_failed_clean += r.wide_fallback_failed_clean;
        tot.mode2_fallback_checked += r.mode2_fallback_checked; tot.mode2_fallback_failed_clean += r.mode2_fallback_failed_clean;
        tot.c_esc_checked += r.c_esc_checked; tot.c_esc_failed_clean += r.c_esc_failed_clean;
        tot.oo_2ply_n_checked += r.oo_2ply_n_checked; tot.oo_2ply_r_checked += r.oo_2ply_r_checked;
        tot.oo_10ply_checked += r.oo_10ply_checked; tot.oo_failed_clean += r.oo_failed_clean;
        tot.oo_fail_returned += r.oo_fail_returned;
        for (const auto& s : r.samples) tot.add_sample(s);
    }
    assert(tot.raw_miss == 210592 && tot.closed_d1 == 209526 && tot.still_open == 1066);
    long long tot_oo = tot.oo_2ply_n_checked + tot.oo_2ply_r_checked + tot.oo_10ply_checked;
    cout << "========================================================================\n";
    cout << "DONE AUDIT 8 (ALL 210,592 RAW MISSES + ALL " << tot_oo << " POST-D O-O IN clean_chess.hpp) in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s!\n";
    cout << "  raw_miss=" << tot.raw_miss << " closed_d1=" << tot.closed_d1 << " still_open=" << tot.still_open << "\n";
    cout << "  *** LEGAL O-O SKIPPED (MUST BE 0):          " << tot.legal_oo_skipped << " ***\n";
    cout << "  *** OTHER OMITTED QUIET MOVES (MUST BE 0):  " << tot.other_omitted_quiet << " ***\n";
    cout << "  POST-D O-O replayed in clean_chess.hpp:     " << tot_oo
         << " (OO-1_N=" << tot.oo_2ply_n_checked << ", OO-1_R=" << tot.oo_2ply_r_checked
         << ", OO-2_10ply=" << tot.oo_10ply_checked << ") | FAILED_CLEAN: " << tot.oo_failed_clean
         << " | oo_fail_ret: " << tot.oo_fail_returned << "\n";
    cout << "  try_routes_3_5 replayed:     " << tot.routes_checked << " | FAILED: " << tot.routes_failed_replay
         << " (kd1_used=" << tot.routes_kd1_used << ", kd1_failed=" << tot.routes_kd1_failed << ")\n";
    cout << "  check_kn_check_reply audited:" << tot.chk_checked << " | FAILED: " << tot.chk_failed_clean << "\n";
    cout << "  d2_s5 replayed:              " << tot.d2_s5_checked << " | FAILED: " << tot.d2_s5_failed_clean << "\n";
    cout << "  wide_s5 replayed:            " << tot.wide_s5_checked << " | FAILED: " << tot.wide_s5_failed_clean << "\n";
    cout << "  wide_fallback replayed:      " << tot.wide_fallback_checked << " | FAILED: " << tot.wide_fallback_failed_clean << "\n";
    cout << "  mode2_fallback replayed:     " << tot.mode2_fallback_checked << " | FAILED: " << tot.mode2_fallback_failed_clean << "\n";
    cout << "  C_escape replayed:           " << tot.c_esc_checked << " | FAILED: " << tot.c_esc_failed_clean << "\n";
    if (!tot.samples.empty()) {
        cout << "  FAILURE SAMPLES:\n";
        for (const auto& s : tot.samples) cout << "    " << s << "\n";
    }
    cout << "========================================================================\n";
    return 0;
}
