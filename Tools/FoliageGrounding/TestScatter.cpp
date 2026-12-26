#include "Scatter.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
using namespace SeuilGrass;

int main(int argc,char** argv){
    assert(argc>1);
    auto flat=[](double,double){return 0.;};
    auto reject=[](Sample){assert(false);};
    for(auto tier:{Tier::Medium,Tier::High,Tier::Epic}){
        const auto b=Preset(tier);
        assert(b.fadeEnd>b.fadeStart && b.fadeStart>=4900);
        Scatter(b,1,1,true,1.,42,flat,[](double,double){return .3;},reject);
        Scatter(b,1,1,true,1.,42,[](double,double){return -60.;},flat,reject);
        Scatter(b,1,1,true,1.,42,[](double x,double){return x*300.;},flat,reject);
    }
    for(int file=1;file<argc;++file){
        std::ifstream in(argv[file]);
        std::string line;
        std::getline(in,line);
        struct Tile {int type=1, z=0;};
        constexpr int W=112,H=84;
        std::vector<Tile> grid(W*H);
        int count=0;
        while(std::getline(in,line)){
            int x,y,kind,z;char comma;
            std::istringstream row(line);
            row>>x>>comma>>y>>comma>>kind>>comma>>z;
            assert(row && x>=0 && y>=0 && x<W && y<H);
            grid[x+y*W]={kind,z}; ++count;
        }
        assert(count==W*H);
        const auto ground=[&](double u,double v){
            int i=int(u)+W*int(v);
            double a=u-int(u),b=v-int(v);
            return (1-b)*((1-a)*grid[i].z+a*grid[i+1].z)
                  +b*((1-a)*grid[i+W].z+a*grid[i+W+1].z);
        };
        int n[3]={};
        for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
            int i=x+y*W;
            if(grid[i].type!=0)continue;
            bool forest=false;
            for(int d:{-1,1,-W,W})forest|=grid[i+d].type==4;
            std::vector<Sample> prev;
            for(int j:{0,1,2}){
                std::vector<Sample> now;
                auto add=[&](Sample s){
                    assert(std::abs(s.x/300.-x)<.5 && std::abs(s.y/300.-y)<.5);
                    assert(s.yaw>=0 && s.yaw<360 && s.width>.7 && s.width<1.25);
                    assert(s.variant==0 || s.variant==1);
                    assert(std::abs(s.z-ground(s.x/300.,s.y/300.)+2.5)<.001);
                    now.push_back(s);
                };
                Scatter(Preset(Tier(j)),x,y,forest,.5,42,ground,flat,add);
                assert(now.size()>=prev.size());
                for(size_t k=0;k<prev.size();k++){
                    auto a=now[k],b=prev[k];
                    assert(a.x==b.x && a.y==b.y && a.z==b.z && a.width==b.width &&
                           a.height==b.height && a.yaw==b.yaw && a.variant==b.variant);
                }
                n[j]+=int(now.size());
                prev=now;
            }
        }
        assert(n[0]>0 && n[0]<n[1] && n[1]<n[2]);
        std::printf("%s %d %d %d\n",argv[file],n[0],n[1],n[2]);
    }
}
