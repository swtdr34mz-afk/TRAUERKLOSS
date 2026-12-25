"""The panel as it will look in use, from one render of tears.py: writing, values, what glows. tears_draft.py IN.exr OUT.png [scale 1|2]"""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
H_=os.path.dirname(os.path.abspath(__file__)); F=H_+'/fonts/'; K=int(sys.argv[3]) if len(sys.argv)>3 else 1; W,H=1500*K,960*K; S=4 if K==1 else 2; k=S*K
c=OpenEXR.File(sys.argv[1]).channels(); z=c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4').copy()
if z.shape[1]!=W: z=cv2.resize(z,(W,H),interpolation=cv2.INTER_CUBIC).clip(0)
src=open(H_+'/tears.py').read(); T,DIST=math.radians(13),34.; ct,s_=math.cos(T),math.sin(T)
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
KX=[105.5+111*i+34*(i//4) for i in range(12)]; KY=772; NAMES=('REED','WOOD','AIR','WARM','LIFE','SLIDE','VIB','RATE','DAM','ROOM','SIZE','VOLUME'); VAL=eval(re.search(r'VAL=(\[.*?\])',src)[1]); STOPS=eval(re.search(r'STOPS=(\[.*?\])',src)[1]); PITCH=math.radians(-7.5); PIV=-7.6; YR=U(0,316,1.75)[1]
SW=(735,831,983,1076); DX,DY=1215,322; cx,cy=U(DX,DY); st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,float)-a)/(b-a),0,1)); ICE=np.array([.36,.80,1.0])
font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*S,H*S),0)
def put(im,x,y,t,s,sp=0,anchor='m',f='Kufam-Name',v=255):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0)
    for q,a in zip(t,w): d.text((X,y*k),q,font=f,fill=v,anchor='lm'); X+=a
down=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
rg=np.random.default_rng(2); fib=nd.gaussian_filter(rg.normal(size=(H,W)),(.8*K,7*K)); fib/=fib.std()
# ---- inlaid: thin letters of mother of pearl, let into the wood; they take the light of the place where they are
pearl=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); pearl.paste(255,(int(40*k),int(20*k)),a)
put(pearl,553,35,'TRAUERKLOSS',30,6.5)
for x,t in zip(SW,('SCALE','WHITE KEYS','SPLIT','MPE')): put(pearl,x+17,35,t,16,1,'l')
for x,t in zip(KX,NAMES): put(pearl,x,KY-72,t,17.5,1.2)
d=ImageDraw.Draw(pearl)
for x in (330,366): d.ellipse([(x-13)*k,(35-13)*k,(x+13)*k,(35+13)*k],outline=235,width=int(1.8*k))
put(pearl,330,35.6,'?',19); X,Y=366-7.6,35-6.4; q=lambda p:[((X+u*.95)*k,(Y+v*.95)*k) for u,v in p]; d.polygon(q([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=235); d.rounded_rectangle([*q([(.4,2.2)])[0],*q([(12.6,4)])[0]],.7*k,fill=235); d.arc([*q([(9.6,4.4)])[0],*q([(15.2,8.6)])[0]],-95,95,fill=235,width=int(1.5*k))
m=down(pearl); m=np.clip(m*(1.10+.10*fib),0,1); lum=nd.gaussian_filter(z.max(-1),14*K); L=(.30+1.05*lum/(lum+.22))[...,None]; edge=np.clip(nd.shift(m,(-1.0*K,-.8*K),order=1)-m,0,1)[...,None]; pc=np.array([.50,.58,.62])*(1+.10*fib[...,None]*np.array([1,.2,-.8])); z=z*(1-.55*edge); z=z*(1-m[...,None])+m[...,None]*pc*L*1.55
# ---- burnt into the cane
burn=new()
for x0,t in zip(STOPS,('DUDUK','LOW','BASS')):
    x=x0+.80; b=.84-.635*float(st(-4.8,.9,x))-.030*float(st(.9,1.62,x)); w=np.array([PIV-PIV*math.cos(PITCH)+x*math.cos(PITCH)+b*math.sin(PITCH),YR,.90+PIV*math.sin(PITCH)-x*math.sin(PITCH)+b*math.cos(PITCH)]); px,py=P(*w); put(burn,px,py,t,21,2.2)
b=np.clip(down(burn)*(1.15+.16*fib),0,1); halo=(nd.gaussian_filter(b,2.2*K)*.5)[...,None]; z*=(1-.965*b[...,None])*(1-halo*np.array([.45,.62,.75]))
# ---- what glows: water with light in it, ice blue, one colour everywhere
yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K; add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4')
def bead(x,y,r,v):
    global add,white; q=np.hypot(xx-x,yy-y); s=q<r*5; add[s]+=v*(.95*np.exp(-(q[s]/(r*.92))**4)*(.45+.55*np.clip((yy[s]-y)/r*.5+.6,0,1.2))+.20*np.exp(-q[s]/(r*1.15))); white[s]+=v*.55*np.exp(-((q[s])/(r*.48))**2)
for x,on in zip(SW,(1,0,1,1)): bead(x,34,8.2,.95 if on else 0)
MAQ=[0,1,4,5,7,8,10]; ROOT=2; tones=[(ROOT+t)%12 for t in MAQ]; quarter=lambda i:P(cx+2.17*math.cos(math.radians(90-15*i)),cy+2.17*math.sin(math.radians(90-15*i)),.05)
for i in range(24):
    x,y=quarter(i); n=i/2; v=(.95 if n==ROOT else .55 if n in tones else 0) if i%2==0 else 0; v=1.25 if n==9 else v; bead(x,y,9.6 if i%2==0 else 6,v) if v else None      # an A sounds
ring=new(); d=ImageDraw.Draw(ring); RR=42.6
for x,v in zip(KX,VAL):
    if v>.004: d.arc([(x-RR)*k,(KY-RR)*k,(x+RR)*k,(KY+RR)*k],135,135+270*v,fill=255,width=int(2.6*k)); a=math.radians(135+270*v); e=(x+(RR-1.3)*math.cos(a),KY+(RR-1.3)*math.sin(a)); d.ellipse([(e[0]-2.7)*k,(e[1]-2.7)*k,(e[0]+2.7)*k,(e[1]+2.7)*k],fill=255)
rm=down(ring); near=np.min([np.hypot(xx-x,yy-KY) for x in KX],0); inside=st(48,45.5,near)*st(35.5,37.5,near); soft=nd.gaussian_filter(rm,2.2*K)*1.5+nd.gaussian_filter(rm,5*K)*1.2; alive=(.74+.26*np.sin(xx*.21+np.sin(yy*.17)*2.1)*np.sin(yy*.19+1.3)); add+=(.62*rm*alive+.62*soft)*inside; white+=.26*rm*alive*inside; add+=.10*nd.gaussian_filter(rm,9*K)*st(46,52,near)
txt=new(); put(txt,DX,DY-9,'HIJAZ',37,3); put(txt,DX,DY+27,'ON D',17,2.4); put(txt,1296,35.6,'INIT',22,2); put(txt,1428,34.5,'SAVE',15.5,1.2); d=ImageDraw.Draw(txt); [d.polygon([((x-s*5)*k,27.5*k),((x-s*5)*k,41.5*k),((x+s*6)*k,34.5*k)],fill=255) for x,s in ((1180,-1),(1386,1))]
t=down(txt); add+=.92*t+.30*nd.gaussian_filter(t,3*K)+.42*nd.gaussian_filter(t,8*K); white+=.42*t
names=new(); dim=new()
for i,t in enumerate(['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']): a=math.radians(30*i); put(names if i in tones else dim,DX+148*math.sin(a),DY-148*math.cos(a)*.974,t,20,.5)
nn=down(names); z=z*(1-nn[...,None])+nn[...,None]*np.array([.46,.60,.68]); add+=.10*nd.gaussian_filter(nn,5*K); nn=down(dim)*.42; z=z*(1-nn[...,None])+nn[...,None]*np.array([.26,.31,.34])
r=np.hypot(xx-DX,(yy-DY)/.985); add+=.030*np.exp(-((r-176)/9)**2)*(.4+.6*np.clip((xx-DX+yy-DY)/260+.4,0,1))+.030*np.exp(-(r/120)**2)      # the heavy drop holds some of the light
z=z+add[...,None]*ICE*1.35*np.array([.42,.86,1.12])+white[...,None]*np.array([.75,.95,1.0])
# ---- the picture
ux,uy=xx/1500-.5,yy/960-.5; vig=1-.52*st(.40,.92,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35); aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); im=aces(1.0*np.maximum(z*vig[...,None],0)**1.05)
Image.fromarray((np.clip(im+rg.normal(size=(H,W,1))*.0035,0,1)*255+.5).astype('u1')).save(sys.argv[2])
