"""dsp/measured.inc: the duduk's colour, key by key, from the recorded tones (credits: README). 48 overtones in dB under the whole tone, at a full
but not hard breath. Up to key 59 from the first round's table (tools/old). Usage: table.py DIR_WITH_WAVS"""
import re,sys,os,numpy as np; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H+'/recorded'); from pit import *
s=open(H+'/old/measured_engine1.inc').read(); i=s.index('NEYS[]'); s=s[i:s.index('};',i)]; f=lambda q:np.array([float(v.strip().rstrip('f')) for v in q.split(',') if v.strip()])
old={int(k):f(a) for k,a in re.findall(r'\{(\d+),\{([^{}]*)\}',s)}; new={}
for fn in sorted(glob.glob(sys.argv[1]+'/*S*.wav')):
    x=load(fn); k=int(os.path.basename(fn)[:2]); f0=440*2**((k-69)/12); n=int(48000/f0*40); w=np.blackman(n); hs=[];ns=[];e=[]
    for a in range(12000,len(x)-n-2400,n//2):
        S=np.abs(np.fft.rfft(x[a:a+n]*w,1<<16)); q_=np.arange(len(S))*48000/65536; m=(q_>f0*.93)&(q_<f0*1.07); f1=q_[m][S[m].argmax()]
        hs.append([S[(q_>f1*q-14)&(q_<f1*q+14)].max() if f1*q<23000 else 1e-9 for q in range(1,49)]); ns.append([np.median(S[(q_>f1*(q+.35))&(q_<f1*(q+.65))]) if f1*(q+1)<23900 else 1e-9 for q in range(1,49)]); e.append(20*np.log10(x[a:a+n].std()+1e-9))
    hs,ns,e=20*np.log10(np.array(hs)+1e-12),20*np.log10(np.array(ns)+1e-12),np.array(e); top=e>max(e)-9; h=np.median(hs[top],0); g=np.median(ns[top],0); p=10*np.log10((10**(h/10)).sum())
    h=np.where(h-g<11,np.minimum(h,g+3)-3,h)-p; new.setdefault(k,[]).append(h)       # what hardly stands out of the noise is mostly noise
new={k:np.mean(v,0) for k,v in new.items()}; out=[]
for k in (54,57,59,60,62,64,65,67,69,70):
    v=(new[k].copy() if k in new else np.r_[old[k],np.full(8,-80.)]); 
    if k in new: v[:40]=.72*v[:40]+.28*old[k]
    hz=440*2**((k-69)/12)*np.arange(1,49); sm=np.convolve(np.pad(v,3,'edge'),[1,2,3,4,3,2,1],'valid')/16; u=np.clip((np.arange(48)-8)/6,0,1); v=v*(1-u)+sm*u       # high up only the shape counts
    v=np.minimum(v,np.interp(np.log2(hz),np.log2([100,1500,2500,4000,6000,9000,13000]),[0,0,-24,-44,-60,-74,-95])); v=np.maximum(v-10*np.log10((10**(v/10)).sum()),-95); out.append((k,v)); print(k,v[:20].round().astype(int).tolist())
open(H+'/../dsp/measured.inc','w').write('/* Measured on recorded tones of real duduks (credits: README), written by tools/table.py. 48 overtones in dB under the whole tone, at a full breath */\nstruct Anchor { int key; float lv[48]; };\nstatic const Anchor DUDUKS[] = {\n'+',\n'.join('{%d,{%s}}'%(k,','.join('%.1ff'%q for q in v)) for k,v in out)+'\n};\nstatic constexpr int NDUDUKS = %d;\n'%len(out))
