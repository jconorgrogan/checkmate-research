// SA-58 Round-2 Audit 7: 100% Clean-Room C++20 Verification (clean_chess.hpp, ZERO python-chess!)
// Replays and domain-validates ALL 338 + 224 + 94 = 656 explicit O-O certificates:
//   7A. qxp_d1_oo_338.cert: exact 1-to-1 bijection with ALL legal castling moves across ALL 3,098 qxp sinks,
//       strict paired qxp_castling.cpp domain validation on start state `a` (p31==1, non-sink, non-corner,
//       non-locked-trap, exact turn/CR/0-EP/!check/!(occ_org && !is_adv)), non-capture clean_chess replay to StateKey(b+e1g1).
//   7B. qxp_d2_oo_224.cert: exact 224 unique (sink, m) pairs + strict paired qxp_castling.cpp start validation +
//       non-capture clean_chess replay to StateKey(b+m+e1g1) + exhaustive check that across all 1,738 remaining
//       open sinks in qxp_sinks_after_routes.txt, every (sink, m) whose child b+m has legal O-O is EITHER
//       closed by split_3ply / slider_5cyc OR covered in qxp_d2_oo_224.cert (0 missed d2 O-O!).
//   7C. locked_final_oo_94.cert: exact 1-to-1 bijection with ALL legal castling moves across ALL 1,066 rows
//       of locked_residuals_open.err, strict close_b2_oo_pxn_v2.cpp 29-case target-domain validation on `b0`,
//       non-capture clean_chess replay to exact StateKey(b+e1g1)!

#ifdef NDEBUG
#error Enable assertions
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bit>
#include <cassert>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_set>
#include <vector>

using namespace std;
using namespace clean_chess;

static const string T30 = "/Users/computer/checkmate-work/tracks/t30_branchI_close/";
static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};

static vector<string> split_ws(const string& s) {
    vector<string> out;
    istringstream iss(s);
    string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

static vector<string> split_pipe(const string& s) {
    vector<string> out;
    size_t pos = 0;
    while (true) {
        size_t p = s.find(" | ", pos);
        if (p == string::npos) { out.push_back(s.substr(pos)); break; }
        out.push_back(s.substr(pos, p - pos));
        pos = p + 3;
    }
    return out;
}

static uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
}

static int rook_sq(int j, int v) {
    return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}

static Position build_qxp_pos(const string& tag, int d, int s, int r, uint64_t bu, uint64_t bv) {
    bool is_q = (tag[0] == 'Q');
    int tu = tag[1] - '0', tl = tag[2] - '0';
    int l = (d < 32) ? 1 : 0;
    int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};

    Position p = Position::empty();
    p.put_piece(is_q ? (4 - kd1) : 4, WHITE, KING);
    p.put_piece(E8, BLACK, KING);
    p.put_piece(C1, WHITE, BISHOP);
    p.put_piece(C8, BLACK, BISHOP);
    p.put_piece(D8, BLACK, QUEEN);
    p.put_piece(F8, BLACK, BISHOP);
    if (is_q) p.put_piece(F1, WHITE, BISHOP);
    else p.put_piece(D1, WHITE, QUEEN);

    for (int f = 0; f < 8; f++) {
        p.put_piece(8 + f, WHITE, PAWN);
        p.put_piece(48 + f, BLACK, PAWN);
    }
    p.remove_piece(s);
    p.put_piece(d, l ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        int h = HOME[j], v = dv[j];
        Color col = (j >= 2) ? WHITE : BLACK;
        if ((h ^ 8) != s && v >= 2) {
            p.remove_piece(h ^ 8);
            p.put_piece(h ^ 16, col, PAWN);
        }
        int rq = rook_sq(j, v);
        assert(!p.has_piece(rq));
        p.put_piece(rq, col, ROOK);
    }
    if (fu) { p.remove_piece(F7); p.put_piece(F6, BLACK, PAWN); }
    if (fl) { p.remove_piece(F2); p.put_piece(F3, WHITE, PAWN); }
    for (int sq = 0; sq < 64; sq++) {
        if ((bu >> sq) & 1) { assert(!p.has_piece(sq)); p.put_piece(sq, BLACK, KNIGHT); }
        if ((bv >> sq) & 1) { assert(!p.has_piece(sq)); p.put_piece(sq, WHITE, KNIGHT); }
    }
    p.castling = req_cr(tu, tl);
    p.turn = (1 - l) ? WHITE : BLACK;
    assert(p.piece_count() == 30 && p.is_valid() && !p.in_check() && !p.has_legal_en_passant());
    return p;
}

struct SinkKey {
    string tag;
    int d, s, r;
    uint64_t bu, bv;
    bool operator==(const SinkKey& o) const = default;
    bool operator<(const SinkKey& o) const {
        return tie(tag, d, s, r, bu, bv) < tie(o.tag, o.d, o.s, o.r, o.bu, o.bv);
    }
};

struct SweepKey {
    string tag;
    int d, s;
    bool operator<(const SweepKey& o) const { return tie(tag, d, s) < tie(o.tag, o.d, o.s); }
};

static set<SweepKey> ACTIVE_SWEEPS;
static set<SinkKey> ALL_SINKS;

// Independent strict clean-room verifier that `a` belongs to qxp_castling.cpp's PAIRED target set for (tag, d, s)!
static bool is_strict_paired_qxp_start(const Position& a, const string& tag, int d, int s, string& why) {
    if (!ACTIVE_SWEEPS.count({tag, d, s})) { why = "sweep_not_active_p31"; return false; }
    bool is_q = (tag[0] == 'Q');
    int tu = tag[1] - '0', tl = tag[2] - '0';
    int l = (d < 32) ? 1 : 0;
    int org = (abs(d - s) > 10) ? (s + (l ? 8 : -8)) : s;
    bool is_adv = (org != s);
    bool is_edge_home = (org == 8 || org == 15 || org == 48 || org == 55);
    int corner_sq = is_edge_home ? (org ^ 8) : -1;

    if (a.piece_count() != 30) { why = "piece_count!=30"; return false; }
    if (!a.is_valid()) { why = "invalid_pos"; return false; }
    if (a.turn != ((1 - l) ? WHITE : BLACK)) { why = "wrong_turn"; return false; }
    if (a.castling != req_cr(tu, tl)) { why = "wrong_cr"; return false; }
    if (a.has_legal_en_passant()) { why = "has_legal_ep"; return false; }
    if (a.in_check(WHITE) || a.in_check(BLACK)) { why = "in_check"; return false; }

    if (a.king_square(BLACK) != E8) { why = "bk!=e8"; return false; }
    int wk = a.king_square(WHITE), kd1 = 0;
    if (wk == E1) kd1 = 0;
    else if (wk == D1 && is_q && tl == 0) kd1 = 1;
    else { why = "wk_bad"; return false; }

    if (a.mailbox[C1] != int(BISHOP) || a.mailbox[C8] != -int(BISHOP) ||
        a.mailbox[D8] != -int(QUEEN) || a.mailbox[F8] != -int(BISHOP)) { why = "fixed_slider_bad"; return false; }
    if (is_q ? (a.mailbox[F1] != int(BISHOP)) : (a.mailbox[D1] != int(QUEEN))) { why = "qb_fixed_bad"; return false; }

    int lpawn = l ? int(PAWN) : -int(PAWN);
    if (a.mailbox[d] != lpawn) { why = "displaced_pawn_missing"; return false; }

    uint64_t exp_wp = BB_RANK_2, exp_bp = BB_RANK_7;
    if (l) { exp_wp ^= bb_sq(s); exp_wp |= bb_sq(d); }
    else { exp_bp ^= bb_sq(s); exp_bp |= bb_sq(d); }

    int dv[4] = {};
    for (int j = 0; j < 4; j++) {
        int h = HOME[j], ph = h ^ 8, ps = h ^ 16;
        Color col = (j >= 2) ? WHITE : BLACK;
        int pcode = col == WHITE ? int(PAWN) : -int(PAWN);
        int rcode = col == WHITE ? int(ROOK) : -int(ROOK);
        bool stepped;
        if (ph == s) {
            stepped = true;
        } else {
            stepped = (ps != d && a.mailbox[ps] == pcode);
            if (stepped) {
                uint64_t& ep = (j >= 2) ? exp_wp : exp_bp;
                ep ^= bb_sq(ph); ep |= bb_sq(ps);
            }
        }
        if (a.mailbox[h] == rcode) dv[j] = stepped ? 2 : 0;
        else if (a.mailbox[h ^ 1] == rcode) dv[j] = stepped ? 3 : 1;
        else if (a.mailbox[h ^ 8] == rcode && stepped) dv[j] = 4;
        else { why = "rook_bad"; return false; }
    }
    // Exact qxp_castling.cpp frame filters (lines 212-224 and 610):
    if (tu == 1 && dv[0] != 0 && dv[0] != 2) { why = "tu1_dv0"; return false; }
    if (tu == 2 && dv[1] != 0 && dv[1] != 2) { why = "tu2_dv1"; return false; }
    if (tl == 1 && dv[2] != 0 && dv[2] != 2) { why = "tl1_dv2"; return false; }
    if (tl == 2 && dv[3] != 0 && dv[3] != 2) { why = "tl2_dv3"; return false; }
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == s && dv[j] < 2) { why = "s_wing_dv<2"; return false; }
        if ((HOME[j] ^ 16) == d && dv[j] >= 2) { why = "d_wing_dv>=2"; return false; }
        if ((HOME[j] ^ 8) == org && dv[j] == 4) { why = "rook_on_org"; return false; }
    }
    int fu = (tu != 0 && s != F7 && d != F6 && a.mailbox[F6] == -int(PAWN)) ? 1 : 0;
    int fl = (tl != 0 && s != F2 && d != F3 && a.mailbox[F3] == int(PAWN)) ? 1 : 0;
    if (fu) { exp_bp ^= bb_sq(F7); exp_bp |= bb_sq(F6); }
    if (fl) { exp_wp ^= bb_sq(F2); exp_wp |= bb_sq(F3); }
    if (a.pieces(WHITE, PAWN) != exp_wp || a.pieces(BLACK, PAWN) != exp_bp) { why = "pawns_mismatch"; return false; }

    uint64_t bu = a.pieces(BLACK, KNIGHT), bv = a.pieces(WHITE, KNIGHT);
    if (popcount(bu) != (l ? 1 : 2) || popcount(bv) != (l ? 2 : 1)) { why = "knight_count_bad"; return false; }
    // Verify no checks from knights (redundant with !in_check, double-checked explicitly)
    if ((bu & knight_attacks(wk)) || (bv & knight_attacks(E8))) { why = "knight_check"; return false; }

    bool occ_org = (((bu | bv) >> org) & 1) != 0;
    if (occ_org && !is_adv) { why = "occ_org_non_wide"; return false; }
    if (is_edge_home && (((bu | bv) >> corner_sq) & 1)) { why = "corner_trapped_start"; return false; }
    if (is_q && tl == 2 && d == 17 && s == 10 && bu == bb_sq(A1)) { why = "locked_trap_Q_a1"; return false; }
    if (!is_q && tl == 2 && d == 23 && s == 14 && bu == bb_sq(G1)) { why = "locked_trap_B_g1"; return false; }

    int ra = dv[0] + 5 * dv[1] + 25 * dv[2] + 125 * dv[3] + 625 * fu + 1250 * fl + 2500 * kd1;
    if (ALL_SINKS.count({tag, d, s, ra, bu, bv})) { why = "start_is_sink"; return false; }
    return true;
}

static bool replay_noncap_exact(const Position& start, const vector<string>& ucis, const Position& target, string& why) {
    Position q = start;
    if (ucis.empty()) { why = "empty_seq"; return false; }
    for (size_t i = 0; i < ucis.size(); i++) {
        Move m = Move::from_uci(ucis[i]);
        if (!q.is_legal(m)) {
            why = "illegal_ply_" + to_string(i) + "_" + ucis[i] + "_at_" + q.fen();
            return false;
        }
        if (q.is_capture(m)) {
            why = "capture_ply_" + to_string(i) + "_" + ucis[i];
            return false;
        }
        q = q.make_move_unchecked(m);
        if (q.piece_count() != 30) { why = "piece_count_drop"; return false; }
    }
    if (!(q.state_key() == target.state_key())) {
        why = "statekey_mismatch_got_" + q.fen() + "_want_" + target.fen();
        return false;
    }
    return true;
}

// Strict clean-room validator for close_b2_oo_pxn_v2.cpp's EXACT 29 zero-miss pre-D O-O cases at t=0 (Black)!
static uint64_t B2_OO_SQ47_MASK = 0;
static void init_b2_oo_mask() {
    uint64_t m = 0;
    for (int s = 16; s < 48; s++) m |= bb_sq(s);
    for (int s : {57, 62, 1, 6, 5, 48, 55, 53, 8, 15, 13, 56, 63, 0, 7}) m |= bb_sq(s);
    assert(popcount(m) == 47);
    B2_OO_SQ47_MASK = m;
}

static bool is_valid_b2_oo_v2_clean(const Position& b0, int mode, const string& tag, int tu, int tl,
                                    int X, int Y, int C, int z, string& why) {
    if (tag[0] != 'B' || tl != 2 || (mode != 0 && mode != 1)) { why = "bad_tag_or_mode"; return false; }
    if (b0.turn != BLACK || b0.piece_count() != 30 || !b0.is_valid()) { why = "turn_cnt_valid"; return false; }
    if (b0.in_check(WHITE) || b0.in_check(BLACK)) { why = "in_check"; return false; }
    if (b0.has_legal_en_passant()) { why = "has_legal_ep"; return false; }
    uint8_t exp_cr = (tu == 1) ? CR_BQ : (tu == 2 ? CR_BK : CR_NONE);
    if (b0.castling != exp_cr) { why = "wrong_cr"; return false; }

    // Fixed post-O-O pieces: Kg1, Rf1, Bc1, Qd1, Ke8, Bc8, Qd8, Bf8
    if (b0.mailbox[G1] != int(KING) || b0.mailbox[F1] != int(ROOK) ||
        b0.mailbox[C1] != int(BISHOP) || b0.mailbox[D1] != int(QUEEN) ||
        b0.mailbox[E8] != -int(KING) || b0.mailbox[C8] != -int(BISHOP) ||
        b0.mailbox[D8] != -int(QUEEN) || b0.mailbox[F8] != -int(BISHOP)) {
        why = "fixed_piece_mismatch"; return false;
    }

    // Verify exact 29 cases of close_b2_oo_pxn_v2.cpp (lines 133-148):
    if (mode == 0) {
        bool ok = (X == 15 && Y == 22) || (X == 13 && Y == 20) || (X == 13 && Y == 22);
        if (tu == 1) ok = ok || (X == 48 && Y == 41) || (X == 53 && Y == 44) || (X == 53 && Y == 46);
        else if (tu == 2) ok = ok || (X == 55 && Y == 46) || (X == 53 && Y == 44) || (X == 53 && Y == 46);
        if (!ok) { why = "m0_not_in_29_cases"; return false; }
    } else {
        bool ok = (X == 8 && Y == 17 && C == 0);
        if (tu != 1) ok = ok || (X == 48 && Y == 41 && C == 56);
        if (tu != 2) ok = ok || (X == 55 && Y == 46 && C == 63);
        if (!ok) { why = "m1_not_in_29_cases"; return false; }
        int ccode = (z == 1) ? int(KNIGHT) : -int(KNIGHT);
        if (b0.mailbox[C] != ccode) { why = "m1_corner_knight_missing"; return false; }
        int rcode = (C < 32) ? int(ROOK) : -int(ROOK);
        if (b0.mailbox[C ^ 1] != rcode) { why = "m1_rook_not_horiz"; return false; }
    }

    // Verify pawns: X -> Y plus subset of 6 opening steps with X's bit = 0!
    int A = (Y < 32) ? 1 : 0;
    if (b0.mailbox[Y] != (A ? int(PAWN) : -int(PAWN))) { why = "Y_pawn_missing"; return false; }
    uint64_t exp_wp = BB_RANK_2, exp_bp = BB_RANK_7;
    if (A) { exp_wp ^= bb_sq(X); exp_wp |= bb_sq(Y); }
    else { exp_bp ^= bb_sq(X); exp_bp |= bb_sq(Y); }

    const int PAWN_HOME[6] = {48, 55, 53, 8, 15, 13};
    bool stepped[6] = {};
    for (int pi = 0; pi < 6; pi++) {
        int ph = PAWN_HOME[pi];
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
    if (b0.pieces(WHITE, PAWN) != exp_wp || b0.pieces(BLACK, PAWN) != exp_bp) {
        why = "pawns_mismatch"; return false;
    }

    // Verify 3 remaining rooks (Ra8=56[p0], Rh8=63[p1], Ra1=0[p3]) in valid expandf states!
    const int RH[3] = {56, 63, 0};
    const int RP[3] = {0, 1, 3};
    for (int w = 0; w < 3; w++) {
        bool frozen = (tu == 1 && w == 0) || (tu == 2 && w == 1);
        int rcode = (w == 2) ? int(ROOK) : -int(ROOK);
        if (b0.mailbox[RH[w]] == rcode) {
            // q = 0
        } else if (!frozen && b0.mailbox[RH[w] ^ 1] == rcode) {
            // q = 1
        } else if (!frozen && stepped[RP[w]] && b0.mailbox[RH[w] ^ 8] == rcode) {
            // q = 2 (vertical only if pawn stepped!)
        } else {
            why = "rook_expandf_invalid_w" + to_string(w); return false;
        }
    }

    // Verify knight counts, castle_safe (no Black knight attacking e1/f1/g1), White knights safe from Ke8,
    // and ALL knights strictly in square_n[47] \ {f1, g1, h1}!
    uint64_t u_bb = b0.pieces(BLACK, KNIGHT), l_bb = b0.pieces(WHITE, KNIGHT);
    if (popcount(u_bb) != (A ? 1 : 2) || popcount(l_bb) != (A ? 2 : 1)) {
        why = "knight_counts_mismatch"; return false;
    }
    if (u_bb & (knight_attacks(E1) | knight_attacks(F1) | knight_attacks(G1))) {
        why = "u_not_castle_safe"; return false;
    }
    if (l_bb & knight_attacks(E8)) {
        why = "l_attacks_e8"; return false;
    }
    uint64_t allowed_kn = B2_OO_SQ47_MASK & ~(bb_sq(F1) | bb_sq(G1) | bb_sq(H1));
    if ((u_bb | l_bb) & ~allowed_kn) {
        why = "knight_outside_sq47_or_f1g1h1"; return false;
    }
    return true;
}

struct LockedState {
    Position pos;
    int mode, tu, tl, X, Y, dp, S_push, A, T, C, z, r;
    string tag, why;
};

static LockedState build_locked_pos(const vector<string>& toks) {
    LockedState ls;
    string ms = toks[0];
    ls.tag = toks[1];
    bool is_q = (ls.tag[0] == 'Q');
    ls.tu = ls.tag[1] - '0'; ls.tl = ls.tag[2] - '0';
    ls.X = stoi(toks[2]); ls.Y = stoi(toks[3]); ls.dp = stoi(toks[4]);
    ls.A = (ls.Y < 32) ? 1 : 0; ls.T = (ls.dp < 32) ? 1 : 0;
    ls.S_push = (ls.T ? 8 : 48) + ls.dp % 8;
    uint64_t u_bb = 0, l_bb = 0;
    if (ms == "3K") {
        ls.mode = 0; ls.C = -1; ls.z = -1;
        ls.r = stoi(toks[5]); u_bb = stoull(toks[6]); l_bb = stoull(toks[7]);
        ls.why = toks[8];
    } else {
        ls.mode = ms[2] - '0';
        ls.C = stoi(toks[5]); ls.z = stoi(toks[6]); ls.r = stoi(toks[7]);
        int x = stoi(toks[8]), y = stoi(toks[9]);
        ls.why = toks[10];
        int first = ls.A, second = 1 - ls.z;
        (ls.z ? l_bb : u_bb) |= bb_sq(ls.C);
        (first ? l_bb : u_bb) |= bb_sq(x);
        (second ? l_bb : u_bb) |= bb_sq(y);
    }
    int r0 = ls.r % 625, fu = (ls.r / 625) & 1, fl = (ls.r / 1250) & 1, kd1 = ls.r / 2500;
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
    int x_wing = -1, s_wing = -1;
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == ls.X) x_wing = j;
        if ((HOME[j] ^ 8) == ls.S_push) s_wing = j;
    }
    Position b = Position::empty();
    b.put_piece(is_q ? (4 - kd1) : 4, WHITE, KING);
    b.put_piece(E8, BLACK, KING);
    b.put_piece(C1, WHITE, BISHOP); b.put_piece(C8, BLACK, BISHOP);
    b.put_piece(D8, BLACK, QUEEN); b.put_piece(F8, BLACK, BISHOP);
    if (is_q) b.put_piece(F1, WHITE, BISHOP); else b.put_piece(D1, WHITE, QUEEN);
    for (int f = 0; f < 8; f++) { b.put_piece(8 + f, WHITE, PAWN); b.put_piece(48 + f, BLACK, PAWN); }
    b.remove_piece(ls.X); b.put_piece(ls.Y, ls.A ? WHITE : BLACK, PAWN);
    b.remove_piece(ls.S_push); b.put_piece(ls.dp, ls.T ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        bool is_xw = (ls.mode <= 1 && j == x_wing), is_sw = (j == s_wing);
        if (!is_xw && !is_sw && dv[j] >= 2) {
            b.remove_piece(HOME[j] ^ 8);
            b.put_piece(HOME[j] ^ 16, j >= 2 ? WHITE : BLACK, PAWN);
        }
    }
    if (fu) { b.remove_piece(F7); b.put_piece(F6, BLACK, PAWN); }
    if (fl) { b.remove_piece(F2); b.put_piece(F3, WHITE, PAWN); }
    for (int j = 0; j < 4; j++) b.put_piece(rook_sq(j, dv[j]), j >= 2 ? WHITE : BLACK, ROOK);
    for (int sq = 0; sq < 64; sq++) {
        if ((u_bb >> sq) & 1) b.put_piece(sq, BLACK, KNIGHT);
        if ((l_bb >> sq) & 1) b.put_piece(sq, WHITE, KNIGHT);
    }
    b.castling = req_cr(ls.tu, ls.tl);
    b.turn = (1 - ls.T) ? WHITE : BLACK;
    assert(b.piece_count() == 30 && b.is_valid() && !b.in_check());
    ls.pos = b;
    return ls;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    init_b2_oo_mask();

    // Load 335 active p31==1 sweeps from qxp_castling.log
    {
        ifstream in(T30 + "qxp_castling.log");
        assert(in);
        string ln;
        while (getline(in, ln)) {
            if (ln.empty() || (ln[0] != 'Q' && ln[0] != 'B')) continue;
            auto toks = split_ws(ln);
            string tag = toks[0];
            int d = -1, s = -1, p31 = -1;
            for (size_t i = 2; i < toks.size(); i++) {
                if (toks[i].rfind("d=", 0) == 0) d = stoi(toks[i].substr(2));
                else if (toks[i].rfind("s=", 0) == 0) s = stoi(toks[i].substr(2));
                else if (toks[i].rfind("p31=", 0) == 0) p31 = stoi(toks[i].substr(4));
            }
            if (p31 == 1) ACTIVE_SWEEPS.insert({tag, d, s});
        }
        assert(ACTIVE_SWEEPS.size() == 335);
    }

    // Load all 3,098 sinks from qxp_all_3098_sinks.txt and independently enumerate ALL depth-1 castling moves!
    set<SinkKey> expected_d1_oo;
    int other_d1_castle = 0;
    {
        ifstream in(T30 + "qxp_all_3098_sinks.txt");
        assert(in);
        string tag, dname; int d, s, r, iw; uint64_t bu, bv;
        int n = 0;
        while (in >> tag >> dname >> d >> s >> r >> bu >> bv >> iw) {
            assert(iw == 0);
            SinkKey sk{tag, d, s, r, bu, bv};
            assert(!ALL_SINKS.count(sk));
            ALL_SINKS.insert(sk);
            Position b = build_qxp_pos(tag, d, s, r, bu, bv);
            for (Move m : b.legal_moves()) {
                if (b.is_castling(m)) {
                    if (m.to_uci() == "e1g1" && tag[0] == 'B' && tag[2] == '2') expected_d1_oo.insert(sk);
                    else other_d1_castle++;
                }
            }
            n++;
        }
        assert(n == 3098 && other_d1_castle == 0 && expected_d1_oo.size() == 338);
    }

    // ========================================================================
    // 7A: Audit qxp_d1_oo_338.cert
    // ========================================================================
    cout << "=== 7A: Clean-room qxp_d1_oo_338.cert (338 depth-1 pre-D O-O) ===\n";
    {
        ifstream in(T30 + "qxp_d1_oo_338.cert");
        assert(in);
        string ln;
        set<SinkKey> seen_d1;
        int fail_start = 0, fail_replay = 0, n = 0;
        map<int, int> len_hist;
        while (getline(in, ln)) {
            if (ln.empty()) continue;
            auto parts = split_pipe(ln);
            assert(parts.size() == 3);
            auto hdr = split_ws(parts[0]);
            assert(hdr.size() == 7);
            string tag = hdr[0];
            int d = stoi(hdr[2]), s = stoi(hdr[3]), r = stoi(hdr[4]);
            uint64_t bu = stoull(hdr[5]), bv = stoull(hdr[6]);
            SinkKey sk{tag, d, s, r, bu, bv};
            assert(expected_d1_oo.count(sk) && !seen_d1.count(sk));
            seen_d1.insert(sk);

            Position b = build_qxp_pos(tag, d, s, r, bu, bv);
            Move oo = Move::from_uci("e1g1");
            assert(b.is_legal(oo) && b.is_castling(oo));
            Position target = b.make_move_unchecked(oo);

            Position a = Position::from_fen(parts[1]);
            string why;
            if (!is_strict_paired_qxp_start(a, tag, d, s, why)) {
                fail_start++;
                cerr << "  FAIL 7A START line " << (n + 1) << ": " << why << " | " << parts[1] << "\n";
            }
            auto seq = split_ws(parts[2]);
            len_hist[(int)seq.size()]++;
            if (!replay_noncap_exact(a, seq, target, why)) {
                fail_replay++;
                cerr << "  FAIL 7A REPLAY line " << (n + 1) << ": " << why << "\n";
            }
            n++;
        }
        assert(n == 338 && seen_d1 == expected_d1_oo && fail_start == 0 && fail_replay == 0);
        cout << "  PASS 7A: ALL 338/338 depth-1 O-O certs verified 1-to-1 in clean_chess.hpp (0 bad starts, 0 replay fails, lengths:";
        for (auto& [k, v] : len_hist) cout << " " << k << "-ply=" << v;
        cout << ")!\n";
    }

    // ========================================================================
    // 7B: Audit qxp_d2_oo_224.cert + completeness across ALL 1,738 open sinks
    // ========================================================================
    cout << "=== 7B: Clean-room qxp_d2_oo_224.cert (224 depth-2 pre-D O-O) ===\n";
    {
        ifstream in(T30 + "qxp_d2_oo_224.cert");
        assert(in);
        string ln;
        set<pair<SinkKey, string>> seen_d2;
        int fail_start = 0, fail_replay = 0, n = 0;
        map<int, int> len_hist;
        while (getline(in, ln)) {
            if (ln.empty()) continue;
            auto parts = split_pipe(ln);
            assert(parts.size() == 4);
            auto hdr = split_ws(parts[0]);
            assert(hdr.size() == 7);
            string tag = hdr[0];
            int d = stoi(hdr[2]), s = stoi(hdr[3]), r = stoi(hdr[4]);
            uint64_t bu = stoull(hdr[5]), bv = stoull(hdr[6]);
            string muci = parts[1];
            SinkKey sk{tag, d, s, r, bu, bv};
            assert(ALL_SINKS.count(sk));
            assert(!seen_d2.count({sk, muci}));
            seen_d2.insert({sk, muci});

            Position b = build_qxp_pos(tag, d, s, r, bu, bv);
            Move m1 = Move::from_uci(muci);
            assert(b.is_legal(m1) && !b.is_capture(m1) && !b.is_castling(m1));
            Position p1 = b.make_move_unchecked(m1);
            uint8_t req = req_cr(tag[1] - '0', tag[2] - '0');
            assert((p1.castling & req) == req);
            Move oo = Move::from_uci("e1g1");
            assert(p1.is_legal(oo) && p1.is_castling(oo));
            Position target = p1.make_move_unchecked(oo);

            Position a = Position::from_fen(parts[2]);
            string why;
            if (!is_strict_paired_qxp_start(a, tag, d, s, why)) {
                fail_start++;
                cerr << "  FAIL 7B START line " << (n + 1) << ": " << why << " | " << parts[2] << "\n";
            }
            auto seq = split_ws(parts[3]);
            len_hist[(int)seq.size()]++;
            if (!replay_noncap_exact(a, seq, target, why)) {
                fail_replay++;
                cerr << "  FAIL 7B REPLAY line " << (n + 1) << ": " << why << "\n";
            }
            n++;
        }
        assert(n == 224 && fail_start == 0 && fail_replay == 0);

        // Now independently scan ALL 1,738 rows of qxp_sinks_after_routes.txt for ANY move `m` whose child
        // `b + m` has a legal castling move (`O-O` or `O-O-O`), and verify every non-certified one is
        // genuinely closed by Strategy 1 (`split_3ply`) or Strategy 2 (`slider_5cyc`) in clean_chess.hpp!
        // Note: Strategy 1 is 2-step pawn push (abs(to-from)==16), Strategy 2 is 1-step from {b2,c2,d2,e2,g2,b7,c7,d7,e7,g7}.
        // Let's check exact counts and independently verify EVERY uncertified (sink, m) with legal d2 castling!
        ifstream rin(T30 + "qxp_sinks_after_routes.txt");
        assert(rin);
        int rows_1738 = 0, tot_d2_castle = 0, in_cert = 0, closed_split3 = 0, closed_slider5 = 0, uncovered_d2_oo = 0, other_d2_castle = 0;

        // Slider 5-cycles (exact list from close_1738_qxp_sinks.py, verified ply-by-ply in clean_chess.hpp)
        map<int, vector<pair<int, vector<string>>>> slider5 = {
            {9,  {{2, {"c1b2","b2c3","c3d4","d4b2","b2c1"}}, {2, {"c1b2","b2d4","d4e5","e5b2","b2c1"}}, {2, {"c1b2","b2c3","c3e5","e5b2","b2c1"}}}},
            {10, {{3, {"d1c2","c2c3","c3c4","c4c2","c2d1"}}, {3, {"d1c2","c2d3","d3e4","e4c2","c2d1"}}, {3, {"d1c2","c2b3","b3a4","a4c2","c2d1"}}}},
            {11, {{2, {"c1d2","d2e3","e3f4","f4d2","d2c1"}}, {2, {"c1d2","d2c3","c3b4","b4d2","d2c1"}}, {2, {"c1d2","d2f4","f4g5","g5d2","d2c1"}}}},
            {12, {{5, {"f1e2","e2d3","d3c4","c4e2","e2f1"}}, {5, {"f1e2","e2f3","f3g4","g4e2","e2f1"}}, {3, {"d1e2","e2d3","d3c4","c4e2","e2d1"}}, {3, {"d1e2","e2f3","f3g4","g4e2","e2d1"}}}},
            {14, {{5, {"f1g2","g2f3","f3e4","e4g2","g2f1"}}, {5, {"f1g2","g2e4","e4d5","d5g2","g2f1"}}}},
            {49, {{58, {"c8b7","b7c6","c6d5","d5b7","b7c8"}}, {58, {"c8b7","b7d5","d5e4","e4b7","b7c8"}}}},
            {50, {{59, {"d8c7","c7c6","c6c5","c5c7","c7d8"}}, {59, {"d8c7","c7d6","d6e5","e5c7","c7d8"}}, {59, {"d8c7","c7b6","b6a5","a5c7","c7d8"}}}},
            {51, {{58, {"c8d7","d7e6","e6f5","f5d7","d7c8"}}, {58, {"c8d7","d7c6","c6b5","b5d7","d7c8"}}}},
            {52, {{61, {"f8e7","e7d6","d6c5","c5e7","e7f8"}}, {61, {"f8e7","e7f6","f6g5","g5e7","e7f8"}}}},
            {54, {{61, {"f8g7","g7f6","f6e5","e5g7","g7f8"}}, {61, {"f8g7","g7e5","e5d4","d4g7","g7f8"}}}},
        };

        while (getline(rin, ln)) {
            if (ln.empty()) continue;
            rows_1738++;
            auto parts = split_pipe(ln);
            auto hdr = split_ws(parts[0]);
            string tag = hdr[0];
            int d = stoi(hdr[2]), s = stoi(hdr[3]), r = stoi(hdr[4]);
            uint64_t bu = stoull(hdr[5]), bv = stoull(hdr[6]);
            SinkKey sk{tag, d, s, r, bu, bv};
            Position b = build_qxp_pos(tag, d, s, r, bu, bv);
            uint8_t req = req_cr(tag[1] - '0', tag[2] - '0');
            int l = (d < 32) ? 1 : 0;

            for (const string& muci : split_ws(parts[1])) {
                Move m = Move::from_uci(muci);
                assert(b.is_legal(m));
                Position p = b.make_move_unchecked(m);
                bool has_castle = false;
                for (Move m2 : p.legal_moves()) {
                    if (p.is_castling(m2)) {
                        has_castle = true;
                        if (!(m2.to_uci() == "e1g1" && tag[0] == 'B' && tag[2] == '2')) other_d2_castle++;
                    }
                }
                if (!has_castle) continue;
                tot_d2_castle++;
                if (seen_d2.count({sk, muci})) { in_cert++; continue; }

                // Not in qxp_d2_oo_224.cert -> MUST be closed at depth 1 by split_3ply or slider_5cyc in clean_chess.hpp!
                // Build staged opponent knight states `a` that pass is_strict_paired_qxp_start!
                Color opp = !b.turn;
                vector<tuple<Position, int, int>> staged;
                uint64_t okns = b.pieces(opp, KNIGHT);
                while (okns) {
                    int k = std::countr_zero(okns); okns &= okns - 1;
                    uint64_t zs = knight_attacks(k) & ~b.occ_all;
                    while (zs) {
                        int z = std::countr_zero(zs); zs &= zs - 1;
                        Position a = b;
                        a.remove_piece(k); a.put_piece(z, opp, KNIGHT);
                        string why;
                        if (is_strict_paired_qxp_start(a, tag, d, s, why)) staged.push_back({a, k, z});
                    }
                }
                bool closed = false;
                // Strategy 1: 3-ply 2-step split
                if (abs((int)m.to - (int)m.from) == 16 && !p.has_legal_en_passant()) {
                    int mid = ((int)m.from + (int)m.to) / 2;
                    for (auto& [a, k, z] : staged) {
                        string why;
                        if (replay_noncap_exact(a, {Move(m.from, mid).to_uci(), Move(z, k).to_uci(), Move(mid, m.to).to_uci()}, p, why)) {
                            closed_split3++; closed = true; break;
                        }
                    }
                }
                // Strategy 2: Slider 5-cycle
                if (!closed && abs((int)m.to - (int)m.from) == 8 && slider5.count(m.from)) {
                    // Find opp reversible waits on b with flipped turn
                    Position bq = b; bq.turn = opp;
                    vector<Move> opp_waits;
                    for (Move wm : bq.legal_moves()) {
                        PieceType pt = bq.piece_type_at(wm.from);
                        if (pt == PAWN || pt == KING || bq.is_capture(wm)) continue;
                        Position bw = bq.make_move_unchecked(wm);
                        if ((bw.castling & req) != req || bw.in_check()) continue;
                        opp_waits.push_back(wm);
                    }
                    for (auto& [sl_home, cyc] : slider5[m.from]) {
                        if (!b.has_piece(sl_home) || b.color_at(sl_home) != b.turn) continue;
                        for (auto& [a, k, z] : staged) {
                            for (Move wm : opp_waits) {
                                if (wm.from == k || wm.to == k) continue;
                                string rw = Move(wm.to, wm.from).to_uci();
                                string wms = wm.to_uci();
                                vector<string> seq = {muci, Move(z, k).to_uci(), cyc[0], wms, cyc[1], rw, cyc[2], wms, cyc[3], rw, cyc[4]};
                                string why;
                                if (replay_noncap_exact(a, seq, p, why)) {
                                    closed_slider5++; closed = true; break;
                                }
                            }
                            if (closed) break;
                        }
                        if (closed) break;
                    }
                }
                if (!closed) {
                    uncovered_d2_oo++;
                    cerr << "  FAIL 7B UNCOVERED d2 O-O: " << tag << " " << d << " " << s << " " << r << " m=" << muci << "\n";
                }
            }
        }
        assert(rows_1738 == 1738 && other_d2_castle == 0 && in_cert == 224 && uncovered_d2_oo == 0);
        cout << "  PASS 7B: ALL 224/224 depth-2 O-O certs verified in clean_chess.hpp (0 bad starts, 0 replay fails, lengths:";
        for (auto& [k, v] : len_hist) cout << " " << k << "-ply=" << v;
        cout << ")!\n";
        cout << "    Completeness across all 1,738 remaining sinks: total (sink,m) with d2 O-O = " << tot_d2_castle
             << " = " << in_cert << " certified + " << closed_split3 << " split_3ply + " << closed_slider5
             << " slider_5cyc (0 uncovered)!\n";
    }

    // ========================================================================
    // 7C: Audit locked_final_oo_94.cert (exact bijection with 1,066 open rows!)
    // ========================================================================
    cout << "=== 7C: Clean-room locked_final_oo_94.cert (94 final open post-D O-O) ===\n";
    {
        vector<string> open_lines;
        {
            ifstream in(T30 + "locked_residuals_open.err");
            assert(in);
            string ln;
            while (getline(in, ln)) if (!ln.empty()) open_lines.push_back(ln);
        }
        assert(open_lines.size() == 1066);

        vector<LockedState> states;
        states.reserve(1066);
        set<int> expected_oo_idx;
        int other_castle = 0;
        for (int idx = 0; idx < 1066; idx++) {
            states.push_back(build_locked_pos(split_ws(open_lines[idx])));
            for (Move m : states[idx].pos.legal_moves()) {
                if (states[idx].pos.is_castling(m)) {
                    if (m.to_uci() == "e1g1" && states[idx].tag[0] == 'B' && states[idx].tl == 2)
                        expected_oo_idx.insert(idx);
                    else other_castle++;
                }
            }
        }
        assert(other_castle == 0 && expected_oo_idx.size() == 94);

        ifstream in(T30 + "locked_final_oo_94.cert");
        assert(in);
        string ln;
        set<int> seen_idx;
        int fail_start = 0, fail_replay = 0, n = 0;
        map<string, int> by_kind;
        while (getline(in, ln)) {
            if (ln.empty()) continue;
            auto parts = split_pipe(ln);
            assert(parts.size() == 6);
            int idx = stoi(parts[0]);
            assert(idx >= 0 && idx < 1066 && open_lines[idx] == parts[1]);
            assert(parts[2] == "e1g1");
            assert(expected_oo_idx.count(idx) && !seen_idx.count(idx));
            seen_idx.insert(idx);

            auto wk = split_ws(parts[3]);
            assert(wk.size() == 2);
            const auto& ls = states[idx];
            assert(stoi(wk[1]) == ls.dp);
            by_kind[wk[0]]++;

            Move oo = Move::from_uci("e1g1");
            assert(ls.pos.is_legal(oo) && ls.pos.is_castling(oo));
            Position target = ls.pos.make_move_unchecked(oo);

            Position b0 = Position::from_fen(parts[4]);
            string why;
            if (!is_valid_b2_oo_v2_clean(b0, ls.mode, ls.tag, ls.tu, ls.tl, ls.X, ls.Y, ls.C, ls.z, why)) {
                fail_start++;
                cerr << "  FAIL 7C START idx=" << idx << ": " << why << " | " << parts[4] << "\n";
            }
            auto seq = split_ws(parts[5]);
            if (!replay_noncap_exact(b0, seq, target, why)) {
                fail_replay++;
                cerr << "  FAIL 7C REPLAY idx=" << idx << ": " << why << "\n";
            }
            n++;
        }
        assert(n == 94 && seen_idx == expected_oo_idx && fail_start == 0 && fail_replay == 0);
        cout << "  PASS 7C: ALL 94/94 locked_final_oo_94.cert verified 1-to-1 in clean_chess.hpp (0 bad starts, 0 replay fails, kinds:";
        for (auto& [k, v] : by_kind) cout << " " << k << "=" << v;
        cout << ")!\n";
    }

    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "========================================================================\n";
    cout << "DONE AUDIT 7 (ALL 338 + 224 + 94 = 656 EXPLICIT O-O CERTS) in " << fixed << setprecision(2) << dt << "s: 100% PASS!\n";
    cout << "========================================================================\n";
    return 0;
}
