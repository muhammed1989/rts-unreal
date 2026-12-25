#pragma once
#include "CoreMinimal.h"
#include "Misc/App.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

// Un seul composant visuel par tir, sans collision ni intervention dans la simulation.
struct FImpactSiege
{
    static void Nuage(UWorld* Monde,FVector Position,bool Bouche)
    {
        if(!Monde || Monde->GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender())return;
        auto* Matiere=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/M_Relief.M_Relief"));
        if(!Matiere)return;
        FActorSpawnParameters Options;
        Options.ObjectFlags|=RF_Transient;
        AActor* Support=Monde->SpawnActor<AActor>(AActor::StaticClass(),Position,FRotator::ZeroRotator,Options);
        if(!Support)return;
        auto* M=NewObject<UProceduralMeshComponent>(Support);
        Support->SetRootComponent(M);
        M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(false);
        M->SetMaterial(0,Matiere);
        M->RegisterComponent();
        Support->SetActorLocation(Position);
        const double Debut=Monde->GetTimeSeconds();
        const double Duree=Bouche?.89:1.24;
        const int32 Graine=GetTypeHash(Position)^int32(Debut*41.);
        Support->SetLifeSpan(float(Duree+.08));

        auto Pas=[M,Support,Debut,Duree,Bouche,Graine]()
        {
            const double T=Support->GetWorld()->GetTimeSeconds()-Debut;
            if(T>=Duree){Support->Destroy();return;}
            // Réutiliser la séquence locale donne la même trajectoire à chaque éclat.
            FRandomStream Hasard(Graine);
            const int Fumee=Bouche?16:21,Total=Fumee+(Bouche?8:17);
            TArray<FVector> P,N;
            TArray<FLinearColor> C;
            TArray<int32> Faces;
            const bool Initial=M->GetNumSections()==0;
            P.Reserve(Total*12);N.Reserve(Total*12);C.Reserve(Total*12);
            if(Initial)Faces.Reserve(Total*60);
            constexpr double Phi=1.618034;
            static const FVector Points[]={{-1,Phi,0},{1,Phi,0},{-1,-Phi,0},{1,-Phi,0},
                {0,-1,Phi},{0,1,Phi},{0,-1,-Phi},{0,1,-Phi},{Phi,0,-1},{Phi,0,1},{-Phi,0,-1},{-Phi,0,1}};
            static constexpr int Indices[]={0,5,11,0,1,5,0,7,1,0,10,7,0,11,10,
                1,9,5,5,4,11,11,2,10,10,6,7,7,8,1,
                3,4,9,3,2,4,3,6,2,3,8,6,3,9,8,
                4,5,9,2,11,4,6,10,2,8,7,6,9,1,8};
            for(int I=0;I<Total;++I)
            {
                const bool Vapeur=I<Fumee;
                const double Fin=Duree*Hasard.FRandRange(.59f,1.f);
                const double U=FMath::Clamp(T/Fin,0.,1.);
                const double Angle=I*2.39996+Hasard.FRand()*.42;
                const FVector Rayon(FMath::Cos(Angle),FMath::Sin(Angle),0);
                FVector O;
                double R;
                FLinearColor Couleur;
                if(Vapeur)
                {
                    const double Expansion=FMath::Sqrt(U);
                    O=Rayon*(Hasard.FRandRange(38.f,150.f)*Expansion);
                    O.X+=Bouche?75.*Expansion:-75.*Expansion;
                    O.Y+=T*39.;
                    O.Z=Hasard.FRandRange(52.f,186.f)*U+Hasard.FRandRange(-24.f,34.f);
                    const double Gonfle=FMath::Min(1.,.31+U*4.);
                    R=Hasard.FRandRange(26.f,62.f)*Gonfle*(1.-U*U);
                    const FLinearColor Cendre=Bouche?FLinearColor(.44f,.42f,.38f):FLinearColor(.54f,.39f,.245f);
                    Couleur=Cendre*(Hasard.FRandRange(.51f,1.08f)*float(.70+.41*U));
                    if(Bouche && T<.13 && I<5)Couleur=FLinearColor(1.f,.39f,.038f);
                }
                else
                {
                    const double Vitesse=Hasard.FRandRange(148.f,435.f);
                    O=Rayon*(T*Vitesse);
                    O.X+=T*(Bouche?123.:-142.);
                    O.Z=T*(Hasard.FRandRange(83.f,363.f)-490.*T);
                    R=(Bouche?3.:Hasard.FRandRange(6.f,18.f))*(1.-U*U);
                    Couleur=Bouche?FLinearColor(1.f,.42f,.055f):FLinearColor(.41f,.28f,.17f)*Hasard.FRandRange(.41f,1.24f);
                }
                const FQuat Rotation(Rayon,Angle+T*(Vapeur?1.5:12.));
                for(FVector Sommet:Points)
                {
                    const FVector Normal=Rotation.RotateVector(Sommet*.525731);
                    if(!Vapeur)Sommet.Y*=.47;
                    P.Add(O+Rotation.RotateVector(Sommet*(R*.525731)));
                    N.Add(Normal);C.Add(Couleur);
                }
                if(Initial)for(int Id:Indices)Faces.Add(12*I+Id);
            }
            if(Initial)M->CreateMeshSection_LinearColor(0,P,Faces,N,{},C,{},false,false);
            else M->UpdateMeshSection_LinearColor(0,P,N,{},C,{},false);
        };
        Pas();
        FTimerHandle Timer;
        Monde->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Support,Pas),1.f/25.f,true);
    }
};
