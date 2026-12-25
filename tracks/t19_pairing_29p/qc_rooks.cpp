// Module 3G: Q + C + knight takes rook (all 4 corners J in {0..3} x all 4 rooks V in {0..3}, INCLUDING V==J!).
// Self-contained 2-stage BFS per victim rook V:
// Stage 1: bothrooks (Qd1 + rook V removed, verified seeds in bothrooks/seeds.txt),
// Stage 2: apply edge capture X x Y into 3-knight quiet graph for each corner J!
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

constexpr int S1 = 38;
constexpr int K1 = S1 * (S1 - 1) / 2; // 703
constexpr int64_t V1 = 2LL * K1 * K1;

B pairmask1[K1], jump[64];
int a1[K1], b1[K1], id1[S1][S1];
int home[4] = {56, 63, 0, 7}, mult[4] = {1, 5, 25, 125};
static inline int digit(int r, int j) { return (r % 625) / mult[j] % 5; }

struct Cfg1 {
    int slot[S1], n[2], next_m[2][8], mask = 0;
    B adj[S1], ok[2], block[2][8];
    void init(int r, int vic, const int *indexof) {
        n[0] = n[1] = 0; mask = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++; assert(k < 8 && indexof[rr] >= 0);
            next_m[t][k] = indexof[rr]; block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625;
        slot[37] = home[vic];
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = x - 16;
            slot[32 + j] = h ^ 1;
            if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
            else edge(t, r + 2 * k, f);
            if (j == vic) continue;
            if (v == 0 || v == 2) edge(t, r + k, 32 + j);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
            if (v == 2) edge(t, r + 2 * k, f);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
        }
        B dist = 0;
        for (int i = 0; i < S1; i++) { dist |= bit(slot[i]); adj[i] = 0; }
        assert(__builtin_popcountll(dist) == S1);
        ok[0] = ok[1] = 0;
        int lk = 4 - r / 625, uk = 60;
        for (int i = 0; i < S1; i++) {
            for (int j = 0; j < S1; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            if (!(jump[lk] & bit(slot[i]))) ok[0] |= bit(i);
            if (!(jump[uk] & bit(slot[i]))) ok[1] |= bit(i);
        }
    }
};

// Stage 2: 3 knights (2 of color A, 1 of color 1-A), Qd1 + rook vic missing, displaced pawn on Y_sq, X_sq empty.
// Slots: 38 slots! (Wait: 64 - (2 kings + 1 Q + 4 B + 3 R + 16 P) = 38 vacant squares!)
constexpr int S2 = 38;
constexpr int K2 = S2 * (S2 - 1) / 2; // 703
constexpr int64_t V2 = 2LL * K2 * S2;

struct Cfg2 {
    int slot[S2], n[2], next_m[2][8], mask = 0;
    B adj[S2], ok[2], block[2][8], land;
    int rev[64];
    void init(int r, int J, int vic, const int *indexof) {
        int C_sq = home[J], X_sq = C_sq ^ 8, Y_sq = C_sq ^ 17;
        n[0] = n[1] = 0; mask = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++; assert(k < 8 && indexof[rr] >= 0);
            next_m[t][k] = indexof[rr]; block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625;
        slot[37] = home[vic];
        slot[Y_sq - 16] = X_sq; // Y_sq has displaced pawn; X_sq is empty!
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = (j == J) ? (Y_sq - 16) : (x - 16);
            slot[32 + j] = h ^ 1;
            if (j == J) {
                // pawn X moved to Y_sq (always v in {0, 1, 2} if j!=vic, or v==0 if j==vic!)
                if (j == vic) {
                    // Rook vic==J is missing! Possible capture square was C^1 (and C, X if not trapped, here C^1!).
                    land = bit(32 + j) | bit(37) | bit(f);
                    continue;
                }
                if (v == 0) { edge(t, r + k, 32 + j); edge(t, r + 2 * k, f); }
                if (v == 1) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
                if (v == 2) { slot[f] = h; edge(t, r - 2 * k, f); }
            } else {
                if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
                else if (x != Y_sq) edge(t, r + 2 * k, f);
                if (j == vic) {
                    land = bit(37) | bit(32 + j);
                    if (v >= 2) land |= bit(f);
                    continue;
                }
                if (v == 0 || v == 2) edge(t, r + k, 32 + j);
                if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
                if (v == 2) edge(t, r + 2 * k, f);
                if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
            }
        }
        fill(rev, rev + 64, -1);
        B dist = 0;
        for (int i = 0; i < S2; i++) { dist |= bit(slot[i]); rev[slot[i]] = i; adj[i] = 0; }
        assert(__builtin_popcountll(dist) == S2);
        ok[0] = ok[1] = 0;
        int lk = 4 - r / 625, uk = 60;
        for (int i = 0; i < S2; i++) {
            for (int j = 0; j < S2; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            if (!(jump[lk] & bit(slot[i]))) ok[0] |= bit(i);
            if (!(jump[uk] & bit(slot[i]))) ok[1] |= bit(i);
        }
    }
};

int run_for_victim(int vic) {
    // Stage 1: bothrooks for victim rook `vic`
    int idx1[1250], raw1[1250], M1 = 0;
    fill(idx1, idx1 + 1250, -1);
    for (int r = 0; r < 1250; r++)
        if (digit(r, vic) == 0 || digit(r, vic) == 2) { idx1[r] = M1; raw1[M1++] = r; }
    assert(M1 == 500);
    vector<Cfg1> w1(M1);
    for (int m = 0; m < M1; m++) w1[m].init(raw1[m], vic, idx1);

    vector<uint64_t> seen1(((int64_t)M1 * V1 + 63) / 64, 0);
    auto pos1 = [&](int m, int t, int u, int v) -> int64_t {
        return (int64_t)m * V1 + (int64_t)t * K1 * K1 + (int64_t)u * K1 + v;
    };
    auto mark1 = [&](int64_t p) -> bool {
        uint64_t &x = seen1[p >> 6]; B msk = bit(p & 63);
        if (x & msk) return false; x |= msk; return true;
    };
    for (int t : {0, 1}) mark1(pos1(0, t, id1[32][33], id1[34][35]));

    vector<int64_t> q1;
    q1.reserve(10000000);
    for (int mask = 0; mask < 16; mask++) {
        q1.clear();
        for (int m = 0; m < M1; m++) if (w1[m].mask == mask) {
            int64_t base = (int64_t)m * V1, end = base + V1;
            for (int64_t wi = base >> 6; wi <= ((end - 1) >> 6); wi++) {
                uint64_t val = seen1[wi];
                while (val) {
                    int b = __builtin_ctzll(val); val &= val - 1;
                    int64_t p = (wi << 6) | b;
                    if (p >= base && p < end) q1.push_back(p);
                }
            }
        }
        for (size_t qi = 0; qi < q1.size(); qi++) {
            int64_t p = q1[qi];
            int m = (int)(p / V1);
            int64_t rem = p % V1;
            int t = (int)(rem / ((int64_t)K1 * K1));
            int uv = (int)(rem % ((int64_t)K1 * K1));
            int u = uv / K1, v = uv % K1;
            const auto &o = w1[m];
            B occ = pairmask1[u] | pairmask1[v];
            int y = t ? v : u;
            for (int x : {a1[y], b1[y]}) {
                B dest = o.adj[x] & o.ok[t] & ~occ;
                int other = x ^ a1[y] ^ b1[y];
                while (dest) {
                    int j = id1[other][pop(dest)];
                    int64_t k = t ? pos1(m, 0, u, j) : pos1(m, 1, j, v);
                    if (mark1(k)) q1.push_back(k);
                }
            }
            if (t == 1 && !(occ & bit(36))) {
                int r0 = raw1[m];
                int mm = idx1[r0 < 625 ? r0 + 625 : r0 - 625];
                if (!(pairmask1[u] & ~w1[mm].ok[0])) {
                    int64_t k = pos1(mm, 0, u, v);
                    if (mark1(k)) q1.push_back(k);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next_m[t][j];
                int64_t k = pos1(mm, 1 - t, u, v);
                if (mark1(k)) {
                    if (w1[mm].mask == mask) q1.push_back(k);
                    else assert(w1[mm].mask > mask);
                }
            }
        }
    }

    int fail = 0;
    for (int J = 0; J < 4; J++) {
        int A = J / 2;
        int C_sq = home[J], Y_sq = C_sq ^ 17;
        int y_slot1 = Y_sq - 16;

        int idx2[1250], raw2[1250], M2 = 0;
        fill(idx2, idx2 + 1250, -1);
        for (int r = 0; r < 1250; r++) {
            bool ok = true;
            if (J == vic) {
                if (digit(r, J) != 0) ok = false;
            } else {
                if (digit(r, vic) != 0 && digit(r, vic) != 2) ok = false;
                if (digit(r, J) >= 3) ok = false;
            }
            if (ok) { idx2[r] = M2; raw2[M2++] = r; }
        }
        vector<Cfg2> w2(M2);
        for (int m = 0; m < M2; m++) w2[m].init(raw2[m], J, vic, idx2);

        vector<uint64_t> seen2(((int64_t)M2 * V2 + 63) / 64, 0);
        auto pos2 = [&](int m, int t, int u, int v) -> int64_t {
            return (int64_t)m * V2 + (int64_t)t * K2 * S2 + (int64_t)u * S2 + v;
        };
        auto mark2 = [&](int64_t p) -> bool {
            uint64_t &x = seen2[p >> 6]; B msk = bit(p & 63);
            if (x & msk) return false; x |= msk; return true;
        };
        auto has2 = [&](int64_t p) -> bool { return (seen2[p >> 6] >> (p & 63)) & 1; };

        // Seed Stage 2 from Stage 1 by playing X x Y!
        int64_t seeds2 = 0;
        for (int m1 = 0; m1 < M1; m1++) {
            int r = raw1[m1];
            if (digit(r, J) >= 2) continue; // pawn X must be home in Stage 1!
            int m2 = idx2[r];
            assert(m2 >= 0);
            const auto &o1 = w1[m1];
            const auto &o2 = w2[m2];
            // Need a (1-A)-knight on y_slot1 and turn == A!
            if (A == 0) {
                // Upper plays X x Y: Lower pair v must contain y_slot1!
                for (int x = 0; x < S1; x++) if (x != y_slot1) {
                    int v1 = id1[y_slot1][x];
                    int s_v = o2.rev[o1.slot[x]]; assert(s_v >= 0);
                    for (int u1 = 0; u1 < K1; u1++) {
                        int64_t p1 = pos1(m1, 0, u1, v1);
                        if ((seen1[p1 >> 6] >> (p1 & 63)) & 1) {
                            int s_a = o2.rev[o1.slot[a1[u1]]], s_b = o2.rev[o1.slot[b1[u1]]];
                            assert(s_a >= 0 && s_b >= 0);
                            if (mark2(pos2(m2, 1, id1[s_a][s_b], s_v))) seeds2++;
                        }
                    }
                }
            } else {
                // Lower plays X x Y: Upper pair u must contain y_slot1!
                for (int x = 0; x < S1; x++) if (x != y_slot1) {
                    int u1 = id1[y_slot1][x];
                    int s_v = o2.rev[o1.slot[x]]; assert(s_v >= 0);
                    for (int v1 = 0; v1 < K1; v1++) {
                        int64_t p1 = pos1(m1, 1, u1, v1);
                        if ((seen1[p1 >> 6] >> (p1 & 63)) & 1) {
                            int s_a = o2.rev[o1.slot[a1[v1]]], s_b = o2.rev[o1.slot[b1[v1]]];
                            assert(s_a >= 0 && s_b >= 0);
                            if (mark2(pos2(m2, 0, id1[s_a][s_b], s_v))) seeds2++;
                        }
                    }
                }
            }
        }

        // Propagate Stage 2 BFS
        int64_t total2 = 0;
        vector<int64_t> q2;
        q2.reserve(3000000);
        for (int mask = 0; mask < 16; mask++) {
            q2.clear();
            for (int m = 0; m < M2; m++) if (w2[m].mask == mask) {
                int64_t base = (int64_t)m * V2, end = base + V2;
                for (int64_t wi = base >> 6; wi <= ((end - 1) >> 6); wi++) {
                    uint64_t val = seen2[wi];
                    while (val) {
                        int b = __builtin_ctzll(val); val &= val - 1;
                        int64_t p = (wi << 6) | b;
                        if (p >= base && p < end) q2.push_back(p);
                    }
                }
            }
            for (size_t qi = 0; qi < q2.size(); qi++) {
                int64_t p = q2[qi];
                int m = (int)(p / V2);
                int64_t rem = p % V2;
                int t = (int)(rem / ((int64_t)K2 * S2));
                int uv = (int)(rem % ((int64_t)K2 * S2));
                int u = uv / S2, v = uv % S2;
                total2++;
                const auto &o = w2[m];
                B occ = pairmask1[u] | bit(v);
                if (t == A) {
                    for (int x : {a1[u], b1[u]}) {
                        B dest = o.adj[x] & o.ok[t] & ~occ;
                        int other = x ^ a1[u] ^ b1[u];
                        while (dest) {
                            int64_t k = pos2(m, 1 - t, id1[other][pop(dest)], v);
                            if (mark2(k)) q2.push_back(k);
                        }
                    }
                } else {
                    B dest = o.adj[v] & o.ok[t] & ~occ;
                    while (dest) {
                        int64_t k = pos2(m, 1 - t, u, pop(dest));
                        if (mark2(k)) q2.push_back(k);
                    }
                }
                if (t == 1 && !(occ & bit(36))) {
                    int r0 = raw2[m];
                    int mm = idx2[r0 < 625 ? r0 + 625 : r0 - 625];
                    B U = (A == 0) ? pairmask1[u] : bit(v);
                    if (!(U & ~w2[mm].ok[0])) {
                        int64_t k = pos2(mm, 0, u, v);
                        if (mark2(k)) q2.push_back(k);
                    }
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next_m[t][j];
                    int64_t k = pos2(mm, 1 - t, u, v);
                    if (mark2(k)) {
                        if (w2[mm].mask == mask) q2.push_back(k);
                        else assert(w2[mm].mask > mask);
                    }
                }
            }
        }

        // Check targets:
        // Corner knight is on C_sq (either one of u or v); if J != vic, digit(r, J) == 1 (rook on C^1);
        // attacker = 1 - vic/2 has a knight on o.land (for J == vic, specifically on C^1 = slot 32+J!) with an empty nonchecking origin (not C_sq!).
        int attacker = 1 - vic / 2;
        int64_t cand = 0, miss = 0;
        for (int m = 0; m < M2; m++) {
            int r = raw2[m];
            if (J != vic && digit(r, J) != 1) continue;
            const auto &o = w2[m];
            int c_slot = o.rev[C_sq]; assert(c_slot >= 0);
            B land_mask = (J == vic) ? bit(32 + J) : o.land;
            for (int u = 0; u < K2; u++) {
                B kA = pairmask1[u];
                if (kA & ~o.ok[A]) continue;
                for (int v = 0; v < S2; v++) {
                    B kB = bit(v);
                    if ((kA & kB) || (kB & ~o.ok[1 - A])) continue;
                    B occ = kA | kB;
                    if (!(occ & bit(c_slot))) continue; // trapped corner knight on C_sq!
                    B attK = (attacker == A) ? kA : kB;
                    B land = attK & land_mask;
                    if (!land) continue;
                    // Need a legal incoming nonchecking origin (and cannot come from trapped C_sq!)
                    B tmp = land;
                    bool has_origin = false;
                    while (tmp) {
                        int x = pop(tmp);
                        if (x == c_slot) continue;
                        if (o.adj[x] & o.ok[attacker] & ~occ & ~bit(c_slot)) { has_origin = true; break; }
                    }
                    if (!has_origin) continue;
                    cand++;
                    if (!has2(pos2(m, 1 - attacker, u, v))) {
                        miss++;
                        if (miss <= 20) cerr << "MISS vic=" << vic << " J=" << J << " r=" << r << "\n";
                    }
                }
            }
        }
        cout << "qc_rooks vic=" << vic << " J=" << J << " seeds=" << seeds2
             << " reached=" << total2 << " cand=" << cand << " miss=" << miss << endl;
        if (miss != 0) fail = 1;
    }
    return fail;
}

int main(int argc, char **argv) {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < S1; i++)
        for (int j = i + 1; j < S1; j++) {
            id1[i][j] = id1[j][i] = z;
            pairmask1[z] = bit(i) | bit(j);
            a1[z] = i; b1[z++] = j;
        }
    assert(z == K1);
    if (argc == 2) return run_for_victim(atoi(argv[1]));
    int fail = 0;
    for (int v = 0; v < 4; v++) fail |= run_for_victim(v);
    return fail;
}
