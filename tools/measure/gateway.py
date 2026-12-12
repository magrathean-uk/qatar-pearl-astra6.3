from pathlib import Path
import json,numpy as np
root=Path(__import__('sys').argv[1])
s={int(k.split('_')[1][:-4]):tuple(map(np.array,v)) for k,v in json.loads((root/'path0.json').read_text()).items()}
unit=lambda a:a/np.linalg.norm(a)
def ray(i,x,y):
 c,R,(f,u,v,k)=s[i]
 d=np.array([(x-u)/f,(y-v)/f]);a=d.copy()
 for _ in range(8):a=d/(1+k*(a@a))
 return c,unit(R.T@np.r_[a,1.])
def tr(*obs):
 A=np.zeros((3,3));B=np.zeros(3)
 for i,x,y in obs:
  o,d=ray(i,x*1280/630,y*720/354);p=np.eye(3)-np.outer(d,d);A+=p;B+=p@o
 return np.linalg.solve(A,B)
# Pixel measurements across a series of 630x354 frames
pts={}
pts['121']=L=tr((12752,234,144),(12784,190,100),(12796,170,72),(12808,144,27))
pts['udc']=R=tr((12752,360,148),(12784,370,106),(12796,384,79),(12808,410,37))
pts['lefthead']=LH=tr((12784,181,180),(12796,149,160),(12808,90,122),(12816,25,80))
pts['righthead']=RH=tr((12752,350,196),(12784,357,161),(12796,377,124),(12808,422,44))
pts['leftfoot']=LF=tr((12784,181,247),(12796,144,254),(12808,81,254),(12816,17,253))
pts['rightfoot']=RF=tr((12752,352,252),(12784,366,253),(12796,393,256),(12808,450,256),(12816,531,257))
pts['leftdeck']=tr((12784,181,238),(12796,144,237),(12808,83,230),(12816,17,216))
pts['rightdeck']=tr((12784,365,237),(12796,390,232),(12808,447,210),(12816,522,169))
pts['lefttop']=tr((12752,231,78),(12784,194,19))
pts['righttop']=tr((12752,361,84),(12784,366,28),(12796,382,0))
centres=np.array([v[0] for _,v in sorted(s.items())])
updir=-unit(np.mean([v[1][1] for v in s.values()],axis=0))
up=unit(unit(LH-LF)+unit(RH-RF))
forward=unit(np.cross(up,R-L))
up=unit(np.cross(R-L,forward))
print('axes',up@updir,forward@s[12796][1][2])
for name,p in pts.items():print(name,'local', np.round([p@forward,p@up,p@unit(R-L)],2))
print('camera Y corr, tilt',np.median(centres@up),np.ptp(centres@up))
print('estimated spans',np.linalg.norm(L-R),np.linalg.norm(LH-RH),np.linalg.norm(LH-LF),np.linalg.norm(RH-RF),np.linalg.norm(centres[-1]-centres[0]))
print('curvature of track from baseline',np.round((centres@up)[::15],2))

from read_ways import ways
from scipy.optimize import least_squares
def get(i): return np.array(next(p for k,n,p,t,x,z in ways if n==i))
def dist(path,q):
 d=path[1:]-path[:-1];delta=q[:,None,:]-path[:-1][None,:,:]
 t=(np.einsum('ijk,jk->ij',delta,d)/np.sum(d*d,axis=1)).clip(0,1)
 e=delta-d[None,:,:]*t[:,:,None]
 return np.sqrt((e**2).sum(axis=2).min(axis=1))
def nrm(d):return d/np.linalg.norm(d)
# local up orthogonal to the driven line, refine by fitting a plane to the camera positions.
translation=nrm(centres[-1]-centres[0]);up=nrm(up-translation*(translation@up))
f=nrm(np.cross(up,R-L));ri=nrm(np.cross(f,up))
bridge=get(1034237765);road=get(618658242)
road=np.concatenate([get(615999327)[:-1],road])
Ltarget=get(539858476).mean(axis=0);Rtarget=get(548147178).mean(axis=0)
print('targets',Ltarget,Rtarget)
def wf(p,pars):
 a,x,z,k=pars
 F=np.array([np.cos(a),np.sin(a)]);Rhs=np.array([-F[1],F[0]])
 return np.array([x,z])+k*((np.array(p)@f)[...,None]*F+(np.array(p)@ri)[...,None]*Rhs)
def cost(pars):
 a,x,z,k=pars;tf=wf(np.stack([L,R]),pars);F=np.array([np.cos(a),np.sin(a)])
 q=wf(centres,pars);tr=dist(road,q)
 p1=wf([LF,RF],pars)
 return np.r_[tr[::4]*.24,dist(bridge,p1)*1.9,((tf+F*17-[Ltarget,Rtarget])*.72).flat,(k-64.35)*50.]
ab=least_squares(cost,[.14,-1890,-260,66],loss='soft_l1')
print('fit',ab.x,ab.cost)
h=np.mean(centres@up)-1.5/ab.x[-1]
def W(p):x,z=wf(p,ab.x);return np.array([x,(p@up-h)*ab.x[-1],z])
def D(p):x,z=wf(p,ab.x)-wf(np.zeros(3),ab.x);return np.array([x,p@up*ab.x[-1],z])/ab.x[-1]
for k,p in pts.items():print(k, np.round(W(p),2))
# Gewan split, 1280 by 720 native frames. The first pair samples one post.
# The two yellow reflectors mark the opposing ends of the guardrails.
for name,obs in {
 'post':[(12772,773,529),(12774,794,530),(12776,828,533),(12778,888,538),(12780,1005,551)],
 'blue':[(12772,774,510),(12774,794,510),(12776,828,509),(12778,886,506),(12780,1001,498)],
 'westend':[(12776,778,514),(12778,805,513),(12780,846,511),(12782,914,509),(12783,977,507),(12784,1071,502)],
 'eastend':[(12772,858,506),(12774,885,505),(12776,924,503),(12778,979,501),(12780,1059,494),(12782,1192,483)],
 'speed':[(12772,881,514),(12774,921,514),(12776,978,513),(12778,1067,511),(12780,1208,509)],
}.items():
 print('ramp',name,np.round(W(tr(*[(i,u*630/1280,v*354/720) for i,u,v in obs])),2))
for w,(o,A,P) in sorted(s.items()):
 if w%16==0 or w in [12796,12822,12808]:
  d=D(A[2]); print(w/4,np.round(W(o),1),'y p',np.round(np.degrees([np.arctan2(d[0],-d[2]),np.arcsin(d[1])]),2),np.round(dist(road,wf([o],ab.x))[0],2))
xyz=np.load(root/'p0.npz')['pts']
cloud=np.array([W(p) for p in xyz[:,:3]])
np.savez_compressed('abfit.npz',points=cloud,rgb=xyz[:,3:6],track=np.array([W(o) for o in centres]))
