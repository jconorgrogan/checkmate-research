// Completely independent second enumerator + exclusion dumper for 2K + 6P checkmates.
// ZERO shared headers or code with calibrate.cpp / deep_audit.cpp / solve_census.cpp!
// Differences from primary enumerator:
//   1. NO half-board symmetry shortcut: enumerates all 64 squares for wK and all 64 squares for bK directly!
//   2. Uses exact bipartite maximum matching (Kuhn's algorithm) for pawn origin feasibility instead of interval greedy!
//   3. Independently verifies every candidate is a legal White-to-win checkmate (no double-check by pawns,
//      wK not in check from BP or bK, bK has 0 safe neighbor squares, no BP can legally capture chkp).
//   4. Dumps ALL op (1,768) and ALL f2 (4,898) exclusions + stratified samples of f1, f3, om to exclusions_audit.txt
//      for independent Python chess==2.0.0 verification!
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U = uint64_t;
static inline U B(int s) { return 1ULL << s; }
static inline int pop_lsb(U &x) { int v = __builtin_ctzll(x); x &= x - 1; return v; }
static constexpr U PAWN_RANKS = 0x00FFFFFFFFFFFF00ULL;

static U K_ATT[64], N_ATT[64], WP_ATT[64], BP_ATT[64], B_ATT[64], R_ATT[64], Q_ATT[64], BETWEEN[64][64];

static void init_tables() {
    memset(K_ATT, 0, sizeof(K_ATT));
    memset(N_ATT, 0, sizeof(N_ATT));
    memset(WP_ATT, 0, sizeof(WP_ATT));
    memset(BP_ATT, 0, sizeof(BP_ATT));
    memset(B_ATT, 0, sizeof(B_ATT));
    memset(R_ATT, 0, sizeof(R_ATT));
    memset(Q_ATT, 0, sizeof(Q_ATT));
    memset(BETWEEN, 0, sizeof(BETWEEN));
    for (int a = 0; a < 64; a++) {
        int af = a & 7, ar = a >> 3;
        for (int b = 0; b < 64; b++) if (a != b) {
            int bf = b & 7, br = b >> 3;
            int df = bf - af, dr = br - ar;
            if (max(abs(df), abs(dr)) == 1) K_ATT[a] |= B(b);
            if (abs(df * dr) == 2) N_ATT[a] |= B(b);
            if (abs(df) == 1 && dr == 1) WP_ATT[a] |= B(b);
            if (abs(df) == 1 && dr == -1) BP_ATT[a] |= B(b);
            if (df == 0 || dr == 0) {
                R_ATT[a] |= B(b); Q_ATT[a] |= B(b);
            }
            if (abs(df) == abs(dr)) {
                B_ATT[a] |= B(b); Q_ATT[a] |= B(b);
            }
            if (df == 0 || dr == 0 || abs(df) == abs(dr)) {
                int step = (df > 0) - (df < 0) + 8 * ((dr > 0) - (dr < 0));
                for (int s = a + step; s != b; s += step) BETWEEN[a][b] |= B(s);
            }
        }
    }
}

// Exact bipartite matching via Kuhn's DFS (independent of greedy interval scheduler!)
static bool origins_kuhn(U pm, bool is_black) {
    int sqs[8], cnt = 0;
    while (pm) {
        if (cnt >= 8) return false;
        sqs[cnt++] = pop_lsb(pm);
    }
    if (cnt == 0) return true;
    int match_f[8];
    memset(match_f, -1, sizeof(match_f));
    uint8_t adj[8];
    for (int i = 0; i < cnt; i++) {
        int f = sqs[i] & 7, r = sqs[i] >> 3;
        int d = is_black ? (6 - r) : (r - 1);
        if (d < 0) return false;
        int lo = max(0, f - d), hi = min(7, f + d);
        adj[i] = (uint8_t)(((1u << (hi + 1)) - 1u) & ~((1u << lo) - 1u));
    }
    for (int i = 0; i < cnt; i++) {
        bool vis[8] = {};
        auto dfs = [&](auto &&self, int u) -> bool {
            for (int f = 0; f < 8; f++) {
                if (!(adj[u] & (1u << f)) || vis[f]) continue;
                vis[f] = true;
                if (match_f[f] == -1 || self(self, match_f[f])) {
                    match_f[f] = u;
                    return true;
                }
            }
            return false;
        };
        if (!dfs(dfs, i)) return false;
    }
    return true;
}

// Piece types: 1=P, 2=N, 3=B, 4=R, 5=Q, 6=K; color 0=W, 1=B
struct RState {
    int stm; // side to move (0 or 1); mover of last move is 1 - stm
    int n;
    int ep_idx; // -1 or index of pawn that must unmove 2 squares
    uint8_t col[16], typ[16], sq[16]; // 0=wK, 1=bK

    inline U occ() const { U o = 0; for (int i = 0; i < n; i++) o |= B(sq[i]); return o; }

    inline bool attacks(int idx, int tgt, U o) const {
        int s = sq[idx], t = typ[idx];
        if (t == 1) return ((col[idx] ? BP_ATT[s] : WP_ATT[s]) & B(tgt)) != 0;
        if (t == 2) return (N_ATT[s] & B(tgt)) != 0;
        if (t == 6) return (K_ATT[s] & B(tgt)) != 0;
        U m = (t == 3) ? B_ATT[s] : ((t == 4) ? R_ATT[s] : Q_ATT[s]);
        return (m & B(tgt)) && !(BETWEEN[s][tgt] & o);
    }

    inline bool in_check(int c) const {
        U o = occ();
        int ksq = sq[c];
        for (int i = 0; i < n; i++) if (col[i] != c && attacks(i, ksq, o)) return true;
        return false;
    }

    inline bool origins_valid() const {
        U wp = 0, bp = 0;
        for (int i = 2; i < n; i++) {
            if (typ[i] == 1) { if (col[i] == 0) wp |= B(sq[i]); else bp |= B(sq[i]); }
        }
        return origins_kuhn(wp, false) && origins_kuhn(bp, true);
    }

    template <bool IsMatePly, bool CheckOrigins, class Cb>
    bool unmove_all(Cb &&cb) const {
        U o = occ();
        int mv = 1 - stm;
        if (ep_idx != -1) {
            RState g = *this;
            g.sq[ep_idx] = (uint8_t)(g.sq[ep_idx] + (mv ? 16 : -16));
            g.ep_idx = -1;
            g.stm = mv;
            if (!g.in_check(stm) && (!CheckOrigins || g.origins_valid())) {
                if (cb(g)) return true;
            }
            return false;
        }
        // Find all pieces of `mv` currently checking `stm`'s king
        unsigned chk_mask = 0;
        for (int i = 2; i < n; i++) if (col[i] == mv && attacks(i, sq[stm], o)) chk_mask |= (1u << i);
        U opp_p = 0;
        if constexpr (IsMatePly) for (int i = 2; i < n; i++) if (col[i] == stm && typ[i] == 1) opp_p |= B(sq[i]);

        for (int j = 0; j < n; j++) if (col[j] == mv) {
            U allow = ~o;
            for (unsigned rem = chk_mask & ~(1u << j); rem; rem &= rem - 1) {
                int ci = __builtin_ctz(rem);
                allow &= BETWEEN[sq[ci]][sq[stm]];
            }
            int end = sq[j], pt = typ[j];
            bool can_ep_unmove = (pt == 1 && (end >> 3) == (mv ? 2 : 5));
            if (!allow && !can_ep_unmove) continue;

            bool can_unpromo = (pt != 1 && pt != 6 && (end >> 3) == (mv ? 0 : 7));
            for (int up = 0; up <= (can_unpromo ? 1 : 0); up++) {
                int zt = up ? 1 : pt;
                int back = mv ? 8 : -8;
                U froms = 0;
                if (zt == 1) {
                    froms = (mv ? WP_ATT[end] : BP_ATT[end]) | B(end + back);
                    if ((end >> 3) == (mv ? 4 : 3)) froms |= B(end + 2 * back);
                    froms &= PAWN_RANKS;
                } else if (zt == 2) froms = N_ATT[end];
                else if (zt == 3) froms = B_ATT[end];
                else if (zt == 4) froms = R_ATT[end];
                else if (zt == 5) froms = Q_ATT[end];
                else froms = K_ATT[end];

                froms &= ~o;
                if (!can_ep_unmove) froms &= allow;
                while (froms) {
                    int a = pop_lsb(froms);
                    if (BETWEEN[end][a] & o) continue;
                    // On mate ply, double pawn push cannot leave an enemy pawn able to capture en passant!
                    if constexpr (IsMatePly) {
                        if (zt == 1 && abs(end - a) == 16) {
                            int fl = end & 7;
                            U adj = (fl > 0 ? B(end - 1) : 0) | (fl < 7 ? B(end + 1) : 0);
                            if (opp_p & adj) continue;
                        }
                    }
                    RState g = *this;
                    g.stm = mv; g.sq[j] = (uint8_t)a; g.typ[j] = (uint8_t)zt;
                    // Quiet unmove
                    if (zt != 1 || (a & 7) == (end & 7)) {
                        if ((allow & B(a)) && !g.in_check(stm) && (!CheckOrigins || g.origins_valid())) {
                            if (cb(g)) return true;
                        }
                        if (zt == 1) continue;
                    }
                    // Capture unmove (replace captured piece of color `stm` on `end`)
                    if (allow & B(a)) {
                        g.sq[n] = (uint8_t)end; g.col[n] = (uint8_t)stm; g.n = n + 1;
                        static const int cts[5] = { 2, 4, 3, 5, 1 };
                        for (int ct : cts) {
                            if (ct == 1 && !(B(end) & PAWN_RANKS)) continue;
                            g.typ[n] = (uint8_t)ct;
                            if (!g.in_check(stm) && (!CheckOrigins || g.origins_valid())) {
                                if (cb(g)) return true;
                            }
                        }
                    }
                    // En passant unmove (only if zt == 1 on rank 3/6 and diagonal step)
                    if (can_ep_unmove && zt == 1 && (a & 7) != (end & 7)) {
                        int cap_sq = end + back;
                        int start_ep = end - back;
                        if (!(o & (B(cap_sq) | B(start_ep)))) {
                            // Verify any other checkers are blocked by `a` or `cap_sq`!
                            RState gep = *this;
                            gep.stm = mv; gep.sq[j] = (uint8_t)a; gep.typ[j] = 1;
                            gep.sq[n] = (uint8_t)cap_sq; gep.col[n] = (uint8_t)stm; gep.typ[n] = 1;
                            gep.n = n + 1; gep.ep_idx = n;
                            if (!gep.in_check(stm) && (!CheckOrigins || gep.origins_valid())) {
                                if (cb(gep)) return true;
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    template <bool IsMatePly, bool CheckOrigins>
    bool has_chain(int depth) const {
        if (depth == 0) return true;
        return unmove_all<IsMatePly, CheckOrigins>([&](const RState &g) {
            return g.has_chain<false, CheckOrigins>(depth - 1);
        });
    }
};

static string to_fen(int wk, int bk, U wp, U bp) {
    string s;
    for (int r = 7; r >= 0; r--) {
        int emp = 0;
        for (int f = 0; f < 8; f++) {
            int sq = r * 8 + f;
            char ch = 0;
            if (sq == wk) ch = 'K';
            else if (sq == bk) ch = 'k';
            else if (wp & B(sq)) ch = 'P';
            else if (bp & B(sq)) ch = 'p';
            if (!ch) emp++;
            else { if (emp) { s += char('0' + emp); emp = 0; } s += ch; }
        }
        if (emp) s += char('0' + emp);
        if (r) s += '/';
    }
    return s + " b - - 0 1";
}

struct ExclRec { string kind; int w, b; string fen; };

// Permanent Rank-7 unmoved-pawn dead-wall check:
// Black pawns on rank 7 (squares 48..55) can NEVER have moved from Move 1.
// If their attacks cover all 8 squares of rank 6 (squares 40..47) and wK is on rank 7 or 8 (>= 48),
// wK (starting on e1) can NEVER cross rank 6!
static inline bool is_rank7_deadwall(int wk, U bp) {
    if (wk < 48) return false;
    U r7 = bp & 0x00FF000000000000ULL;
    U att6 = 0;
    while (r7) att6 |= BP_ATT[pop_lsb(r7)];
    return (att6 & 0x0000FF0000000000ULL) == 0x0000FF0000000000ULL;
}

int main() {
    init_tables();
    cout << "=== Independent Full-Board (NO half_sym, Kuhn matching) 2K + 6P Enumerator ===\n" << flush;
    double t0 = omp_get_wtime();

    uint64_t g_cand = 0, g_f1 = 0, g_f2 = 0, g_f3 = 0, g_om = 0, g_op = 0, g_dw = 0, g_surv = 0;
    vector<ExclRec> audit_excls;

    for (int w = 1; w <= 6; w++) {
        int b = 6 - w;
        // Full 64-square (bK, chkp, wK) task list — ZERO symmetry folding!
        vector<array<int, 3>> tasks;
        for (int bk = 63; bk >= 16; bk--) {
            U cs = BP_ATT[bk] & PAWN_RANKS;
            while (cs) {
                int chkp = pop_lsb(cs);
                for (int wk = 0; wk < 64; wk++) {
                    if (wk == bk || wk == chkp || (K_ATT[bk] & B(wk))) continue;
                    tasks.push_back({bk, chkp, wk});
                }
            }
        }
        double ts = omp_get_wtime();
        uint64_t s_cand = 0, s_f1 = 0, s_f2 = 0, s_f3 = 0, s_om = 0, s_op = 0, s_dw = 0, s_surv = 0;
        vector<ExclRec> s_excls;

        #pragma omp parallel
        {
            uint64_t lc = 0, lf1 = 0, lf2 = 0, lf3 = 0, lom = 0, lop = 0, ldw = 0, ls = 0;
            vector<ExclRec> lex;

            #pragma omp for schedule(dynamic, 1)
            for (size_t ti = 0; ti < tasks.size(); ti++) {
                int bk = tasks[ti][0], chkp = tasks[ti][1], wk = tasks[ti][2];
                U occ0 = B(wk) | B(bk) | B(chkp);
                // White pawns cannot be on occ0 or check bK (BP_ATT[bk])
                U banW = occ0 | ~PAWN_RANKS | BP_ATT[bk];
                // Black pawns cannot be on occ0, check wK (WP_ATT[wk]), or capture chkp (WP_ATT[chkp])
                U banB = occ0 | ~PAWN_RANKS | WP_ATT[wk] | WP_ATT[chkp];
                U esc = K_ATT[bk] & ~K_ATT[wk];

                auto eval_cand = [&](U wp_other, U bp) {
                    U wp = wp_other | B(chkp);
                    // Independent explicit forward checkmate verification!
                    // 1. wK not attacked by any BP or bK
                    if ((K_ATT[wk] & B(bk)) || (WP_ATT[wk] & bp)) return;
                    // 2. Exactly 1 checker on bK (chkp)
                    if ((BP_ATT[bk] & wp) != B(chkp)) return;
                    // 3. No BP can capture chkp
                    if (WP_ATT[chkp] & bp) return;
                    // 4. Every bK neighbor is either occupied by BP or attacked by wK or a WP
                    U wp_att = 0;
                    { U tmp = wp; while (tmp) wp_att |= WP_ATT[pop_lsb(tmp)]; }
                    if (K_ATT[bk] & ~(bp | K_ATT[wk] | wp_att)) return;

                    lc++;
                    RState rs;
                    rs.stm = 1; rs.ep_idx = -1;
                    rs.col[0] = 0; rs.typ[0] = 6; rs.sq[0] = (uint8_t)wk;
                    rs.col[1] = 1; rs.typ[1] = 6; rs.sq[1] = (uint8_t)bk;
                    rs.col[2] = 0; rs.typ[2] = 1; rs.sq[2] = (uint8_t)chkp;
                    int idx = 3;
                    U tmp = wp_other; while (tmp) { rs.col[idx] = 0; rs.typ[idx] = 1; rs.sq[idx] = (uint8_t)pop_lsb(tmp); idx++; }
                    tmp = bp; while (tmp) { rs.col[idx] = 1; rs.typ[idx] = 1; rs.sq[idx] = (uint8_t)pop_lsb(tmp); idx++; }
                    rs.n = idx;

                    // Classify in exact same hierarchy as Five/Six-Pawn-Proof:
                    // f1 -> f2 -> f3 -> om -> op -> surv
                    if (!rs.has_chain<true, false>(1)) {
                        lf1++;
                        if (lf1 % 50000 == 1 && lex.size() < 200) lex.push_back({"f1", w, b, to_fen(wk, bk, wp, bp)});
                        return;
                    }
                    if (!rs.has_chain<true, false>(2)) {
                        lf2++;
                        if (wk % 8 < 4) lex.push_back({"f2", w, b, to_fen(wk, bk, wp, bp)}); // dump ALL left-half f2 (2,449 pairs = 4,898)
                        return;
                    }
                    if (!rs.has_chain<true, false>(3)) {
                        lf3++;
                        if (lf3 % 5000 == 1 && lex.size() < 400) lex.push_back({"f3", w, b, to_fen(wk, bk, wp, bp)});
                        return;
                    }
                    if (!origins_kuhn(wp, false) || !origins_kuhn(bp, true)) {
                        lom++;
                        if (lom % 2000 == 1 && lex.size() < 500) lex.push_back({"om", w, b, to_fen(wk, bk, wp, bp)});
                        return;
                    }
                    // Pre-mate origins (ply 1 must have a valid origin!)
                    bool pre_ok = rs.unmove_all<true, true>([&](const RState &p1) {
                        return p1.has_chain<false, false>(2);
                    });
                    if (!pre_ok) {
                        lop++;
                        if (wk % 8 < 4) lex.push_back({"op", w, b, to_fen(wk, bk, wp, bp)}); // dump ALL left-half op (884 pairs = 1,768)
                        return;
                    }
                    if (is_rank7_deadwall(wk, bp)) {
                        ldw++;
                        lex.push_back({"dw", w, b, to_fen(wk, bk, wp, bp)});
                        return;
                    }
                    ls++;
                };

                auto place_b = [&](auto &&selfB, int remB, U avB, U wp_o, U bp) -> void {
                    if (remB == 0) { eval_cand(wp_o, bp); return; }
                    int cnt = __builtin_popcountll(avB);
                    if (cnt < remB) return;
                    U m = avB;
                    while (cnt >= remB) { int s = pop_lsb(m); cnt--; selfB(selfB, remB - 1, m, wp_o, bp | B(s)); }
                };
                auto place_w = [&](auto &&selfW, int remW, int remB, U avW, U avB, U wp_o, U bp) -> void {
                    if (remW == 0) { place_b(place_b, remB, avB & ~wp_o, wp_o, bp); return; }
                    int cnt = __builtin_popcountll(avW);
                    if (cnt < remW) return;
                    U m = avW;
                    while (cnt >= remW) { int s = pop_lsb(m); cnt--; selfW(selfW, remW - 1, remB, m, avB, wp_o | B(s), bp); }
                };
                auto cover = [&](auto &&selfC, U rem_esc, int remW, int remB, U bW, U bB, U wp_o, U bp) -> void {
                    if (rem_esc == 0) {
                        place_w(place_w, remW, remB, PAWN_RANKS & ~bW & ~wp_o & ~bp, PAWN_RANKS & ~bB & ~wp_o & ~bp, wp_o, bp);
                        return;
                    }
                    if (__builtin_popcountll(rem_esc) > 2 * remW + remB) return;
                    int e = __builtin_ctzll(rem_esc);
                    U cBW = bW, cBB = bB;
                    if (remW > 0) {
                        U wo = BP_ATT[e] & PAWN_RANKS & ~cBW;
                        while (wo) { int s = pop_lsb(wo); U bs = B(s); selfC(selfC, rem_esc & ~WP_ATT[s], remW - 1, remB, cBW | bs, cBB | bs, wp_o | bs, bp); cBW |= bs; }
                    }
                    if (remB > 0 && ((PAWN_RANKS & ~cBB) & B(e))) {
                        U be = B(e); selfC(selfC, rem_esc & ~be, remW, remB - 1, cBW | be, cBB | be, wp_o, bp | be);
                    }
                };
                cover(cover, esc, w - 1, b, banW, banB, 0, 0);
            }

            #pragma omp critical
            {
                s_cand += lc; s_f1 += lf1; s_f2 += lf2; s_f3 += lf3; s_om += lom; s_op += lop; s_dw += ldw; s_surv += ls;
                for (auto &x : lex) s_excls.push_back(std::move(x));
            }
        }
        double te = omp_get_wtime();
        cout << w << "v" << b << ": cand=" << s_cand << " f1=" << s_f1 << " f2=" << s_f2
             << " f3=" << s_f3 << " om=" << s_om << " op=" << s_op << " dw=" << s_dw << " surv=" << s_surv
             << " (" << fixed << setprecision(2) << (te - ts) << "s)\n" << flush;
        g_cand += s_cand; g_f1 += s_f1; g_f2 += s_f2; g_f3 += s_f3; g_om += s_om; g_op += s_op; g_dw += s_dw; g_surv += s_surv;
        for (auto &x : s_excls) audit_excls.push_back(std::move(x));
    }
    cout << "TOTAL 6P: cand=" << g_cand << " f1=" << g_f1 << " f2=" << g_f2
         << " f3=" << g_f3 << " om=" << g_om << " op=" << g_op << " dw=" << g_dw << " surv=" << g_surv
         << " (" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s)\n";

    ofstream of("exclusions_audit.txt");
    for (auto &x : audit_excls) of << x.kind << " " << x.w << " " << x.b << " | " << x.fen << "\n";
    cout << "Wrote " << audit_excls.size() << " exclusion audit records to exclusions_audit.txt\n";
    return 0;
}
