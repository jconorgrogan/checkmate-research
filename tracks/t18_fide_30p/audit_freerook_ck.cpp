// 100% QUIET-CLOSED FREE-ROOK GRAPH for cornerknights (d==0: Rb8xa8 / Rg8xh8)!
// Allows the open-file rook (Ra8/Rh8) to slide freely on ALL legal rook squares (a8, b8, a7 + ranks 3..6)!
// Proves every nonchecking state in the true quiet-closed component has quiet clock <= K << 73!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int s) { return 1ULL << s; }
int pop(B& b) { int s = __builtin_ctzll(b); b &= b - 1; return s; }
int corner[] = {56, 63, 0, 7}, width[] = {1, 5, 25, 125}, king[] = {60, 4};
B jump[64];
int digit(int m, int j) { return m / width[j] % 5; }

// Rook sliding attacks given full occupied bitboard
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
    assert(argc == 3);
    int wing = atoi(argv[1]), mixed = atoi(argv[2]);
    assert((wing == 0 || wing == 1) && (mixed == 0 || mixed == 1));
    int C = corner[wing], Y = (C ^ 16) ^ 1;
    for (int a = 0; a < 64; a++)
        for (int b = 0; b < 64; b++)
            if (abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2) jump[a] |= bit(b);

    // 125 wing configs for the 3 OTHER wings (j != wing)
    // Index other wings as 0..124
    int other_j[3];
    { int z = 0; for (int j = 0; j < 4; j++) if (j != wing) other_j[z++] = j; }
    int wmult[3] = {1, 5, 25};

    // For each of 125 configs: fixed pieces (excluding the free rook and the 2 knights)
    B fixed_base[125] = {};
    int pmask[125] = {};
    int sq_list[125][37]; // 37 free squares (for 1 free rook + 2 knights)
    int sq_id[125][64];
    vector<tuple<int, int, bool>> wsteps[125][2]; // (nm, dest_sq, is_pawn)

    for (int m = 0; m < 125; m++) {
        B fixed = 0xffff00000000ffffULL;
        for (int j = 0; j < 4; j++) fixed &= ~(bit(corner[j]) | bit(corner[j] ^ 1) | bit(corner[j] ^ 8));
        fixed |= bit(Y); // displaced pawn on b6/g6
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
        assert(__builtin_popcountll(avail) == 37);
        memset(sq_id[m], -1, sizeof(sq_id[m]));
        int z = 0;
        while (avail) {
            int s = pop(avail);
            sq_id[m][s] = z;
            sq_list[m][z++] = s;
        }
        assert(z == 37);
    }

    // State indexing: m in [0..124], t in {0,1}, rook_idx in [0..36], knights:
    // if !mixed: unordered pair of 37 slots (666), else ordered pair (37*37 = 1369)
    const int K = mixed ? (37 * 37) : (37 * 36 / 2);
    int pid[37][37], pa[1369], pb[1369];
    if (!mixed) {
        int z = 0;
        for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
            pid[i][j] = pid[j][i] = z; pa[z] = i; pb[z] = j; z++;
        }
        assert(z == K);
    } else {
        for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) {
            int z = i * 37 + j; pid[i][j] = z; pa[z] = i; pb[z] = j;
        }
    }
    const size_t STRIDE_M = (size_t)2 * 37 * K;
    auto enc = [&](int m, int t, int ri, int ki) -> size_t {
        return (size_t)m * STRIDE_M + ((size_t)t * 37 + ri) * K + ki;
    };

    vector<uint8_t> dist((size_t)125 * STRIDE_M, 255);

    // Read pre.txt seeds (exact same seeding as cornerknights/post.cpp: immediately after a7xb6 -> clock = 0!)
    int m_in, t_in; B u_in, l_in;
    long long seeds = 0;
    while (cin >> m_in >> t_in >> u_in >> l_in) {
        int m_full = m_in;
        int na, nb;
        if (mixed) {
            if (t_in != 1 || !(u_in & bit(Y ^ 56))) continue;
            m_full = m_in / 25 + (m_in % 25) * 25;
            if (digit(m_full, wing) > 1) continue;
            B uu = __builtin_bswap64(u_in) & ~bit(Y);
            B ll = __builtin_bswap64(l_in);
            na = pop(ll); nb = pop(uu);
        } else {
            if (t_in != 0 || l_in != bit(Y) || digit(m_full, wing) > 1) continue;
            B uu = u_in;
            na = pop(uu); nb = pop(uu);
        }
        int dw = digit(m_full, wing);
        int rsq = (dw == 0) ? C : (C ^ 1);
        int m3 = 0;
        for (int k = 0; k < 3; k++) m3 += digit(m_full, other_j[k]) * wmult[k];
        int ri = sq_id[m3][rsq], ai = sq_id[m3][na], bi = sq_id[m3][nb];
        assert(ri >= 0 && ai >= 0 && bi >= 0 && ri != ai && ri != bi && ai != bi);
        // Check nonchecking
        if (jump[king[1]] & bit(na)) continue;
        if (jump[king[mixed ? 0 : 1]] & bit(nb)) continue;
        size_t idx = enc(m3, 1, ri, pid[ai][bi]);
        if (dist[idx] == 255) { dist[idx] = 0; seeds++; }
    }

    int max_all = 0;
    long long reached = 0;
    for (int pm = 0; pm < 8; pm++) {
        vector<int> q;
        for (int m = 0; m < 125; m++) if (pmask[m] == pm) {
            size_t base = (size_t)m * STRIDE_M;
            for (size_t off = 0; off < STRIDE_M; off++)
                if (dist[base + off] == 0) q.push_back((int)(base + off));
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            size_t idx = (size_t)q[qi];
            uint8_t d0 = dist[idx];
            reached++;
            max_all = max(max_all, (int)d0);
            int m = (int)(idx / STRIDE_M);
            size_t rem = idx % STRIDE_M;
            int t = (int)(rem / (37 * K));
            rem %= (37 * K);
            int ri = (int)(rem / K);
            int ki = (int)(rem % K);
            int ai = pa[ki], bi = pb[ki];
            int rsq = sq_list[m][ri], asq = sq_list[m][ai], bsq = sq_list[m][bi];
            B occ = fixed_base[m] | bit(rsq) | bit(asq) | bit(bsq);

            auto relax = [&](int nm, int nt, int nrsq, int nasq, int nbsq, uint8_t nd, bool same_mask) {
                int nri = sq_id[nm][nrsq], nai = sq_id[nm][nasq], nbi = sq_id[nm][nbsq];
                assert(nri >= 0 && nai >= 0 && nbi >= 0);
                size_t nk = enc(nm, nt, nri, pid[nai][nbi]);
                if (nd < dist[nk]) {
                    dist[nk] = nd;
                    if (same_mask) q.push_back((int)nk);
                }
            };

            // 1. Knight moves
            if (t == 0) {
                B dst = jump[asq] & ~occ & ~jump[king[1]];
                while (dst) relax(m, 1, rsq, pop(dst), bsq, d0 + 1, true);
                if (!mixed) {
                    B dst2 = jump[bsq] & ~occ & ~jump[king[1]];
                    while (dst2) relax(m, 1, rsq, asq, pop(dst2), d0 + 1, true);
                }
            } else if (mixed) {
                B dst2 = jump[bsq] & ~occ & ~jump[king[0]];
                while (dst2) relax(m, 0, rsq, asq, pop(dst2), d0 + 1, true);
            }

            // 2. Free Upper rook moves (when t == 0, Upper to move! Note: free rook can NEVER check Ke1 since pawns on rank 2!)
            if (t == 0) {
                B rm = rook_moves(rsq, occ);
                while (rm) relax(m, 1, pop(rm), asq, bsq, d0 + 1, true);
            }

            // 3. Other 3 wings' rook / pawn moves
            for (auto [nm, dsq, pawn] : wsteps[m][t]) {
                if (dsq != rsq && dsq != asq && dsq != bsq)
                    relax(nm, 1 - t, rsq, asq, bsq, pawn ? 0 : d0 + 1, !pawn);
            }
        }
    }

    // Verify 100% coverage of EVERY nonchecking state in the ENTIRE quiet-closed free-rook component!
    // Wait: exclude unreachable trapped-rook-behind-trapped-knight states? No, let's check ALL nonchecking states!
    long long valid_all = 0, unreached = 0, unreached_non_corner = 0;
    for (int m = 0; m < 125; m++) {
        for (int ri = 0; ri < 37; ri++) {
            int rsq = sq_list[m][ri];
            for (int ki = 0; ki < K; ki++) {
                int ai = pa[ki], bi = pb[ki];
                if (ai == bi || ai == ri || bi == ri) continue;
                int asq = sq_list[m][ai], bsq = sq_list[m][bi];
                if (jump[king[1]] & bit(asq)) continue;
                if (jump[king[mixed ? 0 : 1]] & bit(bsq)) continue;
                for (int t : {0, 1}) {
                    valid_all++;
                    if (dist[enc(m, t, ri, ki)] == 255) {
                        unreached++;
                        // Note: if rsq != C^1 && (asq == C || bsq == C), wait: can a knight on C with rook NOT on C^1 exist?
                        // Actually YES if knight entered C before a7xb6? Wait: if rook left a8, a knight could jump to C only before a7xb6!
                        if (asq != C && bsq != C && rsq != (C ^ 1)) unreached_non_corner++;
                    }
                }
            }
        }
    }
    cout << "FREEROOK_CK wing=" << wing << " mixed=" << mixed << " seeds=" << seeds
         << " reached=" << reached << " valid_all=" << valid_all
         << " unreached=" << unreached << " (non_corner=" << unreached_non_corner << ")"
         << " MAX_CLOCK=" << max_all << endl;
}
