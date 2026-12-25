// SA-52 ULTRA-FAST CLEAN-ROOM 3RD COUNTER (Overflow-checked __uint128_t + exact GMP mpz_class!)
// ZERO primes, ZERO CRT, ZERO u192, ZERO Trie, ZERO backward DP, ZERO shared code with Engine 1 or Engine 2!
// Reads ONLY witnesses_v3/ directly from disk (independent of polys_dump_v3.txt!).
// Verifies ALL 7 non-empty BR configs (masks {16, 33, 50, 67, 84, 101, 127}) x (ALL + NOR) x (28p, 27p, 26p)
// against mask_totals_v3.txt to the VERY LAST DIGIT!

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <array>
#include <map>
#include <set>
#include <string>
#include <cassert>
#include <chrono>
#include <cstring>
#include <gmpxx.h>
#include <omp.h>

using namespace std;
using u128 = __uint128_t;

static inline mpz_class u128_to_mpz(u128 x) {
    mpz_class r((unsigned long)(uint64_t)(x >> 64));
    r <<= 64;
    r += (unsigned long)(uint64_t)x;
    return r;
}
static inline void add_mul_checked(u128& dst, u128 a, uint64_t m) {
    // Assert no 128-bit overflow!
    constexpr u128 MAX128 = ~u128(0);
    assert(m == 0 || a <= MAX128 / m);
    u128 prod = a * m;
    assert(dst <= MAX128 - prod);
    dst += prod;
}
static inline void add_checked(u128& dst, u128 v) {
    constexpr u128 MAX128 = ~u128(0);
    assert(dst <= MAX128 - v);
    dst += v;
}

static const char PCHAR[12] = "-NnDdLlRrQq";
static int c2i(char c) { for (int i=0;i<11;++i) if (PCHAR[i]==c) return i; abort(); }
static uint64_t word_mono(const string& w) {
    uint64_t m = 0;
    for (char c : w) if (c != '-') m += (1ULL << (4 * (c2i(c) - 1)));
    return m;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    const string ROOT = "/Users/computer/checkmate-work/tracks/t08_lower_bound";

    const int PAIR[4][4] = {{2,0,1,0},{0,2,0,1},{1,0,2,0},{0,1,0,2}};
    set<array<int,4>> S[3];
    for (int p0=0;p0<4;++p0) for (int p1=0;p1<4;++p1) for (int p2=0;p2<4;++p2) for (int p3=0;p3<4;++p3) {
        array<int,4> v = {PAIR[p0][0]+PAIR[p1][0]+PAIR[p2][0]+PAIR[p3][0],
                          PAIR[p0][1]+PAIR[p1][1]+PAIR[p2][1]+PAIR[p3][1],
                          PAIR[p0][2]+PAIR[p1][2]+PAIR[p2][2]+PAIR[p3][2],
                          PAIR[p0][3]+PAIR[p1][3]+PAIR[p2][3]+PAIR[p3][3]};
        if (v[0] >= 1) S[0].insert(v);
    }
    for (int lay=0; lay<2; ++lay)
        for (auto v : S[lay]) for (int k=0; k<4; ++k) if (v[k] > 0) {
            auto u = v; u[k]--; if (u[0] >= 1) S[lay+1].insert(u);
        }
    bool valid6[3][15][15][10][10][10][10] = {};
    for (int lay=0; lay<3; ++lay) {
        for (auto v : S[lay]) {
            int kW = 6+v[0]+v[1], kB = 6+v[2]+v[3];
            for (int L=1; L<=v[0]; ++L) for (int D=1; D<=1+v[1]; ++D) {
                if (L+D+5 > kW) continue;
                for (int l=1; l<=1+v[2]; ++l) for (int d=1; d<=1+v[3]; ++d) {
                    if (l+d+4 > kB || L+l > 10 || D+d > 10) continue;
                    valid6[lay][kW][kB][L][D][l][d] = true;
                }
            }
        }
    }

    const int TEST_MASKS[7] = {16, 33, 50, 67, 84, 101, 127};
    vector<pair<uint64_t,uint64_t>> polys[2][10][7];
    map<uint64_t,uint64_t> acc_p[2][10][7];
    auto test_bit = [](uint64_t lo, uint64_t hi, int m) { return (m < 64) ? ((lo >> m) & 1ULL) : ((hi >> (m - 64)) & 1ULL); };

    for (int gi=0; gi<8; ++gi) {
        ifstream fin(ROOT + "/witnesses_v3/G" + to_string(gi) + ".txt");
        string line; getline(fin, line);
        vector<string> sqs;
        { istringstream hss(line); string t; int a,b,c; uint64_t rm; hss>>t>>a>>b>>c>>rm; while(hss>>t) sqs.push_back(t); }
        int ih4=-1, ih5=-1;
        for (int i=0;i<(int)sqs.size();++i) { if(sqs[i]=="h4") ih4=i; if(sqs[i]=="h5") ih5=i; }
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream lss(line);
            string we, ws, lo_s, hi_s; int hg; lss >> we >> ws >> hg >> lo_s >> hi_s;
            uint64_t lo = stoull(lo_s, nullptr, 16), hi = stoull(hi_s, nullptr, 16);
            uint64_t mo = word_mono(we);
            bool h45_empty = (gi == 4 && we[ih4] == '-' && we[ih5] == '-');
            for (int mi=0; mi<7; ++mi) {
                int m = TEST_MASKS[mi];
                if (test_bit(lo, hi, m)) {
                    acc_p[0][gi][mi][mo]++;
                    if (!hg) acc_p[1][gi][mi][mo]++;
                    if (gi == 4 && (!h45_empty || ((m >> 6) & 1))) {
                        acc_p[0][9][mi][mo]++;
                        if (!hg) acc_p[1][9][mi][mo]++;
                    }
                }
            }
        }
    }
    for (int cfg=0; cfg<8; ++cfg) {
        ifstream fin(ROOT + "/witnesses_v3/G8_cfg" + to_string(cfg) + ".txt");
        string line; getline(fin, line);
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream lss(line);
            string we, ws, lo_s, hi_s; int hg; lss >> we >> ws >> hg >> lo_s >> hi_s;
            uint64_t lo = stoull(lo_s, nullptr, 16), hi = stoull(hi_s, nullptr, 16);
            uint64_t mo = word_mono(we);
            for (int mi=0; mi<7; ++mi) {
                int m = TEST_MASKS[mi];
                if (test_bit(lo, hi, m)) {
                    acc_p[0][8][mi][mo]++;
                    if (!hg) acc_p[1][8][mi][mo]++;
                }
            }
        }
    }
    for (int sec=0;sec<2;++sec) for (int gi=0;gi<10;++gi) for (int mi=0;mi<7;++mi)
        polys[sec][gi][mi].assign(acc_p[sec][gi][mi].begin(), acc_p[sec][gi][mi].end());

    vector<pair<uint64_t,uint64_t>> F9_safe, F9_hr;
    {
        map<uint64_t,uint64_t> fs, fh;
        for (int g7 : {4, 2}) for (int h7 : {2, 6}) fs[(1ULL<<(4*(g7-1)))+(1ULL<<(4*(h7-1)))]++;
        for (int g7 : {4, 2}) for (int h7 : {8, 10}) fh[(1ULL<<(4*(g7-1)))+(1ULL<<(4*(h7-1)))]++;
        F9_safe.assign(fs.begin(), fs.end()); F9_hr.assign(fh.begin(), fh.end());
    }
    mpz_class ref_tot[2][3][128];
    {
        ifstream mf(ROOT + "/mask_totals_v3.txt");
        for (int m=0; m<128; ++m) {
            int rm; string a28,n28,a27,n27,a26,n26;
            mf >> rm >> a28 >> n28 >> a27 >> n27 >> a26 >> n26;
            ref_tot[0][0][m]=mpz_class(a28); ref_tot[1][0][m]=mpz_class(n28);
            ref_tot[0][1][m]=mpz_class(a27); ref_tot[1][1][m]=mpz_class(n27);
            ref_tot[0][2][m]=mpz_class(a26); ref_tot[1][2][m]=mpz_class(n26);
        }
    }

    int w_id[15][10][10], b_id[15][10][10];
    vector<array<int,3>> w_st, b_st;
    memset(w_id, -1, sizeof(w_id)); memset(b_id, -1, sizeof(b_id));
    for (int k=0;k<=14;++k) for (int L=0;L<=9;++L) for (int D=0;D<=9;++D)
        if (L+D<=k) { w_id[k][L][D]=(int)w_st.size(); w_st.push_back({k,L,D}); b_id[k][L][D]=(int)b_st.size(); b_st.push_back({k,L,D}); }
    int NW=(int)w_st.size(), NB=(int)b_st.size();

    vector<pair<int, vector<int>>> w_targs[3];
    for (int lay=0; lay<3; ++lay) {
        for (int wi=0; wi<NW; ++wi) {
            vector<int> bs;
            for (int bi=0; bi<NB; ++bi)
                if (w_st[wi][0]+b_st[bi][0]==24-lay && valid6[lay][w_st[wi][0]][b_st[bi][0]][w_st[wi][1]][w_st[wi][2]][b_st[bi][1]][b_st[bi][2]])
                    bs.push_back(bi);
            if (!bs.empty()) w_targs[lay].push_back({wi, bs});
        }
    }

    struct CM { int dkW,dkB,dL,dD,dl,dd,dQ,dR,dn; uint64_t v; };
    auto collapse = [](const vector<pair<uint64_t,uint64_t>>& p, int z) {
        int fN=(z>>0)&1, cQ=(z>>1)&1, fr=(z>>2)&1, fq=(z>>3)&1, cR=(z>>4)&1, cn=(z>>5)&1;
        map<array<int,9>, uint64_t> m;
        for (auto [mo, val] : p) {
            int c[10]; for (int k=0;k<10;++k) c[k]=(int)((mo>>(4*k))&15);
            if ((fN && c[0]) || (cQ && c[8]>1) || (fr && c[7]) || (fq && c[9]) || (cR && c[6]>1) || (cn && c[1]>1)) continue;
            m[{c[0]+c[2]+c[4]+c[6]+c[8], c[1]+c[3]+c[5]+c[7]+c[9], c[4], c[2], c[5], c[3], cQ?c[8]:0, cR?c[6]:0, cn?c[1]:0}] += val;
        }
        vector<CM> out;
        for (auto& [k, v] : m) out.push_back({k[0],k[1],k[2],k[3],k[4],k[5],k[6],k[7],k[8],v});
        return out;
    };

    for (int mi=0; mi<7; ++mi) {
        int m = TEST_MASKS[mi];
        for (int sec=0; sec<2; ++sec) {
            mpz_class z_ans[64][3];
            #pragma omp parallel for schedule(dynamic)
            for (int z=0; z<64; ++z) {
                int cQ=(z>>1)&1, cR=(z>>4)&1, cn=(z>>5)&1;
                int sQ=1+cQ, sR=1+cR, sn=1+cn, rsz=sQ*sR*sn;
                size_t tot_st = (size_t)NW * NB * rsz;
                vector<u128> buf(tot_st, 0);
                vector<int> act; act.reserve(32768);
                auto pack = [&](int wi, int bi, int q, int r, int n) { return (wi*NB+bi)*rsz + (q*sR+r)*sn + n; };
                auto mul = [&](const vector<pair<int, u128>>& cur, const vector<CM>& fac, int min_d, int max_d) {
                    vector<pair<int, u128>> nxt;
                    if (cur.empty() || fac.empty()) return nxt;
                    act.clear();
                    for (const auto& [idx, cv] : cur) {
                        int rnq=idx%rsz, rem=idx/rsz;
                        int bi=rem%NB, wi=rem/NB;
                        int vn=rnq%sn, r2=rnq/sn; int vR=r2%sR, vQ=r2/sR;
                        int kW=w_st[wi][0], L=w_st[wi][1], D=w_st[wi][2];
                        int kB=b_st[bi][0], l=b_st[bi][1], d=b_st[bi][2];
                        for (const auto& cm : fac) {
                            int nkW=kW+cm.dkW, nkB=kB+cm.dkB, ndeg=nkW+nkB;
                            if (nkW>14 || nkB>14 || ndeg>max_d || ndeg<min_d) continue;
                            int nL=L+cm.dL, nD=D+cm.dD, nl=l+cm.dl, nd=d+cm.dd;
                            if (nL>9||nD>9||nl>9||nd>9||nL+nl>10||nD+nd>10) continue;
                            int nQ=vQ+cm.dQ, nR=vR+cm.dR, nn=vn+cm.dn;
                            if (nQ>cQ||nR>cR||nn>cn) continue;
                            int nwi=w_id[nkW][nL][nD], nbi=b_id[nkB][nl][nd];
                            if (nwi<0||nbi<0) continue;
                            int nidx = pack(nwi,nbi,nQ,nR,nn);
                            if (buf[nidx] == 0) act.push_back(nidx);
                            add_mul_checked(buf[nidx], cv, cm.v);
                        }
                    }
                    nxt.reserve(act.size());
                    for (int idx : act) { nxt.push_back({idx, buf[idx]}); buf[idx] = 0; }
                    return nxt;
                };

                vector<pair<int, u128>> unit = {{pack(w_id[0][0][0], b_id[0][0][0], 0, 0, 0), u128(1)}};
                // Reversed order forward L7 = G7 * G6 * G5 * G3 * G2 * G1 * G0
                const int L_ORD[7] = {7, 6, 5, 3, 2, 1, 0};
                auto L = unit;
                for (int d=0; d<7; ++d) {
                    int rem_max = 11 + 4*(6-d);
                    int min_d = max(0, 22 - rem_max);
                    L = mul(L, collapse(polys[sec][L_ORD[d]][mi], z), min_d, 19);
                }
                // Forward R3 = (F9_safe*G4 + F9_hr*G4_hr) * G8
                auto Rs = mul(mul(unit, collapse(F9_safe, z), 0, 11), collapse(polys[sec][4][mi], z), 0, 11);
                auto Rh = mul(mul(unit, collapse(F9_hr, z), 0, 11), collapse(polys[sec][9][mi], z), 0, 11);
                act.clear();
                for (auto& [k, v] : Rs) { if (buf[k] == 0) act.push_back(k); add_checked(buf[k], v); }
                for (auto& [k, v] : Rh) { if (buf[k] == 0) act.push_back(k); add_checked(buf[k], v); }
                vector<pair<int, u128>> R; R.reserve(act.size());
                for (int k : act) { R.push_back({k, buf[k]}); buf[k] = 0; }
                R = mul(R, collapse(polys[sec][8][mi], z), 5, 11);

                for (auto& [k, v] : L) buf[k] = v;
                vector<char> seen_wb(NW * NB, 0);
                vector<int> active_wb;
                for (auto& [k, v] : L) {
                    int wb = k / rsz;
                    if (!seen_wb[wb]) { seen_wb[wb] = 1; active_wb.push_back(wb); }
                }
                for (int wb : active_wb) {
                    int base = wb * rsz;
                    if (sQ == 2) for (int r=0;r<sR;++r) for (int n=0;n<sn;++n) add_checked(buf[base+(1*sR+r)*sn+n], buf[base+(0*sR+r)*sn+n]);
                    if (sR == 2) for (int q=0;q<sQ;++q) for (int n=0;n<sn;++n) add_checked(buf[base+(q*sR+1)*sn+n], buf[base+(q*sR+0)*sn+n]);
                    if (sn == 2) for (int q=0;q<sQ;++q) for (int r=0;r<sR;++r) add_checked(buf[base+(q*sR+r)*sn+1], buf[base+(q*sR+r)*sn+0]);
                }

                mpz_class sub[3] = {0, 0, 0};
                for (const auto& [ridx, rv] : R) {
                    int rnq=ridx%rsz, rem=ridx/rsz;
                    int rbi=rem%NB, rwi=rem/NB;
                    int rn=rnq%sn, r2=rnq/sn; int rR=r2%sR, rQ=r2/sR;
                    int lmax_rnq = ((cQ-rQ)*sR + (cR-rR))*sn + (cn-rn);
                    int rkW=w_st[rwi][0], rL=w_st[rwi][1], rD=w_st[rwi][2];
                    int rkB=b_st[rbi][0], rl=b_st[rbi][1], rd=b_st[rbi][2];
                    mpz_class rv_m = u128_to_mpz(rv);
                    for (int lay=0; lay<3; ++lay) {
                        for (const auto& [twi, tbs] : w_targs[lay]) {
                            int lkW=w_st[twi][0]-rkW, lL=w_st[twi][1]-rL, lD=w_st[twi][2]-rD;
                            if (lkW<0||lL<0||lD<0) continue;
                            int lwi = w_id[lkW][lL][lD]; if (lwi < 0) continue;
                            for (int tbi : tbs) {
                                int lkB=b_st[tbi][0]-rkB, ll=b_st[tbi][1]-rl, ld=b_st[tbi][2]-rd;
                                if (lkB<0||ll<0||ld<0||lkW+lkB>19) continue;
                                int lbi = b_id[lkB][ll][ld]; if (lbi < 0) continue;
                                int wb = lwi*NB + lbi;
                                if (!seen_wb[wb]) continue;
                                u128 lv = buf[wb*rsz + lmax_rnq];
                                if (lv != 0) sub[lay] += u128_to_mpz(lv) * rv_m;
                            }
                        }
                    }
                }
                for (int wb : active_wb) for (int rnq=0; rnq<rsz; ++rnq) buf[wb*rsz+rnq] = 0;
                for (int lay=0; lay<3; ++lay) z_ans[z][lay] = sub[lay];
            }
            for (int lay=0; lay<3; ++lay) {
                mpz_class ans = 0;
                for (int z=0; z<64; ++z) {
                    if (__builtin_popcount(z)%2==0) ans += z_ans[z][lay];
                    else                            ans -= z_ans[z][lay];
                }
                if (ans != ref_tot[sec][lay][m]) {
                    cerr << "FAIL MISMATCH mask=" << m << " sec=" << sec << " lay=" << lay << "\n";
                    return 1;
                }
            }
        }
        cout << "[3RD-COUNTER EXACT-GMP PASS] mask=" << m << " (cfg=" << (m>>4)
             << "): ALL+NOR x 28p/27p/26p matched mask_totals_v3.txt TO THE LAST DIGIT!\n" << flush;
    }
    auto t1 = chrono::steady_clock::now();
    cout << "[3RD-COUNTER 100% PASS] All 7 BR configs verified directly from witnesses_v3/ in "
         << chrono::duration<double>(t1-t0).count() << "s!\n";
    return 0;
}
