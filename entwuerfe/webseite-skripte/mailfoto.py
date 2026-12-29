# Bilder fuer die Angebots-E-Mail: Lieferumfang (Bilal mit Kabel, Widmung) und die Logos. Logos: simple-icons (CC0), Ordner als Argument.
import base64,re,subprocess,pathlib,tempfile,sys
from PIL import Image
R=pathlib.Path(__file__).resolve().parent;W=R/'../../website';Z=W/'assets/img';I=pathlib.Path(sys.argv[1])
b=lambda p:base64.b64encode(pathlib.Path(p).read_bytes()).decode()
ico=lambda n:re.search(r'<path d="([^"]+)"',(I/(n+'.svg')).read_text())[1]
svg=lambda n,h,c,s='',v='0 0 24 24':f'<svg viewBox="{v}" height="{h}" style="{s}"><path fill="{c}" d="{ico(n)}"/></svg>'
F=''.join(f"@font-face{{font-family:{n};src:url(data:font/woff2;base64,{b(W/'fonts'/d)})}}" for n,d in(('A','Amiri-Regular.woff2'),('M','Marcellus-Regular.woff2')))
def foto(d,w,h,html,name,png):
    p=pathlib.Path(d)/(name+'.html');p.write_text(html,encoding='utf-8')
    subprocess.run(['google-chrome','--headless=new','--hide-scrollbars','--default-background-color=00000000',f'--user-data-dir={d}/{name}',f'--window-size={w},{h}',f'--screenshot={d}/{name}.png',p.as_uri()],check=True,capture_output=True)
    im=Image.open(f'{d}/{name}.png').crop((0,0,w,h))
    im.save(Z/(name+'.png'),optimize=True) if png else im.convert('RGB').save(Z/(name+'.jpg'),quality=86,progressive=True,optimize=True)
T={'ar':('بلال مع كابل USB','إهداء شخصي'),'de':('Bilal mit USB-Kabel','Persönliche Widmung'),'en':('Bilal with USB cable','Personal dedication')}
def umfang(l):
    s='' if l=='ar' else '-'+l;ar=l=='ar'
    k=lambda n,t:f'<div class=k><div class=b><img src="data:image/webp;base64,{b(Z/(n+s+".webp"))}"></div><p>{t}</p></div>'
    return f'''<!doctype html><meta charset=utf-8><style>{F}body{{margin:0;width:1040px;height:500px;background:#0b0a09;display:flex;gap:24px;{"direction:rtl;" if ar else ""}}}
.k{{flex:1;border:2px solid #3a2f1c;border-radius:32px;box-sizing:border-box;background:radial-gradient(300px 190px at 50% 47%,#5a3f1a,#1b140b 75%,#15110b);text-align:center;color:#e8c27a}}
.b{{height:390px;display:flex;align-items:center;justify-content:center}}img{{max-width:452px;max-height:366px}}p{{margin:0;font:{"40px/1.7 A" if ar else "33px/1.9 M"}}}</style>{k('umfang',T[l][0])}{k('widmung',T[l][1])}'''
MC='<svg viewBox="0 0 38 24" height="46"><circle cx="12" cy="12" r="11.500" fill="#EB001B"/><circle cx="26" cy="12" r="11.500" fill="#F79E1B"/><path d="M19 2.900a11.500 11.500 0 0 1 0 18.200 11.500 11.500 0 0 1 0-18.200z" fill="#FF5F00"/></svg>'
chips=[svg('visa',84,'#1A1F71'),MC,svg('googlepay',92,'#3C4043'),svg('paypal',42,'#003087')+'<b style="color:#003087">PayPal</b>',svg('revolut',38,'#111')+'<b style="color:#111">Revolut</b>']
zahlen=f'''<!doctype html><meta charset=utf-8><style>body{{margin:0;width:1040px;height:84px;display:flex;gap:14px;background:transparent}}div{{height:84px;border-radius:18px;background:#fff;display:flex;align-items:center;justify-content:center;gap:9px;flex:1.000;overflow:hidden;font:32px "Inter","Noto Sans",sans-serif}}div:nth-child(n+4){{flex:1.350}}</style>'''+''.join(f'<div>{c}</div>' for c in chips)
wa=f'<!doctype html><style>body{{margin:0;width:72px;height:72px;background:transparent}}svg{{display:block}}</style>{svg("whatsapp",72,"#25D366")}'
with tempfile.TemporaryDirectory() as d:
    for l in T: foto(d,1040,500,umfang(l),'mail-umfang-'+l,False)
    foto(d,1040,84,zahlen,'mail-zahlen',True);foto(d,500,72,wa,'mail-whatsapp',True)
    i=Image.open(Z/'mail-whatsapp.png');i.crop((0,0,72,72)).save(Z/'mail-whatsapp.png',optimize=True)
