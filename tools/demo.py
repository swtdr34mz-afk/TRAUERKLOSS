"""the listening example, on the plugin's own core: single tones, a lament bound, the same with small gaps between the keys as people really play. Usage: demo.py OUT.wav [part]"""
from live import *
def line(ph,t,over,r):
    ev=[]
    for p in ph:
        if not isinstance(p,list): t+=p[0]; continue
        for i,(d,k,v) in enumerate(p):
            d*=1+r.uniform(-.04,.05); ev+=[(t,'on',k,v),(t+d+(over if i<len(p)-1 else 0),'off',k,0)]; t+=d
    return ev,t
HIJAZ=[4,5.1,7.9,9,11,0,2]      # E F(+10) G#(-10) A B C D
F_,G_=65.1,67.9
single=[[(2.8,64,.72)],(.7,),[(2.8,69,.84)],(.7,),[(3.0,59,.66)],(1.2,)]
lament=[[(2.7,64,.72),(.24,F_,.74),(.42,64,.70),(.55,62,.66),(2.9,60,.68),(.22,62,.66),(.40,60,.64),(3.0,59,.60)],(.8,),
 [(.42,59,.62),(.42,60,.68),(.55,62,.74),(2.6,64,.86),(.20,F_,.86),(.36,64,.82),(.5,F_,.86),(2.7,G_,.94),(.20,69,.9),(.40,G_,.84),(.40,F_,.78),(2.6,64,.74)],(.8,),
 [(.9,G_,.84),(2.5,69,.98),(.34,G_,.86),(.40,F_,.80),(.20,G_,.78),(.44,F_,.76),(.5,64,.72),(.20,F_,.70),(.5,64,.68),(.6,62,.66),(4.6,64,.62)],(1.2,)]
short=lament[2:]
SET=dict(inst=0,air=.5,vib=.62,vibhz=5.6,wood=.8,reed=.80,warm=.28,life=.72,slide=0,room=.22,size=.5,vol=.15)
def piece(part=None,seed=1):
    r=np.random.default_rng(seed); ev,t=line(single,.3,0,r); m=[t]; e,t=line(lament,t,.015,r); ev+=e; m.append(t); e,t=line(short,t,-.035,r); return ev+e,t,m
if __name__=='__main__':
    ev,t,m=piece(); x=render(ev,t+1.5,scale=HIJAZ,**SET); print('parts begin at',np.round(m,1),'end',round(t,1),'peak',np.abs(x).max(),'nan',np.isnan(x).any()); wavfile.write(sys.argv[1],48000,(x/np.abs(x).max()*.75*32767).astype('i2'))
