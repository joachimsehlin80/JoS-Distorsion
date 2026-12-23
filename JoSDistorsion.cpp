#include "JoSDistorsion.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"
JoSDistorsion::JoSDistorsion(const InstanceInfo& info):Plugin(info,MakeConfig(kNumParams,5)) {
 GetParam(kMode)->InitEnum("Mode",0,3,"","Hard","Soft","Warp");
 GetParam(kMono)->InitBool("Mono Mode",false);
 GetParam(kDrive)->InitDouble("Drive",12,0,60,.1,"dB");
 GetParam(kThreshold)->InitDouble("Threshold",-6,-20,0,.1,"dB");
 GetParam(kPre)->InitDouble("Pre Shape",50,0,100,.1,"%");
 GetParam(kBias)->InitDouble("DC Bias",50,0,100,.1,"%");
 GetParam(kCut)->InitDouble("High Cut",12000,500,20000,1,"Hz",0,"",IParam::ShapePowCurve(3.));
 GetParam(kOutput)->InitDouble("Output",50,0,100,.1,"%");
 GetParam(kMix)->InitDouble("Mix",100,0,100,.1,"%");
 MakePreset("Init",0.,0.,12.,-6.,50.,50.,12000.,50.,100.);
 MakePreset("Warm Tube",1.,0.,8.,-6.,50.,50.,8500.,70.,65.);
 MakePreset("Hard Edge",0.,0.,26.,-6.,50.,50.,15000.,45.,100.);
 MakePreset("Vintage Crunch",1.,0.,19.,-6.,50.,62.5,5500.,56.,100.);
 MakePreset("Warp Fold",2.,0.,18.,-9.,50.,50.,12000.,65.,100.);
#if IPLUG_EDITOR
 mMakeGraphicsFunc=[&](){return MakeGraphics(*this,PLUG_WIDTH,PLUG_HEIGHT,PLUG_FPS,GetScaleForScreen(PLUG_WIDTH,PLUG_HEIGHT));};
 mLayoutFunc=[&](IGraphics* g){
 g->AttachPanelBackground(IColor(255,43,33,26));
 g->LoadFont("Roboto-Regular",ROBOTO_FN);
 g->AttachControl(new ITextControl(IRECT(0,12,780,65),"JoS Distorsion",IText(36,IColor(255,230,197,140),"Roboto-Regular")));
 g->AttachControl(new ITextControl(IRECT(0,65,780,95),"ANALOG HARMONIC PROCESSOR",IText(15,IColor(255,190,158,110),"Roboto-Regular")));
 for(int i=0;i<9;i++){int col=i%5,row=i/5; IRECT r(15+col*154,110+row*155,155+col*154,250+row*155);g->AttachControl(new IVKnobControl(r,i,GetParam(i)->GetName()));}
 g->AttachControl(new IVPresetManagerControl(IRECT(20,430,760,475)));
 };
#endif
}
#if IPLUG_DSP
void JoSDistorsion::OnReset(){sr=GetSampleRate();for(int i=0;i<9;i++)s[i]=GetParam(i)->Value();for(int c=0;c<2;c++){shelf[c]={};lp[c]={};dx[c]=dy[c]=0;}}
void JoSDistorsion::ProcessBlock(sample** inputs,sample** outputs,int nFrames){
 double target[9];for(int j=0;j<9;j++)target[j]=GetParam(j)->Value();double smooth=1-std::exp(-1/(.01*sr));
 int ni=NInChansConnected(),no=NOutChansConnected();
 for(int i=0;i<nFrames;i++){
 double x[2]={ni>0?double(inputs[0][i]):0.,ni>1?double(inputs[1][i]):(ni>0?double(inputs[0][i]):0.)};
 for(int j=2;j<9;j++)s[j]+=smooth*(target[j]-s[j]);
 double g=std::pow(10.,s[kDrive]/20.),t=std::pow(10.,s[kThreshold]/20.),A=std::pow(10.,(s[kPre]-50)*.24/40.),biasv=(s[kBias]-50)*.01,w=s[kMix]*.01,o=s[kOutput]*.01;
 double f=std::min(s[kCut],sr*.45),q=6.283185307179586*std::min(2500.,sr*.45)/sr,cs=std::cos(q),alpha=std::sin(q)*.70710678118,B=2*std::sqrt(A)*alpha;
 double a0=(A+1)-(A-1)*cs+B;
 double sb0=A*((A+1)+(A-1)*cs+B)/a0,sb1=-2*A*((A-1)+(A+1)*cs)/a0,sb2=A*((A+1)+(A-1)*cs-B)/a0,sa1=2*((A-1)-(A+1)*cs)/a0,sa2=((A+1)-(A-1)*cs-B)/a0;
 q=6.283185307179586*f/sr;cs=std::cos(q);alpha=std::sin(q)*.70710678118;a0=1+alpha;
 double l0=(1-cs)*.5/a0,l1=(1-cs)/a0,la1=-2*cs/a0,la2=(1-alpha)/a0;
 int m=int(target[kMode]+.5);bool mon=target[kMono]>.5;
 for(int c=0;c<std::min(no,2);c++){double v=shelf[c].run(mon?(x[0]+x[1])*.5:x[c],sb0,sb1,sb2,sa1,sa2)*g+biasv;
 double y=m==0?std::max(-t,std::min(t,v)):m==1?t*std::tanh(v/t):t*std::sin(v/t*1.5707963267948966);
 double d=y-dx[c]+.995*dy[c];dx[c]=y;dy[c]=d;
 double wet=lp[c].run(d,l0,l1,l0,la1,la2)*o;outputs[c][i]=sample((1-w)*x[c]+w*wet);}
 }
}
#endif
