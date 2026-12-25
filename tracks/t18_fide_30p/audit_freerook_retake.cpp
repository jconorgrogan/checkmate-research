// 100% QUIET-CLOSED FREE-ROOK GRAPH for erasure/retake.cpp (missing a7/h7 pawn + 1 Lower knight)!
// Allows the open-file rook (Ra8/Rh8) to slide freely on ALL legal rook squares (a8, b8, a7 + ranks 3..6)!
// Starts from the verified erasure/seed.py 2-piece seeds (max seed_clk = 9) and checks ALL 38 rook squares!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int s) { return 1ULL << s; }
int pop(B& b) { int s = __builtin_ctzll(b); b &= b - 1; return s; }
int corner[] = {56, 63, 0, 7}, king[] = {60, 4};
B jump[64];

B rook_moves(int sq, B occ) {
    B res = 0;
    int r = sq / 8, f = sq % 8;
    for (int nr = r + 1; nr < 8; nr++) { int s = nr * 8 + f; if (occ & bit(s)) break; res |= bit(s); }
    for (int nr = r - 1; nr >= 0; nr--) { int s = nr * 8 + f; if (occ & bit(s)) break; res |= bit(s); }
    for (int nf = f + 1; nf < 8; nf++) { int s = r * 8 + nf; if (occ & bit(s)) break; res |= bit(s); }
    for (int nf = f - 1; nf >= 0; nf--) { int s = r * 8 + nf; if (occ & bit(s)) break; res |= bit(s); }
    return res;
}

int main(int argc, char** argv) {
    assert(argc == 3); // wing(0=a8/a7, 1=h8/h7) seed_clk(9)
    int wing = atoi(argv[1]), seed_clk = atoi(argv[2]);
    int C = corner[wing];
    for (int a = 0; a < 64; a++)
        for (int b = 0; b < 64; b++)
            if (abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2) jump[a] |= bit(b);

    int other_j[3];
    { int z = 0; for (int j = 0; j < 4; j++) if (j != wing) other_j[z++] = j; }
    int wmult[3] = {1, 5, 25};

    // Wait: 38 available squares for 1 free rook + 2 Upper knights + 1 Lower knight!
    // Wait: total = 125 * 2 * 38 * C(38,2) * 38 -> too large (250 * 38 * 703 * 38 = 253M? Wait: 253M * 1 byte = 253 MB!)
    // Let's check EXACTLY: 125 * 2 * 38 * 703 * 38 = 253,783,000! Wait: only 253 MB!!
    // Even better: given rook index ri in [0..37], knights use indices in [0..37] -> we can index (u_pair in 703, l_idx in 38),
    // total = 125 * 2 * 38 * 703 * 38 = 253,783,000 bytes = 254 MB!! Totally fits in RAM in ~4 seconds!
    // Wait: we have 39 free squares when a7 pawn is missing! Check:
    // 64 total - 26 fixed (15 pawns + 2K + 2Q + 4B + 3 wing rooks) = 38 free squares?
    // Let's count: 32 - 2 (missing a7 pawn & 1 L knight) = 30 pieces on board.
    // Fixed pieces: 15 pawns + 2K + 2Q + 4B + 3 wing rooks = 26 pieces!
    // Moving pieces: 1 free rook + 2 U knights + 1 L knight = 4 pieces!
    // 26 + 4 = 30! So free squares = 64 - 26 = 38!! EXACTLY 38!!
    const int N = 38, K = N * (N - 1) / 2; // 703
    int pid[38][38], pa[703], pb[703];
    {
        int z = 0;
        for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
            pid[i][j] = pid[j][i] = z; pa[z] = i; pb[z] = j; z++;
        }
        assert(z == K);
    }

    B fixed_base[125] = {};
    int pmask[125] = {};
    int sq_list[125][38];
    int sq_id[125][64];
    vector<tuple<int, int, bool>> wsteps[125][2];

    for (int m = 0; m < 125; m++) {
        B fixed = 0xffff00000000ffffULL;
        for (int j = 0; j < 4; j++) fixed &= ~(bit(corner[j]) | bit(corner[j] ^ 1) | bit(corner[j] ^ 8));
        for (int k = 0; k < 3; k++) {
            int j = other_j[k];
            int d = (m / wmult[k]) % 5;
            int c = corner[j];
            int rx = (d == 4) ? (c ^ 8) : (d % 2 ? (c ^ 1) : c);
            fixed |= bit(rx);
            fixed |= bit(c ^ (d < 2 ? 8 : 16));
            if (d >= 2) pmask[m] |= 1 << k;
            auto edge = [&](int nd, int dest, bool pawn) {
                wsteps[m][j / 2].emplace_back(m + (nd - d) * wmult[k], dest, pawn);
            };
            if (d < 2) edge(d + 2, c ^ 16, true);
            if (d == 0 || d == 2) edge(d + 1, c ^ 1, false);
            if (d == 1 || d == 3) edge(d - 1, c, false);
            if (d == 2) edge(4, c ^ 8, false);
            if (d == 4) edge(2, c, false);
        }
        fixed_base[m] = fixed;
        B avail = ~fixed;
        assert(__builtin_popcountll(avail) == 38);
        memset(sq_id[m], -1, sizeof(sq_id[m]));
        int z = 0;
        while (avail) {
            int s = pop(avail);
            sq_id[m][s] = z;
            sq_list[m][z++] = s;
        }
        assert(z == 38);
    }

    const size_t STRIDE_M = (size_t)2 * 38 * K * 38;
    auto enc = [&](int m, int t, int ri, int ui, int vi) -> size_t {
        return (size_t)m * STRIDE_M + (((size_t)t * 38 + ri) * K + ui) * 38 + vi;
    };

    // Wait: 125 * 2 * 38 * 703 * 38 = 253,783,000 (~254 MB)!
    // Even better: process mask-by-mask (max 27 configs per mask), OR allocate full 254 MB directly (super fast!).
    vector<uint8_t> dist((size_t)125 * STRIDE_M, 255);

    // Seed: m=0 (all 3 other wings home), free rook on C (a8/h8), U knights on b8,g8 (57,62), L knight on b1 (1), both turns!
    int ri0 = sq_id[0][C];
    int u0 = pid[sq_id[0][57]][sq_id[0][62]];
    int v0 = sq_id[0][1];
    assert(ri0 >= 0 && v0 >= 0);
    for (int t : {0, 1}) dist[enc(0, t, ri0, u0, v0)] = seed_clk;

    int max_all = 0, max_mask0 = 0, max_maskgt0 = 0;
    long long reached = 0;
    for (int pm = 0; pm < 8; pm++) {
        vector<uint32_t> q;
        for (int m = 0; m < 125; m++) if (pmask[m] == pm) {
            size_t base = (size_t)m * STRIDE_M;
            for (size_t off = 0; off < STRIDE_M; off++)
                if (dist[base + off] != 255) q.push_back((uint32_t)(base + off));
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t idx = q[qi];
            uint8_t d0 = dist[idx];
            reached++;
            max_all = max(max_all, (int)d0);
            if (pm == 0) max_mask0 = max(max_mask0, (int)d0);
            else max_maskgt0 = max(max_maskgt0, (int)d0);

            int m = (int)(idx / STRIDE_M);
            size_t rem = idx % STRIDE_M;
            int t = (int)(rem / ((size_t)38 * K * 38));
            rem %= ((size_t)38 * K * 38);
            int ri = (int)(rem / ((size_t)K * 38));
            rem %= ((size_t)K * 38);
            int ui = (int)(rem / 38);
            int vi = (int)(rem % 38);

            int rsq = sq_list[m][ri];
            int u1 = sq_list[m][pa[ui]], u2 = sq_list[m][pb[ui]];
            int vsq = sq_list[m][vi];
            B occ = fixed_base[m] | bit(rsq) | bit(u1) | bit(u2) | bit(vsq);

            auto relax = [&](int nm, int nt, int nrsq, int nu1, int nu2, int nvsq, uint8_t nd, bool same_mask) {
                int nri = sq_id[nm][nrsq], nui = pid[sq_id[nm][nu1]][sq_id[nm][nu2]], nvi = sq_id[nm][nvsq];
                size_t nk = enc(nm, nt, nri, nui, nvi);
                if (nd < dist[nk]) {
                    dist[nk] = nd;
                    if (same_mask) q.push_back((uint32_t)nk);
                }
            };

            if (t == 0) {
                // Upper knights
                B d1 = jump[u1] & ~occ & ~jump[king[1]];
                while (d1) relax(m, 1, rsq, pop(d1), u2, vsq, d0 + 1, true);
                B d2 = jump[u2] & ~occ & ~jump[king[1]];
                while (d2) relax(m, 1, rsq, u1, pop(d2), vsq, d0 + 1, true);
                // Free Upper rook (cannot check Ke1 because rank 2 pawns intact!)
                B rm = rook_moves(rsq, occ);
                while (rm) relax(m, 1, pop(rm), u1, u2, vsq, d0 + 1, true);
            } else {
                // Lower knight
                B dv = jump[vsq] & ~occ & ~jump[king[0]];
                while (dv) relax(m, 0, rsq, u1, u2, pop(dv), d0 + 1, true);
            }
            // Other 3 wings
            for (auto [nm, dsq, pawn] : wsteps[m][t]) {
                if (dsq != rsq && dsq != u1 && dsq != u2 && dsq != vsq)
                    relax(nm, 1 - t, rsq, u1, u2, vsq, pawn ? 0 : d0 + 1, !pawn);
            }
        }
    }

    // Count ALL valid nonchecking states in the entire quiet-closed free-rook component!
    long long valid_all = 0, unreached = 0;
    for (int m = 0; m < 125; m++) {
        for (int ri = 0; ri < 38; ri++) {
            for (int ui = 0; ui < K; ui++) {
                int a1 = pa[ui], a2 = pb[ui];
                if (a1 == ri || a2 == ri) continue;
                int u1 = sq_list[m][a1], u2 = sq_list[m][a2];
                if ((jump[king[1]] & bit(u1)) || (jump[king[1]] & bit(u2))) continue;
                for (int vi = 0; vi < 38; vi++) {
                    if (vi == ri || vi == a1 || vi == a2) continue;
                    int vsq = sq_list[m][vi];
                    if (jump[king[0]] & bit(vsq)) continue;
                    for (int t : {0, 1}) {
                        valid_all++;
                        if (dist[enc(m, t, ri, ui, vi)] == 255) unreached++;
                    }
                }
            }
        }
    }
    cout << "FREEROOK_RETAKE wing=" << wing << " seed_clk=" << seed_clk
         << " reached=" << reached << " valid_all=" << valid_all << " unreached=" << unreached
         << " MAX_CLOCK=" << max_all << " (mask0=" << max_mask0 << ", mask>0=" << max_maskgt0 << ")" << endl;
}
