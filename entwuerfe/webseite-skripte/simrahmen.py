# Flache Vorderseite von Bilal (nur die Front, ohne Tiefe) als Rahmen für website/simulator.html; der Bildschirm bleibt schwarz.
import os
from PIL import Image, ImageDraw
import numpy as np
R=os.path.dirname(os.path.abspath(__file__));Z=R+'/../../website/assets/img/'
for f in('schwarz','weiss'):
    i=Image.open(f'{R}/roh/flach-{f}-2.png').convert('RGBA');a=np.asarray(i).astype(int)
    g=(a[...,0]-a[...,2]>70)&(a[...,0]>150)&(a[...,3]>200)
    m=a.shape[1]//2;s=np.flatnonzero(g[:,m]);o,u=s[0],s[-1]+1                      # Goldrand oben und unten
    x=np.flatnonzero(g[a.shape[0]//2]);l,r=x[0],x[-1]+1                               # links und rechts
    ol=np.flatnonzero(g[:,l+2])[0];ul=np.flatnonzero(g[:,l+2])[-1]                    # Ecken: Beginn der Schräge
    ox=np.flatnonzero(g[o+2])[0];ux=np.flatnonzero(g[u-3])[0];b=l+r
    ox+=3;ol+=3;ux+=3;ul-=3                                                           # Schräge etwas nach innen, sonst bleibt ein grauer Saum
    K=4;M=Image.new('L',(i.width*K,i.height*K),0)
    P=[(ox,o),(b-ox,o),(r,ol),(r,ul),(b-ux,u),(ux,u),(l,ul),(l,ol)]
    ImageDraw.Draw(M).polygon([(x*K,y*K) for x,y in P],fill=255);M=M.resize(i.size,Image.LANCZOS)
    sx=np.flatnonzero(g[int(a.shape[0]*.6)]);L=max(x for x in sx if x<a.shape[1]*.25)+1;Q=min(x for x in sx if x>a.shape[1]*.75)
    sy=np.flatnonzero(g[:,m]);T=max(y for y in sy if y<a.shape[0]*.24)+1;B=min(y for y in sy if y>a.shape[0]*.8)
    ImageDraw.Draw(i).rectangle((L,T,Q-1,B-1),fill=(5,5,6,255));i.putalpha(M);i=i.crop((l,o,r,u))
    i.save(Z+f'sim-{f}.webp',quality=90,method=6)
    w,h=i.size;print(f,i.size,'Bildschirm %',[round(v,3) for v in((L-l)/w*100,(T-o)/h*100,(Q-L)/w*100,(B-T)/h*100)],'Seiten',round((Q-L)/(B-T),3),P)
