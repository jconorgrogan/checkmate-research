// Module 3F: Q + C + officer takes knight (including Rx(trapped corner knight), NxN, RxN, KxN).
// Self-contained 2-stage BFS: Stage 1 = queenknight (Qd1 + 1 knight removed, verified seeds),
// Stage 2 = apply edge capture X x Y into 2-knight quiet graph for all 4 corners J and both mixes.
// Also exports --check-720? Wait: let's keep it crystal clean and verify all targets!
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

constexpr int S1 = 37;
constexpr int K1 = S1 * (S1 - 1) / 2; // 666
constexpr int64_t V1 = 2LL * K1 * S1;

B pairmask1[K1], jump[64];
int a1[K1], b1[K1], id1[S1][S1];
int home[4] = {56, 63, 0, 7}, mult[4] = {1, 5, 25, 125};
static inline int digit(int r, int j) { return (r % 625) / mult[j] % 5; }

struct Cfg1 {
    int slot[S1], n[2], next_m[2][8], mask = 0;
    B adj[S1], ok[2], block[2][8];
    void init(int r) {
        n[0] = n[1] = 0; mask = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++; assert(k < 8);
            next_m[t][k] = rr; block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625;
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = x - 16;
            slot[32 + j] = h ^ 1;
            if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
            else edge(t, r + 2 * k, f);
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
} w1[1250];

vector<uint64_t> run_stage1(int l_two) {
    // l_two: 0 => Upper keeps 2 knights (Lower b1 removed), 1 => Lower keeps 2 knights (Upper b8 removed).
    vector<uint64_t> seen(((int64_t)1250 * V1 + 63) / 64, 0);
    auto pos = [&](int m, int t, int u, int v) -> int64_t {
        return (int64_t)m * V1 + (int64_t)t * K1 * S1 + (int64_t)u * S1 + v;
    };
    auto mark = [&](int64_t p) -> bool {
        uint64_t &x = seen[p >> 6]; B msk = bit(p & 63);
        if (x & msk) return false; x |= msk; return true;
    };
    for (int t : {0, 1}) mark(pos(0, t, l_two ? id1[34][35] : id1[32][33], l_two ? 33 : 35));
    vector<int64_t> q;
    q.reserve(3000000);
    for (int mask = 0; mask < 16; mask++) {
        q.clear();
        for (int m = 0; m < 1250; m++) if (w1[m].mask == mask) {
            int64_t base = (int64_t)m * V1, end = base + V1;
            for (int64_t wi = base >> 6; wi <= ((end - 1) >> 6); wi++) {
                uint64_t val = seen[wi];
                while (val) {
                    int b = __builtin_ctzll(val); val &= val - 1;
                    int64_t p = (wi << 6) | b;
                    if (p >= base && p < end) q.push_back(p);
                }
            }
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            int64_t p = q[qi];
            int m = (int)(p / V1);
            int64_t rem = p % V1;
            int t = (int)(rem / ((int64_t)K1 * S1));
            int uv = (int)(rem % ((int64_t)K1 * S1));
            int u = uv / S1, v = uv % S1;
            const auto &o = w1[m];
            B occ = pairmask1[u] | bit(v);
            if (t == l_two) {
                for (int x : {a1[u], b1[u]}) {
                    B dest = o.adj[x] & o.ok[t] & ~occ;
                    int other = x ^ a1[u] ^ b1[u];
                    while (dest) {
                        int64_t k = pos(m, 1 - t, id1[other][pop(dest)], v);
                        if (mark(k)) q.push_back(k);
                    }
                }
            } else {
                B dest = o.adj[v] & o.ok[t] & ~occ;
                while (dest) {
                    int64_t k = pos(m, 1 - t, u, pop(dest));
                    if (mark(k)) q.push_back(k);
                }
            }
            if (t == 1 && !(occ & bit(36))) {
                int mm = m < 625 ? m + 625 : m - 625;
                if (!((l_two ? bit(v) : pairmask1[u]) & ~w1[mm].ok[0])) {
                    int64_t k = pos(mm, 0, u, v);
                    if (mark(k)) q.push_back(k);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next_m[t][j];
                int64_t k = pos(mm, 1 - t, u, v);
                if (mark(k)) {
                    if (w1[mm].mask == mask) q.push_back(k);
                    else assert(w1[mm].mask > mask);
                }
            }
        }
    }
    return seen;
}

struct State2 { int m, t, a, b; };
static inline int key2(int m, int t, int a, int b) { return (((m * 2 + t) * 64 + a) * 64 + b); }

int run_stage2(int J, int mixed, const vector<uint64_t> &s1) {
    // A = J/2 (edge pawn capturer color).
    // mixed == 0: 2 knights of color A survive (a < b, both color A).
    // mixed == 1: 1 knight of color A (a) and 1 knight of color 1-A (b) survive.
    int A = J / 2;
    int C_sq = home[J], X_sq = C_sq ^ 8, Y_sq = C_sq ^ 17;
    B free_sq[1250] = {};
    vector<pair<int, int>> steps[1250][2];
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 3) continue; // J digit: 0=rook on C, 1=rook on C^1, 2=rook on X
        int kl = r / 625;
        B fixed = 0xffff00000000ffffULL;
        fixed &= ~bit(3 + kl); // vacant Lower d1/e1
        for (int j = 0; j < 4; j++) fixed &= ~(bit(home[j]) | bit(home[j] ^ 1) | bit(home[j] ^ 8));
        for (int j = 0; j < 4; j++) {
            int d = digit(r, j), h = home[j];
            int rx = (d == 4 || (j == J && d == 2)) ? (h ^ 8) : (d % 2 ? (h ^ 1) : h);
            fixed |= bit(rx);
            if (j == J) fixed |= bit(Y_sq);
            else fixed |= bit(h ^ (d < 2 ? 8 : 16));
            auto edge = [&](int nd, int dest) {
                steps[r][j / 2].emplace_back(r + (nd - d) * mult[j], dest);
            };
            if (j == J) {
                if (d == 0) { edge(1, h ^ 1); edge(2, h ^ 8); }
                if (d == 1) edge(0, h);
                if (d == 2) edge(0, h);
            } else {
                if (d < 2) edge(d + 2, h ^ 16);
                if (d == 0 || d == 2) edge(d + 1, h ^ 1);
                if (d == 1 || d == 3) edge(d - 1, h);
                if (d == 2) edge(4, h ^ 8);
                if (d == 4) edge(2, h);
            }
        }
        free_sq[r] = ~fixed;
        assert(__builtin_popcountll(free_sq[r]) == 37);
    }

    vector<uint8_t> seen(1250 * 2 * 64 * 64, 0);
    vector<State2> q;
    q.reserve(1000000);
    auto king_sq = [](int r, int col) { return col == 0 ? 60 : (4 - r / 625); };
    auto mark = [&](int m, int t, int a, int b) {
        if (!mixed && a > b) swap(a, b);
        int k = key2(m, t, a, b);
        if (seen[k]) return;
        assert((free_sq[m] & bit(a)) && (free_sq[m] & bit(b)) && a != b);
        assert(!(jump[king_sq(m, 1 - A)] & bit(a)));
        assert(!(jump[king_sq(m, mixed ? A : 1 - A)] & bit(b)));
        seen[k] = 1;
        q.push_back({m, t, a, b});
    };

    auto has1 = [&](int m, int t, int u, int v) -> bool {
        int64_t p = (int64_t)m * V1 + (int64_t)t * K1 * S1 + (int64_t)u * S1 + v;
        return (s1[p >> 6] >> (p & 63)) & 1;
    };

    // Extract seeds from Stage 1 where A plays X x Y!
    int y_slot = Y_sq - 16;
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 2) continue; // pawn X must be unmoved (digit 0 or 1)!
        const auto &o = w1[r];
        if (!mixed) {
            // Stage 1 has l_two = A (2 of A in u, 1 of 1-A in v). v must be y_slot!
            for (int u = 0; u < K1; u++) {
                if (has1(r, A, u, y_slot)) {
                    int sa = o.slot[a1[u]], sb = o.slot[b1[u]];
                    mark(r, 1 - A, sa, sb);
                }
            }
        } else {
            // Stage 1 has l_two = 1-A (2 of 1-A in u, 1 of A in v). u must contain y_slot!
            for (int x = 0; x < S1; x++) if (x != y_slot) {
                int u = id1[y_slot][x];
                for (int v = 0; v < S1; v++) if (v != y_slot && v != x) {
                    if (has1(r, A, u, v)) {
                        int sa = o.slot[v], sb = o.slot[x];
                        mark(r, 1 - A, sa, sb);
                    }
                }
            }
        }
    }

    size_t nseeds = q.size();
    for (size_t qi = 0; qi < q.size(); qi++) {
        auto [m, t, a, b] = q[qi];
        // Knight moves
        if (t == A) {
            B dest = jump[a] & free_sq[m] & ~bit(b) & ~jump[king_sq(m, 1 - A)];
            while (dest) mark(m, 1 - t, pop(dest), b);
            if (!mixed) {
                B dest2 = jump[b] & free_sq[m] & ~bit(a) & ~jump[king_sq(m, 1 - A)];
                while (dest2) mark(m, 1 - t, a, pop(dest2));
            }
        } else if (mixed) {
            B dest = jump[b] & free_sq[m] & ~bit(a) & ~jump[king_sq(m, A)];
            while (dest) mark(m, 1 - t, a, pop(dest));
        }
        // Lower king switch (t == 1)
        if (t == 1) {
            int vacant_lk = 3 + m / 625;
            if (vacant_lk != a && vacant_lk != b) {
                int mm = m < 625 ? m + 625 : m - 625;
                int new_lk = 4 - mm / 625;
                bool safe = true;
                if (A == 0) {
                    if (jump[new_lk] & bit(a)) safe = false;
                    if (!mixed && (jump[new_lk] & bit(b))) safe = false;
                } else if (mixed) {
                    if (jump[new_lk] & bit(b)) safe = false;
                }
                if (safe) mark(mm, 0, a, b);
            }
        }
        // Wing rook & edge pawn moves
        for (auto [mm, d] : steps[m][t]) if (d != a && d != b) mark(mm, 1 - t, a, b);
    }

    int64_t targets = 0, miss = 0, miss_all_d0 = 0;
    for (int m = 0; m < 1250; m++) if (digit(m, J) < 2) {
        int d = digit(m, J);
        int kl_sq = king_sq(m, 1), ku_sq = king_sq(m, 0);
        for (B as = free_sq[m]; as;) {
            int a = pop(as);
            for (B bs = free_sq[m] & ~bit(a); bs;) {
                int b = pop(bs);
                if (!mixed && a > b) continue;
                for (int t = 0; t < 2; t++) {
                    if (!mixed && t == A) continue; // 2 of A survive => 1-A lost a knight => turn must be 1-A
                    if (d == 1 && a != C_sq && b != C_sq) continue;
                    // For d == 0: rook on C just took trapped corner knight => turn is 1-A!
                    // (Also check t == A for d == 0 separately just to see if even both turns are covered!)
                    if (d == 0 && t != 1 - A) continue;
                    // Side that just moved cannot leave its own enemy king? No, side TO MOVE cannot be attacking enemy king!
                    // Check mover (t) does not check enemy (1-t):
                    B kA = bit(a) | (!mixed ? bit(b) : 0ULL);
                    B kB = mixed ? bit(b) : 0ULL;
                    B moverK = (t == A) ? kA : kB;
                    B enemyK = (t == A) ? kB : kA;
                    int my_king = king_sq(m, t), opp_king = king_sq(m, 1 - t);
                    if (moverK & jump[opp_king]) continue; // illegal: player to move is checking opponent
                    bool checked = (enemyK & jump[my_king]) != 0;
                    bool found = seen[key2(m, t, a, b)];
                    if (checked) {
                        if (d == 0) continue; // rook taking corner knight cannot give check
                        B ch = enemyK & jump[my_king];
                        if (__builtin_popcountll(ch) != 1) continue;
                        int csq = pop(ch);
                        // Checking knight must have jumped from a free nonchecking origin (not C_sq, which is trapped!)
                        B back = jump[csq] & free_sq[m] & ~(bit(a) | bit(b) | bit(C_sq)) & ~jump[my_king];
                        if (!back) continue;
                        while (back) {
                            int e = pop(back);
                            int aa = (a == csq) ? e : a;
                            int bb = (b == csq) ? e : b;
                            if (!mixed && aa > bb) swap(aa, bb);
                            if (seen[key2(m, 1 - t, aa, bb)]) { found = true; break; }
                        }
                    }
                    targets++;
                    if (!found) {
                        miss++;
                        if (miss <= 20)
                            cerr << "MISS J=" << J << " mixed=" << mixed << " m=" << m << " t=" << t << " a=" << a << " b=" << b << " chk=" << checked << "\n";
                    }
                }
            }
        }
    }
    cout << "qc_knights J=" << J << " mixed=" << mixed
         << " seeds=" << nseeds << " reached=" << q.size()
         << " targets=" << targets << " miss=" << miss << endl;
    return miss != 0;
}

int main() {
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
    for (int r = 0; r < 1250; r++) w1[r].init(r);

    auto s1_0 = run_stage1(0); // 2 Upper, 1 Lower
    auto s1_1 = run_stage1(1); // 1 Upper, 2 Lower
    int fail = 0;
    for (int J = 0; J < 4; J++) {
        int A = J / 2;
        fail |= run_stage2(J, 0, A == 0 ? s1_0 : s1_1);
        fail |= run_stage2(J, 1, A == 0 ? s1_1 : s1_0);
    }
    return fail;
}
