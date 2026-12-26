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
    enum class Page { Home, Setup, Options, Credits, Exit, Campagne, SoloMenu, Villes, Reseau, Sauvegarde };
    Page Screen=Page::Home;
    int32 Focus=0;
    TStrongObjectPtr<UTexture2D> Background, Badges;
    bool Loaded=false;
    int32 Apercu=-1, Choix=-1, SousMenu=1;
    TArray<uint8> ReliefCarte;
    int Curseur=0;
    int Valeur(int Id,int Civ,int Map) const;
    void Appliquer(int Id,int ValeurChoisie,int& Civ,int& Map);
    bool Opposition() const;
    void LireCarte(int32 Map);
    int32 Hit(FVector2D P,int32 Nations,int32 Maps) const;
public:
    bool Marches=true;
    int32 Style48=0, Maquette48=-1;
    void Options48(){Screen=Page::Options;}
    FPartieSolo Solo;
    void Metropoles(){Screen=Page::Villes;}
    void UnJoueur(){Screen=Page::SoloMenu;}
    void Preparer(int Champ=-1){Screen=Page::Setup;Choix=Champ;}
    int32 Input(APlayerController* PC,FVector2D Mouse,float L,float H,int32& Civ,int32& Map,int32 Nations,int32 Maps);
    void Draw(AHUD* Hud,UCanvas* Canvas,FVector2D Mouse,float L,float H,float K,const TArray<FPeupleEmpire>& Peoples,const TArray<FString>& Maps,int32 Civ,int32 Map,const FString& Error);
};
