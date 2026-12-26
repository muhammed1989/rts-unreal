#include "CoastFeed.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
using namespace SeuilGrass::Coast;
using SeuilGrass::Tier;

struct P { double X,Y; };
struct Lot { int X,Y,Taille; std::string Nom; };
struct Cell { int Key; };
struct Terrain { std::vector<Lot> Ilots; std::vector<Cell> Theodose; };
static double Cubic(double a,double b,double c,double d,double t){
    return b+.5*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(3*(b-c)+d-a)));
}
int main(){
    // Contract fixture only. In game, pass sampled mission points to HaulRoute.
    constexpr P controls[]={{91,17},{85,17},{78,13},{70,11},{62,13},{56,19},{56,24},{58,28},{59,30}};
    std::vector<P> route;
    for(int i=0;i<8;i++){
        auto a=controls[std::max(i-1,0)],b=controls[i],c=controls[i+1],d=controls[std::min(i+2,8)];
        for(int j=0;j<24;++j){
            double t=j/24.;
            route.push_back({300*(52+Cubic(a.X,b.X,c.X,d.X,t)),300*(5+Cubic(a.Y,b.Y,c.Y,d.Y,t))});
        }
    }
    route.push_back({111*300.,35*300.});
    Mask mask(500,375);
    assert(!mask.HaulRoute(std::vector<P>{}));
    assert(mask.HaulRoute(route,900.));
    auto clear=[&](XY p,double radius=0.){
        auto w=mask.At(p,radius,100.);
        assert(w.grass==0. && w.stone==0.);
    };
    for(size_t i=1;i<route.size();++i){
        auto a=route[i-1],b=route[i];
        double dx=b.X-a.X,dy=b.Y-a.Y,len=std::hypot(dx,dy);
        for(double r:{-1079.99,0.,1079.99})clear({(a.X+b.X)*.5+r*dy/len,(a.Y+b.Y)*.5-r*dx/len});
    }
    Mask isolated(224,168);
    isolated.Segment(Zone::Haul,{2400,6000},{8400,6000},540.);
    auto edge=[&](double d,double r=0.){return isolated.At({5500,6000+d},r,100.);};
    assert(edge(1155.,435.).haul<=180. && edge(1156.,435.).haul>180.);
    assert(edge(720.).grass==0. && edge(780.).stone==0.);
    assert(edge(845.).grass==1. && edge(905.).stone==1.);
    assert(edge(960.,240.).grass==0. && edge(1020.,240.).stone==0.);
    assert(edge(2300.,1650.).stone==0.); // centre in another bin
    for(int k=0;k<950;k++){
        assert(edge(k).grass<=edge(k+1).grass);
        assert(edge(k).stone<=edge(k+1).stone);
        assert(edge(k).track>=edge(k+1).track);
    }
    for(double d:{0.,17.,99.,430.,899.}){
        double r=std::remainder(d,Rails.spacing);
        assert(std::abs(r-std::remainder(d+Rails.length,Rails.spacing))<.0001);
    }
    for(auto dock:{route.front(),route.back()})for(int i=0;i<32;++i){
        double angle=i*3.141592653589793/16.;
        clear({dock.X+739.*std::cos(angle),dock.Y+739.*std::sin(angle)});
    }
    static_assert(Rails.width*.25==165. && Rails.spacing==78.);
    Terrain terrain;
    std::ifstream input("Content/Vallees/Quartiers.csv");
    std::string line;
    int docks=0,walls=0;
    while(std::getline(input,line)){
        std::istringstream row(line);
        int map,x,y,s;char comma;std::string name;
        if(!(row>>map>>comma>>x>>comma>>y>>comma>>s>>comma) || map!=3)continue;
        std::getline(row,name,',');
        x+=52;y+=21;
        if(name=="Quai"||name=="Ponton")++docks;
        else if(name=="Bastion"||name=="Seuil"||name=="Courtine"){
            if(x==94 && y>58 && y<87)continue;
            ++walls;
        }else continue;
        terrain.Ilots.push_back({x,y,s,name});
    }
    assert(docks>0 && walls>0);
    terrain.Theodose.push_back({20*500+20});
    mask.Structures(terrain,500);
    for(const auto& q:terrain.Ilots){
        clear({q.X*300.,q.Y*300.});
        clear({(q.X+q.Taille-.5)*300.+44.,q.Y*300.});
    }
    clear({6205.,6000.});
    clear({6400.,6000.},200.);
    mask.Plot(Zone::Dock,0,0,1); clear({100.,100.},0.);
    for(auto tier:{Tier::Medium,Tier::High,Tier::Epic}){
        auto b=Campaign(tier);
        constexpr int thresholds[]={5000,6100,7800};
        assert(b.grass.fadeStart==thresholds[int(tier)]);
        assert(SeuilGrass::Preset(tier).fadeStart==b.grass.fadeStart);
        assert(b.printEnd>b.printStart && b.printEnd<=b.grass.fadeStart && b.rockEnd>b.rockStart);
        assert(b.grass.maxFootprints>0 && b.density<=1.);
    }
    int counts[3]={};
    for(auto tier:{Tier::Medium,Tier::High,Tier::Epic}){
        for(int x=9;x<28;x++)for(int y=15;y<=25;y++)
            BankCell(isolated,Campaign(tier),x,y,false,.7,60.,80.,
                [](XY){return 200.;},[](XY p){return p.x>7200?.4:0.;},
                [&](SeuilGrass::Sample s){
                    assert(s.z==197.5 && s.x<=7200 && std::abs(s.y-6000)>780.);
                    ++counts[int(tier)];
                });
    }
    assert(counts[0]>0 && counts[0]<counts[1] && counts[1]<counts[2]);
    std::printf("bank %d %d %d\n",counts[0],counts[1],counts[2]);
    const XY remote{4200,1600};
    assert(mask.At(remote,0,-1).grass==0 && mask.At(remote,0,-1).stone==0);
    assert(mask.At(remote,0,45).grass>0 && mask.At(remote,0,45).grass<1);
    assert(mask.At(remote,0,100,.3).stone==0 && mask.At(remote,0,100,.3).grass==0);
    assert(mask.At(remote,0,100).grass==1 && mask.At(remote,0,100).damp==0);
    std::printf("PASS segments=%zu checks=%zu docks=%d walls=%d tiers=3\n",route.size()-1,3*(route.size()-1),docks,walls);
}
