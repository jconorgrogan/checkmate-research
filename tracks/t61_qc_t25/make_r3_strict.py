#!/usr/bin/env python3
"""
Round-3 Strict Soundness Test:
  1. Disables r16->r78 step inside check_r78 / R78Ah5::check whenever forbid_64 == r16 (for addB(nd.st)!).
  2. Fixes mixed-zbm classification at s13/cut failure sites (requires ALL placements to be zbm, i.e. !any_pass!).
  3. Tests whether ANY T-claimed case in exact_stage13_14_airtight or exact_ah5_complete breaks (unr > 0 or max_plies changes!),
     and dumps exact concrete failing states (both mixed_zbm AND r16->r78-dependent) for clean_chess.hpp witness verification!
"""
from pathlib import Path

SRC_DIR = Path("/Users/computer/checkmate-work/tracks/t25_fide32_diam")
OUT_DIR = Path("/Users/computer/checkmate-work/tracks/t61_qc_t25")

def make_strict_s134():
    src = (SRC_DIR / "exact_stage13_14_airtight.cpp").read_text()

    # Add out_any_pass + allow_r16_step to check_r78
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

    old_r16 = "if (r16_can_step_into_r78(q_sq, b_sq, bn1_sq, bn2_sq, occ_full, allow_forbid ? 0ULL : forbid_64)) return true;"
    new_r16 = "if (allow_r16_step && r16_can_step_into_r78(q_sq, b_sq, bn1_sq, bn2_sq, occ_full, allow_forbid ? 0ULL : forbid_64)) return true;"
    assert old_r16 in src
    src = src.replace(old_r16, new_r16, 1)

    old_ev = """        bool any_fail = false, any_non_zbm_fail = false;
        auto eval_pl = [&](int ra, int rh, int p1, int bi, int n1, int n2, uint64_t occ_r78) {
            if (has_move_in_placement(ra, rh, p1, bi, n1, n2, occ_r78, false)) return;"""
    new_ev = """        bool any_fail = false, any_non_zbm_fail = false, any_pass = false;
        auto eval_pl = [&](int ra, int rh, int p1, int bi, int n1, int n2, uint64_t occ_r78) {
            if (has_move_in_placement(ra, rh, p1, bi, n1, n2, occ_r78, false)) { any_pass = true; return; }"""
    assert old_ev in src
    src = src.replace(old_ev, new_ev, 1)

    old_ret = """        if (!any_fail) return 0;
        return any_non_zbm_fail ? 2 : 1;"""
    new_ret = """        if (out_any_pass) *out_any_pass = any_pass;
        if (!any_fail) return 0;
        return any_non_zbm_fail ? 2 : 1;"""
    assert old_ret in src
    src = src.replace(old_ret, new_ret, 1)

    # Fix BOTH addB(nd.st, 1) sites to pass allow_r16_step = false!
    s13_add = """if (r78ctx.check_r78(tk.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false) == 0) {
                                                    addB(nd.st, 1);
                                                }"""
    s13_add_new = """if (r78ctx.check_r78(tk.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false, nullptr, false) == 0) {
                                                    addB(nd.st, 1);
                                                }"""
    assert s13_add in src
    src = src.replace(s13_add, s13_add_new, 1)

    cut_add = """if (r78ctx.check_r78(cp.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false) == 0) addB(nd.st, 1);"""
    cut_add_new = """if (r78ctx.check_r78(cp.k, cw64, cocc, r16, q_sq, b_sq, bn1_sq, bn2_sq,
                                                                     cq==OFF_P1, has_b&&cbi==OFF_B, cn_off, false, nullptr, false) == 0) addB(nd.st, 1);"""
    assert cut_add in src
    src = src.replace(cut_add, cut_add_new, 1)

    # Fix BOTH mixed-zbm dismissal sites (require !ap, else count as UNR!)
    s13_z = """                        if (found_ply < 0) {
                            // Check if initial state st0 itself has ZERO legal non-checking Black moves on FULL 64-sq board!
                            if (check_b_wait(q, bi, b1, b2, w_occ_64, occ, 0) == 1) lZ++;
                            else lU++;
                        }"""
    s13_z_new = """                        if (found_ply < 0) {
                            bool ap = false;
                            int q_sq=(q<OFF_P1)?p1_sqs[q]:-1, b_sq=(has_b&&bi<OFF_B)?b_sqs[bi]:-1;
                            int bn1_sq=(b1<OFF_BN)?bn_sqs[b1]:-1, bn2_sq=(!one_bn&&b2<OFF_BN)?bn_sqs[b2]:-1;
                            int n_off=(b1==OFF_BN?1:0)+((!one_bn&&b2==OFF_BN)?1:0);
                            bool hr16 = has_r16_move(q, bi, b1, b2, occ, 0);
                            int rc0 = hr16 ? 0 : r78ctx.check_r78(tk.k, w_occ_64, occ, 0, q_sq, b_sq, bn1_sq, bn2_sq, q==OFF_P1, has_b&&bi==OFF_B, n_off, false, &ap);
                            if (rc0 == 1 && !ap) lZ++;
                            else lU++;
                        }"""
    assert s13_z in src
    src = src.replace(s13_z, s13_z_new, 1)

    cut_z = """                            if (!has_r16 && r78ctx.check_r78(cp.k, w_occ_64, occ0, 0, q_sq, b_sq, bn1_sq, bn2_sq,
                                                             q==OFF_P1, has_b&&bi==OFF_B, n_off, false) == 1) lZC++;
                            else lUC++;"""
    cut_z_new = """                            bool ap = false;
                            if (!has_r16 && r78ctx.check_r78(cp.k, w_occ_64, occ0, 0, q_sq, b_sq, bn1_sq, bn2_sq,
                                                             q==OFF_P1, has_b&&bi==OFF_B, n_off, false, &ap) == 1 && !ap) lZC++;
                            else lUC++;"""
    assert cut_z in src
    src = src.replace(cut_z, cut_z_new, 1)

    (OUT_DIR / "r3_strict_s134.cpp").write_text(src)
    print("Wrote r3_strict_s134.cpp")

def make_strict_ah5():
    src = (SRC_DIR / "exact_ah5_complete.cpp").read_text()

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

    # Fix BOTH addB(nd.st) calls to disallow r16->r78!
    assert "if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0) addB(nd.st);" in src
    src = src.replace(
        "if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0) addB(nd.st);",
        "if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false,nullptr,false)==0) addB(nd.st);", 1
    )
    assert "if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0)addB(nd.st);" in src
    src = src.replace(
        "if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false)==0)addB(nd.st);",
        "if(r78c.check(cw64,cocc,r16,qs,n1,n2,cq==OFF_P1,no,false,nullptr,false)==0)addB(nd.st);", 1
    )

    # Fix BOTH mixed-zbm dismissals!
    old_s13_z = "if (fp < 0) { if (chk_bw(q, b1, b2, w64, occ, 0) == 1) lZ++; else lU++; }"
    new_s13_z = "if (fp < 0) { bool ap=false; int qs=(q<OFF_P1)?p1_sqs[q]:-1,n1=(b1<OFF_BN)?bn_sqs[b1]:-1,n2=(!one_bn&&b2<OFF_BN)?bn_sqs[b2]:-1; int no=(b1==OFF_BN?1:0)+((!one_bn&&b2==OFF_BN)?1:0); int rc0=has_r16(q,b1,b2,occ,0)?0:r78c.check(w64,occ,0,qs,n1,n2,q==OFF_P1,no,false,&ap); if(rc0==1 && !ap) lZ++; else lU++; }"
    assert old_s13_z in src
    src = src.replace(old_s13_z, new_s13_z, 1)

    old_cut_z = "if(!hr && r78c.check(w64,occ0,0,qs,n1,n2,q==OFF_P1,no,false)==1) lZC++; else lUC++;"
    new_cut_z = "bool ap=false; if(!hr && r78c.check(w64,occ0,0,qs,n1,n2,q==OFF_P1,no,false,&ap)==1 && !ap) lZC++; else lUC++;"
    assert old_cut_z in src
    src = src.replace(old_cut_z, new_cut_z, 1)

    (OUT_DIR / "r3_strict_ah5.cpp").write_text(src)
    print("Wrote r3_strict_ah5.cpp")

if __name__ == "__main__":
    make_strict_s134()
    make_strict_ah5()
