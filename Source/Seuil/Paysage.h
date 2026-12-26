#pragma once

#include "CoreMinimal.h"
#include "Halage50.h"
class UProceduralMeshComponent;

class AActor;
class UWorld;

class FPaysage
{
public:
    // One active match per game process. Set before building terrain and simulation.
    inline static int32 Largeur=224, Profondeur=168, Surface=224*168;
    static void Format(bool Immense,bool Siege=false){
        if(Siege){Largeur=FPlan50::Largeur; Profondeur=FPlan50::HauteurGrille; Surface=Largeur*Profondeur;
            BaseOuest=FIntPoint(64,63); BaseEst=FIntPoint(151,63); return;}
        Largeur=Immense?320:224;
        Profondeur=Immense?240:168;
        Surface=Largeur*Profondeur;
        BaseOuest=FIntPoint(64,Immense?90:63);
        BaseEst=FIntPoint(Immense?247:151,BaseOuest.Y);
    }
    static constexpr int32 Pas = 300;
    inline static FIntPoint BaseOuest{64, 63};
    inline static FIntPoint BaseEst{151, 63};
    static int32 CaseLocale(int32 X,int32 Y){return X+52+(Y+BaseOuest.Y-42)*Largeur;}

    static int32 DebutMarches(){return BaseOuest.X+(BaseEst.X-BaseOuest.X)/3;}
    static int32 FinMarches(){return BaseEst.X-(BaseEst.X-BaseOuest.X)/3+1;}

    struct FIlot { int32 X,Y,Taille,Angle; FString Nom; };
    TArray<FIlot> Ilots;
    struct FLigne {bool Avant, Tour, Porte;};
    TMap<int32,FLigne> Theodose;
    AActor* Echafaudage(UWorld* Monde,int I,int Phase) const;
    AActor* ConstruireMur(UWorld* Monde,int32 I) const;
    FPlan50 Plan50;
    void ChaineVisible50(bool Visible)const;
    TBitArray<> Urbain;
    TArray<int32> Sol;
    TArray<int32> Hauteur;
    TArray<int32> PentesGalata; // visuel des ruelles, jamais utilisé pour les coûts de déplacement

    static TArray<FString> Cartes();
    static bool Istanbul(int32 Carte){return Carte==3 || Carte==7;}
    static bool ApercuHistorique(int32 Carte,TArray<uint8>& Mini,bool Immense);
    TArray<uint8> Rives52; // vide hors des nouvelles escarmouches maritimes
    static constexpr uint32 VersionCollines=3603;
    uint32 VersionDetroit=VersionCollines; // 3601 CSV/Atlas, 3602 détroit, 3603 sept collines
    bool VerifierNav(UWorld* Monde) const;
    bool Creer(UWorld* Monde, int32 Carte, bool Siege);
    bool BasesConnectees(bool Siege=false) const;
    double AltitudeVisuelle(const FVector2D& Q) const;

private:
    void TracerHalage50();
    TWeakObjectPtr<UProceduralMeshComponent> Chaine50;
    TArray<TWeakObjectPtr<AActor>> Acteurs;
};
