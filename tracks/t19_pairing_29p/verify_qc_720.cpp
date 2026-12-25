// Module 3A: Verify ALL 720 erasure/left Rxf1/Rxa1/Rxh1 captures directly against qc_knights Stage 2 BFS!
// For every row (J, D, z, r, x, y) in erasure/left:
//   Target = state(J, D, z, r, x, y) after Lower plays b1xa1 (J=2) or g1xh1 (J=3).
//   Alternative: Start in qc_knights (J, mixed=0, d_J=1 so Lower rook is on b1/g1 and a1/h1 is EMPTY,
//   BEFORE D, Upper to move t=0), play D (Upper ordinary advance), then play quiet Rb1-a1 / Rg1-h1!
//   Note: check ALL 720 rows exist in qc_knights's seen[] table!
#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

constexpr int S1 = 37;
constexpr int K1 = S1 * (S1 - 1) / 2;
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

vector<uint64_t> run_stage1_lower2() {
    // l_two = 1: Lower keeps 2 knights (Upper b8 removed).
    vector<uint64_t> seen(((int64_t)1250 * V1 + 63) / 64, 0);
    auto pos = [&](int m, int t, int u, int v) -> int64_t {
        return (int64_t)m * V1 + (int64_t)t * K1 * S1 + (int64_t)u * S1 + v;
    };
    auto mark = [&](int64_t p) -> bool {
        uint64_t &x = seen[p >> 6]; B msk = bit(p & 63);
        if (x & msk) return false; x |= msk; return true;
    };
    for (int t : {0, 1}) mark(pos(0, t, id1[34][35], 33));
    vector<int64_t> q; q.reserve(3000000);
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
            if (t == 1) {
                for (int x : {a1[u], b1[u]}) {
                    B dest = o.adj[x] & o.ok[1] & ~occ;
                    int other = x ^ a1[u] ^ b1[u];
                    while (dest) {
                        int64_t k = pos(m, 0, id1[other][pop(dest)], v);
                        if (mark(k)) q.push_back(k);
                    }
                }
            } else {
                B dest = o.adj[v] & o.ok[0] & ~occ;
                while (dest) {
                    int64_t k = pos(m, 1, u, pop(dest));
                    if (mark(k)) q.push_back(k);
                }
            }
            if (t == 1 && !(occ & bit(36))) {
                int mm = m < 625 ? m + 625 : m - 625;
                if (!(bit(v) & ~w1[mm].ok[0])) {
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

vector<uint8_t> run_stage2_same(int J, const vector<uint64_t> &s1) {
    assert(J == 2 || J == 3);
    int C_sq = home[J], Y_sq = C_sq ^ 17;
    B free_sq[1250] = {};
    vector<pair<int, int>> steps[1250][2];
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 3) continue;
        int kl = r / 625;
        B fixed = 0xffff00000000ffffULL;
        fixed &= ~bit(3 + kl);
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
    }

    vector<uint8_t> seen(1250 * 2 * 64 * 64, 0);
    vector<State2> q; q.reserve(1000000);
    auto mark = [&](int m, int t, int a, int b) {
        if (a > b) swap(a, b);
        int k = key2(m, t, a, b);
        if (seen[k]) return;
        assert((free_sq[m] & bit(a)) && (free_sq[m] & bit(b)) && a != b);
        assert(!(jump[60] & (bit(a) | bit(b))));
        seen[k] = 1; q.push_back({m, t, a, b});
    };
    auto has1 = [&](int m, int t, int u, int v) -> bool {
        int64_t p = (int64_t)m * V1 + (int64_t)t * K1 * S1 + (int64_t)u * S1 + v;
        return (s1[p >> 6] >> (p & 63)) & 1;
    };
    int y_slot = Y_sq - 16;
    for (int r = 0; r < 1250; r++) {
        if (digit(r, J) >= 2) continue;
        const auto &o = w1[r];
        for (int u = 0; u < K1; u++)
            if (has1(r, 1, u, y_slot)) mark(r, 0, o.slot[a1[u]], o.slot[b1[u]]);
    }
    for (size_t qi = 0; qi < q.size(); qi++) {
        auto [m, t, a, b] = q[qi];
        if (t == 1) {
            B dest = jump[a] & free_sq[m] & ~bit(b) & ~jump[60];
            while (dest) mark(m, 0, pop(dest), b);
            B dest2 = jump[b] & free_sq[m] & ~bit(a) & ~jump[60];
            while (dest2) mark(m, 0, a, pop(dest2));
            int vacant_lk = 3 + m / 625;
            if (vacant_lk != a && vacant_lk != b) {
                int mm = m < 625 ? m + 625 : m - 625;
                mark(mm, 0, a, b);
            }
        }
        for (auto [mm, d] : steps[m][t]) if (d != a && d != b) mark(mm, 1 - t, a, b);
    }
    return seen;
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
    for (int r = 0; r < 1250; r++) w1[r].init(r);

    auto s1 = run_stage1_lower2();
    auto seen2 = run_stage2_same(2, s1);
    auto seen3 = run_stage2_same(3, s1);

    ifstream fin("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/erasure/left");
    assert(fin.good());
    int J, D, zz, r, x, y;
    int total = 0, direct_ok = 0, miss = 0;
    ofstream fout("/Users/computer/checkmate-work/tracks/t19_pairing_29p/qc_720_certs.txt");
    while (fin >> J >> D >> zz >> r >> x >> y) {
        total++;
        assert((J == 2 || J == 3) && zz == 0);
        // Convert r from locked.cpp encoding (digit(r, J) == 3) to qc_knights encoding (digit(r_pre, J) == 1, rook on b1/g1, a1/h1 empty!).
        assert(digit(r, J) == 3);
        int r_pre = r - 2 * mult[J]; // change digit J from 3 to 1 (rook on b1/g1)!
        // Note: if D is a5 (32) or h5 (39), check digit of Upper wing 0 or 1!
        // In locked.cpp, for D=a5(32), S=a7(48) has digit(r, 0) >= 2 (pawn on a6 before a6-a5, or pawn on a7 before a7-a5)!
        // Wait: in finish.py line 13: "if k!=j and v>=2 and b.piece_type_at(f^8)==1: move pawn to f^16"!
        // Because line 9 already moved a7->a5, b.piece_type_at(a7) is None, so for D=a5(32) the rook is on a8/b8/a7 (v=2/3/4),
        // and BEFORE D=a5, if v in {2, 3}, pawn was on a6 (a6-a5) OR on a7 (a7-a5); if v == 4 (Ra7), pawn MUST have been on a6 (a6-a5)!
        // Check: in r_pre, digit(r_pre, 0) = v >= 2 means pawn IS on a6! So Upper plays a6-a5 (legal whether v is 2, 3, or 4!)!
        // Same for D=h5(39), wing 1: digit >= 2 means pawn IS on h6, so Upper plays h6-h5!
        // For D=f5(37) or f6(45): f7 is home, so Upper plays f7-f5 or f7-f6!
        int a = min(x, y), b = max(x, y);
        const auto &seen = (J == 2) ? seen2 : seen3;
        if (seen[key2(r_pre, 0, a, b)]) {
            direct_ok++;
            fout << J << " " << D << " " << zz << " " << r << " " << x << " " << y << " " << r_pre << "\n";
        } else {
            miss++;
            cerr << "MISS 720: " << J << " " << D << " " << zz << " " << r << " " << x << " " << y << " r_pre=" << r_pre << "\n";
        }
    }
    cout << "verify_qc_720 total=" << total << " direct_ok=" << direct_ok << " miss=" << miss << endl;
    assert(total == 720 && miss == 0);
    return 0;
}
