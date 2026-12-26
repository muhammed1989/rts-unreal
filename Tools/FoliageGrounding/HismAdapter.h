#pragma once
#include "Scatter.h"
#include "CoreMinimal.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

// Include outside anonymous namespaces. Feed the existing Prairie47 batch.
// Never install a second HISM or mutate global scalability.
namespace SeuilGrass
{
inline Budget SelectBudget(int32 Quality)
{
    if(Quality<=0)return {0,0,0,0,0,0};
    return Preset(Quality==1?Tier::Medium:Quality==2?Tier::High:Tier::Epic);
}
inline void ApplyFade(UHierarchicalInstancedStaticMeshComponent& Group,Budget B)
{
    if(B.candidates>0)Group.SetCullDistances(B.fadeStart,B.fadeEnd);
}

template<class Prairie,class Surface,class Wear>
void FeedCell(Prairie& Batch,const Surface& Terrain,Budget B,int32 X,int32 Y,
              bool Edge,bool Pilot,Wear Exclusion)
{
    if(!Batch.Motte || B.candidates==0 || Batch.Densite<=0.f)return;
    const double Cover=FMath::Clamp(.5+FMath::PerlinNoise2D(FVector2D(X,Y)*.186),0.,1.);
    const auto Elevation=[&](double U,double V){return Terrain.SolVisuel(FVector2D(U,V));};
    const auto Mask=[&](double U,double V){return Exclusion(FVector2D(U,V));};
    Scatter(B,X,Y,Edge,Cover,4701u,Elevation,Mask,[&](Sample S){
        // Keep the density gate separate from the spatial seed. Never resample.
        const auto Key=Mix(uint32(FMath::RoundToInt(S.x))) ^ uint32(FMath::RoundToInt(S.y));
        if(Random(Key)>=Batch.Densite*(Pilot?.52:1.))return;
        if(S.z+2.5 < -46.)return;
        const double Height=S.height*(S.variant?1.:.77);
        Batch.Plants.Emplace(FRotator(0.,S.yaw,0.),FVector(S.x,S.y,S.z),
                             FVector(S.width,S.width,Height));
    });
}
}
