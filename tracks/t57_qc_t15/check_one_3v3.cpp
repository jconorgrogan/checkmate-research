#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t15_six_pawn/planner_fast.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cc = clean_chess;
static inline cc::Move to_cc(ce::Move m) {
    cc::PieceType pr = m.promo == 2 ? cc::KNIGHT : m.promo == 3 ? cc::BISHOP : m.promo == 4 ? cc::ROOK : m.promo == 5 ? cc::QUEEN : cc::NONE;
    return cc::Move(m.from, m.to, pr);
}
static inline int mir_sq(int s) { return s ^ 7; }
static inline int flip_sq(int s) { return s ^ 56; }
static inline cc::Move mir_m(cc::Move m) { return cc::Move(mir_sq(m.from), mir_sq(m.to), (cc::PieceType)m.promo); }
static inline cc::Move flip_m(cc::Move m) { return cc::Move(flip_sq(m.from), flip_sq(m.to), (cc::PieceType)m.promo); }
static std::vector<cc::Move> make_bf(const std::vector<cc::Move>& w) {
    int f0 = cc::sq_file(w[0].from);
    std::vector<cc::Move> bf = {cc::Move(cc::G1, cc::F3), cc::Move(cc::make_sq(f0,6), cc::make_sq(f0,5)), cc::Move(cc::F3, cc::G1), cc::Move(cc::make_sq(f0,5), cc::make_sq(f0,4))};
    for (size_t i = 1; i < w.size(); ++i) bf.push_back(flip_m(w[i]));
    return bf;
}
static bool check_full(const std::vector<cc::Move>& full, const std::string& bfen, cc::Color win, uint16_t& mhm) {
    cc::Game g(cc::Position::startpos());
    for (size_t i = 0; i < full.size(); ++i) {
        if (!g.pos.is_legal(full[i])) return false;
        g.push(full[i]);
        if (i + 1 < full.size()) { if (g.is_automatic_game_over()) return false; }
        else { if (!g.pos.is_checkmate() || g.pos.turn != !win || g.pos.board_fen() != bfen) return false; }
    }
    mhm = g.max_clock_seen;
    return true;
}

int main() {
    const std::string t15 = "/Users/computer/checkmate-work/tracks/t15_six_pawn";
    std::unordered_set<uint64_t> valid_book;
    { std::ifstream f(t15 + "/bases_6p_all_valid.txt"); uint64_t c; int a,b,d,e,g,h; while (f >> c >> a >> b >> d >> e >> g >> h) valid_book.insert(c); }

    // 3K1k2/4PppP/6pP/8/8/8/8/8 b - - 0 1
    // wK=d8(59), bK=f8(61), chkp=e7(52), wp_o=h7(55)|h6(47), bp=f7(53)|g7(54)|g6(46)
    int wk = 59, bk = 61, chkp = 52;
    ce::U wp_o = ce::bit(55) | ce::bit(47);
    ce::U bp = ce::bit(53) | ce::bit(54) | ce::bit(46);
    ce::U wp_all = wp_o | ce::bit(chkp);

    pl::BaseSpec bs_new = pl::BaseSpec::from_code(1101642457144ULL);
    std::cout << "New base 1101642457144: valid=" << pl::is_valid_base(bs_new)
              << " hw=" << std::hex << (int)bs_new.hw << " hb=" << (int)bs_new.hb
              << " offW=" << (int)bs_new.offW << " offB=" << (int)bs_new.offB
              << " exW=" << (int)bs_new.extra_wp << " exB=" << (int)bs_new.extra_bp << std::dec << "\n";

    // Try ALL 1-ply / 2-ply / 3-ply retro tails + strategies 0..120 to see if it solves using a BaseSpec ALREADY IN bases_6p_all_valid.txt!
    std::vector<pl::TargetPre> cands;
    pl::collect_retro_tails(wk, bk, chkp, wp_o, bp, cands, 120);
    // Also add 2-ply diag captures (N/R/B/Q)
    ce::U occ = ce::bit(wk) | ce::bit(bk) | wp_all | bp;
    ce::U diag = ce::T.att[ce::BP][chkp] & pl::PAWNS_MASK & ~occ;
    while (diag) {
        int a = ce::pop_lsb(diag);
        ce::U wp1 = wp_o | ce::bit(a);
        if (!pl::origins_ok_mask(wp1, 0)) continue;
        ce::U occ1 = (occ ^ ce::bit(chkp)) | ce::bit(a);
        for (int ct : {2, 4, 3, 5}) {
            uint8_t ep = ce::make_piece(1, ct);
            ce::U fr = ce::T.att[ep][chkp] & ~occ1;
            while (fr) {
                int esq = ce::pop_lsb(fr);
                if (ce::T.lineTo[esq][chkp] & occ1) continue;
                if ((ce::T.att[ep][esq] & ce::bit(wk)) && !(ce::T.lineTo[esq][wk] & occ1)) continue;
                pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                tp.extras[0] = {esq, ep}; tp.n_extras = 1; tp.stm = 1;
                tp.tail[0] = {(uint8_t)esq, (uint8_t)chkp, 0}; tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
                cands.push_back(tp);
            }
        }
    }
    int src1 = chkp - 8;
    if (!(occ & ce::bit(src1))) {
        pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_o | ce::bit(src1); tp.bp = bp;
        tp.n_extras = 0; tp.stm = 0; tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
        cands.push_back(tp);
    }

    pl::BaseSpec found_bs; std::vector<ce::Move> found_mv; bool found_in_book = false;
    int mq = 0, mp = 0;
    for (int st = 0; st <= 120 && !found_in_book; ++st) {
        for (auto& tp : cands) {
            pl::BaseSpec bs; std::vector<ce::Move> mv;
            if (pl::solve_via_target(tp, wk, bk, wp_all, bp, bs, mq, mp, st, &mv, true)) {
                if (valid_book.count(bs.code())) {
                    found_bs = bs; found_mv = std::move(mv); found_in_book = true;
                    std::cout << "FOUND IN VALID BOOK! st=" << st << " code=" << bs.code()
                              << " plies=" << found_mv.size() << " mq=" << mq << "\n";
                    break;
                }
            }
        }
    }
    if (!found_in_book) {
        std::cout << "NOT FOUND IN VALID BOOK!\n";
        return 1;
    }

    // Splice with base_games_6p_all.txt and verify ALL 4 full games (W/B x L/R) in clean_chess.hpp!
    std::vector<cc::Move> pL, pR;
    {
        std::ifstream f(t15 + "/base_games_6p_all.txt");
        std::string line;
        while (std::getline(f, line)) {
            std::istringstream iss(line);
            uint64_t c; int m;
            if (!(iss >> c >> m) || c != found_bs.code()) continue;
            std::string u;
            while (iss >> u) (m == 0 ? pL : pR).push_back(cc::Move::from_uci(u));
        }
    }
    std::vector<cc::Move> cont, contR, contBL, contBR;
    for (auto m : found_mv) {
        auto cm = to_cc(m);
        cont.push_back(cm); contR.push_back(mir_m(cm));
        contBL.push_back(flip_m(cm)); contBR.push_back(flip_m(mir_m(cm)));
    }
    cc::Position pt = cc::Position::from_fen("3K1k2/4PppP/6pP/8/8/8/8/8 b - - 0 1");
    uint16_t h1=0,h2=0,h3=0,h4=0;
    auto splice = [](const std::vector<cc::Move>& a, const std::vector<cc::Move>& b) {
        auto r = a; r.insert(r.end(), b.begin(), b.end()); return r;
    };
    bool ok1 = check_full(splice(pL, cont), pt.board_fen(), cc::WHITE, h1);
    bool ok2 = check_full(splice(make_bf(pL), contBL), pt.mirror().board_fen(), cc::BLACK, h2);
    bool ok3 = check_full(splice(pR, contR), pt.flip_horizontal().board_fen(), cc::WHITE, h3);
    bool ok4 = check_full(splice(make_bf(pR), contBR), pt.flip_horizontal().mirror().board_fen(), cc::BLACK, h4);
    std::cout << "4-sym full E2E clean_chess.hpp replay: W_L=" << ok1 << "(hm=" << h1 << ") B_L=" << ok2
              << "(hm=" << h2 << ") W_R=" << ok3 << "(hm=" << h3 << ") B_R=" << ok4 << "(hm=" << h4 << ")\n";
    return (ok1 && ok2 && ok3 && ok4) ? 0 : 1;
}
