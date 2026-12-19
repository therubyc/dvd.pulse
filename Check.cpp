#include "Engine.h"
#include <random>
#include <cstdio>
int main(){
 std::mt19937 rng(777);
 std::uniform_real_distribution<float> next(0,1);
 for(int rate:{44100,48000,96000}){
 Engine e; float v[206]{},a[513],b[513],*buf[]={a,b};
 v[6]=1;v[7]=.75f;e.prepare(rate,v);
 std::fill_n(a,513,.25f);std::fill_n(b,513,-.25f);
 e.render(buf,513,v);
 for(int i=0;i<513;i++)if(a[i]!=.25f||b[i]!=-.25f)return 1;
 e.beat=-4;
 for(int j=0;j<800;j++){
 for(auto& x:v)x=next(rng);
 e.bpm=j%2?20:400;
 for(auto ch:buf)for(int i=0;i<513;i++)ch[i]=next(rng)*2-1;
 e.render(buf,513,v);
 for(auto ch:buf)for(int i=0;i<513;i++)if(!std::isfinite(ch[i]))return 2;
 }
 printf("%d Hz PASS\n",rate);
 }
}
