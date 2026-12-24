#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
namespace pulse {
constexpr int N=8, Steps=32, Controls=10, Header=5, Row=Header+8+Steps*4, Count=Controls+8*Row;
enum Target {Level, Cut, Q, Send, Time, Spread, Regen, Balance, Mix, Trim};
enum Setting {Length, Speed, Phase, Shuffle, Smooth};
enum Shape {Hold, Pluck, Reverse, Bell, Spike, Bounce, Roll, Curve};
inline int lane(int n){return Controls+n*Row;}
inline int route(int n,int d){return lane(n)+Header+d;}
inline int cell(int n,int s){return route(n,8)+s*4;}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline int pick(float x,int maxIndex){return int(sat(x)*maxIndex+.5f);}
constexpr double rates[]={.5,1,2,3,4,6,8,12};
using Patch=std::array<float,Count>;
inline float env(int shape,float t,float width,float bend,float level,float next){
 t=sat(t/(.04f+.96f*width));
 float power=std::exp2(4*bend-2);
 if(shape==Curve)return level+(next-level)*std::pow(t,power);
 if(t>=1)return 0;
 switch(shape){
 case Hold:return level;
 case Pluck:return level*std::pow(1-t,power);
 case Reverse:return level*std::pow(t,power);
 case Bell:return level*std::pow(4*t*(1-t),power);
 case Spike:return level*std::pow(1-t,6*power);
 case Bounce:return level*std::pow(1-std::fmod(t*3,1.f),power)*(1-t);
 default:return level*std::pow(1-std::fmod(t*2,1.f),power);
 }
}
struct Position{int index;float fraction;};
inline Position locate(double beat,const float* row){
 int len=1+pick(row[Length],31);
 double ticks=beat*rates[pick(row[Speed],7)]+row[Phase]*len;
 double pair=std::floor(ticks*.5)*2,offset=ticks-pair,split=1+.33*row[Shuffle];
 bool odd=offset>=split;
 long long n=(long long)pair+int(odd);
 return {int((n%len+len)%len),float(odd?(offset-split)/(2-split):offset/split)};
}
inline float sample(const float* row,Position p){
 int len=1+pick(row[Length],31);
 auto a=row+Header+8+p.index*4;
 float next=row[Header+8+((p.index+1)%len)*4];
 return env(pick(a[1],7),p.fraction,a[2],a[3],a[0],next);
}
inline Patch preset(int k){
 Patch p{.06f,.23f,.33f,.08f,.50f,.46f,.53f,.5f,1,.75f};
 for(int n=0;n<8;n++){
 int j=lane(n);p[j]=15.f/31;p[j+1]=4.f/7;p[j+3]=.27f;p[j+4]=.15f;
 for(int d=0;d<8;d++)p[route(n,d)]=.5f;
 for(int i=0;i<32;i++){
 int a=cell(n,i);p[a]=i%4?0:1;p[a+1]=Pluck/7.f;p[a+2]=.87f;p[a+3]=.68f;
 }}
 auto set=[&](int n,int len,int speed,int shape,const char* s,float smooth){
 int j=lane(n);p[j]=(len-1)/31.f;p[j+1]=speed/7.f;p[j+4]=smooth;
 for(int i=0;i<32;i++){
 int a=cell(n,i);p[a]=(s[i%len]-'0')/9.f;p[a+1]=shape/7.f;
 if(shape==Curve)p[a+2]=1;
 }};
 auto link=[&](int n,int d,float x){p[route(n,d)]=.5f+.5f*x;};
 set(0,16,4,Pluck,"9005070090400603",.16f);
 set(1,8,1,Curve,"12598642",.62f);
 set(2,16,4,Reverse,"0006000300070005",.24f);
 set(3,7,2,Bell,"0261053",.45f);
 link(0,Level,.93f);link(0,Cut,.48f);link(0,Send,.47f);
 link(1,Cut,.21f);link(1,Q,-.19f);link(2,Level,.38f);
 link(2,Send,.46f);link(2,Balance,.23f);link(3,Balance,-.32f);
 if(k==1){
 set(0,12,4,Hold,"900050070009",.32f);
 for(int i=0;i<32;i++)p[cell(0,i)+2]=i%2?.28f:.67f;
 p[Cut]=.17f;p[Regen]=.79f;p[Send]=.28f;link(0,Send,.69f);link(1,Regen,-.17f);
 }else if(k==2){
 p[Level]=.43f;p[Q]=.53f;p[Mix]=.87f;
 set(0,7,2,Curve,"8312964",.59f);set(2,5,3,Bell,"25307",.48f);
 link(0,Level,.53f);link(1,Time,.016f);link(3,Spread,.18f);
 }else if(k==3){
 set(0,16,4,Spike,"9037500490260803",.1f);
 for(int i:{3,7,13})p[cell(0,i)+1]=Roll/7.f;
 p[Time]=.15f;p[Q]=.6f;link(0,Q,-.33f);link(0,Cut,.61f);
 set(2,5,5,Bounce,"07004",.09f);link(2,Level,.54f);
 }else if(k==4){
 set(0,16,4,Hold,"9909909099090090",.24f);
 p[Level]=0;p[Cut]=.41f;p[Send]=0;link(0,Send,.14f);link(2,Level,0);
 for(int i=0;i<8;i++)p[lane(i)+Shuffle]=0;
 }else if(k==5){
 for(int i=0;i<8;i++)for(int d=0;d<8;d++)link(i,d,0);
 p[Level]=p[Cut]=1;p[Send]=0;
 }
 return p;
}
struct Engine{
 double sr=48000,beat=0,bpm=120;
 float m[8]{},u[Controls]{},ic[2]{},ic2[2]{},tone[2]{},dc[2]{};
 std::atomic<float> motion[8]{},meter[8]{};
 std::vector<float> tape[2];
 int head=0;
 void prepare(double rate,const Patch& p){
 sr=rate;beat=head=0;
 for(int c=0;c<2;c++){tape[c].assign(int(sr*5)+4,0);ic[c]=ic2[c]=tone[c]=dc[c]=0;}
 for(int n=0;n<8;n++)m[n]=0;
 std::copy_n(p.begin(),Controls,u);
 }
 void render(float* const* buf,int frames,const Patch& p){
 using namespace std;
 double inc=clamp(bpm,20.,400.)/(60*sr);
 float coeff[8],depth[8][8];bool active[8]{};
 for(int n=0;n<8;n++){
 float s=p[lane(n)+Smooth];
 coeff[n]=float(1-exp(-1/(sr*(.00035+.09*s*s))));
 for(int d=0;d<8;d++){
 depth[n][d]=2*p[route(n,d)]-1;
 active[n]|=depth[n][d]!=0;
 }}
 int size=int(tape[0].size());
 float lpCoef=float(1-exp(-29000/sr)),hpCoef=float(1-exp(-510/sr));
 for(int i=0;i<frames;i++,beat+=inc){
 float dest[Controls];copy_n(p.data(),Controls,dest);
 for(int n=0;n<8;n++){
 auto row=p.data()+lane(n);if(!active[n]&&i)continue;
 auto pos=locate(beat,row);
 if(i==0)motion[n].store(pos.index+pos.fraction,memory_order_relaxed);
 if(!active[n])continue;
 m[n]+=coeff[n]*(sample(row,pos)-m[n]);
 for(int d=0;d<8;d++)dest[d]+=depth[n][d]*m[n];
 }
 for(int d=0;d<Controls;d++){
 float alpha=float((d==Time||d==Spread?65:d==Level?2500:850)/sr);
 u[d]+=min(1.f,alpha)*(sat(dest[d])-u[d]);
 if(!i&&d<8)meter[d].store(u[d],memory_order_relaxed);
 }
 float g=tan(float(3.14159265359/sr)*min(float(sr*.41),64.f*exp2(8.15f*u[Cut])));
 float k=1.98f-1.78f*u[Q],a=1/(1+g*(g+k));
 float gain=exp2((u[Trim]-.75f)*4);
 double delay=(.125+1.25*u[Time])/inc;
 for(int c=0;c<2;c++){
 float dry=buf[c][i];
 float bp=a*(ic[c]+g*(dry-ic2[c])),low=ic2[c]+g*bp;
 ic[c]=2*bp-ic[c];ic2[c]=2*low-ic2[c];
 float x=dry+(low-dry)*sat((1-u[Cut])*20);
 x*=u[Level]*sqrt(max(0.f,1+(c?1:-1)*(2*u[Balance]-1)));
 double read=head-delay*(1+(c?1:-1)*.18*u[Spread]);
 if(read<0)read+=size;
 int j=int(read);
 float tap=tape[c][j]+float(read-j)*(tape[c][(j+1)%size]-tape[c][j]);
 tone[c]+=lpCoef*(tap-tone[c]);dc[c]+=hpCoef*(tone[c]-dc[c]);
 float echo=tone[c]-dc[c];
 tape[1-c][head]=tanh(x*u[Send]+echo*u[Regen]*.92f);
 buf[c][i]=gain*(dry+u[Mix]*(x+.82f*echo-dry));
 }
 head=(head+1)%size;
 }
 }
};
}
