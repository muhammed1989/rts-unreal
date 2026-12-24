#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

class FPaysage
{
public:
    static constexpr int32 Largeur = 64;
    static constexpr int32 Profondeur = 48;
    static constexpr int32 Pas = 300;
    inline static const FIntPoint BaseOuest{9, 24};
    inline static const FIntPoint BaseEst{54, 24};

    TArray<int32> Sol;
    TArray<int32> Hauteur;

    static TArray<FString> Cartes();
    bool Creer(UWorld* Monde, int32 Carte);
    bool BasesConnectees() const;
    double AltitudeVisuelle(const FVector2D& Q) const;

private:
    TArray<TWeakObjectPtr<AActor>> Acteurs;
};
