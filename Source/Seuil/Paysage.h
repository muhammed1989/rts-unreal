#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

class FPaysage
{
public:
    static constexpr int32 Largeur = 168;
    static constexpr int32 Profondeur = 126;
    static constexpr int32 Pas = 300;
    inline static const FIntPoint BaseOuest{40, 63};
    inline static const FIntPoint BaseEst{127, 63};
    static constexpr int32 CaseLocale(int32 X,int32 Y){return X+28+(Y+21)*Largeur;}

    struct FIlot { int32 X,Y,Taille,Angle; FString Nom; };
    TArray<FIlot> Ilots;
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
