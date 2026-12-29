# Flache Kopfbilder fuer die E-Mails: Name auf der einen Seite, beide Uhren auf der anderen, feines Bilal-Muster laeuft aus. JPG, weil nicht jedes Mailprogramm WebP zeigt.
import base64,re,subprocess,pathlib,tempfile
from PIL import Image
R=pathlib.Path(__file__).resolve().parent;W=R/'../../website';Z=W/'assets/img'
b=lambda p:base64.b64encode(pathlib.Path(p).read_bytes()).decode()
mu=re.search(r'<g fill.*</g>',(W/'assets/muster-bilal.svg').read_text(),re.S)[0].replace('stroke="#C9A45C"','stroke="#e3b566"').replace('stroke-width="1.6"','stroke-width="1.9"')
tag={'ar':'ساعة الأذان الذكية','de':'Die smarte Azan-Uhr','en':'The smart Azan clock'}
F=''.join(f"@font-face{{font-family:{n};font-weight:{w};src:url(data:font/woff2;base64,{b(W/'fonts'/d)})}}" for n,w,d in(('A',400,'Amiri-Regular.woff2'),('A',700,'Amiri-Bold.woff2'),('M',400,'Marcellus-Regular.woff2')))
def bild(l):
    H=440 if l else 200;ar=l=='ar'
    cx=(1145 if ar else 375) if l else 760      # Mitte der Schrift
    ux=20 if ar else 730                         # linke Kante der Uhren
    s='' if ar else '-'+str(l)
    uh=''.join(f'<img src="data:image/webp;base64,{b(Z/(n+s+".webp"))}" style="left:{ux+x}px">' for n,x in(('hero-schwarz',0),('hero-weiss',385))) if l else ''
    schrift=f'<div class=n style="top:14px" lang=ar>بلال</div><div class=e style="top:228px">BILAL</div><div class=t style="top:{278 if ar else 288}px;font:{"44px/1.6 A" if ar else "38px/1.6 M"}" {"dir=rtl" if ar else ""}>{tag[l]}</div>' if l else '<div class=n style="top:0;font-size:98px;line-height:1.45" lang=ar>بلال</div><div class=e style="top:146px;font-size:22px">BILAL</div>'
    return H,f'''<!doctype html><meta charset=utf-8><style>{F}
body{{margin:0;width:1520px;height:{H}px;background:#0b0a09;overflow:hidden;position:relative;color:#e8c27a}}svg,.g{{position:absolute;inset:0}}
.g{{background:radial-gradient(520px 200px at {ux+385}px 330px,#3a2810cc,transparent)}}img{{position:absolute;width:385px;height:330px;object-fit:contain;top:62px}}
.n,.e,.t{{position:absolute;left:{cx-350}px;width:700px;text-align:center}}.n{{font:700 158px/1.35 A;direction:rtl}}.e{{font:32px/1.2 M;letter-spacing:20px;text-indent:20px;color:#e8a04e}}.t{{color:#e0d0ba}}</style>
{'<div class=g></div>' if l else ''}<svg width=1520 height={H}><defs><pattern id=p width=190 height=190 patternUnits=userSpaceOnUse x=0 y=-20><g transform="scale(.76)">{mu}</g></pattern>
<linearGradient id=v x2=0 y2=1><stop offset=0 stop-color=#fff /><stop offset=.45 stop-color=#fff stop-opacity=.6 /><stop offset=1 stop-color=#fff stop-opacity=0 /></linearGradient>
<radialGradient id=m gradientUnits=userSpaceOnUse cx=0 cy=0 r=1 gradientTransform="translate({cx} {H*.45}) scale({400 if l else 330} {H*.62})"><stop offset=0 stop-color=#000 /><stop offset=.5 stop-color=#000 stop-opacity=.95 /><stop offset=1 stop-color=#000 stop-opacity=0 /></radialGradient>
<mask id=c><rect width=1520 height={H} fill=url(#v) /><rect width=1520 height={H} fill=url(#m) /></mask></defs><g mask=url(#c)><rect width=1520 height={H} fill=url(#p) opacity=.6 /></g></svg>
{schrift}{uh}'''
# Handy: Name oben in der Mitte, darunter gross die gewaehlte Uhr (oder beide)
def hoch(l,welche):
    H=560;ar=l=='ar';s='' if ar else '-'+l
    im=lambda n,x,w,t:f'<img src="data:image/webp;base64,{b(Z/(n+s+".webp"))}" style="left:{x}px;top:{t}px;width:{w}px;height:{round(w*.8)}px">'
    uh=im('hero-schwarz',12,400,205)+im('hero-weiss',408,400,205) if welche=='beide' else im('hero-'+welche,160,500,158)
    return H,f'''<!doctype html><meta charset=utf-8><style>{F}
body{{margin:0;width:820px;height:{H}px;background:#0b0a09;overflow:hidden;position:relative;color:#e8c27a}}svg,.g{{position:absolute;inset:0}}.g{{background:radial-gradient(420px 190px at 410px 430px,#4a3214cc,transparent)}}img{{position:absolute;object-fit:contain}}
.n,.e{{position:absolute;width:100%;text-align:center}}.n{{top:6px;font:700 104px/1.4 A;direction:rtl}}.e{{top:148px;font:23px/1.2 M;letter-spacing:15px;text-indent:15px;color:#e8a04e}}</style>
<div class=g></div><svg width=820 height={H}><defs><pattern id=p width=190 height=190 patternUnits=userSpaceOnUse x=30 y=-20><g transform="scale(.76)">{mu}</g></pattern><linearGradient id=v x2=0 y2=1><stop offset=0 stop-color=#fff /><stop offset=.4 stop-color=#fff stop-opacity=.55 /><stop offset=.9 stop-color=#fff stop-opacity=0 /></linearGradient>
<radialGradient id=m gradientUnits=userSpaceOnUse cx=0 cy=0 r=1 gradientTransform="translate(410 95) scale(300 150)"><stop offset=0 stop-color=#000 /><stop offset=.5 stop-color=#000 stop-opacity=.95 /><stop offset=1 stop-color=#000 stop-opacity=0 /></radialGradient><mask id=c><rect width=820 height={H} fill=url(#v) /><rect width=820 height={H} fill=url(#m) /></mask></defs><g mask=url(#c)><rect width=820 height={H} fill=url(#p) opacity=.55 /></g></svg>
<div class=n lang=ar>بلال</div><div class=e>BILAL</div>{uh}'''
def foto(d,W,H,h,n):
    p=pathlib.Path(d)/(n+'.html');p.write_text(h,encoding='utf-8')
    subprocess.run(['google-chrome','--headless=new','--no-sandbox','--hide-scrollbars',f'--user-data-dir={d}/{n}',f'--window-size={W},{H}',f'--screenshot={d}/{n}.png',p.as_uri()],check=True,capture_output=True)
    Image.open(f'{d}/{n}.png').convert('RGB').crop((0,0,W,H)).save(Z/(n+'.jpg'),quality=84,progressive=True,optimize=True)
from concurrent.futures import ThreadPoolExecutor
with tempfile.TemporaryDirectory() as d,ThreadPoolExecutor(4) as x:
    jobs=[(1520,*bild(l),n) for l,n in(('ar','mail-breit-ar'),('de','mail-breit-de'),('en','mail-breit-en'),(None,'mail-schmal'))]+[(820,*hoch(l,w),f'mail-hoch-{w}-{l}') for l in('ar','de','en') for w in('beide','schwarz','weiss')]
    list(x.map(lambda j:foto(d,*j),jobs))
