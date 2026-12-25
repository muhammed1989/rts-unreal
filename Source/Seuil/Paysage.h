#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

class FPaysage
{
public:
    static constexpr int32 Largeur = 112;
    static constexpr int32 Profondeur = 84;
    static constexpr int32 Pas = 300;
    inline static const FIntPoint BaseOuest{12, 42};
    inline static const FIntPoint BaseEst{99, 42};

    struct FIlot { int32 X,Y,Taille,Angle; FString Nom; };
    TArray<FIlot> Ilots;
    TBitArray<> Urbain;
    TArray<int32> Sol;
    TArray<int32> Hauteur;

    static TArray<FString> Cartes();
    bool Creer(UWorld* Monde, int32 Carte, bool Siege);
    bool BasesConnectees() const;
    double AltitudeVisuelle(const FVector2D& Q) const;

private:
    TArray<TWeakObjectPtr<AActor>> Acteurs;
};
