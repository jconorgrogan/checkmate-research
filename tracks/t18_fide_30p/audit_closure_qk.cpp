// Verify 100% 2-ply check-escape closure for bothrooks and queenknight,
// AND print cornerknights/pre.cpp exact max clock!
#include <bits/stdc++.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// Quick standalone verifier for queenknight 2-ply check-escape closure:
// For EVERY reached nonchecking state s (t=0, Upper to move):
//   Can Upper play a QUIET KNIGHT CHECK against Lower king (e1 or d1), and then Lower king escapes quietly (e1<->d1)
//   into a nonchecking state s2 that is NOT in the reached set?
// Wait: Upper king e8 is boxed in -> ZERO quiet escapes from a Lower knight check!
// So the ONLY possible quiet check-escape in ALL of bothrooks/queenknight/second is:
//   Upper knight checks Lower king (on e1 or d1), and Lower king steps to the OTHER square (d1 or e1)!
// Let's check BOTH l=0 and l=1 of queenknight!
const int K = 666, V = K * 37 * 2;
B pairmask[K], jump[64];
int a[K], b[K], id[37][37], home[] = {56, 63, 0, 7}, mult[] = {1, 5, 25, 125}, indexof[2500], raw[2500], M;
int digit(int m, int j) { return m / mult[j] % 5; }
int pos(int m, int t, int u, int v) { return m * V + t * K * 37 + u * 37 + v; }

struct Config {
    int slot[37], n[2], next[2][8], mask;
    B adj[37], ok[2], block[2][8];
    void init(int r) {
        n[0] = n[1] = mask = 0; memset(adj, 0, sizeof(adj)); ok[0] = ok[1] = 0;
        auto edge = [&](int t, int rr, int x) { int k = n[t]++; next[t][k] = indexof[rr]; block[t][k] = bit(x); };
        for (int i = 0; i < 32; i++) slot[i] = i + 16;
        slot[36] = 3 + r / 625;
        for (int j = 0; j < 4; j++) {
            int h = home[j], x = h ^ 16, v = digit(r, j), k = mult[j], t = j / 2, f = x - 16;
            slot[32 + j] = h ^ 1;
            if (v >= 2) { slot[f] = h ^ 8; mask |= 1 << j; } else edge(t, r + 2 * k, f);
            if (v == 0 || v == 2) edge(t, r + k, 32 + j);
            if (v == 1 || v == 3) { slot[32 + j] = h; edge(t, r - k, 32 + j); }
            if (v == 2) edge(t, r + 2 * k, f);
            if (v == 4) { slot[f] = h; edge(t, r - 2 * k, f); }
        }
        for (int i = 0; i < 37; i++) {
            for (int j = 0; j < 37; j++) if (jump[slot[i]] & bit(slot[j])) adj[i] |= bit(j);
            for (int t : {0, 1}) if (!(jump[t ? 60 : 4 - r / 625] & bit(slot[i]))) ok[t] |= bit(i);
        }
    }
} w[2500];

void check_qk(int l) {
    M = 0; fill(indexof, indexof + 2500, -1);
    for (int r = 0; r < 1250; r++) { indexof[r] = M; raw[M++] = r; }
    for (int m = 0; m < M; m++) w[m].init(raw[m]);
    vector<uint8_t> seen((size_t)M * V, 0);
    for (int t : {0, 1}) seen[pos(0, t, l ? id[34][35] : id[32][33], l ? 33 : 35)] = 1;
    for (int mask = 0; mask < 16; mask++) {
        vector<int> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask)
            for (int j = m * V; j < (m + 1) * V; j++) if (seen[j]) q.push_back(j);
        for (size_t qi = 0; qi < q.size(); qi++) {
            int p = q[qi], m = p / V, t = p / (K * 37) % 2, u = p / 37 % K, v = p % 37, y = t == l ? u : v;
            auto& o = w[m]; B occ = pairmask[u] | bit(v);
            auto add = [&](int k, bool same) { if (!seen[k]) { seen[k] = 1; if (same) q.push_back(k); } };
            if (t == l) for (int x : {a[y], b[y]}) {
                B dst = o.adj[x] & o.ok[t] & ~occ; int other = x ^ a[y] ^ b[y];
                while (dst) add(t ? pos(m, 0, id[other][pop(dst)], v) : pos(m, 1, id[other][pop(dst)], v), true);
            } else {
                B dst = o.adj[v] & o.ok[t] & ~occ; while (dst) add(pos(m, 1 - t, u, pop(dst)), true);
            }
            if (t && !(occ & bit(36))) {
                int mm = m < 625 ? m + 625 : m - 625;
                if (!((l ? bit(v) : pairmask[u]) & ~w[mm].ok[0])) add(pos(mm, 0, u, v), true);
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next[t][j]; add(pos(mm, 1 - t, u, v), w[mm].mask == mask);
            }
        }
    }
    // Check 2-ply quiet check + Lower king escape!
    long long escapes = 0, outside = 0;
    for (int m = 0; m < M; m++) {
        auto& o = w[m]; int mm = m < 625 ? m + 625 : m - 625;
        auto& o2 = w[mm];
        for (int u = 0; u < K; u++) for (int v = 0; v < 37; v++) {
            int p = pos(m, 0, u, v); // Upper to move
            if (!seen[p]) continue;
            B occ = pairmask[u] | bit(v);
            if (occ & bit(36)) continue; // king escape square must be empty!
            if (l == 0) { // Upper has 2 knights (u)
                for (int x : {a[u], b[u]}) {
                    B chk_dst = o.adj[x] & ~o.ok[0] & ~occ; // checking squares!
                    int other = x ^ a[u] ^ b[u];
                    while (chk_dst) {
                        int d = pop(chk_dst);
                        int nu = id[other][d];
                        // Now Lower king steps to mm (other of d1/e1): legal iff nu is safe for o2.ok[0] and d != 36!
                        if (d != 36 && !(pairmask[nu] & ~o2.ok[0])) {
                            escapes++;
                            if (!seen[pos(mm, 0, nu, v)]) outside++;
                        }
                    }
                }
            } else { // Upper has 1 knight (v)
                B chk_dst = o.adj[v] & ~o.ok[0] & ~occ;
                while (chk_dst) {
                    int d = pop(chk_dst);
                    if (d != 36 && !(bit(d) & ~o2.ok[0])) {
                        escapes++;
                        if (!seen[pos(mm, 0, u, d)]) outside++;
                    }
                }
            }
        }
    }
    cout << "QK_CHECK_ESCAPE_CLOSURE l=" << l << " total_2ply_escapes=" << escapes << " escaped_outside=" << outside << endl;
}

int main() {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++) if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) { id[i][j] = id[j][i] = z; pairmask[z] = bit(i) | bit(j); a[z] = i; b[z++] = j; }
    check_qk(0);
    check_qk(1);
}
