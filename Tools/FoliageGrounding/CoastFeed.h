#pragma once
#include "Coast.h"

namespace SeuilGrass::Coast
{
// A separate campaign call site, replacing the generic FeedCell for dry land.
// Ground(XY in cm) returns terrain Z. Path(XY in cm) returns wear in [0,1].
// radiusCm encloses the largest tuft including its maximum scale and wind.
// Keep hard exclusions and optical thinning independent of the RNG for gameplay.
template<class Elevation,class Wear,class Emit>
void BankCell(const Mask& zones,Limits limits,int x,int y,bool edge,double cover,
              double radiusCm,double waterZ,Elevation ground,Wear path,Emit emit)
{
    if(limits.grass.candidates<=0 || limits.density<=0.)return;
    const auto z=[&](double u,double v){return ground(XY{300.*u,300.*v});};
    // Scatter's ordinary sea level is -60 cm. Normalize only for its tests.
    const auto normalized=[&](double u,double v){return z(u,v)-waterZ-60.;};
    Scatter(limits.grass,x,y,edge,std::clamp(cover,0.,1.),4701u,normalized,
        [](double,double){return 0.;},[&](Sample s){
            s.z+=waterZ+60.;
            const XY p{s.x,s.y};
            const double above=s.z+2.5-waterZ;
            const double keep=zones.At(p,radiusCm,above,path(p)).grass*limits.density;
            const uint32_t key=Mix(uint32_t(std::lround(s.x)))^uint32_t(std::lround(s.y));
            if(Random(key)<keep)emit(s);
        });
}
}
