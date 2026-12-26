#include "HismAdapter.h"
namespace {
struct FTestBatch {
    UStaticMesh* Motte = nullptr;
    TArray<FTransform> Plants;
    float Densite = 1.f;
};
struct FTestGround {
    double SolVisuel(FVector2D)const{return 0.;}
};
}
void VerifyGrassAdapter(UHierarchicalInstancedStaticMeshComponent& Lot){
    FTestBatch Batch;
    const auto B=SeuilGrass::SelectBudget(2);
    SeuilGrass::FeedCell(Batch,FTestGround{},B,2,3,false,false,[](FVector2D){return .1f;});
    SeuilGrass::ApplyFade(Lot,B);
}
