"""The panel, close up, at night, wet: the big reed of a duduk with its bridle, the heavy drop that fell from it (the disc of the scales), and the instrument itself with the knobs in its finger holes.
   python3 tears.py OUTDIR PERCENT SAMPLES WHAT [x y w h [suffix]]
   WHAT: look = all of it; the parts for the plugin: panel (no knobs, no bridle, no runs, no tear at the lip), dry (panel without the rain on the instrument), turnJ (panel with the caps, no pointers, turned by J twentieths of 45 degrees),
   pointer (alone, all 37 places of its way), bridleK (panel with the bridle at K quarters of its way), maskK (where that bridle is seen)        1 unit = 100 panel units, camera high above, tilted a little (as in WUESTENWIND)"""
import sys,os,re; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, common as C; from common import *
from mathutils import Matrix
from scipy import ndimage as nd
out,pct,spp,what=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; os.makedirs(out,exist_ok=True)
s=C.reset(8); s.view_settings.view_transform='Raw'; s.view_settings.look='None'; N_=lambda nt,k:nt.nodes.new('ShaderNode'+k)
TILT=math.radians(13); DIST=34.
def U(px,py,z=0.):      # the place in the world, at height z, that the camera sees at this point of the panel
    a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,st_=math.cos(TILT),math.sin(TILT); d=(a,st_+b*ct,-ct+b*st_); t=(z-ct*DIST)/d[2]; return a*t,-st_*DIST+d[1]*t
st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,float)-a)/(b-a),0,1)); fine=pct>60
rng=np.random.default_rng(11); K_=int(re.sub(r'\D','',what) or 0); mode=re.sub(r'\d','',what); LOOK=mode=='look'; import json
# ---------------------------------------------------------------- wood: figure, grain, pores; wet = a coat with a skin of water
def timber(name,ramp,along=0,sc=1.,rough=.34,coat=.7,crough=.10,seed=0.,pores=.5,bump=.35,figure=1.,warp=.35,char=True,spec=.5,wander=.7,porew=.09,lines=.5,long_=1.,skin=False):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; tc=N_(nt,'TexCoord'); add=N_(nt,'VectorMath'); add.inputs[1].default_value=(seed*3.1,seed*1.7,seed*2.3); P=tc.outputs['Object']
    if skin: ga,gb,cv_=N_(nt,'Attribute'),N_(nt,'Attribute'),N_(nt,'CombineXYZ'); ga.attribute_name='gx'; gb.attribute_name='gy'; L(ga.outputs['Fac'],cv_.inputs[0]); L(gb.outputs['Fac'],cv_.inputs[1]); P=cv_.outputs[0]      # (strands that follow the shape)
    L(P,add.inputs[0]); P=add.outputs[0]
    # the fibres wander a little, as a tree grows
    mw=N_(nt,'Mapping'); k=[.9]*3; k[along]=.22; mw.inputs['Scale'].default_value=k; L(P,mw.inputs[0]); nw=N_(nt,'TexNoise'); nw.inputs['Scale'].default_value=1.; nw.inputs['Detail'].default_value=3; L(mw.outputs[0],nw.inputs['Vector']); su=N_(nt,'VectorMath'); su.operation='SUBTRACT'; su.inputs[1].default_value=(.5,.5,.5); L(nw.outputs['Color'],su.inputs[0]); mu=N_(nt,'VectorMath'); mu.operation='MULTIPLY'; k=[wander]*3; k[along]=0; mu.inputs[1].default_value=k; L(su.outputs[0],mu.inputs[0]); ad=N_(nt,'VectorMath'); L(P,ad.inputs[0]); L(mu.outputs[0],ad.inputs[1]); P=ad.outputs[0]
    def tex(stretch,scale,det=6,ro=.6,dist=0.):
        mp=N_(nt,'Mapping'); k=[1.,1.,1.]; k[along]=stretch; mp.inputs['Scale'].default_value=k; L(P,mp.inputs[0]); n=N_(nt,'TexNoise'); n.inputs['Scale'].default_value=scale*sc; n.inputs['Detail'].default_value=det; n.inputs['Roughness'].default_value=ro; n.inputs['Distortion'].default_value=dist; L(mp.outputs[0],n.inputs['Vector']); return n.outputs['Fac']
    def rng_(v,a,b_,c=0.,d=1.): q=N_(nt,'MapRange'); q.inputs[1].default_value=a; q.inputs[2].default_value=b_; q.inputs[3].default_value=c; q.inputs[4].default_value=d; L(v,q.inputs[0]); return q.outputs[0]
    def mth(op,a,b_): q=N_(nt,'Math'); q.operation=op; (setattr(q.inputs[0],'default_value',a) if isinstance(a,(int,float)) else L(a,q.inputs[0])); (setattr(q.inputs[1],'default_value',b_) if isinstance(b_,(int,float)) else L(b_,q.inputs[1])); return q.outputs[0]
    def mix(f,a,c,mode='MIX'): q=N_(nt,'Mix'); q.data_type='RGBA'; q.blend_type=mode; q.clamp_factor=True; L(f,q.inputs[0]) if not isinstance(f,(int,float)) else setattr(q.inputs[0],'default_value',f); L(a,q.inputs[6]); (setattr(q.inputs[7],'default_value',(*c,1)) if isinstance(c,tuple) else L(c,q.inputs[7])); return q.outputs[2]
    # year rings cut along the tree: bands that wander, close in some places and wide in others
    big=tex(.07,.75,3,.5,warp); ring=N_(nt,'Math'); ring.operation='FRACT'; L(mth('ADD',mth('MULTIPLY',big,19.*figure),mth('MULTIPLY',tex(.05,9,4,.6),.35)),ring.inputs[0]); ring=ring.outputs[0]; late=mth('MULTIPLY',rng_(ring,.45,.93),rng_(ring,1.,.965))      # every year ends in a dark, sharp line
    fib=tex(.040*long_,17,10,.72,.10); hair=tex(.028*long_,95,7,.78); blot=tex(.30,.9,6,.62); por=tex(porew,78,2,.5); wave=tex(1.6,1.3,4,.5)      # wave: the light that runs across the grain
    ra=N_(nt,'ValToRGB'); E=ra.color_ramp.elements; E[0].position=.22; E[0].color=(*ramp[0],1); E[1].position=.80; E[1].color=(*ramp[-1],1)
    for k,c in enumerate(ramp[1:-1]): q=E.new(.22+.58*(k+1)/(len(ramp)-1)); q.color=(*c,1)
    f=mth('ADD',mth('ADD',mth('MULTIPLY',fib,.40),mth('MULTIPLY',blot,.34)),mth('ADD',mth('MULTIPLY',mth('SUBTRACT',1.,late),.17),mth('MULTIPLY',wave,.13))); L(f,ra.inputs[0]); col=ra.outputs[0]
    col=mix(mth('MULTIPLY',late,lines),col,(.24,.12,.07),'MULTIPLY'); col=mix(rng_(hair,.36,.66,.0,.24 if skin else .55),col,(.22,.10,.05),'MULTIPLY'); po=mth('MULTIPLY',rng_(por,.625,.665),pores); col=mix(po,col,(.030,.010,.005))

    if char: at=N_(nt,'Attribute'); at.attribute_name='char'; col=mix(mth('MULTIPLY',at.outputs['Fac'],rng_(tex(.3,9,6,.7),.25,.62,.62,1.)),col,(.012,.0045,.003))
    if skin:
        ab=N_(nt,'Attribute'); ab.attribute_name='bark'; rb=N_(nt,'ValToRGB'); e=rb.color_ramp.elements; e[0].position=.30; e[0].color=(.16,.058,.015,1); e[1].position=.72; e[1].color=(.60,.32,.095,1); q=e.new(.46); q.color=(.42,.195,.050,1); L(mth('ADD',mth('MULTIPLY',tex(.45,2.6,8,.66),.75),mth('MULTIPLY',fib,.25)),rb.inputs[0]); col=mix(mth('ADD',mth('MULTIPLY',ab.outputs['Fac'],.62),.28),col,rb.outputs[0]); sp=rng_(tex(.7,11,3,.5),.66,.72); col=mix(mth('MULTIPLY',mth('MULTIPLY',sp,ab.outputs['Fac']),.55),col,(.10,.035,.012))
    L(col,b.inputs['Base Color']); h=mth('ADD',mth('MULTIPLY',fib,.30),mth('MULTIPLY',hair,.14)); h=mth('SUBTRACT',h,mth('MULTIPLY',po,.55)); bp=N_(nt,'Bump'); bp.inputs['Strength'].default_value=bump; bp.inputs['Distance'].default_value=.03/sc**.4; L(h,bp.inputs['Height']); L(bp.outputs[0],b.inputs['Normal'])
    L(rng_(fib,.3,.75,rough-.10,rough+.14),b.inputs['Roughness']); b.inputs['Specular IOR Level'].default_value=spec; b.inputs['Coat Weight'].default_value=coat; b.inputs['Coat IOR'].default_value=1.4
    sm=tex(.8,2.1,7,.66); L(rng_(sm,.36,.66,max(.02,crough-.05),crough+.16),b.inputs['Coat Roughness']); bp2=N_(nt,'Bump'); bp2.inputs['Strength'].default_value=.10; bp2.inputs['Distance'].default_value=.02; L(mth('ADD',mth('MULTIPLY',fib,.5),mth('MULTIPLY',tex(.7,5,3,.5),.5)),bp2.inputs['Height']); L(bp2.outputs[0],b.inputs['Coat Normal']); return m
def attr(me,name,v): a=me.attributes.new(name,'FLOAT','POINT'); a.data.foreach_set('value',np.asarray(v,'f4').ravel())
def grid(V,m,name,wrap=False,smooth=True):      # V: rows x columns x 3
    ny,nx=V.shape[:2]; me=bpy.data.meshes.new(name); me.vertices.add(ny*nx); me.vertices.foreach_set('co',V.reshape(-1).astype('f4')); c=np.arange(nx if wrap else nx-1); i=(np.arange(ny-1)[:,None]*nx+c).ravel(); j=(np.arange(ny-1)[:,None]*nx+(c+1)%nx).ravel(); q=np.stack([i,j,j+nx,i+nx],1)
    me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4,dtype='i4')); me.update(); me.polygons.foreach_set('use_smooth',np.full(len(q),smooth)); me.materials.append(m); o=bpy.data.objects.new(name,me); s.collection.objects.link(o); return o
# ---------------------------------------------------------------- water: clear, and shadows let the light through (the bright spot inside a drop is made by the window itself)
def water():
    m=bpy.data.materials.new('water'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); L=nt.links.new; g=N_(nt,'BsdfGlass'); g.inputs['IOR'].default_value=1.34; g.inputs['Roughness'].default_value=0.; g.inputs['Color'].default_value=(.97,.99,1,1); t=N_(nt,'BsdfTransparent'); t.inputs['Color'].default_value=(.86,.90,.92,1); lp=N_(nt,'LightPath'); mx=N_(nt,'MixShader'); L(lp.outputs['Is Shadow Ray'],mx.inputs[0]); L(g.outputs[0],mx.inputs[1]); L(t.outputs[0],mx.inputs[2]); o=N_(nt,'OutputMaterial'); L(mx.outputs[0],o.inputs[0]); return m
WATER=water()
class Film:
    """drops and runs as one height field over a surface (u along x, v across), so neighbours flow together as water does"""
    def __init__(f,u0,u1,v0,v1,step,seed):
        f.u=np.arange(u0,u1,step); f.v=np.arange(v0,v1,step); f.U,f.V=np.meshgrid(f.u,f.v); r=np.random.default_rng(seed); f.step=step; f.S=np.zeros_like(f.U); f.H=np.zeros_like(f.U); f.r=r
        f.wu,f.wv=(nd.zoom(r.normal(size=(int((v1-v0)*5)+3,int((u1-u0)*5)+3)),1,order=1) for _ in range(2)); g=lambda w:nd.map_coordinates(w,[(f.V-v0)*5,(f.U-u0)*5],order=2); f.DU,f.DV=.022*g(f.wu),.022*g(f.wv)
    def drop(f,u,v,r,fat=.52,sx=1.,sy=1.,wob=1.):
        k=int(r*1.5*max(sx,sy)/f.step)+3; i,j=int((v-f.v[0])/f.step),int((u-f.u[0])/f.step); a,b,c,d=max(0,i-k),max(0,i+k),max(0,j-k),max(0,j+k)
        if a>=b or c>=d or a>=len(f.v) or c>=len(f.u): return
        w=slice(a,b),slice(c,d); wo=min(1.,r/.10)*wob; q=((f.U[w]+f.DU[w]*wo-u)/(r*sx))**2+((f.V[w]+f.DV[w]*wo-v)/(r*sy))**2; h=np.where(q<1.7,(1-q),-1)      # signed: 0 at the rim
        f.S[w]=np.maximum(f.S[w],h); f.H[w]=np.maximum(f.H[w],r*fat*np.clip(h,0,1)**.56)
    def run(f,u,v0,v1,w,head,wig=.05):
        n=int(abs(v1-v0)/.012); p=u; ph=f.r.uniform(0,6); d=np.sign(v1-v0)
        for k in range(n): t=k/n; v=v0+(v1-v0)*t; x=u+wig*math.sin(t*5+ph)*t+wig*.5*math.sin(t*13+ph*2); gap=math.sin(t*23+ph)+.6*math.sin(t*41+ph); (f.drop(x,v,w*(.72+.5*t+.10*gap),.34,1,1.25,.4) if gap>-1.05 or t>.75 else None); p=x
        f.drop(p,v1,head,.60,.92,1.12,.5); f.drop(p,v1-d*head*.8,head*.72,.5,.9,1.3,.5)
    def surface(f): h=nd.gaussian_filter(f.H,.8); return np.where(h>.004,h,-.02)
# ---------------------------------------------------------------- where things are
NK=12; KX=lambda i:75+118*i+26*(i//4); KF=.92; KY=772; RB=1.86; HR=.468*.92; ZT=1.36; yb=U(0,KY,ZT)[1]; ZC=ZT-RB; HX=[U(KX(i),KY,ZT)[0] for i in range(NK)]
REEDY=316; RX0,RX1=-9.2,1.62; Z0=.90; YR=U(0,REEDY,1.75)[1]; DX,DY,DR=1215,322,1.86; cx,cy=U(DX,DY); WIN=(-15.1,10.2,12.2); LW=Vector(WIN).normalized()
def sessile(r,theta=104,size=1.):      # the true shape of water that lies on wax (Bashforth and Adams). r: radius where it stands; size: how flat its weight presses it
    b=1.; bo=size; x=z=p=0.; ds=.004; P=[(0,0)]
    while p<math.radians(theta) and len(P)<9000: k=2/b+bo*z-(math.sin(p)/x if x>1e-6 else 1/b); x+=math.cos(p)*ds; z+=math.sin(p)*ds; p+=k*ds; P.append((x,z))
    P=np.array(P); q=r/P[-1,0]; return P[:,0]*q,(P[-1,1]-P[:,1])*q
DROPS=[(cx,cy,DR,96,9.)]+[(cx+2.17*math.cos(math.radians(90-15*k)),cy+2.17*math.sin(math.radians(90-15*k)),.100 if k%2==0 else .062,92,.6) for k in range(24)]
SW=(735,831,983,1076); DROPS+=[(*U(x,34),.094,92,.6) for x in SW]
# ---------------------------------------------------------------- the rain on everything
step=.0085 if fine else .013
def rain_table():
    f=Film(-7.7,7.7,-2.0,5.3,step,4); r=f.r; bad=lambda x,y,p: (abs(x-cx)**2+abs(y-cy)**2)**.5<2.40+p or y>U(0,84)[1]-p or abs(y-YR)<1.40+p and x<RX1+.12
    n=0
    while n<430:
        q=min(.20,.017*(1-r.random())**-.70); x,y=r.uniform(-7.6,7.6),r.uniform(-1.9,4.7)
        if not bad(x,y,q): f.drop(x,y,q,.50,r.uniform(.9,1.15),r.uniform(.9,1.15)); n+=1
    for x,y,q in ((1.93,.02,.075),(2.12,.10,.040),(2.30,.03,.115)) if LOOK else (): f.drop(x,cy+y,q,.55)      # it fell from the lips
    return f
def rain_tube():
    f=Film(-7.8,7.8,-2.35,2.35,step,9); r=f.r; keys=np.array(HX)      # v: the way along the skin from the top, + = away from the camera
    lab=lambda x,v,p: np.min(np.hypot(keys-x,v))<HR+.075+p or (np.min(np.abs(keys-x))<.50+p and .55-p<v<1.02+p); n=0
    while n<620:
        q=min(.150,.017*(1-r.random())**-.66); x,v=r.uniform(-7.7,7.7),r.uniform(-2.2,2.2)
        if not lab(x,v,q): f.drop(x,v,q,.50,r.uniform(.88,1.1),r.uniform(.95,1.25)); n+=1
    mids=(keys[1:]+keys[:-1])/2
    for i,v0,v1,w,h in ((0,1.30,-1.55,.022,.095),(2,1.35,-1.05,.020,.074),(5,1.25,-1.80,.024,.108),(8,1.3,-1.35,.020,.086),(10,1.4,-1.62,.022,.100)) if LOOK else (): f.run(mids[i]+r.uniform(-.02,.02),v0,v1,w,h,.03)
    if LOOK: f.run(-7.32,.9,-1.2,.026,.088); f.run(7.30,.6,-1.5,.028,.094)
    if mode=='dry': f.S[:]=0; f.H[:]=0
    return f
def gathered(f,LU,LV,LN,extra=()):
    """the light of the window that the water gathers on the wood under it: every ray bent at the surface, counted where it lands (1 = as without water)"""
    H=np.maximum(f.surface(),0); 
    for x,y,r_,th,bo in extra:
        a,b=sessile(r_,th,bo); k=np.argmax(a); H=np.maximum(H,np.interp(np.hypot(f.U-x,f.V-y),a[:k+1],b[:k+1],right=0))
    gv,gu=np.gradient(H,f.step); gu,gv=(np.clip(nd.gaussian_filter(g,.7),-3,3) for g in (gu,gv)); l=np.sqrt(1+gu**2+gv**2); nx,ny,nz=-gu/l,-gv/l,1/l; ci=nx*LU+ny*LV+nz*LN; n=1/1.34; k=1-n*n*(1-ci**2); ct=np.sqrt(np.maximum(k,0)); q=n*ci-ct; tx,ty,tz=-n*LU+q*nx,-n*LV+q*ny,-n*LN+q*nz
    d=H/np.maximum(-tz,.15); w=np.where((ci>0),np.maximum(ci,0)*l/np.maximum(LN,.2)*(1-np.clip(1-ci,0,1)**5),0); w=np.where(LN>.03,w,0); iu=((f.U+tx*d-f.u[0])/f.step).ravel(); iv=((f.V+ty*d-f.v[0])/f.step).ravel(); ny_,nx_=f.U.shape
    C_=np.histogram2d(iv,iu,bins=(ny_,nx_),range=((-.5,ny_-.5),(-.5,nx_-.5)),weights=w.ravel())[0]; soft=lambda s_:nd.gaussian_filter(C_,s_/f.step); big=np.clip(H/.5,0,1); return np.clip((soft(.010)*(1-big)+soft(.045)*big-1)*(H>.002),0,9)
def onwood(m,G,k):      # the gathered light, on the material: what the wood throws back of it
    im=bpy.data.images.new('g',G.shape[1],G.shape[0],float_buffer=True,is_data=True); im.pixels.foreach_set(np.repeat(G[...,None],4,-1).astype('f4').ravel()); im.pack(); nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; a,c=N_(nt,'Attribute'),N_(nt,'Attribute'); a.attribute_name='cu'; c.attribute_name='cv'; v=N_(nt,'CombineXYZ'); L(a.outputs['Fac'],v.inputs[0]); L(c.outputs['Fac'],v.inputs[1]); t=N_(nt,'TexImage'); t.image=im; t.extension='CLIP'; L(v.outputs[0],t.inputs[0])
    col=b.inputs['Base Color'].links[0].from_socket; mu=N_(nt,'Mix'); mu.data_type='RGBA'; mu.blend_type='MULTIPLY'; mu.inputs[0].default_value=1; L(col,mu.inputs[6]); L(t.outputs['Color'],mu.inputs[7]); mu.clamp_result=False; tint=N_(nt,'Mix'); tint.data_type='RGBA'; tint.blend_type='MULTIPLY'; tint.inputs[0].default_value=1; tint.inputs[7].default_value=(.62,.82,1,1); L(mu.outputs[2],tint.inputs[6]); L(tint.outputs[2],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=k
FT,FD=rain_table(),rain_tube()
def used(m,seed,n,k,dust=0):
    import cv2; r=np.random.default_rng(seed); W_,H_=4096,2048; im=np.zeros((H_,W_),'f4'); du=np.zeros((H_,W_),'f4')
    for i in range(n):
        x,y=r.uniform(0,W_),r.uniform(0,H_); L_=r.uniform(20,90)*(1+6*r.random()**6); a=r.normal(.15,.9); bend=r.normal()*.25; pts=np.array([[x+t*L_*math.cos(a+bend*t),y+t*L_*math.sin(a+bend*t)] for t in np.linspace(0,1,9)]); cv2.polylines(im,[np.round(pts*8).astype(int)],False,float(r.uniform(.15,1)**2),1,cv2.LINE_AA,3)
    for i in range(dust): cv2.circle(du,(int(r.uniform(0,W_)*8),int(r.uniform(0,H_)*8)),int(8*r.uniform(.3,1.3)),float(r.uniform(.2,1)),-1,cv2.LINE_AA,3)
    q=bpy.data.images.new('u',W_,H_,float_buffer=True,is_data=True); q.pixels.foreach_set(np.stack([im,du,im,im],-1).ravel()); q.pack(); nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; a,c=N_(nt,'Attribute'),N_(nt,'Attribute'); a.attribute_name='cu'; c.attribute_name='cv'; v=N_(nt,'CombineXYZ'); L(a.outputs['Fac'],v.inputs[0]); L(c.outputs['Fac'],v.inputs[1]); t=N_(nt,'TexImage'); t.image=q; t.extension='EXTEND'; L(v.outputs[0],t.inputs[0]); sp=N_(nt,'SeparateColor'); L(t.outputs[0],sp.inputs[0])
    bp=b.inputs['Coat Normal'].links[0].from_node; ad=N_(nt,'Math'); ad.operation='MULTIPLY_ADD'; L(sp.outputs[0],ad.inputs[0]); ad.inputs[1].default_value=-k; L(bp.inputs['Height'].links[0].from_socket,ad.inputs[2]); L(ad.outputs[0],bp.inputs['Height']); bp.inputs['Strength'].default_value=.22
    col=b.inputs['Base Color'].links[0].from_socket; mx=N_(nt,'Mix'); mx.data_type='RGBA'; ma=N_(nt,'Math'); ma.operation='MULTIPLY_ADD'; L(sp.outputs[0],ma.inputs[0]); ma.inputs[1].default_value=.055; mb=N_(nt,'Math'); mb.operation='MULTIPLY'; L(sp.outputs[1],mb.inputs[0]); mb.inputs[1].default_value=.55; L(mb.outputs[0],ma.inputs[2]); L(ma.outputs[0],mx.inputs[0]); L(col,mx.inputs[6]); mx.inputs[7].default_value=(.30,.27,.25,1); L(mx.outputs[2],b.inputs['Base Color'])
# ---------------------------------------------------------------- the table: old dark wood under lacquer
APR=[(.090,.022,.008),(.27,.078,.022),(.47,.170,.050),(.66,.29,.095)]; DARK=[(.0040,.0018,.0016),(.017,.0062,.0042),(.050,.0165,.0085),(.105,.036,.017)]
top=timber('table',DARK,0,.62,.42,.9,.05,3.,.75,.40,1.15,.9,False,wander=1.1,lines=.75); used(top,2,300,1.0,1500); onwood(top,gathered(FT,LW.x,LW.y,LW.z,DROPS),2.6)
g=grid(np.stack(list(np.meshgrid(np.linspace(-10,10,60),np.linspace(-9,9,60)))+[np.zeros((60,60))],-1),top,'table'); X_,Y_=np.meshgrid(np.linspace(-10,10,60),np.linspace(-9,9,60)); attr(g.data,'cu',(X_-FT.u[0])/(FT.u[-1]-FT.u[0])); attr(g.data,'cv',(Y_-FT.v[0])/(FT.v[-1]-FT.v[0]))
if True: h=FT.surface(); grid(np.stack([FT.U,FT.V,h],-1),WATER,'film')
# ---------------------------------------------------------------- the instrument: apricot wood, knobs in the holes
GRO=[U((KX(i)+KX(i+1))/2,KY,ZT)[0] for i in (3,7)]      # burnt grooves part the knobs: the tone | the player | the room
def tube():
    m=timber('apricot',APR,0,.62,.30,.85,.09,21.,.75,.45,1.2,.75,wander=1.0,lines=.62); TH=FD.V/RB; used(m,5,260,1.2,500); onwood(m,gathered(FD,LW.x,LW.y*np.cos(TH)-LW.z*np.sin(TH),LW.z*np.cos(TH)+LW.y*np.sin(TH)),.34); nx,na=(2400,560) if fine else (1200,300); X=np.linspace(-9,9,nx); A=np.linspace(-1.9,1.9,na); XX,AA=np.meshgrid(X,A); R=RB*(1+.003*np.sin(XX*.7+1)); c=np.zeros_like(XX)
    for gx in GRO:
        for d in (-.055,.055): R=R-.030*np.exp(-((XX-gx-d)/.017)**2); c=np.maximum(c,np.exp(-((XX-gx-d)/.021)**4))
        R=R+.012*np.exp(-((XX-gx)/.03)**4)
    ZY=np.stack([XX,-R*np.sin(AA),R*np.cos(AA)],-1); hx=HX; d=np.min([np.hypot(XX-h,ZY[...,1]) for h in hx],0); d=np.where(np.abs(AA)<1.2,d,9)
    # the edges of the holes are worn down by fingers, and dark from them
    e=d-HR; ZY[...,2]-=.075*np.exp(-np.clip(e,0,9)/.055)*(e>-.05); c=np.maximum(c,.95*np.exp(-np.clip(e,0,9)/.050)); o=grid(ZY,m,'tube'); attr(o.data,'char',c); attr(o.data,'cu',(XX-FD.u[0])/(FD.u[-1]-FD.u[0])); attr(o.data,'cv',(-AA*RB-FD.v[0])/(FD.v[-1]-FD.v[0])); o.location=(0,yb,ZC)
    bm=bmesh.new()
    for h in hx: bmesh.ops.create_cone(bm,cap_ends=True,segments=96,radius1=HR*.97,radius2=HR,depth=1.7,matrix=Matrix.Translation((h,0,RB)))
    cm=bpy.data.meshes.new('cut'); bm.to_mesh(cm); bm.free(); cut=bpy.data.objects.new('cut',cm); s.collection.objects.link(cut); cut.hide_render=True; cut.parent=o
    # (an open sheet: no boolean, the holes are wells of their own set into it)
    bpy.data.objects.remove(cut); keep=np.ones(len(o.data.vertices),bool); keep[(d<HR-.004).ravel()]=False; bm=bmesh.new(); bm.from_mesh(o.data); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm,geom=[v for v,k in zip(bm.verts,keep) if not k],context='VERTS'); bm.to_mesh(o.data); bm.free()
    wall=timber('wall',[(.010,.004,.002),(.05,.016,.007),(.10,.032,.012)],2,1.4,.5,.6,.2,5.,.3,.3,1.,.3,False)
    for h in hx:
        n=120; A=np.linspace(0,2*np.pi,n,endpoint=False); y=HR*np.sin(A); z=np.sqrt(RB**2-y**2)-.078; rows=[np.stack([h+HR*1.012*np.cos(A),y*1.012,z+.006],-1),np.stack([h+HR*.985*np.cos(A),y*.985,z-.03],-1),np.stack([h+HR*.965*np.cos(A),y*.965,z-.30],-1),np.stack([h+HR*.96*np.cos(A),y*.96,z*0+RB-1.1],-1),np.stack([h+.01*np.cos(A),y*.01,z*0+RB-1.1],-1)]; w=grid(np.array(rows),wall,'well',True); w.parent=o
    return o
T=tube()
if mode!='dry': h=FD.surface(); a_=FD.V/RB; q_=RB+h; o=grid(np.stack([FD.U,q_*np.sin(a_),q_*np.cos(a_)],-1),WATER,'film2'); o.location=(0,yb,ZC)
import gold as G; GOLD=G.metal(); GOLD2=G.metal(False,'gold2'); GEM=G.crystal(); CAP=G.cap(fine=fine); CAP.materials.append(GOLD); SUN=G.sun(HR/KF,RB/KF,fine=fine); SUN.materials.append(GOLD2); SET,STONE=G.tear(); SET.materials.append(GOLD2); STONE.materials.append(GEM)
def knob(par,v,cap=True,point=True):
    o=bpy.data.objects.new('kn',CAP); s.collection.objects.link(o); o.parent=par; o.hide_render=not cap
    for n,me in (('po',SET),('po',STONE)): q=bpy.data.objects.new(n,me); s.collection.objects.link(q); q.parent=o; q.location[2]=.222; q.hide_render=not point
    o.rotation_euler[2]=math.radians(135-270*v); return o
if mode!='pointer':
    for x in HX: o=bpy.data.objects.new('sun',SUN); s.collection.objects.link(o); o.location=(x,yb,ZT); o.scale=(KF,)*3
VAL=[.72,.60,.45,.30,.62,.22,.60,.62,.0,.33,.50,.71]
KN=[]
if mode in ('look','turn','pointer'):
    for i in range(NK) if mode!='pointer' else (5,): e=bpy.data.objects.new('e',None); s.collection.objects.link(e); e.location=(*U(KX(i),KY,ZT-.050+.160*KF),ZT-.050); e.scale=(KF,)*3; KN.append(knob(e,VAL[i] if LOOK else .5+K_/20*45/270,cap=mode!='pointer',point=mode!='turn'))
# ---------------------------------------------------------------- the reed: a piece of cane, round and bound at the left, pressed flat to two lips at the right
def reedshape(t):      # t: x in the world -> half width, half height, how flat (0 a circle, 1 a lens)
    a=.84+.47*st(-4.6,.9,t)-.03*st(1.35,1.62,t)+.03*np.exp(-((t+5.35)/.12)**2); b=.84-.635*st(-4.8,.9,t)-.030*st(.9,1.62,t)+.03*np.exp(-((t+5.35)/.12)**2); return a,b,st(-4.4,1.0,t)
def reedpoint(t,an):
    a,b,q=reedshape(t); c,s_=np.cos(an),np.sin(an); w=a*np.sign(c)*np.abs(c)**(1-.16*q); hz=np.sign(s_)*b*((1-q)*np.abs(s_)+q*np.clip(1-np.abs(np.clip(w/a,-1,1))**2.3,0,1)); return w,hz      # w across, hz up
PITCH=math.radians(-7.5); PIV=-7.6      # it lies on its bound end, the lips are lifted a little
def reed():
    CANE=[(.13,.046,.012),(.36,.155,.040),(.60,.31,.092),(.76,.46,.17)]; m=timber('cane',CANE,0,1.35,.36,.75,.11,8.,.26,.55,.05,.05,wander=.05,porew=.012,lines=.0,long_=.16,skin=True); nx,na=(2000,420) if fine else (1000,220); X=np.linspace(RX0,RX1,nx); A=np.linspace(0,2*np.pi,na,endpoint=False); XX,AA=np.meshgrid(X,A); w,h=reedpoint(XX,AA)
    rr=np.random.default_rng(5); n1=nd.gaussian_filter(rr.normal(size=XX.shape),(1.2,60),mode=('wrap','nearest')); n1/=n1.std(); n2=nd.gaussian_filter(rr.normal(size=XX.shape),(9,90),mode=('wrap','nearest')); n2/=n2.std(); k=1+.0045*n1+.006*n2      # the strands of the cane stand out where it is scraped
    ed=.42+.62*np.abs(np.cos(AA))**1.6+.04*n2; sk=st(-.05,.05,XX-ed); k=k*(1-.020*sk)      # where the bark was cut away: a step, lower and paler beyond it
    bow=lambda w_,a_:-.07*np.clip(np.abs(w_)/a_,0,1)**2.4; SL=1.05; V=np.stack([XX+bow(w,1.28)*st(-.2,1.62,XX)-SL*h*st(1.0,1.62,XX),w*k,h*k],-1); V=V.transpose(1,0,2)[:,::-1]; o=grid(V,m,'reed',True); tip=.14*st(.70,1.30,XX+.10*n2)+.62*st(1.40,1.62,XX+.035*n2); c=np.maximum(tip,.55*np.exp(-((XX-ed)/.035)**2)); c=np.maximum(c,.10*(1-sk)*np.clip(n2,0,1.5)); c=np.maximum(c,.75*np.exp(-((XX+5.35)/.05)**2)); attr(o.data,'char',c.T[:,::-1]); attr(o.data,'bark',(1-sk).T[:,::-1]); attr(o.data,'gx',XX.T[:,::-1]); attr(o.data,'gy',(np.where(AA<np.pi,AA,2*np.pi-AA)*.95).T[:,::-1])
    # the mouth: the two lips have a thickness, between them it is dark
    f=[]; 
    for sc_,dx in ((1,0),(.985,.014),(.955,.012),(.93,-.02),(.90,-.9)): a,b=reedpoint(np.full(na,RX1),A); in_=np.where(sc_<1,1-(1-sc_)*5.2,1); f.append(np.stack([RX1+dx+bow(a,1.28)-SL*b*in_,a*sc_,b*in_],-1)[::-1])
    e=grid(np.array(f),m,'mouth',True); dk=mat('dark',(.012,.004,.002),.7,rvar=0); e.data.materials.append(dk); [setattr(q_,'material_index',1) for q_ in e.data.polygons if q_.index>=3*na]; attr(e.data,'gx',np.repeat(RX1+.05*np.arange(5),na)); attr(e.data,'gy',np.tile((np.where(A<np.pi,A,2*np.pi-A)*.95)[::-1],5)); attr(e.data,'char',np.repeat(np.array([.72,.55,.62,.97,1]),na)); e.parent=o; ZP=.90; o.rotation_euler=(0,PITCH,0); o.location=(PIV-PIV*math.cos(PITCH),YR,ZP+PIV*math.sin(PITCH)); return o
R=reed()
# the cord that binds it: waxed, dark red, wound turn by turn
cordm=mat('cord',(.085,.010,.012),.42,0,.5,55,rvar=.12,coat=.35,cvar=.25,stretch=(1,1,1))
def cord(x0,x1,d,par,grow=1.0):
    n=int((x1-x0)/(d*1.92)); r_=np.random.default_rng(3)
    for k in range(n):
        x=x0+(k+.5)*(x1-x0)/n; a,b,q=reedshape(x); t=np.linspace(0,2*np.pi,260,endpoint=False); c=np.linspace(0,2*np.pi,14,endpoint=False); w,h=reedpoint(np.full_like(t,x),t); tw=.10*d*np.sin(t*95)      # the twist of the yarn
        dd=d*(1+.05*r_.normal()); cx=x+(t/(2*np.pi)-.5)*(x1-x0)/n+.10*d*np.sin(t*2+k); V=np.stack([np.stack([cx+(dd+tw*np.sin(c_+t*40))*np.cos(c_),w*(1+(d*.75+dd*np.sin(c_))/a)*grow,h*(1+(d*.75+dd*np.sin(c_))/b)*grow],-1) for c_ in c]); V=np.concatenate([V,V[:1]]); o=grid(V,cordm,'cord',True); o.parent=par
cord(-7.9,-5.55,.052,R)
# the bridle: a split strip of cane around the lips, tied with thread; it slides from instrument to instrument
STOPS=[-4.30,-2.72,-1.14]
def bridle(x):
    m=timber('strip',[(.10,.035,.012),(.26,.105,.034),(.42,.20,.072)],1,1.8,.40,.6,.12,33.,.5,.4,.6,.05,False); t=np.linspace(0,2*np.pi,300,endpoint=False); rows=[]
    for u,h in ((-.125,.0),(-.128,.045),(-.105,.078),(-.06,.088),(0,.080),(.06,.088),(.105,.078),(.128,.045),(.125,.0)): a,b,q=reedshape(x+u); w,z=reedpoint(np.full_like(t,x+u),t); rows.append(np.stack([np.full_like(t,u)+.010*np.sin(t*3+u*9),w*(1+(h+.012)/a),z*(1+(h+.012)/b)],-1))
    o=grid(np.array(rows)[:, ::-1],m,'bridle',True); o.parent=R; o.location=(x,0,0)      # (its wood stays the same wherever it stands)
    global cordm; k0=cordm
    for d in (-.085,0,.085): pass
    return o
BR=bridle(STOPS[0]+(STOPS[2]-STOPS[0])*K_/4) if mode in ('look','bridle','mask') else None
# ---------------------------------------------------------------- the heavy drop: the true shape of water that lies on wax (Bashforth and Adams), a little out of round
def lens(px,py,r,theta=100,bo=1.,n=96,z=0.,seed=0,name='lens',tail=0.):
    x,h=sessile(r,theta,bo); m=min(len(x),90 if r>.5 else 26); i=np.unique(np.linspace(0,len(x)-1,m).astype(int)); x,h=x[i],h[i]; x=np.append(x,x[-1]*.985); h=np.append(h,-.03); t=np.linspace(0,2*np.pi,n,endpoint=False); q=np.random.default_rng(seed); ph=q.uniform(0,6,4); w=1+(.010*np.sin(2*t+ph[0])+.008*np.sin(3*t+ph[1])+.004*np.sin(5*t+ph[2])); w=w*(1+tail*np.exp(-((((t-math.radians(180)+np.pi)%(2*np.pi))-np.pi)/.33)**2)); f=(x/x.max())[:,None]**2; W=1+(w[None]-1)*f
    a,b=U(px,py,0.); V=np.stack([a+x[:,None]*W*np.cos(t),b+x[:,None]*W*np.sin(t),np.repeat(h[:,None],n,1)+z],-1); return grid(V[::-1],WATER,name,True)
if True:
    lens(DX,DY,DR,96,9.,400 if fine else 260,name='kloss',seed=2)
    for k,(x,y,r_,th,bo) in enumerate(DROPS[1:]): o=lens(0,0,r_,th,bo,44,seed=k+50); o.location=(x-U(0,0)[0],y-U(0,0)[1],0)
def rain_reed():
    r=np.random.default_rng(21); n=0
    while n<17:
        x=r.uniform(-5.2,1.35); an=r.uniform(.35,math.pi-.35); q=min(.150,.045*(1-r.random())**-.60); w,h=(float(v) for v in reedpoint(np.array(x),np.array(an)))
        if any(abs(x-p-.80)<.60+q for p in STOPS) and abs(w)<.34+q or any(abs(x-p)<.20+q for p in STOPS): continue
        w2,h2=(float(v) for v in reedpoint(np.array(x),np.array(an+.01))); nr=Vector((0,-(h2-h),(w2-w))).normalized(); nr=nr if nr.z>0 else -nr; o=lens(0,0,q,88,.5,40,seed=n); o.data.transform(Matrix.Translation((-U(0,0)[0],-U(0,0)[1],-.004))); o.parent=R; o.location=(x,w,h); o.rotation_mode='QUATERNION'; o.rotation_quaternion=nr.to_track_quat('Z','Y'); n+=1
    if not LOOK: return
    o=lens(0,0,.15,96,.8,64,seed=3); o.data.transform(Matrix.Translation((-U(0,0)[0],-U(0,0)[1],-.01))); o.parent=R; o.location=(RX1-.10,-.16,.150); o.scale=(1.25,.95,1.05)      # the tear at the lip, about to fall
rain_reed()
a,b=U(1160,53),U(1466,15); link(cube(b[0]-a[0]+.05,b[1]-a[1]+.05,.10,mat('bezel',(.34,.33,.33),.30,1,.10,60,rvar=.10),.045),'bz',None,((a[0]+b[0])/2,(a[1]+b[1])/2,-.022)); link(cube(b[0]-a[0]-.02,b[1]-a[1]-.02,.10,mat('glass',(.0025,.0028,.0035),.06,0,0,rvar=.03,coat=1),.035),'gl',None,((a[0]+b[0])/2,(a[1]+b[1])/2,-.012))
# ---------------------------------------------------------------- light: a tall window in the night, its bars stand in every drop; a candle far to the right
def window(center,aim,w,h,col,e,nx=2,ny=3,bar=.09):
    m=bpy.data.materials.new('pane'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); em=N_(nt,'Emission'); em.inputs[0].default_value=(*col,1); em.inputs[1].default_value=e; o=N_(nt,'OutputMaterial'); nt.links.new(em.outputs[0],o.inputs[0]); par=bpy.data.objects.new('win',None); s.collection.objects.link(par); par.location=center; par.rotation_euler=(Vector(aim)-Vector(center)).to_track_quat('-Z','Y').to_euler()
    pw,ph=w/nx,h/ny
    for i in range(nx):
        for j in range(ny): x,y=(i-(nx-1)/2)*pw,(j-(ny-1)/2)*ph; a,b=pw*(1-bar)/2,ph*(1-bar*pw/ph)/2; me=bpy.data.meshes.new('pane'); me.from_pydata([(x-a,y-b,0),(x+a,y-b,0),(x+a,y+b,0),(x-a,y+b,0)],[],[(3,2,1,0)]); me.materials.append(m); q=bpy.data.objects.new('pane',me); s.collection.objects.link(q); q.parent=par; q.visible_camera=False
window(WIN,(-.6,.2,.6),5.4,8.1,(.56,.76,1.),44.)
fm=bpy.data.materials.new('flame'); fm.use_nodes=True; nt=fm.node_tree; nt.nodes.clear(); em=N_(nt,'Emission'); em.inputs[0].default_value=(1,.44,.13,1); em.inputs[1].default_value=95; o_=N_(nt,'OutputMaterial'); nt.links.new(em.outputs[0],o_.inputs[0]); q=link(lathe([(.02,-1.1),(.30,-.85),(.44,-.45),(.42,-.05),(.28,.45),(.13,.95),(.03,1.45),(.002,1.6)],fm,40),'flame',None,(10.4,-5.4,4.6)); q.visible_camera=False      # a candle: its flame stands in every drop
area((2.,10.,2.6),(0,0,.8),12,1.0,170,(.35,.55,1.),False)      # a rim from behind
window((1.9,15.5,4.6),(1.5,1.0,.6),3.6,2.0,(.50,.70,1.),20.,3,1,.10)      # a second, far window low behind it: the upper edge of everything that is round
# gold lives from what it mirrors: a warm ceiling of candle light that only the goldsmith's work sees
GC=bpy.data.collections.new('gold'); [GC.objects.link(o) for o in s.objects if o.type=='MESH' and o.name.split('.')[0] in ('kn','sun','po')]
for at,to,sx,sy,p,col in (((-3.,7.5,11.),(0,-2.8,1.2),15,3.2,230,(1,.70,.38)),((7.,-9.5,7.),(0,-2.8,1.2),12,2.2,105,(1,.52,.20))): l=area(at,to,sx,sy,p,col); l.light_linking.receiver_collection=GC
world((.030,.045,.075),.55)
# ---------------------------------------------------------------- camera: high, tilted, a long lens
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; cam.lens=36*DIST/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(TILT)*DIST,math.cos(TILT)*DIST); co.rotation_euler=(TILT,0,0); cam.dof.use_dof=True; cam.dof.focus_distance=DIST-1.0; cam.dof.aperture_fstop=2.4
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct; s.cycles.max_bounces=10; s.cycles.transmission_bounces=8; s.cycles.glossy_bounces=4; s.cycles.diffuse_bounces=2; s.cycles.caustics_refractive=True; s.cycles.blur_glossy=.6; s.cycles.sample_clamp_indirect=6; s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.012; s.cycles.denoising_prefilter='ACCURATE'; s.cycles.denoising_input_passes='RGB_ALBEDO_NORMAL'
suf=''
if len(sys.argv)>8: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960; suf=sys.argv[9] if len(sys.argv)>9 else ''
if mode in ('mask','pointer'):
    r.film_transparent=True
    for o in s.objects:
        if o.type=='MESH' and mode=='mask': o.is_holdout=o is not BR
        if o.type=='MESH' and mode=='pointer' and o.name.split('.')[0] not in ('po','pane','flame'): o.hide_render=True
r.image_settings.color_mode='RGBA'
r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'
if mode=='pointer':
    for q in range(37): KN[0].rotation_euler[2]=math.radians(135-7.5*q); go(out+'/pointer%d%s.exr'%(q,suf),spp)
else: go(out+'/%s%s.exr'%(what,suf),spp)

