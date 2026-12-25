#include "chess6.hpp"
#include <omp.h>
#include <chrono>
#include <fstream>
#include <iomanip>

using namespace c6;

struct RowStats {
    std::string id;
    long long geometric = 0;
    long long ep_escape_rejected = 0;
    long long fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0;
    long long static_now = 0;
    long long static_d1 = 0, static_d2 = 0, static_d3 = 0, static_d4 = 0;
    long long surv_with_rights = 0;
    long long retained_rights = 0;
    long long surv_boards = 0;
    long long surv_opp_b = 0;   // for BB: opposite-color bishops (boards)
    long long surv_same_b = 0;  // for BB: same-color bishops (boards)
    double secs = 0.0;
};

RowStats scan_six(const std::string &id) {
    auto t0 = std::chrono::steady_clock::now();
    int w1 = TYPES.find(id[0]);
    int w2 = TYPES.find(id[1]);
    int d1 = TYPES.find(id[2]);
    int d2 = TYPES.find(id[3]);

    U w1_mask = (typ(w1) == P) ? PAWN_MASK : ~0ULL;
    U w2_mask = (typ(w2) == P) ? PAWN_MASK : ~0ULL;
    U d1_mask = (typ(d1) == P) ? PAWN_MASK : ~0ULL;
    U d2_mask = (typ(d2) == P) ? PAWN_MASK : ~0ULL;

    RowStats total;
    total.id = id;

    // Build list of (c, i) work units for balanced OpenMP dynamic scheduling
    struct Task { int c; int i; };
    std::vector<Task> tasks;
    tasks.reserve(4096);
    for (int c = 0; c < 64; c++) {
        U m = w1_mask & ~bit(c);
        while (m) {
            int i = pop(m);
            tasks.push_back({c, i});
        }
    }

    #pragma omp parallel
    {
        RowStats loc;
        Position f;
        f.n0 = 6;
        f.h[0] = K; f.h[1] = k;
        f.h[2] = w1; f.h[3] = w2;
        f.h[4] = d1; f.h[5] = d2;

        #pragma omp for schedule(dynamic, 4)
        for (size_t ti = 0; ti < tasks.size(); ti++) {
            int c = tasks[ti].c;
            int i = tasks[ti].i;
            f.s[1] = c;
            f.s[2] = i;
            bool i_checks = (checks[w1][c] & bit(i)) != 0;

            U js = w2_mask & ~(bit(c) | bit(i));
            if (w1 == w2) js &= ~(bit(i) | (bit(i) - 1));
            if (!i_checks) js &= checks[w2][c];

            while (js) {
                int j = pop(js);
                f.s[3] = j;
                U ij = bit(i) | bit(j);
                U cij = bit(c) | ij;

                U us = d1_mask & ~cij;
                while (us) {
                    int u = pop(us);
                    f.s[4] = u;
                    U vs = d2_mask & ~(cij | bit(u));
                    if (d1 == d2) vs &= ~(bit(u) | (bit(u) - 1));

                    while (vs) {
                        int v = pop(vs);
                        f.s[5] = v;
                        U uv = bit(u) | bit(v);
                        U attacked = cover_mask(w1, i, bit(j) | uv)
                                   | cover_mask(w2, j, bit(i) | uv)
                                   | uv;
                        if (!(attacked & bit(c))) continue;
                        U kings = ~(cij | uv | att[k][c]);
                        U open = att[k][c] & ~attacked;
                        while (open && kings) kings &= att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings);
                            f.s[0] = a;
                            if (!f.mating()) continue;

                            int possible = 0;
                            for (int q = 2; q < 6; q++) {
                                possible |= piece_rights(f.s[0], f.s[1], f.h[q], f.s[q]);
                            }
                            for (int h = possible;; h = (h - 1) & possible) {
                                f.rights = h;
                                loc.geometric++;

                                if (!f.chain_pure(4, true)) {
                                    int d = 4;
                                    while (d > 1 && !f.chain_pure(d - 1, true)) d--;
                                    if (d == 1) {
                                        loc.fail1++;
                                        if (f.chain_pure(1, false)) loc.ep_escape_rejected++;
                                    } else if (d == 2) loc.fail2++;
                                    else if (d == 3) loc.fail3++;
                                    else if (d == 4) loc.fail4++;
                                } else if (!f.static_ok()) {
                                    loc.static_now++;
                                } else if (!f.chain_with_static(4, true)) {
                                    int d = 4;
                                    while (d > 1 && !f.chain_with_static(d - 1, true)) d--;
                                    if (d == 1) loc.static_d1++;
                                    else if (d == 2) loc.static_d2++;
                                    else if (d == 3) loc.static_d3++;
                                    else if (d == 4) loc.static_d4++;
                                } else {
                                    loc.surv_with_rights++;
                                    if (h == 0) {
                                        loc.surv_boards++;
                                        if (w1 == B && w2 == B) {
                                            int c1 = ((i >> 3) + (i & 7)) & 1;
                                            int c2 = ((j >> 3) + (j & 7)) & 1;
                                            if (c1 != c2) loc.surv_opp_b++;
                                            else loc.surv_same_b++;
                                        }
                                    } else {
                                        loc.retained_rights++;
                                    }
                                }
                                if (!h) break;
                            }
                        }
                    }
                }
            }
        }

        #pragma omp critical
        {
            total.geometric += loc.geometric;
            total.ep_escape_rejected += loc.ep_escape_rejected;
            total.fail1 += loc.fail1;
            total.fail2 += loc.fail2;
            total.fail3 += loc.fail3;
            total.fail4 += loc.fail4;
            total.static_now += loc.static_now;
            total.static_d1 += loc.static_d1;
            total.static_d2 += loc.static_d2;
            total.static_d3 += loc.static_d3;
            total.static_d4 += loc.static_d4;
            total.surv_with_rights += loc.surv_with_rights;
            total.retained_rights += loc.retained_rights;
            total.surv_boards += loc.surv_boards;
            total.surv_opp_b += loc.surv_opp_b;
            total.surv_same_b += loc.surv_same_b;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    total.secs = std::chrono::duration<double>(t1 - t0).count();
    return total;
}

int main() {
    setup_tables();
    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::vector<std::string> invs;
    for (const auto &w : winners) {
        for (size_t i = 0; i < defs.size(); i++) {
            for (size_t j = i; j < defs.size(); j++) {
                invs.push_back(w + defs[i] + defs[j]);
            }
        }
    }

    std::ofstream csv("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/scan45_ub.csv");
    csv << "inventory,geometric,ep_escape_rej,fail1,fail2,fail3,fail4,static_now,static_d1,static_d2,static_d3,static_d4,surv_with_rights,retained_rights,surv_boards,surv_opp_b,surv_same_b,secs\n";

    long long grand_geom = 0, grand_surv_wr = 0, grand_surv_b = 0, grand_rights = 0;
    for (const auto &id : invs) {
        auto st = scan_six(id);
        grand_geom += st.geometric;
        grand_surv_wr += st.surv_with_rights;
        grand_surv_b += st.surv_boards;
        grand_rights += st.retained_rights;

        csv << st.id << "," << st.geometric << "," << st.ep_escape_rejected << ","
            << st.fail1 << "," << st.fail2 << "," << st.fail3 << "," << st.fail4 << ","
            << st.static_now << "," << st.static_d1 << "," << st.static_d2 << ","
            << st.static_d3 << "," << st.static_d4 << ","
            << st.surv_with_rights << "," << st.retained_rights << "," << st.surv_boards << ","
            << st.surv_opp_b << "," << st.surv_same_b << "," << std::fixed << std::setprecision(2) << st.secs << "\n";
        csv.flush();

        std::cout << st.id
                  << " geom=" << st.geometric
                  << " f1=" << st.fail1 << "(ep=" << st.ep_escape_rejected << ")"
                  << " f2=" << st.fail2 << " f3=" << st.fail3 << " f4=" << st.fail4
                  << " st0=" << st.static_now
                  << " sd=" << st.static_d1 << "/" << st.static_d2 << "/" << st.static_d3 << "/" << st.static_d4
                  << " surv_b=" << st.surv_boards << " rights=" << st.retained_rights
                  << " (" << std::fixed << std::setprecision(2) << st.secs << "s)" << std::endl;
    }
    std::cout << "=== GRAND TOTAL (45 inventories) ===\n"
              << "geometric=" << grand_geom
              << " surv_with_rights=" << grand_surv_wr
              << " retained_rights=" << grand_rights
              << " surv_boards=" << grand_surv_b << std::endl;
    return 0;
}
