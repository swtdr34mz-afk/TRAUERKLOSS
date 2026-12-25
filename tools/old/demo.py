import sys; from play import *; import play
def solo(name, notes, tail=4.4, seed=3, **k):
    ev, cv, t = phrase(notes, seed=seed); o = dict(inst=0, slide=.38, vib=.55, vibhz=5.3, air=.5, life=.5, room=.36, size=.56, warm=.5, legato=.7, inhale=.35); o.update(k)
    x = render(ev, t + tail, curve=cv, bend=play.phrase.bend, **o)
    if name: save(name, x)
    return x
def dam(n, key, g=.030, root=D, start=.15, stop=5.5):
    """the second player: one tone, swelling like a slow sea, without an end"""
    T = n / 48000; cv = [(0, .62)]; t = start
    while t < T: cv += [(t + 2.6, .86), (t + 5.4, .66)]; t += 5.6
    y = render([(start, T - stop - start, key, .55)], T, curve=cv, inst=0, vib=.05, life=.42, room=.45, size=.6, warm=.62, inhale=0, endless=1)[:n]; y = np.pad(y, ((0, n - len(y)), (0, 0))); return y / y.std() * g * np.array([1.25, .75])
lament = [(3.2,69,.6,0,'u'),(.5,70,.62),(.5,69,.6),(.4,67,.58),(2.4,65,.6,67),(.35,64,.55),(.35,65,.58),(.8,64,.55),(3.4,62,.55,64,'f'),(1.1,0,0),
 (.45,62,.55),(.45,64,.6),(.9,65,.66,0,'u'),(.3,67,.7),(2.8,69,.82,(70,)),(.3,70,.8),(.3,69,.75),(.35,67,.7),(.5,65,.66),(2.3,67,.66,69,'f'),(1.0,0,0),
 (.6,69,.74,0,'u'),(3.0,70,.92,(69,)),(.35,72,.9),(.35,70,.85),(.4,69,.78),(1.7,67,.7,69),(.3,65,.64),(.3,67,.64),(.35,65,.6),(.9,64,.58,(65,)),(5.0,62,.5,(64,62,64),'f')]
hijaz = [(2.8,62,.55,0,'u'),(.5,63,.6),(.5,66,.66),(2.6,67,.74,69,'p'),(.28,66,.68),(.28,67,.68),(.28,66,.66),(.6,63,.6),(3.0,62,.56,63,'f'),(1.1,0,0),(.4,66,.66),(.4,67,.7),(2.6,69,.86,70,'u'),(.3,70,.86),(.3,69,.8),(.35,67,.72),(1.6,66,.66,67),(.4,63,.6),(4.4,62,.52,(63,62,63),'f')]
bass = [(4.2,50,.62,0,'u'),(.7,51,.62),(.7,54,.68),(3.4,55,.78,57),(.5,54,.68),(.9,51,.62),(4.2,50,.6,51,'f'),(1.2,0,0),(1.0,45,.6,0,'u'),(.7,46,.64),(3.6,50,.74),(.6,48,.64),(.8,46,.62),(5.2,45,.55,46,'f')]
glide = [(2.4,62,.6),(2.6,69,.75),(1.8,67,.68),(1.8,70,.82),(2.4,69,.68),(1.2,66,.62),(2.8,62,.6,0,'f'),(1.0,0,0),(1.8,69,.72),(3.2,74,.92),(1.6,72,.76),(1.6,69,.68),(1.4,67,.62),(1.4,63,.6),(4.2,62,.55,0,'f')]
if __name__ == '__main__':
    w = sys.argv[1] if len(sys.argv) > 1 else '12345'
    if '1' in w: x = solo(None, lament, scale=KURD if False else NAHAWAND); save('1 Duduk Klage mit Dam', x / x.std() * .05 + dam(len(x), 57))
    if '2' in w: solo('2 Duduk allein Hijaz', hijaz, scale=HIJAZ, seed=8)
    if '3' in w: solo('3 Bass-Duduk', bass, scale=HIJAZ, inst=2, vib=.42, size=.62, room=.4)
    if '4' in w: solo('4 Duduk gleitende Toene', glide, scale=HIJAZ, slide=.8, vib=.5)
    if '5' in w:   # the real one first, then ours, the same notes
        out = []; R_ = os.environ.get('DUDUK_REF', '/home/claude/ref/dud/')
        for f in ('57G2', '60S2', '65S2', '70S1'):
            k = int(f[:2]); r = wavfile.read(f'{R_}{f}.wav')[1].astype(float)[:48000 * 3]; r[-2400:] *= np.linspace(1, 0, 2400); T = len(r) / 48000; y = render([(.02, T - .10, k, .72)], T + .6, inst=0, vib=.45, inhale=0, room=.13, size=.25)
            out += [np.stack([r, r], 1) / np.sqrt((r ** 2).mean()) * .1, np.zeros((14400, 2)), y / np.sqrt((y[:int(T * 48000)] ** 2).mean()) * .1, np.zeros((19200, 2))]
        save('5 Vergleich erst echt dann unsere', np.concatenate(out))
