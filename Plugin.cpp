#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce;
namespace {
const char* lanes[]={"GATE","CUTOFF","DRIVE","PAN","REPEAT","ECHO"};
const char* knobs[]={"Morph","Swing","Glide","Resonance","Feedback","Depth","Mix","Trim"};
const char* names[]={"01   Bent Glass","02   Dub Receiver","03   Broken Relay","04   Soft Orbit","05   Trance Wire","06   Init"};
const char* patterns[][6]={
{"9700580090600704","8531643275432864","7000200050000600","5545645535557554","0000000000000000","0000400000500080"},
{"9200060007000020","6222283236232353","4000020003000060","5555575553555525","0000000000000000","0600090007000090"},
{"9506070290048058","8345763292457463","9203050180036042","5365827545168535","0000008900000099","0000400700026005"},
{"9987789987678999","3456787654323456","1234321012343210","5678987654321234","0000000000000000","2345654321234543"},
{"9900990090990090","8754854275649864","6600440060440080","5577553355775533","0000000000000000","0000200000400040"},
{"9999999999999999","9999999999999999","0000000000000000","5555555555555555","0000000000000000","0000000000000000"}};
struct Pulse: AudioProcessor{
 AudioParameterFloat* p[206];
 int count=0;
 std::atomic<int> patch{0};
 Engine engine;
 void add(String s,float value,int steps=0){
 auto* a=new AudioParameterFloat(ParameterID{s.removeCharacters(" "),1},s,NormalisableRange<float>(0,1,steps?1.f/steps:0.f),value);
 addParameter(a);p[count++]=a;
 }
 Pulse():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true)){
 float init[]={0,.25f,.2f,.25f,.52f,1,1,.75f};
 for(int i=0;i<8;i++)add(knobs[i],init[i]);
 for(auto s:lanes)add(String(s)+" Length",1,15);
 for(int b=0;b<2;b++)for(int l=0;l<6;l++)for(int i=0;i<16;i++)
 add(String(b?"B ":"A ")+lanes[l]+" "+String(i+1),value(0,b,l,i));
 }
 float value(int k,int b,int l,int i){
 int j=b?(i+(l==1?5:3))%16:i;
 int n=patterns[k][l][j]-48;
 if(b&&k!=5&&l==4&&(i==7||i==15))n=7;
 return l==3?n*.1f:n/9.f;
 }
 float v(int i)const{return p[i]->get();}
 void set(int i,float x){auto a=p[i];a->beginChangeGesture();a->setValueNotifyingHost(jlimit(0.f,1.f,x));a->endChangeGesture();}
 int len(int l)const{return 1+roundToInt(v(8+l)*15);}
 void load(int k){
 patch=k;
 float defaults[]={0,.24f,.2f,.25f,.52f,1,1,.75f};
 if(k==3)defaults[2]=.87f;
 if(k==1)defaults[4]=.78f;
 if(k==4)defaults[1]=0;
 for(int i=0;i<8;i++)set(i,defaults[i]);
 for(int l=0;l<6;l++){
 set(8+l,k==3&&l==1?12.f/15:1.f);
 for(int b=0;b<2;b++)for(int i=0;i<16;i++)set(14+b*96+l*16+i,value(k,b,l,i));}
 }
 const String getName()const override{return "dvd.pulse";}
 bool acceptsMidi()const override{return false;}
 bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 16;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& x)const override{return x.getMainInputChannelSet()==AudioChannelSet::stereo()&&x.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void getStateInformation(MemoryBlock& out)override{
 MemoryOutputStream s(out,false);s.writeInt(101);s.writeInt(patch.load());for(auto a:p)s.writeFloat(a->get());}
 void setStateInformation(const void* data,int n)override{
 MemoryInputStream s(data,n,false);if(n!=8+count*4||s.readInt()!=101)return;
 patch=jlimit(0,5,s.readInt());for(auto a:p){float x=s.readFloat();if(std::isfinite(x))a->setValueNotifyingHost(jlimit(0.f,1.f,x));}}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
 float params[206];
 void snapshot(){for(int i=0;i<206;i++)params[i]=v(i);}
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
 Pulse& fx;int bank=0,row=-1,drag=-1;float start=0;
 Colour paper{0xffe6e5df},ink{0xff202424},hot{0xfffa542c},mint{0xffa6efcb};
 Panel(Pulse& f):AudioProcessorEditor(f),fx(f){setSize(960,620);startTimerHz(30);}
 void timerCallback()override{repaint();}
 void paint(Graphics& g)override{
 auto box=[&](int x,int y,int w,int h,Colour c){g.setColour(c);g.fillRect(x,y,w,h);};
 auto label=[&](String s,int x,int y,int w,int h,int fs,Colour c,bool left=false){
 g.setColour(c);g.setFont(Font(FontOptions("Arial",float(fs),Font::bold)));g.drawText(s,x,y,w,h,left?Justification::centredLeft:Justification::centred);};
 g.fillAll(paper);
 label("dvd.pulse",24,10,200,44,37,ink,true);
 label("RHYTHMIC PROCESSOR    /    01",26,52,240,16,12,ink,true);
 box(286,20,338,44,ink);label("<",286,20,44,44,19,paper);label(names[fx.patch.load()],331,20,248,44,17,paper);label(">",580,20,44,44,19,paper);
 label("EDIT",656,20,48,44,12,ink);
 for(int b=0;b<2;b++){box(714+48*b,20,44,44,b==bank?hot:ink);label(b?"B":"A",714+48*b,20,44,44,17,Colours::white);}
 box(822,20,114,44,ink);label(bank?"COPY B > A":"COPY A > B",822,20,114,44,13,paper);
 box(20,86,920,378,ink);
 label("LANE",37,90,66,30,12,paper,true);label("LEN",105,90,46,30,12,paper);
 for(int i=0;i<16;i++)label(String(i+1).paddedLeft('0',2),160+i*48,90,44,30,13,i%4?paper:hot);
 for(int l=0;l<6;l++){
 int y=122+l*56;
 label(lanes[l],37,y,70,50,14,paper,true);
 box(110,y+10,36,30,Colour(0xff3d4341));label(String(fx.len(l)),110,y+10,36,30,15,mint);
 for(int i=0;i<16;i++){
 int x=160+i*48,j=14+96*bank+16*l+i;
 bool active=i<fx.len(l);
 box(x,y,44,50,Colour(i%4?0xff303634:0xff404644));
 int base=l==3?25:47,top=47-roundToInt(44*fx.v(j));
 box(x+3,y+jmin(base,top),38,1+std::abs(base-top),active?(l==0?hot:mint):Colours::darkgrey);
 float a=fx.v(j-bank*96),b=fx.v(j+(1-bank)*96);
 box(x+3,y+47-roundToInt(44*(a+fx.v(0)*(b-a))),38,2,active?paper:Colours::grey);
 if(i==fx.engine.cursor[l])box(x,y,44,3,Colours::yellow);
 }}
 for(int i=0;i<8;i++){
 int x=26+115*i;float u=fx.v(i);
 label(String(knobs[i]).toUpperCase(),x,474,100,23,13,ink);
 g.setColour(ink);g.fillEllipse(x+23.f,501.f,54.f,54.f);
 float angle=(u-.5f)*4.9f;
 g.setColour(i==0?hot:paper);g.drawLine(x+50,528,x+50+23*std::sin(angle),528-23*std::cos(angle),4);
 label(i==7?String((u-.75)*24.08,1)+" dB":String(roundToInt(u*100))+"%",x,556,100,23,14,ink);
 }
 box(24,584,912,1,ink);
 label("DRAW   drag across steps       /       RESET   right click       /       LENGTH   drag number       /       WHITE   morphed value",26,588,900,26,13,ink,true);
 }
 void mouseDown(const MouseEvent& e)override{
 int x=e.x,y=e.y;drag=row=-1;
 if(y>=20&&y<64){
 if(x>=286&&x<624)fx.load((fx.patch.load()+(x<331?5:1))%6);
 if(x>=714&&x<810)bank=(x-714)/48;
 if(x>=822&&x<936)for(int j=14;j<110;j++)fx.set(j+96*(1-bank),fx.v(j+96*bank));
 }
 if(y>=122&&y<458){
 int l=(y-122)/56;
 if(x>=160&&x<928)row=l;
 if(x>=105&&x<150)drag=8+l;
 }
 if(y>=474&&y<580&&x>=26&&x<946)drag=(x-26)/115;
 if(drag>=0){
 if(e.mods.isRightButtonDown()){fx.set(drag,fx.getParameters()[drag]->getDefaultValue());drag=-1;return;}
 start=fx.v(drag);fx.p[drag]->beginChangeGesture();}
 mouseDrag(e);
 }
 void mouseDrag(const MouseEvent& e)override{
 if(drag>=0)fx.p[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?700.f:130.f)));
 if(row>=0&&e.x>=160&&e.x<928){
 float u=(169+row*56-e.y)/44.f;
 fx.set(14+96*bank+16*row+(e.x-160)/48,e.mods.isRightButtonDown()?(row==3?.5f:0.f):u);}
 }
 void mouseUp(const MouseEvent&)override{if(drag>=0)fx.p[drag]->endChangeGesture();drag=row=-1;}
};
AudioProcessorEditor* Pulse::createEditor(){return new Panel(*this);}
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Pulse();}
