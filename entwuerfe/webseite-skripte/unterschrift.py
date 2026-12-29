# „Fares“ (Tangerine) und „فارس“ (Sindbad, auf dem PC installiert) in Gold für Webseite, E-Mails und Bestellseite. PNG, weil E-Mails kein SVG zeigen. Tangerine: Google Fonts (OFL), beim Erstellen online geladen.
import subprocess,pathlib,tempfile
from PIL import Image
Z=pathlib.Path(__file__).resolve().parent/'../../website/assets/img'
for l,txt,font,size in(('ar','فارس','Sindbad',400),('de','Fares','Tangerine',460)):
    h=f'''<!doctype html><meta charset=utf-8><link rel=stylesheet href="https://fonts.googleapis.com/css2?family={font}"><style>body{{margin:0;width:1400px;height:1000px;display:grid;place-items:center;background:transparent;font:{size}px/2 {font};color:#e8cf9c;-webkit-text-stroke:{1.5 if l=="ar" else 0}px #e8cf9c}}</style><div dir={"rtl" if l=="ar" else "ltr"}>{txt}</div>'''
    with tempfile.TemporaryDirectory() as d:
        p=pathlib.Path(d)/'a.html';p.write_text(h,encoding='utf-8')
        subprocess.run(['google-chrome','--headless=new','--hide-scrollbars','--default-background-color=00000000','--virtual-time-budget=10000',f'--user-data-dir={d}/c','--window-size=1400,1000',f'--screenshot={d}/a.png',p.as_uri()],check=True,capture_output=True,timeout=40)
        i=Image.open(f'{d}/a.png').convert('RGBA');i=i.crop(i.getbbox());i.thumbnail((500,215),Image.LANCZOS)
        o=Image.new('RGBA',(570,255),(232,207,156,0));o.paste(i,((570-i.width)//2,(255-i.height)//2));o.save(Z/f'name-{l}.png',optimize=True);print(l,i.size)
