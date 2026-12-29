# Tauscht in den Alltagsbildern die Vorderseite der Uhr gegen das neue Design (perspektivisch genau, Farben aus dem Foto)
import numpy as np,sys
from PIL import Image,ImageDraw,ImageFilter
from scipy.ndimage import map_coordinates,gaussian_filter
A='../website_Kopie_1229/assets/img/life-%d.webp'
Q=np.array([(107,51),(51,107),(1493,51),(1549,107),(1549,858),(1494,920),(106,920),(51,858)],float)
D={1:((450,240),'schwarz-7',[(200,58),(135,117),(1697,85),(1757,155),(1700,988),(1632,1055),(83,948),(28,880)]),
2:((460,250),'schwarz-2',[(310,72),(250,125),(1470,62),(1505,122),(1368,882),(1310,938),(90,868),(60,808)]),
3:((310,220),'schwarz-2',[(285,113),(245,172),(1538,64),(1595,118),(1787,865),(1755,922),(483,1047),(413,982)]),
4:((440,240),'schwarz-2',[(232,97),(193,150),(1238,79),(1283,124),(1433,685),(1410,735),(368,826),(315,770)]),
5:((330,240),'weiss-2',[(232,69),(203,115),(1207,55),(1250,100),(1387,645),(1362,690),(357,760),(305,697)]),
6:((400,180),'weiss-2',[(278,105),(222,160),(1530,51),(1575,105),(1718,785),(1690,845),(430,997),(357,940)]),
7:((230,310),'schwarz-2',[(183,32),(125,80),(1368,60),(1415,112),(1343,780),(1290,830),(70,768),(20,703)]),
8:((280,350),'weiss-7',[(157,42),(118,93),(1147,14),(1192,52),(1297,590),(1272,637),(268,753),(212,708)]),
9:((630,640),'schwarz-widmung',[(243,78),(185,136),(1505,113),(1555,170),(1490,905),(1430,963),(113,882),(62,808)]),
10:((740,260),'weiss-1',[(170,57),(125,112),(1291,24),(1344,68),(1482,686),(1456,750),(308,860),(240,805)])}
if len(sys.argv)>2: D={k:D[k] for k in map(int,sys.argv[2].split(','))}
def quelle(k): # 4..10 mit Kabel (Codex), genau deckungsgleich mit den alten Bildern
    R='../webseite-bilder/szenen-roh/'
    i=Image.open(A%k if k<4 else R+('geschenk' if k==9 else f'kabel-{k}')+'.png').convert('RGB')
    return i.resize(Image.open(A%k).size,3) if 4<=k<7 else i
def hom(a,b):
    M=[]
    for (x,y),(u,v) in zip(a,b): M+=[[x,y,1,0,0,0,-u*x,-u*y,-u],[0,0,0,x,y,1,-v*x,-v*y,-v]]
    M=np.array(M);s=np.array([1e-3,1e-3,1,1e-3,1e-3,1,1e-6,1e-6,1e-3]);h=np.linalg.svd(M*s)[2][-1]*s;return (h/h[8]).reshape(3,3)
def ab(H,x,y): w=H[2,0]*x+H[2,1]*y+H[2,2];return (H[0,0]*x+H[0,1]*y+H[0,2])/w,(H[1,0]*x+H[1,1]*y+H[1,2])/w
for k,(o,tex,p) in D.items():
    foto=np.array(quelle(k)).astype(float)
    ziel=np.array(p,float)/(3 if k<7 else 4 if k==9 else 2)+o; ziel=ziel if k<7 else ziel.mean(0)+(ziel-ziel.mean(0))*1.009; H=hom(Q,ziel); r=np.hypot(*(np.array(ab(H,*Q.T))-ziel.T))
    T=np.array(Image.open(f'roh/flach-{tex}.png').convert('RGB')).astype(float); h,w=T.shape[:2]; weiss=tex[0]=='w'
    Y,X=np.mgrid[0:h,0:w].astype(float); fx,fy=ab(H,X,Y)
    alt=np.stack([map_coordinates(foto[...,c],[fy,fx],order=1,mode='nearest') for c in range(3)],-1)
    innen=(X>75)&(X<1525)&(Y>75)&(Y<900)&~((X>330)&(X<1270)&(Y>150)&(Y<830))
    ecke=(X+Y<230)|((w-X)+Y<230)|(X+(h-Y)<150)|((w-X)+(h-Y)<150); innen&=~ecke
    sat=alt.max(-1)-alt.min(-1); hell=alt.sum(-1)
    F=np.stack([np.ones_like(X),X/800-1,Y/460-1],-1)
    def fit(m): return F@np.linalg.lstsq(F[m],alt[m],rcond=None)[0]
    streifen=innen&((X<330)|(X>1270))
    # Gold: je Kachel die kraeftigsten Pixel, Gehaeuse: glatte Balken oben und unten und Flaechen im Muster
    g=np.zeros_like(innen)
    for x0,x1 in((75,330),(1270,1525)):
        for y0 in range(75,900,138):
            z=np.zeros_like(innen);z[y0:y0+138,x0:x1]=1;z&=streifen
            if z.sum()>500: v=sat if weiss else hell; g|=z&(v>np.percentile(v[z],82))
    b=np.zeros_like(innen);b[90:150,420:1180]=1;b[840:890,420:1180]=1
    for x0,x1 in((75,330),(1270,1525)):
        for y0 in range(75,900,138):
            z=np.zeros_like(innen);z[y0:y0+138,x0:x1]=1;z&=streifen
            if z.sum()>500: b|=z&(sat<np.percentile(sat[z],22))&(hell>np.percentile(hell[z],40) if weiss else hell<np.percentile(hell[z],35))
    G,B=fit(g)*(1 if weiss else 1.1 if k<7 else .93),fit(b)
    # Goldanteil aus dem gerechneten Bild
    cb=np.median(T[100:180,500:1100],(0,1));cg=np.median(T[300:700,1218:1222].reshape(-1,3),0) if 0 else np.median(T[54:62,300:1300],(0,1))
    d=cg-cb; m=np.clip(((T-cb)@d)/(d@d),0,1); m=np.clip((m-.15)/.7,0,1)
    neu=m[...,None]*G+(1-m[...,None])*B
    sx=(X>=387)&(X<=1213)&(Y>=209)&(Y<=763); neu[sx]=T[sx]*.96
    # leichter Schatten am Rand der Vertiefung
    # verkleinern: im Foto 4fach abtasten
    ss=4;x0,y0=np.floor(ziel.min(0)-3).astype(int);x1,y1=np.ceil(ziel.max(0)+3).astype(int)
    gy,gx=np.mgrid[y0*ss:y1*ss,x0*ss:x1*ss];gx=(gx+.5)/ss-.5;gy=(gy+.5)/ss-.5
    tx,ty=ab(np.linalg.inv(H),gx,gy)
    N=np.stack([map_coordinates(neu[...,c],[ty,tx],order=1,mode='nearest') for c in range(3)],-1)
    mk=Image.new('L',((x1-x0)*ss,(y1-y0)*ss));z=np.array(ab(H,*Q.T)).T
    ImageDraw.Draw(mk).polygon([tuple(((q-(x0,y0)+.5)*ss)) for q in z[[1,0,2,3,4,5,6,7]]],fill=255)
    mk=np.array(mk.filter(ImageFilter.MaxFilter(3))).astype(float)/255
    f=lambda a:a.reshape(y1-y0,ss,x1-x0,ss,-1).mean((1,3))
    a=f(mk);col=f(N*mk[...,None])/np.maximum(a,1e-3)
    col=np.stack([gaussian_filter(col[...,c],.35) for c in range(3)],-1)+np.random.default_rng(k).normal(0,1.1,col.shape[:2]+(1,))
    foto[y0:y1,x0:x1]=foto[y0:y1,x0:x1]*(1-a)+col*a
    im=Image.fromarray(foto.clip(0,255).astype('uint8'));im.save(f'../webseite-bilder/alltag/life-{k}.png')
    print(k,'Eckfehler px',r.round(1).max(),'Gold',G.mean((0,1)).round(),'Flaeche',B.mean((0,1)).round())
    c=(o[0]-10,o[1]-10,int(ziel[:,0].max())+70,int(ziel[:,1].max())+30);im.crop(c).resize(((c[2]-c[0])*2,(c[3]-c[1])*2),3).save(f'{sys.argv[1]}/n{k}.png')
