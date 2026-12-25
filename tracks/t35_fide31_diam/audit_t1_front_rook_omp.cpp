#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// Fast 14-thread OpenMP Tier-1 Quiet-Closure Verifier for:
//  (1) Checkmate-32-Proof/rook.cpp (ALL 12 tag x lost scans, exact max_d + 0 leaks!)
//  (2) Checkmate-31-Proof/front.cpp (ALL 36 tag x loss scans, exact max_m0, max_nz, 0 leaks,
//      AND exact audit of EVERY unreached state for loss in {0,7,16,23,21}!)

B jump[64];

void run_rook_all12() {
    cout << "=== 1. Checkmate-32-Proof / rook.cpp (ALL 12 SCANS) ===\n";
    constexpr int K = 666;
    static B pairs[K];
    static int a[K], b[K], id[37][37];
    int corner[] = {56, 63, 0, 7};
    int z = 0;
    for (int i = 0; i < 37; i++)
        for (int j = i + 1; j < 37; j++) {
            pairs[z] = bit(i) | bit(j); id[i][j] = id[j][i] = z; a[z] = i; b[z++] = j;
        }
    auto key = [&](int m, int t, int u, int v) { return ((m * 2 + t) * K + u) * K + v; };
    int global_max_d = 0;
    for (int x = 0; x < 3; x++)
        for (int y = 0; y < 3; y++)
            for (int lost : {2, 3}) {
                int frozen = (x ? 1 << (x - 1) : 0) | (y ? 1 << (y + 1) : 0);
                if ((frozen >> lost) & 1) continue;
                frozen |= 1 << lost;
                B adj[16][37] = {}, ok[16][2] = {};
                for (int m = 0; m < 16; m++) if (!(m & frozen)) {
                    int s[37]; for (int k = 0; k < 32; k++) s[k] = 16 + k;
                    for (int j = 0; j < 4; j++) s[32 + j] = corner[j] ^ 1 ^ ((m >> j) & 1);
                    s[36] = corner[lost];
                    for (int k = 0; k < 37; k++) {
                        for (int t : {0, 1}) if (!(jump[s[k]] & bit(t ? 60 : 4))) ok[m][t] |= bit(k);
                        for (int j = 0; j < 37; j++) if (jump[s[k]] & bit(s[j])) adj[m][k] |= bit(j);
                    }
                }
                vector<uint8_t> dist(16 * 2 * K * K, 255);
                vector<int> q; q.reserve(8000000);
                auto add = [&](int m, int t, int u, int v, int d) {
                    int k = key(m, t, u, v);
                    if (dist[k] == 255) { dist[k] = (uint8_t)d; q.push_back(k); }
                };
                for (int t : {0, 1}) add(0, t, id[32][33], id[34][35], 0);
                int max_d = 0;
                for (size_t k = 0; k < q.size(); k++) {
                    int w = q[k], d = dist[w], m = w / (K * K * 2), t = w / (K * K) % 2, u = w / K % K, v = w % K, n = t ? v : u;
                    max_d = max(max_d, d);
                    B occ = pairs[u] | pairs[v];
                    for (int s : {a[n], b[n]}) {
                        B mvs = adj[m][s] & ok[m][t] & ~occ;
                        while (mvs) { int nn = id[pop(mvs)][a[n] ^ b[n] ^ s]; add(m, 1 - t, t ? u : nn, t ? nn : v, d + 1); }
                    }
                    for (int i = 2 * t; i < 2 * t + 2; i++)
                        if (!(frozen & bit(i)) && !(occ & bit(32 + i))) add(m ^ (1 << i), 1 - t, u, v, d + 1);
                }
                long long leaks = 0;
                for (int w : q) {
                    int m = w / (K * K * 2), t = w / (K * K) % 2, u = w / K % K, v = w % K, n = t ? v : u;
                    B occ = pairs[u] | pairs[v];
                    for (int s : {a[n], b[n]}) {
                        B mvs = adj[m][s] & ok[m][t] & ~occ;
                        while (mvs) { int nn = id[pop(mvs)][a[n] ^ b[n] ^ s]; if (dist[key(m, 1 - t, t ? u : nn, t ? nn : v)] == 255) leaks++; }
                    }
                    for (int i = 2 * t; i < 2 * t + 2; i++)
                        if (!(frozen & bit(i)) && !(occ & bit(32 + i))) if (dist[key(m ^ (1 << i), 1 - t, u, v)] == 255) leaks++;
                }
                assert(leaks == 0);
                global_max_d = max(global_max_d, max_d);
                cout << "  rook " << x << y << " lost=" << lost << " reached=" << q.size()
                     << " max_d=" << max_d << " (+remove<=11 => " << (11 + max_d) << " << 75!) leaks=" << leaks << "\n";
            }
    assert(11 + global_max_d <= 75);
    cout << "ROOK ALL 12 PASSED: 100% QUIET-CLOSED (max_clock <= " << (11 + global_max_d) << " <= 75)!\n\n" << flush;
}

void run_front_all36() {
    cout << "=== 2. Checkmate-31-Proof / front.cpp (ALL 36 SCANS, 14-THREAD OMP) ===\n";
    constexpr int K = 666, V = K * K * 2;
    static B pairmask[K];
    static int a[K], b[K], id[37][37];
    int z = 0;
    for (int i = 0; i < 37; i++)
        for (int j = i + 1; j < 37; j++) {
            id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j;
        }
    int home[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125};
    auto digit = [&](int m, int j) { return m / mult[j] % 5; };

    struct Job { int t0, t1, loss; };
    vector<Job> jobs;
    for (int t0 = 0; t0 < 3; t0++)
        for (int t1 = 0; t1 < 3; t1++)
            for (int loss : {0, 7, 16, 23, 21}) {
                if ((loss == 0 && t1 == 1) || (loss == 7 && t1 == 2) || (loss == 21 && t1 == 0)) continue;
                jobs.push_back({t0, t1, loss});
            }
    assert(jobs.size() == 36);
    vector<string> out(36);
    int g_max_clk = 0;

    #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
    for (int ji = 0; ji < 36; ji++) {
        int t0 = jobs[ji].t0, t1 = jobs[ji].t1, loss = jobs[ji].loss;
        int tag[2] = {t0, t1};
        int rook = (loss == 0) ? 2 : (loss == 7) ? 3 : -1;
        int base = (loss == 16) ? 2 * mult[2] : (loss == 23) ? 2 * mult[3] : (loss == 21) ? 1250 : 0;
        int indexof[2500], raw[2500], M = 0;
        fill(indexof, indexof + 2500, -1);
        for (int r = 0; r < 2500; r++) {
            bool ok = true;
            for (int t : {0, 1}) {
                if (!tag[t] && ((r / 625 >> t) & 1)) ok = false;
                if (tag[t]) { int d = digit(r, 2 * t + tag[t] - 1); if (d != 0 && d != 2) ok = false; }
            }
            if (rook >= 0 && digit(r, rook) != 0 && digit(r, rook) != 2) ok = false;
            if (loss == 16 && digit(r, 2) < 2) ok = false;
            if (loss == 23 && digit(r, 3) < 2) ok = false;
            if (loss == 21 && r < 1250) ok = false;
            if (ok) { indexof[r] = M; raw[M++] = r; }
        }
        struct Config { int slot[37], n[2], next[2][8], mask; B adj[37], ok[2], block[2][8]; };
        vector<Config> w(M);
        for (int mi = 0; mi < M; mi++) {
            int r = raw[mi]; auto &o = w[mi]; o.n[0] = o.n[1] = o.mask = 0;
            auto edge = [&](int t, int rr, int x) { int k = o.n[t]++; o.next[t][k] = indexof[rr]; o.block[t][k] = bit(x); };
            for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
            o.slot[36] = loss;
            for (int t = 0; t < 2; t++) {
                int x = t ? 21 : 45;
                if ((r / 625 >> t) & 1) { o.slot[x - 16] = t ? 13 : 53; o.mask |= 16 << t; }
                else if (tag[t]) edge(t, r + (625 << t), x - 16);
            }
            for (int j = 0; j < 4; j++) {
                int h = home[j], s = h ^ 16, d = digit(r, j), k = mult[j], t = j / 2;
                o.slot[32 + j] = h ^ 1;
                if (d >= 2) { o.slot[s - 16] = h ^ 8; o.mask |= 1 << j; }
                else edge(t, r + 2 * k, s - 16);
                if (j == rook || tag[t] == j % 2 + 1) continue;
                if (d == 0 || d == 2) edge(t, r + k, 32 + j);
                if (d == 1 || d == 3) { o.slot[32 + j] = h; edge(t, r - k, 32 + j); }
                if (d == 2) edge(t, r + 2 * k, s - 16);
                if (d == 4) { o.slot[s - 16] = h; edge(t, r - 2 * k, s - 16); }
            }
            o.ok[0] = o.ok[1] = 0;
            for (int i = 0; i < 37; i++) {
                o.adj[i] = 0;
                for (int j = 0; j < 37; j++) if (jump[o.slot[i]] & bit(o.slot[j])) o.adj[i] |= bit(j);
                for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(o.slot[i]))) o.ok[t] |= bit(i);
            }
        }
        auto pos = [&](int m, int t, int u, int v) -> size_t { return (size_t)m * V + (size_t)t * K * K + (size_t)u * K + v; };
        vector<uint8_t> seen((size_t)M * V, 255);
        for (int t : {0, 1}) seen[pos(0, t, id[32][33], id[34][35])] = 0;
        int max_m0 = 0, max_nz = 0, base_mask = w[0].mask;
        for (int ma = 0; ma < 64; ma++) {
            vector<size_t> q;
            for (int m = 0; m < M; m++) if (w[m].mask == ma) {
                size_t st = (size_t)m * V, en = st + V;
                for (size_t j = st; j < en; j++) if (seen[j] == 0) q.push_back(j);
            }
            for (size_t i = 0; i < q.size(); i++) {
                size_t p = q[i]; int dep = seen[p];
                int m = (int)(p / V), rem = (int)(p % V), t = rem / (K * K), uv = rem % (K * K), u = uv / K, v = uv % K, y = t ? v : u;
                if (ma == base_mask) max_m0 = max(max_m0, dep); else max_nz = max(max_nz, dep);
                const auto &o = w[m]; B occ = pairmask[u] | pairmask[v];
                for (int x : {a[y], b[y]}) {
                    B dst = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a[y] ^ b[y];
                    while (dst) {
                        int j = id[oth][pop(dst)]; size_t k = t ? pos(m, 0, u, j) : pos(m, 1, j, v);
                        if (seen[k] == 255) { seen[k] = dep + 1; q.push_back(k); }
                    }
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next[t][j]; size_t k = pos(mm, 1 - t, u, v);
                    if (seen[k] == 255) {
                        if (w[mm].mask == ma) { seen[k] = dep + 1; q.push_back(k); }
                        else seen[k] = 0;
                    }
                }
            }
        }
        // Verify 0 same-mask quiet leaks AND check for loss in {16,23}: how many unreached states have NO corner-trapped knight?
        // Corner trap squares: a8(56), h8(63), a1(0), h1(7) — specifically when a knight sits on h and rook sits on h^1!
        // Let's check exact count of unreached states whose knight squares are ALL outside {0, 7, 56, 63}!
        long long unr_all = 0, unr_no_corner_knight = 0, leaks = 0;
        B corner_mask = bit(0) | bit(7) | bit(56) | bit(63);
        for (int m = 0; m < M; m++) {
            const auto &o = w[m];
            B cm_slots = 0;
            for (int i = 0; i < 37; i++) if (bit(o.slot[i]) & corner_mask) cm_slots |= bit(i);
            for (int u = 0; u < K; u++) if (!(pairmask[u] & ~o.ok[0]))
                for (int v = 0; v < K; v++) if (!(pairmask[v] & (pairmask[u] | ~o.ok[1])))
                    for (int t : {0, 1}) {
                        size_t p = pos(m, t, u, v);
                        if (seen[p] == 255) {
                            unr_all++;
                            if (!((pairmask[u] | pairmask[v]) & cm_slots)) unr_no_corner_knight++;
                        } else {
                            // Verify zero same-mask quiet leaks!
                            B occ = pairmask[u] | pairmask[v];
                            int y = t ? v : u;
                            for (int x : {a[y], b[y]}) {
                                B dst = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a[y] ^ b[y];
                                while (dst) {
                                    int j = id[oth][pop(dst)];
                                    if (seen[t ? pos(m, 0, u, j) : pos(m, 1, j, v)] == 255) leaks++;
                                }
                            }
                        }
                    }
        }
        assert(leaks == 0);
        int clk_ub = max(11 + max_m0, max_nz);
        ostringstream os;
        os << "  front " << t0 << t1 << " loss=" << setw(2) << loss
           << " max_m0=" << setw(2) << max_m0 << " max_nz=" << setw(2) << max_nz
           << " clk_ub=" << setw(2) << clk_ub << " leaks=" << leaks
           << " unr_all=" << unr_all << " unr_non_corner=" << unr_no_corner_knight;
        out[ji] = os.str();
        #pragma omp critical
        { g_max_clk = max(g_max_clk, clk_ub); }
    }
    for (auto &s : out) cout << s << "\n";
    assert(g_max_clk <= 37);
    cout << "FRONT ALL 36 DONE! g_max_clk=" << g_max_clk << " (<< 75!), ZERO LEAKS!\n";
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    run_rook_all12();
    run_front_all36();
}
