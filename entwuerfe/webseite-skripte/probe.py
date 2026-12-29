import sys,numpy as np
from PIL import Image
S=sys.argv[1];W,H=2200,900
y,x=np.mgrid[0:H,0:W];g=np.exp(-(((x-W/2)/900)**2+((y-560)/330)**2))[...,None]
im=np.array([6,6,8])+g*np.array([52,36,16]);im+=np.random.default_rng(1).normal(0,.6,im.shape)
b=Image.fromarray(im.clip(0,255).astype('uint8')).convert('RGBA')
for f,px in(('a',10),('b',1090)):
    a=np.array(Image.open(f'{S}/{f}.png')).astype(float);h,w=a.shape[:2]
    yy,xx=np.mgrid[0:h,0:w];r=np.minimum.reduce([xx,yy,w-1-xx,h-1-yy])/45.
    a[...,3]*=np.clip(r,0,1)   # Schatten am Bildrand weich auslaufen lassen
    b.alpha_composite(Image.fromarray(a.astype('uint8')),(px,130))
b.convert('RGB').save('../webseite-bilder/Bilal_Webseite_Probe.png')
