#include "Engine.h"
#include <random>
#include <cstdio>
using namespace pulse;
int main(){
 std::mt19937 rng(777);
 std::uniform_real_distribution<float> next(0,1);
 for(int i=0;i<8;i++)for(int t=0;t<=100;t++){
 float y=env(i,t*.01f,1,.5f,1,0);
 if(!(y>=0&&y<=1.00001f))return 1;
 }
 Patch p=preset(0);
 if(locate(0,p.data()+lane(0)).index||locate(-.01,p.data()+lane(0)).index!=15||locate(4,p.data()+lane(0)).index)return 2;
 for(int rate:{44100,48000,96000}){
 Engine e; float a[513],b[513],*const buf[]={a,b};
 for(int k=0;k<7;k++){
 p=preset(k%6);e.prepare(rate,p);e.beat=-4;
 double err=0;
 for(int j=0;j<600;j++){
 if(k==6){for(auto& x:p)x=next(rng);e.bpm=j%2?20:400;}
 for(int i=0;i<513;i++){a[i]=next(rng)*.4f-.2f;b[i]=-a[i];}
 float orig=a[0];e.render(buf,513,p);
 for(int i=0;i<513;i++){
 if(!std::isfinite(a[i])||!std::isfinite(b[i]))return 3;
 if(k==5&&a[i]!=-b[i])return 4;}
 err+=std::abs(a[0]-orig);
 }
 if(k==5?err>.0001:err<.01)return 5;
 }
 printf("%d Hz PASS\n",rate);
 }
}
