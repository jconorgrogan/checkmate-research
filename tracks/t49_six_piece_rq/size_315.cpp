// Fast stratified estimator of geometric checkmate counts across ALL 315 untouched
// 6-piece Rook/Queen winner inventories (w >= 2, #R + #Q >= 1).
// Samples 4 representative bk squares (a1 corner, d1 edge, b2 near-corner, d4 center)
// plus rank-8 mirrors (a8, d8, b7, d5) -> 8 squares with exact geometric weights summing to 64!
#include "engine49.h"
#include <omp.h>

static void gen_ms(const string &alph, int k, int start, string &cur, vector<string> &out) {
    if ((int)cur.size() == k) { out.push_back(cur); return; }
    for (int i = start; i < (int)alph.size(); i++) {
        cur.push_back(alph[i]);
        gen_ms(alph, k, i, cur, out);
        cur.pop_back();
    }
}

uint64_t est_inv(const string &id) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    // 4 fast stratified squares (d1 edge, d8 edge, d4 center, c7 near-edge) summing to 64
    const pair<int, int> samples[4] = {
        {3, 14}, {59, 14}, {27, 20}, {50, 16}
    };
    uint64_t total = 0;
    Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
    for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

    for (int si = 0; si < 4; si++) {
        int c = samples[si].first, wt = samples[si].second;
        f.s[1] = c;
        U bk_att = tb.att[k][c], base_kings = ~(bit(c) | bk_att);
        uint64_t cnt = 0;
        auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
            int pc = p4[d]; bool is_blk = col(pc);
            U cand = m0[d] & ~(occ_nonk | bit(c));
            if (d > 0 && pc == p4[d - 1]) { int prev = f.s[d + 1]; cand &= ~(bit(prev) | (bit(prev) - 1)); }
            if (!is_blk && d == wcount - 1 && !has_chk) cand &= tb.checks[pc][c];
            if (is_blk) {
                U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                int rem_blk = 4 - d;
                if (__builtin_popcountll(e_uncov) > 3 + rem_blk) return;
                if (rem_blk == 1) {
                    U ks = base_kings & ~occ_nonk, eu = e_uncov;
                    while (eu && ks) ks &= tb.att[K][pop(eu)];
                    if (!ks) cand &= e_uncov;
                }
            }
            while (cand) {
                int sq = pop(cand); f.s[d + 2] = sq;
                U nocc = occ_nonk | bit(sq);
                if (d < 3) {
                    U nw = w_att_upper; bool nc = has_chk;
                    if (!is_blk) { nw |= tb.att[pc][sq]; if (tb.checks[pc][c] & bit(sq)) nc = true; }
                    self(self, d + 1, nocc, nw, nc);
                } else {
                    U attacked = 0; bool chk_ok = false;
                    for (int i = 0; i < wcount; i++) {
                        U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                        attacked |= cv; if (cv & bit(c)) chk_ok = true;
                    }
                    if (!chk_ok) continue;
                    for (int i = wcount; i < 4; i++) attacked |= bit(f.s[i + 2]);
                    U kings = base_kings & ~nocc, open = bk_att & ~attacked;
                    while (open && kings) kings &= tb.att[K][pop(open)];
                    while (kings) {
                        int a = pop(kings); f.s[0] = a;
                        if (f.mating()) cnt++;
                    }
                }
            }
        };
        dfs(dfs, 0, 0, 0, false);
        total += cnt * wt;
    }
    return total;
}

int main() {
    vector<pair<string, string>> invs; // (family, inv)
    for (int w = 2; w <= 4; w++) {
        vector<string> ws, bs;
        string cur;
        gen_ms("PNBRQ", w, 0, cur, ws);
        cur.clear();
        gen_ms("pnbrq", 4 - w, 0, cur, bs);
        for (auto &wm : ws) {
            if (wm.find('R') == string::npos && wm.find('Q') == string::npos) continue;
            for (auto &bm : bs) invs.push_back({wm, wm + bm});
        }
    }
    cout << "Total untouched R/Q inventories (w>=2): " << invs.size() << "\n" << flush;
    assert(invs.size() == 315);

    // Quick sample of 1 representative per winner family (plus sum estimate)!
    map<string, vector<string>> by_w;
    for (auto &[wm, inv] : invs) by_w[wm].push_back(inv);
    cout << "Distinct winner families: " << by_w.size() << "\n" << flush;

    vector<pair<string, uint64_t>> fam_est;
    vector<string> fams;
    for (auto &[wm, _] : by_w) fams.push_back(wm);

    vector<uint64_t> est_vals(invs.size(), 0);
    double t0 = omp_get_wtime();
    // Estimate every 1st & middle & last inventory of each family, or ALL 315? Let's test speed on w=4 (55 invs) first!
    #pragma omp parallel for schedule(dynamic, 1)
    for (size_t i = 0; i < invs.size(); i++) {
        // For speed, only run full 8-sq sample on w=4 (55 invs) and representative invs of w=2,3?
        // Actually w=4 has only 55 invs; let's check how fast w=4 + 1/5 of w=2,3 is!
        const string &inv = invs[i].second;
        int w = 0; for (char c : inv) if (isupper(c)) w++;
        if (w == 4 || (w == 3 && inv[3] == 'n') || (w == 2 && inv[2] == 'p' && inv[3] == 'n')) {
            est_vals[i] = est_inv(inv);
        }
    }
    double dt = omp_get_wtime() - t0;
    cout << "Sampling done in " << fixed << setprecision(2) << dt << "s\n";

    map<string, pair<int, uint64_t>> sum_by_fam;
    for (size_t i = 0; i < invs.size(); i++) {
        if (est_vals[i] > 0) {
            sum_by_fam[invs[i].first].first++;
            sum_by_fam[invs[i].first].second += est_vals[i];
        }
    }
    uint64_t grand = 0;
    cout << "\nWinnerFamily | N_invs | Sampled | Est_Mean_Per_Inv | Est_Family_Total\n";
    for (auto &[wm, vec] : by_w) {
        auto [sc, ss] = sum_by_fam[wm];
        uint64_t mean = sc ? ss / sc : 0;
        uint64_t ftot = mean * vec.size();
        grand += ftot;
        cout << setw(12) << wm << " | " << setw(6) << vec.size() << " | " << setw(7) << sc
             << " | " << setw(16) << mean << " | " << setw(16) << ftot << "\n";
    }
    cout << "APPROX GRAND TOTAL ACROSS ALL 315 R/Q INVENTORIES: " << grand << " (" << (grand / 1e9) << "B)\n";
    return 0;
}
