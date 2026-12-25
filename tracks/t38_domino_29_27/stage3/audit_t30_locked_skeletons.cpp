// Stage-3 Clean-Room Strictly-Conservative Exhaustive Audit of ALL Pawn Skeletons of `t30/locked_castling`
// (covering ALL 2,603 jobs, ALL 4,886,272,362 states, ALL 210,592 misses, ALL D1 captures & D1 forced checks)!
//
// In `locked_castling` (`close_locked_residuals.cpp`), EVERY miss is a Q/B + C board (`X->Y` among all 10 home/locked
// diagonals) plus ONE ordinary push `D` (`s_push -> d_push`, d_push in 16..47) plus any subset of the 6 opening steps.
// We test EVERY valid (X, Y, d_push, step_mask) pawn skeleton for:
//   - P x P (including EP!), asserting 0!
//   - P x N (any pawn of either side capturing onto any empty diagonal square)
//   - N x P / O x P (any pawn of either side captured)
//   - O x O (pawns unchanged)
// Outputs exact (nb, lp) histogram and nb<=6 signatures to `stage3/sigs_t30_locked.txt`!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using namespace stage3_audit;

int main() {
    const pair<int,int> STEPS[6] = {{8,16},{13,21},{15,23},{48,40},{53,45},{55,47}};
    vector<tuple<string, int, int, bool>> diags = {
        {"a7b6", 48, 41, false}, {"h7g6", 55, 46, false}, {"f7e6", 53, 44, false}, {"f7g6", 53, 46, false},
        {"a2b3",  8, 17, true},  {"h2g3", 15, 22, true},  {"f2e3", 13, 20, true},  {"f2g3", 13, 22, true},
        {"c2b3", 10, 17, true},  {"g2h3", 14, 23, true},
    };

    long long skeletons = 0, pxp_legal = 0, ep_legal = 0, c3_tests = 0;
    int min_nb = 99, min_lp = 99;
    map<pair<int,int>, long long> nb_lp_hist;
    map<uint64_t, long long> sig_hist;

    auto rec = [&](const PawnSig& sig) {
        c3_tests++;
        if (sig.nb < min_nb) min_nb = sig.nb;
        if (sig.lp < min_lp) min_lp = sig.lp;
        nb_lp_hist[{sig.nb, sig.lp}]++;
        if (sig.nb <= 6) sig_hist[sig.key()]++;
    };

    for (auto [nm, X, Y, is_w] : diags) {
        for (int d_push = 16; d_push < 48; d_push++) {
            int T = (d_push < 32) ? 1 : 0;
            int s_push = (T ? 8 : 48) + (d_push % 8);
            if (s_push == X || d_push == Y) continue;
            // Displaced pawn's own blocked home pawn cannot pass through Y:
            if (abs(d_push - s_push) == 16 && ((d_push + s_push) / 2) == Y) continue;
            if (is_w && T && s_push == Y - 8) continue;
            if (!is_w && !T && s_push == Y + 8) continue;

            for (int mask = 0; mask < 64; mask++) {
                uint64_t wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
                if (is_w) wp = (wp ^ (1ULL << X)) | (1ULL << Y);
                else      bp = (bp ^ (1ULL << X)) | (1ULL << Y);
                if (T) wp = (wp ^ (1ULL << s_push)) | (1ULL << d_push);
                else   bp = (bp ^ (1ULL << s_push)) | (1ULL << d_push);
                bool ok = true;
                for (int j = 0; j < 6; j++) if ((mask >> j) & 1) {
                    int fr = STEPS[j].first, to = STEPS[j].second;
                    if (fr == X || fr == s_push || ((wp | bp) & (1ULL << to))) { ok = false; break; }
                    if (j < 3) wp ^= (1ULL << fr) | (1ULL << to);
                    else       bp ^= (1ULL << fr) | (1ULL << to);
                }
                if (!ok) continue;
                skeletons++;

                // 1) Check P x P (direct diagonal) AND potential EP (white on rank 5 vs black double-push on rank 5, or vice versa)
                uint64_t w_atk = ((wp & ~0x0101010101010101ULL) << 7) | ((wp & ~0x8080808080808080ULL) << 9);
                uint64_t b_atk = ((bp & ~0x0101010101010101ULL) >> 9) | ((bp & ~0x8080808080808080ULL) >> 7);
                if ((w_atk & bp) || (b_atk & wp)) pxp_legal++;
                if (abs(d_push - s_push) == 16) {
                    int f = d_push % 8;
                    for (int df : {-1, 1}) {
                        int nf = f + df;
                        if (nf < 0 || nf > 7) continue;
                        int adj_sq = (d_push / 8) * 8 + nf;
                        if (T && (bp & (1ULL << adj_sq))) ep_legal++;
                        if (!T && (wp & (1ULL << adj_sq))) ep_legal++;
                    }
                }

                Position pos = Position::empty();
                pos.put_piece(E1, WHITE, KING); pos.put_piece(E8, BLACK, KING);
                uint64_t m = wp; while (m) { int s = std::countr_zero(m); m &= m - 1; pos.put_piece(s, WHITE, PAWN); }
                m = bp; while (m) { int s = std::countr_zero(m); m &= m - 1; pos.put_piece(s, BLACK, PAWN); }

                // 2) O x O
                rec(compute_pawn_sig(pos));
                // 3) P x N (both sides, any empty diagonal target!)
                m = wp;
                while (m) {
                    int s = std::countr_zero(m); m &= m - 1;
                    int r = sq_rank(s), f = sq_file(s);
                    for (int df : {-1, 1}) {
                        int nf = f + df, nr = r + 1;
                        if (nf < 0 || nf > 7 || nr > 6) continue;
                        int dst = make_sq(nf, nr);
                        if (pos.has_piece(dst)) continue;
                        Position q = pos; q.remove_piece(s); q.put_piece(dst, WHITE, PAWN);
                        rec(compute_pawn_sig(q));
                    }
                }
                m = bp;
                while (m) {
                    int s = std::countr_zero(m); m &= m - 1;
                    int r = sq_rank(s), f = sq_file(s);
                    for (int df : {-1, 1}) {
                        int nf = f + df, nr = r - 1;
                        if (nf < 0 || nf > 7 || nr < 1) continue;
                        int dst = make_sq(nf, nr);
                        if (pos.has_piece(dst)) continue;
                        Position q = pos; q.remove_piece(s); q.put_piece(dst, BLACK, PAWN);
                        rec(compute_pawn_sig(q));
                    }
                }
                // 4) N x P / O x P (either side loses any pawn!)
                m = wp | bp;
                while (m) {
                    int s = std::countr_zero(m); m &= m - 1;
                    Position q = pos; q.remove_piece(s);
                    rec(compute_pawn_sig(q));
                }
            }
        }
    }

    assert(pxp_legal == 0 && ep_legal == 0);
    assert(min_nb == 6 && min_lp == 12);
    cout << "=== CLEAN-ROOM SKELETON AUDIT [T30_LOCKED_210592_SUPERSET] ===\n";
    cout << "  skeletons=" << skeletons << " pxp_legal=" << pxp_legal << " ep_legal=" << ep_legal
         << " c3_tests=" << c3_tests << " | min_nb=" << min_nb << " min_lp=" << min_lp << "\n";
    cout << "  (nb,lp) hist:";
    for (const auto& [k, v] : nb_lp_hist) cout << " (" << k.first << "," << k.second << "):" << v;
    cout << "\n  distinct nb<=6 sigs=" << sig_hist.size() << "\n";

    ofstream out("/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_t30_locked.txt");
    assert(out);
    for (const auto& [k, v] : sig_hist) {
        out << "T30_LOCKED_SUPERSET " << ((k>>56)&255) << " " << ((k>>48)&255) << " " << ((k>>40)&255)
            << " " << ((k>>32)&255) << " " << ((k>>24)&255) << " " << ((k>>16)&255)
            << " " << ((k>>8)&255) << " " << v << "\n";
    }
    return 0;
}
