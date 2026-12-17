"""PETITGRAIN listening sketch: one tune in, one piece out. Not FM-1 code: port the behaviour.
Build:     gcc -O3 -ffast-math synth.c -o synth -lm
By dice:   python3 piece.py dice SEED MODE SOUND          e.g.  python3 piece.py dice 7 0 3
By hand:   python3 piece.py keys SEED MODE SOUND "0:60 0.6:62 1.2:64 1.9:60"     (seconds:midi note)
First tune: python3 piece.py first SEED MODE SOUND        e.g.  python3 piece.py first 1 0 3
Form:      add KOAN (a trigram, about 3 minutes), SONATA (a hexagram, about 8.5, the default) or SUITE (three hexagrams, about 25)
To choose: the lines, from the bottom up (7 yang, 8 yin, 9 and 6 the same but moving), e.g. SONATA 798897, or KOAN 779. For a SUITE, the three hexagrams: 788978-768878-978878
           an opening (STATEMENT QUESTION FOG-MIST FOG-HAZE DUET SEA, and EROSION for a KOAN) and an ending (ARRIVAL ANSWER AFTERTHOUGHT FLOOR GATHERING GRAINS)
Modes 0 Dorian, 1 Lydian, 2 Phrygian, 3 Mixolydian. Sounds 1 BLOOM, 2 POND, 3 DUSK, 4 GLASS, 5 BRONZE, 6 SILT, 7 EMBER, 8 HALO.
Out:       piece.f32, 44.1 kHz stereo, 32-bit float.
Main parts: tune() rolls a tune, listen() reads one from the keys and finds its home note, palette() and grow2()
derive the other phrases from the tune's own notes, counter() writes the second voice, cast_() throws the lines, hand_()
and movement() turn them into a path, compose() plays the modules and blurs the seams, surface() keeps the loudness level, dress() adapts arrivals to the sound."""
import random,subprocess,math,sys
HOME_AT=[1e9]                                                                   # when the home note is first allowed
def dress(src,dst,snd):
    """every sound but 1 BLOOM (untouched) and 3 DUSK: quick arrivals (BRONZE is slowed again in synth.c). snd 3 DUSK: the body arrives gently, the colours open after it"""
    L=[l.split() for l in open(src)];last=-9
    for i,l in enumerate(L):
        t,n,v,z=float(l[0]),int(l[1]),float(l[2]),float(l[3]);end=t>=HOME_AT[0]-.01 and (n-BASE)%12==0;d=-.25*max(0,n-57)-(3 if end else 0);at=(.022+.06*z) if snd!=3 else (.14+.12*z)
        if t-last>3.5 and not end: d-=2.5 if snd!=3 else 1.5;at+=.03 if snd!=3 else .16
        if end: at=max(.35 if snd!=3 else 1.2,float(l[4]) if float(l[4])>=3 else 0)
        l[2]='%.4f'%(v*10**(d/20));l[4]='%.3f'%at;last=t
    open(dst,'w').write('\n'.join(' '.join(l) for l in L))
"""One tune in, one piece out. The tune comes from the dice or from the listener."""
import random,math,subprocess,sys
MODES=[[0,2,3,5,7,9,10],[0,2,4,6,7,9,11],[0,1,3,5,7,8,10],[0,2,4,5,7,9,10]]; MN=['DORIAN','LYDIAN','PHRYGIAN','MIXOLYDIAN']
home=lambda d:d%7==1
def fix(d,way=1): return d+way if home(d) else d                         # never the root
# ---------- a tune from the dice
def tune(R):
    while 1:
        n=R.choice([4,5,5,5,6,6,7]); d=[R.choice([5,5,5,3,4,7,2])]
        while len(d)<n:
            s=R.choice([-1,-1,1,1,-1,1,-2,2,3,-3]); x=d[-1]+s
            if home(x): x+=1 if s>0 else -1
            d.append(x)
        st=[b-a for a,b in zip(d,d[1:])]; leaps=[i for i,x in enumerate(st) if abs(x)>=2]
        ok=min(d)>=2 and max(d)<=10 and 2<=max(d)-min(d)<=6 and d.count(max(d))==1 and 1<=len(leaps)<=2 and d[-1] in(2,3,4,5,6) and d[-1]!=max(d) and len(set(d))>=min(4,n-1) and 3<=len({x%7 for x in d})<=4
        ok=ok and all(i+1>=len(st) or st[i]*st[i+1]<0 or abs(st[i+1])==1 for i in leaps) and len({x>0 for x in st})==2
        if not ok: continue
        g=[R.choice([.8,.8,1.2,1.5,1.9]) for _ in st]
        if max(g)/min(g)<1.8 or g[-1]<1.2: continue
        return d,[round(sum(g[:i]),2) for i in range(n)]
# ---------- a tune from the listener: (seconds, midi note)
def listen(played,mode):
    played=sorted(played)[:8]; pcs={p%12 for _,p in played}; best=None
    for root in range(12):
        sc={(root+x)%12 for x in MODES[mode]}; out=len(pcs-sc); r=sum(p%12==root for _,p in played)
        deg=[MODES[mode].index((p-root)%12)+1 if (p-root)%12 in MODES[mode] else 0 for _,p in played]
        sc_=100*out+40*r-(3 if 5 in deg else 0)-(2 if deg[-1] in(2,3,5) else 0)-(1 if 3 in deg else 0)
        if best is None or sc_<best[0]: best=(sc_,root,out,r)
    _,root,out,r=best; base=root+48 if root<12 else root          # root between C3 and B3
    ds=[]
    for _,p in played:
        x=p
        while (x-root)%12 not in MODES[mode]: x-=1                     # a foreign note slides down to the mode
        o=(x-base)//12; ds.append(7*o+MODES[mode].index((x-root)%12)+1)
    sh=7*round((5-sum(ds)/len(ds))/7); ds=[fix(d+sh) for d in ds]
    g=[b[0]-a[0] for a,b in zip(played,played[1:])]; md=max(.05,sorted(g)[len(g)//2]); g=[min(2.6,max(.6,x/md*1.2)) for x in g]
    return ds,[round(sum(g[:i]),2) for i in range(len(ds))],root,dict(foreign=out,root_played=r)
# ---------- everything else grows from the tune
def grow(A,rh):
    n=len(A);clamp=lambda d,a,b:max(a,min(b,d)); gap=[b-a for a,b in zip(rh,rh[1:])]; cum=lambda g:[round(sum(g[:i]),2) for i in range(len(g)+1)]
    f=lambda ds,w=1:[fix(d,w) for d in ds]; T={'A':(A,rh)}
    e=A[-1]-1; T['A2']=(A[:-1]+[fix(e,-1) if fix(e,-1)>=2 else A[-1]+1 if not home(A[-1]+1) else A[-1]+2],rh)      # the ending changes
    T['B']=(f([d+2 for d in A]),rh)                                                                      # the same shape, higher
    x=A[:2]+[3,2] if A[1]>3 else [A[0],4,3,2] if A[0]!=4 else [5,4,3,2]; T['C']=(x,cum([gap[0],1.4,1.7]))             # starts like the tune, falls, stops on the 2
    inv=[2*A[0]-d for d in A]; m=max(inv)
    T['D']=(f([clamp(d-7,-4,2) for d in A][:5],-1),cum([g*1.5+.4 for g in gap][:min(n,5)-1]))             # low, slow
    hi=[d+12-max(A) for d in A][::-1]; T['E']=(f(hi),cum([g*1.1 for g in gap[::-1]]))                     # backwards, high
    i=max(range(n-1),key=lambda i:abs(A[i+1]-A[i])); a,b=sorted((A[i],A[i+1])); T['F']=(f([a,a+max(5,b-a+2)]),[0,2.2])   # its widest leap, wider
    top=12; h=[top];k=0
    while h[-1]>3 and len(h)<9: h.append(fix(h[-1]-max(1,min(3,abs(A[(k+1)%n]-A[k%n]))),-1)); k+=1
    T['H']=(h+[-2],cum([gap[i%len(gap)]*1.15 for i in range(len(h))]))                                   # its rhythm, all the way down
    up=sorted(set(f([d-(0 if d<m else 0) for d in A]+[A[0]+4,max(A)+1])));up=[d for d in up if d>=2][:6]; T['N']=([-2]+up+[fix(up[-1]-1,-1)],cum([1.8]+[gap[i%len(gap)]*1.1 for i in range(len(up))]))  # its notes in rising order
    return T
import random,subprocess,math,sys
MODES=[[0,2,3,5,7,9,10],[0,2,4,6,7,9,11],[0,1,3,5,7,8,10],[0,2,4,5,7,9,10]]; MD=0;BASE=52
P=lambda d:BASE+12*((d-1)//7)+MODES[MD][(d-1)%7]
RH=[0,1.7,2.5,3.3,5.3]; RB=[0,1.2,2.6,3.4,5.3]
TUNE={'A':([5,7,6,4,5],RH),'A2':([5,7,6,4,3],RH),'B':([7,9,7,6,5],RB),'C':([4,3,2],[0,1.5,3.2])}
R=random.Random(8); U=R.uniform; EV=[]; G=[]; LOG=[]
def notes(ds,rh,t0,z=.2,pan=.5,step=1.3,walk=.03):
    n=len(ds)
    for i in range(n):
        q=min(.97,max(0,z+walk*i)); p=P(ds[i])
        EV.append((t0+rh[i]*step+R.gauss(0,.02),p,10**((-13*q-max(0,p-59)*.3+(1.2 if ds[i]==max(ds) else 0)-(3 if i==0 else 0))/20),q,(.26+.16*max(0,(rh[i]-rh[i-1])*step-.9))+.2*q if i else .85,1. if i==n-1 else min(1,.42*step**.6),pan,MD))
    return t0+rh[-1]*step
def gr(t,p,off,dur,sp,g,pan,p2=None,z=.3,sh=0):
    while p<40: p+=12
    cl=lambda x:min(.97,max(.03,x)); n0=58+(p-58)%12; sp*=2**((p-n0)/12); p=n0; off=max(.02,min(off,1.85-dur*sp))   # one recording per step of the mode, in the octave from 58. Others by speed, as in the firmware
    G.append((t,(p-40)*2.0+max(.02,off),dur,sp,g,cl(pan),cl(pan if p2 is None else p2),min(.97,z),sh))
def core(t,p,g,pan,z):
    for i in range(3): gr(t+i*.17,p,U(.25,.4),.5,2,g*[.75,1,.65][i],pan+U(-.12,.12),z=z)
cents=lambda c:2**(U(-c,c)/1200)
def gather(t,p,g,pan,z):
    for i in range(20):
        u=(i/20)**.55; gr(t-1.2*(1-u)+U(-.02,.02),p,U(.1,1.3),.035+.1*u**2,R.choice([1,2,2,4]) if u<.7 else 2,g*(.15+.55*u),pan+(1-u)*U(-.5,.5),pan,z+.15,2)
    core(t,p,g*.85,pan,z)
def shatter(t,p,g,pan,z):
    core(t,p,g*.8,pan,z); x=t+.34; gap=.045
    for i in range(18):
        u=i/18; gr(x,p,U(.1,1.4),U(.035,.09),R.choice([2,2,4,4,1]),g*.62*(1-u)**1.1*U(.5,1),pan+u*U(-.5,.5),z=z+.15+.45*u,sh=1); x+=gap*U(.5,1.6); gap*=1.1
def bounce(t,p,g,pan,z):
    x=t;gap=.34;o=U(.2,.5);s=R.choice([-1,1])
    for i in range(12):
        gr(x,p,o+i*.015,min(.30,gap*1.25+.04),2,g*(.72-.045*i),pan+s*i*.03,z=z+.1+.02*i,sh=0 if i<3 else 1); x+=gap; gap*=.82
def flutter(t,p,g,pan,z):
    x=t;s=R.choice([-1,1]);D=1.8
    while x<t+D:
        u=(x-t)/D; gr(x,p,.2+.9*u,.085,2 if R.random()<.85 else 4,g*.55*math.sin(math.pi*u)**1.2*U(.6,1.1),pan-s*.42*(1-2*u),z=z+.1,sh=0); x+=1/(8+10*math.sin(math.pi*u))*U(.85,1.15)
    core(t+.1,p,g*.5,pan,z)
def smear(t,p,g,pan,z):
    for i in range(9): gr(t+i*.16,p,.15+i*.09,U(.4,.8),R.choice([1,2,2])*cents(14),g*.5*math.sin(math.pi*(i+1)/10),pan+U(-.4,.4),pan+U(-.4,.4),z)
def rustle(t,p,g,pan,z,D=1.1,n=22):
    for i in range(n): gr(t+D*R.betavariate(1.8,2.2),p,U(.05,1.6),U(.010,.028),R.choice([1,2,4,4]),g*.6*U(.4,1.2),pan+U(-.45,.45),z=z+U(0,.3),sh=0)
    core(t,p,g*.4,pan,z)
def comet(t,ps,g=1,pan=.5,D=12,rate=9):
    """the tail: falls fast to the edge of hearing, then stays there and only gets rarer"""
    x=t;a=U(0,6.28)
    while x<t+D:
        u=(x-t)/D; lev=(.030+.16*math.exp(-u*9))*R.choice([.5,.7,1,1,1.7])
        p=ps[-1] if R.random()<.55 else R.choice(ps)
        gr(x,p,U(.1,1.2),U(.04,.13),R.choice([2,4,4,4]),g*lev,.5+.42*math.sin(a+u*5)+U(-.15,.15),z=.25+.4*u,sh=R.choice([0,1,1])); x+=R.expovariate(rate*(1-u)**1.4+.5)
GEST=[gather,shatter,bounce,flutter,smear,rustle]
def line(ds,rh,t0,g=1,pan=.5,z=.3,step=1.3,first=None,tail=12,kinds=GEST):
    last=None
    for i,d in enumerate(ds):
        k=first if first and i==0 else R.choice([q for q in kinds if q is not last]); k(t0+rh[i]*step,P(d),g,pan,z); last=k
    e=t0+rh[-1]*step
    if tail: comet(e+.5,[P(d) for d in ds],g,pan,tail)
    return e
CAP=.3
# how much louder each pitch from 33 to 80 comes out of the room than its neighbours, in dB, for each sound (measured)
CAL={6: [-1.2, 0.9, -1.5, -2.6, -1.5, -1.5, -2.6, -2.0, 0.4, 0.1, -0.2, -1.0, -0.3, -0.5, -1.4, -0.5, -0.8, -2.2, -0.3, 4.0, 1.9, -3.8, -3.8, 1.0, 1.7, -1.7, -2.8, 0.5, 0.1, -3.2, -4.3, -1.0, -1.0, -4.1, -4.1, -3.7, -3.0, -3.9, -5.0, -5.0, -5.0, -5.0, -5.0, -5.0, -5.0, -5.0, -5.0, -5.0], 7: [-2.0, -1.7, -2.7, -2.0, -1.7, -2.1, -2.1, -0.2, 1.0, -0.4, -0.3, -0.8, -0.3, -0.5, -0.4, 0.3, -0.4, -1.6, -0.7, 2.2, 1.4, -2.2, -2.7, -0.3, 0.9, -0.8, -0.8, 0.9, 0.2, -1.0, -1.8, -0.6, -0.6, -2.5, -3.0, -2.7, -1.2, -1.7, -3.1, -5.0, -4.6, -4.0, -5.0, -5.0, -5.0, -4.7, -5.0, -5.0], 8: [-3.3, -1.3, -3.1, -3.4, -3.3, -3.7, -4.0, -2.5, -1.6, -2.0, -1.5, -2.7, -2.7, -2.1, -0.9, -0.5, -1.9, -2.6, -1.0, 2.2, 0.7, -3.4, -3.3, -0.0, 0.6, -1.8, -2.1, 0.5, 0.3, -2.2, -2.8, -0.4, -0.6, -3.1, -3.4, -2.6, -1.6, -2.9, -3.8, -5.0, -4.8, -4.8, -5.0, -5.0, -5.0, -4.3, -5.0, -5.0], 4: [-5.0, -5.0, -5.0, 0.4, 1.0, -2.4, -2.3, 2.0, 3.7, 1.2, 2.6, -1.1, -2.3, -1.0, 0.9, 2.5, -0.0, -2.7, 0.2, 5.6, 5.0, -1.7, -4.6, -1.9, 1.8, -0.2, -1.3, 4.4, 2.8, -0.7, -2.3, 0.2, 1.4, -4.2, -1.7, -3.9, 2.2, -0.3, -0.3, -5.0, -4.1, -1.8, -5.0, -4.3, -4.1, -1.9, -3.0, -5.0], 5: [-5.0, -5.0, -5.0, -0.3, -0.4, -1.3, -1.7, -1.0, 2.6, 1.6, 1.8, -0.9, -2.8, 0.6, 0.9, 1.0, -1.6, -3.1, 0.4, 7.0, 3.3, -2.9, -4.9, -1.8, 2.9, -0.1, -0.5, 3.3, 0.9, -1.7, -2.1, 0.1, 0.4, -3.4, -1.5, -3.0, 0.0, -0.5, -1.7, -5.0, -3.2, -1.9, -4.3, -5.0, -3.3, -2.9, -5.0, -4.9], 1: [1.6, 3.0, -0.9, 0.1, -1.4, -0.2, -3.4, 1.5, 2.4, 0.3, 1.7, -3.2, -1.1, -1.0, -0.1, 2.7, -1.2, -0.6, -1.1, 6.3, 4.5, -3.6, -4.4, -4.4, 2.3, -0.5, -0.2, 5.4, 2.2, 0.1, -2.9, 0.9, 0.1, -2.0, 0.7, -3.1, 3.7, 1.8, 1.9, -3.2, -0.6, 1.2, -3.0, -1.3, -1.6, 1.9, 0.7, -0.9], 2: [-0.2, 5.1, -0.9, -0.0, 0.2, -1.9, -2.4, -1.9, 3.1, 1.6, 2.3, -1.2, -3.3, -0.3, -0.6, 1.0, -0.4, -2.8, 0.0, 7, 4.9, -3.5, -5, -2.3, 1.5, 0.2, -1.3, 5.2, 2.7, -0.5, -2.0, 0.5, 0.7, -2.6, -0.0, -2.0, 3.5, 2.0, 1.3, -3.2, -1.0, 0.3, -2.0, -1.7, -0.4, 2.8, 0.3, -0.3], 3: [-0.0, 5.7, -1.3, -0.3, -0.9, -0.7, -3.5, -2.4, 4.7, 0.8, 2.2, -0.6, -4.8, 1.1, -0.7, 0.4, 1.1, -3.4, 1.6, 6.5, 6.1, -3.1, -5, -3.6, 1.8, -1.3, -0.2, 5.6, 2.3, 0.8, -1.6, 1.4, -0.1, -3.7, -0.7, -1.5, 3.3, 3.3, 0.9, -4.4, -0.2, -0.2, -1.4, -2.6, 0.8, 1.7, 0.4, -0.2]}
def surface():
    """the pond has a level: a note is struck more softly when what still rings is already loud. Low notes count double"""
    ring=[];cut=0;EV.sort()
    for i,e in enumerate(EV):
        t,p,v,z,at,rg,pan,md=e; w=((1-z)**2.6+.22)*(4 if p<51 else 2.6 if p<56 else 1.2 if p<60 else 1)
        now=sum(x*10**(-6*(t-t0)/T) for t0,x,T in ring if t-t0<T); room=max(CAP-now,(.9 if t>=HOME_AT[0]-.01 and (p-BASE)%12==0 else .12)*v*v*w)
        if v*v*w>room: n=math.sqrt(room/w); cut=max(cut,20*math.log10(v/n)); v=n
        EV[i]=(t,p,v,z,at,rg,pan,md); ring=[r for r in ring if t-r[0]<r[2]]+[(t,v*v*w,26*2**((52-p)/30)*rg)]
    return cut
def go(out,secs,log=True):
    print('  loudest note lowered by %.1f dB'%surface()); EV.sort();G.sort()
    EV[:]=[(e[0],e[1],e[2]*10**(-CAL[SOUND][min(47,max(0,e[1]-33))]/20),*e[3:]) for e in EV]   # some pitches make the room ring: undo it
    open(out+'.txt','w').write('\n'.join('%.3f %d %.3f %.3f %.3f %.3f %.3f %d'%e for e in EV)); open(out+'g.txt','w').write('\n'.join('%.4f %.4f %.4f %.5f %.4f %.3f %.3f %.3f %d'%g for g in G))
    if SOUND>1: dress(out+'.txt',out+'.txt',SOUND)
    act=[];mx=0
    for g in G:
        act=[e for e in act if e>g[0]]+[g[0]+g[2]]; mx=max(mx,len(act))
    print(out,'notes',len(EV),'grains',len(G),'at once max',mx); EV.clear();G.clear()
    subprocess.run(['./synth',out+'.txt',out+'.f32',str(secs),'2','.03','.03','-1',out+'g.txt',str(MD),str(SOUND),'1',str(BASE%12),str(PALM)],check=True)
home=lambda d:d%7==1
def vary(ds,rh):
    """one small change from the original, never two"""
    ds,rh=list(ds),list(rh);n=len(ds);k=R.choice(['cut','late','bend','lean','shift','none'] if n>3 else ['lean','bend','none'])
    if k=='cut': ds,rh=ds[:-1],rh[:-1]
    if k=='late': ds=ds[1:];rh=[x-rh[1] for x in rh[1:]]
    if k=='bend':
        o=ds[-1];ds[-1]+=R.choice([-1,1])
        if home(ds[-1]): ds[-1]=2*o-ds[-1]
    if k=='lean':
        i=R.randrange(1,n);x=(rh[i]-rh[i-1])*.7;rh=[r+(x if j>=i else 0) for j,r in enumerate(rh)]
    if k=='shift':
        s=R.choice([-1,1]);e=[d+s for d in ds]; ds=[d if not home(d) else d+s for d in e]
    return ds,rh,k

STEP=1.45;REST=12.5;TOUCH=1.0;SOUND=3;PALM=0xFFF
def notes(ds,rh,t0,z=.2,pan=.5,step=None,walk=.03,g=0,ring=1):
    step=step or STEP;n=len(ds)
    for i in range(n):
        q=min(.97,max(0,z+walk*i));p=P(ds[i]);gap=(rh[i]-rh[i-1])*step if i else 9
        at=TOUCH*(1.25 if i==0 else .50+.16*max(0,gap-1))+.2*q
        db=-13*q-max(0,p-59)*.3-max(0,50-p)*.22+(1 if ds[i]==max(ds) else 0)-(2 if i==0 else 0)+g
        EV.append((t0+rh[i]*step+R.gauss(0,.02),p,10**(db/20),q,at,(1. if i==n-1 else .55)*ring,pan,MD))
    return t0+rh[-1]*step
def drop(t,d,z=.3,pan=.5,g=-2): LOG.append('    %d:%02d drop %d'%(t//60,t%60,d)); notes([d],[0],t,z,pan,g=g)
deg=lambda ds:[P(d) for d in ds]; rest=lambda m=1:REST*m*U(.8,1.25)
mark=lambda s:LOG.append('%d:%02d %s'%(t//60,t%60,s)); FAM={'A','A2','B','C'}; fam=0



# ---------------------------------------------------------------- the palette: what the tune uses, and what it keeps quiet about
cls=lambda d:d%7
def palette(A):
    P_={cls(d) for d in A}
    for k in(2,-2,4,1,-1,3):                                                  # one or two notes are not a colour: borrow the nearest
        if len(P_)<3 and not home(A[0]+k): P_.add(cls(A[0]+k))
    return P_,[c for c in(2,3,4,5,6,0) if c not in P_]          # used, held back. 1 is the root: never
def snap(d,pal):
    for k in(0,-1,1,-2,2,-3,3):
        if cls(d+k) in pal and not home(d+k): return d+k
def narrow(ds,rh,pal):
    """the same line, using only the tune's own notes; a note that would repeat the last one is dropped"""
    o=[];r=[]
    for d,t in zip(ds,rh):
        q=snap(d,pal)
        if o and q==o[-1]: continue
        o.append(q);r.append(t)
    if len(o)<2: return [snap(d,pal) for d in ds],list(rh)
    return o,r
def grow2(A,rh,pal):
    T=grow(A,rh); U={k:narrow(*v,pal) for k,v in T.items()}; n=len(A)
    e=A[-1]-1
    while cls(e) not in pal or home(e): e-=1
    U['A']=(A,rh);U['A2']=(A[:-1]+[e],rh)
    if U['B'][0]==A or len(U['B'][0])<3: U['B']=(A[::-1],[round(rh[-1]-x,2) for x in rh[::-1]])
    U['C']=(A[:-1],rh[:-2]+[round(rh[-2]+.9,2)]) if n>3 else (A[:2],[0,2.1])                             # broken off before its last note
    for k in 'DEHN':
        if len(U[k][0])<3: U[k]=narrow(A[::-1] if k!='N' else sorted(set(A))+[max(A)+7],T['A'][1],pal) if k!='D' else ([d-7 for d in A],rh)
    for k in U:
        if len(U[k][0])<2: U[k]=(list(A),list(rh))                          # a tune on one note: let it be
    return T,U
def counter(A,rh,pal,r):
    """a second voice: it moves when the tune waits, goes the other way, and keeps its distance"""
    gaps=sorted(range(len(rh)-1),key=lambda i:rh[i]-rh[i+1])[:min(3,len(rh)-1)]; on=sorted([rh[i]+.52*(rh[i+1]-rh[i]) for i in gaps]+[rh[-1]+1.5]+([rh[-1]+3.1] if r.random()<.4 else []))
    snd=lambda t:[a for a,x in zip(A,rh) if x<=t][-1]; ste=[b-a for a,b in zip(A,A[1:])]; best=[]
    lowv=[d for d in range(-5,13) if cls(d) in pal and not home(d)]; up=sum(A)/len(A)<5
    cand=[d for d in lowv if (d>max(A) if up else d<min(A))][:7] if up else [d for d in lowv if d<min(A)][-7:]
    if len(cand)<3: cand=[d for d in lowv if d<min(A)][-7:] if up else [d for d in lowv if d>max(A)][:7]
    if len(cand)<2: cand=sorted({snap(d,pal) for d in(min(A)-7,min(A)-3,max(A)+3)})
    def walk(p):
        if len(p)==len(on):
            sc=0
            for d,t in zip(p,on): sc+=2 if (snd(t)-d)%7 in(2,3,4,5) else -1 if (snd(t)-d)%7 in(1,6) else 0
            for i,(a,b) in enumerate(zip(p,p[1:])):
                v=snd(on[i+1])-snd(on[i]); sc+=2 if v*(b-a)<0 else -1 if v*(b-a)>0 else 0; sc-=2*(abs(b-a)>5)
            sc+=1.5*len(set(p))+1.1*min(6,max(p)-min(p)); best.append((sc+r.random()*.9,p)); return
        for d in cand:
            if not p or d!=p[-1] or len(cand)<2: walk(p+[d])
    walk([]); p=max(best)[1]; return p,[round(x,2) for x in on]
# ---------------------------------------------------------------- the form: a hand of cards
OPEN={'DUO':(2,'mid','notes','WANDER STILL'),'SEA':(2,'low','notes','CLIMB RAIN'),'QUESTION':(1,'mid','both','TUNE')}    # the last module of an opening, described like a card so that contrast can be judged
CARDS={ #  how full (0 bare .. 3), where (low mid high all), what (notes grains both chords), natural followers
 'TUNE':(1,'mid','notes',''),'SEED':(1,'mid','notes','TUNE'),'MIST':(0,'low','both','SEED TUNE'),'WANDER':(1,'all','both','ASK DOUBLE'),'ASK':(1,'mid','both','DUST'),'DOUBLE':(2,'mid','notes','SHOAL STILL'),
 'SHOAL':(3,'all','both','STILL MIST DEEP'),'DUST':(2,'high','grains','DEEP TUNE'),'DEEP':(0,'low','notes','CLIMB RAIN'),'CLIMB':(1,'high','notes','STILL'),'STILL':(0,'low','both','TUNE STRANGER COUNTER'),
 'COUNTER':(2,'mid','notes','TUNE'),'STRANGER':(0,'mid','notes','HAZE CLIMB'),'PAIR':(1,'mid','chords','RAIN'),'HAZE':(3,'mid','grains','STRANGER PAIR'),'RAIN':(3,'high','notes','STILL DEEP PAIR'),'TIDE':(2,'low','notes','TUNE RAIN')}
BARE={'MIST','STILL','DEEP','STRANGER'}; FULL={'SHOAL','RAIN','HAZE','TIDE','DOUBLE'}; DUSTY={'DUST','HAZE','ASK'}; GROWS={'COUNTER','STRANGER','CLIMB','WANDER','PAIR'}; OPENERS={'MIST','HAZE','TIDE','DEEP'}; ENDS={'TUNE','STILL','MIST','DEEP','STRANGER','CLIMB','HAZE','PAIR','COUNTER'}
def pick(w,r):
    k=[(a,b) for a,b in w.items() if b>0]; x=r.random()*sum(b for _,b in k)
    for a,b in k:
        x-=b
        if x<=0: return a
    return k[-1][0]
# ---------------------------------------------------------------- the lines: a KOAN is a trigram, a SONATA a hexagram, a SUITE three hexagrams
# 7 young yang, 8 young yin, 9 old yang (it moves), 6 old yin (it moves). Yin is bare, yang is full. The first line is the bottom one, and the beginning
YANG={c for c in CARDS if CARDS[c][0]>=2}; DECK=[c for c in sorted(CARDS) if c not in('TUNE','SEED')]; EARLY={'MIST','DEEP','STILL','PAIR','HAZE','TIDE','RAIN'}     # EARLY: may come before the tune is told
yang=lambda l:l in(7,9)
moves=lambda l:l in(6,9)
def line_(r): x=r.randrange(16); return 6 if x<1 else 9 if x<4 else 7 if x<9 else 8                                       # the odds of the yarrow stalks
alike=lambda l:len({x%2 for x in l[1:5]})<2                                                                              # four middle lines of one kind: nothing bare or nothing full. Cast again
def hexagram(r):
    while 1:
        l=[line_(r) for _ in range(6)]
        if not alike(l): return l
def after(l,r):
    """the next hexagram: the lines that moved have turned. Which of the new lines are old is thrown again"""
    return [(9 if r.randrange(8)<3 else 7) if (x%2)^moves(x) else (6 if r.randrange(8)<1 else 8) for x in l]
def cast_(form,r):
    if form=='KOAN': return [[line_(r) for _ in range(3)]]
    if form=='SONATA': return [hexagram(r)]
    while 1:
        a=hexagram(r); b=after(a,r); c=after(b,r)
        if not alike(b) and not alike(c): return [a,b,c]
def contrast(p,q):
    """be different from what was just heard"""
    a,b=CARDS.get(p) or OPEN.get(p) or(1,'mid','both',''),CARDS[q]; x=[.1,.4,1.,2.][sum(i!=j for i,j in zip(a[:3],b[:3]))]*(1.5 if abs(a[0]-b[0])>=2 else 1); return x*(2.5 if q in a[3].split() else 1)
OPENINGS={'SEA':['SEA'],'DUET':['COUNTER','DUO'],'FOG HAZE':['HAZE','SEED'],'QUESTION':['QUESTION'],'FOG MIST':['MIST','SEED'],'STATEMENT':['TUNE'],'EROSION':['EROSION']}
USES={'SEA':{'TIDE'},'DUET':{'COUNTER'},'FOG HAZE':{'HAZE'},'FOG MIST':{'MIST'}}                                          # cards an opening has used up
def opening_(l,r,last=None,koan=False,near=(),no=()):
    c=[x for x in (['SEA','DUET','FOG HAZE'] if yang(l) else ['QUESTION','FOG MIST','STATEMENT']+(['EROSION'] if koan else [])) if x!=last and x not in no]
    return r.choice([x for x in c if x=='STATEMENT' or OPENINGS[x][0] not in near] or c)                                 # nor one that starts with a module just heard
def ending_(l,r): return r.choice(['FLOOR','GATHERING','GRAINS'] if yang(l) else ['ARRIVAL','ANSWER','AFTERTHOUGHT'])    # yang: home comes while things still sound. Yin: out of silence
def hand_(mid,o,before,held,r):
    """four cards, of the kinds the four middle lines ask for and in their order, by the old rules of the hand"""
    for shared in (1,2):                                                                                                 # cards in common with the movement before: one, or more if it cannot be helped
        best=[]
        for _ in range(4000):
            h=[]
            for i,l in enumerate(mid): h.append(r.choice([x for x in DECK if (x in YANG)==yang(l) and x not in h and x not in USES.get(o,()) and not(x=='CLIMB' and i<2) and not(x=='STRANGER' and (not held or i==0))]))
            H_=set(h)
            if not(H_&BARE and H_&FULL and H_&DUSTY and H_&GROWS) or len(H_&FULL)>3 or len(H_&BARE)>3 or len(H_&before)>shared: continue
            w=1.
            for p,q in zip(h,h[1:]): w*=contrast(p,q)
            best.append((h,w*(.5 if 'HAZE' in h else 1)))                                                                # HAZE is both full and grainy, so the rules would deal it too often
            if len(best)>=60: break
        if best: return best[pick({i:w for i,(h,w) in enumerate(best)},r)][0]
def kin(A,rh,T,CT):
    """tunes for the middle movement of a SUITE: the counter-motif, the tune backwards, the tune higher or turned over. Never the root"""
    level=lambda ds:[d-7*round((sum(ds)/len(ds)-5.5)/7) for d in ds]
    c,o=CT; inv=[2*A[0]-d for d in A]; gaps=[b-a for a,b in zip(rh,rh[1:])][::-1]; back=[round(sum(gaps[:i]),2) for i in range(len(A))]
    out=[(level(list(c)),[round(x-o[0],2) for x in o]),(level(A[::-1]),back),(level(list(T['B'][0])),list(T['B'][1])),(level([d+1 if home(d) else d for d in inv]),list(rh))]
    good=[]
    for ds,r_ in out:
        if len(ds)>=3 and len(ds)==len(r_) and len({d%7 for d in ds})>=2 and not any(home(d) for d in ds) and ds!=list(A) and all(ds!=g[0] for g in good): good.append((ds,r_))
    while len(good)<3: good.append((level([d+k if not home(d+k) else d+k+1 for d,k in zip(A,[2,0,1,2,0,1,2,0])]),list(rh)))                      # a tune too plain to yield three
    return good
REVEALS=['ARRIVAL','ANSWER','FLOOR','AFTERTHOUGHT','GATHERING','GRAINS']
def compose(A,rh,seed,mode=0,root=4,sound=3,out='piece',step=1.45,rst=12.5,only=None,form='SONATA',cast=None,opening=None,reveal=None,aim=8.0):
    global MD,BASE,SOUND,T,STEP,REST,FORM,PALM,CAST
    MD,BASE,SOUND,STEP=mode,48+root,sound,step; HOME_AT[0]=1e9; R.seed(seed); F=random.Random(seed*7919+13); LOG.clear();EV.clear();G.clear()
    pal,held=palette(A); PALM=sum(1<<((BASE+MODES[MD][c-1 if c else 6])%12) for c in pal); full,T=grow2(A,rh,pal); CT=counter(A,rh,pal,F);
    A0,rh0,full0,T0=A,rh,full,dict(T)
    S=dict(t=1.5,lag=1.6,pl=F.randrange(6),used=[],open=False,e=0.); L=[(.08,.45),(.6,.68),(.28,.36),(.82,.5),(.15,.58),(.45,.3)]
    def pal_(): return pal|set(held) if S['open'] else pal
    def lows(k): c=[d for d in range(-9,1) if cls(d) in pal_() and not home(d)]; return R.sample(c,min(k,len(c)))
    def sp(*lead): c=[d for d in range(4,13) if cls(d) in pal_() and not home(d)]; return deg(R.sample(c,min(3,len(c)))+list(lead))
    def place(): S['pl']+=1; return L[S['pl']%6]
    def other(names): u=S['used']; names=list(names); R.shuffle(names); n=min(names,key=lambda q:max([i for i,x in enumerate(u) if x==q],default=-1)); u.append(n); return n
    N=lambda n,z,p,**k:notes(*T[n],S['t'],z,p,**k)
    def go_on(e,m=1): S['e']=e; S['t']=e+rest(m)
    def TUNE_(v):
        if v==0:
            for n,z,p in(('A',.12,.46),('A2',.28,.54),('A',.5,.62),('C',.2,.46)): go_on(N(n,z,p,g=-2.5),.6)
        elif v==1: go_on(N('A',.85,.65,g=1.5),.8); go_on(N('A',.12,.46,g=-2.5),.7)                              # from next door, then here
        else: go_on(N('A2',.3,.56,g=-2),.6); go_on(N('C',.15,.46,g=-2.5),.7)
        comet(S['t']-3,deg(A),1,.5,11); S['t']+=5
    def SEED_(v):
        n=len(A);ks=sorted({2,(n+2)//2,n-1,n})
        for i,k in enumerate(ks): e=notes(A[:k],rh[:k],S['t'],.62-.5*i/(len(ks)-1),.5+.12*(-1)**i,g=-1); comet(e+1.5,deg(A[:k]),.8,.5,7); go_on(e,.65)
    def MIST_(v):
        for d in lows(4): drop(S['t'],d,R.uniform(.2,.55),R.uniform(.3,.7)); comet(S['t']+2,sp(),1.1,.5,9); S['t']+=R.uniform(7,10.5)
        S['t']+=3
    def WANDER_(v):
        for k in range(3):
            n=other(['D','E','F','B','H']); ds,r_,q=vary(*T[n]) if len(T[n][0])>3 else (*T[n],'whole'); ds,r_=narrow(ds,r_,pal_()); z,p=place(); z=min(z,.55) if n=='D' else z; LOG.append(f'      {n} {q}'); e=notes(ds,r_,S['t'],z,p)
            if k==1: go_on(line(ds,r_,e+3.5,.85,1-p,.35,STEP*.9,tail=11),.9)
            else: comet(e+1.5,deg(ds),.9,p,9); go_on(e)
    def ASK_(v):
        for k in range(3):
            n=other(['A','E','B','H']); ds,r_=T[n]; c=max(1,len(ds)//2+R.choice([0,0,-1])); LOG.append(f'      {n} broken at {c}'); notes(ds[:c],r_[:c],S['t'],.15,.42); go_on(line(ds[c:],[x-r_[c] for x in r_[c:]],S['t']+r_[c]*STEP,1.15,.55,.2,STEP,first=gather,tail=11),.7)
    def DOUBLE_(v):
        for k in range(2):
            n=other(['E','B','A','H']); ds,r_=T[n]; l=S['lag']; S['lag']=min(8.5,l+2.4); LOG.append(f'      {n}, double {l:.1f} s behind'); e=N(n,.22,.36); notes(ds,r_,S['t']+l,.75,.7,STEP*1.06); e=max(e,notes(ds,r_,S['t']+2*l,.93,.5,STEP*1.12)); comet(e+1,deg(ds),.9,.6,8); go_on(e,.8)
    def SHOAL_(v):
        t=S['t'];e=0
        for i,(n,z,p) in enumerate((('A',.35,.28),('E',.5,.72),('D',.4,.5),('A2',.6,.35),('B',.5,.66),('H',.65,.45))): e=max(e,notes(*T[n],t+i*4.2+U(-.6,.6),z,p,STEP*U(.85,1.1),g=-2.5))
        line(*T['E'],t+14,.6,.5,.5,STEP,tail=14); go_on(e,1.1)
    def DUST_(v):
        for n,ks,tl in zip(R.sample(['A','E','B','H'],2),([gather,flutter,smear],GEST),(10,17)): go_on(line(*T[n],S['t']+1.5,1.15,.5,.12,STEP*1.1,tail=tl,kinds=ks),.9)
    def DEEP_(v):
        for d in lows(1): drop(S['t'],d,.2,.5,-3)
        S['t']+=7; e=notes([d-7 for d in A],rh,S['t'],.15,.5,STEP*1.9,g=-8) if v==0 else notes(*T['D'],S['t'],.3,.4,STEP*1.6,g=-6); go_on(e+4,1.1)
    def CLIMB_(v):
        e=notes(*T['N'],S['t'],.25,.46,STEP*1.1); line(T['N'][0][-3:],[0,1.4,2.9],e+3,.9,.6,.3,STEP,tail=12); go_on(e+6,.8)
        e=notes([d+(7 if i>=len(T['N'][0])//2 else 0) for i,d in enumerate(T['N'][0])],T['N'][1],S['t'],.3,.54,STEP*1.1,g=-1.5); comet(e+2,deg(T['N'][0][-3:]),1.1,.5,16); go_on(e+3,1.1)
    def STILL_(v): drop(S['t']+3,lows(1)[0],.25,.5); comet(S['t']+8,sp(),1,.5,19); S['t']+=R.uniform(30,38)
    # ---- new
    def COUNTER_(v):                                                                                           # a second voice: alone, then with the tune
        c,o=CT
        if v==0: LOG.append(f'      counter-motif {c}'); go_on(notes(c,[x-o[0] for x in o],S['t'],.2,.62,g=-1),.6); go_on(notes(c,[x-o[0] for x in o],S['t'],.5,.66),.6)
        for z in((.15,.2),) if v==0 else((.15,.2),(.5,.4)): e=max(notes(A,rh,S['t'],z[0],.38,g=-2.5),notes(c,o,S['t'],z[1],.66,g=-1.5)); go_on(e,.8)
        comet(S['t']-5,deg(A+c),.9,.5,10)
    def STRANGER_(v):                                                                                          # the notes the tune never used
        h=[c+7 if c<2 else c for c in held][:3]; LOG.append(f'      never heard until now: {h}'); R.shuffle(h)
        if v==0:
            for i,d in enumerate(h): notes([d],[0],S['t'],.05,.5,g=0,ring=1.3); comet(S['t']+3,deg([d,d]),1.1,.5,9); S['t']+=10.5; e=notes(A[:2],rh[:2],S['t'],.8,.68,g=1); go_on(e,.55)
            notes(h,[2.4*i for i in range(len(h))],S['t'],.1,.5); go_on(S['t']+2.4*len(h)*STEP,.8); S['open']=True
            for k in 'BDEHN': T[k]=narrow(*full[k],pal|set(held))
        else: e=notes(A[:-1]+[min(h,key=lambda d:abs(d-A[-1]))],rh,S['t'],.12,.46,g=-1.5); comet(e+2,deg(h),1,.5,12); go_on(e)      # the tune takes one in
    def PAIR_(v):                                                                                              # two notes at once, slowly
        def under(d,wide): k=[d-x for x in((5,4,3,2) if wide else(2,3,4,5)) if cls(d-x) in pal_() and not home(d-x)]; return k[0] if k else d-7
        for rep_,(z,p,w) in enumerate(((.15,.5,v==1),(.6,.5,v==0))):
            ds=A if rep_==0 else A[::-1]; t=S['t']
            for i,d in enumerate(ds): g_=-3-(i==0)*1; notes([d],[0],t,z,p-.14,g=g_); notes([under(d,w)],[0],t+U(.04,.14),z,p+.14,g=g_-1); t+=STEP*U(2.1,2.9)
            go_on(t,.6)
    def HAZE_(v):                                                                                              # grains drawn out until they touch: the only thing that lasts
        c=[d for d in range(3,9) if cls(d) in pal_() and not home(d)]; ch=R.sample(c,min(3,len(c))); t=S['t'];D=34.;x=0
        while x<D:
            u=x/D;k=ch[min(len(ch)-1,int(u*len(ch)+R.uniform(-.35,.35)))] if u>.2 else ch[0]; sp_=R.choice([.5,.5,1]); gr(t+x,P(k),U(.1,.4),1.45/sp_*U(.75,1),sp_*cents(7),.5*math.sin(math.pi*min(1,max(0,u*.96+.04)))**.7,U(.1,.9),U(.1,.9),U(.35,.65),0); x+=U(.22,.42)
        notes(A[:3] if v==0 else T['A2'][0],(rh[:3] if v==0 else rh),t+15,.35,.5); S['t']=t+D+3; go_on(S['t'],.35)
    def RAIN_(v):                                                                                              # the tune, fast and light, until it is weather
        t=S['t'];D=R.uniform(20,26);x=0;i=0;top=24 if BASE<55 else 19
        while x<D:
            u=x/D;rate=.7+3.4*math.sin(math.pi*u**.8)**2; d=A[i%len(A)]+7*R.choice([0,1,1,1]); d=d if P(d)-BASE<=top else d-7; z=U(.25,.75); q=R.random()<.12
            EV.append((t+x,P(d),10**((-13*z*.6-.5+(3 if q else 0)-max(0,P(d)-59)*.2)/20),z,.06,.10 if not q else .3,U(.12,.88),MD)); x+=R.expovariate(1)*.35/rate+.65/rate; i+=1 if R.random()<.85 else 2
        comet(t+D-2,deg([d+7 if d<6 else d for d in A]),1.1,.5,15); go_on(t+D+6,.9)
    def TIDE_(v):                                                                                              # two low notes rock, the tune floats over them
        c=sorted(d for d in range(-5,4) if cls(d) in pal_() and not home(d)); a=c[0]; b=min(c[1:],key=lambda d:abs(d-a-3)+R.random()*.8); t=S['t'];n=14;LOG.append(f'      between {a} and {b}')
        for i in range(n): u=i/(n-1); notes([a if i%2==0 else b],[0],t,.75-.55*math.sin(math.pi*u),.42+.16*(i%2),g=-4.5,ring=.45); t+=2.75*U(.93,1.07)
        if v: notes(*T['E'],S['t']+13,.35,.5,g=-2)
        else: notes(A,rh,S['t']+13,.55,.6,STEP*1.2)
        go_on(t,.8)
    # ---- only in openings (EROSION only in a KOAN)
    def EROSION_(v):
        n=len(A); gone=[]; order=R.sample(range(n),n); times=6; step=n/(times-1)
        for k in range(times):
            gone=order[:min(n-1,round(k*step))]; LOG.append('      %d of %d notes left'%(n-len(gone),n)); z=.14+.06*k; pn=.5+(.14 if k%2 else -.12)
            e=S['t']
            for i,d in enumerate(A):
                t=S['t']+rh[i]*STEP
                if i in gone: R.choice(GEST)(t,P(d),1.1,1-pn,.2+.05*k)
                else: e=max(e,notes([d],[0],t,z+.03*i,pn,g=-2))
            e=S['t']+rh[-1]*STEP; comet(e+1.5,deg([A[i] for i in gone] or A),.8+.05*k,1-pn,6+k); go_on(e,.62)
    def DUO_(v):
        c,o=CT
        for n,(z1,p1,z2,p2) in enumerate(((.45,.3,.12,.62),(.12,.4,.55,.7))):
            x=T['E'] if n==0 else (A,rh); e=notes(*x,S['t'],z1,p1,g=-2); e=max(e,notes(c,[a-o[0]+.9 for a in o],S['t'],z2,p2,g=-1.5)); comet(e+1,deg(c),.9,1-p1,8); go_on(e,.75)
    def SEA_(v):
        c=sorted(d for d in range(-5,4) if cls(d) in pal_() and not home(d)); a=c[0]; b=min(c[1:],key=lambda d:abs(d-a-3)+R.random()*.8); t0_=t=S['t']; D=104.; i=0; LOG.append(f'      rocking between {a} and {b}')
        while t<t0_+D: u=(t-t0_)/D; notes([a if i%2==0 else b],[0],t,.75-.5*math.sin(math.pi*u)**.6,.4+.2*(i%2),g=-4.5,ring=.45); t+=2.9*U(.93,1.07); i+=1
        notes(A,rh,t0_+13,.5,.62,STEP*1.15,g=-.5); e=line(*T['E'],t0_+40,1.1,.35,.3,STEP*1.1,tail=10); notes(*T['B'],t0_+63,.62,.4,STEP*1.1); notes(*T['A2'],t0_+84,.2,.58,STEP*1.05,g=-2); go_on(t,.3)
    def QUESTION_(v):
        n=len(A)
        for k,(c,way) in enumerate(((max(2,n-2),0),(1,0),(n-1,1),(max(2,n//2),0))):
            c=min(c,n-1); ds,r_=(A,rh) if k!=2 else T['E']; c=min(c,len(ds)-1); z=(.12,.5,.25,.15)[k]; pn=(.42,.62,.36,.55)[k]; LOG.append(f'      stops at note {c}')
            notes(ds[:c],r_[:c],S['t'],z,pn,g=-1.5); e=S['t']+r_[c]*STEP
            if k==1: S['t']=e+9                                                                               # once, nobody answers
            else: go_on(line(ds[c:],[x-r_[c] for x in r_[c:]],e+.4*k,1.15,1-pn,.25,STEP*1.05,first=gather,tail=9),.62)
        c=max(1,n//2); LOG.append('      the grains ask, the notes answer'); line(A[:c],rh[:c],S['t'],1.15,.6,.25,STEP*1.05,first=gather,tail=5)             # and at last the other way round
        go_on(notes(A[c:],[x-rh[c] for x in rh[c:]],S['t']+rh[c]*STEP*1.05+.6,.14,.44,g=-2),.7)
    W={k[:-1]:f for k,f in locals().items() if k.endswith('_') and (k[:-1] in CARDS or k[:-1] in('EROSION','DUO','SEA','QUESTION'))}
    path=[];FORM=[]; END=62; c0=0; LOG.append('tune uses %s, holds back %s.'%(sorted(pal),held))
    CLOUDS={'RAIN':12,'TIDE':13,'HAZE':17}                                        # these come and go by themselves: let them lie under their neighbours
    def seam(prev,i0,nxt,clear):
        """where the next module starts, given that the last one has not quite finished"""
        last=max([S['e']]+[x[0] for x in EV[i0:]])
        if clear and S.get('sil'): return last+(U(8,10) if yang(S.pop('sil')) else U(19,22))                       # between movements: the sixth line
        if clear: return last+REST*U(.6,.8)
        t=last+U(2.2,4.6) if prev not in CLOUDS else last-CLOUDS[prev]*U(.8,1.1)
        return t-(U(8,11) if nxt in CLOUDS else 4 if nxt in('STILL','DEEP') else 0)
    def blend(i0,g0,a,nxt):
        """the newcomer walks in from further away; a few grains of it arrive first"""
        for i in range(i0,len(EV)):
            t,p,v,z,at,rg,pn,md=EV[i]
            if a-1<=t<a+13 and nxt not in CLOUDS: q=.34*(1-max(0,t-a)/13); z2=min(.93,z+q); EV[i]=(t,p,v*10**(-9*(z2-z)/20),z2,at+.25*q,rg,pn,md)
        if nxt not in CLOUDS and nxt not in('STRANGER','STILL','MIST','DEEP') and R.random()<.6:
            for t,p,*_ in sorted(EV[i0:])[:R.choice([2,3])]: core(max(.5,t-U(6.5,8)),p if p>=47 else p+12,.34,U(.2,.8),.7)
    def spill(tail,a):
        """the thread: the last notes of the old module return, further and further off, inside the new one"""
        for (d0,d1),z,g in zip(((5,8),(11,15),(19,24)),(.6,.75,.88),(0,-1,-1)):
            x=R.choice(tail); t=a+U(d0,d1); EV.append((t,x[1],10**((-13*z*.75-4+g)/20),z,.3,.8,U(.25,.75),x[7]))
    def veil(old,new,a):
        """a held pedal across the seam: the old module's last note, stretched, turning into the new one's first"""
        x=-9.
        while x<11:
            u=(x+9)/20; p=old if R.random()>u else new
            while p<50: p+=12
            sp_=R.choice([.5,.5,1]); gr(max(.3,a+x),p,U(.1,.4),1.4/sp_*U(.8,1),sp_*cents(6),.36*math.sin(math.pi*min(1,u*.94+.05)),U(.15,.85),U(.15,.85),U(.4,.7),0); x+=U(.35,.6)
    def play(m,clear=False):
        prev=path[-1] if path else None; tail=sorted([x for x in EV[S.get('i0',0):] if x[4]>.07])[-3:] if path else []
        if path: S['t']=max(FORM[-1][1]+14,seam(path[-1],S['i0'],m,clear))
        a=S['t'];i0=len(EV);g0=len(G);S['e']=a;LOG.append('%d:%02d %s%s'%(a//60,a%60,m,'' if not clear else '   (after a silence)'))
        if m=='HOME': return a,i0,g0
        W[m](path[c0:].count(m)+(m=='TUNE' and S.get('known',0))); S['i0']=i0
        if path and not clear:
            blend(i0,g0,a,m)
            if tail and len(EV)>i0 and m not in('HAZE','STRANGER') and prev!='HAZE': veil(tail[-1][1],min(EV[i0:])[1],a)
            if tail and m not in('STRANGER',): spill(tail,a)
        path.append(m); FORM.append((m,a,S['t']))
    if only:
        for m in only: play(m)
        go(out,S['t']+10); BASE=48+root; return S['t']+10,0,0
    def open_with(o,clear=False):
        LOG.append('   line 1: '+o); S['known']=int(o not in('STATEMENT','EROSION'))                                     # after a longer opening, TUNE skips its four tellings
        for i,m in enumerate(OPENINGS[o]): play(m,clear and i==0)
    def movement(lines,o,hand,goal,clear):
        """an opening, then the four cards in the order of their lines, with the tune and second visits in between"""
        t_0=S['t']; back={}; LOG.append('   lines %s, hand %s'%(lines,', '.join(hand)))
        for c,l in zip(hand,lines[1:5]):                                                                                 # what each card comes back as: itself, or its opposite if the line moves
            if moves(l): back[c]=F.choice([x for x in DECK if (x in YANG)!=(c in YANG) and x not in hand and x not in back.values() and x not in USES.get(o,()) and x!='CLIMB' and not(x=='STRANGER' and not held)]); LOG.append('      %s moves: it comes back as %s'%(c,back[c]))
            else: back[c]=None if c=='CLIMB' else c
        open_with(o,clear); done=[]; returned=set(); last_clear=len(path)
        while 1:
            here=path[c0:]; told=any(m in here for m in('TUNE','DUO','SEA')); left=goal-S['t']; frac=(S['t']-t_0)/max(1,goal-t_0); nx=hand[len(done)] if len(done)<4 else None
            if nx is None and 'TUNE' in here and here[-1]!='TUNE' and ((left<15 and here[-1] in ENDS) or left<-40): break
            if left<-120: break
            if not told and (o.startswith('FOG') or len(here)>=2 or (nx and nx not in EARLY)): m='TUNE'
            else:
                w={}; near=here[-2:]; since=min(here[::-1].index(x) for x in('TUNE','DUO','SEA') if x in here) if told else 0
                if 'TUNE' not in near and here.count('TUNE')<3: w['TUNE']=contrast(here[-1],'TUNE')*((.1 if since<2 else 1 if since<4 else 4) if told else 1)      # the tune is missed, then found
                if nx and not(nx=='CLIMB' and frac<.4): w[nx]=3*contrast(here[-1],nx)*(1+4*max(0,frac-(len(done)+.5)/6))                                            # the next line's card, more and more if it is late
                for i,c in enumerate(done):                                                                              # a second visit, once a later card has been heard, and seldom while others wait
                    b=back[c]
                    if b and c not in returned and b not in near and c not in near and i<=len(done)-2 and not(b=='STRANGER' and frac<.3): w[b]=w.get(b,0)+contrast(here[-1],b)*(.12 if nx else 1)
                if w: m=pick(w,F)
                else: q=[x for x in [*(back[c] for c in done),'TUNE'] if x and x not in near and x!='STRANGER'] or ['TUNE' if here[-1]!='TUNE' else next(b for b in back.values() if b and b!=here[-1])]; m=nx or min(q,key=lambda x:(here.count(x),F.random()))      # all played out: the least worn one
            c=len(path)-last_clear>=4 and F.random()<.2 and m not in CLOUDS                                              # now and then, a real silence
            if c: last_clear=len(path)
            play(m,c)
            if m==nx: done.append(m)
            else: returned|={c for c in done if back[c]==m}
    CAST=cast or cast_(form,random.Random(seed*10+len(form)))
    if form=='KOAN':                                                                                                     # one idea: an opening, then one card (yang) or nothing (yin), home
        REST=rst; l=CAST[0]; o=opening or opening_(l[0],F,koan=True); open_with(o); m=None
        if yang(l[1]) or o=='STATEMENT': m=pick({c:contrast(path[-1],c) for c in DECK if (c in YANG)==yang(l[1]) and c not in('STRANGER','CLIMB','SHOAL') and c not in path},F); play(m)       # a tune told plainly needs something to happen to it
        LOG.append('   line 2: %s'%(m or 'nothing'))
    else:
        n_=len(CAST); book=[(A,rh)] if n_==1 else [(A,rh)]+F.sample(kin(A,rh,T,CT),n_-2)+[(A,rh)]; o=None; hand=[]; span=(aim*60*n_-END)/n_
        for ci,l in enumerate(CAST):
            if ci: A,rh=list(book[ci][0]),list(book[ci][1]); pal,held=palette(A); full,T=(full0,dict(T0)) if ci==n_-1 else grow2(A,rh,pal); CT=counter(A,rh,pal,F); S['open']=False; S['used']=[]; c0=len(path); S['sil']=CAST[ci-1][5]
            REST=rst*1.3*F.choice([.75,1,1,1.25]); old_o=o; old_h=set(hand); hand=None; no=[]
            while not hand:                                                                                              # now and then an opening uses up a card that the lines cannot do without (DUET): take another one
                o=opening if opening and not ci and not no else opening_(l[0],F,old_o,near=path[-2:],no=no); hand=hand_(l[1:5],o,old_h,held,F); no.append(o)
            LOG.append('--- movement %d: tune %s %s'%(ci+1,A,rh)); movement(l,o,hand,span*(ci+1),bool(ci))
    reveal=reveal or ending_(CAST[-1][-1],F); HAND=set(path[c0:])-{'TUNE'}
    a,i0,g0=play('HOME')
    h={'FOG HAZE':'WHOLE','FOG MIST':'WHOLE','DUET':'TOGETHER'}.get(o,'BARE') if form=='KOAN' else pick(dict(WHOLE=2,BARE=2,FAR=2 if path[-2:].count('TUNE')==0 else 0,SPARKS=2 if HAND&{'DUST','ASK','HAZE'} else 0,TOGETHER=6 if 'COUNTER' in path[c0:] else 0,CHORDS=4 if 'PAIR' in path[c0:] else 0),F); LOG.append('      '+h)
    if h=='WHOLE' and reveal in('ANSWER','FLOOR'): h='BARE'                                                    # these tell the tune themselves
    if h=='WHOLE': go_on(N('A',.1,.48,g=-2.5),.65); go_on(N('A2',.2,.53,g=-2.5),.65)
    if h=='SPARKS': go_on(line(*T['A'],S['t'],1.1,.5,.2,STEP*1.1,tail=10),.8)
    if h=='FAR': go_on(N('A',.8,.6,g=1.5),.7); go_on(N('A2',.45,.4),.7)
    if h=='TOGETHER': e=max(notes(A,rh,S['t'],.12,.38,g=-2.5),notes(*CT,S['t'],.16,.66,g=-1.5)); go_on(e,.8)
    if h=='CHORDS': PAIR_(0)
    blend(i0,g0,a,'HOME')
    if i0 and len(EV)>i0: veil(sorted(EV[:i0])[-1][1],min(EV[i0:])[1],a)
    LOG.append('      reveal: '+reveal)
    def hn(t,d,g,z,at=2.2,rg=1.1,pn=.5): EV.append((t,P(d),10**((-13*z+g)/20),z,at,rg,pn,MD))                  # the home note
    last=A[-1]; near=min((1,8),key=lambda d:(abs(d-last),d)); C=full['C']
    if reveal=='ARRIVAL':                                                                                     # the closing phrase stops one step short, a breath, home
        e=notes(*C,S['t'],.15,.5,g=-2.5); t=e+4.2; hn(t,-6,-5,.30); hn(t+.5,1,-5,.35); comet(t+3.5,[P(8),P(5),P(9),P(12)],1.1,.5,26,11); end=t+38
    if reveal=='ANSWER':                                                                                      # the tune itself, once more, and this time it takes its last step
        e=notes(A,rh,S['t'],.14,.46,STEP*1.1,g=-2); t=e+STEP*1.9; hn(t,near,-3.5,.12,.5,1.2,.46); comet(t+4,deg(A),1,.55,24,9); hn(t+7,near-7,-8,.45); end=t+36
    if reveal=='FLOOR':                                                                                       # home is already there, underneath, before anyone announces it
        e=notes(A,rh,S['t'],.2,.5,STEP*1.35,g=-2); t=S['t']+rh[len(A)//2]*STEP*1.35+.4; hn(t,-6,-4.5,.30,4.2,1.5); hn(t+1.2,1,-7,.40,4.2,1.4); comet(e+3,deg(A),1,.5,22,9); end=max(e+34,t+40)
    if reveal=='AFTERTHOUGHT':                                                                                # it sounds finished. It was not
        e=notes(*C,S['t'],.2,.5,g=-2.5); comet(e+1,deg(C[0]),.8,.5,9); t=e+17+U(0,2); hn(t,8,-1,.50,.5,1.1,.56); hn(t+5.5,1,-6,.62,.5,1.2,.44); end=t+34
    if reveal=='GATHERING':                                                                                   # the notes of the tune come back one by one and stay. Home completes them
        order=sorted({cls(d):d for d in A}.values(),reverse=True); x=S['t']
        for i,d in enumerate(order): notes([d],[0],x,.22+.04*i,.5+.16*(-1)**i,g=-3,ring=1.5); x+=U(3.1,4.2)
        t=x+1.2; hn(t,1,-5,.22,.6,1.3); hn(t+.6,-6,-6,.30); comet(t+4,deg(order)+[P(8)],1.05,.5,24,9); end=t+38
    if reveal=='GRAINS':                                                                                      # the grains know first
        e=notes(*C,S['t'],.15,.5,g=-2.5); t=e+10.5; HOME_G=t-7.5
        x=t-7.5
        while x<t+1: u=(x-t+7.5)/8.5; gr(x,P(8 if R.random()<.7 else 1),U(.1,.5),U(.5,1.1),R.choice([.5,1,1]),.10+.34*u**1.5,U(.15,.85),U(.3,.7),.6-.35*u,0); x+=.75-.45*u
        hn(t,1,-4,.20,1.2,1.3); hn(t+.5,-6,-6,.32); comet(t+4,[P(8),P(5),P(9),P(12)],1,.5,22,11); end=t+36
    HOME_AT[0]=t; LOG.append('%d:%02d the home note'%(t//60,t%60)); FORM.append(('HOME',a,t+30))
    bad=[e for e in EV if (e[1]-BASE)%12==0 and e[0]<t-.01]; off=[e for e in EV if (e[1]-BASE)%12 not in MODES[MD]]
    go(out,end); return end,len(bad),len(off)
FIRST={'A':([5,7,6,4,5],RH)}

if __name__=='__main__':
    form=next((x for x in sys.argv if x in('KOAN','SONATA','SUITE')),'SONATA'); how,seed,mode,sound=sys.argv[1],*map(int,sys.argv[2:5]); X=random.Random(seed)
    lines=next(([[int(c) for c in h] for h in x.split('-')] for x in sys.argv[5:] if set(x)<=set('6789-') and len(x.split('-')[0])==(3 if form=='KOAN' else 6)),None)
    if how=='dice': A,rh=tune(X); root=X.randrange(12)
    elif how=='first': A,rh=FIRST['A']; root=4
    else: A,rh,root,info=listen([(float(a),int(b)) for a,b in (x.split(':') for x in sys.argv[5].split())],mode); print(info)
    print('tune',A,rh,'home note',root,MN[mode]); end,r,o=compose(A,rh,seed,mode,root,sound,form=form,cast=lines,opening=next((x.replace('-',' ') for x in sys.argv if x.replace('-',' ') in OPENINGS),None),reveal=next((x for x in sys.argv if x in REVEALS),None)); print('\n'.join(LOG)); print('length %d:%02d'%(end//60,end%60),'early roots',r,'notes outside the mode',o)
