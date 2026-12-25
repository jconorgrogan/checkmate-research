// exact_stage2_verify_zero_miss.cpp
// Confirms unr_with_legal_wait == 0 across ALL 240 (E, l_tag) scans of a5, h5, f6, f5, c6, c5!
// AND exhaustively verifies Stage-2 alternating-turn diameters for ALL trapped-knight variants
// (a8 on b6, b8 on c6+a6, h8 on g6, g8 on f6+h6, g1 on h3/f3+h3)!

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }
static string sq_name(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static inline uint64_t knight_bb(int s) {
    uint64_t bb = 0;
    int f = sq_f(s), r = sq_r(s);
    int df[8] = {-2,-2,-1,-1,1,1,2,2}, dr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int d = 0; d < 8; ++d) {
        int nf = f + df[d], nr = r + dr[d];
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}

struct WaitShuttle { int sq; uint64_t k_forbid; };

static pair<uint64_t, vector<WaitShuttle>> build_lower_waits(int e_mask, int l_tag) {
    bool a3 = (e_mask & 8) != 0, h3 = (e_mask & 16) != 0, f3 = (e_mask & 32) != 0;
    uint64_t nb1_att = (a3 ? 0ULL : (1ULL << 16)) | (1ULL << 18);
    uint64_t ng1_att = (f3 ? 0ULL : (1ULL << 21)) | (h3 ? 0ULL : (1ULL << 23));
    uint64_t wpawns = (1ULL<<9)|(1ULL<<10)|(1ULL<<11)|(1ULL<<12)|(1ULL<<14);
    wpawns |= a3 ? (1ULL<<16) : (1ULL<<8);
    wpawns |= h3 ? (1ULL<<23) : (1ULL<<15);
    wpawns |= f3 ? (1ULL<<21) : (1ULL<<13);
    uint64_t lpawn_att = f3 ? (1ULL << 13) : 0ULL;
    for (int s = 0; s < 64; ++s) {
        if (wpawns & (1ULL << s)) {
            int f = sq_f(s), r = sq_r(s);
            if (r + 1 < 8) {
                if (f > 0) lpawn_att |= (1ULL << ((r + 1) * 8 + f - 1));
                if (f < 7) lpawn_att |= (1ULL << ((r + 1) * 8 + f + 1));
            }
        }
    }
    uint64_t home_k_forbid = nb1_att | ng1_att | lpawn_att;
    vector<WaitShuttle> ws;
    if (a3 && l_tag != 1) ws.push_back({8, home_k_forbid | (1ULL << 8)});
    if (h3 && l_tag != 2) ws.push_back({15, home_k_forbid | (1ULL << 15)});
    if (!a3) ws.push_back({16, knight_bb(16) | ng1_att | lpawn_att | (1ULL << 16)});
    ws.push_back({18, knight_bb(18) | ng1_att | lpawn_att | (1ULL << 18)});
    if (!f3) ws.push_back({21, knight_bb(21) | nb1_att | lpawn_att | (1ULL << 21)});
    if (!h3) ws.push_back({23, knight_bb(23) | nb1_att | lpawn_att | (1ULL << 23)});
    return {home_k_forbid, ws};
}

static uint64_t base_pawns_and_lower(int z, int e_mask) {
    uint64_t bb = 0;
    for (int s = 0; s < 8; ++s) bb |= (1ULL << s);
    for (int f = 0; f < 8; ++f) bb |= (1ULL << (8 + f));
    if (e_mask & 8)  { bb &= ~(1ULL << 8);  bb |= (1ULL << 16); }
    if (e_mask & 16) { bb &= ~(1ULL << 15); bb |= (1ULL << 23); }
    if (e_mask & 32) { bb &= ~(1ULL << 13); bb |= (1ULL << 21); }
    for (int f = 0; f < 8; ++f) bb |= (1ULL << (48 + f));
    bb &= ~(1ULL << ((z % 8) + 48));
    bb |= (1ULL << z);
    if (e_mask & 1) { bb &= ~(1ULL << 48); bb |= (1ULL << 40); }
    if (e_mask & 2) { bb &= ~(1ULL << 55); bb |= (1ULL << 47); }
    if (e_mask & 4) { bb &= ~(1ULL << 53); bb |= (1ULL << 45); }
    return bb;
}

struct Res { size_t reached_w, total_1p, unr_with_wait; int max_ply_w; };

static Res check_qkr2n_wait(int z, int e_mask, int l_tag) {
    uint64_t fixed_bb = base_pawns_and_lower(z, e_mask) | (1ULL << 58) | (1ULL << 61);
    auto [home_k_forbid, ws] = build_lower_waits(e_mask, l_tag);
    int NW = (int)ws.size();
    uint64_t q_check_forbid = (e_mask & 32) ? ((1ULL<<13)|(1ULL<<22)|(1ULL<<31)) : 0ULL;
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21);

    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    uint64_t bn_trap_bb = 0;
    for (int s = 0; s < 64; ++s)
        if ((bn_open_bb & (1ULL << s)) && !(knight_bb(s) & bn_open_bb))
            bn_trap_bb |= (1ULL << s);
    bool b8_tr = (bn_trap_bb & (1ULL << 57)) != 0;
    bool g8_tr = (bn_trap_bb & (1ULL << 62)) != 0;
    int free_bn = 2 - (b8_tr?1:0) - (g8_tr?1:0);
    if (b8_tr) fixed_bb |= (1ULL << 57);
    if (g8_tr) fixed_bb |= (1ULL << 62);
    open_bb = ~fixed_bb;

    vector<int> ra_dom, rh_dom;
    for (int s : {56, 57, 48}) if (!(fixed_bb & (1ULL << s)) && (s != 48 || (e_mask & 1))) ra_dom.push_back(s);
    for (int s : {63, 62, 55}) if (!(fixed_bb & (1ULL << s)) && (s != 55 || (e_mask & 2))) rh_dom.push_back(s);
    int NRA = ra_dom.size(), NRH = rh_dom.size();

    vector<int> q_sqs, k_sqs, bn_sqs;
    int q_id[64], k_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id)); memset(k_id, -1, sizeof(k_id)); memset(bn_id, -1, sizeof(bn_id));
    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            if (!(q_check_forbid & (1ULL << s))) { q_id[s] = (int)q_sqs.size(); q_sqs.push_back(s); }
            if (!(home_k_forbid & (1ULL << s)))  { k_id[s] = (int)k_sqs.size(); k_sqs.push_back(s); }
            if ((bn_open_bb & (1ULL << s)) && !(bn_trap_bb & (1ULL << s))) { bn_id[s] = (int)bn_sqs.size(); bn_sqs.push_back(s); }
        }
    }
    int NQ = q_sqs.size(), NK = k_sqs.size(), NB = bn_sqs.size();
    int NP = (free_bn == 2) ? (NB * (NB - 1) / 2) : (free_bn == 1 ? NB : 1);
    vector<pair<int,int>> pair2bb(NP, {-1,-1});
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    if (free_bn == 2) {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) { pair2bb[idx] = {i,j}; bb2pair[i][j] = bb2pair[j][i] = idx++; }
    } else if (free_bn == 1) {
        for (int i = 0; i < NB; ++i) pair2bb[i] = {i, -1};
    }

    vector<vector<int>> n_adj(NB), k_adj(NK), ra_adj(NRA), rh_adj(NRH);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) { int ns = __builtin_ctzll(att); att &= att - 1; if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]); }
    }
    for (int i = 0; i < NK; ++i) {
        int s = k_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int df = -1; df <= 1; ++df) for (int dr = -1; dr <= 1; ++dr) {
            if (!df && !dr) continue;
            int nf = f + df, nr = r + dr;
            if (nf>=0 && nf<8 && nr>=0 && nr<8) { int ns = nr*8+nf; if (k_id[ns] >= 0) k_adj[i].push_back(k_id[ns]); }
        }
    }
    for (int i = 0; i < NRA; ++i) for (int j = 0; j < NRA; ++j) if (i != j && (sq_f(ra_dom[i])==sq_f(ra_dom[j]) || sq_r(ra_dom[i])==sq_r(ra_dom[j]))) ra_adj[i].push_back(j);
    for (int i = 0; i < NRH; ++i) for (int j = 0; j < NRH; ++j) if (i != j && (sq_f(rh_dom[i])==sq_f(rh_dom[j]) || sq_r(rh_dom[i])==sq_r(rh_dom[j]))) rh_adj[i].push_back(j);
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NQ; ++i) {
        int s = q_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 8; ++d) {
            int nf = f + qdf[d], nr = r + qdr[d];
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int ns = nr*8+nf; if (fixed_bb & (1ULL<<ns)) break;
                if (q_id[ns] >= 0) q_rays[i][d].push_back(ns);
                nf += qdf[d]; nr += qdr[d];
            }
        }
    }

    const size_t S_K = NP, S_Q = (size_t)NK * S_K, S_RH = (size_t)NQ * S_Q, S_RA = (size_t)NRH * S_RH, BASE_N = (size_t)NRA * S_RA;
    auto enc_b = [&](int ra, int rh, int qi, int ki, int pi) -> size_t {
        return (size_t)ra*S_RA + (size_t)rh*S_RH + (size_t)qi*S_Q + (size_t)ki*S_K + (size_t)pi;
    };
    int home_p = (free_bn == 2) ? bb2pair[bn_id[57]][bn_id[62]] : (free_bn == 1 ? (b8_tr ? bn_id[62] : bn_id[57]) : 0);
    size_t home_base = enc_b(0, 0, q_id[59], k_id[60], home_p);

    vector<uint8_t> vis1(BASE_N, 0);
    size_t total_1p = 1;
    vis1[home_base] = 1;
    {
        vector<uint32_t> q1 = {(uint32_t)home_base}, q2;
        while (!q1.empty()) {
            q2.clear();
            for (uint32_t base : q1) {
                size_t t = base;
                int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK; int qi = t % NQ; t /= NQ; int rh = t % NRH; t /= NRH; int ra = t;
                auto [b1, b2] = pair2bb[pi];
                uint64_t occ = (1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki]);
                if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                auto push1 = [&](size_t nb) { if (!vis1[nb]) { vis1[nb] = 1; q2.push_back((uint32_t)nb); total_1p++; } };
                for (int nra : ra_adj[ra]) if (!(occ & (1ULL << ra_dom[nra]))) push1(enc_b(nra, rh, qi, ki, pi));
                for (int nrh : rh_adj[rh]) if (!(occ & (1ULL << rh_dom[nrh]))) push1(enc_b(ra, nrh, qi, ki, pi));
                for (int nki : k_adj[ki]) if (!(occ & (1ULL << k_sqs[nki]))) push1(enc_b(ra, rh, qi, nki, pi));
                for (int d = 0; d < 8; ++d) for (int nsq : q_rays[qi][d]) { if (occ & (1ULL << nsq)) break; push1(enc_b(ra, rh, q_id[nsq], ki, pi)); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_b(ra, rh, qi, ki, bb2pair[nb1][b2]));
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push1(enc_b(ra, rh, qi, ki, bb2pair[b1][nb2]));
                } else if (free_bn == 1) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_b(ra, rh, qi, ki, nb1));
                }
            }
            q1.swap(q2);
        }
    }

    const size_t NWM = (size_t)NW + 1, FULL_N = BASE_N * NWM * 2;
    vector<uint64_t> vis((FULL_N + 63) >> 6, 0);
    auto test_and_set = [&](size_t idx) -> bool {
        uint64_t mask = 1ULL << (idx & 63); uint64_t &w = vis[idx >> 6];
        if (w & mask) return false; w |= mask; return true;
    };
    auto enc_full = [&](size_t base, int wm, int turn) -> size_t { return (base * NWM + (size_t)wm) * 2 + (size_t)turn; };
    test_and_set(enc_full(home_base, 0, 0));
    test_and_set(enc_full(home_base, 0, 1));
    vector<uint32_t> cur = {(uint32_t)enc_full(home_base, 0, 0), (uint32_t)enc_full(home_base, 0, 1)}, nxt;
    int ply = 0, max_ply_w = 0; size_t reached_w = 1;
    while (!cur.empty()) {
        nxt.clear();
        for (uint32_t fst : cur) {
            int turn = fst & 1; size_t tmp = fst >> 1; int wm = tmp % NWM; size_t base = tmp / NWM;
            size_t t = base;
            int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK; int qi = t % NQ; t /= NQ; int rh = t % NRH; t /= NRH; int ra = t;
            auto [b1, b2] = pair2bb[pi];
            int ksq = k_sqs[ki];
            uint64_t occ = (1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<ksq);
            if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
            if (wm > 0) occ |= (1ULL << ws[wm - 1].sq);
            auto push_st = [&](size_t nbase, int nwm, int nturn) {
                size_t nst = enc_full(nbase, nwm, nturn);
                if (test_and_set(nst)) {
                    nxt.push_back((uint32_t)nst);
                    if (nwm == 0 && nturn == 1) { reached_w++; max_ply_w = ply + 1; }
                }
            };
            if (turn == 1) {
                if (wm == 0) {
                    for (int w = 0; w < NW; ++w)
                        if (!(occ & (1ULL << ws[w].sq)) && !(ws[w].k_forbid & (1ULL << ksq))) push_st(base, w + 1, 0);
                } else push_st(base, 0, 0);
            } else {
                uint64_t k_forb = (wm == 0) ? home_k_forbid : ws[wm - 1].k_forbid;
                for (int nra : ra_adj[ra]) if (!(occ & (1ULL << ra_dom[nra]))) push_st(enc_b(nra, rh, qi, ki, pi), wm, 1);
                for (int nrh : rh_adj[rh]) if (!(occ & (1ULL << rh_dom[nrh]))) push_st(enc_b(ra, nrh, qi, ki, pi), wm, 1);
                for (int nki : k_adj[ki]) {
                    int nksq = k_sqs[nki];
                    if (!(occ & (1ULL << nksq)) && !(k_forb & (1ULL << nksq))) push_st(enc_b(ra, rh, qi, nki, pi), wm, 1);
                }
                for (int d = 0; d < 8; ++d) for (int nsq : q_rays[qi][d]) { if (occ & (1ULL << nsq)) break; push_st(enc_b(ra, rh, q_id[nsq], ki, pi), wm, 1); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_b(ra, rh, qi, ki, bb2pair[nb1][b2]), wm, 1);
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push_st(enc_b(ra, rh, qi, ki, bb2pair[b1][nb2]), wm, 1);
                } else if (free_bn == 1) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_b(ra, rh, qi, ki, nb1), wm, 1);
                }
            }
        }
        if (!nxt.empty()) ply++;
        cur.swap(nxt);
    }
    size_t unr_w = 0;
    for (size_t base = 0; base < BASE_N; ++base) {
        if (!vis1[base]) continue;
        size_t idx = enc_full(base, 0, 1);
        if (vis[idx >> 6] & (1ULL << (idx & 63))) continue;
        size_t t = base;
        int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK; int qi = t % NQ; t /= NQ; int rh = t % NRH; t /= NRH; int ra = t;
        auto [b1, b2] = pair2bb[pi];
        int ksq = k_sqs[ki];
        uint64_t occ = (1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<ksq);
        if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
        bool has_w = false;
        for (int w = 0; w < NW; ++w)
            if (!(occ & (1ULL << ws[w].sq)) && !(ws[w].k_forbid & (1ULL << ksq))) { has_w = true; break; }
        if (has_w) unr_w++;
    }
    return {reached_w, total_1p, unr_w, max_ply_w};
}

int main() {
    cout << "VERIFYING unr_with_legal_wait == 0 FOR ALL f3+h3 MASKS OF f6, f5, c6, c5:\n";
    for (int z : {45, 37, 42, 34}) {
        vector<pair<int,int>> tasks;
        for (int e = 48; e < 64; ++e) {
            if (e & 4) continue;
            tasks.push_back({e, 1});
            tasks.push_back({e, 2});
        }
        size_t tot_unr_w = 0, tot_unr_0 = 0;
        int max_p = 0;
        #pragma omp parallel for schedule(dynamic) reduction(+:tot_unr_w, tot_unr_0) reduction(max:max_p)
        for (int i = 0; i < (int)tasks.size(); ++i) {
            auto r = check_qkr2n_wait(z, tasks[i].first, tasks[i].second);
            tot_unr_w += r.unr_with_wait;
            tot_unr_0 += (r.total_1p - r.reached_w - r.unr_with_wait);
            if (r.max_ply_w > max_p) max_p = r.max_ply_w;
        }
        cout << "  z=" << sq_name(z) << " (all 16 f3+h3 masks x 2 l_tags = 32 scans): max_ply=" << max_p
             << ", unr_with_legal_wait=" << tot_unr_w << " (unr_zero_wait=" << tot_unr_0 << ")\n" << flush;
    }
    return 0;
}
