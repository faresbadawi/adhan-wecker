# Baut website/assets/bilal-{weiss,schwarz}.3mf aus dem neuen Modell (Einheit wie bisher: 1 = 1 cm in der Ansicht)
import json,base64,zipfile,os,numpy as np
R=os.path.dirname(os.path.abspath(__file__));d=json.load(open(R+'/../prospekt-skripte/streifen.json'))
n=np.array([0,.894427191,.4472135955]);V=np.array([0,-.4472135955,.894427191])
teile=[]
for b in d['bodies']:
    i=b['id'];s=d['shapes'][b['shape']]
    if 'stecker' in i or 'schieber' in i: continue
    v=np.frombuffer(base64.b64decode(s['positions']),'<f4').reshape(-1,3).astype(float)@np.array(b['matrix']).reshape(4,4)[:3,:3]+b['matrix'][12:15]
    f=np.frombuffer(base64.b64decode(s['indices']),'<u4').reshape(-1,3)
    if 'anzeige' in i: # nur das Glas
        f=np.concatenate([f[q['first']:q['first']+q['count']] for q in s['faces'] if q.get('color')=='#15171a']);nam,k='Glas_54',3
    elif '.gold' in i: nam,k='Gold_'+i[9:12],0
    elif 'buchsen' in i: nam,k='USB_C',2
    else: nam,k='Koerper_'+i[9:12],1
    v,inv=np.unique(v.round(3),axis=0,return_inverse=True);f=inv.reshape(-1)[f]
    f=f[(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2])]
    u,inv=np.unique(f,return_inverse=True);teile.append((nam,k,v[u],inv.reshape(-1,3)))
# dunkle Platine hinter dem Glas, damit man durch die Loecher hinten nicht das Glas sieht
g=[t for t in teile if t[0]=='Glas_54'][0][2];x0,x1=g[:,0].min()+1,g[:,0].max()-1;w=g@V
c=np.array([[x,0,0]+V*a+n*t for t in(76,82) for a in(w.min()+1,w.max()-1) for x in(x0,x1)])
q=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]
teile.append(('Platine',3,c,np.array([t for a in q for t in((a[0],a[2],a[1]),(a[0],a[3],a[2]))])))
for name,farbe in(('weiss','#F4F0E8'),('schwarz','#141416')):
    x=['<?xml version="1.0" encoding="UTF-8"?><model unit="centimeter" xml:lang="de" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><resources><basematerials id="1">']
    x+=[f'<base name="{a}" displaycolor="{h}FF"/>' for a,h in(('Gold','#FFB400'),('Gehaeuse',farbe),('Metall','#B9BCC0'),('Glas','#050506'))]+['</basematerials>']
    for j,(nam,k,v,f) in enumerate(teile):
        x.append(f'<object id="{j+2}" type="model" name="{nam}" pid="1" pindex="{k}"><mesh><vertices>'+''.join('<vertex x="%.4f" y="%.4f" z="%.4f"/>'%tuple(p/10) for p in v)+'</vertices><triangles>'+''.join('<triangle v1="%d" v2="%d" v3="%d"/>'%tuple(t) for t in f)+'</triangles></mesh></object>')
    x.append('</resources><build>'+''.join(f'<item objectid="{j+2}"/>' for j in range(len(teile)))+'</build></model>')
    with zipfile.ZipFile(f'{R}/../../website/assets/bilal-{name}.3mf','w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        z.writestr('[Content_Types].xml','<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
        z.writestr('_rels/.rels','<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
        z.writestr('3D/3dmodel.model',''.join(x))
    print(name,os.path.getsize(f'{R}/../../website/assets/bilal-{name}.3mf'),[(t[0],len(t[3])) for t in teile])
