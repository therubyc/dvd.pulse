#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce;
using namespace pulse;
namespace {
const char* knob[]={"Level","Cutoff","Reso","Send","Time","Spread","Feedback","Pan","Mix","Trim"};
const char* setting[]={"Length","Rate","Phase","Swing","Smooth"};
const char* shape[]={"Hold","Pluck","Reverse","Bell","Spike","Bounce","Roll","Curve"};
const char* speed[]={"1/2","1/4","1/8","1/8T","1/16","1/16T","1/32","1/32T"};
const char* names[]={"01   Bent Glass","02   Dub Receiver","03   Soft Orbit","04   Broken Relay","05   Trance Wire","06   Init"};
struct Pulse: AudioProcessor{
 AudioParameterFloat* p[Count]{};
 int count=0;
 std::atomic<int> patch{0};
 Engine engine;
 Pulse():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true)){
 auto init=preset(0);
 auto add=[&](String s,int steps=0){
 auto* a=new AudioParameterFloat(ParameterID{"p"+String(count),1},s,NormalisableRange<float>(0,1,steps?1.f/steps:0.f),init[count]);
 addParameter(a);p[count++]=a;
 };
 for(auto s:knob)add(s);
 for(int n=0;n<8;n++){
 String prefix="M"+String(n+1)+" ";
 for(int i=0;i<5;i++)add(prefix+setting[i],i==0?31:i==1?7:0);
 for(int d=0;d<8;d++)add(prefix+knob[d]);
 for(int i=0;i<32;i++){
 String step=prefix+String(i+1)+" ";
 add(step+"Level");add(step+"Shape",7);add(step+"Width");add(step+"Bend");
 }}
 }
 float v(int i)const{return p[i]->get();}
 void set(int i,float x){auto a=p[i];a->beginChangeGesture();a->setValueNotifyingHost(sat(x));a->endChangeGesture();}
 void load(int k){
 patch=k;auto data=preset(k);
 for(int i=0;i<Count;i++)if(v(i)!=data[i])set(i,data[i]);
 }
 const String getName()const override{return "dvd.pulse2";}
 bool acceptsMidi()const override{return false;}
 bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 60;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& x)const override{return x.getMainInputChannelSet()==AudioChannelSet::stereo()&&x.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void getStateInformation(MemoryBlock& out)override{
 MemoryOutputStream s(out,false);s.writeInt(202);s.writeInt(patch.load());for(auto a:p)s.writeFloat(a->get());}
 void setStateInformation(const void* data,int n)override{
 MemoryInputStream s(data,n,false);if(n!=8+count*4||s.readInt()!=202)return;
 patch=jlimit(0,5,s.readInt());for(auto a:p){float x=s.readFloat();if(std::isfinite(x))a->setValueNotifyingHost(jlimit(0.f,1.f,x));}}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
 Patch params{};
 void snapshot(){for(int i=0;i<Count;i++)params[i]=v(i);}
 void releaseResources()override{}
 void prepareToPlay(double rate,int)override{snapshot();engine.prepare(rate,params);}
 void processBlock(AudioBuffer<float>& buf,MidiBuffer&)override{
 ScopedNoDenormals no;
 if(auto h=getPlayHead())if(auto info=h->getPosition()){
 if(auto b=info->getBpm())engine.bpm=jlimit(20.,400.,*b);
 if(info->getIsPlaying())if(auto pp=info->getPpqPosition())engine.beat=*pp;}
 snapshot();engine.render(buf.getArrayOfWritePointers(),buf.getNumSamples(),params);
 }
};

struct Panel:AudioProcessorEditor,Timer{
 Pulse& fx;int mod=0,step=0,drag=-1,source=-1,draw=0,hover=-1,prev=-1;
 float start=0,last=0;
 Colour paper{0xffe6e5df},ink{0xff202424},hot{0xfffa542c},mint{0xffa6efcb},dim{0xff39413e},grey{0xffcacac3};
 Panel(Pulse& f):AudioProcessorEditor(f),fx(f){setSize(1000,654);startTimerHz(30);}
 void timerCallback()override{repaint();}
 int len()const{return 1+pick(fx.v(lane(mod)),31);}
 int selected()const{return cell(mod,jmin(step,len()-1));}
 void paint(Graphics& g)override{
 auto box=[&](int x,int y,int w,int h,Colour c){g.setColour(c);g.fillRect(x,y,w,h);};
 auto label=[&](String s,int x,int y,int w,int h,int fs,Colour c,bool left=false){
 g.setColour(c);g.setFont(Font(FontOptions("Arial",float(fs),Font::bold)));g.drawText(s,x,y,w,h,left?Justification::centredLeft:Justification::centred);};
 g.fillAll(paper);
 label("dvd.pulse",22,7,200,45,38,ink,true);box(205,16,30,26,hot);label("02",205,16,30,26,14,ink);
 label("RHYTHMIC MODULATION",255,15,220,30,13,ink,true);
 box(650,10,330,38,ink);label("<",650,10,44,38,18,paper);label(names[fx.patch.load()],694,10,242,38,17,paper);label(">",936,10,44,38,18,paper);
 for(int d=0;d<10;d++){
 int x=20+d*96;float u=fx.v(d);
 box(x,62,94,125,d==hover?mint:d>=8?grey:Colour(0xffd9d9d3));
 label(String(knob[d]).toUpperCase(),x,66,94,21,13,ink);
 g.setColour(ink);g.fillEllipse(x+21.f,94.f,52.f,52.f);
 auto line=[&](float t,float r,float r2,Colour col,float width){
 float a=(t-.5f)*4.9f;g.setColour(col);g.drawLine(x+47+std::sin(a)*r,120-std::cos(a)*r,x+47+std::sin(a)*r2,120-std::cos(a)*r2,width);};
 line(u,4,23,paper,3);
 if(d<8){
 float actual=fx.engine.meter[d].load();
 for(int j=0;j<=60;j++)line(u+(actual-u)*j/60,28,31,hot,2);
 line(actual,25,33,hot,3);
 }
 String val=String(roundToInt(u*100))+"%";
 if(d==Cut)val=u>=.999f?String("OPEN"):String(roundToInt(64*std::exp2(8.15f*u)))+" Hz";
 if(d==pulse::Time)val=String(.125+1.25*u,3)+" q";
 if(d==Balance)val=String(roundToInt(200*u-100));
 if(d==Trim)val=String((u-.75)*24.08,1)+" dB";
 label(val,x,155,94,24,14,ink);
 if(d<8){
 float amt=2*fx.v(route(mod,d))-1;
 box(x,189,94,32,ink);
 box(x+47+jmin(0,roundToInt(amt*45)),215,1+roundToInt(std::abs(amt)*45),3,amt<0?hot:mint);
 label((amt>0?String("+"):String())+String(amt*100,1),x,189,94,26,13,amt==0?grey:amt<0?hot:mint);
 }}
 label("M"+String(mod+1)+"   /   AMOUNT",788,189,190,32,13,ink);
 for(int n=0;n<8;n++){
 int x=20+n*120;bool used=false;
 for(int d=0;d<8;d++)used|=fx.v(route(n,d))!=.5f;
 box(x,237,118,40,n==mod?hot:ink);
 label("M"+String(n+1),x+6,237,48,40,17,n==mod?ink:paper);
 if(used)box(x+97,253,8,8,n==mod?ink:mint);
 }
 box(20,280,960,230,ink);
 int j=lane(mod),length=len();float w=940.f/length;
 for(int k=0;k<5;k++){
 float u=fx.v(j+k);String val=String(roundToInt(u*100))+"%";
 if(k==0)val=String(length);
 if(k==1)val=speed[pick(u,7)];
 if(k==4)val=String(.35+90*u*u,1)+" ms";
 int x=30+k*188;box(x,290,184,32,dim);
 label(String(setting[k]).toUpperCase(),x+8,290, 80,32,12,paper,true);
 label(val,x+83,290,95,32,15,mint);
 }
 for(int i=0;i<length;i++){
 int x=30+roundToInt(i*w),x2=30+roundToInt((i+1)*w);
 int a=cell(mod,i),b=cell(mod,(i+1)%length);
 box(x,334,x2-x-2,146,i==jmin(step,length-1)?Colour(0xff4b544e):i%4?Colour(0xff2b312f):dim);
 for(int h=1;h<4;h++)box(x,334+36*h,x2-x-2,1,Colour(0xff414947));
 float u=fx.v(a);
 for(int z=x;z<x2-1;z++){
 float value=env(pick(fx.v(a+1),7),float(z-x)/(x2-x),fx.v(a+2),fx.v(a+3),u,fx.v(b));
 int height=roundToInt(142*value);
 box(z,478-height,1,height,Colour(0xff426354));box(z,477-height,1,2,mint);}
 box(x,476-roundToInt(142*u),x2-x-2,3,paper);
 label(String(i+1),x,480,x2-x,27,12,i==jmin(step,length-1)?hot:paper);
 }
 float pos=fx.engine.motion[mod].load();if(pos<length)box(30+int(pos*w),330,2,152,hot);
 int a=selected();
 for(int i=0;i<8;i++){
 bool on=i==pick(fx.v(a+1),7);
 box(20+120*i,520,118,36,on?hot:grey);label(shape[i],20+120*i,520,118,36,15,ink);
 }
 label("STEP   "+String(jmin(step+1,length)),20,565,109,35,15,ink,true);
 for(int i=0;i<3;i++){
 int x=140+208*i;float u=fx.v(a+(i==0?0:i+1));box(x,565,202,35,ink);
 label(i==0?"LEVEL":i==1?"WIDTH":"BEND",x+12,565,80,35,13,paper,true);
 label(String(roundToInt(100*u))+"%",x+107,565,84,35,15,mint);box(x,597,int(u*202),3,hot);
 }
 box(768,565,210,35,grey);label("APPLY SHAPE TO ALL",768,565,210,35,13,ink);
 label("Drag M1-M8 onto a knob   /   Drag amounts vertically   /   Right-click to clear   /   Click step number to select   /   Shift for fine edits",20,609,960,33,14,ink,true);
 }
 void begin(int idx,const MouseEvent& e){
 if(e.mods.isRightButtonDown()){
 fx.set(idx,idx>=lane(mod)+Header&&idx<route(mod,8)?.5f:fx.getParameters()[idx]->getDefaultValue());return;}
 drag=idx;start=fx.v(idx);fx.p[idx]->beginChangeGesture();
 }
 void mouseDown(const MouseEvent& e)override{
 int x=e.x,y=e.y;prev=-1;
 if(x<20||x>=980)return;
 int d=(x-20)/96;
 if(y>=10&&y<48&&x>=650)fx.load((fx.patch.load()+(x<694?5:1))%6);
 else if(y>=62&&y<187)begin(d,e);
 else if(y>=189&&y<221&&d<8)begin(route(mod,d),e);
 else if(y>=237&&y<277){source=mod=(x-20)/120;step=jmin(step,len()-1);}
 else if(y>=290&&y<322&&x>=30&&x<970)begin(lane(mod)+(x-30)/188,e);
 else if(y>=334&&y<508&&x>=30&&x<970){
 step=(x-30)*len()/940;
 if(y<480){draw=e.mods.isRightButtonDown()?2:1;mouseDrag(e);}}
 else if(y>=520&&y<556)fx.set(selected()+1,((x-20)/120)/7.f);
 else if(y>=565&&y<600){
 if(x>=768){int a=selected();for(int i=0;i<len();i++)for(int k=1;k<=3;k++)fx.set(cell(mod,i)+k,fx.v(a+k));}
 else if(x>=140&&x<764){int i=(x-140)/208;begin(selected()+(i?i+1:0),e);}
 }}
 void mouseDrag(const MouseEvent& e)override{
 if(source>=0)hover=e.y>=62&&e.y<221&&e.x>=20&&e.x<788?(e.x-20)/96:-1;
 if(drag>=0)fx.p[drag]->setValueNotifyingHost(sat(start-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?1200.f:180.f)));
 if(draw){
 step=jlimit(0,len()-1,(e.x-30)*len()/940);
 float u=draw==2?0:sat((477-e.y)/142.f);
 if(prev>=0&&prev!=step){
 int dir=prev<step?1:-1;
 for(int i=prev+dir;i!=step;i+=dir)fx.set(cell(mod,i),last+(u-last)*(i-prev)/(step-prev));}
 fx.set(cell(mod,step),u);prev=step;last=u;
 }}
 void mouseUp(const MouseEvent& e)override{
 if(drag>=0)fx.p[drag]->endChangeGesture();
 if(source>=0&&hover>=0)fx.set(route(source,hover),e.mods.isAltDown()?.25f:.75f);
 drag=source=hover=-1;draw=0;
 }
};
}
AudioProcessorEditor* Pulse::createEditor(){return new Panel(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Pulse();}
