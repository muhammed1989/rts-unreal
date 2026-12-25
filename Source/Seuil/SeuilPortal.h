#pragma once
#include "CoreMinimal.h"
#include "Regles.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

class AHUD;
class UCanvas;
class APlayerController;
class FSeuilPortal
{
    enum class Page { Home, Setup, Options, Credits, Exit, Campagne };
    Page Screen=Page::Home;
    int32 Focus=0;
    TStrongObjectPtr<UTexture2D> Background, Badges;
    bool Loaded=false;
    int32 Hit(FVector2D P,int32 Nations,int32 Maps) const;
public:
    bool Marches=true;
    FPartieSolo Solo;
    void Preparer(){Screen=Page::Setup;}
    int32 Input(APlayerController* PC,FVector2D Mouse,float L,float H,int32& Civ,int32& Map,int32 Nations,int32 Maps);
    void Draw(AHUD* Hud,UCanvas* Canvas,FVector2D Mouse,float L,float H,float K,const TArray<FPeupleEmpire>& Peoples,const TArray<FString>& Maps,int32 Civ,int32 Map,const FString& Error);
};
