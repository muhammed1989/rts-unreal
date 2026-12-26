#pragma once
#include "Scatter.h"
#include <algorithm>
#include <vector>

// Terrain-only. All positions, half widths, radii and distances are world cm.
namespace SeuilGrass::Coast
{
struct XY { double x,y; };
enum class Zone { Haul, Dock, Wall, Landing };
struct Margins { double grass,stone,feather; };
constexpr Margins Margin(Zone z){
    switch(z){
        case Zone::Haul: return {180,240,125};
        case Zone::Dock: return {45,90,80};
        case Zone::Wall: return {55,105,95};
        default: return {80,145,145};
    }
}
struct Contact { double width,length,depth,opacity,seconds,spacing; };
// Width and length are full extents. A zero lifetime means baked/static.
inline constexpr Contact Rails{660,780,24,.29,0,78};
inline constexpr Contact Hoof{23,31,10,.23,3.8,88};
inline constexpr Contact Ox{31,37,12,.29,5.2,110};
inline constexpr Contact Beach{850,1100,30,.25,0,0};
struct Limits {
    Budget grass;
    int rockStart,rockEnd,printStart,printEnd;
    double density,printInterval;
};
constexpr Limits Campaign(Tier t){
    switch(t){
        case Tier::Epic: return {{7,7800,11200,48,.72f,1.14f},10500,16000,5300,7300,.92,.16};
        case Tier::High: return {{5,6100,9000,28,.72f,1.14f},8500,13200,4000,6000,.72,.23};
        default: return {{3,5000,7100,12,.72f,1.14f},6800,10400,2900,4700,.45,.32};
    }
}
struct Weights { double grass,stone,damp,track; double wall=500.,haul=5000.; };
struct Primitive {
    Zone zone;
    XY a,b; // capsule endpoints or opposite corners of an axis-aligned box
    double half;
    bool box;
    double Gap(XY p)const{
        if(box){
            const double x=std::max({a.x-p.x,0.,p.x-b.x});
            const double y=std::max({a.y-p.y,0.,p.y-b.y});
            return std::sqrt(x*x+y*y);
        }
        const double x=b.x-a.x,y=b.y-a.y,n=x*x+y*y;
        double u=n>0?std::clamp(((p.x-a.x)*x+(p.y-a.y)*y)/n,0.,1.):0.;
        double dx=p.x-a.x-u*x,dy=p.y-a.y-u*y;
        return std::sqrt(dx*dx+dy*dy)-half;
    }
};

// One index per campaign. Long stretches are sampled only in nearby bins.
class Mask {
    static constexpr int Cell=1200;
    int cols,rows;
    std::vector<Primitive> shapes;
    std::vector<std::vector<size_t>> bins;
    static int Bin(double cm,int limit){
        return std::clamp(int(std::floor(cm/Cell)),0,limit-1);
    }
    void Add(Primitive q){
        const auto m=Margin(q.zone);
        const double pad=q.half+std::max(m.grass,m.stone)+m.feather;
        const int west=Bin(std::min(q.a.x,q.b.x)-pad,cols);
        const int east=Bin(std::max(q.a.x,q.b.x)+pad,cols);
        const int north=Bin(std::min(q.a.y,q.b.y)-pad,rows);
        const int south=Bin(std::max(q.a.y,q.b.y)+pad,rows);
        for(int y=north;y<=south;++y)for(int x=west;x<=east;++x)
            bins[size_t(x+y*cols)].push_back(shapes.size());
        shapes.push_back(q);
    }
public:
    Mask(int widthCells,int heightCells):
        cols(std::max(1,(widthCells+3)/4)),rows(std::max(1,(heightCells+3)/4)),bins(size_t(cols*rows)){}
    void Segment(Zone z,XY a,XY b,double halfWidth){
        Add({z,a,b,std::max(0.,halfWidth),false});
    }
    // Input is the map owner's sampled polyline in world XY, including both ends.
    template<class Points>
    bool HaulRoute(const Points& samples,double halfWidth=540.){
        XY start{},prev{};
        bool first=true,valid=false;
        for(const auto& point:samples){
            const XY p{double(point.X),double(point.Y)};
            if(first){start=p;first=false;}
            else if(p.x!=prev.x || p.y!=prev.y){
                Segment(Zone::Haul,prev,p,halfWidth);
                valid=true;
            }
            prev=p;
        }
        if(valid){
            Segment(Zone::Landing,start,start,halfWidth+120.);
            Segment(Zone::Landing,prev,prev,halfWidth+120.);
        }
        return valid;
    }
    void Plot(Zone z,int x,int y,int size){
        if(size>0)Add({z,{(x-.5)*300,(y-.5)*300},{(x+size-.5)*300,(y+size-.5)*300},0,true});
    }
    // FPaysage stores these plots in global cells already.
    template<class Landscape>
    void Structures(const Landscape& terrain,int stride){
        for(const auto& lot:terrain.Ilots){
            if(lot.Nom=="Quai" || lot.Nom=="Ponton")
                Plot(Zone::Dock,lot.X,lot.Y,lot.Taille);
            else if(lot.Nom=="Courtine" || lot.Nom=="Bastion" || lot.Nom=="Seuil")
                Plot(Zone::Wall,lot.X,lot.Y,lot.Taille);
        }
        if(stride>0)for(const auto& entry:terrain.Theodose)
            Plot(Zone::Wall,entry.Key%stride,entry.Key/stride,1);
    }
    // Returns acceptance weights. Never thin the hard exclusion with quality.
    Weights At(XY p,double radius,double heightAboveWater,double path=0.)const{
        radius=std::max(0.,radius);
        const double damp=1.-Smooth(0.,85.,heightAboveWater);
        const double track=Smooth(.04,.30,path);
        Weights w{Smooth(14.,74.,heightAboveWater)*(1.-track),
                  Smooth(2.,21.,heightAboveWater)*(1.-track),damp,track};
        const int west=Bin(p.x-radius,cols),east=Bin(p.x+radius,cols);
        const int north=Bin(p.y-radius,rows),south=Bin(p.y+radius,rows);
        for(int y=north;y<=south;++y)for(int x=west;x<=east;++x){
            for(size_t id:bins[size_t(x+y*cols)]){
                const auto& q=shapes[id];
                const auto m=Margin(q.zone);
                const double d=q.Gap(p);
                w.grass=std::min(w.grass,Smooth(m.grass,m.grass+m.feather,d-radius));
                w.stone=std::min(w.stone,Smooth(m.stone,m.stone+m.feather,d-radius));
                if(q.zone==Zone::Wall)w.wall=std::min(w.wall,d);
                if(q.zone==Zone::Haul || q.zone==Zone::Landing)
                    w.haul=std::min(w.haul,d-radius);
                if(q.zone==Zone::Haul || q.zone==Zone::Landing)
                    w.track=std::max(w.track,1.-Smooth(0.,m.feather,d));
            }
        }
        return w;
    }
};
}
