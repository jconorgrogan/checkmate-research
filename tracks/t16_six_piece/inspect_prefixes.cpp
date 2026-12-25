#include <bits/stdc++.h>
#include "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/common.h"

int main() {
    setup();
    string base = "/Users/computer/checkmate-work/extracted/Checkmate-Bounds/Prior/Checkmate-Ledger/Prior/Checkmate-First-Principles/Small/Checkmate-Five/prefixes/";
    for (string fn : {"games", "full", "biggergames", "smaller"}) {
        ifstream in(base + fn);
        map<int, int> sz;
        map<string, int> mats6;
        string ln;
        int total = 0;
        while (getline(in, ln)) {
            if (ln.empty()) continue;
            auto f = readgame(ln);
            sz[f.n0]++;
            total++;
            if (f.n0 == 6) {
                string m;
                for (int j = 2; j < 6; j++) m.push_back(types[f.h[j]]);
                sort(m.begin(), m.end());
                mats6[m]++;
            }
        }
        cout << fn << " total=" << total << " sizes:";
        for (auto &[k, v] : sz) cout << " " << k << ":" << v;
        cout << " distinct6mats=" << mats6.size() << "\n";
        if (!mats6.empty()) {
            int shown = 0;
            for (auto &[k, v] : mats6) {
                if (shown++ < 15) cout << "  " << k << ":" << v;
            }
            cout << "\n";
        }
    }
    return 0;
}
