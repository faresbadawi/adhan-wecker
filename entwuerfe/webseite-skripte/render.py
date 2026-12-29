# Produktbild vom neuen kleinen Bilal, freigestellt mit Schatten.
# blender -b -P render.py -- '{"farbe":"schwarz","ui":"/pfad.png","dreh":24,"hoch":14,"w":1470,"h":842,"sm":400,"out":"x.png"}'
import bpy,sys,json,base64,math,os,numpy as np
from mathutils import Vector,Matrix
o=dict(farbe='schwarz',ui='',dreh=24,hoch=14,rund=0,w=1470,h=842,sm=400,lens=95,out='x.png',rand=1.12,licht=0,schatten=1)
o.update(json.loads(sys.argv[-1]))
R=os.path.dirname(os.path.abspath(__file__))
d=json.load(open(R+'/../prospekt-skripte/streifen.json'))
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def lin(h): return (*[(int(h[i:i+2],16)/255)**2.2 for i in(1,3,5)],1)
def mat(h,met=0,ro=.5):
    m=bpy.data.materials.new(h); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value=lin(h); b.inputs['Metallic'].default_value=met; b.inputs['Roughness'].default_value=ro; return m
MA=[mat('#d6a64a',.55,.34), mat('#0c0c0e',0,.45) if o['farbe']=='schwarz' else mat('#f1ece2',0,.5), mat('#050506',0,.25), mat('#0b0b0c'), mat('#b9bcc0',.8,.3),mat('#1d3a5c',.1,.45)]
if o['farbe']=='schwarz': MA[1].node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=.2
n=np.array([0,.894427191,.4472135955]);V=np.array([0,-.4472135955,.894427191])
M=Matrix.Rotation(math.radians(o['dreh']),4,'Z')@Matrix.Translation((0,-60,0))
ecken=[]
SZ=o.get('szene','');ZUG=[0.];TEIL=['']
M2=Matrix.Translation(o.get('ort2',(98,-92,0)))@Matrix.Rotation(math.radians(o.get('dreh2',150)),4,'Z')@Matrix.Translation((0,-60,0))
def dazu(me):
    q=bpy.data.objects.new('o',me); q.matrix_world=M@Matrix.Translation((0,ZUG[0],0)); sc.collection.objects.link(q);q['teil']=TEIL[0]
    if SZ=='paar' and me.name[:2]!='ui':
        q=bpy.data.objects.new('o2',me);q.matrix_world=M2;sc.collection.objects.link(q)
for b in d['bodies']:
    i=b['id'];s=d['shapes'][b['shape']]
    v=np.frombuffer(base64.b64decode(s['positions']),'<f4').reshape(-1,3).astype(float)@np.array(b['matrix']).reshape(4,4)[:3,:3]+b['matrix'][12:15]
    f=np.frombuffer(base64.b64decode(s['indices']),'<u4').reshape(-1,3)
    if SZ=='aufbau': ZUG[0]=88. if 'gehaeuse' in i else 0. if 'anzeige' in i or 'stecker' in i else -70.
    if SZ in('aufbau','lagen') and 'stecker' in i: continue
    TEIL[0]='g' if 'gehaeuse' in i else 'd' if 'anzeige' in i else 'r'
    if SZ=='paar' and 'gehaeuse' in i: ecken+=[M2@Vector(p) for p in v[::7]]
    if 'gehaeuse' in i or SZ=='aufbau': ecken+=[M@Vector(p+[0,ZUG[0],0]) for p in v[::7]]
    me=bpy.data.meshes.new('m');keep=[];mi=[]
    for m in MA: me.materials.append(m)
    for q in s['faces']:
        h=q.get('color') or b['color'];t=f[q['first']:q['first']+q['count']]
        if 'anzeige' in i and h in('#fff4e2','#f09c42','#9a8b7a','#26272b'): continue
        k=0 if '.gold' in i else 1 if '.schwarz' in i or 'riegel' in i else 4 if 'buchsen' in i else 2 if h=='#15171a' else 3
        if SZ in('aufbau','lagen') and 'anzeige' in i and h!='#15171a': k=5 if h=='#2b4a6b' else 4
        elif 'anzeige' in i and h!='#15171a': t=t[((v[t]@n).max(1)<84.3)]
        keep+=t.tolist();mi+=[k]*len(t)
    me.from_pydata(v.tolist(),[],keep);me.polygons.foreach_set('material_index',mi);me.update();dazu(me)
ZUG[0]=0.;TEIL[0]='d'
if o['ui'] or o.get('uis'):
    x0,x1,v0,v1,t=-36.72,36.72,-27.83,21.13,84.42
    me=bpy.data.meshes.new('ui');me.from_pydata([tuple(np.array([x,0,0])+V*w+n*t) for x,w in((x1,v0),(x0,v0),(x0,v1),(x1,v1))],[],[(0,1,2,3)]);uv=me.uv_layers.new()
    for k,c in enumerate(((0,0),(1,0),(1,1),(0,1))):uv.data[k].uv=c
    m=bpy.data.materials.new('ui');m.use_nodes=True;nt=m.node_tree;nt.nodes.clear()
    T=nt.nodes.new('ShaderNodeTexImage');T.image=bpy.data.images.load(o['ui'] or o['uis'][0][0]);T.interpolation='Cubic';E=nt.nodes.new('ShaderNodeEmission');O=nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(T.outputs[0],E.inputs[0]);nt.links.new(E.outputs[0],O.inputs[0]);me.materials.append(m);dazu(me)
LI=o['licht'] or (.62 if o['farbe']=='schwarz' else .64)
def rund_box(b,h,t,r,m,n=10):
    P=[(sx*(b/2-r)+r*math.cos(a),sy*(h/2-r)+r*math.sin(a)) for sx,sy,a0 in((1,1,0),(-1,1,90),(-1,-1,180),(1,-1,270)) for a in[math.radians(a0+90*j/n) for j in range(n+1)]]
    k=len(P);me=bpy.data.meshes.new('b');me.from_pydata([(x,y,z) for z in(0,t) for x,y in P],[],[tuple(range(k))[::-1],tuple(range(k,2*k))]+[(j,(j+1)%k,k+(j+1)%k,k+j) for j in range(k)])
    me.materials.append(m);q=bpy.data.objects.new('b',me);sc.collection.objects.link(q)
    w=q.modifiers.new('w','BEVEL');w.width=min(t,b,h)*.12;w.segments=3;w.limit_method='ANGLE';return q
if SZ=='umfang':
    KB=mat('#101012',0,.55);ME=mat('#c9ccd0',.9,.28)
    cu=bpy.data.curves.new('k','CURVE');cu.dimensions='3D';cu.bevel_depth=1.75;cu.bevel_resolution=6;cu.resolution_u=24
    cx,cy=0,82;p=[(-34,cy+30,1.8),(-20,cy+27,1.8)]
    for j in range(0,3*12+5): a=math.radians(90-j*30);rr=20+1.2*math.sin(j*.9);p.append((cx+rr*1.25*math.cos(a),cy+rr*.8*math.sin(a),1.8+j*.17))
    a_=p[-1];p+=[(a_[0]+18,a_[1]+3,3),(a_[0]+30,a_[1]+8,1.9)]
    sp=cu.splines.new('NURBS');sp.points.add(len(p)-1)
    for pt,c_ in zip(sp.points,p): pt.co=(*c_,1)
    sp.use_endpoint_u=True;sp.order_u=4;cu.materials.append(KB);q=bpy.data.objects.new('k',cu);sc.collection.objects.link(q)
    def stecker(e,vor,b,l,me_b,me_l,me_t):
        r=Vector((e[0]-vor[0],e[1]-vor[1],0)).normalized();an=math.atan2(r.y,r.x)
        for ln,br,dk,ab,m_ in((l,b,6 if me_t>3 else 5,0,KB),(me_l,me_b,me_t,l,ME)):
            q=rund_box(ln,br,dk,min(1.2,br/3),m_);z=(6 if me_t>3 else 5)/2-dk/2+.1;q.matrix_world=Matrix.Translation(Vector((e[0],e[1],z))+r*(ab+ln/2))@Matrix.Rotation(an,4,'Z')
        ecken.append(Vector((e[0],e[1],0))+r*(l+me_l))
    stecker(p[0],p[1],10,20,8.3,6.6,2.5);stecker(p[-1],p[-2],15,24,12,12,4.5)
if SZ=='handy':
    b,h=71.,71*1298/600+0;q=rund_box(b+5,h+5,8,10,mat('#17171a',.6,.3));PH=Matrix.Translation((-116,58,(h+5)/2*math.cos(math.radians(14))+1))@Matrix.Rotation(math.radians(20),4,'Z')@Matrix.Rotation(math.radians(90-14),4,'X')@Matrix.Rotation(math.radians(180),4,'Y')
    q.matrix_world=PH@Matrix.Translation((0,0,-8))
    g=rund_box(b,h,.25,8,mat('#000000'));g.modifiers.clear();g.matrix_world=PH
    me=g.data;uv=me.uv_layers.new()
    for l_ in me.loops: c_=me.vertices[l_.vertex_index].co;uv.data[l_.index].uv=(c_.x/b+.5,c_.y/h+.5)
    m=bpy.data.materials.new('app');m.use_nodes=True;nt=m.node_tree;nt.nodes.clear();T2=nt.nodes.new('ShaderNodeTexImage');T2.image=bpy.data.images.load(o['app']);E=nt.nodes.new('ShaderNodeEmission');O=nt.nodes.new('ShaderNodeOutputMaterial');nt.links.new(T2.outputs[0],E.inputs[0]);nt.links.new(E.outputs[0],O.inputs[0]);me.materials[0]=m
    ecken+=[PH@Vector((x,y,z)) for x in(-b/2-3,b/2+3) for y in(-h/2-3,h/2+3) for z in(0,-8)]
if SZ=='lagen':
    TEIL[0]='s';SX,SZ_=14,27;Y=43
    def scheibe(r0,r1,y0,y1,m,k=64):
        me=bpy.data.meshes.new('s');P=[(SX+r*math.cos(2*math.pi*j/k),y,SZ_+r*math.sin(2*math.pi*j/k)) for r,y in((r0,y0),(r1,y1)) for j in range(k)]
        me.from_pydata(P,[],[(j,(j+1)%k,k+(j+1)%k,k+j) for j in range(k)]);me.materials.append(m);me.polygons.foreach_set('use_smooth',[True]*k);dazu(me)
    KO=mat('#1a1a1c',0,.6);SI=mat('#a9acb0',.85,.32);GU=mat('#0a0a0b',0,.3);GO=MA[0]
    for a in((22.5,22.5,Y-3,Y,SI),(22.5,20.5,Y,Y+.6,SI),(20.5,19,Y+.6,Y+2,GU),(19,16.5,Y+2,Y+.4,GU),(16.5,8,Y+.4,Y-5,KO),(8,6,Y-5,Y-3.2,GO),(6,.01,Y-3.2,Y-2,GO),(22.5,17,Y-3,Y-9,SI),(17,17,Y-9,Y-14,SI),(17,.01,Y-14,Y-14,SI)): scheibe(*a)
    x=38.5;me=bpy.data.meshes.new('halt');me.from_pydata([tuple(np.array([a,0,0])+V*w+n*84.42) for a,w in((x,-29.4),(-x,-29.4),(-x,22.7),(x,22.7))],[],[(0,1,2,3)])
    H=bpy.data.materials.new('H');H.use_nodes=True;H.node_tree.nodes.clear();hn=H.node_tree.nodes.new('ShaderNodeHoldout');ho=H.node_tree.nodes.new('ShaderNodeOutputMaterial');H.node_tree.links.new(hn.outputs[0],ho.inputs[0]);me.materials.append(H);TEIL[0]='h';dazu(me)
def area(loc,tar,e,sx,sy,col=(1,.95,.88)):
    e*=LI
    l=bpy.data.lights.new('l','AREA');l.shape='RECTANGLE';l.energy=e;l.size=sx;l.size_y=sy;l.color=col
    q=bpy.data.objects.new('l',l);q.location=loc;q.rotation_euler=(Vector(tar)-Vector(loc)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(q)
if o['schatten']:
    bpy.ops.mesh.primitive_plane_add(size=6000,location=(0,0,-.2));bpy.context.object.is_shadow_catcher=True
area((0,330,420),(0,0,30),1.9e6,420,140); area((0,620,560),(0,30,40),3.2e6,700,260)
area((300,-160,260),(40,0,40),.45e6,120,220,(1,.78,.5)); area((-300,-160,260),(-40,0,40),.45e6,120,220,(1,.78,.5)); area((330,300,120),(0,0,40),.45e6,200,200); area((-330,300,120),(0,0,40),.45e6,200,200)
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;B=w.node_tree.nodes['Background'].inputs;B[0].default_value=(1,.95,.88,1);B[1].default_value=.22*LI
# Kamera: Blickrichtung aus 'hoch', dann Mitte und Abstand so, dass das Geraet ins Bild passt
cd=bpy.data.cameras.new('c');cam=bpy.data.objects.new('c',cd);sc.collection.objects.link(cam);sc.camera=cam;cd.lens=o['lens'];cd.sensor_width=36;cd.clip_end=9000
a=math.radians(o['hoch']);ri=Vector((0,math.cos(a),math.sin(a)));q=(-ri).to_track_quat('-Z','Y')@Matrix.Rotation(math.radians(o['rund']),3,'Z').to_quaternion()
cam.rotation_mode='QUATERNION';cam.rotation_quaternion=q;I=q.inverted();asp=o['w']/o['h'];hw=18/o['lens'];hh=hw/asp
c=Vector((0,0,33));D=600
for _ in range(30):
    P=[I@(p-(c+ri*D)) for p in ecken];X=[p.x/-p.z for p in P];Y=[p.y/-p.z for p in P]
    c+=q@Vector(((max(X)+min(X))/2*D,(max(Y)+min(Y))/2*D,0)); D*=max((max(X)-min(X))/2/hw,(max(Y)-min(Y))/2/hh)*o['rand']
cam.location=c+ri*D
if SZ=='lagen':
    cd.type='ORTHO';P=[I@(p-c) for p in ecken];X=[p.x for p in P];Y_=[p.y for p in P];c+=q@Vector(((max(X)+min(X))/2,(max(Y_)+min(Y_))/2,0));W_=max(max(X)-min(X),(max(Y_)-min(Y_))*asp)*o['rand']
    cd.ortho_scale=W_;cam.location=c+ri*900;e=I@(M.to_3x3()@Vector((0,1,0)));print('ACHSE je mm: x%',round(100*e.x/W_,4),'y%',round(-100*e.y/W_*asp,4),'Breite mm',round(W_,1))
if SZ=='aufbau':
    for nam,pt in(('gehaeuse',(0,95+88,72)),('bildschirm',(0,60,66)),('rueckwand',(0,25-70,62))):
        z=I@(M@Vector(pt)-cam.location);print('PUNKT',nam,round(50+z.x/-z.z/hw*50,1),round(50-z.y/-z.z/hh*50,1))
sc.render.engine='CYCLES';sc.cycles.samples=o['sm'];sc.cycles.use_denoising=False;sc.render.film_transparent=True
sc.render.resolution_x=o['w'];sc.render.resolution_y=o['h'];sc.view_settings.view_transform='Standard'
sc.render.image_settings.color_mode='RGBA'
# 'uis': [[bild, ausgabe], ...]: erstes Bild ganz, danach nur noch den Bereich des Bildschirms neu rechnen
uis=o.get('uis') or [[o['ui'],o['out']]]
BODEN=[x for x in sc.objects if x.type=='MESH' and x.is_shadow_catcher]
for k,(u,aus) in enumerate(uis):
    if SZ=='lagen':
        art=o['art'][k];teil=art[0]
        for x in sc.objects:
            if x.type!='MESH': continue
            z=x.get('teil','');da=z==teil or(z=='h' and art=='gv');x.hide_render=not da;x.visible_camera=not art.endswith('schatten')
        for x in BODEN: x.hide_render=not art.endswith('schatten');x.visible_camera=True
    if u: T.image=bpy.data.images.load(u)
    if k and SZ!='lagen':
        P=[I@(M@Vector(np.array([x,0,0])+V*w+n*84.42)-cam.location) for x in(-37.2,37.2) for w in(-28.4,21.7)]
        X=[.5+p.x/-p.z/hw/2 for p in P];Y=[.5+p.y/-p.z/hh/2 for p in P];r=sc.render
        r.use_border=True;r.use_crop_to_border=False;r.border_min_x,r.border_max_x,r.border_min_y,r.border_max_y=min(X),max(X),min(Y),max(Y)
    roh=aus+'.exr';ims=sc.render.image_settings;ims.file_format='OPEN_EXR';ims.color_depth='32';sc.render.filepath=roh;bpy.ops.render.render(write_still=True)
    # Glanzstellen weich begrenzen, ohne dass das Gold gruenlich wird (Farbton bleibt)
    q=bpy.data.images.load(roh);q.colorspace_settings.name='Non-Color';p=np.empty(q.size[0]*q.size[1]*4,'f4');q.pixels.foreach_get(p);p=p.reshape(-1,4)
    al=np.clip(p[:,3:],0,1);c=np.maximum(p[:,:3]/np.maximum(al,1e-5),0);mx=c.max(1,keepdims=True);t=.8
    c*=np.where(mx>t,(t+(1-t)*(1-np.exp(-(mx-t)/(1-t))))/np.maximum(mx,1e-6),1)
    c=np.where(c<=.0031308,c*12.92,1.055*np.power(np.maximum(c,1e-9),1/2.4)-.055)
    z=bpy.data.images.new('z',q.size[0],q.size[1],alpha=True);z.alpha_mode='STRAIGHT';z.pixels.foreach_set(np.concatenate([c,al],1).astype('f4').ravel());z.file_format='PNG';z.filepath_raw=aus;z.save();os.remove(roh);print('Saved',aus)
