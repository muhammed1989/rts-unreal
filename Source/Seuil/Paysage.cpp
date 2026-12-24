#include "Paysage.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr int32 Largeur = FPaysage::Largeur;
constexpr int32 Profondeur = FPaysage::Profondeur;
constexpr int32 Total = Largeur * Profondeur;
constexpr double Pas = FPaysage::Pas;
constexpr double NiveauEau = -60.0;
enum class EAspect { Vallee, Plateaux, Salines };

struct FEntreeAtlas
{
    FString Fichier;
    FString Nom;
    EAspect Aspect;
};

TArray<FEntreeAtlas> LireAtlas()
{
    TArray<FString> Lignes;
    if (!FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectContentDir() / TEXT("Vallees/Atlas.csv")))
        || Lignes.IsEmpty() || Lignes[0] != TEXT("fichier,nom,paysage"))
    {
        return {};
    }

    TArray<FEntreeAtlas> Resultat;
    for (int32 I = 1; I < Lignes.Num(); ++I)
    {
        TArray<FString> Champs;
        Lignes[I].ParseIntoArray(Champs, TEXT(","), false);
        if (Champs.Num() != 3 || Champs[1].IsEmpty() || FPaths::GetCleanFilename(Champs[0]) != Champs[0]
            || !Champs[0].EndsWith(TEXT(".csv")))
        {
            return {};
        }

        EAspect Aspect = EAspect::Vallee;
        if (Champs[2] == TEXT("plateaux")) Aspect = EAspect::Plateaux;
        else if (Champs[2] == TEXT("salines")) Aspect = EAspect::Salines;
        else if (Champs[2] != TEXT("vallee")) return {};
        Resultat.Add({MoveTemp(Champs[0]), MoveTemp(Champs[1]), Aspect});
    }
    return Resultat;
}

enum ESol { Libre, Eau, Falaise, Gue, Bois, Vivres, Or, Pierre };

bool DansCarte(int32 X, int32 Y)
{
    return X >= 0 && X < Largeur && Y >= 0 && Y < Profondeur;
}

bool Praticable(int32 Type)
{
    return Type == Libre || Type == Gue;
}

int32 Index(int32 X, int32 Y)
{
    return X + Y * Largeur;
}

bool Munir(TArray<int32>& Sol, TArray<int32>& Hauteur, const FString& Fichier)
{
    TArray<FString> Lignes;
    if (!FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectContentDir() / TEXT("Vallees") / Fichier))
        || Lignes.Num() != Total + 1 || Lignes[0] != TEXT("x,y,sol,hauteur_cm"))
    {
        return false;
    }

    Sol.Reserve(Total);
    Hauteur.Reserve(Total);
    for (int32 I = 0; I < Total; ++I)
    {
        TArray<FString> Champs;
        Lignes[I + 1].ParseIntoArray(Champs, TEXT(","), false);
        int32 X, Y, Type, Z;
        if (Champs.Num() != 4 || !LexTryParseString(X, *Champs[0]) || !LexTryParseString(Y, *Champs[1])
            || !LexTryParseString(Type, *Champs[2]) || !LexTryParseString(Z, *Champs[3])
            || X != I % Largeur || Y != I / Largeur || Type < Libre || Type > Pierre)
        {
            return false;
        }
        Sol.Add(Type);
        Hauteur.Add(Z);
    }
    return true;
}

double Altitude(const TArray<int32>& Hauteur, double X, double Y)
{
    X = FMath::Clamp(X, 0.0, double(Largeur - 1));
    Y = FMath::Clamp(Y, 0.0, double(Profondeur - 1));
    const int32 Gauche = FMath::FloorToInt(X);
    const int32 Haut = FMath::FloorToInt(Y);
    const int32 Droite = FMath::Min(Gauche + 1, Largeur - 1);
    const int32 Bas = FMath::Min(Haut + 1, Profondeur - 1);
    return FMath::Lerp(
        FMath::Lerp(double(Hauteur[Index(Gauche, Haut)]), double(Hauteur[Index(Droite, Haut)]), X - Gauche),
        FMath::Lerp(double(Hauteur[Index(Gauche, Bas)]), double(Hauteur[Index(Droite, Bas)]), X - Gauche), Y - Haut);
}

struct FGeometrie
{
    TArray<FVector> Sommets;
    TArray<int32> Triangles;
    TArray<FVector> Normales;
    TArray<FLinearColor> Couleurs;

    int32 Ajouter(const FVector& Position, const FVector& Normale, const FLinearColor& Couleur)
    {
        Normales.Add(Normale);
        Couleurs.Add(Couleur);
        return Sommets.Add(Position);
    }

    void Triangle(int32 A, int32 B, int32 C)
    {
        Triangles.Append({A, C, B});
    }

    void Envoyer(UProceduralMeshComponent& Composant, int32 Section, UMaterialInterface* Materiau, bool Collision) const
    {
        Composant.CreateMeshSection_LinearColor(Section, Sommets, Triangles, Normales, {}, Couleurs, {}, Collision, false);
        Composant.SetMaterial(Section, Materiau);
    }
};

FLinearColor Teinte(int32 Type, int32 Z, bool Sentier, float Variation, EAspect Aspect)
{
    FLinearColor Prairie = FMath::Lerp(FLinearColor(.13f, .19f, .052f), FLinearColor(.30f, .29f, .10f), Variation);
    FLinearColor Roche(.27f, .24f, .20f);
    if (Aspect == EAspect::Plateaux)
    {
        Prairie = FMath::Lerp(FLinearColor(.24f, .145f, .078f), FLinearColor(.41f, .27f, .13f), Variation);
        Roche = FMath::Lerp(FLinearColor(.22f, .11f, .071f), FLinearColor(.42f, .22f, .121f), .5f + .5f * FMath::Sin(Z * .027f));
    }
    if (Aspect == EAspect::Salines)
    {
        Prairie = FMath::Lerp(FLinearColor(.22f, .245f, .13f), FLinearColor(.49f, .43f, .28f), Variation);
        Roche = FLinearColor(.42f, .38f, .30f);
    }
    FLinearColor Couleur = FMath::Lerp(Prairie, Roche, FMath::Clamp((Z - 550) / 1350.f, 0.f, 1.f));
    if (Type == Eau || Type == Gue) Couleur = FLinearColor(0.23f, 0.22f, 0.15f);
    if (Type == Falaise) Couleur = Roche * (0.76f + 0.42f * Variation);
    if (Type == Bois) Couleur = FLinearColor(0.095f, 0.126f, 0.041f) * (0.80f + 0.4f * Variation);
    if (Type == Vivres) Couleur = FLinearColor(0.30f, 0.23f, 0.081f);
    if (Type == Or || Type == Pierre) Couleur = Roche;
    if (Sentier && Type == Libre) Couleur = FMath::Lerp(Couleur, FLinearColor(0.29f, 0.205f, 0.111f), 0.8f);
    Couleur.A = 1.f;
    return Couleur;
}

void Tuile(FGeometrie& Terrain, const TArray<int32>& Hauteur, int32 X, int32 Y, const FLinearColor& Couleur)
{
    const int32 Premier = Terrain.Sommets.Num();
    constexpr int32 N=8;
    for (int32 DY = -4; DY <= 4; ++DY)
    for (int32 DX = -4; DX <= 4; ++DX)
    {
        const double U = X + DX / 8.;
        const double V = Y + DY / 8.;
        const FVector Normale(
            Altitude(Hauteur, U - .25, V) - Altitude(Hauteur, U + .25, V),
            Altitude(Hauteur, U, V - .25) - Altitude(Hauteur, U, V + .25),
            Pas * .5);
        const FVector2D Q(U,V);
        float Bruit=FMath::PerlinNoise2D(Q*2.7)+.62f*FMath::PerlinNoise2D(Q*7.33);
        const float Route=FMath::Abs(V-24.-2.2*FMath::Sin((U-10.)*PI/44.)+.23*Bruit);
        FLinearColor C=Couleur;
        if(U>8 && U<55 && Route<.85f) C=FMath::Lerp(C,FLinearColor(.32f,.19f,.094f),FMath::Clamp((.85f-Route)*2.8f,0.f,1.f));
        const float Ombre=FMath::Clamp(FMath::Min((Q-FVector2D(9,24)).Size(),(Q-FVector2D(54,24)).Size())*.42+.22,.28,1.);
        C*=Ombre*(.76f+.49f*Bruit+.19f*FMath::PerlinNoise2D(Q*.9));
        Terrain.Ajouter({U * Pas, V * Pas, Altitude(Hauteur, U, V)+Bruit*4}, Normale.GetSafeNormal(), C);
    }
    for (int32 DY = 0; DY < N; ++DY)
    for (int32 DX = 0; DX < N; ++DX)
    {
        const int32 A = Premier + DX + DY * (N+1);
        Terrain.Triangle(A, A + 1, A + N+2);
        Terrain.Triangle(A, A + N+2, A + N+1);
    }
}

void SurfaceEau(FGeometrie& Riviere, int32 X, int32 Y, int32 Type)
{
    const int32 Premier = Riviere.Sommets.Num();
    for (const FIntPoint Coin : {FIntPoint(-1, -1), FIntPoint(1, -1), FIntPoint(1, 1), FIntPoint(-1, 1)})
    {
        const double U = X + Coin.X * .5;
        const double V = Y + Coin.Y * .5;
        const float Onde = 0.5f + 0.5f * FMath::Sin(U * 1.7 + V * 2.4 + FMath::Sin(V * 3.2));
        const FLinearColor Profond(0.019f, 0.126f, 0.147f);
        const FLinearColor PeuProfond(0.078f, 0.244f, 0.208f);
        const FLinearColor Couleur = FMath::Lerp(Profond, PeuProfond, (Type == Gue ? .53f : .06f) + Onde * .28f);
        Riviere.Ajouter({U * Pas + 82.*FMath::Sin(2.4*V+U), V * Pas + 62.*FMath::Cos(1.7*U+V), NiveauEau}, FVector::UpVector, Couleur);
    }
    Riviere.Triangle(Premier, Premier + 1, Premier + 2);
    Riviere.Triangle(Premier, Premier + 2, Premier + 3);
}

void Facette(FGeometrie& Decor, const FVector& A, const FVector& B, const FVector& C, FLinearColor Couleur)
{
    const FVector Normale = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
    const int32 Premier = Decor.Ajouter(A, Normale, Couleur);
    Decor.Ajouter(B, Normale, Couleur);
    Decor.Ajouter(C, Normale, Couleur);
    Decor.Triangle(Premier, Premier + 1, Premier + 2);
}

void Bloc(FGeometrie& Decor, FRandomStream& Alea, const FVector& Centre, double Rayon, double Taille, FLinearColor Couleur)
{
    constexpr int32 Cotes = 6;
    FVector Base[Cotes];
    FVector Epaule[Cotes];
    const double Rotation = Alea.FRandRange(0, 2 * PI);
    for (int32 I = 0; I < Cotes; ++I)
    {
        const double Angle = Rotation + I * 2 * PI / Cotes;
        const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0);
        const double LargeurLocale = Rayon * Alea.FRandRange(.76f, 1.22f);
        Base[I] = Centre + Direction * (LargeurLocale * .75) - FVector(0, 0, Rayon * .20);
        Epaule[I] = Centre + Direction * LargeurLocale + FVector(0, 0, Taille * Alea.FRandRange(.26f, .64f));
    }

    const FVector Sommet = Centre + FVector(Rayon * .22, -Rayon * .13, Taille);
    for (int32 I = 0; I < Cotes; ++I)
    {
        const int32 J = (I + 1) % Cotes;
        const float Facteur = Alea.FRandRange(.68f, 1.20f);
        const FLinearColor Face(Couleur.R * Facteur, Couleur.G * Facteur, Couleur.B * Facteur);
        Facette(Decor, Base[I], Base[J], Epaule[J], Face);
        Facette(Decor, Base[I], Epaule[J], Epaule[I], Face);
        Facette(Decor, Epaule[I], Epaule[J], Sommet, Face);
    }
}

void Planter(UInstancedStaticMeshComponent& Cypress, FGeometrie& Decor, const TArray<int32>& Hauteur, int32 X, int32 Y, int32 Type, FRandomStream& Alea, EAspect Aspect)
{
    if (Type == Bois)
    {
        const double Taille = Alea.FRandRange(.38f, .83f);
        const FVector Position(X * Pas, Y * Pas, Hauteur[Index(X, Y)]);
        Cypress.AddInstance(FTransform(FRotator(0, Alea.FRandRange(0, 360), 0), Position, FVector(Taille)));
        return;
    }
    if (Type != Vivres && Type != Or && Type != Pierre && Type != Falaise)
    {
        return;
    }
    if (Type == Falaise && Alea.FRand() < .78f)
    {
        return;
    }

    const int32 Nombre = Type == Vivres ? 4 : (Type == Falaise ? 2 : 3);
    FLinearColor TeinteBloc = Type == Or ? FLinearColor(.51f, .31f, .055f)
        : Type == Vivres ? FLinearColor(.16f, .27f, .055f) : FLinearColor(.29f, .30f, .30f);
    if (Type == Falaise || Type == Pierre)
    {
        const FLinearColor PierreLocale = Aspect == EAspect::Plateaux ? FLinearColor(.44f, .24f, .133f)
            : Aspect == EAspect::Salines ? FLinearColor(.53f, .45f, .33f) : FLinearColor(.39f, .34f, .24f);
        TeinteBloc = FMath::Lerp(TeinteBloc, PierreLocale, Alea.FRand());
    }
    for (int32 I = 0; I < Nombre; ++I)
    {
        const double U = X + Alea.FRandRange(-.30f, .30f);
        const double V = Y + Alea.FRandRange(-.30f, .30f);
        const FVector Centre(U * Pas, V * Pas, Altitude(Hauteur, U, V));
        const double Rayon = Alea.FRandRange(34, 69) * (Type == Falaise ? 1.75 : 1.0);
        const double Profil = Type == Falaise ? Alea.FRandRange(.65f, 2.35f) : Alea.FRandRange(.57f, 1.45f);
        Bloc(Decor, Alea, Centre, Rayon, Rayon * Profil, TeinteBloc);
        if (Type == Vivres)
        {
            Bloc(Decor, Alea, Centre + FVector(Rayon * .28, 0, Rayon * .75), Rayon * .26, Rayon * .36,
                FLinearColor(.52f, .093f, .051f));
        }
    }
}

void Eclairer(UWorld* Monde, TArray<TWeakObjectPtr<AActor>>& Acteurs)
{
    if (!TActorIterator<ADirectionalLight>(Monde))
    {
        ADirectionalLight* Soleil = Monde->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-47, -38, 0));
        if (Soleil)
        {
            Acteurs.Add(Soleil);
            UDirectionalLightComponent* Lumiere = Soleil->FindComponentByClass<UDirectionalLightComponent>();
            Lumiere->SetMobility(EComponentMobility::Movable);
            Lumiere->SetIntensity(4.f);
            Lumiere->SetLightColor(FLinearColor(1.f, .88f, .71f));
            Lumiere->SetAtmosphereSunLight(true);
        }

        // L'appoint représente la lumière diffuse renvoyée par le ciel et le terrain.
        ADirectionalLight* Appoint = Monde->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-28, 143, 0));
        if (Appoint)
        {
            Acteurs.Add(Appoint);
            UDirectionalLightComponent* Lumiere = Appoint->FindComponentByClass<UDirectionalLightComponent>();
            Lumiere->SetMobility(EComponentMobility::Movable);
            Lumiere->SetAtmosphereSunLight(false);
            Lumiere->SetCastShadows(false);
            Lumiere->SetIntensity(.88f);
            Lumiere->SetLightColor(FLinearColor(.72f, .84f, 1.f));
        }
    }

    if (!TActorIterator<ASkyAtmosphere>(Monde))
    {
        ASkyAtmosphere* Atmosphere = Monde->SpawnActor<ASkyAtmosphere>();
        if (Atmosphere) Acteurs.Add(Atmosphere);
    }

    if (!TActorIterator<ASkyLight>(Monde))
    {
        ASkyLight* Ciel = Monde->SpawnActor<ASkyLight>();
        if (Ciel)
        {
            Acteurs.Add(Ciel);
            USkyLightComponent* Lumiere = Ciel->GetLightComponent();
            Lumiere->SetMobility(EComponentMobility::Movable);
            Lumiere->SetIntensity(1.35f);
            Lumiere->SetLowerHemisphereColor(FLinearColor(.28f, .30f, .34f));
            Lumiere->SetLightColor(FLinearColor(.64f, .78f, 1.f));
            Lumiere->SetRealTimeCaptureEnabled(true);
        }
    }
}
}

TArray<FString> FPaysage::Cartes()
{
    TArray<FString> Noms;
    for (FEntreeAtlas& Entree : LireAtlas())
    {
        Noms.Add(MoveTemp(Entree.Nom));
    }
    return Noms;
}

bool FPaysage::BasesConnectees() const
{
    if (Sol.Num() != Total)
    {
        return false;
    }
    const int32 Depart = Index(BaseOuest.X, BaseOuest.Y);
    const int32 Arrivee = Index(BaseEst.X, BaseEst.Y);
    if (!Praticable(Sol[Depart]) || !Praticable(Sol[Arrivee]))
    {
        return false;
    }

    TBitArray<> Visite(false, Total);
    TArray<int32> File;
    File.Reserve(Total);
    File.Add(Depart);
    Visite[Depart] = true;
    const FIntPoint Directions[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int32 Tete = 0; Tete < File.Num(); ++Tete)
    {
        const int32 I = File[Tete];
        if (I == Arrivee)
        {
            return true;
        }
        for (const FIntPoint& D : Directions)
        {
            const int32 X = I % Largeur + D.X;
            const int32 Y = I / Largeur + D.Y;
            if (DansCarte(X, Y) && !Visite[Index(X, Y)] && Praticable(Sol[Index(X, Y)]))
            {
                const int32 J = Index(X, Y);
                Visite[J] = true;
                File.Add(J);
            }
        }
    }
    return false;
}

bool FPaysage::Creer(UWorld* Monde, int32 Carte)
{
    FPaysage Donnees;
    const TArray<FEntreeAtlas> Atlas = LireAtlas();
    if (!Monde || !Atlas.IsValidIndex(Carte) || !Munir(Donnees.Sol, Donnees.Hauteur, Atlas[Carte].Fichier)
        || !Donnees.BasesConnectees())
    {
        return false;
    }

    UMaterialInterface* Materiau = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SeuilU2/M_Relief.M_Relief"));
    if (!Materiau)
    {
        Materiau = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
    }
    UStaticMesh* Arbre = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/SeuilU2/Modeles/Cypress/Cypress/StaticMeshes/Cypress.Cypress"));
    if (!Materiau || !Arbre)
    {
        return false;
    }

    AActor* Support = Monde->SpawnActor<AActor>();
    if (!Support)
    {
        return false;
    }
    for (const TWeakObjectPtr<AActor>& Ancien : Acteurs)
    {
        if (Ancien.IsValid()) Ancien->Destroy();
    }
    Acteurs.Reset();
    Acteurs.Add(Support);
    Sol = MoveTemp(Donnees.Sol);
    Hauteur = MoveTemp(Donnees.Hauteur);

    UProceduralMeshComponent* Maillage = NewObject<UProceduralMeshComponent>(Support, TEXT("Terrain"));
    Support->SetRootComponent(Maillage);
    Support->AddInstanceComponent(Maillage);
    Maillage->RegisterComponent();

    UInstancedStaticMeshComponent* Cypress = NewObject<UInstancedStaticMeshComponent>(Support, TEXT("Cypress"));
    Cypress->SetupAttachment(Maillage);
    Cypress->SetStaticMesh(Arbre);
    Cypress->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Support->AddInstanceComponent(Cypress);
    Cypress->RegisterComponent();

    const EAspect Aspect = Atlas[Carte].Aspect;
    FGeometrie Terrain, Riviere, Decor;
    FRandomStream Alea(11939 + Carte);
    for (int32 Y = 0; Y < Profondeur; ++Y)
    for (int32 X = 0; X < Largeur; ++X)
    {
        const int32 I = Index(X, Y);
        const int32 Type = Sol[I];
        const double Courbe = FMath::Sin((X - 9.0) * PI / 45.0);
        const double Axe = Aspect == EAspect::Plateaux ? 24.0 - 7.0 * Courbe
            : Aspect == EAspect::Salines ? 24.0 + 5.0 * Courbe : 24.0 + 2.2 * FMath::Sin((X - 10.0) * PI / 44.0);
        const bool Sentier = X >= 9 && X <= 54 && FMath::Abs(Y - Axe) < 0.76;
        const float Nuance = .5f + .38f * FMath::Sin(X * .43 + FMath::Sin(Y * .51)) + Alea.FRandRange(-.10f, .10f);
        Tuile(Terrain, Hauteur, X, Y, Teinte(Type, Hauteur[I], Sentier && Aspect != EAspect::Vallee, Nuance, Aspect));
        if(!Sentier && Type==Libre)
        {
            FRandomStream Herbe(I+441);
            for(int32 J=0;J<17;++J)
            {
                double U=X+Herbe.FRand()-.5,V=Y+Herbe.FRand()-.5;
                const FVector Base(U*Pas,V*Pas,Altitude(Hauteur,U,V)-3);
                const FVector N(.12,.06,.99);
                for(int32 Brin=0;Brin<4;++Brin)
                {
                    FVector P=Base+FVector(Herbe.FRandRange(-17.f,17.f),Herbe.FRandRange(-17.f,17.f),0.);
                    int32 A=Decor.Ajouter(P,N,FLinearColor(.04f,.05f,.012f));
                    Decor.Ajouter(P+FVector(5,2,0),N,FLinearColor(.12f,.12f,.03f));
                    Decor.Ajouter(P+FVector(Herbe.FRandRange(-8.f,9.f),4,Herbe.FRandRange(10.f,29.f)),N,FLinearColor(.41f,.39f,.102f));
                    Decor.Triangle(A,A+1,A+2);
                }
            }
        }
        if (Type == Eau || Type == Gue)
        {
            SurfaceEau(Riviere, X, Y, Type);
        }
        Planter(*Cypress, Decor, Hauteur, X, Y, Type, Alea, Aspect);
    }
    Terrain.Envoyer(*Maillage, 0, Materiau, false);
    Riviere.Envoyer(*Maillage, 1, Materiau, false);
    Decor.Envoyer(*Maillage, 2, Materiau, false);
    Eclairer(Monde, Acteurs);
    return true;
}

