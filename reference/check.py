"""Compose 1,150 pieces without sound and look for errors. About two minutes. Run it after any change to the form. python3 check.py"""
import random,io,contextlib,traceback,collections,hashlib,piece
from piece import *
H=hashlib.md5()
def go(o,e): H.update(repr((sorted(EV),sorted(G))).encode());EV.clear();G.clear()
piece.go=go
for form,K in (('KOAN',600),('SONATA',400),('SUITE',150)):
    L=[];err=[];bad=0;paths=set();C=collections.Counter();two=0;third=0;miss=0;late=[];y=0;n=0;first=[];moved=0;lines=set();hom=[];same=0
    for k in range(K):
        X=random.Random(k);A,rh=tune(X)
        if k%4==3: A,rh,_,_=listen([(i*X.uniform(.3,2)+i*.1,X.randrange(53,80)) for i in range(X.randint(3,8))],k%4)
        try:
            with contextlib.redirect_stdout(io.StringIO()): e,r,o=compose(A,rh,k,k%4,X.randrange(12),1+k%8,form=form)
        except Exception: err.append((k,A,traceback.format_exc()[-600:]));continue
        bad+=r+o;L.append(e/60);ms=[m for m,_,_ in piece.FORM];paths.add(tuple(ms)+tuple(l for l in piece.LOG if 'reveal' in l));C.update(set(ms));lines.add(str(piece.CAST))
        two+=any(a==b or (i+2<len(ms) and a==ms[i+2]) for i,(a,b) in enumerate(zip(ms,ms[1:])));told=[t for m,t,_ in piece.FORM if m in('TUNE','DUO','SEA')];first+=told[:1]
        for l in piece.LOG:
            if 'moves: ' in l: moved+=1
        if form=='SONATA':
            c=collections.Counter(m for m in ms if m not in('TUNE','HOME'));third+=any(v>2 for v in c.values())
            hand=[l.split('hand ')[1].split(', ') for l in piece.LOG if 'hand ' in l][0];miss+=any(h not in ms for h in hand);f=[ms.index(h) for h in hand];same+=f!=sorted(f)
    L.sort();print(form,'errors',len(err),*err[:1],'| early or foreign notes',bad,'| minutes %.1f, usually %.1f, %.1f'%(L[0],L[len(L)//2],L[-1]),'| different paths',len(paths),'| casts',len(lines),'| module within two steps',two,'| third visit',third,'| card missing',miss,'| cards out of order',same,'| cards moved per piece %.1f'%(moved/K),'| tune told by %.0f s'%(max(first) if first else 0),'(%d without)'%(len(L)-len(first)));print('   in % of pieces:',{c:round(100*x/K) for c,x in C.most_common()})
print('fingerprint',H.hexdigest())
