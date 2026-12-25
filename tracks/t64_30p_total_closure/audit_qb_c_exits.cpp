// SA-64 Audit Tool 1: Exhaustive Clean-Room (clean_chess.hpp) Pre-D Exit Enumeration
// for ALL Q/B + C geometries (51 omitted reserved + 27x2 unreserved corner-trapped + 6 locked traps),
// verifying 100% of ALL legal tag-preserving non-capture exits (for BOTH I-preD and III-preD C+Q/B!).
//
// Also checks:
//   - Every pre-D knight check across all frames (MATE_0CASTLE vs FORCED_3RD_CAP vs pre-D Ke1<->Kd1 escape).
//   - Zero unexpected slider/king/rook/O-O-O/EP exits.
//   - Exact 1-to-1 coverage of all legal O-O exits (29 B*2 cases), all other-pawn D pushes (locked_castling),
//     all displaced-pawn advances Y->Y+-8 (qxp wide / Mode 3), and enumerates ALL Nh8-f7 / Nh1-f2 unlock exits!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

using B = uint64_t;
static inline B bit(int s) { return B(1) << s; }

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
static bool is_opening_step(int tu, int tl, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int t_side = T ? tl : tu;
    return (abs(d_push - S) == 8) && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
}

struct CaseSpec {
    int mode; // 0 = 51 omitted reserved, 1 = 27x2 corner-trapped, 2 = 6 locked traps
    char kind;
    int tu, tl;
    int X, Y;
    int C, z; // C = -1 for mode 0
};

static string mv_str(Move m) { return square_name(m.from) + square_name(m.to); }

int main() {
    struct Tag { char kind; int tu, tl; };
    vector<Tag> tags = {
        {'Q',0,1}, {'Q',0,2}, {'Q',1,0}, {'Q',1,1}, {'Q',1,2}, {'Q',2,0}, {'Q',2,1}, {'Q',2,2},
        {'B',0,2}, {'B',1,2}, {'B',2,2}
    };

    vector<CaseSpec> cases;
    int n_m0 = 0, n_m1 = 0, n_m2 = 0;
    for (auto t : tags) {
        // 51 omitted reserved home diagonals
        if (t.tl == 1) { cases.push_back({0, t.kind, t.tu, t.tl, 8, 17, -1, -1}); n_m0++; }
        if (t.tl == 2) { cases.push_back({0, t.kind, t.tu, t.tl, 15, 22, -1, -1}); n_m0++; }
        if (t.tl != 0) {
            cases.push_back({0, t.kind, t.tu, t.tl, 13, 20, -1, -1}); n_m0++;
            cases.push_back({0, t.kind, t.tu, t.tl, 13, 22, -1, -1}); n_m0++;
        }
        if (t.tu == 1) { cases.push_back({0, t.kind, t.tu, t.tl, 48, 41, -1, -1}); n_m0++; }
        if (t.tu == 2) { cases.push_back({0, t.kind, t.tu, t.tl, 55, 46, -1, -1}); n_m0++; }
        if (t.tu != 0) {
            cases.push_back({0, t.kind, t.tu, t.tl, 53, 44, -1, -1}); n_m0++;
            cases.push_back({0, t.kind, t.tu, t.tl, 53, 46, -1, -1}); n_m0++;
        }
        // 27x2 unreserved corner-trapped home edges
        struct Edge { int X, Y, C, rside, rval; };
        vector<Edge> edges = {{8,17,0,1,1}, {15,22,7,1,2}, {48,41,56,0,1}, {55,46,63,0,2}};
        for (auto e : edges) {
            bool res = (e.rside == 0) ? (t.tu == e.rval) : (t.tl == e.rval);
            if (res) continue;
            for (int z : {0, 1}) { cases.push_back({1, t.kind, t.tu, t.tl, e.X, e.Y, e.C, z}); n_m1++; }
        }
        // 6 locked traps
        if (t.kind == 'Q' && t.tl == 2) { cases.push_back({2, t.kind, t.tu, t.tl, 10, 17, 0, 0}); n_m2++; }
        if (t.kind == 'B' && t.tl == 2) { cases.push_back({2, t.kind, t.tu, t.tl, 14, 23, 6, 0}); n_m2++; }
    }
    assert(n_m0 == 51 && n_m1 == 54 && n_m2 == 6);
    cout << "Auditing " << cases.size() << " Q/B + C pre-D cases (" << n_m0 << " M0, " << n_m1 << " M1, " << n_m2 << " M2)...\n" << flush;

    // Build exact set of covered (mode, kind, tu, tl, X, Y, C, z) in close_b2_oo_pxn_v2.cpp
    set<tuple<int, char, int, int, int, int, int, int>> b2_oo_covered;
    for (int res : {0, 1, 2}) {
        b2_oo_covered.insert({0, 'B', res, 2, 15, 22, -1, -1});
        b2_oo_covered.insert({0, 'B', res, 2, 13, 20, -1, -1});
        b2_oo_covered.insert({0, 'B', res, 2, 13, 22, -1, -1});
        if (res == 1) {
            b2_oo_covered.insert({0, 'B', res, 2, 48, 41, -1, -1});
            b2_oo_covered.insert({0, 'B', res, 2, 53, 44, -1, -1});
            b2_oo_covered.insert({0, 'B', res, 2, 53, 46, -1, -1});
        } else if (res == 2) {
            b2_oo_covered.insert({0, 'B', res, 2, 55, 46, -1, -1});
            b2_oo_covered.insert({0, 'B', res, 2, 53, 44, -1, -1});
            b2_oo_covered.insert({0, 'B', res, 2, 53, 46, -1, -1});
        }
        for (int z : {0, 1}) b2_oo_covered.insert({1, 'B', res, 2, 8, 17, 0, z});
        if (res != 1) for (int z : {0, 1}) b2_oo_covered.insert({1, 'B', res, 2, 48, 41, 56, z});
        if (res != 2) for (int z : {0, 1}) b2_oo_covered.insert({1, 'B', res, 2, 55, 46, 63, z});
    }
    assert(b2_oo_covered.size() == 29);

    long long tot_frames = 0;
    long long cnt_slider_checks = 0;
    long long cnt_pre_stay = 0;
    long long cnt_exit_oo = 0, cnt_exit_oo_uncov = 0;
    long long cnt_exit_d_other = 0, cnt_exit_d_other_uncov = 0;
    long long cnt_exit_d_disp = 0, cnt_exit_d_disp_uncov = 0;
    long long cnt_exit_unlock = 0;
    long long cnt_exit_unexpected = 0;
    long long cnt_kn_checks_tested = 0, cnt_kn_mates = 0, cnt_kn_forced3 = 0, cnt_kn_escape_pred = 0, cnt_kn_escape_bad = 0;
    set<tuple<char, int, int, int, int, int, int, int>> unlock_cases_seen;

    vector<Move> moves, reps;
    for (const auto& cs : cases) {
        bool is_q = (cs.kind == 'Q');
        bool allow_kd1 = is_q && (cs.tl == 0);
        bool allow_fu = (cs.tu != 0);
        bool allow_fl = (cs.tl != 0);
        int A = (cs.Y < 32) ? 1 : 0;
        int x_wing = -1;
        for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) == cs.X) x_wing = j;

        for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
        for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
        for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
        for (int r0 = 0; r0 < 625; r0++) {
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            if (cs.tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
            if (cs.tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
            if (cs.tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
            if (cs.tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
            if (cs.mode == 0) {
                if (x_wing >= 0 && dv[x_wing] != 2) continue;
                if (fu && cs.X == 53) continue;
                if (fl && cs.X == 13) continue;
            } else if (cs.mode == 1) {
                if (dv[x_wing] != 3) continue;
            } else {
                if (cs.C == 0 && (dv[2] == 0 || dv[2] == 2)) continue;
                if (cs.C == 6 && (dv[3] == 1 || dv[3] == 3)) continue;
                if (cs.Y == 23 && dv[3] >= 2) continue;
            }

            Position pos = Position::empty();
            int lking = is_q ? (4 - kd1) : 4;
            pos.put_piece(lking, WHITE, KING);
            pos.put_piece(60, BLACK, KING);
            pos.put_piece(2, WHITE, BISHOP);
            if (is_q) pos.put_piece(5, WHITE, BISHOP);
            else pos.put_piece(3, WHITE, QUEEN);
            pos.put_piece(58, BLACK, BISHOP);
            pos.put_piece(59, BLACK, QUEEN);
            pos.put_piece(61, BLACK, BISHOP);
            if (cs.C >= 0) pos.put_piece(cs.C, cs.z ? WHITE : BLACK, KNIGHT);

            for (int f = 0; f < 8; f++) {
                int wsq = 8 + f, bsq = 48 + f;
                if (wsq != cs.X) pos.put_piece(wsq, WHITE, PAWN);
                if (bsq != cs.X) pos.put_piece(bsq, BLACK, PAWN);
            }
            pos.put_piece(cs.Y, A ? WHITE : BLACK, PAWN);
            for (int j = 0; j < 4; j++) {
                if (j == x_wing) continue;
                if (dv[j] >= 2) {
                    int fr = HOME[j] ^ 8, to = HOME[j] ^ 16;
                    Color col = (j >= 2) ? WHITE : BLACK;
                    assert(pos.has_piece(fr) && pos.piece_type_at(fr) == PAWN && pos.color_at(fr) == col && !pos.has_piece(to));
                    pos.remove_piece(fr);
                    pos.put_piece(to, col, PAWN);
                }
            }
            if (fu) { pos.remove_piece(53); pos.put_piece(45, BLACK, PAWN); }
            if (fl) { pos.remove_piece(13); pos.put_piece(21, WHITE, PAWN); }
            for (int j = 0; j < 4; j++) {
                int rq = rook_sq(j, dv[j]);
                assert(!pos.has_piece(rq));
                pos.put_piece(rq, (j >= 2) ? WHITE : BLACK, ROOK);
            }
            pos.castling = req_cr(cs.tu, cs.tl);
            pos.ep_square = NO_SQ;
            tot_frames++;

            if (pos.is_square_attacked(lking, BLACK) || pos.is_square_attacked(60, WHITE)) {
                cnt_slider_checks++;
                cout << "SLIDER CHECK in " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << "x" << square_name(cs.Y) << "!\n";
                continue;
            }

            for (int turn = 0; turn < 2; turn++) {
                pos.turn = turn ? WHITE : BLACK;
                pos.generate_legal_moves(moves);
                for (Move m : moves) {
                    int fr = m.from, to = m.to;
                    if (pos.is_capture(m)) continue; // 3rd capture -> 29 men
                    Position q = pos.make_move_unchecked(m);
                    bool is_cast = pos.is_castling(m);
                    if (!is_cast && (q.castling & pos.castling) != pos.castling) continue;

                    PieceType pt = pos.piece_type_at(fr);
                    if (is_cast) {
                        assert(fr == 4 && to == 6 && !is_q && cs.tl == 2);
                        cnt_exit_oo++;
                        if (!b2_oo_covered.count({cs.mode, cs.kind, cs.tu, cs.tl, cs.X, cs.Y, cs.C, cs.z})) {
                            cnt_exit_oo_uncov++;
                            cout << "UNCOVERED O-O: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << "x" << square_name(cs.Y)
                                 << " C=" << cs.C << " z=" << cs.z << "\n";
                        }
                    } else if (pt == KING) {
                        if (allow_kd1 && ((fr == 4 && to == 3) || (fr == 3 && to == 4))) {
                            cnt_pre_stay++;
                        } else {
                            cnt_exit_unexpected++;
                            cout << "UNEXPECTED KING MOVE: " << cs.kind << cs.tu << cs.tl << " " << mv_str(m) << "\n";
                        }
                    } else if (pt == ROOK) {
                        bool ok_r = false;
                        for (int j = 0; j < 4; j++) {
                            int h = HOME[j];
                            if ((fr == h || fr == (h^1) || fr == (h^8)) && (to == h || to == (h^1) || to == (h^8))) ok_r = true;
                        }
                        if (ok_r) cnt_pre_stay++;
                        else {
                            cnt_exit_unexpected++;
                            cout << "UNEXPECTED ROOK MOVE: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << "x" << square_name(cs.Y)
                                 << " " << mv_str(m) << "\n";
                        }
                    } else if (pt == KNIGHT) {
                        assert(fr == cs.C);
                        if (q.in_check()) {
                            q.generate_legal_moves(reps);
                            if (reps.empty()) {
                                cnt_kn_mates++;
                            } else {
                                bool has_quiet_tag = false;
                                for (Move rm : reps) {
                                    if (q.is_capture(rm)) continue;
                                    Position q2 = q.make_move_unchecked(rm);
                                    if ((q2.castling & q.castling) == q.castling || q.is_castling(rm)) {
                                        has_quiet_tag = true;
                                        break;
                                    }
                                }
                                if (!has_quiet_tag) cnt_kn_forced3++;
                                else {
                                    cnt_exit_unexpected++;
                                    cout << "UNEXPECTED CHECKING TRAPPED-KNIGHT ESCAPE: " << cs.kind << cs.tu << cs.tl
                                         << " " << square_name(cs.X) << "x" << square_name(cs.Y) << " C=" << square_name(cs.C)
                                         << " z=" << cs.z << " " << mv_str(m) << "\n";
                                }
                            }
                        } else {
                            cnt_exit_unlock++;
                            unlock_cases_seen.insert({cs.kind, cs.tu, cs.tl, cs.X, cs.Y, cs.C, cs.z, to});
                        }
                    } else if (pt == PAWN) {
                        if (fr == cs.Y) {
                            assert(to == cs.Y + (A ? 8 : -8));
                            cnt_exit_d_disp++;
                            bool cov = false;
                            if (cs.mode == 2) cov = true;
                            else {
                                if (cs.X == 8 || cs.X == 15 || cs.X == 48 || cs.X == 55) cov = true;
                                else if (cs.X == 13 && cs.tl != 0) cov = true;
                                else if (cs.X == 53 && cs.tu != 0) cov = true;
                            }
                            if (!cov) {
                                cnt_exit_d_disp_uncov++;
                                cout << "UNCOVERED DISP PUSH: " << cs.kind << cs.tu << cs.tl << " " << mv_str(m) << "\n";
                            }
                        } else if (is_opening_step(cs.tu, cs.tl, to) && abs(to - fr) == 8) {
                            cnt_pre_stay++;
                        } else {
                            cnt_exit_d_other++;
                            int S = ((to < 32) ? 8 : 48) + to % 8;
                            int blk_S = A ? (cs.Y - 8) : (cs.Y + 8);
                            bool cov = (!is_opening_step(cs.tu, cs.tl, to) && S != cs.X && S != blk_S);
                            if (!cov) {
                                cnt_exit_d_other_uncov++;
                                cout << "UNCOVERED D PUSH: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << "x" << square_name(cs.Y)
                                     << " " << mv_str(m) << "\n";
                            }
                        }
                    } else {
                        cnt_exit_unexpected++;
                        cout << "UNEXPECTED SLIDER MOVE: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << "x" << square_name(cs.Y)
                             << " " << mv_str(m) << "\n";
                    }
                }
            }

            // Test EVERY single-knight check against BOTH kings inside pre-D!
            for (int chk_side = 0; chk_side < 2; chk_side++) {
                int ksq = (chk_side == 0) ? lking : 60;
                for (int nsq = 0; nsq < 64; nsq++) {
                    if (abs(nsq/8 - ksq/8) * abs(nsq%8 - ksq%8) != 2) continue;
                    if (pos.has_piece(nsq)) continue;
                    Position pchk = pos;
                    pchk.put_piece(nsq, chk_side ? WHITE : BLACK, KNIGHT);
                    pchk.turn = chk_side ? BLACK : WHITE;
                    assert(pchk.in_check());
                    cnt_kn_checks_tested++;
                    pchk.generate_legal_moves(reps);
                    if (reps.empty()) {
                        cnt_kn_mates++;
                        continue;
                    }
                    bool has_quiet_nonpred = false, has_quiet_pred = false;
                    for (Move rm : reps) {
                        if (pchk.is_capture(rm)) continue;
                        Position q = pchk.make_move_unchecked(rm);
                        if ((q.castling & pchk.castling) != pchk.castling) continue;
                        int fr = rm.from, to = rm.to;
                        if (pchk.piece_type_at(fr) == KING && allow_kd1 && ((fr == 4 && to == 3) || (fr == 3 && to == 4))) {
                            has_quiet_pred = true;
                        } else {
                            has_quiet_nonpred = true;
                            cout << "UNEXPECTED KNIGHT-CHECK QUIET ESCAPE: " << cs.kind << cs.tu << cs.tl
                                 << " " << square_name(cs.X) << "x" << square_name(cs.Y) << " N@" << square_name(nsq)
                                 << " reply=" << mv_str(rm) << "\n";
                        }
                    }
                    if (has_quiet_nonpred) cnt_kn_escape_bad++;
                    else if (has_quiet_pred) cnt_kn_escape_pred++;
                    else cnt_kn_forced3++;
                }
            }
        }
    }

    cout << "\n==================== AUDIT SUMMARY ====================\n";
    cout << "Total pre-D frames audited:      " << tot_frames << "\n";
    cout << "Slider/pawn checks in pre-D:     " << cnt_slider_checks << "\n";
    cout << "Moves staying inside pre-D:      " << cnt_pre_stay << "\n";
    cout << "Exit O-O (total / uncovered):    " << cnt_exit_oo << " / " << cnt_exit_oo_uncov << "\n";
    cout << "Exit D other (total / uncov):    " << cnt_exit_d_other << " / " << cnt_exit_d_other_uncov << "\n";
    cout << "Exit D displaced (tot / uncov):  " << cnt_exit_d_disp << " / " << cnt_exit_d_disp_uncov << "\n";
    cout << "Exit QUIET UNLOCK (Nh8f7/Nh1f2): " << cnt_exit_unlock << " (" << unlock_cases_seen.size() << " distinct cases!)\n";
    cout << "UNEXPECTED EXITS:                " << cnt_exit_unexpected << "\n";
    cout << "Knight checks tested:            " << cnt_kn_checks_tested
         << " (0-castle mates=" << cnt_kn_mates << ", forced3=" << cnt_kn_forced3
         << ", preD_Kd1=" << cnt_kn_escape_pred << ", BAD=" << cnt_kn_escape_bad << ")\n";
    cout << "\nDistinct QUIET UNLOCK cases found:\n";
    for (auto [k, tu, tl, X, Y, C, z, to] : unlock_cases_seen) {
        cout << "  " << k << tu << tl << " " << square_name(X) << "x" << square_name(Y)
             << " C=" << square_name(C) << " z=" << z << " (" << (z ? "White" : "Black") << ") -> " << square_name(to)
             << " (post-unlock turn=" << (1 - z) << ")\n";
    }
    cout << "=======================================================\n";
    assert(cnt_slider_checks == 0 && cnt_exit_oo_uncov == 0 && cnt_exit_d_other_uncov == 0
           && cnt_exit_d_disp_uncov == 0 && cnt_exit_unexpected == 0 && cnt_kn_escape_bad == 0);
    return 0;
}
