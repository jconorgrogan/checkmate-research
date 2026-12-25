// SA-52 COMPLETELY INDEPENDENT CLEAN-ROOM 3RD COUNTER (ZERO shared code with Engine 1 or Engine 2!)
// Reads ONLY witnesses_v3/ directly from disk, computes polynomials from scratch, builds valid 10-tuples
// directly from raw 4-file-pair pawn capture rules, and evaluates exact arbitrary-precision GMP mpz_class
// (ZERO primes, ZERO CRT, ZERO u192, ZERO Trie, ZERO backward DP!) on 7 representative masks covering
// ALL 7 non-empty BR configs (cfg = 1..7) AND cross-checks against mask_totals_v3.txt to the LAST DIGIT!
// Also verifies ZERO-IE exact 10-tuple enumeration matches 109,696 / 74,028 / 44,328!

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <array>
#include <map>
#include <set>
#include <unordered_map>
#include <string>
#include <cassert>
#include <chrono>
#include <gmpxx.h>
#include <omp.h>

using namespace std;

static const char PCHAR[12] = "-NnDdLlRrQq";
static int c2i(char c) {
    for (int i = 0; i < 11; ++i) if (PCHAR[i] == c) return i;
    abort();
}
static uint64_t word_mono(const string& w) {
    uint64_t m = 0;
    for (char c : w) if (c != '-') m += (1ULL << (4 * (c2i(c) - 1)));
    return m;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    const string ROOT = "/Users/computer/checkmate-work/tracks/t08_lower_bound";

    // 1. From raw 4-pair capture options, independently build exact valid 10-tuples & valid6 tables!
    // Each adjacent pair (even_f, odd_f):
    //   c=0: W odd captures B even -> 2W on even (2 wL), 1B on odd (1 bL) -> (2,0,1,0)
    //   c=1: W even captures B odd -> 2W on odd (2 wD), 1B on even (1 bD) -> (0,2,0,1)
    //   c=2: B even captures W odd -> 1W on even (1 wL), 2B on odd (2 bL) -> (1,0,2,0)
    //   c=3: B odd captures W even -> 1W on odd (1 wD), 2B on even (2 bD) -> (0,1,0,2)
    // At least one pair must give wL >= 1 so it can be placed on (a,b) holding a2 pawn!
    const int PAIR[4][4] = {{2,0,1,0},{0,2,0,1},{1,0,2,0},{0,1,0,2}};
    set<array<int,4>> S[3]; // 0=28p, 1=27p, 2=26p
    for (int p0=0;p0<4;++p0) for (int p1=0;p1<4;++p1) for (int p2=0;p2<4;++p2) for (int p3=0;p3<4;++p3) {
        array<int,4> v = {PAIR[p0][0]+PAIR[p1][0]+PAIR[p2][0]+PAIR[p3][0],
                          PAIR[p0][1]+PAIR[p1][1]+PAIR[p2][1]+PAIR[p3][1],
                          PAIR[p0][2]+PAIR[p1][2]+PAIR[p2][2]+PAIR[p3][2],
                          PAIR[p0][3]+PAIR[p1][3]+PAIR[p2][3]+PAIR[p3][3]};
        if (v[0] >= 1) S[0].insert(v);
    }
    for (int lay=0; lay<2; ++lay)
        for (auto v : S[lay])
            for (int k=0; k<4; ++k) if (v[k] > 0) {
                auto u = v; u[k]--;
                if (u[0] >= 1) S[lay+1].insert(u);
            }
    assert(S[0].size() == 30 && S[1].size() == 70 && S[2].size() == 111);

    // Explicitly enumerate ALL valid 10-tuples (N,n,D,d,L,l,R,r,Q,q) in A56 U {g7, h7}:
    // Base officers remaining in A56 U {g7, h7}: W=(1N,1D,1L,2R,1Q), B=(2n,1d,1l,1r,1q).
    // a7-a8=Q uses 1 wL slot and adds +1 Q (so Q>=2, remaining wL-1 light slots -> L <= 1 + (wL-1) = wL).
    // Hall cap: L+l <= 10, D+d <= 10.
    bool valid6[3][15][15][10][10][10][10] = {};
    size_t exp10[3] = {109696, 74028, 44328};
    for (int lay = 0; lay < 3; ++lay) {
        set<array<int,10>> tuples10;
        for (auto v : S[lay]) {
            int wL = v[0], wD = v[1], bL = v[2], bD = v[3];
            int exW_tot = wL - 1 + wD; // excluding a8=Q
            int exB_tot = bL + bD;
            for (int eL = 0; eL <= wL - 1; ++eL)
            for (int eD = 0; eD <= wD; ++eD) {
                int remW = exW_tot - eL - eD;
                for (int eN = 0; eN <= remW; ++eN)
                for (int eR = 0; eR <= remW - eN; ++eR) {
                    int eQ = remW - eN - eR;
                    int N = 1+eN, D = 1+eD, L = 1+eL, R = 2+eR, Q = 2+eQ;
                    for (int el = 0; el <= bL; ++el)
                    for (int ed = 0; ed <= bD; ++ed) {
                        if (L + (1+el) > 10 || D + (1+ed) > 10) continue;
                        int remB = exB_tot - el - ed;
                        for (int en = 0; en <= remB; ++en)
                        for (int er = 0; er <= remB - en; ++er) {
                            int eq = remB - en - er;
                            int n = 2+en, d = 1+ed, l = 1+el, r = 1+er, q = 1+eq;
                            tuples10.insert({N,n,D,d,L,l,R,r,Q,q});
                            valid6[lay][N+D+L+R+Q][n+d+l+r+q][L][D][l][d] = true;
                        }
                    }
                }
            }
        }
        assert(tuples10.size() == exp10[lay]);
        // Verify valid6 + lower bounds generates the EXACT SAME set of 10-tuples!
        size_t from_v6 = 0;
        for (int kW=0;kW<15;++kW) for (int kB=0;kB<15;++kB)
        for (int L=0;L<10;++L) for (int D=0;D<10;++D) for (int l=0;l<10;++l) for (int d=0;d<10;++d) {
            if (!valid6[lay][kW][kB][L][D][l][d]) continue;
            assert(kW + kB == 24 - lay);
            int rw = kW - L - D - 5, rb = kB - l - d - 4;
            assert(rw >= 0 && rb >= 0);
            for (int eN=0;eN<=rw;++eN) for (int eR=0;eR<=rw-eN;++eR) {
                int eQ = rw-eN-eR;
                for (int en=0;en<=rb;++en) for (int er=0;er<=rb-en;++er) {
                    int eq = rb-en-er;
                    array<int,10> t = {1+eN, 2+en, D, d, L, l, 2+eR, 1+er, 2+eQ, 1+eq};
                    assert(tuples10.count(t) == 1);
                    from_v6++;
                }
            }
        }
        assert(from_v6 == tuples10.size());
        cout << "[3RD-COUNTER PASS] Layer " << (28-lay) << "p: " << tuples10.size()
             << " explicit 10-tuples verified 100% bijective with valid6!\n" << flush;
    }

    // 2. Load witness files directly (independent of polys_dump_v3.txt!) for 7 masks covering ALL 7 BR configs!
    const int TEST_MASKS[7] = {16, 33, 50, 67, 84, 101, 127}; // cfg = 1,2,3,4,5,6,7 AND all bits 0..3 hit 0 & 1!
    bool is_target_mask[128] = {};
    for (int m : TEST_MASKS) is_target_mask[m] = true;

    // poly[sec: 0=ALL,1=NOR][gi: 0..9 (9=G4_hr)][mi: 0..6]
    vector<pair<uint64_t,uint64_t>> polys[2][10][7];
    map<uint64_t,uint64_t> acc_p[2][10][7];

    auto test_bit = [](uint64_t lo, uint64_t hi, int m) {
        return (m < 64) ? ((lo >> m) & 1ULL) : ((hi >> (m - 64)) & 1ULL);
    };

    for (int gi = 0; gi < 8; ++gi) {
        ifstream fin(ROOT + "/witnesses_v3/G" + to_string(gi) + ".txt");
        assert(fin.good());
        string line; getline(fin, line);
        vector<string> sqs;
        { istringstream hss(line); string t; int a,b,c; uint64_t rm; hss>>t>>a>>b>>c>>rm; while(hss>>t) sqs.push_back(t); }
        int ih4=-1, ih5=-1;
        for (int i=0;i<(int)sqs.size();++i) { if(sqs[i]=="h4") ih4=i; if(sqs[i]=="h5") ih5=i; }
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream lss(line);
            string we, ws, lo_s, hi_s; int hg;
            lss >> we >> ws >> hg >> lo_s >> hi_s;
            uint64_t lo = stoull(lo_s, nullptr, 16), hi = stoull(hi_s, nullptr, 16);
            uint64_t mo = word_mono(we);
            bool h45_empty = (gi == 4 && we[ih4] == '-' && we[ih5] == '-');
            for (int mi = 0; mi < 7; ++mi) {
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
    for (int cfg = 0; cfg < 8; ++cfg) {
        ifstream fin(ROOT + "/witnesses_v3/G8_cfg" + to_string(cfg) + ".txt");
        assert(fin.good());
        string line; getline(fin, line);
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream lss(line);
            string we, ws, lo_s, hi_s; int hg;
            lss >> we >> ws >> hg >> lo_s >> hi_s;
            uint64_t lo = stoull(lo_s, nullptr, 16), hi = stoull(hi_s, nullptr, 16);
            uint64_t mo = word_mono(we);
            for (int mi = 0; mi < 7; ++mi) {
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

    // F9 polynomials
    vector<pair<uint64_t,uint64_t>> F9_safe, F9_hr;
    {
        map<uint64_t,uint64_t> fs, fh;
        for (int g7 : {4, 2}) for (int h7 : {2, 6}) fs[(1ULL<<(4*(g7-1)))+(1ULL<<(4*(h7-1)))]++;
        for (int g7 : {4, 2}) for (int h7 : {8, 10}) fh[(1ULL<<(4*(g7-1)))+(1ULL<<(4*(h7-1)))]++;
        F9_safe.assign(fs.begin(), fs.end());
        F9_hr.assign(fh.begin(), fh.end());
    }

    // Load reference mask_totals_v3.txt
    mpz_class ref_tot[2][3][128];
    {
        ifstream mf(ROOT + "/mask_totals_v3.txt");
        assert(mf.good());
        for (int m = 0; m < 128; ++m) {
            int rm; string a28,n28,a27,n27,a26,n26;
            mf >> rm >> a28 >> n28 >> a27 >> n27 >> a26 >> n26;
            assert(rm == m);
            ref_tot[0][0][m] = mpz_class(a28); ref_tot[1][0][m] = mpz_class(n28);
            ref_tot[0][1][m] = mpz_class(a27); ref_tot[1][1][m] = mpz_class(n27);
            ref_tot[0][2][m] = mpz_class(a26); ref_tot[1][2][m] = mpz_class(n26);
        }
    }

    // 3. Pure EXACT mpz_class (ZERO primes, ZERO CRT, ZERO u192, ZERO Trie, ZERO backward DP!)
    // Direct forward multiplication of all 10 factors in reverse order G8 * (F9*G4) * G7 * G6 * G5 * G3 * G2 * G1 * G0!
    // Using 6-bit IE on pure mpz_class!
    int w_id[15][10][10], b_id[15][10][10];
    vector<array<int,3>> w_st, b_st;
    memset(w_id, -1, sizeof(w_id)); memset(b_id, -1, sizeof(b_id));
    for (int k=0;k<=14;++k) for (int L=0;L<=9;++L) for (int D=0;D<=9;++D)
        if (L+D<=k) { w_id[k][L][D]=(int)w_st.size(); w_st.push_back({k,L,D}); b_id[k][L][D]=(int)b_st.size(); b_st.push_back({k,L,D}); }
    int NW = (int)w_st.size(), NB = (int)b_st.size();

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

    for (int mi = 0; mi < 7; ++mi) {
        int m = TEST_MASKS[mi];
        for (int sec = 0; sec < 2; ++sec) {
            mpz_class ans[3] = {0, 0, 0};
            mpz_class z_ans[64][3];
            #pragma omp parallel for schedule(dynamic)
            for (int z = 0; z < 64; ++z) {
                int cQ=(z>>1)&1, cR=(z>>4)&1, cn=(z>>5)&1;
                int sQ=1+cQ, sR=1+cR, sn=1+cn, rsz=sQ*sR*sn;
                auto pack = [&](int wi, int bi, int q, int r, int n) { return (wi*NB+bi)*rsz + (q*sR+r)*sn + n; };
                auto mul = [&](const unordered_map<int, mpz_class>& cur, const vector<CM>& fac) {
                    unordered_map<int, mpz_class> nxt;
                    nxt.reserve(cur.size() * 2 + 16);
                    for (const auto& [idx, cv] : cur) {
                        int rnq = idx % rsz, rem = idx / rsz;
                        int bi = rem % NB, wi = rem / NB;
                        int vn = rnq % sn, r2 = rnq / sn; int vR = r2 % sR, vQ = r2 / sR;
                        int kW=w_st[wi][0], L=w_st[wi][1], D=w_st[wi][2];
                        int kB=b_st[bi][0], l=b_st[bi][1], d=b_st[bi][2];
                        for (const auto& cm : fac) {
                            int nkW=kW+cm.dkW, nkB=kB+cm.dkB;
                            if (nkW>14 || nkB>14 || nkW+nkB>24) continue;
                            int nL=L+cm.dL, nD=D+cm.dD, nl=l+cm.dl, nd=d+cm.dd;
                            if (nL>9||nD>9||nl>9||nd>9||nL+nl>10||nD+nd>10) continue;
                            int nQ=vQ+cm.dQ, nR=vR+cm.dR, nn=vn+cm.dn;
                            if (nQ>cQ||nR>cR||nn>cn) continue;
                            int nwi=w_id[nkW][nL][nD], nbi=b_id[nkB][nl][nd];
                            if (nwi<0||nbi<0) continue;
                            nxt[pack(nwi,nbi,nQ,nR,nn)] += cv * (unsigned long)cm.v;
                        }
                    }
                    return nxt;
                };
                unordered_map<int, mpz_class> unit;
                unit[pack(w_id[0][0][0], b_id[0][0][0], 0, 0, 0)] = 1;
                auto dp_s = mul(mul(unit, collapse(F9_safe, z)), collapse(polys[sec][4][mi], z));
                auto dp_h = mul(mul(unit, collapse(F9_hr, z)), collapse(polys[sec][9][mi], z));
                for (auto& [k, v] : dp_h) dp_s[k] += v;
                auto dp = mul(dp_s, collapse(polys[sec][8][mi], z));
                for (int gi : {7, 6, 5, 3, 2, 1, 0}) dp = mul(dp, collapse(polys[sec][gi][mi], z));

                mpz_class sub[3] = {0, 0, 0};
                for (const auto& [idx, val] : dp) {
                    int rem = idx / rsz;
                    int bi = rem % NB, wi = rem / NB;
                    int kW=w_st[wi][0], L=w_st[wi][1], D=w_st[wi][2];
                    int kB=b_st[bi][0], l=b_st[bi][1], d=b_st[bi][2];
                    int deg = kW + kB;
                    if (deg >= 22 && deg <= 24) {
                        int lay = 24 - deg;
                        if (valid6[lay][kW][kB][L][D][l][d]) sub[lay] += val;
                    }
                }
                for (int lay=0; lay<3; ++lay) z_ans[z][lay] = sub[lay];
            }
            for (int z = 0; z < 64; ++z) {
                int sgn = (__builtin_popcount(z) % 2 == 0) ? 1 : -1;
                for (int lay = 0; lay < 3; ++lay) ans[lay] += sgn * z_ans[z][lay];
            }
            for (int lay = 0; lay < 3; ++lay) {
                if (ans[lay] != ref_tot[sec][lay][m]) {
                    cerr << "MISMATCH at mask=" << m << " sec=" << sec << " lay=" << lay
                         << " got=" << ans[lay].get_str() << " ref=" << ref_tot[sec][lay][m].get_str() << "\n";
                    return 1;
                }
            }
        }
        cout << "[3RD-COUNTER PURE-GMP PASS] mask=" << m << " (cfg=" << (m>>4)
             << "): ALL+NOR x 28p/27p/26p matched mask_totals_v3.txt TO THE LAST DIGIT!\n" << flush;
    }
    auto t1 = chrono::steady_clock::now();
    cout << "[3RD-COUNTER 100% PASS] Pure-GMP clean-room counter verified ALL 7 BR configs in "
         << chrono::duration<double>(t1-t0).count() << "s!\n";
    return 0;
}
