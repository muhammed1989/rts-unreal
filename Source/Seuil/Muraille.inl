#include "Misc/PackageName.h"
// Un acteur par section destructible, axes locaux X vers la ville, Y le long du mur.
AActor* FPaysage::ConstruireMur(UWorld* Monde,int32 I) const
{
    const FLigne& L=Theodose.FindChecked(I);
    FGeometrie G;
    FByzance B{G,FVector::ZeroVector};
    FRandomStream R(I*37);
    const int X=I%Largeur,Y=I/Largeur;
    const bool T=L.Tour, A=L.Avant;
    const double H=(A?385.:740.)+(T?(A?185.:310.):0);
    const double Ep=T?(A?410.:566.):(A?176.:272.);
    const double Long=T?(A?417.:485.):310.;
    const double Centre=T?-(Ep-(A?176.:272.))*.39:0;
    const double Face=Centre-Ep/2;
    const FLinearColor Pierre(.57f,.495f,.407f),Brique(.35f,.143f,.088f),Joint(.305f,.247f,.184f),Noir(.043f,.029f,.019f);
    auto Bloc=[&](double U,double V,double Z,double D,double W,double Haut,FLinearColor C){
        B.Blocage(U,V,Z,D,W,Haut,C);
    };
    Bloc(Centre,0,-280,Ep,Long,H+280,Joint);
    Bloc(Centre,0,-185,Ep+28,Long+2,235,Pierre*.63f);
    // Appareil en pierre et assises de briques. Les joints restent visibles de près.
    for(int F=0;F<(T?4:2);F++){
        const double Cote=F==0?Face:F==1?Centre+Ep*.5:F==2?-Long*.5:Long*.5;
        const double Demi=(F<2?Long:Ep)*.5;
        auto Parement=[&](double V,double Z,double W,double Haut,FLinearColor C,double D){
            if(F<2)Bloc(Cote,V,Z,D,W,Haut,C);
            else Bloc(Centre+V,Cote,Z,W,D,Haut,C);
        };
        for(double Z=-58;Z<H;Z+=132){
            for(int J=0;J<3;++J){
                double P=Z+J*34;
                if(P>=H)break;
                for(double V=-Demi;V<Demi-2;){
                    const double W=FMath::Min(Demi-V,double(R.RandRange(48,99)));
                    Parement(V+W*.5,P,W-1.6,FMath::Min(32.,H-P),Pierre*R.FRandRange(.70f,1.12f),R.FRandRange(5.f,9.f));
                    V+=W;
                }
            }
            for(int J=0;J<3;J++){
                const double P=Z+102+10*J;
                if(P<H)Parement(0,P,Demi*2,FMath::Min(8.,H-P),Brique*R.FRandRange(.79f,1.13f),11);
            }
        }
        if(T || F==0){
            for(int K=-1;K<=1;++K){
                Parement(K*Demi*.57,H-108,23,67,Noir,13);
                Parement(K*Demi*.57,H-113,37,8,Pierre,17);
                Parement(K*Demi*.57,H-42,37,9,Pierre,17);
            }
        }
    }
    Bloc(Centre,0,H-15,Ep+20,Long+3,18,Pierre);
    Bloc(Centre,0,H+3,Ep,Long,5,Joint);
    auto Merlon=[&](double U,double V,bool Retour){
        Bloc(U,V,H+5,Retour?54:42,Retour?42:54,64,Pierre*.91f);
        Bloc(U,V,H+69,Retour?60:47,Retour?47:60,10,Brique);
    };
    for(int S:{-1,1}){
        const double U=Centre+S*(Ep*.5-21);
        Bloc(U,0,H,40,Long,33,Pierre);
        const int N=T?5:3;
        for(int J=0;J<N;++J)Merlon(U,Long*((J+.5)/N-.5),false);
        if(T){
            Bloc(Centre,S*(Long*.5-21),H,Ep,40,33,Pierre);
            for(int J=-1;J<=1;++J)Merlon(Centre+J*Ep*.22,S*(Long*.5-21),true);
        }
    }
    if(L.Porte){
        Bloc(Face-10,0,-65,17,192,253,Noir);
        for(int J=-5;J<=5;J++){
            double V=J*15.;
            Bloc(Face-21,V,-45,10,14,205+FMath::Sqrt(85*85-V*V),FLinearColor(.19f,.074f,.032f));
        }
        for(int S:{-1,1})Bloc(Face-19,104*S,-45,46,36,207,Pierre);
        for(int J=0;J<15;++J){
            const double Q=(J+.5)*PI/15.;
            Bloc(Face-21,104*FMath::Cos(Q),148+104*FMath::Sin(Q),50,24,31,J%2?Pierre:Brique);
        }
        for(int Z:{58,137})Bloc(Face-30,0,Z,7,171,11,Noir);
    }
    // Raccord des extrémités, en conservant les tours d'équerre.
    auto Voisin=[&](int Sens){
        for(int D:{0,-1,1}){
            const int Q=I+Sens*Largeur+D;
            const auto* V=Theodose.Find(Q);
            if(V && V->Avant==A)return D;
        }
        return 0;
    };
    const int Avant=Voisin(-1),Apres=Voisin(1);
    for(FVector& V:G.Sommets){
        if(!T)V.X+=(V.Y<0?Avant:Apres)*FMath::Abs(V.Y);
        G.UV0.Add(FVector2D(V.X+.46*V.Z,V.Y-.73*V.Z)/315.);
    }
    for(int J=0;J<G.Triangles.Num();J+=3){
        const int P=G.Triangles[J],Q=G.Triangles[J+1],S=G.Triangles[J+2];
        G.Normales[P]=G.Normales[Q]=G.Normales[S]=FVector::CrossProduct(G.Sommets[S]-G.Sommets[P],G.Sommets[Q]-G.Sommets[P]).GetSafeNormal();
    }
    AActor* Acteur=Monde->SpawnActor<AActor>();
    auto* Composant=NewObject<UProceduralMeshComponent>(Acteur);
    Acteur->SetRootComponent(Composant);
    Composant->SetMobility(EComponentMobility::Movable);
    Composant->SetCanEverAffectNavigation(false);
    Composant->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Composant->RegisterComponent();
    Acteur->SetActorLocation(FVector(X*Pas,Y*Pas,AltitudeVisuelle({double(X),double(Y)})));
    // Le sommet du merlon est à H + 79 cm au-dessus du pivot du tronçon.
    if(!FParse::Param(FCommandLine::Get(),TEXT("SansHauteurs54"))){
        const double Cible54=T?(A?1800.:2120.):(A?1000.:1340.);
        Acteur->SetActorScale3D(FVector(1.,1.,Cible54/(H+79.)));
        if(FParse::Param(FCommandLine::Get(),TEXT("EssaiRTS")))
            UE_LOG(LogTemp,Display,TEXT("HAUTEUR54 terre avant=%d tour=%d sommet=%.1f"),int(A),int(T),(H+79.)*Acteur->GetActorScale3D().Z);
    }
    UMaterialInterface* Pierre54=nullptr;
    if(!FParse::Param(FCommandLine::Get(),TEXT("SansFacades54"))){
        const TCHAR* Chemin54=TEXT("/Game/SeuilU2/Facades54/M_Enceinte.M_Enceinte");
        Pierre54=FindObject<UMaterialInterface>(nullptr,Chemin54);
        if(!Pierre54 && FPackageName::DoesPackageExist(TEXT("/Game/SeuilU2/Facades54/M_Enceinte")))
            Pierre54=LoadObject<UMaterialInterface>(nullptr,Chemin54);
    }
    if(!Pierre54)Pierre54=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Atelier/M_Prairie.M_Prairie"));
    G.Envoyer(*Composant,0,Pierre54,false);
    return Acteur;
}
