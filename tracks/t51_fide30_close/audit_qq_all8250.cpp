// Exhaustive 100% FIDE clock audit across ALL 8,250 (d, r) pairs of Checkmate-30-Proof/qq/full.cpp
// Reconciles EVERY SINGLE ROW (d, r, seeds, visited, total, miss) verbatim against upstream qq/full.log!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using U = uint64_t;
inline U bit(int x) { return 1ULL << x; }
inline int pop(U& x) { int i = __builtin_ctzll(x); x &= x - 1; return i; }
constexpr int K = 703, S = K * K;
int ids[38][38], a_idx[K], b_idx[K];
U jump_tbl[64], pairmask[K];
int home_sq[] = {56, 63, 0, 7}, mult_v[] = {1, 5, 25, 125};

struct RefRow {
    int d, r;
    long long seeds, visited, total, miss;
};

int main(int argc, char** argv) {
    assert(argc == 2); // path to qq/full.log
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_tbl[i] |= bit(j);
    int z0 = 0;
    for (int i = 0; i < 38; i++)
        for (int j = i + 1; j < 38; j++) {
            ids[i][j] = ids[j][i] = z0;
            a_idx[z0] = i; b_idx[z0] = j;
            pairmask[z0++] = bit(i) | bit(j);
        }
    assert(z0 == K);

    vector<RefRow> refs;
    {
        ifstream in(argv[1]);
        assert(in.good());
        RefRow rr;
        while (in >> rr.d >> rr.r >> rr.seeds >> rr.visited >> rr.total >> rr.miss) refs.push_back(rr);
    }
    assert(refs.size() == 8250);

    long long g_total = 0, g_miss = 0, g_zero = 0;
    long long g_hist[64] = {};
    int g_max_target = 0, g_max_graph = 0;
    int worst_d = -1, worst_r = -1;

    // Per-d summary
    long long d_tot[64] = {}, d_miss[64] = {}, d_zero[64] = {};
    int d_maxt[64] = {}, d_maxg[64] = {};

    #pragma omp parallel num_threads(5)
    {
        vector<uint8_t> dist(8 * S, 255);
        vector<int> q;
        q.reserve(3200000);

        long long l_total = 0, l_miss = 0, l_zero = 0;
        long long l_hist[64] = {};
        int l_max_t = 0, l_max_g = 0, l_wd = -1, l_wr = -1;
        long long ld_tot[64] = {}, ld_miss[64] = {}, ld_zero[64] = {};
        int ld_maxt[64] = {}, ld_maxg[64] = {};

        #pragma omp for schedule(dynamic, 16)
        for (size_t ri = 0; ri < refs.size(); ri++) {
            const RefRow &ref = refs[ri];
            int d = ref.d, r = ref.r;
            int source = (d < 32 ? 8 : 48) + d % 8;
            int pusher = (d < 32) ? 1 : 0;
            assert(pusher == 0);

            U fixed = 0xffff00000000ffffULL;
            for (int i : {3, 4, 59, 60, 1, 6, 57, 62, source}) fixed &= ~bit(i);
            fixed |= bit(d);
            for (int i = 0; i < 4; i++) {
                int h = home_sq[i], v = r / mult_v[i] % 5;
                if (v >= 2 && (h ^ 8) != source) { fixed ^= bit(h ^ 8); fixed |= bit(h ^ 16); }
                if (v == 1 || v == 3) fixed ^= bit(h) | bit(h ^ 1);
                if (v == 4) fixed ^= bit(h) | bit(h ^ 8);
            }
            U available = ~fixed;
            assert(__builtin_popcountll(available) == 40);
            int squares[38];
            auto idx = [&](int y) { return (int)(find(squares, squares + 38, y) - squares); };
            available &= ~(bit(4) | bit(60));
            int z = 0;
            while (available) squares[z++] = pop(available);
            assert(z == 38);
            int dl = idx(3), du = idx(59);

            U ok[2][4] = {};
            U moves[2][4][38] = {};
            for (int t = 0; t < 2; t++) for (int k = 0; k < 4; k++) {
                int own = t ? (k & 1) : (k >> 1), opp = t ? (k >> 1) : (k & 1);
                int rem = t ? dl : du, opprem = t ? du : dl;
                int king = (t ? 4 : 60) - own, enemy = (t ? 60 : 4) - opp;
                for (int i = 0; i < 38; i++) {
                    int x = squares[i];
                    if (x == (t ? 3 : 59) && own) x = king + 1;
                    if (x == (t ? 59 : 3) && opp) x = enemy + 1;
                    for (int j = 0; j < 38; j++) {
                        int y = squares[j];
                        if (j == rem && own) y = king + 1;
                        if (j == opprem && opp) y = enemy + 1;
                        if (!(jump_tbl[enemy] & bit(y))) ok[t][k] |= bit(j);
                        if (jump_tbl[x] & bit(y)) moves[t][k][i] |= bit(j);
                    }
                }
            }

            fill(dist.begin(), dist.end(), 255);
            q.clear();
            auto add = [&](int t, int k, int u, int v, uint8_t nd) {
                int x = (t * 4 + k) * S + u * K + v;
                if (dist[x] == 255) { dist[x] = nd; q.push_back(x); }
            };

            U ban = 0;
            {
                int mask = idx(source);
                if (mask < 38 && source % 8 != 0 && source % 8 != 7) ban |= bit(mask);
                if (abs(d - source) == 16) {
                    mask = idx((d + source) / 2);
                    if (mask < 38) ban |= bit(mask);
                }
            }
            U waits = 0;
            for (int i : {2, 3}) {
                int h = home_sq[i], v = r / mult_v[i] % 5;
                int y = (v == 0 || v == 2 ? (h ^ 1) : h);
                int iy = idx(y);
                assert(iy < 38);
                waits |= bit(iy);
            }

            for (int who : {0, 1}) {
                int dest = who ? du : dl;
                for (int n = 0; n < K; n++) if (pairmask[n] & bit(dest))
                for (int w = 0; w < K; w++) {
                    U occ = pairmask[n] | pairmask[w];
                    if ((pairmask[n] & pairmask[w]) || (occ & ban)) continue;
                    int u = who ? w : n, v = who ? n : w;
                    for (int flag : {0, 1}) {
                        int k = flag << (who ? 0 : 1);
                        if ((pairmask[u] & ~ok[0][k]) || (pairmask[v] & ~ok[1][k])) continue;
                        U origins = moves[who][k][dest] & ok[who][k] & ~occ & ~ban;
                        if (who) { if (origins) add(0, k, u, v, 0); continue; }
                        if (origins && (waits & ~occ)) add(1, k, u, v, 0);
                    }
                }
            }
            long long seeds = (long long)q.size();
            assert(seeds == ref.seeds);

            int max_g = 0;
            for (size_t ix = 0; ix < q.size(); ix++) {
                int p = q[ix];
                int k = p / S % 4, v = p % K, t = p / S / 4, u = p / K % K;
                uint8_t d0 = dist[p];
                if ((int)d0 > max_g) max_g = d0;
                int y = t ? v : u;
                U occ = pairmask[u] | pairmask[v];
                for (int x : {a_idx[y], b_idx[y]}) {
                    U dst = moves[t][k][x] & ok[t][k] & ~occ;
                    int other = x ^ a_idx[y] ^ b_idx[y];
                    while (dst) {
                        int j = ids[other][pop(dst)];
                        if (t) add(0, k, u, j, d0 + 1);
                        else add(1, k, j, v, d0 + 1);
                    }
                }
                if (!(occ & bit(t ? dl : du))) {
                    int kk = k ^ (t ? 1 : 2);
                    if (t ? !(pairmask[u] & ~ok[0][kk]) : !(pairmask[v] & ~ok[1][kk]))
                        add(!t, kk, u, v, d0 + 1);
                }
            }
            assert((long long)q.size() == ref.visited);

            long long tot = 0, miss = 0, zero = 0;
            int max_t = 0;
            for (int k = 0; k < 4; k++)
            for (int u = 0; u < K; u++) if (!(pairmask[u] & (ban | ~ok[0][k])))
            for (int v = 0; v < K; v++) {
                if ((pairmask[u] & pairmask[v]) || (pairmask[v] & (ban | ~ok[1][k]))) continue;
                tot++;
                int p = ((!pusher) * 4 + k) * S + u * K + v;
                uint8_t dd = dist[p];
                if (dd == 255) miss++;
                else {
                    if (dd == 0) zero++;
                    if ((int)dd > max_t) max_t = dd;
                    if (dd < 64) l_hist[dd]++;
                }
            }
            assert(tot == ref.total);
            assert(miss == ref.miss);

            l_total += tot; l_miss += miss; l_zero += zero;
            if (max_t > l_max_t) { l_max_t = max_t; l_wd = d; l_wr = r; }
            if (max_g > l_max_g) l_max_g = max_g;
            ld_tot[d] += tot; ld_miss[d] += miss; ld_zero[d] += zero;
            if (max_t > ld_maxt[d]) ld_maxt[d] = max_t;
            if (max_g > ld_maxg[d]) ld_maxg[d] = max_g;
        }

        #pragma omp critical
        {
            g_total += l_total; g_miss += l_miss; g_zero += l_zero;
            for (int i = 0; i < 64; i++) g_hist[i] += l_hist[i];
            if (l_max_t > g_max_target) { g_max_target = l_max_t; worst_d = l_wd; worst_r = l_wr; }
            if (l_max_g > g_max_graph) g_max_graph = l_max_g;
            for (int d = 0; d < 64; d++) {
                d_tot[d] += ld_tot[d]; d_miss[d] += ld_miss[d]; d_zero[d] += ld_zero[d];
                d_maxt[d] = max(d_maxt[d], ld_maxt[d]);
                d_maxg[d] = max(d_maxg[d], ld_maxg[d]);
            }
        }
    }

    assert(g_total == 10078195000LL);
    assert(g_miss == 742678LL);

    cout << "QQ_ALL8250_EXACT PASS (8250/8250 rows verbatim match upstream qq/full.log!)\n";
    cout << "GLOBAL: total=" << g_total << " miss=" << g_miss << " zero=" << g_zero
         << " MAX_TARGET_CLK=" << g_max_target << " (at d=" << worst_d << " r=" << worst_r
         << ") MAX_GRAPH_CLK=" << g_max_graph << "\n";
    cout << "HIST:";
    for (int i = 0; i < 64; i++) if (g_hist[i]) cout << " " << i << ":" << g_hist[i];
    cout << "\nPER_D:\n";
    for (int d = 32; d < 48; d++) if (d_tot[d]) {
        cout << "  d=" << d << " tot=" << d_tot[d] << " miss=" << d_miss[d]
             << " zero=" << d_zero[d] << " max_t=" << d_maxt[d] << " max_g=" << d_maxg[d] << "\n";
    }
    return 0;
}
