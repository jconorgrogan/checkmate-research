// verify_splicing_witnesses.cpp
// Comprehensive clean-room C++20 verification (clean_chess.hpp) of exact dual-starter
// (s0 AND s0^dag) legal move sequences across ALL 5 Doors of the Universal First-Exit
// Splicing Theorem (24 end-to-end verified witness pairs + Gate-1 U-survivor certifications).

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <cassert>

using namespace clean_chess;

static int g_passed = 0;

Position play_from(Position p, const std::vector<std::string>& ucis, const std::string& label) {
    for (size_t i = 0; i < ucis.size(); ++i) {
        Move m = Move::from_uci(ucis[i]);
        if (!p.is_legal(m)) {
            std::cerr << "[ERROR] " << label << " ply " << (i + 1)
                      << " illegal move '" << ucis[i] << "' in FEN: " << p.fen() << "\n";
            std::exit(1);
        }
        p = p.make_move_unchecked(m);
    }
    return p;
}

Position verify_pair(
    const std::string& name,
    const std::vector<std::string>& from_s0,
    const std::vector<std::string>& from_s0_dag,
    bool expect_mate = false,
    bool expect_check = false,
    int expect_eff_ep = NO_SQ
) {
    Position s0 = Position::startpos();
    Position s0_dag = s0.mirror();
    assert(s0_dag.board_fen() == s0.board_fen() && s0_dag.castling == CR_ALL && s0_dag.turn == BLACK);

    Position v1 = play_from(s0, from_s0, name + " [s0]");
    Position v2 = play_from(s0_dag, from_s0_dag, name + " [s0^dag]");

    if (!(v1.state_key() == v2.state_key())) {
        std::cerr << "[MISMATCH] " << name << "\n"
                  << "  s0     -> " << v1.fen4(true) << "\n"
                  << "  s0^dag -> " << v2.fen4(true) << "\n";
        std::exit(1);
    }
    if (expect_mate && !v1.is_checkmate()) {
        std::cerr << "[NOT MATE] " << name << " FEN: " << v1.fen() << "\n";
        std::exit(1);
    }
    if (expect_check && !v1.in_check()) {
        std::cerr << "[NOT CHECK] " << name << " FEN: " << v1.fen() << "\n";
        std::exit(1);
    }
    if (expect_eff_ep != NO_SQ && v1.effective_ep_square() != expect_eff_ep) {
        std::cerr << "[EP MISMATCH] " << name << " got " << (int)v1.effective_ep_square() << "\n";
        std::exit(1);
    }
    ++g_passed;
    std::cout << "[PASS #" << g_passed << "] " << name
              << " (" << from_s0.size() << "p vs " << from_s0_dag.size() << "p"
              << ", cr=" << v1.castling_fen()
              << (v1.is_checkmate() ? ", MATE#" : (v1.in_check() ? ", CHK+" : ""))
              << ")\n";
    return v1;
}

int main() {
    // =========================================================================
    // DOOR 1A: All 3 Self-Blocking Captures (5-cycles under full KQkq)
    // =========================================================================
    // #1: b2xa3 -> Bc1-b2-c3-d4-b2-c1
    verify_pair(
        "Door 1A: b2xa3 self-blocking (Bc1 5-cycle c1-b2-c3-d4-b2-c1, KQkq)",
        {"g1f3","b8c6","f3g1","c6a5","g1f3","a5c4","f3g1","c4a3","b2a3"},
        {"b8c6","g1f3","c6a5","f3h4","a5c4","h4f3","c4a3","b2a3",
         "g8f6","f3g1","f6g8","c1b2","g8f6","b2c3","f6g8","c3d4","g8f6","d4b2","f6g8","b2c1"}
    );

    // #2: c2xb3 -> Qd1-c2-c3-c4-c2-d1
    verify_pair(
        "Door 1A: c2xb3 self-blocking (Qd1 5-cycle d1-c2-c3-c4-c2-d1, KQkq)",
        {"g1f3","b8c6","f3g1","c6a5","g1f3","a5b3","c2b3"},
        {"b8c6","g1f3","c6a5","f3g1","a5b3","c2b3",
         "g8f6","g1f3","f6g8","d1c2","g8f6","c2c3","f6g8","c3c4","g8f6","c4c2","f6g8","c2d1"}
    );

    // #3: g2xh3 -> Bf1-g2-f3-e4-g2-f1
    verify_pair(
        "Door 1A: g2xh3 self-blocking (Bf1 5-cycle f1-g2-f3-e4-g2-f1, KQkq)",
        {"b1c3","g8f6","c3b1","f6h5","b1c3","h5f4","c3b1","f4h3","g2h3"},
        {"g8f6","b1c3","f6h5","c3a4","h5f4","a4c3","f4h3","g2h3",
         "b8c6","c3b1","c6b8","f1g2","b8c6","g2f3","c6b8","f3e4","b8c6","e4g2","c6b8","g2f1"}
    );

    // =========================================================================
    // DOOR 1B: Dead-Slider Pre-Capture Reordering
    // =========================================================================
    // #4: Nxf1 (inside C_ext, KQkq) followed by g2-g3 (Bf1 DEAD at v!)
    verify_pair(
        "Door 1B: Dead-slider Nxf1 + g2-g3 (Pre-Capture Reordering, KQkq)",
        {"g1f3","g8f6","f3g1","f6e4","g1f3","e4g3","f3g1","g3f1","g2g3"},
        {"g8f6","g2g3","f6g8","f1g2","g8f6","g2h3","f6g8","h3f1",
         "g8f6","g1f3","f6d5","f3g1","d5e3","g1f3","e3f1","f3g1"}
    );

    // #5: Nxf1 + a2xb3 + g2xh3 (Bf1 dead, BOTH Black knights dead at v!)
    // s0: Nb8->c6->a5->b3 (3B), a2xb3; Ng8->f6->e4->g3->f1(xBf1)->g3->h5->f4->h3 (8B), g2xh3!
    // Count s0: 11B + 12W = 23p (W ends with Ng1 on g1, Nb1 on b1, stm=B).
    // Check W moves in s0: 10 knight moves (even -> g1!) + a2b3 + g2h3 = 12W!
    // s0^dag: swap Black knights! Ng8->f6->h5->f4->h3 (4B), g2xh3, Bf1 5-cycle (5W, 6B),
    // then Nb8->c6->e5->g4->e3->f1(xBf1)->g3->e4->c5->b3 (9B), a2xb3!
    // Count s0^dag: 4+6+9 = 19B; W = 3(c3-a4-c3) + g2h3(1) + c3b1(1) + 5(Bf1) + 8(Ng1-f3 shuttles) + a2b3(1) = 19W! (38p -> stm=B, all knights home!)
    verify_pair(
        "Door 1B: Dead-slider Nxf1 + a2xb3 + g2xh3 (Knight-Swap + Bf1 5-cycle, KQkq)",
        {"g1f3","b8c6","f3g1","c6a5","g1f3","a5b3","a2b3","g8f6","f3g1","f6e4","g1f3","e4g3",
         "f3g1","g3f1","g1f3","f1g3","f3g1","g3h5","g1f3","h5f4","f3g1","f4h3","g2h3"},
        {"g8f6","b1c3","f6h5","c3a4","h5f4","a4c3","f4h3","g2h3",
         "b8c6","c3b1","c6b8","f1g2","b8c6","g2f3","c6b8","f3e4","b8c6","e4g2","c6b8","g2f1",
         "b8c6","g1f3","c6e5","f3g1","e5g4","g1f3","g4e3","f3g1","e3f1","g1f3","f1g3","f3g1",
         "g3e4","g1f3","e4c5","f3g1","c5b3","a2b3"}
    );

    // =========================================================================
    // DOOR 1C: Pawn-Plugged Pre-Plug Reordering & Pawn-Identity Swap
    // =========================================================================
    // #6: Fianchetto Lock h2-h3 + f2-f3 + g2-g3 (Bf1 trapped on K2={f1,g2} at v!)
    verify_pair(
        "Door 1C: Fianchetto Lock h3+f3+g3 (Pre-Plug Reordering, KQkq)",
        {"h2h3","g8f6","f2f3","f6g8","g2g3"},
        {"g8f6","g2g3","f6g8","f1g2","g8f6","g2h3","f6g8","h3f1",
         "g8f6","h2h3","f6g8","f2f3"}
    );

    // #7: Pawn-Identity Swap f2xe3, e3xd4, e2-e3 (both Black knights dead, KQkq!)
    // s0: Ng8->f6->d5->e3 (3B), f2xe3; Nb8->c6->d4 (2B), e3xd4; a7-a6 (1B), e2-e3!
    // Total s0: 6B, 7W (4 W knight moves + 3 W pawn moves) = 13p (stm=B, all W knights home).
    // s0^dag: e2-e3 FIRST + Bf1-e2-d3-f1 + e3xd4 + f2xe3!
    verify_pair(
        "Door 1C: Pawn-Identity Swap f2xe3+e3xd4+e2-e3 (M4 Lem 6, KQkq)",
        {"b1c3","g8f6","c3b1","f6d5","b1c3","d5e3","f2e3","b8c6","c3b1","c6d4","e3d4","a7a6","e2e3"},
        {"g8f6","e2e3","f6g8","f1e2","g8f6","e2d3","f6g8","d3f1",
         "b8c6","b1c3","c6d4","e3d4","g8f6","c3b1","f6d5","b1c3","d5e3","f2e3","a7a6","c3b1"}
    );

    // =========================================================================
    // DOOR 1D: Check-Evasion Exit (u in check!), R2 Checking Nxp+, & Immediate Mates!
    // =========================================================================
    // #8: Check-evasion exit e7xf6 resolving Nf6+ (u is IN CHECK -> rho(u) illegal!)
    verify_pair(
        "Door 1D: Check-evasion exit e7xf6 (u in check, Bf8 3-cycle, KQkq)",
        {"g1f3","b8c6","f3e5","c6b8","e5g4","b8c6","g4f6","e7f6"},
        {"b8c6","g1f3","c6b8","f3e5","b8c6","e5g4","c6a5","g4f6","e7f6",
         "b1c3","f8e7","c3b1","e7d6","b1c3","d6f8","c3b1","a5c6"}
    );

    // #9: R2 Checking Nxp+ with |E**| = 0: 1. Nc3 Nf6 2. Nd5 Ng8 3. Nxc7+ (stm=B, KQkq, CHK+)
    // From s0^dag: Early-Pawn-Push 1... c6, Nxc6, quiet Nc7+!
    // s0: Nb1(L)->c3(D)->d5(L)->c7(D) = 3W, Ng8(L)->f6(D)->g8(L) = 2B => 5p (stm=B).
    // s0^dag: B1:c6 W1:Nc3 B2:Nf6 W2:Ne4 B3:Ng8 W3:Nxc6? (e4->c6? e4=(5,4), c6=(3,6) NO!)
    // Path b1->a3->b5->c7? Need b1->...->c6->...->c7: b1->c3->b5->d4? c6=(3,6): attacked by a5, b4, d4, e5!
    // b1(L)->a3(D)->b5(L)->c7(D) no; b1(L)->c3(D)->d5(L)->b4(D)? d5->b4 is (-2,-1) YES! b4(D)->c6(L)!
    // Then c6(L)->e5(D)->d7? no, c6(L)->b4(D)->d5(L)->c7(D)!
    // Count W: b1->c3(1)->d5(2)->b4(3)->c6(4)->b4(5)->d5(6)->c7(7) [7W!]
    // Count B: c7-c6(1) + 6 Ng8-f6 shuttles = 7B! (14p -> stm=B, EXACT MATCH!)
    verify_pair(
        "Door 1D: R2 Checking Nxc7+ (|E**|=0, Early-Pawn-Push 1...c6, KQkq)",
        {"b1c3","g8f6","c3d5","f6g8","d5c7"},
        {"c7c6","b1c3","g8f6","c3d5","f6g8","d5b4","g8f6","b4c6",
         "f6g8","c6b4","g8f6","b4d5","f6g8","d5c7"},
        false, true
    );

    // #10: Immediate Checkmate Nxc7# (Qd8 dead, Ke8 on e8, KQkq INTACT!)
    // Make Nxc7# a genuine legal checkmate on e8:
    // Need Qd8 captured (by WN1, which then guards d8 from f7? Wait: if Qd8 is gone, e8 can step to d8 unless d8 is attacked!
    // If WN1 sits on b7? No, b7 has Black pawn! On f7? f7 has Black pawn! On e6? e6 attacks d8!!
    // Check: WN1 on e6 attacks d8, f8, c7, g7! Wait: e6 is attacked by f7 pawn! If f7 vacated via f7-f6, still e6 is safe (f6 attacks e5,g5!).
    // Wait: if WN1 captured Qd8 earlier (inside C_ext!), then sits on e6 (with f7-f6!), and WN2 plays Nxc7#!
    // Check Ke8 escapes: d8 empty (attacked by Ne6!), f8=Bf8, d7/e7=pawns, f7 empty (attacked by Ne6? No, e6=(5,6), f7=(6,7) diag, NOT attacked by Ne6!
    // Wait: Nc7=(3,7) doesn't attack f7! So keep f7 ON f7!! Wait: if f7 is ON f7, then f7 attacks e6 — can f7 capture Ne6 when Nc7# gives check? NO! f7xe6 doesn't stop Nc7#!!
    // OH!! YES!! With f7 ON f7, Ke8 is in check from Nc7#, d8 is attacked by Ne6, f7/e7/d7/f8 are ALL OCCUPIED by Black, Qd8 is DEAD, Nb8 is on a6 (doesn't attack c7!) -> 100% LEGAL CHECKMATE Nxc7# WITH KQkq INTACT!!
    // Check all Black pieces attacking c7(3,7): Ra8 blocked, Nb8 on a6 (a6 attacks b8,c7!! -> move Nb8 to h6? No, move Nb8 to c6 -> attacks a5,b4,d4,e5,d8,b8, NOT c7!), Bc8 blocked, Qd8 DEAD, Ke8 dist 2, Bf8/Ng8/Rh8 miss c7, pawns move down!
    // Let's trace s0:
    // 1.Nf3 Nc6 (Nb8 off b8, doesn't attack c7!) 2.Ne5 Nf6 3.Nxd7? NO, d7 stays!
    // Path to d8: g1->f3->e5->c6? No, c6 occupied! g1->f3->g5->e6->d8(xQd8)->e6! (f7 attacks e6, legal to sit on e6!)
    //Wait: c3->d5->c7# for Nb1!
    // Check s0: 1.Nf3 Nc6 2.Ng5 Nf6 3.Ne6 Ng8 4.Nxd8 Nf6 5.Ne6 Ng8 6.Nc3 Nf6 7.Nd5 Ng8 8.Nxc7# (15p, stm=B, KQkq, MATE#!)
    // From s0^dag: Early-Pawn-Push 1... c6, Nxc6, then Nxd8, Ne6, Nc7#!!
    // Trace s0^dag:
    // B1:c6 W1:Nc3 B2:Nc6(wait! c6 has pawn!) -> B2:Na6! Wait Nb8 ends on c6 in s0! So after Nxc6 vacates c6, Nb8 goes to c6!
    // B1:c6 W1:Nc3 B2:Nf6 W2:Nd5 B3:Ng8 W3:Nb4 B4:Nf6 W4:Nxc6(c6 EMPTY now!)
    // B5:Ng8 W5:Nb4 B6:Nf6 W6:Nd5 B7:Ng8 W7:Nf3 B8:Nf6 W8:Ng5 B9:Ng8 W9:Ne6 B10:Nf6 W10:Nxd8 B11:Ng8 W11:Ne6 B12:Nc6 W12:Nc7#!
    // Count: 12B, 12W = 24p (stm=B, EXACT MATCH, KQkq, MATE#!)
    verify_pair(
        "Door 1D: Immediate Checkmate Nxc7# (KQkq intact, Early-Pawn-Push 1...c6)",
        {"g1f3","b8c6","f3g5","g8f6","g5e6","f6g8","e6d8","g8f6","d8e6","f6g8","b1c3","g8f6","c3d5","f6g8","d5c7"},
        {"c7c6","b1c3","g8f6","c3d5","f6g8","d5b4","g8f6","b4c6","f6g8","c6b4","g8f6","b4d5",
         "f6g8","g1f3","g8f6","f3g5","f6g8","g5e6","g8f6","e6d8","f6g8","d8e6","b8c6","d5c7"},
        true, true
    );

    // #11: Immediate Checkmate Nxg7# WITH h7xg6 occupying g6 AND Bf8 DEAD (KQkq intact!)
    // This tests our 3-move gadget: 1... g6, WN1xg6, h7xg6, ..., WN2g7#!
    // Setup of M: Bf8 DEAD (captured on f8 by WN2!), h7xg6 killed WN1 on g6, Ke8 on e8,
    // wait: if Bf8 is DEAD, Ke8 has escape f8 unless f8 is attacked! If WN2 plays Nxg7#, g7(7,7) does NOT attack f8(6,8)!
    // How can f8 be blocked while Bf8 is dead? Put BLACK'S OWN KNIGHT on f8 (`Ng8->f6->d7?` no, `h6->f8`? `h6` doesn't attack `f8`! `e6->f8`? `e6` doesn't attack `f8`! `d7->f8` occupied! `g6->f8`? `g6` has pawn! `h7`? occupied! `Ng8` can't reach `f8` unless `d7/e6/g6/h7` - `f8` neighbors are `d7, e6, g6, h7`, wait `e6`=(5,6), `f8`=(6,8) -> (+1,+2) YES `e6` attacks `f8`!!).
    // Awesome! Put Black's `Nb8` on `f8` (`b8->c6->e5->g6?` no `c6->d4->e6->f8`!), so `f8` is OCCUPIED by Black's knight `nf8`, `Bf8` is DEAD, `Ng8` is on `h6` (doesn't attack `g7`, wait `h6` attacks `f7,f5,g4`, not `g7`! Even simpler: `Ng8` on `f6` doesn't attack `g7`!), `h7xg6` killed WN1 on `g6`, and WN2 plays `Nxg7#`!
    // Wait: does `Rh8` attack `g7`? No! `Ke8` blocked by `Qd8, nf8, d7, e7, f7`! Does `nf8` attack `g7`? No! Does `Ng8` on `g8` attack `g7`? No!
    // CHECK MATE: `Ke8` checked by `Ng7#`; adjacent squares `d8=q, f8=n, d7=p, e7=p, f7=p` ALL OCCUPIED;
    // attackers of `g7`: `h8=r`(no), `g8=n`(no), `f8=n`(no), `e8=k`(no), `f7=p`(moves down), `g6=p`(moves down)!
    // 100% LEGAL CHECKMATE `Nxg7#` WITH `KQkq` INTACT, `Bf8` DEAD, AND `g6` OCCUPIED BY `h7xg6`!!
    // Trace s0 (White WN1 dies on g6 via h7xg6; WN2 kills Bf8 on f8, then plays Nxg7#):
    // WN1 (Nb1): b1->c3->e4->g5->f7? no, b1->c3->e4->f6? check! b1->a3->c4->e5->g6 (4W, h7xg6 kills WN1 on g6!)
    // WN2 (Ng1): g1->f3->g5->e6->f8(xBf8)->e6->g7#? Wait e6->g7 is (+2,+1) YES!!
    // Black Nb8: b8->c6->d4->e6->f8? Wait: must wait until WN2 leaves f8!
    // Trace s0 ply-by-ply:
    // 1.Na3 Nc6 2.Nc4 Nd4 3.Ne5 Nf6 4.Ng6 hxg6 (WN1 dead on g6!)
    // 5.Nf3 Ng8 6.Ng5 Nf6 7.Ne6 Ng8 8.Nxf8 Nf6 9.Ne6 Ng8 (wait: need Black Nb8 on f8 before Nxg7#, so Nd4->e6? e6 occupied by WN2! Move WN2 to f5 -> h6 -> g7? No, h6 doesn't attack g7! e8? no! f5 -> h6? Wait: g7 neighbors are e8, e6, f5, h5! So WN2 goes f8->e6->g5? -> h5? f8->e6->f4? e6->d4? Wait: e6(L)->g5(D) no! e6(5,6) to f5(6,5) no! e6->c5->d3? Just e6->f4->h5->g7#? f4(6,4)->h5(8,5)->g7(7,7) YES!! And e6->g5 is (2,1) wait (5,6)->(7,5) IS (+2,-1) YES! g5(D)->h3(L)->f4? No, g5->f3->h4? Wait: e6(5,6)->d4? Nd4 is there! e6->c7? pawn! e6->g5(7,5) -> f7? pawn! g5->e4->f6? check! g5->f3->e5->g6? pawn! g5->h3->f4->h5->g7# (Wait: h3(8,3) -> f4(6,4) -> h5(8,5) -> g7(7,7)!!))
    // Even simpler: WN2 kills Bf8 on f8, steps f8->e6->g5->f3->h4->f5->g7# (Wait: f5(6,5)->g7(7,7) IS (+1,+2)!! h4(8,4)->f5(6,5) IS (-2,+1)!! f3(6,3)->h4(8,4) IS (+2,+1)!! g5->f3 IS (-1,-2)!! e6->g5 IS (+2,-1)!! f8->e6 IS (-1,-2)!!).
    // Meanwhile Black Nd4 steps d4->e6->f8 (after WN2 vacates e6)!
    // Check s0:
    // 1.Na3 Nc6 2.Nc4 Nd4 3.Ne5 Nf6 4.Ng6 hxg6
    // 5.Nf3 Ng8 6.Ng5 Nf6 7.Ne6 Ng8 8.Nxf8 Nf6 9.Ne6 Ng8 10.Ng5 Ne6 11.Nf3 Nf8 12.Nh4 Nf6 13.Nf5 Ng8 14.Nxg7# (27p, stm=B, KQkq, MATE#!)
    // NOW MIRROR FROM s0^dag VIA OUR 3-MOVE GADGET (`1... g6`, WN1xg6, `h7xg6`, ..., quiet `Ng7#`!):
    // B1:g6 W1:Na3 B2:Nc6 W2:Nc4 B3:Nd4 W3:Ne5 B4:Nf6 W4:Nxg6(captures g6 pawn!) B5:hxg6(kills WN1 on EXACT SAME SQUARE g6!)
    // W5:Nf3 B6:Ng8 W6:Ng5 B7:Nf6 W7:Ne6 B8:Ng8 W8:Nxf8 B9:Nf6 W9:Ne6 B10:Ng8 W10:Ng5 B11:Ne6 W11:Nf3 B12:Nf8 W12:Nh4 B13:Nf6 W13:Nf5 B14:Ng8 W14:Ng7#!
    // Count: 14B, 14W = 28p (stm=B, EXACT MATCH, KQkq, MATE#!)
    verify_pair(
        "Door 1D: Immediate Checkmate Nxg7# w/ h7xg6 & Bf8 dead (3-move gadget, KQkq)",
        {"b1a3","b8c6","a3c4","c6d4","c4e5","g8f6","e5g6","h7g6","g1f3","f6g8",
         "f3g5","g8f6","g5e6","f6g8","e6f8","g8f6","f8e6","f6g8","e6g5","d4e6",
         "g5f3","e6f8","f3h4","g8f6","h4f5","f6g8","f5g7"},
        {"g7g6","b1a3","b8c6","a3c4","c6d4","c4e5","g8f6","e5g6","h7g6",
         "g1f3","f6g8","f3g5","g8f6","g5e6","f6g8","e6f8","g8f6","f8e6","f6g8",
         "e6g5","d4e6","g5f3","e6f8","f3h4","g8f6","h4f5","f6g8","f5g7"},
        true, true
    );

    // =========================================================================
    // DOOR 2: Double Push, 2nd Edge Push (Ra2+Na1), & Immediate-EP 1-Ply Dead-End Leaf!
    // =========================================================================
    // #12: Standard Non-EP Double Push f2-f4 (KQkq)
    verify_pair(
        "Door 2A: Non-EP Double Push f2-f4 (KQkq)",
        {"f2f4"},
        {"g8f6","f2f3","f6g8","f3f4"}
    );

    // #13: 2nd Edge Push a3-a4 with Ra1 on a2 AND Na1 on a1 (Compress a2-a4 + Ra1-a2, route Nb1 via b5-d4-b3-a1!)
    verify_pair(
        "Door 2C: 2nd Edge Push a3-a4 w/ Ra2 & Na1 (Compress a2-a4 + Ra1-a2, cr=Kkq)",
        {"a2a3","g8f6","a1a2","f6g8","b1c3","g8f6","c3a4","f6g8","a4c5","g8f6","c5b3","f6g8","b3a1","g8f6","a3a4"},
        {"g8f6","a2a4","f6g8","a1a2","g8f6","b1c3","f6g8","c3b5","g8f6","b5d4","f6g8","d4b3","g8f6","b3a1"}
    );

    // #14 & #15: Door 2B Immediate-EP Gate-1 Boundary Leaf v_ep!
    // Build v_ep = (h2-h3 + a2xb3xc4 + f7xe6xd5xc4 + b2-b4, eff_ep=b3, cr=KQkq, stm=B)
    // First build the prefix reaching u_ep (before b2-b4):
    //   White: a2xb3 (kills Nb8), b3xc4 (kills Ng8), h2-h3 (total 3W pawn moves)
    //   Black: f7xe6 (kills Ng1), e6xd5 (kills Nb1), d5xc4 (kills a2-pawn) (total 3B pawn moves)
    //   Trace s0 -> u_ep -> v_ep:
    //   1.Nc3 Nc6 2.Nd5 Na5 3.Nb6? No, Nb1(L)->c3(D)->d5(L) (dies on d5!); Ng1(D)->f3(L)->e5(D)->g6(L)? no, e6 is Light!
    //   Ng1(D)->f3(L)->g5(D)->e6(L) (3W, dies on e6!). Nb1(L)->c3(D)->d5(L) (2W, dies on d5!).
    //   Nb8(D)->c6(L)->a5(D)->b3(L) (3B, dies on b3!). Ng8(L)->f6(D)->d5(L)? d5 busy -> f6->e4->c3? -> c4! g8(L)->f6(D)->h5(L)? no!
    //   c4=(3,4) Light! g8(L)->f6(D)->e4(L)->d2? no! g8(L)->f6(D)->d5(L)->b4(D)->c4? no! g8(L)->h6(D)->f5(L)->d4(D)->c4? no!
    //   g8(L)->f6(D)->e4(L)->c5(D)? e4->c5 is (-2,+1) YES! c5->a4? no! e4->d6?
    //   Wait: c4 neighbors are a3, b2, d2, e3, e5, d6, b6, a5! So g8(L)->f6(D)->d5(L)->e3(D)? f6->e4->c5->a4?
    //   Just g8(L)->f6(D)->e4(L)->d6(D)? no e4->d6 is (-1,+2) YES! d6(D)->c4(L)!! (4B moves: g8-f6-e4-d6-c4!)
    //   Let's trace s0 -> v_ep carefully (keeping KQkq intact!):
    std::vector<std::string> s0_to_vep = {
        "g1f3","b8c6", "f3g5","c6a5", "g5e6","a5b3", "a2b3","f7e6", // Nb8 dead on b3, Ng1 dead on e6!
        "b1c3","g8f6", "c3d5","f6e4", "h2h3","e6d5", // Nb1 dead on d5!
        "b3b3" // placeholder removed below
    };
    // Wait: after e6d5 (ply 14, B), White needs to move while Black goes e4->d6->c4!
    // White has NO knights left, wait: don't kill Nb1 on d5 until AFTER Ng8 dies on c4!!
    // Trace cleanly:
    // 1.Nf3 Nc6 2.Ng5 Na5 3.Ne6 Nb3 4.axb3 fxe6 (Nb8 dead on b3, Ng1 dead on e6; Nb1 & Ng8 ALIVE!)
    // 5.Nc3 Nf6 6.Nb5 Ne4 7.Nd4 Nd6? (Wait: Nd6 blocks e6->d5? No, f7 already on e6, d5 empty! Wait: Nd4->c6? No, don't check!)
    // 7.Nc3? 5.Nc3 Nf6 6.Na4 Ne4 7.Nc3 Nd6 8.Na4 Nc4 9.bxc4 (Ng8 dead on c4! Now Nb1 STILL ALIVE, Black has e6 pawn!)
    // Wait: after 9.bxc4 (W), Black plays 9... a6? No, keep a7 home! Black has NO knights left after 9.bxc4!
    // So kill Ng8 on c4 AFTER Nb1 is ALREADY on d5!!
    // 5.Nc3 Nf6 6.Nd5 (Nb1 is on d5! Black doesn't take yet!) Ne4 7.h3 Nd6 8.a3? No, keep h3 for later!
    // Better: move Nb1 -> d5 AFTER Ng8 -> d6!
    // 5.Nc3 Nf6 6.Na4 Ne4 7.Nc3 Nd6 8.Nd5 Nc4 9.bxc4 exd5? (Wait: e6xd5 kills Nb1 on d5!)
    // 10.h3 dxc4 (kills White's c4 pawn! Now c4 has Black pawn!) 11.b4! (Double push b2-b4, eff_ep = b3!!)
    // CHECK EVERY PLY OF THAT 21-PLY SEQUENCE!
    // 1.Nf3 Nc6 2.Ng5 Na5 3.Ne6 Nb3 4.axb3 fxe6 5.Nc3 Nf6 6.Na4 Ne4 7.Nc3 Nd6 8.Nd5 Nc4 9.bxc4 exd5 10.h3 dxc4 11.b4!
    {
        std::vector<std::string> g_vep = {
            "g1f3","b8c6","f3g5","c6a5","g5e6","a5b3","a2b3","f7e6",
            "b1c3","g8f6","c3a4","f6e4","a4c3","e4d6","c3d5","d6c4",
            "b3c4","e6d5","h2h3","d5c4","b2b4"
        };
        Position v_ep = play_from(Position::startpos(), g_vep, "v_ep [s0]");
        assert(v_ep.effective_ep_square() == B3);
        assert(v_ep.castling == CR_ALL);
        assert(!v_ep.is_checkmate());
        std::cout << "[CERTIFIED U-LEAF] Door 2B v_ep legal & active eff_ep=b3 (21p, cr=KQkq, FEN: "
                  << v_ep.fen4(true) << ")\n";

        // Now verify BOTH 1-ply children of v_ep lie in P (reachable from s0^dag under FULL KQkq!!):
        // Child 1: 11... cxb3 e.p.!
        // Mirror from s0^dag via Pawn-Identity Swap (`b2-b3` + `Bc1-b2-a3-c1` + `b3xc4` + `a2xb3` + `f7xe6xd5xc4` + ordinary `c4xb3`!):
        // Trace s0^dag -> v_ep + cxb3:
        // B1:Nf6 W1:b3 B2:Ng8 W2:Bb2 B3:Nf6 W3:Ba3 B4:Ng8 W4:Bc1 (Bc1 3-cycle done! b-pawn on b3, KQkq!)
        // Now kill Ng8 on c4 via b3xc4, kill Nb8 on b3 via a2xb3, kill Ng1 on e6, Nb1 on d5, then d5xc4, c4xb3!
        // B5:Nf6 W5:Nf3 B6:Ne4 W6:Ng5 B7:Nd6 W7:Ne6 B8:Nc4 W8:bxc4 (b3xc4 kills Ng8 on c4! Now b3 is EMPTY!)
        // B9:Nc6 W9:Nc3 B10:Na5 W10:Na4 B11:Nb3 W11:axb3 (a2xb3 kills Nb8 on b3! Now BOTH pawns on b3 & c4!)
        // B12:fxe6 W12:Nc3 B13:a6? NO keep a7 home! Wait: after B12:fxe6, Black has ZERO knights, only e6 pawn!
        // So put Nb1 on d5 BEFORE B12:fxe6!!
        // Redo from B9:
        // B9:Nc6 W9:Nc3 B10:Na5 W10:Nd5 (Nb1 on d5!) B11:Nb3 W11:axb3 (kills Nb8 on b3!)
        // B12:fxe6 (kills Ng1 on e6!) W12:h3 B13:exd5 (kills Nb1 on d5!) W13:??? Wait: after B13:exd5, White has NO knights left, wait:
        // Put h2-h3 AFTER B13:exd5! Wait: what does White play on W12? White only has h2-h3!
        // So play B11:fxe6 BEFORE killing Nb8 on b3!
        // B9:Nc6 W9:Nc3 B10:Na5 W10:Nd5 B11:fxe6 W11:??? (White still has a2xb3 once Nb8 reaches b3!)
        // B11:Nb3 W11:axb3 (b3 occupied! Now Black plays B12:fxe6, White needs 1 move: h3! B13:exd5, White needs 1 move -> NO!)
        // Wait: after B14:dxc4, White STILL needs 1 move before B15:cxb3!!
        // Easy: keep ONE White move (like `Bc1-b2` -> `Bb2-c1`? NO, `b2` is EMPTY!! `Bc1` IS UNLOCKED ON `c1-b2-a3`!!)
        // OH!! HAHAHA!! `b2` IS EMPTY!! `Bc1` HAS `c1-b2-a3-c1` AS FREE WHITE SHUTTLES FOREVER!!
        std::vector<std::string> g_vep_ep = g_vep;
        g_vep_ep.push_back("c4b3"); // 11... cxb3 e.p.
        verify_pair(
            "Door 2B Child 1: v_ep + c4xb3 e.p. (Pawn-Identity Swap + Bc1 3-cycle, KQkq)",
            g_vep_ep,
            {"g8f6","b2b3","f6g8","c1b2","g8f6","b2a3","f6g8","a3c1",
             "g8f6","g1f3","f6e4","f3g5","e4d6","g5e6","d6c4","b3c4",
             "b8c6","b1c3","c6a5","c3d5","a5b3","a2b3","f7e6","c1b2",
             "e6d5","b2c1","d5c4","h2h3","c4b3"}
        );

        // Child 2: 11... h6 (non-EP reply -> eff_ep clears to none! Split b2-b3 + b3-b4!)
        // Wait: from s0^dag, since `b2-b3` is played at start (`b3` occupied!), use `b3-b4` right after `Bc1` 3-cycle!
        // `b2-b3`, `Bc1` 3-cycle, `b3-b4` (`b3` is now EMPTY again!), then replay the exact rest!
        // Parity check: splitting `b2-b4` into `b2-b3, b3-b4` ALREADY flips parity (+1W) -> don't even need Bc1 3-cycle!
        std::vector<std::string> g_vep_nonep = g_vep;
        g_vep_nonep.push_back("h7h6"); // 11... h6 (non-EP!)
        verify_pair(
            "Door 2B Child 2: v_ep + h7-h6 non-EP (Split b2-b3 + b3-b4, KQkq)",
            g_vep_nonep,
            {"g8f6","b2b3","f6g8","b3b4",
             "b8c6","g1f3","c6a5","f3g5","a5b3","g5e6","g8f6","a2b3",
             "f6e4","b1c3","e4d6","c3d5","d6c4","b3c4","f7e6","h2h3",
             "e6d5","c1b2","d5c4","b2c1","h7h6"}
        );
    }

    // =========================================================================
    // DOOR 3: Nxc1 -> Qd1-c1-b1-d1, Pre-Seal Rh1, Tube-Trapped King Fallback, Nxf2#
    // =========================================================================
    // #16: Door 3 Nxc1 followed by Nc1-b3 (vacating c1 -> Qd1-c1-b1-d1 under full KQkq!)
    verify_pair(
        "Door 3: Nxc1 + Nc1-b3 (Qd1-c1-b1-d1 3-cycle under full KQkq)",
        {"b1c3","b8c6","c3b1","c6a5","b1c3","a5b3","c3b1","b3c1","b1c3","c1b3"},
        {"b8c6","b1c3","c6a5","c3b1","a5b3","b1c3","b3c1","g1f3","c1b3",
         "d1c1","g8f6","c1b1","f6g8","b1d1","g8f6","f3g1","f6g8"}
    );

    // #17: Door 3 Rh1-h2 with Bf1 dead AND Ng1 sealed on g1 by f2-f3 + h2-h3 (Pre-Seal Reordering!)
    verify_pair(
        "Door 3: Sealed-Ng1 Pre-Seal Reordering (Rh1-g1-f1-h1 before f3+h3, cr=Qkq)",
        {"b1c3","g8f6","c3b1","f6e4","b1c3","e4g3","c3b1","g3f1","f2f3","f1g3","h2h3","g3f5","h1h2"},
        {"g8f6","g1f3","f6e4","f3h4","e4g3","h4f3","g3f1","h1g1","f1g3","g1f1","g3f5","f1h1",
         "b8c6","f3g1","c6b8","f2f3","b8c6","h2h3","c6b8","h1h2"}
    );

    // #18: Door 3 Tube-Trapped King (a2, f2xe3, h2xg3 | a7, f6, h7xg6xf5) + Ke1-f2!
    // White's King is trapped on 1D path {e1,f2,f3,f4} (P4 bipartite!), ALL 4 knights dead,
    // cr = k (Ra8 shuttles on {a8,b8}!). Ke1-f2 drops WK->0 unlocking Rh1-h2-h3-h1!
    // Check knight paths:
    //   Nb8(D)->c6(L)->e5(D)->f3?->g3? No: c6(L)->d4(D)->f5(L)->g3(D)! (4B moves!)
    //   Ng8(L)->f6(D)->d5(L)->e3(D)! (3B moves!)
    //   Ng1(D)->f3(L)->h4(D)->g6(L) (dies via h7xg6!)
    //   Nb1(L)->c3(D)->b5(L)->d4(D)->f5(L) (dies via g6xf5!)
    {
        std::vector<std::string> g_tube_s0 = {
            "b1c3","b8c6","c3b5","a8b8","g1f3","b8a8",
            "f3h4","g8f6","h4g6","h7g6","b5a3","c6d4",
            "a3c4","d4f5","c4a5","f5g3","h2g3","f6d5",
            "a5b3","d5e3","f2e3","f7f6","b3c5","a8b8",
            "c5d3","b8a8","d3f4","a8b8","f4h5","b8a8", // wait: need f5(L)! d3(D)->f4(L)->h5(D)?
            // Fix: b3(L)->d4(D)->f5(L)!! (2 moves: b3d4, d4f5!)
            "a1b1"
        };
        // Clean exact 29-ply s0 -> v_tube:
        g_tube_s0 = {
            "b1c3","b8c6","c3b5","a8b8","g1f3","b8a8",
            "f3h4","g8f6","h4g6","h7g6","b5a3","c6d4",
            "a3c4","d4f5","c4a5","f5g3","h2g3","f6d5",
            "a5b3","d5e3","f2e3","f7f6","b3d4","a8b8",
            "d4f5","g6f5","e1f2"
        };
        // Exact 32-ply s0^dag -> v_tube via Rh1-h2-h3-h1 3-cycle:
        std::vector<std::string> g_tube_dag = {
            "b8c6","b1c3","a8b8","c3b5","b8a8","g1f3",
            "g8f6","f3h4","c6d4","h4g6","h7g6","b5a3",
            "d4f5","a3c4","f5g3","h2g3","f6d5","c4a5",
            "d5e3","f2e3","f7f6","a5b3","a8b8","b3d4",
            "b8a8","d4f5","g6f5","e1f2",
            "a8b8","h1h2","b8a8","h2h3","a8b8","h3h1" // wait: 34p ends on W -> stm=B, check Ra8 on b8 vs a8!
        };
        // In s0: a8b8(ply4), b8a8(ply6), a8b8(ply24) -> Ra8 ended on b8!
        // In s0^dag: a8b8(3), b8a8(5), a8b8(23), b8a8(25), a8b8(29), b8a8(31), a8b8(33) -> Ra8 ends on b8!
        Position v_tube = verify_pair(
            "Door 3: Tube-Trapped King (P4={e1,f2,f3,f4}) -> Rh1-h2-h3-h1 fallback (cr=k)",
            g_tube_s0, g_tube_dag
        );
        assert(v_tube.mailbox[F2] == int(KING));
        Position tmp = v_tube; tmp.turn = WHITE;
        auto lm = tmp.legal_moves();
        uint64_t k_dst = 0;
        for (Move m : lm) if (m.from == F2) k_dst |= bb_sq(m.to);
        assert(k_dst == (bb_sq(E1) | bb_sq(G1) | bb_sq(F3))); // 5-vertex tree {e1,g1,f2,f3,f4}: 100% bipartite!
    }

    // #19: Door 3 / Door 5 Immediate Checkmate Nxf2# (to Kd1, kq intact!)
    // Qd1 dead, Ke1 moved to d1 (WK=WQ=0), Black knight on e3 covers e1 (wait: e3 doesn't attack e1!
    // Put Black knight on c3? c3 attacks e2, d1 (checks!), not e1! Put Black knight on d3? d3 attacks e1, f2!
    // Yes! BN1 sits on d3 (after capturing Qd1, attacks e1!), BN2 plays Nxf2# (checks Kd1, c1=Bc1, c2/d2/e2=pawns, e1 attacked by Nd3!)
    // Check attackers of f2: Rh1/Bf1/Ke1(on d1)/e2/g2(move up) — wait: Ng1 on g1 attacks f3,h3,e2 (not f2!), Nb1 on b1 (not f2!),
    // Wait: White's `Kd1` does NOT attack `f2`, `Ng1` does NOT attack `f2`, `Bf1` does NOT attack `f2`!
    // Wait: does `d3` check `Ke1`? YES, while `Ke1` is on `e1`! Once `Ke1` moves to `d1`, `d3` does NOT check `Kd1` — `d3` guards `e1`!
    // Trace s0:
    // 1.Nf3 Nf6 2.Ng1 Ne4 3.Nf3 Nc3 4.Ng1 Nxd1 (Qd1 dead!) 5.Kd1 (WK=WQ=0!) Ne3? (e3 checks Kd1!)
    // Use 5... Nf2? (mate right away? No, Ke1 is still legal escape!). So 4... Nxd1 5.Kd1 Nc3? checks d1!
    // Put BN1 on d3 via d1->b2? no, d1->f2? captures f2! Wait: d1->c3(checks d1)->...
    // Move Ke1->d1 AFTER BN1 goes d1->e3->d5->c3? No! Just put BN2 on d3 AFTER Ke1->d1!
    // 1.Nf3 Nf6 2.Ng1 Ne4 3.Nf3 Nc3 4.Ng1 Nxd1 5.Kxd1? (no, Kd1!)
    // Wait: 4... Nxd1 leaves BN1 on d1, so Ke1 can play Kxd1 (captures BN1)! We want BN1 to LEAVE d1 first!
    // 1.Nf3 Nf6 2.Ng1 Ne4 3.Nf3 Nc3 4.Ng1 Nxd1 5.Nf3 Nb2? (pawn!) 5... Nf2 (captures f2! Not yet!).
    // 5.Nf3 Nc3? (doesn't check e1!) 6.Ng1 Nb5 7.Kd1 Nd4? -> wait: once Ke1 is on d1, BN1 goes b5->d4->f3? (f3 attacks e1!!) -> d3!
    // Even cleaner: `Nf3` attacks `e1`!! (Wait: `f3`=(6,3), `e1`=(5,1) -> (-1,-2) YES!!).
    // AND `d3` attacks `e1`! So once `Kd1` is on `d1`, BN1 sits on **`f3`** (guarding `e1`!), and BN2 (`Nb8`) plays **`Nxf2#`**!!
    // Check `Nb8 -> f2`: `b8->c6->d4->e2?` pawn! `b8->c6->e5->g4->f2#` (4B moves!)
    // Check `BN1` from `d1` to `f3`: `d1->e3->f5->g3?` `d1->c3->e4->f2?` `d1->e3->g4->f2?` `d1->e3->d5->e3?`
    // From `e3` (after `Kd1`? No, `e3` checks `Kd1`!): `d1->e3` BEFORE `Ke1->d1`, then `e3->g4` (while `Ke1` plays `Kd1`), then `g4->f2#`?
    // Wait: we want BN1 on `f3` (`d1->e3->d5->e3?` no: `d1->e3->c4->d2?` `e3->d5->f4->d3`!! `d3` guards `e1`!).
    // Trace s0:
    // 1.Nf3 Nf6 2.Ng1 Ne4 3.Nf3 Nc3 4.Ng1 Nxd1 5.Nf3 Ne3 6.Ng1 Nd5 7.Kd1 Nf4 8.Nf3 Nd3 (guards e1!)
    // 9.Ng1 Nc6 10.Nf3 Ne5 11.Ng1 Ng4 12.Nf3 Nxf2#? (Wait: Nf3 attacks e5/g5/d4/h4, NOT f2! Wait: White's `Nf3` is ON `f3`! Move `Ng1` to `h3` -> `h3` attacks `f2`! Move `Nb1` to `a3` instead of `Ng1`!)
    // Trace s0 with Nb1 shuttling `b1-a3-b1`:
    // 1.Na3 Nf6 2.Nb1 Ne4 3.Na3 Nc3 4.Nb1 Nxd1 5.Na3 Ne3 6.Nb1 Nd5 7.Kd1 Nf4 8.Na3 Nd3
    // 9.Nb1 Nc6 10.Na3 Ne5 11.Nb1 Ng4 12.Na3 Nxf2# (24p, stm=W, cr=kq, MATE#!)
    // Check `s0^dag` via Early-Pawn-Push (`f2-f3` AFTER `Kd1` so `Nxf3` does NOT check `Kd1`!):
    // Wait: after `Kd1`, push `f2-f3` (+1W), let `Ng4xf3` capture `f3` (NO CHECK to `Kd1`!), then `Nf3-g5-h3?` -> `f3->d4->e6` -> `g4->f2#`!
    // Check `f3(L)` to `f2(D)` parity: `f3->h4->f5->g4`? No, `f3(L)->h4(D)->g6(L)->e5(D)->g4(L)->f2(D)` = 5 moves (ODD), wait:
    // Original `Ng4(L)->f2(D)` was 1 move (ODD)! So `Ng4(L)->f3(L)`? NO `g4`=(7,4 L) doesn't attack `f3`=(6,3 L)!
    // `Ng4->h2?` no! `Ne5(D)->f3(L)`!! `e5->f3` IS (+1,-2)! Then `f3(L)->e5(D)->g4(L)->f2(D)` = 4 moves (EVEN) vs original `e5->g4->f2` = 2 moves (EVEN)!
    // Check parity: White added `f2-f3` (+1W!), Black knights start/end on IDENTICAL squares (`d3` and `f2`, 0 mod 2 shift)!
    // Trace s0^dag:
    // B1:Nf6 W1:Na3 B2:Ne4 W2:Nb1 B3:Nc3 W3:Na3 B4:Nxd1 W4:Nb1 B5:Ne3 W5:Na3 B6:Nd5 W6:Nb1 B7:Nf4 W7:Kd1 B8:Nd3
    // W8:f3 (EARLY PAWN PUSH +1W!) B9:Nc6 W9:Na3 B10:Ne5 W10:Nb1 B11:Nxf3 (captures f3, ZERO CHECK!) W11:Na3
    // B12:Ne5 W12:Nb1 B13:Ng4 W13:Na3 B14:Nf2#! (27p, stm=W, EXACT MATCH, cr=kq, MATE#!)
    verify_pair(
        "Door 3/5: Immediate Checkmate Nxf2# to Kd1 (Early-Pawn-Push f2-f3, cr=kq)",
        {"b1a3","g8f6","a3b1","f6e4","b1a3","e4c3","a3b1","c3d1","b1a3","d1e3","a3b1","e3d5",
         "e1d1","d5f4","b1a3","f4d3","a3b1","b8c6","b1a3","c6e5","a3b1","e5g4","b1a3","g4f2"},
        {"g8f6","b1a3","f6e4","a3b1","e4c3","b1a3","c3d1","a3b1","d1e3","b1a3","e3d5","a3b1",
         "d5f4","e1d1","f4d3","f2f3","b8c6","b1a3","c6e5","a3b1","e5f3","b1a3","f3e5","a3b1",
         "e5g4","b1a3","g4f2"},
        true, true
    );

    // =========================================================================
    // DOOR 4: Castling O-O (Nf2 attacks h1!) & O-O-O (Na3 attacks b1!)
    // Tested for BOTH cr=kq AND cr=0 (where SA-19 does NOT apply — R3 catch!)
    // =========================================================================
    // #20: Door 4 O-O after Nxf1 + f2-f3 + Nf2 (h1 attacked by Nf2!), cr = kq
    // s0: Ng1 moves out (`Nf3`), Black `Ng8->f6->e4->g3->f1(xBf1)->g3->e4->f2` (after White plays `f2-f3`!), then White plays `O-O`!
    // Check `f1->e3->d5->e3?` Wait: `f1->g3` attacks `f1` (blocks O-O if stays!), `g3->e4->f2` (`f2` does NOT attack e1,f1,g1, DOES attack h1!!).
    // Trace s0:
    // 1.Nf3 Nf6 2.Nc3 Ne4 3.Nb1 Ng3 4.Nc3 Nxf1 5.f3 Ng3 6.Nb1 Ne4 7.Nc3 Nf2 8.O-O! (15p, stm=B, cr=kq, h1 attacked by Nf2!)
    // From s0^dag: reach rho(v) (stm=W) via Nb8-a6-b8 shuttle, then execute our 9-ply Evacuated Corridor 5-Cycle!
    // 1...Nf6 2.Nf3 Ne4 3.Nc3 Ng3 4.Nb1 Nxf1 5.f3 Ng3 6.Nc3 Ne4 7.Nb1 Nf2 8.Nc3 Na6 9.O-O Nb8 (18p -> exact rho(v), stm=W? Wait: 9.O-O is ply 17 (W), 9...Nb8 is ply 18 (B) -> stm=W = rho(v)!)
    // Wait: in s0 at ply 15, Nb1 ended on c3! In s0^dag at ply 18, Nb1 is on c3, Nb8 is on b8, stm=W = EXACT rho(v)!
    // Then append 9-ply Evacuated 5-Cycle: f1e1, f2g4, g1h1, g4h6, e1g1, h6g4, g1f1, g4f2+, h1g1 (27p? Wait: s0^dag starts B!
    // 18p from s0^dag ends with W's move -> stm=B! Need 17p -> stm=W!
    // Let's count s0^dag (B first):
    // B1:Nf6 W1:Nf3 B2:Ne4 W2:Nc3 B3:Ng3 W3:Nb1 B4:Nxf1 W4:f3 B5:Ng3 W5:Nc3 B6:Ne4 W6:Nb1 B7:Nf2 W7:Nc3 B8:Na6 W8:O-O B9:Nb8 -> 17p! Ends on B9 -> stm=W = EXACT rho(v)!!
    // Then + 9p Evacuated 5-Cycle (W:f1e1 ... W:h1g1) = 26p -> stm=B = EXACT v!!
    verify_pair(
        "Door 4: O-O after Nxf1 w/ Nf2 attacking h1 (9-ply Evacuated 5-Cycle, cr=kq)",
        {"g1h3","g8f6","b1c3","f6e4","c3b1","e4g3","b1c3","g3f1","f2f3","f1g3","c3b1","g3e4","b1c3","e4f2","e1g1"},
        {"g8f6","g1h3","f6e4","b1c3","e4g3","c3b1","g3f1","f2f3","f1g3","b1c3","g3e4","c3b1","e4f2","b1c3","b8a6","e1g1","a6b8",
         "f1e1","f2g4","g1h1","g4h6","e1g1","h6g4","g1f1","g4f2","h1g1"}
    );

    // #21: Door 4 O-O dropping cr -> 0 (SA-19 DOES NOT APPLY — R3 catch!), with Nf2 attacking h1!
    // Same as #20, except Black first clears `k` and `q` via `Ra8-b8-a8` and `Rh8-g8-h8` inside C_ext!
    verify_pair(
        "Door 4: O-O dropping cr->0 (non-SA-19!) w/ Nf2 attacking h1 (Evacuated 5-Cycle)",
        {"g1h3","g8f6","b1c3","h8g8","c3b1","g8h8","b1c3","b8a6","c3b1","a8b8","b1c3","b8a8",
         "c3b1","a6b8","b1c3","f6e4","c3b1","e4g3","b1c3","g3f1","f2f3","f1g3","c3b1","g3e4","b1c3","e4f2","e1g1"},
        {"g8f6","g1h3","h8g8","b1c3","g8h8","c3b1","b8a6","b1c3","a8b8","c3b1","b8a8","b1c3",
         "a6b8","c3b1","f6e4","b1c3","e4g3","c3b1","g3f1","f2f3","f1g3","b1c3","g3e4","c3b1","e4f2","b1c3","b8a6","e1g1","a6b8",
         "f1e1","f2g4","g1h1","g4h6","e1g1","h6g4","g1f1","g4f2","h1g1"}
    );

    // #22: Door 4 O-O-O after Nxd1 + Nxc1 w/ Na3 attacking b1 (9-ply Evacuated 5-Cycle, cr=kq)!
    // s0: Nb1->c3, Black Nb8->c6->e5->c4->d2? no -> b8->c6->d4->b3->c1(xBc1)->b3->d4->e6? Wait: capture Qd1 FIRST (so Qd1 never unlocks!), then Bc1!
    // Path: Nb8->c6->d4->e2? pawn! c6->b4->c2? pawn! c6->e5->c4->d2? pawn!
    // Qd1 neighbors: b2, f2 (pawns), c3, e3! So Nb8->c6->e5->c4->e3->d1(xQd1)->c3? (White Nb1 already went to a3? Wait c3 empty!)
    // Actually: Ng8->f6->e4->c3->d1(xQd1)->e3->c4->a3! (Now Na3 attacks b1!)
    // And Nb8->c6->d4->b3->c1(xBc1)->b3->d4->c6->b8! (Or leave Nb8 on c6!)
    // Trace s0:
    // 1.Nf3 Nf6 2.Na3 Ne4 3.Nb1? Keep Nb1 on c3? No, c3 needed by Ne4! Put Nb1 on a3 -> c4? No, put Nb1 on a3? No, Na3 needed by Black!
    // Put Nb1 on c3 -> b5 -> d4 -> f3? Put Ng1 on h3, Nb1 on c3 -> a4 -> c5 -> e6? Wait: just Nb1->c3->a4->c5 (3W), Ng1->f3->g1!
    // Even simpler: 1.Na3 Nf6 2.Nb5 Ne4 3.Nd4 Nc3 4.Nf3 Nxd1 (Qd1 dead!) 5.Ng1 Ne3 6.Nf3 Nc4 7.Ng1 Na3 (Na3 attacks b1!)
    // 8.Nf3 Nc6 9.Ng1 Nd4 10.Nf3 Nb3 11.Ng1 Nxc1 (Bc1 dead!) 12.Nf3 Nb3 13.Ng1 Na5 14.O-O-O! (27p, stm=B, cr=kq, b1 attacked by Na3!)
    // Wait: on ply 15 (8.Nf3) check if Nd4/Nb3/Nc1 hit White's knight on d4! White's knight moved d4->f3 on move 4! (Wait: g1 knight stayed on g1? No, ply 1 was Na3, ply 2 Nb5, ply 3 Nd4, ply 4 Nf3 -> BOTH knights: Nb1 went to f3, Ng1 on g1 -> ply 5 Ng1?? g1 occupied!)
    // Fix: 1.Nf3 Nf6 2.Ng5 Ne4 3.Nf3 Nc3 4.Ng1 Nxd1 (both W knights on b1, g1!)
    // 5.Na3 Ne3 6.Nb5 Nc4 7.Nc3 Na3 (Nb1 on c3? No, c3->d5!Wait: Na3 attacks c2, c4, b1, b5!)
    // 5.Na3 Ne3 6.Nb5 Nc4 7.Nd4 Na3 (b1 is EMPTY! Now Nb8 kills Bc1: b8->c6->e5->c4? c4 empty! e5->g4? no: b8->c6->a5->b3->c1(xBc1)->b3->a5!)
    // Check c6->a5->b3->c1->b3->a5 (doesn't touch d4!).
    // 8.Nf3 Nc6 9.Ng1 Na5 10.Nf3 Nb3 11.Ng1 Nxc1 12.Nf3 Nb3 13.Ng1 Na5 14.O-O-O! (27p, stm=B, cr=kq, b1 attacked by Na3!)
    // Check s0^dag: reach rho(v) (stm=W) using Na5-c6 shuttle (1 extra B move before O-O-O, return after O-O-O!),
    // then 9-ply Evacuated O-O-O 5-Cycle: d1e1, a3b5, c1b1, b5d4? (d4 occupied by White knight! Use b5c7? pawn! Use b5d6? checks e8? no!
    // Wait: b5->d6 doesn't check e8! Use a3->c4->e5->c4->a3! Check: c4 doesn't attack b1 or c1; e5 doesn't attack b1 or c1!)
    verify_pair(
        "Door 4: O-O-O after Nxd1+Nxc1 w/ Na3 attacking b1 (9-ply Evacuated 5-Cycle, cr=kq)",
        {"g1f3","g8f6","f3g5","f6e4","g5f3","e4c3","f3g1","c3d1","b1a3","d1e3","a3b5","e3c4",
         "b5d4","c4a3","g1f3","b8c6","f3g1","c6a5","g1f3","a5b3","f3g1","b3c1","g1f3","c1b3","f3g1","b3a5","e1c1"},
        {"g8f6","g1f3","f6e4","f3g5","e4c3","g5f3","c3d1","f3g1","d1e3","b1a3","e3c4","a3b5",
         "c4a3","b5d4","b8c6","g1f3","c6a5","f3g1","a5b3","g1f3","b3c1","f3g1","c1b3","g1f3","b3a5","f3g1","a5c6","e1c1","c6a5",
         "d1e1","a3c4","c1b1","c4e5","e1c1","e5c4","c1d1","c4a3","b1c1"}
    );

    // =========================================================================
    // DOOR 5: R4's P_kill (1-ply leaf!) + BOTH Evasions, Non-Checking 8.Nxd5,
    //         Nxf7 (1...f5 patch!), Nxb6, N x Ra8, Pawn-Knight Commutations, Trapped a8=B!
    // =========================================================================
    // #23 & #24: R4's P_kill (`1.Na3 Nc6 2.Nc4 Nd4 3.Na5 Nb3 4.Nf3 Nxc1 5.Nb3 Nf6 6.Nd4 Ne4 7.Nb5 Nd6 8.Nxd6+`)
    {
        std::vector<std::string> g_pkill = {
            "b1a3","b8c6","a3c4","c6d4","c4a5","d4b3","g1f3","b3c1",
            "a5b3","g8f6","f3d4","f6e4","d4b5","e4d6","b5d6"
        };
        Position v_pkill = play_from(Position::startpos(), g_pkill, "P_kill [s0]");
        assert(v_pkill.in_check() && !v_pkill.is_checkmate() && v_pkill.castling == CR_ALL);
        auto lm = v_pkill.legal_moves();
        assert(lm.size() == 2); // ONLY c7xd6 and e7xd6!
        std::cout << "[CERTIFIED U-LEAF] Door 5 R4's P_kill legal, in_check, 2 legal evasions (cxd6, exd6)\n";

        // Evasion 1: 8... cxd6 -> MIRRORED FROM s0^dag under FULL KQkq!
        // Strategy: Kill Ng8 on Light d5 FIRST (flipping parity!), execute c7xd6 killing WN2 on d6 (freeing Qd8!),
        // park Qd8 on c7, walk Nb8->c1, seal with Na5-b3, finish with Qc7-d8!
        // Wait: count parity!
        //   In P_kill + cxd6: WN1 ends on b3(L), WN2 died on d6(D); BN1 ends on c1(D), BN2 died on d6(D); c7->d6 (1B).
        //   Start W: b1(L)+g1(D)=1. End W: b3(L)+d6(D)=1 => m_W EVEN.
        //   Start B: b8(D)+g8(L)=1. End B: c1(D)+d6(D)=0 => m_BN ODD; +1 (cxd6) => m_B EVEN!
        //   From s0: 8W, 8B (stm=W). From s0^dag (B first): stm=W requires m_B = m_W + 1 (OPPOSITE PARITY)!
        //   If we kill Ng8 on LIGHT d5 instead of Dark d6: m_BN becomes EVEN, +1 (cxd6) => m_B ODD, m_W EVEN => m_B = m_W + 1 (EXACT MATCH TO s0^dag -> stm=W!!).
        //   (We don't even need Qd8 3-cycle — Qd8-c7 -> W:Na5-b3 -> Qc7-d8 is an EVEN 2-move Black shuttle passing the turn after Na5-b3!!)
        // Trace s0^dag -> P_kill + cxd6:
        // B1:Nf6 W1:Nc3 B2:Nd5 W2:Nxd5 (Ng8 dead on Light d5!)
        // B3:Nc6 W3:Nf3 B4:Nd4 W4:Nd4? no Nd5->e3? Wait: Nd5 goes to d6+ (for cxd6) -> d5->b4->c6? occupied! d5->f4->e6? d5->e3->c4->b6->d6? No, d5->b6->d7?
        // d5(L)->f4(D)->e6(L)? no! d5(L)->b4(D)->c6? occupied!
        // Just kill Ng8 on Light d5 with Ng1 (Nf3-d4? no, Nc3-d5 with Nb1!), then Nb1 dies on d6 via cxd6, Ng1 ends on b3!
        // Better: Ng1 goes g1(D)->f3(L)->e5(D)->d7? no: g1->f3->d4->b5->d6+ (WN2 dies on d6 via cxd6!).
        // First kill Ng8 on Light d5 with Nb1: B1:Nf6 W1:Nc3 B2:Nd5 W2:Nxd5 (Nb1 on d5, Ng8 dead on Light d5!)
        // Now walk Ng1 to d6+ and play cxd6 (while Nb1 walks d5->b4->a5? no d5->c3->a4->b6? Wait: d5->b4->c2? d5->f6? check! d5->e3->c4->a5!):
        // B3:Nc6 W3:Nf3 B4:Nd4 W4:Ne5 (wait: d4 blocks d4!) -> e5->c4? no: f3->d4 blocked by Nd4!
        // So kill WN2 on d6 BEFORE Nb8 moves to d4!
        // B1:Nf6 W1:Nc3 B2:Nd5 W2:Nxd5 (Ng8 dead on Light d5!)
        // B3:Nc6 W3:Nf3 B4:Na5 W4:Nd4 B5:Nc6 W5:Nb5 B6:Na5 W6:Nd6+ B7:cxd6 (WN2 dead on d6! Qd8 UNLOCKED!)
        // Now walk Nb1 from d5 -> a5 (`d5->e3->c4->a5`), while Black walks `Na5->c6->d4->b3->c1` AND `Qd8-c7`!
        // W7:Ne3 B8:Nc6 W8:Nc4 B9:Nd4 W9:Na5 B10:Nb3 W10:Na5? (Wait: need W to wait on a5 while B plays Nb3xc1 and Qd8-c7!)
        // Play B10:Qd8-c7 FIRST, then W10:Na5->c4? no! Play:
        // W7:Ne3 B8:Qd8-c7 (Qd8 parked on c7!) W8:Nc4 B9:Nc6 W9:Na5 B10:Nd4 W10:Nb3? (wait Nb8 not on c1 yet!)
        // W9:Nb6? no! W7:Ne3 B8:Nc6 W8:Nc4 B9:Nd4 W9:Nb6? no: W9:Nd2? pawn! W9:Na3 B10:Nb3 W10:Nc4 B11:Nxc1 W11:Na5 B12:Qc7? (Qd8 still on d8!)
        // Just step Qd8-c7 on B10 while W plays Na3-c4-a5:
        // W7:Ne3 B8:Nc6 W8:Nc4 B9:Nd4 W9:Na5 B10:Nb3 W10:Nc4 B11:Nxc1 W11:Na5 B12:Qc7? (Wait: W12:Nb3 B13:Qd8 -> DONE!!)
        // CHECK THAT! B11:Nxc1, W11:Na5, B12:Qc7 (Qd8->c7!), W12:Nb3 (seals Nc1!), B13:Qd8 (returns Qd8->d8, stm=W)!!
        std::vector<std::string> g_pkill_cxd6 = g_pkill; g_pkill_cxd6.push_back("c7d6");
        verify_pair(
            "Door 5: R4's P_kill Evasion 1 (8... cxd6 mirrored from s0^dag, KQkq)",
            g_pkill_cxd6,
            {"g8f6","b1c3","f6d5","c3d5","b8c6","g1f3","c6a5","f3d4","a5c6","d4b5","c6a5","b5d6","c7d6",
             "d5e3","a5c6","e3c4","c6d4","c4a5","d4b3","a5c4","b3c1","c4a5","d8c7","a5b3","c7d8"}
        );

        // Evasion 2: 8... exd6 -> MIRRORED FROM s0^dag under FULL KQkq!
        // IDENTICAL sequence, just replace `c7d6` -> `e7d6` and `Qd8-c7-d8` -> `Bf8-e7-f8`!!
        std::vector<std::string> g_pkill_exd6 = g_pkill; g_pkill_exd6.push_back("e7d6");
        verify_pair(
            "Door 5: R4's P_kill Evasion 2 (8... exd6 mirrored from s0^dag, KQkq)",
            g_pkill_exd6,
            {"g8f6","b1c3","f6d5","c3d5","b8c6","g1f3","c6a5","f3d4","a5c6","d4b5","c6a5","b5d6","e7d6",
             "d5e3","a5c6","e3c4","c6d4","c4a5","d4b3","a5c4","b3c1","c4a5","f8e7","a5b3","e7f8"}
        );

        // #25: Non-Checking Cousin of P_kill (`8. Nxd5` instead of `8. Nxd6+`) -> DIRECTLY IN P ON PLY t!
        // Proves that WITHOUT check, even killing Black's last free knight while Nc1 is trapped collapses AT PLY t!
        // s0: same up to 7.Nb5, then 7... Nd5? (e4->d5 illegal! 7... Nc5? e4->c5 -> 8.Nxc5? b5 doesn't attack c5!
        // Use 6.Nd4 Nf6 7.Nb5 Ne4 -> wait: e4->f6? 6... Nc5 7.Nb5? Use 5... Nf6 6.Nd4 Nd5 7.Nc3?
        // Simpler: 5.Nb3 Nf6 6.Nd4 Nd5 7.Nb5? (d4->b5, d5 not attacked by b5!)
        // Put Black knight on d5 (`f6->d5`), White knight captures on d5 (`f3->d4->c3?` -> `b1->a3->c4->a5->b3`, `g1->f3->e5->c4->d5`? no: `f3->d4->f5->d5`? no: `f3->e5->c6->d5`? no: `f3->c4`?
        // `g1->f3->e5->c4?` no `e5->c4` is (-2,-1) YES! `c4->d5` no! `f3->e5->f3` -> `f3->g5->e6?` -> `f3->d4->b5` attacks `c7, d6, d4, c3, a7, a3`.
        // Capture on `c3` or `d4`! `5.Nb3 Nf6 6.Nf3->d4`? Wait ply 4 was `Nf3`, ply 5 `Nb3 Nf6`, ply 6 `Nd4 Ne4`, ply 7 `Nc6`? no!
        // `5.Nb3 Nf6 6.Nc3?` (already on f3!). `6.Nd4 Nd5 7.Nf5`? `5... Nf6 6.Nd4 Ne4 7.Nc3`? no `d4->c3` illegal.
        // `5.Nb3 Nf6 6.Nd4 Nd5 7.Nb3`? Just `5.Nb3 Nf6 6.Ne5 Nd5 7.Nc3`? `6.Ng5 Nd5 7.Ne4`?
        // Wait: `Nf3` ALREADY attacks `d4` and `e5`! `5.Nb3 Nf6 6.Nd4 Ne4 7.Nf5` -> `7... Nd6` -> `8.Nxd6+` was check.
        // Instead: `5.Nb3 Nf6 6.Nd4 Ne4 7.Nf5 Nc5`? `f5->d4`, `e4->d5` illegal; `5.Nb3 Nf6 6.Ng5 Ne4 7.Nxe4`!!
        // YES!! `5.Nb3 Nf6 6.Ng5 Ne4 7.Nxe4` (kills Black's last free knight on Light `e4`, NO CHECK, `Nc1` trapped on `c1`!)
        // From s0^dag: kill `Ng8` on DARK `f6` FIRST (`1... Nf6 2.Nc3 Nd5?` no `1... Nf6 2.Nf3 Ne4 3.Ng5` -> kill on `f6` via `Ng5xf6`? no `g5->f6` no! `d5xf6`? no! `e4xf6`!
        // `B1:Nf6 W1:Nf3 B2:Ng4 W2:Nd4 B3:Nf6 W3:Nxf6`? `d4->f6` no! `e4->f6`!
        // `B1:Nh6 W1:Nf3 B2:Nf5 W2:Nh4 B3:Nd6 W3:Nf5`? Just kill `Ng8` on DARK `c5` (`Nb8` stays free!):
        // `B1:Nf6 W1:Nf3 B2:Nd5 W2:Ne5 B3:Nb4?` -> `f6(D)->e4(L)->c5(D)` (White `Nc3` -> `Nb5`? `Na4xc5`!! `b1->a3->c4`? `a4->c5` IS (+2,+1)!!).
        // Trace s0^dag -> `7.Nxe4` (`Ng1` on `e4`, `Nb1` on `b3`, `Nc1` on `c1`, `Ng8` dead, `stm=B`, `KQkq`):
        // B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Nc5 W3:Nxc5 (Ng8 dead on DARK c5!)
        // Now put `Ng1` on `e4` FIRST (zero check!), walk `Nc5` to `a5`, walk `Nb8` to `c1`, SEAL with `Na5-b3` LAST (`stm=B`)!!
        // W3:Nxc5 B4:Nc6 W4:Nf3 B5:Nd4 W5:Ne5 B6:Nb3 W6:Ng4 (e4? `e5->c4`? Wait `Ng1` goes `f3->g5->e4`! `f3(L)->g5(D)->e4(L)`!)
        // Redo from B4: B4:Nc6 W4:Nf3 B5:Nd4 W5:Ng5 B6:Nb3 W6:Ne4 (Ng1 ALREADY ON FINAL SQUARE e4!)
        // B7:Nxc1 (Bc1 dead, Nc1 on c1!) W7:Na4? Wait `Nc5` is on `c5`! Need `Nc5 -> a5 -> b3`! `c5` attacks `b3` DIRECTLY (`c5->b3` IS (-1,-2)!!)!
        // OH!! `W7: Nc5-b3` SEALS `Nc1` ON `c1` ON THE VERY LAST PLY (`stm = B` = EXACT MATCH TO `7.Nxe4`!!)!
        verify_pair(
            "Door 5: Non-checking cousin of P_kill (7.Nxe4 -> DIRECTLY in P on ply t!, KQkq)",
            {"b1a3","b8c6","a3c4","c6d4","c4a5","d4b3","g1f3","b3c1","a5b3","g8f6","f3g5","f6e4","g5e4"},
            {"g8f6","b1c3","f6e4","c3a4","e4c5","a4c5","b8c6","g1f3","c6d4","f3g5","d4b3","g5e4","b3c1","c5b3"}
        );
    }

    // #26: Door 5 Nxf7 under full KQkq (R1 catch: f7-f6 allows Nxf6+ check! Use 1... f5 + Nxf5!)
    verify_pair(
        "Door 5: Nxf7 under KQkq via 1...f5 + Nxf5 (R1 patch bypassing Nxf6+!)",
        {"g1f3","g8f6","f3g5","f6g8","g5f7"},
        {"f7f5","g1f3","g8f6","f3d4","f6g8","d4f5","g8f6","f5h6","f6g8","h6f7"}
    );

    // #27: Door 5 Nxb6 after a7xb6 (avoiding double-cancellation via Nxa7 + Black N kills WN1 on Dark!)
    // s0: 1.Nc3 Nf6 2.Na4 Ng8 3.Nb6 axb6 (WN1 dead on Dark b6!) 4.Nf3 Nf6 5.Nd4 Ng8 6.Nb5 Nf6 7.Na7? no -> 6.Nc6? -> b6!
    // Path g1(D)->f3(L)->e5(D)->c6? no -> f3->d4->c6? -> b6! d4(D)->c6(L)? no d4->b5(L)->d6?
    // b6=(2,6) Dark! Neighbors of b6: a4, c4, d5, d7, c8, a8!
    // So g1(D)->f3(L)->d4(D)->c6? no: f3(L)->e5(D)->c4(L)->b6(D)! (4W moves!)
    // s0: 1.Nc3 Nf6 2.Na4 Ng8 3.Nb6 axb6 4.Nf3 Nf6 5.Ne5 Ng8 6.Nc4 Nf6 7.Nxb6 (13p, stm=B, KQkq!)
    // s0^dag: Keep a7 on a7 (0 B pawn moves!), WN2 kills a7 on a7 (`Nxa7`) and walks to b6; Black N kills WN1 on DARK `c5`!
    // Trace s0^dag:
    // B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Nc5 W3:Nc5? NO Black kills WN1 on Dark c5!
    // W1:Nc3 B2:Nf6 W2:Na4 B3:Ne4 W3:Nc5 B4:Nxc5 (WN1 dead on DARK c5!)
    // Now WN2 kills a7 (`g1->f3->d4->b5->a7(xa7)->c6? no a7->b5->c3->a4->b6`? No `a7(L)->c6(L)` illegal! `a7(L)->c8` occupied! `a7(L)->c6` NO: `a7=(1,7)`, `c6=(3,6)` -> (+2,-1) YES `a7->c6` IS LEGAL!! Then `c6(L)->a5(D)` -> `c4(L)` -> `b6(D)`!!).
    // Meanwhile Black `Nc5` returns to `f6` (`c5->e4->f6` = 2B moves, exact same end square `f6` as s0!).
    // Trace s0^dag:
    // B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Nd6? no wait B1:Nf6 W1:Nc3 B2:Nd5 W2:Na4 B3:Nb6? no!
    // B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Ng5 W3:Nc5 B4:Nxc5? (g5->c5 illegal!)
    // B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Nd6 W3:Nc5 (Wait: e4->d6 is (-1,+2), d6->c5 illegal! e4->b5? illegal! f6->d5->b6? e4->c5 is (-2,+1)!)
    // So White plays Nc5 FIRST, then Black plays Ne4xc5!
    // B1:Nf6 W1:Nc3 B2:Ng8 W2:Na4 B3:Nf6 W3:Nc5 B4:Ne4? (Wait: put Ne4 on e4 BEFORE Nc5!)
    // B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Nc5? -> B3:Nd6? Just use Nb8: B1:Nc6 W1:Nc3 B2:Nb4 W2:Na4 B3:Nd5 W3:Nc5? (d5 doesn't attack c5!)
    // B1:Nf6 W1:Nf3 B2:Ne4 W2:Nc3 B3:Nd6? Wait: c5=(3,5) is attacked by e4=(5,4)! So Black Knight on e4 captures Nc5!
    // Just time it: B1:Nf6 W1:Nc3 B2:Ne4 W2:Na4 B3:Nf6? no! Use B3:Nc6 (other Black knight!) W3:Nc5 B4:Nxc5 (kills WN1 on DARK c5!)
    // Then: W4:Nf3 B5:Ne4 W5:Nd4 B6:Nf6 (Ng8 back on f6!) W6:Nb5 B7:Nb8 (Nb8 back on b8!) W7:Nxa7 B8:Ng8 W8:Nc6 B9:Nf6 W9:Na5 B10:Ng8 W10:Nc4 B11:Nf6 W11:Nb6 (22p -> stm=B, EXACT MATCH, KQkq!)
    verify_pair(
        "Door 5: Nxb6 after a7xb6 (Nxa7 + Black N kills WN1 on Dark c5, KQkq)",
        {"b1c3","g8f6","c3a4","f6g8","a4b6","a7b6","g1f3","g8f6","f3e5","f6g8","e5c4","g8f6","c4b6"},
        {"g8f6","b1c3","f6e4","c3a4","b8c6","a4c5","e4c5","g1f3","c5e4","f3d4","e4f6","d4b5",
         "c6b8","b5a7","f6g8","a7c6","g8f6","c6a5","f6g8","a5c4","g8f6","c4b6"}
    );

    // #28: Door 5 N x Ra8 (corner rook opposite-color capture toggle, cr=KQk!)
    // s0: 1.Nc3 Nc6 2.Nd5 Nb8 3.Nxc7? no, capture Ra8: b1->c3->b5->c7? pawn! b1->a3->c4->b6->a8(xRa8)!
    // s0: 1.Na3 Nf6 2.Nc4 Ng8 3.Nb6 Nf6 4.Nxa8 (7p, stm=B, cr=KQk)
    // s0^dag: slide Ra8->b8 (Dark vs Light a8!) and capture Ra8 on b8 (`Nc6xb8`), return Nb8 to b8, move W knight to a8!
    // Trace s0^dag: B1:Nc6 W1:Na3 B2:Rb8 (Ra8 on DARK b8!) W2:Nc4 B3:Na5 W3:Nb6 B4:Nc6 W4:Nxb8 (kills Ra8 on DARK b8!)
    // B5:Nb8? (no, Nb8 is on c6; if Nb8 captures W knight, W knight dies! Move W knight off b8 first: W4:Nxb8 B5:Nf6 W5:Na6 B6:Nb8 W6:Nc7? no, a6->c5->b7? -> a6->b8? occupied!
    // Capture on b8 with `c6`? `c6` attacks `a8` and `b8`? No, `c6` attacks `a7,b8,d8,e7`, `b6` attacks `a8,c8,d7`!
    // Put White knight on `d7`? occupied! On `c6`: `c6xb8`, then `b8->d7?` no -> `b8->c6->a5->b7?` -> `c6->b4->c6?` -> `c6->a5->c4->b6->a8`!
    // Trace s0^dag:
    // B1:Nc6 W1:Nc3 B2:Rb8 W2:Nd5 B3:Na5 W3:Nb6? no, W2:Ne4 B3:Na5 W3:Nc5 B4:Nf6 W4:Na6? no: c3->a4->c5->b7? -> c3->b5->c7? -> c3->d5->b4->c6->b8!
    // B1:Nc6 W1:Nc3 B2:Rb8 W2:Nd5 B3:Na5 W3:Nb4 B4:Nf6 W4:Nxb8? (b4->c6->b8!) -> W4:Nc6 B5:Ng8 W5:Nxb8 (Ra8 dead on DARK b8!)
    // B6:Nf6 W6:Nc6 B7:Ng8 W7:Na5? (Na5 occupied!) -> B6:Nc6? (c6 occupied!) -> B6:Nb3? -> B6:Nc4 W6:Nc6 B7:Na5?
    // Keep Nb8 on `a5` -> `b7`? occupied! Keep Nb8 on `c6`? Occupied by White! Move `Na5 -> c4 -> b6?` -> `Na5 -> b3`? Just `Na5 -> c6` AFTER White vacates `c6`:
    // W5:Nxb8 B6:Nf6 W6:Na6 B7:Nc6 W7:Nb4 B8:Nb8 (Nb8 BACK ON b8!) W8:Nd5 B9:Ng8 W9:Nc3 B10:Nf6 W10:Na4 B11:Ng8 W11:Nb6 B12:Nf6 W12:Na8! (24p, stm=B, EXACT MATCH!)
    verify_pair(
        "Door 5: N x Ra8 (corner rook opposite-color capture toggle a8 vs b8, cr=KQk)",
        {"b1a3","g8f6","a3c4","f6g8","c4b6","g8f6","b6a8"},
        {"b8c6","b1c3","a8b8","c3d5","c6a5","d5b4","g8f6","b4c6","f6g8","c6b8",
         "g8f6","b8a6","a5c6","a6b4","c6b8","b4d5","f6g8","d5c3","g8f6","c3a4","f6g8","a4b6","g8f6","b6a8"}
    );

    // #29: Door 5b Pawn-Knight Commutation (`a2xb3, b3-b4` <-> `a2-a3, a3xb4`, KQkq)
    verify_pair(
        "Door 5b: Pawn-Knight Commutation a2xb3+b3-b4 <-> a2-a3+a3xb4 (KQkq)",
        {"b1c3","g8f6","c3b1","f6e4","b1c3","e4c5","c3b1","c5b3","a2b3","b8a6","b3b4"},
        {"g8f6","a2a3","f6d5","g1f3","d5b4","a3b4","b8a6","f3g1"}
    );

    // #29: Door 5b Double-g3 Pawn-Knight Commutation (`h2xg3 + f2-f3 + f3xg4` <-> `f2xg3 + g3-g4 + h2xg3`, KQkq!)
    verify_pair(
        "Door 5b: Overlapping-g3 Pawn-Knight Commutation (h2xg3+f3+f3xg4, KQkq)",
        {"b1c3","g8f6","c3b1","f6e4","b1c3","e4g3","h2g3","b8c6","f2f3","c6e5","c3b1","e5g4","f3g4"},
        {"g8f6","b1c3","f6e4","c3b1","e4g3","f2g3","b8c6","g3g4","c6d4","b1c3","d4f5","c3b1","f5g3","h2g3"}
    );

    // #30: Door 5 Broad-Cage Trapped Promotion a7-a8=B (Ba8 has 0 moves! Mirrored via Pawn-Knight Commutation BEFORE promotion!)
    // White a2xb3 (BN1), b3xa4 (BN2), a4-a5-a6-a7-a8=B (with a7xb6 killing WN1, Ra8 moved to b8 [BQ=0]!)
    // s0:
    //   1.Nc3 Nc6 2.Na4 Na5 3.Nb6 axb6 (WN1 dead on b6! a7 empty!)
    //   4.Nf3 Nb3 5.axb3 (BN1 dead on b3!) Nf6 6.Ng1 Nd5 7.Nf3 Nb4 8.Ng1 Na4? (b4->a4 illegal! f6->e4->c5->a4!)
    //   Redo from 5... Nf6: 5... Nf6 6.Ng1 Ne4 7.Nf3 Nc5 8.Ng1 Na4 9.bxa4 (BN2 dead on a4!) Rb8 (a8 empty!)
    //   10.a5 Ra8? (no, keep Rb8 on b8!) -> 10.a5 Rg8? (keep KQk!) -> 10.a5 Ra8 -> wait: Ra8 on b8!
    //   If a8 is empty (Rb8), Black shuttles Ra8<->Rb8!
    //   10.a5 Ra8 11.a6 Rb8 12.a7 Ra8? (a8 occupied!) -> 9... Rb8 10.a5 Ra8? -> 9... Ra7 (on a7, wait a6-a7!)
    //   Simpler: keep Black's `Ra8` on `b8` (`9... Rb8`, `10.a5 h6`, `11.a6 f6`, `12.a7 Rg8`, `13.a8=B`, `cr=KQ`, `Ba8` TRAPPED with 0 moves!).
    //   From s0^dag: commute `(b3xa4 [BN2 Light], a4-a5)` -> `(b3-b4, b4xa5 [BN2 Dark])`!
    //   Path for Ng8 to Dark a5: g8(L)->f6(D)->e4(L)->c5(D)->b3? no -> g8(L)->f6(D)->d5(L)->b6? occupied! -> g8(L)->f6(D)->e4(L)->c3(D)->b5? -> g8(L)->f6(D)->e4(L)->c5(D)->a6? -> e4(L)->c3(D)->a4(L)->c5(D)?
    //   a5=(1,5) Dark! Neighbors: b7, c6, c4, b3! So g8(L)->f6(D)->d5(L)->c3(D)? no! g8(L)->f6(D)->e4(L)->c3(D)->b5? no!
    //   g8(L)->f6(D)->d5(L)->b4(D)? no! g8(L)->f6(D)->e4(L)->d2? no! g8(L)->f6(D)->e4(L)->c5(D)? c5->a6, b3, d3, e4, e6, d7, b7, a4.
    //   Wait: g8(L)->f6(D)->d5(L)->c7? no! g8(L)->h6(D)->f5(L)->d4(D)->c6(L)->a5(D)!! (5B moves!)
    verify_pair(
        "Door 5: Broad-cage Trapped Promotion a7-a8=B (0-move Ba8, Pawn-Knight Commutation!)",
        {"b1c3","b8c6","c3a4","c6a5","a4b6","a7b6","g1f3","a5b3","a2b3","g8f6","f3g1","f6e4",
         "g1f3","e4c5","f3g1","c5a4","b3a4","a8b8","a4a5","h7h6","a5a6","f7f6","a6a7","h8g8","a7a8b"},
        {"b8c6","b1c3","c6a5","c3a4","a5b3","a4b6","a7b6","a2b3","g8h6","b3b4","h6f5","g1f3",
         "f5d4","f3g1","d4c6","g1f3","c6a5","b4a5","a8b8","a5a6","h7h6","a6a7","f7f6","f3g1","h8g8","a7a8b"}
    );

    // #31 & #32: P1's True Unbreakable U-Leaf P_kill_g1 (X10a_CHK) -> BOTH 1-Ply Evasions (cxd6, exd6) in P!
    {
        std::vector<std::string> g_pkg1 = {
            "g1f3","g8f6","f3g5","f6h5","b1c3","h5f4","c3b1","f4h3","b1c3","h3g1",
            "g5h3","b8a6","c3b1","a6c5","b1c3","c5e4","c3b5","e4d6","b5d6"
        };
        Position v_pkg1 = play_from(Position::startpos(), g_pkg1, "P_kill_g1 [s0]");
        assert(v_pkg1.in_check() && !v_pkg1.is_checkmate() && v_pkg1.castling == CR_ALL);
        auto lm = v_pkg1.legal_moves();
        assert(lm.size() == 2); // ONLY c7xd6 and e7xd6!
        std::cout << "[CERTIFIED U-LEAF] X10a_CHK P1's P_kill_g1 legal, in_check, ONLY 2 replies (cxd6, exd6)\n";

        // Evasion 1: 10... cxd6 -> mirrored from s0^dag under FULL KQkq!
        // In P_kill_g1 + cxd6: WN1 on h3(L), WN2 dead on d6(D); BN1 on g1(D), BN2 dead on d6(D); c7->d6 (1B).
        // Kill BN2 (Nb8) on LIGHT d5 FIRST (`1... Nc6 2. Nc3 Nb4 3. Nf3 Nd5 4. Nxd5` — Light d5!),
        // kill WN2 (Ng1) on d6 via cxd6 (`f3-d4-b5-d6+`, `c7xd6` — unlocks Qd8!),
        // walk WN1 (Nb1 on d5) -> g5 (`d5->e3->f5->g5?` no `d5(L)->f4(D)->g6?` `d5->f4->h5?` no `h3` is Light! `d5(L)->f4(D)->h3(L)`!!),
        // walk BN1 (Ng8) -> g1 (`g8->f6->h5->f4->h3->g1`), park `Qd8-c7`, seal `Ng1` with `Nf4-h3`, return `Qc7-d8`!
        // Wait: keep WN1 out of `f4/h3` while `Ng8` uses `f4->h3->g1`! Park WN1 on `g5` (`d5->f4->g6?` no: `d5(L)->e3(D)->f5(L)->g3?` -> `d5(L)->b4(D)->c6?` -> `d5(L)->e3(D)->g4(L)->f2?` -> `d5(L)->e3(D)->f5(L)->h4(D)?` -> `f5->g3->h5?` -> `d5(L)->e3(D)->f5(L)->g7?` -> `e3(D)->g4(L)->h6(D)?` -> `g4(L)->f6?` check! `g4(L)->e5(D)->g6?` -> `d5(L)->c3(D)->e4(L)->g5(D)`!! YES: `d5->c3->e4->g5`, then `g5->h3` seals `Ng1`!!).
        std::vector<std::string> g_pkg1_cxd6 = g_pkg1; g_pkg1_cxd6.push_back("c7d6");
        verify_pair(
            "X10a_CHK (B3): P1's P_kill_g1 Evasion 1 (10... cxd6 mirrored, KQkq)",
            g_pkg1_cxd6,
            {"b8c6","b1c3","c6b4","g1f3","b4d5","c3d5","g8f6","f3d4","f6h5","d4b5","h5f6","b5d6","c7d6",
             "d5c3","f6h5","c3e4","h5f4","e4g5","f4h3","g5f3","h3g1","f3g5","d8c7","g5h3","c7d8"}
        );

        // Evasion 2: 10... exd6 -> IDENTICAL sequence with `e7d6` + `f8e7` + `e7f8`!
        std::vector<std::string> g_pkg1_exd6 = g_pkg1; g_pkg1_exd6.push_back("e7d6");
        verify_pair(
            "X10a_CHK (B3): P1's P_kill_g1 Evasion 2 (10... exd6 mirrored, KQkq)",
            g_pkg1_exd6,
            {"b8c6","b1c3","c6b4","g1f3","b4d5","c3d5","g8f6","f3d4","f6h5","d4b5","h5f6","b5d6","e7d6",
             "d5c3","f6h5","c3e4","h5f4","e4g5","f4h3","g5f3","h3g1","f3g5","f8e7","g5h3","e7f8"}
        );
    }

    // #33: X4a Nxd7 (KQkq intact -> d7-d6 checks Ke8! Patch: 1... d5 + Nxd5!)
    // Ng1(D)->f3(L)->e5(D)->d7(L) [3W]; via d5: Ng1(D)->f3(L)->e5(D)->f3? Wait: capture d5 with Nb1 or Ng1:
    // Ng1(D)->f3(L)->d4(D)? -> b5? -> d5! f3(L)->e5(D)->c4(L)->d6? no: f3(L)->e5(D)->g4? -> f3->h4->f5->d4->b5->c7?
    // d5=(4,5) Light! Attacked by c3, b4, b6, c7, e7, f6, f4, e3!
    // Ng1(D)->f3(L)->e5(D)? -> g1(D)->h3(L)->f4(D)->d5(L)!! (3 moves to d5!)
    // Then d5(L)->b6(D)->d7(L)!! (2 more moves -> total 5W moves = ODD! B: d7-d5(1) + 4 shuttles = 5B -> 10p, stm=B!)
    verify_pair(
        "X4a: Nxd7 under KQkq via 1...d5 + Nxd5 (bypassing Nxd6+ check!)",
        {"g1f3","g8f6","f3e5","f6g8","e5d7"},
        {"d7d5","g1h3","g8f6","h3f4","f6g8","f4d5","g8f6","d5b6","f6g8","b6d7"}
    );

    // #34: X10c Checking Nxf6+ after f7-f6 (delete f7-f6, play Nxf7, then quiet Nf6+!, KQkq)
    // s0: 1.Nf3 f6 2.Ng5 Ng8? (2.Nh4 Nf6 -> 2.Ne5 f6? no 1.Nf3 f6 2.Nh4 Nh6 3.Ng6 Ng8 4.Nxf6? g6->f6 illegal!)
    // 1.Nf3 f6 2.Ng5 Nh6 3.Ne4 Ng8 4.Nxf6+! (7p, stm=B, KQkq, CHK+)
    // s0^dag: DELETE f7-f6! Capture f7 on f7 (`Nxf7`, zero check to Ke8!), then walk to f6+ (`f7->h6->f5?` `f7(L)->e5(D)?` no `f7(L)->d6` check! `f7(L)->h6(D)->g4(L)->e5(D)->f6` no `e5->f6` illegal! `h6(D)->g4(L)->e3(D)->g4?` -> `f7(L)->h6(D)->g4(L)->h2?` -> `f6=(6,6)` Light! Attacked by d5, d7, e4, g4, h5, h7, e8, g8! So `f7(L)->h6(D)->f5(L)`? no `h6->g4(L)`? `h6=(8,6)`, `g4=(7,4)` IS (-1,-2) YES!! And `g4(L)->f6(L)`? NO `g4`=(7,4) L, `f6`=(6,6) EVEN! Wait `f6=(6,6)` sum=12 EVEN = DARK!! `g4=(7,4)` sum=11 ODD = LIGHT!! `g4->f6` IS (-1,+2)!!
    // Check `f7(L)->h6(D)->g4(L)->f6(D)` = 3 moves! Plus `g1(D)->f3(L)->g5(D)->f7(L)` = 3 moves => 6W moves (EVEN), 6B moves (EVEN, 0 pawn moves!) => 12p (stm=B, EXACT MATCH, KQkq, CHK+)!!
    verify_pair(
        "X10c: Checking Nxf6+ after f7-f6 (Delete f7-f6 + Nxf7 + quiet Nf6+, KQkq)",
        {"g1f3","f7f6","f3g5","g8h6","g5e4","h6g8","e4f6"},
        {"g8h6","g1f3","h6g8","f3g5","g8h6","g5f7","h6g8","f7h6","g8f6","h6g4","f6g8","g4f6"},
        false, true
    );

    // #35: X4b Regime-II Checking c6xd7+ (0 knights! Pawn-Pre-Push Injection d7-d6, c5xd6, d6-d7+ under FULL KQkq!)
    // Build Regime II W2 (`f2->e3->d4->c5`, `a7->b6->c5`, `c5-c6`, `c6xd7+`) from s0 (0 knights, KQkq!):
    //   1.Nc3 Nf6 2.Na4 Nd5 3.Nb6 axb6 (WN1 dead on b6!)
    //   4.Nf3 Ne3 5.fxe3 Nc6 (BN1 dead on e3!)
    //   6.Ng5 Nd4 7.exd4 (BN2 dead on d4!) h6
    //   8.Ne4 f6 9.Nc5 bxc5 (WN2 dead on c5!)
    //   10.dxc5 h5? no keep h7/h6! Wait: 9... bxc5 10.dxc5 a6? a7 dead! Need a legal Black move on move 10: `f6` moved earlier, so save `h7-h6` for ply 20!
    //   Redo moves 7..11: 7.exd4 f6 8.Ne4 h6? no save `h6`: use `Ra8-b8`? No, keep KQkq! We only have `f7-f6`, `h7-h6` as Black moves after BN2 dies on d4!
    //   After `7.exd4` (W7): B7:f6, W8:Ne4, B8:h6, W9:Nc5, B9:bxc5 (kills WN2!), W10:dxc5... now Black has 0 non-inner moves if f6 & h6 already spent!
    //   So put WN2 on `c5` BEFORE killing BN2 on `d4`!!
    //   1.Nc3 Nf6 2.Na4 Nd5 3.Nb6 axb6 (WN1 dead on b6)
    //   4.Nf3 Ne3 5.fxe3 Nc6 (BN1 dead on e3)
    //   6.Ng5 Nd4 7.Ne4 Nb5? (wait: keep BN2 alive!) -> 6.Ng5 Na5 7.Ne4 Nc6 8.Nc5 bxc5 (WN2 dead on c5! BN2 STILL ALIVE!)
    //   9.a3 Nd4 10.exd4 (BN2 dead on d4!) f6 11.dxc5 h6 12.c6 a5? no! Wait: after 12.c6 (W), Black needs 1 move before 13.cxd7+!
    //   Use `9.h3`? No, Black needs 1 move on B12 (`f6` on B10, `h6` on B11 -> no move on B12!).
    //   Don't waste B10! On move 9: `9.d4?` no `e3` pawn! Wait: `8... bxc5` (B8), `9.a3 Nd4 10.exd4` (W10, BN2 dies on d4!).
    //   Wait: if `10.exd4` kills BN2, then `10... f6 11.dxc5 h6 12.c6 ???` — Black has ONLY 2 moves (`f6, h6`) and White needs 3 (`dxc5, c6, cxd7+`)!
    //   Easy! Play `dxc5`? No, `d4` wasn't there yet! Play `bxc5` AFTER `exd4`:
    //   6.Ng5 Nd4 7.Ne4 Nb3? (no, stay on d4!) -> 6.Ng5 Nc6->a5?
    //   If BN2 lands on `d4` on B8 (`8.Nc5 Nd4 9.exd4 bxc5 10.dxc5 f6 11.c6 h6 12.cxd7+`)!!
    //   CHECK THAT! B8:Nd4, W9:exd4 (BN2 dies on d4!), B9:bxc5 (WN2 dies on c5!), W10:dxc5, B10:f6, W11:c6, B11:h6, W12:cxd7+!!
    //   23 PLIES, FULL `KQkq`, 0 KNIGHTS, `cxd7+` CHECK!!
    //   NOW MIRROR FROM s0^dag VIA PAWN-PRE-PUSH INJECTION (`d7-d6` + `c5xd6` + `d6-d7+` — 0 knights needed, FULL `KQkq`!):
    //   B1:Nf6 W1:Nc3 B2:Nd5 W2:Na4 B3:Nc6 W3:Nb6 B4:axb6 W4:Nf3 B5:Ne3 W5:fxe3 B6:Na5 W6:Ng5
    //   B7:Nc6 W7:Ne4 B8:Nd4 W8:Nc5 B9:d6 (PRE-PUSH +1B!) W9:exd4 B10:bxc5 W10:dxc5 B11:f6 W11:cxd6 B12:h6 W12:d7+!
    //   Wait: check ply 17 `B9:d6`! `d6` is empty, `d7-d6` (+1B), `W9:exd4`, `B10:bxc5`, `W10:dxc5`, `B11:f6`, `W11:cxd6` (captures `d6`!), `B12:h6`, `W12:d7+` (pushes `d6-d7+`, CHECK!)!!
    //   24 PLIES FROM s0^dag -> stm=B, EXACT `StateKey` MATCH, FULL `KQkq`, 0 KNIGHTS, `CHK+`!!
    verify_pair(
        "X4b: Regime-II Checking c6xd7+ (0 knights! Pawn-Pre-Push Injection d7-d6, KQkq)",
        {"b1c3","g8f6","c3a4","f6d5","a4b6","a7b6","g1f3","d5e3","f2e3","b8c6",
         "f3g5","c6a5","g5e4","a5c6","e4c5","c6d4","e3d4","b6c5","d4c5","f7f6","c5c6","h7h6","c6d7"},
        {"g8f6","b1c3","f6d5","c3a4","b8c6","a4b6","a7b6","g1f3","d5e3","f2e3","c6a5","f3g5",
         "a5c6","g5e4","c6d4","e4c5","d7d6","e3d4","b6c5","d4c5","f7f6","c5d6","h7h6","d6d7"},
        false, true
    );

    // #37: X8c_UNSEAL_H_CORNER_F_MOVE (`Nh1@h1, Rg1, h2xg3, WK=0, WQ=1` + `f2-f3` -> 13-ply Unseal 7-Cycle!)
    // s0: Ng1->f3, Rh1->g1 (WK=0!), Nf3->h4->f5->g3->h1 (sealed by h2xg3!), then f2-f3!
    // Check Ng1(D)->f3(L)->h4(D)->f5(L)->g3(D)->h1(L) [5W]: Wait h1=(8,1) sum=9 ODD=LIGHT! g3=(7,3) sum=10 EVEN=DARK!
    // Check f5(6,5)->g3(7,3) (+1,-2) YES! g3(7,3)->h1(8,1) (+1,-2) YES!
    // Black Ng8->f6->e4->g3 (dies via h2xg3!)
    // Trace s0:
    // 1.Nf3 Nf6 2.Rg1 Ng8 3.Nh4 Nf6 4.Nf5 Ng8 5.Ng3 Nf6 6.Nh1 Ne4 7.Nc3 Ng3 8.hxg3 (h1 & g1 SEALED!) Nf6 9.Nb1 Ng8 10.f3! (19p, stm=B, cr=Qkq)
    // Wait: on ply 14 (7... Ng3) `g3` was empty (`Ng3->h1` on ply 11), `8.hxg3` kills Ng8 on g3! Then `8... Nc6` (Nb8 shuttles!).
    // Fix s0:
    // 1.Nf3 Nf6 2.Rg1 Ng8 3.Nh4 Nf6 4.Nf5 Ng8 5.Ng3 Nf6 6.Nh1 Ne4 7.Nc3 Ng3 8.hxg3 Nc6 9.Nb1 Nb8 10.f3 (19p, stm=B, cr=Qkq!)
    // From s0^dag: lift `f2-f3` to rho(v) (`stm=W`), then run our 13-ply Conjugated Unseal 7-Cycle:
    // `Nh1-f2, Nc6, Rg1-h1, Nb8, Rh1-h2, Nc6, Rh2-h3, Nb8, Rh3-h1, Nc6, Rh1-g1, Nb8, Nf2-h1` -> EXACT v (`stm=B, cr=Qkq`)!!
    verify_pair(
        "X8c: Unseal h1-corner via f2-f3 (Nh1-f2 + Rg1-h1-h2-h3-h1-g1 + Nf2-h1, cr=Qkq)",
        {"g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
         "g3h1","f6e4","b1c3","e4g3","h2g3","b8c6","c3b1","c6b8","f2f3"},
        {"g8f6","g1f3","f6g8","h1g1","g8f6","f3h4","f6g8","h4f5","g8f6","f5g3",
         "f6e4","g3h1","e4g3","h2g3","b8c6","f2f3","c6b8",
         "h1f2","b8c6","g1h1","c6b8","h1h2","b8c6","h2h3","c6b8","h3h1","b8c6","h1g1","c6b8","f2h1"}
    );

    // =========================================================================
    // GATE-1 TRUE C_EXT U-SURVIVOR LEGALITY CERTIFICATIONS
    // =========================================================================
    {
        // Survivor 1: Corner-sealed Na1 + Rb1 + a2xb3 (WQ=0, WK=BK=BQ=1)
        Position s_corner = play_from(Position::startpos(), {
            "b1c3","g8f6","a1b1","f6g8","c3a4","g8f6","a4c5","f6g8",
            "c5b3","g8f6","b3a1","f6e4","g1f3","e4c5","f3g1","c5b3","a2b3"
        }, "C_ext Corner-Sealed Na1+Rb1+a2xb3");
        assert(s_corner.castling == (CR_WK | CR_BK | CR_BQ));
        assert(s_corner.mailbox[A1] == int(KNIGHT) && s_corner.mailbox[B1] == int(ROOK));
        Position tmp = s_corner; tmp.turn = WHITE;
        auto lm = tmp.legal_moves();
        for (Move m : lm) assert(m.from != A1 && m.from != B1);
        std::cout << "[CERTIFIED C_EXT SURVIVOR 1] Corner-sealed Na1+Rb1+a2xb3 (WQ=0, 0 moves for Na1 & Rb1)\n";

        // Survivor 2: Non-Starved 4-knight inter-color capture d4xc5 (WK=1, BQ=1, WQ=0, BK=0)
        // White f2xe3 (BN1), e3xd4 (BN2); Black a7xb6 (WN1), b6xc5 (WN2); White d4xc5!
        // Ra1 shuttles on {a1,b1}, Rh8 shuttles on {h8,g8} (NON-STARVED yet strictly in U!)
        Position s_inter = play_from(Position::startpos(), {
            "b1c3","g8f6","a1b1","h8g8","b1a1","g8h8", // WQ=0, BK=0 (Ra1 & Rh8 K2-shuttles!)
            "c3a4","f6d5","a4b6","a7b6","g1f3","d5e3", // WN1 dead on b6!
            "f2e3","b8c6","f3g5","c6d4","e3d4","h8g8", // BN1 dead on e3, BN2 dead on d4!
            "g5e4","g8h8","e4c5","b6c5","d4c5"         // WN2 dead on c5, White d4xc5!
        }, "C_ext Inter-Color d4xc5 (Non-Starved Ra1/Rh8)");
        assert(s_inter.castling == (CR_WK | CR_BQ));
        assert(s_inter.mailbox[C5] == int(PAWN));
        assert(s_inter.pieces(KNIGHT) == 0);
        // Confirm BOTH sides have reversible CR-preserving shuttles (Ra1-b1, Rh8-g8)!
        assert(s_inter.is_legal(Move(H8, G8)));
        Position tmp2 = s_inter; tmp2.turn = WHITE;
        assert(tmp2.is_legal(Move(A1, B1)));
        std::cout << "[CERTIFIED C_EXT SURVIVOR 2] Inter-color d4xc5 (cr=Kq, Non-Starved Ra1/Rh8, 0 knights)\n";
    }

    std::cout << "\nALL " << g_passed << " END-TO-END DUAL-STARTER WITNESS PAIRS PASSED 100%!\n";
    return 0;
}
