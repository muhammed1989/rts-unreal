#pragma once
#include "CoreMinimal.h"

// Toutes les positions XY sont en cases globales. La distance curviligne est en cm.
enum class EZone50 : uint8 { Bosphore=1, Corne=2, Marmara=4, Galata=8, Couloir=16, Theodose=32 };
struct FPlan50
{
    static constexpr int Largeur=224, Pas=300;
    static constexpr int Case(int X,int Y){return X+52+(Y+21)*Largeur;}
    static constexpr int Depart=143+38*Largeur, Arrivee=111+51*Largeur, Ancre=132+58*Largeur;
    static constexpr double Rayon=540.;
    TArray<uint8> Zones;
    TArray<FVector> Axe;
    TArray<double> Abscisses;
    bool Dans(int I,EZone50 Z)const{return Zones.IsValidIndex(I) && (Zones[I]&uint8(Z))!=0;}
    bool Barrage(int I)const{return I>=Case(80,29) && I<=Ancre && (Ancre-I)%Largeur==0;}
    FVector Point(double S)const;
    static constexpr double PasRondin=78., DemiRondin=296., FileBoeuf=408.;
    // Coordinates in cm. S follows the slope, offset is perpendicular in XY.
    FVector Ancrage(double S,double Offset)const;
    double Lit(FVector2D Q,double Z,double& Distance)const;
    bool EpaveBloquante(double S,double Longueur,double Debut,double Fin)const;
    TArray<double> Attelages, Epaves; // pair centres, eligible wreck stations

};

enum class EEtat50 : uint8 { Approche, Attente, Traction, MiseAEau, Libre };
struct FTransit50
{
    EEtat50 Etat=EEtat50::Approche;
    double S=0.,Avant=0.;
    bool SurRails()const{return Etat==EEtat50::Traction || Etat==EEtat50::MiseAEau;}
};

struct FMission50
{
    FPlan50 Plan;
    TMap<int,FTransit50> Convoi;
    TSet<int> Passes;
    bool Fermee=false, Breche=false, SecteurLibre=false;
    int Ping=INDEX_NONE, Revision=0;
    static constexpr int Objectif=12;
    void Signaler(int CaseCible){Ping=CaseCible;++Revision;}
    bool Bloque(int I)const{return Fermee && Plan.Barrage(I);}
    bool SurRails(int Id)const{auto* T=Convoi.Find(Id);return T && T->SurRails();}
    bool Pose(int Id,double T,FVector& Position,FRotator& Rotation)const;
};
