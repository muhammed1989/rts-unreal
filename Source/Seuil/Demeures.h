#pragma once
#include "Charpente.h"

// Maisons à pans de bois sur soubassement de pierre. Cotes en centimètres monde.
struct FDemeures : FCharpente
{
    void Couverture(FVector Origine,double Rayon,int Rangees)
    {
        const double Pas=Rayon/Rangees;
        const double Pente=.48;
        const double Angle=FMath::RadiansToDegrees(FMath::Atan(Pente));
        const double Longueur=Pas*FMath::Sqrt(1.+Pente*Pente);
        for(int Face=0;Face<4;++Face){
            const FRotator Rotation(0,Face*90.,0);
            const int Debut=V.Num();
            // Quatre pans, sous-face continue et raccords de tuiles le long des arêtiers.
            const int K=V.Num();
            const FVector Faite(0,0,Rayon*Pente);
            const FVector Normale=FVector(0,Pente,1).GetSafeNormal();
            for(auto Point:{Faite,FVector(-Rayon,Rayon,0),FVector(Rayon,Rayon,0)}){
                V.Add(Point); N.Add(Normale); C.Add(FLinearColor::FromSRGBColor(FColor(111,55,31)));
            }
            T.Append({K,K+1,K+2});
            for(int I=0;I<Rangees;++I){
                double Y=(I+.5)*Pas;
                for(int J=-I;J<=I;++J){
                    int Teinte=(13*J+41*I+19*Face)%37;
                    const int Avant=V.Num();
                    Tuile({J*Pas,Y,(Rayon-Y)*Pente+6},Pas-.35,Longueur+1.5,Angle,
                          FColor(154+Teinte,73+Teinte,44+Teinte/2),true);
                    for(int L=Avant;L<V.Num();++L){
                        V[L].Y=FMath::Clamp(V[L].Y,0.,Rayon);
                        if(FMath::Abs(J)==I)V[L].X=FMath::Clamp(V[L].X,-V[L].Y,V[L].Y);
                    }
                }
                // Une coiffe oblique par diagonale, segmentée comme une faîtière en terre cuite.
                const int Index=V.Num();
                Bloc({0,0,0},{Pas*1.50,18,14},FColor(181+I%3*8,90,52),0,-18.75);
                const FRotator Diagonale(0,45,0);
                for(int L=Index;L<V.Num();++L){
                    V[L]=Diagonale.RotateVector(V[L])+FVector(Y,Y,(Rayon-Y)*Pente+11);
                    V[L].X=FMath::Min(V[L].X,Rayon);V[L].Y=FMath::Min(V[L].Y,Rayon);
                    N[L]=Diagonale.RotateVector(N[L]);
                }
            }
            for(int L=Debut;L<V.Num();++L){
                V[L]=Origine+Rotation.RotateVector(V[L]);
                N[L]=Rotation.RotateVector(N[L]);
            }
        }
        Bloc(Origine+FVector(0,0,-8),{Rayon*2,Rayon*2,16},{91,49,29});
    }

    void Maison(int Age,FColor Clan)
    {
        const bool Tardif=Age>=4;
        const FColor Bois(82,41,23),Noyer(124,67,37),Pierre(184,161,130),Vitre(39,44,45);
        const FColor Enduit=Tardif?FColor(242,226,194):FColor(221,195,149);
        const FColor Frise=Tardif?Clan:Bois;
        Bloc({0,0,48},{488,464,152},Pierre);
        Bloc({0,0,169},{478,456,198},Enduit);
        Bloc({0,0,345},{524,478,185},Enduit);
        Bloc({0,0,73},{494,468,12},Frise);
        Bloc({0,0,247},{534,489,22},Bois);
        Bloc({0,0,258},{536,491,8},Frise);
        Bloc({0,0,423},{548,535,17},Frise);
        for(int S:{-1,1}){
            for(int D:{-1,1}){
                Bloc({S*238.,D*227.,156},{13,13,154},Bois);
                Bloc({S*261.,D*238.,342},{12,12,164},Bois);
            }
            for(int I=-8;I<=8;++I){
                Bloc({I*32.,S*266.,414},{10,44,23},Noyer);
                Bloc({S*275.,I*32.,414},{27,10,23},Noyer);
            }
        }
        // Fenêtres hautes et étroites. Croisillons, appuis et volets.
        for(int Face=0;Face<4;++Face){
            int Debut=V.Num();
            bool Cote=(Face%2)!=0;
            for(int Etage=0;Etage<2;++Etage){
                double Z=Etage?339.:158.;
                double Y=Cote?(Etage?262.:239.):(Etage?239.:228.);
                for(int I=-2;I<=2;++I){
                    if(!I && !Face)continue;
                    double X=I*(Cote?80.:94.);
                    if(Face==0 && Etage && FMath::Abs(I)==1)X=I*125.;
                    Bloc({X,Y+2,Z},{50,10,109},Bois);
                    Bloc({X,Y+8,Z},{39,5,96},Vitre);
                    Bloc({X,Y+12,Z},{4,4,95},Noyer);
                    for(int J:{-1,1})
                        Bloc({X,Y+12,Z+J*20.},{40,4,4},Noyer);
                    Bloc({X,Y+6,Z-56},{59,21,6},Pierre);
                    if(!Tardif||FMath::Abs(I)==2)
                        Bloc({X,Y+14,Z},{38,7,92},Noyer);
                }
            }
            const FRotator Rotation(0,Face*90.,0);
            for(int L=Debut;L<V.Num();++L){
                V[L]=Rotation.RotateVector(V[L]);N[L]=Rotation.RotateVector(N[L]);
            }
        }
        Bloc({0,232,118},{110,20,190},Bois);
        for(int I=-3;I<=3;++I)Bloc({I*13.,244,118},{12,8,173},Noyer);
        for(int I=0;I<3;++I)Bloc({0,249.+I*16,35.-I*15},{126,29,18},Pierre);
        // Cumba en surplomb, portée par deux consoles.
        for(int S:{-1,1})Bloc({S*67.,254,212},{14,15,78},Bois,S*40.);
        Bloc({0,264,333},{156,56,169},Tardif?Noyer:Enduit);
        for(double Z:{251.,405.})Bloc({0,263,Z},{174,67,12},Frise);
        for(int I=-1;I<=1;++I){
            double X=I*49.;
            Bloc({X,292,342},{42,6,102},Vitre);
            for(int J=-2;J<=2;++J)
                Bloc({X+J*8.,296,342},{3,3,102},Noyer);
            for(int J=-4;J<=4;++J)
                Bloc({X,296,342+J*11.},{44,4,3},Bois);
            Bloc({X,293,273},{39,6,23},Bois);
            Bloc({X,296,273},{31,3,17},Noyer);
        }
        Couverture({0,0,443},298,11);
        for(int S:{-1,1}){
            double X=S*169.,Y=S*94.;
            Bloc({X,Y,525},{42,42,151},Enduit);
            Bloc({X,Y,586},{50,50,9},Bois);
            Bloc({X,Y,602},{58,58,14},Pierre);
            Bloc({X,Y,610},{32,32,4},Vitre);
        }
    }
};
