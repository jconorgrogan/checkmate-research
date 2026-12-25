#include <bits/stdc++.h>
#include "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/common.h"

int main() {
    setup();
    string base = "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/prefixes/";
    set<U> sigs6, sigs7;
    map<string, int> mat6_sigs, mat7_sigs;
    for (string fn : {"biggergames", "smaller"}) {
        ifstream in(base + fn);
        string ln;
        while (getline(in, ln)) {
            if (ln.empty()) continue;
            auto f = readgame(ln);
            if (f.n0 == 6 || f.n0 == 7) {
                Position g = f;
                U s = sig(g);
                string m;
                for (int j = 2; j < f.n0; j++) m.push_back(types[f.h[j]]);
                sort(m.begin(), m.end());
                if (f.n0 == 6) {
                    if (sigs6.insert(s).second) mat6_sigs[m]++;
                } else {
                    if (sigs7.insert(s).second) mat7_sigs[m]++;
                }
            }
        }
    }
    cout << "Unique 6-piece sigs: " << sigs6.size() << " across " << mat6_sigs.size() << " multisets\n";
    cout << "Unique 7-piece sigs: " << sigs7.size() << " across " << mat7_sigs.size() << " multisets\n";

    // Check coverage of KB/KR/KQ vs K+3 (105 multisets)
    string b5 = "pnbrq";
    for (char w : {'B', 'R', 'Q'}) {
        int covered = 0, missing = 0;
        vector<string> miss_list;
        for (int a = 0; a < 5; a++)
        for (int b = a; b < 5; b++)
        for (int c = b; c < 5; c++) {
            string m; m += w; m += b5[a]; m += b5[b]; m += b5[c];
            sort(m.begin(), m.end());
            if (mat6_sigs.count(m)) covered++;
            else { missing++; miss_list.push_back(m); }
        }
        cout << "K" << w << " vs K+3: covered=" << covered << "/35 missing=" << missing;
        for (auto &x : miss_list) cout << " " << x;
        cout << "\n";
    }
    // Check coverage of ALL 120 Bishop-only-heavy (K+B+{P,N,B} vs K+rest)
    auto gen_ms = [&](const string &alph, int k) {
        vector<string> res; string cur;
        auto rec = [&](auto &&self, int start, int rem) -> void {
            if (rem == 0) { res.push_back(cur); return; }
            for (int i = start; i < (int)alph.size(); i++) { cur.push_back(alph[i]); self(self, i, rem - 1); cur.pop_back(); }
        };
        rec(rec, 0, k); return res;
    };
    int b_cov = 0, b_tot = 0;
    for (int w = 1; w <= 4; w++) {
        for (auto &wm : gen_ms("PNB", w)) {
            if (wm.find('B') == string::npos) continue;
            for (auto &bm : gen_ms(b5, 4 - w)) {
                string m = wm + bm; sort(m.begin(), m.end());
                b_tot++;
                if (mat6_sigs.count(m)) b_cov++;
            }
        }
    }
    cout << "All 120 K+B+{P,N,B} multisets: covered=" << b_cov << "/" << b_tot << "\n";
    return 0;
}
