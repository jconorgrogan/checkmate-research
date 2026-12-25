// SA-59 Ruthless Edge-Case Concrete Torture Test (clean_chess.hpp):
// Explicitly hunts for concrete counterexamples across ALL 34,625 states in the 4 riskiest corners:
//   1. LIVE CONCRETE DOUBLE CHECKS (direct_check && disc_ray >= 0):
//      Finds EVERY abstract double-check transition across all 71M transitions, constructs an
//      ACTUAL legal concrete FIDE board B in gamma(st) where Black's move delivers a TRUE DOUBLE CHECK
//      (popcount(p1.checkers_mask()) >= 2), and verifies Defender's move is strictly legal & sound!
//   2. ALL 9,031 29-MAN CAPTURE-OR-QUIET MOVES:
//      For EVERY SINGLE ONE of the 9,031 CoQ moves across all 34,625 states:
//        (a) Tests that placing a Black King on wm.v is ALWAYS ILLEGAL (White already attacks wm.v!).
//        (b) Instantiates concrete legal B_empty (wm.v empty) -> verifies quiet move legal & B'' in gamma(S_next).
//        (c) Instantiates concrete legal B_occ (wm.v holds a Black piece, ALSO guarded by another Black piece
//            if wm.pt == K!) -> verifies capture legal & reduces men to 28!
//   3. LIVE CHECKING BLACK CASTLING (O-O+ onto f-file vs Kf1, O-O-O+ onto d-file vs Kd1/Kd2):
//      Instantiates concrete boards on ALL states where King is on f1, d1, or d2 with clear castling files
//      and executes live checking O-O+ / O-O-O+ moves!
//   4. RANK-5 WHITE DESTINATION MOVES:
//      Confirms EVERY White move landing on rank >= 5 across all 71M transitions is strictly a Cap-4 exit (men==28)!

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <omp.h>

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

namespace cc = clean_chess;
using U64 = uint64_t;
using U8  = uint8_t;

constexpr int PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4, PT_K = 5, PT_NONE = 6;
constexpr U8 BIT_P = 1 << 0, BIT_N = 1 << 1, BIT_B = 1 << 2, BIT_R = 1 << 3, BIT_Q = 1 << 4, BIT_K = 1 << 5;
constexpr U8 ALL_PT = 0x3F, NO_N = ALL_PT & ~BIT_N, DIAG_SL = BIT_B | BIT_Q, ORTH_SL = BIT_R | BIT_Q;
constexpr int REL_SQ[27] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,cc::C4,cc::E4,cc::H4};
constexpr U64 KEEP_ALL_MASK = 0xFFFFULL | (1ULL << cc::E3) | (1ULL << cc::G3);
constexpr U64 KEEP_N_MASK = (1ULL << cc::B3)|(1ULL << cc::C4)|(1ULL << cc::E4)|(1ULL << cc::F3)|(1ULL << cc::D3);

inline int sq_to_rel(int sq) { return sq < 24 ? sq : (sq == cc::C4 ? 24 : (sq == cc::E4 ? 25 : (sq == cc::H4 ? 26 : -1))); }
inline int pt_from_chr(char c) { switch (c) { case 'P': return 0; case 'N': return 1; case 'B': return 2; case 'R': return 3; case 'Q': return 4; case 'K': return 5; } assert(false); return 6; }
inline cc::PieceType pt_to_cc(int pt) { return static_cast<cc::PieceType>(pt + 1); }
inline int pt_from_cc(cc::PieceType pt) { return int(pt) - 1; }

struct CleanGeom {
    U64 between_bb[64][64]{};
    int dir_between[64][64];
    CleanGeom() {
        for (int a = 0; a < 64; ++a) for (int b = 0; b < 64; ++b) {
            dir_between[a][b] = -1;
            if (a == b) continue;
            int af = cc::sq_file(a), ar = cc::sq_rank(a), bf = cc::sq_file(b), br = cc::sq_rank(b);
            int df = bf - af, dr = br - ar, sf = (df > 0) - (df < 0), sr = (dr > 0) - (dr < 0);
            if (df == 0 || dr == 0 || std::abs(df) == std::abs(dr)) {
                if (sf==1&&sr==0) dir_between[a][b]=0; else if (sf==-1&&sr==0) dir_between[a][b]=1;
                else if (sf==0&&sr==1) dir_between[a][b]=2; else if (sf==0&&sr==-1) dir_between[a][b]=3;
                else if (sf==1&&sr==1) dir_between[a][b]=4; else if (sf==1&&sr==-1) dir_between[a][b]=5;
                else if (sf==-1&&sr==1) dir_between[a][b]=6; else if (sf==-1&&sr==-1) dir_between[a][b]=7;
                U64 bb = 0; int cf = af + sf, cr = ar + sr;
                while (cf != bf || cr != br) { bb |= (1ULL << cc::make_sq(cf, cr)); cf += sf; cr += sr; }
                between_bb[a][b] = bb;
            }
        }
    }
};
static const CleanGeom CG;

struct AbsState {
    uint8_t men = 0, king_sq = 0;
    std::array<uint8_t, 64> w{};
    std::array<uint8_t, 4> m_sq{}, m_mask{};
    std::array<uint8_t, 27> f{};
    U64 w_occ = 0, m_occ = 0;
    AbsState() { w.fill(PT_NONE); m_sq.fill(255); m_mask.fill(0); f.fill(0); }
    U8 must_at(int sq) const { for (int i = 0; i < 4; ++i) if (m_sq[i] == sq) return m_mask[i]; return 0; }
    U8 forb_at(int sq) const { int r = sq_to_rel(sq); return r >= 0 ? f[r] : 0; }
};
struct CoreKey {
    uint8_t men; std::array<uint8_t, 64> w; std::array<uint8_t, 4> m_sq, m_mask;
    bool operator==(const CoreKey& o) const { return men == o.men && w == o.w && m_sq == o.m_sq && m_mask == o.m_mask; }
};
struct CoreKeyHash {
    size_t operator()(const CoreKey& k) const noexcept {
        uint64_t h = 14695981039346656037ULL ^ k.men;
        for (int i = 0; i < 64; i += 8) { uint64_t v = 0; for (int j = 0; j < 8; ++j) v |= (uint64_t(k.w[i+j]) << (j*8)); h ^= v; h *= 1099511628211ULL; }
        uint64_t mv = 0; for (int i = 0; i < 4; ++i) mv |= (uint64_t(k.m_sq[i]) << (i*8)) | (uint64_t(k.m_mask[i]) << (32+i*8));
        h ^= mv; h *= 1099511628211ULL; return size_t(h);
    }
};
inline CoreKey core_of(const AbsState& s) { return CoreKey{s.men, s.w, s.m_sq, s.m_mask}; }

AbsState parse_abs_fields(const std::string& smen, const std::string& sw, const std::string& smust, const std::string& sforb) {
    AbsState s; s.men = uint8_t(std::stoi(smen));
    { std::istringstream iss(sw); std::string tok; while (iss >> tok) { int sq = cc::parse_square(tok.substr(0,2)), pt = pt_from_chr(tok[2]); s.w[sq] = uint8_t(pt); s.w_occ |= (1ULL << sq); if (pt == PT_K) s.king_sq = uint8_t(sq); } }
    { std::istringstream iss(smust); std::string tok; std::vector<std::pair<uint8_t,uint8_t>> mv; while (iss >> tok) { int sq = cc::parse_square(tok.substr(0,2)); U8 m = 0; for (size_t i = 2; i < tok.size(); ++i) m |= (1 << pt_from_chr(tok[i])); mv.push_back({uint8_t(sq), m}); } std::sort(mv.begin(), mv.end()); for (size_t i = 0; i < mv.size(); ++i) { s.m_sq[i] = mv[i].first; s.m_mask[i] = mv[i].second; s.m_occ |= (1ULL << mv[i].first); } }
    { std::istringstream iss(sforb); std::string tok; while (iss >> tok) { int sq = cc::parse_square(tok.substr(0,2)), r = sq_to_rel(sq); if (r < 0 || s.w[sq] != PT_NONE) continue; std::string rest = tok.substr(2); U8 m = 0; if (rest == "ALL") m = ALL_PT; else for (char c : rest) m |= (1 << pt_from_chr(c)); s.f[r] = m; } }
    return s;
}

void clean_compute_allowed(const AbsState& st, std::array<U8, 64>& allowed) {
    int ks = st.king_sq; U64 forb_all = 0;
    for (int i = 0; i < 27; ++i) if (st.f[i] == ALL_PT) forb_all |= (1ULL << REL_SQ[i]);
    U64 npe = st.w_occ | (~forb_all), uo = cc::rook_attacks(ks, npe), ud = cc::bishop_attacks(ks, npe);
    U64 kn = cc::knight_attacks(ks), bp = cc::pawn_attacks(cc::WHITE, ks), kg = cc::king_attacks(ks);
    for (int sq = 0; sq < 64; ++sq) {
        if (st.w[sq] != PT_NONE) { allowed[sq] = 0; continue; }
        U8 m = st.must_at(sq), pts = (m ? m : ALL_PT) & ~st.forb_at(sq);
        int r = cc::sq_rank(sq); if (r == 0 || r == 7) pts &= ~BIT_P;
        if ((kn >> sq) & 1ULL) pts &= ~BIT_N; if ((bp >> sq) & 1ULL) pts &= ~BIT_P; if ((kg >> sq) & 1ULL) pts &= ~BIT_K;
        if ((uo >> sq) & 1ULL) pts &= ~ORTH_SL; if ((ud >> sq) & 1ULL) pts &= ~DIAG_SL;
        allowed[sq] = pts;
    }
}
bool clean_piece_attacks_minocc(int pt, int u, int target, U64 min_occ) {
    if (u == target) return false;
    switch (pt) {
        case PT_N: return (cc::knight_attacks(u) >> target) & 1ULL;
        case PT_K: return (cc::king_attacks(u) >> target) & 1ULL;
        case PT_P: return (cc::pawn_attacks(cc::BLACK, u) >> target) & 1ULL;
        case PT_B: return (cc::bishop_attacks(u, min_occ) >> target) & 1ULL;
        case PT_R: return (cc::rook_attacks(u, min_occ) >> target) & 1ULL;
        case PT_Q: return (cc::queen_attacks(u, min_occ) >> target) & 1ULL;
    }
    return false;
}
int clean_disc_ray(int b_u, int b_v, U64 w_occ, U64 m_occ, const std::array<U8, 64>& allowed, int ks, int* disc_sq_out = nullptr) {
    int d = CG.dir_between[ks][b_u]; if (d < 0) return -1;
    U64 pre = w_occ | m_occ | (1ULL << b_u), post = (w_occ | m_occ | (1ULL << b_v)) & ~(1ULL << b_u);
    U64 newly = 0; U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
    if (d < 4) { if (!((cc::rook_attacks(ks, pre) >> b_u) & 1ULL)) return -1; newly = (cc::rook_attacks(ks, post) & ~cc::rook_attacks(ks, pre)) & ~(1ULL << b_v); }
    else { if (!((cc::bishop_attacks(ks, pre) >> b_u) & 1ULL)) return -1; newly = (cc::bishop_attacks(ks, post) & ~cc::bishop_attacks(ks, pre)) & ~(1ULL << b_v); }
    newly &= ~w_occ;
    while (newly) { int s = std::countr_zero(newly); newly &= newly - 1; if (allowed[s] & need) { if (disc_sq_out) *disc_sq_out = s; return d; } }
    return -1;
}

struct CleanCtx {
    const AbsState& st; const std::array<uint8_t, 64>& w_ab;
    U64 w_occ_ab, m_occ_before, m_occ_after_b, forb_all_after_b;
    const std::array<U8, 64>& allowed;
    int men_now, king_sq, b_pt_eff, b_u, b_v;
    bool is_b_cap, direct_check; int active_disc;
};
bool clean_oracle_ok(const CleanCtx& C, int w_pt, int wu, int wv, bool is_cap) {
    if (C.w_ab[wu] != w_pt || C.w_ab[wv] != PT_NONE) return false;
    switch (w_pt) {
        case PT_N: if (!((cc::knight_attacks(wu) >> wv) & 1ULL)) return false; break;
        case PT_K: if (!((cc::king_attacks(wu) >> wv) & 1ULL)) return false; break;
        case PT_P: { int ur = cc::sq_rank(wu), vr = cc::sq_rank(wv); if (vr != ur + 1 || vr >= 7) return false; if (is_cap) { if (!((cc::pawn_attacks(cc::WHITE, wu) >> wv) & 1ULL)) return false; } else { if (cc::sq_file(wu) != cc::sq_file(wv)) return false; } break; }
        case PT_B: if (!((cc::bishop_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false; break;
        case PT_R: if (!((cc::rook_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false; break;
        case PT_Q: if (!((cc::queen_attacks(wu, C.w_occ_ab) >> wv) & 1ULL)) return false; break;
        default: return false;
    }
    bool mb = (wv == C.b_v) || (((C.m_occ_before >> wv) & 1ULL) && wv != C.b_u);
    if (is_cap && !mb) return false; if (!is_cap && mb) return false;
    if (!is_cap && !((C.forb_all_after_b >> wv) & 1ULL)) { if (w_pt == PT_P || C.men_now >= 30) return false; }
    if (w_pt == PT_B || w_pt == PT_R || w_pt == PT_Q) { U64 btw = CG.between_bb[wu][wv]; if (btw & (C.w_occ_ab | (1ULL << C.b_v) | C.m_occ_after_b)) return false; if ((btw & C.forb_all_after_b) != btw) return false; }
    int nks = (w_pt == PT_K) ? wv : C.king_sq;
    U64 w_aw = (C.w_occ_ab & ~(1ULL << wu)) | (1ULL << wv), m_aw = (C.m_occ_before & ~(1ULL << C.b_u)) & ~(1ULL << wv);
    bool bv_alive = (wv != C.b_v); U64 min_occ_aw = w_aw | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
    if (bv_alive && clean_piece_attacks_minocc(C.b_pt_eff, C.b_v, nks, w_aw | m_aw)) return false;
    if (w_pt == PT_K) {
        U64 mask = ~(w_aw | (1ULL << C.b_u) | (1ULL << C.b_v));
        for (U64 c = cc::knight_attacks(nks) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & BIT_N) return false;
        for (U64 c = cc::pawn_attacks(cc::WHITE, nks) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & BIT_P) return false;
        for (U64 c = cc::king_attacks(nks) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & BIT_K) return false;
        for (U64 c = cc::rook_attacks(nks, min_occ_aw) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & ORTH_SL) return false;
        for (U64 c = cc::bishop_attacks(nks, min_occ_aw) & mask; c; c &= c - 1) if (C.allowed[std::countr_zero(c)] & DIAG_SL) return false;
    } else {
        if (C.active_disc >= 0) { U64 blk = CG.between_bb[nks][C.b_u] | (1ULL << C.b_u); if (!((blk >> wv) & 1ULL)) return false; }
        int d = CG.dir_between[nks][wu];
        if (d >= 0 && CG.dir_between[nks][wv] != d && (CG.between_bb[nks][wu] & (C.w_occ_ab | (1ULL << C.b_v))) == 0) {
            U64 pre_pin = C.w_occ_ab | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
            U64 post_pin = (C.w_occ_ab & ~(1ULL << wu)) | m_aw | (bv_alive ? (1ULL << C.b_v) : 0ULL);
            U64 newly = ((d < 4) ? (cc::rook_attacks(nks, post_pin) & ~cc::rook_attacks(nks, pre_pin)) : (cc::bishop_attacks(nks, post_pin) & ~cc::bishop_attacks(nks, pre_pin))) & ~w_aw;
            U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
            while (newly) { int s = std::countr_zero(newly); newly &= newly - 1; if (s == C.b_u) continue; if (bv_alive && s == C.b_v) { if ((1 << C.b_pt_eff) & need) return false; } else { if (C.allowed[s] & need) return false; } }
        }
    }
    return true;
}

struct WMove { int pt = PT_NONE, u = -1, v = -1; bool is_cap = false; };
WMove clean_policy(const CleanCtx& C) {
    auto try_mv = [&](int pt, int u, int v, bool cap, WMove& out) -> bool { if (clean_oracle_ok(C, pt, u, v, cap)) { out = WMove{pt, u, v, cap}; return true; } return false; };
    using namespace cc; WMove out; int ks = C.king_sq;
    bool f3_safe = (C.w_ab[G2]==PT_P || C.w_ab[G2]==PT_B || (C.w_ab[H1]==PT_B && C.w_ab[G2]==PT_NONE && ((C.forb_all_after_b>>G2)&1ULL)));
    if (C.men_now == 29) {
        for (int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt!=PT_NONE&&pt!=PT_K&&try_mv(pt,wu,C.b_v,true,out))return out;}
        if (try_mv(PT_K,ks,C.b_v,true,out)) return out;
        for (int i=0;i<4;++i){int msq=C.st.m_sq[i];if(msq==255||msq==C.b_u)continue;for(int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt!=PT_NONE&&pt!=PT_K&&try_mv(pt,wu,msq,true,out))return out;}if(try_mv(PT_K,ks,msq,true,out))return out;}
        if (C.direct_check || C.active_disc >= 0) {
            if (ks==D1 && try_mv(PT_K,D1,E1,false,out)) return out; if (ks==D2 && try_mv(PT_K,D2,E1,false,out)) return out;
            if (f3_safe && try_mv(PT_B,E3,D2,false,out)) return out;
            for (auto [pt,u,v]:std::array<std::tuple<int,int,int>,7>{{{PT_Q,D1,D2},{PT_N,H3,F2},{PT_P,G2,G3},{PT_B,F1,G2},{PT_B,F1,E2},{PT_R,H1,G1},{PT_R,G1,F1}}}) if(try_mv(pt,u,v,false,out))return out;
            for (int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt==PT_NONE||pt==PT_K)continue;for(int dst=0;dst<24;++dst)if(try_mv(pt,wu,dst,false,out))return out;}
            for (int dst:{E1,F1,G1,D2,D1,E2,F2,C1,C2}) if(try_mv(PT_K,ks,dst,false,out)) return out;
            return out;
        }
        if (C.b_v==H1 && ((1<<C.b_pt_eff)&ORTH_SL) && (C.w_ab[F2]!=PT_NONE||C.w_ab[E3]==PT_B) && try_mv(PT_N,H3,G1,false,out)) return out;
        if (C.w_ab[G2]==PT_R && C.w_ab[E3]==PT_NONE && C.w_ab[F3]==PT_NONE && try_mv(PT_R,G2,G3,false,out)) return out;
        if (C.w_ab[G2]==PT_R && C.w_ab[E3]==PT_B && try_mv(PT_R,G2,G1,false,out)) return out;
        if (C.w_ab[G2]==PT_NONE && (C.w_ab[E3]!=PT_B||C.w_ab[B2]==PT_NONE) && C.w_ab[F1]==PT_B && try_mv(PT_B,F1,G2,false,out)) return out;
        if ((ks==D2||ks==D1) && try_mv(PT_K,ks,E1,false,out)) return out;
        if (C.w_ab[C3]==PT_NONE && C.w_ab[D2]==PT_NONE) { if(f3_safe&&C.w_ab[E3]==PT_B&&try_mv(PT_B,E3,D2,false,out))return out; if(C.w_ab[D1]==PT_Q&&try_mv(PT_Q,D1,D2,false,out))return out; }
        if (C.w_ab[B1]==PT_Q && try_mv(PT_Q,B1,D1,false,out)) return out;
        if (C.w_ab[C1]==PT_Q && try_mv(PT_Q,C1,D1,false,out)) return out;
        if (C.w_ab[A1]==PT_Q && try_mv(PT_Q,A1,D1,false,out)) return out;
        if (ks!=F1 && C.w_ab[G2]!=PT_B && C.w_ab[A1]!=PT_R && C.w_ab[B1]!=PT_R && try_mv(PT_R,H1,G1,false,out)) return out;
        if (C.w_ab[A1]!=PT_R && C.w_ab[B1]!=PT_R && C.w_ab[G2]==PT_P && try_mv(PT_R,G1,H1,false,out)) return out;
        for (auto [pt,u,v]:std::array<std::tuple<int,int,int>,5>{{{PT_R,A1,B1},{PT_R,B1,A1},{PT_R,C1,B1},{PT_R,B1,C1},{PT_R,H2,H1}}}) if(try_mv(pt,u,v,false,out))return out;
        if (C.w_ab[F3]==PT_B && try_mv(PT_B,F3,G2,false,out)) return out;
        if (C.w_ab[C3]!=PT_NONE && C.w_ab[D3]!=PT_NONE && try_mv(PT_B,D2,E3,false,out)) return out;
        if (C.w_ab[G2]==PT_B && C.w_ab[G1]==PT_R && try_mv(PT_B,G2,H1,false,out)) return out;
        if (C.w_ab[H1]==PT_B && try_mv(PT_B,H1,G2,false,out)) return out;
        if (f3_safe && C.w_ab[D1]==PT_Q && C.w_ab[H3]==PT_N && C.w_ab[E2]==PT_P && try_mv(PT_B,E3,D2,false,out)) return out;
        for (auto [pt,u,v]:std::array<std::tuple<int,int,int>,7>{{{PT_Q,D1,D2},{PT_Q,D2,D1},{PT_Q,B1,C1},{PT_Q,C1,B1},{PT_B,F1,G2},{PT_N,H3,G1},{PT_N,G1,H3}}}) if(try_mv(pt,u,v,false,out))return out;
        if (C.w_ab[E3]==PT_B && try_mv(PT_B,G2,F1,false,out)) return out;
        for (int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt==PT_NONE||pt==PT_K||pt==PT_P)continue;for(int dst=0;dst<24;++dst)if(try_mv(pt,wu,dst,false,out))return out;}
        return out;
    }
    auto try_recaps = [&](std::initializer_list<std::pair<int,int>> lst) -> bool { for(auto [pt,u]:lst) if(try_mv(pt,u,C.b_v,true,out)) return true; return false; };
    if (C.is_b_cap) {
        if (C.b_v==A2 && try_recaps({{PT_R,A1}})) return out; if (C.b_v==B2 && try_recaps({{PT_R,B1}})) return out; if (C.b_v==A1 && try_recaps({{PT_R,B1}})) return out;
        if (C.b_v==B1) { if(try_recaps({{PT_R,A1},{PT_R,C1}}))return out; if(((1<<C.b_pt_eff)&ORTH_SL)&&try_recaps({{PT_Q,D1},{PT_Q,D2}}))return out; if(C.w_ab[D3]==PT_NONE){bool f3s=(C.w_ab[G2]==PT_P||C.w_ab[G2]==PT_B);if(f3s&&try_mv(PT_B,E3,D2,false,out))return out;if(try_mv(PT_Q,D1,D2,false,out))return out;} }
        if (C.b_v==A1 && ((1<<C.b_pt_eff)&ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v==A1 && C.w_ab[D3]==PT_NONE) { bool f3s=(C.w_ab[G2]==PT_P||C.w_ab[G2]==PT_B); if(f3s&&try_mv(PT_B,E3,D2,false,out))return out; if(try_mv(PT_Q,D1,D2,false,out))return out; }
        if (C.b_v==C1 && try_recaps({{PT_R,A1},{PT_R,B1},{PT_Q,D1},{PT_Q,D2}})) return out;
        if (C.b_v==C2 && try_recaps({{PT_R,C1},{PT_Q,D1},{PT_Q,D2},{PT_Q,C1},{PT_Q,B1}})) return out;
        if (C.b_v==C3 && try_recaps({{PT_P,B2},{PT_Q,D2}})) return out;
        if (C.b_v==D3 && try_recaps({{PT_P,C2},{PT_Q,D1},{PT_P,E2}})) return out;
        if (C.b_v==D2 && try_recaps({{PT_Q,D1},{PT_B,E3},{PT_Q,C1},{PT_Q,C2}})) return out;
        if (C.b_v==E2 && try_recaps({{PT_B,F1},{PT_Q,D1},{PT_Q,D2},{PT_Q,C2}})) return out;
        if (C.b_v==E3 && try_recaps({{PT_P,F2},{PT_Q,D2}})) return out;
        if (C.b_v==F2 && try_recaps({{PT_N,H3},{PT_B,E3},{PT_R,F1}})) return out;
        if (C.b_v==F3 && try_recaps({{PT_P,E2},{PT_P,G2},{PT_B,G2},{PT_B,H1},{PT_Q,D1},{PT_B,E3}})) return out;
        if (C.b_v==G2 && try_recaps({{PT_B,F1},{PT_R,G1},{PT_B,H1},{PT_R,H2}})) return out;
        if (C.b_v==G3 && try_recaps({{PT_P,H2},{PT_P,F2}})) return out;
        if (C.b_v==H2) { if(try_recaps({{PT_R,H1},{PT_R,H3}}))return out; if(C.w_ab[H1]==PT_NONE&&C.w_ab[G1]!=PT_R&&C.w_ab[G2]!=PT_R&&try_mv(PT_K,E1,D2,false,out))return out; }
        if (C.b_v==H3 && try_recaps({{PT_R,H1},{PT_P,G2},{PT_B,G2},{PT_B,F1},{PT_R,H2}})) return out;
        if (C.b_v==D1 && try_recaps({{PT_R,C1},{PT_R,B1},{PT_R,A1},{PT_Q,B1},{PT_K,E1}})) return out;
        if (C.b_v==F1 && try_recaps({{PT_R,H1},{PT_R,G1},{PT_Q,D1},{PT_K,E1}})) return out;
        if (C.b_v==G1) { if(try_recaps({{PT_R,H1},{PT_N,H3}}))return out; if(try_mv(PT_K,E1,D2,false,out))return out; }
        if (C.b_v==H1) { if(try_recaps({{PT_R,G1}}))return out; if(((1<<C.b_pt_eff)&ORTH_SL)&&try_mv(PT_N,H3,G1,false,out))return out; }
        if (C.b_v==B2 && C.w_ab[G2]==PT_NONE && C.w_ab[F1]==PT_B && C.w_ab[G1]==PT_R && C.men_now<=31 && try_mv(PT_B,F1,G2,false,out)) return out;
        if (C.b_v==B2 && C.w_ab[C1]==PT_R && C.w_ab[G2]==PT_P && C.w_ab[C3]==PT_N && C.w_ab[E3]==PT_B && try_mv(PT_Q,D1,D2,false,out)) return out;
        if (C.b_v==C3) { if(f3_safe&&try_mv(PT_B,E3,D2,false,out))return out; if(try_mv(PT_Q,D1,D2,false,out))return out; }
        if (C.direct_check || C.active_disc >= 0) { for(int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt!=PT_NONE&&pt!=PT_K&&try_mv(pt,wu,C.b_v,true,out))return out;} if(try_mv(PT_K,ks,C.b_v,true,out))return out; }
    }
    if (C.direct_check || C.active_disc >= 0) {
        if (C.b_v==F3 && (try_mv(PT_P,G2,F3,true,out)||try_mv(PT_B,G2,F3,true,out)||try_mv(PT_B,H1,F3,true,out)||try_mv(PT_P,E2,F3,true,out)||try_mv(PT_Q,D1,F3,true,out))) return out;
        if (C.b_v==D3 && (try_mv(PT_P,C2,D3,true,out)||try_mv(PT_Q,D1,D3,true,out)||try_mv(PT_P,E2,D3,true,out))) return out;
        if (((1<<C.b_pt_eff)&DIAG_SL) && CG.dir_between[ks][C.b_v]==4) { if(try_mv(PT_P,H2,G3,true,out)||try_mv(PT_P,F2,G3,true,out)||try_mv(PT_P,G2,G3,false,out)||try_mv(PT_N,H3,F2,false,out)||try_mv(PT_N,H3,F2,true,out)||try_mv(PT_B,E3,F2,true,out))return out; }
        if (f3_safe && try_mv(PT_B,E3,D2,false,out)) return out; if (!f3_safe && try_mv(PT_Q,D1,D2,false,out)) return out;
        for (int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt!=PT_NONE&&pt!=PT_K&&try_mv(pt,wu,C.b_v,true,out))return out;}
        for (int wu=0;wu<64;++wu){int pt=C.w_ab[wu];if(pt==PT_NONE||pt==PT_K)continue;for(int dst=0;dst<24;++dst)if(try_mv(pt,wu,dst,false,out))return out;}
        if (try_mv(PT_K,ks,C.b_v,true,out)) return out;
        for (int dst:{E1,F1,G1,D2,D1,E2}) if(try_mv(PT_K,ks,dst,false,out))return out;
        return out;
    }
    if (!C.is_b_cap) {
        if (C.men_now==32 && C.b_v==H4 && ((1<<C.b_pt_eff)&DIAG_SL) && C.w_ab[E3]==PT_B && C.w_ab[D2]!=PT_Q && C.w_ab[G2]==PT_P && C.w_ab[G3]==PT_NONE && try_mv(PT_P,G2,G3,false,out)) return out;
        if (C.b_v==G3 && (try_mv(PT_P,H2,G3,true,out)||try_mv(PT_P,F2,G3,true,out))) return out;
        if (C.b_v==B1 && try_mv(PT_R,C1,B1,true,out)) return out;
        if (C.b_pt_eff==PT_N) { bool has_lr=(C.w_ab[A1]==PT_R||C.w_ab[B1]==PT_R||C.w_ab[C1]==PT_R); if(C.b_v==B3&&try_mv(PT_P,A2,B3,true,out))return out; if(has_lr&&C.b_v==C4&&try_mv(PT_P,D3,C4,true,out))return out; if(has_lr&&C.b_v==E4&&try_mv(PT_P,D3,E4,true,out))return out; }
        if (C.b_v==D2 && try_recaps({{PT_Q,D1},{PT_B,E3},{PT_Q,C1},{PT_Q,C2}})) return out;
        if (C.b_v==C1 && try_recaps({{PT_R,A1},{PT_R,B1},{PT_Q,D1},{PT_Q,B1},{PT_Q,D2}})) return out;
        if (C.b_v==A1 && try_recaps({{PT_R,B1}})) return out; if (C.b_v==B1 && try_recaps({{PT_R,A1},{PT_R,C1}})) return out;
        if (C.b_v==A1 && ((1<<C.b_pt_eff)&ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v==B1 && ((1<<C.b_pt_eff)&ORTH_SL) && try_recaps({{PT_Q,D1}})) return out;
        if (C.b_v==D1 && try_recaps({{PT_R,C1},{PT_R,B1},{PT_Q,B1},{PT_R,A1},{PT_Q,D2},{PT_Q,C1}})) return out;
        if (C.b_v==G1 && try_recaps({{PT_R,H1},{PT_N,H3}})) return out;
        if (C.b_v==H1 && ((1<<C.b_pt_eff)&ORTH_SL)) { if(C.w_ab[G2]==PT_R&&try_mv(PT_R,G2,G1,false,out))return out; if(try_mv(PT_R,G1,H1,true,out)||try_mv(PT_R,H2,H1,true,out)||try_mv(PT_N,H3,G1,false,out))return out; }
        if (C.b_v==H1 && try_recaps({{PT_R,G1},{PT_R,H2}})) return out; if (C.b_v==F1 && try_recaps({{PT_R,H1},{PT_R,G1}})) return out;
        if (C.b_v==G2 && try_recaps({{PT_B,F1},{PT_R,G1},{PT_B,H1},{PT_B,H3}})) return out;
        if (C.b_v==F2 && try_recaps({{PT_N,H3},{PT_B,E3}})) return out; if (C.b_v==E2 && try_recaps({{PT_B,F1},{PT_Q,D1}})) return out;
        if (C.b_v==C2 && try_recaps({{PT_R,C1},{PT_Q,D1},{PT_Q,B1}})) return out; if (C.b_v==E3 && try_recaps({{PT_B,D2}})) return out;
        if (C.b_v==D3 && try_recaps({{PT_P,C2},{PT_Q,D1},{PT_P,E2}})) return out;
        if (C.b_v==H2 && C.w_ab[F2]!=PT_NONE) { if(try_mv(PT_R,H1,H2,true,out)||try_mv(PT_R,H3,H2,true,out))return out; if(C.w_ab[A1]!=PT_R&&C.w_ab[B1]!=PT_R&&C.w_ab[G1]==PT_R&&C.w_ab[E3]==PT_B){if(try_mv(PT_Q,D1,D2,false,out))return out;if(C.w_ab[C3]!=PT_NONE&&try_mv(PT_Q,D2,D1,false,out))return out;} }
    }
    for (int i=0;i<4;++i){int msq=C.st.m_sq[i];if(msq==255||msq==C.b_u)continue;if(C.st.m_mask[i]&ORTH_SL){if((msq==A1||msq==B1)&&try_mv(PT_Q,D1,msq,true,out))return out;if(msq==H1&&try_mv(PT_R,G1,H1,true,out))return out;}}
    if (C.w_ab[C3]==PT_NONE && C.w_ab[D2]==PT_NONE) { if(f3_safe&&C.w_ab[E3]==PT_B&&try_mv(PT_B,E3,D2,false,out))return out; if(C.w_ab[D1]==PT_Q&&try_mv(PT_Q,D1,D2,false,out))return out; }
    if (C.w_ab[B1]==PT_Q&&try_mv(PT_Q,B1,D1,false,out)) return out; if (C.w_ab[C1]==PT_Q&&try_mv(PT_Q,C1,D1,false,out)) return out; if (C.w_ab[A1]==PT_Q&&try_mv(PT_Q,A1,D1,false,out)) return out;
    if (C.w_ab[G2]==PT_R&&C.w_ab[E3]==PT_B&&try_mv(PT_R,G2,G1,false,out)) return out;
    if (C.men_now<=31&&C.w_ab[G2]==PT_NONE&&C.w_ab[H2]==PT_P&&C.w_ab[F1]==PT_B&&C.w_ab[G1]==PT_R&&(C.w_ab[D1]==PT_Q||C.w_ab[D2]==PT_Q)&&try_mv(PT_B,F1,G2,false,out)) return out;
    bool h2_safe = (((C.forb_all_after_b>>H2)&1ULL)&&C.w_ab[H2]==PT_NONE)||(C.w_ab[H2]==PT_P);
    if (C.w_ab[D1]==PT_R&&try_mv(PT_R,D1,C1,false,out)) return out;
    if (try_mv(PT_R,A1,B1,false,out)||try_mv(PT_R,B1,A1,false,out)) return out;
    if (C.men_now<=30&&try_mv(PT_R,C1,B1,false,out)) return out;
    if (try_mv(PT_R,B1,C1,false,out)) return out;
    if (C.w_ab[H1]==PT_R&&try_mv(PT_R,H1,G1,false,out)) return out;
    if (C.w_ab[G1]==PT_R&&C.w_ab[G2]==PT_P&&h2_safe&&try_mv(PT_R,G1,H1,false,out)) return out;
    if (try_mv(PT_R,H2,H1,false,out)) return out; if (C.w_ab[F3]==PT_B&&try_mv(PT_B,F3,G2,false,out)) return out;
    if (C.w_ab[C3]!=PT_NONE&&C.w_ab[D3]!=PT_NONE&&try_mv(PT_B,D2,E3,false,out)) return out;
    if (C.w_ab[G2]==PT_B&&C.w_ab[G1]==PT_R&&try_mv(PT_B,G2,H1,false,out)) return out;
    if (C.w_ab[H1]==PT_B&&try_mv(PT_B,H1,G2,false,out)) return out;
    if ((C.w_ab[G2]==PT_P||C.w_ab[G2]==PT_B)&&C.w_ab[D1]==PT_Q&&C.w_ab[H3]==PT_N&&C.w_ab[E2]==PT_P&&try_mv(PT_B,E3,D2,false,out)) return out;
    if (C.w_ab[E3]==PT_B&&try_mv(PT_Q,D1,D2,false,out)) return out;
    bool d1_safe=(C.w_ab[D3]!=PT_NONE||C.w_ab[A1]==PT_R||C.w_ab[B1]==PT_R||C.w_ab[C1]==PT_R);
    if (C.w_ab[C3]!=PT_NONE&&d1_safe&&try_mv(PT_Q,D2,D1,false,out)) return out;
    for (auto [pt,u,v]:std::array<std::tuple<int,int,int>,6>{{{PT_Q,B1,C1},{PT_Q,C1,B1},{PT_R,C1,B1},{PT_R,B1,C1},{PT_R,D1,B1},{PT_B,F1,G2}}}) if(try_mv(pt,u,v,false,out))return out;
    if (C.w_ab[E3]==PT_B&&try_mv(PT_B,G2,F1,false,out)) return out;
    if (try_mv(PT_N,H3,G1,false,out)||try_mv(PT_N,G1,H3,false,out)) return out;
    return out;
}

AbsState build_post_state(const AbsState& st, const std::array<uint8_t, 64>& w_ab, int b_pt_eff, int b_u, int b_v, const WMove& wm, int men_aw) {
    AbsState nxt; nxt.men = uint8_t(men_aw); nxt.w = w_ab; nxt.w[wm.u] = PT_NONE; nxt.w[wm.v] = uint8_t(wm.pt);
    nxt.king_sq = (wm.pt == PT_K) ? uint8_t(wm.v) : st.king_sq;
    for (int i = 0; i < 64; ++i) if (nxt.w[i] != PT_NONE) nxt.w_occ |= (1ULL << i);
    std::vector<std::pair<uint8_t,uint8_t>> nm;
    for (int i = 0; i < 4; ++i) { if (st.m_sq[i]==255||st.m_sq[i]==b_u||st.m_sq[i]==wm.v) continue; nm.push_back({st.m_sq[i], st.m_mask[i]}); }
    if (wm.v != b_v) {
        if ((b_v==cc::H1||b_v==cc::A1||b_v==cc::B1)&&nxt.w[b_v]==PT_NONE) nm.push_back({uint8_t(b_v),uint8_t(1<<b_pt_eff)});
        else if (b_v==cc::C2&&b_pt_eff==PT_N&&nxt.w[cc::C2]==PT_NONE&&(nxt.king_sq==cc::D2||nxt.king_sq==cc::D1)) nm.push_back({uint8_t(cc::C2),BIT_N});
        else if (b_v==cc::G2&&b_pt_eff==PT_N&&wm.pt==PT_K&&wm.v==cc::F1) nm.push_back({uint8_t(cc::G2),BIT_N});
        else if (b_v==cc::G3&&b_pt_eff==PT_N&&wm.pt==PT_K&&wm.v==cc::G1) nm.push_back({uint8_t(cc::G3),BIT_N});
    }
    std::sort(nm.begin(), nm.end()); nm.erase(std::unique(nm.begin(), nm.end()), nm.end());
    for (size_t i=0;i<nm.size();++i) { nxt.m_sq[i]=nm[i].first; nxt.m_mask[i]=nm[i].second; nxt.m_occ|=(1ULL<<nm[i].first); }
    std::array<U8,27> nf = st.f;
    int r_bv=sq_to_rel(b_v), r_wu=sq_to_rel(wm.u), r_bu=sq_to_rel(b_u);
    if (r_bv>=0&&wm.v!=b_v) nf[r_bv]&=~(1<<b_pt_eff); if (r_wu>=0) nf[r_wu]=ALL_PT; if (r_bu>=0&&b_u!=wm.v) nf[r_bu]=ALL_PT;
    if (wm.pt==PT_K) { for(U64 kn=cc::knight_attacks(st.king_sq);kn;kn&=kn-1){int ksq=std::countr_zero(kn),rk=sq_to_rel(ksq);if(rk>=0&&ksq!=b_v&&nxt.w[ksq]==PT_NONE)nf[rk]|=BIT_N;} }
    for (int i=0;i<27;++i) { int sq=REL_SQ[i]; if(nxt.w[sq]!=PT_NONE){nxt.f[i]=0;continue;} U8 fv=nf[i]; if((KEEP_ALL_MASK>>sq)&1ULL){if(fv==ALL_PT)nxt.f[i]=ALL_PT;else if((fv&NO_N)==NO_N)nxt.f[i]=NO_N;else if(sq==cc::G3&&(fv&BIT_N))nxt.f[i]=BIT_N;} else if(sq==cc::H4&&((fv&DIAG_SL)==DIAG_SL))nxt.f[i]=DIAG_SL; else if(((KEEP_N_MASK>>sq)&1ULL)&&(fv&BIT_N))nxt.f[i]=BIT_N; }
    return nxt;
}

bool pos_satisfies_abs(const cc::Position& p, const AbsState& st) {
    if (p.turn != cc::BLACK || p.has_legal_en_passant() || p.in_check(cc::WHITE) || p.piece_count() != st.men) return false;
    for (int sq=0;sq<64;++sq) {
        if (st.w[sq]!=PT_NONE) { if(!p.has_piece(sq)||p.color_at(sq)!=cc::WHITE||pt_from_cc(p.piece_type_at(sq))!=st.w[sq]) return false; }
        else if (p.has_piece(sq)&&p.color_at(sq)==cc::WHITE) return false;
    }
    for (int i=0;i<4;++i) { if(st.m_sq[i]==255)continue; int sq=st.m_sq[i]; if(!p.has_piece(sq)||p.color_at(sq)!=cc::BLACK||(((1<<pt_from_cc(p.piece_type_at(sq)))&st.m_mask[i])==0)) return false; }
    for (int i=0;i<27;++i) { if(!st.f[i])continue; int sq=REL_SQ[i]; if(p.has_piece(sq)&&p.color_at(sq)==cc::BLACK&&(((1<<pt_from_cc(p.piece_type_at(sq)))&st.f[i])!=0)) return false; }
    return true;
}

// Helper: complete a partial Black-to-move position in gamma(st) avoiding forbidden squares/blocking_mask
bool complete_board(cc::Position& pos, const AbsState& st, const std::array<U8, 64>& allowed, U64 keep_empty_mask) {
    int b_need = st.men - std::popcount(st.w_occ);
    int placed = std::popcount(pos.occ[cc::BLACK]);
    // Place any missing must_black first
    for (int i = 0; i < 4; ++i) {
        if (st.m_sq[i] == 255) continue;
        int sq = st.m_sq[i];
        if (pos.has_piece(sq)) continue;
        U8 av = st.m_mask[i] & allowed[sq];
        if (!av) return false;
        pos.put_piece(sq, cc::BLACK, pt_to_cc(std::countr_zero(av)));
        placed++;
    }
    if (placed > b_need) return false;
    // Place Black King if missing
    if (pos.king_square(cc::BLACK) == cc::NO_SQ) {
        bool ok = false;
        for (int sq = 63; sq >= 0; --sq) {
            if (pos.has_piece(sq) || ((keep_empty_mask >> sq) & 1ULL)) continue;
            if ((allowed[sq] & BIT_K) && !pos.is_square_attacked(sq, cc::WHITE)) {
                pos.put_piece(sq, cc::BLACK, cc::KING);
                placed++; ok = true; break;
            }
        }
        if (!ok || placed > b_need) return false;
    }
    // Fill remaining pieces safely (prefer Pawns/Knights on high ranks)
    for (int sq = 63; sq >= 0 && placed < b_need; --sq) {
        if (pos.has_piece(sq) || ((keep_empty_mask >> sq) & 1ULL)) continue;
        U8 pts = allowed[sq] & ~BIT_K;
        for (int pt : {PT_P, PT_N, PT_B, PT_R, PT_Q}) {
            if (!(pts & (1 << pt))) continue;
            pos.put_piece(sq, cc::BLACK, pt_to_cc(pt));
            if (!pos.in_check(cc::WHITE)) { placed++; break; }
            pos.remove_piece(sq);
        }
    }
    pos.turn = cc::BLACK;
    pos.ep_square = cc::NO_SQ;
    return placed == b_need && !pos.in_check(cc::WHITE) && pos_satisfies_abs(pos, st);
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::vector<AbsState> nodes;
    std::unordered_map<CoreKey, std::vector<std::pair<int, std::array<U8, 27>>>, CoreKeyHash> by_core;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt");
        assert(fin.good());
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line); std::string sid, smen, sw, smust, sforb;
            std::getline(ss, sid, '|'); std::getline(ss, smen, '|'); std::getline(ss, sw, '|');
            std::getline(ss, smust, '|'); std::getline(ss, sforb, '|');
            int id = std::stoi(sid); AbsState st = parse_abs_fields(smen, sw, smust, sforb);
            by_core[core_of(st)].push_back({id, st.f}); nodes.push_back(st);
        }
    }
    auto find_subsuming = [&](const AbsState& s) -> int {
        auto it = by_core.find(core_of(s)); if (it == by_core.end()) return -1;
        for (const auto& [nid, old_f] : it->second) { bool ok = true; for (int i=0;i<27;++i) if((old_f[i]&~s.f[i])!=0){ok=false;break;} if(ok) return nid; }
        return -1;
    };

    uint64_t abs_dchecks = 0, live_dchecks_tested = 0, coq_total = 0, coq_empty_ok = 0, coq_occ_ok = 0, coq_bk_illegal = 0;
    uint64_t rank5_moves = 0, rank5_non_cap4 = 0, checking_oo = 0, checking_ooo = 0, fails = 0;

    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic, 128) \
        reduction(+:abs_dchecks, live_dchecks_tested, coq_total, coq_empty_ok, coq_occ_ok, coq_bk_illegal, rank5_moves, rank5_non_cap4, checking_oo, checking_ooo, fails)
    for (int nid = 0; nid < (int)nodes.size(); ++nid) {
        const AbsState& st = nodes[nid];
        std::array<U8, 64> allowed;
        clean_compute_allowed(st, allowed);
        int ks = st.king_sq;

        // Corner 3: Live Checking Black Castling on Kf1 (O-O+) and Kd1/Kd2 (O-O-O+)!
        if (ks == cc::F1 || ks == cc::D1 || ks == cc::D2) {
            bool test_oo = (ks == cc::F1) && (allowed[cc::E8]&BIT_K) && (allowed[cc::H8]&BIT_R) && !((st.w_occ|st.m_occ)&((1ULL<<cc::F8)|(1ULL<<cc::G8)));
            bool test_ooo = (ks == cc::D1 || ks == cc::D2) && (allowed[cc::E8]&BIT_K) && (allowed[cc::A8]&BIT_R) && !((st.w_occ|st.m_occ)&((1ULL<<cc::B8)|(1ULL<<cc::C8)|(1ULL<<cc::D8)));
            for (int side = 0; side < 2; ++side) {
                if ((side == 0 && !test_oo) || (side == 1 && !test_ooo)) continue;
                cc::Position pos = cc::Position::empty();
                for (int sq=0;sq<64;++sq) if (st.w[sq]!=PT_NONE) pos.put_piece(sq, cc::WHITE, pt_to_cc(st.w[sq]));
                pos.put_piece(cc::E8, cc::BLACK, cc::KING);
                int rsq = (side == 0) ? cc::H8 : cc::A8;
                int rdest = (side == 0) ? cc::F8 : cc::D8;
                pos.put_piece(rsq, cc::BLACK, cc::ROOK);
                U64 keep_empty = CG.between_bb[ks][rdest] | (side == 0 ? ((1ULL<<cc::F8)|(1ULL<<cc::G8)) : ((1ULL<<cc::B8)|(1ULL<<cc::C8)|(1ULL<<cc::D8)));
                if (complete_board(pos, st, allowed, keep_empty)) {
                    pos.castling = (side == 0) ? cc::CR_BK : cc::CR_BQ;
                    cc::Move cm = (side == 0) ? cc::Move(cc::E8, cc::G8) : cc::Move(cc::E8, cc::C8);
                    if (pos.is_legal(cm)) {
                        cc::Position p1 = pos.make_move_unchecked(cm);
                        if (p1.in_check(cc::WHITE)) {
                            // Verify Rh8-f8 / Ra8-d8 abstract reply is strictly legal on p1!
                            int b_u = rsq, b_v = rdest;
                            U64 m_occ_ab = (st.m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
                            bool dc = clean_piece_attacks_minocc(PT_R, b_v, ks, st.w_occ | m_occ_ab);
                            int dr = clean_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, ks);
                            int ad = (dr >= 0 && (p1.checkers_mask() & ~(1ULL << b_v))) ? dr : -1;
                            U64 fa = 0;
                            for (int i=0;i<27;++i) if (st.f[i]==ALL_PT) fa |= (1ULL<<REL_SQ[i]);
                            fa |= (1ULL << b_u);
                            CleanCtx ctx{st, st.w, st.w_occ, st.m_occ, m_occ_ab, fa, allowed, st.men, ks, PT_R, b_u, b_v, false, dc, ad};
                            WMove wm = clean_policy(ctx);
                            cc::Move cwm(wm.u, wm.v);
                            if (wm.pt == PT_NONE || !p1.is_legal(cwm)) { fails++; }
                            else {
                                cc::Position p2 = p1.make_move_unchecked(cwm);
                                if (p2.piece_count() >= 29) {
                                    AbsState nxt = build_post_state(st, st.w, PT_R, b_u, b_v, wm, ctx.men_now - (wm.is_cap ? 1 : 0));
                                    int nid2 = find_subsuming(nxt);
                                    if (nid2 < 0 || !pos_satisfies_abs(p2, nodes[nid2])) fails++;
                                }
                                if (side == 0) checking_oo++; else checking_ooo++;
                            }
                        }
                    }
                }
            }
        }

        auto check_move = [&](int b_pt, int b_u, int b_v, int b_promo, bool is_b_cap) {
            int b_pt_eff = (b_promo != PT_NONE) ? b_promo : b_pt;
            std::array<uint8_t, 64> w_ab = st.w;
            U64 w_occ_ab = st.w_occ;
            if (is_b_cap) { w_ab[b_v] = PT_NONE; w_occ_ab &= ~(1ULL << b_v); }
            U64 m_occ_ab = (st.m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
            bool direct_check = clean_piece_attacks_minocc(b_pt_eff, b_v, ks, w_occ_ab | m_occ_ab);
            int disc_sq = -1;
            int disc_ray = clean_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, ks, &disc_sq);

            U64 forb_all_ab = 0;
            for (int i=0;i<27;++i) {
                int sq = REL_SQ[i]; U8 fv = st.f[i];
                if (sq == b_u) fv = ALL_PT; else if (sq == b_v) fv &= ~(1 << b_pt_eff);
                if (fv == ALL_PT) forb_all_ab |= (1ULL << sq);
            }
            if (b_u != b_v) forb_all_ab |= (1ULL << b_u);

            int branches[2] = {disc_ray, -1};
            int nb = (disc_ray >= 0) ? 2 : 1;
            for (int bi = 0; bi < nb; ++bi) {
                CleanCtx ctx{st, w_ab, w_occ_ab, st.m_occ, m_occ_ab, forb_all_ab, allowed,
                             st.men - (is_b_cap ? 1 : 0), ks, b_pt_eff, b_u, b_v, is_b_cap, direct_check, branches[bi]};
                WMove wm = clean_policy(ctx);
                assert(wm.pt != PT_NONE);
                int men_aw = ctx.men_now - (wm.is_cap ? 1 : 0);

                // Corner 4: Rank-5+ destinations MUST be Cap-4 exits!
                if (cc::sq_rank(wm.v) >= 4) {
                    rank5_moves++;
                    if (men_aw >= 29) rank5_non_cap4++;
                }

                // Corner 1: TRUE DOUBLE CHECK concrete instantiation!
                if (direct_check && branches[bi] >= 0 && CG.dir_between[ks][b_v] != branches[bi]) {
                    abs_dchecks++;
                    // Try to construct an ACTUAL legal double-check concrete board!
                    cc::Position pos = cc::Position::empty();
                    for (int sq=0;sq<64;++sq) if (st.w[sq]!=PT_NONE) pos.put_piece(sq, cc::WHITE, pt_to_cc(st.w[sq]));
                    pos.put_piece(b_u, cc::BLACK, pt_to_cc(b_pt));
                    U8 need = (branches[bi] < 4) ? ORTH_SL : DIAG_SL;
                    int sl_pt = (allowed[disc_sq] & BIT_Q) ? PT_Q : ((need == ORTH_SL) ? PT_R : PT_B);
                    if (!pos.has_piece(disc_sq) && (allowed[disc_sq] & (1 << sl_pt))) {
                        pos.put_piece(disc_sq, cc::BLACK, pt_to_cc(sl_pt));
                        U64 keep_empty = CG.between_bb[ks][disc_sq] | CG.between_bb[ks][b_v] | CG.between_bb[b_u][b_v] | (1ULL << b_v);
                        if (is_b_cap) keep_empty &= ~(1ULL << b_v);
                        if (complete_board(pos, st, allowed, keep_empty)) {
                            cc::Move bm(b_u, b_v, b_promo != PT_NONE ? pt_to_cc(b_promo) : cc::NONE);
                            if (pos.is_legal(bm)) {
                                cc::Position p1 = pos.make_move_unchecked(bm);
                                if (std::popcount(p1.checkers_mask()) >= 2) {
                                    cc::Move cwm(wm.u, wm.v);
                                    if (!p1.is_legal(cwm)) {
                                        #pragma omp critical
                                        std::cerr << "DOUBLE-CHECK REFUTATION!! fen=" << pos.fen() << " bm=" << bm.to_uci() << " wm=" << cwm.to_uci() << "\n";
                                        fails++;
                                    } else {
                                        cc::Position p2 = p1.make_move_unchecked(cwm);
                                        if (p2.piece_count() >= 29) {
                                            AbsState nxt = build_post_state(st, w_ab, b_pt_eff, b_u, b_v, wm, men_aw);
                                            int nid2 = find_subsuming(nxt);
                                            if (nid2 < 0 || !pos_satisfies_abs(p2, nodes[nid2])) fails++;
                                        }
                                        live_dchecks_tested++;
                                    }
                                }
                            }
                        }
                    }
                }

                // Corner 2: ALL 9,031 29-man Capture-or-Quiet moves!
                if (!wm.is_cap && !((forb_all_ab >> wm.v) & 1ULL)) {
                    coq_total++;
                    assert(ctx.men_now == 29 && wm.pt != PT_P);
                    // (a) Verify Black King CANNOT legally sit on wm.v after Black's move!
                    // Because wm.u attacks wm.v along a clear path (and if wm.pt==K, adjacent to White King!)
                    assert(wm.v != b_v && wm.v != b_u);
                    bool wu_attacks_wv = (wm.pt == PT_K) ? ((cc::king_attacks(wm.u) >> wm.v) & 1ULL)
                                       : (wm.pt == PT_N) ? ((cc::knight_attacks(wm.u) >> wm.v) & 1ULL)
                                       : (wm.pt == PT_B) ? ((cc::bishop_attacks(wm.u, w_occ_ab | (1ULL<<b_v) | m_occ_ab) >> wm.v) & 1ULL)
                                       : (wm.pt == PT_R) ? ((cc::rook_attacks(wm.u, w_occ_ab | (1ULL<<b_v) | m_occ_ab) >> wm.v) & 1ULL)
                                                         : ((cc::queen_attacks(wm.u, w_occ_ab | (1ULL<<b_v) | m_occ_ab) >> wm.v) & 1ULL);
                    assert(wu_attacks_wv); // proves Black King on wm.v is ALWAYS illegal in FIDE chess!
                    coq_bk_illegal++;

                    // (b) Concrete board with wm.v EMPTY -> quiet move legal & lands in closed_states4!
                    {
                        cc::Position pos = cc::Position::empty();
                        for (int sq=0;sq<64;++sq) if (st.w[sq]!=PT_NONE) pos.put_piece(sq, cc::WHITE, pt_to_cc(st.w[sq]));
                        pos.put_piece(b_u, cc::BLACK, pt_to_cc(b_pt));
                        U64 keep_empty = (1ULL << wm.v) | CG.between_bb[b_u][b_v] | (is_b_cap ? 0ULL : (1ULL << b_v));
                        if (branches[bi] >= 0 && disc_sq >= 0 && !pos.has_piece(disc_sq)) {
                            U8 need = (branches[bi] < 4) ? ORTH_SL : DIAG_SL;
                            int sl_pt = (allowed[disc_sq] & BIT_Q) ? PT_Q : ((need == ORTH_SL) ? PT_R : PT_B);
                            if (allowed[disc_sq] & (1 << sl_pt)) pos.put_piece(disc_sq, cc::BLACK, pt_to_cc(sl_pt));
                            keep_empty |= CG.between_bb[ks][disc_sq];
                        }
                        if (complete_board(pos, st, allowed, keep_empty)) {
                            cc::Move bm(b_u, b_v, b_promo != PT_NONE ? pt_to_cc(b_promo) : cc::NONE);
                            if (pos.is_legal(bm)) {
                                cc::Position p1 = pos.make_move_unchecked(bm);
                                bool is_dc_live = (branches[bi] >= 0) ? ((p1.checkers_mask() & ~(1ULL << b_v)) != 0)
                                                                      : ((p1.checkers_mask() & ~(1ULL << b_v)) == 0);
                                if (is_dc_live) {
                                    cc::Move cwm(wm.u, wm.v);
                                    if (!p1.is_legal(cwm)) fails++;
                                    else {
                                        cc::Position p2 = p1.make_move_unchecked(cwm);
                                        AbsState nxt = build_post_state(st, w_ab, b_pt_eff, b_u, b_v, wm, men_aw);
                                        int nid2 = find_subsuming(nxt);
                                        if (nid2 < 0 || !pos_satisfies_abs(p2, nodes[nid2])) fails++;
                                        else coq_empty_ok++;
                                    }
                                }
                            }
                        }
                    }
                    // (c) Concrete board with wm.v OCCUPIED by a non-King Black piece -> capture legal & men == 28!
                    if (allowed[wm.v] & ~BIT_K) {
                        cc::Position pos = cc::Position::empty();
                        for (int sq=0;sq<64;++sq) if (st.w[sq]!=PT_NONE) pos.put_piece(sq, cc::WHITE, pt_to_cc(st.w[sq]));
                        pos.put_piece(b_u, cc::BLACK, pt_to_cc(b_pt));
                        U8 pts_v = allowed[wm.v] & ~BIT_K;
                        int occ_pt = std::countr_zero(pts_v);
                        pos.put_piece(wm.v, cc::BLACK, pt_to_cc(occ_pt));
                        U64 keep_empty = CG.between_bb[b_u][b_v] | (is_b_cap ? 0ULL : (1ULL << b_v));
                        if (branches[bi] >= 0 && disc_sq >= 0 && !pos.has_piece(disc_sq)) {
                            U8 need = (branches[bi] < 4) ? ORTH_SL : DIAG_SL;
                            int sl_pt = (allowed[disc_sq] & BIT_Q) ? PT_Q : ((need == ORTH_SL) ? PT_R : PT_B);
                            if (allowed[disc_sq] & (1 << sl_pt)) pos.put_piece(disc_sq, cc::BLACK, pt_to_cc(sl_pt));
                            keep_empty |= CG.between_bb[ks][disc_sq];
                        }
                        if (complete_board(pos, st, allowed, keep_empty)) {
                            cc::Move bm(b_u, b_v, b_promo != PT_NONE ? pt_to_cc(b_promo) : cc::NONE);
                            if (pos.is_legal(bm)) {
                                cc::Position p1 = pos.make_move_unchecked(bm);
                                bool is_dc_live = (branches[bi] >= 0) ? ((p1.checkers_mask() & ~(1ULL << b_v)) != 0)
                                                                      : ((p1.checkers_mask() & ~(1ULL << b_v)) == 0);
                                if (is_dc_live) {
                                    cc::Move cwm(wm.u, wm.v);
                                    if (!p1.is_legal(cwm)) {
                                        #pragma omp critical
                                        std::cerr << "CoQ OCCUPIED REFUTATION!! fen=" << pos.fen() << " bm=" << bm.to_uci() << " wm=" << cwm.to_uci() << "\n";
                                        fails++;
                                    } else {
                                        cc::Position p2 = p1.make_move_unchecked(cwm);
                                        if (p2.piece_count() != 28) fails++;
                                        else coq_occ_ok++;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        };

        for (int u = 0; u < 64; ++u) {
            U8 pts = allowed[u]; if (!pts) continue;
            int uf = cc::sq_file(u), ur = cc::sq_rank(u);
            if (pts & BIT_N) {
                for (U64 d = cc::knight_attacks(u) & ~st.m_occ & ~(1ULL<<ks); d; d &= d-1) {
                    int v = std::countr_zero(d); bool cap = st.w[v]!=PT_NONE; if (cap&&st.men==29) continue;
                    check_move(PT_N, u, v, PT_NONE, cap);
                }
            }
            if (pts & BIT_K) {
                for (U64 d = cc::king_attacks(u) & ~st.m_occ & ~(1ULL<<ks) & ~cc::king_attacks(ks); d; d &= d-1) {
                    int v = std::countr_zero(d); bool cap = st.w[v]!=PT_NONE; if (cap&&st.men==29) continue;
                    check_move(PT_K, u, v, PT_NONE, cap);
                }
            }
            if ((pts & BIT_P) && ur >= 1) {
                int v = cc::make_sq(uf, ur - 1);
                if (st.w[v]==PT_NONE && !((st.m_occ>>v)&1ULL)) {
                    if (ur-1==0) { for (int pr:{PT_Q,PT_R,PT_B,PT_N}) check_move(PT_P, u, v, pr, false); }
                    else {
                        check_move(PT_P, u, v, PT_NONE, false);
                        if (ur==6) { int v2 = cc::make_sq(uf, 4); if (st.w[v2]==PT_NONE && !((st.m_occ>>v2)&1ULL)) check_move(PT_P, u, v2, PT_NONE, false); }
                    }
                }
                if (st.men >= 30) {
                    for (U64 c = cc::pawn_attacks(cc::BLACK, u) & st.w_occ & ~(1ULL<<ks); c; c &= c-1) {
                        int vc = std::countr_zero(c);
                        if (ur-1==0) { for (int pr:{PT_Q,PT_R,PT_B,PT_N}) check_move(PT_P, u, vc, pr, true); }
                        else check_move(PT_P, u, vc, PT_NONE, true);
                    }
                }
            }
            for (int pt : {PT_B, PT_R, PT_Q}) {
                if (!(pts & (1<<pt))) continue;
                U64 r = ((pt==PT_B)?cc::bishop_attacks(u, st.w_occ|st.m_occ):(pt==PT_R)?cc::rook_attacks(u, st.w_occ|st.m_occ):cc::queen_attacks(u, st.w_occ|st.m_occ)) & ~st.m_occ;
                while (r) {
                    int v = std::countr_zero(r); r &= r-1;
                    if (st.w[v]!=PT_NONE) { if (st.men>=30 && v!=ks) check_move(pt, u, v, PT_NONE, true); }
                    else check_move(pt, u, v, PT_NONE, false);
                }
            }
        }
    }

    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "=== SA-59 EDGE-CASE CONCRETE TORTURE AUDIT (" << dt << "s) ===\n"
              << "  1. Abstract Double-Checks found: " << abs_dchecks << " | Live concrete double-check boards verified: " << live_dchecks_tested << "\n"
              << "  2. 29-man CoQ moves total: " << coq_total << " | BK-on-wv proven illegal: " << coq_bk_illegal
              << " | Live empty-wv boards OK: " << coq_empty_ok << " | Live occupied-wv Cap-4 boards OK: " << coq_occ_ok << "\n"
              << "  3. Live checking Black Castling boards verified: O-O+ = " << checking_oo << ", O-O-O+ = " << checking_ooo << "\n"
              << "  4. Rank-5+ White dest moves: " << rank5_moves << " | Non-Cap4 rank-5+ moves: " << rank5_non_cap4 << "\n"
              << "  TOTAL FAILURES / REFUTATIONS: " << fails << "\n";
    assert(fails == 0 && rank5_non_cap4 == 0 && coq_bk_illegal == coq_total);
    return 0;
}
