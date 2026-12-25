// Module 2E: Q + Q + Upper pawn takes Lower knight (16 Upper diagonals; Lower by J).
// Also handles --wide mode (for b5/g5 with a6/h6 occupied, covering displaced pawn advance in Q+Q+C).
// Seeded from Checkmate-30's proven qxp.cpp / wide.cpp by playing Nxd8 (restoring Qd8) or Nxd1 (restoring Qd1).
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
int indexof[2500], raw[2500], M = 0;
int d_sq, s_sq, org_sq;
bool wide_mode = false;

static inline int digit(int r, int j) { return (r % 625) / mult[j] % 5; }
static inline int64_t pos(int m, int t, int u, int v) {
    return (int64_t)m * V + (int64_t)t * K * S + (int64_t)u * S + v;
}

struct Config {
    int slot[S], n[2], next_m[2][8], mask = 0;
    int kl, ku;
    B adj[S], ok[2], block[2][8], land;
    void init(int r) {
        int kstate = r / 625;
        kl = kstate & 1;
        ku = (kstate >> 1) & 1;
        n[0] = n[1] = 0;
        mask = 0;
        auto edge = [&](int t, int rr, int x) {
            int k = n[t]++;
            assert(k < 8 && indexof[rr] >= 0);
            next_m[t][k] = indexof[rr];
            block[t][k] = bit(x);
        };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + kl;
        slot[37] = 59 + ku;
        slot[d_sq - 16] = s_sq; // d_sq occupied by capturing pawn; s_sq is vacant!
        land = bit(d_sq - 16);
        if (abs(d_sq - s_sq) > 10) land = bit((s_sq - 8) - 16); // advanced Upper edge: org_sq = a6/h6
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2;
            int f = ((h ^ 8) == s_sq) ? (d_sq - 16) : (x - 16);
            slot[32 + j] = h ^ 1;
            if ((h ^ 8) == s_sq) {
                assert(v >= 2);
            } else if (v >= 2) {
                slot[f] = h ^ 8;
                mask |= (1 << j);
            } else if (x != d_sq) {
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
        int lk = 4 - kl, uk = 60 - ku;
        for (int i = 0; i < S; i++) {
            for (int j = 0; j < S; j++)
                if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            if (!(jump[lk] & bit(slot[i]))) ok[0] |= bit(i);
            if (!(jump[uk] & bit(slot[i]))) ok[1] |= bit(i);
        }
    }
    B board(int u) const { return bit(slot[a_idx[u]]) | bit(slot[b_idx[u]]); }
} w[2500];

int main(int argc, char **argv) {
    assert(argc == 3 || argc == 4);
    d_sq = atoi(argv[1]);
    s_sq = atoi(argv[2]);
    if (argc == 4 && string(argv[3]) == "--wide") wide_mode = true;
    assert(d_sq >= 32 && d_sq < 48); // Upper pawn captures Lower knight on rank 5 or 6
    org_sq = (abs(d_sq - s_sq) > 10) ? (s_sq - 8) : s_sq;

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
    fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 2500; r++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            if ((home[j] ^ 8) == s_sq && digit(r, j) < 2) ok = false;
            if ((home[j] ^ 16) == d_sq && digit(r, j) >= 2) ok = false;
        }
        if (ok) { indexof[r] = M; raw[M++] = r; }
    }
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

    int64_t seeds = 0;
    // Seed 1: Restore Qd8 (ku == 0, Lower knight on d8 = slot 37), retract Lower knight to c6(42) or e6(44).
    // Before Nxd8, state is in erasure/qxp.cpp (or wide.cpp in wide_mode) with Lower to move (t=1)!
    // Note: in erasure/qxp.cpp, every state is paired EXCEPT when org_sq in {48, 55} (a7/h7) and a knight is on corner (56/63)!
    // Also require rook not on org_sq (digit != 4) for home edge captures, and org_sq empty (unless wide_mode)!
    for (int m = 0; m < M; m++) {
        const auto &o = w[m];
        int r = raw[m];
        if (o.ku != 0) continue; // Qd8 restored => Upper king on e8
        int blocked = -1;
        bool skip = false;
        for (int k = 0; k < 4; k++) if ((home[k] ^ 8) == org_sq) {
            if (digit(r, k) == 4) skip = true;
            else if (digit(r, k) == 3) blocked = 32 + k; // corner sq (56 or 63)
        }
        if (skip) continue;
        // Lower knight is at slot 37 (d8 = 59)!
        for (int u = 0; u < K; u++) {
            B U = pairmask[u], L = bit(37);
            if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
            B occ = U | L;
            if (!wide_mode && (occ & o.land)) continue;
            if (!wide_mode && blocked >= 0 && (occ & bit(blocked))) continue;
            // Check retracting Lower knight from d8(59) to c6(42) or e6(44):
            // Must be empty in board (neither occupied by knights nor by displaced pawn d_sq)
            // and neither c6 nor e6 checks Ke8(60)! (Check: c6 attacks d8,e7,e5,d4,b4,a5,a7,b8 - NOT e8! e6 attacks c7,d8,f8,g7,g5,f4,d4,c5 - NOT e8!)
            // Also if retracted knight goes to c6/e6, it must not occupy org_sq (org_sq is on rank 7 or a6/h6, never c6/e6)
            // and must not occupy corner a8/h8 (never c6/e6)!
            B used = o.board(u) | bit(59) | bit(d_sq);
            if ((used & bit(42)) && (used & bit(44))) continue;
            // Predecessor is in qxp.cpp (or wide.cpp) with t=1 (Lower to move); Lower plays Nxd8 => t=0!
            if (mark(pos(m, 0, u, 37))) seeds++;
        }
    }

    // Seed 2: Restore Qd1 (kl == 0, Upper knight on d1 = slot 36), retract Upper knight to c3(18) or e3(20).
    // Before Nxd1, state is in J(qxp.cpp) (where Qd8 is missing, Lower to move t=1).
    // Lower returns a rook from its alternate (so Lower rook switch is free), then Upper plays Nxd1 => t=1!
    for (int m = 0; m < M; m++) {
        const auto &o = w[m];
        int r = raw[m];
        if (o.kl != 0) continue; // Qd1 restored => Lower king on e1
        int blocked = -1;
        bool skip = false;
        for (int k = 0; k < 4; k++) if ((home[k] ^ 8) == org_sq) {
            if (digit(r, k) == 4) skip = true;
            else if (digit(r, k) == 3) blocked = 32 + k;
        }
        if (skip) continue;
        for (int u = 0; u < K; u++) if (pairmask[u] & bit(36)) {
            for (int v = 0; v < S; v++) {
                B U = pairmask[u], L = bit(v);
                if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
                B occ = U | L;
                if (!wide_mode && (occ & o.land)) continue;
                if (!wide_mode && blocked >= 0 && (occ & bit(blocked))) continue;
                // Check retracting Upper knight from d1(3) to c3(18) or e3(20):
                // Neither c3 nor e3 checks Ke1(4)! (c3 attacks b1,d1,e2,e4,d5,b5,a4,a2; e3 attacks d1,f1,g2,g4,f5,d5,c4,c2 - NOT e1!)
                // Neither c3 nor e3 can be d_sq (d_sq >= 32) or corner a8/h8!
                B used = o.board(u) | bit(o.slot[v]) | bit(d_sq);
                if ((used & bit(18)) && (used & bit(20))) continue;
                // Need a free Lower rook alternate (wing 2 or 3) so Lower can return rook before Nxd1:
                int alt2 = (digit(r, 2) == 4) ? 0 : o.slot[34];
                int alt3 = (digit(r, 3) == 4) ? 7 : o.slot[35];
                if ((used & bit(alt2)) && (used & bit(alt3))) continue;
                if (mark(pos(m, 1, u, v))) seeds++;
            }
        }
    }

    int64_t total = 0;
    vector<int64_t> q;
    q.reserve(5000000);
    for (int mask = 0; mask < 16; mask++) {
        q.clear();
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V;
            int64_t end = base + V;
            for (int64_t w_i = base >> 6; w_i <= ((end - 1) >> 6); w_i++) {
                uint64_t val = seen[w_i];
                while (val) {
                    int b = __builtin_ctzll(val);
                    val &= val - 1;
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

    int64_t candidates = 0, bad = 0, non_corner_bad = 0;
    for (int m = 0; m < M; m++) {
        const auto &o = w[m];
        int r = raw[m];
        bool skip = false;
        for (int k = 0; k < 4; k++) if ((home[k] ^ 8) == org_sq && digit(r, k) == 4) skip = true;
        if (skip) continue;
        for (int u = 0; u < K; u++) for (int v = 0; v < S; v++) {
            B U = pairmask[u], L = bit(v);
            if ((U & L) || (U & ~o.ok[0]) || (L & ~o.ok[1])) continue;
            if (!wide_mode && ((U | L) & o.land)) continue;
            candidates++;
            if (!has(pos(m, 1, u, v))) {
                bad++;
                bool is_corner = (!wide_mode) && (org_sq == 48 || org_sq == 55) &&
                                 ((o.board(u) | bit(o.slot[v])) & bit(org_sq ^ 8));
                if (!is_corner) {
                    non_corner_bad++;
                    if (non_corner_bad <= 20)
                        cerr << "NON-CORNER MISS " << d_sq << " " << org_sq << " " << r << "\n";
                }
            }
        }
    }
    cout << (wide_mode ? "qq_wide " : "qq_qxp ") << d_sq << " " << org_sq
         << " seeds=" << seeds << " reached=" << total << " cand=" << candidates
         << " bad=" << bad << " non_corner_bad=" << non_corner_bad << endl;
    return non_corner_bad != 0;
}
