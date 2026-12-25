#include <bits/stdc++.h>
using namespace std;
using u64 = uint64_t;
static u64 KING_ATT[64], WPAWN_ATT[64], BPAWN_ATT[64], KNIGHT_ATT[64];
static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }
static inline int make_sq(int f, int r) { return (r << 3) | f; }
static inline u64 bit(int s) { return 1ULL << s; }
static inline int min_caps(u64 wp) {
    int fa[8], da[8], n = 0; u64 t = wp;
    while (t) { int s = __builtin_ctzll(t); t &= t-1; fa[n] = file_of(s); da[n] = rank_of(s)-1; n++; }
    int dp[256]; fill(dp, dp+256, 99); dp[0] = 0;
    for (int i = 0; i < n; i++) {
        int ndp[256]; fill(ndp, ndp+256, 99);
        int lo = max(0, fa[i]-da[i]), hi = min(7, fa[i]+da[i]);
        for (int m = 0; m < 256; m++) if (dp[m] < 99)
            for (int f = lo; f <= hi; f++) if (!(m & (1<<f)))
                ndp[m|(1<<f)] = min(ndp[m|(1<<f)], dp[m] + abs(fa[i]-f));
        memcpy(dp, ndp, sizeof(dp));
    }
    return *min_element(dp, dp+256);
}
int main() {
    for (int s = 0; s < 64; s++) {
        int f = file_of(s), r = rank_of(s);
        for (int df=-1;df<=1;df++) for (int dr=-1;dr<=1;dr++)
            if ((df||dr) && f+df>=0 && f+df<8 && r+dr>=0 && r+dr<8) KING_ATT[s] |= bit(make_sq(f+df,r+dr));
        const int kn[8][2]={{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
        for (auto &d : kn) if (f+d[0]>=0&&f+d[0]<8&&r+d[1]>=0&&r+d[1]<8) KNIGHT_ATT[s]|=bit(make_sq(f+d[0],r+d[1]));
        if (r+1<8) { if (f>0) WPAWN_ATT[s]|=bit(make_sq(f-1,r+1)); if (f<7) WPAWN_ATT[s]|=bit(make_sq(f+1,r+1)); }
        if (r-1>=0) { if (f>0) BPAWN_ATT[s]|=bit(make_sq(f-1,r-1)); if (f<7) BPAWN_ATT[s]|=bit(make_sq(f+1,r-1)); }
    }
    long long tot_valid = 0, trick_B = 0, trick_B_nocheck = 0, trick_A_only = 0, other = 0;
    for (int bk = 0; bk < 64; bk++) {
        if (file_of(bk) >= 4) continue;
        int br = rank_of(bk), bf = file_of(bk);
        if (br < 2) continue;
        for (int df : {-1, 1}) {
            int cf = bf + df, cr = br - 1;
            if (cf < 0 || cf >= 8 || cr < 1 || cr > 6) continue;
            int chk = make_sq(cf, cr);
            for (int wk = 0; wk < 64; wk++) {
                if (wk == bk || wk == chk || (KING_ATT[bk] & bit(wk))) continue;
                u64 allowed = 0x00FFFFFFFFFFFF00ULL & ~(bit(wk) | bit(bk) | bit(chk) | BPAWN_ATT[bk]);
                u64 escapes = KING_ATT[bk] & ~KING_ATT[wk] & ~WPAWN_ATT[chk];
                auto dfs = [&](auto &&self, u64 placed, int rem, u64 uncov, u64 avail, int min_sq) -> void {
                    if (uncov == 0) {
                        if (rem == 0) {
                            u64 wp = placed | bit(chk);
                            if (min_caps(wp) >= 99) return;
                            u64 occ = wp | bit(wk) | bit(bk);
                            u64 wp_wo = wp ^ bit(chk);
                            // Check Trick B: diagonal origin origc empty, min_caps(wp_wo|origc) <= 14,
                            // AND a Black Knight (or Bishop/Rook!) can jump onto chk from an empty square not checking wk!
                            bool okB = false, okB_nc = false;
                            if (cr >= 2) {
                                for (int d2 : {-1, 1}) {
                                    int nf = cf + d2; if (nf < 0 || nf >= 8) continue;
                                    int origc = make_sq(nf, cr - 1);
                                    if (occ & bit(origc)) continue;
                                    u64 nwp = wp_wo | bit(origc);
                                    if (min_caps(nwp) <= 14) {
                                        // Can a Black Knight sit on some empty n0 in KNIGHT_ATT[chk] not attacking wk?
                                        u64 n0s = KNIGHT_ATT[chk] & ~(nwp | bit(wk) | bit(bk) | bit(chk)) & ~KNIGHT_ATT[wk];
                                        if (n0s) {
                                            okB = true;
                                            if (!(KNIGHT_ATT[chk] & bit(wk))) okB_nc = true;
                                        }
                                    }
                                }
                            }
                            if (okB) { trick_B += 2; if (okB_nc) trick_B_nocheck += 2; }
                            else {
                                // Check if quiet 1-step exists
                                bool okA = (cr >= 2 && !(occ & bit(make_sq(cf, cr-1))) && min_caps(wp_wo | bit(make_sq(cf, cr-1))) <= 14);
                                if (okA) trick_A_only += 2;
                                else other += 2;
                            }
                            tot_valid += 2;
                            return;
                        }
                        u64 pool = (min_sq >= 64) ? 0ULL : (avail & (~0ULL << min_sq));
                        if (__builtin_popcountll(pool) < rem) return;
                        while (pool) { int s = __builtin_ctzll(pool); pool &= pool-1; self(self, placed|bit(s), rem-1, 0, avail, s+1); }
                        return;
                    }
                    if (rem == 0 || __builtin_popcountll(uncov) > 2*rem) return;
                    int e = __builtin_ctzll(uncov);
                    u64 opts = BPAWN_ATT[e] & avail, nav = avail;
                    while (opts) { int s = __builtin_ctzll(opts); opts &= opts-1; nav &= ~bit(s); self(self, placed|bit(s), rem-1, uncov & ~WPAWN_ATT[s], nav, 0); }
                };
                dfs(dfs, 0ULL, 5, escapes, allowed, 0);
            }
        }
    }
    printf("Total origin-valid geo : %lld\n", tot_valid);
    printf("Trick B (Black N sac)  : %lld (no-check on wk: %lld)\n", trick_B, trick_B_nocheck);
    printf("Quiet-only (needs A)   : %lld\n", trick_A_only);
    printf("Neither (fail ply1/orig): %lld\n", other);
}
