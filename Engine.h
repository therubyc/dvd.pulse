#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include <atomic>
struct Engine {
 double sr=48000,beat=0,bpm=120;
 float smooth[6]{},mac[8]{},ic[2]{},ic2[2]{},tone[2]{},low[2]{};
 std::vector<float> tape[2],grain[2];
 std::atomic<int> cursor[6]{};
 int head=0,pos=0,period=0;
 bool armed=true;
 void prepare(double rate,const float* v){
 sr=rate;beat=head=period=pos=0;armed=true;
 for(int c=0;c<2;c++){tape[c].assign(int(sr*3),0);grain[c].assign(int(sr),0);ic[c]=ic2[c]=tone[c]=low[c]=0;}
 for(int j=0;j<8;j++)mac[j]=v[j];
 for(int l=0;l<6;l++)smooth[l]=v[14+l*16];
 }
 void render(float* const* buf,int frames,const float* v){
 using namespace std;
 double inc=bpm/(60*sr);
 int size=int(tape[0].size()),delay=int(round(.75/inc));
 int length[6];for(int l=0;l<6;l++)length[l]=1+int(round(15*v[8+l]));
 for(int i=0;i<frames;i++,beat+=inc){
 for(int j=0;j<8;j++)mac[j]+=(v[j]-mac[j])*float(200/sr);
 double pair=floor(beat*2);
 auto tick=(long long)(2*pair)+(beat*2-pair>=.5+.165*mac[1]);
 float slew=1.f/float(sr*(.001+.095*mac[2]*mac[2]));
 for(int l=0;l<6;l++){
 int step=int((tick%length[l]+length[l])%length[l]);
 if(i==0)cursor[l]=step;
 int j=14+l*16+step;
 float x=v[j]+(v[j+96]-v[j])*mac[0];
 smooth[l]+=(x-smooth[l])*(l==4?float(450/sr):slew);
 }
 float depth=mac[5],rep=smooth[4]*depth;
 if(rep<.035f)armed=true;
 if(armed&&rep>.08f){armed=false;pos=0;period=min(int(sr)-1,int(round(.125/inc)));}
 float g=tan(float(3.14159265/sr)*min(float(sr*.41),110.f*exp2(7.5f*smooth[1])));
 float k=1.95f-1.6f*mac[3],a=1/(1+g*(g+k));
 float pan=(smooth[3]*2-1)*depth,drive=depth*smooth[2],gate=1-depth+depth*smooth[0];
 float gain=exp2((mac[7]-.75f)*4);
 int read=(head+size-delay)%size;
 for(int c=0;c<2;c++){
 float dry=buf[c][i],x=dry;
 if(period){
 if(pos<period)grain[c][pos]=dry;
 else{
 int idx=pos%period;float fade=min(1.f,float(min(idx,period-1-idx))/(.0015f*float(sr)));
 x+=rep*(grain[c][idx]*fade-dry);}
 }
 x+=drive*(.58f*tanh((1+8*drive)*x)-x);
 float bp=a*(ic[c]+g*(x-ic2[c])),lp=ic2[c]+g*bp;
 ic[c]=2*bp-ic[c];ic2[c]=2*lp-ic2[c];
 x+=(lp-x)*depth*clamp((1-smooth[1])*10,0.f,1.f);
 x*=gate*sqrt(max(0.f,1+(c?pan:-pan)));
 float tap=tape[c][read];
 tone[c]+=float(1-exp(-24000/sr))*(tap-tone[c]);
 low[c]+=float(650/sr)*(tone[c]-low[c]);
 float echo=tone[c]-low[c];
 tape[1-c][head]=tanh(x*smooth[5]*depth+echo*mac[4]*.91f);
 float wet=x+.85f*echo*depth;
 buf[c][i]=gain*(dry+mac[6]*(wet-dry));
 }
 if(period&&++pos>=period*2)pos=period;
 head=(head+1)%size;
 }
 }
};
