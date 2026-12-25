// Track t32 (SA-32): Exact Castling-Tag Lift of cornerknights (pre + post)
// Closes III-preD O x N (both N x N and R x N) across ALL 4 home diagonals
// (a7xb6, h7xg6, f7xe6, f7xg6) x ALL 8 castling tags (01..22; tU!=0 for f7) x BOTH mixed in {0,1}
// = 56 (diag, tag, mixed) jobs!
//
// Starts ONLY from verified remove(Nb1) (ALL 4 rights KQkq, BOTH starters, BOTH turns)
// and its J-reflection remove(Nb8) (ALL 4 rights KQkq, BOTH starters, BOTH turns).
// Checks BOTH non-checking targets AND checking targets (via 1-ply backward quiet jump test).

#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using B = uint64_t;
static inline B bit(int s) { return B(1) << s; }
static inline int pop(B &m) { int s = __builtin_ctzll(m); m &= m - 1; return s; }

static const int H[4] = {56, 63, 0, 7};
static const int P5[4] = {1, 5, 25, 125};
static inline int dig(int m, int j) { return m / P5[j] % 5; }

static B JUMP[64];
constexpr int NSQ36 = 36;
constexpr int K36 = 630;
static int a36[K36], b36[K36], id36[NSQ36][NSQ36];
static B pmask36[K36];

struct PreFrame {
    int raw;
    int sq[NSQ36], ix[64];
    B adj[NSQ36] = {}, safe[2] = {};
    vector<pair<int,int>> next[2]; // (next_fi, slot_swapped)
};

struct PreGraph {
    int tu, tl;
    vector<PreFrame> W;
    vector<int> fidx;
    vector<B> have; // W.size() * 2 * K36 uint64_t words (bit v in 0..35)
};

static inline int reflect_raw(int r) {
    int d0 = dig(r, 0), d1 = dig(r, 1), d2 = dig(r, 2), d3 = dig(r, 3);
    int f0 = (r / 625) & 1, f1 = (r / 1250) & 1;
    return d2 * 1 + d3 * 5 + d0 * 25 + d1 * 125 + f1 * 625 + f0 * 1250;
}

static void build_pre_graph(PreGraph &G, int tu, int tl) {
    G.tu = tu; G.tl = tl;
    int pt[2] = {tu, tl};
    G.fidx.assign(2500, -1);
    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int d = dig(m, j);
            if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
        }
        for (int s = 0; s < 2; s++) {
            if (((m / 625) >> s) & 1) {
                if (pt[s] == 0) ok = false;
            }
        }
        if (ok) {
            G.fidx[m] = (int)G.W.size();
            PreFrame f; f.raw = m;
            G.W.push_back(f);
        }
    }
    assert(G.fidx[0] == 0);
    for (auto &f : G.W) {
        int m = f.raw;
        fill(f.ix, f.ix + 64, -1);
        for (int i = 0; i < 32; i++) f.sq[i] = 16 + i;
        for (int j = 0; j < 4; j++) f.sq[32 + j] = H[j] ^ 1;
        for (int j = 0; j < 4; j++) {
            int d = dig(m, j), h = H[j], p = h ^ 8, x = h ^ 16;
            if (d == 1 || d == 3) f.sq[32 + j] = h;
            if (d >= 2) f.sq[x - 16] = p;
            if (d == 4) f.sq[x - 16] = h;
        }
        for (int s = 0; s < 2; s++) {
            if (((m / 625) >> s) & 1) {
                int fh = s ? 13 : 53, fs = s ? 21 : 45;
                f.sq[fs - 16] = fh;
            }
        }
        B used = 0;
        for (int i = 0; i < NSQ36; i++) {
            int s = f.sq[i];
            assert(s >= 0 && s < 64 && !(used & bit(s)));
            used |= bit(s);
            f.ix[s] = i;
        }
        assert(__builtin_popcountll(used) == NSQ36);
        for (int i = 0; i < NSQ36; i++) {
            int s = f.sq[i];
            for (int j = 0; j < NSQ36; j++)
                if (JUMP[s] & bit(f.sq[j])) f.adj[i] |= bit(j);
            for (int side = 0; side < 2; side++)
                if (!(JUMP[s] & bit(side ? 60 : 4))) f.safe[side] |= bit(i);
        }
    }
    for (int fi = 0; fi < (int)G.W.size(); fi++) {
        auto &f = G.W[fi];
        int m = f.raw;
        auto add_edge = [&](int side, int nr, int slot_idx) {
            assert(nr >= 0 && nr < 2500 && G.fidx[nr] >= 0);
            int ni = G.fidx[nr];
            for (int s = 0; s < NSQ36; s++)
                if (s != slot_idx) assert(G.W[ni].sq[s] == f.sq[s]);
            assert(G.W[ni].sq[slot_idx] != f.sq[slot_idx]);
            f.next[side].push_back({ni, slot_idx});
        };
        for (int j = 0; j < 4; j++) {
            int d = dig(m, j), side = j / 2, h = H[j], x = h ^ 16;
            if (d < 2) add_edge(side, m + 2 * P5[j], x - 16);
            if (pt[side] == 1 + (j % 2)) continue;
            if (d == 0 || d == 2) add_edge(side, m + P5[j], 32 + j);
            if (d == 1 || d == 3) add_edge(side, m - P5[j], 32 + j);
            if (d == 2) add_edge(side, m + 2 * P5[j], x - 16);
            if (d == 4) add_edge(side, m - 2 * P5[j], x - 16);
        }
        for (int side = 0; side < 2; side++) {
            if (pt[side] == 0) continue;
            if (!(((m / 625) >> side) & 1)) {
                int fs = side ? 21 : 45;
                add_edge(side, m + (625 << side), fs - 16);
            }
        }
    }

    size_t nF = G.W.size();
    G.have.assign(nF * 2 * K36, 0);
    vector<B> pend(nF * 2 * K36, 0);
    vector<int> q; q.reserve(200000);
    auto add_bits = [&](int fi, int turn, int u, B vbits) {
        size_t pos = ((size_t)fi * 2 + turn) * K36 + u;
        vbits &= ~G.have[pos];
        if (!vbits) return;
        if (!pend[pos]) q.push_back((int)pos);
        G.have[pos] |= vbits;
        pend[pos] |= vbits;
    };

    // Verified remove(Nb1) seed: raw=0, u={b8(57), g8(62)}, v=g1(6), BOTH turns 0 and 1!
    {
        const auto &f0 = G.W[0];
        int up = id36[f0.ix[57]][f0.ix[62]];
        int iv = f0.ix[6];
        assert(iv >= 0);
        add_bits(0, 0, up, bit(iv));
        add_bits(0, 1, up, bit(iv));
    }

    for (size_t qi = 0; qi < q.size(); qi++) {
        int pos = q[qi];
        int u = pos % K36, turn = (pos / K36) % 2, fi = pos / (2 * K36);
        B vs = pend[pos]; pend[pos] = 0;
        const auto &f = G.W[fi];
        if (turn == 1) {
            B vall = 0, tmp = vs;
            while (tmp) vall |= f.adj[pop(tmp)];
            vall &= f.safe[1] & ~pmask36[u];
            if (vall) add_bits(fi, 0, u, vall);
        } else {
            int ua = a36[u], ub = b36[u];
            for (int w = 0; w < 2; w++) {
                int src = w ? ub : ua, oth = w ? ua : ub;
                B dests = f.adj[src] & f.safe[0] & ~bit(oth);
                while (dests) {
                    int d = pop(dests);
                    B vok = vs & ~bit(d);
                    if (vok) add_bits(fi, 1, id36[oth][d], vok);
                }
            }
        }
        for (auto &[ni, slot_idx] : f.next[turn]) {
            if (pmask36[u] & bit(slot_idx)) continue;
            B vok = vs & ~bit(slot_idx);
            if (vok) add_bits(ni, 1 - turn, u, vok);
        }
    }
}

struct PostFrame {
    int raw;
    B free_mask = 0;
    vector<pair<int,int>> edges[2]; // (next_fi, dest_sq_that_must_be_empty)
};

struct PostJob {
    string diag, tag;
    int ti, ti_rev;
    int x_sq, y_sq, mixed;
};

int main() {
    double t0 = omp_get_wtime();
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i % 8 - j % 8) * abs(i / 8 - j / 8) == 2) JUMP[i] |= bit(j);
    int np = 0;
    for (int i = 0; i < NSQ36; i++)
        for (int j = i + 1; j < NSQ36; j++) {
            id36[i][j] = id36[j][i] = np;
            a36[np] = i; b36[np] = j;
            pmask36[np] = bit(i) | bit(j);
            np++;
        }
    assert(np == K36);

    vector<string> tags = {"01", "02", "10", "11", "12", "20", "21", "22"};
    map<string, int> tag_idx;
    for (int i = 0; i < 8; i++) tag_idx[tags[i]] = i;

    // Step 1: Build all 8 3-knight pre-graphs in parallel!
    vector<PreGraph> pre(8);
    #pragma omp parallel for schedule(dynamic)
    for (int ti = 0; ti < 8; ti++) {
        build_pre_graph(pre[ti], tags[ti][0] - '0', tags[ti][1] - '0');
    }
    cerr << "Built all 8 3-knight pre-graphs in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s\n";

    vector<tuple<string,int,int>> diags = {
        {"a7xb6", 48, 41},
        {"h7xg6", 55, 46},
        {"f7xe6", 53, 44},
        {"f7xg6", 53, 46},
    };
    vector<PostJob> jobs;
    for (auto &[dn, x, y] : diags) {
        for (int ti = 0; ti < 8; ti++) {
            if (x == 53 && tags[ti][0] == '0') continue;
            string tr(tags[ti].rbegin(), tags[ti].rend());
            for (int mixed : {0, 1}) {
                jobs.push_back({dn, tags[ti], ti, tag_idx[tr], x, y, mixed});
            }
        }
    }
    assert(jobs.size() == 56);

    long long grand_tar = 0, grand_miss_nc = 0, grand_miss_chk = 0;
    vector<string> logs(jobs.size());
    vector<string> misses;

    #pragma omp parallel for schedule(dynamic) reduction(+:grand_tar,grand_miss_nc,grand_miss_chk)
    for (int ji = 0; ji < (int)jobs.size(); ji++) {
        const auto &J = jobs[ji];
        int tu = J.tag[0] - '0', tl = J.tag[1] - '0';
        int pt[2] = {tu, tl};
        int wing_x = (J.x_sq == 48) ? 0 : (J.x_sq == 55 ? 1 : -1);
        bool corner_x = (wing_x >= 0) && (tu != wing_x + 1);

        // Build post frames: pawn X7 moved to Y6!
        // On wing_x (if >= 0): digit d in {0, 1, 2} (rook at H, H^1, H^8=X7); if reserved, d == 0 only!
        // On X7 == f7: fU == 0 only!
        vector<PostFrame> PF;
        vector<int> pidx(2500, -1);
        for (int m = 0; m < 2500; m++) {
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j);
                if (j == wing_x) {
                    if (d > 2) ok = false;
                    if (pt[0] == 1 + j && d != 0) ok = false;
                } else {
                    if (pt[j / 2] == 1 + (j % 2) && d != 0 && d != 2) ok = false;
                }
            }
            for (int s = 0; s < 2; s++) {
                if (((m / 625) >> s) & 1) {
                    if (pt[s] == 0) ok = false;
                    if (s == 0 && J.x_sq == 53) ok = false;
                }
            }
            if (!ok) continue;
            B occ = 0xffff00000000ffffULL;
            for (int k : {1, 6, 57, 62, J.x_sq}) occ ^= bit(k);
            occ |= bit(J.y_sq);
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), h = H[j];
                if (j == wing_x) {
                    if (d == 1) occ ^= bit(h) | bit(h ^ 1);
                    if (d == 2) occ ^= bit(h) | bit(h ^ 8);
                } else {
                    if (d >= 2) occ ^= bit(h ^ 8) | bit(h ^ 16);
                    if (d == 1 || d == 3) occ ^= bit(h) | bit(h ^ 1);
                    if (d == 4) occ ^= bit(h) | bit(h ^ 8);
                }
            }
            for (int s = 0; s < 2; s++) {
                if (((m / 625) >> s) & 1) {
                    int fh = s ? 13 : 53;
                    occ ^= bit(fh) | bit(fh ^ 24);
                }
            }
            assert(__builtin_popcountll(occ) == 28);
            pidx[m] = (int)PF.size();
            PostFrame f; f.raw = m; f.free_mask = ~occ;
            PF.push_back(f);
        }

        // Build post frame edges
        for (int fi = 0; fi < (int)PF.size(); fi++) {
            auto &f = PF[fi];
            int m = f.raw;
            auto link = [&](int side, int nm, int dest_sq) {
                int ni = pidx[nm];
                assert(ni >= 0);
                f.edges[side].push_back({ni, dest_sq});
            };
            for (int j = 0; j < 4; j++) {
                int d = dig(m, j), side = j / 2, h = H[j];
                if (j == wing_x) {
                    if (pt[0] == 1 + j) continue;
                    if (d == 0) { link(0, m + P5[j], h ^ 1); link(0, m + 2 * P5[j], h ^ 8); }
                    else if (d == 1) link(0, m - P5[j], h);
                    else if (d == 2) link(0, m - 2 * P5[j], h);
                } else {
                    if (d < 2) link(side, m + 2 * P5[j], h ^ 16);
                    if (pt[side] == 1 + (j % 2)) continue;
                    if (d == 0 || d == 2) link(side, m + P5[j], h ^ 1);
                    if (d == 1 || d == 3) link(side, m - P5[j], h);
                    if (d == 2) link(side, m + 2 * P5[j], h ^ 8);
                    if (d == 4) link(side, m - 2 * P5[j], h);
                }
            }
            for (int s = 0; s < 2; s++) {
                if (pt[s] == 0) continue;
                if (s == 0 && J.x_sq == 53) continue;
                if (!(((m / 625) >> s) & 1)) {
                    link(s, m + (625 << s), s ? 21 : 45);
                }
            }
        }

        // State in post BFS: (fi, turn, a, b)
        // mixed==0: a < b are the 2 Upper knights.
        // mixed==1: a is the Upper knight, b is the Lower knight.
        size_t nF = PF.size();
        vector<uint8_t> seen(nF * 2 * 64 * 64, 0);
        auto skey = [&](int fi, int t, int a, int b) -> size_t {
            return (((size_t)fi * 2 + t) * 64 + a) * 64 + b;
        };
        struct St { int fi, t, a, b; };
        deque<St> q;
        auto mark = [&](int fi, int t, int a, int b) {
            if (!J.mixed && a > b) swap(a, b);
            size_t k = skey(fi, t, a, b);
            if (seen[k]) return;
            assert((PF[fi].free_mask & bit(a)) && (PF[fi].free_mask & bit(b)) && a != b);
            assert(!(JUMP[4] & bit(a)));
            assert(!(JUMP[J.mixed ? 60 : 4] & bit(b)));
            seen[k] = 1;
            q.push_back({fi, t, a, b});
        };

        // Seed post BFS by playing X7 x Y6 from the verified 3-knight pre-graph!
        if (!J.mixed) {
            const auto &PG = pre[J.ti];
            for (int pfi = 0; pfi < (int)PG.W.size(); pfi++) {
                const auto &pf = PG.W[pfi];
                int m = pf.raw;
                // X7 must still be at home!
                if (wing_x >= 0 && dig(m, wing_x) >= 2) continue;
                if (J.x_sq == 53 && ((m / 625) & 1)) continue;
                int iv = pf.ix[J.y_sq];
                assert(iv >= 0);
                int dst_fi = pidx[m];
                assert(dst_fi >= 0);
                for (int u = 0; u < K36; u++) {
                    if (!((PG.have[((size_t)pfi * 2 + 0) * K36 + u] >> iv) & 1)) continue;
                    int s1 = pf.sq[a36[u]], s2 = pf.sq[b36[u]];
                    // Upper plays X7 x Y6 -> Lower to move (turn = 1)!
                    mark(dst_fi, 1, s1, s2);
                }
            }
        } else {
            // J-reflect pre[J.ti_rev]: Upper <-> Lower, sq -> sq^56, turn -> 1-turn, raw -> reflect_raw(raw)!
            // In pre[ti_rev], we want turn_pre == 1 (so reflected turn == 0 = Upper to move!),
            // and one of the 2 Upper knights in pre[ti_rev] sits on (y_sq ^ 56) (so reflected Lower knight sits on y_sq!).
            const auto &PG = pre[J.ti_rev];
            int y_ref = J.y_sq ^ 56;
            for (int pfi = 0; pfi < (int)PG.W.size(); pfi++) {
                const auto &pf = PG.W[pfi];
                int m_ref = reflect_raw(pf.raw);
                if (wing_x >= 0 && dig(m_ref, wing_x) >= 2) continue;
                if (J.x_sq == 53 && ((m_ref / 625) & 1)) continue;
                int dst_fi = pidx[m_ref];
                assert(dst_fi >= 0);
                int iy = pf.ix[y_ref];
                assert(iy >= 0);
                for (int u = 0; u < K36; u++) {
                    if (!(pmask36[u] & bit(iy))) continue;
                    B vs = PG.have[((size_t)pfi * 2 + 1) * K36 + u];
                    if (!vs) continue;
                    int other_u = (a36[u] == iy) ? b36[u] : a36[u];
                    int low_sq = pf.sq[other_u] ^ 56; // surviving Lower knight after reflection
                    while (vs) {
                        int iv = pop(vs);
                        int up_sq = pf.sq[iv] ^ 56;   // surviving Upper knight after reflection
                        // Upper plays X7 x Y6 -> Lower to move (turn = 1)!
                        mark(dst_fi, 1, up_sq, low_sq);
                    }
                }
            }
        }

        // Propagate quiet moves in post BFS!
        while (!q.empty()) {
            St cur = q.front(); q.pop_front();
            int fi = cur.fi, t = cur.t, a = cur.a, b = cur.b;
            const auto &f = PF[fi];
            if (!t || J.mixed) {
                auto mv = [&](int src, int oth, int which) {
                    int enemy_k = (t == 0) ? 4 : 60;
                    B dest = JUMP[src] & f.free_mask & ~bit(oth) & ~JUMP[enemy_k];
                    while (dest) {
                        int d = pop(dest);
                        if (which == 0) mark(fi, 1 - t, d, oth);
                        else mark(fi, 1 - t, oth, d);
                    }
                };
                if (t == 0) mv(a, b, 0);
                if (J.mixed ? (t == 1) : (t == 0)) mv(b, a, 1);
            }
            for (auto &[ni, dsq] : f.edges[t]) {
                if (dsq != a && dsq != b) mark(ni, 1 - t, a, b);
            }
        }

        // Check ALL targets for (diag, tag, mixed)!
        // mixed==0 -> target turn is 1 (Lower to move after Upper takes last Lower knight).
        // mixed==1 -> target turn is 0 (Upper to move after Lower takes an Upper knight).
        int target_t = J.mixed ? 0 : 1;
        long long loc_tar = 0, loc_mnc = 0, loc_mchk = 0;
        for (int fi = 0; fi < (int)nF; fi++) {
            const auto &f = PF[fi];
            int dx = (wing_x >= 0) ? dig(f.raw, wing_x) : -1;
            if (wing_x >= 0) {
                if (corner_x) {
                    // Either corner knight survived (dx==1) or Upper rook took Lower corner knight (dx==0, mixed==0)
                    if (dx > 1) continue;
                    if (dx == 0 && J.mixed) continue;
                } else {
                    if (dx != 0) continue;
                }
            }
            int csq = (wing_x >= 0) ? H[wing_x] : -1;
            for (B am = f.free_mask; am; ) {
                int a = pop(am);
                for (B bm = f.free_mask & ~bit(a); bm; ) {
                    int b = pop(bm);
                    if (!J.mixed && a > b) continue;
                    // If corner_x and dx == 1, corner knight MUST be on csq!
                    if (corner_x && dx == 1 && a != csq && b != csq) continue;
                    // Side that JUST moved cannot leave its OWN king in check!
                    // target_t == 1 (Upper just moved) -> Ke8 not in check (automatic for mixed=0; no Lower knight!)
                    // target_t == 0 (Lower just moved) -> Ke1 not in check (`!(JUMP[4] & bit(a))`)
                    if (target_t == 0 && (JUMP[4] & bit(a))) continue;
                    // Is the side-to-move's king in check?
                    bool checked = (target_t == 0)
                        ? (J.mixed && (JUMP[60] & bit(b)))
                        : ((JUMP[4] & (bit(a) | (!J.mixed ? bit(b) : 0ULL))) != 0);
                    bool found = false;
                    if (!checked) {
                        found = seen[skey(fi, target_t, a, b)];
                    } else {
                        // Checking capture (cannot be rook taking corner knight since rooks don't check e1/e8)
                        if (corner_x && dx == 0) continue;
                        B chk_kn = (target_t == 0)
                            ? (bit(b) & JUMP[60])
                            : ((bit(a) | (!J.mixed ? bit(b) : 0ULL)) & JUMP[4]);
                        // Double check by 2 knights simultaneously is impossible in 1 move!
                        if (__builtin_popcountll(chk_kn) != 1) continue;
                        int ck = pop(chk_kn);
                        int moved_king = (target_t == 0) ? 60 : 4;
                        // Retract checking knight ck to any free non-checking origin e (!= trapped corner)
                        B forbid = bit(a) | bit(b) | ((corner_x && dx == 1) ? bit(csq) : 0ULL);
                        B backs = JUMP[ck] & f.free_mask & ~forbid & ~JUMP[moved_king];
                        assert(backs != 0); // Checking knight on d3/f3/d6/f6 always has a free non-checking origin!
                        while (backs) {
                            int e = pop(backs);
                            int aa = (a == ck) ? e : a;
                            int bb = (b == ck) ? e : b;
                            if (!J.mixed && aa > bb) swap(aa, bb);
                            if (seen[skey(fi, 1 - target_t, aa, bb)]) { found = true; break; }
                        }
                    }
                    loc_tar++;
                    if (!found) {
                        if (checked) loc_mchk++; else loc_mnc++;
                        #pragma omp critical
                        {
                            misses.push_back(J.diag + " " + J.tag + " " + to_string(J.mixed)
                                + " " + to_string(f.raw) + " " + to_string(a)
                                + " " + to_string(b) + " " + to_string(checked));
                        }
                    }
                }
            }
        }
        grand_tar += loc_tar;
        grand_miss_nc += loc_mnc;
        grand_miss_chk += loc_mchk;
        ostringstream os;
        os << J.diag << " " << J.tag << " mix=" << J.mixed << " frames=" << nF
           << " targets=" << loc_tar << " miss_nc=" << loc_mnc << " miss_chk=" << loc_mchk;
        logs[ji] = os.str();
    }

    for (auto &l : logs) cout << l << "\n";
    for (auto &m : misses) cerr << "MISS_OXN " << m << "\n";
    cout << "========================================================================\n";
    cout << "III-preD O x N (cornerknights castling lift, 56 jobs, time="
         << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n";
    cout << "  targets=" << grand_tar << " miss_nc=" << grand_miss_nc
         << " miss_chk=" << grand_miss_chk << "\n";
    cout << "========================================================================\n";
    return 0;
}
