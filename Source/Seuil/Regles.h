#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Halage50.h"
#include "Regles.generated.h"

USTRUCT()
struct FRegleEmpire : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY() FString Nom;
    UPROPERTY() FString Modele;
    UPROPERTY() FString Genre;
    UPROPERTY() int32 Age = 1;
    UPROPERTY() int32 Vivres = 0;
    UPROPERTY() int32 Bois = 0;
    UPROPERTY() int32 Or = 0;
    UPROPERTY() int32 Pierre = 0;
    UPROPERTY() int32 Temps = 1;
    UPROPERTY() FString Requis;
    UPROPERTY() int32 PV = 0;
    UPROPERTY() int32 Force = 0;
    UPROPERTY() FString Description;
    UPROPERTY() int32 Planche=0;
    UPROPERTY() int32 Places=0;
    UPROPERTY() int32 Portee=0;
    UPROPERTY() int32 Zone=0;
    UPROPERTY() int32 Bonus=0;
    UPROPERTY() FString Effet;
    UPROPERTY() int32 Contre=0;
};

USTRUCT()
struct FPeupleEmpire : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY() int32 Ordre = 0;
    UPROPERTY() FString Nom;
    UPROPERTY() FString Bonus;
    UPROPERTY() FString Faiblesse;
    UPROPERTY() FString Centre;
    UPROPERTY() FString Garde;
    UPROPERTY() FString Aile;
    UPROPERTY() FString Couleur;
    UPROPERTY() float Echelle=1.f;
    UPROPERTY() FName Speciale;
    UPROPERTY() FName Monument;
    UPROPERTY() int32 BonusOr = 0;
    UPROPERTY() int32 BonusCavalerie = 0;
    UPROPERTY() int32 BonusBatiments = 0;
};

class FPaysage;
struct FRempart { int32 PV,MaxPV; };
struct FConstruction30 { int32 Planche=0; };
struct FProduction30 { int32 Point30=-1; };
struct FGarnison30 { int32 Abri30=-1, Places=0, Refuge=-1; };
struct FAttaque30 { int32 Rayon=0, Zone=0; };
struct FDepot30 { bool Accepte(const FString& M,int T) const {
    return M=="Hall" || (T==0 && M=="Moulin") || (T==1 && M=="Lumber") || ((T==2||T==3) && M=="Mine");
}};
struct FSoin30 {int Soin=0;};
struct FBatiment30 : FConstruction30,FProduction30,FGarnison30,FAttaque30,FDepot30,FSoin30 {};
struct FPion : FBatiment30
{
    FString Role30;
    int Gain30=0,Contre=0;
    bool Navire=false, Guetteur=false;
    int Face40=-1, Salve40=0;
    bool Choc40=false;
    int32 Mur=-1,Impact=-1,Feu=-100,PorteeMer=0,Cadence=0;
    bool Allie=false;
    int32 Camp = 0, PV = 0, MaxPV = 0, CaseIndex = INDEX_NONE;
    FString Modele, Nom;
    bool Sahi53=false, Sapeur53=false, Genois53=false, Raid53=false;
    int PorteeMur() const {if(Role30=="Belier")return 1;return Modele=="Cannon"?11:Modele=="Catapult"?9:Modele=="Falconet"?6:1;}
    bool Fusil=false;
    int RangMonte=0;
    bool Batiment = false, Ouvrier = false, Eclaireur = false;
    FVector2D Pos = FVector2D::ZeroVector;

    int32 Force = 0, Destination = INDEX_NONE, Horloge = 0, Cible = INDEX_NONE;
    int32 Metier = INDEX_NONE, Charge = 0, TypeCharge = INDEX_NONE, Ressource = INDEX_NONE;
    bool Retour = false, Viande = false;
    TArray<int32> Chemin;
    int32 Prochain = 0;
};

struct FBrebis {
    int Camp=-1, Berger=-1, But=-1, Pas=0, Attente=0, Fond=0;
    bool Sol=false;
    TArray<int> Route;
};

struct FPartieSolo
{
    bool Allie=false, Renfort=false;
    int32 Plafond=200, Taille=0, Rival=-1;
    int32 Joueurs=2, Difficulte=1, Vitesse=1;
    int32 Couleurs[8]={0,1,2,3,4,5,6,7}, Equipes[8]={1,2,1,2,1,2,1,2}, Peuples[8]={-1,-1,-1,-1,-1,-1,-1,-1};
    int32 MargeX() const { return Taille==3?0:Taille*16; }
    int32 MargeY() const { return Taille==3?0:Taille*12; }
};
struct FImpact41
{
    FString Type;
    FVector2D Location;
    int32 Avant, Apres, Tour;
};

class FEmpire
{
public:
    // Impacts confirmes du dernier pas, en coordonnees grille. Hors sauvegarde.
    TArray<FImpact41> OnCombatHit;
    FPartieSolo Solo;
    int32 NbCamps=2;
    int32 Equipe(int32 C) const { for(int I=0;I<C;++I)if(Solo.Equipes[I]==Solo.Equipes[C])return I;
        return C; }
    int32 Culture(int32 C) const { return Camps[C].Peuple.Ordre; }
    int32 Ennemi(int32 C) const;
    bool TesterSolo() const;
    TArray<int32> Options30(const TArray<int32>& Selection,bool Construction) const;
    void Rallier30(int32 Index,int32 Case);
    void Abriter30(const TArray<int32>& Selection,int32 Index);
    void Sortir30(int32 Index);
    static bool Test30();
    static bool TestIA30();
    void Charge30();
    void IA30(int Camp);
    int Expo30(int Numero,int Epoque);
    TMap<int32,FRempart> Murs;
    TSet<int32> Exterieurs;
    bool PremiereBreche=false;
    void PassageTest(int I){Percer(I-5,10000);Percer(I,10000);}
    FMission50 Halage50;
    bool TraceSentier=false;
    int Blocage53=0, Traction53=0, ProchainRaid53=0;
    void Siege53();
    bool TesterHalage50(bool Panorama,int Vue53=0);
    bool TesterPort() const;
    bool OuvrirPort(const FPaysage& Carte);
    bool MurIntact(int32 I) const {const auto* M=Murs.Find(I);return M && M->PV>0;}
    int32 Temps() const {return Tour;}
    bool Siege=false, MarcheOuverte=false;
    TArray<uint8> Rives52;
    TArray<int32> Plages52;
    bool Expedition52(int Camp,int But);
    int Embarcadere52(int Navire,int Origine) const;
    void Debarquer52(int Navire,int Plage);
    bool Fondable(int32 Case) const;
    bool Fonder(int32 Case);
    void Constantinople();
    void Assaut();
    int Renforts=0;
    struct FBoulet { FVector2D Origine,But; int32 Cible, Mur, Degats, Depart; bool Pierre=false; };
    TArray<FBoulet> Boulets;
    static constexpr int32 Vol=4;
    int32 Cale(int32 I,bool Libre=false) const;
    bool ConstruireFlotteTest();
    int32 Ralliement=-1;
    const FRegleEmpire* Fiche(int32 Id) const {return Regle(Id,0);}
    bool Marches=true;
    int32 Points[8]={};
    int32 MeilleurRival() const;
    bool EtatSolo(FArchive& Ar);
    FColor Teinte(int32 C) const;
    static constexpr int32 FinDesMarches=4500;
    int32 RestantSecondes() const {return FMath::Max(0,(FinDesMarches-Tour+4)/5);}
    bool Init(int32 Civ, const TArray<int32>& Sol, const TArray<int32>& Hauteur, bool Campagne=false, FPartieSolo Options={});
    bool Commander(int32 Action, int32 CaseIndex,const TArray<int32>& Selection={});
    TArray<int> Champs30;
    TArray<int32> Moutons;
    void Paturages();
    int ViandeMax() const {return Osman.FindChecked(TEXT("Troupeau")).Vivres;}
    TArray<FBrebis> Brebis;
    bool Guider(int Id,int But,int Berger=-1);
    int DernierRalliement=-1;
    void Transhumance();
    int DepotVivres(const FPion& P) const;
    int AlignerMaison(int I) const;
    bool ArsenalTest();
    bool TesterTravail() const;
    void Ordre(const TArray<int32>& Selection, int32 CaseIndex);
    void Pas(bool AutoJoueur = false);
    static TArray<FString> Peuples();
    static TArray<FPeupleEmpire> Identites();
    static bool Tester();
    int32 Restant(int32 Case) const { return Reserve.IsValidIndex(Case)?Reserve[Case]:0; }

    TArray<FPion> Pions;
    int32 Age = 1, Pop = 0, Limite = 0, Fin = -1;
    TArray<int32> Stock;
    FString Alerte, FileInfo;
    struct FConseil
    {
        FString Objectif, Etat, Priorite;
        int32 Prix[4]={};
        int32 Action=0;
        bool Disponible=false;
    };
    FConseil Conseil() const;
    TArray<FString> Actions;

    struct FCommande
    {
        int32 Action, CaseIndex, Temps;
        int32 Ouvrier=-1, Poste=-1;
        bool SurPlace=false;
    };

    const TArray<FCommande>& FileActive(int I) const {return Camps[0].Files[I];}
    const TArray<FCommande>& Recrues(bool Marine=false) const {return Camps[0].Files[Marine?3:1];}
    bool AuContact40(const FPion& Pion) const;
    int PorteeCombat(const FPion& Pion) const;
    int Ere(int Equipe) const {return Camps[Equipe].Age;}
    bool TerrainLibre(int32 I,int32 Action) const {return !Bloquee(I) && Sol[I]==0 && EspaceLibre(I,Action) && (Action!=13 || Cale(I)>=0);}
private:
    struct FRecherche30 { TMap<FString,int> Bonus; };
    struct FCamp : FRecherche30
    {
        int32 Age = 1, Foire = 0, Centre = INDEX_NONE;
        bool Acier = false;
        FPeupleEmpire Peuple;
        TArray<int32> Stock;
        TArray<FCommande> Files[4];
    };

    TMap<FName,FRegleEmpire> Osman;
    void Activite30(int I);
    FCamp Camps[8];
    TArray<int32> Sol, Hauteur, Reserve;
    TMap<FName, FRegleEmpire> Regles;
    int32 Tour = 0;
    TSet<int32> Pontons;
    bool OrdreHalage50(int Index,int But);
    bool AvancerHalage50(int Index);
    void BrecheHalage50(int I);
    bool Navigable(int32 I) const;
    bool Cap(FPion& B,int32 But,int32 Rayon);
    void Percer(int32 Cible,int32 Degats,const TCHAR* Type=nullptr);
    void Blesser41(int32& PV,int32 Degats,const TCHAR* Type,FVector2D Lieu);
    static bool Duel41();
    void Frapper(FPion& P,int32 Cible);
    void Naviguer(int32 Index);

    static const TArray<FName>& Commandes();
    const FRegleEmpire* Regle(int32 Action, int32 Camp) const;
    FString Blocage(int32 Camp, const FRegleEmpire& Donnee) const;
    int32 Compter(int32 Camp, const FString& Modele) const;
    int32 Population(int32 Camp) const;
    int32 Capacite(int32 Camp) const;
    bool Bloquee(int32 CaseIndex) const;
    bool EspaceLibre(int32 CaseIndex, int32 Action) const;
    int32 TrouverPlace(int32 Origine, int32 Rayon) const;
    int32 ChercherRessource(int32 Origine, int32 Type) const;
    int32 Creer(int32 Camp, const FRegleEmpire& Donnee, int32 CaseIndex);
    bool Planifier(int32 Camp, int32 Action, int32 CaseIndex);
    void MajInterface();
    void IA(int32 Camp);
    void Produire(int32 Camp);
    void Bouger(FPion& Pion, int32 Destination);
    void Agir(int32 Index);
};
