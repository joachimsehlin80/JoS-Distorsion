#pragma once
#include "IPlug_include_in_plug_hdr.h"
#include <cmath>
#include <algorithm>
using namespace iplug;
using namespace igraphics;
enum Params { kMode,kMono,kDrive,kThreshold,kPre,kBias,kCut,kOutput,kMix,kNumParams };
class JoSDistorsion final : public Plugin {
public:
 JoSDistorsion(const InstanceInfo& info);
#if IPLUG_DSP
 void ProcessBlock(sample** inputs,sample** outputs,int nFrames) override;
 void OnReset() override;
#endif
private:
 struct Biquad { double z1=0,z2=0; double run(double x,double b0,double b1,double b2,double a1,double a2){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;} };
 Biquad shelf[2],lp[2]; double dx[2]{},dy[2]{},s[9]{}; double sr=44100;
};
