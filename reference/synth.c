#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define SR 44100.0
#define NV 32
#define NP 16
/* PETITGRAIN listening sketch. NOT FM-1 code: it uses doubles, sin() and far too much memory.
   Port the behaviour, not the lines. Run it through piece.py.
   notes:  time midi loudness depth attack ring pan mode
   grains: time seed-position length speed level pan pan-end depth shape
   sound (the variable POND): 1 BLOOM, 2 POND, 3 DUSK, 4 GLASS, 5 SILT, 6 EMBER, 7 HALO (the firmware's presets, plus one). Sounds 4 to 7 are rows of the table ROW below.
   the last four arguments: the knobs LIGHT, ROOM and ECHO, 1 to 8 (4 as designed), and the time of the home note, after which the echo goes back to its 4th value. */
typedef struct{double t;int n;double v,z,at,rg,pan;int md;}ev;
typedef struct{double t,src,dur,sp,g,pan,p2,z;int sh,ok;}gr;static gr G_[20000];
typedef struct{double wb[NP+1];int on;int note;double ph[NP+1],inc[NP+1],amp[NP+1],env[NP+1],dec[NP+1],at[NP+1],a[NP+1],b[NP+1];double pan,age,nz,z,rr[NP+1],rp[NP+1],rip,q1[NP+1],q2[NP+1],pl[NP+1],pr[NP+1];}vo;
static vo V[NV]; static ev E_[9000];
static unsigned rs=12345; static double rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs/4294967296.0;}
static double MODE[4][7]={{0,2,3,5,7,9,10},{0,2,4,6,7,9,11},{0,1,3,5,7,8,10},{0,2,4,5,7,9,10}};static double*MW=MODE[0];static int ROOT=4;
static int inmode(double semi){ /* pitch relative to C: E Phrygian = white notes; within 35 cents */
  double*w=MW; double p=fmod(semi-ROOT+120,12); int i; for(i=0;i<7;i++){double d=fabs(p-w[i]); if(d>6)d=12-d; if(d<.35)return 1;} return 0;}
static int LEAN=-1;
/* one sine wave: ratio to the note, strength, arrival in s,
   ring (1 = the tone's), wobble (1 = its pitch trembles 2.88 times a second) */
typedef struct{double r,a,at,rg,wb;}sine;
static const sine ROW[4][6]={
 /* GLASS, after Glide, a DX7 patch Eno published in 1987: the octave arrives late and nearly as strong; a faint shimmer */
 {{1,1,.03,1,0},{2,.62,.7,1,0},{3,.012,.9,.8,0},{7,.085,.9,1,1},{11,.06,1,.9,1},{14,.02,1.3,.8,1}},
 /* SILT: the overtones arrive first, the highest one ahead, and settle downwards onto the tone, which comes last. Then they go and it stays */
 {{1,1,1.64,1,0},{2,.34,1.32,.42,0},{3,.30,1.00,.42,0},{4,.20,.68,.42,0},{5,.17,.36,.42,0},{7,.11,.04,.42,0}},
 /* EMBER: the tone dies early. Its overtones keep glowing, the octave arriving a second late */
 {{1,1,.05,.30,0},{2,.734,1.0,1.4,0},{3,.243,.06,1.4,0},{4,.162,.06,1.4,0},{5,.138,.06,1.4,0},{7,.089,.06,1.4,0}},
 /* HALO: a tone and three octaves above it, together from start to end */
 {{1,1,.05,1,0},{2,.46,.06,1,0},{4,.17,.06,1,0},{8,.05,.06,1,0}}};
static const double LEVEL[8]={0,0,0,0,0,8,2.5,-1.5};                               /* dB, the whole note: sounds 5 to 7 set beside the others */
static int POND=0;static double DG=1;
/* the knobs, eight values each. LIGHT: dB an octave, on the overtones and on the grains above 900 Hz. ROOM: seconds, how strong, the direct sound beside it.
   ECHO: the share of each repeat fed back, how strong. PACE is in piece.py: it only stretches time */
static const double LIGHT[8]={-10,-6.7,-3.3,0,1.5,3,4.5,6},ROOM[8][3]={{2,.25,1},{3.2,.5,1},{5.2,.75,1},{8.5,1,1},{10.5,1.125,.94},{13,1.25,.88},{16,1.375,.81},{20,1.5,.75}},
  ECHO[8][2]={{0,0},{.15,.4},{.3,.75},{.42,1},{.49,1.12},{.55,1.25},{.61,1.37},{.67,1.5}};
static double LT=0,RT=8.5,RW=1,DRY=1,EF=.42,EW=1,HOME=1e9;
static void light(vo*o,int n){double f=440*pow(2,(n-69)/12.0),a0=0,a1=0;int k;if(LT==0)return;                     /* the note keeps its strength, its overtones share it differently. At most 9 dB up */
  for(k=1;k<=NP;k++)if(o->amp[k]>0){double q=log2(o->inc[k]*SR/6.283185307/f),g=fmin(9,LT*fmax(0,q));a0+=o->amp[k]*o->amp[k];o->amp[k]*=pow(10,g/20);a1+=o->amp[k]*o->amp[k];}
  if(a1>0)for(k=1;k<=NP;k++)o->amp[k]*=sqrt(a0/a1);}
static void strike(int n,double v,int snd,double z,double at0,double rg,double pn,int md){MW=MODE[md];int i,b=0,k;double bs=-1;for(i=0;i<NV;i++){if(!V[i].on){b=i;break;} if(V[i].age>bs){bs=V[i].age;b=i;}}
  vo*o=&V[b];double f=440*pow(2,(n-69)/12.0);memset(o,0,sizeof*o);o->on=1;o->note=n;o->pan=pn+.05*(rnd()*2-1);o->z=z;
  int ok[NP],no=0;for(k=2;k<=NP;k++)if(snd==0||inmode(n+12*log2(k)))ok[no++]=k;
  int lift=no?ok[(int)(rnd()*(no<6?no:6))]:0; double tilt=.95+.3*(rnd()-.5)+(n<50?-.15:0)+.8*z;
  for(k=1;k<=NP;k++){if(POND!=2&&k>1&&snd!=0&&!inmode(n+12*log2(k)))continue; if(f*k>5000)continue;
    double a=pow(k,-tilt); if(k>=7)a*=.6; if(k==lift&&snd)a*=2.2;
    if(POND==2){static const double RC[8]={0,1,.10,.011,0,0,0,.005};if(k>7||RC[k]==0)continue;a=RC[k]*(.8+.4*rnd())*DG;}
    if(POND==3){static const double RD[17]={0,1,.12,.085,.05,.05,.04,.045,.02,.022,.012,0,.008,0,.006,0,0};if(RD[k]==0||f*k>1500)continue;a=RD[k]*(k==1?1:pow(2,(52-n)/24.0))*(k==lift?2.4:.8+.4*rnd())*DG;}
    o->amp[k]=a*v; o->inc[k]=2*M_PI*f*k/SR*(1+(rnd()-.5)*4e-4); o->ph[k]=rnd()*6.283;
    double T=(POND?26.0*pow(k,-.6):11.0*pow(k,-.75))*pow(2,(52-n)/(POND?30.0:36.0))*rg; if(POND){o->rr[k]=(.55+.25*rnd())*pow(k,.25);o->rp[k]=rnd()<.5?0:1;}            /* time to -60 dB */
    if(snd==2&&k>1)T*=1.7; o->dec[k]=pow(10,-3/(T*SR)); o->env[k]=1;
    int ln=LEAN>=0&&k>1&&k!=2&&k!=4&&k!=8&&k!=16&&((int)floor(n+12*log2(k)+.5))%12==LEAN; if(ln){o->amp[k]=.30*v;o->dec[k]=pow(10,-3/(9.0*SR));} double A=ln?2.6:snd==2&&k>1?.25+.33*k:at0; if(k>1&&A<at0)A=at0; if(POND==2)A=at0; if(POND==3)A=k==1?at0:.5+.42*k; if(A>3.6)A=3.6; if(A>3)A=3; o->at[k]=1-exp(-1/(A*SR*.4)); }
  if(POND>=2)for(k=1;k<=NP;k++){double b=.30+.18*rnd();o->q1[k]=6.283185307*b/SR;o->q2[k]=6.283185307*(b*(.75+.5*rnd()))/SR;o->pl[k]=6.283*rnd();o->pr[k]=o->pl[k]+1.6+3*rnd();}
  if(POND>=4){
    for(k=1;k<=NP;k++){o->amp[k]=0;o->wb[k]=0;if(k>6||ROW[POND-4][k-1].a==0)continue;sine q=ROW[POND-4][k-1];
      double st=n+12*log2(q.r);int pc=(int)floor(st+.5)%12;if(q.r!=1&&!inmode(st))continue;
      if(pc==ROOT&&n%12!=ROOT&&q.a>.05)continue;                                                  /* the home note is never given away */
      if(f*q.r>3600)continue;
      double hi=q.r>2.5?fmin(1.2,pow(2,(50-n)/14.0)):q.r>1&&n>57?pow(2,(57-n)/14.0):1;        /* high notes keep fewer overtones */
      o->amp[k]=q.a*hi*(q.r==1?1:.85+.3*rnd())*v*DG;if(POND>4)o->amp[k]*=pow(10,(LEVEL[POND]-(n<60?(60-n)*(q.r==1?.05:.20):0))/20);
      o->inc[k]=2*M_PI*f*q.r/SR;o->ph[k]=rnd()*6.283;o->env[k]=1;o->a[k]=o->b[k]=0;o->wb[k]=q.wb;
      double T=26.0*pow(2,(52-n)/30.0)*rg*q.rg*(q.r>1?pow(q.r,-.35):1);o->dec[k]=pow(10,-3/(T*SR));
      double A=q.at;if(A<at0)A=at0;o->at[k]=1-exp(-1/(A*SR*.4));}}
  o->nz=POND?0:v*.12*(1-z);o->rip=POND?.42:0;light(o,n);}
static double L8[8][9000];static int I8[8],N8[8]={1931,2473,3109,3557,4159,4673,5237,5851};static double lp[8];
static double AP[4][1500];static int ai[4],an[4]={229,379,661,1033};
static double *EL;static int en,ei;static double el;
static double vtick(vo*v){double x=0;int k;for(k=1;k<=NP;k++)if(v->amp[k]>0){v->b[k]+=(1-v->b[k])*v->at[k];v->a[k]+=(v->b[k]-v->a[k])*v->at[k];v->env[k]*=v->dec[k];x+=sin(v->ph[k])*v->amp[k]*v->a[k]*v->env[k];v->ph[k]+=v->inc[k];}return x;}
static signed char SD[40*22050];
/* the recordings the grains are cut from: the chosen sound itself, one note per pitch (the firmware keeps seven, and so does piece.py), without its ripple.
   BLOOM and DUSK open slowly, so their first second is skipped. rtick is vtick without the ripple, GLASS still trembling */
static int SMD=0,PN=1;
static double rtick(vo*v){double x=0;int k;v->age+=1/SR;for(k=1;k<=NP;k++)if(v->amp[k]>0){v->b[k]+=(1-v->b[k])*v->at[k];v->a[k]+=(v->b[k]-v->a[k])*v->at[k];v->env[k]*=v->dec[k];x+=sin(v->ph[k]+(v->wb[k]>0?.9*sin(6.2831853*2.88*v->age+k):0))*v->amp[k]*v->a[k]*v->env[k];v->ph[k]+=v->inc[k];}return x;}
static void seed(int i,int n){long s;double ta=0,tb=0,tc=0;rs=12345+977*i;POND=PN;strike(n,1,2,0,PN==1?.5:PN==3?.14:.03,1,.5,SMD);
  if(PN==1||PN==3)for(s=0;s<SR;s++)rtick(&V[0]);
  for(s=0;s<SR*1.9;s++){double q=rtick(&V[0])*.5;if(s>SR*1.85)q*=.5+.5*cos(M_PI*(s/SR-1.85)/.05);ta+=(q-ta)*.35;tb+=(ta-tb)*.35;tc+=(tb-tc)*.35;if(s%4==0){double m=tc;double u=log(1+255*fabs(m>1?1:m<-1?-1:m))/log(256.);SD[i*22050+s/4]=(signed char)lrint((m<0?-u:u)*127);}}memset(V,0,sizeof V);}
int main(int c,char**a){if(c>10)PN=atoi(a[10]);if(c>11)DG=atof(a[11]);if(c>12)ROOT=atoi(a[12]);{int i_;if(c>9)SMD=atoi(a[9]);for(i_=0;i_<40;i_++)seed(i_,40+i_);rs=777;}
  if(c>15){int q=atoi(a[13])-1;LT=LIGHT[q];q=atoi(a[14])-1;RT=ROOM[q][0];RW=ROOM[q][1];DRY=ROOM[q][2];q=atoi(a[15])-1;EF=ECHO[q][0];EW=ECHO[q][1];}if(c>16)HOME=atof(a[16]);      /* after the recordings: LIGHT is not in them */
  FILE*f=fopen(a[1],"r");int ne=0,i,k,e=0;while(fscanf(f,"%lf %d %lf %lf %lf %lf %lf %d",&E_[ne].t,&E_[ne].n,&E_[ne].v,&E_[ne].z,&E_[ne].at,&E_[ne].rg,&E_[ne].pan,&E_[ne].md)==8)ne++;fclose(f);
  if(c>7)LEAN=atoi(a[7]);int ng=0,g0=0;if(c>8){f=fopen(a[8],"r");while(fscanf(f,"%lf %lf %lf %lf %lf %lf %lf %lf %d",&G_[ng].t,&G_[ng].src,&G_[ng].dur,&G_[ng].sp,&G_[ng].g,&G_[ng].pan,&G_[ng].p2,&G_[ng].z,&G_[ng].sh)==9)ng++;fclose(f);}
  double secs=atof(a[3]),d0=atof(a[5]),d1=atof(a[6]);int snd=atoi(a[4]);long N=secs*SR,s;signed char*TP=calloc(N/4+8,1);double ta=0,tb=0,tc=0,gl=0,gr_=0;FILE*o=fopen(a[2],"wb");en=6.7*SR;EL=calloc(en,8);
  double lx=0,ly=0,g8[8];for(i=0;i<8;i++)g8[i]=pow(10,-3*N8[i]/(RT*SR));
  
  double nlp=0,dl1=0,dr1=0,dl2=0,dr2=0;
  for(s=0;s<N;s++){double t=s/SR,D=d0+(d1-d0)*fmin(1,fmax(0,(t-8)/(secs-24>1?secs-24:1)));
    while(e<ne&&E_[e].t<=t){POND=PN,strike(E_[e].n,E_[e].v,snd,E_[e].z,E_[e].at,E_[e].rg,E_[e].pan,E_[e].md);e++;}
    double l=0,r=0,sd=0;
    for(i=0;i<NV;i++)if(V[i].on){vo*v=&V[i];double xl=0,xr=0;int live=0;v->age+=1/SR;
      /* ripples: they begin after the drop, and slow down as they spread */
      double rd=v->rip*(1-exp(-v->age/1.5)),ph=6.283185307*3.2*(1-exp(-v->age/7.0))+6.283185307*.10*v->age;
      for(k=1;k<=NP;k++)if(v->amp[k]>0){v->b[k]+=(1-v->b[k])*v->at[k];v->a[k]+=(v->b[k]-v->a[k])*v->at[k];v->env[k]*=v->dec[k];double y_=sin(v->ph[k]+(v->wb[k]>0?.9*sin(6.2831853*2.88*v->age+k):0))*v->amp[k]*v->a[k]*v->env[k];v->ph[k]+=v->inc[k];if(v->ph[k]>6.283185307)v->ph[k]-=6.283185307;if(v->env[k]>2e-4)live=1;
        if(v->q1[1]>0){double e=.78*(1-exp(-v->age/.9)),cl=1+e*cos(v->pl[k]),sl=e*sin(v->pl[k]),cr=1+e*cos(v->pr[k]),sr_=e*sin(v->pr[k]);double nm=1/sqrt(1+e*e);xl+=y_*sqrt(cl*cl+sl*sl)*nm;xr+=y_*sqrt(cr*cr+sr_*sr_)*nm;v->pl[k]+=v->q1[k];v->pr[k]+=v->q2[k];}
        else if(v->rip>0){double w=ph*v->rr[k]+v->rp[k]*3.14159,m1=rd*.5*(1-cos(w)),m2=rd*.5*(1-cos(w+.9));xl+=y_*(1-m1);xr+=y_*(1-m2);}else{xl+=y_;xr+=y_;}}
      if(v->nz>1e-4){nlp+=((rnd()-.5)-nlp)*.06;xl+=nlp*v->nz*.14;xr+=nlp*v->nz*.14;v->nz*=.9986;}
      {double dz=pow(1-v->z,1.3);l+=xl*(1-v->pan)*.5*dz;r+=xr*v->pan*.5*dz;sd+=(xl+xr)*.125*(1+.5*v->z);}
      if(!live)v->on=0;}
    /* the memory: a quarter of the rate, 8 bits, mu-law, as it would have to be on the FM-1 */
    {double q=sd*2.2;ta+=(q-ta)*.35;tb+=(ta-tb)*.35;tc+=(tb-tc)*.35;if(s%4==0){double m=tc;if(m>1)m=1;if(m<-1)m=-1;double u=log(1+255*fabs(m))/log(256.);TP[s/4]=(signed char)lrint((m<0?-u:u)*127);}}
    {double GL=0,GR=0,GS=0;int j;while(g0<ng&&G_[g0].t+6<t)g0++;for(j=g0;j<ng&&G_[j].t<=t;j++){double q=t-G_[j].t;if(q>=G_[j].dur)continue;
      if(!G_[j].ok){long u0=G_[j].src*SR/4,u1=u0+G_[j].dur*G_[j].sp*SR/4,u;double e2=1e-12;for(u=u0;u<u1&&u<((long)(G_[j].src/2)+1)*22050;u++){double m_=SD[u]/127.;m_=(exp(fabs(m_)*log(256.))-1)/255.;e2+=m_*m_;}e2=sqrt(e2/(u1-u0+1));double gn=.11/e2;if(gn>16)gn=16;if(gn<.3)gn=.3;G_[j].g*=gn;G_[j].ok=1;}double ps=(G_[j].src+q*G_[j].sp)*SR/4;long ii=(long)floor(ps);double fr=ps-ii;if(ii<0||ii+1>=((long)(G_[j].src/2)+1)*22050)continue;
      #define MU(w) ({double b_=(w)/127.;(b_<0?-1:1)*(exp(fabs(b_)*log(256.))-1)/255.;})
      double x=MU(SD[ii])*(1-fr)+MU(SD[ii+1])*fr,w_=q/G_[j].dur,wn=G_[j].sh==0?.5-.5*cos(6.283185307*w_):G_[j].sh==1?(w_<.35?.5-.5*cos(3.14159265*w_/.35):pow((1-w_)/.65,1.8)):(w_>.7?.5+.5*cos(3.14159265*(w_-.7)/.3):pow(w_/.7,1.8));x*=wn*G_[j].g;{double pp=G_[j].pan+(G_[j].p2-G_[j].pan)*w_,dz=1-G_[j].z;GL+=x*(1-pp)*dz;GR+=x*pp*dz;GS+=x;}}
      
      if(LT!=0){static double h1=0,h2=0,h3=0;double sg=pow(10,(LT>0?fmin(9,LT*1.6):LT*1.8)/20),c_=1-exp(-6.283185307*900/SR);h1+=(GL-h1)*c_;h2+=(GR-h2)*c_;h3+=(GS-h3)*c_;GL=h1+(GL-h1)*sg;GR=h2+(GR-h2)*sg;GS=h3+(GS-h3)*sg;}
      gl=GL;gr_=GR;l+=GL*.62;r+=GR*.62;sd+=GS*.30;}
    /* echo */
    double in=sd,ec=EL[ei];el+=(ec-el)*.14;EL[ei]=in+el*(EF>.42&&t>HOME?EF+(.42-EF)*fmin(1,(t-HOME)/8):EF);ei=(ei+1)%en;
    double z=in*.8+el*.55*EW;for(i=0;i<4;i++){double y=AP[i][ai[i]];double w=z+.62*y;AP[i][ai[i]]=w;z=y-.62*w;ai[i]=(ai[i]+1)%an[i];}
    double y[8],S=0;for(i=0;i<8;i++){double q=L8[i][I8[i]];lp[i]+=(q-lp[i])*.22;y[i]=lp[i]*g8[i];S+=y[i];}
    double wl=0,wr=0;for(i=0;i<8;i++){L8[i][I8[i]]=z*.3+y[i]-S*.25;I8[i]=(I8[i]+1)%N8[i];if(i&1)wr+=y[i]*(i&2?1:-1);else wl+=y[i]*(i&2?1:-1);}
    /* distance: the dry sound fades and darkens, the room stays */
    double cut=5200*pow(.11,D),co=1-exp(-2*M_PI*cut/SR),dg=DRY*pow(1-D,1.6),wg=.45+1.5*D;
    dl1+=(l-dl1)*co;dr1+=(r-dr1)*co;dl2+=(dl1-dl2)*co;dr2+=(dr1-dr2)*co;
    double co2=1-exp(-2*M_PI*(3000*pow(.3,D))/SR);lx+=((wl*RW+el*.25*EW*(1-D))-lx)*co2;ly+=((wr*RW+el*.25*EW*(1-D))-ly)*co2;
    float q[2]={(float)((dl2*dg+lx*wg)*.5),(float)((dr2*dg+ly*wg)*.5)};
    double fade=fmin(1,fmin(t/.02,(secs-t)/4));q[0]*=fade;q[1]*=fade;fwrite(q,4,2,o);}
  fclose(o);return 0;}
