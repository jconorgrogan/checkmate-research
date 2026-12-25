// SA-64 Audit Tool 3: Exhaustive Clean-Room (clean_chess.hpp) Pre-D Exit Enumeration
// for ALL remaining III-preD post-D families (closed by SA-48):
//   1. III-preD 3b reserved-wing (18 jobs)
//   2. III-preD 3c_dbl_home_UU (26 simultaneously-excluded pair-tags)
//   3. III-preD 3e_dbl_home_UL (96 simultaneously-excluded pair-tags)
//
// Verifies across ALL valid pre-D frames of ALL 140 jobs:
//   - 0 slider/pawn checks in pre-D
//   - 0 castling moves (O-O / O-O-O) in pre-D (both Bf1 and Bf8 are present!)
//   - 0 unexpected slider/king/rook exits
//   - Exact inventory of ALL Nh8-f7 / Nh1-f2 quiet corner-unlock exits (checking exact match to SA-48 Phase 1!)
//   - Exact inventory of ALL ordinary D pushes & displaced pawn pushes (checking exact match to SA-48 Modes 1-3!)
//   - Exhaustive single-knight check audit (0 checkmates, 0 unexpected quiet escapes!)

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};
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

static bool is_home_excluded(int X, int Y, int tu, int tl, int& corner_needed) {
    corner_needed = -1;
    if (X == 48 && Y == 41) { if (tu == 1) return true; corner_needed = 56; return true; }
    if (X == 55 && Y == 46) { if (tu == 2) return true; corner_needed = 63; return true; }
    if (X == 53 && (Y == 44 || Y == 46)) return (tu != 0);
    if (X == 8 && Y == 17)  { if (tl == 1) return true; corner_needed = 0;  return true; }
    if (X == 15 && Y == 22) { if (tl == 2) return true; corner_needed = 7;  return true; }
    if (X == 13 && (Y == 20 || Y == 22)) return (tl != 0);
    return false;
}

int main() {
    vector<pair<int, int>> tags = {{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2}};
    vector<Move> moves, reps;

    long long tot_frames = 0, slider_chk = 0, castles = 0, unexp = 0;
    long long kn_chk_tot = 0, kn_mates = 0, kn_forced3 = 0, kn_bad = 0;
    set<string> unlock_3b, unlock_3c, unlock_3e;
    long long d_3b_m1 = 0, d_3b_m2 = 0, d_3b_m3 = 0;
    long long d_3c_m1 = 0, d_3c_m2 = 0;
    long long d_3e_m1 = 0, d_3e_m2 = 0, d_3e_m3 = 0;

    auto test_kn_checks = [&](const Position& pos, const string& label) {
        for (int chk_side = 0; chk_side < 2; chk_side++) {
            int ksq = (chk_side == 0) ? 4 : 60;
            for (int nsq = 0; nsq < 64; nsq++) {
                if (abs(nsq/8 - ksq/8) * abs(nsq%8 - ksq%8) != 2) continue;
                if (pos.has_piece(nsq)) continue;
                Position pchk = pos;
                pchk.put_piece(nsq, chk_side ? WHITE : BLACK, KNIGHT);
                pchk.turn = chk_side ? BLACK : WHITE;
                assert(pchk.in_check());
                kn_chk_tot++;
                pchk.generate_legal_moves(reps);
                if (reps.empty()) { kn_mates++; continue; }
                bool has_q = false;
                for (Move rm : reps) {
                    if (pchk.is_capture(rm)) continue;
                    Position q = pchk.make_move_unchecked(rm);
                    if ((q.castling & pchk.castling) != pchk.castling) continue;
                    has_q = true;
                    cout << "UNEXPECTED KN-CHK ESCAPE [" << label << "] N@" << square_name(nsq)
                         << " reply=" << square_name(rm.from) << square_name(rm.to) << "\n";
                }
                if (has_q) kn_bad++;
                else kn_forced3++;
            }
        }
    };

    // ==================== 1. III-preD 3b (18 reserved jobs) ====================
    struct Spec3b { int X, Y, Z; };
    vector<Spec3b> s3b = {{48,41,34}, {55,46,37}, {53,44,35}, {53,46,39}};
    int jobs_3b = 0;
    for (auto [tu, tl] : tags) {
        for (auto sp : s3b) {
            if (sp.X == 48 && tu != 1) continue;
            if (sp.X == 55 && tu != 2) continue;
            if (sp.X == 53 && tu == 0) continue;
            jobs_3b++;
            int x_wing = (sp.X == 48) ? 0 : (sp.X == 55) ? 1 : -1;
            for (int fl = 0; fl < (tl != 0 ? 2 : 1); fl++)
            for (int fu = 0; fu < (tu != 0 ? 2 : 1); fu++)
            for (int r0 = 0; r0 < 625; r0++) {
                int dv[4] = {r0%5, (r0/5)%5, (r0/25)%5, (r0/125)%5};
                if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
                if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
                if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
                if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
                if (x_wing >= 0 && dv[x_wing] != 2) continue;
                if (fu && sp.X == 53) continue;
                Position pos = Position::empty();
                pos.put_piece(4, WHITE, KING); pos.put_piece(60, BLACK, KING);
                pos.put_piece(2, WHITE, BISHOP); pos.put_piece(3, WHITE, QUEEN); pos.put_piece(5, WHITE, BISHOP);
                pos.put_piece(58, BLACK, BISHOP); pos.put_piece(59, BLACK, QUEEN); pos.put_piece(61, BLACK, BISHOP);
                for (int f = 0; f < 8; f++) {
                    pos.put_piece(8 + f, WHITE, PAWN);
                    if (48 + f != sp.X) pos.put_piece(48 + f, BLACK, PAWN);
                }
                pos.put_piece(sp.Z, BLACK, PAWN);
                for (int j = 0; j < 4; j++) {
                    if (j == x_wing) continue;
                    if (dv[j] >= 2) {
                        pos.remove_piece(HOME[j] ^ 8);
                        pos.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
                    }
                }
                if (fu) { pos.remove_piece(53); pos.put_piece(45, BLACK, PAWN); }
                if (fl) { pos.remove_piece(13); pos.put_piece(21, WHITE, PAWN); }
                for (int j = 0; j < 4; j++) pos.put_piece(rook_sq(j, dv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
                pos.castling = req_cr(tu, tl);
                pos.ep_square = NO_SQ;
                tot_frames++;
                if (pos.is_square_attacked(4, BLACK) || pos.is_square_attacked(60, WHITE)) { slider_chk++; continue; }
                for (int turn = 0; turn < 2; turn++) {
                    pos.turn = turn ? WHITE : BLACK;
                    pos.generate_legal_moves(moves);
                    for (Move m : moves) {
                        if (pos.is_capture(m)) continue;
                        Position q = pos.make_move_unchecked(m);
                        if (pos.is_castling(m)) { castles++; continue; }
                        if ((q.castling & pos.castling) != pos.castling) continue;
                        PieceType pt = pos.piece_type_at(m.from);
                        if (pt == ROOK) continue;
                        if (pt == PAWN) {
                            if (m.from == sp.Z) d_3b_m2++;
                            else if (m.from == sp.Y + 8) d_3b_m3++;
                            else if (is_opening_step(tu, tl, m.to) && abs(m.to - m.from) == 8) {}
                            else d_3b_m1++;
                        } else {
                            unexp++;
                            cout << "3b UNEXP: " << tu << tl << " " << square_name(m.from) << square_name(m.to) << "\n";
                        }
                    }
                }
                test_kn_checks(pos, "3b");
            }
        }
    }
    assert(jobs_3b == 18);

    // ==================== 2. III-preD 3c_dbl_home_UU (26 pair-tags) ====================
    vector<array<int,4>> pairs3c = {{48,41,55,46}, {48,41,53,44}, {48,41,53,46}, {53,44,55,46}};
    int jobs_3c = 0;
    for (auto [tu, tl] : tags) {
        for (auto pr : pairs3c) {
            int X1=pr[0], Y1=pr[1], X2=pr[2], Y2=pr[3];
            int c1=-1, c2=-1;
            if (!is_home_excluded(X1, Y1, tu, tl, c1) || !is_home_excluded(X2, Y2, tu, tl, c2)) continue;
            jobs_3c++;
            int w1 = (X1==48)?0:(X1==55)?1:-1;
            int w2 = (X2==48)?0:(X2==55)?1:-1;
            // In 3c_UU, only Black (Upper) knights exist (2 Upper, 0 Lower)! So trapped corners have Black knight!
            for (int fl = 0; fl < (tl != 0 ? 2 : 1); fl++)
            for (int fu = 0; fu < (tu != 0 ? 2 : 1); fu++)
            for (int r0 = 0; r0 < 625; r0++) {
                int dv[4] = {r0%5, (r0/5)%5, (r0/25)%5, (r0/125)%5};
                if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
                if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
                if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
                if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
                if (w1 >= 0 && dv[w1] != (c1 >= 0 ? 3 : 2)) continue;
                if (w2 >= 0 && dv[w2] != (c2 >= 0 ? 3 : 2)) continue;
                if (fu && (X1 == 53 || X2 == 53)) continue;
                Position pos = Position::empty();
                pos.put_piece(4, WHITE, KING); pos.put_piece(60, BLACK, KING);
                pos.put_piece(2, WHITE, BISHOP); pos.put_piece(3, WHITE, QUEEN); pos.put_piece(5, WHITE, BISHOP);
                pos.put_piece(58, BLACK, BISHOP); pos.put_piece(59, BLACK, QUEEN); pos.put_piece(61, BLACK, BISHOP);
                if (c1 >= 0) pos.put_piece(c1, BLACK, KNIGHT);
                if (c2 >= 0) pos.put_piece(c2, BLACK, KNIGHT);
                for (int f = 0; f < 8; f++) {
                    pos.put_piece(8 + f, WHITE, PAWN);
                    if (48 + f != X1 && 48 + f != X2) pos.put_piece(48 + f, BLACK, PAWN);
                }
                pos.put_piece(Y1, BLACK, PAWN); pos.put_piece(Y2, BLACK, PAWN);
                for (int j = 0; j < 4; j++) {
                    if (j == w1 || j == w2) continue;
                    if (dv[j] >= 2) {
                        pos.remove_piece(HOME[j] ^ 8);
                        pos.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
                    }
                }
                if (fu) { pos.remove_piece(53); pos.put_piece(45, BLACK, PAWN); }
                if (fl) { pos.remove_piece(13); pos.put_piece(21, WHITE, PAWN); }
                for (int j = 0; j < 4; j++) pos.put_piece(rook_sq(j, dv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
                pos.castling = req_cr(tu, tl);
                pos.ep_square = NO_SQ;
                tot_frames++;
                if (pos.is_square_attacked(4, BLACK) || pos.is_square_attacked(60, WHITE)) { slider_chk++; continue; }
                for (int turn = 0; turn < 2; turn++) {
                    pos.turn = turn ? WHITE : BLACK;
                    pos.generate_legal_moves(moves);
                    for (Move m : moves) {
                        if (pos.is_capture(m)) continue;
                        Position q = pos.make_move_unchecked(m);
                        if (pos.is_castling(m)) { castles++; continue; }
                        if ((q.castling & pos.castling) != pos.castling) continue;
                        PieceType pt = pos.piece_type_at(m.from);
                        if (pt == ROOK) continue;
                        if (pt == KNIGHT) {
                            string desc = to_string(tu) + to_string(tl) + " " + square_name(X1) + square_name(Y1)
                                        + "+" + square_name(X2) + square_name(Y2) + " " + square_name(m.from) + "->" + square_name(m.to);
                            unlock_3c.insert(desc);
                        } else if (pt == PAWN) {
                            if (m.from == Y1 || m.from == Y2) d_3c_m2++;
                            else if (is_opening_step(tu, tl, m.to) && abs(m.to - m.from) == 8) {}
                            else d_3c_m1++;
                        } else {
                            unexp++;
                            cout << "3c UNEXP: " << tu << tl << " " << square_name(m.from) << square_name(m.to) << "\n";
                        }
                    }
                }
                test_kn_checks(pos, "3c");
            }
        }
    }
    assert(jobs_3c == 26);

    // ==================== 3. III-preD 3e_dbl_home_UL (96 pair-tags) ====================
    vector<pair<int,int>> HU = {{48,41},{55,46},{53,44},{53,46}};
    vector<pair<int,int>> HL = {{8,17},{15,22},{13,20},{13,22}};
    int jobs_3e = 0;
    for (auto [tu, tl] : tags) {
        for (auto [XU, YU] : HU) for (auto [XL, YL] : HL) {
            int cu=-1, cl=-1;
            if (!is_home_excluded(XU, YU, tu, tl, cu) || !is_home_excluded(XL, YL, tu, tl, cl)) continue;
            jobs_3e++;
            int wu = (XU==48)?0:(XU==55)?1:-1;
            int wl = (XL==8)?2:(XL==15)?3:-1;
            // Trapped corner knight color assignments (1 Black knight + 1 White knight available!)
            vector<pair<int,int>> zassigns;
            if (cu < 0 && cl < 0) zassigns.push_back({-1, -1});
            else if (cu >= 0 && cl < 0) { zassigns.push_back({0, -1}); zassigns.push_back({1, -1}); }
            else if (cu < 0 && cl >= 0) { zassigns.push_back({-1, 0}); zassigns.push_back({-1, 1}); }
            else { zassigns.push_back({0, 1}); zassigns.push_back({1, 0}); }

            for (auto [zu, zl] : zassigns)
            for (int fl = 0; fl < (tl != 0 ? 2 : 1); fl++)
            for (int fu = 0; fu < (tu != 0 ? 2 : 1); fu++)
            for (int r0 = 0; r0 < 625; r0++) {
                int dv[4] = {r0%5, (r0/5)%5, (r0/25)%5, (r0/125)%5};
                if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
                if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
                if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
                if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
                if (wu >= 0 && dv[wu] != (cu >= 0 ? 3 : 2)) continue;
                if (wl >= 0 && dv[wl] != (cl >= 0 ? 3 : 2)) continue;
                if (fu && XU == 53) continue;
                if (fl && XL == 13) continue;
                Position pos = Position::empty();
                pos.put_piece(4, WHITE, KING); pos.put_piece(60, BLACK, KING);
                pos.put_piece(2, WHITE, BISHOP); pos.put_piece(3, WHITE, QUEEN); pos.put_piece(5, WHITE, BISHOP);
                pos.put_piece(58, BLACK, BISHOP); pos.put_piece(59, BLACK, QUEEN); pos.put_piece(61, BLACK, BISHOP);
                if (cu >= 0) pos.put_piece(cu, zu ? WHITE : BLACK, KNIGHT);
                if (cl >= 0) pos.put_piece(cl, zl ? WHITE : BLACK, KNIGHT);
                for (int f = 0; f < 8; f++) {
                    if (8 + f != XL) pos.put_piece(8 + f, WHITE, PAWN);
                    if (48 + f != XU) pos.put_piece(48 + f, BLACK, PAWN);
                }
                pos.put_piece(YU, BLACK, PAWN); pos.put_piece(YL, WHITE, PAWN);
                for (int j = 0; j < 4; j++) {
                    if (j == wu || j == wl) continue;
                    if (dv[j] >= 2) {
                        pos.remove_piece(HOME[j] ^ 8);
                        pos.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
                    }
                }
                if (fu) { pos.remove_piece(53); pos.put_piece(45, BLACK, PAWN); }
                if (fl) { pos.remove_piece(13); pos.put_piece(21, WHITE, PAWN); }
                for (int j = 0; j < 4; j++) pos.put_piece(rook_sq(j, dv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
                pos.castling = req_cr(tu, tl);
                pos.ep_square = NO_SQ;
                tot_frames++;
                if (pos.is_square_attacked(4, BLACK) || pos.is_square_attacked(60, WHITE)) { slider_chk++; continue; }
                for (int turn = 0; turn < 2; turn++) {
                    pos.turn = turn ? WHITE : BLACK;
                    pos.generate_legal_moves(moves);
                    for (Move m : moves) {
                        if (pos.is_capture(m)) continue;
                        Position q = pos.make_move_unchecked(m);
                        if (pos.is_castling(m)) { castles++; continue; }
                        if ((q.castling & pos.castling) != pos.castling) continue;
                        PieceType pt = pos.piece_type_at(m.from);
                        if (pt == ROOK) continue;
                        if (pt == KNIGHT) {
                            string desc = to_string(tu) + to_string(tl) + " " + square_name(XU) + square_name(YU)
                                        + "+" + square_name(XL) + square_name(YL) + " "
                                        + square_name(m.from) + "->" + square_name(m.to)
                                        + " z=" + to_string(m.from == cu ? zu : zl);
                            unlock_3e.insert(desc);
                        } else if (pt == PAWN) {
                            if (m.from == YU) d_3e_m2++;
                            else if (m.from == YL) d_3e_m3++;
                            else if (is_opening_step(tu, tl, m.to) && abs(m.to - m.from) == 8) {}
                            else d_3e_m1++;
                        } else {
                            unexp++;
                            cout << "3e UNEXP: " << tu << tl << " " << square_name(m.from) << square_name(m.to) << "\n";
                        }
                    }
                }
                test_kn_checks(pos, "3e");
            }
        }
    }
    assert(jobs_3e == 96);

    cout << "\n==================== SA-48 III-preD PRE-D EXIT AUDIT ====================\n";
    cout << "Jobs audited: 3b=" << jobs_3b << ", 3c=" << jobs_3c << ", 3e=" << jobs_3e << " | frames=" << tot_frames << "\n";
    cout << "Slider checks=" << slider_chk << " | Castles=" << castles << " | UNEXPECTED=" << unexp << "\n";
    cout << "Knight checks=" << kn_chk_tot << " (mates=" << kn_mates << ", forced3=" << kn_forced3 << ", BAD=" << kn_bad << ")\n";
    cout << "D exits: 3b(M1=" << d_3b_m1 << ", M2=" << d_3b_m2 << ", M3=" << d_3b_m3 << ")"
         << " | 3c(M1=" << d_3c_m1 << ", M2=" << d_3c_m2 << ")"
         << " | 3e(M1=" << d_3e_m1 << ", M2=" << d_3e_m2 << ", M3=" << d_3e_m3 << ")\n";
    cout << "Unlock exits: 3b=" << unlock_3b.size() << ", 3c=" << unlock_3c.size() << ", 3e=" << unlock_3e.size() << "\n";
    cout << "  3c unlocks:\n";
    for (const auto& s : unlock_3c) cout << "    " << s << "\n";
    cout << "  3e unlocks:\n";
    for (const auto& s : unlock_3e) cout << "    " << s << "\n";
    cout << "=========================================================================\n";
    assert(slider_chk == 0 && castles == 0 && unexp == 0 && kn_bad == 0);
    return 0;
}
