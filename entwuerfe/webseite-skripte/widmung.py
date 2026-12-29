import sys,base64,subprocess,pathlib
R=pathlib.Path(__file__).resolve().parent;sys.path.insert(0,str(R/'../../tools'));import ihda
F=(R/'../../website/fonts').resolve()
T={'ar':('إهداء','إلى أبي الغالي',['جعل الله كل أذان تسمعه نورا في قلبك','وكل صلاة تصليها في ميزان حسناتك'],'ابنك المحب'),
'de':('WIDMUNG','Für meinen lieben Vater',['Möge Allah jeden Azan, den du hörst,','zu einem Licht in deinem Herzen machen','und jedes Gebet, das du sprichst,','auf die Waage deiner guten Taten legen.'],'Dein dich liebender Sohn'),
'en':('DEDICATION','To my dear father',['May Allah make every adhan you hear','a light in your heart, and every prayer','you pray a weight on the scale','of your good deeds.'],'Your loving son')}
bg=base64.b64encode((R/'../../website/assets/img/noir.webp').read_bytes()).decode()
for l,(t,h,b,s) in T.items():
    ar=l=='ar'
    c=f"""<!doctype html><html lang={l} dir={'rtl' if ar else 'ltr'}><meta charset=utf-8><style>
@font-face{{font-family:A;src:url(file://{F}/Amiri-Regular.woff2)}}@font-face{{font-family:A;font-weight:700;src:url(file://{F}/Amiri-Bold.woff2)}}
@font-face{{font-family:M;src:url(file://{F}/Marcellus-Regular.woff2)}}@font-face{{font-family:J;src:url(file://{F}/JosefinSans-Variable.woff2);font-weight:100 700}}
html,body{{margin:0;width:480px;height:320px;overflow:hidden;background:#000 url(data:image/webp;base64,{bg}) center/cover}}
body{{display:flex;flex-direction:column;align-items:center;justify-content:center;color:#FFF4E6;text-align:center;font-family:{'A' if ar else 'J'},Amiri,serif}}
.box{{position:absolute;inset:6px;border:1px solid #E8A04E99;border-radius:10px}}.box::after{{content:"";position:absolute;inset:4px;border:1px solid #E8A04E44;border-radius:7px}}
h1{{margin:0;color:#E8A04E;font:{'700 34px/1.25 A' if ar else '400 24px/1.4 M;letter-spacing:3px'}}}i{{width:150px;height:1px;background:linear-gradient(90deg,transparent,#E8A04E,transparent);margin:2px 0 8px}}
h2{{margin:0 0 6px;font:{'700 32px/1.4 A' if ar else '400 29px/1.3 M'}}}p{{margin:0;font-size:{'27px;line-height:1.5' if ar else '20px;line-height:1.4'}}}.s{{margin-top:10px;color:#E8A04E;{'' if ar else 'font-family:M;'}}}</style>
<div class=box></div><h1>{t}</h1><i></i><h2>{h}</h2>{''.join(f'<p>{x}</p>' for x in b)}<p class=s>{s}</p>"""
    f=R/'ui/tmp.html';f.write_text(c,encoding='utf-8')
    subprocess.run(['google-chrome','--headless=new','--no-sandbox','--hide-scrollbars','--force-device-scale-factor=2','--allow-file-access-from-files','--window-size=480,320',f'--screenshot={R}/ui/{l}-widmung.png',f.as_uri()],check=True,capture_output=True);f.unlink()
from PIL import Image;Image.new('RGB',(480,320),(3,3,4)).save(R/'ui/aus.png')
