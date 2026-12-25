// Check EXACT hub BFS size & eccentricity for the 10 remaining `tag=02, v=g8, f6=0` BC36 boards
// when `wN == g8` is parked (and for `a6=0`, also test with `bB` free vs `bB in {c8,b7,a8}`!).
//Wait: FIRST check if `wN == g8` alone (even with `bB` FREE on `a6=0`!) fits in ~30-60M states!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

inline uint64_t pack_s(int wQ, int bQ, int bB, int bR1, int bR2, int bK, int turn) noexcept {
    if (bR1 > bR2) swap(bR1, bR2);
    return (uint64_t)wQ | ((uint64_t)bQ << 6) | ((uint64_t)bB << 12)
         | ((uint64_t)bR1 << 18) | ((uint64_t)bR2 << 24) | ((uint64_t)bK << 30)
         | ((uint64_t)turn << 36);
}
inline void unpack_s(uint64_t k, int &wQ, int &bQ, int &bB, int &bR1, int &bR2, int &bK, int &turn) noexcept {
    wQ = (int)(k & 63); bQ = (int)((k >> 6) & 63); bB = (int)((k >> 12) & 63);
    bR1 = (int)((k >> 18) & 63); bR2 = (int)((k >> 24) & 63); bK = (int)((k >> 30) & 63);
    turn = (int)((k >> 36) & 1);
}
struct FlatSet {
    vector<uint64_t> keys; size_t mask = 0, cnt = 0;
    void init(size_t pow2) { keys.assign(1ULL << pow2, 0ULL); mask = (1ULL << pow2) - 1; cnt = 0; }
    inline uint64_t mix(uint64_t x) const noexcept {
        x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33; return x;
    }
    inline bool insert(uint64_t raw_key) {
        uint64_t k = raw_key + 1;
        if ((cnt + 1) * 10 >= keys.size() * 7) rehash();
        size_t i = mix(k) & mask;
        while (true) {
            if (keys[i] == 0) { keys[i] = k; cnt++; return true; }
            if (keys[i] == k) return false;
            i = (i + 1) & mask;
        }
    }
    void rehash() {
        vector<uint64_t> old = std::move(keys);
        keys.assign(old.size() * 2, 0ULL); mask = keys.size() - 1;
        for (uint64_t k : old) { if (!k) continue; size_t i = mix(k) & mask; while (keys[i]) i = (i + 1) & mask; keys[i] = k; }
    }
};

int main(int argc, char **argv) {
    assert(argc == 2); // bc36_fens
    ifstream in(argv[1]);
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);

    // The 10 remaining boards: idx in {4,5,6,7,9,14,15,16,17,19}
    // Note: {6,7,9} have a6=1, a3=0; {16,17,19} have a6=1, a3=1;
    //       {4,5} have a6=0, a3=0; {14,15} have a6=0, a3=1!
    // Run exact BFS with wN fixed at g8 (and for a6=0, also restrict bB to {c8, b7, a8} to test hub size!)
    int ids[10] = {4, 5, 6, 7, 9, 14, 15, 16, 17, 19};
    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int ti = 0; ti < 10; ti++) {
        int i = ids[ti];
        Position p0 = Position::from_fen(rows[i].bfen + " b K - 0 1");
        bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
        int wQ0 = D1, bQ0 = D8, bB0 = C8, bK0 = E8;
        uint64_t bb_r = p0.pieces(BLACK, ROOK);
        int bR10 = std::countr_zero(bb_r); bb_r &= bb_r - 1; int bR20 = std::countr_zero(bb_r);
        uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
        uint64_t fixed_occ = wP | bP | p0.pieces(WHITE, KING) | p0.pieces(WHITE, BISHOP)
                           | p0.pieces(WHITE, ROOK) | p0.pieces(WHITE, KNIGHT)
                           | p0.pieces(BLACK, KNIGHT) | bb_sq(F8);
        uint64_t fixed_w_atk = knight_attacks(G8) | king_attacks(E1) | bb_sq(G1);
        for (int sq = 0; sq < 64; sq++) if (wP & bb_sq(sq)) fixed_w_atk |= pawn_attacks(WHITE, sq);

        auto w_in_check = [&](int bQ, int bB, int bR1, int bR2, int bK, uint64_t occ) noexcept -> bool {
            if (king_attacks(E1) & bb_sq(bK)) return true;
            if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR1) | bb_sq(bR2))) return true;
            if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
            return false;
        };
        auto b_in_check = [&](int wQ, int bK, uint64_t occ) noexcept -> bool {
            if (fixed_w_atk & bb_sq(bK)) return true;
            if (queen_attacks(bK, occ) & bb_sq(wQ)) return true;
            return false;
        };

        // For a6=0, restrict bB to {c8, b7, a8} in hub H_home (since bB->c8 is Stage 2!)
        uint64_t bB_mask = has_a6 ? ~0ULL : (bb_sq(C8) | bb_sq(B7) | bb_sq(A8));

        FlatSet vis; vis.init(20);
        uint64_t k0 = pack_s(wQ0, bQ0, bB0, bR10, bR20, bK0, 1);
        vis.insert(k0);
        vector<uint64_t> cur = {k0}, nxt; nxt.reserve(1 << 16);
        int d = 0;
        while (!cur.empty()) {
            nxt.clear();
            for (uint64_t st : cur) {
                int wQ, bQ, bB, bR1, bR2, bK, turn;
                unpack_s(st, wQ, bQ, bB, bR1, bR2, bK, turn);
                uint64_t mob = bb_sq(wQ) | bb_sq(bQ) | bb_sq(bB) | bb_sq(bR1) | bb_sq(bR2) | bb_sq(bK);
                uint64_t occ = fixed_occ | mob, empty = ~occ;
                if (turn == 0) {
                    uint64_t dst = queen_attacks(wQ, occ) & empty, base = occ ^ bb_sq(wQ);
                    while (dst) {
                        int to = std::countr_zero(dst); dst &= dst - 1;
                        if (!w_in_check(bQ, bB, bR1, bR2, bK, base | bb_sq(to))) {
                            uint64_t nk = pack_s(to, bQ, bB, bR1, bR2, bK, 1);
                            if (vis.insert(nk)) nxt.push_back(nk);
                        }
                    }
                } else {
                    auto try_b = [&](int nbQ, int nbB, int nbR1, int nbR2, int nbK, uint64_t nocc) {
                        if (!b_in_check(wQ, nbK, nocc)) {
                            uint64_t nk = pack_s(wQ, nbQ, nbB, nbR1, nbR2, nbK, 0);
                            if (vis.insert(nk)) nxt.push_back(nk);
                        }
                    };
                    { uint64_t dst = queen_attacks(bQ, occ) & empty, base = occ ^ bb_sq(bQ);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(to, bB, bR1, bR2, bK, base | bb_sq(to)); } }
                    { uint64_t dst = bishop_attacks(bB, occ) & empty & bB_mask, base = occ ^ bb_sq(bB);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, to, bR1, bR2, bK, base | bb_sq(to)); } }
                    { uint64_t dst = rook_attacks(bR1, occ) & empty, base = occ ^ bb_sq(bR1);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, to, bR2, bK, base | bb_sq(to)); } }
                    { uint64_t dst = rook_attacks(bR2, occ) & empty, base = occ ^ bb_sq(bR2);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, bR1, to, bK, base | bb_sq(to)); } }
                    { uint64_t dst = king_attacks(bK) & empty, base = occ ^ bb_sq(bK);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, bR1, bR2, to, base | bb_sq(to)); } }
                }
            }
            if (!nxt.empty()) d++;
            cur.swap(nxt);
        }
        #pragma omp critical
        cout << "BC36_HUB idx=" << setw(2) << rows[i].idx << " i=" << rows[i].row_i
             << " a6=" << (int)has_a6 << " states=" << vis.cnt << " HUB_MAX_D=" << d << "\n" << flush;
    }
    return 0;
}
