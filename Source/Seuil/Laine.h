#pragma once
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMeshActor.h"

// Petites géométries partagées par le berger, le troupeau et le moulin.
struct FLaine {
    TArray<FVector> V,N;
    TArray<int32> T;
    TArray<FLinearColor> C;
    void Forme(FVector Centre,FVector R,FColor Teinte,FRotator Angle=FRotator::ZeroRotator,int S=10,float Frise=0){
        int Base=V.Num(),L=S/2+1;
        const FLinearColor Couleur=FLinearColor::FromSRGBColor(Teinte);
        for(int I=0;I<=L;++I)for(int J=0;J<S;++J){
            double A=PI*I/L,B=2*PI*J/S;
            FVector U(FMath::Sin(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Sin(B),FMath::Cos(A));
            double Bruit=FMath::Sin(U.X*28+U.Z*16)*FMath::Cos(U.Y*23-U.Z*21);
            V.Add(Centre+Angle.RotateVector(U*R*(1.+Frise*Bruit)));
            N.Add(Angle.RotateVector((U/R).GetSafeNormal()));
            C.Add(Couleur*float(.87+.13*U.Z+Frise*3*Bruit));
            if(I<L){
                int A0=Base+I*S+J,A1=Base+I*S+(J+1)%S;
                T.Append({A0,A1,A0+S,A1,A1+S,A0+S});
            }
        }
    }
    UProceduralMeshComponent* Fixer(AActor* A,FVector Point=FVector::ZeroVector){
        auto* M=NewObject<UProceduralMeshComponent>(A);
        M->SetupAttachment(A->GetRootComponent());
        M->SetMobility(EComponentMobility::Movable);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetRelativeLocation(Point);
        M->CreateMeshSection_LinearColor(0,V,T,N,{},C,{},false,false);
        M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/M_Relief.M_Relief")));
        M->RegisterComponent();
        V.Reset();N.Reset();T.Reset();C.Reset();return M;
    }
    void Fanion(AActor* Canon){
        Forme({0,0,124},{3.6,3.6,136},{82,44,21});
        Forme({0,0,261},{7,7,10},{237,178,61});
        for(int I=0;I<16;++I){
            double U=I/15.;
            double Y=10*FMath::Sin(U*7);
            double H=34*(1.-U*.93);
            Forme({-U*102,Y,214-12*U},{7,3,H},I==1||I==2?FColor(235,178,69):FColor(6,140,146));
            Forme({-U*102,Y,214-12*U+H},{7,3.1,2},{225,164,50});
        }
        Fixer(Canon,{-38,-112,26});
    }
    UProceduralMeshComponent* Quartiers(AActor* A){
        // Pièces de viande avec une bordure de gras, sur la corbeille du porteur.
        for(int I=0;I<3;++I){
            const double X=I==0?-8.:I==1?7.:0.;
            const double Z=I*5.;
            FRotator R(12*I,43*I,9);
            Forme({X,0,Z},{12,17,6},{238,188,135},R);
            Forme({X,0,Z+1.6},{11,16,6},{168,45,33},R);
            Forme({X,0,Z+5.7},{1.4,11,2},{244,195,153},R);
        }
        return Fixer(A);
    }
    UProceduralMeshComponent* Houlette(AActor* A){
        FColor Bois(119,66,29);
        Forme({0,0,0},{2,2,85},Bois);
        for(int I=0;I<=14;++I){
            double B=PI*I/12;
            Forme({0,9-9*FMath::Cos(B),82+9*FMath::Sin(B)},{2,3,3},Bois);
        }
        return Fixer(A,{39,38,92});
    }
    void TourDuMoulin(){
        // Tour maçonnée, corniche en bois et couverture conique de tuiles.
        auto Bande=[&](double Z,double H,double Bas,double Haut,FColor Couleur){
            for(int J=0;J<36;++J){
                double A=PI*J/18,B=PI*(J+1)/18;
                int K=V.Num();
                for(int I=0;I<4;++I){
                    double Angle=I%2?B:A, Rayon=I>=2?Haut:Bas;
                    V.Add({Rayon*FMath::Cos(Angle),Rayon*FMath::Sin(Angle),I>=2?Z+H:Z});
                    N.Add(FVector(FMath::Cos(Angle),FMath::Sin(Angle),(Bas-Haut)/H).GetSafeNormal());
                    C.Add(FLinearColor::FromSRGBColor(Couleur)*float(.89+.03*((J*3+int(Z))%6)));
                }
                T.Append({K,K+2,K+1,K+1,K+2,K+3});
            }
        };
        Bande(0,82,192,184,{119,100,81});
        for(int I=0;I<22;++I)Bande(82+20*I,20,184-2*I,182-2*I,I%6?FColor(223,200,163):FColor(178,140,106));
        Bande(522,29,148,182,{96,53,28});
        for(int I=0;I<12;++I)Bande(551+15*I,15,184-I*15,166-I*15,I%2?FColor(148,61,34):FColor(180,77,40));
        Forme({0,0,734},{12,12,23},{196,139,65});
        for(int I=0;I<4;++I){
            double Direction=PI*.5*I;
            Forme({154*FMath::Cos(Direction),154*FMath::Sin(Direction),377},{24,24,51},{52,33,19});
        }
        Forme({0,177,106},{39,15,83},{76,41,20});
        Forme({0,173,464},{19,52,19},{95,48,23});
    }
    void RotorMoulin(double Angle=0){
        for(int I=0;I<4;++I){
            FRotator R(90*I+Angle,0,0);
            Forme(R.RotateVector({0,0,114}),{7,7,143},{97,53,24},R);
            for(int J=0;J<10;++J)Forme(R.RotateVector({26,0,75.+J*18}),{29,5,16},{235,210,157},R);
        }
        Forme({0,0,0},{22,18,22},{107,58,27});
    }
    void MiniatureMoulin(){
        TourDuMoulin();
        const int Premier=V.Num();
        RotorMoulin(33);
        for(int I=Premier;I<V.Num();++I)V[I]+=FVector(0,222,464);
    }
    UProceduralMeshComponent* Ailes(AActor* A){
        TourDuMoulin();
        Fixer(A);
        RotorMoulin();
        return Fixer(A,{0,222,464});
    }
};

struct FToison {
    AStaticMeshActor* Corps=nullptr;
    UProceduralMeshComponent *Toison=nullptr,*Depouille=nullptr,*Parts[5]={},*Tete=nullptr,*Pattes[4]={},*Ruban[8]={};
    double Cycle=0;
    void Creer(UWorld* Monde,int Id,FVector But){
        Corps=Monde->SpawnActor<AStaticMeshActor>();
        auto* Racine=Corps->GetStaticMeshComponent();
        Racine->SetMobility(EComponentMobility::Movable);
        Racine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Corps->SetActorLocationAndRotation(But,FRotator(0,Id*137+34,0));
        Corps->SetActorScale3D(FVector(1.43+.06*(Id%3)));
        FLaine M;
        FColor Laine(238,226,196),Peau(76,51,39),Sabot(37,27,22);
        M.Forme({0,-4,60},{29,54,33},Laine,{},38,.047f);
        M.Forme({0,36,71},{23,25,31},Laine,{0,0,0},22,.04f);
        M.Forme({0,-55,55},{7,8,16},Laine);
        for(int I=0;I<80;++I){
            const double A=I*2.4,Z=I/40.-1,D=FMath::Sqrt(1-Z*Z);
            M.Forme({25*D*FMath::Cos(A),-4+49*D*FMath::Sin(A),60+29*Z},{5,7,6},I%4?Laine:FColor(219,201,170),{},8);
        }
        Toison=M.Fixer(Corps);
        M.Forme({0,15,2},{13,19,14},Peau);
        M.Forme({0,26,-6},{10,18,10},{97,68,51},{0,0,0});
        M.Forme({0,41,-10},{9,5,6},Sabot);
        M.Forme({0,11,12},{15,15,10},Laine,{},16,.045f);
        for(int X:{-1,1}){
            M.Forme({19.*X,9,7},{13,5,4},Peau,{0,0,0});
            M.Forme({11.*X,23,4},{2.5,3,3},FColor::Black);
            M.Forme({13.*X,24,5},{.7,.7,.7},FColor::White);
        }
        Tete=M.Fixer(Corps,{0,41,81});
        for(int I=0;I<4;++I){
            M.Forme({0,0,-12},{6,6,15},Laine);
            M.Forme({0,0,-30},{3,3,13},Peau);
            M.Forme({0,1,-42},{4,5,4},Sabot);
            Pattes[I]=M.Fixer(Corps,{I%2?14.:-14.,I<2?-34.:29.,46});
        }
        // Peau étendue, quartiers et côtes visibles au fil de la récolte.
        M.Forme({0,0,4},{36,62,6},Laine,{},26,.04f);
        for(int X:{-1,1})for(int Y:{-1,1})M.Forme({X*24.,Y*44.,3},{13,27,5},Laine,{0.,-23.*X*Y,0.});
        M.Forme({0,0,11},{7,47,5},{205,176,132});
        for(int K=-3;K<=3;++K)for(int X:{-1,1})
            M.Forme({X*10.,7.*K,15},{13,2,2},{244,218,170},{-26.*X,0,0});
        Depouille=M.Fixer(Corps);
        for(int I=0;I<5;++I){
            double X=I==4?0.:(I%2?14.:-14.),Y=I==4?0.:(I<2?-31.:29.);
            M.Forme({X,Y,17},{14,19,12},{188,126,87});
            M.Forme({X,Y,20},{13,18,11},{142,56,39});
            M.Forme({X+2,Y,26},{10,14,6},{181,78,56});
            M.Forme({X+4,Y,29},{2,11,3},{238,190,144},{0.,-22.,0.});
            Parts[I]=M.Fixer(Corps);
        }
        Cycle=Id;
    }
    void RubanDuCamp(int I,FColor Tissu){
            FLaine M;
            M.Forme({0,0,0},{28,27,10},Tissu);
            for(double X:{-1.,1.}){
                M.Forme({X*25.,-1,0},{9,13,9},Tissu);
                M.Forme({X*29.,-8,-10},{4,8,19},Tissu,{0,0,-28});
                M.Forme({X*30.,5,-8},{4,6,16},Tissu,{0,0,18});
                M.Forme({X*33.,0,1},{4,5,5},{243,188,76});
            }
            M.Forme({0,26,-11},{6,6,8},{234,166,68});
            Ruban[I]=M.Fixer(Corps,{0,38,76});
    }
    void Animer(FVector But,const FBrebis& B,double Dt,double Heure,int Vivres,const FEmpire& Jeu){
        FVector P=Corps->GetActorLocation(),V=But-P;
        bool Marche=!B.Sol && V.Size2D()>3;
        FVector Q=FMath::VInterpConstantTo(P,But,Dt,400);
        if(Marche)Cycle+=(Q-P).Size2D()*.053;
        auto Rotation=Corps->GetActorRotation();
        if(Marche)Rotation.Yaw=V.Rotation().Yaw-90;
        Toison->SetVisibility(!B.Sol);Tete->SetVisibility(!B.Sol);
        for(auto* Patte:Pattes)Patte->SetVisibility(!B.Sol);
        Depouille->SetVisibility(B.Sol);
        for(int I=0;I<5;++I)Parts[I]->SetVisibility(B.Sol && Vivres*5>I*Jeu.ViandeMax());
        Corps->SetActorRotation(FMath::RInterpTo(Corps->GetActorRotation(),Rotation,Dt,7));
        if(B.Sol)Q.Z=But.Z;
        Corps->SetActorLocation(Q);
        Tete->SetRelativeRotation(FRotator{0,0,B.Sol?0:Marche?6*FMath::Sin(Cycle*2):22+21*FMath::Sin(Heure*1.6+Cycle)});
        for(int I=0;I<4;++I)Pattes[I]->SetRelativeRotation(FRotator{0,0,Marche?29*FMath::Sin(Cycle+((I==0||I==3)?PI:0)):0});
        if(!B.Sol && B.Camp>=0 && B.Camp<Jeu.NbCamps && !Ruban[B.Camp])RubanDuCamp(B.Camp,Jeu.Teinte(B.Camp));
        for(int I=0;I<8;++I)if(Ruban[I])Ruban[I]->SetVisibility(!B.Sol && I==B.Camp);
    }
};
