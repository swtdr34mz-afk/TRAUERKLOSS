"""The plugin's pictures from the renders of tears.py: tears_assets.py DIR ../../res/gui     (DIR = the .exr files of all jobs in jobs.txt)
panel.jpg 200 % at rest with everything that is written, lit.jpg the same with every drop alight, knobs.jpg the row of caps (y 728 to 816), turns.jpg every cap in 20 places over 45 degrees (it comes round eight times), dry.jpg 100 % the instrument without rain (y 596 to 960),
pointer.png the tear in 37 places, bridle.png five places of the bridle; src/Keys.h = where things are"""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
D,OUT=sys.argv[1],sys.argv[2]; H_=os.path.dirname(os.path.abspath(__file__)); F=H_+'/fonts/'; K=2; W,H=1500*K,960*K; S=2; k=S*K; os.makedirs(OUT,exist_ok=True)
def rd(f):
    c=OpenEXR.File(D+'/'+f+'.exr').channels(); return c['RGBA'].pixels.astype('f4')
jobs=[l.split() for l in open(H_+'/jobs.txt') if l.strip()]
def join(what,w,h,k_,ox=0,oy=0):      # the tiles overlap: soft seams
    A=np.zeros((h,w,3),'f4'); N=np.zeros((h,w,1),'f4')
    for name,pct,spp,wh,x,y,cw,ch in jobs:
        if wh!=what: continue
        t=rd(wh+'_'+name)[...,:3]; th,tw=t.shape[:2]; X,Y=round((float(x)-ox)*k_),round((float(y)-oy)*k_); r=lambda n,a,b:np.minimum(np.clip((np.arange(n)+1)/(20*k_),0,1) if a else 1,np.clip((n-np.arange(n))/(20*k_),0,1) if b else 1)*np.ones(n); m=(r(th,Y>0,Y+th<h-2)[:,None]*r(tw,X>0,X+tw<w-2)[None])[...,None].astype('f4')+1e-4; th,tw=min(th,h-Y),min(tw,w-X); A[Y:Y+th,X:X+tw]+=(t*m)[:th,:tw]; N[Y:Y+th,X:X+tw]+=m[:th,:tw]
    assert (N>0).all(),(what,'holes'); return A/N
src=open(H_+'/tears.py').read(); T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
KF=.92; KX=[75+118*i+26*(i//4) for i in range(12)]; KY=772; NAMES=('REED','WOOD','AIR','WARM','LIFE','SLIDE','VIB','RATE','DAM','ROOM','SIZE','VOLUME'); STOPS=eval(re.search(r'STOPS=(\[.*?\])',src)[1]); PITCH=math.radians(-7.5); PIV=-7.6; YR=U(0,316,1.75)[1]
SW=(735,831,983,1076); DX,DY=1215,322; cx,cy=U(DX,DY); st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,float)-a)/(b-a),0,1)); ICE=np.array([.36,.80,1.0])*1.35*np.array([.42,.86,1.12]); WHITE=np.array([.75,.95,1.0])
font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*S,H*S),0)
def put(im,x,y,t,s,sp=0,anchor='m',f='Kufam-Name',v=255):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0)
    for q,a in zip(t,w): d.text((X,y*k),q,font=f,fill=v,anchor='lm'); X+=a
down=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)
def grade(z,x0=0,y0=0,k_=K,vig=True):      # the exposure and the dark edges of the draft
    h,w=z.shape[:2]; yy,xx=np.mgrid[0:h,0:w].astype('f4'); ux,uy=((xx+.5)/k_+x0)/1500-.5,((yy+.5)/k_+y0)/960-.5; v=1-.52*st(.40,.92,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35) if vig else np.ones((h,w)); return aces(np.maximum(z*v[...,None],0)**1.05)
def gild(z,x0=0,y0=0,k_=K):      # seen small, the dark depths of the ornament swallow the gold: so it gets more light than the wood
    h,w=z.shape[:2]; yy,xx=np.mgrid[0:h,0:w].astype('f4'); xx=(xx+.5)/k_+x0; yy=(yy+.5)/k_+y0; d=np.min([np.hypot(xx-x,yy-KY) for x in KX],0); return z*(1+(np.array([1.62,1.48,1.25],'f4')-1)*(1-st(50.5*KF,53*KF,d))[...,None])
rg=np.random.default_rng(2); save=lambda im,n,q=91:Image.fromarray((np.clip(im+rg.normal(size=im.shape[:2]+(1,))*.0035,0,1)*255+.5).astype('u1')).save(OUT+'/'+n,quality=q,subsampling=0,optimize=False)
z=gild(join('panel',W,H,K)); clean=z.copy(); fib=nd.gaussian_filter(rg.normal(size=(H,W)),(.8*K,7*K)); fib/=fib.std()
# ---- inlaid: thin letters of mother of pearl, let into the wood; they take the light of the place where they are
pearl=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); pearl.paste(255,(int(40*k),int(20*k)),a)
put(pearl,553,35,'TRAUERKLOSS',30,6.5)
for x,t in zip(SW,('SCALE','WHITE KEYS','SPLIT','MPE')): put(pearl,x+17,35,t,16,1,'l')
for x,t in zip(KX,NAMES): put(pearl,x,KY-72,t,17.5,1.2)
m=down(pearl); m=np.clip(m*(1.10+.10*fib),0,1); lum=nd.gaussian_filter(z.max(-1),14*K); L=(.30+1.05*lum/(lum+.22))[...,None]; edge=np.clip(nd.shift(m,(-1.0*K,-.8*K),order=1)-m,0,1)[...,None]; pc=np.array([.50,.58,.62])*(1+.10*fib[...,None]*np.array([1,.2,-.8])); z=z*(1-.55*edge); z=z*(1-m[...,None])+m[...,None]*pc*L*1.55
# ---- burnt into the cane
burn=new()
for x0,t in zip(STOPS,('DUDUK','LOW','BASS')):
    x=x0+.80; b=.84-.635*float(st(-4.8,.9,x))-.030*float(st(.9,1.62,x)); px,py=P(PIV-PIV*math.cos(PITCH)+x*math.cos(PITCH)+b*math.sin(PITCH),YR,.90+PIV*math.sin(PITCH)-x*math.sin(PITCH)+b*math.cos(PITCH)); put(burn,px,py,t,21,2.2)
b=np.clip(down(burn)*(1.15+.16*fib),0,1); halo=(nd.gaussian_filter(b,2.2*K)*.5)[...,None]; z*=(1-.965*b[...,None])*(1-halo*np.array([.45,.62,.75]))
save(grade(z),'panel.jpg')
# ---- every drop alight
add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4')
def bead(x,y,r,v=1.):
    q0=int(max(0,(y-60)*K)),int(min(H,(y+60)*K)),int(max(0,(x-60)*K)),int(min(W,(x+60)*K)); yy,xx=np.mgrid[q0[0]:q0[1],q0[2]:q0[3]].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K; q=np.hypot(xx-x,yy-y); s=slice(q0[0],q0[1]),slice(q0[2],q0[3]); f=1-st(38,56,q)
    add[s]+=v*f*(.95*np.exp(-(q/(r*.92))**4)*(.45+.55*np.clip((yy-y)/r*.5+.6,0,1.2))+.20*np.exp(-q/(r*1.15))); white[s]+=v*.55*np.exp(-(q/(r*.48))**2)
for x in SW: bead(x,34,8.8,.95)
at=[P(cx+2.17*math.cos(math.radians(90-15*i)),cy+2.17*math.sin(math.radians(90-15*i)),.05) for i in range(24)]
for i,(x,y) in enumerate(at): bead(x,y,9.6 if i%2==0 else 6.4,1.15)
save(grade(z+add[...,None]*ICE+white[...,None]*WHITE),'lit.jpg')
# ---- the row of knobs, the dry wood
save(grade(gild(join('dry',1500,364,1,0,596),0,596,1),0,596,1),'dry.jpg',92)
C_=84; turns=[grade(gild(join('turn%d'%q,W,88*K,K,0,728),0,728),0,728) for q in range(20)]; save(turns[0],'knobs.jpg',93)
at_=np.vstack([np.hstack([t[int((KY-728-C_/2)*K):][:C_*K,int((x-C_/2)*K):int((x+C_/2)*K)] for x in KX]) for t in turns]); Image.fromarray((np.clip(at_,0,1)*255+.5).astype('u1')).save(OUT+'/turns.jpg',quality=86,subsampling=2,optimize=True)
# ---- the pointer, the tear of crystal: 37 places of its way, 7.5 degrees apart, each in a cell of 84 around the axis
ZP=1.31+.252*KF; axis=[P(*U(x,KY,1.31+.160*KF),ZP) for x in KX]; j=next(l for l in jobs if l[3]=='pointer'); ce=[]
for q in range(37):
    p=rd('pointer%d_pt'%q); a=np.clip(p[...,3],0,1); c=grade(p[...,:3]/np.maximum(a,1e-3)[...,None],vig=False); X,Y=(axis[5][0]-C_/2-float(j[4]))*K,(axis[5][1]-C_/2-float(j[5]))*K; ce.append(cv2.warpAffine(np.dstack([c*a[...,None],a]),np.float32([[1,0,-X],[0,1,-Y]]),(C_*K,C_*K),flags=cv2.INTER_LINEAR))
o=np.hstack(ce); o[...,:3]/=np.maximum(o[...,3:],1e-3); Image.fromarray((np.clip(o,0,1)*255+.5).astype('u1'),'RGBA').save(OUT+'/pointer.png')
# ---- the bridle: its own colours, and beside it only the shadow it throws
fr=[]; places=[]
for q in range(5):
    j=next(l for l in jobs if l[3]=='bridle%d'%q); x,y,w,h=map(float,j[4:8]); A=rd('bridle%d_b%d'%(q,q))[...,:3]; m=np.clip(rd('mask%d_b%d'%(q,q))[...,3],0,1); n=A.shape; B=clean[int(y*K):int(y*K)+n[0],int(x*K):int(x*K)+n[1]]; la,lb=(nd.gaussian_filter(v.mean(-1),1.2*K) for v in (A,B)); near=np.exp(-(nd.distance_transform_edt(m<.02)/(13*K))**2); sh=np.clip((1-la/np.maximum(lb,.004)-.05)*1.05,0,.9)*near*(m<.98)*st(.010,.035,lb); sh=nd.gaussian_filter(np.where(m>.02,sh.max()*.6,sh),.8*K)*(1-m)
    ga,gb=grade(A,x,y),grade(B,x,y); a=m+(1-m)*sh; c=np.clip(ga-(1-m)[...,None]*gb,0,1)*(m>.004)[...,None]; o=np.dstack([np.where(a[...,None]>.004,np.minimum(c/np.maximum(a,1e-3)[...,None],1),0),a]); fr.append((o*255+.5).astype('u1')); i=np.where(m[:,n[1]//2-40:n[1]//2+40].max(1)>.5)[0]; ii=np.where(m.max(0)>.5)[0]; places.append((x,y,y+i[0]/K,y+(i[-1]+1)/K,x+(ii[0]+ii[-1])/2/K))
w=min(f.shape[1] for f in fr); h=min(f.shape[0] for f in fr); Image.fromarray(np.hstack([f[:h,:w] for f in fr]),'RGBA').save(OUT+'/bridle.png')
f=lambda v:', '.join('%.1ff'%q for q in v)
open(H_+'/../../src/Keys.h','w').write('''/* made by tools/design/tears_assets.py: where the knobs, the drops and the bridle are on the panel */
#pragma once
static constexpr float KNOB_X[12] = { %s }, KNOB_Y = %.1ff, AXIS_X[12] = { %s }, AXIS_Y = %.1ff, KNOB_F = %.2ff, DISC[3] = { %.1ff, %.1ff, 186.0f }, DROP_X[24] = { %s }, DROP_Y[24] = { %s };
/* the bridle: for each of its five pictures the place of the picture (x, y), the upper and the lower end of the bridle, its middle */
static constexpr float BRIDLE[5][5] = { %s }, BRIDLE_W = %.1ff, BRIDLE_H = %.1ff;
'''%(f(KX),KY,', '.join('%.2ff'%a for a,b in axis),axis[5][1],KF,DX,DY,f(a for a,b in at),f(b for a,b in at),', '.join('{ '+f(p)+' }' for p in places),w/K,h/K)); print(open(H_+'/../../src/Keys.h').read())
