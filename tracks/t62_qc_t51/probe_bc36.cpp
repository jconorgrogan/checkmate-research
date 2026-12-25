// SA-62 Cold Adversarial Clean-Room Probe for bc36 (Checkmate-47)
// Uses ONLY clean_chess.hpp!
// Tests:
//  1. BUG BC36-A: Quiet castling O-O-O (e8c8) on ALL 8 tag=12 boards (idx=20..27) + unlocking wN on g8!
//  2. BUG BC36-B: Omitted b1 square on ALL 5 a3=1 mobile-wN boards (idx=16,17,19,14,15) for wQ, bQ, bB!
//  3. Differential random-walk fuzzer across ALL 36 bc36 boards comparing clean_chess.hpp legal quiet
//     moves against SA-51's fast/full6/full4 move generators!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

static uint8_t req_rights_of(const string &tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

int main() {
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
        assert(in.good());
        Row r;
        while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
        assert(rows.size() == 36);
    }

    cout << "=== PROBE 1: BUG BC36-A (Quiet O-O-O on ALL 8 tag=12 boards idx=20..27) ===\n";
    int ooo_broken = 0;
    for (int idx = 20; idx <= 27; idx++) {
        uint8_t cr = req_rights_of(rows[idx].tag);
        assert(cr == (CR_BQ | CR_WK));
        Position p = Position::from_fen(rows[idx].bfen + " b Kq - 0 1");
        assert(p.castling == cr);
        // Play quiet legal sequence vacating b8,c8,d8 and executing O-O-O (e8c8)!
        bool has_a6 = (p.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
        bool has_f6 = (p.pieces(BLACK, PAWN) & bb_sq(F6)) != 0;
        vector<string> seq;
        if (!has_a6) {
            // a6 is empty! Bc8-b7-a6, Qd8-c8-b7, O-O-O! (9 quiet plies)
            seq = {"c8b7", "d1c2", "b7a6", "c2d1", "d8c8", "d1c2", "c8b7", "c2d1", "e8c8"};
        } else {
            // a7 is empty (a7->a6 pushed)! Bc8-b7, Qd8-c8-b8-a7, O-O-O! (9 quiet plies)
            seq = {"c8b7", "d1c2", "d8c8", "c2d1", "c8b8", "d1c2", "b8a7", "c2d1", "e8c8"};
        }
        for (auto &u : seq) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m));
            assert(!p.is_capture(m) && p.piece_type_at(m.from) != PAWN);
            p = p.push(m);
        }
        assert(p.halfmove_clock == 9);
        assert(p.castling == CR_WK); // Black's O-O-O obligation satisfied, White's K still preserved!
        assert(p.king_square(BLACK) == C8);
        assert(p.piece_type_at(D8) == ROOK && p.color_at(D8) == BLACK);
        bool wn_free = false;
        if (!has_f6) {
            Move m_nf6 = Move::from_uci("g8f6");
            assert(p.is_legal(m_nf6) && !p.is_capture(m_nf6));
            Position p2 = p.push(m_nf6);
            assert(!p2.in_check(BLACK)); // NOT even check! wN is now completely mobile!
            assert(p2.halfmove_clock == 10);
            wn_free = true;
        }
        // Also check post-O-O-O bK and Rd8 mobility
        Position p3 = p.push(Move::from_uci("d1c2"));
        assert(p3.is_legal(Move::from_uci("c8b8"))); // bK moves freely!
        assert(p3.is_legal(Move::from_uci("d8e8"))); // Rd8 moves freely!
        cout << "  CONFIRMED O-O-O ESCAPE idx=" << idx << " i=" << rows[idx].row_i
             << " tag=12 a6=" << (int)has_a6 << " f6=" << (int)has_f6
             << " clk_after_OOO=9 bK=c8 Rd8_free=1 wN_unlocked=" << (int)wn_free << "\n";
        ooo_broken++;
    }
    cout << "  TOTAL tag=12 boards broken by omitted quiet O-O-O: " << ooo_broken << "/8\n\n";

    cout << "=== PROBE 2: BUG BC36-B (Omitted b1 on ALL 5 a3=1 mobile-wN boards idx=14,15,16,17,19) ===\n";
    for (int idx : {14, 15, 16, 17, 19}) {
        Position p = Position::from_fen(rows[idx].bfen + " b K - 0 1");
        assert((p.pieces(WHITE, PAWN) & bb_sq(A3)) != 0);
        assert(!p.has_piece(B1) && !p.has_piece(C2));
        bool has_a6 = (p.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;

        // Witness 1: wQ reaches b1 in 4 quiet plies!
        Position pw = p;
        string bmv1 = (idx == 14 || idx == 16) ? "a8b8" : (idx == 15 || idx == 17) ? "b8a8" : "a7b7";
        string bmv2 = (idx == 14 || idx == 16) ? "b8a8" : (idx == 15 || idx == 17) ? "a8b8" : "b7a7";
        for (auto &u : vector<string>{bmv1, "d1c2", bmv2, "c2b1"}) {
            Move m = Move::from_uci(u);
            assert(pw.is_legal(m) && !pw.is_capture(m) && pw.piece_type_at(m.from) != PAWN);
            pw = pw.push(m);
            assert(pw.castling == CR_WK);
        }
        assert(pw.piece_type_at(B1) == QUEEN && pw.color_at(B1) == WHITE && pw.halfmove_clock == 4);

        // Witness 2: bQ reaches b1!
        Position pq = p;
        // 1...c8b7 2.d1c2 d8c7 3.c2c3 c7c6? no c6 has pawn -> d8c7, c7b6? b7 has B -> a8b8, d8c8?
        // Easier: 1...c8b7 2.d1c2 d8d6? no d7 has pawn -> 1...c8b7 2.d1c2 d8c7 3.c2e2? no e2 has pawn ->
        // Use BFS in clean_chess to find shortest quiet path for bQ -> b1 and (if a6=0) bB -> b1!
        auto find_to_b1 = [&](PieceType pt, Color col) -> vector<string> {
            // Short randomized / targeted witness:
            if (pt == BISHOP && !has_a6) {
                // c8-b7-a6-d3-b1 (4 Black moves = 7 plies!)
                vector<string> s = {"c8b7", "d1c2", "b7a6", "c2c3", "a6d3", "c3d4", "d3b1"};
                Position t = p;
                for (auto &u : s) {
                    Move m = Move::from_uci(u);
                    assert(t.is_legal(m) && !t.is_capture(m) && t.piece_type_at(m.from) != PAWN);
                    t = t.push(m);
                    assert(t.castling == CR_WK);
                }
                assert(t.piece_type_at(B1) == BISHOP && t.color_at(B1) == BLACK);
                return s;
            }
            if (pt == QUEEN && col == BLACK) {
                // Path for bQ -> b1: free b7 via Bc8->b7->a8 (or a6), then d8->c8->b7->b6->b5->c4->d3->c2->b1!
                // Wait: on idx=14,16 (bR=a8): a8-b8, c8-b7, b7-a8 (or on a6=0: b7-a6), b8-b6, b6-b4, d8-c8-b7-b6-c5-d4-c3-c2-b1?
                // Even cleaner: bQ goes d8->c8->b7->b6->b5->c4->c2? c3 is empty, b5->c4->d3->c2->b1!
                // Note c6 has Black pawn, so c5->c2 is clear! Wait: b6->c5->d4->d3->c2->b1!
                vector<string> s;
                if (idx == 14 || idx == 16)
                    s = {"a8b8", "d1c2", "c8b7", "c2d3", "b7a8", "d3e4", "b8b6", "e4d3", "b6b4", "d3e4",
                         "d8c8", "e4d3", "c8b7", "d3e4", "b7b6", "e4d3", "b6c5", "d3e4", "c5c2", "e4d3", "c2b1"};
                else if (idx == 15 || idx == 17)
                    s = {"c8b7", "d1c2", "b7a8", "c2d3", "b8b6", "d3e4", "b6b4", "e4d3",
                         "d8c8", "d3e4", "c8b7", "e4d3", "b7b6", "d3e4", "b6c5", "e4d3", "c5c2", "d3e4", "c2b1"};
                else // idx == 19 (Ra8 on a7, a8 is empty!)
                    s = {"c8b7", "d1c2", "b7a8", "c2d3", "d8c8", "d3e4", "c8b7", "e4d3",
                         "b7b6", "d3e4", "b6c5", "e4d3", "c5c2", "d3e4", "c2b1"};
                Position t = p;
                for (auto &u : s) {
                    Move m = Move::from_uci(u);
                    if (!t.is_legal(m)) { cerr << "Illegal " << u << " on idx=" << idx << " fen=" << t.board_fen() << "\n"; assert(false); }
                    assert(!t.is_capture(m) && t.piece_type_at(m.from) != PAWN);
                    t = t.push(m);
                    assert(t.castling == CR_WK);
                }
                assert(t.piece_type_at(B1) == QUEEN && t.color_at(B1) == BLACK);
                return s;
            }
            return {};
        };
        auto sq_bq = find_to_b1(QUEEN, BLACK);
        auto sq_bb = find_to_b1(BISHOP, BLACK);
        cout << "  CONFIRMED b1 OMITTED idx=" << idx << " (a6=" << (int)has_a6 << " a3=1): "
             << "wQ->b1 OK (4 plies), bQ->b1 OK (" << sq_bq.size() << " plies)"
             << (has_a6 ? "" : (", bB->b1 OK (" + to_string(sq_bb.size()) + " plies)")) << "\n";
    }

    cout << "\n=== PROBE 3: Clean-Room Differential Fuzzer Across ALL 36 bc36 Boards ===\n";
    // Check EVERY legal quiet rights-preserving move (excluding captures/pawns) discovered in
    // 50,000 random walk steps per board on ALL 36 boards, checking EVERY assumption of SA-51's
    // fast (26 boards) and full6/full4 (10 boards)!
    mt19937_64 rng(20261225ULL);
    int fast_mismatches = 0, full_mismatches = 0;
    for (int idx = 0; idx < 36; idx++) {
        uint8_t cr = req_rights_of(rows[idx].tag);
        string cstr;
        if (cr & CR_WK) cstr += 'K';
        if (cr & CR_WQ) cstr += 'Q';
        if (cr & CR_BK) cstr += 'k';
        if (cr & CR_BQ) cstr += 'q';
        if (cstr.empty()) cstr = "-";
        Position p0 = Position::from_fen(rows[idx].bfen + " b " + cstr + " - 0 1");
        bool is_mobile_wn = (rows[idx].tag[0] == '0' && (p0.pieces(WHITE, KNIGHT) == bb_sq(G8)) && !(p0.pieces(BLACK, PAWN) & bb_sq(F6)));
        bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
        bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;

        // Track what pieces EVER have a legal quiet move (preserving cr OR castling!)
        set<string> unexpected_events;
        for (int trial = 0; trial < 200; trial++) {
            Position p = p0;
            bool b_castled = false;
            for (int step = 0; step < 150; step++) {
                auto lm = p.legal_moves();
                vector<Move> quiet_ok;
                for (Move m : lm) {
                    if (p.piece_type_at(m.from) == PAWN || p.is_capture(m)) continue;
                    Position np = p.push(m);
                    // For tag=12: either CR_BQ still held, OR Black just castled O-O-O, OR already castled O-O-O!
                    bool rights_ok = false;
                    if (rows[idx].tag == "12") {
                        if ((np.castling & CR_WK) == CR_WK) {
                            if (b_castled || ((np.castling & CR_BQ) == CR_BQ) || (p.is_castling(m) && p.turn == BLACK))
                                rights_ok = true;
                        }
                    } else {
                        rights_ok = ((np.castling & cr) == cr);
                    }
                    if (!rights_ok) continue;

                    // Audit against SA-51's model!
                    PieceType pt = p.piece_type_at(m.from);
                    Color col = p.turn;
                    if (p.is_castling(m)) {
                        unexpected_events.insert("CASTLE:" + m.to_uci());
                    }
                    if (col == WHITE) {
                        if (pt == ROOK) unexpected_events.insert("W_ROOK:" + m.to_uci());
                        if (pt == BISHOP) unexpected_events.insert("W_BISHOP:" + m.to_uci());
                        if (pt == KING) unexpected_events.insert("W_KING:" + m.to_uci());
                        if (pt == KNIGHT && !is_mobile_wn && !b_castled) {
                            // Check if this is a 1-ply dead-end check (Ng8-f6+ when bK==e8)
                            if (!np.in_check(BLACK)) unexpected_events.insert("W_KNIGHT_NONCHECK:" + m.to_uci());
                        }
                        if (is_mobile_wn && pt == QUEEN && has_a3 && m.to == B1) {
                            unexpected_events.insert("FULL_OMITTED_WQ_B1");
                        }
                        if (is_mobile_wn && pt == QUEEN && m.to == G1) {
                            unexpected_events.insert("FULL_OMITTED_WQ_G1");
                        }
                    } else {
                        if (pt == KNIGHT) {
                            // na1 moving a1-c2+ MUST check Ke1 with 0 rights-preserving quiet replies!
                            assert(m.from == A1 && m.to == C2 && np.in_check(WHITE));
                            bool w_has_quiet_escape = false;
                            for (Move wm : np.legal_moves()) {
                                if (np.piece_type_at(wm.from) == PAWN || np.is_capture(wm)) continue;
                                Position np2 = np.push(wm);
                                if ((np2.castling & CR_WK) == CR_WK) w_has_quiet_escape = true;
                            }
                            if (w_has_quiet_escape) unexpected_events.insert("NA1_C2_HAS_QUIET_ESCAPE");
                        }
                        if (pt == BISHOP && m.from == F8) unexpected_events.insert("BF8_MOVED:" + m.to_uci());
                        if (is_mobile_wn && pt == QUEEN && has_a3 && m.to == B1) unexpected_events.insert("FULL_OMITTED_BQ_B1");
                        if (is_mobile_wn && pt == BISHOP && has_a3 && m.to == B1) unexpected_events.insert("FULL_OMITTED_BB_B1");
                        if (is_mobile_wn && pt == ROOK && (m.from != G8 && m.from != H8 && m.from != H7) && (m.to == G8 || m.to == H8 || m.to == H7))
                            unexpected_events.insert("FULL_BR_ENTERED_VCORNER");
                        if (is_mobile_wn && pt == ROOK && (m.from == G8 || m.from == H8 || m.from == H7) && (m.to != G8 && m.to != H8 && m.to != H7))
                            unexpected_events.insert("FULL_BRH_LEFT_VCORNER");
                        if (is_mobile_wn && pt == BISHOP && has_a6 && (m.to != A8 && m.to != B7 && m.to != C8))
                            unexpected_events.insert("FULL_BB_A6_ESCAPED:" + m.to_uci());
                        // Check White-in-check quiet replies!
                        if (np.in_check(WHITE)) {
                            bool w_has_quiet_escape = false;
                            for (Move wm : np.legal_moves()) {
                                if (np.piece_type_at(wm.from) == PAWN || np.is_capture(wm)) continue;
                                Position np2 = np.push(wm);
                                if ((np2.castling & CR_WK) == CR_WK) w_has_quiet_escape = true;
                            }
                            if (w_has_quiet_escape) unexpected_events.insert("W_IN_CHECK_QUIET_ESCAPE:" + m.to_uci());
                        }
                    }
                    // Don't take terminal checks to Ke1 in random walk (continue exploring)
                    if (!np.in_check(WHITE)) quiet_ok.push_back(m);
                }
                if (quiet_ok.empty()) break;
                Move ch = quiet_ok[rng() % quiet_ok.size()];
                if (p.is_castling(ch) && p.turn == BLACK) b_castled = true;
                p = p.push(ch);
            }
        }
        if (!unexpected_events.empty()) {
            cout << "  idx=" << setw(2) << idx << " tag=" << rows[idx].tag << " (mobile_wN=" << (int)is_mobile_wn
                 << " a6=" << (int)has_a6 << " a3=" << (int)has_a3 << ") EVENTS:";
            for (auto &e : unexpected_events) cout << " " << e;
            cout << "\n";
            if (is_mobile_wn) full_mismatches++; else fast_mismatches++;
        }
    }
    cout << "SUMMARY FUZZ: fast_mismatches=" << fast_mismatches << " full_mismatches=" << full_mismatches << "\n";
    return 0;
}
