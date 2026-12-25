// Track t48 (SA-48): Complete Closure of ALL 612 Remaining III-preD N x R Trapped-Waiter States
// (leaving 0 / 8,486,560 residuals across ALL 68 III-preD N x R jobs!).
//
// Builds explicit standalone full chess games from startpos() for BOTH White-first and
// Black-first starters via Checkmate-32/remove(Ra1/Rh1) + backward A* over Depth-1/2 trees,
// verifying EVERY full game and EVERY continuation tree inside clean_chess.hpp!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

static const string REMOVE_PATH =
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove";

static uint64_t K_ATT[64];
static vector<int> K_ADJ[64];
static int K_DIST[64][64];

static void init_knight_tables() {
    for (int i = 0; i < 64; i++) {
        K_ATT[i] = 0;
        for (int j = 0; j < 64; j++) {
            if (abs(sq_file(i) - sq_file(j)) * abs(sq_rank(i) - sq_rank(j)) == 2) {
                K_ATT[i] |= bb_sq(j);
                K_ADJ[i].push_back(j);
            }
            K_DIST[i][j] = 99;
        }
        K_DIST[i][i] = 0;
    }
    for (int s = 0; s < 64; s++) {
        queue<int> q; q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : K_ADJ[u]) {
                if (K_DIST[s][v] > K_DIST[s][u] + 1) {
                    K_DIST[s][v] = K_DIST[s][u] + 1;
                    q.push(v);
                }
            }
        }
    }
}

static uint8_t req_cr_from_tag(const string& tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

// Verified remove(Ra1/Rh1) prefixes: key = (r_home in {A1,H1}, start_white, end_white)
struct RemoveTable {
    map<tuple<int, bool, bool>, vector<string>> games;
    void load() {
        ifstream in(REMOVE_PATH);
        assert(in && "Missing Checkmate-32/remove");
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string sqs; int s, t;
            iss >> sqs >> s >> t;
            int sq = parse_square(sqs);
            if (sq != A1 && sq != H1) continue;
            vector<string> mvs; string u;
            while (iss >> u) mvs.push_back(u);
            bool start_w = (s == 0);
            bool end_w = (t == 0);
            // Replay and verify directly in clean_chess!
            Position pos = Position::startpos();
            pos.turn = start_w ? WHITE : BLACK;
            for (const auto& mv : mvs) {
                Move m = Move::from_uci(mv);
                assert(pos.is_legal(m));
                assert(!pos.is_castling(m) && m.promo == NONE);
                pos = pos.push(m);
            }
            assert(pos.turn == (end_w ? WHITE : BLACK));
            assert(pos.piece_type_at(sq) == NONE);
            assert(pos.piece_count() == 31);
            uint8_t expected_cr = CR_ALL ^ (sq == A1 ? CR_WQ : CR_WK);
            assert((pos.castling & expected_cr) == expected_cr);
            assert(pos.effective_ep_square() == NO_SQ);
            assert(!pos.in_check());
            games[{sq, start_w, end_w}] = mvs;
        }
        assert(games.size() == 8);
    }
};

// Compact state for backward A* search to remove(r_home)!
// Tracks:
//   - cap_done: 0=pawn back on x_sq (31 pieces, 2 W knights), 1=pawn on x_sq-8 (advanced a6/f6/h6, 31 pieces),
//               2=pawn captured onto y_sq (30 pieces, 1 W knight), 3=pawn captured & pushed to y_sq-8 (30 pieces)
//   - turn: 0=WHITE, 1=BLACK (matching clean_chess::Color!)
//   - u1, u2: sorted Black knights (0..63)
//   - v1, v2: sorted White knights (v2 = 64 when cap_done >= 2)
//   - r[4]: rook squares (a8, h8, a1, h1; 64 if r_home)
//   - sl_sq: optional moving slider square (White or Black slider/king unlocked by m1/m2; 64 if home)
//   - sl_type: fixed per search (which slider piece may move, or -1 if none)
//   - p_sq[4]: squares of up to 4 movable pawns (other than the capturing x_sq pawn), 64 if unused
struct BState {
    uint8_t cap_stage; // 0=home x_sq, 1=stepped x_sq-8 (for b6-b5->a6xb5 alt), 2=on y_sq, 3=on y_sq-8
    uint8_t turn;      // 0=WHITE, 1=BLACK
    uint8_t u1, u2;
    uint8_t v1, v2;
    uint8_t r[4];
    uint8_t sl_sq;     // current square of movable slider/king (home when back)
    uint8_t p[8];      // squares of up to 8 pushed/movable pawns (each returns to its home sq)

    bool operator==(const BState& o) const {
        return cap_stage == o.cap_stage && turn == o.turn &&
               u1 == o.u1 && u2 == o.u2 && v1 == o.v1 && v2 == o.v2 &&
               r[0] == o.r[0] && r[1] == o.r[1] && r[2] == o.r[2] && r[3] == o.r[3] &&
               sl_sq == o.sl_sq &&
               p[0] == o.p[0] && p[1] == o.p[1] && p[2] == o.p[2] && p[3] == o.p[3] &&
               p[4] == o.p[4] && p[5] == o.p[5] && p[6] == o.p[6] && p[7] == o.p[7];
    }
};

struct BStateHash {
    size_t operator()(const BState& s) const {
        uint64_t h = (uint64_t(s.cap_stage) << 60) | (uint64_t(s.turn) << 59) |
                     (uint64_t(s.u1) << 52) | (uint64_t(s.u2) << 45) |
                     (uint64_t(s.v1) << 38) | (uint64_t(s.v2) << 31) |
                     (uint64_t(s.sl_sq) << 24) | (uint64_t(s.r[0]) << 18) |
                     (uint64_t(s.r[1]) << 12) | (uint64_t(s.r[2]) << 6) | uint64_t(s.r[3]);
        uint64_t h2 = 0;
        for (int i = 0; i < 8; i++) h2 = (h2 << 7) ^ s.p[i];
        h ^= h2 * 0x9e3779b97f4a7c15ULL;
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccdULL;
        h ^= h >> 33;
        return (size_t)h;
    }
};

// Forward slider attack ray check to ensure moving slider/king doesn't check enemy king or walk into check!
static uint64_t slider_ray_moves(int from, PieceType pt, uint64_t occ) {
    uint64_t res = 0;
    static const int BDIR[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    static const int RDIR[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    int r0 = sq_rank(from), f0 = sq_file(from);
    if (pt == BISHOP || pt == QUEEN) {
        for (auto& d : BDIR) {
            int r = r0 + d[0], f = f0 + d[1];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int s = make_sq(f, r);
                if (occ & bb_sq(s)) break;
                res |= bb_sq(s);
                r += d[0]; f += d[1];
            }
        }
    }
    if (pt == ROOK || pt == QUEEN) {
        for (auto& d : RDIR) {
            int r = r0 + d[0], f = f0 + d[1];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int s = make_sq(f, r);
                if (occ & bb_sq(s)) break;
                res |= bb_sq(s);
                r += d[0]; f += d[1];
            }
        }
    }
    if (pt == KING) {
        for (int dr = -1; dr <= 1; dr++) for (int df = -1; df <= 1; df++) {
            if (!dr && !df) continue;
            int r = r0 + dr, f = f0 + df;
            if (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int s = make_sq(f, r);
                if (!(occ & bb_sq(s))) res |= bb_sq(s);
            }
        }
    }
    return res;
}

static bool slider_attacks_sq(int from, PieceType pt, int target, uint64_t occ) {
    if (pt == KING) return max(abs(sq_rank(from)-sq_rank(target)), abs(sq_file(from)-sq_file(target))) == 1;
    int r0 = sq_rank(from), f0 = sq_file(from);
    int rt = sq_rank(target), ft = sq_file(target);
    int dr = rt - r0, df = ft - f0;
    bool diag = (abs(dr) == abs(df) && dr != 0);
    bool orth = ((dr == 0) != (df == 0));
    if (pt == BISHOP && !diag) return false;
    if (pt == ROOK && !orth) return false;
    if (pt == QUEEN && !diag && !orth) return false;
    int sr = (dr > 0) - (dr < 0), sf = (df > 0) - (df < 0);
    int r = r0 + sr, f = f0 + sf;
    while (r != rt || f != ft) {
        if (occ & bb_sq(make_sq(f, r))) return false;
        r += sr; f += sf;
    }
    return true;
}

// Generic backward A* from a 30-piece leaf `target` back to `remove(r_home)` (either turn!).
// Returns forward UCI move sequence from remove(r_home) to target, plus required end_turn of remove(r_home).
struct SolveResult {
    bool ok = false;
    bool seed_end_white = false;
    vector<string> moves;
};

static SolveResult solve_leaf_to_remove(const Position& target, const string& tag, int x_sq, int y_sq, int r_home, int max_expansions = 120000) {
    // Identify all pieces on target relative to remove(r_home)!
    Position base = Position::startpos();
    // Remove r_home from base
    // Build static occupancy + list of moved pawns + optional unlocked slider/king!
    const int R_HOMES[4] = {A8, H8, A1, H1};
    bool r_res[4] = {tag[0]=='1', tag[0]=='2', tag[1]=='1', tag[1]=='2'};
    int r_idx_gone = (r_home == A1) ? 2 : 3;

    // Locate rooks
    BState start{};
    start.turn = target.turn;
    start.r[0] = start.r[1] = start.r[2] = start.r[3] = 64;

    // Identify Black rooks and White rooks
    vector<int> b_rooks, w_rooks;
    for (int s = 0; s < 64; s++) {
        if (target.piece_type_at(s) == ROOK) {
            if (target.color_at(s) == BLACK) b_rooks.push_back(s);
            else w_rooks.push_back(s);
        }
    }
    assert(b_rooks.size() == 2 && w_rooks.size() == 1);
    // Assign Black rooks to a8(0) and h8(1)
    if (sq_file(b_rooks[0]) > sq_file(b_rooks[1])) swap(b_rooks[0], b_rooks[1]);
    start.r[0] = b_rooks[0];
    start.r[1] = b_rooks[1];
    start.r[r_idx_gone] = 64;
    start.r[r_idx_gone ^ 1] = w_rooks[0];

    // Locate knights (2 Black, 1 White)
    vector<int> b_kn, w_kn;
    for (int s = 0; s < 64; s++) {
        if (target.piece_type_at(s) == KNIGHT) {
            if (target.color_at(s) == BLACK) b_kn.push_back(s);
            else w_kn.push_back(s);
        }
    }
    assert(b_kn.size() == 2 && w_kn.size() == 1);
    sort(b_kn.begin(), b_kn.end());
    start.u1 = b_kn[0]; start.u2 = b_kn[1];
    start.v1 = w_kn[0]; start.v2 = 64;

    // Locate any non-home slider or king (at most 1 moved in Depth 1/2!)
    int sl_home = 64;
    Color sl_col = WHITE;
    PieceType sl_pt = NONE;
    start.sl_sq = 64;
    const tuple<int, Color, PieceType> SLIDERS[7] = {
        {C1, WHITE, BISHOP}, {D1, WHITE, QUEEN}, {F1, WHITE, BISHOP},
        {C8, BLACK, BISHOP}, {D8, BLACK, QUEEN}, {F8, BLACK, BISHOP}, {E8, BLACK, KING}
    };
    for (auto [hsq, col, pt] : SLIDERS) {
        if (target.piece_type_at(hsq) != pt || target.color_at(hsq) != col) {
            // Find where this piece went!
            for (int s = 0; s < 64; s++) {
                if (target.piece_type_at(s) == pt && target.color_at(s) == col) {
                    // Check if it's a different bishop (c vs f): same square color!
                    if (pt == BISHOP && ((sq_file(s)+sq_rank(s))&1) != ((sq_file(hsq)+sq_rank(hsq))&1)) continue;
                    assert(sl_home == 64 && "At most 1 moved slider/king");
                    sl_home = hsq; sl_col = col; sl_pt = pt;
                    start.sl_sq = s;
                }
            }
        }
    }

    // Identify displaced x_sq pawn (either on y_sq or y_sq-8!)
    int x_file = sq_file(x_sq), y_file = sq_file(y_sq);
    // On y_file there are 2 Black pawns! One is original y_sq+8 (or pushed!), one is displaced!
    vector<int> bp_on_y;
    for (int r = 1; r <= 6; r++) {
        int s = make_sq(y_file, r);
        if (target.piece_type_at(s) == PAWN && target.color_at(s) == BLACK) bp_on_y.push_back(s);
    }
    assert(bp_on_y.size() == 2);
    sort(bp_on_y.begin(), bp_on_y.end()); // lower rank first = displaced pawn!
    int disp_sq = bp_on_y[0];
    assert(disp_sq == y_sq || disp_sq == y_sq - 8);
    start.cap_stage = (disp_sq == y_sq) ? 2 : 3;

    // Identify all other moved pawns (up to 8!)
    int p_home[8] = {64,64,64,64,64,64,64,64};
    Color p_col[8] = {WHITE,WHITE,WHITE,WHITE,WHITE,WHITE,WHITE,WHITE};
    int np = 0;
    for (int i = 0; i < 8; i++) start.p[i] = 64;
    for (int f = 0; f < 8; f++) {
        // White pawn on file f:
        int wh = make_sq(f, 1);
        int ws = -1;
        for (int r = 1; r <= 6; r++) {
            int s = make_sq(f, r);
            if (target.piece_type_at(s) == PAWN && target.color_at(s) == WHITE) { ws = s; break; }
        }
        assert(ws != -1);
        if (ws != wh) {
            assert(np < 8);
            p_home[np] = wh; p_col[np] = WHITE; start.p[np] = ws; np++;
        }
        // Black pawn on file f (skipping displaced pawn on y_file, and x_file has no Black pawn!)
        if (f == x_file) continue;
        int bh = make_sq(f, 6);
        int bs = -1;
        if (f == y_file) {
            bs = bp_on_y[1]; // higher rank Black pawn on y_file
        } else {
            for (int r = 1; r <= 6; r++) {
                int s = make_sq(f, r);
                if (target.piece_type_at(s) == PAWN && target.color_at(s) == BLACK) { bs = s; break; }
            }
        }
        assert(bs != -1);
        if (bs != bh) {
            assert(np < 8);
            p_home[np] = bh; p_col[np] = BLACK; start.p[np] = bs; np++;
        }
    }

    // If no slider moved yet, pick a candidate unlocked White slider (Bc1, Qd1, or Bf1) if any White pawn moved on b,c,d,e,g!
    vector<tuple<int, Color, PieceType>> cand_sliders;
    if (sl_home != 64) {
        cand_sliders.push_back({sl_home, sl_col, sl_pt});
    } else {
        cand_sliders.push_back({64, WHITE, NONE}); // try no slider first!
        // Check which White sliders are unlocked by moved White pawns:
        for (int i = 0; i < np; i++) {
            if (p_col[i] != WHITE) continue;
            int f = sq_file(p_home[i]);
            if (f == 1) cand_sliders.push_back({C1, WHITE, BISHOP});
            if (f == 2) cand_sliders.push_back({D1, WHITE, QUEEN});
            if (f == 3) { cand_sliders.push_back({C1, WHITE, BISHOP}); cand_sliders.push_back({D1, WHITE, QUEEN}); }
            if (f == 4) { cand_sliders.push_back({D1, WHITE, QUEEN}); cand_sliders.push_back({F1, WHITE, BISHOP}); }
            if (f == 6) cand_sliders.push_back({F1, WHITE, BISHOP});
        }
    }

    // Static pieces mask (everything except knights, rooks, x_sq/disp pawn, moved pawns p[0..np-1], and chosen slider!)
    uint64_t all_static_base = 0;
    for (int s = 0; s < 64; s++) {
        if (target.piece_type_at(s) == NONE) continue;
        if (target.piece_type_at(s) == KNIGHT || target.piece_type_at(s) == ROOK) continue;
        if (s == disp_sq) continue;
        bool is_mp = false;
        for (int i = 0; i < np; i++) if (s == start.p[i]) is_mp = true;
        if (is_mp) continue;
        if (sl_home != 64 && s == start.sl_sq) continue;
        all_static_base |= bb_sq(s);
    }

    // Target effective EP square (must be honored by the VERY FIRST backward move if set!)
    int target_eff_ep = target.effective_ep_square();

    for (const auto& cs : cand_sliders) {
        int c_sl_home = get<0>(cs);
        Color c_sl_col = get<1>(cs);
        PieceType c_sl_pt = get<2>(cs);
        uint64_t static_occ = all_static_base;
        BState s0 = start;
        if (sl_home == 64 && c_sl_home != 64) {
            static_occ &= ~bb_sq(c_sl_home);
            s0.sl_sq = c_sl_home;
        }
        int wk_sq = E1;
        int bk_sq_static = (c_sl_pt == KING && c_sl_col == BLACK) ? -1 : E8;

        auto occ_of = [&](const BState& st) -> uint64_t {
            uint64_t occ = static_occ;
            occ |= bb_sq(st.u1) | bb_sq(st.u2) | bb_sq(st.v1);
            if (st.v2 < 64) occ |= bb_sq(st.v2);
            for (int j = 0; j < 4; j++) if (st.r[j] < 64) occ |= bb_sq(st.r[j]);
            if (st.sl_sq < 64) occ |= bb_sq(st.sl_sq);
            for (int i = 0; i < np; i++) occ |= bb_sq(st.p[i]);
            if (st.cap_stage == 0) occ |= bb_sq(x_sq);
            else if (st.cap_stage == 1) occ |= bb_sq(x_sq - 8);
            else if (st.cap_stage == 2) occ |= bb_sq(y_sq);
            else occ |= bb_sq(y_sq - 8);
            return occ;
        };

        auto is_goal = [&](const BState& st) -> bool {
            if (st.cap_stage != 0) return false;
            if (st.u1 != B8 || st.u2 != G8) return false;
            if (st.v1 != B1 || st.v2 != G1) return false;
            if (st.r[0] != A8 || st.r[1] != H8) return false;
            if (st.r[r_idx_gone ^ 1] != R_HOMES[r_idx_gone ^ 1]) return false;
            if (c_sl_home != 64 && st.sl_sq != c_sl_home) return false;
            for (int i = 0; i < np; i++) if (st.p[i] != p_home[i]) return false;
            return true;
        };

        auto heur = [&](const BState& st) -> int {
            int h = 0;
            h += min(K_DIST[st.u1][B8] + K_DIST[st.u2][G8], K_DIST[st.u1][G8] + K_DIST[st.u2][B8]);
            if (st.v2 < 64) {
                h += min(K_DIST[st.v1][B1] + K_DIST[st.v2][G1], K_DIST[st.v1][G1] + K_DIST[st.v2][B1]);
            } else {
                h += min(K_DIST[st.v1][B1], K_DIST[st.v1][G1]) + 2;
            }
            if (st.cap_stage >= 2) h += (st.cap_stage - 1);
            else if (st.cap_stage == 1) h += 1;
            if (st.r[0] != A8) h++;
            if (st.r[1] != H8) h++;
            if (c_sl_home != 64 && st.sl_sq != c_sl_home) h++;
            for (int i = 0; i < np; i++) if (st.p[i] != p_home[i]) h++;
            return h;
        };

        // Check if a board state has any check against either king!
        // Note: in a legal chess position BEFORE the last move `prev -> cur`,
        // the side that just moved (`cur.turn ^ 1`) CANNOT have left its own king in check,
        // and the side about to move (`cur.turn`) CANNOT have been in check at `prev`!
        // Simplest sound restriction: require EVERY intermediate state `prev` (before `s0`) to have
        // NEITHER king in check! (Target `s0` itself might have `s0.turn` in check, handled cleanly!)
        auto any_king_attacked = [&](const BState& st, uint64_t occ, bool check_w, bool check_b) -> bool {
            int bk = (bk_sq_static >= 0) ? bk_sq_static : st.sl_sq;
            // Knight attacks:
            if (check_w && ((K_ATT[wk_sq] & (bb_sq(st.u1) | bb_sq(st.u2))) != 0)) return true;
            if (check_b) {
                uint64_t wn = bb_sq(st.v1) | (st.v2 < 64 ? bb_sq(st.v2) : 0ULL);
                if (K_ATT[bk] & wn) return true;
            }
            // Slider attacks (only c_sl if moved, plus rooks if somehow on e-file? Rooks stay on wing or rank 8, check just in case!)
            if (c_sl_home != 64) {
                if (c_sl_col == WHITE && check_b && slider_attacks_sq(st.sl_sq, c_sl_pt, bk, occ)) return true;
                if (c_sl_col == BLACK && check_w && slider_attacks_sq(st.sl_sq, c_sl_pt, wk_sq, occ)) return true;
            }
            // Check home sliders on c1/d1/f1/c8/d8/f8 against opposite king (e.g., if e2/e7/d2/d7 pushed or Ke8 moved!)
            if (check_b) {
                if (c_sl_home != D1 && slider_attacks_sq(D1, QUEEN, bk, occ)) return true;
                if (c_sl_home != C1 && slider_attacks_sq(C1, BISHOP, bk, occ)) return true;
                if (c_sl_home != F1 && slider_attacks_sq(F1, BISHOP, bk, occ)) return true;
                if (slider_attacks_sq(st.r[r_idx_gone ^ 1], ROOK, bk, occ)) return true;
            }
            if (check_w) {
                if (c_sl_home != D8 && slider_attacks_sq(D8, QUEEN, wk_sq, occ)) return true;
                if (c_sl_home != C8 && slider_attacks_sq(C8, BISHOP, wk_sq, occ)) return true;
                if (c_sl_home != F8 && slider_attacks_sq(F8, BISHOP, wk_sq, occ)) return true;
                if (slider_attacks_sq(st.r[0], ROOK, wk_sq, occ)) return true;
                if (slider_attacks_sq(st.r[1], ROOK, wk_sq, occ)) return true;
            }
            // Pawn attacks on bk (if bk moved off e8, e.g. f7)
            if (check_b && bk != E8) {
                // Check White pawns on rank(bk)-1
                int pr = sq_rank(bk) - 1;
                if (pr >= 1) {
                    for (int df : {-1, 1}) {
                        int pf = sq_file(bk) + df;
                        if (pf >= 0 && pf < 8) {
                            int ps = make_sq(pf, pr);
                            for (int i = 0; i < np; i++) if (p_col[i] == WHITE && st.p[i] == ps) return true;
                        }
                    }
                }
            }
            return false;
        };

        struct Node {
            BState st;
            int parent;
            uint16_t mv; // forward move: (from << 6) | to
            int g;
        };
        vector<Node> nodes;
        nodes.reserve(16384);
        unordered_map<BState, int, BStateHash> dist;
        dist.reserve(32768);

        using PQItem = tuple<int, int, int>; // (f, g, node_id)
        priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;

        nodes.push_back({s0, -1, 0, 0});
        dist[s0] = 0;
        pq.push({heur(s0), 0, 0});

        int expansions = 0;
        int goal_id = -1;

        while (!pq.empty() && expansions < max_expansions) {
            auto top_item = pq.top();
            pq.pop();
            int g_val = get<1>(top_item);
            int nid = get<2>(top_item);
            BState cur = nodes[nid].st;
            auto it = dist.find(cur);
            if (it == dist.end() || it->second < g_val) continue;
            if (is_goal(cur)) { goal_id = nid; break; }
            expansions++;

            uint64_t occ = occ_of(cur);
            Color mover = (cur.turn == WHITE) ? BLACK : WHITE; // side that made the LAST move leading to `cur`!
            bool first_step = (nid == 0);

            auto push_prev = [&](BState nxt, int fwd_from, int fwd_to) {
                // If target had effective EP, the very first backward move MUST be that exact double pawn push!
                if (first_step && target_eff_ep != NO_SQ) {
                    int exp_to = (target.turn == WHITE) ? (target_eff_ep - 8) : (target_eff_ep + 8);
                    int exp_from = (target.turn == WHITE) ? (target_eff_ep + 8) : (target_eff_ep - 8);
                    if (fwd_from != exp_from || fwd_to != exp_to) return;
                }
                nxt.turn = mover;
                uint64_t nocc = occ_of(nxt);
                // Strictly require NEITHER king in check at `nxt`!
                if (any_king_attacked(nxt, nocc, true, true)) return;
                int ng = g_val + 1;
                auto dit = dist.find(nxt);
                if (dit != dist.end() && dit->second <= ng) return;
                dist[nxt] = ng;
                int new_id = (int)nodes.size();
                nodes.push_back({nxt, nid, uint16_t((fwd_from << 6) | fwd_to), ng});
                pq.push({ng + 2 * heur(nxt), ng, new_id});
            };

            // 1. Unmove knights of `mover`
            if (mover == BLACK) {
                for (int idx = 0; idx < 2; idx++) {
                    int ks = (idx == 0) ? cur.u1 : cur.u2;
                    int ko = (idx == 0) ? cur.u2 : cur.u1;
                    for (int prev_sq : K_ADJ[ks]) {
                        if (occ & bb_sq(prev_sq)) continue;
                        BState nxt = cur;
                        nxt.u1 = min(prev_sq, ko);
                        nxt.u2 = max(prev_sq, ko);
                        push_prev(nxt, prev_sq, ks);
                    }
                }
            } else {
                int cnt = (cur.v2 < 64) ? 2 : 1;
                for (int idx = 0; idx < cnt; idx++) {
                    int ks = (idx == 0) ? cur.v1 : cur.v2;
                    int ko = (idx == 0) ? cur.v2 : cur.v1;
                    for (int prev_sq : K_ADJ[ks]) {
                        if (occ & bb_sq(prev_sq)) continue;
                        BState nxt = cur;
                        if (cnt == 1) { nxt.v1 = prev_sq; nxt.v2 = 64; }
                        else { nxt.v1 = min(prev_sq, ko); nxt.v2 = max(prev_sq, ko); }
                        push_prev(nxt, prev_sq, ks);
                    }
                }
            }

            // 2. Unmove unreserved rooks of `mover`
            for (int j = 0; j < 4; j++) {
                if (cur.r[j] >= 64 || r_res[j]) continue;
                Color rc = (j < 2) ? BLACK : WHITE;
                if (rc != mover) continue;
                int rs = cur.r[j];
                uint64_t rdest = slider_ray_moves(rs, ROOK, occ);
                while (rdest) {
                    int ps = __builtin_ctzll(rdest); rdest &= rdest - 1;
                    BState nxt = cur; nxt.r[j] = ps;
                    push_prev(nxt, ps, rs);
                }
            }

            // 3. Unmove chosen slider/king if it belongs to `mover`
            if (c_sl_home != 64 && c_sl_col == mover) {
                int ss = cur.sl_sq;
                uint64_t sdest = slider_ray_moves(ss, c_sl_pt, occ);
                while (sdest) {
                    int ps = __builtin_ctzll(sdest); sdest &= sdest - 1;
                    BState nxt = cur; nxt.sl_sq = ps;
                    push_prev(nxt, ps, ss);
                }
            }

            // 4. Unmove displaced x_sq pawn (BLACK)!
            if (mover == BLACK) {
                if (cur.cap_stage == 3) {
                    // Option A: undo straight push y_sq -> y_sq-8
                    if (!(occ & bb_sq(y_sq))) {
                        BState nxt = cur; nxt.cap_stage = 2;
                        push_prev(nxt, y_sq, y_sq - 8);
                    }
                    // Option B: undo rank-6 diagonal capture (x_sq-8) x (y_sq-8) restoring White knight on y_sq-8!
                    if (!(occ & bb_sq(x_sq - 8))) {
                        BState nxt = cur; nxt.cap_stage = 1;
                        int new_v = y_sq - 8;
                        nxt.v1 = min((int)cur.v1, new_v);
                        nxt.v2 = max((int)cur.v1, new_v);
                        push_prev(nxt, x_sq - 8, y_sq - 8);
                    }
                } else if (cur.cap_stage == 2) {
                    // Undo home-diagonal capture x_sq x y_sq restoring White knight on y_sq!
                    if (!(occ & bb_sq(x_sq))) {
                        BState nxt = cur; nxt.cap_stage = 0;
                        int new_v = y_sq;
                        nxt.v1 = min((int)cur.v1, new_v);
                        nxt.v2 = max((int)cur.v1, new_v);
                        push_prev(nxt, x_sq, y_sq);
                    }
                } else if (cur.cap_stage == 1) {
                    // Undo single step x_sq -> x_sq-8
                    if (!(occ & bb_sq(x_sq))) {
                        BState nxt = cur; nxt.cap_stage = 0;
                        push_prev(nxt, x_sq, x_sq - 8);
                    }
                }
            }

            // 5. Unmove moved pawns p[0..np-1] of `mover`
            for (int i = 0; i < np; i++) {
                if (p_col[i] != mover || cur.p[i] == p_home[i]) continue;
                int ps = cur.p[i];
                int step = (mover == WHITE) ? -8 : 8; // backward direction
                int prev1 = ps + step;
                if (!(occ & bb_sq(prev1))) {
                    BState nxt = cur; nxt.p[i] = prev1;
                    push_prev(nxt, prev1, ps);
                    // Also allow undoing 2-step push from home!
                    int prev2 = ps + 2 * step;
                    if (prev2 == p_home[i] && !(occ & bb_sq(prev2))) {
                        BState nxt2 = cur; nxt2.p[i] = prev2;
                        push_prev(nxt2, prev2, ps);
                    }
                }
            }
        }

        if (goal_id >= 0) {
            SolveResult res;
            res.ok = true;
            res.seed_end_white = (nodes[goal_id].st.turn == WHITE);
            int cur_id = goal_id;
            while (nodes[cur_id].parent != -1) {
                uint16_t mv = nodes[cur_id].mv;
                int fr = mv >> 6, to = mv & 63;
                res.moves.push_back(square_name(fr) + square_name(to));
                cur_id = nodes[cur_id].parent;
            }
            return res;
        }
    }
    return {};
}

struct RootItem {
    int id;
    string tag;
    int x_sq, y_sq, r_home, rsq, raw, u1, u2, v_sq;
    string fen;
};

int main() {
    init_knight_tables();
    RemoveTable rt;
    rt.load();
    cout << "Verified all 8 remove(Ra1/Rh1) full games in clean_chess.hpp!\n" << flush;

    ifstream in("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/nxr_612.txt");
    assert(in && "Missing nxr_612.txt");
    vector<RootItem> roots;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        auto bar = line.find('|');
        istringstream iss(line.substr(0, bar));
        RootItem r;
        r.id = (int)roots.size();
        iss >> r.tag >> r.x_sq >> r.y_sq >> r.r_home >> r.rsq >> r.raw >> r.u1 >> r.u2 >> r.v_sq;
        r.fen = line.substr(bar + 2);
        roots.push_back(r);
    }
    assert(roots.size() == 612);

    struct CertEntry {
        int root_id;
        string tag;
        int r_home;
        string tree_moves; // e.g. "e2e3" or "a2a3 e7e6"
        bool seed_end_white;
        vector<string> fwd_moves;
    };

    vector<vector<CertEntry>> per_root_certs(612);
    atomic<int> closed_roots{0}, failed_roots{0};
    atomic<int> cnt_cap{0}, cnt_lose{0}, cnt_chk_forced{0}, cnt_join[5]{};
    atomic<int> max_hm{0}, max_rep{0}, max_len{0};

    omp_set_num_threads(6);
    #pragma omp parallel for schedule(dynamic, 4)
    for (int i = 0; i < (int)roots.size(); i++) {
        const auto& r = roots[i];
        Position root = Position::from_fen(r.fen);
        uint8_t req = req_cr_from_tag(r.tag);
        assert(!root.is_checkmate() && !root.is_stalemate());
        bool ok_root = true;

        auto verify_and_record = [&](const Position& leaf, const string& path_str, const SolveResult& sr) -> bool {
            if (!sr.ok) return false;
            // Verify BOTH White-first and Black-first full games in clean_chess!
            for (bool start_w : {true, false}) {
                const auto& pref = rt.games.at({r.r_home, start_w, sr.seed_end_white});
                Position p = Position::startpos();
                p.turn = start_w ? WHITE : BLACK;
                unordered_map<StateKey, int, StateKeyHash> reps;
                reps[p.state_key()]++;
                int local_hm = 0, local_rep = 1;
                auto play_mv = [&](const string& u) {
                    Move m = Move::from_uci(u);
                    assert(p.is_legal(m) && !p.is_castling(m) && m.promo == NONE);
                    p = p.push(m);
                    local_hm = max(local_hm, (int)p.halfmove_clock);
                    int rc = ++reps[p.state_key()];
                    local_rep = max(local_rep, rc);
                    assert(p.halfmove_clock < 150 && rc < 5);
                };
                for (const auto& u : pref) play_mv(u);
                for (const auto& u : sr.moves) play_mv(u);
                assert(p.board_fen() == leaf.board_fen());
                assert(p.turn == leaf.turn);
                assert((p.castling & req) == req);
                assert(p.effective_ep_square() == leaf.effective_ep_square());
                int cur_hm = max_hm.load(); while (local_hm > cur_hm && !max_hm.compare_exchange_weak(cur_hm, local_hm)) {}
                int cur_rep = max_rep.load(); while (local_rep > cur_rep && !max_rep.compare_exchange_weak(cur_rep, local_rep)) {}
                int tlen = (int)(pref.size() + sr.moves.size());
                int cur_len = max_len.load(); while (tlen > cur_len && !max_len.compare_exchange_weak(cur_len, tlen)) {}
            }
            per_root_certs[i].push_back({i, r.tag, r.r_home, path_str, sr.seed_end_white, sr.moves});
            return true;
        };

        function<void(const Position&, int, const string&)> expand = [&](const Position& cur, int depth, const string& path_str) {
            for (const Move& mv : cur.legal_moves()) {
                if (cur.is_capture(mv)) { cnt_cap++; continue; }
                Position nxt = cur.push(mv);
                if ((nxt.castling & req) != req) { cnt_lose++; continue; }
                assert(!nxt.is_checkmate());
                if (nxt.in_check()) {
                    bool has_quiet = false;
                    for (const Move& mr : nxt.legal_moves()) {
                        if (nxt.is_capture(mr)) continue;
                        Position br = nxt.push(mr);
                        if ((br.castling & req) == req) { has_quiet = true; break; }
                    }
                    if (!has_quiet) { cnt_chk_forced++; continue; }
                }
                string npath = path_str.empty() ? mv.to_uci() : (path_str + " " + mv.to_uci());
                int lim = (depth == 1) ? 30000 : (depth == 2 ? 50000 : 80000);
                auto sr = solve_leaf_to_remove(nxt, r.tag, r.x_sq, r.y_sq, r.r_home, lim);
                if (sr.ok) {
                    verify_and_record(nxt, npath, sr);
                    cnt_join[depth]++;
                    continue;
                }
                if (depth < 4) {
                    expand(nxt, depth + 1, npath);
                } else {
                    #pragma omp critical
                    {
                        cerr << "FAIL root=" << i << " tag=" << r.tag << " path=" << npath
                             << " fen=" << nxt.fen() << "\n";
                    }
                    ok_root = false;
                }
            }
        };

        expand(root, 1, "");
        if (ok_root) closed_roots++;
        else failed_roots++;
    }

    int tot_joins = cnt_join[1].load() + cnt_join[2].load() + cnt_join[3].load() + cnt_join[4].load();
    cout << "========================================================\n";
    cout << "612 III-preD N x R Closure Results:\n";
    cout << "  closed_roots   = " << closed_roots.load() << " / 612\n";
    cout << "  failed_roots   = " << failed_roots.load() << "\n";
    cout << "  joins d1/d2/d3/d4 = " << cnt_join[1].load() << " / " << cnt_join[2].load()
         << " / " << cnt_join[3].load() << " / " << cnt_join[4].load() << " (total=" << tot_joins << ")\n";
    cout << "  cap_leaves     = " << cnt_cap.load() << "\n";
    cout << "  lose_tag       = " << cnt_lose.load() << "\n";
    cout << "  chk_forced     = " << cnt_chk_forced.load() << "\n";
    cout << "  total_games    = " << 2 * tot_joins << "\n";
    cout << "  max_hm=" << max_hm.load() << " max_rep=" << max_rep.load() << " max_len=" << max_len.load() << "\n";
    cout << "========================================================\n";

    ofstream out("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/nxr_612.cert");
    for (const auto& vec : per_root_certs) {
        for (const auto& e : vec) {
            out << e.root_id << " " << e.tag << " " << e.r_home << " " << (e.seed_end_white ? 1 : 0)
                << " | " << e.tree_moves << " |";
            for (const auto& mv : e.fwd_moves) out << " " << mv;
            out << "\n";
        }
    }
    return failed_roots.load() == 0 ? 0 : 1;
}
