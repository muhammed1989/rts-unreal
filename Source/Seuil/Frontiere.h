#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Regles.h"
#include "Paysage.h"
#include "Silhouette.h"
#include "SeuilPortal.h"
#include "Exploration.h"
#include "GameFramework/PlayerController.h"
#include "Galop.h"
#include "Laine.h"
#include "Commandes30.h"
#include "Frontiere.generated.h"

UCLASS()
class ACommandantSeuil : public APlayerController
{
    GENERATED_BODY()
public:
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void FlushPressedKeys() override;
private:
    bool CtrlG=false,CtrlD=false;
};

UCLASS()
class AFrontMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFrontMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
};

UCLASS()
class AFrontHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
private:
    friend class ACommandantSeuil;
    TMap<FString,int32> Canaux;
    TWeakObjectPtr<class UAudioComponent> Lecteurs[10];
    double FinSon[10]={},ProchainSon[10]={},FinGroupe=0;
    int32 Alternance=0,ProchainRaid=0;
    bool Silence=false,Ouverture48=false,FinOuverture48=false;
    int32 Debut48=-1,Coups48=0;
    bool Classement38=true, AvisActifs38=true, Bords38=true;
    int32 Eres38[8]={};
    TArray<int32> Vie38;
    int32 Lieu38=-1;
    double FinAvis38=0.,ProchaineAlerte38=0.;
    FString Avis38;
    FLinearColor Encre38=FLinearColor::White;
    FString RetourGroupe;
    TArray<int32> DerniereSelection;
    void InitialiserSons();
    TMap<FString,TArray<uint8>> ImpactsAudio41;
    void EcouterImpacts41(const TArray<FImpact41>& Impacts);
    void Jouer(const FString& Cle,int Piste,float Volume);
    void Ecouter();
    void Reponse(int OrdreSon);
    void SonsDuTour(int Avant,int AncienAge,int Vie);
    TArray<FPeupleEmpire> Identites;
    TArray<FString> Peuples,Cartes;
    FEmpire Jeu;
    TArray<uint8> Reprise;
    bool FichierSolo(bool Lire);
    FPaysage Paysage;
    UPROPERTY() TMap<FString,TObjectPtr<UTexture2D>> Portraits;
    UPROPERTY() TObjectPtr<UCommandes30> Commandes30;
    int32 Depart30=INDEX_NONE;
    FBox2D Palette{ForceInit};
    int32 DepotChoisi=-1;
    TArray<int32> Sel, Groupes[10];
    TMap<int32,AActor*> Fortifications;
    int Agneau=-1;
    TMap<int,FToison> Troupeau;
    TMap<int,FPeau46> Unites46;
    int Vue46=0, Premiere46=0;
    TMap<int,UProceduralMeshComponent*> Cannes,Ailes,Paniers;
    TWeakObjectPtr<AActor> Poutres;
    int DernierSite=-1,AncienneEtape=-1;
    TSharedPtr<struct FFrontFX43> SiegeFX;
    int CibleFX=-1, PhotosFX=0;
    void ImpactsFX();
    int32 NavireActif=-1;
    TMap<int,AActor*> Champs30;
    TArray<AActor*> Corps,Projectiles;
    TArray<FSilhouette> Silhouettes;
    TArray<FVector> Affiches,Cycles,Decalages;
    TArray<FVector2D> PositionsAvantPas;
    bool PhotoSeule=false,VueSiege=false,VueGalata54=false;
    void Panorama();
    UPROPERTY() TMap<FString,TObjectPtr<UStaticMesh>> Modeles;
    AActor* Vue=nullptr;
    FVector Centre=FVector(FPaysage::BaseOuest.X*300,FPaysage::BaseOuest.Y*300,0);
    TArray<FVector> Sites;
    struct FPassant { FSilhouette CorpsCivil; FVector Debut, Fin; double Phase; bool AuPoste=false; };
    TArray<FPassant> Passants;
    double HorlogeRue=0;
    int32 SiteActuel=-1;
    double Zoom=3850, Reste=0, Vitesse=1, DebutMesure=0;
    int32 Civ=0,Carte=0,Pose=-1,Image=0,Survol=-1,Mesure=0;
    float K=1,H=900,L=1600;
    UPROPERTY() TObjectPtr<UTexture2D> Atlas=nullptr;
    FSeuilPortal Portail;
    FVector2D Souris=FVector2D::ZeroVector,Origine;
    bool OrdreDonne=false;
    void ValiderChantier();
    bool MiniVisible=true,GlisseCarte=false,Catalogue=false;
    int32 Onglet=0,Repere=-1;
    double Echeance=0;
    bool Partie=false,Pause=false,Cadre=false,Test=false,Charge=false,Aide=false;
    FString Rapport,Photo;
    TArray<TPair<FBox2D,int32>> Boutons;
    bool Fondation=false;
    bool Villages39=true;
    int32 Bases39[8]={};
    TMap<int32,TSharedPtr<struct FConvoyeur39>> Convoyeurs39;
    TMap<int32,FIntPoint> Livraisons39;
    void Pas39(bool Auto);
    bool Village39(const FPion& P) const {
        if(!Villages39 || Jeu.Siege || P.Camp<=0 || P.Camp>=Jeu.NbCamps)return false;
        const int Base=Bases39[P.Camp];
        const int DX=P.CaseIndex%FPaysage::Largeur-Base%FPaysage::Largeur;
        const int DY=P.CaseIndex/FPaysage::Largeur-Base/FPaysage::Largeur;
        return Base>=0 && DX*DX+DY*DY<=100;
    }
    FExploration Exploration;
    bool Masque(const FPion& P) const {
        return P.Abri30>=0 || (Fondation && P.Batiment) || (!Jeu.Siege && P.Camp && !P.Allie && !Village39(P) && !Exploration.Visible(P.CaseIndex));
    }
    void Demarrer(bool Siege=false);
    void Actualiser(float Delta);
    void Entree(float Delta);
    void Action(int32 Id);
    void Voisins(int32 Id);
    void Groupe(int32 Id,bool Creer);
    bool GaucheAvant=false;
    int32 Dernier=-1,Numero=-1;
    double Clic=-1,Rappel=-1;
    FVector Position(const FVector2D& P) const;
    int32 Viser() const;
    int ViserUnite(FVector2D Point) const;
    int ViserBete(FVector2D Point) const;
    int ClicUnite=-1;
    void Cadrer();
};