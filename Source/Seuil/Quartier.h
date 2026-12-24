#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Quartier.generated.h"

UCLASS()
class ASeuilMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASeuilMode();
};

enum class EMetier : uint8 { Villageois, Garde, Cavalier, Canon };
enum class EActionSeuil : uint8 { Repos, Marche, VersSite, Recolte, Retour };
struct FSeuilUnite
{
    AActor* Corps = nullptr;
    EMetier Metier = EMetier::Garde;
    EActionSeuil Etat = EActionSeuil::Repos;
    TArray<FVector2D> Chemin;
    FVector2D Position, Poste;
    double Altitude = 0;
    int32 Site = -1, Charge = 0, Travail = 0, Prochain = -1;
    bool Selection = false;
};

struct FSeuilSite
{
    AActor* Corps;
    FVector2D Point;
    int32 Reserve;
    bool Bois;
};

UCLASS()
class ASeuilHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;

private:
    TArray<FSeuilUnite> Troupe;
    TArray<FSeuilSite> Sites;
    TSet<FIntPoint> Murs;
    AActor* CameraVue = nullptr;
    FVector Origine;
    FRotator Angle;
    int32 Vivres = 40, Bois = 10, File = 0, Formation = 0, Horloge = 0;
    int32 Marche=0;
    bool Carte=false, Galata=false, TestGalata=false;
    int32 Livraisons = 0, Recrues = 0, DernierSite = -1;
    double Temps = 0;
    bool Cadre = false, Essai = false, Masque = false;
    FVector2D Depart;
    FString Message, Capture;
    int32 Expiration = 0;
    void Annoncer(const FString& Texte);
    void Selectionner(EMetier Genre);
    void Recruter();
    void Foire(bool Port=false);
    void Ordre(FVector2D Cible, int32 Site);
    void Avancer();
    void Controles(float Delta);
    void Scenario();
    bool Trajet(FSeuilUnite& U, FVector2D But, EActionSeuil Etat);
};
