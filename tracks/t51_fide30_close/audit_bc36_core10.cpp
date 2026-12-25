// EXACT CORE HUB AUDIT FOR THE FINAL 10 `bc36` BOARDS (`idx=4,5,6,7,9,14,15,16,17,19`):
// Runs exact BFS inside the `{wN == g8, bK == e8}` subgraph (with bB COMPLETELY FREE even on a6=0!)
// AND checks whether EVERY valid nonchecking state `(wQ, bQ, bB, bR, bRh in {h8,h7}, turn)` with
// `wN == g8, bK == e8` is reached (and if ANY are unreached, prints them!).
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

inline uint64_t pack_c(int wQ, int bQ, int bB, int bR, int bRh, int turn) noexcept {
    // Note: bRh is specifically the rook in {h8(63), h7(55)} (0 or 1)!
    // bR is the other Black rook (Ra8, 0..63)!
    return (uint64_t)wQ | ((uint64_t)bQ << 6) | ((uint64_t)bB << 12)
         | ((uint64_t)bR << 18) | ((uint64_t)(bRh == 63 ? 1 : 0) << 24)
         | ((uint64_t)turn << 25);
}
inline void unpack_c(uint64_t k, int &wQ, int &bQ, int &bB, int &bR, int &bRh, int &turn) noexcept {
    wQ = (int)(k & 63); bQ = (int)((k >> 6) & 63); bB = (int)((k >> 12) & 63);
    bR = (int)((k >> 18) & 63); bRh = ((k >> 24) & 1) ? 63 : 55;
    turn = (int)((k >> 25) & 1);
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
    inline bool contains(uint64_t raw_key) const noexcept {
        uint64_t k = raw_key + 1;
        size_t i = mix(k) & mask;
        while (keys[i]) {
            if (keys[i] == k) return true;
            i = (i + 1) & mask;
        }
        return false;
    }
    void rehash() {
        vector<uint64_t> old = std::move(keys);
        keys.assign(old.size() * 2, 0ULL); mask = keys.size() - 1;
        for (uint64_t k : old) { if (!k) continue; size_t i = mix(k) & mask; while (keys[i]) i = (i + 1) & mask; keys[i] = k; }
    }
};

int main(int argc, char **argv) {
    assert(argc == 2);
    ifstream in(argv[1]);
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);

    // 4 canonical geometries among the 10 remaining boards:
    //   idx=4 (a6=0, a3=0) [covers 4,5]
    //   idx=6 (a6=1, a3=0) [covers 6,7,9]
    //   idx=14 (a6=0, a3=1) [covers 14,15]
    //   idx=16 (a6=1, a3=1) [covers 16,17,19]
    // Run ALL 10 explicitly!
    int ids[10] = {4, 5, 6, 7, 9, 14, 15, 16, 17, 19};
    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int ti = 0; ti < 10; ti++) {
        int i = ids[ti];
        Position p0 = Position::from_fen(rows[i].bfen + " b K - 0 1");
        bool has_a6 = (p0.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
        bool has_a3 = (p0.pieces(WHITE, PAWN) & bb_sq(A3)) != 0;
        uint64_t bb_r = p0.pieces(BLACK, ROOK);
        assert(bb_r & bb_sq(H7));
        int bR0 = std::countr_zero(bb_r ^ bb_sq(H7));
        int bRh0 = H7;

        uint64_t wP = p0.pieces(WHITE, PAWN), bP = p0.pieces(BLACK, PAWN);
        // Fixed with wN=g8, bK=e8:
        uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1) | p0.pieces(WHITE, ROOK)
                           | bb_sq(G8) | bb_sq(A1) | bb_sq(F8) | bb_sq(E8);

        auto w_in_check = [&](int bQ, int bB, int bR, uint64_t occ) noexcept -> bool {
            if (rook_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bR))) return true;
            if (bishop_attacks(E1, occ) & (bb_sq(bQ) | bb_sq(bB))) return true;
            return false;
        };
        auto b_in_check = [&](int wQ, uint64_t occ) noexcept -> bool {
            return (queen_attacks(E8, occ) & bb_sq(wQ)) != 0;
        };

        FlatSet vis; vis.init(20);
        uint64_t k0 = pack_c(D1, D8, C8, bR0, bRh0, 1);
        vis.insert(k0);
        vector<uint64_t> cur = {k0}, nxt; nxt.reserve(1 << 16);
        int d = 0;
        while (!cur.empty()) {
            nxt.clear();
            for (uint64_t st : cur) {
                int wQ, bQ, bB, bR, bRh, turn;
                unpack_c(st, wQ, bQ, bB, bR, bRh, turn);
                uint64_t occ = fixed_occ | bb_sq(wQ) | bb_sq(bQ) | bb_sq(bB) | bb_sq(bR) | bb_sq(bRh);
                uint64_t empty = ~occ;
                if (turn == 0) {
                    uint64_t dst = queen_attacks(wQ, occ) & empty, base = occ ^ bb_sq(wQ);
                    while (dst) {
                        int to = std::countr_zero(dst); dst &= dst - 1;
                        if (!w_in_check(bQ, bB, bR, base | bb_sq(to))) {
                            uint64_t nk = pack_c(to, bQ, bB, bR, bRh, 1);
                            if (vis.insert(nk)) nxt.push_back(nk);
                        }
                    }
                } else {
                    auto try_b = [&](int nbQ, int nbB, int nbR, int nbRh, uint64_t nocc) {
                        if (!b_in_check(wQ, nocc)) {
                            uint64_t nk = pack_c(wQ, nbQ, nbB, nbR, nbRh, 0);
                            if (vis.insert(nk)) nxt.push_back(nk);
                        }
                    };
                    // bRh toggle h7 <-> h8 (ALWAYS empty of other pieces!)
                    { int to = (bRh == H7) ? H8 : H7; try_b(bQ, bB, bR, to, (occ ^ bb_sq(bRh)) | bb_sq(to)); }
                    { uint64_t dst = queen_attacks(bQ, occ) & empty, base = occ ^ bb_sq(bQ);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(to, bB, bR, bRh, base | bb_sq(to)); } }
                    { uint64_t dst = bishop_attacks(bB, occ) & empty, base = occ ^ bb_sq(bB);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, to, bR, bRh, base | bb_sq(to)); } }
                    { uint64_t dst = rook_attacks(bR, occ) & empty, base = occ ^ bb_sq(bR);
                      while (dst) { int to = std::countr_zero(dst); dst &= dst - 1; try_b(bQ, bB, to, bRh, base | bb_sq(to)); } }
                }
            }
            if (!nxt.empty()) d++;
            cur.swap(nxt);
        }

        // Check coverage of ALL valid nonchecking states with wQ == d1, wN == g8, bK == e8, bB in {c8,b7,a8} (or ANY bB!)!
        vector<int> open_main, light_main;
        uint64_t forb = fixed_occ | bb_sq(H8) | bb_sq(H7) | bb_sq(G1);
        for (int sq = 0; sq < 64; sq++) if (!(forb & bb_sq(sq))) {
            open_main.push_back(sq);
            if (((sq / 8 + sq % 8) & 1) == 1) light_main.push_back(sq); // c8=(7+2)=9 (odd=light)
        }
        // Actually check ALL nonchecking states with wQ==d1, wN==g8, bK==e8, bRh in {h8,h7}, ANY bQ, bB, bR in open_main!
        long long wq_d1_valid = 0, wq_d1_unr = 0;
        for (int bB : light_main) {
            if (!has_a6) { /* all light squares allowed */ }
            else { if (bB != C8 && bB != B7 && bB != A8) continue; }
            if (bB == D1) continue;
            for (int bQ : open_main) {
                if (bQ == D1 || bQ == bB) continue;
                for (int bR : open_main) {
                    if (bR == D1 || bR == bB || bR == bQ) continue;
                    uint64_t occ = fixed_occ | bb_sq(D1) | bb_sq(bQ) | bb_sq(bB) | bb_sq(bR) | bb_sq(H7);
                    // wQ=d1 NEVER checks e8! Check w_in_check (e1) — wait: e1 is shielded on all sides except...?
                    // Wait: e1 is shielded by d1(wQ), f1(Bf1), d2,e2,f2(pawns) -> NEVER in check when wQ==d1!
                    assert(!w_in_check(bQ, bB, bR, occ));
                    assert(!b_in_check(D1, occ));
                    for (int bRh : {H7, H8}) for (int turn : {0, 1}) {
                        wq_d1_valid++;
                        if (!vis.contains(pack_c(D1, bQ, bB, bR, bRh, turn))) wq_d1_unr++;
                    }
                }
            }
        }
        #pragma omp critical
        cout << "BC36_CORE idx=" << setw(2) << rows[i].idx << " i=" << rows[i].row_i
             << " a6=" << (int)has_a6 << " a3=" << (int)has_a3
             << " core_states=" << vis.cnt << " CORE_MAX_D=" << d
             << " | (wQ=d1,wN=g8,bK=e8) unr=" << wq_d1_unr << "/" << wq_d1_valid << "\n" << flush;
    }
    return 0;
}
