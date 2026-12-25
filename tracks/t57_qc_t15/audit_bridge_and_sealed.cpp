#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t15_six_pawn/planner_fast.h"
#include <omp.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cc = clean_chess;

static inline cc::Move to_cc_move(ce::Move m) noexcept {
    cc::PieceType pr = cc::NONE;
    if (m.promo == 2) pr = cc::KNIGHT;
    else if (m.promo == 3) pr = cc::BISHOP;
    else if (m.promo == 4) pr = cc::ROOK;
    else if (m.promo == 5) pr = cc::QUEEN;
    return cc::Move(m.from, m.to, pr);
}

static cc::Position ce_to_cc(const ce::Board& cb) {
    cc::Position p = cc::Position::empty();
    for (int s = 0; s < 64; ++s) {
        uint8_t pc = cb.sq[s];
        if (!pc) continue;
        cc::Color c = ce::pcol(pc) ? cc::BLACK : cc::WHITE;
        cc::PieceType pt = static_cast<cc::PieceType>(ce::ptyp(pc));
        p.put_piece(s, c, pt);
    }
    p.turn = cb.stm ? cc::BLACK : cc::WHITE;
    uint8_t cr = cc::CR_NONE;
    if (cb.cr & 2) cr |= cc::CR_WK;
    if (cb.cr & 1) cr |= cc::CR_WQ;
    if (cb.cr & 8) cr |= cc::CR_BK;
    if (cb.cr & 4) cr |= cc::CR_BQ;
    p.castling = cr;
    p.ep_square = static_cast<int8_t>(cb.ep < 0 ? cc::NO_SQ : cb.ep);
    p.halfmove_clock = static_cast<uint16_t>(cb.halfmove);
    return p;
}

// Exact MAXIMUM valid bijection cost from pawns `pm` (color c: 0=W, 1=B) to exact home-file bitmask `hmask`.
// Returns -1 if NO valid bijection exists.
// By triangle inequality, every valid matching pi* of any <=4-ply predecessor tp into hmask is also a valid
// matching of pm into hmask, and cost_tp(pi*) <= cost_M(pi*) + 2, so:
//   c(tp -> hmask) + ex <= max_cost_exact_home_mask(pm, c, hmask) + 4  (100% mathematically sound upper bound!).
static int max_cost_exact_home_mask(ce::U pm, int c, uint8_t hmask) {
    int f[8], d[8], hfiles[8], cnt = 0, hcnt = 0;
    uint8_t hm = hmask;
    while (hm) { int hf = __builtin_ctz(hm); hm &= hm - 1; hfiles[hcnt++] = hf; }
    ce::U t = pm;
    while (t) {
        int s = ce::pop_lsb(t);
        f[cnt] = s & 7;
        int r = s >> 3;
        d[cnt] = c ? (6 - r) : (r - 1);
        if (d[cnt] < 0) return -1;
        ++cnt;
    }
    if (cnt != hcnt) return -1;
    if (cnt == 0) return 0;
    // Exact bitmask DP over subsets of hfiles (cnt <= 6 -> at most 64 states!)
    int dp[64];
    const int N = 1 << cnt;
    for (int m = 0; m < N; ++m) dp[m] = -1;
    dp[0] = 0;
    for (int m = 0; m < N; ++m) {
        if (dp[m] < 0) continue;
        int i = __builtin_popcount(m);
        if (i >= cnt) continue;
        for (int j = 0; j < cnt; ++j) {
            if (m & (1 << j)) continue;
            int dist = std::abs(f[i] - hfiles[j]);
            if (dist <= d[i]) {
                int nv = dp[m] + dist;
                if (nv > dp[m | (1 << j)]) dp[m | (1 << j)] = nv;
            }
        }
    }
    return dp[N - 1];
}

struct All8pSig {
    int w, b;
    uint8_t hw, hb;
    bool w_is_ff, b_is_ff;
};

// Exact 3-ply retro check
struct RetroPos {
    int t = 1, n0 = 0, ep = -1;
    int h[18], s[18];
    inline ce::U occ() const { ce::U o = 0; for (int j = 0; j < n0; j++) o |= ce::bit(s[j]); return o; }
    inline bool chk(int side) const {
        ce::U o = occ();
        for (int j = 0; j < n0; j++)
            if (ce::pcol(h[j]) != side && (ce::T.att[h[j]][s[j]] & ce::bit(s[side])) && !(ce::T.lineTo[s[j]][s[side]] & o)) return true;
        return false;
    }
    inline bool origins_ok() const {
        ce::U wp = 0, bp = 0;
        for (int j = 2; j < n0; j++) { if (h[j] == ce::WP) wp |= ce::bit(s[j]); else if (h[j] == ce::BP) bp |= ce::bit(s[j]); }
        return pl::origins_ok_mask(wp, 0) && pl::origins_ok_mask(bp, 1);
    }
    template <bool FirstPly, class Visitor>
    bool reverse(Visitor visit) const {
        ce::U o = occ(); int mover = 1 - t;
        if (ep != -1) {
            int j = ep; RetroPos f = *this; f.s[j] += mover ? 16 : -16; f.ep = -1; f.t = mover;
            return !f.chk(t) && f.origins_ok() && visit(f);
        }
        int tag = 0;
        for (int i = 2; i < n0; i++)
            if (ce::pcol(h[i]) == mover && (ce::T.att[h[i]][s[i]] & ce::bit(s[t])) && !(ce::T.lineTo[s[i]][s[t]] & o)) tag |= (1 << i);
        ce::U opp_pawns = 0;
        if constexpr (FirstPly) for (int i = 2; i < n0; i++) if (h[i] == ce::BP) opp_pawns |= ce::bit(s[i]);
        for (int j = 0; j < n0; j++) if (ce::pcol(h[j]) == mover) {
            ce::U good = ~o;
            for (unsigned bits = tag & ~(1 << j); bits; bits &= bits - 1)
                good &= ce::T.lineTo[s[__builtin_ctz(bits)]][s[t]];
            if (!good && !(ce::ptyp(h[j]) == 1 && s[j] / 8 == (mover ? 2 : 5))) continue;
            int end = s[j], piece = h[j];
            for (int pm = 0; pm <= (ce::ptyp(piece) != 6 && ce::ptyp(piece) != 1 && end / 8 == (mover ? 0 : 7)); pm++) {
                int z = pm ? ce::make_piece(mover, 1) : piece;
                int back = mover ? 8 : -8;
                ce::U from = ce::T.att[z][end];
                if (ce::ptyp(z) == 1) {
                    from = ce::T.att[ce::make_piece(t, 1)][end] | ce::bit(end + back);
                    if (end / 8 == (mover ? 4 : 3)) from |= ce::bit(end + 2 * back);
                    from &= pl::PAWNS_MASK;
                }
                from &= ~o;
                if (!(ce::ptyp(piece) == 1 && end / 8 == (mover ? 2 : 5))) from &= good;
                while (from) {
                    int a = ce::pop_lsb(from); if (ce::T.lineTo[end][a] & o) continue;
                    if constexpr (FirstPly) {
                        if (z == ce::WP && end - a == 16) {
                            int fl = end & 7;
                            ce::U adj = (fl > 0 ? ce::bit(end - 1) : 0) | (fl < 7 ? ce::bit(end + 1) : 0);
                            if (opp_pawns & adj) continue;
                        }
                    }
                    RetroPos f = *this; f.t = mover; f.s[j] = a; f.h[j] = z;
                    if (ce::ptyp(z) != 1 || a % 8 == end % 8) {
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                        if (ce::ptyp(z) == 1) continue;
                    }
                    f.s[n0] = end; f.n0 = n0 + 1;
                    static const int takes[5] = { 2, 4, 3, 5, 1 };
                    for (int take : takes) {
                        if (take == 1 && !(ce::bit(end) & pl::PAWNS_MASK)) continue;
                        f.h[n0] = ce::make_piece(t, take);
                        if (f.chk(t)) break;
                        if (f.origins_ok() && visit(f)) return true;
                    }
                    if (ce::ptyp(z) == 1 && end / 8 == (mover ? 2 : 5) && !(o & (ce::bit(end + back) | ce::bit(end - back)))) {
                        f.s[n0] = end + back; f.h[n0] = ce::make_piece(t, 1); f.ep = n0;
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                    }
                }
            }
        }
        return false;
    }
    template <bool FirstPly = false>
    bool chain(int len) const {
        if (len == 0) return true;
        return reverse<FirstPly>([&](const RetroPos &g) { return g.chain<false>(len - 1); });
    }
};

static inline bool is_dead_wall_rank7(int wk, ce::U bp) {
    if ((wk >> 3) < 6) return false;
    ce::U bp7 = bp & 0x00FF000000000000ULL;
    ce::U r6_att = ((bp7 & ~0x0101010101010101ULL) >> 9) | ((bp7 & ~0x8080808080808080ULL) >> 7);
    return (r6_att & 0x0000FF0000000000ULL) == 0x0000FF0000000000ULL;
}

static bool verify_cont_clean(
    const pl::BaseSpec& bs,
    const std::vector<ce::Move>& moves,
    int target_wk, int target_bk, ce::U target_wp, ce::U target_bp,
    uint16_t& out_max_hm
) {
    cc::Position base_p = ce_to_cc(pl::make_base_board(bs));
    cc::Game g(base_p);
    for (size_t i = 0; i < moves.size(); ++i) {
        cc::Move m = to_cc_move(moves[i]);
        if (!g.pos.is_legal(m)) return false;
        g.push(m);
        if (i + 1 < moves.size()) {
            if (g.is_automatic_game_over()) return false;
        } else {
            if (!g.pos.is_checkmate() || g.pos.turn != cc::BLACK) return false;
        }
    }
    if (g.pos.king_square(cc::WHITE) != target_wk || g.pos.king_square(cc::BLACK) != target_bk) return false;
    if (g.pos.pieces(cc::WHITE, cc::PAWN) != target_wp || g.pos.pieces(cc::BLACK, cc::PAWN) != target_bp) return false;
    if (g.pos.occ_all != (cc::bb_sq(target_wk) | cc::bb_sq(target_bk) | target_wp | target_bp)) return false;
    out_max_hm = g.max_clock_seen;
    return true;
}

static bool solve_strict_valid(
    int wk, int bk, int chkp, ce::U wp_o, ce::U bp,
    const std::unordered_set<uint64_t>& valid_book,
    pl::BaseSpec& out_bs, std::vector<ce::Move>& out_mv, bool& in_book
) {
    int mq = 0, mp = 0;
    ce::U wp_all = wp_o | ce::bit(chkp);

    pl::BaseSpec fb_bs; std::vector<ce::Move> fb_mv; bool has_fb = false;
    auto try_accept = [&](const pl::BaseSpec& bs, const std::vector<ce::Move>& mv) -> bool {
        if (!pl::is_valid_base(bs)) return false;
        if (valid_book.count(bs.code())) {
            out_bs = bs; out_mv = mv; in_book = true; return true;
        }
        if (!has_fb) { fb_bs = bs; fb_mv = mv; has_fb = true; }
        return false;
    };

    {
        pl::BaseSpec bs; std::vector<ce::Move> mv;
        if (pl::solve_mate_fast(wk, bk, chkp, wp_o, bp, bs, mq, mp, &mv) && try_accept(bs, mv)) return true;
    }
    {
        pl::BaseSpec bs; std::vector<ce::Move> mv;
        if (pl::solve_mate_full(wk, bk, chkp, wp_o, bp, bs, mq, mp, &mv, 14, 24) && try_accept(bs, mv)) return true;
    }

    ce::U occ = ce::bit(wk) | ce::bit(bk) | wp_all | bp;
    std::vector<pl::TargetPre> cands;
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & ce::bit(src1)) && pl::origins_ok_mask(wp_o | ce::bit(src1), 0)) {
        pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_o | ce::bit(src1); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
        cands.push_back(tp);
    }
    ce::U diag = ce::T.att[ce::BP][chkp] & pl::PAWNS_MASK & ~occ;
    while (diag) {
        int a = ce::pop_lsb(diag);
        ce::U wp1 = wp_o | ce::bit(a);
        if (!pl::origins_ok_mask(wp1, 0)) continue;
        ce::U n_froms = ce::T.att[ce::BN][chkp] & ~occ & ~ce::bit(a) & ~ce::T.att[ce::WN][wk];
        while (n_froms) {
            int nsq = ce::pop_lsb(n_froms);
            pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
            tp.extras[0] = {nsq, ce::BN}; tp.n_extras = 1; tp.stm = 1;
            tp.tail[0] = {(uint8_t)nsq, (uint8_t)chkp, 0}; tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
            cands.push_back(tp);
        }
    }
    pl::collect_retro_tails(wk, bk, chkp, wp_o, bp, cands, 48);
    {
        ce::U diag2 = ce::T.att[ce::BP][chkp] & pl::PAWNS_MASK & ~occ;
        while (diag2) {
            int a = ce::pop_lsb(diag2);
            ce::U wp1 = wp_o | ce::bit(a);
            if (!pl::origins_ok_mask(wp1, 0)) continue;
            ce::U occ1 = (occ ^ ce::bit(chkp)) | ce::bit(a);
            ce::U bn_froms = ce::T.att[ce::BN][chkp] & ~occ1 & ~ce::T.att[ce::WN][wk];
            ce::U wn_froms = ce::T.att[ce::WN][chkp] & ~occ1 & ~ce::T.att[ce::BN][bk];
            int added = 0;
            while (bn_froms && added < 6) {
                int bn_s = ce::pop_lsb(bn_froms);
                ce::U wn_m = wn_froms & ~ce::bit(bn_s);
                while (wn_m && added < 6) {
                    int wn_s = ce::pop_lsb(wn_m);
                    pl::TargetPre tp;
                    tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                    tp.extras[0] = {wn_s, ce::WN}; tp.extras[1] = {bn_s, ce::BN};
                    tp.n_extras = 2; tp.stm = 0;
                    tp.tail[0] = {(uint8_t)wn_s, (uint8_t)chkp, 0};
                    tp.tail[1] = {(uint8_t)bn_s, (uint8_t)chkp, 0};
                    tp.tail[2] = {(uint8_t)a, (uint8_t)chkp, 0};
                    tp.n_tail = 3;
                    cands.push_back(tp);
                    added++;
                }
            }
        }
    }
    for (int st = 0; st < 32; ++st) {
        for (auto& tp : cands) {
            pl::BaseSpec bs; std::vector<ce::Move> mv;
            if (pl::solve_via_target(tp, wk, bk, wp_all, bp, bs, mq, mp, st, &mv, true) && try_accept(bs, mv)) return true;
        }
    }
    if (has_fb) { out_bs = fb_bs; out_mv = std::move(fb_mv); in_book = false; return true; }
    return false;
}

int main() {
    omp_set_num_threads(4);
    const std::string t15_dir = "/Users/computer/checkmate-work/tracks/t15_six_pawn";
    std::cout << "=== SA-57 Exact All-58-all8p Necessary-Condition Re-Audit + clean_chess.hpp Replay ===\n" << std::flush;

    // Load valid base book
    std::unordered_set<uint64_t> valid_book;
    {
        std::ifstream f(t15_dir + "/bases_6p_all_valid.txt");
        uint64_t c; int a1, a2, a3, a4, a5, a6;
        while (f >> c >> a1 >> a2 >> a3 >> a4 >> a5 >> a6) valid_book.insert(c);
    }

    // Extract ALL unique (w, b, hw, hb, w_is_ff, b_is_ff) signatures from ALL bases_*6p* and bases_rescue* files!
    std::vector<All8pSig> sigs;
    {
        std::set<std::tuple<int,int,uint8_t,uint8_t,bool,bool>> uniq;
        for (const auto& entry : std::filesystem::directory_iterator(t15_dir)) {
            std::string fn = entry.path().filename().string();
            if (fn.rfind("bases_", 0) != 0 || fn == "bases_6p_all_valid.txt") continue;
            if (fn.find("4p") != std::string::npos || fn.find("5p") != std::string::npos) continue;
            std::ifstream f(entry.path());
            uint64_t c; int a1, a2, a3, a4, a5, a6;
            while (f >> c >> a1 >> a2 >> a3 >> a4 >> a5 >> a6) {
                pl::BaseSpec bs = pl::BaseSpec::from_code(c);
                if (!pl::is_valid_base(bs)) {
                    uint8_t wp = bs.hw | bs.extra_wp;
                    uint8_t bp = bs.hb | bs.extra_bp;
                    uniq.insert({__builtin_popcount(bs.hw), __builtin_popcount(bs.hb), bs.hw, bs.hb, wp == 0xFF, bp == 0xFF});
                }
            }
        }
        for (auto& t : uniq) {
            sigs.push_back({std::get<0>(t), std::get<1>(t), std::get<2>(t), std::get<3>(t), std::get<4>(t), std::get<5>(t)});
        }
    }
    std::cout << "Loaded valid_book=" << valid_book.size() << ", exact invalid (hw,hb) signatures=" << sigs.size() << "\n" << std::flush;

    // Known 4 L-half 15-cap 6v0 stacks
    auto sq = [](const char* s) { return (s[1] - '1') * 8 + (s[0] - 'a'); };
    std::unordered_set<ce::U> known_15cap_wp;
    known_15cap_wp.insert(ce::bit(sq("a2"))|ce::bit(sq("a3"))|ce::bit(sq("a4"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));
    known_15cap_wp.insert(ce::bit(sq("a2"))|ce::bit(sq("a3"))|ce::bit(sq("a5"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));
    known_15cap_wp.insert(ce::bit(sq("a2"))|ce::bit(sq("a4"))|ce::bit(sq("a5"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));
    known_15cap_wp.insert(ce::bit(sq("a3"))|ce::bit(sq("a4"))|ce::bit(sq("a5"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));

    // Scan ALL 6 SPLITS using the 100%-sound triangle-inequality necessary condition against ALL 58 legacy all8p signatures!
    double t0 = omp_get_wtime();
    uint64_t g_match = 0, g_inbook = 0, g_newb = 0, g_fail = 0, g_ccfail = 0, g_15 = 0;
    std::unordered_set<uint64_t> new_bases;
    std::vector<std::string> fail_fens, newb_fens;
    std::mutex mtx;

    for (int w = 1; w <= 6; ++w) {
        int b = 6 - w;
        std::vector<All8pSig> split_sigs;
        for (const auto& sg : sigs) if (sg.w == w && sg.b == b) split_sigs.push_back(sg);
        if (split_sigs.empty()) {
            std::cout << "  Split " << w << "v" << b << ": 0 legacy all8p signatures (already 0 invalid bases in Pass1+Pass2!)\n" << std::flush;
            continue;
        }
        std::vector<std::array<int, 3>> tasks;
        for (int bk = 63; bk >= 16; --bk) {
            ce::U cs = ce::T.att[ce::BP][bk] & pl::PAWNS_MASK;
            while (cs) {
                int chkp = ce::pop_lsb(cs);
                for (int wk = 0; wk < 64; ++wk) {
                    if ((wk & 7) >= 4) continue;
                    if (wk == bk || wk == chkp || (ce::T.att[ce::WK][bk] & ce::bit(wk))) continue;
                    tasks.push_back({wk, bk, chkp});
                }
            }
        }
        double ts = omp_get_wtime();
        uint64_t s_match = 0, s_inb = 0, s_new = 0, s_fail = 0, s_ccf = 0, s_15 = 0;
        uint16_t s_max_hm = 0;

        #pragma omp parallel reduction(+:s_match,s_inb,s_new,s_fail,s_ccf,s_15) reduction(max:s_max_hm)
        {
            std::unordered_set<uint64_t> loc_nb;
            std::vector<std::string> loc_f, loc_nf;
            #pragma omp for schedule(dynamic, 4)
            for (size_t ti = 0; ti < tasks.size(); ++ti) {
                int wk = tasks[ti][0], bk = tasks[ti][1], chkp = tasks[ti][2];
                ce::U occ0 = ce::bit(wk) | ce::bit(bk) | ce::bit(chkp);
                ce::U banW = occ0 | ~pl::PAWNS_MASK | ce::T.att[ce::BP][bk];
                ce::U banB = occ0 | ~pl::PAWNS_MASK | ce::T.att[ce::WP][wk] | ce::T.att[ce::WP][chkp];
                ce::U esc = ce::T.att[ce::WK][bk] & ~ce::T.att[ce::WK][wk];

                auto eval_b = [&](ce::U wp_o, ce::U bp) {
                    ce::U wp_all = wp_o | ce::bit(chkp);
                    int max_rw = 0, max_rb = 0;
                    { ce::U t = wp_all; while (t) max_rw += (ce::pop_lsb(t) >> 3) - 1; }
                    { ce::U t = bp;     while (t) max_rb += 6 - (ce::pop_lsb(t) >> 3); }

                    bool could_hit = false;
                    for (const auto& sg : split_sigs) {
                        if (sg.b_is_ff && max_rw < 13 - b) continue;
                        if (sg.w_is_ff && max_rb < 13 - w) continue;
                        int mcW = max_cost_exact_home_mask(wp_all, 0, sg.hw);
                        if (mcW < 0) continue;
                        int mcB = max_cost_exact_home_mask(bp, 1, sg.hb);
                        if (mcB < 0) continue;
                        int det_slack = 2 * __builtin_popcount(sg.hw & sg.hb);
                        if (sg.b_is_ff && mcW + 4 + det_slack < 15 - b) continue;
                        if (sg.w_is_ff && mcB + 4 + det_slack < 15 - w) continue;
                        could_hit = true;
                        break;
                    }
                    if (!could_hit) return;
                    if (!pl::origins_ok_mask(wp_all, 0) || !pl::origins_ok_mask(bp, 1)) return;
                    if (is_dead_wall_rank7(wk, bp)) return;

                    RetroPos rp; rp.t = 1; rp.ep = -1;
                    rp.h[0] = ce::WK; rp.s[0] = wk; rp.h[1] = ce::BK; rp.s[1] = bk; rp.h[2] = ce::WP; rp.s[2] = chkp;
                    int idx = 3;
                    ce::U tmp = wp_o; while (tmp) { rp.h[idx] = ce::WP; rp.s[idx] = ce::pop_lsb(tmp); ++idx; }
                    tmp = bp; while (tmp) { rp.h[idx] = ce::BP; rp.s[idx] = ce::pop_lsb(tmp); ++idx; }
                    rp.n0 = idx;
                    if (!rp.chain<true>(3)) return;

                    if (w == 6 && wk == sq("c6") && bk == sq("a8") && chkp == sq("b7") && known_15cap_wp.count(wp_all)) {
                        ++s_15; return;
                    }

                    ++s_match;
                    pl::BaseSpec bs; std::vector<ce::Move> mv; bool in_b = false;
                    if (solve_strict_valid(wk, bk, chkp, wp_o, bp, valid_book, bs, mv, in_b)) {
                        uint16_t hm = 0;
                        if (!verify_cont_clean(bs, mv, wk, bk, wp_all, bp, hm)) {
                            ++s_ccf;
                            if (loc_f.size() < 10) loc_f.push_back("CC_FAIL " + std::to_string(w) + "v" + std::to_string(b));
                        } else {
                            if (hm > s_max_hm) s_max_hm = hm;
                            if (in_b) ++s_inb;
                            else {
                                ++s_new;
                                loc_nb.insert(bs.code());
                                if (loc_nf.size() < 10) {
                                    ce::Board bd; bd.clear(); bd.put(wk, ce::WK); bd.put(bk, ce::BK);
                                    ce::U t1 = wp_all; while (t1) bd.put(ce::pop_lsb(t1), ce::WP);
                                    ce::U t2 = bp; while (t2) bd.put(ce::pop_lsb(t2), ce::BP);
                                    bd.stm = 1;
                                    loc_nf.push_back("NEW_BASE(" + std::to_string(w) + "v" + std::to_string(b) + ", code=" + std::to_string(bs.code()) + ") " + bd.fen());
                                }
                            }
                        }
                    } else {
                        ++s_fail;
                        if (loc_f.size() < 10) {
                            ce::Board bd; bd.clear(); bd.put(wk, ce::WK); bd.put(bk, ce::BK);
                            ce::U t1 = wp_all; while (t1) bd.put(ce::pop_lsb(t1), ce::WP);
                            ce::U t2 = bp; while (t2) bd.put(ce::pop_lsb(t2), ce::BP);
                            bd.stm = 1;
                            loc_f.push_back("UNSOLVED(" + std::to_string(w) + "v" + std::to_string(b) + ") " + bd.fen());
                        }
                    }
                };

                auto place_b = [&](auto&& selfB, int remB, ce::U avB, ce::U wp_o, ce::U bp) -> void {
                    if (remB == 0) { eval_b(wp_o, bp); return; }
                    int cnt = __builtin_popcountll(avB); if (cnt < remB) return;
                    ce::U m = avB; while (cnt >= remB) { int s = ce::pop_lsb(m); --cnt; selfB(selfB, remB - 1, m, wp_o, bp | ce::bit(s)); }
                };
                auto place_w = [&](auto&& selfW, int remW, int remB, ce::U avW, ce::U avB, ce::U wp_o, ce::U bp) -> void {
                    if (remW == 0) { place_b(place_b, remB, avB & ~wp_o, wp_o, bp); return; }
                    int cnt = __builtin_popcountll(avW); if (cnt < remW) return;
                    ce::U m = avW; while (cnt >= remW) { int s = ce::pop_lsb(m); --cnt; selfW(selfW, remW - 1, remB, m, avB, wp_o | ce::bit(s), bp); }
                };
                auto cover = [&](auto&& selfC, ce::U rem_esc, int remW, int remB, ce::U bW, ce::U bB, ce::U wp_o, ce::U bp) -> void {
                    if (rem_esc == 0) {
                        place_w(place_w, remW, remB, pl::PAWNS_MASK & ~bW & ~wp_o & ~bp, pl::PAWNS_MASK & ~bB & ~wp_o & ~bp, wp_o, bp);
                        return;
                    }
                    if (__builtin_popcountll(rem_esc) > 2 * remW + remB) return;
                    int e = __builtin_ctzll(rem_esc);
                    ce::U cBW = bW, cBB = bB;
                    if (remW > 0) {
                        ce::U wo = ce::T.att[ce::BP][e] & pl::PAWNS_MASK & ~cBW;
                        while (wo) { int s = ce::pop_lsb(wo); ce::U bs = ce::bit(s); selfC(selfC, rem_esc & ~ce::T.att[ce::WP][s], remW - 1, remB, cBW | bs, cBB | bs, wp_o | bs, bp); cBW |= bs; }
                    }
                    if (remB > 0 && ((pl::PAWNS_MASK & ~cBB) & ce::bit(e))) {
                        ce::U be = ce::bit(e); selfC(selfC, rem_esc & ~be, remW, remB - 1, cBW | be, cBB | be, wp_o, bp | be);
                    }
                };
                cover(cover, esc, w - 1, b, banW, banB, 0, 0);
            }

            #pragma omp critical
            {
                for (uint64_t c : loc_nb) new_bases.insert(c);
                for (auto& s : loc_f) if (fail_fens.size() < 40) fail_fens.push_back(s);
                for (auto& s : loc_nf) if (newb_fens.size() < 20) newb_fens.push_back(s);
            }
        }
        std::cout << "  Split " << w << "v" << b << " (L-half, " << split_sigs.size() << " sigs): matched=" << s_match
                  << " ok_in_book=" << s_inb << " ok_new_valid=" << s_new
                  << " unsolved=" << s_fail << " cc_fail=" << s_ccf
                  << " direct_15cap=" << s_15 << " max_cont_hm=" << s_max_hm
                  << " (" << std::fixed << std::setprecision(2) << (omp_get_wtime() - ts) << "s)\n" << std::flush;
        g_match += s_match; g_inbook += s_inb; g_newb += s_new; g_fail += s_fail; g_ccfail += s_ccf; g_15 += s_15;
    }

    std::cout << "\nTOTAL ALL-58-all8p Necessary-Condition Re-Audit (L-half): matched=" << g_match
              << " ok_in_book=" << g_inbook << " ok_new_valid=" << g_newb
              << " (unique_new_valid=" << new_bases.size() << ")"
              << " unsolved=" << g_fail << " cc_fail=" << g_ccfail
              << " direct_15cap=" << g_15
              << " in " << std::fixed << std::setprecision(2) << (omp_get_wtime() - t0) << "s\n";
    for (const auto& s : fail_fens) std::cout << "  [FAIL] " << s << "\n";
    for (const auto& s : newb_fens) std::cout << "  [NEW_BASE] " << s << "\n";
    return (g_fail == 0 && g_ccfail == 0) ? 0 : 1;
}
