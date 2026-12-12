import collections,math,pathlib,sys
p=pathlib.Path(__file__).resolve().parents[2]/'assets'/'pearl.map'
f=iter(p.read_text().splitlines())
ways=[]
for s in f:
 if not s.startswith('W '):continue
 _,i,c,np,nt=s.split()
 L=list(map(float,next(f).split()[1:]));pts=list(zip(L[::2],L[1::2]));t=dict(next(f).split('\t',1) for _ in range(int(nt)));kind=t['pearl']
 x=sum(L[::2])/len(pts);z=sum(L[1::2])/len(pts)
 ways.append((kind,int(i),pts,t,round(x),round(z)))
