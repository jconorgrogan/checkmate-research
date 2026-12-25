// SA-62 Clean-Room 1-to-1 Exact Move-Set Differential Audit on the 23 Non-Broken bc36 Boards
// + Exact d<=6 delta on idx=16 WITH vs WITHOUT b1!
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
        Row r; while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
        assert(rows.size() == 36);
    }

    // 1. Exact d<=6 clean_chess BFS on idx=16 (a6=1, a3=1) vs SA-51 bc36_full6_a6_1.log layer counts!
    cout << "=== TEST 1: Exact clean_chess.hpp layer counts on idx=16 (a6=1, a3=1) vs SA-51 ===\n";
    {
        Position p0 = Position::from_fen(rows[16].bfen + " b K - 0 1");
        unordered_map<StateKey, int, StateKeyHash> dist;
        vector<Position> cur = {p0}, nxt;
        dist[p0.state_key()] = 0;
        long long sa51_layers[7] = {1, 4, 8, 13, 119, 381, 1702};
        for (int d = 1; d <= 6; d++) {
            nxt.clear();
            long long b1_new = 0, ke1_chk_leaf = 0;
            for (const Position &p : cur) {
                for (Move m : p.legal_moves()) {
                    if (p.piece_type_at(m.from) == PAWN || p.is_capture(m)) continue;
                    Position np = p.push(m);
                    if ((np.castling & CR_WK) != CR_WK) continue;
                    if (np.in_check(WHITE)) { ke1_chk_leaf++; continue; }
                    StateKey k = np.state_key();
                    if (dist.find(k) == dist.end()) {
                        dist[k] = d;
                        nxt.push_back(np);
                        if (np.has_piece(B1) && np.piece_type_at(B1) != KNIGHT) b1_new++;
                    }
                }
            }
            cout << "  d=" << d << " true_layer=" << nxt.size() << " sa51_layer=" << sa51_layers[d]
                 << " diff=" << ((long long)nxt.size() - sa51_layers[d]) << " (new_slider_on_b1=" << b1_new
                 << ", ke1_chk_leaves=" << ke1_chk_leaf << ")\n";
            cur.swap(nxt);
        }
    }

    // 2. Exact d<=6 clean_chess BFS on idx=6 (a6=1, a3=0) and idx=4 (a6=0, a3=0) vs SA-51 layer counts!
    cout << "\n=== TEST 2: Exact clean_chess.hpp layer counts on idx=6 (a6=1,a3=0) & idx=4 (a6=0,a3=0) vs SA-51 ===\n";
    auto check_exact_layers = [&](int idx, const vector<long long> &sa51) {
        Position p0 = Position::from_fen(rows[idx].bfen + " b K - 0 1");
        unordered_map<StateKey, int, StateKeyHash> dist;
        vector<Position> cur = {p0}, nxt;
        dist[p0.state_key()] = 0;
        bool all_match = true;
        for (int d = 1; d < (int)sa51.size(); d++) {
            nxt.clear();
            for (const Position &p : cur) {
                for (Move m : p.legal_moves()) {
                    if (p.piece_type_at(m.from) == PAWN || p.is_capture(m)) continue;
                    Position np = p.push(m);
                    if ((np.castling & CR_WK) != CR_WK) continue;
                    if (np.in_check(WHITE)) continue; // 1-ply dead-end leaf (excluded from core BFS!)
                    StateKey k = np.state_key();
                    if (dist.find(k) == dist.end()) { dist[k] = d; nxt.push_back(np); }
                }
            }
            if ((long long)nxt.size() != sa51[d]) all_match = false;
            cout << "  idx=" << idx << " d=" << d << " true=" << nxt.size() << " sa51=" << sa51[d]
                 << ((long long)nxt.size() == sa51[d] ? " MATCH" : " MISMATCH!") << "\n";
            cur.swap(nxt);
        }
        assert(all_match);
    };
    check_exact_layers(6, {1, 4, 8, 13, 119, 381, 1742, 3964});
    check_exact_layers(4, {1, 4, 8, 21, 185, 694, 3175, 9047});

    // 3. Exact 1-to-1 Move-Set Equality on random walks across ALL 23 non-broken boards!
    cout << "\n=== TEST 3: Exact 1-to-1 Move-Set Equality Check on 23 Non-Broken bc36 Boards ===\n";
    mt19937_64 rng(777777ULL);
    long long states_checked = 0, edge_mismatches = 0;
    for (int idx = 0; idx < 36; idx++) {
        if (idx >= 20 && idx <= 27) continue; // known broken (tag=12 O-O-O)
        if (idx == 14 || idx == 15 || idx == 16 || idx == 17 || idx == 19) continue; // known broken (a3=1 b1)

        uint8_t cr = req_rights_of(rows[idx].tag);
        string cstr;
        if (cr & CR_WK) cstr += 'K';
        if (cr & CR_BK) cstr += 'k';
        Position p0 = Position::from_fen(rows[idx].bfen + " b " + cstr + " - 0 1");
        bool is_mobile_wn = (rows[idx].tag[0] == '0' && (p0.pieces(WHITE, KNIGHT) == bb_sq(G8)));
        uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
        uint64_t v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);

        // Compute exact SA-51 masks for mobile-wN (idx=4,5,6,7,9, all a3=0)
        uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1) | p0.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
        if (!is_mobile_wn) fixed_occ |= p0.pieces(WHITE, KNIGHT);
        uint64_t v_all = ~fixed_occ;
        uint64_t v_slider = v_all & ~bb_sq(G1);
        uint64_t fixed_w_atk = king_attacks(E1) | bb_sq(G1);
        if (!is_mobile_wn) fixed_w_atk |= knight_attacks(std::countr_zero(p0.pieces(WHITE, KNIGHT)));
        for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

        uint64_t vk_mask = bb_sq(E8), vn_mask = bb_sq(G8), vb_mask = bb_sq(C8);
        if (is_mobile_wn) {
            queue<int> q; q.push(E8);
            while (!q.empty()) { int u = q.front(); q.pop(); uint64_t dst = king_attacks(u) & v_slider & ~fixed_w_atk & ~vk_mask; while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vk_mask |= bb_sq(v); q.push(v); } }
            q.push(G8);
            while (!q.empty()) { int u = q.front(); q.pop(); uint64_t dst = knight_attacks(u) & v_all & ~vn_mask; while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vn_mask |= bb_sq(v); q.push(v); } }
            q.push(C8);
            while (!q.empty()) { int u = q.front(); q.pop(); uint64_t dst = bishop_attacks(u, fixed_occ) & v_slider & ~vb_mask; while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vb_mask |= bb_sq(v); q.push(v); } }
        }
        uint64_t vbr_mask = v_slider & ~(v_corner | bb_sq(D1));

        for (int tr = 0; tr < 30; tr++) {
            Position p = p0;
            for (int step = 0; step < 80; step++) {
                states_checked++;
                // Reference set of non-Ke1-check quiet rights-preserving moves from clean_chess.hpp:
                set<pair<int,int>> ref_moves;
                vector<Move> walk_cands;
                for (Move m : p.legal_moves()) {
                    if (p.piece_type_at(m.from) == PAWN || p.is_capture(m)) continue;
                    Position np = p.push(m);
                    if ((np.castling & cr) != cr) continue;
                    if (np.in_check(WHITE)) continue; // 1-ply dead-end leaf
                    ref_moves.insert({m.from, m.to});
                    walk_cands.push_back(m);
                }

                // SA-51 model move set:
                set<pair<int,int>> mod_moves;
                uint64_t occ = p.occ_all;
                uint64_t empty = ~occ;
                int wQ = std::countr_zero(p.pieces(WHITE, QUEEN));
                int wN = std::countr_zero(p.pieces(WHITE, KNIGHT));
                int bQ = std::countr_zero(p.pieces(BLACK, QUEEN));
                int bK = p.king_square(BLACK);
                int bB = std::countr_zero(p.pieces(BLACK, BISHOP) ^ bb_sq(F8));
                uint64_t bRs = p.pieces(BLACK, ROOK);
                int bR1 = std::countr_zero(bRs); int bR2 = std::countr_zero(bRs ^ bb_sq(bR1));

                auto w_chk = [&](uint64_t nocc) -> bool {
                    if (king_attacks(E1) & bb_sq(bK)) return true;
                    if (rook_attacks(E1, nocc) & (bb_sq(bQ) | bb_sq(bR1) | bb_sq(bR2))) return true;
                    if (bishop_attacks(E1, nocc) & (bb_sq(bQ) | bb_sq(bB))) return true;
                    return false;
                };
                auto b_chk = [&](int nwN, int nbK, uint64_t nocc) -> bool {
                    if (fixed_w_atk & bb_sq(nbK)) return true;
                    if (is_mobile_wn && (knight_attacks(nwN) & bb_sq(nbK))) return true;
                    if (queen_attacks(nbK, nocc) & bb_sq(wQ)) return true;
                    return false;
                };

                if (p.turn == WHITE) {
                    uint64_t dst = queen_attacks(wQ, occ) & empty & (is_mobile_wn ? v_slider : ~0ULL);
                    while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; if (!w_chk((occ ^ bb_sq(wQ)) | bb_sq(to))) mod_moves.insert({wQ, to}); }
                    if (is_mobile_wn) {
                        uint64_t ndst = knight_attacks(wN) & empty & vn_mask;
                        while (ndst) { int to = std::countr_zero(ndst); ndst &= ndst - 1; if (!w_chk((occ ^ bb_sq(wN)) | bb_sq(to))) mod_moves.insert({wN, to}); }
                    }
                } else {
                    auto add_b = [&](int from, uint64_t dst, bool is_king) {
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            uint64_t nocc = (occ ^ bb_sq(from)) | bb_sq(to);
                            if (!b_chk(wN, is_king ? to : bK, nocc)) {
                                // exclude Ke1 checks (d1)
                                Position np = p.push(Move(from, to));
                                if (!np.in_check(WHITE)) mod_moves.insert({from, to});
                            }
                        }
                    };
                    add_b(bQ, queen_attacks(bQ, occ) & empty & (is_mobile_wn ? (v_slider & ~bb_sq(D1)) : ~0ULL), false);
                    add_b(bB, bishop_attacks(bB, occ) & empty & (is_mobile_wn ? vb_mask : ~0ULL), false);
                    for (int br : {bR1, bR2}) {
                        if ((cr & CR_BK) && br == H8) continue;
                        if (is_mobile_wn) {
                            uint64_t mask = (v_corner & bb_sq(br)) ? v_corner : vbr_mask;
                            add_b(br, rook_attacks(br, occ) & empty & mask, false);
                        } else {
                            add_b(br, rook_attacks(br, occ) & empty, false);
                        }
                    }
                    if (!(cr & CR_BK)) {
                        add_b(bK, king_attacks(bK) & empty & (is_mobile_wn ? vk_mask : ~0ULL), true);
                    }
                }

                if (ref_moves != mod_moves) {
                    edge_mismatches++;
                    cerr << "MISMATCH idx=" << idx << " fen=" << p.board_fen() << " turn=" << (int)p.turn
                         << " ref=" << ref_moves.size() << " mod=" << mod_moves.size() << "\n";
                    for (auto &mv : ref_moves) if (!mod_moves.count(mv)) cerr << "  IN_REF_ONLY: " << square_name(mv.first) << square_name(mv.second) << "\n";
                    for (auto &mv : mod_moves) if (!ref_moves.count(mv)) cerr << "  IN_MOD_ONLY: " << square_name(mv.first) << square_name(mv.second) << "\n";
                    if (edge_mismatches >= 5) return 1;
                }
                if (walk_cands.empty()) break;
                p = p.push(walk_cands[rng() % walk_cands.size()]);
            }
        }
    }
    cout << "  23/36 non-broken bc36 boards: states_checked=" << states_checked << " edge_mismatches=" << edge_mismatches << "\n";
    assert(edge_mismatches == 0);
    cout << "  PASS: 100% 1-to-1 move-set equality on all 23 non-broken bc36 boards!\n";
    return 0;
}
