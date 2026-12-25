#!/usr/bin/env python3
"""
Generate Round-3 Cold Adversarial Probes (in /Users/computer/checkmate-work/tracks/t61_qc_t25/)
testing Suspects 1-4 on exact_stage13_14_airtight.cpp and exact_ah5_complete.cpp!
Strictly READ-ONLY on SA-25's directory.
"""
from pathlib import Path

SRC_DIR = Path("/Users/computer/checkmate-work/tracks/t25_fide32_diam")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

def make_s134_probe():
    src = (SRC_DIR / "exact_stage13_14_airtight.cpp").read_text()

    # 1) Add global atomic counters for every suspect!
    hdr_inject = """
#include <atomic>
static std::atomic<uint64_t> g_eval_exit_hits{0}, g_eval_exit_through_vwait{0}, g_eval_exit_chained{0}, g_eval_exit_used_by_chk_v1{0};
static std::atomic<uint64_t> g_mixed_zbm_s13{0}, g_mixed_zbm_cut{0}, g_mixed_zbm_s14{0}, g_mixed_zbm_406{0};
static std::atomic<uint64_t> g_r16_to_r78_only_s13{0}, g_r16_to_r78_only_cut{0};
static std::atomic<uint64_t> g_fpB_zbm_post{0};
static std::atomic<int> g_log_cnt{0};
"""
    assert "#include <omp.h>" in src
    src = src.replace("#include <omp.h>", "#include <omp.h>\n" + hdr_inject, 1)

    # 2) Augment R78Ctx::check_r78 with optional out params `bool *out_any_pass` and `bool allow_r16_step`
    old_sig = """    int check_r78(
        int k_sq, uint64_t w_occ_64, uint64_t occ_r16, uint64_t forbid_64,
        int q_sq, int b_sq, int bn1_sq, int bn2_sq,
        bool q_off, bool b_off, int n_off,
        bool r16_has_forbid_move
    ) const {"""
    new_sig = """    int check_r78(
        int k_sq, uint64_t w_occ_64, uint64_t occ_r16, uint64_t forbid_64,
        int q_sq, int b_sq, int bn1_sq, int bn2_sq,
        bool q_off, bool b_off, int n_off,
        bool r16_has_forbid_move,
        bool *out_any_pass = nullptr,
        bool allow_r16_step = true
    ) const {"""
    assert old_sig in src
    src = src.replace(old_sig, new_sig, 1)

    old_r16_call = "if (r16_can_step_into_r78(q_sq, b_sq, bn1_sq, bn2_sq, occ_full, allow_forbid ? 0ULL : forbid_64)) return true;"
    new_r16_call = "if (allow_r16_step && r16_can_step_into_r78(q_sq, b_sq, bn1_sq, bn2_sq, occ_full, allow_forbid ? 0ULL : forbid_64)) return true;"
    assert old_r16_call in src
    src = src.replace(old_r16_call, new_r16_call, 1)

    old_eval = """        bool any_fail = false, any_non_zbm_fail = false;
        auto eval_pl = [&](int ra, int rh, int p1, int bi, int n1, int n2, uint64_t occ_r78) {
            if (has_move_in_placement(ra, rh, p1, bi, n1, n2, occ_r78, false)) return;"""
    new_eval = """        bool any_fail = false, any_non_zbm_fail = false, any_pass = false;
        auto eval_pl = [&](int ra, int rh, int p1, int bi, int n1, int n2, uint64_t occ_r78) {
            if (has_move_in_placement(ra, rh, p1, bi, n1, n2, occ_r78, false)) { any_pass = true; return; }"""
    assert old_eval in src
    src = src.replace(old_eval, new_eval, 1)

    old_ret = """        if (!any_fail) return 0;
        return any_non_zbm_fail ? 2 : 1;"""
    new_ret = """        if (out_any_pass) *out_any_pass = any_pass;
        if (!any_fail) return 0;
        return any_non_zbm_fail ? 2 : 1;"""
    assert old_ret in src
    src = src.replace(old_ret, new_ret, 1)

    # 3) Instrument Suspect 4: Fast-Path B post-homing zbm check!
    old_fpb = """                            auto try_vacB = [&](uint64_t ns_b) {
                                uint64_t nb_occ = (b_occ & ~rex_b) | ns_b;
                                if (w_nbs & ~nb_occ) found_ply = 4;
                            };"""
    new_fpb = """                            auto try_vacB = [&](int nq, int nbi, int nb1_p, int nb2_p, uint64_t ns_b) {
                                uint64_t nb_occ = (b_occ & ~rex_b) | ns_b;
                                uint64_t w_ok = w_nbs & ~nb_occ;
                                if (w_ok) {
                                    found_ply = 4;
                                    // Check if EVERY available wv gives post-homing zbm!
                                    int b1h = (nb1_p<OFF_BN && bn_sqs[nb1_p]==r_home) ? bn_id[r_exit] : nb1_p;
                                    int b2h = (!one_bn && nb2_p<OFF_BN && bn_sqs[nb2_p]==r_home) ? bn_id[r_exit] : nb2_p;
                                    if (!one_bn && b1h > b2h) swap(b1h, b2h);
                                    bool any_non_zbm_post = false;
                                    uint64_t wt = w_ok;
                                    while (wt && !any_non_zbm_post) {
                                        int wv = __builtin_ctzll(wt); wt &= wt - 1;
                                        // Find which WN can move to wv!
                                        for (int side=0; side<2; ++side) {
                                            int src_w = (side==0) ? tk.w0 : tk.w0p;
                                            if (src_w < 0 || !(knight_bb(src_w) & (1ULL<<wv))) continue;
                                            uint64_t nw64 = (w_occ_64 & ~(1ULL<<src_w)) | (1ULL<<wv);
                                            uint64_t post_occ = (((1ULL<<tk.k)|nw64)&r16) | (nb_occ & ~rhm_b) | rex_b | rhm_b;
                                            if (check_b_wait(nq, nbi, b1h, b2h, nw64, post_occ, 0) != 1) { any_non_zbm_post = true; break; }
                                        }
                                    }
                                    if (!any_non_zbm_post) {
                                        g_fpB_zbm_post++;
                                        if (g_log_cnt.fetch_add(1) < 30) {
                                            cerr << "[FPB_ZBM] z=" << z << " u=" << u_tag << " trap=" << trap_sq << " wing=" << wing
                                                 << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ")"
                                                 << " q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"OFF") << " b1=" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"OFF")
                                                 << " b2=" << (b2<OFF_BN?sq_name(bn_sqs[b2]):"OFF") << "\\n";
                                        }
                                    }
                                }
                            };"""
    assert old_fpb in src
    src = src.replace(old_fpb, new_fpb, 1)
    src = src.replace("try_vacB(1ULL<<ns);", "try_vacB(p1_id[ns],bi,b1,b2,1ULL<<ns);", 1)
    src = src.replace("try_vacB(1ULL<<ns);", "try_vacB(q,b_id[ns],b1,b2,1ULL<<ns);", 1)
    src = src.replace("try_vacB(1ULL<<ns);", "try_vacB(q,bi,nb1,b2,1ULL<<ns);", 1)
    src = src.replace("try_vacB(1ULL<<ns);", "try_vacB(q,bi,b1,nb2,1ULL<<ns);", 1)

    # 4) Instrument Suspect 3: addB(nd.st, 1) in S13 & S14 cut!
    old_s13_addb = """                                                // Pure r78->r78 wait (forbid_64 = r16 -> r16 state nd.st is 100% identically unchanged!):
                                                if (r78ctx.check_r78(tk.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false) == 0) {
                                                    addB(nd.st, 1);
                                                }"""
    new_s13_addb = """                                                if (r78ctx.check_r78(tk.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false) == 0) {
                                                    if (r78ctx.check_r78(tk.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                         cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false, nullptr, false) != 0) {
                                                        g_r16_to_r78_only_s13++;
                                                        if (g_log_cnt.fetch_add(1) < 30) {
                                                            cerr << "[S13_R16_TO_R78_ONLY] z=" << z << " u=" << u_tag << " trap=" << trap_sq << " wing=" << wing
                                                                 << " k=" << sq_name(tk.k) << " w=(" << sq_name(nd.cw0) << "," << (nd.cw1>=0?sq_name(nd.cw1):"-") << ")"
                                                                 << " q=" << (q_sq>=0?sq_name(q_sq):"OFF") << " b=" << (b_sq>=0?sq_name(b_sq):"OFF")
                                                                 << " n1=" << (bn1_sq>=0?sq_name(bn1_sq):"OFF") << " n2=" << (bn2_sq>=0?sq_name(bn2_sq):"OFF")
                                                                 << " ply=" << ply << "\\n";
                                                        }
                                                    }
                                                    addB(nd.st, 1);
                                                }"""
    assert old_s13_addb in src
    src = src.replace(old_s13_addb, new_s13_addb, 1)

    old_cut_addb = """                                                // Require pure r78->r78 wait (forbid_64 = r16) so nd.st on r16 is 100% identically unchanged!
                                                if (r78ctx.check_r78(cp.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false) == 0) addB(nd.st, 1);"""
    new_cut_addb = """                                                if (r78ctx.check_r78(cp.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false) == 0) {
                                                    if (r78ctx.check_r78(cp.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                         cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false, nullptr, false) != 0) {
                                                        g_r16_to_r78_only_cut++;
                                                        if (g_log_cnt.fetch_add(1) < 30) {
                                                            cerr << "[CUT_R16_TO_R78_ONLY] z=" << z << " u=" << u_tag << " trap=" << trap_sq
                                                                 << " k=" << sq_name(cp.k) << " w=(" << sq_name(nd.c0) << "," << (nd.c1>=0?sq_name(nd.c1):"-") << ")"
                                                                 << " q=" << (q_sq>=0?sq_name(q_sq):"OFF") << " b=" << (b_sq>=0?sq_name(b_sq):"OFF")
                                                                 << " n1=" << (bn1_sq>=0?sq_name(bn1_sq):"OFF") << " n2=" << (bn2_sq>=0?sq_name(bn2_sq):"OFF")
                                                                 << " ply=" << ply << "\\n";
                                                        }
                                                    }
                                                    addB(nd.st, 1);
                                                }"""
    assert old_cut_addb in src
    src = src.replace(old_cut_addb, new_cut_addb, 1)

    # 5) Instrument Suspect 2: mixed zbm at 677, 1359, 885!
    old_s13_zbm = """                        if (found_ply < 0) {
                            // Check if initial state st0 itself has ZERO legal non-checking Black moves on FULL 64-sq board!
                            if (check_b_wait(q, bi, b1, b2, w_occ_64, occ, 0) == 1) lZ++;
                            else lU++;
                        }"""
    new_s13_zbm = """                        if (found_ply < 0) {
                            bool ap = false;
                            int q_sq=(q<OFF_P1)?p1_sqs[q]:-1, b_sq=(has_b&&bi<OFF_B)?b_sqs[bi]:-1;
                            int bn1_sq=(b1<OFF_BN)?bn_sqs[b1]:-1, bn2_sq=(!one_bn&&b2<OFF_BN)?bn_sqs[b2]:-1;
                            int n_off=(b1==OFF_BN?1:0)+((!one_bn&&b2==OFF_BN)?1:0);
                            bool hr16 = has_r16_move(q, bi, b1, b2, occ, 0);
                            int rc0 = hr16 ? 0 : r78ctx.check_r78(tk.k, w_occ_64, occ, 0, q_sq, b_sq, bn1_sq, bn2_sq, q==OFF_P1, has_b&&bi==OFF_B, n_off, false, &ap);
                            if (rc0 == 1) {
                                lZ++;
                                if (ap) {
                                    g_mixed_zbm_s13++;
                                    if (g_log_cnt.fetch_add(1) < 30) {
                                        cerr << "[MIXED_ZBM_S13] z=" << z << " u=" << u_tag << " trap=" << trap_sq << " wing=" << wing
                                             << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ")"
                                             << " q=" << (q_sq>=0?sq_name(q_sq):"OFF") << " b=" << (b_sq>=0?sq_name(b_sq):"OFF")
                                             << " n1=" << (bn1_sq>=0?sq_name(bn1_sq):"OFF") << " n2=" << (bn2_sq>=0?sq_name(bn2_sq):"OFF") << "\\n";
                                    }
                                }
                            } else lU++;
                        }"""
    assert old_s13_zbm in src
    src = src.replace(old_s13_zbm, new_s13_zbm, 1)

    old_cut_zbm = """                            if (!has_r16 && r78ctx.check_r78(cp.k, w_occ_64, occ0, 0, q_sq, b_sq, bn1_sq, bn2_sq,
                                                             q==OFF_P1, has_b&&bi==OFF_B, n_off, false) == 1) lZC++;
                            else lUC++;"""
    new_cut_zbm = """                            bool ap = false;
                            if (!has_r16 && r78ctx.check_r78(cp.k, w_occ_64, occ0, 0, q_sq, b_sq, bn1_sq, bn2_sq,
                                                             q==OFF_P1, has_b&&bi==OFF_B, n_off, false, &ap) == 1) {
                                lZC++;
                                if (ap) {
                                    g_mixed_zbm_cut++;
                                    if (g_log_cnt.fetch_add(1) < 30) {
                                        cerr << "[MIXED_ZBM_CUT] z=" << z << " u=" << u_tag << " trap=" << trap_sq
                                             << " k=" << sq_name(cp.k) << " w=(" << sq_name(cp.a) << "," << (cp.b>=0?sq_name(cp.b):"-") << ")"
                                             << " q=" << (q_sq>=0?sq_name(q_sq):"OFF") << " b=" << (b_sq>=0?sq_name(b_sq):"OFF")
                                             << " n1=" << (bn1_sq>=0?sq_name(bn1_sq):"OFF") << " n2=" << (bn2_sq>=0?sq_name(bn2_sq):"OFF") << "\\n";
                                    }
                                }
                            } else lUC++;"""
    assert old_cut_zbm in src
    src = src.replace(old_cut_zbm, new_cut_zbm, 1)

    # 6) Instrument Suspect 1: eval_exit ray through v_wait, chaining, and chk_v1_st reading eval_exit!
    old_dist_decl = "vector<int8_t> dist(NST);"
    new_dist_decl = "vector<int8_t> dist(NST); vector<uint8_t> from_exit(NST, 0);"
    assert old_dist_decl in src
    src = src.replace(old_dist_decl, new_dist_decl, 1)

    old_memset = "memset(dist.data(),-1,NST);"
    new_memset = "memset(dist.data(),-1,NST); memset(from_exit.data(),0,NST);"
    assert old_memset in src
    src = src.replace(old_memset, new_memset, 1)

    old_eval_p1 = """                                if (p1 >= 0) {
                                    int pf=sq_f(p1), pr=sq_r(p1);
                                    for(int dr=0;dr<nd1;++dr){int df=is_ah5?rdf[dr]:qdf[dr], ddr=is_ah5?rdr[dr]:qdr[dr], nf=pf+df, nr=pr+ddr;
                                        while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf; if((fixed_bb|of)&(1ULL<<ns))break;
                                            if(p1_id[ns]>=0 && ns!=v_wait){int nd=dist[(p1_id[ns]*NBI+bi)*NPP+pi]; if(nd>=0)bpl=min(bpl,1+nd);}
                                            nf+=df; nr+=ddr;}}
                                }
                                if (b_p >= 0) {
                                    int bf=sq_f(b_p), br=sq_r(b_p); int bdf[4]={-1,-1,1,1}, bdr[4]={-1,1,-1,1};
                                    for(int dr=0;dr<4;++dr){int nf=bf+bdf[dr], nr=br+bdr[dr];
                                        while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf; if((fixed_bb|of)&(1ULL<<ns))break;
                                            if(b_id[ns]>=0 && ns!=v_wait){int nd=dist[(q*NBI+b_id[ns])*NPP+pi]; if(nd>=0)bpl=min(bpl,1+nd);}
                                            nf+=bdf[dr]; nr+=bdr[dr];}}
                                }"""
    new_eval_p1 = """                                int bpl_no_vw = 99;
                                if (p1 >= 0) {
                                    int pf=sq_f(p1), pr=sq_r(p1);
                                    for(int dr=0;dr<nd1;++dr){int df=is_ah5?rdf[dr]:qdf[dr], ddr=is_ah5?rdr[dr]:qdr[dr], nf=pf+df, nr=pr+ddr;
                                        bool past_vw = false;
                                        while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf; if((fixed_bb|of)&(1ULL<<ns))break;
                                            if (ns == v_wait) past_vw = true;
                                            if(p1_id[ns]>=0 && ns!=v_wait){int nst=(p1_id[ns]*NBI+bi)*NPP+pi; int nd=dist[nst]; if(nd>=0){bpl=min(bpl,1+nd); if(!past_vw)bpl_no_vw=min(bpl_no_vw,1+nd); if(from_exit[nst])g_eval_exit_chained++;}}
                                            nf+=df; nr+=ddr;}}
                                }
                                if (b_p >= 0) {
                                    int bf=sq_f(b_p), br=sq_r(b_p); int bdf[4]={-1,-1,1,1}, bdr[4]={-1,1,-1,1};
                                    for(int dr=0;dr<4;++dr){int nf=bf+bdf[dr], nr=br+bdr[dr];
                                        bool past_vw = false;
                                        while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf; if((fixed_bb|of)&(1ULL<<ns))break;
                                            if (ns == v_wait) past_vw = true;
                                            if(b_id[ns]>=0 && ns!=v_wait){int nst=(q*NBI+b_id[ns])*NPP+pi; int nd=dist[nst]; if(nd>=0){bpl=min(bpl,1+nd); if(!past_vw)bpl_no_vw=min(bpl_no_vw,1+nd); if(from_exit[nst])g_eval_exit_chained++;}}
                                            nf+=bdf[dr]; nr+=bdr[dr];}}
                                }"""
    assert old_eval_p1 in src
    src = src.replace(old_eval_p1, new_eval_p1, 1)

    old_bn_exit = "int nd = dist[(q*NBI+bi)*NPP+npi]; if(nd>=0)bpl=min(bpl,1+nd);"
    new_bn_exit = "int nst=(q*NBI+bi)*NPP+npi; int nd = dist[nst]; if(nd>=0){bpl=min(bpl,1+nd); bpl_no_vw=min(bpl_no_vw,1+nd); if(from_exit[nst])g_eval_exit_chained++;}"
    assert old_bn_exit in src
    src = src.replace(old_bn_exit, new_bn_exit, 1)

    old_bpl_ret = "if (bpl < 99) { any_non_zbm = true; worst_pl = max(worst_pl, bpl); return; }"
    new_bpl_ret = "if (bpl < 99) { if (bpl < bpl_no_vw) { g_eval_exit_through_vwait++; if (g_log_cnt.fetch_add(1) < 30) cerr << \"[EXIT_THRU_VW] z=\" << z << \" u=\" << u_tag << \" k=\" << sq_name(tk.k) << \" w=(\" << sq_name(tk.w0) << \",\" << (tk.w0p>=0?sq_name(tk.w0p):\"-\") << \") vw=\" << sq_name(v_wait) << \" bpl=\" << bpl << \" no_vw=\" << bpl_no_vw << \"\\n\"; } any_non_zbm = true; worst_pl = max(worst_pl, bpl); return; }"
    assert old_bpl_ret in src
    src = src.replace(old_bpl_ret, new_bpl_ret, 1)

    old_exit_set = "else { dist[bix+pi] = (int8_t)worst_pl; d = max(d, worst_pl); reached++; }"
    new_exit_set = "else { dist[bix+pi] = (int8_t)worst_pl; from_exit[bix+pi] = 1; g_eval_exit_hits++; d = max(d, worst_pl); reached++; }"
    assert old_exit_set in src
    src = src.replace(old_exit_set, new_exit_set, 1)

    # Check if chk_v1_st ever reads a state with from_exit[nst] == 1!
    src = src.replace("int nd=dist[(p1_id[ns]*NBI+bi)*NPP+pi];if(nd>=0&&nd<best)best=nd;",
                      "int nst=(p1_id[ns]*NBI+bi)*NPP+pi;int nd=dist[nst];if(nd>=0&&nd<best){best=nd;if(from_exit[nst])g_eval_exit_used_by_chk_v1++;}", 1)
    src = src.replace("int nd=dist[(q*NBI+b_id[ns])*NPP+pi];if(nd>=0&&nd<best)best=nd;",
                      "int nst=(q*NBI+b_id[ns])*NPP+pi;int nd=dist[nst];if(nd>=0&&nd<best){best=nd;if(from_exit[nst])g_eval_exit_used_by_chk_v1++;}", 1)
    src = src.replace("int nd=dist[(q*NBI+bi)*NPP+(one_bn?nb1:bb2p[nb1][b2])];if(nd>=0&&nd<best)best=nd;",
                      "int nst=(q*NBI+bi)*NPP+(one_bn?nb1:bb2p[nb1][b2]);int nd=dist[nst];if(nd>=0&&nd<best){best=nd;if(from_exit[nst])g_eval_exit_used_by_chk_v1++;}", 1)
    src = src.replace("int nd=dist[(q*NBI+bi)*NPP+bb2p[b1][nb2]];if(nd>=0&&nd<best)best=nd;",
                      "int nst=(q*NBI+bi)*NPP+bb2p[b1][nb2];int nd=dist[nst];if(nd>=0&&nd<best){best=nd;if(from_exit[nst])g_eval_exit_used_by_chk_v1++;}", 1)

    old_end = "    return 0;\n}"
    new_end = """    cerr << "=== S134 PROBE SUMMARY ===\\n"
         << "  eval_exit_hits=" << g_eval_exit_hits.load()
         << " through_vwait=" << g_eval_exit_through_vwait.load()
         << " chained=" << g_eval_exit_chained.load()
         << " used_by_chk_v1=" << g_eval_exit_used_by_chk_v1.load() << "\\n"
         << "  mixed_zbm_s13=" << g_mixed_zbm_s13.load()
         << " mixed_zbm_cut=" << g_mixed_zbm_cut.load() << "\\n"
         << "  r16_to_r78_only_s13=" << g_r16_to_r78_only_s13.load()
         << " r16_to_r78_only_cut=" << g_r16_to_r78_only_cut.load() << "\\n"
         << "  fpB_zbm_post=" << g_fpB_zbm_post.load() << "\\n";
    return 0;
}"""
    assert old_end in src
    src = src.replace(old_end, new_end, 1)
    (OUT_DIR / "r3_probe_s134.cpp").write_text(src)
    print("Wrote r3_probe_s134.cpp")

def make_ah5_probe():
    src = (SRC_DIR / "exact_ah5_complete.cpp").read_text()
    hdr_inject = """
#include <atomic>
static std::atomic<uint64_t> g_eval_exit_hits{0}, g_eval_exit_through_vwait{0}, g_eval_exit_chained{0}, g_eval_exit_used_by_chk_v1{0};
static std::atomic<uint64_t> g_mixed_zbm_s13{0}, g_mixed_zbm_cut{0};
static std::atomic<uint64_t> g_r16_to_r78_only_s13{0}, g_r16_to_r78_only_cut{0};
static std::atomic<int> g_log_cnt{0};
"""
    src = src.replace("#include <omp.h>", "#include <omp.h>\n" + hdr_inject, 1)

    old_sig = "int check(uint64_t w64, uint64_t occ_r16, uint64_t forbid_64, int q_sq, int bn1_sq, int bn2_sq, bool q_off, int n_off, bool r16_forb) const {"
    new_sig = "int check(uint64_t w64, uint64_t occ_r16, uint64_t forbid_64, int q_sq, int bn1_sq, int bn2_sq, bool q_off, int n_off, bool r16_forb, bool *out_any_pass = nullptr, bool allow_r16_step = true) const {"
    assert old_sig in src
    src = src.replace(old_sig, new_sig, 1)

    old_r16 = """            if (q_sq>=0 && (rook_adj_bb(q_sq) & r78_ok)) return true;
            if (bn1_sq>=0 && (knight_bb(bn1_sq) & bn_r78 & r78_ok)) return true;
            if (bn2_sq>=0 && (knight_bb(bn2_sq) & bn_r78 & r78_ok)) return true;"""
    new_r16 = """            if (allow_r16_step) {
                if (q_sq>=0 && (rook_adj_bb(q_sq) & r78_ok)) return true;
                if (bn1_sq>=0 && (knight_bb(bn1_sq) & bn_r78 & r78_ok)) return true;
                if (bn2_sq>=0 && (knight_bb(bn2_sq) & bn_r78 & r78_ok)) return true;
            }"""
    assert old_r16 in src
    src = src.replace(old_r16, new_r16, 1)

    old_ev = """        bool any_f = false, any_nz = false;
        auto ev = [&](int o, int p, int n1, int n2, uint64_t m){
            if (has_mv(o, p, n1, n2, m, false)) return;"""
    new_ev = """        bool any_f = false, any_nz = false, any_p = false;
        auto ev = [&](int o, int p, int n1, int n2, uint64_t m){
            if (has_mv(o, p, n1, n2, m, false)) { any_p = true; return; }"""
    assert old_ev in src
    src = src.replace(old_ev, new_ev, 1)

    old_ret = """        if (!any_f) return 0;
        return any_nz ? 2 : 1;"""
    new_ret = """        if (out_any_pass) *out_any_pass = any_p;
        if (!any_f) return 0;
        return any_nz ? 2 : 1;"""
    assert old_ret in src
    src = src.replace(old_ret, new_ret, 1)

    old_s13_add = """if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0) addB(nd.st);"""
    new_s13_add = """if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0){ if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false,nullptr,false)!=0){g_r16_to_r78_only_s13++; if(g_log_cnt.fetch_add(1)<30) cerr<<"[AH5_S13_R16_TO_R78] z="<<z<<" e="<<e_mask<<" m="<<mode<<" w=("<<sq_name(nd.c0)<<","<<(nd.c1>=0?sq_name(nd.c1):"-")<<")\\n";} addB(nd.st); }"""
    assert old_s13_add in src
    src = src.replace(old_s13_add, new_s13_add, 1)

    old_cut_add = """if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0)addB(nd.st);"""
    new_cut_add = """if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0){ if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false,nullptr,false)!=0){g_r16_to_r78_only_cut++; if(g_log_cnt.fetch_add(1)<30) cerr<<"[AH5_CUT_R16_TO_R78] z="<<z<<" e="<<e_mask<<" m="<<mode<<" w=("<<sq_name(nd.c0)<<","<<(nd.c1>=0?sq_name(nd.c1):"-")<<")\\n";} addB(nd.st); }"""
    assert old_cut_add in src
    src = src.replace(old_cut_add, new_cut_add, 1)

    old_s13_z = "if (fp < 0) { if (chk_bw(q, b1, b2, w64, occ, 0) == 1) lZ++; else lU++; }"
    new_s13_z = """if(fp<0){bool ap=false;int qs=(q<OFF_P1)?p1_sqs[q]:-1,n1=(b1<OFF_BN)?bn_sqs[b1]:-1,n2=(!one_bn&&b2<OFF_BN)?bn_sqs[b2]:-1;int no=(b1==OFF_BN?1:0)+((!one_bn&&b2==OFF_BN)?1:0);int rc0=has_r16(q,b1,b2,occ,0)?0:r78c.check(w64,occ,0,qs,n1,n2,q==OFF_P1,no,false,&ap);if(rc0==1){lZ++;if(ap){g_mixed_zbm_s13++;if(g_log_cnt.fetch_add(1)<30)cerr<<"[AH5_MIXED_ZBM_S13] z="<<z<<" e="<<e_mask<<" m="<<mode<<" w=("<<sq_name(w0)<<","<<(w0p>=0?sq_name(w0p):"-")<<") q="<<(qs>=0?sq_name(qs):"OFF")<<" n1="<<(n1>=0?sq_name(n1):"OFF")<<" n2="<<(n2>=0?sq_name(n2):"OFF")<<"\\n";}}else lU++;}"""
    assert old_s13_z in src
    src = src.replace(old_s13_z, new_s13_z, 1)

    old_cut_z = "if(!hr && r78c.check(w64,occ0,0,qs,n1,n2,q==OFF_P1,no,false)==1) lZC++; else lUC++;"
    new_cut_z = """bool ap=false; if(!hr && r78c.check(w64,occ0,0,qs,n1,n2,q==OFF_P1,no,false,&ap)==1){lZC++;if(ap){g_mixed_zbm_cut++;if(g_log_cnt.fetch_add(1)<30)cerr<<"[AH5_MIXED_ZBM_CUT] z="<<z<<" e="<<e_mask<<" m="<<mode<<" w=("<<sq_name(ca)<<","<<(cb>=0?sq_name(cb):"-")<<") q="<<(qs>=0?sq_name(qs):"OFF")<<" n1="<<(n1>=0?sq_name(n1):"OFF")<<" n2="<<(n2>=0?sq_name(n2):"OFF")<<"\\n";}}else lUC++;"""
    assert old_cut_z in src
    src = src.replace(old_cut_z, new_cut_z, 1)

    old_ex_set = "else { dist[bix+pi] = (int8_t)worst_pl; d = max(d, worst_pl); reached++; }"
    new_ex_set = "else { dist[bix+pi] = (int8_t)worst_pl; g_eval_exit_hits++; d = max(d, worst_pl); reached++; }"
    assert old_ex_set in src
    src = src.replace(old_ex_set, new_ex_set, 1)

    old_end = "    return 0;\n}"
    new_end = """    cerr << "=== AH5 PROBE SUMMARY ===\\n"
         << "  eval_exit_hits=" << g_eval_exit_hits.load() << "\\n"
         << "  mixed_zbm_s13=" << g_mixed_zbm_s13.load()
         << " mixed_zbm_cut=" << g_mixed_zbm_cut.load() << "\\n"
         << "  r16_to_r78_only_s13=" << g_r16_to_r78_only_s13.load()
         << " r16_to_r78_only_cut=" << g_r16_to_r78_only_cut.load() << "\\n";
    return 0;
}"""
    assert old_end in src
    src = src.replace(old_end, new_end, 1)
    (OUT_DIR / "r3_probe_ah5.cpp").write_text(src)
    print("Wrote r3_probe_ah5.cpp")

if __name__ == "__main__":
    make_s134_probe()
    make_ah5_probe()
