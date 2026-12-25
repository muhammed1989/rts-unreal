#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

class FPaysage
{
public:
    static constexpr int32 Largeur = 224;
    static constexpr int32 Profondeur = 168;
    static constexpr int32 Pas = 300;
    inline static const FIntPoint BaseOuest{64, 63};
    inline static const FIntPoint BaseEst{151, 63};
    static constexpr int32 CaseLocale(int32 X,int32 Y){return X+52+(Y+21)*Largeur;}

    static int32 DebutMarches(){return BaseOuest.X+(BaseEst.X-BaseOuest.X)/3;}
    static int32 FinMarches(){return BaseEst.X-(BaseEst.X-BaseOuest.X)/3+1;}

    struct FIlot { int32 X,Y,Taille,Angle; FString Nom; };
    TArray<FIlot> Ilots;
    struct FLigne {bool Avant, Tour, Porte;};
    TMap<int32,FLigne> Theodose;
    AActor* Echafaudage(UWorld* Monde,int I,int Phase) const;
    AActor* ConstruireMur(UWorld* Monde,int32 I) const;
    TBitArray<> Urbain;
    TArray<int32> Sol;
    TArray<int32> Hauteur;

    static TArray<FString> Cartes();
    bool Creer(UWorld* Monde, int32 Carte, bool Siege);
    bool BasesConnectees(bool Siege=false) const;
    double AltitudeVisuelle(const FVector2D& Q) const;

private:
    TArray<TWeakObjectPtr<AActor>> Acteurs;
};
