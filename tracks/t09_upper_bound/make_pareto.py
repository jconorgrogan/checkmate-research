s = open("/Users/computer/checkmate-work/tracks/t09_upper_bound/super_split.cpp").read()
# Insert a double-precision evaluator right before int main(
idx = s.find("int main(")
assert idx > 0
pareto_main = r'''
static void eval_plan_double(const ConfigPlan &plan, double out26_28[3], int mult_factor) {
    int maxW_free = 15 - plan.w_fixed;
    int nf = plan.n_free, n_esc = plan.n_esc;
    double mult_total = (double)plan.w_mult * (double)mult_factor;
    double work[16][16], start[16][16];
    out26_28[0] = out26_28[1] = out26_28[2] = 0.0;
    for (int mask = 0; mask < (1 << n_esc); mask++) {
        for (int w = 0; w <= maxW_free; w++) memset(work[w], 0, 16 * sizeof(double));
        work[0][0] = 1.0;
        for (int i = 0; i < nf; i++) {
            uint8_t rk = plan.ray_kind[i];
            if (rk != 0 && plan.ray_start[i]) {
                for (int w = 0; w <= maxW_free; w++) memcpy(start[w], work[w], 16 * sizeof(double));
            }
            int wa = 0, wd = 0;
            uint8_t wmask = plan.w_allow[i], wdmask = plan.w_danger[i];
            for (int pt = 0; pt < 5; pt++) {
                if (((wmask >> pt) & 1) && !(mask & plan.w_cov[i][pt])) {
                    wa++;
                    if ((wdmask >> pt) & 1) wd++;
                }
            }
            int ba = (mask & plan.b_block[i]) ? 0 : __builtin_popcount(plan.b_allow[i]);
            int bd = (mask & plan.b_block[i]) ? 0 : __builtin_popcount(plan.b_danger[i]);
            int limW = min(i + 1, maxW_free);
            for (int w = limW; w >= 0; w--) {
                int limB = min(i + 1 - w, 15);
                for (int b = limB; b >= 0; b--) {
                    double cur = work[w][b];
                    if (w && wa) cur += work[w - 1][b] * wa;
                    if (rk == 2 && w && wd) cur -= start[w - 1][b] * wd;
                    if (b && ba) cur += work[w][b - 1] * ba;
                    if (rk == 1 && b && bd) cur -= start[w][b - 1] * bd;
                    work[w][b] = cur;
                }
            }
        }
        double sgn = __builtin_parity(mask) ? -mult_total : mult_total;
        for (int men = 26; men <= 28; men++) {
            int m = men - 2 - plan.w_fixed;
            double s = 0.0;
            for (int w = max(0, m - 15); w <= min(maxW_free, m); w++) s += work[w][m - w];
            out26_28[men - 26] += sgn * s;
        }
    }
}

int main() {
    init_tables();
    struct Rec { int K, L, is_single, nsub; double v26, v27, v28; };
    vector<Rec> all_recs;
    #pragma omp parallel
    {
        vector<Rec> loc;
        vector<ConfigPlan> plans;
        #pragma omp for schedule(dynamic, 1)
        for (int ki = 0; ki < 32; ki++) {
            int K = sq(ki & 3, ki >> 2);
            for (int L = 0; L < 64; L++) {
                if (L == K || cheb(L, K) < 2) continue;
                enumerate_KL_plans(K, L, plans);
                for (auto &pl : plans) {
                    double o[3];
                    eval_plan_double(pl, o, 2);
                    loc.push_back({K, L, pl.w_fixed == 1 ? 1 : 0, 1 << pl.n_esc, o[0], o[1], o[2]});
                }
            }
        }
        #pragma omp critical
        all_recs.insert(all_recs.end(), loc.begin(), loc.end());
    }
    double tot26=0, tot27=0, tot28=0, s26=0, s27=0, s28=0;
    long long tot_sub=0, s_sub=0, s_pl=0;
    for (auto &r : all_recs) {
        tot26+=r.v26; tot27+=r.v27; tot28+=r.v28; tot_sub+=r.nsub;
        if (r.is_single) { s26+=r.v26; s27+=r.v27; s28+=r.v28; s_sub+=r.nsub; s_pl++; }
    }
    printf("TOTAL plans=%zu subs=%lld | 26=%.4e 27=%.4e 28=%.4e\n", all_recs.size(), tot_sub, tot26, tot27, tot28);
    printf("SINGLE plans=%lld (%.1f%%) subs=%lld (%.1f%%) | 26=%.2f%% 27=%.2f%% 28=%.2f%%\n",
           s_pl, 100.0*s_pl/all_recs.size(), s_sub, 100.0*s_sub/tot_sub,
           100.0*s26/tot26, 100.0*s27/tot27, 100.0*s28/tot28);
    printf("DOUBLE plans=%zu subs=%lld | 28=%.4e (%.3f%%)\n",
           all_recs.size()-s_pl, tot_sub-s_sub, tot28-s28, 100.0*(tot28-s28)/tot28);

    // Sort by density = v28 / nsub descending!
    sort(all_recs.begin(), all_recs.end(), [](const Rec &a, const Rec &b){
        return (a.v28 / a.nsub) > (b.v28 / b.nsub);
    });
    printf("\nPARETO CURVE (sorted by 28p_mass / nsub):\n");
    long long csub = 0; double c26=0, c27=0, c28=0;
    double targets[] = {0.01, 0.02, 0.05, 0.08, 0.10, 0.15, 0.20, 0.30, 0.50, 1.0};
    int ti = 0;
    for (size_t i = 0; i < all_recs.size(); i++) {
        csub += all_recs[i].nsub; c26 += all_recs[i].v26; c27 += all_recs[i].v27; c28 += all_recs[i].v28;
        while (ti < 10 && (double)csub / tot_sub >= targets[ti]) {
            printf("  top %5.1f%% subs (%7lld subs, %6zu plans): covers 26p=%6.2f%%  27p=%6.2f%%  28p=%6.2f%% | tail28=%.3e  tail27=%.3e\n",
                   100.0*csub/tot_sub, csub, i+1, 100.0*c26/tot26, 100.0*c27/tot27, 100.0*c28/tot28, tot28-c28, tot27-c27);
            ti++;
        }
    }
    return 0;
}
'''
open("/Users/computer/checkmate-work/tracks/t09_upper_bound/super_pareto.cpp", "w").write(s[:idx] + pareto_main)
