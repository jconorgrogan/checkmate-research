// SA-62 Clean-Room Differential Fuzzer for `audit_third_400_exact.cpp` (third.py final 700 transitions / 660 FENs)
// Verifies 1-to-1 exact move-set equality between clean_chess.hpp::legal_moves() and G_Black x Z_2!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t51_fide30_close/third_700_fens.txt");
    assert(in.good());
    vector<string> fens;
    string mv, bfen, side, cast, ep; int hm, fm;
    while (in >> mv >> bfen >> side >> cast >> ep >> hm >> fm) {
        fens.push_back(bfen + " " + side + " " + cast + " " + ep + " 0 1");
    }
    assert(fens.size() == 660);

    const uint64_t EXP_WP = bb_sq(B3) | bb_sq(G3) | bb_sq(B2) | bb_sq(C2) | bb_sq(D2) | bb_sq(E2) | bb_sq(F2) | bb_sq(G2);
    uint64_t wp_atk = 0;
    for (int sq = 0; sq < 64; sq++) if (EXP_WP & bb_sq(sq)) wp_atk |= pawn_attacks(WHITE, sq);

    mt19937_64 rng(99991ULL);
    long long states_checked = 0;
    for (size_t i = 0; i < fens.size(); i++) {
        Position p = Position::from_fen(fens[i]);
        assert(p.turn == WHITE && p.castling == CR_NONE && !p.has_legal_en_passant());
        uint64_t fixed_occ = p.occ[WHITE] | p.pieces(BLACK, KNIGHT) | p.pieces(BLACK, PAWN) | bb_sq(D1) | bb_sq(E1);
        uint64_t bK_forbid = fixed_occ | wp_atk;

        // Walk 30 random quiet plies from each of the 660 FENs!
        for (int step = 0; step < 30; step++) {
            states_checked++;
            assert(!p.in_check(WHITE) && !p.in_check(BLACK));
            set<pair<int,int>> ref_q;
            vector<Move> walk;
            for (Move m : p.legal_moves()) {
                if (p.piece_type_at(m.from) == PAWN || p.is_capture(m)) continue;
                assert(!p.is_castling(m));
                ref_q.insert({m.from, m.to});
                walk.push_back(m);
            }
            set<pair<int,int>> mod_q;
            if (p.turn == WHITE) {
                int wk = p.king_square(WHITE);
                assert(wk == E1 || wk == D1);
                mod_q.insert({wk, wk == E1 ? D1 : E1});
            } else {
                uint64_t occ = p.occ_all, empty = ~occ;
                int bK = p.king_square(BLACK);
                int bQ = std::countr_zero(p.pieces(BLACK, QUEEN));
                uint64_t bBs = p.pieces(BLACK, BISHOP), bRs = p.pieces(BLACK, ROOK);
                uint64_t b_occ = bb_sq(bK) | bb_sq(bQ) | bBs | bRs;
                uint64_t kd = king_attacks(bK) & ~(bK_forbid | b_occ);
                while (kd) { int to = std::countr_zero(kd); kd &= kd - 1; mod_q.insert({bK, to}); }
                uint64_t qd = queen_attacks(bQ, occ) & empty;
                while (qd) { int to = std::countr_zero(qd); qd &= qd - 1; mod_q.insert({bQ, to}); }
                while (bBs) { int f = std::countr_zero(bBs); bBs &= bBs - 1; uint64_t d = bishop_attacks(f, occ) & empty; while (d) { int to = std::countr_zero(d); d &= d - 1; mod_q.insert({f, to}); } }
                while (bRs) { int f = std::countr_zero(bRs); bRs &= bRs - 1; uint64_t d = rook_attacks(f, occ) & empty; while (d) { int to = std::countr_zero(d); d &= d - 1; mod_q.insert({f, to}); } }
            }
            assert(ref_q == mod_q);
            if (walk.empty()) break;
            p = p.push(walk[rng() % walk.size()]);
        }
    }
    cout << "THIRD.PY G_Black x Z_2 DIFF AUDIT PASSED: 660/660 FENs, " << states_checked << " states, 0 move-set mismatches, 0 checks!\n";
    return 0;
}
