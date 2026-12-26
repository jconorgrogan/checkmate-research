"""Independent vectorized count of exclusive doubles and castle replies in the 16-pawn frames."""
from verify import *
import numpy as np,itertools
f=open('out/cache.bin','rb')
light=c.BB_LIGHT_SQUARES
def units(n,occ,rs,k):
    z=[]
    for i,r in enumerate(rs):
        if not r or r&occ:continue
        free=list(c.scan_forward(c.BB_ALL^(occ|r)))
        for a in itertools.combinations(free,n):
            b=sum(1<<v for v in a)
            if b&c.BB_KNIGHT_ATTACKS[k]:continue
            q=i<<12
            if n:q|=a[0]
            if n==2:q|=a[1]<<6
            z.append((r|b,q,((light&b).bit_count()+int(i!=0))&1))
    return np.array(z,dtype=np.uint64).reshape(-1,3).T
def getv():
    n=struct.unpack('<Q',f.read(8))[0]
    return np.frombuffer(f.read(n*4),'<u4')
def push(a,o):return np.bitwise_count((((a&c.BB_RANK_2)<<8)&~o)<<np.uint64(8)&~o)
def pushb(a,o):return np.bitwise_count((((a&c.BB_RANK_7)>>8)&~o)>>np.uint64(8)&~o)
# Normalized starter rows, columns W doubles, B doubles, B double then O-O, O-O.
sums=np.zeros((2,4),dtype='int64')
while data:=f.read(24):
    w,b,x,y,l,h=struct.unpack('<QQ4B4x',data)
    assert w.bit_count()==b.bit_count()==8 and 0<=l<=2 and 0<=h<=2
    bad=[getv(),getv()]
    if not x&8:getv()
    r1=[1,2,256];r8=[1<<63,1<<62,1<<55]
    seal=int(bool(w&c.BB_B3))|((1<<63) if b&c.BB_G6 and b&c.BB_F7 and not b&(c.BB_H6|c.BB_H7) else 0)
    if seal&1:r1=[0,2,0]
    if seal>>63:r8=[0,1<<62,0]
    fixed=w|b|c.BB_E1|c.BB_E8|c.BB_H1|c.BB_A8|c.BB_C1|c.BB_C8|c.BB_F8
    if x&8:fixed|=c.BB_F1
    if x&4:fixed|=c.BB_D1
    if y&4:fixed|=c.BB_D8
    wr,wc,wp=units(l,fixed,r1,c.E8)
    br,bc,bp=units(h,fixed,r8,c.E1)
    if not len(wr) or not len(br):continue
    offset=((w&(c.BB_RANK_3^c.BB_B3)).bit_count()+(b&(c.BB_RANK_6^c.BB_E6^c.BB_G6)).bit_count())%2
    o=wr[:,None]|br
    ok=(wr[:,None]&br)==0
    if seal:ok&=(o&seal)==seal
    phase=(wp[:,None]^bp^offset).astype('bool')
    o|=fixed
    wdp=push(w,o)
    bdp=pushb(b,o)
    castle=(o&96)==0
    castle&=(br&(c.BB_KNIGHT_ATTACKS[c.F1]|c.BB_KNIGHT_ATTACKS[c.G1]))==0
    for s in (0,1):
        valid=ok&(phase==s)
        sums[s,0]+=int(wdp[valid].sum())
        sums[s,1]+=int(bdp[ok&(phase!=s)].sum())
        sums[s,2]+=int(bdp[ok&(phase!=s)&castle].sum())
        sums[s,3]+=int((valid&castle).sum())
    for s,holes in enumerate(bad):
        if not len(holes):continue
        i=np.full(16384,-1,dtype=int);j=i.copy()
        i[wc]=np.arange(len(wc));j[bc]=np.arange(len(bc))
        I=i[holes&16383];J=j[holes>>16]
        use=(I>=0)&(J>=0)
        I=I[use];J=J[use];t=(holes[use]>>15)&1
        assert ok[I,J].all() and ((phase[I,J]^t)==s).all()
        sums[s,0]-=int(wdp[I,J][t==0].sum())
        sums[s,1]-=int(bdp[I,J][t==1].sum())
        sums[s,2]-=int(bdp[I,J][(t==1)&castle[I,J]].sum())
        sums[s,3]-=int((castle[I,J]&(t==0)).sum())
print(sums)
assert sums.tolist()==[[3446829056,3446463032,1197100670,242138780],[3446836668,3446453768,1197097974,242139316]]
np.savetxt(O/'raw_dense.tsv',sums,fmt='%d',delimiter='\t')
