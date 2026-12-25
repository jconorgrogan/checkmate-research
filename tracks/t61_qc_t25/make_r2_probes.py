#!/usr/bin/env python3
"""
Build hardened adversarial probes in /Users/computer/checkmate-work/tracks/t61_qc_t25/
from SA-25's Round-2 C++ sources (read-only on SA-25!).
Each probe patches specific suspected soundness bugs and logs exact deltas + concrete witness boards!
"""
import pathlib

SRC = pathlib.Path("/Users/computer/checkmate-work/tracks/t25_fide32_diam")
DST = pathlib.Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

# ==============================================================================
# PROBE 1: Hardened Step 1.2 (`exact_stage1_step12_airtight.cpp`)
# Patches:
#   A. Line 351: q_rays in dist==0 ok-check: break on `blk` (occ|T|obs4|rk_boxes) not just `occ`,
#      so Q NEVER relies on a wait ray crossing a square in T that White's knight will step onto!
#      Also count how many dist==0 states relied ONLY on a Q-ray crossing T (dump first 5)!
#   B. Lines 527 & 851-863: Under l_tag==0 on (ra=1,rh=7) and (ra=0,rh=6), check whether `zwm_cut`
#      states ACTUALLY have a legal move by the OTHER rook under l_tag==0, and check if frz_bfs(other)
#      succeeds or fails (and dump witnesses)!
#   C. Dump ALL zbm_cut states + sample zwm_cut states!
# ==============================================================================
s12 = (SRC / "exact_stage1_step12_airtight.cpp").read_text()

# Patch A: track ray_cross_T and enforce `blk` on line 351
old_351 = 'if(!ok) for(int d=0;d<8&&!ok;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(fb&(1ULL<<ns))){ok=true;break;}}'
assert old_351 in s12
new_351 = '''bool ok_strict = ok;
                            if(!ok_strict) for(int d=0;d<8&&!ok_strict;++d) for(int ns:q_rays[q][d]){if(blk&(1ULL<<ns))break; ok_strict=true; break;}
                            bool ok_orig = ok_strict;
                            if(!ok_orig) for(int d=0;d<8&&!ok_orig;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(fb&(1ULL<<ns))){ok_orig=true;break;}}
                            if(!ok_strict) for(int nb1:bn_fwd[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){ok_strict=true;break;}
                            if(!ok_strict) for(int nb2:bn_fwd[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){ok_strict=true;break;}
                            if(ok_orig && !ok_strict && tk.d_gam >= 1) {
                                #pragma omp critical
                                {
                                    static int pcnt = 0;
                                    if (pcnt < 5) {
                                        pcnt++;
                                        cerr << "STEP12_RAY_CROSS_T z=" << sq_name(z) << " r=" << sq_name(ra_sq) << sq_name(rh_sq)
                                             << " k0=" << sq_name(tk.k0) << " w=(" << sq_name(tk.w1) << "," << sq_name(tk.w2)
                                             << ") v=" << sq_name(v_wait) << " Q=" << sq_name(q_sqs[q])
                                             << " BN=(" << sq_name(bn_sqs[b1]) << "," << sq_name(bn_sqs[b2])
                                             << ") d_gam=" << tk.d_gam << " T=0x" << hex << T << dec << "\\n";
                                    }
                                }
                            }
                            ok = ok_strict;'''
old_351_full = old_351 + '''
                            if(!ok) for(int nb1:bn_fwd[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){ok=true;break;}
                            if(!ok) for(int nb2:bn_fwd[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){ok=true;break;}'''
assert old_351_full in s12
s12 = s12.replace(old_351_full, new_351, 1)

# Patch B & C: audit zwm_cut under l_tag==0 on (1,7) and (0,6), AND dump all zbm_cut!
old_zwm = '''                        bool ok1 = !need_lm1 || (f1 < 9999) || is_white_zwm(1, fr.w1, fr.w2, occ);
                        bool ok2 = !need_lm2 || (f2 < 9999) || is_white_zwm(2, fr.w1, fr.w2, occ);
                        if (ok1 && ok2) {
                            if ((need_lm1 && f1 == 9999) || (need_lm2 && f2 == 9999)) zwm_cut++;
                            bt = max((need_lm1 && f1 < 9999) ? f1 : 0, (need_lm2 && f2 < 9999) ? f2 : 0);
                        }'''
assert old_zwm in s12
new_zwm = '''                        bool ok1 = !need_lm1 || (f1 < 9999) || is_white_zwm(1, fr.w1, fr.w2, occ);
                        bool ok2 = !need_lm2 || (f2 < 9999) || is_white_zwm(2, fr.w1, fr.w2, occ);
                        if (ok1 && ok2) {
                            if ((need_lm1 && f1 == 9999) || (need_lm2 && f2 == 9999)) {
                                zwm_cut++;
                                // Check l_tag==0! On (ra=1,rh=7), need_lm1=0, need_lm2=1: Rh1@h1->g1 is LEGAL under l_tag==0!
                                // On (ra=0,rh=6), need_lm1=1, need_lm2=0: Ra1@a1->b1 is LEGAL under l_tag==0!
                                bool l0_leak = false; int f_oth = -1;
                                if (!need_lm1 && need_lm2 && f2 == 9999) {
                                    // ra=1, rh=7 -> check if g1(6) is empty (Rh1->g1 legal under l_tag=0!)
                                    if (!(occ & (1ULL<<6))) { l0_leak = true; f_oth = frz_bfs(1); }
                                } else if (need_lm1 && !need_lm2 && f1 == 9999) {
                                    // ra=0, rh=6 -> check if b1(1) is empty (Ra1->b1 legal under l_tag=0!)
                                    if (!(occ & (1ULL<<1))) { l0_leak = true; f_oth = frz_bfs(2); }
                                }
                                if (l0_leak) {
                                    static int l0_cnt = 0;
                                    l0_cnt++;
                                    if (l0_cnt <= 10 || f_oth == 9999) {
                                        cerr << "STEP12_ZWM_L0_LEAK #" << l0_cnt << " z=" << sq_name(z)
                                             << " r=" << sq_name(ra_sq) << sq_name(rh_sq)
                                             << " k0=" << sq_name(fr.k0) << " w=(" << sq_name(fr.w1) << "," << sq_name(fr.w2)
                                             << ") Q=" << sq_name(q_sqs[q]) << " BN=(" << sq_name(bn_sqs[b1]) << "," << sq_name(bn_sqs[b2])
                                             << ") f_oth=" << f_oth << "\\n";
                                    }
                                    if (f_oth == 9999) { ok1 = ok2 = false; } // UNSOLVED under l_tag==0!
                                    else bt = max(bt == 9999 ? 0 : bt, f_oth);
                                }
                            }
                            if (ok1 && ok2) bt = max(bt == 9999 ? 0 : bt, max((need_lm1 && f1 < 9999) ? f1 : 0, (need_lm2 && f2 < 9999) ? f2 : 0));
                        }'''
s12 = s12.replace(old_zwm, new_zwm, 1)

old_zbm_p2 = 'if (is_black_stalemate(tk.k0, tk.w1, tk.w2, q, b1, b2, occ0)) lZC++;'
assert old_zbm_p2 in s12
s12 = s12.replace(old_zbm_p2, '''if (is_black_stalemate(tk.k0, tk.w1, tk.w2, q, b1, b2, occ0)) {
                            lZC++;
                            #pragma omp critical
                            cerr << "STEP12_ZBM_P2 z=" << sq_name(z) << " r=" << sq_name(ra_sq) << sq_name(rh_sq)
                                 << " k0=" << sq_name(tk.k0) << " w=(" << sq_name(tk.w1) << "," << sq_name(tk.w2)
                                 << ") Q=" << sq_name(q_sqs[q]) << " BN=(" << sq_name(bn_sqs[b1]) << "," << sq_name(bn_sqs[b2]) << ")\\n";
                        }''', 1)

old_zbm_f = 'if (is_black_stalemate(fr.k0, fr.w1, fr.w2, q, b1, b2, occ)) zbm_cut++;'
assert old_zbm_f in s12
s12 = s12.replace(old_zbm_f, '''if (is_black_stalemate(fr.k0, fr.w1, fr.w2, q, b1, b2, occ)) {
                        zbm_cut++;
                        cerr << "STEP12_ZBM_FRZ z=" << sq_name(z) << " r=" << sq_name(ra_sq) << sq_name(rh_sq)
                             << " k0=" << sq_name(fr.k0) << " w=(" << sq_name(fr.w1) << "," << sq_name(fr.w2)
                             << ") Q=" << sq_name(q_sqs[q]) << " BN=(" << sq_name(bn_sqs[b1]) << "," << sq_name(bn_sqs[b2]) << ")\\n";
                    }''', 1)

(DST / "probe_step12.cpp").write_text(s12)

# ==============================================================================
# PROBE 2: Hardened Stage 1.3 + Stage 1.4 (`exact_stage13_14_airtight.cpp`)
# Patches:
#   A. Forbid ALL White knight ghost-teleportation into r78 (lines 452, 574, 578, 914, 971, 1054, 1055)
#      AND log whenever the original code WOULD have accepted a move to r78!
#   B. Fix Stage 1.4 hbw (lines 791-793):
#      - Do NOT blindly set hbw=true on OFF_ALL without calling r78ctx.check_r78(..., fb, ...)!
#      - Use `blk` (not `occ`) in p1_rays and b_rays so sliders NEVER cross T!
#      - Log exact witnesses where OFF_ALL or ray-cross-T fails!
#   C. Audit Stage 1.3:
#      - ku_fixed_4 (lines 398-420): forbid kt in r78 and nv in r78 (log if original used them!)
#      - wn_on_rhome (line 362): forbid p1 sliding past forbid_land!
#      - bn_on_rhome (line 436): verify post-homing is NOT stalemate!
#      - Dump u1 g6 WN@h8 zwm_s13 witness!
#   D. Fix broken `exact_cut_bfs` line 1041-1047 `addB(nd.st)`!
# ==============================================================================
s134 = (SRC / "exact_stage13_14_airtight.cpp").read_text()

# Patch C1: has_r16_move line 362 - don't slide past forbid_land!
old_362 = 'if (q<OFF_P1) for(int d=0;d<nd1;++d) if(!p1_rays[q][d].empty()){int ns=p1_rays[q][d][0]; if(!(occ&(1ULL<<ns))){if(!(forbid_land&(1ULL<<ns)))return true; if(p1_rays[q][d].size()>1&&!(occ&(1ULL<<p1_rays[q][d][1])))return true;}}'
assert old_362 in s134
new_362 = 'if (q<OFF_P1) for(int d=0;d<nd1;++d) if(!p1_rays[q][d].empty()){int ns=p1_rays[q][d][0]; if(!((occ|forbid_land)&(1ULL<<ns)))return true;}'
s134 = s134.replace(old_362, new_362, 1)

# Patch C2: ku_fixed_4 - log if kt or nv is in r78 and forbid them unless verified empty
old_ku = '''                                        uint64_t ok_w = gw & ~(w_occ_64 | b_occ | rhm_b | (1ULL<<kt) | knight_bb(kt) | (1ULL<<tk.k) | knight_bb(tk.k));'''
assert old_ku in s134
new_ku = '''                                        if (r78 & (1ULL<<kt)) {
                                            #pragma omp critical
                                            cerr << "S13_KU4_KT_IN_R78 z=" << sq_name(z) << " u=" << u_tag << " k=" << sq_name(tk.k) << " kt=" << sq_name(kt)
                                                 << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ")\\n";
                                            continue;
                                        }
                                        uint64_t ok_w = (gw & ~r78) & ~(w_occ_64 | b_occ | rhm_b | (1ULL<<kt) | knight_bb(kt) | (1ULL<<tk.k) | knight_bb(tk.k));'''
s134 = s134.replace(old_ku, new_ku, 1)

# Patch C3: bn_on_rhome line 435 - check post-homing non-stalemate!
old_435 = '''                        if (found_ply < 0 && bn_on_rhome && !(occ & rex_b)) {
                            found_ply = 2;
                        }'''
assert old_435 in s134
new_435 = '''                        if (found_ply < 0 && bn_on_rhome && !(occ & rex_b)) {
                            int nb1 = (b1<OFF_BN && bn_sqs[b1]==r_home) ? bn_id[r_exit] : b1;
                            int nb2 = (!one_bn && b2<OFF_BN && bn_sqs[b2]==r_home) ? bn_id[r_exit] : b2;
                            uint64_t nb_occ = (b_occ & ~rhm_b) | rex_b;
                            if (check_b_wait(q, bi, nb1, nb2, w_occ_64, obs0 | nb_occ | rhm_b, 0) != 1) found_ply = 2;
                            else {
                                #pragma omp critical
                                cerr << "S13_BN_RHOME_POST_STALEMATE z=" << sq_name(z) << " u=" << u_tag << " wing=" << wing
                                     << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ")\\n";
                            }
                        }'''
s134 = s134.replace(old_435, new_435, 1)

# Patch A1: Stage 1.3 Fast-Path B line 452 - exclude r78 from w_nbs!
old_452 = 'uint64_t w_nbs = (knight_bb(tk.w0)|(tk.w0p>=0?knight_bb(tk.w0p):0)) & tk.gw_eff & ~(w_occ_64 | rhm_b | rex_b);'
assert old_452 in s134
s134 = s134.replace(old_452, 'uint64_t w_nbs = (knight_bb(tk.w0)|(tk.w0p>=0?knight_bb(tk.w0p):0)) & (tk.gw_eff & ~r78) & ~(w_occ_64 | rhm_b | rex_b);', 1)

# Patch A2: Stage 1.3 run_s13_bfs lines 572, 576 - exclude r78 from White knight destinations!
old_572 = 'uint64_t n0 = knight_bb(nd.cw0) & tk.gw_eff & ~(nd.cw1>=0?(1ULL<<nd.cw1):0);'
old_576 = 'uint64_t n2 = knight_bb(nd.cw1) & tk.gw_eff & ~(1ULL<<nd.cw0);'
assert old_572 in s134 and old_576 in s134
s134 = s134.replace(old_572, 'uint64_t n0 = knight_bb(nd.cw0) & (tk.gw_eff & ~r78) & ~(nd.cw1>=0?(1ULL<<nd.cw1):0);', 1)
s134 = s134.replace(old_576, 'uint64_t n2 = knight_bb(nd.cw1) & (tk.gw_eff & ~r78) & ~(1ULL<<nd.cw0);', 1)

# Patch C4: dump zwm_s13 witness
old_zw13 = 'if (oth_can_lock) lZW++;'
assert old_zw13 in s134
s134 = s134.replace(old_zw13, '''if (oth_can_lock) {
                                            lZW++;
                                            #pragma omp critical
                                            cerr << "S13_ZWM z=" << sq_name(z) << " u=" << u_tag << " trap=" << trap_sq << " wnt=" << wn_trapped
                                                 << " wing=" << wing << " oth=" << other_r_sq << " k=" << sq_name(tk.k)
                                                 << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-")
                                                 << ") q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"OFF") << " b=" << (has_b&&bi<OFF_B?sq_name(b_sqs[bi]):"OFF")
                                                 << " bn=(" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"OFF") << "," << (!one_bn&&b2<OFF_BN?sq_name(bn_sqs[b2]):"OFF") << ")\\n";
                                        }''', 1)

# Patch B: Stage 1.4 hbw (lines 791-795): check OFF_ALL with r78ctx AND use blk for p1_rays/b_rays!
old_791 = '''                            uint64_t occ=qbo|nb, blk=occ|fb; bool hbw=(q==OFF_P1&&(!has_b||bi==OFF_B)&&b1==OFF_BN&&b2==OFF_BN);
                            if(!hbw&&q<OFF_P1)for(int d=0;d<nd1&&!hbw;++d)for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(fb&(1ULL<<ns))){hbw=true;break;}}
                            if(!hbw&&has_b&&bi<OFF_B)for(int d=0;d<4&&!hbw;++d)for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;if(!(fb&(1ULL<<ns))){hbw=true;break;}}
                            if(!hbw&&b1<OFF_BN)for(int nb1:n_adj[b1])if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                            if(!hbw&&!one_bn&&b2<OFF_BN)for(int nb2:n_adj[b2])if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}'''
assert old_791 in s134
new_791 = '''                            uint64_t occ=qbo|nb, blk=occ|fb;
                            bool all_off = (q==OFF_P1&&(!has_b||bi==OFF_B)&&b1==OFF_BN&&b2==OFF_BN);
                            bool hbw = false;
                            if(!hbw&&q<OFF_P1)for(int d=0;d<nd1&&!hbw;++d)for(int ns:p1_rays[q][d]){if(blk&(1ULL<<ns))break;hbw=true;break;}
                            if(!hbw&&has_b&&bi<OFF_B)for(int d=0;d<4&&!hbw;++d)for(int ns:b_rays[bi][d]){if(blk&(1ULL<<ns))break;hbw=true;break;}
                            if(!hbw&&b1<OFF_BN)for(int nb1:n_adj[b1])if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                            if(!hbw&&!one_bn&&b2<OFF_BN)for(int nb2:n_adj[b2])if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                            if(!hbw && all_off) {
                                uint64_t w64 = (1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0);
                                int n_off = (b1==OFF_BN?1:0) + ((!one_bn&&b2==OFF_BN)?1:0);
                                int rc_off = r78ctx.check_r78(tk.k, w64, occ, fb & r16, -1, -1, -1, -1, true, has_b, n_off, false);
                                if (rc_off == 0) hbw = true;
                                else {
                                    #pragma omp critical
                                    {
                                        static int ocnt = 0;
                                        if (ocnt < 10) {
                                            ocnt++;
                                            cerr << "S14_OFF_ALL_FAIL #" << ocnt << " z=" << sq_name(z) << " u=" << u_tag
                                                 << " trap=" << trap_sq << " wnt=" << wn_trapped << " k=" << sq_name(tk.k)
                                                 << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-")
                                                 << ") v=" << sq_name(v_wait) << " rc_off=" << rc_off << " T=0x" << hex << T << dec << "\\n";
                                        }
                                    }
                                }
                            }'''
s134 = s134.replace(old_791, new_791, 1)

# Patch A3: Stage 1.4 exact_esc (line 914) - forbid tk.all_w stepping into r78!
old_914 = 'if (!(b_occ & ((1ULL<<tk.all_w[wi].second)&r16))) { uint64_t hk=hkey(s,(int)wi+2,0); if(vis.insert(hk).second) nxt.push_back({s,(int)wi+2,0}); }'
assert old_914 in s134
new_914 = 'if (!(r78 & (1ULL<<tk.all_w[wi].second)) && !(b_occ & (1ULL<<tk.all_w[wi].second))) { uint64_t hk=hkey(s,(int)wi+2,0); if(vis.insert(hk).second) nxt.push_back({s,(int)wi+2,0}); }'
s134 = s134.replace(old_914, new_914, 1)

# Patch A4: Stage 1.4 rdy_nbs (line 971) - forbid dst in r78!
old_971 = '''                                uint64_t db = (1ULL<<dst)&r16;
                                if (!(b_occ & db)) {'''
assert old_971 in s134
new_971 = '''                                if (r78 & (1ULL<<dst)) continue;
                                uint64_t db = 1ULL<<dst;
                                if (!(b_occ & db)) {'''
s134 = s134.replace(old_971, new_971, 1)

# Patch D + A5: Stage 1.4 exact_cut_bfs (lines 1041-1055) - remove broken addB(nd.st) AND forbid r78 WN destinations!
old_1040 = '''                                                else {
                                                    for (auto &[wh, dst, rti] : rdy_nbs) {
                                                        uint64_t db = (1ULL<<dst)&r16;
                                                        if (!(cb_occ & db) && r78ctx.check_r78(cp.k, cw64, cocc, db, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                                               cq==OFF_P1, has_b&&cbi==OFF_B, n_off, false) == 0) {
                                                            addB(nd.st); break;
                                                        }
                                                    }
                                                }'''
assert old_1040 in s134
s134 = s134.replace(old_1040, '', 1)

old_1053 = '''                                            uint64_t n0=knight_bb(nd.c0)&cp.gw_eff&~(nd.c1>=0?(1ULL<<nd.c1):0);
                                            while(n0){int v=__builtin_ctzll(n0);n0&=n0-1;if((cb_occ|(nd.rph?rsq:0))&((1ULL<<v)&r16))continue;CN nn{nd.st,(int8_t)v,nd.c1,nd.rph,0};if(vis.insert(hkey(nn)).second)nxt.push_back(nn);}
                                            if(nd.c1>=0){uint64_t n2=knight_bb(nd.c1)&cp.gw_eff&~(1ULL<<nd.c0);while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;if((cb_occ|(nd.rph?rsq:0))&((1ULL<<v)&r16))continue;CN nn{nd.st,nd.c0,(int8_t)v,nd.rph,0};if(vis.insert(hkey(nn)).second)nxt.push_back(nn);}}'''
assert old_1053 in s134
new_1053 = '''                                            uint64_t n0=knight_bb(nd.c0)&(cp.gw_eff&~r78)&~(nd.c1>=0?(1ULL<<nd.c1):0);
                                            while(n0){int v=__builtin_ctzll(n0);n0&=n0-1;if((cb_occ|(nd.rph?rsq:0))&(1ULL<<v))continue;CN nn{nd.st,(int8_t)v,nd.c1,nd.rph,0};if(vis.insert(hkey(nn)).second)nxt.push_back(nn);}
                                            if(nd.c1>=0){uint64_t n2=knight_bb(nd.c1)&(cp.gw_eff&~r78)&~(1ULL<<nd.c0);while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;if((cb_occ|(nd.rph?rsq:0))&(1ULL<<v))continue;CN nn{nd.st,nd.c0,(int8_t)v,nd.rph,0};if(vis.insert(hkey(nn)).second)nxt.push_back(nn);}}'''
s134 = s134.replace(old_1053, new_1053, 1)

# Log first few unr_vac / unr_cut / unr_s13 witnesses if any appear!
s134 = s134.replace('if (e1 < 0 || e2 < 0) { lUV++; }', '''if (e1 < 0 || e2 < 0) {
                        lUV++;
                        #pragma omp critical
                        { static int uvc = 0; if (uvc < 8) { uvc++; cerr << "S14_NEW_UNR_VAC #" << uvc << " z=" << sq_name(z) << " u=" << u_tag << " trap=" << trap_sq << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ") st0=" << st0 << " e1=" << e1 << " e2=" << e2 << "\\n"; } }
                    }''', 1)
s134 = s134.replace('else lUC++;', '''else {
                                lUC++;
                                #pragma omp critical
                                { static int ucc = 0; if (ucc < 8) { ucc++; cerr << "S14_NEW_UNR_CUT #" << ucc << " z=" << sq_name(z) << " u=" << u_tag << " trap=" << trap_sq << " k=" << sq_name(cp.k) << " w=(" << sq_name(cp.a) << "," << (cp.b>=0?sq_name(cp.b):"-") << ") q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"OFF") << " bn=(" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"OFF") << "," << (!one_bn&&b2<OFF_BN?sq_name(bn_sqs[b2]):"OFF") << ")\\n"; } }
                            }''', 1)

(DST / "probe_s134.cpp").write_text(s134)

# ==============================================================================
# PROBE 3: Hardened a5/h5 (`exact_ah5_complete.cpp`)
# Patches:
#   A. Forbid ALL White knight ghost-teleportation into r78 (lines 471, 514, 516, 762, 815, 888, 908, 909)
#   B. Fix Stage 1.4 hbw (lines 688-689): call r78c.check on OFF_ALL AND use blk on p1_rays!
#   C. Check mutual knight-path collision on lines 646-652!
#   D. Fix Stage 1.3 Fast-Path A `forb=0 -> rhm_b`, Fast-Path `has_r16` no slide past `forb`,
#      Fast-Path `bn_rh` post-homing non-stalemate, AND dump ALL zwm_s13 & zwm_vac!
#   E. Mode 4: compute 1-player reachable component vis1 and check if visW/visB miss ANY state in vis1!
# ==============================================================================
ah5 = (SRC / "exact_ah5_complete.cpp").read_text()

# Patch E: Mode 4 vis1 vs visW/visB!
old_m4 = '''        // On Mode 4, visW & visB ARE the exact 100% complete 2-player reachable component of s_hub under l_tag!
        return {maxW, maxB, 0, 0, 0};'''
assert old_m4 in ah5
new_m4 = '''        vector<uint8_t> vis1(FULL, 0);
        {
            queue<uint32_t> q; vis1[home_u]=1; q.push(home_u);
            while(!q.empty()){
                uint32_t st=q.front(); q.pop();
                int w=st/U_TOT; uint32_t u=st-w*U_TOT; int ra=w/NRH, rh=w%NRH;
                uint64_t t=u; int pi=t%S_R8; t/=S_R8; int r8=t%NR8; t/=NR8; int rh8=t;
                auto[b1,b2]=p2bb[pi];
                uint64_t b_occ=(1ULL<<rh8_dom[rh8])|(1ULL<<r8_sqs[r8])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|b_occ;
                uint32_t wo=w*U_TOT; auto tp=[&](uint32_t ns){if(!vis1[ns]){vis1[ns]=1;q.push(ns);}};
                if(!(occ&(1ULL<<rh8_dom[1-rh8])))tp(wo+encU(1-rh8,r8,pi));
                for(int d=0;d<4;++d)for(int ns:r8_rays[r8][d]){if(occ&(1ULL<<ns))break;tp(wo+encU(rh8,r8_id[ns],pi));}
                for(int nb1:n_adj[b1])if(!(occ&(1ULL<<bn_sqs[nb1])))tp(wo+encU(rh8,r8,bb2p[nb1][b2]));
                for(int nb2:n_adj[b2])if(!(occ&(1ULL<<bn_sqs[nb2])))tp(wo+encU(rh8,r8,bb2p[b1][nb2]));
                for(int nra=0;nra<NRA;++nra){if(nra==ra)continue;int s1=ra_dom[ra],s2=ra_dom[nra];if(s1!=0&&s2!=0)continue;if(!(b_occ&(1ULL<<s2)))tp((nra*NRH+rh)*U_TOT+u);}
                for(int nrh=0;nrh<NRH;++nrh){if(nrh==rh)continue;if(!(b_occ&(1ULL<<rh_dom[nrh])))tp((ra*NRH+nrh)*U_TOT+u);}
            }
        }
        uint64_t c1=0, mW=0, mB=0, mWhw=0, mBhw=0;
        for(uint64_t st=0;st<FULL;++st){
            if(!vis1[st])continue; c1++;
            if(!visW[st])mW++; if(!visB[st])mB++;
            int w=st/U_TOT; uint32_t u=st-w*U_TOT; int ra=w/NRH, rh=w%NRH;
            uint64_t t=u; int pi=t%S_R8; t/=S_R8; int r8=t%NR8; t/=NR8; int rh8=t;
            auto[b1,b2]=p2bb[pi];
            uint64_t b_occ=(1ULL<<rh8_dom[rh8])|(1ULL<<r8_sqs[r8])|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
            bool hw=false;
            for(int nra=0;nra<NRA;++nra){if(nra==ra)continue;int s1=ra_dom[ra],s2=ra_dom[nra];if(s1!=0&&s2!=0)continue;if(!(b_occ&(1ULL<<s2)))hw=true;}
            for(int nrh=0;nrh<NRH;++nrh){if(nrh==rh)continue;if(!(b_occ&(1ULL<<rh_dom[nrh])))hw=true;}
            if(!visW[st] && hw) mWhw++;
            if(!visB[st] && hw) mBhw++;
        }
        cerr << "MODE4_CONN z=" << sq_name(z) << " e=" << e_mask << " l=" << l_tag
             << " | vis1=" << c1 << " mW=" << mW << "(hw=" << mWhw << ") mB=" << mB << "(hw=" << mBhw
             << ") maxW=" << maxW << " maxB=" << maxB << "\\n";
        return {maxW, maxB, mWhw, mBhw, mW};'''
ah5 = ah5.replace(old_m4, new_m4, 1)

# Patch D1: Stage 1.3 has_r16 no slide past forb, Fast-Path A forb=rhm_b, Fast-Path bn_rh post-stalemate!
old_ah5_440 = 'if(q<OFF_P1)for(int d=0;d<4;++d)if(!p1_rays[q][d].empty()){int ns=p1_rays[q][d][0];if(!(occ&(1ULL<<ns))){if(!(forb&(1ULL<<ns)))return true;if(p1_rays[q][d].size()>1&&!(occ&(1ULL<<p1_rays[q][d][1])))return true;}}'
assert old_ah5_440 in ah5
ah5 = ah5.replace(old_ah5_440, 'if(q<OFF_P1)for(int d=0;d<4;++d)if(!p1_rays[q][d].empty()){int ns=p1_rays[q][d][0];if(!((occ|forb)&(1ULL<<ns)))return true;}', 1)

old_ah5_465 = 'auto tv=[&](int nq,int nb1,int nb2,uint64_t nbo){if(has_r16(nq,nb1,nb2,(nw64&r16)|nbo,0))fp=4;};'
assert old_ah5_465 in ah5
ah5 = ah5.replace(old_ah5_465, 'auto tv=[&](int nq,int nb1,int nb2,uint64_t nbo){if(has_r16(nq,nb1,nb2,(nw64&r16)|nbo,rhm_b))fp=4;};', 1)

old_ah5_462 = 'if (fp < 0 && bn_rh && !(occ & rex_b)) fp = 2;'
assert old_ah5_462 in ah5
ah5 = ah5.replace(old_ah5_462, '''if (fp < 0 && bn_rh && !(occ & rex_b)) {
                        int nb1 = (b1<OFF_BN && bn_sqs[b1]==r_home) ? bn_id[r_exit] : b1;
                        int nb2 = (!one_bn && b2<OFF_BN && bn_sqs[b2]==r_home) ? bn_id[r_exit] : b2;
                        uint64_t nbo = (bo & ~rhm_b) | rex_b;
                        if (chk_bw(q, nb1, nb2, w64, obs0 | nbo | rhm_b, 0) != 1) fp = 2;
                    }''', 1)

# Patch A1-A2 in ah5 Stage 1.3: forbid r78 in Fast-Path B & run_s13_bfs!
old_ah5_471 = 'uint64_t wnbs=(knight_bb(w0)|(w0p>=0?knight_bb(w0p):0))&gw&~(w64|rhm_b|rex_b);'
old_ah5_513 = 'int wc=0; uint64_t n0=knight_bb(nd.c0)&gw&~(nd.c1>=0?(1ULL<<nd.c1):0); bool i0=(imp_z&(1ULL<<nd.c0))!=0;'
old_ah5_515 = 'if(nd.c1>=0){uint64_t n2=knight_bb(nd.c1)&gw&~(1ULL<<nd.c0); bool i1=(imp_z&(1ULL<<nd.c1))!=0;'
assert old_ah5_471 in ah5 and old_ah5_513 in ah5 and old_ah5_515 in ah5
ah5 = ah5.replace(old_ah5_471, 'uint64_t wnbs=(knight_bb(w0)|(w0p>=0?knight_bb(w0p):0))&(gw&~r78)&~(w64|rhm_b|rex_b);', 1)
ah5 = ah5.replace(old_ah5_513, 'int wc=0; uint64_t n0=knight_bb(nd.c0)&(gw&~r78)&~(nd.c1>=0?(1ULL<<nd.c1):0); bool i0=(imp_z&(1ULL<<nd.c0))!=0;', 1)
ah5 = ah5.replace(old_ah5_515, 'if(nd.c1>=0){uint64_t n2=knight_bb(nd.c1)&(gw&~r78)&~(1ULL<<nd.c0); bool i1=(imp_z&(1ULL<<nd.c1))!=0;', 1)

# Patch D2: dump ALL zwm_s13 and zwm_vac in ah5!
old_ah5_zw13 = 'if (oth_can_lock) lZW++;'
assert old_ah5_zw13 in ah5
ah5 = ah5.replace(old_ah5_zw13, '''if (oth_can_lock) {
                                        lZW++;
                                        #pragma omp critical
                                        { static int zc13 = 0; if (zc13 < 10) { zc13++; cerr << "AH5_ZWM_S13 #" << zc13 << " z=" << sq_name(z) << " e=" << e_mask << " m=" << mode << " lock8=" << lock_oth_r8 << " wing=" << wing << " rc=" << r_cur << " oth=" << other_r_sq << " w=(" << sq_name(w0) << "," << (w0p>=0?sq_name(w0p):"-") << ") q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"OFF") << " bn=(" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"OFF") << "," << (!one_bn&&b2<OFF_BN?sq_name(bn_sqs[b2]):"OFF") << ")\\n"; } }
                                    }''', 1)

old_ah5_zwv = 'if (e1 < 0 || e2 < 0) lZWV++;'
assert old_ah5_zwv in ah5
ah5 = ah5.replace(old_ah5_zwv, '''if (e1 < 0 || e2 < 0) {
                            lZWV++;
                            #pragma omp critical
                            { static int zcv = 0; if (zcv < 10) { zcv++; int pi=st0%NPP, q=st0/NPP; auto[b1,b2]=p2bb[pi]; cerr << "AH5_ZWM_VAC #" << zcv << " z=" << sq_name(z) << " e=" << e_mask << " m=" << mode << " lock8=" << lock_oth_r8 << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ") e1=" << e1 << " e2=" << e2 << " q=" << (q<OFF_P1?sq_name(p1_sqs[q]):"OFF") << " bn=(" << (b1<OFF_BN?sq_name(bn_sqs[b1]):"OFF") << "," << (!one_bn&&b2<OFF_BN?sq_name(bn_sqs[b2]):"OFF") << ")\\n"; } }
                        }''', 1)

# Patch C: check mutual knight-path collision on line 652!
old_ah5_652 = 'uint64_t T = (pi1[w0]|pi2[w0p]) & ~((1ULL<<w0)|(1ULL<<w0p));'
assert old_ah5_652 in ah5
new_ah5_652 = '''if (w0 != goal1 && w0p != goal2 && (pi1[w0] & (1ULL<<w0p)) && (pi2[w0p] & (1ULL<<w0))) {
                cerr << "AH5_MUTUAL_PATH_COLLISION z=" << sq_name(z) << " e=" << e_mask << " m=" << mode
                     << " w0=" << sq_name(w0) << " w0p=" << sq_name(w0p) << " g1=" << sq_name(goal1) << " g2=" << sq_name(goal2) << "\\n";
            }
            uint64_t T = (pi1[w0]|pi2[w0p]) & ~((1ULL<<w0)|(1ULL<<w0p));'''
ah5 = ah5.replace(old_ah5_652, new_ah5_652, 1)

# Patch B: Stage 1.4 hbw (lines 688-689): OFF_ALL check via r78c AND blk on p1_rays!
old_ah5_688 = '''                        uint64_t occ=qo|nb, blk=occ|fb; bool hbw=(q==OFF_P1&&b1==OFF_BN&&b2==OFF_BN);
                        if(!hbw&&q<OFF_P1)for(int d=0;d<4&&!hbw;++d)for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(fb&(1ULL<<ns))){hbw=true;break;}}
                        if(!hbw&&b1<OFF_BN)for(int nb1:n_adj[b1])if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                        if(!hbw&&!one_bn&&b2<OFF_BN)for(int nb2:n_adj[b2])if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}'''
assert old_ah5_688 in ah5
new_ah5_688 = '''                        uint64_t occ=qo|nb, blk=occ|fb;
                        bool all_off = (q==OFF_P1&&b1==OFF_BN&&b2==OFF_BN);
                        bool hbw = false;
                        if(!hbw&&q<OFF_P1)for(int d=0;d<4&&!hbw;++d)for(int ns:p1_rays[q][d]){if(blk&(1ULL<<ns))break;hbw=true;break;}
                        if(!hbw&&b1<OFF_BN)for(int nb1:n_adj[b1])if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                        if(!hbw&&!one_bn&&b2<OFF_BN)for(int nb2:n_adj[b2])if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                        if(!hbw && all_off) {
                            uint64_t w64 = (1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0);
                            int no = (b1==OFF_BN?1:0) + ((!one_bn&&b2==OFF_BN)?1:0);
                            int rc_off = r78c.check(w64, occ, fb & r16, -1, -1, -1, true, no, false);
                            if (rc_off == 0) hbw = true;
                            else {
                                #pragma omp critical
                                { static int aoc = 0; if (aoc < 10) { aoc++; cerr << "AH5_OFF_ALL_FAIL #" << aoc << " z=" << sq_name(z) << " e=" << e_mask << " m=" << mode << " lock8=" << lock_oth_r8 << " w=(" << sq_name(tk.w0) << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ") v=" << sq_name(v_wait) << " rc=" << rc_off << "\\n"; } }
                            }
                        }'''
ah5 = ah5.replace(old_ah5_688, new_ah5_688, 1)

# Patch A3-A6 in ah5 Stage 1.4: forbid r78 WN destinations!
old_ah5_762 = 'for(size_t wi=0;wi<tk.aw.size();++wi)if(!(bo&((1ULL<<tk.aw[wi].second)&r16))&&vis.insert(hk(s,(int)wi+nre+1,0)).second)nx.push_back({s,(int)wi+nre+1,0});'
assert old_ah5_762 in ah5
ah5 = ah5.replace(old_ah5_762, 'for(size_t wi=0;wi<tk.aw.size();++wi)if(!(r78&(1ULL<<tk.aw[wi].second))&&!(bo&(1ULL<<tk.aw[wi].second))&&vis.insert(hk(s,(int)wi+nre+1,0)).second)nx.push_back({s,(int)wi+nre+1,0});', 1)

old_ah5_815 = '''                        uint64_t db=(1ULL<<dst)&r16;
                        if(!(bo&db)){'''
assert old_ah5_815 in ah5
ah5 = ah5.replace(old_ah5_815, '''                        if(r78&(1ULL<<dst)) continue;
                        uint64_t db=1ULL<<dst;
                        if(!(bo&db)){''', 1)

old_ah5_888 = 'uint64_t n2s = knight_bb(coth) & gw_eff & ~((1ULL<<dst) | cbo);'
assert old_ah5_888 in ah5
ah5 = ah5.replace(old_ah5_888, 'uint64_t n2s = knight_bb(coth) & (gw_eff & ~r78) & ~((1ULL<<dst) | cbo);', 1)

old_ah5_907 = '''                                        uint64_t n0=knight_bb(nd.c0)&gw_eff&~(nd.c1>=0?(1ULL<<nd.c1):0);
                                        while(n0){int v=__builtin_ctzll(n0);n0&=n0-1;if((cbo|rblk)&((1ULL<<v)&r16))continue;CN nn{nd.st,(int8_t)v,nd.c1,nd.rph,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}
                                        if(nd.c1>=0){uint64_t n2=knight_bb(nd.c1)&gw_eff&~(1ULL<<nd.c0);while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;if((cbo|rblk)&((1ULL<<v)&r16))continue;CN nn{nd.st,nd.c0,(int8_t)v,nd.rph,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}}'''
assert old_ah5_907 in ah5
new_ah5_907 = '''                                        uint64_t n0=knight_bb(nd.c0)&(gw_eff&~r78)&~(nd.c1>=0?(1ULL<<nd.c1):0);
                                        while(n0){int v=__builtin_ctzll(n0);n0&=n0-1;if((cbo|rblk)&(1ULL<<v))continue;CN nn{nd.st,(int8_t)v,nd.c1,nd.rph,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}
                                        if(nd.c1>=0){uint64_t n2=knight_bb(nd.c1)&(gw_eff&~r78)&~(1ULL<<nd.c0);while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;if((cbo|rblk)&(1ULL<<v))continue;CN nn{nd.st,nd.c0,(int8_t)v,nd.rph,0};if(vis.insert(hk(nn)).second)nx.push_back(nn);}}'''
ah5 = ah5.replace(old_ah5_907, new_ah5_907, 1)

(DST / "probe_ah5.cpp").write_text(ah5)
print("Successfully generated probe_step12.cpp, probe_s134.cpp, probe_ah5.cpp!")
