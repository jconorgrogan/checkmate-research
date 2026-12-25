// EXHAUSTIVE EXACT BFS OF `HUB_g8` (`wN == g8, bRh in {h7, h8}`, ALL 5 OTHER PIECES `wQ, bQ, bB, bR, bK` FREE OUTSIDE V_corner!)
// FOR ALL 10 FINAL `bc36` BOARDS (`idx in {4,5,6,7,9,14,15,16,17,19}`)!
// Uses dense O(1) array indexing (`<= 80 MB` per thread, zero hashing overhead), checks EXACT coverage (`unr`)
// over ALL valid mutually non-checking states `(wQ, bQ, bB, bR, bK, bRh, turn)` with `wN == g8`!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    assert(in.good());
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    int ids[10] = {4, 5, 6, 7, 9, 14, 15, 16, 17, 19};
    #pragma omp parallel for num_threads(3) schedule(dynamic, 1)
    for (int ti = 0; ti < 10; ti++) {
        int i = ids[ti];
        Position p0 = Position::from_fen(rows[i].bfen + " b K - 0 1");
        bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
        bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
        uint64_t bb_r = p0.pieces(BLACK, ROOK);
        assert(bb_r & bb_sq(H7));
        int bR0 = std::countr_zero(bb_r ^ bb_sq(H7));

        uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
        uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1) | p0.pieces(WHITE, ROOK)
                           | bb_sq(G8) | bb_sq(A1) | bb_sq(F8);
        uint64_t v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);
        uint64_t forb_main = fixed_occ | v_corner | bb_sq(G1) | (has_a3 ? bb_sq(B1) : 0ULL);

        uint64_t fixed_w_atk = knight_attacks(G8) | king_attacks(E1) | bb_sq(G1);
        for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

        // Build exact square tables for each piece in V_main:
        vector<int> sq_wQ, sq_bQ, sq_bR, sq_bB, sq_bK;
        int id_wQ[64], id_bQ[64], id_bR[64], id_bB[64], id_bK[64];
        fill(id_wQ, id_wQ + 64, -1); fill(id_bQ, id_bQ + 64, -1);
        fill(id_bR, id_bR + 64, -1); fill(id_bB, id_bB + 64, -1); fill(id_bK, id_bK + 64, -1);

        // Compute exact king-reachable squares from e8 inside V_main \ fixed_w_atk:
        uint64_t vk_mask = 0;
        {
            queue<int> qk; qk.push(E8); vk_mask |= bb_sq(E8);
            while (!qk.empty()) {
                int u = qk.front(); qk.pop();
                uint64_t dst = king_attacks(u) & ~forb_main & ~fixed_w_atk;
                while (dst) {
                    int v = std::countr_zero(dst); dst &= dst - 1;
                    if (!(vk_mask & bb_sq(v))) { vk_mask |= bb_sq(v); qk.push(v); }
                }
            }
        }
        assert(!(vk_mask & (bb_sq(D1) | bb_sq(C2) | bb_sq(F6))));

        // Compute exact bishop-reachable squares from c8 inside V_main:
        uint64_t vb_mask = 0;
        {
            queue<int> qb; qb.push(C8); vb_mask |= bb_sq(C8);
            while (!qb.empty()) {
                int u = qb.front(); qb.pop();
                uint64_t dst = bishop_attacks(u, fixed_occ) & ~forb_main;
                while (dst) {
                    int v = std::countr_zero(dst); dst &= dst - 1;
                    if (!(vb_mask & bb_sq(v))) { vb_mask |= bb_sq(v); qb.push(v); }
                }
            }
        }
        assert(!(vb_mask & bb_sq(E8)));

        for (int s = 0; s < 64; s++) if (!(forb_main & bb_sq(s))) {
            id_wQ[s] = (int)sq_wQ.size(); sq_wQ.push_back(s);
            if (s != D1) {
                id_bQ[s] = (int)sq_bQ.size(); sq_bQ.push_back(s);
                id_bR[s] = (int)sq_bR.size(); sq_bR.push_back(s);
            }
            if (vb_mask & bb_sq(s)) {
                id_bB[s] = (int)sq_bB.size(); sq_bB.push_back(s);
            }
            if (vk_mask & bb_sq(s)) {
                id_bK[s] = (int)sq_bK.size(); sq_bK.push_back(s);
            }
        }

        const int NWQ = (int)sq_wQ.size(), NBQ = (int)sq_bQ.size(), NBR = (int)sq_bR.size();
        const int NBB = (int)sq_bB.size(), NBK = (int)sq_bK.size();
        const size_t S_TURN = 1;
        const size_t S_BRH  = 2;
        const size_t S_BB   = S_BRH * 2;
        const size_t S_BK   = S_BB * NBB;
        const size_t S_BR   = S_BK * NBK;
        const size_t S_BQ   = S_BR * NBR;
        const size_t S_WQ   = S_BQ * NBQ;
        const size_t TOTAL  = S_WQ * NWQ;

        auto enc = [&](int iwQ, int ibQ, int ibR, int ibK, int ibB, int brh_bit, int turn) noexcept -> uint32_t {
            return (uint32_t)((size_t)iwQ * S_WQ + (size_t)ibQ * S_BQ + (size_t)ibR * S_BR
                            + (size_t)ibK * S_BK + (size_t)ibB * S_BB + (size_t)brh_bit * S_BRH + (size_t)turn);
        };

        auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) noexcept -> bool {
            if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
            if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
            return false;
        };
        auto b_in_check = [&](int wQ, int bK, uint64_t occ) noexcept -> bool {
            return (queen_attacks(bK, occ) & bb_sq(wQ)) != 0;
        };

        vector<uint8_t> dist(TOTAL, 255);
        vector<uint32_t> cur, nxt;
        cur.reserve(1 << 18); nxt.reserve(1 << 18);

        uint32_t k0 = enc(id_wQ[D1], id_bQ[D8], id_bR[bR0], id_bK[E8], id_bB[C8], 0, 1);
        dist[k0] = 0;
        cur.push_back(k0);
        size_t reached = 1;
        int max_d = 0;

        while (!cur.empty()) {
            nxt.clear();
            for (uint32_t st : cur) {
                uint32_t x = st;
                int turn = x & 1; x >>= 1;
                int brh_bit = x & 1; x >>= 1;
                int ibB = x % NBB; x /= NBB;
                int ibK = x % NBK; x /= NBK;
                int ibR = x % NBR; x /= NBR;
                int ibQ = x % NBQ; x /= NBQ;
                int iwQ = x;

                int wQ = sq_wQ[iwQ], bQ = sq_bQ[ibQ], bR = sq_bR[ibR], bK = sq_bK[ibK], bB = sq_bB[ibB];
                int bRh = brh_bit ? H8 : H7;
                uint8_t nd = dist[st] + 1;
                uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK) | bb_sq(bB) | bb_sq(bRh);
                uint64_t empty_main = ~(occ | v_corner | bb_sq(G1) | (has_a3 ? bb_sq(B1) : 0ULL));

                if (turn == 0) {
                    uint64_t dst = queen_attacks(wQ, occ) & empty_main;
                    uint64_t base = occ ^ bb_sq(wQ);
                    while (dst) {
                        int to = std::countr_zero(dst); dst &= dst - 1;
                        if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) {
                            uint32_t nk = enc(id_wQ[to], ibQ, ibR, ibK, ibB, brh_bit, 1);
                            if (dist[nk] == 255) { dist[nk] = nd; nxt.push_back(nk); reached++; }
                        }
                    }
                } else {
                    auto try_b = [&](int nibQ, int nibR, int nibK, int nibB, int nbrh, int nbK, uint64_t nocc) {
                        if (!b_in_check(wQ, nbK, nocc)) {
                            uint32_t nk = enc(iwQ, nibQ, nibR, nibK, nibB, nbrh, 0);
                            if (dist[nk] == 255) { dist[nk] = nd; nxt.push_back(nk); reached++; }
                        }
                    };
                    // bRh toggle h7 <-> h8
                    {
                        int nbrh = 1 - brh_bit;
                        int to = nbrh ? H8 : H7;
                        try_b(ibQ, ibR, ibK, ibB, nbrh, bK, (occ ^ bb_sq(bRh)) | bb_sq(to));
                    }
                    // bQ
                    {
                        uint64_t dst = queen_attacks(bQ, occ) & empty_main & ~bb_sq(D1);
                        uint64_t base = occ ^ bb_sq(bQ);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(id_bQ[to], ibR, ibK, ibB, brh_bit, bK, base | bb_sq(to));
                        }
                    }
                    // bR
                    {
                        uint64_t dst = rook_attacks(bR, occ) & empty_main & ~bb_sq(D1);
                        uint64_t base = occ ^ bb_sq(bR);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, id_bR[to], ibK, ibB, brh_bit, bK, base | bb_sq(to));
                        }
                    }
                    // bB
                    {
                        uint64_t dst = bishop_attacks(bB, occ) & empty_main;
                        if (has_a6) dst &= (bb_sq(C8) | bb_sq(B7) | bb_sq(A8));
                        uint64_t base = occ ^ bb_sq(bB);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, ibK, id_bB[to], brh_bit, bK, base | bb_sq(to));
                        }
                    }
                    // bK
                    {
                        uint64_t dst = king_attacks(bK) & empty_main & vk_mask;
                        uint64_t base = occ ^ bb_sq(bK);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, id_bK[to], ibB, brh_bit, to, base | bb_sq(to));
                        }
                    }
                }
            }
            if (!nxt.empty()) max_d++;
            cur.swap(nxt);
        }

        // Now audit EXACT coverage of ALL valid mutually non-checking states with wN=g8!
        //   SetC: turn == 0 (White to move forward == turn_rev == 1 right after wN lands on g8!), (wQ != d1 || c2 empty)
        //   SetE: turn == 0 AND wQ == d1 AND c2 empty
        //   SetF: BOTH turns AND (wQ != d1) AND (wQ has >= 1 legal move)
        long long tot_C = 0, unr_C = 0, tot_E = 0, unr_E = 0, tot_A = 0, unr_A = 0;
        int max_d_C = 0, max_d_E = 0;
        string sample_unr_C = "", sample_unr_E = "";
        for (int iwQ = 0; iwQ < NWQ; iwQ++) {
            int wQ = sq_wQ[iwQ];
            for (int ibQ = 0; ibQ < NBQ; ibQ++) {
                int bQ = sq_bQ[ibQ]; if (bQ == wQ) continue;
                for (int ibR = 0; ibR < NBR; ibR++) {
                    int bR = sq_bR[ibR]; if (bR == wQ || bR == bQ) continue;
                    for (int ibK = 0; ibK < NBK; ibK++) {
                        int bK = sq_bK[ibK]; if (bK == wQ || bK == bQ || bK == bR) continue;
                        for (int ibB = 0; ibB < NBB; ibB++) {
                            int bB = sq_bB[ibB]; if (bB == wQ || bB == bQ || bB == bR || bB == bK) continue;
                            uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK) | bb_sq(bB) | bb_sq(H7);
                            if (w_in_check(bQ, bB, bR, occ) || b_in_check(wQ, bK, occ)) continue;
                            bool c2_occ = (bQ == C2 || bR == C2 || bB == C2);
                            bool in_A = !(wQ == D1 && c2_occ);
                            bool in_E = (wQ == D1 && !c2_occ);
                            for (int brh_bit = 0; brh_bit < 2; brh_bit++)
                            for (int turn = 0; turn < 2; turn++) {
                                uint8_t dd = dist[enc(iwQ, ibQ, ibR, ibK, ibB, brh_bit, turn)];
                                if (in_A) {
                                    tot_A++;
                                    if (dd == 255) unr_A++;
                                    if (turn == 0) {
                                        tot_C++;
                                        if (dd == 255) {
                                            unr_C++;
                                            if (sample_unr_C.empty()) {
                                                sample_unr_C = string("wQ=") + square_name(wQ) + " bQ=" + square_name(bQ)
                                                    + " bR=" + square_name(bR) + " bK=" + square_name(bK) + " bB=" + square_name(bB);
                                            }
                                        } else if (dd > max_d_C) max_d_C = dd;
                                    }
                                }
                                if (in_E && turn == 0) {
                                    tot_E++;
                                    if (dd == 255) {
                                        unr_E++;
                                        if (sample_unr_E.empty()) {
                                            sample_unr_E = string("bQ=") + square_name(bQ) + " bR=" + square_name(bR)
                                                + " bK=" + square_name(bK) + " bB=" + square_name(bB);
                                        }
                                    } else if (dd > max_d_E) max_d_E = dd;
                                }
                            }
                        }
                    }
                }
            }
        }

        #pragma omp critical
        {
            cout << "HUB_G8 idx=" << setw(2) << rows[i].idx << " i=" << rows[i].row_i
                 << " a6=" << (int)has_a6 << " a3=" << (int)has_a3
                 << " reached=" << reached << " MAX_D=" << max_d
                 << " | SetC(t=0,all): unr=" << unr_C << "/" << tot_C << " dC=" << max_d_C
                 << " | SetE(t=0,wQ=d1): unr=" << unr_E << "/" << tot_E << " dE=" << max_d_E
                 << " | SetA(both): unr=" << unr_A << "/" << tot_A << "\n";
            if (!sample_unr_C.empty()) cout << "   sample_unr_C: " << sample_unr_C << "\n";
            if (!sample_unr_E.empty()) cout << "   sample_unr_E: " << sample_unr_E << "\n";
            cout << flush;
        }
    }
    return 0;
}
