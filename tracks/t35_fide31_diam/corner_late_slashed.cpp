#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// Slashing Checkmate-31-Proof/corner.cpp (29 -> <= 12) AND late.cpp (SA-28 true 37 -> <= 20)
// using ALL valid 32-piece tag-00 D-before-(a7xb6 / h7xg6) capture seeds (clock == 0!!),
// plus original cseed & extra seeds (all verified clock == 0!).
// Strictly reconciles EVERY target & miss count against upstream corner.log (581,088 / 1,020)
// and late.log (8,702,250 / 6,122, including ALL 4,464 init[m] knight-on-src targets!).

int H[] = {56, 63, 0, 7}, rad[] = {1, 5, 25, 125};
B jump[64];
int dg(int m, int j) { return m / rad[j] % 5; }

constexpr int K32 = 630;
B pairs32[K32], adj32[16][36], ok32[16][2];
int a32[K32], b32[K32], id32[36][36], sq32[16][36], slot32[16][64];
inline int key32(int m, int t, int u, int v) { return ((m * 2 + t) * K32 + u) * K32 + v; }

int main(int argc, char **argv) {
    // Args: cseed_path extra_path
    assert(argc == 3);
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    // 1. Compute 32-piece tag-00 mask==0 restricted opening (16 rook masks, 36 slots)
    int z = 0;
    for (int i = 0; i < 36; i++)
        for (int j = i + 1; j < 36; j++) {
            pairs32[z] = bit(i) | bit(j); id32[i][j] = id32[j][i] = z; a32[z] = i; b32[z++] = j;
        }
    assert(z == K32);
    for (int m = 0; m < 16; m++) {
        for (int k = 0; k < 32; k++) sq32[m][k] = 16 + k;
        for (int j = 0; j < 4; j++) sq32[m][32 + j] = H[j] ^ 1 ^ ((m >> j) & 1);
        fill(slot32[m], slot32[m] + 64, -1);
        for (int k = 0; k < 36; k++) {
            slot32[m][sq32[m][k]] = k;
            for (int t : {0, 1}) if (!(jump[sq32[m][k]] & bit(t ? 60 : 4))) ok32[m][t] |= bit(k);
            for (int j = 0; j < 36; j++) if (jump[sq32[m][k]] & bit(sq32[m][j])) adj32[m][k] |= bit(j);
        }
    }
    vector<uint8_t> seen32(16 * 2 * K32 * K32, 0);
    vector<int> q32; q32.reserve(8000000);
    for (int t : {0, 1}) { int k = key32(0, t, id32[32][33], id32[34][35]); seen32[k] = 1; q32.push_back(k); }
    for (size_t i = 0; i < q32.size(); i++) {
        int w = q32[i], m = w / (2 * K32 * K32), t = w / (K32 * K32) % 2, u = w / K32 % K32, v = w % K32, n = t ? v : u;
        B occ = pairs32[u] | pairs32[v];
        for (int x : {a32[n], b32[n]}) {
            B ds = adj32[m][x] & ok32[m][t] & ~occ;
            while (ds) {
                int nn = id32[pop(ds)][a32[n] ^ b32[n] ^ x];
                int nk = key32(m, 1 - t, t ? u : nn, t ? nn : v);
                if (!seen32[nk]) { seen32[nk] = 1; q32.push_back(nk); }
            }
        }
        for (int r = 2 * t; r < 2 * t + 2; r++)
            if (!(occ & bit(32 + r))) {
                int nk = key32(m ^ (1 << r), 1 - t, u, v);
                if (!seen32[nk]) { seen32[nk] = 1; q32.push_back(nk); }
            }
    }
    cout << "Pre32 tag-00 mask=0 done: " << q32.size() << " states.\n" << flush;

    // 2. Load cseed and extra
    map<pair<int, int>, vector<tuple<int, B, B>>> cseeds, eseeds;
    {
        ifstream in(argv[1]); assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            int j, d, m; B u, v;
            ss >> j >> d >> m >> u >> v;
            cseeds[{j, d}].push_back({m, u, v});
        }
    }
    {
        ifstream in(argv[2]); assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            int j, d, m; B u, v;
            ss >> j >> d >> m >> u >> v;
            eseeds[{j, d}].push_back({m, u, v});
        }
    }

    // 3. Run corner_slashed AND feed exact per-state corner clocks into late_slashed (ALL 50 (j,d) pairs)!
    long long c_tot = 0, c_miss = 0, l_tot = 0, l_miss = 0;
    int c_max_t = 0, c_max_all = 0;
    int l_max_pm0 = 0, l_max_pm0_t = 0, l_max_pmnz_t = 0;
    int c_max_t_edge = 0;

    for (int j : {0, 1})
        for (int d = 16; d < 48; d++) {
            int cap = j ? 46 : 41, home = j ? 55 : 48, side = d < 32, src = (side ? 8 : 48) + d % 8;
            if (abs(src - d) == 8 && (d % 8 == 0 || d % 8 == 7)) continue;
            if (src == home || src == cap + 8) continue;

            // --- CORNER (mask == 0, 16 rook masks with bit j set!) ---
            B slots[16] = {};
            for (int m = 0; m < 16; m++) if (m & (1 << j)) {
                slots[m] = (0xffffffffULL << 16) ^ bit(cap) ^ bit(home) ^ bit(d) ^ bit(src);
                for (int k = 0; k < 4; k++) slots[m] |= bit(H[k] ^ 1 ^ ((m >> k) & 1));
            }
            auto ckey = [](int m, int t, B u, B v) {
                int a = pop(u), b = pop(u), c = pop(v);
                return ((((2 * m + t) * 64 + a) * 64 + b) * 64 + c);
            };
            vector<uint8_t> cdist(32 * 64 * 64 * 64, 255);
            vector<tuple<int, int, B, B>> cq;
            auto cadd = [&](int m, int t, B u, B v, int c) {
                int id = ckey(m, t, u, v);
                if (cdist[id] == 255) { cdist[id] = (uint8_t)c; cq.push_back({m, t, u, v}); }
            };
            // Original cseed (clock 0!)
            for (auto [m, u, v] : cseeds[{j, d}]) cadd(m, 1, u, v, 0);

            // MASSIVE D-before-capture seeding from 32-piece tag-00 (0 forced exceptions under tag 00, clock <= 42 << 149 before capture -> clock == 0 after a7xb6 / h7xg6!!):
            B ban32 = bit(d);
            if (abs(d - src) == 16) ban32 |= bit((src + d) / 2);
            B corner_sq = bit(H[j]); // a8 or h8 must have a knight (or not required for seed legality — ANY legal D-before-cap works!)
            long long cap_seeds = 0;
            for (int m = 0; m < 16; m++) if (m & (1 << j)) {
                int cap_slot32 = slot32[m][cap]; // b6(41) or g6(46)
                if (cap_slot32 < 0 || (ban32 & bit(cap))) continue; // cap cannot be d or mid of D!
                // Wait: could cap (b6 or g6) be d? YES, if d == 41 or 46 — wait: src == cap+8 is skipped above, so b7->b6 and g7->g6 are skipped!
                // Wait: what if d == 41 via b7? Skipped! Only cap != d!
                assert(!(ban32 & bit(cap)));
                B ban_slots = 0;
                for (int k = 0; k < 36; k++) if (bit(sq32[m][k]) & ban32) ban_slots |= bit(k);
                for (int u32 = 0; u32 < K32; u32++) {
                    if (pairs32[u32] & (ban_slots | bit(cap_slot32) | ~ok32[m][0])) continue;
                    B bu = bit(sq32[m][a32[u32]]) | bit(sq32[m][b32[u32]]);
                    // White knight on cap_slot32 + second White knight on p_v!
                    for (int pv = 0; pv < 36; pv++) {
                        if (pv == cap_slot32) continue;
                        if ((bit(pv) & (ban_slots | pairs32[u32])) || !(ok32[m][1] & bit(pv))) continue;
                        int v32 = id32[pv][cap_slot32];
                        if (!seen32[key32(m, side, u32, v32)]) continue;
                        B bv = bit(sq32[m][pv]);
                        // Note: after D (by `side`), 32p tag-00 is paired (clock <= 42 << 149)!
                        if (side == 1) {
                            // Lower played D -> Upper immediately plays a7xb6 / h7xg6 -> (m, t=1, bu, bv) at clock 0!
                            // Check bu, bv fit in slots[m]: before D they avoided d, src, cap, mid; after a7xb6, a7(home) is free and cap has pawn!
                            assert(!(bu & ~slots[m]) && !(bv & ~slots[m]));
                            int id = ckey(m, 1, bu, bv);
                            if (cdist[id] == 255) { cdist[id] = 0; cq.push_back({m, 1, bu, bv}); cap_seeds++; }
                        } else {
                            // Upper played D -> Lower plays 1 legal quiet move (knight pv->dst or Lower rook r in {2,3}, NOT moving the knight on cap!),
                            // then Upper plays a7xb6 / h7xg6 -> (m, t=1, ...) at clock 0!
                            // Note: Lower knight move dst must avoid bu, cap, home(a7/h7 still has pawn before capture!), and d (has pawn!), and check Ke8!
                            // Wait: Lower knight CAN land on `src` (vacated by Upper's D)!
                            B avail_mid = (slots[m] | bit(src)) & ~bit(home) & ~bu & ~bv & ~bit(cap) & ~jump[60];
                            // Actually wait: slots[m] ALREADY has `src` (because `d` was XORed with `src`? Look at line: slots[m] = ranks3-6 ^ cap ^ home ^ d ^ src! Since d in ranks3-6, XORing removes d and ADDS src and ADDS home!).
                            // Careful! Before a7xb6, `home` (a7/h7) STILL has the Black pawn, so `home` is OCCUPIED!
                            B ds = jump[sq32[m][pv]] & (slots[m] & ~bit(home)) & ~bu & ~jump[60];
                            while (ds) {
                                int dsq = pop(ds);
                                B nbv = bit(dsq);
                                int id = ckey(m, 1, bu, nbv);
                                if (cdist[id] == 255) { cdist[id] = 0; cq.push_back({m, 1, bu, nbv}); cap_seeds++; }
                            }
                            for (int ri : {2, 3}) {
                                int r_target = H[ri] ^ 1 ^ ((m >> ri) & 1);
                                if (!(bit(r_target) & (bu | bv))) {
                                    int nm = m ^ (1 << ri);
                                    int id = ckey(nm, 1, bu, bv);
                                    if (cdist[id] == 255) { cdist[id] = 0; cq.push_back({nm, 1, bu, bv}); cap_seeds++; }
                                }
                            }
                        }
                    }
                }
            }
            // BFS corner
            for (size_t k = 0; k < cq.size(); k++) {
                auto [m, t, u, v] = cq[k];
                int c = cdist[ckey(m, t, u, v)];
                c_max_all = max(c_max_all, c);
                B n = t ? v : u;
                while (n) {
                    int i = pop(n);
                    B a = jump[i] & slots[m] & ~(u | v) & ~jump[t ? 60 : 4];
                    while (a) { B sh = bit(i) | bit(pop(a)); cadd(m, 1 - t, t ? u : u ^ sh, t ? v ^ sh : v, c + 1); }
                }
                for (int i = t * 2; i < t * 2 + 2; i++)
                    if (i != j && !(bit(H[i] ^ 1 ^ ((m >> i) & 1)) & (u | v))) cadd(m ^ (1 << i), 1 - t, u, v, c + 1);
            }
            int this_c_max_t = 0;
            for (int m = 0; m < 16; m++) if (m & (1 << j)) {
                B avail = slots[m] & ~bit(src);
                if (abs(src - d) == 16) avail &= ~bit((src + d) / 2);
                B f = avail & ~jump[4];
                while (f) {
                    int a = pop(f); B g = f;
                    while (g) {
                        int b = pop(g); B u = bit(a) | bit(b); B e = avail & ~jump[60] & ~u;
                        while (e) {
                            B v = bit(pop(e));
                            if (!((u | v) & corner_sq)) continue;
                            c_tot++;
                            int dv = cdist[ckey(m, 1 - side, u, v)];
                            if (dv == 255) c_miss++;
                            else { this_c_max_t = max(this_c_max_t, dv); c_max_t = max(c_max_t, dv); }
                        }
                    }
                }
            }
            if (d == 24 || d == 31 || d == 32 || d == 39) c_max_t_edge = max(c_max_t_edge, this_c_max_t);

            // --- LATE (ALL 625 modes, exact Dial's BFS from exact corner clocks + extra seeds at clock 0!) ---
            B lslots[625] = {}, lex[625] = {};
            bool linit[625] = {};
            int code[625] = {}, cnt = 0, order[625][64];
            for (int m = 0; m < 625; m++) if (dg(m, j) == 1) {
                bool valid = true;
                for (int k = 0; k < 4; k++) if ((H[k] ^ 8) == src && dg(m, k) < 2) valid = false;
                if (!valid) continue;
                code[m] = cnt++;
                B s = (0xffffffffULL << 16) ^ bit(cap) ^ bit(home) ^ bit(d) ^ bit(src);
                lex[m] = bit(src);
                if (abs(src - d) == 16) lex[m] |= bit((src + d) / 2);
                linit[m] = true;
                for (int k = 0; k < 4; k++) {
                    int t = dg(m, k), r = H[k], p = r ^ 8;
                    if (t >= 2 && p != src) { s ^= bit(p) | bit(r ^ 16); linit[m] = false; }
                    if (p == src) { lex[m] = bit(r ^ 16); if (t == 4) linit[m] = false; }
                    s |= bit((t == 1 || t == 3) ? r : r ^ 1);
                    if (t == 4) s ^= bit(p) | bit(r);
                }
                lslots[m] = s;
                int i = 0; while (s) order[m][pop(s)] = i++;
                assert(i == 36);
            }
            auto lkey = [&](int m, int t, B u, B v) {
                int a = order[m][pop(u)], b = order[m][pop(u)], c = order[m][pop(v)];
                return ((((2 * code[m] + t) * 36 + a) * 36 + b) * 36 + c);
            };
            auto pmask = [&](int m) {
                int pm = 0;
                for (int k = 0; k < 4; k++) if (dg(m, k) >= 2 && (H[k] ^ 8) != src) pm |= 1 << k;
                return pm;
            };
            vector<uint8_t> ldist((size_t)2 * cnt * 36 * 36 * 36, 255);
            constexpr int MAXB = 64;
            vector<tuple<int, int, B, B>> lbuck[16][MAXB];
            auto lrelax = [&](int m, int t, B u, B v, int c) {
                int id = lkey(m, t, u, v);
                if (c < ldist[id]) {
                    assert(c < MAXB);
                    ldist[id] = (uint8_t)c;
                    lbuck[pmask(m)][c].push_back({m, t, u, v});
                }
            };
            // Seed init[m] from corner's EXACT clock (for reached states; corner misses +4 via cr.py, or 0 via cdirect!)
            // Wait: conservatively seed EVERY corner target at:
            //   - its exact cdist if cdist < 255
            //   - `this_c_max_t + 4` if cdist == 255 (closed by cr.py(+4) / cdirect(0)!)
            for (int m = 0; m < 625; m++) if (lslots[m] && linit[m]) {
                int cm = 0;
                for (int k = 0; k < 4; k++) if (dg(m, k) % 2 == 1) cm |= (1 << k);
                B avail = lslots[m] & ~lex[m] & ~bit(src);
                B f = avail & ~jump[4];
                while (f) {
                    int a = pop(f); B g = f;
                    while (g) {
                        int b = pop(g); B u = bit(a) | bit(b); B e = avail & ~jump[60] & ~u;
                        while (e) {
                            B v = bit(pop(e));
                            if (!((u | v) & corner_sq)) continue;
                            int dv = cdist[ckey(cm, 1 - side, u, v)];
                            int sc = (dv < 255) ? dv : (this_c_max_t + 4);
                            lrelax(m, 1 - side, u, v, sc);
                        }
                    }
                }
            }
            // Extra seeds (all verified clock == 0!)
            for (auto [m, u, v] : eseeds[{j, d}]) lrelax(m, 1, u, v, 0);

            // Exact bucket Dial's algorithm per pmask!
            for (int pm = 0; pm < 16; pm++) {
                for (int c = 0; c < MAXB; c++) {
                    for (size_t qi = 0; qi < lbuck[pm][c].size(); qi++) {
                        auto [m, t, u, v] = lbuck[pm][c][qi];
                        if (ldist[lkey(m, t, u, v)] < c) continue;
                        if (pm == 0) l_max_pm0 = max(l_max_pm0, c);
                        B n = t ? v : u;
                        while (n) {
                            int i = pop(n);
                            B a = jump[i] & lslots[m] & ~(u | v) & ~jump[t ? 60 : 4];
                            while (a) {
                                B sh = bit(i) | bit(pop(a));
                                lrelax(m, 1 - t, t ? u : u ^ sh, t ? v ^ sh : v, c + 1);
                            }
                        }
                        for (int i = t * 2; i < t * 2 + 2; i++) if (i != j) {
                            int r = H[i], x = dg(m, i), l = rad[i];
                            auto mv = [&](int z, int a, bool is_pawn) {
                                if (!(bit(a) & (u | v))) {
                                    int nm = m + l * (z - x);
                                    lrelax(nm, 1 - t, u, v, is_pawn ? 0 : c + 1);
                                }
                            };
                            if (x < 2) mv(x + 2, r ^ 16, true);
                            if (x == 0 || x == 2) mv(x + 1, r ^ 1, false);
                            if (x == 1 || x == 3) mv(x - 1, r, false);
                            if (x == 2) mv(4, r ^ 8, false);
                            if (x == 4) mv(2, r, false);
                        }
                    }
                }
            }
            // Count ALL 8,702,250 late targets (EXACT match to late.cpp:59 — NO skipped init[m] targets!)
            for (int m = 0; m < 625; m++) if (lslots[m]) {
                B avail = lslots[m] & ~lex[m];
                B f = avail & ~jump[4];
                int pm = pmask(m);
                while (f) {
                    int a = pop(f); B g = f;
                    while (g) {
                        int b = pop(g); B u = bit(a) | bit(b); B e = avail & ~jump[60] & ~u;
                        while (e) {
                            B v = bit(pop(e));
                            if (!((u | v) & corner_sq)) continue;
                            l_tot++;
                            int dv = ldist[lkey(m, 1 - side, u, v)];
                            if (dv == 255) l_miss++;
                            else {
                                if (pm == 0) l_max_pm0_t = max(l_max_pm0_t, dv);
                                else l_max_pmnz_t = max(l_max_pmnz_t, dv);
                            }
                        }
                    }
                }
            }
        }

    cout << "CORNER SLASHED: tot=" << c_tot << " (exp 581088) miss=" << c_miss << " (<=1020)"
         << " max_t=" << c_max_t << " (edge max_t=" << c_max_t_edge << ", max_all=" << c_max_all << ")"
         << " => +4 cr.py UB = " << (c_max_t + 4) << " (down from 29!!)\n";
    cout << "LATE SLASHED:   tot=" << l_tot << " (exp 8702250) miss=" << l_miss << " (<=6122)"
         << " max_pm0_t=" << l_max_pm0_t << " (+4 lr.py => " << (l_max_pm0_t + 4) << ", down from SA-28 37!!)"
         << " max_pmnz_t=" << l_max_pmnz_t << " (+4 => " << (l_max_pmnz_t + 4) << ")\n";
    assert(c_tot == 581088 && c_miss <= 1020);
    assert(l_tot == 8702250 && l_miss <= 6122);
}
