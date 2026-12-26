#pragma once
#include "Silhouette.h"
#include "Materials/MaterialInstanceDynamic.h"

struct FPeau46 {
    UPoseableMeshComponent* Peau=nullptr;
    TArray<FTransform> Repos;
    TArray<FQuat> Parents;
    double Mort=0;
    UPoseableMeshComponent* Lier(AActor* A,const FString& Nom,FColor Camp){
        const FString Path=FString::Printf(TEXT("/Game/SeuilU2/Units46/%s/SkeletalMeshes/%s.%s"),*Nom,*Nom,*Nom);
        auto* Asset=LoadObject<USkeletalMesh>(nullptr,*Path);
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Units46/M_Peaux.M_Peaux"));
        if(!Asset || !Mat){UE_LOG(LogTemp,Error,TEXT("UNIT46 missing %s"),*Path);return nullptr;}
        Peau=NewObject<UPoseableMeshComponent>(A);
        Peau->SetupAttachment(A->GetRootComponent());
        Peau->SetCanEverAffectNavigation(false);
        Peau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Peau->SetSkinnedAssetAndUpdate(Asset);
        Peau->SetBoundsScale(1.35f);
        Peau->RegisterComponent();
        auto* Teinte=Peau->CreateDynamicMaterialInstance(0,Mat);
        if(Teinte)Teinte->SetVectorParameterValue(TEXT("Livree"),FLinearColor::FromSRGBColor(Camp)*.15f+FLinearColor(.028f,.021f,.015f,0));
        else UE_LOG(LogTemp,Error,TEXT("UNIT46 material %s"),*Nom);
        const auto& S=Asset->GetRefSkeleton();
        Repos=S.GetRefBonePose();
        Parents.Add(FQuat::Identity);
        for(int i=1;i<Repos.Num();i++){
            int p=S.GetParentIndex(i);
            Parents.Add(Parents[p]*Repos[p].GetRotation());
        }
        static TSet<FString> Vus;
        if(!Vus.Contains(Nom)){
            Vus.Add(Nom);
            UE_LOG(LogTemp,Display,TEXT("UNIT46 %s bones=%d material=%s"),*Nom,Repos.Num(),*GetNameSafe(Peau->GetMaterial(0)));
        }
        return Peau;
    }
    void Plier(FName Nom,double Angle,double Lacet=0){
        int i=Peau->GetBoneIndex(Nom);
        if(i<=0)return;
        auto Q=FRotator(0,Lacet,Angle).Quaternion();
        Peau->BoneSpaceTransforms[i].SetRotation((Parents[i].Inverse()*Q*Parents[i]*Repos[i].GetRotation()).GetNormalized());
    }
    void Allure(double Phase,double M,double T,double Charge,bool Laine){
        if(!Peau || !Peau->BoneSpaceTransforms.Num())return;
        const double Onde=FMath::Sin(Phase*2)*M;
        Plier("neckH",4*Onde+2*FMath::Sin(T*2)+Charge*12);
        Plier("headH",3*Onde+3*FMath::Sin(T*1.6),4*FMath::Sin(T));
        if(!Laine){
            Plier("mane",7*Onde);
            Plier("tail",M*19,12*FMath::Sin(T*3));
            Plier("brush",9*Onde,18*FMath::Sin(T*3-.7));
            Plier("chest",5*Onde+13*Charge);
            Plier("upperarm_r",38*Charge);
        }
        for(int i=0;i<4;i++){
            double A=Phase+(Laine?((i==0||i==3)?PI:0.):(i>=2?PI:0.)+.75*(i%2));
            double Pas=M*FMath::Sin(A)*(Laine?20:31),Flex=M*FMath::Max(0.,FMath::Cos(A))*(i<2?44:-30);
            Plier(*FString::Printf(TEXT("leg%d"),i),Pas-.48*Flex);
            Plier(*FString::Printf(TEXT("shin%d"),i),Flex);
            Plier(*FString::Printf(TEXT("hoof%d"),i),-Pas-.52*Flex);
        }
        Peau->MarkRefreshTransformDirty();
    }
    // Le fusil et ses deux prises suivent le thorax de la pose source.
    void Epauler(double Aim,double Kick){
        if(!Peau || !Peau->BoneSpaceTransforms.Num())return;
        Plier("spine",5*Aim-6*Kick,-41*Aim);
        Plier("chest",12*Aim-5*Kick,-22*Aim);
        Plier("head",-12*Aim,56*Aim);
        Peau->MarkRefreshTransformDirty();
    }
    bool Chute(double Dt){
        if(!Peau || Mort>=2.6)return false;
        Mort+=Dt;
        double F=FMath::SmoothStep(0.,.75,Mort);
        Plier("spine",23*F);Plier("head",28*F);
        Peau->SetRelativeLocationAndRotation(FVector(0,0,(Peau->GetBoneIndex("body")>0?36:20)*F-180*FMath::Max(0.,Mort-1.9)),FRotator(88*F,0,0));
        Peau->MarkRefreshTransformDirty();
        return true;
    }
};
