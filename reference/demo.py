"""Render one demo at the level Ashveen listens at (-32 LUFS, like his Neroli file), and check it. Needs ffmpeg, numpy and scipy, and synth built
python3 demo.py OUT.mp3 SOUND MODE SEED FORM "4 6 5 4 2" "0 1.2 3.1 3.7 5.2" HOME [LINES] [OPENING] [ENDING]
HOME: 0 = C ... 11 = B. LINES, OPENING and ENDING as in piece.py; without LINES, the seed casts them"""
import sys,io,contextlib,subprocess,numpy as np,piece as P
from scipy.signal import bilinear,lfilter
out,snd,mode,seed,form=sys.argv[1],*map(int,sys.argv[2:5]),sys.argv[5]; A=[int(x) for x in sys.argv[6].split()]; rh=[float(x) for x in sys.argv[7].split()]; home=int(sys.argv[8]); more=sys.argv[9:]
lines=next(([[int(c) for c in h] for h in x.split('-')] for x in more if set(x)<=set('6789-')),None); go0=P.go
def go(o,e): P.EV[:]=[(*x[:6],min(.9,max(.1,.5+(x[6]-.5)*2)),x[7]) for x in P.EV]; go0(o,e)                 # the firmware's wider places
P.go=go
with contextlib.redirect_stdout(io.StringIO()): end,early,foreign=P.compose(A,rh,seed,mode,home,snd,form=form,cast=lines,opening=next((x.replace('-',' ') for x in more if x.replace('-',' ') in P.OPENINGS),None),reveal=next((x for x in more if x in P.REVEALS),None),out='demo')
raw=['-f','f32le','-ar','44100','-ac','2','-i','demo.f32']
I=float([l for l in subprocess.run(['ffmpeg','-hide_banner','-nostats',*raw,'-af','ebur128=framelog=quiet','-f','null','-'],capture_output=True,text=True).stderr.split('\n') if 'I:' in l][-1].split()[1])
subprocess.run(['ffmpeg','-y','-v','error',*raw,'-af',f'volume={-32-I}dB','-b:a','192k',out],check=True)
y=np.memmap('demo.f32','<f4').reshape(-1,2); m=np.array(y.mean(1),float); SR=44100; f1,f2,f3,f4=20.6,107.7,737.9,12194; pi=np.pi                     # A-weighted
de=np.polymul([1,4*pi*f4,(2*pi*f4)**2],[1,4*pi*f1,(2*pi*f1)**2]); b,a=bilinear([(2*pi*f4)**2*10**.1,0,0,0,0],np.polymul(np.polymul(de,[1,2*pi*f3]),[1,2*pi*f2]),SR)
w=lfilter(b,a,m); E=10*np.log10(np.add.reduceat(w**2,np.arange(0,len(w)-4410,4410))/4410+1e-12); q=np.median(E); t=E.argmax()/10
print('\n'.join(P.LOG)); print('cast',P.CAST); print('length %d:%02d'%divmod(end,60),'| early home notes',early,'| outside the mode',foreign,'| engine level %.1f LUFS'%I,'| NaN',bool(np.isnan(m).any())); print('loudest moment %.1f dB above the median, at %d:%02d (approved demos: 12 to 17)'%(E.max()-q,t//60,t%60))
