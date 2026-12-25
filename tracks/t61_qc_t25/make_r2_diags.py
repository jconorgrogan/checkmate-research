#!/usr/bin/env python3
"""Generate focused diagnostic C++ probes for:
1. u1 d6 s13 u=4 exact root cause & witnesses (isolating each patch!).
2. AH5 OFF_ALL (rc=1 vs rc=2) & p1_rays (occ vs blk) exact witnesses (esp. a5 e=8 m=0 and CSO_LOCK!).
3. Step 1.2 [u0 f6 r=a1h1] zwm=3 and [u0 c6 r=a1h1] zwm=1 exact witnesses + Round-1 counterexample check!
"""
import pathlib

SRC = pathlib.Path("/Users/computer/checkmate-work/tracks/t25_fide32_diam")
DST = pathlib.Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

# ------------------------------------------------------------------------------
# 1. Diagnose u1 d6 s13 u=4 (fast: runs ONLY u1 d6 Stage 1.3!)
# ------------------------------------------------------------------------------
s134 = (SRC / "exact_stage13_14_airtight.cpp").read_text()
# Restrict main() to ONLY u1 d6, and inside verify_stage13_wing test BOTH orig & hardened per state!
# Even simpler: run 3 toggles (A: forbid r78 WN, B: forbid p1 slide past forb, C: bn_on_rhome post-stalemate)
# by modifying probe_s134.cpp to dump EVERY lU++ state on u1 d6 with exact reason!
ps134 = (DST / "probe_s134.cpp").read_text()
ps134_d6 = ps134.replace(
    'if (mode == "b6d6" && !(c.z == 41 && c.trap < 0) && !(c.z == 43 && c.u_tag == 1)) continue;',
    'if (mode == "d6only" && !(c.z == 43 && c.u_tag == 1)) continue;'
)
# Also print EVERY lU++ in verify_stage13_wing!
ps134_d6 = ps134_d6.replace(
    'if (check_b_wait(q, bi, b1, b2, w_occ_64, occ, 0) == 1) lZ++;\n                            else lU++;',
    '''if (check_b_wait(q, bi, b1, b2, w_occ_64, occ, 0) == 1) lZ++;
                            else {
                                lU++;
                                #pragma omp critical
                                cerr << "D6_S13_UNR wing=" << wing << " oth=" << other_r_sq
                                     << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-")
                                     << ") q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"OFF")
                                     << " b=" << (has_b&&bi<OFF_B?sq_name(b_sqs[bi]):"OFF")
                                     << " bn=(" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"OFF") << "," << (!one_bn&&b2<OFF_BN?sq_name(bn_sqs[b2]):"OFF") << ")\\n";
                            }'''
)
# Skip Stage 1.4 in d6only to make it run in ~5s!
ps134_d6 = ps134_d6.replace(
    'uint64_t zwm_s13 = s13_a_g.zwm + s13_a_h.zwm + s13_h_a.zwm;',
    'uint64_t zwm_s13 = s13_a_g.zwm + s13_a_h.zwm + s13_h_a.zwm;\n    if (z==43 && u_tag==1) return {0,0,0,0,0,0,max_s13,unr_s13,zbm_s13,zwm_s13,0,0,0,0};'
)
(DST / "diag_d6_s13.cpp").write_text(ps134_d6)

# ------------------------------------------------------------------------------
# 2. Diagnose AH5 OFF_ALL (exact placement & rc=1 vs rc=2) vs p1_rays (occ->blk)
#    AND dump all CSO_LOCK failing states!
# ------------------------------------------------------------------------------
pah5 = (DST / "probe_ah5.cpp").read_text()
# Replace R78Ah5::check to also print the FIRST failing placement when requested, and print ALL rc=2 vs rc=1 counts!
old_ev = '''        bool any_f = false, any_nz = false;
        auto ev = [&](int o, int p, int n1, int n2, uint64_t m){
            if (has_mv(o, p, n1, n2, m, false)) return;
            any_f = true;
            if (r16_forb || has_mv(o, p, n1, n2, m, true)) any_nz = true;
        };'''
assert old_ev in pah5
new_ev = '''        bool any_f = false, any_nz = false;
        int f_o=-1, f_p=-1, f_n1=-1, f_n2=-1;
        auto ev = [&](int o, int p, int n1, int n2, uint64_t m){
            if (has_mv(o, p, n1, n2, m, false)) return;
            if (!any_f) { f_o=o; f_p=p; f_n1=n1; f_n2=n2; }
            any_f = true;
            if (r16_forb || has_mv(o, p, n1, n2, m, true)) { any_nz = true; f_o=o; f_p=p; f_n1=n1; f_n2=n2; }
        };'''
pah5 = pah5.replace(old_ev, new_ev, 1)
pah5 = pah5.replace(
    'if (!any_f) return 0;\n        return any_nz ? 2 : 1;',
    '''if (!any_f) return 0;
        if (any_nz && forbid_r16 != 0 && q_off && q_sq == -1) {
            #pragma omp critical
            { static int dcnt = 0; if (dcnt < 20) { dcnt++; cerr << "R78_FAIL_RC2 oth=" << (f_o>=0?sq_name(f_o):"-") << " p1=" << (f_p>=0?sq_name(f_p):"-") << " n1=" << (f_n1>=0?sq_name(f_n1):"-") << " n2=" << (f_n2>=0?sq_name(f_n2):"-") << " w64=0x" << hex << w64 << " forb=0x" << forbid_r16 << dec << "\\n"; } }
        }
        return any_nz ? 2 : 1;'''
)
# Limit main() in diag_ah5 to ONLY the failing masks: a5 e=8 m=0, a5 e=16 m=1, a5 e=24 m=0,1, h5 e=32 m=0, plus ALL 8 CSO_LOCK!
old_main_loop = '''    for (int z : {32, 39}) {
        for (int em = 0; em < 64; ++em) {'''
new_main_loop = '''    for (int z : {32, 39}) {
        for (int em : (z==32 ? vector<int>{8, 16, 24} : vector<int>{16, 24, 32})) {'''
assert old_main_loop in pah5
pah5 = pah5.replace(old_main_loop, new_main_loop, 1)
# Also print rc_off for CSO_LOCK!
pah5 = pah5.replace('if (aoc < 10)', 'if (aoc < 60)')
# Also check separately whether p1_rays (occ vs blk) caused ANY failure!
old_p1_blk = 'if(!hbw&&q<OFF_P1)for(int d=0;d<4&&!hbw;++d)for(int ns:p1_rays[q][d]){if(blk&(1ULL<<ns))break;hbw=true;break;}'
new_p1_blk = '''if(!hbw&&q<OFF_P1)for(int d=0;d<4&&!hbw;++d)for(int ns:p1_rays[q][d]){if(blk&(1ULL<<ns))break;hbw=true;break;}
                        bool p1_crossed_T = false;
                        if(!hbw&&q<OFF_P1)for(int d=0;d<4&&!p1_crossed_T;++d)for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(fb&(1ULL<<ns))){p1_crossed_T=true;break;}}'''
assert old_p1_blk in pah5
pah5 = pah5.replace(old_p1_blk, new_p1_blk, 1)
pah5 = pah5.replace(
    'if(!hbw && all_off) {',
    '''if(!hbw && p1_crossed_T) {
                            #pragma omp critical
                            { static int pc=0; if(pc<10){pc++; cerr << "AH5_P1_CROSS_T #" << pc << " z=" << sq_name(z) << " e=" << e_mask << " m=" << mode << " lock8=" << lock_oth_r8 << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ") v=" << sq_name(v_wait) << " q=" << sq_name(p1_sqs[q]) << " T=0x" << hex << T << dec << "\\n"; } }
                        }
                        if(!hbw && all_off) {'''
)
(DST / "diag_ah5.cpp").write_text(pah5)

# ------------------------------------------------------------------------------
# 3. Diagnose Step 1.2 [u0 f6 r=a1h1] zwm=3 and [u0 c6 r=a1h1] zwm=1 + Round-1 counterexample!
# ------------------------------------------------------------------------------
p12 = (DST / "probe_step12.cpp").read_text()
p12 = p12.replace(
    'if ((need_lm1 && f1 == 9999) || (need_lm2 && f2 == 9999)) {',
    '''if ((need_lm1 && f1 == 9999) || (need_lm2 && f2 == 9999)) {
                                if (ra_sq == 0 && rh_sq == 7) {
                                    cerr << "STEP12_ZWM_A1H1 z=" << sq_name(z) << " k0=" << sq_name(fr.k0)
                                         << " w=(" << sq_name(fr.w1) << "," << sq_name(fr.w2)
                                         << ") Q=" << sq_name(q_sqs[q]) << " BN=(" << sq_name(bn_sqs[b1]) << "," << sq_name(bn_sqs[b2])
                                         << ") f1=" << f1 << " f2=" << f2
                                         << " zwm1=" << is_white_zwm(1, fr.w1, fr.w2, occ)
                                         << " zwm2=" << is_white_zwm(2, fr.w1, fr.w2, occ) << "\\n";
                                }'''
)
# Also print Round-1 counterexample task (z=45, ra=0, rh=7, k0=e8(60), w1=g1(6), w2=h3(23))!
p12 = p12.replace(
    'pair2ti[ki][w1][w2] = tasks.size();\n                tasks.push_back({(int)ki, k0, w1, w2, vc, get_aw(w1, w2), best_T, best_dgam, best_rlen, al_w});',
    '''pair2ti[ki][w1][w2] = tasks.size();
                tasks.push_back({(int)ki, k0, w1, w2, vc, get_aw(w1, w2), best_T, best_dgam, best_rlen, al_w});
                if (z==45 && ra_sq==0 && rh_sq==7 && k0==60 && w1==6 && w2==23) {
                    cerr << "R1_COUNTEREX_TASK z=f6 k0=e8 w=(g1,h3) d_gam=" << best_dgam << " r_len=" << best_rlen
                         << " T=0x" << hex << best_T << dec << " v1=" << sq_name(vc[0]) << "\\n";
                }'''
)
# Restrict main() to only r=a1h1 on u0 f6 and u0 c6 so it finishes in ~10s!
p12 = p12.replace('vector<ZCase> zc = {{"u0 f6", 45, 107}, {"u0 c6", 42, 99}, {"u0 f5", 37, 90}, {"u0 c5", 34, 92}};',
                  'vector<ZCase> zc = {{"u0 f6", 45, 107}, {"u0 c6", 42, 99}};')
p12 = p12.replace('for (int ri = 0; ri < 4; ++ri)', 'for (int ri = 0; ri < 1; ++ri)')
(DST / "diag_step12.cpp").write_text(p12)
print("Generated diag_d6_s13.cpp, diag_ah5.cpp, diag_step12.cpp!")
