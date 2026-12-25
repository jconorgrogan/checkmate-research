#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// SA-53 Exact Cold Audit of `s5/plus.cpp` on ZERO_36 groups:
//   1. Exact 2-ply check-escape leak check on Q10.32, Q10.37, Q20.37, Q20.39:
//      Does ANY reached state in s5 (t=0, Black to move) admit a Black knight check (d3/f3 or c3/e3)
//      followed by White king escape (Ke1 <-> Kd1) landing on an UNREACHED state (!good[0])?!
//   2. Exact quiet-closure check on Q02.18, Q12.18, Q22.18, Q10.32, Q20.37:
//      For EVERY s5/*.out miss (and every w5c3 quiet continuation `p + a`), check:
//        - Is `p + a` inside `good` (reached in s5) or OUTSIDE `good`?!
//        - If OUTSIDE `good`, explore the ENTIRE disconnected quiet component of `p + a`!
//          How many states & what diameter does it have?!

const int N = 37, K = 666, W = 11;
int a[K], b[K], id[N][N], H[] = {56, 63, 0, 7}, P[] = {1, 5, 25, 125}, idx[15000];
B pm[K], jump[64];
int dig(int r, int j) { return r / P[j] % 5; }

struct Row {
    B z[W] = {};
    void set(int x) { z[x / 64] |= bit(x % 64); }
    bool has(int x) const { return z[x / 64] & bit(x % 64); }
    void add(const Row &o) { for (int i = 0; i < W; i++) z[i] |= o.z[i]; }
    void cut(const Row &o) { for (int i = 0; i < W; i++) z[i] &= ~o.z[i]; }
    void keep(const Row &o) { for (int i = 0; i < W; i++) z[i] &= o.z[i]; }
};
Row touch[N];

struct Frame {
    int other = -1, block = -1;
    int raw, mask = 0, sq[N], ix[64] = {}, rook = 0;
    B safe[2] = {}, adj[N] = {};
    vector<pair<int, int>> undo[2];
    Row full[2], live[K], good[2][K];
    B board(int u) const { return bit(sq[a[u]]) | bit(sq[b[u]]); }
};

static const string P31 = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality";

void audit_group(const string &grp, int d) {
    cout << "\n==================================================================\n";
    cout << "EXACT s5 AUDIT: " << grp << "." << d << "\n";
    cout << "==================================================================\n";
    bool Q = (grp[0] == 'Q');
    int tag[2] = {grp[1] - '0', grp[2] - '0'};
    int t = (d < 32);
    int s = (t ? 8 : 48) + d % 8;
    bool split = abs(d - s) == 16 && (s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tag[t]));

    // Verify zero slider / wng (pure ZERO_36 check)
    int wng = (s % 8 == 1 || s % 8 == 6) ? 2 * t + (s % 8 == 6) : -1;
    if (wng >= 0 && tag[t] == wng % 2 + 1) wng = -1;
    int slider = -1;
    if (s % 8 == 1 || s % 8 == 3) slider = t ? 2 : 58;
    if (s % 8 == 6 && (!t || Q)) slider = t ? 5 : 61;
    if (s % 8 == 2 && (!t || !Q)) slider = t ? 3 : 59;
    if (s % 8 == 4) slider = t ? (Q ? 5 : 3) : 59;
    assert(wng == -1 && slider == -1);

    fill(idx, idx + 15000, -1);
    deque<Frame> F;
    map<int, vector<int>> groups;
    for (int g = 0; g < 5000; g++) {
        int m = g;
        bool ok = m < 2500 || (Q && !tag[1]);
        for (int j = 0; j < 4; j++) {
            int r = dig(m, j);
            if (tag[j / 2] == j % 2 + 1 && r != 0 && r != 2) ok = false;
            if ((H[j] ^ 8) == s && r < 2) ok = false;
        }
        for (int j : {0, 1}) if ((m / 625 >> j & 1) && (!tag[j] || s == (j ? 13 : 53))) ok = false;
        if (ok) { idx[g] = F.size(); F.emplace_back(); F.back().raw = g; }
    }
    for (int j = 0; j < (int)F.size(); j++) {
        auto &f = F[j]; int m = f.raw;
        auto back = [&](int p, int r, int x) { assert(idx[r] >= 0); f.undo[p].emplace_back(idx[r], x); };
        for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
        f.sq[d - 16] = s; int king = m / 2500; f.sq[36] = Q ? 3 + king : 5;
        if (Q && !tag[1]) back(1, (m + 2500) % 5000, 36);
        for (int i = 0; i < 4; i++) {
            int h = H[i], r = dig(m, i), p = i / 2, l = P[i];
            int k = (h ^ 8) == s ? d - 16 : (h ^ 16) - 16;
            f.sq[32 + i] = h ^ 1;
            if ((h ^ 8) != s && r >= 2) { f.mask |= 1 << i; f.sq[k] = h ^ 8; if (r < 4) back(p, m - 2 * l, k); }
            if (r == 1 || r == 3) { f.sq[32 + i] = h; f.rook |= 1 << i; }
            if (r == 4) f.sq[k] = h;
            if (tag[p] == i % 2 + 1) continue;
            if (r == 0 || r == 2) back(p, m + l, 32 + i);
            if (r == 1 || r == 3) back(p, m - l, 32 + i);
            if (r == 2) back(p, m + 2 * l, k);
            if (r == 4) back(p, m - 2 * l, k);
        }
        for (int p : {0, 1}) if (m / 625 >> p & 1) {
            f.mask |= 16 << p; int x = p ? 21 : 45; f.sq[x - 16] = p ? 13 : 53;
            back(p, m - (625 << p), x - 16);
        }
        fill(f.ix, f.ix + 64, -1);
        for (int i = 0; i < N; i++) f.ix[f.sq[i]] = i;
        for (int i = 0; i < N; i++) {
            for (int k = 0; k < N; k++) if (jump[f.sq[i]] & bit(f.sq[k])) f.adj[i] |= bit(k);
            for (int p : {0, 1}) if (!(jump[p ? 60 : 4 - king] & bit(f.sq[i]))) f.safe[p] |= bit(i);
        }
        for (int u = 0; u < K; u++) for (int p : {0, 1}) if (!(pm[u] & ~f.safe[p])) f.full[p].set(u);
        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
            Row z = f.full[1]; z.cut(touch[a[u]]); z.cut(touch[b[u]]); f.live[u] = z;
        }
        groups[f.mask].push_back(j);
    }

    // Seed #1 (exact match to s5/plus.cpp:113-135!)
    B ban = (split ? 0 : bit(d - 16)) | (abs(d - s) == 16 ? bit((d + s) / 2 - 16) : 0);
    vector<array<int, 5>> ex;
    if (Q && d == 18 && tag[1]) {
        ifstream q(P31 + "/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/queen-left.txt");
        assert(q);
        string p, fen; int dd, r; B u, v;
        while (q >> p >> dd >> r >> u >> v >> fen) if (p == grp.substr(1) && dd == d) {
            int x = pop(u), y = pop(u), z = pop(v), a_sq = pop(v);
            ex.push_back({r, x, y, z, a_sq});
        }
    }
    for (int j : groups[0]) {
        auto &f = F[j];
        if ((s % 8 == 0 || s % 8 == 7) && dig(f.raw, 2 * t + (s % 8 == 7)) == 4) continue;
        for (int u = 0; u < K; u++) if (!(pm[u] & ban)) {
            Row z = f.live[u]; B w = ban; while (w) z.cut(touch[pop(w)]);
            f.good[1 - t][u] = z;
        }
        for (auto [r, x, y, h, k] : ex) if (f.rook + 16 * (f.raw / 2500) == r) {
            int u = id[f.ix[x]][f.ix[y]], v = id[f.ix[h]][f.ix[k]];
            f.good[1 - t][u].z[v / 64] ^= bit(v % 64);
        }
    }
    // Note: Seed #2 in s5/plus.cpp is ONLY for s%8==1 or s%8==6 (b/g pushes)! None of ZERO_36 are b/g pushes!
    assert(s % 8 != 1 && s % 8 != 6);

    // Propagate exact s5/plus.cpp closure mask by mask!
    for (auto &[mask, grp_f] : groups) {
        bool chg = true;
        while (chg) {
            chg = false;
            for (int fi : grp_f) {
                auto &f = F[fi];
                for (int p : {0, 1}) {
                    // Undo edges from prev mask OR same mask
                    for (auto [src_i, blk] : f.undo[p]) {
                        auto &sf = F[src_i];
                        for (int u = 0; u < K; u++) if (f.full[0].has(u) && !(pm[u] & bit(blk))) {
                            Row add = sf.good[p][u];
                            add.keep(f.live[u]);
                            add.cut(touch[blk]);
                            for (int wi = 0; wi < W; wi++) {
                                B nw = add.z[wi] & ~f.good[1 - p][u].z[wi];
                                if (nw) { f.good[1 - p][u].z[wi] |= nw; chg = true; }
                            }
                        }
                    }
                    // Knight moves
                    if (p == 1) {
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            Row &src = f.good[1][u], &dst = f.good[0][u];
                            for (int wi = 0; wi < W; wi++) {
                                B bits = src.z[wi];
                                while (bits) {
                                    int v = wi * 64 + pop(bits);
                                    B occ = pm[u] | pm[v];
                                    for (int x : {a[v], b[v]}) {
                                        int oth = x ^ a[v] ^ b[v];
                                        B mv = f.adj[x] & f.safe[1] & ~occ;
                                        while (mv) {
                                            int nv = id[oth][pop(mv)];
                                            if (!dst.has(nv)) { dst.set(nv); chg = true; }
                                        }
                                    }
                                }
                            }
                        }
                    } else {
                        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                            Row &src = f.good[0][u];
                            bool any = false; for (int wi = 0; wi < W; wi++) if (src.z[wi]) { any = true; break; }
                            if (!any) continue;
                            for (int x : {a[u], b[u]}) {
                                int oth = x ^ a[u] ^ b[u];
                                B mv = f.adj[x] & f.safe[0] & ~pm[u];
                                while (mv) {
                                    int ns = pop(mv);
                                    int nu = id[oth][ns];
                                    Row add = src;
                                    add.cut(touch[ns]);
                                    for (int wi = 0; wi < W; wi++) {
                                        B nw = add.z[wi] & ~f.good[1][nu].z[wi];
                                        if (nw) { f.good[1][nu].z[wi] |= nw; chg = true; }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Verify exact target miss count matches upstream s5/{grp}.{d}.out!
    long long miss_cnt = 0;
    for (int fi = 0; fi < (int)F.size(); fi++) {
        auto &f = F[fi];
        for (int u = 0; u < K; u++) if (f.full[0].has(u) && !(pm[u] & ban)) {
            Row req = f.live[u]; B w = ban; while (w) req.cut(touch[pop(w)]);
            req.cut(f.good[1 - t][u]);
            for (int wi = 0; wi < W; wi++) miss_cnt += __builtin_popcountll(req.z[wi]);
        }
    }
    // Load upstream .out file to assert exact match!
    set<tuple<int, B, B>> up_miss;
    {
        ifstream in(P31 + "/s5/" + grp + "." + to_string(d) + ".out"); assert(in);
        string gg; int dd, rr; B uu, vv;
        while (in >> gg >> dd >> rr >> uu >> vv) up_miss.emplace(rr, uu, vv);
    }
    cout << "  Reproduced s5 miss_cnt=" << miss_cnt << " (upstream .out=" << up_miss.size() << ")\n";
    assert(miss_cnt == (long long)up_miss.size());

    // TEST 1: If Q && tag[1] == 0 (Q10 / Q20): EXACT 2-PLY CHECK-ESCAPE LEAK TEST!!
    // From EVERY reached state (f, turn=0 [Black to move], u, v) with f.good[0][u].has(v):
    //   Try EVERY Black knight move x -> chk where `chk` attacks White king k1 = 4 - king (e1 or d1),
    //   provided k2 = 3 + king (d1 or e1) is EMPTY (not in pm[u] | pm[v], i.e. slot 36 empty!),
    //   and after Black moves x -> chk, White king escapes k1 -> k2 (moving to frame `f2` with raw = f.raw ^ 2500),
    //   and in f2, White king k2 is NOT in check by nu!
    //   Check whether the resulting check-free state (f2, turn=0, nu, v) is REACHED (`f2.good[0][nu].has(v)`)!
    if (Q && tag[1] == 0) {
        long long total_2ply = 0, leaks_2ply = 0;
        string sample_leak;
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto &f = F[fi];
            int raw2 = (f.raw + 2500) % 5000;
            int fi2 = idx[raw2]; assert(fi2 >= 0);
            const auto &f2 = F[fi2];
            int k1 = 4 - (f.raw / 2500); // e1(4) or d1(3)
            int k2 = 7 - k1;             // d1(3) or e1(4)
            // Find slots in f that attack k1 (these are NOT in f.safe[0], and are NOT slot 36)
            B chk_slots = 0;
            for (int i = 0; i < N; i++) if (jump[f.sq[i]] & bit(k1)) chk_slots |= bit(i);
            for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
                if (pm[u] & bit(36)) continue; // k2 occupied by Black knight -> K cannot escape quietly!
                // Try moving either Black knight to a checking square in chk_slots
                for (int x : {a[u], b[u]}) {
                    int oth = x ^ a[u] ^ b[u];
                    B cmv = f.adj[x] & chk_slots & ~pm[u];
                    while (cmv) {
                        int chk = pop(cmv);
                        int nu = id[oth][chk];
                        // In f2 (White king now on k2), nu must NOT attack k2!
                        // Wait: f2.sq[i] == f.sq[i] for ALL i < 36! And neither nu nor v uses slot 36!
                        if (!f2.full[0].has(nu)) continue; // still in check on k2 (double/other knight check -> illegal escape)
                        // For every v such that (f, t=0, u, v) is REACHED, and v avoids slot 36 and chk:
                        Row cand = f.good[0][u];
                        cand.cut(touch[36]);
                        cand.cut(touch[chk]);
                        for (int wi = 0; wi < W; wi++) {
                            B bits = cand.z[wi];
                            while (bits) {
                                int v = wi * 64 + pop(bits);
                                total_2ply++;
                                if (!f2.good[0][nu].has(v)) {
                                    leaks_2ply++;
                                    if (sample_leak.empty()) {
                                        ostringstream os;
                                        os << "raw=" << f.raw << "->raw2=" << raw2 << " chk_sq=" << f.sq[chk]
                                           << " u_bb=" << f.board(u) << " nu_bb=" << f2.board(nu) << " v_bb=" << f.board(v);
                                        sample_leak = os.str();
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        cout << "  [Q10/Q20 2-PLY CHECK-ESCAPE AUDIT] total_2ply=" << total_2ply
             << " | LEAKS_OUT_OF_S5=" << leaks_2ply
             << (sample_leak.empty() ? "" : (" | SAMPLE=" + sample_leak)) << "\n";
    }

    // TEST 2: Count TOTAL UNREACHED NON-CHECKING STATES across ALL (f, t_turn, u, v) — NOT just targets!
    // And check if ANY s5/*.out miss (or its quiet 1-ply replies!) stays OUTSIDE `good`!
    long long unr_t0 = 0, unr_t1 = 0, miss_has_unreached_quiet_reply = 0, miss_total_quiet_replies = 0, miss_unr_quiet_replies = 0;
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto &f = F[fi];
        for (int u = 0; u < K; u++) if (f.full[0].has(u)) {
            Row r0 = f.live[u]; r0.cut(f.good[0][u]);
            Row r1 = f.live[u]; r1.cut(f.good[1][u]);
            for (int wi = 0; wi < W; wi++) {
                unr_t0 += __builtin_popcountll(r0.z[wi]);
                unr_t1 += __builtin_popcountll(r1.z[wi]);
            }
        }
    }
    cout << "  Total unreached states across all frames: t=0: " << unr_t0 << ", t=1: " << unr_t1 << "\n";

    // Check EVERY miss in up_miss: for each legal SAME-MASK quiet move from miss (turn = 1-t),
    // does it land in `good[t]` (REACHED in s5!) or in `!good[t]` (UNREACHED in s5!)?!
    int p_turn = 1 - t;
    for (auto [raw_m, u_bb, v_bb] : up_miss) {
        int fi = idx[raw_m]; assert(fi >= 0);
        const auto &f = F[fi];
        B cu = u_bb, cv = v_bb;
        int u = id[f.ix[pop(cu)]][f.ix[pop(cu)]];
        int v = id[f.ix[pop(cv)]][f.ix[pop(cv)]];
        B occ = pm[u] | pm[v];
        bool any_unr = false;
        // Knight moves by p_turn
        if (p_turn == 0) {
            for (int x : {a[u], b[u]}) {
                int oth = x ^ a[u] ^ b[u];
                B mv = f.adj[x] & f.safe[0] & ~occ;
                while (mv) {
                    int nu = id[oth][pop(mv)];
                    miss_total_quiet_replies++;
                    if (!f.good[1][nu].has(v)) { miss_unr_quiet_replies++; any_unr = true; }
                }
            }
        } else {
            for (int x : {a[v], b[v]}) {
                int oth = x ^ a[v] ^ b[v];
                B mv = f.adj[x] & f.safe[1] & ~occ;
                while (mv) {
                    int nv = id[oth][pop(mv)];
                    miss_total_quiet_replies++;
                    if (!f.good[0][u].has(nv)) { miss_unr_quiet_replies++; any_unr = true; }
                }
            }
        }
        // Same-mask rook/king moves by p_turn
        for (auto [nfi, blk] : f.undo[p_turn]) {
            if (F[nfi].mask != f.mask) continue;
            if (occ & bit(blk)) continue;
            if (!F[nfi].full[0].has(u) || !F[nfi].live[u].has(v)) continue;
            miss_total_quiet_replies++;
            if (!F[nfi].good[1 - p_turn][u].has(v)) { miss_unr_quiet_replies++; any_unr = true; }
        }
        if (any_unr) miss_has_unreached_quiet_reply++;
    }
    cout << "  [MISSES QUIET-REPLY AUDIT] misses=" << up_miss.size()
         << " | total_quiet_replies=" << miss_total_quiet_replies
         << " | replies_landing_OUTSIDE_s5_good=" << miss_unr_quiet_replies
         << " (across " << miss_has_unreached_quiet_reply << " misses)!\n" << flush;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i % 8 - j % 8) * abs(i / 8 - j / 8) == 2) jump[i] |= bit(j);
    int n = 0;
    for (int i = 0; i < N; i++)
        for (int j = i + 1; j < N; j++) {
            a[n] = i; b[n] = j; pm[n] = bit(i) | bit(j);
            touch[i].set(n); touch[j].set(n);
            id[i][j] = id[j][i] = n++;
        }
    audit_group("Q02", 18);
    audit_group("Q10", 32);
    audit_group("Q10", 37);
    audit_group("Q20", 37);
    audit_group("Q20", 39);
}
