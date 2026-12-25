// Stage-3 Clean-Room Gate-1 Capture-3 Exit Audit Helper (uses clean_chess.hpp)
// Computes exact (nb_blocked_files, lp_locked_pawns, blocked_mask, triple_mask, quad_mask,
// per-file locked counts, is_pxp, is_ep) for every 30p -> 29p capture exit!

#ifdef NDEBUG
#error Assertions required
#endif

#pragma once
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>

namespace stage3_audit {

using namespace std;
using namespace clean_chess;

struct PawnSig {
    uint8_t nb = 0;            // number of blocked files (0..8)
    uint8_t lp = 0;            // total locked pawns across blocked files (0..16)
    uint8_t blocked_mask = 0;  // bit f = 1 iff file f is blocked
    uint8_t triple_mask = 0;   // bit f = 1 iff file f has 3 locked pawns
    uint8_t quad_mask = 0;     // bit f = 1 iff file f has >= 4 locked pawns
    uint8_t w_single_mask = 0; // bit f = 1 iff blocked file f has exactly 1 locked White pawn
    uint8_t b_single_mask = 0; // bit f = 1 iff blocked file f has exactly 1 locked Black pawn
    uint8_t cnt[8] = {};       // locked pawn count per file f

    // Exact 64-bit compact key for histogramming unique locked-file signatures
    uint64_t key() const {
        uint64_t k = (uint64_t(nb) << 56) | (uint64_t(lp) << 48) |
                     (uint64_t(blocked_mask) << 40) | (uint64_t(triple_mask) << 32) |
                     (uint64_t(quad_mask) << 24) | (uint64_t(w_single_mask) << 16) |
                     (uint64_t(b_single_mask) << 8);
        return k;
    }

    string shape_str() const {
        static const char* F = "abcdefgh";
        string s;
        for (int f = 0; f < 8; f++) {
            if (cnt[f] == 0) s += '.';
            else s += char('0' + cnt[f]);
        }
        s += " [empty=";
        for (int f = 0; f < 8; f++) if (!(blocked_mask & (1 << f))) s += F[f];
        s += "]";
        return s;
    }
};

static inline PawnSig compute_pawn_sig(const Position& p) {
    PawnSig sig;
    uint64_t wp = p.pieces(WHITE, PAWN);
    uint64_t bp = p.pieces(BLACK, PAWN);
    for (int f = 0; f < 8; f++) {
        uint64_t fmask = 0x0101010101010101ULL << f;
        uint64_t wf = wp & fmask;
        uint64_t bf = bp & fmask;
        if (!wf || !bf) continue;
        int min_w = sq_rank(std::countr_zero(wf));
        int max_b = sq_rank(63 - std::countl_zero(bf));
        if (min_w >= max_b) continue;
        int lw = 0, lb = 0;
        uint64_t t = wf;
        while (t) {
            int sq = std::countr_zero(t); t &= t - 1;
            if (sq_rank(sq) < max_b) lw++;
        }
        t = bf;
        while (t) {
            int sq = std::countr_zero(t); t &= t - 1;
            if (sq_rank(sq) > min_w) lb++;
        }
        assert(lw >= 1 && lb >= 1);
        int tot = lw + lb;
        sig.nb++;
        sig.lp += (uint8_t)tot;
        sig.blocked_mask |= (uint8_t)(1 << f);
        if (tot == 3) sig.triple_mask |= (uint8_t)(1 << f);
        if (tot >= 4) sig.quad_mask |= (uint8_t)(1 << f);
        if (lw == 1) sig.w_single_mask |= (uint8_t)(1 << f);
        if (lb == 1) sig.b_single_mask |= (uint8_t)(1 << f);
        sig.cnt[f] = (uint8_t)tot;
    }
    assert(sig.lp >= 2 * sig.nb);
    return sig;
}

struct ExitAudit {
    long long total_caps = 0;
    long long pxp_caps = 0;
    long long ep_caps = 0;
    long long lose_castles = 0;   // MUST BE 0 whenever lose_tag is pruned without handling castling!
    long long ep_on_quiet = 0;    // count of quiet leaves with legal EP (checked for Gate 1)
    int min_nb = 99;
    int min_lp = 99;
    map<pair<int, int>, long long> nb_lp_hist;
    map<uint64_t, long long> sig_hist;
    vector<string> low_nb_samples;   // ALL samples with nb <= 4 (capped at 200)
    vector<string> nb5_lp10_samples; // samples with nb == 5 && lp == 10 (capped at 200)

    void record_capture(const Position& before, const Move& mv, const string& ctx) {
        assert(before.is_legal(mv));
        assert(before.is_capture(mv));
        bool is_ep = before.is_en_passant(mv);
        bool is_pxp = (before.piece_type_at(mv.from) == PAWN) &&
                      (is_ep || before.piece_type_at(mv.to) == PAWN);
        Position after = before.push(mv);
        assert(after.piece_count() == 29);
        PawnSig sig = compute_pawn_sig(after);
        total_caps++;
        if (is_pxp) pxp_caps++;
        if (is_ep) ep_caps++;
        if (sig.nb < min_nb) min_nb = sig.nb;
        if (sig.lp < min_lp) min_lp = sig.lp;
        nb_lp_hist[{sig.nb, sig.lp}]++;
        if (sig.nb <= 6) sig_hist[sig.key()]++;
        if (sig.nb <= 4 && low_nb_samples.size() < 200) {
            ostringstream os;
            os << "LOW_NB(" << (int)sig.nb << "," << (int)sig.lp << ") " << ctx
               << " mv=" << mv.to_uci() << (is_pxp ? " [PxP]" : "") << (is_ep ? " [EP]" : "")
               << " sig=" << sig.shape_str() << " fen_before=" << before.fen();
            low_nb_samples.push_back(os.str());
        } else if (sig.nb == 5 && sig.lp == 10 && nb5_lp10_samples.size() < 200) {
            ostringstream os;
            os << "NB5_LP10 " << ctx
               << " mv=" << mv.to_uci() << (is_pxp ? " [PxP]" : "") << (is_ep ? " [EP]" : "")
               << " sig=" << sig.shape_str() << " fen_before=" << before.fen();
            nb5_lp10_samples.push_back(os.str());
        }
    }

    // Record ALL tag-preserving capture replies of a forced-3rd-capture check state `chk_pos`!
    void record_forced_check(const Position& chk_pos, uint8_t req, const string& ctx) {
        assert(chk_pos.in_check() && !chk_pos.is_checkmate());
        int cap_cnt = 0;
        for (const Move& mr : chk_pos.legal_moves()) {
            Position q = chk_pos.push(mr);
            if (chk_pos.is_castling(mr)) {
                lose_castles++;
                continue;
            }
            if ((q.castling & req) != req) continue;
            assert(chk_pos.is_capture(mr) && "Non-capture tag-preserving reply inside forced check!");
            record_capture(chk_pos, mr, ctx + "+chk:" + mr.to_uci());
            cap_cnt++;
        }
        // Note: cap_cnt can be 0 if EVERY legal reply to check loses a required castling right (e.g. Kf1/Kd1 with WK/WQ req)!
        (void)cap_cnt;
    }

    void merge(const ExitAudit& o) {
        total_caps += o.total_caps;
        pxp_caps += o.pxp_caps;
        ep_caps += o.ep_caps;
        lose_castles += o.lose_castles;
        ep_on_quiet += o.ep_on_quiet;
        if (o.min_nb < min_nb) min_nb = o.min_nb;
        if (o.min_lp < min_lp) min_lp = o.min_lp;
        for (const auto& [k, v] : o.nb_lp_hist) nb_lp_hist[k] += v;
        for (const auto& [k, v] : o.sig_hist) sig_hist[k] += v;
        for (const auto& s : o.low_nb_samples) if (low_nb_samples.size() < 200) low_nb_samples.push_back(s);
        for (const auto& s : o.nb5_lp10_samples) if (nb5_lp10_samples.size() < 200) nb5_lp10_samples.push_back(s);
    }

    void print_summary(const string& label, const string& sig_out_path = "") const {
        cout << "=== EXIT AUDIT [" << label << "] ===\n";
        cout << "  total_caps=" << total_caps << " pxp=" << pxp_caps << " ep=" << ep_caps
             << " lose_castles=" << lose_castles << " ep_on_quiet=" << ep_on_quiet << "\n";
        cout << "  min_nb=" << min_nb << " min_lp=" << min_lp << "\n";
        cout << "  (nb,lp) hist:";
        for (const auto& [k, v] : nb_lp_hist) cout << " (" << k.first << "," << k.second << "):" << v;
        cout << "\n";
        cout << "  distinct nb<=6 sigs=" << sig_hist.size()
             << " | LOW_NB(<=4)_samples=" << low_nb_samples.size()
             << " | NB5_LP10_samples=" << nb5_lp10_samples.size() << "\n";
        for (size_t i = 0; i < min<size_t>(low_nb_samples.size(), 25); i++)
            cout << "    " << low_nb_samples[i] << "\n";
        for (size_t i = 0; i < min<size_t>(nb5_lp10_samples.size(), 15); i++)
            cout << "    " << nb5_lp10_samples[i] << "\n";
        if (!sig_out_path.empty()) {
            ofstream out(sig_out_path);
            assert(out);
            for (const auto& [k, v] : sig_hist) {
                int nb = (k >> 56) & 255;
                int lp = (k >> 48) & 255;
                int bm = (k >> 40) & 255;
                int tm = (k >> 32) & 255;
                int qm = (k >> 24) & 255;
                int ws = (k >> 16) & 255;
                int bs = (k >> 8) & 255;
                out << label << " " << nb << " " << lp << " " << bm << " " << tm << " " << qm
                    << " " << ws << " " << bs << " " << v << "\n";
            }
        }
    }
};

} // namespace stage3_audit
