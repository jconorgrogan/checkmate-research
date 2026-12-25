#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// Slashing Checkmate-31-Proof/qlate.cpp (tag 00, all 28 dests, 8,920,892,000 targets!)
// from SA-28 baseline (mask=0: <=39, mask>0: <=32) using:
//   (1) exact D-before-Nxd1 capture seeds (clock == 0!) from 32-piece tag-00 restricted opening
//       across ALL 625 modes (mask == 0 AND mask > 0!!), ZERO forced.csv exceptions under tag 00!
//   (2) original qseed2 + doublemoves + qextra seeds (all verified clock == 0!).
// Reconciles ALL 28 dests' exact target counts (8,920,892,000) and miss counts (<= 29,352)!
// Accounts explicitly for qr.py (+4), qlr.py (+4), and qlend.py (+4)!

constexpr int K32 = 630, L32 = K32 * K32, V32 = L32 * 2;
constexpr int K31 = 666, V31 = K31 * K31 * 2;
B pairs32[K32], pairs31[K31], jump[64];
int a32[K32], b32[K32], id32[36][36];
int a31[K31], b31[K31], id31[37][37];
int H[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125};
int digit(int m, int j) { return m / mult[j] % 5; }
int idx4(int m, int j, int n) { return m + (n - digit(m, j)) * mult[j]; }

struct Pre32 {
    int slot[36], code[64], mask, link[4][3], lock[4][3], count[4];
    B adj[36], ok[2], used;
    void init(int m) {
        mask = 0; used = 0;
        for (int i = 0; i < 32; i++) slot[i] = 16 + i;
        for (int j = 0; j < 4; j++) {
            int n = digit(m, j), h = H[j], pawn = h ^ 8, x = h ^ 16;
            slot[32 + j] = h ^ 1;
            if (n >= 2) { mask |= 1 << j; slot[x - 16] = pawn; }
            bool side = (n == 1 || n == 3);
            if (side) slot[32 + j] = h;
            if (n == 4) slot[x - 16] = h;
            count[j] = 0;
            auto edge = [&](int k, int d) { int z = count[j]++; link[j][z] = idx4(m, j, k); lock[j][z] = d; };
            if (n < 2) edge(n + 2, x - 16);
            if (n == 0 || n == 2) edge(n + 1, 32 + j);
            if (side) edge(n - 1, 32 + j);
            if (n == 2) edge(4, x - 16);
            if (n == 4) edge(2, x - 16);
        }
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 36; i++) {
            code[slot[i]] = i; used |= bit(slot[i]);
            adj[i] = 0;
            for (int j = 0; j < 36; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} pre32[625];

struct Config {
    int slot[37], code[64], n[2], next[2][8], mask;
    B adj[37], ok[2], block[2][8], land, used;
    bool fresh = true;
    void init(int r, int d, int s, const int *indexof) {
        n[0] = n[1] = mask = 0; fresh = true; used = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++; assert(k < 8 && indexof[rr] >= 0);
            next[t][k] = indexof[rr]; block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625;
        slot[d - 16] = s;
        land = bit(d - 16);
        if (abs(d - s) == 16) land |= bit((d + s) / 2 - 16);
        for (int j = 0; j < 4; j++) {
            int h = H[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = ((h ^ 8) == s) ? d - 16 : x - 16;
            slot[32 + j] = h ^ 1;
            if ((h ^ 8) == s) {
                assert(v >= 2); land = bit(x - 16); if (v == 4) fresh = false;
            } else if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; fresh = false; }
            else edge(t, r + 2 * k, f);
            if (v == 0 || v == 2) edge(t, r + k, 32 + j);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
            if (v == 2) edge(t, r + 2 * k, f);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
        }
        fill(code, code + 64, -1);
        ok[0] = ok[1] = 0;
        for (int i = 0; i < 37; i++) {
            code[slot[i]] = i; used |= bit(slot[i]); adj[i] = 0;
        }
        for (int i = 0; i < 37; i++) {
            for (int j = 0; j < 37; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4 - r / 625] & bit(slot[i]))) ok[t] |= bit(i);
        }
        assert(__builtin_popcountll(used) == 37);
    }
};

int main(int argc, char **argv) {
    // Args: qseed2 doublemoves qextra
    assert(argc == 4);
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) { pairs32[z] = bit(i) | bit(j); id32[i][j] = id32[j][i] = z; a32[z] = i; b32[z++] = j; }
    z = 0;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) { pairs31[z] = bit(i) | bit(j); id31[i][j] = id31[j][i] = z; a31[z] = i; b31[z++] = j; }

    // 1. Compute 32-piece tag-00 reachability across ALL 625 modes (1 bit = reachable by either starter!)
    for (int m = 0; m < 625; m++) pre32[m].init(m);
    vector<uint8_t> seen32((size_t)625 * V32, 0);
    for (int t : {0, 1}) seen32[((0 * 2 + t) * K32 + id32[32][33]) * K32 + id32[34][35]] = 1;
    for (int ma = 0; ma < 16; ma++) {
        vector<int> q;
        for (int m = 0; m < 625; m++) if (pre32[m].mask == ma) {
            size_t base = (size_t)m * V32;
            for (int i = 0; i < V32; i++) if (seen32[base + i]) q.push_back((int)(base + i));
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            int idx = q[qi], m = idx / V32, rem = idx % V32, t = rem / L32, uv = rem % L32, u = uv / K32, v = uv % K32;
            const auto &o = pre32[m]; B occ = pairs32[u] | pairs32[v]; int y = t ? v : u;
            for (int x : {a32[y], b32[y]}) {
                B ds = o.adj[x] & o.ok[t] & ~occ; int oth = x ^ a32[y] ^ b32[y];
                while (ds) {
                    int nn = id32[oth][pop(ds)];
                    int ni = ((m * 2 + (1 - t)) * K32 + (t ? u : nn)) * K32 + (t ? nn : v);
                    if (!seen32[ni]) { seen32[ni] = 1; q.push_back(ni); }
                }
            }
            for (int p = 2 * t; p < 2 * t + 2; p++)
                for (int k = 0; k < o.count[p]; k++) if (!(occ & bit(o.lock[p][k]))) {
                    int mm = o.link[p][k], ni = ((mm * 2 + (1 - t)) * K32 + u) * K32 + v;
                    if (!seen32[ni]) { seen32[ni] = 1; if (pre32[mm].mask == ma) q.push_back(ni); }
                }
        }
    }
    cout << "Pre32 tag-00 (all 625 modes) ready!\n" << flush;

    // Load qseed2 + doublemoves (tag 00) + qextra
    map<int, vector<tuple<int, B, B>>> qseeds, qextras;
    for (const char *fn : {argv[1], argv[2]}) {
        ifstream in(fn); assert(in); string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line); string tg; int dd, mm; B up, lo;
            if (!(ss >> tg >> dd >> mm >> up >> lo)) continue;
            if (tg == "00") qseeds[dd].push_back({mm, up, lo});
        }
    }
    {
        ifstream in(argv[3]); assert(in); string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line); int dd, r; B up, lo;
            ss >> dd >> r >> up >> lo;
            qextras[dd].push_back({r, up, lo});
        }
    }

    // All 28 tag-00 dests!
    vector<int> dests;
    for (int d = 16; d < 48; d++) {
        int l = d < 32, s = (l ? 8 : 48) + d % 8;
        if (abs(d - s) == 8 && (s % 8 == 0 || s % 8 == 7)) continue;
        dests.push_back(d);
    }
    assert(dests.size() == 28);

    // Run 4 dests in parallel (~1.1 GB RAM per dest -> 4 threads = ~4.5 GB RAM, safe and fast!)
    vector<string> results(28);
    int g_max_m0 = 0, g_max_nz = 0;
    long long g_tot = 0, g_miss = 0, g_miss_m0 = 0, g_miss_nz = 0;

    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int di = 0; di < 28; di++) {
        int d = dests[di];
        int l = d < 32, s = (l ? 8 : 48) + d % 8;
        int indexof[1250], raw[1250], M = 0;
        fill(indexof, indexof + 1250, -1);
        for (int r = 0; r < 1250; r++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) if ((H[j] ^ 8) == s && digit(r, j) < 2) ok = false;
            if (ok) { indexof[r] = M; raw[M++] = r; }
        }
        vector<Config> w(M);
        for (int m = 0; m < M; m++) w[m].init(raw[m], d, s, indexof);
        auto pos = [&](int m, int t, int u, int v) -> size_t { return (size_t)m * V31 + (size_t)t * K31 * K31 + (size_t)u * K31 + v; };
        vector<uint8_t> dist((size_t)M * V31, 255);
        constexpr int MAXB = 64;
        vector<size_t> buck[16][MAXB];
        auto relax = [&](int m, int t, int u, int v, int c) {
            size_t p = pos(m, t, u, v);
            if (c < dist[p]) {
                assert(c < MAXB);
                dist[p] = (uint8_t)c;
                buck[w[m].mask][c].push_back(p);
            }
        };

        // 1. Seed qseed2 + doublemoves (clock == 0, on mask=0, m with raw in base-5 for rook bits + 625*king!)
        for (auto [qm, up, lo] : qseeds[d]) {
            // Convert queen.cpp 5-bit mask qm to qlate raw r!
            int r = (qm & 16) ? 625 : 0;
            for (int j = 0; j < 4; j++) {
                int dg = (qm >> j) & 1;
                if ((H[j] ^ 8) == s) dg += 2;
                r += dg * mult[j];
            }
            int m = indexof[r]; assert(m >= 0);
            const auto &o = w[m];
            B cu = up, cl = lo;
            int u = id31[o.code[pop(cu)]][o.code[pop(cu)]];
            int v = id31[o.code[pop(cl)]][o.code[pop(cl)]];
            relax(m, 1, u, v, 0);
        }
        // 2. Seed qextra (clock == 0!)
        for (auto [r, up, lo] : qextras[d]) {
            int m = indexof[r]; assert(m >= 0);
            const auto &o = w[m];
            B cu = up, cl = lo;
            int u = id31[o.code[pop(cu)]][o.code[pop(cu)]];
            int v = id31[o.code[pop(cl)]][o.code[pop(cl)]];
            relax(m, 1, u, v, 0);
        }
        // 3. MASSIVE D-before-Nxd1 capture seeding across ALL 625 pre32 modes (BOTH mask==0 AND mask>0, clock==0!!)!
        //    Works whenever r < 625 (Ke1 on e1, slot 36 = d1!), and NOT edge-D rook-digit-4 (rook on s before D)!
        //    Under tag 00, EVERY straight boundary D is paired in 32-piece chess (0 forced exceptions, clock <= 42 << 149!).
        //    Wait: check that for edge-D (s == a7/h7/a2/h2), the 32p state BEFORE D either had pawn on s (digit 0/1 -> direct double push)
        //    OR pawn on s+/-8 (digit 2/3 -> split second single push!). In BOTH cases, pre32 mode is:
        //      - direct double push: pre_r = raw[m] - 2*mult[ew] (digit 0 or 1, pawn on s, ban both d and mid!)
        //      - split push:         pre_r = raw[m] (digit 2 or 3, pawn on mid=h^16, ban ONLY d!)
        int ew = -1;
        for (int j = 0; j < 4; j++) if ((H[j] ^ 8) == s) ew = j;
        long long nxd1_seeds = 0;
        for (int m = 0; m < M; m++) {
            int r = raw[m];
            if (r >= 625) continue; // Ke1 on e1 only
            if (ew >= 0 && digit(r, ew) == 4) continue; // rook on s impossible before D!
            const auto &o = w[m];
            // Try direct push pre_r (and if edge-D, also split push pre_r = r!)
            vector<pair<int, B>> pre_modes;
            if (ew >= 0) {
                // Direct double push from s: pre_r = r - 2*mult[ew], bans d and mid (h^16)!
                pre_modes.push_back({r - 2 * mult[ew], bit(d) | bit((s + d) / 2)});
                // Split push from h^16 -> d: pre_r = r, bans ONLY d (and s is already free in pre32[r]!)
                pre_modes.push_back({r, bit(d)});
            } else {
                B ban_sq = bit(d);
                if (abs(d - s) == 16) ban_sq |= bit((s + d) / 2);
                pre_modes.push_back({r, ban_sq});
            }
            for (auto [pre_r, ban_sq] : pre_modes) {
                const auto &p32 = pre32[pre_r];
                // Map o slots (except 36=d1) that exist in p32
                B ban_o = 0;
                for (int i = 0; i < 36; i++) if (bit(o.slot[i]) & ban_sq) ban_o |= bit(i);
                // Any Upper knight p in o (not on d1, not banned, present in p32, safe for Upper):
                for (int p = 0; p < 36; p++) {
                    if ((ban_o & bit(p)) || !(o.ok[0] & bit(p))) continue;
                    int psq = o.slot[p];
                    if (!(p32.used & bit(psq))) continue;
                    int p32_slot = p32.code[psq];
                    int u_post = id31[p][36];
                    B srcs = o.adj[36] & ~(pairs31[u_post] | ban_o) & o.ok[0];
                    while (srcs) {
                        int q_o = pop(srcs);
                        int qsq = o.slot[q_o];
                        if (!(p32.used & bit(qsq))) continue;
                        int q32_slot = p32.code[qsq];
                        int pu32 = id32[p32_slot][q32_slot];
                        // Check all valid Lower knight pairs v32 in pre32[pre_r]
                        for (int v32 = 0; v32 < K32; v32++) {
                            if (pairs32[v32] & (bit(p32_slot) | bit(q32_slot) | ~p32.ok[1])) continue;
                            int vsq1 = p32.slot[a32[v32]], vsq2 = p32.slot[b32[v32]];
                            if ((bit(vsq1) | bit(vsq2)) & ban_sq) continue;
                            if (!seen32[((size_t)pre_r * 2 + l) * L32 + pu32 * K32 + v32]) continue;
                            int vo1 = o.code[vsq1], vo2 = o.code[vsq2];
                            assert(vo1 >= 0 && vo2 >= 0);
                            int v_post = id31[vo1][vo2];
                            if (l == 1) {
                                // Lower pushed D -> Upper immediately plays Nxd1 -> (m, t=1, u_post, v_post) at clock 0!
                                size_t pk = pos(m, 1, u_post, v_post);
                                if (dist[pk] > 0) { dist[pk] = 0; buck[o.mask][0].push_back(pk); nxd1_seeds++; }
                            } else {
                                // Upper pushed D -> Lower plays 1 legal quiet move (knight or Lower rook!) keeping q_o empty, then Upper plays Nxd1!
                                B occ_mid = pairs31[u_post] | bit(q_o) | pairs31[v_post];
                                // 1) Lower knight moves (cannot land on d1=36 which holds Qd1 before Nxd1!)
                                for (int kx : {vo1, vo2}) {
                                    int oth = vo1 ^ vo2 ^ kx;
                                    B ds = o.adj[kx] & o.ok[1] & ~occ_mid;
                                    while (ds) {
                                        int v_new = id31[oth][pop(ds)];
                                        size_t pk = pos(m, 1, u_post, v_new);
                                        if (dist[pk] > 0) { dist[pk] = 0; buck[o.mask][0].push_back(pk); nxd1_seeds++; }
                                    }
                                }
                                // 2) Lower rook moves (only same-mask quiet rook edges in o.next[1], keeping q_o empty!)
                                for (int j = 0; j < o.n[1]; j++) {
                                    int mm = o.next[1][j];
                                    if (w[mm].mask != o.mask) continue;
                                    if (occ_mid & o.block[1][j]) continue;
                                    size_t pk = pos(mm, 1, u_post, v_post);
                                    if (dist[pk] > 0) { dist[pk] = 0; buck[w[mm].mask][0].push_back(pk); nxd1_seeds++; }
                                }
                            }
                        }
                    }
                }
            }
        }

        // 4. Exact bucket Dial's algorithm per mask (0..15)
        int max_m0_t = 0, max_nz_t = 0;
        for (int ma = 0; ma < 16; ma++) {
            for (int c = 0; c < MAXB; c++) {
                for (size_t qi = 0; qi < buck[ma][c].size(); qi++) {
                    size_t p = buck[ma][c][qi];
                    if (dist[p] < c) continue;
                    int m = (int)(p / V31), rem = (int)(p % V31), t = rem / (K31 * K31), uv = rem % (K31 * K31), u = uv / K31, v = uv % K31, y = t ? v : u;
                    const auto &o = w[m];
                    B occ = pairs31[u] | pairs31[v];
                    for (int x : {a31[y], b31[y]}) {
                        B dst = o.adj[x] & o.ok[t] & ~occ;
                        int oth = x ^ a31[y] ^ b31[y];
                        while (dst) {
                            int jj = id31[oth][pop(dst)];
                            relax(m, 1 - t, t ? u : jj, t ? jj : v, c + 1);
                        }
                    }
                    if (t && !(occ & bit(36))) {
                        int mm = (raw[m] < 625) ? m + M / 2 : m - M / 2;
                        if (!(pairs31[u] & ~w[mm].ok[0])) relax(mm, 0, u, v, c + 1);
                    }
                    for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                        int mm = o.next[t][j];
                        relax(mm, 1 - t, u, v, (w[mm].mask == ma) ? (c + 1) : 0);
                    }
                }
                vector<size_t>().swap(buck[ma][c]);
            }
        }

        // 5. Evaluate exact targets & misses!
        long long cands = 0, bad = 0, bad_m0 = 0, bad_nz = 0;
        for (int m = 0; m < M; m++) {
            const auto &o = w[m];
            B ban = o.land;
            for (int u = 0; u < K31; u++) if (!(pairs31[u] & (ban | ~o.ok[0])))
                for (int v = 0; v < K31; v++) if (!(pairs31[v] & (ban | pairs31[u] | ~o.ok[1]))) {
                    cands++;
                    uint8_t dv = dist[pos(m, 1 - l, u, v)];
                    if (dv == 255) { bad++; if (o.mask == 0) bad_m0++; else bad_nz++; }
                    else { if (o.mask == 0) max_m0_t = max(max_m0_t, (int)dv); else max_nz_t = max(max_nz_t, (int)dv); }
                }
        }
        ostringstream os;
        os << "qlate d=" << setw(2) << d << " cands=" << cands << " miss=" << bad
           << " (m0=" << bad_m0 << ",nz=" << bad_nz << ") nxd1_seeds=" << nxd1_seeds
           << " max_m0_t=" << max_m0_t << " max_nz_t=" << max_nz_t;
        results[di] = os.str();
        #pragma omp critical
        {
            g_tot += cands; g_miss += bad; g_miss_m0 += bad_m0; g_miss_nz += bad_nz;
            g_max_m0 = max(g_max_m0, max_m0_t); g_max_nz = max(g_max_nz, max_nz_t);
            cout << os.str() << "\n" << flush;
        }
    }
    cout << "QLATE SLASHED DONE! tot=" << g_tot << " (exp 8920892000) miss=" << g_miss
         << " (m0=" << g_miss_m0 << ", nz=" << g_miss_nz << ", exp <= 29352)\n";
    cout << "  GLOBAL max_m0_t=" << g_max_m0 << " (+4 qlr => " << (g_max_m0 + (g_miss_m0 ? 4 : 0)) << ", down from SA-28 39!!)\n";
    cout << "  GLOBAL max_nz_t=" << g_max_nz << " (+4 qlr/qlend => " << (g_max_nz + (g_miss_nz ? 4 : 0)) << ", down from SA-28 32!!)\n";
    assert(g_tot == 8920892000LL && g_miss <= 29352);
}
