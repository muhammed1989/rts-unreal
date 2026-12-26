#include "Halage50.h"
#include "Paysage.h"

FVector FPlan50::Point(double S)const
{
    int A=0,B=Axe.Num()-1;
    while(B-A>1){
        const int M=(A+B)/2;
        if(Abscisses[M]<=S)A=M;else B=M;
    }
    return FMath::Lerp(Axe[A],Axe[B],FMath::Clamp((S-Abscisses[A])/(Abscisses[B]-Abscisses[A]),0.,1.));
}

bool FMission50::Pose(int Id,double T,FVector& Position,FRotator& Rotation)const
{
    const FTransit50* Etat=Convoi.Find(Id);
    if(!Etat || (!Etat->SurRails() && !(Etat->Etat==EEtat50::Libre && Etat->Avant<Etat->S)))return false;
    const double S=FMath::Lerp(Etat->Avant,Etat->S,T);
    Position=Plan.Point(S);
    Rotation=(Plan.Point(S+280.)-Plan.Point(S-280.)).Rotation();
    return true;
}

void FPaysage::TracerHalage50()
{
    using Z=EZone50;
    auto& P=Plan50;
    P.Zones.Init(0,Surface);
    for(int I=0;I<Surface;++I){
        const int X=I%Largeur-52,Y=I/Largeur-21;
        if(Sol[I]==1){
            const bool Estuaire=X<80 && Y<37 && Y>=0;
            P.Zones[I]|=uint8(Estuaire?Z::Corne:Y>=66 || (X<80 && Y>=37)?Z::Marmara:Z::Bosphore);
        }
        if(X>=50 && X<87 && Y>=9 && Y<=30 && Sol[I]!=1)P.Zones[I]|=uint8(Z::Galata);
        if(Theodose.Contains(I))P.Zones[I]|=uint8(Z::Theodose);
    }
    const FVector2D Points[]={{91,17},{85,17},{78,15},{70,14},{62,15},{56,19},{56,24},{58,28},{59,30}};
    constexpr int N=UE_ARRAY_COUNT(Points)-1;
    // Lit indépendant du pas de simulation. Une coupe légère évite les ressauts du versant.
    const double Niveaux[]={-60.,44.,296.,682.,805.,572.,199.,-60.,-60.};
    for(int J=0;J<=N*24;++J){
        const int K=FMath::Min(J/24,N-1),A=FMath::Max(K-1,0),B=FMath::Min(K+2,N);
        const double U=(J-K*24)/24.;
        const FVector2D Q=FVector2D(52,21)+FMath::CubicInterp(Points[K],(Points[K+1]-Points[A])*.5,
            Points[K+1],(Points[B]-Points[K])*.5,U);
        const double H=FMath::Max(-60.,FMath::CubicInterp(Niveaux[K],(Niveaux[K+1]-Niveaux[A])*.5,
            Niveaux[K+1],(Niveaux[B]-Niveaux[K])*.5,U));
        P.Axe.Emplace(Q*Pas,H);
    }
    TArray<double> Dist;
    Dist.Init(4.,Surface);
    for(const FVector& V:P.Axe){
        const FVector2D Q=FVector2D(V)/Pas;
        for(int Y=FMath::RoundToInt(Q.Y)-3;Y<=FMath::RoundToInt(Q.Y)+3;++Y)
        for(int X=FMath::RoundToInt(Q.X)-3;X<=FMath::RoundToInt(Q.X)+3;++X){
            const double D=FVector2D::Distance(FVector2D(X,Y),Q);
            const int I=X+Largeur*Y;
            if(D>=Dist[I])continue;
            Dist[I]=D;
        }
    }
    for(int I=0;I<Surface;++I){
        if(Dist[I]*Pas<=P.Rayon)P.Zones[I]|=uint8(Z::Couloir);
        if(Dist[I]>2.5 || Sol[I]==1 || Urbain[I])continue;
        // Préserver le masque logique de collision, les gisements et les bâtiments.
        const FVector2D Q(I%Largeur,I/Largeur);
        double H=0.,M=10.;
        for(const FVector& V:P.Axe){
            const double D=FVector2D::DistSquared(Q,FVector2D(V)/Pas);
            if(D<M){M=D;H=V.Z;}
        }
        Hauteur[I]=FMath::RoundToInt(FMath::Lerp(FMath::Max(2.,H),double(Hauteur[I]),FMath::SmoothStep(1.25,2.5,Dist[I])));
    }
    for(int J=0;J<P.Axe.Num();++J){
        FVector& V=P.Axe[J];
        const double ZSol=AltitudeVisuelle(FVector2D(V)/Pas);
        V.Z=FMath::Max(-60.,ZSol+FMath::SmoothStep(-55.,36.,ZSol)*38.);
        if(!J || J==P.Axe.Num()-1)V.Z=-60.;
        const double Cumul=J?P.Abscisses.Last()+FVector::Distance(V,P.Axe[J-1]):0.;
        P.Abscisses.Add(Cumul);
    }
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 zones=6 points=%d longueur=%.1f entree=%d sortie=%d ancre=%d"),
        P.Axe.Num(),P.Abscisses.Last(),P.Depart,P.Arrivee,P.Ancre);
}
