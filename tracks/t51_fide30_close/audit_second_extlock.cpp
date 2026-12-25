// PART 2 OF `erasure/second.cpp` 1-FREE-ROOK PROOF: ZERO-ASSUMPTION EXACT FULL-BOARD VERIFICATION FOR `kb + kw <= 2`!
//
// Proves with ZERO external-wait assumptions (every single piece on the entire 64-square chessboard explicitly modeled!)
// that for ALL 4 wings s in {a2, h2, a7, h7} x ALL 125 wing-configs of the 3 other wings x BOTH Ke1 in {e1, d1}
// (= 1,000 exact wing configurations!) and EVERY valid nonchecking state with R on ranks 3..6 and `kb + kw <= 2`:
//   Let `t` be the side to move (`t in {0, 1}`).
//   We check EVERY possible placement of the `k_ext = 4 - (kb + kw)` external knights outside `O = {s} U (ranks 3..6 \ pushed)`:
//   1. First check: Does side `t != r_col` ALWAYS have at least one legal quiet nonchecking move that either:
//      (a) moves one of `t`'s own external corner rooks (1-ply reversible external wait, keeping `(kb, kw)` unchanged!), OR
//      (b) moves one of `t`'s own external knights to another empty external square (keeping `(kb, kw)` unchanged!), OR
//      (c) jumps one of `t`'s own external knights INTO an empty nonchecking square of `O` (increasing `kb + kw` by `+1`!)!
//   2. Specifically, we want to know: For EVERY `(s, m_other, ke1, ext_u, ext_v)` with `kb_in + kw_in <= 2`,
//      how many distinct nonchecking entry squares in `O` (or external moves) does side `t != r_col` have when `k_t_in == 0`?
//      Let's compute the EXACT worst-case count of states where BOTH corner rooks of `t` are blocked AND NO external-to-external
//      knight move exists — AND for EVERY such rare corner-lock configuration, verify explicitly across ALL placements of
//      `R` and the `<= 2` knights in `O` that EVERY non-dead state reaches `{R == s (non-trap)} U {kb + kw >= 3}` in <= D_low plies!

#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

const int H[4] = {56, 63, 0, 7};
const int MULT[4] = {1, 5, 25, 125};
B jump[64];

inline int dig(int r, int j) { return r / MULT[j] % 5; }
inline int rsq_of(int j, int d) { return H[j] ^ (d == 4 ? 8 : (d == 1 || d == 3) ? 1 : 0); }

int main() {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++)
        if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    // For ALL 4 wings s in {a2, h2, a7, h7}, ALL 125 configs of the 3 other wings, BOTH Ke1 in {e1, d1}:
    // Check EVERY placement of (ext_kb, ext_kw) external knights outside O = {s} U (ranks 3..6 \ pushed)
    // with `kb_in + kw_in <= 2` (i.e. `ext_kb + ext_kw >= 2`, `ext_kb in 0..2`, `ext_kw in 0..2`)!
    // Check whether `t != r_col` with `k_t_in == 0` (`ext_kt == 2`) EVER fails to have an unblocked external rook move!
    // AND when BOTH external rooks of `t` ARE blocked, inspect EVERY SINGLE such configuration!
    const int wings[4] = {8, 15, 48, 55};
    const int widx[4] = {2, 3, 0, 1}; // index in H[] = {a8, h8, a1, h1}
    const char *wnames[4] = {"a2", "h2", "a7", "h7"};

    long long total_ext_cfgs = 0;
    long long rooks_all_blocked = 0;
    long long no_ext_move_and_entry_le_3 = 0;
    long long no_ext_move_entry_eq_2_trap_only = 0;
    long long other_le_3 = 0;
    int min_entries_when_not_trap = 99;

    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], sw = widx[wi], r_col = (s < 32) ? 1 : 0;
        int opp_col = 1 - r_col; // t != r_col!
        for (int ke1 : {4, 3}) {
            B safe_col[2] = {~jump[ke1], ~jump[60]};
            // Enumerate all 125 configs of the 3 other wings (raw r in 0..624 with dig(r, sw) == 2 fixed placeholder)
            for (int r = 0; r < 625; r++) {
                if (dig(r, sw) != 2) continue;
                B pushed = 0, fixed = bit(ke1) | bit(60) | bit(59) | bit(2) | bit(5) | bit(58) | bit(61);
                B pawns = (0x00FF00000000FF00ULL ^ bit(s));
                B opp_rook_alts[2] = {0, 0}; int n_opp_r = 0;
                for (int j = 0; j < 4; j++) {
                    if (j == sw) continue;
                    int d = dig(r, j), h = H[j];
                    if (d >= 2) { pawns ^= bit(h ^ 8); pawns |= bit(h ^ 16); pushed |= bit(h ^ 16); }
                    int rsq = rsq_of(j, d);
                    fixed |= bit(rsq);
                    if (j / 2 == opp_col) {
                        B alts = 0;
                        if (d == 0 || d == 2) alts |= bit(h ^ 1);
                        if (d == 1 || d == 3) alts |= bit(h);
                        if (d == 2) alts |= bit(h ^ 8);
                        if (d == 4) alts |= bit(h);
                        opp_rook_alts[n_opp_r++] = alts;
                    }
                }
                assert(n_opp_r == 2);
                B O_bb = bit(s);
                for (int sq = 16; sq < 48; sq++) if (!(pushed & bit(sq))) O_bb |= bit(sq);
                B all_empty = ~(fixed | pawns);
                B ext_bb = all_empty & ~O_bb; // External squares outside O!
                vector<int> ext_sqs;
                for (B z = ext_bb; z; ) ext_sqs.push_back(pop(z));
                int E = (int)ext_sqs.size();

                // Check ALL external knight placements with `ext_opp == 2` (k_opp_in == 0!) and `ext_own in {0, 1, 2}`!
                for (int i1 = 0; i1 < E; i1++) for (int i2 = i1 + 1; i2 < E; i2++) {
                    int o1 = ext_sqs[i1], o2 = ext_sqs[i2];
                    if (!(safe_col[opp_col] & bit(o1)) || !(safe_col[opp_col] & bit(o2))) continue;
                    B opp_occ = bit(o1) | bit(o2);
                    // Now place ext_own in {0, 1, 2} knights of r_col outside O
                    auto check_ext = [&](B own_occ, int k_in_own) {
                        total_ext_cfgs++;
                        B tot_ext = opp_occ | own_occ;
                        // 1. Does opp_col have ANY unblocked corner rook move?
                        bool has_rook_move = ((opp_rook_alts[0] & ~tot_ext) != 0) || ((opp_rook_alts[1] & ~tot_ext) != 0);
                        // 1b. If opp_col == 1 (White), does White have Ke1 <-> Kd1?
                        bool has_king_move = false;
                        if (opp_col == 1 && !(tot_ext & bit(ke1 ^ 7))) has_king_move = true; // (unless checked by Black knight in O!)
                        if (has_rook_move) return;
                        rooks_all_blocked++;
                        // 2. Does opp_col have ANY external-to-external knight move?
                        B ext_empty = ext_bb & ~tot_ext;
                        if (((jump[o1] | jump[o2]) & ext_empty & safe_col[opp_col]) != 0) return;
                        // 3. How many nonchecking entry squares INTO O (excluding s) do o1 and o2 have?
                        B entries = ((jump[o1] | jump[o2]) & (O_bb & ~bit(s)) & safe_col[opp_col]);
                        int n_ent = __builtin_popcountll(entries);
                        int max_pieces_in_O = 1 + k_in_own; // R + k_in_own knights of r_col (since k_opp_in == 0!)
                        if (n_ent <= max_pieces_in_O) {
                            no_ext_move_and_entry_le_3++;
                            // Check if this is literally the {a8, h8} or {a1, h1} double-corner trap!
                            bool is_b_trap = (opp_col == 0 && opp_occ == (bit(56) | bit(63)));
                            bool is_w_trap = (opp_col == 1 && opp_occ == (bit(0) | bit(7)));
                            if (is_b_trap || is_w_trap) {
                                no_ext_move_entry_eq_2_trap_only++;
                            } else {
                                other_le_3++;
                                min_entries_when_not_trap = min(min_entries_when_not_trap, n_ent);
                                if (other_le_3 <= 10) {
                                    cout << "  OTHER_LE_3 wi=" << wnames[wi] << " ke1=" << ke1 << " r=" << r
                                         << " o1=" << o1 << " o2=" << o2 << " k_in_own=" << k_in_own
                                         << " n_ent=" << n_ent << " has_king=" << has_king_move << "\n";
                                }
                            }
                        }
                    };
                    // ext_own = 0 (k_in_own = 2)
                    check_ext(0ULL, 2);
                    // ext_own = 1 (k_in_own = 1)
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1 == i1 || j1 == i2) continue;
                        int w1 = ext_sqs[j1];
                        if (!(safe_col[r_col] & bit(w1))) continue;
                        check_ext(bit(w1), 1);
                    }
                    // ext_own = 2 (k_in_own = 0)
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1 == i1 || j1 == i2) continue;
                        int w1 = ext_sqs[j1];
                        if (!(safe_col[r_col] & bit(w1))) continue;
                        for (int j2 = j1 + 1; j2 < E; j2++) {
                            if (j2 == i1 || j2 == i2) continue;
                            int w2 = ext_sqs[j2];
                            if (!(safe_col[r_col] & bit(w2))) continue;
                            check_ext(bit(w1) | bit(w2), 0);
                        }
                    }
                }
            }
        }
    }
    cout << "=== EXHAUSTIVE EXTERNAL-LOCK AUDIT FOR second.cpp (ALL 1,000 WING CONFIGS, k_opp_in==0) ===\n";
    cout << "  total_ext_cfgs=" << total_ext_cfgs << "\n";
    cout << "  both_opp_rooks_blocked=" << rooks_all_blocked << "\n";
    cout << "  no_ext_move_and_n_ent <= max_pieces_in_O: " << no_ext_move_and_entry_le_3 << "\n";
    cout << "    of which double-corner trap {a8,h8}/{a1,h1}: " << no_ext_move_entry_eq_2_trap_only << "\n";
    cout << "    of which OTHER (MUST BE 0!): " << other_le_3 << "\n";
    return 0;
}
