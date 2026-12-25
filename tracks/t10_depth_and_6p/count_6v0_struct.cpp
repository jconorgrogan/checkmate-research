#include <bits/stdc++.h>
using namespace std;
using u64 = uint64_t;
static u64 KING_ATT[64], WPAWN_ATT[64], BPAWN_ATT[64];
static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }
static inline int make_sq(int f, int r) { return (r << 3) | f; }
static inline u64 bit(int s) { return 1ULL << s; }
int main() {
    for (int s = 0; s < 64; s++) {
        int f = file_of(s), r = rank_of(s);
        for (int df=-1;df<=1;df++) for (int dr=-1;dr<=1;dr++)
            if ((df||dr) && f+df>=0 && f+df<8 && r+dr>=0 && r+dr<8) KING_ATT[s] |= bit(make_sq(f+df,r+dr));
        if (r+1<8) { if (f>0) WPAWN_ATT[s]|=bit(make_sq(f-1,r+1)); if (f<7) WPAWN_ATT[s]|=bit(make_sq(f+1,r+1)); }
        if (r-1>=0) { if (f>0) BPAWN_ATT[s]|=bit(make_sq(f-1,r-1)); if (f<7) BPAWN_ATT[s]|=bit(make_sq(f+1,r-1)); }
    }
    // Count distinct wp masks and file-multisets (how many pawns on each file 0..7) among geometric 6v0 mates
    vector<u64> all_wp;
    map<array<int,8>, long long> file_hist;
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
                            all_wp.push_back(wp);
                            array<int,8> fc{};
                            u64 t = wp; while (t) { fc[file_of(__builtin_ctzll(t))]++; t &= t-1; }
                            file_hist[fc] += 2;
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
    sort(all_wp.begin(), all_wp.end());
    all_wp.erase(unique(all_wp.begin(), all_wp.end()), all_wp.end());
    printf("Distinct wp masks (bk on a..d): %zu\n", all_wp.size());
    printf("Distinct file-count histograms: %zu\n", file_hist.size());
    long long no_doubled = 0;
    for (auto &[k, v] : file_hist) {
        bool ok = true; for (int x : k) if (x > 1) ok = false;
        if (ok) no_doubled += v;
    }
    printf("6v0 mates with <=1 pawn per file (ZERO pawn captures needed!): %lld\n", no_doubled);
}
