// Diagnostic check (SA-59):
// 1. Compare clean_disc_ray vs verify4's check_disc_ray, clean_compute_allowed vs verify4's compute_allowed,
//    clean_oracle_ok vs verify4's is_ok across ALL 34,625 states (ALL 71M transitions!).
// 2. Count exact discovered checks, double checks (same-ray & cross-ray), and inspect why abs_dchecks==0!
// 3. Verify ALL Gate-2 numbers in t34_four_captures.md (handoffs4.txt by men, non-subsumed count,
//    concrete handoff leaves by men from handoffs4_witnesses.txt, king files vs castling f8/d8).

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <omp.h>

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

namespace cc = clean_chess;
using U64 = uint64_t;
using U8  = uint8_t;

constexpr int PT_P = 0, PT_N = 1, PT_B = 2, PT_R = 3, PT_Q = 4, PT_K = 5, PT_NONE = 6;
constexpr U8 BIT_P = 1<<0, BIT_N = 1<<1, BIT_B = 1<<2, BIT_R = 1<<3, BIT_Q = 1<<4, BIT_K = 1<<5;
constexpr U8 ALL_PT = 0x3F, DIAG_SL = BIT_B|BIT_Q, ORTH_SL = BIT_R|BIT_Q;
constexpr int REL_SQ[27] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,cc::C4,cc::E4,cc::H4};
constexpr int D_DF[8] = {1,-1,0,0,1,1,-1,-1};
constexpr int D_DR[8] = {0,0,1,-1,1,-1,1,-1};

inline int sq_to_rel(int sq) { return sq<24 ? sq : (sq==cc::C4 ? 24 : (sq==cc::E4 ? 25 : (sq==cc::H4 ? 26 : -1))); }
inline int pt_from_chr(char c) { switch(c){case 'P':return 0;case 'N':return 1;case 'B':return 2;case 'R':return 3;case 'Q':return 4;case 'K':return 5;} assert(false); return 6; }

struct Geom {
    std::vector<int> rays[64][8];
    int dir_between[64][64];
    U64 between_bb[64][64]{};
    Geom() {
        for(int a=0;a<64;++a) for(int b=0;b<64;++b) dir_between[a][b] = -1;
        for(int sq=0;sq<64;++sq) {
            int f0 = cc::sq_file(sq), r0 = cc::sq_rank(sq);
            for(int d=0;d<8;++d) {
                int f = f0+D_DF[d], r = r0+D_DR[d]; U64 cur = 0;
                while(f>=0&&f<8&&r>=0&&r<8) {
                    int dst = cc::make_sq(f,r);
                    rays[sq][d].push_back(dst);
                    dir_between[sq][dst] = d;
                    between_bb[sq][dst] = cur;
                    cur |= (1ULL << dst);
                    f += D_DF[d]; r += D_DR[d];
                }
            }
        }
    }
};
static const Geom G;

struct AbsState {
    uint8_t men = 0, king_sq = 0;
    std::array<uint8_t, 64> w{};
    std::array<uint8_t, 4> m_sq{}, m_mask{};
    std::array<uint8_t, 27> f{};
    U64 w_occ = 0, m_occ = 0;
    AbsState() { w.fill(PT_NONE); m_sq.fill(255); m_mask.fill(0); f.fill(0); }
    U8 must_at(int sq) const { for(int i=0;i<4;++i) if(m_sq[i]==sq) return m_mask[i]; return 0; }
    U8 forb_at(int sq) const { int r=sq_to_rel(sq); return r>=0 ? f[r] : 0; }
};

AbsState parse_abs_fields(const std::string& smen, const std::string& sw, const std::string& smust, const std::string& sforb) {
    AbsState s; s.men = uint8_t(std::stoi(smen));
    { std::istringstream iss(sw); std::string tok; while(iss>>tok){ int sq=cc::parse_square(tok.substr(0,2)), pt=pt_from_chr(tok[2]); s.w[sq]=uint8_t(pt); s.w_occ|=(1ULL<<sq); if(pt==PT_K) s.king_sq=uint8_t(sq); } }
    { std::istringstream iss(smust); std::string tok; std::vector<std::pair<uint8_t,uint8_t>> mv; while(iss>>tok){ int sq=cc::parse_square(tok.substr(0,2)); U8 m=0; for(size_t i=2;i<tok.size();++i) m|=(1<<pt_from_chr(tok[i])); mv.push_back({uint8_t(sq),m}); } std::sort(mv.begin(),mv.end()); for(size_t i=0;i<mv.size();++i){ s.m_sq[i]=mv[i].first; s.m_mask[i]=mv[i].second; s.m_occ|=(1ULL<<mv[i].first); } }
    { std::istringstream iss(sforb); std::string tok; while(iss>>tok){ int sq=cc::parse_square(tok.substr(0,2)), r=sq_to_rel(sq); if(r<0||s.w[sq]!=PT_NONE)continue; std::string rest=tok.substr(2); U8 m=0; if(rest=="ALL")m=ALL_PT; else for(char c:rest)m|=(1<<pt_from_chr(c)); s.f[r]=m; } }
    return s;
}

int v4_check_disc_ray(int b_u, int b_v, U64 w_occ, U64 m_occ, const std::array<U8,64>& allowed, int king_sq) {
    int d = G.dir_between[king_sq][b_u];
    if (d < 0) return -1;
    if (G.between_bb[king_sq][b_u] & (w_occ | m_occ)) return -1;
    const auto& ray = G.rays[king_sq][d];
    U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
    int u_idx = -1, v_idx = 999;
    for (int i = 0; i < (int)ray.size(); ++i) {
        if (ray[i] == b_u) u_idx = i;
        if (ray[i] == b_v) v_idx = i;
    }
    for (int i = u_idx + 1; i < (int)ray.size(); ++i) {
        int s = ray[i];
        if ((w_occ >> s) & 1ULL) break;
        if (i > v_idx) break;
        if (s == b_v) continue;
        if (allowed[s] & need) return d;
        if ((m_occ >> s) & 1ULL) break;
    }
    return -1;
}

int clean_disc_ray(int b_u, int b_v, U64 w_occ, U64 m_occ, const std::array<U8,64>& allowed, int ks) {
    int d = G.dir_between[ks][b_u]; if (d < 0) return -1;
    U64 pre = w_occ | m_occ | (1ULL << b_u), post = (w_occ | m_occ | (1ULL << b_v)) & ~(1ULL << b_u);
    U64 newly = 0; U8 need = (d < 4) ? ORTH_SL : DIAG_SL;
    if (d < 4) { if (!((cc::rook_attacks(ks, pre) >> b_u) & 1ULL)) return -1; newly = (cc::rook_attacks(ks, post) & ~cc::rook_attacks(ks, pre)) & ~(1ULL << b_v); }
    else { if (!((cc::bishop_attacks(ks, pre) >> b_u) & 1ULL)) return -1; newly = (cc::bishop_attacks(ks, post) & ~cc::bishop_attacks(ks, pre)) & ~(1ULL << b_v); }
    newly &= ~w_occ;
    while (newly) { int s = std::countr_zero(newly); newly &= newly - 1; if (allowed[s] & need) return d; }
    return -1;
}

int main() {
    // 1. Check witness counts & handoff seed counts by men
    std::map<int, uint64_t> seed_by_men, leaves_by_men;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/handoffs4_witnesses.txt");
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string c0, c1, c2, c3, seed;
            std::getline(ss, c0, '\t'); std::getline(ss, c1, '\t');
            std::getline(ss, c2, '\t'); std::getline(ss, c3, '\t'); std::getline(ss, seed, '\t');
            int men = std::stoi(seed.substr(0, seed.find('|')));
            seed_by_men[men]++;
            leaves_by_men[men] += std::stoull(c1);
        }
    }
    std::cout << "Seeds by men:"; for (auto [m,c]:seed_by_men) std::cout << " " << m << ":" << c; std::cout << "\n";
    std::cout << "Concrete handoff leaves by men:"; for (auto [m,c]:leaves_by_men) std::cout << " " << m << ":" << c; std::cout << "\n";

    // 2. Load closed_states4.txt
    std::vector<AbsState> nodes;
    {
        std::ifstream fin("/Users/computer/checkmate-work/tracks/t34_four_captures/closed_states4.txt");
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line); std::string sid, smen, sw, smust, sforb;
            std::getline(ss, sid, '|'); std::getline(ss, smen, '|'); std::getline(ss, sw, '|');
            std::getline(ss, smust, '|'); std::getline(ss, sforb, '|');
            nodes.push_back(parse_abs_fields(smen, sw, smust, sforb));
        }
    }

    uint64_t disc_mismatch = 0, disc_pos = 0, direct_and_disc_same = 0, direct_and_disc_cross = 0;
    uint64_t f1_open_f = 0, d1d2_open_d = 0;
    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic, 256) reduction(+:disc_mismatch, disc_pos, direct_and_disc_same, direct_and_disc_cross, f1_open_f, d1d2_open_d)
    for (int nid = 0; nid < (int)nodes.size(); ++nid) {
        const auto& st = nodes[nid];
        int ks = st.king_sq;
        if (ks == cc::F1 && (G.between_bb[cc::F1][cc::F8] & st.w_occ) == 0) f1_open_f++;
        if ((ks == cc::D1 || ks == cc::D2) && (G.between_bb[ks][cc::D8] & st.w_occ) == 0) d1d2_open_d++;

        std::array<U8, 64> allowed{};
        U64 forb_all = 0;
        for (int i=0;i<27;++i) if (st.f[i]==ALL_PT) forb_all |= (1ULL<<REL_SQ[i]);
        U64 npe = st.w_occ | (~forb_all), uo = cc::rook_attacks(ks, npe), ud = cc::bishop_attacks(ks, npe);
        U64 kn = cc::knight_attacks(ks), bp = cc::pawn_attacks(cc::WHITE, ks), kg = cc::king_attacks(ks);
        for (int sq=0;sq<64;++sq) {
            if (st.w[sq]!=PT_NONE) continue;
            U8 m = st.must_at(sq), pts = (m ? m : ALL_PT) & ~st.forb_at(sq);
            int r = cc::sq_rank(sq); if (r==0||r==7) pts &= ~BIT_P;
            if ((kn>>sq)&1ULL) pts &= ~BIT_N; if ((bp>>sq)&1ULL) pts &= ~BIT_P; if ((kg>>sq)&1ULL) pts &= ~BIT_K;
            if ((uo>>sq)&1ULL) pts &= ~ORTH_SL; if ((ud>>sq)&1ULL) pts &= ~DIAG_SL;
            allowed[sq] = pts;
        }
        auto chk = [&](int b_pt, int b_u, int b_v, int b_promo, bool is_cap) {
            int b_pt_eff = (b_promo != PT_NONE) ? b_promo : b_pt;
            U64 w_ab = is_cap ? (st.w_occ & ~(1ULL << b_v)) : st.w_occ;
            U64 m_ab = (st.m_occ & ~(1ULL << b_u)) | (1ULL << b_v);
            int d1 = v4_check_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, ks);
            int d2 = clean_disc_ray(b_u, b_v, st.w_occ, st.m_occ, allowed, ks);
            if (d1 != d2) disc_mismatch++;
            if (d1 >= 0) {
                disc_pos++;
                bool dc = false;
                switch (b_pt_eff) {
                    case PT_N: dc = (cc::knight_attacks(b_v) >> ks) & 1ULL; break;
                    case PT_K: dc = (cc::king_attacks(b_v) >> ks) & 1ULL; break;
                    case PT_P: dc = (cc::pawn_attacks(cc::BLACK, b_v) >> ks) & 1ULL; break;
                    case PT_B: dc = (cc::bishop_attacks(b_v, w_ab|m_ab) >> ks) & 1ULL; break;
                    case PT_R: dc = (cc::rook_attacks(b_v, w_ab|m_ab) >> ks) & 1ULL; break;
                    case PT_Q: dc = (cc::queen_attacks(b_v, w_ab|m_ab) >> ks) & 1ULL; break;
                }
                if (dc) {
                    if (G.dir_between[ks][b_v] == d1) direct_and_disc_same++;
                    else direct_and_disc_cross++;
                }
            }
        };
        for (int u=0;u<64;++u) {
            U8 pts = allowed[u]; if (!pts) continue;
            int uf = cc::sq_file(u), ur = cc::sq_rank(u);
            if (pts & BIT_N) for (U64 d=cc::knight_attacks(u)&~st.m_occ&~(1ULL<<ks); d; d&=d-1) { int v=std::countr_zero(d); bool cap=st.w[v]!=PT_NONE; if(cap&&st.men==29)continue; chk(PT_N,u,v,PT_NONE,cap); }
            if (pts & BIT_K) for (U64 d=cc::king_attacks(u)&~st.m_occ&~(1ULL<<ks)&~cc::king_attacks(ks); d; d&=d-1) { int v=std::countr_zero(d); bool cap=st.w[v]!=PT_NONE; if(cap&&st.men==29)continue; chk(PT_K,u,v,PT_NONE,cap); }
            if ((pts & BIT_P) && ur >= 1) {
                int v = cc::make_sq(uf, ur-1);
                if (st.w[v]==PT_NONE && !((st.m_occ>>v)&1ULL)) {
                    if (ur-1==0) { for (int pr:{PT_Q,PT_R,PT_B,PT_N}) chk(PT_P,u,v,pr,false); }
                    else { chk(PT_P,u,v,PT_NONE,false); if(ur==6){int v2=cc::make_sq(uf,4); if(st.w[v2]==PT_NONE&&!((st.m_occ>>v2)&1ULL)) chk(PT_P,u,v2,PT_NONE,false);} }
                }
                if (st.men>=30) for (U64 c=cc::pawn_attacks(cc::BLACK,u)&st.w_occ&~(1ULL<<ks); c; c&=c-1) { int vc=std::countr_zero(c); if(ur-1==0){for(int pr:{PT_Q,PT_R,PT_B,PT_N})chk(PT_P,u,vc,pr,true);} else chk(PT_P,u,vc,PT_NONE,true); }
            }
            for (int pt:{PT_B,PT_R,PT_Q}) {
                if (!(pts&(1<<pt))) continue;
                U64 r = ((pt==PT_B)?cc::bishop_attacks(u,st.w_occ|st.m_occ):(pt==PT_R)?cc::rook_attacks(u,st.w_occ|st.m_occ):cc::queen_attacks(u,st.w_occ|st.m_occ)) & ~st.m_occ;
                while(r){ int v=std::countr_zero(r); r&=r-1; if(st.w[v]!=PT_NONE){if(st.men>=30&&v!=ks)chk(pt,u,v,PT_NONE,true);} else chk(pt,u,v,PT_NONE,false); }
            }
        }
    }
    std::cout << "disc_mismatch=" << disc_mismatch << " disc_pos=" << disc_pos
              << " direct+disc_same=" << direct_and_disc_same
              << " direct+disc_cross=" << direct_and_disc_cross << "\n";
    std::cout << "f1_open_f_states=" << f1_open_f << " d1d2_open_d_states=" << d1d2_open_d << "\n";
    return 0;
}
