#include "Quartier.h"
#include "Corne.h"
#include "Camera/CameraActor.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"

namespace
{
constexpr int32 Frequence = 20;
constexpr int32 Capacite = 10;
constexpr int32 Duree = 60;
constexpr int32 PrixVivres = 35, PrixBois = 10;
const FVector2D Depot(-900, 45);
const FVector2D Sortie(-1900, 1010);
FIntPoint Case(const FVector2D& P)
{
    return FIntPoint(FMath::RoundToInt(P.X/100), FMath::RoundToInt(P.Y/100));
}
FVector2D Centre(FIntPoint P) { return FVector2D(P.X*100., P.Y*100.); }
bool DansQuartier(FIntPoint P) { return P.X>=-23 && P.X<=19 && P.Y>=-20 && P.Y<=21; }
}

ASeuilMode::ASeuilMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = ASeuilHUD::StaticClass();
}

void ASeuilHUD::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* PC = GetOwningPlayerController();
    PC->bShowMouseCursor = true;
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    TArray<AActor*> Objets;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (It->IsA<ACameraActor>()) CameraVue = *It;
        if (It->IsA<AStaticMeshActor>() && It->Tags.Num()>=2) Objets.Add(*It);
    }
    if (CameraVue)
    {
        Origine = CameraVue->GetActorLocation();
        Angle = CameraVue->GetActorRotation();
        PC->SetViewTarget(CameraVue);
    }
    Objets.Sort([](const AActor& A, const AActor& B){return A.Tags[1].LexicalLess(B.Tags[1]);});
    for (AActor* A : Objets)
    {
        const FString Type = A->Tags[0].ToString();
        const FVector L = A->GetActorLocation();
        const FVector2D P(L.X,L.Y);
        if (Type.StartsWith(TEXT("Guard")) || Type=="Worker" || Type=="Rider" || Type=="Cannon")
        {
            FSeuilUnite& U = Troupe.AddDefaulted_GetRef();
            U.Corps = A;
            U.Position = P;
            U.Altitude = L.Z;
            U.Metier = Type=="Worker" ? EMetier::Villageois : Type=="Rider" ? EMetier::Cavalier :
                Type=="Cannon" ? EMetier::Canon : EMetier::Garde;
            A->SetActorEnableCollision(false);
            continue;
        }
        if (Type=="Coast") continue;
        const bool Arbre = Type=="Cypress", Etal = Type=="Bazaar";
        if (Arbre || Etal) Sites.Add(FSeuilSite{A,P,Arbre?100:125,Arbre});
        const FVector2D Rayon = Arbre ? FVector2D(59,59) : Etal ? FVector2D(175,90) :
            Type=="Hall" ? FVector2D(642,582) : Type=="Keep" ? FVector2D(809,795) :
            Type=="Barracks" ? FVector2D(360,363) : FVector2D(306,306);
        for (int32 X=-23; X<=19; ++X)
        for (int32 Y=-20; Y<=21; ++Y)
        {
            const FIntPoint C(X,Y);
            const FVector2D D = Centre(C)-P;
            if (FMath::Abs(D.X)<Rayon.X && FMath::Abs(D.Y)<Rayon.Y) Murs.Add(C);
        }
    }
    Essai = FParse::Param(FCommandLine::Get(),TEXT("SeuilTest"));
    TestGalata = FParse::Param(FCommandLine::Get(),TEXT("SeuilGalata"));
    Carte=TestGalata;
    Masque = FParse::Param(FCommandLine::Get(),TEXT("SeuilPhoto"));
    FParse::Value(FCommandLine::Get(),TEXT("SeuilShot="),Capture);
    UE_LOG(LogTemp,Display,TEXT("SEUIL_INIT units=%d sites=%d camera=%d"),Troupe.Num(),Sites.Num(),CameraVue!=nullptr);
}

void ASeuilHUD::Annoncer(const FString& Texte)
{
    Message=Texte;
    Expiration=Horloge+60;
}

void ASeuilHUD::Selectionner(EMetier Genre)
{
    for (auto& U:Troupe) U.Selection = U.Metier==Genre;
}

// Recherche en largeur sur le quartier plat. Un ordre dans un obstacle
// rejoint la case libre accessible la plus proche de la destination.
bool ASeuilHUD::Trajet(FSeuilUnite& U, FVector2D But, EActionSeuil Etat)
{
    FIntPoint Debut=Case(U.Position), Fin=Case(But), Meilleur=Debut;
    TMap<FIntPoint,FIntPoint> Vus;
    Vus.Add(Debut,Debut);
    TArray<FIntPoint> Liste{Debut};
    const FIntPoint Voisins[]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
    for (int32 I=0; I<Liste.Num(); ++I)
    {
        const FIntPoint P=Liste[I];
        if ((Centre(P)-But).SizeSquared()<(Centre(Meilleur)-But).SizeSquared()) Meilleur=P;
        if (P==Fin) {Meilleur=P; break;}
        for (FIntPoint D:Voisins)
        {
            FIntPoint N=P+D;
            if (!DansQuartier(N) || Murs.Contains(N) || Vus.Contains(N)) continue;
            if (D.X && D.Y && (Murs.Contains(FIntPoint(P.X,N.Y)) || Murs.Contains(FIntPoint(N.X,P.Y)))) continue;
            Liste.Add(N);
            Vus.Add(N,P);
        }
    }
    if ((Centre(Meilleur)-But).Size()>245 && Etat!=EActionSeuil::Marche) return false;
    U.Chemin.Reset();
    if (Meilleur==Fin && Etat==EActionSeuil::Marche && !Murs.Contains(Fin))
        U.Chemin.Add(But);
    for (FIntPoint P=Meilleur; P!=Debut; P=Vus.FindChecked(P)) U.Chemin.Add(Centre(P));
    U.Etat=Etat;
    return true;
}

void ASeuilHUD::Ordre(FVector2D Cible, int32 Site)
{
    int32 Nombre=0, Rang=0;
    for (auto& U:Troupe) if (U.Selection) ++Nombre;
    if (!Nombre) { Annoncer(TEXT("Sélectionnez une unité")); return; }
    const int32 Largeur=FMath::CeilToInt(FMath::Sqrt(float(Nombre)));
    for (auto& U:Troupe)
    {
        if (!U.Selection) continue;
        const FVector2D Offset((Rang%Largeur-(Largeur-1)*.5)*135., (Rang/Largeur)*135.);
        if (Sites.IsValidIndex(Site) && U.Metier==EMetier::Villageois)
        {
            if (Sites[Site].Reserve<=0) {Annoncer(TEXT("Réserve épuisée")); continue;}
            if (U.Charge && U.Site!=Site)
            {
                Trajet(U,Depot,EActionSeuil::Retour);
                U.Prochain=Site;
                U.Poste=Sites[Site].Point+Offset.GetClampedToMaxSize(96.);
                DernierSite=Site;
                Annoncer(TEXT("Dépôt du chargement avant réaffectation"));
                continue;
            }
            if (Trajet(U,Sites[Site].Point+Offset.GetClampedToMaxSize(96.),EActionSeuil::VersSite))
            {
                if (U.Site!=Site || U.Travail<0) U.Travail=0;
                U.Prochain=-1;
                U.Site=Site;
                U.Poste=Sites[Site].Point+Offset.GetClampedToMaxSize(96.);
                DernierSite=Site;
            }
            else Annoncer(TEXT("Accès bloqué"));
        }
        else Trajet(U,Cible+Offset,EActionSeuil::Marche);
        ++Rang;
    }
}

void ASeuilHUD::Recruter()
{
    if (Vivres<PrixVivres || Bois<PrixBois) { Annoncer(TEXT("Il faut 35 vivres et 10 bois")); return; }
    if (File>=5 || Troupe.Num()+File>=60) { Annoncer(TEXT("Effectif complet")); return; }
    Vivres-=PrixVivres;
    Bois-=PrixBois;
    if (File++==0) Formation=Duree;
    Annoncer(TEXT("La caserne forme un veilleur"));
}

void ASeuilHUD::Foire(bool Port)
{
    if (Marche>0) { Annoncer(TEXT("Le marché est déjà ouvert")); return; }
    if (Port && Vivres<35) { Annoncer(TEXT("Il faut 35 vivres pour Galata")); return; }
    if (!Port && Bois<10) { Annoncer(TEXT("Il faut 10 bois pour les étals")); return; }
    Galata=Port;
    if (Port) Vivres-=35;
    else Bois-=10;
    Marche=45*Frequence;
    Annoncer(Port ? TEXT("Chantiers de Galata   ·   Coupe doublée pendant 45 s") : TEXT("Foire du Bosphore   ·   Collecte de vivres doublée pendant 45 s"));
}

void ASeuilHUD::Avancer()
{
    ++Horloge;
    for (auto& U:Troupe)
    {
        if (U.Etat==EActionSeuil::Repos) continue;
        if (U.Etat==EActionSeuil::Recolte)
        {
            FSeuilSite& S=Sites[U.Site];
            U.Travail+=(S.Bois?65:52)*(Marche>0 && Galata==S.Bois ? 2 : 1);
            if (U.Travail>=100*Frequence && S.Reserve>0)
            {
                ++U.Charge;
                --S.Reserve;
                U.Travail-=100*Frequence;
            }
            if (U.Charge>=Capacite || S.Reserve==0)
            {
                if (!U.Charge || !Trajet(U,Depot,EActionSeuil::Retour)) U.Etat=EActionSeuil::Repos;
            }
            continue;
        }
        if (U.Chemin.IsEmpty())
        {
            if (U.Etat==EActionSeuil::Retour)
            {
                FSeuilSite& S=Sites[U.Site];
                (S.Bois?Bois:Vivres)+=U.Charge;
                ++Livraisons;
                U.Charge=0;
                if (U.Prochain>=0)
                {
                    U.Site=U.Prochain;
                    U.Prochain=-1;
                    U.Travail=0;
                }
                if (Sites[U.Site].Reserve<=0 || !Trajet(U,U.Poste,EActionSeuil::VersSite))
                {
                    U.Etat=EActionSeuil::Repos;
                    U.Travail=0;
                }
            }
            else U.Etat=U.Etat==EActionSeuil::VersSite?EActionSeuil::Recolte:EActionSeuil::Repos;
            U.Corps->SetActorLocation(FVector(U.Position,U.Altitude));
            continue;
        }
        FVector2D Delta=U.Chemin.Last()-U.Position;
        const double Vitesse=U.Metier==EMetier::Cavalier ? 24 : U.Metier==EMetier::Canon ? 8 : 13;
        U.Position+=Delta.GetSafeNormal()*FMath::Min(Delta.Size(),Vitesse);
        if (Delta.Size()<=Vitesse) U.Chemin.Pop();
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X))-90.;
        const double Pas=U.Metier==EMetier::Canon ? 0. : FMath::Sin(Horloge*.67+U.Altitude);
        U.Corps->SetActorLocationAndRotation(FVector(U.Position,U.Altitude+2*FMath::Abs(Pas)),FRotator(Pas,Yaw,0));
    }
    if (Marche>0) --Marche;
    if (File>0 && --Formation<=0)
    {
        --File;
        Formation=File?Duree:0;
        const auto* Modele=Troupe.FindByPredicate([](const auto& U){ return U.Metier==EMetier::Garde; });
        if (!Modele) return;
        FActorSpawnParameters Param;
        Param.Template=Modele->Corps;
        Param.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Soldat=GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),FVector(Sortie,0),FRotator::ZeroRotator,Param);
        if (!Soldat) { Vivres+=PrixVivres; Bois+=PrixBois; return; }
        auto& U=Troupe.AddDefaulted_GetRef();
        U.Corps=Soldat;
        U.Position=Sortie;
        Trajet(U,FVector2D(-1900.+(Recrues%5)*110,1200.+(Recrues/5)*100),EActionSeuil::Marche);
        ++Recrues;
        Annoncer(TEXT("Veilleur prêt devant la caserne"));
    }
}

void ASeuilHUD::Controles(float Delta)
{
    auto* PC=GetOwningPlayerController();
    if (PC->WasInputKeyJustPressed(EKeys::F)) Selectionner(EMetier::Villageois);
    if (PC->WasInputKeyJustPressed(EKeys::G)) Selectionner(EMetier::Garde);
    if (PC->WasInputKeyJustPressed(EKeys::R)) Recruter();
    if (PC->WasInputKeyJustPressed(EKeys::M)) Foire();
    if (PC->WasInputKeyJustPressed(EKeys::V)) Carte=!Carte;
    if (PC->WasInputKeyJustPressed(EKeys::B)) Foire(true);
    if (PC->WasInputKeyJustPressed(EKeys::Tab)) Masque=!Masque;
    if (CameraVue)
    {
        FVector L=CameraVue->GetActorLocation();
        FVector D(PC->IsInputKeyDown(EKeys::Right)-PC->IsInputKeyDown(EKeys::Left),
                  PC->IsInputKeyDown(EKeys::Down)-PC->IsInputKeyDown(EKeys::Up),0);
        const float Zoom=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        L+=D*Delta*1400+Angle.Vector()*Zoom*L.Z*.12;
        L.Z=FMath::Clamp(L.Z,200.,6200.);
        L.X=FMath::Clamp(L.X,-3600.,3800.);
        L.Y=FMath::Clamp(L.Y,-1100.,5800.);
        CameraVue->SetActorLocation(PC->WasInputKeyJustPressed(EKeys::Home)?Origine:L);
    }
    float X,Y;
    if (!PC->GetMousePosition(X,Y)) {Cadre=false; return;}
    FVector2D Souris(X,Y);
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        Depart=Souris;
        Cadre=true;
    }
    if (Cadre && PC->WasInputKeyJustReleased(EKeys::LeftMouseButton))
    {
        Cadre=false;
        FBox2D Rect(ForceInit);
        Rect+=Depart;
        Rect+=Souris;
        const bool Glisse=(Depart-Souris).Size()>9;
        FSeuilUnite* Proche=nullptr;
        double Distance=38;
        for (auto& U:Troupe)
        {
            FVector2D Ecran;
            U.Selection=false;
            if (!PC->ProjectWorldLocationToScreen(FVector(U.Position,97.),Ecran)) continue;
            if (Glisse) U.Selection=Rect.IsInsideOrOn(Ecran);
            else if ((Souris-Ecran).Size()<Distance)
            {
                Distance=(Souris-Ecran).Size();
                Proche=&U;
            }
        }
        if (Proche) Proche->Selection=true;
    }
    if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        FVector Rayon,Dir;
        if (!PC->DeprojectMousePositionToWorld(Rayon,Dir) || Dir.Z>=-.01) return;
        const FVector2D But(Rayon-Dir*(Rayon.Z/Dir.Z));
        int32 Index=-1;
        double Distance=1.;
        for (int32 I=0; I<Sites.Num(); ++I)
        {
            const auto& S=Sites[I];
            const FVector2D Haut=S.Point-FVector2D(Dir)*(S.Bois?650.:239.)/Dir.Z;
            const FVector2D Segment=Haut-S.Point;
            const double T=FMath::Clamp(((But-S.Point)|Segment)/FMath::Max(1.,Segment.SizeSquared()),0.,1.);
            const double Ecart=(But-S.Point-T*Segment).Size()/(S.Bois?106.:169.);
            if (Ecart<Distance) {Distance=Ecart; Index=I;}
        }
        Ordre(But,Index);
    }
}

void ASeuilHUD::Scenario()
{
    const int32 Arbre=Sites.IndexOfByPredicate([](const auto& S){return S.Bois;});
    const int32 Etal=Sites.IndexOfByPredicate([](const auto& S){return !S.Bois;});
    if (Arbre<0 || Etal<0 || Troupe.Num()<11) return;
    if (Horloge==0)
    {
        Foire(TestGalata);
        Recruter(); // doit échouer après paiement des étals
        Selectionner(EMetier::Villageois);
        Troupe[3].Selection=Troupe[4].Selection=false;
        Ordre(Sites[Etal].Point,Etal);
        for (auto& U:Troupe) U.Selection=false;
        Troupe[3].Selection=Troupe[4].Selection=true;
        Ordre(Sites[Arbre].Point,Arbre);
        Selectionner(EMetier::Garde);
        Ordre(FVector2D(830,690),-1);
    }
    if (Horloge>=500 && !File && !Recrues && Vivres>=PrixVivres && Bois>=PrixBois) Recruter();
    if (Horloge==720)
    {
        const bool OK=Recrues==1 && Vivres>=(TestGalata?0:35) && Bois>=(TestGalata?30:10) && Livraisons>=5 &&
            Sites[Etal].Reserve<=(TestGalata?95:65) && Sites[Arbre].Reserve<=(TestGalata?60:80) &&
            Troupe[10].Etat==EActionSeuil::Repos && Marche==180 && Galata==TestGalata;
        UE_LOG(LogTemp,Display,TEXT("SEUIL_TEST %s food=%d wood=%d deliveries=%d new=%d fair=%d"),
            OK?TEXT("OK"):TEXT("FAIL"),Vivres,Bois,Livraisons,Recrues,Marche);
        Selectionner(EMetier::Villageois);
    }
}

void ASeuilHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Essai) Controles(DeltaSeconds);
    Temps+=FMath::Min(DeltaSeconds,.15f)*(Essai?9.:1.);
    while (Temps>=1./Frequence)
    {
        if (Essai) Scenario();
        Avancer();
        Temps-=1./Frequence;
    }
    if (!Capture.IsEmpty() && Horloge>=(Essai?735:65))
    {
        FScreenshotRequest::RequestScreenshot(Capture,true,false);
        Capture.Reset();
    }
}

void ASeuilHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || Masque) return;
    auto* PC=GetOwningPlayerController();
    const float K=FMath::Clamp(Canvas->SizeX/1600.f,.65f,1.55f);
    const float H=Canvas->SizeY/K;
    const FLinearColor Fond(.006f,.022f,.026f,.92f), Or(.95f,.65f,.24f), Jade(.19f,.89f,.72f), Ivoire(1.f,.94f,.79f);
    auto Panneau=[&](float X,float Y,float W,float Hauteur){
        DrawRect(Fond,X*K,Y*K,W*K,Hauteur*K);
        DrawRect(Or,X*K,Y*K,2*K,Hauteur*K);
    };
    auto Ecrire=[&](const FString& T,float X,float Y,FLinearColor C,float Taille=1.f){
        DrawText(T,C,X*K,Y*K,GEngine->GetLargeFont(),K*Taille);
    };
    int32 N=0, Charge=0;
    for (auto& U:Troupe)
    {
        if (!U.Selection) continue;
        ++N;
        Charge+=U.Charge;
        FVector2D Avant=FVector2D::ZeroVector;
        bool Visible=false;
        for (int32 I=0; I<=24; ++I)
        {
            FVector2D P;
            const double A=I*UE_TWO_PI/24.;
            if (PC->ProjectWorldLocationToScreen(FVector(U.Position+FVector2D(FMath::Cos(A),FMath::Sin(A))*49.,3.),P))
            {
                if (Visible) DrawLine(Avant.X,Avant.Y,P.X,P.Y,Jade,1.6f*K);
                Avant=P;
                Visible=true;
            }
            else Visible=false;
        }
    }
    if (Cadre)
    {
        float X,Y;
        if (PC->GetMousePosition(X,Y))
            DrawRect(FLinearColor(.1f,.76f,.63f,.19f),Depart.X,Depart.Y,X-Depart.X,Y-Depart.Y);
    }
    Panneau(24,22,596,62);
    Ecrire(TEXT("CONSTANTINOPLE"),40,32,Or,.91f);
    Ecrire(TEXT("Les Royaumes du Seuil"),40,55,Ivoire,.75f);
    Ecrire(FString::Printf(TEXT("Vivres  %d      Bois  %d      Unités  %d"),Vivres,Bois,Troupe.Num()),252,42,Ivoire,1.03f);
    if (Marche || File)
    {
        Panneau(24,89,405,36);
        Ecrire(FString::Printf(TEXT("%s  %d s      Caserne  %d en formation"),Galata?TEXT("Galata"):TEXT("Foire"),(Marche+19)/20,File),40,96,Jade,.9f);
        if (File) DrawRect(Or,24*K,123*K,405*K*(1-Formation/float(Duree)),3*K);
    }
    if (Carte)
    {
        static const TArray<Corne::FSegment> Traits=Corne::Tracer();
        const float X=Canvas->SizeX/K-456, Y=76, Pas=2.5;
        Panneau(X-16,Y-54,432,450);
        Ecrire(TEXT("LES DEUX RIVES"),X,Y-40,Or,1.05f);
        Ecrire(TEXT("[V] Fermer"),X+315,Y-37,Ivoire,.79f);
        DrawRect(FLinearColor(.29f,.22f,.122f),X*K,Y*K,400*K,300*K);
        for (auto T:Traits)
            DrawRect(T.Pont?Or:FLinearColor(.013f,.115f,.142f),(X+T.X*Pas)*K,(Y+T.Y*Pas)*K,T.N*Pas*K,Pas*K+.4f);
        for(int32 I=32; I<101; ++I)
            if (FMath::Abs(I-50)>1 && FMath::Abs(I-63)>1 && FMath::Abs(I-81)>1)
                DrawRect(Fond,(X+65*Pas)*K,(Y+I*Pas)*K,3.8f*K,Pas*K);
        for(FIntPoint P:{FIntPoint(98,68),FIntPoint(94,35)})
            DrawRect(Or,(X+P.X*Pas-4)*K,(Y+P.Y*Pas-4)*K,8*K,8*K);
        Ecrire(TEXT("Galata"),X+174,Y+63,Ivoire,.81f);
        Ecrire(TEXT("Corne d’Or"),X+66,Y+91,Ivoire,.78f);
        Ecrire(TEXT("Bosphore"),X+289,Y+108,Ivoire,.78f);
        Ecrire(TEXT("Sainte-Sophie"),X+183,Y+177,Ivoire,.77f);
        Ecrire(TEXT("Mer de Marmara"),X+128,Y+262,Jade,.85f);
        Ecrire(TEXT("Choisir un marché pour 45 secondes"),X,Y+314,Or,.91f);
        Ecrire(TEXT("[M] Bosphore   ·   Vivres × 2 pour 10 bois"),X,Y+341,Ivoire,.83f);
        Ecrire(TEXT("[B] Galata   ·   Bois × 2 pour 35 vivres"),X,Y+363,Ivoire,.83f);
    }
    Panneau(24,H-103,840,80);
    Ecrire(FString::Printf(TEXT("Sélection  %d      Transport  %d"),N,Charge),40,H-92,Jade,.89f);
    if (Horloge<Expiration) Ecrire(Message,321,H-92,Or,.8f);
    else if (Sites.IsValidIndex(DernierSite))
    {
        auto& S=Sites[DernierSite];
        Ecrire(FString::Printf(TEXT("Dernier ordre   ·   %s   %d restants"),S.Bois?TEXT("Cyprès"):TEXT("Étal"),S.Reserve),350,H-92,Or,.83f);
    }
    Ecrire(TEXT("[F] Villageois      [G] Gardes      [Clic droit] Déplacer ou récolter      [V] Carte      [Tab] Interface"),40,H-67,Ivoire,.81f);
    Ecrire(TEXT("[R] Former un veilleur   35 vivres + 10 bois       [M] Foire du Bosphore   10 bois"),40,H-47,Ivoire,.81f);
}
