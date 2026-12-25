#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Commandes30.generated.h"

class UImage;
class UScaleBox;
class FEmpire;
class UTexture2D;
class UCanvasPanel;

UCLASS()
class SEUIL_API UCommandes30 : public UUserWidget
{
    GENERATED_BODY()

public:
    void Afficher(const FEmpire& Jeu, const TArray<int32>& Ordres, const FString& Titre,
        const TMap<FString,TObjectPtr<UTexture2D>>& Portraits, float L, float H, float K,
        const FVector2D& Souris, TArray<TPair<FBox2D,int32>>& Boutons, FBox2D& Palette);

protected:
    virtual void NativeOnInitialized() override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UCanvasPanel> Toiles;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Images30;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UScaleBox>> Textes30;
    TArray<int32> Liste;
    FString DernierTitre;
    int32 Survol = INDEX_NONE;
    int32 DernierAge = INDEX_NONE;
    float Echelle = 0.f;
    uint32 Empreinte = 0;
};