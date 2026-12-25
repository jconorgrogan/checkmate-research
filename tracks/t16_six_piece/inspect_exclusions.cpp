#include "engine.h"
#include <omp.h>

int main() {
    const auto &tb = T();
    // 1. Dump ALL fail2 (and check if ANY fail5!) in Bppb, Bpbb, Rppr, Rpnr!
    vector<string> p1_f2 = {"Bppb", "Bpbb", "Rppr", "Rpnr"};
    ofstream out("/Users/computer/checkmate-work/tracks/t16_six_piece/p1_fail2_fens.tsv");
    for (const string &id : p1_f2) {
        int p4[4];
        for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
        sort(p4, p4 + 4);
        U m0[4];
        for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;
        vector<string> f2s;
        uint64_t fail5 = 0;
        #pragma omp parallel
        {
            Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
            for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
            vector<string> lf2;
            uint64_t lf5 = 0;
            #pragma omp for schedule(dynamic, 1)
            for (int c = 0; c < 64; c++) {
                f.s[1] = c;
                U bk_att = tb.att[k][c], base_kings = ~(bit(c) | bk_att);
                U w_cands = m0[0] & tb.checks[p4[0]][c];
                while (w_cands) {
                    int wsq = pop(w_cands); f.s[2] = wsq;
                    U ray = tb.lineTo[wsq][c], w_att = tb.att[p4[0]][wsq];
                    U forb0 = bit(c) | bit(wsq) | ray;
                    U c1 = m0[1] & ~forb0;
                    while (c1) {
                        int s1 = pop(c1); f.s[3] = s1;
                        U o1 = bit(wsq) | bit(s1);
                        if (__builtin_popcountll(bk_att & ~w_att & ~o1) > 5) continue;
                        U c2 = m0[2] & ~(forb0 | bit(s1));
                        if (p4[2] == p4[1]) c2 &= ~(bit(s1) | (bit(s1) - 1));
                        while (c2) {
                            int s2 = pop(c2); f.s[4] = s2;
                            U o2 = o1 | bit(s2);
                            U eu = bk_att & ~w_att & ~o2;
                            int nu = __builtin_popcountll(eu);
                            if (nu > 4) continue;
                            U ks = base_kings & ~o2, eu2 = eu;
                            while (eu2 && ks) ks &= tb.att[K][pop(eu2)];
                            U c3 = m0[3] & ~(forb0 | bit(s1) | bit(s2));
                            if (p4[3] == p4[2]) c3 &= ~(bit(s2) | (bit(s2) - 1));
                            if (!ks) c3 &= eu;
                            while (c3) {
                                int s3 = pop(c3); f.s[5] = s3;
                                U nocc = o2 | bit(s3);
                                U cv = cover(p4[0], wsq, nocc ^ bit(wsq));
                                if (!(cv & bit(c))) continue;
                                U attacked = cv | bit(s1) | bit(s2) | bit(s3);
                                U kings = base_kings & ~nocc, open = bk_att & ~attacked;
                                while (open && kings) kings &= tb.att[K][pop(open)];
                                while (kings) {
                                    int a = pop(kings); f.s[0] = a;
                                    if (!f.mating()) continue;
                                    if (!f.static_ok(true)) continue;
                                    if (!f.viable(2, true, true)) {
                                        if (f.viable(1, true, true)) lf2.push_back(f.fen());
                                    } else if (f.viable(4, true, true) && !f.viable(5, true, true)) {
                                        lf5++;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            #pragma omp critical
            {
                for (auto &x : lf2) f2s.push_back(x);
                fail5 += lf5;
            }
        }
        sort(f2s.begin(), f2s.end());
        cout << id << ": fail2=" << f2s.size() << " fail5=" << fail5 << "\n";
        for (auto &x : f2s) {
            cout << "  " << x << "\n";
            out << id << "\t" << x << "\n";
        }
    }
    return 0;
}
