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

FVector FPlan50::Ancrage(double S,double Offset)const
{
    const FVector Sens=Point(S+90.)-Point(S-90.);
    return Point(S)+FVector(Sens.Y,-Sens.X,0.).GetSafeNormal()*Offset;
}

bool FPlan50::EpaveBloquante(double S,double Longueur,double Debut,double Fin)const
{
    if(Abscisses.IsEmpty() || S<0. || S>Abscisses.Last() || Longueur<=0.)return false;
    return S+.5*Longueur>=FMath::Min(Debut,Fin) && S-.5*Longueur<=FMath::Max(Debut,Fin);
}

double FPlan50::Lit(FVector2D Q,double Z,double& Distance)const
{
    Distance=10000.;
    if(Axe.IsEmpty() || Q.X<104 || Q.X>147 || Q.Y<31 || Q.Y>55)return Z;
    const FVector2D P=Q*Pas;
    double Best=FMath::Square(940.),H=Z;
    for(int I=1;I<Axe.Num();++I){
        const FVector2D A(Axe[I-1]),D=FVector2D(Axe[I])-A;
        const double U=FMath::Clamp(FVector2D::DotProduct(P-A,D)/FMath::Max(1.,D.SizeSquared()),0.,1.);
        const double DD=(P-A-D*U).SizeSquared();
        if(DD>=Best)continue;
        Best=DD;
        H=FMath::Lerp(Axe[I-1].Z,Axe[I].Z,U);
    }
    Distance=FMath::Sqrt(Best);
    // Keep the submerged ramps and the waterline. Bed is 38 cm below the hull.
    if(Z<=-60. || Distance>=920.)return Z;
    return FMath::Lerp(Z,H-38.,FMath::SmoothStep(-60.,-12.,H)*(1.-FMath::SmoothStep(515.,920.,Distance)));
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
    PentesGalata.Reset();
    for(int J=0;J<P.Axe.Num();++J){
        FVector& V=P.Axe[J];
        const double ZSol=AltitudeVisuelle(FVector2D(V)/Pas);
        V.Z=FMath::Max(-60.,ZSol+FMath::SmoothStep(-55.,36.,ZSol)*38.);
        if(!J || J==P.Axe.Num()-1)V.Z=-60.;
    }
    // Two passes bound grade in either direction, without raising either slipway.
    constexpr double Grade=.33;
    double MaxGrade=0.;
    for(int Step:{1,-1}){
        for(int I=Step>0?1:P.Axe.Num()-2;P.Axe.IsValidIndex(I);I+=Step){
            const auto& Prev=P.Axe[I-Step];
            auto& Next=P.Axe[I];
            Next.Z=FMath::Min(Next.Z,Prev.Z+Grade*FVector::Dist2D(Next,Prev));
        }
    }
    for(int J=0;J<P.Axe.Num();++J){
        const auto& V=P.Axe[J];
        if(J)MaxGrade=FMath::Max(MaxGrade,FMath::Abs(V.Z-P.Axe[J-1].Z)/FVector::Dist2D(V,P.Axe[J-1]));
        const double Cumul=J?P.Abscisses.Last()+FVector::Distance(V,P.Axe[J-1]):0.;
        P.Abscisses.Add(Cumul);
    }
    for(double S=6*P.PasRondin;S<P.Abscisses.Last()-600.;S+=6*P.PasRondin){
        if(P.Point(S).Z<24.)continue;
        P.Attelages.Add(S);
        if(P.Attelages.Num()%5==0)P.Epaves.Add(S);
    }
    UE_LOG(LogTemp,Display,TEXT("SOL53 grade=%.4f pairs=%d wreckZones=%d"),MaxGrade,P.Attelages.Num(),P.Epaves.Num());
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 zones=6 points=%d longueur=%.1f entree=%d sortie=%d ancre=%d"),
        P.Axe.Num(),P.Abscisses.Last(),P.Depart,P.Arrivee,P.Ancre);
}
