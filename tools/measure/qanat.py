"""Measure the camera and landmarks in a reconstructed segment of video 01."""
import sys,json,pathlib as pl,numpy as np,math
root=pl.Path(sys.argv[1])
paths=list(root.glob('path*.json'))
for q in paths:print(q.name,len(json.loads(q.read_text())))
if not paths:sys.exit(1)
path=max(paths,key=lambda q:len(json.loads(q.read_text())))
s={int(k[2:6]):tuple(map(np.asarray,v)) for k,v in json.loads(path.read_text()).items()}
unit=lambda x:x/np.linalg.norm(x)
print('frames',min(s),max(s),'no',sorted(set(range(min(s),max(s)+1))-set(s)))
print('focal,centre,radial',s[870][-1],'fov y,x',np.degrees(2*np.arctan(np.array([360,640])/s[870][-1][0])))
def ray(i,x,y):
 c,R,(f,u,v,k)=s[i]
 d=np.array([(x-u)/f,(y-v)/f]);a=d.copy()
 for _ in range(6):a=d/(1+k*(a@a))
 return c,unit(R.T@np.r_[a,1.])
def triang(obs):
 A=np.zeros((3,3));B=np.zeros(3)
 for i,u,v in obs:
  o,d=ray(i,u,v);p=np.eye(3)-np.outer(d,d);A+=p;B+=p@o
 return np.linalg.solve(A,B)
L=triang([(870,585,517),(876,491,537),(882,319,570)])
R=triang([(870,857,511),(876,888,525),(882,1034,555)])
M=triang([(924,548,562),(930,432,562),(933,305,574)])
N=triang([(924,855,559),(930,933,562),(933,1037,579)])
TL=triang([(870,583,438),(876,489,419),(882,315,370)])
TR=triang([(870,856,424),(876,880,396),(882,1024,313)])
TM=triang([(924,545,472),(930,427,416),(933,302,377)])
TN=triang([(924,850,462),(930,927,388),(933,1028,303)])
# Up follows the vertical sign posts. Landmark spacings set scale, including BA scale drift.
a=(L+R)*.5;b=(M+N)*.5
A=np.array([-377.99,.12,-793.07]);B=np.array([-315.41,.12,-920.48])
up=unit(sum([unit(t-p) for t,p in [(TL,L),(TR,R),(TM,M),(TN,N)]]))
fwd=unit(b-a);right=unit(np.cross(fwd,up));up=unit(np.cross(right,fwd))
wf=unit(B-A);wu=np.array([0.,1.,0.]);wr=unit(np.cross(wf,wu));sc=np.linalg.norm(B-A)/np.linalg.norm(b-a)
orient=lambda vec:(vec@fwd)*wf+(vec@right)*wr+(vec@up)*wu
world=lambda p: A+sc*orient(p-a)
def show(key,p):print(key,world(p).round(2))
for key in ('L','R','M','N','TL','TR','TM','TN'):show(key,globals()[key])
for key,p in {
 'hydrant':[(870,624,500),(876,555,511),(882,458,521)],
 'lampTop':[(870,485,282),(876,351,205),(882,81,0)],
 'lamp3top':[(870,665,319),(876,610,292),(882,548,236)],
 'lamp3foot':[(870,673,485),(876,619,492),(882,555,495)],
 'limeEdge':[(870,446,149),(876,351,107),(882,236,10)],
 'nextBlueRoof':[(870,589,236),(876,523,213),(882,462,177)],
 'pinkWingRoof':[(870,765,288),(876,719,277),(882,685,266)],
 'redWingRoof':[(870,804,336),(876,758,326),(882,732,321)],
 'gatesLeft':[(924,517,419),(930,429,367),(933,357,346)],
 # Street 201 park. Observations refer to the foot of each trunk or post.
 # The closest palm leaves the right edge of the frame just before Q_0881.
 'fan1':[(873,978,511),(876,1037,526),(879,1157,539),(880,1215,544)],
 'fan2':[(873,915,498),(876,937,503),(879,981,506),(880,998,507),(881,1020,510)],
 'fan3':[(870,896,486),(873,893,489),(876,904,491),(879,925,493),(882,955,495),(885,986,516),(888,1061,544)],
 'farStem':[(885,917,500),(888,929,514),(891,975,532)],
 'vergeLantern':[(876,874,521),(882,966,540)],
 'parkBin':[(876,960,478),(882,1003,476),(885,1021,491)],
 'rightSignal':[(876,888,529),(882,1035,556)],
 'pathLantern':[(870,1080,505),(873,1115,509),(876,1177,511)],
 'youngTree':[(870,1005,527),(873,1065,542),(876,1196,559)],
 # West parking strip. The two vans face the building.
 'serviceRoof':[(867,496,463),(870,434,458),(873,351,452),(875,291,451),(876,252,449),(877,207,446)],
 'serviceFlower':[(861,546,481),(864,500,480),(866,470,479),(868,432,477),(870,380,475),(871,351,474),(873,291,474),(875,216,476),(876,175,475),(877,124,472)],
 'westCone':[(861,470,539),(864,400,548),(866,343,557),(868,265,568),(870,154,584)],
 'westLantern':[(861,490,536),(864,426,546),(866,374,551),(868,304,561),(870,207,572),(871,145,579)],
 'passengerLamp':[(861,506,486),(864,450,485),(866,407,483),(868,352,481),(870,278,480),(871,233,479)],
 'deliverySill':[(867,492,513),(870,430,518),(873,351,527),(875,290,541),(876,250,543),(877,207,546)],
 # Pair at the entrance to Corso Venezia. Lion head and cornice top.
 'lionA':[(923,527,392),(926,492,370),(929,448,335),(935,299,261),(938,184,232),(939,133,222)],
 'crownA':[(923,527,429),(926,492,412),(929,448,379),(932,387,348),(935,299,326),(938,185,309),(939,133,302)],
 'lionB':[(923,610,405),(926,586,386),(929,557,356),(932,518,325),(935,458,307),(938,389,296),(939,358,294),(941,305,288),(943,240,276),(945,178,264)],
 'crownB':[(923,610,437),(926,586,419),(929,557,393),(932,518,366),(935,458,350),(938,389,346),(939,358,348),(941,305,344),(943,240,343),(945,178,331)],
}.items():show(key,triang(p))
print('t,position x y z, angle heading tilt')
for i,(o,R_,k) in sorted(s.items()):
 if i%6!=0:continue
 f=orient(R_[2]);print(int(i/3),world(o).round(2),np.round(np.degrees([np.arctan2(f[0],-f[2]),np.arcsin(f[1])]),2))
