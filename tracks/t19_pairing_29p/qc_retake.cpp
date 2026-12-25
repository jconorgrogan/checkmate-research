// Module 3D: Q + C + knight (trapped or free) takes displaced pawn on Y.
// J in {0:a8, 1:h8, 2:a1, 3:h1}. Seeded from verified 3-piece removals in verified_seeds.txt.
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

constexpr int S = 38;
constexpr int K = S * (S - 1) / 2; // 703
constexpr int64_t V = 2LL * K * S;

B pairmask[K], jump[64];
int a_idx[K], b_idx[K], id[S][S];
int home[4] = {56, 63, 0, 7}, mult[4] = {1, 5, 25, 125};
int indexof[1250], raw[1250], M = 0;
int J, A, C_sq, X_sq, Y_sq;

static inline int digit(int r, int j) { return (r % 625) / mult[j] % 5; }
static inline int64_t pos(int m, int t, int u, int v) {
    return (int64_t)m * V + (int64_t)t * K * S + (int64_t)u * S + v;
}

struct Config {
    int slot[S], n[2], next_m[2][8], mask = 0;
    int kl;
    B adj[S], ok[2], block[2][8], land;
    void init(int r) {
        kl = r / 625;
        n[0] = n[1] = 0;
        mask = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++;
            assert(k < 8 && indexof[rr] >= 0);
            next_m[t][k] = indexof[rr];
            block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + kl;   // vacant Lower d1/e1
        slot[37] = X_sq;     // captured edge pawn home square
        land = bit(Y_sq - 16);
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = (j == J) ? 37 : (x - 16);
            slot[32 + j] = h ^ 1;
            if (j == J) {
                assert(v >= 2);
            } else if (v >= 2) {
                slot[f] = h ^ 8;
                mask |= (1 << j);
            } else if (x != Y_sq) {
                edge(t, r + 2 * k, f);
            }
            if (v == 0 || v == 2) edge(t, r + k, 32 + j);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
            if (v == 2) edge(t, r + 2 * k, f);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
        }
        B distinct = 0;
        for (int i = 0; i < S; i++) { distinct |= bit(slot[i]); adj[i] = 0; }
        assert(__builtin_popcountll(distinct) == S);
        ok[0] = ok[1] = 0;
        int lk = 4 - kl, uk = 60;
        for (int i = 0; i < S; i++) {
            for (int j = 0; j < S; j++)
                if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            if (!(jump[lk] & bit(slot[i]))) ok[0] |= bit(i);
            if (!(jump[uk] & bit(slot[i]))) ok[1] |= bit(i);
        }
    }
} w[1250];

int main(int argc, char **argv) {
    assert(argc == 2);
    J = atoi(argv[1]);
    assert(J >= 0 && J < 4);
    A = J / 2; // 0 = Upper pawn, 1 = Lower pawn
    C_sq = home[J];
    X_sq = C_sq ^ 8;
    Y_sq = C_sq ^ 17; // b6, g6, b3, g3

    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < S; i++)
        for (int j = i + 1; j < S; j++) {
            id[i][j] = id[j][i] = z;
            pairmask[z] = bit(i) | bit(j);
            a_idx[z] = i;
            b_idx[z++] = j;
        }
    assert(z == K);
    fill(indexof, indexof + 1250, -1);
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 2) { indexof[r] = M; raw[M++] = r; }
    }
    assert(M == 750);
    for (int m = 0; m < M; m++) w[m].init(raw[m]);

    vector<uint64_t> seen(((int64_t)M * V + 63) / 64, 0);
    auto mark = [&](int64_t p) -> bool {
        uint64_t &x = seen[p >> 6];
        B msk = bit(p & 63);
        if (x & msk) return false;
        x |= msk;
        return true;
    };
    auto has = [&](int64_t p) -> bool { return (seen[p >> 6] >> (p & 63)) & 1; };

    // Pair u is color A (2 knights); single v is color 1-A (1 knight).
    // Seed: verified 3-piece removal:
    //   A==0: Qd1, X(a7/h7), Ng1 missing => U at (32,33), L at 34(b1).
    //   A==1: Qd1, X(a2/h2), Nb8 missing => L at (34,35), U at 33(g8).
    int init_u = (A == 0) ? id[32][33] : id[34][35];
    int init_v = (A == 0) ? 34 : 33;
    for (int t : {0, 1}) mark(pos(0, t, init_u, init_v));

    int64_t total = 0;
    vector<int64_t> q;
    q.reserve(3000000);
    for (int mask = 0; mask < 16; mask++) {
        q.clear();
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V, end = base + V;
            for (int64_t w_i = base >> 6; w_i <= ((end - 1) >> 6); w_i++) {
                uint64_t val = seen[w_i];
                while (val) {
                    int b = __builtin_ctzll(val); val &= val - 1;
                    int64_t p = (w_i << 6) | b;
                    if (p >= base && p < end) q.push_back(p);
                }
            }
        }
        for (size_t qi = 0; qi < q.size(); qi++) {
            int64_t p = q[qi];
            int m = (int)(p / V);
            int64_t rem = p % V;
            int t = (int)(rem / ((int64_t)K * S));
            int uv = (int)(rem % ((int64_t)K * S));
            int u = uv / S, v = uv % S;
            total++;
            const auto &o = w[m];
            B occ = pairmask[u] | bit(v);
            if (t == A) {
                for (int x : {a_idx[u], b_idx[u]}) {
                    B dest = o.adj[x] & o.ok[t] & ~occ;
                    int other = x ^ a_idx[u] ^ b_idx[u];
                    while (dest) {
                        int64_t k = pos(m, 1 - t, id[other][pop(dest)], v);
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
            // Lower king switch (t == 1)
            if (t == 1 && !(occ & bit(36))) {
                int r0 = raw[m];
                int mm = indexof[r0 < 625 ? r0 + 625 : r0 - 625];
                B U = (A == 0) ? pairmask[u] : bit(v);
                if (!(U & ~w[mm].ok[0])) {
                    int64_t k = pos(mm, 0, u, v);
                    if (mark(k)) q.push_back(k);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next_m[t][j];
                int64_t k = pos(mm, 1 - t, u, v);
                if (mark(k)) {
                    if (w[mm].mask == mask) q.push_back(k);
                    else assert(w[mm].mask > mask);
                }
            }
        }
    }

    int64_t cand = 0, bad = 0;
    for (int m = 0; m < M; m++) {
        const auto &o = w[m];
        int v = Y_sq - 16; // lone knight of color 1-A landed on Y_sq!
        for (int u = 0; u < K; u++) {
            B U = (A == 0) ? pairmask[u] : bit(v);
            B L = (A == 0) ? bit(v) : pairmask[u];
            if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
            cand++;
            if (!has(pos(m, A, u, v))) {
                bad++;
                if (bad <= 20) cerr << "MISS J=" << J << " r=" << raw[m] << "\n";
            }
        }
    }
    cout << "qc_retake J=" << J << " reached=" << total << " cand=" << cand << " bad=" << bad << endl;
    return bad != 0;
}
