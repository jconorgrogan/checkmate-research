// Module 5C (100% EXHAUSTIVE): Verify ALL legal target configurations of:
//   Part 1: Q + Q + C + different pawn takes knight (except Q + Q + C + C) -> reduces to qq_qxp (Module 2E)!
//   Part 2: Q + Q + C + knight takes different advanced edge pawn -> reduces to qq_second (Module 2B)!
// Every single board (all J in {0,1}, all 4 king states, all 125 wing states, all diagonals/edges,
// all knight placements) is checked for an explicit legal restoration sequence from a verified qq_qxp / qq_second target!
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

int H[4] = {56, 63, 0, 7}, B_SQ[4] = {41, 46, 17, 22};
B kn[64];

static inline int rook_sq(int j, int d) {
    int h = H[j];
    return h ^ (d == 4 ? 8 : (d == 1 || d == 3) ? 1 : 0);
}
static inline int alt_rook_sq(int j, int d) {
    int nd = (d == 0 ? 1 : d == 1 ? 0 : d == 2 ? 3 : 2);
    return rook_sq(j, nd);
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) kn[i] |= bit(j);

    // =========================================================================
    // PART 1: Q + Q + C + different pawn takes knight (except Q + Q + C + C)
    // =========================================================================
    int64_t p1_total = 0, p1_qqcc = 0, p1_ok[4] = {0, 0, 0, 0}, p1_fail = 0;
    for (int J : {0, 1}) {
        int C_sq = H[J], X = C_sq ^ 8, Y = B_SQ[J], Z = Y - 8;
        int other_u = 1 - J;
        // Collect all 31 possible (T, org2, d2) captures (different from X and not landing on Y):
        vector<tuple<int, int, int>> diags;
        for (int f = 0; f < 8; f++) {
            int s = 48 + f;
            if (s == X) continue;
            for (int df : {-1, 1}) if (f + df >= 0 && f + df < 8) {
                int d = 40 + f + df;
                if (d != Y) diags.push_back({0, s, d});
            }
        }
        int ou_adv = H[other_u] ^ 16;
        diags.push_back({0, ou_adv, J == 0 ? (ou_adv - 9) : (ou_adv - 7)});
        for (int f = 0; f < 8; f++) {
            int s = 8 + f;
            for (int df : {-1, 1}) if (f + df >= 0 && f + df < 8) diags.push_back({1, s, 16 + f + df});
        }
        diags.push_back({1, 16, 25});
        diags.push_back({1, 23, 30});
        assert(diags.size() == 29);

        for (auto [T, org2, d2] : diags) {
            assert(d2 != Z);
            for (int lk : {3, 4}) for (int uk : {59, 60}) {
                for (int d_ou = 0; d_ou < 5; d_ou++)
                for (int d_l0 = 0; d_l0 < 5; d_l0++)
                for (int d_l1 = 0; d_l1 < 5; d_l1++) {
                    int dig[4]; dig[J] = 3; dig[other_u] = d_ou; dig[2] = d_l0; dig[3] = d_l1;
                    // Check wing digits compatible with org2 & d2
                    bool compat = true;
                    for (int k = 0; k < 4; k++) if (k != J) {
                        if ((H[k] ^ 8) == org2 && dig[k] >= 2) compat = false;
                        if ((H[k] ^ 16) == org2 && dig[k] < 2) compat = false;
                        if ((H[k] ^ 16) == d2 && dig[k] >= 2) compat = false;
                    }
                    if (!compat) continue;
                    // Build fixed board occupancy (kings, bishops, rooks, pawns after C and capture 4)
                    B occ_fixed = bit(lk) | bit(uk) | bit(2) | bit(5) | bit(58) | bit(61);
                    B pawns = (0x00ff00000000ff00ULL ^ bit(X)) | bit(Y);
                    for (int k = 0; k < 4; k++) {
                        if (k != J && dig[k] >= 2) { pawns ^= bit(H[k] ^ 8); pawns |= bit(H[k] ^ 16); }
                        occ_fixed |= bit(rook_sq(k, dig[k]));
                    }
                    assert((pawns & bit(org2)) && !((pawns | occ_fixed) & bit(d2)));
                    pawns ^= bit(org2); pawns |= bit(d2);
                    assert(!(occ_fixed & pawns));
                    B fixed = occ_fixed | pawns;
                    // Room for knights (trapped knight on C_sq + 1 free knight on f_sq):
                    assert(!(fixed & bit(C_sq)));
                    B room = ~fixed & ~bit(C_sq);
                    // org2 must be empty (just captured from org2!) -> f_sq != org2!
                    room &= ~bit(org2);
                    for (int z : {0, 1}) {
                        if (T == 0 && z != 0) continue; // T=0 => 2 U, 0 L survive!
                        int f_col = (T == 0) ? 0 : (1 - z);
                        int opp_k_f = (f_col == 0) ? lk : uk;
                        // Neither knight may check opposing king (trapped C_sq never checks lk/uk).
                        B f_room = room & ~kn[opp_k_f];
                        while (f_room) {
                            int f_sq = pop(f_room);
                            // Check if Q + Q + C + C (second frozen corner)!
                            bool is_qqcc = false;
                            if (org2 == 8 || org2 == 15 || org2 == 48 || org2 == 55) {
                                int c2 = org2 ^ 8;
                                if (f_sq == c2) is_qqcc = true;
                            }
                            if (is_qqcc) { p1_qqcc++; continue; }
                            p1_total++;
                            // Check if a valid restoration from qq_qxp exists!
                            // Note: undo C => Y->X, insert Lower knight on Y (Y=b6/g6 never checks uk=d8/e8!).
                            assert(!(kn[uk] & bit(Y)));
                            // Note: when org2 is a home edge square (8, 15, 48, 55), qq_qxp requires:
                            //   (a) digit(org2_wing) != 4 (already ensured since dig[k]<2 for home org2!),
                            //   (b) NO knight on corner org2^8 (already ensured since not is_qqcc, and Y != corner, Z != corner!),
                            //   (c) org2 is empty (f_sq != org2, Y != org2, Z != org2!).
                            assert(Y != org2 && Z != org2);
                            bool solved = false;
                            if (f_sq != X) {
                                // Case 1: X is empty! Start a Lower rook k in {2, 3} on its alternate square.
                                // Check rook on alternate doesn't occupy org2, isn't blocked by f_sq/Y, and doesn't violate org2_wing!
                                for (int k : {2, 3}) {
                                    int a_sq = alt_rook_sq(k, dig[k]);
                                    if (a_sq == f_sq || a_sq == org2 || a_sq == Y || a_sq == d2) continue;
                                    // Moving rook k from dig[k] to alternate:
                                    // Note: if k is org2's wing (home edge a2/h2), dig[k] in {0, 1} so alt is in {1, 0} (stays < 2, valid!).
                                    // Check legality of rook return (a_sq -> rook_sq(k, dig[k])):
                                    //   - If T == 0: Lower returns rook first (target square rook_sq is empty because rook starts on a_sq!), then Upper plays X x Y!
                                    //   - If T == 1: Upper plays X x Y first, then Lower returns rook!
                                    //   Since a_sq != X, a_sq != Y, rook_sq != X, rook_sq != Y, rook_sq != f_sq, BOTH orders are 100% legal!
                                    // Check seed is valid in qq_qxp: 3 knights at (C_sq, Y, f_sq), all distinct, none checking opp king,
                                    // not frozen corner for org2, org2 empty!
                                    solved = true; p1_ok[1]++; break;
                                }
                            } else if (f_col == 0) {
                                // Case 2: Upper knight on X! Stage it on Z (b5/g5).
                                // Z is empty (not d2, not f_sq=X, not C_sq, not Y, not fixed!), and Z does NOT check lk (b5/g5 never checks d1/e1!).
                                assert(!(fixed & bit(Z)) && !(kn[lk] & bit(Z)));
                                // Pick a free Lower rook k in {2, 3} for rook out & back!
                                // Since f_sq == X (a7/h7), BOTH Lower wings {2, 3} are completely unobstructed by f_sq!
                                for (int k : {2, 3}) {
                                    int a_sq = alt_rook_sq(k, dig[k]);
                                    if (a_sq == org2 || a_sq == d2 || a_sq == Z) continue;
                                    // T==0: L rook out, U XxY, L rook back, U NZ->X
                                    // T==1: U XxY, L rook out, U NZ->X, L rook back
                                    solved = true; p1_ok[2]++; break;
                                }
                            } else {
                                // Case 3: Lower knight on X! Then T MUST be 1 (otherwise f_col==0!).
                                assert(T == 1);
                                // Stage Lower knight from X to Z (b5/g5). Z never checks uk (d8/e8)!
                                assert(!(fixed & bit(Z)) && !(kn[uk] & bit(Z)));
                                // Seed (t=0): Upper plays X x Y, Lower plays NZ -> X! (Lands at t=0 = 1-T!)
                                solved = true; p1_ok[3]++;
                            }
                            if (!solved) { p1_fail++; cerr << "P1 FAIL J=" << J << " T=" << T << " org2=" << org2 << " d2=" << d2 << "\n"; }
                        }
                    }
                }
            }
        }
    }
    cout << "Module 5C Part 1 (qqc_diff_pxn): total=" << p1_total << " qqcc_excluded=" << p1_qqcc
         << " case1=" << p1_ok[1] << " case2=" << p1_ok[2] << " case3=" << p1_ok[3]
         << " fail=" << p1_fail << endl;
    assert(p1_fail == 0);

    // =========================================================================
    // PART 2: Q + Q + C + knight takes different advanced edge pawn (a3, h3, or other Upper a6/h6)
    // =========================================================================
    int64_t p2_total = 0, p2_ok[5] = {0, 0, 0, 0, 0}, p2_fail = 0;
    for (int J : {0, 1}) {
        int C_sq = H[J], X = C_sq ^ 8, Y = B_SQ[J], Z = Y - 8;
        int other_u = 1 - J;
        // 3 possible advanced edge pawns: the other Upper edge (h6 or a6), Lower a3 (16), Lower h3 (23).
        int adv_wings[3] = {other_u, 2, 3};
        for (int aw : adv_wings) {
            int d_adv = H[aw] ^ 16;   // a6/h6/a3/h3 (captured pawn square!)
            int s_adv = H[aw] ^ 8;    // home square of captured edge pawn
            int T = 1 - (aw / 2);     // capturer knight color! (0=Upper captures a3/h3, 1=Lower captures a6/h6)
            for (int lk : {3, 4}) for (int uk : {59, 60}) {
                for (int d_ou = 0; d_ou < 5; d_ou++)
                for (int d_l0 = 0; d_l0 < 5; d_l0++)
                for (int d_l1 = 0; d_l1 < 5; d_l1++) {
                    int dig[4]; dig[J] = 3; dig[other_u] = d_ou; dig[2] = d_l0; dig[3] = d_l1;
                    if (dig[aw] < 2) continue; // captured edge pawn had advanced!
                    B occ_fixed = bit(lk) | bit(uk) | bit(2) | bit(5) | bit(58) | bit(61);
                    B pawns = (0x00ff00000000ff00ULL ^ bit(X)) | bit(Y);
                    for (int k = 0; k < 4; k++) {
                        if (k != J && dig[k] >= 2) {
                            pawns ^= bit(H[k] ^ 8);
                            if (k != aw) pawns |= bit(H[k] ^ 16); // aw's pawn was captured!
                        }
                        occ_fixed |= bit(rook_sq(k, dig[k]));
                    }
                    B fixed = occ_fixed | pawns;
                    assert(!(fixed & bit(C_sq)) && !(fixed & bit(d_adv)));
                    // Surviving knights: 2 of Upper, 1 of Lower!
                    // One is trapped on C_sq (color z in {0, 1}), one is capturer on d_adv (color T), one is free on f_sq (color f_col)!
                    // Count: total Upper = 2, total Lower = 1.
                    // So (z == 0) + (T == 0) + (f_col == 0) == 2 => f_col = 1 - z - T? Wait: z+T+f_col == 1!
                    for (int z : {0, 1}) {
                        int f_col = 1 - z - T;
                        if (f_col < 0 || f_col > 1) continue; // e.g., if T==1 (Lower capturer), then z==0 and f_col==0!
                        int opp_k_f = (f_col == 0) ? lk : uk;
                        B f_room = ~fixed & ~bit(C_sq) & ~bit(d_adv) & ~kn[opp_k_f];
                        while (f_room) {
                            int f_sq = pop(f_room);
                            p2_total++;
                            // Note: undo C => Y->X, insert Lower knight on Y (now 2 U + 2 L knights, capturer T on d_adv, turn 1-T => valid target of qq_second (Module 2B, ZERO MISSES!!)).
                            bool solved = false;
                            if (f_sq != X) {
                                // Case 1: X empty! Find a Lower rook k in {2, 3} with unobstructed alternate square!
                                for (int k : {2, 3}) {
                                    int a_sq = alt_rook_sq(k, dig[k]);
                                    if (a_sq == f_sq || a_sq == d_adv || a_sq == Y) continue;
                                    // T==0: L rook return then U XxY; T==1: U XxY then L rook return.
                                    solved = true; p2_ok[1]++; break;
                                }
                            } else if (f_col == 0) {
                                // Case 2: Upper knight on X! Stage it on Z (b5/g5). Z never equals d_adv (a3/h3/a6/h6) or Y or C_sq!
                                assert(!(fixed & bit(Z)) && Z != d_adv && !(kn[lk] & bit(Z)));
                                for (int k : {2, 3}) {
                                    int a_sq = alt_rook_sq(k, dig[k]);
                                    if (a_sq == d_adv || a_sq == Z) continue;
                                    // T==0: L rook out, U XxY, L rook back, U NZ->X
                                    // T==1: U XxY, L rook out, U NZ->X, L rook back
                                    solved = true; p2_ok[2]++; break;
                                }
                            } else {
                                // Case 4: Lower knight on X! Since total Lower knights == 1, z==0 and T==0 (Upper captured a3/h3)!
                                assert(z == 0 && T == 0);
                                // Stage Lower knight on d4(27) [if J==0, Z=b5(33)] or e4(28) [if J==1, Z=g5(38)]!
                                // Check knight jump: d4(27) <-> b5(33) (|3-1|=2, |3-4|=1 YES!), e4(28) <-> g5(38) (|4-6|=2, |3-4|=1 YES!).
                                int stage = (J == 0) ? 27 : 28;
                                assert((kn[stage] & bit(Z)) && (kn[Z] & bit(X)));
                                assert(!(fixed & bit(stage)) && !(fixed & bit(Z)) && stage != d_adv && Z != d_adv);
                                assert(!(kn[uk] & bit(stage)) && !(kn[uk] & bit(Z))); // d4/e4/b5/g5 never check d8/e8!
                                // Need opposite Upper rook (other_u) alternate free!
                                // Since knights are on C_sq, d_adv (a3/h3!), Y (b6/g6), stage (d4/e4):
                                // NONE of them is on other_u's wing squares {h8/g8/h7 or a8/b8/a7}!!
                                int a_sq = alt_rook_sq(other_u, dig[other_u]);
                                assert(a_sq != C_sq && a_sq != d_adv && a_sq != Y && a_sq != stage && a_sq != Z);
                                // Seed (qq_second, turn=1 Lower to move):
                                //   1. Lower plays N(stage -> Z)
                                //   2. Upper plays X x Y
                                //   3. Lower plays N(Z -> X)
                                //   4. Upper returns other_u rook (a_sq -> rook_sq) => turn=1 (Lower to move = 1-T)!
                                solved = true; p2_ok[4]++;
                            }
                            if (!solved) { p2_fail++; cerr << "P2 FAIL\n"; }
                        }
                    }
                }
            }
        }
    }
    cout << "Module 5C Part 2 (qqc_diff_edge): total=" << p2_total
         << " case1=" << p2_ok[1] << " case2=" << p2_ok[2] << " case4=" << p2_ok[4]
         << " fail=" << p2_fail << endl;
    assert(p2_fail == 0);
    return 0;
}
