// r2_verify_witnesses_cleanroom.cpp
// Pure C++20 clean_chess.hpp verification of ALL Round-2 counterexamples & passed fixes!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace clean_chess;

static int sq_of(const string &s) { return (s[1]-'1')*8 + (s[0]-'a'); }
static string sq_str(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static void inspect_pos(const string &label, const string &fen, uint64_t T_mask, uint8_t req_cr) {
    cout << "\n=== " << label << " ===\n";
    Position p = Position::from_fen(fen);
    cout << "FEN: " << p.fen() << " | piece_count=" << __builtin_popcountll(p.occ[WHITE] | p.occ[BLACK])
         << " | in_check=" << p.in_check() << "\n";
    auto moves = p.legal_moves();
    int total_legal = moves.size();
    int quiet_nonchk_cr = 0, quiet_outside_T = 0;
    cout << "All legal moves (" << total_legal << "):";
    for (auto &m : moves) {
        bool cap = p.is_capture(m);
        bool pawn = (abs(p.mailbox[m.from]) == int(PAWN));
        Position q = p.push(m);
        bool chk = q.in_check();
        bool cr_ok = ((q.castling & req_cr) == req_cr);
        bool hits_T = (T_mask & (1ULL << m.to)) != 0;
        cout << " " << m.to_uci() << "[";
        if (cap) cout << "X";
        if (pawn) cout << "P";
        if (chk) cout << "+";
        if (!cr_ok) cout << "!CR";
        if (hits_T) cout << "inT";
        cout << "]";
        if (!cap && !pawn && !chk && cr_ok) {
            quiet_nonchk_cr++;
            if (!hits_T) quiet_outside_T++;
        }
    }
    cout << "\nSummary: total_legal=" << total_legal
         << " | quiet_nonchk_cr=" << quiet_nonchk_cr
         << " | quiet_outside_T=" << quiet_outside_T << "\n";
}

int main() {
    // 1A. AH5 OFF_ALL rc=2 NON-STALEMATE COUNTEREXAMPLE (a5 e=8 m=0, w=(c4,g6), v=f4)
    // T = 0x4200a5240042 & ~(obs4 = c4|g6|f4) -> includes b6(41)!
    uint64_t T_1a = (1ULL<<sq_of("b1"))|(1ULL<<sq_of("g1"))|(1ULL<<sq_of("c3"))|(1ULL<<sq_of("f3"))
                  | (1ULL<<sq_of("a4"))|(1ULL<<sq_of("h4"))|(1ULL<<sq_of("b6"));
    inspect_pos("BUG R2-1A: AH5 OFF_ALL rc=2 (a5 e=8 m=0, w=(c4,g6), v=f4)",
                "nrbqkbrn/1ppppppp/6N1/p7/2N5/P7/1PPPPPPP/R1BQKB1R b - - 0 1", T_1a, 0);

    // 1B. CSO_LOCK OFF_ALL rc=2 NON-STALEMATE COUNTEREXAMPLE (h5 u1 e=16 m=1 [BN@g1], w=(b1,h4), v=f3)
    // w=(b1, h4) -> h4 homes to b4 via pi2[h4] = {h4, g6, e5, c6, b4} (or g6->f4->d5->b4)! g6 IS FIRST STEP!
    uint64_t T_1b = (1ULL<<sq_of("g6"))|(1ULL<<sq_of("e5"))|(1ULL<<sq_of("c6"))|(1ULL<<sq_of("b4"))
                  | (1ULL<<sq_of("f4"))|(1ULL<<sq_of("d5"));
    inspect_pos("BUG R2-1B: CSO_LOCK OFF_ALL rc=2 (h5 u1 e=16 m=1, w=(b1,h4), v=f3)",
                "r1bqkbrn/ppppppp1/8/7p/7N/7P/PPPPPPP1/RNBQKBnR b q - 0 1", T_1b, CR_BQ);

    // 2A. Step 1.2 ZWM_L0_LEAK REACHABILITY (u0 f6, l_tag=0, r=a1g1, k0=e4, w=(h1,e8), Q=a3, BN=(g3,d6))
    // Show 2-ply quiet arrival from pre-state (Rb1-a1, Qa4-a3) AND legal Ra1->b1 move!
    {
        cout << "\n=== BUG R2-2A: Step 1.2 ZWM_L0_LEAK 2-ply quiet reachability (u0 f6, l_tag=0) ===\n";
        Position pre = Position::from_fen("r1b1Nb1r/ppppp1pp/3n1p2/8/q3k3/6n1/PPPPPPPP/1RBQKBRN w - - 0 1");
        cout << "Pre-state (32p): " << pre.fen() << " count=" << __builtin_popcountll(pre.occ[WHITE]|pre.occ[BLACK]) << " chk=" << pre.in_check() << "\n";
        Move m1 = Move::from_uci("b1a1");
        assert(pre.is_legal(m1) && !pre.is_capture(m1));
        pre = pre.push(m1);
        assert(!pre.in_check());
        Move m2 = Move::from_uci("a4a3");
        assert(pre.is_legal(m2) && !pre.is_capture(m2));
        pre = pre.push(m2);
        assert(!pre.in_check());
        cout << "Arrived at exact STEP12_ZWM_L0_LEAK #1: " << pre.fen() << "\n";
        inspect_pos("Check legal l_tag=0 quiet moves at STEP12_ZWM_L0_LEAK #1", pre.fen(), 0, 0);
    }

    // 2B. AH5 ZWM_VAC #1 REACHABILITY AT L=1 AFTER WHITE PAWN PUSH f2->f3 (a5 e=34 m=2, l_tag=1 [Q])
    // Exact 32p: Black Ra8 is on h3! Rh8 on h8! BN1 on f5->g3, BN2 on h4; White WN1 on g1, WN2 trapped on g8, Ra1=a1(Q), Rh1=h1!
    {
        cout << "\n=== BUG R2-2B: AH5 ZWM_VAC #1 reachable at L=1 after f2->f3 (a5 e=34 m=2, l_tag=1 [Q]) ===\n";
        Position pre = Position::from_fen("2bqkbNr/1pppppp1/7p/p4n2/7n/7r/PPPPPPPP/R1BQKBNR w Q - 0 1");
        cout << "Pre-boundary (32p): " << pre.fen() << " count=" << __builtin_popcountll(pre.occ[WHITE]|pre.occ[BLACK]) << " chk=" << pre.in_check() << "\n";
        assert(__builtin_popcountll(pre.occ[WHITE]|pre.occ[BLACK]) == 32);
        Move m1 = Move::from_uci("f2f3"); // White boundary pawn push -> s_join (Black-to-move)!
        assert(pre.is_legal(m1) && !pre.is_capture(m1));
        pre = pre.push(m1);
        assert(!pre.in_check());
        Move m2 = Move::from_uci("f5g3"); // Quiet Black move 1 -> exact AH5_ZWM_VAC #1 (White-to-move)!
        assert(pre.is_legal(m2) && !pre.is_capture(m2));
        pre = pre.push(m2);
        assert(!pre.in_check());
        cout << "Arrived at exact AH5_ZWM_VAC #1: " << pre.fen() << "\n";
        inspect_pos("Check legal Q-preserving quiet moves at AH5_ZWM_VAC #1", pre.fen(), 0, CR_WQ);
    }

    // 2C. Step 1.2 RAY_CROSS_T (u0 f6, r=a1h1, k0=f4, w=(a8,d8), v=c6, Q=g8, BN=(g1,h3), d_gam=2, T=0x20045810000000)
    // Exact 32p: Ra8=b8, Bc8=c8, WN1=a8, WN2=d8, Bf8=f8, Q=g8, Rh8=h8, Ku=f4, BN1=g1, BN2=h3, Ra1=a1, Rh1=h1!
    // Check NON-Ku legal quiet moves outside T (remember Ku stays on f4 during d_gam!):
    inspect_pos("BUG R2-2C: Step 1.2 RAY_CROSS_T (32p, Q@g8 ONLY wait moves slide through f7 in T!)",
                "NrbN1bqr/ppppp1pp/5p2/8/5k2/7n/PPPPPPPP/R1BQKBnR b - - 0 1", 0x20045810000000ULL, 0);

    // 3A. Stage 1.3 ku_fixed_4 illegal Ke8->d8 onto Qd8 (u0 f6, r=b1h1, k=e8, w=(b6,h6))
    // Exact 32p: BN1=a8, Ra8=b8, Bc8=c8, Q=d8, Ke8=e8, Bf8=f8, BN2=g8, Rh8=h8; WN1=b6, WN2=h6, Ra1=b1, Rh1=h1!
    inspect_pos("BUG R2-3A: Stage 1.3 u0 f6 ku_fixed_4 literal stalemate (32p: Qd8 on d8, f7 attacked by Nh6!)",
                "nrbqkbnr/ppppp1pp/1N3p1N/8/8/8/PPPPPPPP/1RBQKB1R b - - 0 1", 0, 0);

    // 4. Verify u0 c6 STEP12_ZBM_P2 stalemate states (exact 32p!)
    inspect_pos("PASS CHECK (32p): u0 c6 STEP12_ZBM_P2 (k0=b8, Ra8=a8, BN1=d8, Q=e8, Rh8=g8, BN2=h8, w=(e6,g6))",
                "rkbnqbrn/pp1ppppp/2p1N1N1/8/8/8/PPPPPPPP/R1BQKB1R b - - 0 1", 0, 0);
    inspect_pos("PASS CHECK (32p): u0 c6 STEP12_ZBM_P2 (k0=d8, Ra8=a8, BN1=b8, Q=e8, Rh8=g8, BN2=h8, w=(a6,g6))",
                "rnbkqbrn/pp1ppppp/N1p3N1/8/8/8/PPPPPPPP/R1BQKB1R b - - 0 1", 0, 0);

    return 0;
}
