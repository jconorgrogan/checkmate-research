#!/usr/bin/env python3
"""Exact BFS quiet-depth instrumentation for Checkmate-30-Proof graphs."""
import os, re, subprocess, sys

BASE = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof"
OUT = "/Users/computer/checkmate-work/tracks/t06_fide_lift/p30_depth"
INC = "/Users/computer/checkmate-work/include"

def compile_cpp(src_code, name):
    cpp = f"{OUT}/{name}.cpp"
    exe = f"{OUT}/{name}"
    with open(cpp, "w") as f:
        f.write(src_code)
    subprocess.run(["g++", "-std=c++20", "-O3", f"-I{INC}", cpp, "-o", exe], check=True)
    return exe

# 1. queenknight/graph.cpp
s = open(f"{BASE}/queenknight/graph.cpp").read()
s = s.replace(
    "vector<uint64_t> seen((M*V+63)/64);\n auto mark=[&](int p){auto&x=seen[p>>6];B mask=bit(p&63);if(x&mask)return false;x|=mask;return true;};\n auto has=[&](int p){return seen[p>>6]>>(p&63)&1;};",
    "vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;\n auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};\n auto has=[&](int p){return seen[p]!=255;};"
)
s = s.replace("for(int t:{0,1})mark(pos(0,t,l?id[34][35]:id[32][33],l?33:35));",
              "for(int t:{0,1})mark(pos(0,t,l?id[34][35]:id[32][33],l?33:35), 0);")
s = s.replace("for(int j=m*V;j<(m+1)*V;j++)if(has(j))q.push_back(j);",
              "for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);")
s = s.replace("int p=q.front(),m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;\n     q.pop_front();total++;auto &o=w[m];",
              "int p=q.front(),dep=seen[p],m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;\n     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);")
s = s.replace("if(mark(k)){q.push_back(k);}", "if(mark(k,dep+1)){q.push_back(k);}")
s = s.replace("if(mark(k))q.push_back(k);", "if(mark(k,dep+1))q.push_back(k);")
s = s.replace("if(mark(k)){if(w[mm].mask==mask)q.push_back(k);else assert(w[mm].mask>mask);}",
              "if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}")
s = s.replace('cout<<l<<" "<<2<<" "<<total<<" "<<candidates<<" "<<bad<<endl;',
              'cout<<l<<" "<<2<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;')
exe = compile_cpp(s, "qk_depth")
print("=== 1. queenknight/graph (l=0,1) ===")
for j in ("0", "1"):
    r = subprocess.run([exe, j], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
    print(" ", r.stdout.strip())

# 2. erasure/retake.cpp
s = open(f"{BASE}/erasure/retake.cpp").read()
s = s.replace(
    "vector<uint64_t> seen((M*V+63)/64);\n auto mark=[&](int p){auto&x=seen[p>>6];B mask=bit(p&63);if(x&mask)return false;x|=mask;return true;};\n auto has=[&](int p){return seen[p>>6]>>(p&63)&1;};",
    "vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;\n auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};\n auto has=[&](int p){return seen[p]!=255;};"
)
s = s.replace("for(int t:{0,1})mark(pos(0,t,id[32][33],34));", "for(int t:{0,1})mark(pos(0,t,id[32][33],34), 0);")
s = s.replace("for(int j=m*V;j<(m+1)*V;j++)if(has(j))q.push_back(j);", "for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);")
s = s.replace("int p=q.front(),m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;\n     q.pop_front();total++;auto &o=w[m];",
              "int p=q.front(),dep=seen[p],m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;\n     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);")
s = s.replace("if(mark(k)){q.push_back(k);}", "if(mark(k,dep+1)){q.push_back(k);}")
s = s.replace("if(mark(k))q.push_back(k);", "if(mark(k,dep+1))q.push_back(k);")
s = s.replace("if(mark(k)){if(w[mm].mask==mask)q.push_back(k);else assert(w[mm].mask>mask);}",
              "if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}")
s = s.replace('cout<<d<<" "<<org<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<endl;',
              'cout<<d<<" "<<org<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;')
exe = compile_cpp(s, "retake_depth")
print("=== 2. erasure/retake ===")
for a1, a2 in [("41","48"), ("46","55")]:
    r = subprocess.run([exe, a1, a2], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
    print(" ", r.stdout.strip())

# 3. erasure/wide.cpp
s = open(f"{BASE}/erasure/wide.cpp").read()
s = s.replace(
    "vector<uint64_t> seen((M*V+63)/64);\n auto mark=[&](int p){auto&x=seen[p>>6];B mask=bit(p&63);if(x&mask)return false;x|=mask;return true;};\n auto has=[&](int p){return seen[p>>6]>>(p&63)&1;};",
    "vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;\n auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};\n auto has=[&](int p){return seen[p]!=255;};"
)
s = s.replace("mark(pos(m,1,u,v));seeds++;", "mark(pos(m,1,u,v), 0);seeds++;")
s = s.replace("for(int j=m*V;j<(m+1)*V;j++)if(has(j))q.push_back(j);", "for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);")
s = s.replace("int p=q.front(),m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;\n     q.pop_front();total++;auto &o=w[m];",
              "int p=q.front(),dep=seen[p],m=p/V,t=p/(K*37)%2,u=p/37%K,v=p%37,y=t==l?u:v;\n     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);")
s = s.replace("if(mark(k)){q.push_back(k);}", "if(mark(k,dep+1)){q.push_back(k);}")
s = s.replace("if(mark(k))q.push_back(k);", "if(mark(k,dep+1))q.push_back(k);")
s = s.replace("if(mark(k)){if(w[mm].mask==mask)q.push_back(k);else assert(w[mm].mask>mask);}",
              "if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}")
s = s.replace('cout<<d<<" "<<org<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<endl;',
              'cout<<d<<" "<<org<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;')
exe = compile_cpp(s, "wide_depth")
print("=== 3. erasure/wide ===")
for a1, a2 in [("25","8"), ("30","15"), ("33","48"), ("38","55")]:
    r = subprocess.run([exe, a1, a2], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
    print(" ", r.stdout.strip())

# 4. cornerknights/pre + post
pre_exe = compile_cpp(open(f"{BASE}/cornerknights/pre.cpp").read(), "ck_pre")
pre_out = subprocess.run([pre_exe, "0", "00"], stdout=subprocess.PIPE, text=True, check=True).stdout
s = open(f"{BASE}/cornerknights/post.cpp").read()
s = s.replace("vector<bool> seen(625*2*64*64);", "vector<uint8_t> seen(625*2*64*64, 255); int max_d_no_reset=0, max_d_reset=0;")
s = s.replace(
    "auto mark=[&](State s){\n   if(!mixed&&s.a>s.b)swap(s.a,s.b);\n   if(seen[key(s)])return;\n   assert((free[s.m]&bit(s.a))&&(free[s.m]&bit(s.b))&&s.a!=s.b);\n   assert(!(jump[king[1]]&bit(s.a)));\n   assert(!(jump[king[mixed?0:1]]&bit(s.b)));\n   seen[key(s)]=true;\n   q.push_back(s);\n };",
    "auto mark=[&](State s, int dep){\n   if(!mixed&&s.a>s.b)swap(s.a,s.b);\n   if(seen[key(s)]<=dep)return;\n   assert((free[s.m]&bit(s.a))&&(free[s.m]&bit(s.b))&&s.a!=s.b);\n   assert(!(jump[king[1]]&bit(s.a)));\n   assert(!(jump[king[mixed?0:1]]&bit(s.b)));\n   seen[key(s)]=dep;\n   q.push_back(s);\n };"
)
s = s.replace("mark({m,1,pop(l),pop(u)});", "mark({m,1,pop(l),pop(u)}, 0);")
s = s.replace("mark({m,1,a,b});", "mark({m,1,a,b}, 0);")
s = s.replace("auto [m,t,a,b]=s;", "auto [m,t,a,b]=s; int dep=seen[key(s)]; max_d_no_reset=max(max_d_no_reset, dep);")
s = s.replace("if(which==0)mark({m,1-t,d,other});\n         else mark({m,1-t,other,d});",
              "if(which==0)mark({m,1-t,d,other}, dep+1);\n         else mark({m,1-t,other,d}, dep+1);")
s = s.replace("for(auto [mm,d]:steps[m][t])if(d!=a&&d!=b)mark({mm,1-t,a,b});",
              "for(auto [mm,d]:steps[m][t])if(d!=a&&d!=b){int nd=dep+1; for(int j=0;j<4;j++)if(j!=wing&&digit(m,j)<2&&digit(mm,j)>=2)nd=0; mark({mm,1-t,a,b}, nd);}")
s = s.replace("bool found=seen[key({m,t,a,b})];", "bool found=seen[key({m,t,a,b})]!=255;")
s = s.replace("found|=seen[key({m,1-t,aa,bb})];", "found|=seen[key({m,1-t,aa,bb})]!=255;")
s = s.replace('cerr<<wing<<" "<<mixed<<" "<<nr<<" "<<reached<<" "<<targets<<" "<<miss<<"\\n";',
              'cerr<<wing<<" "<<mixed<<" "<<nr<<" "<<reached<<" "<<targets<<" "<<miss<<" max_d="<<max_d_no_reset<<"\\n";')
exe = compile_cpp(s, "ck_post_depth")
print("=== 4. cornerknights/post (0-1 BFS / exact shortest clock!) ===")
for j in ("0","1"):
    for k in ("0","1"):
        r = subprocess.run([exe, j, k], input=pre_out, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, check=True)
        print(" ", r.stderr.strip())

# 5. bothrooks/coverage.cpp (4 runs)
s = open(f"{BASE}/bothrooks/coverage.cpp").read()
s = s.replace(
    "vector<uint64_t> seen((M*V+63)/64);\n auto mark=[&](int p){auto&x=seen[p>>6];B mask=bit(p&63);if(x&mask)return false;x|=mask;return true;};\n auto has=[&](int p){return seen[p>>6]>>(p&63)&1;};",
    "vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;\n auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};\n auto has=[&](int p){return seen[p]!=255;};"
)
s = s.replace("for(int t:{0,1})mark(pos(0,t,id[32][33],id[34][35]));", "for(int t:{0,1})mark(pos(0,t,id[32][33],id[34][35]), 0);")
s = s.replace("for(int j=m*V;j<(m+1)*V;j++)if(has(j))q.push_back(j);", "for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);")
s = s.replace("int p=q.front(),m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;\n     q.pop_front();total++;auto &o=w[m];",
              "int p=q.front(),dep=seen[p],m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;\n     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);")
s = s.replace("if(mark(k)){q.push_back(k);}", "if(mark(k,dep+1)){q.push_back(k);}")
s = s.replace("if(mark(k))q.push_back(k);", "if(mark(k,dep+1))q.push_back(k);")
s = s.replace("if(mark(k)){if(w[mm].mask==mask)q.push_back(k);else assert(w[mm].mask>mask);}",
              "if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}")
s = s.replace('cout<<victim<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<endl;',
              'cout<<victim<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;')
exe = compile_cpp(s, "bothrooks_depth")
print("=== 5. bothrooks/coverage (j=0..3) ===")
for j in ("0","1","2","3"):
    r = subprocess.run([exe, j], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
    print(" ", r.stdout.strip())

# 6. erasure/second.cpp (d=16,23,40,47)
s = open(f"{BASE}/erasure/second.cpp").read()
s = s.replace(
    "vector<uint64_t> seen((M*V+63)/64);\n auto mark=[&](int p){auto&x=seen[p>>6];B mask=bit(p&63);if(x&mask)return false;x|=mask;return true;};\n auto has=[&](int p){return seen[p>>6]>>(p&63)&1;};",
    "vector<uint8_t> seen(M*V, 255); int max_d_m0=0, max_d_nz=0;\n auto mark=[&](int p, int val){if(seen[p]!=255)return false;seen[p]=val;return true;};\n auto has=[&](int p){return seen[p]!=255;};"
)
s = s.replace("for(int t:{0,1})mark(pos(0,t,id[32][33],id[34][35]));", "for(int t:{0,1})mark(pos(0,t,id[32][33],id[34][35]), 0);")
s = s.replace("if(seed){mark(p);seeds++;continue;}", "if(seed){mark(p,0);seeds++;continue;}")
s = s.replace("for(int j=m*V;j<(m+1)*V;j++)if(has(j))q.push_back(j);", "for(int j=m*V;j<(m+1)*V;j++)if(seen[j]==0)q.push_back(j);")
s = s.replace("int p=q.front(),m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;\n     q.pop_front();total++;auto &o=w[m];",
              "int p=q.front(),dep=seen[p],m=p/V,t=p/(K*K)%2,u=p/K%K,v=p%K,y=t?v:u;\n     q.pop_front();total++;auto &o=w[m]; if(mask==0)max_d_m0=max(max_d_m0,dep); else max_d_nz=max(max_d_nz,dep);")
s = s.replace("if(mark(k)){q.push_back(k);}", "if(mark(k,dep+1)){q.push_back(k);}")
s = s.replace("if(mark(k))q.push_back(k);", "if(mark(k,dep+1))q.push_back(k);")
s = s.replace("if(mark(k)){if(w[mm].mask==mask)q.push_back(k);else assert(w[mm].mask>mask);}",
              "if(w[mm].mask==mask){if(mark(k,dep+1))q.push_back(k);}else{assert(w[mm].mask>mask);mark(k,0);}")
s = s.replace('cout<<d<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<endl;',
              'cout<<d<<" "<<seeds<<" "<<total<<" "<<candidates<<" "<<bad<<" "<<max_d_m0<<" "<<max_d_nz<<endl;')
exe = compile_cpp(s, "second_depth")
print("=== 6. erasure/second (d=16,23,40,47) ===")
for d in ("16","23","40","47"):
    r = subprocess.run([exe, d], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
    print(" ", r.stdout.strip())

# 7. qq/full.cpp (sample 28 diverse (d, r) pairs across all 14 destinations)
s = open(f"{BASE}/qq/full.cpp").read()
s = s.replace("vector<unsigned char> seen(8*S);", "vector<unsigned char> seen(8*S, 255); int max_d=0, max_t=0;")
s = s.replace("auto add=[&](int t,int k,int u,int v){int x=(t*4+k)*S+u*K+v;if(!seen[x]){seen[x]=1;queue.push_back(x);}};",
              "auto add=[&](int t,int k,int u,int v,int dep){int x=(t*4+k)*S+u*K+v;if(seen[x]==255){seen[x]=dep;max_d=max(max_d,dep);queue.push_back(x);}};")
s = s.replace("if(origins)add(0,k,u,v);", "if(origins)add(0,k,u,v,0);")
s = s.replace("if(origins&&(waits&~occ))add(1,k,u,v);", "if(origins&&(waits&~occ))add(1,k,u,v,0);")
s = s.replace("int p=queue[ix],u=p/S%4,v=p%K,k=u,t=p/S/4;", "int p=queue[ix],dep=seen[p],u=p/S%4,v=p%K,k=u,t=p/S/4;")
s = s.replace("if(t)add(0,k,u,j);else add(1,k,j,v);", "if(t)add(0,k,u,j,dep+1);else add(1,k,j,v,dep+1);")
s = s.replace("add(!t,kk,u,v);", "add(!t,kk,u,v,dep+1);")
s = s.replace("if(!seen[p]){", "if(seen[p]==255){")
s = s.replace("total++;int p=((!pusher)*4+k)*S+u*K+v;", "total++;int p=((!pusher)*4+k)*S+u*K+v; if(seen[p]!=255)max_t=max(max_t,(int)seen[p]);")
s = s.replace('cout<<d<<" "<<r<<" "<<seeds<<" "<<queue.size()<<" "<<total<<" "<<miss<<"\\n";',
              'cout<<d<<" "<<r<<" "<<seeds<<" "<<queue.size()<<" "<<total<<" "<<miss<<" max_d="<<max_d<<" max_t="<<max_t<<"\\n";')
exe = compile_cpp(s, "qq_full_depth")
print("=== 7. qq/full (sample across all 14 destinations) ===")
lines = [l.split()[:2] for l in open(f"{BASE}/qq/full.log")]
by_d = {}
for d, r in lines:
    by_d.setdefault(d, []).append(r)
max_qq_d = 0; max_qq_t = 0
for d, rs in sorted(by_d.items(), key=lambda x: int(x[0])):
    for r_val in [rs[0], rs[len(rs)//2], rs[-1]]:
        res = subprocess.run([exe, d, r_val], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, check=True)
        out = res.stdout.strip()
        md = int(out.split("max_d=")[1].split()[0]); mt = int(out.split("max_t=")[1])
        max_qq_d = max(max_qq_d, md); max_qq_t = max(max_qq_t, mt)
print(f"  42 sampled qq/full runs across all 14 dests: max_d={max_qq_d}, max_target_d={max_qq_t}")
