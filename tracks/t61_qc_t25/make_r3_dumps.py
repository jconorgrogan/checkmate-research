#!/usr/bin/env python3
"""
Audit ALL zwm & zbm states in exact_stage1_step12_airtight, exact_stage13_14_airtight,
and exact_ah5_complete, PLUS inspect ALL 78 eval_exit hits in exact_ah5_complete!
"""
from pathlib import Path

SRC_DIR = Path("/Users/computer/checkmate-work/tracks/t25_fide32_diam")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

# 1) Instrument exact_stage1_step12_airtight.cpp to dump EVERY zbm and zwm state!
s12 = (SRC_DIR / "exact_stage1_step12_airtight.cpp").read_text()
s12 = s12.replace(
    "assert(tk.k0 != 53 && tk.k0 != 50); // Never zbm on f7/c7 (2-ply walk-back targets!)\n                            lZC++;",
    "assert(tk.k0 != 53 && tk.k0 != 50); lZC++; cerr << \"[S12_ZBM_CUT] z=\" << z << \" ra=\" << ra_sq << \" rh=\" << rh_sq << \" k=\" << tk.k0 << \" w1=\" << tk.w1 << \" w2=\" << tk.w2 << \" q=\" << q_sqs[q] << \" b1=\" << bn_sqs[b1] << \" b2=\" << bn_sqs[b2] << \"\\n\";", 1
)
s12 = s12.replace(
    "assert(fr.k0 != 53 && fr.k0 != 50); // Never zbm on f7/c7 (2-ply walk-back targets!)\n                        zbm_cut++;",
    "assert(fr.k0 != 53 && fr.k0 != 50); zbm_cut++; cerr << \"[S12_ZBM_FRZ] z=\" << z << \" ra=\" << ra_sq << \" rh=\" << rh_sq << \" k=\" << fr.k0 << \" w1=\" << fr.w1 << \" w2=\" << fr.w2 << \" q=\" << q_sqs[q] << \" b1=\" << bn_sqs[b1] << \" b2=\" << bn_sqs[b2] << \"\\n\";", 1
)
s12 = s12.replace(
    "if (f1 == 9999 || f2 == 9999) zwm_cut++;",
    "if (f1 == 9999 || f2 == 9999) { zwm_cut++; int lml = (f1==9999&&f2==9999)?0:(f1==9999?1:2); cerr << \"[S12_ZWM] z=\" << z << \" ra=\" << ra_sq << \" rh=\" << rh_sq << \" lm=\" << lml << \" k=\" << fr.k0 << \" w1=\" << fr.w1 << \" w2=\" << fr.w2 << \" q=\" << q_sqs[q] << \" b1=\" << bn_sqs[b1] << \" b2=\" << bn_sqs[b2] << \"\\n\"; }", 1
)
s12 = s12.replace(
    "if (f1 == 9999) zwm_cut++;",
    "if (f1 == 9999) { zwm_cut++; cerr << \"[S12_ZWM] z=\" << z << \" ra=\" << ra_sq << \" rh=\" << rh_sq << \" lm=1 k=\" << fr.k0 << \" w1=\" << fr.w1 << \" w2=\" << fr.w2 << \" q=\" << q_sqs[q] << \" b1=\" << bn_sqs[b1] << \" b2=\" << bn_sqs[b2] << \"\\n\"; }", 1
)
s12 = s12.replace(
    "if (f2 == 9999) zwm_cut++;",
    "if (f2 == 9999) { zwm_cut++; cerr << \"[S12_ZWM] z=\" << z << \" ra=\" << ra_sq << \" rh=\" << rh_sq << \" lm=2 k=\" << fr.k0 << \" w1=\" << fr.w1 << \" w2=\" << fr.w2 << \" q=\" << q_sqs[q] << \" b1=\" << bn_sqs[b1] << \" b2=\" << bn_sqs[b2] << \"\\n\"; }", 1
)
s12 = s12.replace(
    "if (f1 == 9999 && f2 == 9999) zwm_cut++;",
    "if (f1 == 9999 && f2 == 9999) { zwm_cut++; cerr << \"[S12_ZWM] z=\" << z << \" ra=\" << ra_sq << \" rh=\" << rh_sq << \" lm=0 k=\" << fr.k0 << \" w1=\" << fr.w1 << \" w2=\" << fr.w2 << \" q=\" << q_sqs[q] << \" b1=\" << bn_sqs[b1] << \" b2=\" << bn_sqs[b2] << \"\\n\"; }", 1
)
(OUT_DIR / "r3_dump_s12.cpp").write_text(s12)

# 2) Instrument exact_ah5_complete.cpp to dump ALL 78 eval_exit hits + ALL zwm hits + ALL mixed_zbm hits!
ah = (SRC_DIR / "exact_ah5_complete.cpp").read_text()
ah = ah.replace(
    "vector<int8_t> dist(NST);",
    "vector<int8_t> dist(NST); vector<uint8_t> from_ex(NST, 0);", 1
)
ah = ah.replace(
    "memset(dist.data(),-1,NST);",
    "memset(dist.data(),-1,NST); memset(from_ex.data(),0,NST);", 1
)
ah = ah.replace(
    "else { dist[bix+pi] = (int8_t)worst_pl; d = max(d, worst_pl); reached++; }",
    "else { dist[bix+pi] = (int8_t)worst_pl; from_ex[bix+pi] = 1; d = max(d, worst_pl); reached++; cerr << \"[AH5_EXIT] z=\" << z << \" e=\" << e_mask << \" m=\" << mode << \" lock=\" << lock_oth_r8 << \" w=(\" << sq_name(tk.w0) << \",\" << (tk.w0p>=0?sq_name(tk.w0p):\"-\") << \") vw=\" << sq_name(v_wait) << \" q=\" << (q<OFF_P1?sq_name(p1_sqs[q]):\"OFF\") << \" b1=\" << (b1<OFF_BN?sq_name(bn_sqs[b1]):\"OFF\") << \" b2=\" << (b2<OFF_BN?sq_name(bn_sqs[b2]):\"OFF\") << \" wpl=\" << worst_pl << \"\\n\"; }", 1
)
# Also log if chk_v1_st reads from_ex!
ah = ah.replace(
    "if(nd>=0&&nd<best)best=nd;",
    "if(nd>=0&&nd<best){best=nd;}"
)
# Dump all S13 & S14 zwm in AH5!
ah = ah.replace(
    "if (oth_can_lock) lZW++;",
    "if (oth_can_lock) { lZW++; cerr << \"[AH5_S13_ZWM] z=\" << z << \" e=\" << e_mask << \" m=\" << mode << \" lock=\" << lock_oth_r8 << \" wing=\" << wing << \" rcur=\" << r_cur << \" orsq=\" << other_r_sq << \" w0=\" << w0 << \" w0p=\" << w0p << \" q=\" << (q<OFF_P1?p1_sqs[q]:-1) << \" b1=\" << (b1<OFF_BN?bn_sqs[b1]:-1) << \" b2=\" << ((!one_bn&&b2<OFF_BN)?bn_sqs[b2]:-1) << \"\\n\"; }", 1
)
ah = ah.replace(
    "if (e1 < 0 || e2 < 0) lZWV++;",
    "if (e1 < 0 || e2 < 0) { lZWV++; int pi=st0%NPP, q=st0/NPP; auto[b1,b2]=p2bb[pi]; cerr << \"[AH5_S14_ZWM] z=\" << z << \" e=\" << e_mask << \" m=\" << mode << \" lock=\" << lock_oth_r8 << \" e1=\" << e1 << \" e2=\" << e2 << \" w0=\" << tk.w0 << \" w0p=\" << tk.w0p << \" q=\" << (q<OFF_P1?p1_sqs[q]:-1) << \" b1=\" << (b1<OFF_BN?bn_sqs[b1]:-1) << \" b2=\" << ((!one_bn&&b2<OFF_BN)?bn_sqs[b2]:-1) << \"\\n\"; }", 1
)
(OUT_DIR / "r3_dump_ah5.cpp").write_text(ah)
print("Wrote r3_dump_s12.cpp and r3_dump_ah5.cpp")
