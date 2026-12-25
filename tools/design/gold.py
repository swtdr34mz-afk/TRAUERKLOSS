"""The goldsmith's work of the panel: the caps of the knobs, their sun rings, the tear of crystal that points to the value.
   Everything on a cap comes round eight times, also the wear and the flecks of the lapis: so 20 pictures over 45 degrees are enough to turn it in the plugin while the light stands still."""
import bpy,math,numpy as np; from scipy import ndimage as nd
NF=8; K=.404
def ring(rho,c,w): return np.sqrt(np.clip(1-((rho-c)/w)**2,0,1))      # a wire, seen from its axis: 0 to 1
def mesh(V,name,wrap=True,atts={},smooth=True,shut=True):
    n,m=V.shape[:2]; me=bpy.data.meshes.new(name); i=np.arange(n*m).reshape(n,m); j=np.roll(i,-1,1) if wrap else i[:,1:]; i_=i if wrap else i[:,:-1]; q=np.stack([i_[:-1],i_[1:],j[1:],j[:-1]],-1).reshape(-1,4)
    me.vertices.add(n*m); me.vertices.foreach_set('co',V.astype('f4').ravel()); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4,dtype='i4')); me.polygons.foreach_set('use_smooth',np.full(len(q),smooth)); me.update(calc_edges=True)
    for k,v in atts.items(): a=me.attributes.new(k,'FLOAT','POINT'); a.data.foreach_set('value',np.asarray(v,'f4').ravel())
    me.validate(); return me
def noise(shape,s,rng):      # rows x columns, the columns come round NF times
    a=np.tile(rng.normal(size=(shape[0],shape[1]//NF)),(1,3)); a=nd.gaussian_filter(a,s); a=a[:,shape[1]//NF:2*shape[1]//NF]; return np.tile(a/a.std(),(1,NF))
def node(nt,k,**in_):
    q=nt.nodes.new('ShaderNode'+k)
    for a,v in in_.items(): q.inputs[a.replace('_',' ')].default_value=v
    return q
def metal(stone=True,name='gold',col=(1.,.62,.20),deep=(.16,.055,.012)):
    """gold: bright where fingers go, dark in the depth; where 'en' is 1 it is lapis under a polish, with flecks of gold"""
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; out=nt.nodes['Material Output']; at=lambda n:(lambda q:(setattr(q,'attribute_name',n),q.outputs['Fac'])[1])(nt.nodes.new('ShaderNodeAttribute'))
    cav,ro=at('cav'),at('ro'); mx=node(nt,'Mix'); mx.data_type='RGBA'; L(cav,mx.inputs[0]); mx.inputs[6].default_value=(*col,1); mx.inputs[7].default_value=(*deep,1); L(mx.outputs[2],b.inputs['Base Color']); b.inputs['Metallic'].default_value=1; L(ro,b.inputs['Roughness'])
    if stone:
        c=node(nt,'BsdfPrincipled'); fl=at('fl'); k=node(nt,'Mix'); k.data_type='RGBA'; L(fl,k.inputs[0]); k.inputs[6].default_value=(.007,.052,.250,1); k.inputs[7].default_value=(.002,.012,.075,1); g=at('py'); k2=node(nt,'Mix'); k2.data_type='RGBA'; L(g,k2.inputs[0]); L(k.outputs[2],k2.inputs[6]); k2.inputs[7].default_value=(.95,.60,.20,1); L(k2.outputs[2],c.inputs['Base Color']); L(g,c.inputs['Metallic']); c.inputs['Roughness'].default_value=.30; c.inputs['Coat Weight'].default_value=1; c.inputs['Coat Roughness'].default_value=.05
        mi=nt.nodes.new('ShaderNodeMixShader'); L(at('en'),mi.inputs[0]); L(b.outputs[0],mi.inputs[1]); L(c.outputs[0],mi.inputs[2]); L(mi.outputs[0],out.inputs['Surface'])
    return m
def cap(k=K,seed=3,fine=True):
    N,M=(1920,470) if fine else (960,240); rg=np.random.default_rng(seed); th=np.arange(N)/N*2*np.pi; r=np.linspace(.004,1,M); R,T=np.meshgrid(r,th,indexing='ij'); X,Y=R*np.cos(T),R*np.sin(T)
    per=lambda n,o=0:(((T+o)*n/(2*np.pi)+.5)%1-.5)*2      # -1 to 1 over each of n parts
    h=np.zeros_like(R); en=np.zeros_like(R); up=lambda v:np.maximum(h,v)
    # the rim: a rope of gold wire, 48 strands
    q=(R-.948)/.052; a=per(48); tw=((T*48/(2*np.pi)+q*.62)%1)*2-1; h=up(np.where(np.abs(q)<1,np.sqrt(np.clip(1-q*q,0,1))*(.60+.40*np.sqrt(np.clip(1-tw*tw,0,1))),0)*.062)
    # a crown of 16 petals, chased: each domed, a pointed arch, with a rib
    t=per(24); r0,r1=.728,.899; u=(R-r0)/(r1-r0); w=np.clip(1-np.clip((u-.42)/.58,0,1)**2.0,0,1)*.985; w=np.where(u<.42,.985*np.sqrt(np.clip(1-((.42-u)/.62)**2,0,1)),w); e=np.where((u>0)&(u<1)&(w>.02),1-(t/np.maximum(w,.02))**2,0); e=np.clip(e,0,1); z=np.sqrt(e)*np.clip(np.sin(np.pi*np.clip(u,0,1))*1.5,0,1)**.6; h=up(z*.052); h=h-.012*np.exp(-(t/.10)**2)*(z>.35)*np.clip((u-.12)/.2,0,1)*np.clip((.86-u)/.2,0,1)
    # grains of gold between their points
    t2=per(24,np.pi/24); d=np.hypot((R-.884),t2*np.pi/24*.884)/.015; h=up(np.sqrt(np.clip(1-d*d,0,1))*.050)
    # a string of 64 pearls
    d=np.hypot(R-.700,per(64)*np.pi/64*.700)/.0310; h=up(np.sqrt(np.clip(1-d*d,0,1))*.046); h=up(ring(R,.700,.036)*.010)
    # the field of lapis, and on it the star of two squares, woven
    en=np.where(R<.665,1.,0.); a_=.452; ww=.052
    def square(o):
        c,s=math.cos(o),math.sin(o); x,y=X*c+Y*s,-X*s+Y*c; ax=np.abs(x)>np.abs(y); d=np.maximum(np.abs(x),np.abs(y))-a_; along=np.where(ax,np.where(x>0,y,-y),np.where(y>0,-x,x)); g=np.exp(-((along-.4142*a_)/.075)**2)-np.exp(-((along+.4142*a_)/.075)**2); f=np.sqrt(np.clip(1-(d/ww)**2,0,1)); f=f-.30*np.exp(-(d/.011)**2)*(np.abs(d)<ww); return np.where(np.abs(d)<ww,.030*f+.017*g+.010,0)
    A,B=square(0),square(np.pi/4); S=np.maximum(A,B); lap=np.where((A>0)&(B>0),np.abs(A-B)<.006,False); S=np.where(lap,S*.6,S); h=up(S); en=np.where(S>0,0,en)
    # a grain in every point of the star, a flower in the middle
    d=np.hypot(R-.560,per(8,np.pi/8)*np.pi/8*.560)/.030; v=np.sqrt(np.clip(1-d*d,0,1)); h=up(v*.034); en=np.where(v>0,0,en)
    t=per(8,np.pi/8); u=R/.270; w=np.clip(np.sin(np.pi*np.clip(u,0,1)**.8)*1.02,0,1)**.7; e=np.where((u<1)&(w>.03),np.clip(1-(t/np.maximum(w,.03))**2,0,1),0); v=np.sqrt(e); v=v*(1-.35*np.exp(-(t/.12)**2)); h=up(v*.046); en=np.where(e>.0,0,en)
    d=R/.088; v=np.sqrt(np.clip(1-d*d,0,1)); h=np.where(d<1.0,.030+.042*v,h); en=np.where(d<1.05,0,en); g=ring(R,.100,.016); h=up(g*.050); en=np.where(g>0,0,en)
    # little dents of the hammer, the polish of the stone
    h=nd.gaussian_filter(h,(.9,.9) if fine else .5,mode=('nearest','wrap')); n=noise(h.shape,(7,15),rg); h=h+np.where(en>.5,0,.0007*n)+np.where(en>.5,.006*np.clip(1-R/.6,0,1),0)
    sm=nd.gaussian_filter(h,(5 if fine else 2.5,7 if fine else 3.5),mode=('nearest','wrap')); cav=np.clip((sm-h)*62,0,1); cav=np.maximum(cav,np.clip(1-h/.012,0,1)*.80); cav=np.where(en>.5,0,np.clip(cav,0,.94)); ro=np.clip(.20+.045*noise(h.shape,(6,12),rg)+.30*cav,.10,.6)
    fl=np.clip(.5+.55*noise(h.shape,(7,16),rg)+.3*noise(h.shape,(2,4),rg),0,1); py=(noise(h.shape,(1.1,3.2),rg)>2.45).astype(float); en=nd.gaussian_filter(en,(.6,.6),mode=('nearest','wrap'))
    Z=.150+.090*(1-R**2)**.9+h*k*1.55; V=np.stack([X*k,Y*k,Z],-1)
    # its side: a skirt of flutes, going down into the hole
    a=.5+.5*np.cos(T[0]*48); rows=[(1.004,Z[-1]*0+.140,0),(1.0,Z[-1]*0+.118,.4),(.985,Z[-1]*0+.105,.9),(1.0,Z[-1]*0+.095,.3)]+[(1.0,Z[-1]*0+zz,.35) for zz in (.03,-.05,-.7)]; sk=[]; cs=[]
    for i,(q,z,c) in enumerate(rows): rr=k*(q-(.022*a if i>3 else 0)); sk.append(np.stack([rr*np.cos(T[0]),rr*np.sin(T[0]),z+0*rr],-1)); cs.append(np.clip(c+(.45*a if i>3 else 0*a),0,1))
    V=np.concatenate([V,np.array(sk)]); cs=np.array(cs); o=np.ones_like(cs); f=lambda A,x:np.concatenate([A,x]); return mesh(V,'cap',atts=dict(cav=f(cav,cs),ro=f(ro,o*.24),en=f(en,o*0),fl=f(fl,o*0),py=f(py,o*0)))
def sun(HR,RB,seed=5,fine=True):
    """the ring around a hole: a polished lip, then 40 rays, laid on the round wood"""
    N,M=(1920,90) if fine else (960,48); rg=np.random.default_rng(seed); th=np.arange(N)/N*2*np.pi; r=np.linspace(HR-.020,HR+.054,M); R,T=np.meshgrid(r,th,indexing='ij'); per=lambda n,o=0:(((T+o)*n/(2*np.pi)+.5)%1-.5)*2
    t=per(40); q=(R-(HR-.004))/.014; h=np.sqrt(np.clip(1-q*q,0,1))*.040; u=(R-(HR+.011))/.041; w=np.clip(1-np.clip((u-.35)/.65,0,1)**1.6,0,1)*.94; e=np.where((u>0)&(u<1)&(w>.03),np.clip(1-(t/np.maximum(w,.03))**2,0,1),0); h=np.maximum(h,np.sqrt(e)*np.clip(1.25-u*.8,0,1)*.030); d=np.hypot(R-(HR+.042),per(40,np.pi/40)*np.pi/40*R)/.0075; h=np.maximum(h,np.sqrt(np.clip(1-d*d,0,1))*.019)
    h=nd.gaussian_filter(h,.8,mode=('nearest','wrap'))+.0003*noise(h.shape,(3,8),rg)*(h>.004); sm=nd.gaussian_filter(h,(3,8),mode=('nearest','wrap')); cav=np.clip(np.clip((sm-h)*80,0,1)+np.clip(1-h/.008,0,1)*.8,0,.95); ro=np.clip(.20+.05*noise(h.shape,(5,14),rg)+.3*cav,.1,.6)
    x,y=R*np.cos(T),R*np.sin(T); base=np.sqrt(RB**2-y**2)-RB; V=np.stack([x,y,base-.006+h],-1); V[-1,:,2]-=.05; V[0,:,2]-=.10; gone=(h<.0015)&(R>HR+.02); V[...,2]-=gone*.06; return mesh(V,'sun',atts=dict(cav=cav,ro=ro))
def tear(k=K):
    """the pointer: a tear cut from crystal, in a setting of gold; points to +y. Returns (setting, stone)"""
    def outline(n,s,o=0.):
        t=(np.arange(n)+o)/n*2*np.pi; L=k*.50; y=-np.cos(t)*L*.5; x=np.sin(t)*k*.150*np.abs(np.sin((2*np.pi-t if False else np.pi-np.abs(np.pi-t)+0)/2+0*t))**0*1.0; x=np.sin(t)*k*.158*(np.cos(np.abs(np.pi-np.abs(t-np.pi))/2)**.0); fat=np.clip((1-(-np.cos(t)))/2,0,1)**.62; x=np.sign(np.sin(t))*np.abs(np.sin(t))**.92*k*.175*fat**.55; return np.stack([x*s,(y+k*.02)*s-k*.02],-1)
    n=160; prof=[(1.10,-.070),(1.26,-.040),(1.30,.000),(1.27,.022),(1.17,.034),(1.07,.026),(1.02,.004),(.98,-.030)]; c0=np.array([0,k*.625]); rows=[]
    for s,z in prof:
        p=outline(n,1.0); nx=np.roll(p,-1,0)-np.roll(p,1,0); nn=np.stack([nx[:,1],-nx[:,0]],-1); nn/=np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-9); nn=nd.gaussian_filter1d(nn,2.0,axis=0,mode='wrap'); p=p+nn*(s-1)*k*.17; rows.append(np.stack([p[:,0]+c0[0],p[:,1]+c0[1],np.full(n,z)],-1))
    V=np.array(rows); a=np.arange(n)/n; cl=np.zeros((len(prof),n)); ro=np.full(cl.shape,.14); cav=np.zeros(cl.shape); cav[0]=.7; cav[-1]=.9; cav[-2]=.45; sett=mesh(V,'setting',atts=dict(cav=cav,ro=ro))
    # the cut: girdle 18, kites, table 9
    G=outline(18,1.03); Q=outline(18,.80,.5); B=outline(9,.52,.5); P=[(*(g+c0),-.004) for g in G]+[(*(q+c0),.036) for q in Q]+[(*(b+c0),.052) for b in B]; F=[]
    for i in range(18): F+=[(i,(i+1)%18,18+i),((i+1)%18,18+(i+1)%18,18+i)]
    for i in range(9): a0,a1,a2=18+2*i,18+2*i+1,18+(2*i+2)%18; F+=[(a0,a1,36+i),(a1,36+(i+1)%9,36+i),(a1,a2,36+(i+1)%9)]
    F.append(tuple(36+i for i in range(9))); me=bpy.data.meshes.new('stone'); me.from_pydata(P,[],F); a=me.attributes.new('sp','FLOAT','FACE'); rg=np.random.default_rng(21); v=rg.random(len(F))**1.6; v[-1]=.42; a.data.foreach_set('value',v.astype('f4')); me.update(); return sett,me
def crystal():
    m=bpy.data.materials.new('crystal'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; a=nt.nodes.new('ShaderNodeAttribute'); a.attribute_name='sp'; c=node(nt,'ValToRGB'); e=c.color_ramp.elements; e[0].color=(.02,.13,.30,1); e[1].color=(.80,1.,1.05,1); q=e.new(.45); q.color=(.16,.55,.85,1); L(a.outputs['Fac'],c.inputs[0]); L(c.outputs[0],b.inputs['Base Color']); L(c.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=.42; b.inputs['Roughness'].default_value=.05; b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.02; b.inputs['IOR'].default_value=1.9; return m
