#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

int bfs_dist(uint64_t allowed, int src, int dst, bool kn) {
    if (!(allowed & bb_sq(src)) || !(allowed & bb_sq(dst))) return -1;
    int d[64]; fill(d, d+64, -1); queue<int> q; d[src]=0; q.push(src);
    while (!q.empty()) {
        int u = q.front(); q.pop(); if (u == dst) return d[u];
        uint64_t nb = (kn ? knight_attacks(u) : king_attacks(u)) & allowed;
        while (nb) { int v = std::countr_zero(nb); nb &= nb-1; if (d[v]==-1) { d[v]=d[u]+1; q.push(v); } }
    }
    return -1;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows; Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);

    for (int id : {4, 6, 14, 16}) {
        Position p = Position::from_fen(rows[id].bfen + " b K - 0 1");
        uint64_t wP = p.pieces(WHITE, PAWN), bP = p.pieces(BLACK, PAWN);
        bool a6 = (bP & bb_sq(A6)) != 0, a3 = (wP & bb_sq(A3)) != 0;
        uint64_t fixed_occ = wP | bP | bb_sq(E1) | bb_sq(C1) | bb_sq(F1) | p.pieces(WHITE, ROOK) | bb_sq(A1) | bb_sq(F8);
        uint64_t sealed = bb_sq(G1) | (a3 ? bb_sq(B1) : 0ULL);
        uint64_t v_all = ~(fixed_occ | sealed);
        uint64_t wp_atk = 0; for (int s = 0; s < 64; s++) if (wP & bb_sq(s)) wp_atk |= pawn_attacks(WHITE, s);
        uint64_t v_k = v_all & ~(wp_atk | king_attacks(E1) | bb_sq(D1) | bb_sq(C2));
        uint64_t qc2_c4 = queen_attacks(C2, fixed_occ | sealed | bb_sq(C4)) & v_k;
        uint64_t v_k_safe = v_k & ~(qc2_c4 | bb_sq(F6) | bb_sq(H8) | bb_sq(G8));
        uint64_t f6_bad = (knight_attacks(F6) | bb_sq(F6)) & v_k;
        uint64_t pocket_bB = a6 ? (bb_sq(C8) | bb_sq(B7) | bb_sq(A8)) : 0ULL;

        cout << "Geom idx=" << id << " (a6=" << a6 << " a3=" << a3 << ") SUPER-SANCTUARY k* candidates (unr_kn==0, Qc2-safe, f6-safe):\n";
        for (int k = 0; k < 64; k++) {
            if (!((v_k_safe & ~f6_bad) & bb_sq(k))) continue;
            uint64_t kn_ok = v_all & ~(knight_attacks(k) | bb_sq(k) | bb_sq(D1) | bb_sq(C2) | bb_sq(G8));
            uint64_t kn_ok_nobb = kn_ok & ~pocket_bB;
            int unr = 0, md = 0;
            for (int n = 0; n < 64; n++) if (kn_ok_nobb & bb_sq(n)) {
                int d = bfs_dist(kn_ok_nobb, n, F6, true);
                if (d < 0) unr++; else md = max(md, d);
            }
            for (int n = 0; n < 64; n++) if ((kn_ok & pocket_bB) & bb_sq(n)) {
                int d = bfs_dist(kn_ok, n, F6, true);
                if (d < 0) unr++; else md = max(md, d);
            }
            if (unr == 0) {
                int dk_e8 = bfs_dist(v_k_safe, k, E8, false);
                cout << "  k*=" << square_name(k) << " | wN->f6 max_dN=" << md << " (unr=0!) | dist(k*->e8)=" << dk_e8 << "\n";
            }
        }
    }
}
