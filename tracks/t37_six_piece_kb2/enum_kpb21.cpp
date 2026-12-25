#include "chess6.hpp"
#include <omp.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <vector>

using namespace c6;
namespace fs = std::filesystem;

inline uint64_t pack_pos(const Position &f) {
    uint64_t code = 0;
    for (int i = 0; i < 6; i++) code |= (uint64_t(f.s[i]) << (6 * i));
    return code;  // placement-only (rights=0)
}

struct KpbStats {
    std::string id;
    long long geom = 0;
    long long static0 = 0;
    long long f1 = 0, f2 = 0, f3 = 0, f4 = 0, f5 = 0, f6 = 0;
    long long surv = 0;
    double secs = 0.0;
};

KpbStats scan_kpb_inv(const std::string &id, const std::string &surv_dir, const std::string &ex_dir) {
    auto t0 = std::chrono::steady_clock::now();
    int p0 = TYPES.find(id[0]);
    int p1 = TYPES.find(id[1]);
    int p2 = TYPES.find(id[2]);
    int p3 = TYPES.find(id[3]);
    int nw = 0;
    for (int x : {p0, p1, p2, p3}) if (col(x) == 0) nw++;
    assert(nw == 3 || nw == 4);

    U m0 = (typ(p0) == P) ? PAWN_MASK : ~0ULL;
    U m1 = (typ(p1) == P) ? PAWN_MASK : ~0ULL;
    U m2 = (typ(p2) == P) ? PAWN_MASK : ~0ULL;
    U m3 = (typ(p3) == P) ? PAWN_MASK : ~0ULL;

    struct Task { int c; int s0; };
    std::vector<Task> tasks;
    tasks.reserve(4096);
    for (int c = 0; c < 64; c++) {
        U u = m0 & ~bit(c);
        while (u) tasks.push_back({c, pop(u)});
    }

    int nthreads = omp_get_max_threads();
    std::vector<std::vector<uint64_t>> thread_surv(nthreads);
    std::vector<std::vector<std::string>> thread_f5(nthreads);

    KpbStats tot;
    tot.id = id;

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        auto &my_surv = thread_surv[tid];
        auto &my_f5 = thread_f5[tid];
        my_surv.reserve(200000);

        KpbStats loc;
        Position f;
        f.n0 = 6; f.t = 1; f.rights = 0;
        f.h[0] = K; f.h[1] = k;
        f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;

        #pragma omp for schedule(dynamic, 4)
        for (size_t ti = 0; ti < tasks.size(); ti++) {
            int c = tasks[ti].c;
            int s0 = tasks[ti].s0;
            f.s[1] = c; f.s[2] = s0;
            bool c0 = (checks[p0][c] & bit(s0)) != 0;

            U u1s = m1 & ~(bit(c) | bit(s0));
            if (p0 == p1) u1s &= ~(bit(s0) | (bit(s0) - 1));
            while (u1s) {
                int s1 = pop(u1s);
                f.s[3] = s1;
                bool c01 = c0 || ((checks[p1][c] & bit(s1)) != 0);

                U u2s = m2 & ~(bit(c) | bit(s0) | bit(s1));
                if (p1 == p2) u2s &= ~(bit(s1) | (bit(s1) - 1));
                if (nw == 3 && !c01) u2s &= checks[p2][c];
                while (u2s) {
                    int s2 = pop(u2s);
                    f.s[4] = s2;
                    bool c012 = c01 || ((checks[p2][c] & bit(s2)) != 0);

                    U u3s = m3 & ~(bit(c) | bit(s0) | bit(s1) | bit(s2));
                    if (p2 == p3) u3s &= ~(bit(s2) | (bit(s2) - 1));
                    if (nw == 4 && !c012) u3s &= checks[p3][c];
                    while (u3s) {
                        int s3 = pop(u3s);
                        f.s[5] = s3;

                        U b0 = bit(s0), b1 = bit(s1), b2 = bit(s2), b3 = bit(s3);
                        U quad = b0 | b1 | b2 | b3;
                        U attacked = cover_mask(p0, s0, b1 | b2 | b3)
                                   | cover_mask(p1, s1, b0 | b2 | b3)
                                   | cover_mask(p2, s2, b0 | b1 | b3)
                                   | (col(p3) ? b3 : cover_mask(p3, s3, b0 | b1 | b2));
                        if (!(attacked & bit(c))) continue;
                        U kings = ~(quad | bit(c) | att[k][c]);
                        U open = att[k][c] & ~attacked;
                        while (open && kings) kings &= att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings);
                            f.s[0] = a;
                            if (!f.mating()) continue;
                            loc.geom++;

                            // Classify by first failure in exact static + depth 1..6 order!
                            if (!f.static_ok()) {
                                loc.static0++;
                            } else if (!f.chain_with_static(1, true)) {
                                loc.f1++;
                            } else if (!f.chain_with_static(2, true)) {
                                loc.f2++;
                            } else if (!f.chain_with_static(3, true)) {
                                loc.f3++;
                            } else if (!f.chain_with_static(4, true)) {
                                loc.f4++;
                            } else if (!f.chain_with_static(5, true)) {
                                loc.f5++;
                                my_f5.push_back(id + "\t" + f.to_fen());
                            } else if (!f.chain_with_static(6, true)) {
                                loc.f6++;
                                my_f5.push_back(id + "\tF6\t" + f.to_fen());
                            } else {
                                loc.surv++;
                                my_surv.push_back(pack_pos(f));
                            }
                        }
                    }
                }
            }
        }

        #pragma omp critical
        {
            tot.geom += loc.geom;
            tot.static0 += loc.static0;
            tot.f1 += loc.f1; tot.f2 += loc.f2; tot.f3 += loc.f3;
            tot.f4 += loc.f4; tot.f5 += loc.f5; tot.f6 += loc.f6;
            tot.surv += loc.surv;
        }
    }

    std::string fname = "w" + std::to_string(nw) + "_" + id;
    std::ofstream out(surv_dir + "/" + fname + ".bin", std::ios::binary);
    for (const auto &v : thread_surv) {
        if (!v.empty()) out.write(reinterpret_cast<const char *>(v.data()), v.size() * sizeof(uint64_t));
    }

    std::vector<std::string> all_f5;
    for (auto &v : thread_f5) all_f5.insert(all_f5.end(), v.begin(), v.end());
    if (!all_f5.empty()) {
        std::sort(all_f5.begin(), all_f5.end());
        std::ofstream ex(ex_dir + "/" + fname + "_f5.tsv");
        for (const auto &s : all_f5) ex << s << "\n";
    }

    tot.secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return tot;
}

int main() {
    setup_tables();
    std::string surv_dir = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/surv_kpb21";
    std::string ex_dir = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/ex_kpb21";
    fs::create_directories(surv_dir);
    fs::create_directories(ex_dir);

    // All 21 remaining K+P+B+... inventories (15 w=3 + 6 w=4)
    // Note: order identical pieces consecutively!
    std::vector<std::string> invs = {
        // K+PPB vs K+1 (5)
        "PPBp", "PPBn", "PPBb", "PPBr", "PPBq",
        // K+PNB vs K+1 (5)
        "PNBp", "PNBn", "PNBb", "PNBr", "PNBq",
        // K+PBB vs K+1 (5)
        "PBBp", "PBBn", "PBBb", "PBBr", "PBBq",
        // K+P+B+2 vs K (6)
        "PPPB", "PPNB", "PPBB", "PNNB", "PNBB", "PBBB"
    };

    std::ofstream csv("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/kpb21_depth6.csv");
    csv << "inventory,geometric,static0,fail1,fail2,fail3,fail4,fail5,fail6,surv_d6,secs\n";

    long long g_geom = 0, g_st0 = 0, g_f1 = 0, g_f2 = 0, g_f3 = 0, g_f4 = 0, g_f5 = 0, g_f6 = 0, g_surv = 0;
    for (const auto &id : invs) {
        auto st = scan_kpb_inv(id, surv_dir, ex_dir);
        g_geom += st.geom; g_st0 += st.static0;
        g_f1 += st.f1; g_f2 += st.f2; g_f3 += st.f3; g_f4 += st.f4; g_f5 += st.f5; g_f6 += st.f6;
        g_surv += st.surv;
        csv << st.id << "," << st.geom << "," << st.static0 << ","
            << st.f1 << "," << st.f2 << "," << st.f3 << "," << st.f4 << "," << st.f5 << "," << st.f6 << ","
            << st.surv << "," << std::fixed << std::setprecision(2) << st.secs << "\n";
        csv.flush();
        std::cout << st.id << " geom=" << st.geom << " st0=" << st.static0
                  << " f1=" << st.f1 << " f2=" << st.f2 << " f3=" << st.f3
                  << " f4=" << st.f4 << " f5=" << st.f5 << " f6=" << st.f6
                  << " surv=" << st.surv << " (" << st.secs << "s)" << std::endl;
    }
    std::cout << "=== KPB21 DEPTH-6 TOTAL ===\n"
              << "geom=" << g_geom << " st0=" << g_st0
              << " f1=" << g_f1 << " f2=" << g_f2 << " f3=" << g_f3
              << " f4=" << g_f4 << " f5=" << g_f5 << " f6=" << g_f6
              << " surv_d6=" << g_surv << std::endl;
    return 0;
}
