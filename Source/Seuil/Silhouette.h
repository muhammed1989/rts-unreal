#pragma once
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

// Les axes des os Blender varient. Ramener chaque rotation de l'espace
// du personnage dans le repère du parent en pose de référence.
struct FSilhouette
{
    UPoseableMeshComponent* Peau=nullptr;
    struct FJoint { int32 Index; FQuat Parent,Repos; };
    TArray<FJoint> Os;
    FVector Bassin;
    bool Mousquet=false;
    double Visee=0,Recul=0;
    FJoint Poignets[2];
    USceneComponent* Arme=nullptr;
    double Impact=0,TempsRepos=0,Accroupi=0;
    void Lier(UPoseableMeshComponent* Mesh,USkeletalMesh* Asset)
    {
        const auto& S=Asset->GetRefSkeleton();
        TArray<FTransform> Monde=S.GetRefBonePose();
        for(int i=1;i<Monde.Num();++i) Monde[i]*=Monde[S.GetParentIndex(i)];
        for(const TCHAR* Nom:{TEXT("pelvis"),TEXT("chest"),TEXT("head"),TEXT("spine"),
            TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("upperarm_l"),TEXT("lowerarm_l"),
            TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("upperarm_r"),TEXT("lowerarm_r")})
        {
            int32 i=S.FindBoneIndex(Nom);
            if(i<=0){UE_LOG(LogTemp,Error,TEXT("RTS_NO_BONE %s"),Nom);return;}
            Os.Add({i,Monde[S.GetParentIndex(i)].GetRotation(),S.GetRefBonePose()[i].GetRotation()});
        }
        Bassin=S.GetRefBonePose()[Os[0].Index].GetLocation();
        for(int K=0;K<2;++K){
            int I=S.FindBoneIndex(K?TEXT("hand_r"):TEXT("hand_l"));
            if(I>0)Poignets[K]={I,Monde[S.GetParentIndex(I)].GetRotation(),S.GetRefBonePose()[I].GetRotation()};
        }
        Peau=Mesh;
        static TSet<FName> Lus;
        if(!Lus.Contains(Asset->GetFName()))
        {
            Lus.Add(Asset->GetFName());
            UE_LOG(LogTemp,Display,TEXT("RTS_SKIN %s bones=%d head=%s foot=%s"),*Asset->GetName(),Monde.Num(),
                *Monde[Os[2].Index].GetLocation().ToString(),*Monde[Os[6].Index].GetLocation().ToString());
        }
    }
    void Animer(const FVector& C,double ButImpact,bool Civil,double Dt,bool RecolteBasse=false)
    {
        auto& Pose=Peau->BoneSpaceTransforms;
        if(!Pose.Num())return;
        auto Tourner=[&](int i,double Flexion,double Torsion=0.,double Lateral=0.)
        {
            const auto& J=Os[i];
            const FQuat Q=FRotator(-Lateral,Torsion,-Flexion).Quaternion();
            Pose[J.Index].SetRotation(J.Parent.Inverse()*Q*J.Parent*J.Repos);
        };
        double s=FMath::Sin(C.X),c=FMath::Cos(C.X),m=C.Y;
        TempsRepos+=Dt;
        const double Veille=FMath::Sin(TempsRepos*1.16+Os[0].Index+C.X*.18)*(1-m)*(1-C.Z);
        double Outil=Civil?C.Z*(1-m):0, Levee=Outil*(.5+.5*s);
        Impact=FMath::FInterpTo(Impact,ButImpact,Dt,13.);
        const double Choc=Impact;
        double Frappe=Choc*(1-Choc)*4;
        Pose[Os[0].Index].SetTranslation(Bassin+Os[0].Parent.UnrotateVector(FVector(1.7*c*m,0,-6.8*s*s*m-1.6*Outil)));
        Tourner(0,0,6*s*m,2*c*m);
        Tourner(1,-3*m-8*Frappe,-13*s*m+17*Levee-15*Frappe);
        Tourner(2,3*m+7*Levee+2*c*(1-m),6*s*m+4*c*(1-m)+Veille*10,Veille*2.7);
        Tourner(3,1.4*s*(1-m)-21*(Outil-Levee),-7*Outil,3*Levee+Veille*1.7);
        for(int k=0;k<2;++k)
        {
            int j=4+5*k;
            double Sens=k?-1:1, Pas=Sens*s*m;
            // Pied arrière relevé en phase de retour, appui plus long sous le bassin.
            double Retour=FMath::Max(0.,Sens*c);
            double Genou=m*(4+(Civil?42:54)*Retour*Retour);
            Tourner(j,28*Pas+.50*Genou);
            Tourner(j+1,-Genou);
            Tourner(j+2,-24*Pas+.48*Genou-6*m*Retour);
            double Bras=k?60*Levee+28*Frappe-14*Choc:10*Frappe+12*Outil;
            if(!Civil)Bras+=k?8*m:-5*m;
            Tourner(j+3,Bras-(Civil?17:9)*Pas+2*c*(1-m),0,Sens*2*s);
            Tourner(j+4,(k?25*Levee-22*Frappe+3*s:4*c+7*m)+(Civil?0:8*m+3*Pas));
        }
        Accroupi=FMath::FInterpConstantTo(Accroupi,RecolteBasse?1.:0.,Dt,RecolteBasse?2.7:4.);
        if(Accroupi>0){
            // Genou droit posé, pied gauche en appui. Le bassin descend avec la flexion.
            const double A=Accroupi;
            auto Incliner=[&](int J,double F,double T=0.,double L=0.){
                const FQuat Debut=Pose[Os[J].Index].GetRotation();
                Tourner(J,F,T,L);
                auto& Art=Pose[Os[J].Index];
                Art.SetRotation(FQuat::Slerp(Debut,Art.GetRotation(),A));
            };
            Pose[Os[0].Index].SetTranslation(Bassin+Os[0].Parent.UnrotateVector(FVector(0,-6*A,-42*A)));
            Incliner(0,0);
            Incliner(4,86,0,14);Incliner(5,-88);Incliner(6,2);
            Incliner(9,-6,0,-8);Incliner(10,-82);Incliner(11,37);
            Incliner(3,-27-5*s,4*c);Incliner(1,-12,8*s);Incliner(2,12,-4*s);
            Incliner(7,15+10*s,0,5);Incliner(8,21-13*s);
            Incliner(12,21-14*s,0,-6);Incliner(13,16+18*s);
        }
        if(Mousquet){
            // Le fusil et les deux prises suivent une transformation commune dans le repère du thorax.
            Tourner(1,-2*m,18.*Visee,0);
            Tourner(2,3*m,-18.*Visee,Veille*2.7);
            const FVector Canon(.77,.155,.619),Pivot(-13.1,23.6,107.6);
            const FQuat Lever=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Canon.GetSafeNormal(),FVector(.33,1,.028+.09*Recul).GetSafeNormal()),Visee);
            auto Deplacer=[&](FVector Point){
                return Pivot+Lever.RotateVector(Point-Pivot)+FVector(8.,-10.-3.*Recul,27.)*Visee;
            };
            for(int K=0;K<2;++K){
                const int J=K?12:7;
                const double S=K?-1.:1.;
                const FVector Epaule(S*19,.2,139.5),Coude(S*25.3,4.6,K?114.5:117.4);
                const FVector Main=Pivot+Canon.GetSafeNormal()*(K?0.:37.2)+FVector(S*4.4,-4.5,-3.2);
                const FVector Cible=Deplacer(Main);
                const FVector Axe=(Cible-Epaule).GetSafeNormal();
                const double L=(Cible-Epaule).Size(),A=(Coude-Epaule).Size(),B=(Main-Coude).Size();
                const double X=(L*L+A*A-B*B)/(2*L);
                const FVector Plan=FVector::VectorPlaneProject(Coude-Epaule,Axe).GetSafeNormal();
                const FVector Pli=Epaule+Axe*X+Plan*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
                auto Placer=[&](const FJoint& Art,const FQuat& Q){
                    Pose[Art.Index].SetRotation((Art.Parent.Inverse()*Q*Art.Parent*Art.Repos).GetNormalized());
                };
                const FQuat Bras=FQuat::FindBetweenVectors(Coude-Epaule,Pli-Epaule);
                const FQuat Avant=FQuat::FindBetweenVectors(Main-Coude,Cible-Pli);
                Placer(Os[J],Bras);
                Placer(Os[J+1],Bras.Inverse()*Avant);
                Placer(Poignets[K],Avant.Inverse()*Lever);
            }
        }
        Peau->MarkRefreshTransformDirty();
    }
};

