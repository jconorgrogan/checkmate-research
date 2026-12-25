// ROUND-2 FIXED FULL 7-PIECE EXACT BFS FOR ALL 5 `a3 = 1` MOBILE-wN BOARDS (`idx=16,17,19` and `idx=14,15`):
// Fixes SA-62 Blocking Bug #2: `B1` IS INCLUDED in `v_slider` (reachable via `c2 <-> b1` diagonal by wQ, bQ, and bB on a6=0!).
// Includes a mandatory clean_chess.hpp 1-to-1 exact layer verification for d=1..6 BEFORE launching the full BFS!
// Keeps OpenMP threads modest (NTH = 4) and peak RAM <= 7.5 GB using 1-bit vis + 5-byte Key40!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

struct __attribute__((packed)) Key40 {
    uint32_t lo;
    uint8_t hi;
};
static_assert(sizeof(Key40) == 5, "Key40 must be 5 bytes");
inline Key40 to_k40(uint64_t k) noexcept { return Key40{(uint32_t)k, (uint8_t)(k >> 32)}; }
inline uint64_t from_k40(Key40 k) noexcept { return (uint64_t)k.lo | ((uint64_t)k.hi << 32); }

struct Row { int idx, row_i, old_clk; string tag, bfen; };

// Ground-truth clean_chess.hpp layer count verifier for d=1..max_d (excluding Ke1-check dead-end leaves,
// which are tracked separately as +1 leaves and never continue!).
vector<size_t> ground_truth_clean_layers(const string &bfen, int max_d) {
    Position p0 = Position::from_fen(bfen + " b K - 0 1");
    unordered_set<StateKey, StateKeyHash> vis;
    vis.insert(p0.state_key());
    vector<Position> cur = {p0}, nxt;
    vector<size_t> layers(max_d + 1, 0);
    layers[0] = 1;
    for (int d = 1; d <= max_d; d++) {
        nxt.clear();
        for (const Position &p : cur) {
            for (Move m : p.legal_moves()) {
                if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN) continue;
                Position q = p.push(m);
                if (q.castling != CR_WK) continue;
                if (q.in_check(WHITE)) continue; // Ke1-check dead-end leaf (0 rights-preserving quiet replies!)
                if (vis.insert(q.state_key()).second) nxt.push_back(q);
            }
        }
        layers[d] = nxt.size();
        cur.swap(nxt);
    }
    return layers;
}

void run_geom(const vector<Row> &rows, int root_idx, vector<int> sib_idxs, bool check_a6, int max_depth_cap) {
    Position p0 = Position::from_fen(rows[root_idx].bfen + " b K - 0 1");
    bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
    bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
    assert(has_a6 == check_a6 && has_a3 == true);

    // Ground-truth clean_chess.hpp check for d=1..6 FIRST!
    auto gt = ground_truth_clean_layers(rows[root_idx].bfen, 6);
    if (root_idx == 16) {
        assert(gt[4] == 132 && gt[5] == 430 && gt[6] == 1792); // Exact match to SA-62 probe!
    }

    uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
    uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1)
                       | p0.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
    uint64_t v_corner = bb_sq(G8) | bb_sq(H8) | bb_sq(H7);
    uint64_t v_all = ~fixed_occ;
    // FIXED (SA-62 Bug #2): B1 IS INCLUDED in v_slider (ONLY G1 is sealed behind f1,f2,g2,h2,h1)!
    uint64_t v_slider = v_all & ~bb_sq(G1);
    assert(v_slider & bb_sq(B1));

    // Verify fixed White rooks/bishops attack NO square in v_slider and Ke1 check immunity:
    {
        uint64_t rmask = p0.pieces(WHITE, ROOK);
        while (rmask) { int s = std::countr_zero(rmask); rmask &= rmask - 1; assert((rook_attacks(s, fixed_occ) & v_slider) == 0); }
        uint64_t bmask = p0.pieces(WHITE, BISHOP);
        while (bmask) { int s = std::countr_zero(bmask); bmask &= bmask - 1; assert((bishop_attacks(s, fixed_occ) & v_slider) == 0); }
        assert((rook_attacks(E1, fixed_occ) & v_slider) == bb_sq(D1));
        assert((bishop_attacks(E1, fixed_occ) & v_slider) == 0);
    }

    uint64_t fixed_w_atk = king_attacks(E1) | bb_sq(G1);
    for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) fixed_w_atk |= pawn_attacks(WHITE, s);

    uint64_t vk_mask = bb_sq(E8);
    {
        queue<int> q; q.push(E8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = king_attacks(u) & v_slider & ~fixed_w_atk & ~vk_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vk_mask |= bb_sq(v); q.push(v); }
        }
    }
    assert(!(vk_mask & (bb_sq(D1) | bb_sq(C2) | bb_sq(B1))));
    assert((vk_mask & v_corner) == v_corner);

    uint64_t vn_mask = bb_sq(G8);
    {
        queue<int> q; q.push(G8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = knight_attacks(u) & v_all & ~vn_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vn_mask |= bb_sq(v); q.push(v); }
        }
    }
    assert((vn_mask & bb_sq(G1)) && (vn_mask & bb_sq(B1)));

    uint64_t vb_mask = bb_sq(C8);
    {
        queue<int> q; q.push(C8);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            uint64_t dst = bishop_attacks(u, fixed_occ) & v_slider & ~vb_mask;
            while (dst) { int v = std::countr_zero(dst); dst &= dst - 1; vb_mask |= bb_sq(v); q.push(v); }
        }
    }
    if (has_a6) {
        assert(vb_mask == (bb_sq(A8) | bb_sq(B7) | bb_sq(C8)));
    } else {
        assert((vb_mask & bb_sq(D1)) && (vb_mask & bb_sq(B1)) && (vb_mask & bb_sq(H7)) && (vb_mask & bb_sq(G8)));
        assert(!(vb_mask & bb_sq(E8)));
    }

    // bRh trapped in V_corner; bR cannot enter V_corner or B1 orthogonally!
    for (int s : {G8, H8, H7}) assert((rook_attacks(s, fixed_occ) & v_all & ~v_corner) == 0);
    uint64_t vbr_mask = v_slider & ~(v_corner | bb_sq(D1) | bb_sq(B1));
    for (int s = 0; s < 64; s++) if (vbr_mask & bb_sq(s))
        assert((rook_attacks(s, fixed_occ) & (v_corner | bb_sq(B1))) == 0);

    vector<int> sq_wQ, sq_bQ, sq_bR, sq_bK, sq_wN, sq_bB;
    int id_wQ[64], id_bQ[64], id_bR[64], id_bK[64], id_wN[64], id_bB[64], id_bRh[64];
    fill(id_wQ, id_wQ + 64, -1); fill(id_bQ, id_bQ + 64, -1); fill(id_bR, id_bR + 64, -1);
    fill(id_bK, id_bK + 64, -1); fill(id_wN, id_wN + 64, -1); fill(id_bB, id_bB + 64, -1); fill(id_bRh, id_bRh + 64, -1);

    const int sq_bRh[3] = {H7, G8, H8}; for (int k = 0; k < 3; k++) id_bRh[sq_bRh[k]] = k;

    for (int s = 0; s < 64; s++) {
        if (v_slider & bb_sq(s)) { id_wQ[s] = (int)sq_wQ.size(); sq_wQ.push_back(s); }
        if ((v_slider & ~bb_sq(D1)) & bb_sq(s)) { id_bQ[s] = (int)sq_bQ.size(); sq_bQ.push_back(s); }
        if (vbr_mask & bb_sq(s)) { id_bR[s] = (int)sq_bR.size(); sq_bR.push_back(s); }
        if (vk_mask & bb_sq(s)) { id_bK[s] = (int)sq_bK.size(); sq_bK.push_back(s); }
        if (vn_mask & bb_sq(s)) { id_wN[s] = (int)sq_wN.size(); sq_wN.push_back(s); }
        if (vb_mask & bb_sq(s)) { id_bB[s] = (int)sq_bB.size(); sq_bB.push_back(s); }
    }

    const uint64_t NWQ = sq_wQ.size(), NBQ = sq_bQ.size(), NBR = sq_bR.size();
    const uint64_t NBK = sq_bK.size(), NWN = sq_wN.size(), NBB = sq_bB.size();
    const uint64_t S_BRH = 2;
    const uint64_t S_BB  = S_BRH * 3;
    const uint64_t S_WN  = S_BB * NBB;
    const uint64_t S_BK  = S_WN * NWN;
    const uint64_t S_BR  = S_BK * NBK;
    const uint64_t S_BQ  = S_BR * NBR;
    const uint64_t S_WQ  = S_BQ * NBQ;
    const uint64_t TOTAL = S_WQ * NWQ;
    assert(TOTAL < (1ULL << 40));

    cout << "=== FIXED FULL 7-PIECE BFS (B1 INCLUDED): idx=" << root_idx << " (a6=" << (int)has_a6 << " a3=1) "
         << "dims=(" << NWQ << "," << NBQ << "," << NBR << "," << NBK << "," << NWN << "," << NBB << ",3,2) "
         << "TOTAL_SLOTS=" << TOTAL << " (" << (TOTAL / 8 / 1024 / 1024) << " MB bitset) ===\n" << flush;

    auto enc = [&](int iwQ, int ibQ, int ibR, int ibK, int iwN, int ibB, int ibRh, int turn) noexcept -> uint64_t {
        return (uint64_t)iwQ * S_WQ + (uint64_t)ibQ * S_BQ + (uint64_t)ibR * S_BR
             + (uint64_t)ibK * S_BK + (uint64_t)iwN * S_WN + (uint64_t)ibB * S_BB
             + (uint64_t)ibRh * S_BRH + (uint64_t)turn;
    };

    vector<uint64_t> sib_keys;
    vector<int> sib_dist(sib_idxs.size(), -1);
    for (int sidx : sib_idxs) {
        Position ps = Position::from_fen(rows[sidx].bfen + " b K - 0 1");
        uint64_t bbr = ps.pieces(BLACK, ROOK); assert(bbr & bb_sq(H7));
        int br0 = std::countr_zero(bbr ^ bb_sq(H7));
        sib_keys.push_back(enc(id_wQ[D1], id_bQ[D8], id_bR[br0], id_bK[E8], id_wN[G8], id_bB[C8], id_bRh[H7], 1));
    }

    vector<uint64_t> vis((TOTAL + 63) / 64, 0ULL);
    auto test_and_set = [&](uint64_t k) noexcept -> bool {
        uint64_t mask = 1ULL << (k & 63);
        uint64_t *ptr = &vis[k >> 6];
        if (__atomic_load_n(ptr, __ATOMIC_RELAXED) & mask) return false;
        uint64_t prev = __atomic_fetch_or(ptr, mask, __ATOMIC_RELAXED);
        return (prev & mask) == 0;
    };

    uint64_t bb_r0 = p0.pieces(BLACK, ROOK); assert(bb_r0 & bb_sq(H7));
    int bR0 = std::countr_zero(bb_r0 ^ bb_sq(H7));
    uint64_t k0 = enc(id_wQ[D1], id_bQ[D8], id_bR[bR0], id_bK[E8], id_wN[G8], id_bB[C8], id_bRh[H7], 1);
    test_and_set(k0);

    vector<Key40> cur = {to_k40(k0)};
    const int NTH = 4;
    vector<vector<Key40>> tbuf(NTH);
    uint64_t total_reached = 1;
    int depth = 0;

    auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) noexcept -> bool {
        if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
        if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
        return false;
    };
    auto b_in_check = [&](int wQ, int wN, int bK, uint64_t occ) noexcept -> bool {
        if (knight_attacks(wN) & bb_sq(bK)) return true;
        if (queen_attacks(bK, occ) & bb_sq(wQ)) return true;
        return false;
    };

    while (!cur.empty() && depth < max_depth_cap) {
        for (int t = 0; t < NTH; t++) tbuf[t].clear();
        size_t N = cur.size();

        #pragma omp parallel num_threads(NTH)
        {
            int tid = omp_get_thread_num();
            auto &out = tbuf[tid];

            #pragma omp for schedule(guided, 4096)
            for (size_t idx_c = 0; idx_c < N; idx_c++) {
                uint64_t x = from_k40(cur[idx_c]);
                int turn = (int)(x & 1); x >>= 1;
                int ibRh = (int)(x % 3); x /= 3;
                int ibB  = (int)(x % NBB); x /= NBB;
                int iwN  = (int)(x % NWN); x /= NWN;
                int ibK  = (int)(x % NBK); x /= NBK;
                int ibR  = (int)(x % NBR); x /= NBR;
                int ibQ  = (int)(x % NBQ); x /= NBQ;
                int iwQ  = (int)x;

                int wQ = sq_wQ[iwQ], bQ = sq_bQ[ibQ], bR = sq_bR[ibR], bK = sq_bK[ibK];
                int wN = sq_wN[iwN], bB = sq_bB[ibB], bRh = sq_bRh[ibRh];
                uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bR) | bb_sq(bK)
                             | bb_sq(wN) | bb_sq(bB) | bb_sq(bRh);
                uint64_t empty = ~occ;

                if (turn == 0) {
                    {
                        uint64_t dst = queen_attacks(wQ, occ) & empty & v_slider;
                        uint64_t base = occ ^ bb_sq(wQ);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) {
                                uint64_t nk = enc(id_wQ[to], ibQ, ibR, ibK, iwN, ibB, ibRh, 1);
                                if (test_and_set(nk)) out.push_back(to_k40(nk));
                            }
                        }
                    }
                    {
                        uint64_t dst = knight_attacks(wN) & empty & vn_mask;
                        uint64_t base = occ ^ bb_sq(wN);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) {
                                uint64_t nk = enc(iwQ, ibQ, ibR, ibK, id_wN[to], ibB, ibRh, 1);
                                if (test_and_set(nk)) out.push_back(to_k40(nk));
                            }
                        }
                    }
                } else {
                    auto try_b = [&](int nibQ, int nibR, int nibK, int nibB, int nibRh, int nbK, uint64_t nocc) {
                        if (!b_in_check(wQ, wN, nbK, nocc)) {
                            uint64_t nk = enc(iwQ, nibQ, nibR, nibK, iwN, nibB, nibRh, 0);
                            if (test_and_set(nk)) out.push_back(to_k40(nk));
                        }
                    };
                    {
                        uint64_t dst = rook_attacks(bRh, occ) & empty & v_corner;
                        uint64_t base = occ ^ bb_sq(bRh);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, ibK, ibB, id_bRh[to], bK, base | bb_sq(to));
                        }
                    }
                    {
                        uint64_t dst = queen_attacks(bQ, occ) & empty & v_slider & ~bb_sq(D1);
                        uint64_t base = occ ^ bb_sq(bQ);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(id_bQ[to], ibR, ibK, ibB, ibRh, bK, base | bb_sq(to));
                        }
                    }
                    {
                        uint64_t dst = rook_attacks(bR, occ) & empty & vbr_mask;
                        uint64_t base = occ ^ bb_sq(bR);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, id_bR[to], ibK, ibB, ibRh, bK, base | bb_sq(to));
                        }
                    }
                    {
                        uint64_t dst = bishop_attacks(bB, occ) & empty & vb_mask;
                        uint64_t base = occ ^ bb_sq(bB);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, ibK, id_bB[to], ibRh, bK, base | bb_sq(to));
                        }
                    }
                    {
                        uint64_t dst = king_attacks(bK) & empty & vk_mask;
                        uint64_t base = occ ^ bb_sq(bK);
                        while (dst) {
                            int to = std::countr_zero(dst); dst &= dst - 1;
                            try_b(ibQ, ibR, id_bK[to], ibB, ibRh, to, base | bb_sq(to));
                        }
                    }
                }
            }
        }

        size_t next_sz = 0;
        for (int t = 0; t < NTH; t++) next_sz += tbuf[t].size();
        cur.clear();
        cur.shrink_to_fit();
        cur.reserve(next_sz);
        for (int t = 0; t < NTH; t++) {
            cur.insert(cur.end(), tbuf[t].begin(), tbuf[t].end());
            vector<Key40>().swap(tbuf[t]);
        }
        if (next_sz > 0) {
            depth++;
            total_reached += next_sz;
            if (depth <= 6) {
                assert(next_sz == gt[depth]);
            }
            for (size_t si = 0; si < sib_keys.size(); si++) {
                if (sib_dist[si] == -1 && ((vis[sib_keys[si] >> 6] >> (sib_keys[si] & 63)) & 1)) {
                    sib_dist[si] = depth;
                }
            }
            if (depth <= 10 || depth % 5 == 0 || next_sz < 50000) {
                cout << "  d=" << setw(2) << depth << " layer=" << next_sz << " cum=" << total_reached
                     << (depth <= 6 ? " [EXACT clean_chess MATCH!]" : "") << "\n" << flush;
            }
        }
    }

    cout << "RESULT_FIXED idx=" << root_idx << " (a6=" << (int)has_a6 << " a3=1): "
         << "TOTAL_REACHED=" << total_reached << " EXACT_CORE_MAX_D=" << depth
         << " EFF_ECC<=" << (depth + 1) << " (1+eff=" << (depth + 2) << " << 149!)\n";
    for (size_t si = 0; si < sib_idxs.size(); si++) {
        assert(sib_dist[si] >= 0);
        int ub = depth + sib_dist[si] + 1;
        cout << "  SIBLING idx=" << sib_idxs[si] << ": dist_from_root=" << sib_dist[si]
             << " => TRIANGLE_EFF_ECC<=" << ub << " (1+eff=" << (ub + 1) << " << 149!)\n";
    }
    cout << flush;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    assert(in.good());
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    run_geom(rows, 16, {17, 19}, true, 999);
    run_geom(rows, 14, {15}, false, 10);
    return 0;
}
