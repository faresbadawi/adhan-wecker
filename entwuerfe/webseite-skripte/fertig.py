# Rohbilder -> website/assets/img (freigestellt, weicher Schattenrand), Vorschaubild, E-Mail-Bild, Alltagsbilder
import glob,os,numpy as np
from PIL import Image,ImageFilter
Z='../../website/assets/img/'
def rand(i,r=40):
    a=np.array(i.convert('RGBA')).astype(float);h,w=a.shape[:2];y,x=np.mgrid[0:h,0:w]
    a[...,3]*=np.clip(np.minimum.reduce([x,y,w-1-x,h-1-y])/r,0,1);return Image.fromarray(a.round().astype('uint8'))
for n in 'hero-schwarz hero-weiss front-uhr schwarz-nacht weiss-kalender schwarz-mond weiss-wetter duo-weiss duo-schwarz widmung rueckseite aus-schwarz umfang teil-d teil-g teil-gv teil-s teil-r teil-gs teil-ds teil-ss teil-rs'.split():
    g=Image.open(f'roh/{n}.png').convert('RGBA')
    for l in('','-de','-en'):
        f=f'roh/{n}{l}.png'
        if not os.path.exists(f):
            assert n in("rueckseite","aus-schwarz") or n[:5]=="teil-" and l,f
            continue
        i=Image.open(f).convert('RGBA') if n=='teil-d' else g.copy()
        if l and n!='teil-d':
            t=Image.open(f).convert('RGBA');m=np.array(t)[...,3]>250;m[:]=m&(np.array(g)[...,3]>250)
            i.paste(t,(0,0),Image.fromarray((m*255).astype('uint8')))
        rand(i).save(Z+n+l+'.webp',quality=88,method=6,alpha_quality=95)
def grund(W,H,cx,cy,rx,ry,st=(52,36,16)):
    y,x=np.mgrid[0:H,0:W];im=np.array([6,6,8])+np.exp(-(((x-cx)/rx)**2+((y-cy)/ry)**2))[...,None]*np.array(st)
    return Image.fromarray((im+np.random.default_rng(1).normal(0,.6,im.shape)).clip(0,255).astype('uint8')).convert('RGBA')
b=grund(1200,630,600,360,480,250);i=rand(Image.open('roh/og.png'),30);b.alpha_composite(i,(150,35));b.convert('RGB').save(Z+'og.jpg',quality=90)
# E-Mail: Muster bleibt, links und rechts je eine Uhr, Mitte frei fuer den Schriftzug
b=Image.open('../website_Kopie_1229/assets/img/mail-banner.jpg').convert('RGBA')
for n in('hero-schwarz','hero-weiss'):
    i=rand(Image.open(f'roh/{n}.png'));i.thumbnail((345,210),3)
    b.alpha_composite(i,(20 if 'schwarz' in n else 1100-i.width,(380-i.height)//2))
b.convert('RGB').save(Z+'mail-banner.jpg',quality=90)
for k in range(1,11): Image.open(f'../webseite-bilder/alltag/life-{k}.png').resize((1376,774),3).save(f'{Z}life-{k}.webp',quality=88,method=6)

# Handy-Szene: Uhr von vorne, ihre Bildschirme und die App
Image.open('roh/flach-schwarz-2.png').convert('RGBA').resize((1200,690),3).save(Z+'uhr-vorne.webp',quality=88,method=6)
for l,e in(('ar',''),('de','-de'),('en','-en')):
    for a,b in((f'{l}-dev-2','uhr-zeiten'),(f'{l}-azan-uhr','uhr-azan'),(f'{l}-azan','app-azan')): Image.open(f'ui/{a}.png').convert('RGB').save(Z+b+e+'.webp',quality=90,method=6)
