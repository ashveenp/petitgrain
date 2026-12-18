"""Compose 1,150 pieces without sound and look for errors. About three minutes. Run it after any change to the form. python3 check.py"""
import random,io,contextlib,traceback,collections,hashlib,piece
from piece import *
H=hashlib.md5(); pct=lambda C,K:{c:round(100*x/K) for c,x in C.most_common()}
def go(o,e): H.update(repr((sorted(EV),sorted(G))).encode());EV.clear();G.clear()
piece.go=go
PAIR={a:b for p in PAIRS for a,b in (p,p[::-1])}; kind=lambda l:l in(7,9); old=lambda l:l in(6,9)
def rules(form):
    """every rule of STYLE.md 7 that a path can break, checked from the path itself and not from how it was made"""
    out=[]; ms=[m for m,_,_ in piece.FORM]; cast=piece.CAST; ops=[l.split(': ')[1] for l in LOG if 'line 1: ' in l]; end=LOG[[i for i,l in enumerate(LOG) if 'ending: ' in l][0]].split(': ')[1]
    p=0; seen=[]
    if 'TUNE' in ms[1:] and form!='SUITE': out.append('tune alone')
    for ci,(l,o) in enumerate(zip(cast,ops)):
        n=len(OPENINGS[o]); 
        if ms[p:p+n]!=OPENINGS[o]: out.append('opening')
        if o not in [q[kind(l[0])] for q in OPENS]: out.append('opening of the wrong kind')
        if ci and (o!=dict([q for q in OPENS]+[q[::-1] for q in OPENS])[ops[ci-1]] if old(cast[ci-1][0]) else o==ops[ci-1]): out.append('opening after the last one')
        p+=n; e=next((i for i in range(p,len(ms)) if ms[i]=='HOME' or(ci+1<len(ops) and ms[i:i+len(OPENINGS[ops[ci+1]])]==OPENINGS[ops[ci+1]] and i-p>=6)),len(ms)); part=ms[p:e]; p=e; mid=l[1:-1]; used=set(OPENINGS[o])&set(DECK)
        first,second=part[:len(mid)],part[len(mid):]; turned=[PAIR[c] for c,x in zip(first,mid) if old(x)]
        if len(first)!=len(mid) or any((c in [q[1] for q in PAIRS])!=kind(x) for c,x in zip(first,mid)): out.append('card of the wrong kind')
        if len({min(c,PAIR[c]) for c in first})<len(first): out.append('two cards of a pair')
        if any(u in first or PAIR[u] in first for u in used): out.append('opening\'s pair dealt again')
        back=[PAIR[c] if old(x) else c for c,x in zip(first,mid)]; i=-1
        for c in second:
            if c not in back or back.index(c)<=i: out.append('second climb out of order'); break
            i=back.index(c)
        if any(c not in second for c in turned): out.append('a moving line did not turn')
        if form=='KOAN' and len(second)!=len(turned): out.append('KOAN')
        if form!='KOAN' and len(second)<2: out.append('fewer than two come back')
        if any(a==b for a,b in zip(part,part[1:])) or any(a==b and not(form!='KOAN' and b in turned) for a,b in zip(part,part[2:])): out.append('too close')
        seen.append(set(part)|used)
    if end not in [q[kind(cast[-1][-1])] for q in CLOSES]: out.append('ending of the wrong kind')
    return out,ops,end,seen,len(second)
for form,K in (('KOAN',600),('SONATA',400),('SUITE',150)):
    L=[];err=[];bad=0;paths=set();C=collections.Counter();O=collections.Counter();E=collections.Counter();broken=collections.Counter();S=collections.Counter();N=collections.Counter()
    for k in range(K):
        X=random.Random(k);A,rh=tune(X)
        if k%4==3: A,rh,_,_=listen([(i*X.uniform(.3,2)+i*.1,X.randrange(53,80)) for i in range(X.randint(3,8))],k%4)
        a=(A,rh,k,k%4,X.randrange(12),1+k%7)
        try:
            with contextlib.redirect_stdout(io.StringIO()): e,r,o=compose(*a,form=form)
            out,ops,end,seen,n=rules(form)
        except Exception: err.append((k,A,traceback.format_exc()[-600:]));continue
        bad+=r+o;L.append(e/60);ms=[m for m,_,_ in piece.FORM];paths.add(tuple(ms)+(end,));C.update(set(ms)&set(DECK));O.update(set(ops));E[end]+=1;broken.update(out);N[n]+=1
        for a_,b_ in zip(seen,seen[1:]): S[len(a_&b_)]+=1
        if k%10==0:                                                                                                      # the knob PACE must not change the path
            f=PACE[k//10%8]
            with contextlib.redirect_stdout(io.StringIO()): h=H.copy(); compose(*a,form=form,step=1.45*f,rst=12.5*f); H=h
            if [m for m,_,_ in piece.FORM]!=ms: broken['PACE changed the path']+=1
    L.sort();q=lambda x:L[int(x*(len(L)-1))];print(form,'| errors',len(err),*err[:1],'| early home or foreign notes',bad,'| rules broken',dict(broken) or 'none','| minutes %.1f, %.1f, usually %.1f, %.1f, %.1f'%(L[0],q(.1),q(.5),q(.9),L[-1]),'| different paths',len(paths))
    print('   openings',pct(O,K),'\n   cards',pct(C,K),'\n   endings',pct(E,K),'\n   cards in the second climb',pct(N,K),*(['\n   cards shared by neighbouring movements',pct(S,2*K)] if form=='SUITE' else []))
print('fingerprint',H.hexdigest())
