#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <cassert>

using namespace clean_chess;

static const char PCHAR[12] = "-NnDdLlRrQq";
static int char_to_idx(char c) {
    for (int i = 0; i < 11; ++i) if (PCHAR[i] == c) return i;
    throw std::runtime_error(std::string("Bad piece char: ") + c);
}
static std::pair<Color, PieceType> idx_to_piece(int t) {
    switch (t) {
        case 1: return {WHITE, KNIGHT};
        case 2: return {BLACK, KNIGHT};
        case 3: return {WHITE, BISHOP};
        case 4: return {BLACK, BISHOP};
        case 5: return {WHITE, BISHOP};
        case 6: return {BLACK, BISHOP};
        case 7: return {WHITE, ROOK};
        case 8: return {BLACK, ROOK};
        case 9: return {WHITE, QUEEN};
        case 10: return {BLACK, QUEEN};
        default: throw std::runtime_error("Bad idx");
    }
}
static bool is_white_idx(int t) { return t >= 1 && (t % 2 == 1); }
static bool is_black_idx(int t) { return t >= 2 && (t % 2 == 0); }

static uint64_t parse_sq_set(const std::string& s) {
    uint64_t m = 0;
    std::istringstream iss(s);
    std::string w;
    while (iss >> w) {
        int sq = parse_square(w);
        assert(sq != NO_SQ);
        m |= bb_sq(sq);
    }
    return m;
}

static bool routing_safe(int t, int sq) {
    if (t == 1 && (sq == G6 || sq == F7)) return false;
    if (t == 2 && (sq == F2 || sq == G3)) return false;
    if ((t == 3 || t == 4) && !(BB_DARK_SQUARES & bb_sq(sq))) return false;
    if ((t == 5 || t == 6) && !(BB_LIGHT_SQUARES & bb_sq(sq))) return false;
    return true;
}

static uint64_t clean_attacks(int t, int sq, uint64_t occ) {
    auto [col, pt] = idx_to_piece(t);
    (void)col;
    switch (pt) {
        case KNIGHT: return knight_attacks(sq);
        case BISHOP: return bishop_attacks(sq, occ);
        case ROOK:   return rook_attacks(sq, occ);
        case QUEEN:  return queen_attacks(sq, occ);
        default: return 0;
    }
}

static std::array<int, 64> clean_bfs(int t, int start, uint64_t free_mask, uint64_t targ_mask) {
    std::array<int, 64> dist;
    dist.fill(-1);
    if (!routing_safe(t, start)) return dist;
    uint64_t occ = ~free_mask; // pieces outside free_mask act as blockers!
    std::vector<int> q;
    q.push_back(start);
    dist[start] = 0;
    uint64_t cand = free_mask | targ_mask;
    size_t qi = 0;
    while (qi < q.size()) {
        int u = q[qi++];
        // Moving from u: u itself is empty when moving, everything outside free_mask is occupied.
        // Wait: target squares might not be in free_mask; clean_attacks stops AT first blocker in occ,
        // which includes landing on a target square in occ, while not sliding through occ!
        uint64_t occ_u = occ & ~bb_sq(u);
        uint64_t atk = clean_attacks(t, u, occ_u) & cand;
        while (atk) {
            int v = std::countr_zero(atk);
            atk &= atk - 1;
            if (dist[v] != -1 || !routing_safe(t, v)) continue;
            dist[v] = dist[u] + 1;
            if (free_mask & bb_sq(v)) q.push_back(v);
        }
    }
    return dist;
}

static uint64_t mono_key(const std::string& w) {
    uint64_t m = 0;
    for (char c : w) {
        if (c != '-') {
            int t = char_to_idx(c);
            m += (1ULL << (4 * (t - 1)));
        }
    }
    return m;
}

struct WordRec {
    std::string w_end, w_start;
    int has_good;
    uint64_t mk_lo, mk_hi;
    std::vector<std::pair<int, int>> mvs1, mvs2;
    int cfg = -1;
};

static bool mk_test(uint64_t lo, uint64_t hi, int m) {
    return (m < 64) ? ((lo >> m) & 1ULL) : ((hi >> (m - 64)) & 1ULL);
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    const std::string ROOT = "/Users/computer/checkmate-work/tracks/t08_lower_bound";

    uint64_t MASK_EXCL = parse_sq_set("h8 g8 f8 g7 h7 f7 h6 h1");
    uint64_t MASK_A56 = ~MASK_EXCL;
    uint64_t MASK_A_LANE = parse_sq_set("a2 a3 a4 a5 a6 a7 a8");
    uint64_t MASK_W_GUARDS = parse_sq_set("f1 g1 g2 h2");
    uint64_t MASK_P1 = MASK_A56 & ~MASK_A_LANE & ~MASK_W_GUARDS;
    uint64_t MASK_H = parse_sq_set("c3 e4 b2 d3 d4 e2 g4 f4 f5 e5 d5 d6 b6 c6 g5 c4 d7 b7");
    uint64_t MASK_E = MASK_P1 & ~MASK_H;
    std::vector<int> bonus_order;
    {
        std::istringstream iss("g5 g4 f5 b6 c4 d7 e2 b2");
        std::string w;
        while (iss >> w) bonus_order.push_back(parse_square(w));
    }
    uint64_t MASK_BONUS = 0;
    for (int sq : bonus_order) MASK_BONUS |= bb_sq(sq);
    uint64_t MASK_RES_INIT = (MASK_H & ~MASK_BONUS) | (MASK_A_LANE & ~bb_sq(A8));

    assert(std::popcount(MASK_EXCL) == 8);
    assert(std::popcount(MASK_A56) == 56);
    assert(std::popcount(MASK_H) == 18);
    assert(std::popcount(MASK_E) == 27);
    assert(std::popcount(MASK_RES_INIT) == 16);

    // 1. Recompute TARGETS, BONUS_OK, REACH_A8 using clean_chess.hpp!
    uint64_t TARGETS[11] = {0}, BONUS_OK[11] = {0}, REACH_A8_Q = 0;
    for (int t = 1; t <= 10; ++t) {
        uint64_t vH = 0;
        for (int sq = 0; sq < 64; ++sq)
            if ((MASK_H & bb_sq(sq)) && routing_safe(t, sq)) vH |= bb_sq(sq);
        uint64_t best_comp = 0, seen = 0;
        int best_cnt = 0;
        for (int u = 0; u < 64; ++u) {
            if (!(vH & bb_sq(u)) || (seen & bb_sq(u))) continue;
            auto d = clean_bfs(t, u, MASK_H, vH);
            uint64_t comp = 0; int cnt = 0;
            for (int v = 0; v < 64; ++v) if (d[v] != -1 && (vH & bb_sq(v))) { comp |= bb_sq(v); cnt++; }
            seen |= comp;
            if (cnt > best_cnt) { best_cnt = cnt; best_comp = comp; }
        }
        uint64_t tk = 0;
        for (int u = 0; u < 64; ++u) {
            if (!(MASK_E & bb_sq(u)) || !routing_safe(t, u)) continue;
            uint64_t occ_u = (~MASK_H) & ~bb_sq(u);
            if (clean_attacks(t, u, occ_u) & best_comp) tk |= bb_sq(u);
        }
        TARGETS[t] = tk;
        // Verify full strong connectivity of TARGETS[t] through H!
        for (int u = 0; u < 64; ++u) if (tk & bb_sq(u)) {
            auto d = clean_bfs(t, u, MASK_H, tk);
            for (int v = 0; v < 64; ++v) if (tk & bb_sq(v)) assert(d[v] != -1);
        }
    }
    std::cout << "TARGETS sizes (N,n,D,d,L,l,R,r,Q,q):";
    for (int t = 1; t <= 10; ++t) std::cout << " " << PCHAR[t] << "=" << std::popcount(TARGETS[t]);
    std::cout << "\n";
    // Check e6 and f6 membership in TARGETS!
    std::cout << "e6 in TARGETS:";
    for (int t = 1; t <= 10; ++t) if (TARGETS[t] & bb_sq(E6)) std::cout << " " << PCHAR[t];
    std::cout << "\nf6 in TARGETS:";
    for (int t = 1; t <= 10; ++t) if (TARGETS[t] & bb_sq(F6)) std::cout << " " << PCHAR[t];
    std::cout << "\n|TARGETS[L]\\{e6,f6}|=" << std::popcount(TARGETS[5] & ~(bb_sq(E6)|bb_sq(F6)))
              << " |TARGETS[D]\\{e6,f6}|=" << std::popcount(TARGETS[3] & ~(bb_sq(E6)|bb_sq(F6))) << "\n";

    {
        uint64_t remH = MASK_H;
        for (int bsq : bonus_order) {
            for (int t = 1; t <= 10; ++t) {
                if (!routing_safe(t, bsq)) continue;
                auto d = clean_bfs(t, bsq, remH & ~bb_sq(bsq), TARGETS[t]);
                int cnt = 0;
                for (int u = 0; u < 64; ++u) if ((TARGETS[t] & bb_sq(u)) && d[u] != -1) cnt++;
                if (cnt >= 18) BONUS_OK[t] |= bb_sq(bsq);
            }
            remH &= ~bb_sq(bsq);
        }
    }
    {
        auto d = clean_bfs(9, A8, MASK_RES_INIT, TARGETS[9]);
        for (int u = 0; u < 64; ++u)
            if ((TARGETS[9] & bb_sq(u)) && d[u] != -1 && d[u] <= 4)
                REACH_A8_Q |= bb_sq(u);
        assert(std::popcount(REACH_A8_Q) == 17);
        std::cout << "REACH_A8_Q count = " << std::popcount(REACH_A8_Q) << " (all <= 4 moves via RES_INIT)\n";
    }

    // 2. Replay ALL 398,171 witnesses and 1,339,070 moves via clean_chess.hpp!
    std::vector<std::vector<int>> group_sqs(9);
    std::vector<std::vector<WordRec>> group_words(9);
    std::vector<std::vector<std::map<uint64_t, uint64_t>>> rebuilt_all(9, std::vector<std::map<uint64_t, uint64_t>>(128));
    std::vector<std::vector<std::map<uint64_t, uint64_t>>> rebuilt_noR(9, std::vector<std::map<uint64_t, uint64_t>>(128));
    std::vector<std::map<uint64_t, uint64_t>> rebuilt4_hr_all(128), rebuilt4_hr_noR(128);

    uint64_t seen_union = 0;
    uint64_t expected_res = MASK_RES_INIT;
    uint64_t total_words = 0, total_moves = 0;

    auto verify_step_clean = [&](int t, int u, int v, uint64_t occ_without_u) {
        assert(u != v);
        assert(!(occ_without_u & bb_sq(v)));
        assert(routing_safe(t, v));
        uint64_t atk = clean_attacks(t, u, occ_without_u);
        assert((atk & bb_sq(v)) != 0);
    };

    // Completely independent clean_chess Position check of word screen mask!
    auto compute_clean_mask = [&](const std::vector<int>& sqs, const std::string& w_end,
                                  bool is_br, int r1, int dg, int fh, bool h7_is_hr) -> std::pair<uint64_t, uint64_t> {
        uint64_t gmask = 0, wocc = 0;
        for (size_t i = 0; i < sqs.size(); ++i) {
            gmask |= bb_sq(sqs[i]);
            if (w_end[i] != '-') wocc |= bb_sq(sqs[i]);
        }
        uint64_t lo = 0, hi = 0;
        // Test EVERY m in 0..127 directly using clean_chess::Position attack queries!!
        for (int m = 0; m < 128; ++m) {
            int b0 = (m >> 0) & 1; // e7
            int b1 = (m >> 1) & 1; // f6
            int b2 = (m >> 2) & 1; // e6
            int b3 = (m >> 3) & 1; // f3
            int b4 = (m >> 4) & 1; // e1|f1|g1
            int b5 = (m >> 5) & 1; // g2
            int b6 = (m >> 6) & 1; // h2|h3

            if ((gmask & bb_sq(E7)) && (((wocc & bb_sq(E7)) != 0) != (b0 != 0))) continue;
            if ((gmask & bb_sq(F6)) && (((wocc & bb_sq(F6)) != 0) != (b1 != 0))) continue;
            if ((gmask & bb_sq(E6)) && (((wocc & bb_sq(E6)) != 0) != (b2 != 0))) continue;
            if ((gmask & bb_sq(F3)) && (((wocc & bb_sq(F3)) != 0) != (b3 != 0))) continue;
            if (is_br) {
                if (b4 != r1 || b5 != dg || b6 != fh) continue;
            }
            if (h7_is_hr && (gmask & bb_sq(H4)) && (gmask & bb_sq(H5))) {
                if (!(wocc & (bb_sq(H4) | bb_sq(H5))) && b6 == 0) continue;
            }

            // Build clean_chess::Position with fixed blockers + this group's pieces + external screen blockers for m!
            // Any screen square OUTSIDE this group with bit==1 gets a dummy White Knight (blocks rays, never attacks as Black).
            // Wait: for b4 (e1|f1|g1) when outside G8, blocking any of {e1,f1,g1} blocks rank 1 (put dummy on g1).
            // For b6 (h2|h3) when outside G8, blocking any of {h2,h3} blocks h-file (put dummy on h2).
            Position pos = Position::empty();
            pos.put_piece(H8, BLACK, KING);
            pos.put_piece(G8, BLACK, ROOK);
            pos.put_piece(G7, BLACK, KNIGHT);
            pos.put_piece(H7, BLACK, KNIGHT);
            pos.put_piece(F7, WHITE, KNIGHT);
            pos.put_piece(H1, WHITE, KING);
            if (!(gmask & bb_sq(E7)) && b0) pos.put_piece(E7, WHITE, KNIGHT);
            if (!(gmask & bb_sq(F6)) && b1) pos.put_piece(F6, WHITE, KNIGHT);
            if (!(gmask & bb_sq(E6)) && b2) pos.put_piece(E6, WHITE, KNIGHT);
            if (!(gmask & bb_sq(F3)) && b3) pos.put_piece(F3, WHITE, KNIGHT);
            if (!is_br) {
                if (b4) pos.put_piece(G1, WHITE, KNIGHT);
                if (b5) pos.put_piece(G2, WHITE, KNIGHT);
                if (b6) pos.put_piece(H2, WHITE, KNIGHT);
            }
            for (size_t i = 0; i < sqs.size(); ++i) {
                if (w_end[i] == '-') continue;
                auto [c, pt] = idx_to_piece(char_to_idx(w_end[i]));
                pos.put_piece(sqs[i], c, pt);
            }
            // Check: NO Black piece in THIS group attacks f7 OR h1!
            uint64_t atk_f7 = pos.attackers_to(F7, pos.occ_all, BLACK) & gmask;
            uint64_t atk_h1 = pos.attackers_to(H1, pos.occ_all, BLACK) & gmask;
            if (atk_f7 == 0 && atk_h1 == 0) {
                if (m < 64) lo |= (1ULL << m);
                else        hi |= (1ULL << (m - 64));
            }
        }
        return {lo, hi};
    };

    for (int gi = 0; gi < 8; ++gi) {
        std::ifstream fin(ROOT + "/witnesses_v3/G" + std::to_string(gi) + ".txt");
        assert(fin.good());
        std::string line;
        std::getline(fin, line);
        std::istringstream hss(line);
        std::string tag; int rgi, n, lim; uint64_t res_m;
        hss >> tag >> rgi >> n >> lim >> res_m;
        assert(tag == "GROUP" && rgi == gi && lim == 7);
        std::vector<int> sqs(n);
        uint64_t gmask = 0;
        for (int i = 0; i < n; ++i) {
            std::string sn; hss >> sn;
            sqs[i] = parse_square(sn);
            assert(sqs[i] != NO_SQ);
            assert(!(gmask & bb_sq(sqs[i])));
            gmask |= bb_sq(sqs[i]);
        }
        assert((seen_union & gmask) == 0);
        seen_union |= gmask;
        assert(res_m == expected_res);
        uint64_t allowed = gmask | expected_res;
        group_sqs[gi] = sqs;

        std::unordered_set<std::string> seen_w;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;
            std::istringstream lss(line);
            WordRec rec;
            std::string lo_s, hi_s;
            int nm;
            lss >> rec.w_end >> rec.w_start >> rec.has_good >> lo_s >> hi_s >> nm;
            rec.mk_lo = std::stoull(lo_s, nullptr, 16);
            rec.mk_hi = std::stoull(hi_s, nullptr, 16);
            assert(nm <= lim);
            assert(seen_w.insert(rec.w_end).second);
            rec.mvs1.resize(nm);
            for (int i = 0; i < nm; ++i) {
                std::string uci; lss >> uci;
                rec.mvs1[i] = {parse_square(uci.substr(0, 2)), parse_square(uci.substr(2, 2))};
            }

            std::array<int, 64> pcs{};
            uint64_t occ = 0;
            int pcnt = 0;
            bool good_found = false;
            for (int i = 0; i < n; ++i) {
                if (rec.w_start[i] == '-') continue;
                int t = char_to_idx(rec.w_start[i]);
                int sq = sqs[i];
                bool ok = (TARGETS[t] & bb_sq(sq)) || (BONUS_OK[t] & bb_sq(sq)) ||
                          (gi == 0 && sq == A8 && t == 9);
                assert(ok);
                if (t == 9 && ((gi == 0 && sq == A8) || (REACH_A8_Q & bb_sq(sq)))) good_found = true;
                pcs[sq] = t;
                occ |= bb_sq(sq);
                pcnt++;
            }
            assert(pcnt <= 4);
            if (rec.has_good) assert(good_found);

            for (auto [u, v] : rec.mvs1) {
                assert(pcs[u] != 0 && (allowed & bb_sq(v)));
                int t = pcs[u];
                pcs[u] = 0;
                occ ^= bb_sq(u);
                verify_step_clean(t, u, v, occ);
                pcs[v] = t;
                occ |= bb_sq(v);
                total_moves++;
            }
            assert((occ & ~gmask) == 0);
            std::string got(n, '-');
            for (int i = 0; i < n; ++i) got[i] = PCHAR[pcs[sqs[i]]];
            assert(got == rec.w_end);

            // Clean-room position attack mask check!
            auto [clo, chi] = compute_clean_mask(sqs, rec.w_end, false, -1, -1, -1, false);
            if ((rec.mk_lo & ~clo) != 0 || (rec.mk_hi & ~chi) != 0) {
                std::cerr << "CRITICAL SOUNDNESS BUG in G" << gi << " word=" << rec.w_end
                          << " dumped=(" << std::hex << rec.mk_lo << "," << rec.mk_hi
                          << ") clean=(" << clo << "," << chi << ")" << std::dec << "\n";
                return 1;
            }
            // Note: clo/chi may have extra bits if a non-f7 screen (like f3) accidentally blocks an f7 ray (conservative!).
            if (clo != rec.mk_lo || chi != rec.mk_hi) {
                static int logged = 0;
                if (logged++ < 5) {
                    std::cout << "  [NOTE conservative exclusion] G" << gi << " " << rec.w_end
                              << " extra_clean_bits=(" << std::hex << (clo & ~rec.mk_lo) << "," << (chi & ~rec.mk_hi) << ")" << std::dec << "\n";
                }
            }

            uint64_t mo = mono_key(rec.w_end);
            for (int m = 0; m < 128; ++m) {
                if (mk_test(rec.mk_lo, rec.mk_hi, m)) {
                    rebuilt_all[gi][m][mo]++;
                    if (!rec.has_good) rebuilt_noR[gi][m][mo]++;
                }
            }
            if (gi == 4) {
                auto [hlo, hhi] = compute_clean_mask(sqs, rec.w_end, false, -1, -1, -1, true);
                // Check exact G4_hr rule: rec.mk minus (fh==0 when h4=h5='-') must be subset of (hlo, hhi)
                int ih4 = -1, ih5 = -1;
                for (int k = 0; k < n; ++k) { if (sqs[k] == H4) ih4 = k; if (sqs[k] == H5) ih5 = k; }
                bool h45_empty = (rec.w_end[ih4] == '-' && rec.w_end[ih5] == '-');
                uint64_t hr_lo = h45_empty ? 0ULL : rec.mk_lo;
                uint64_t hr_hi = rec.mk_hi;
                assert((hr_lo & ~hlo) == 0 && (hr_hi & ~hhi) == 0);
                for (int m = 0; m < 128; ++m) {
                    if (mk_test(hr_lo, hr_hi, m)) {
                        rebuilt4_hr_all[m][mo]++;
                        if (!rec.has_good) rebuilt4_hr_noR[m][mo]++;
                    }
                }
            }
            group_words[gi].push_back(std::move(rec));
            total_words++;
        }
        expected_res &= ~gmask;
        std::cout << "  [CLEAN PASS] G" << gi << ": " << group_words[gi].size() << " words verified\n" << std::flush;
    }

    // Group 8 (BR)
    std::vector<int> br_sqs = {E1, F1, G1, F2, G2, H2, G3, H3};
    group_sqs[8] = br_sqs;
    uint64_t br_mask = 0;
    for (int sq : br_sqs) br_mask |= bb_sq(sq);
    uint64_t ext_br_mask = bb_sq(E1) | bb_sq(F2) | bb_sq(G3) | bb_sq(H3);
    assert((seen_union & br_mask) == 0);
    seen_union |= br_mask;
    assert(seen_union == MASK_A56 && expected_res == 0);

    std::unordered_set<std::string> seen_br_global;
    for (int cfg = 0; cfg < 8; ++cfg) {
        std::ifstream fin(ROOT + "/witnesses_v3/G8_cfg" + std::to_string(cfg) + ".txt");
        assert(fin.good());
        std::string line;
        std::getline(fin, line);
        std::istringstream hss(line);
        std::string tag; int rcfg, r1, dg, fh;
        hss >> tag >> rcfg >> r1 >> dg >> fh;
        assert(tag == "BR" && rcfg == cfg && cfg == (r1 | (dg << 1) | (fh << 2)));
        size_t cnt = 0;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;
            std::istringstream lss(line);
            WordRec rec;
            rec.cfg = cfg;
            std::string lo_s, hi_s;
            int nm1, nm2;
            lss >> rec.w_end >> rec.w_start >> rec.has_good >> lo_s >> hi_s >> nm1 >> nm2;
            rec.mk_lo = std::stoull(lo_s, nullptr, 16);
            rec.mk_hi = std::stoull(hi_s, nullptr, 16);
            assert(nm1 <= 4 && nm1 + nm2 <= 10);
            assert(seen_br_global.insert(rec.w_end).second);
            rec.mvs1.resize(nm1); rec.mvs2.resize(nm2);
            for (int i = 0; i < nm1; ++i) { std::string u; lss >> u; rec.mvs1[i] = {parse_square(u.substr(0,2)), parse_square(u.substr(2,2))}; }
            for (int i = 0; i < nm2; ++i) { std::string u; lss >> u; rec.mvs2[i] = {parse_square(u.substr(0,2)), parse_square(u.substr(2,2))}; }

            // Strict exact occupancy predicates!
            int r1_end = (rec.w_end[0] != '-' || rec.w_end[1] != '-' || rec.w_end[2] != '-') ? 1 : 0;
            int dg_end = (rec.w_end[4] != '-') ? 1 : 0;
            int fh_end = (rec.w_end[5] != '-' || rec.w_end[7] != '-') ? 1 : 0;
            assert(r1_end == r1 && dg_end == dg && fh_end == fh);

            assert(rec.w_start[1] == '-');
            assert(rec.w_start[2] == 'R' || rec.w_start[2] == 'Q');
            assert(std::string("NLRQ").find(rec.w_start[4]) != std::string::npos);
            assert(std::string("NDRQ").find(rec.w_start[5]) != std::string::npos);

            std::array<int, 64> pcs{};
            uint64_t occ = 0;
            int ext_cnt = 0;
            bool good_found = false;
            for (int i = 0; i < 8; ++i) {
                if (rec.w_start[i] == '-') continue;
                int t = char_to_idx(rec.w_start[i]);
                int sq = br_sqs[i];
                if (ext_br_mask & bb_sq(sq)) {
                    assert(TARGETS[t] & bb_sq(sq));
                    ext_cnt++;
                    if (t == 9 && (REACH_A8_Q & bb_sq(sq))) good_found = true;
                }
                pcs[sq] = t;
                occ |= bb_sq(sq);
            }
            assert(ext_cnt <= 2);
            if (rec.has_good) assert(good_found);

            for (auto [u, v] : rec.mvs1) {
                assert((ext_br_mask & bb_sq(u)) && (ext_br_mask & bb_sq(v)) && pcs[u] != 0);
                int t = pcs[u]; pcs[u] = 0; occ ^= bb_sq(u);
                verify_step_clean(t, u, v, occ);
                pcs[v] = t; occ |= bb_sq(v);
                total_moves++;
            }
            bool loc_e1 = (pcs[E1] == 8 || pcs[E1] == 10);
            bool loc_h3 = (pcs[H3] == 8 || pcs[H3] == 10);
            for (auto [u, v] : rec.mvs2) {
                assert((br_mask & bb_sq(u)) && (br_mask & bb_sq(v)) && is_white_idx(pcs[u]));
                int t = pcs[u]; pcs[u] = 0; occ ^= bb_sq(u);
                verify_step_clean(t, u, v, occ);
                pcs[v] = t; occ |= bb_sq(v);
                if (r1) assert(pcs[E1] || pcs[F1] || pcs[G1]);
                if (loc_e1) assert(pcs[F1] || pcs[G1]);
                if (dg) assert(pcs[G2]);
                if (fh) assert(pcs[H2] || pcs[H3]);
                if (loc_h3) assert(pcs[H2]);
                total_moves++;
            }
            std::string got(8, '-');
            for (int i = 0; i < 8; ++i) got[i] = PCHAR[pcs[br_sqs[i]]];
            assert(got == rec.w_end);

            auto [clo, chi] = compute_clean_mask(br_sqs, rec.w_end, true, r1, dg, fh, false);
            if ((rec.mk_lo & ~clo) != 0 || (rec.mk_hi & ~chi) != 0) {
                std::cerr << "CRITICAL SOUNDNESS BUG in G8_cfg" << cfg << " word=" << rec.w_end
                          << " dumped=(" << std::hex << rec.mk_lo << "," << rec.mk_hi
                          << ") clean=(" << clo << "," << chi << ")" << std::dec << "\n";
                return 1;
            }
            if (clo != rec.mk_lo || chi != rec.mk_hi) {
                static int logged_br = 0;
                if (logged_br++ < 5) {
                    std::cout << "  [NOTE conservative exclusion] G8_cfg" << cfg << " " << rec.w_end
                              << " extra_clean_bits=(" << std::hex << (clo & ~rec.mk_lo) << "," << (chi & ~rec.mk_hi) << ")" << std::dec << "\n";
                }
            }

            uint64_t mo = mono_key(rec.w_end);
            for (int m = 0; m < 128; ++m) {
                if (mk_test(rec.mk_lo, rec.mk_hi, m)) {
                    rebuilt_all[8][m][mo]++;
                    if (!rec.has_good) rebuilt_noR[8][m][mo]++;
                }
            }
            group_words[8].push_back(std::move(rec));
            cnt++;
            total_words++;
        }
        std::cout << "  [CLEAN PASS] G8_cfg" << cfg << ": " << cnt << " words verified\n" << std::flush;
    }

    std::cout << "Total clean-room replayed words=" << total_words << ", moves=" << total_moves << "\n";
    assert(total_words == 398171);
    assert(total_moves == 1339070);

    // 3. Cross-check all 2,560 polynomials against polys_dump_v3.txt!
    {
        std::ifstream pf(ROOT + "/polys_dump_v3.txt");
        assert(pf.good());
        auto check_sec = [&](const std::string& exp_tag,
                             const std::vector<std::vector<std::map<uint64_t, uint64_t>>>& reb,
                             const std::vector<std::map<uint64_t, uint64_t>>& reb4h) {
            std::string tag; pf >> tag; assert(tag == exp_tag);
            for (int gi = 0; gi < 9; ++gi) {
                size_t nu; pf >> nu;
                std::vector<std::map<uint64_t, uint64_t>> uniqs(nu);
                for (size_t i = 0; i < nu; ++i) {
                    size_t k; pf >> k;
                    for (size_t j = 0; j < k; ++j) {
                        uint64_t mo, v; pf >> mo >> v;
                        uniqs[i][mo] = v;
                    }
                }
                for (int m = 0; m < 128; ++m) {
                    int fid; pf >> fid;
                    assert(reb[gi][m] == uniqs[fid]);
                }
            }
            size_t nu4; pf >> nu4;
            std::vector<std::map<uint64_t, uint64_t>> u4(nu4);
            for (size_t i = 0; i < nu4; ++i) {
                size_t k; pf >> k;
                for (size_t j = 0; j < k; ++j) {
                    uint64_t mo, v; pf >> mo >> v;
                    u4[i][mo] = v;
                }
            }
            for (int m = 0; m < 128; ++m) {
                int fid; pf >> fid;
                assert(reb4h[m] == u4[fid]);
            }
        };
        check_sec("ALL", rebuilt_all, rebuilt4_hr_all);
        check_sec("NOR", rebuilt_noR, rebuilt4_hr_noR);
        std::cout << "[CLEAN PASS] All 2,560 polynomials in polys_dump_v3.txt matched 100% EXACTLY!\n" << std::flush;
    }

    // 4. FULL 64-SQUARE ADVERSARIAL BOARD COMPOSITION & BR-2 + Nh6-f7# REPLAY IN clean_chess::Position!
    // Index words by (gi, m) and prioritize words containing Black sliders/knights or un-shielding!
    std::vector<std::vector<std::vector<size_t>>> by_gm(9, std::vector<std::vector<size_t>>(128));
    std::vector<std::vector<std::vector<size_t>>> by_gm_adv(9, std::vector<std::vector<size_t>>(128));
    for (int gi = 0; gi < 9; ++gi) {
        for (size_t wi = 0; wi < group_words[gi].size(); ++wi) {
            const auto& wr = group_words[gi][wi];
            bool adv = (wr.mk_lo != ~0ULL || wr.mk_hi != ~0ULL);
            if (gi == 8 && (wr.w_end[2] == '-' || wr.w_end[4] == '-' || wr.w_end[5] == '-' ||
                            wr.w_end[0] == 'r' || wr.w_end[0] == 'q' || wr.w_end[7] == 'r' || wr.w_end[7] == 'q'))
                adv = true;
            for (int m = 0; m < 128; ++m) {
                if (mk_test(wr.mk_lo, wr.mk_hi, m)) {
                    by_gm[gi][m].push_back(wi);
                    if (adv) by_gm_adv[gi][m].push_back(wi);
                }
            }
        }
    }

    std::mt19937_64 rng(0x52525252ULL);
    uint64_t boards_tested = 0, br2_plies_tested = 0;
    const std::vector<std::pair<int, int>> f9_all = {
        {4, 6}, {4, 2}, {2, 6}, {2, 2}, // F9_safe: g7 in {d,n}, h7 in {l,n}
        {4, 8}, {4, 10}, {2, 8}, {2, 10} // F9_hr: g7 in {d,n}, h7 in {r,q}
    };

    for (int m = 0; m < 128; ++m) {
        bool non_empty = true;
        for (int gi = 0; gi < 9; ++gi) if (by_gm[gi][m].empty()) non_empty = false;
        if (!non_empty) continue;

        for (int trial = 0; trial < 300; ++trial) {
            auto [tg7, th7] = f9_all[trial % 8];
            bool h7_hr = (th7 == 8 || th7 == 10);
            std::array<size_t, 9> chosen{};
            bool ok = true;
            for (int gi = 0; gi < 9; ++gi) {
                const auto& pool = (trial < 150 && !by_gm_adv[gi][m].empty()) ? by_gm_adv[gi][m] : by_gm[gi][m];
                size_t wi = pool[rng() % pool.size()];
                if (gi == 4 && h7_hr && ((m >> 6) & 1) == 0) {
                    // Must obey G4_hr: cannot have both h4 and h5 empty when fh==0!
                    bool found = false;
                    for (int tries = 0; tries < 50; ++tries) {
                        size_t cand = pool[rng() % pool.size()];
                        const auto& w = group_words[4][cand].w_end;
                        // G4 sqs: f4(0) g4(1) h4(2) e5(3) h5(4) g6(5) -> check exact indices!
                        int ih4 = -1, ih5 = -1;
                        for (size_t k = 0; k < group_sqs[4].size(); ++k) {
                            if (group_sqs[4][k] == H4) ih4 = (int)k;
                            if (group_sqs[4][k] == H5) ih5 = (int)k;
                        }
                        if (w[ih4] != '-' || w[ih5] != '-') { wi = cand; found = true; break; }
                    }
                    if (!found) { ok = false; break; }
                }
                chosen[gi] = wi;
            }
            if (!ok) continue;

            // Construct FULL 64-square clean_chess::Position RIGHT BEFORE BR-2!
            Position pos = Position::empty();
            pos.put_piece(H8, BLACK, KING);
            pos.put_piece(H1, WHITE, KING);
            pos.put_piece(H6, WHITE, KNIGHT);
            { auto [c, pt] = idx_to_piece(tg7); pos.put_piece(G7, c, pt); }
            { auto [c, pt] = idx_to_piece(th7); pos.put_piece(H7, c, pt); }

            // Place G0..G7 in their FINAL words
            for (int gi = 0; gi < 8; ++gi) {
                const auto& wr = group_words[gi][chosen[gi]];
                for (size_t k = 0; k < group_sqs[gi].size(); ++k) {
                    if (wr.w_end[k] == '-') continue;
                    auto [c, pt] = idx_to_piece(char_to_idx(wr.w_end[k]));
                    pos.put_piece(group_sqs[gi][k], c, pt);
                }
            }
            // Place G8 in its post-BR-1 (pre-BR-2) state!
            const auto& br_wr = group_words[8][chosen[8]];
            std::array<int, 64> br_pcs{};
            for (size_t k = 0; k < 8; ++k)
                if (br_wr.w_start[k] != '-') br_pcs[br_sqs[k]] = char_to_idx(br_wr.w_start[k]);
            for (auto [u, v] : br_wr.mvs1) { br_pcs[v] = br_pcs[u]; br_pcs[u] = 0; }
            for (int sq : br_sqs) {
                if (br_pcs[sq]) {
                    auto [c, pt] = idx_to_piece(br_pcs[sq]);
                    pos.put_piece(sq, c, pt);
                }
            }
            // Set Black waiting rook phase so it lands on G8 after len(mvs2) toggles!
            int b_sq = (br_wr.mvs2.size() % 2 == 0) ? G8 : F8;
            pos.put_piece(b_sq, BLACK, ROOK);
            pos.turn = WHITE;

            // Verify pre-BR-2 state is 100% check-free!
            if (pos.in_check(WHITE) || pos.in_check(BLACK)) {
                std::cerr << "FAIL: Check BEFORE BR-2 on mask=" << m << " FEN=" << pos.fen() << "\n";
                return 1;
            }
            // Replay EVERY SINGLE BR-2 move + Black rook wait in clean_chess::Position!
            for (auto [u, v] : br_wr.mvs2) {
                Move wm(u, v);
                if (!pos.is_legal(wm)) {
                    std::cerr << "FAIL: Illegal BR-2 White move " << wm.to_uci() << " on mask=" << m << " FEN=" << pos.fen() << "\n";
                    return 1;
                }
                pos = pos.make_move_unchecked(wm);
                if (pos.in_check(WHITE) || pos.in_check(BLACK)) {
                    std::cerr << "FAIL: Check during BR-2 after " << wm.to_uci() << " on mask=" << m << " FEN=" << pos.fen() << "\n";
                    return 1;
                }
                int nb = (b_sq == G8) ? F8 : G8;
                Move bm(b_sq, nb);
                if (!pos.is_legal(bm)) {
                    std::cerr << "FAIL: Illegal BR-2 Black wait " << bm.to_uci() << " on mask=" << m << " FEN=" << pos.fen() << "\n";
                    return 1;
                }
                pos = pos.make_move_unchecked(bm);
                b_sq = nb;
                if (pos.in_check(WHITE) || pos.in_check(BLACK)) {
                    std::cerr << "FAIL: Check during BR-2 after B wait on mask=" << m << " FEN=" << pos.fen() << "\n";
                    return 1;
                }
                br2_plies_tested += 2;
            }
            assert(b_sq == G8 && pos.turn == WHITE);

            // Execute Nh6-f7# and verify FULL REAL CHECKMATE & KING SAFETY!
            Move mate_mv(H6, F7);
            if (!pos.is_legal(mate_mv)) {
                std::cerr << "FAIL: Nh6-f7# ILLEGAL on mask=" << m << " h7=" << PCHAR[th7] << " FEN=" << pos.fen() << "\n";
                return 1;
            }
            pos = pos.make_move_unchecked(mate_mv);
            if (pos.in_check(WHITE)) {
                std::cerr << "FAIL: White Kh1 IN CHECK after Nh6-f7# on mask=" << m << " FEN=" << pos.fen() << "\n";
                return 1;
            }
            if (!pos.is_checkmate()) {
                std::cerr << "FAIL: NOT CHECKMATE after Nh6-f7# on mask=" << m << " FEN=" << pos.fen() << "\n";
                auto lms = pos.legal_moves();
                std::cerr << "  Black legal replies (" << lms.size() << "):";
                for (auto lm : lms) std::cerr << " " << lm.to_uci();
                std::cerr << "\n";
                return 1;
            }
            // Verify ALL 7 screen bits recovered purely from the 64-square board equal m!
            int rec_m = 0;
            if (pos.has_piece(E7)) rec_m |= (1 << 0);
            if (pos.has_piece(F6)) rec_m |= (1 << 1);
            if (pos.has_piece(E6)) rec_m |= (1 << 2);
            if (pos.has_piece(F3)) rec_m |= (1 << 3);
            if (pos.has_piece(E1) || pos.has_piece(F1) || pos.has_piece(G1)) rec_m |= (1 << 4);
            if (pos.has_piece(G2)) rec_m |= (1 << 5);
            if (pos.has_piece(H2) || pos.has_piece(H3)) rec_m |= (1 << 6);
            if (rec_m != m) {
                std::cerr << "FAIL: Screen mask non-deterministic! expected=" << m << " got=" << rec_m << " FEN=" << pos.fen() << "\n";
                return 1;
            }
            boards_tested++;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    std::cout << "[CLEAN-ROOM FULL-BOARD PASS] Tested " << boards_tested
              << " full 64-square boards & " << br2_plies_tested
              << " BR-2 plies in clean_chess::Position: 0 errors, 100% real checkmate, 100% deterministic mask recovery! ("
              << std::chrono::duration<double>(t1 - t0).count() << "s)\n";
    return 0;
}
