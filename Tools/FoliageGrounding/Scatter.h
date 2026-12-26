#pragma once
#include <cmath>
#include <cstdint>

// Independent of UE and of the simulation RNG. One tile is 3 m x 3 m.
namespace SeuilGrass
{
enum class Tier { Medium, High, Epic };
struct Budget {
    int candidates, fadeStart, fadeEnd, maxFootprints;
    float minScale, maxScale;
};
constexpr Budget Preset(Tier level)
{
    switch(level){
        case Tier::Epic: return {9, 7800, 11200, 96, .72f, 1.24f};
        case Tier::High: return {6, 6100, 9000, 48, .72f, 1.24f};
        default:         return {3, 5000, 7100, 24, .72f, 1.24f};
    }
}
inline uint32_t Mix(uint32_t h)
{
    h ^= h >> 16; h *= 0x7feb352du;
    h ^= h >> 15; h *= 0x846ca68bu;
    return h ^ (h >> 16);
}
inline double Random(uint32_t h){ return (Mix(h)>>8)*(1./16777216.); }
inline double Smooth(double a,double b,double v)
{
    if(v<=a)return 0.;
    if(v>=b)return 1.;
    const double t=(v-a)/(b-a);
    return t*t*(3.-2.*t);
}
struct Sample {
    double x,y,z,yaw,width,height;
    int variant;
};
// Coordinates passed to terrain callbacks in grid units. Output in cm.
// Each prefix of three candidates covers all three rows and columns.
template<class Elevation,class Wear,class Emit>
void Scatter(Budget b,int x,int y,bool edge,double cover,uint32_t seed,
             Elevation elevation,Wear wear,Emit emit)
{
    constexpr int order[]={0,5,7, 2,4,6, 1,3,8};
    const uint32_t tile=Mix(seed ^ Mix(uint32_t(x)) ^ (uint32_t(y)*0x9e3779b9u));
    const double density=(edge?.89:.48)+.35*cover;
    for(int k=0;k<b.candidates;++k){
        const uint32_t key=Mix(tile+uint32_t(k)*0x85ebca6bu);
        int i=order[k]%3, j=order[k]/3;
        if(tile&1)i=2-i;
        if(tile&2)j=2-j;
        const double u=x+(i-1+(Random(key)-.5)*.81)/3.;
        const double v=y+(j-1+(Random(key+1)-.5)*.81)/3.;
        const double h=elevation(u,v);
        if(h < -49. || Random(key+2)>=density*(1.-Smooth(.04,.30,wear(u,v))))continue;
        // Central difference across 60 cm. Reject slopes above ~24 degrees.
        const double dx=elevation(u+.1,v)-elevation(u-.1,v);
        const double dy=elevation(u,v+.1)-elevation(u,v-.1);
        if(dx*dx+dy*dy>27.*27.)continue;
        const double scale=b.minScale+(b.maxScale-b.minScale)*Random(key+3);
        emit(Sample{u*300.,v*300.,h-2.5,360.*Random(key+4),scale,
             scale*(.78+.36*Random(key+5)),Random(key+6)<(edge?.40:.17)?1:0});
    }
}
}
