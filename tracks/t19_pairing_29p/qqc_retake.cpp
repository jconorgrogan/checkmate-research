// Module 5D: Q + Q + C + knight (trapped or free) takes displaced pawn on Y (J in {0:a8, 1:h8}; a1/h1 by J).
// Seeded from verified 4-piece removal histories (Qd1, Qd8, a7/h7, Ng1) in verified_seeds.txt.
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

constexpr int S = 39;
constexpr int K = S * (S - 1) / 2; // 741
constexpr int64_t V = 2LL * K * S; // 57,798

B pairmask[K], jump[64];
int a_idx[K], b_idx[K], id[S][S];
int home[4] = {56, 63, 0, 7}, mult[4] = {1, 5, 25, 125};
int indexof[2500], raw[2500], M = 0;
int J, C_sq, X_sq, Y_sq;

static inline int digit(int r, int j) { return (r % 625) / mult[j] % 5; }
static inline int64_t pos(int m, int t, int u, int v) {
    return (int64_t)m * V + (int64_t)t * K * S + (int64_t)u * S + v;
}

struct Config {
    int slot[S], n[2], next_m[2][8], mask = 0;
    int kl, ku;
    B adj[S], ok[2], block[2][8];
    void init(int r) {
        int kstate = r / 625;
        kl = kstate & 1; ku = (kstate >> 1) & 1;
        n[0] = n[1] = 0; mask = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++; assert(k < 8 && indexof[rr] >= 0);
            next_m[t][k] = indexof[rr]; block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + kl;
        slot[37] = 59 + ku;
        slot[38] = X_sq;
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = (j == J) ? 38 : (x - 16);
            slot[32 + j] = h ^ 1;
            if (j == J) assert(v >= 2);
            else if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; }
            else if (x != Y_sq) edge(t, r + 2 * k, f);
            if (v == 0 || v == 2) edge(t, r + k, 32 + j);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
            if (v == 2) edge(t, r + 2 * k, f);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
        }
        B dist = 0;
        for (int i = 0; i < S; i++) { dist |= bit(slot[i]); adj[i] = 0; }
        assert(__builtin_popcountll(dist) == S);
        ok[0] = ok[1] = 0;
        int lk = 4 - kl, uk = 60 - ku;
        for (int i = 0; i < S; i++) {
            for (int j = 0; j < S; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            if (!(jump[lk] & bit(slot[i]))) ok[0] |= bit(i);
            if (!(jump[uk] & bit(slot[i]))) ok[1] |= bit(i);
        }
    }
} w[2500];

int main(int argc, char **argv) {
    assert(argc == 2);
    J = atoi(argv[1]);
    assert(J == 0 || J == 1); // Upper corner a8 or h8 (Lower by J)
    C_sq = home[J]; X_sq = C_sq ^ 8; Y_sq = C_sq ^ 17;

    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < S; i++)
        for (int j = i + 1; j < S; j++) {
            id[i][j] = id[j][i] = z;
            pairmask[z] = bit(i) | bit(j);
            a_idx[z] = i; b_idx[z++] = j;
        }
    assert(z == K);
    fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 2500; r++)
        if (digit(r, J) >= 2) { indexof[r] = M; raw[M++] = r; }
    assert(M == 1500);
    for (int m = 0; m < M; m++) w[m].init(raw[m]);

    vector<uint64_t> seen(((int64_t)M * V + 63) / 64, 0);
    auto mark = [&](int64_t p) -> bool {
        uint64_t &x = seen[p >> 6]; B msk = bit(p & 63);
        if (x & msk) return false; x |= msk; return true;
    };
    auto has = [&](int64_t p) -> bool { return (seen[p >> 6] >> (p & 63)) & 1; };

    // Verified 4-piece removal (Qd1, Qd8, X, Ng1): U at (32, 33), L at 34(b1), both turns!
    for (int t : {0, 1}) mark(pos(0, t, id[32][33], 34));

    int64_t total = 0;
    vector<int64_t> q;
    q.reserve(5000000);
    for (int mask = 0; mask < 16; mask++) {
        q.clear();
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V, end = base + V;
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
            int m = (int)(p / V);
            int64_t rem = p % V;
            int t = (int)(rem / ((int64_t)K * S));
            int uv = (int)(rem % ((int64_t)K * S));
            int u = uv / S, v = uv % S;
            total++;
            const auto &o = w[m];
            B occ = pairmask[u] | bit(v);
            if (t == 0) {
                for (int x : {a_idx[u], b_idx[u]}) {
                    B dest = o.adj[x] & o.ok[0] & ~occ;
                    int other = x ^ a_idx[u] ^ b_idx[u];
                    while (dest) {
                        int64_t k = pos(m, 1, id[other][pop(dest)], v);
                        if (mark(k)) q.push_back(k);
                    }
                }
                if (!(occ & bit(37))) {
                    int r0 = raw[m];
                    int mm = indexof[(((r0 / 625) ^ 2) * 625) + (r0 % 625)];
                    if (!(bit(v) & ~w[mm].ok[1])) {
                        int64_t k = pos(mm, 1, u, v);
                        if (mark(k)) q.push_back(k);
                    }
                }
            } else {
                B dest = o.adj[v] & o.ok[1] & ~occ;
                while (dest) {
                    int64_t k = pos(m, 0, u, pop(dest));
                    if (mark(k)) q.push_back(k);
                }
                if (!(occ & bit(36))) {
                    int r0 = raw[m];
                    int mm = indexof[(((r0 / 625) ^ 1) * 625) + (r0 % 625)];
                    if (!(pairmask[u] & ~w[mm].ok[0])) {
                        int64_t k = pos(mm, 0, u, v);
                        if (mark(k)) q.push_back(k);
                    }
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
        int v = Y_sq - 16;
        for (int u = 0; u < K; u++) {
            B U = pairmask[u], L = bit(v);
            if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
            cand++;
            if (!has(pos(m, 0, u, v))) {
                bad++;
                if (bad <= 20) cerr << "MISS J=" << J << " r=" << raw[m] << "\n";
            }
        }
    }
    cout << "qqc_retake J=" << J << " reached=" << total << " cand=" << cand << " bad=" << bad << endl;
    return bad != 0;
}
