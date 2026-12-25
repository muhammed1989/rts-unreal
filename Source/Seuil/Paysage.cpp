#include "Paysage.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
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
enum class EAspect { Vallee, Plateaux, Salines, Istanbul, Rome, Athenes, Paris };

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
        else if (Champs[2] == TEXT("istanbul")) Aspect = EAspect::Istanbul;
        else if (Champs[2] == TEXT("rome")) Aspect = EAspect::Rome;
        else if (Champs[2] == TEXT("athenes")) Aspect = EAspect::Athenes;
        else if (Champs[2] == TEXT("paris")) Aspect = EAspect::Paris;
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

double CourbeMonotone(double A, double B, double C, double D, double T)
{
    const auto Pente = [](double Gauche, double Droite)
    {
        return Gauche * Droite > 0.0 ? 2.0 * Gauche * Droite / (Gauche + Droite) : 0.0;
    };
    return FMath::CubicInterp(B, Pente(B - A, C - B), C, Pente(C - B, D - C), T);
}

double Altitude(const TArray<int32>& Hauteur, double X, double Y)
{
    X = FMath::Clamp(X, 0.0, double(Largeur - 1));
    Y = FMath::Clamp(Y, 0.0, double(Profondeur - 1));
    const int32 Gauche = FMath::FloorToInt(X);
    const int32 Haut = FMath::FloorToInt(Y);
    double Lignes[4];
    for (int32 I = 0; I < 4; ++I)
    {
        const int32 Debut = FMath::Clamp(Haut + I - 1, 0, Profondeur - 1) * Largeur;
        const auto Z = [&](int32 Decalage) { return Hauteur[Debut + FMath::Clamp(Gauche + Decalage, 0, Largeur - 1)]; };
        Lignes[I] = CourbeMonotone(Z(-1), Z(0), Z(1), Z(2), X - Gauche);
    }
    return CourbeMonotone(Lignes[0], Lignes[1], Lignes[2], Lignes[3], Y - Haut);
}

double AxeSentier(double X, EAspect Aspect)
{
    constexpr double Centre = 42.0;
    constexpr double Debut = 12.0;
    constexpr double Fin = 99.0;
    const double Courbe = FMath::Sin((X - Debut) * PI / (Fin - Debut));
    switch (Aspect)
    {
        case EAspect::Plateaux: return Centre - 12.3 * Courbe;
        case EAspect::Salines: return Centre + 8.8 * Courbe;
        case EAspect::Istanbul: return Centre + 10.0 * Courbe;
        case EAspect::Rome: return Centre - 4.0 * Courbe;
        case EAspect::Athenes: return Centre - 7.0 * Courbe;
        case EAspect::Paris: return Centre;
        default: return Centre + 3.9 * Courbe;
    }
}

float TraceSentier(const FVector2D& Q, EAspect Aspect)
{
    const double Debut = FPaysage::BaseOuest.X;
    const double Fin = FPaysage::BaseEst.X;
    if (Q.X < Debut - 1.0 || Q.X > Fin + 1.0) return 0.f;
    const double Irregularite = .21 * FMath::PerlinNoise2D(Q * 1.22);
    const double Distance = FMath::Abs(Q.Y - AxeSentier(Q.X, Aspect) + Irregularite);
    const float Bord = FMath::SmoothStep(.38, 1.14, Distance);
    const float Extremite = FMath::SmoothStep(Debut - 1.0, Debut + .6, Q.X)
        * (1.0 - FMath::SmoothStep(Fin - .6, Fin + 1.0, Q.X));
    return (1.f - Bord) * Extremite;
}

TBitArray<> CasesMonuments(int32 Carte)
{
    TBitArray<> Resultat(false, Total);
    TArray<FString> Lignes;
    FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectContentDir() / TEXT("Vallees/Sites.csv")));
    for (int32 I = 1; I < Lignes.Num(); ++I)
    {
        TArray<FString> Champs;
        Lignes[I].ParseIntoArray(Champs, TEXT(","), false);
        int32 Numero, X, Y;
        if (Champs.Num() != 4 || !LexTryParseString(Numero, *Champs[0]) || Numero != Carte
            || !LexTryParseString(X, *Champs[1]) || !LexTryParseString(Y, *Champs[2])
            || X < 1 || X >= Largeur - 1 || Y < 1 || Y >= Profondeur - 1)
        {
            continue;
        }
        for (int32 J = -1; J <= 1; ++J)
        for (int32 K = -1; K <= 1; ++K)
        {
            Resultat[Index(X + K, Y + J)] = true;
        }
    }
    return Resultat;
}

struct FGeometrie
{
    TArray<FVector> Sommets;
    TArray<int32> Triangles;
    TArray<FVector> Normales;
    TArray<FLinearColor> Couleurs;
    TArray<FVector2D> UV0;

    int32 Ajouter(const FVector& Position, const FVector& Normale, const FLinearColor& Couleur)
    {
        Normales.Add(Normale);
        Couleurs.Add(Couleur);
        return Sommets.Add(Position);
    }

    void Triangle(int32 A, int32 B, int32 C)
    {
        Triangles.Add(A);
        Triangles.Add(C);
        Triangles.Add(B);
    }

    void Envoyer(UProceduralMeshComponent& Composant, int32 Section, UMaterialInterface* Materiau, bool Collision) const
    {
        Composant.CreateMeshSection_LinearColor(Section, Sommets, Triangles, Normales, UV0, Couleurs, {}, Collision, false);
        Composant.SetMaterial(Section, Materiau);
    }
};

FLinearColor Teinte(int32 Type, int32 Z, float Variation, EAspect Aspect)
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
    if (Aspect == EAspect::Istanbul)
    {
        Prairie = FMath::Lerp(FLinearColor(.124f, .191f, .065f), FLinearColor(.31f, .275f, .102f), Variation);
        Roche = FLinearColor(.34f, .30f, .23f);
    }
    if (Aspect == EAspect::Rome || Aspect == EAspect::Athenes)
    {
        Prairie = FMath::Lerp(FLinearColor(.19f, .22f, .087f), FLinearColor(.37f, .29f, .138f), Variation);
        Roche = Aspect == EAspect::Rome ? FLinearColor(.42f, .29f, .21f) : FLinearColor(.43f, .40f, .325f);
    }
    if (Aspect == EAspect::Paris)
    {
        Prairie = FMath::Lerp(FLinearColor(.109f, .187f, .073f), FLinearColor(.23f, .29f, .128f), Variation);
        Roche = FLinearColor(.27f, .26f, .228f);
    }
    FLinearColor Couleur = FMath::Lerp(Prairie, Roche, FMath::Clamp((Z - 550) / 1350.f, 0.f, 1.f));
    if (Type == Eau || Type == Gue) Couleur = FLinearColor(.24f, .22f, .15f);
    if (Type == Falaise) Couleur = Roche * (0.76f + 0.42f * Variation);
    if (Type == Bois) Couleur = FMath::Lerp(Couleur, FLinearColor(.10f, .14f, .045f), .62f);
    if (Type == Vivres) Couleur = FMath::Lerp(Couleur, FLinearColor(.30f, .23f, .081f), .39f);
    if (Type == Or || Type == Pierre) Couleur = FMath::Lerp(Couleur, Roche, .47f);
    Couleur.A = 1.f;
    return Couleur;
}

template <typename T>
T Fondre(const TArray<T>& Champ, FVector2D Q)
{
    Q.X = FMath::Clamp(Q.X, 0.0, double(Largeur - 1));
    Q.Y = FMath::Clamp(Q.Y, 0.0, double(Profondeur - 1));
    const int32 X = FMath::FloorToInt(Q.X);
    const int32 Y = FMath::FloorToInt(Q.Y);
    const int32 Droite = FMath::Min(X + 1, Largeur - 1);
    const int32 Bas = FMath::Min(Y + 1, Profondeur - 1);
    const float U = FMath::SmoothStep(0.0, 1.0, Q.X - X);
    const float V = FMath::SmoothStep(0.0, 1.0, Q.Y - Y);
    return FMath::Lerp(FMath::Lerp(Champ[Index(X, Y)], Champ[Index(Droite, Y)], U),
        FMath::Lerp(Champ[Index(X, Bas)], Champ[Index(Droite, Bas)], U), V);
}

double Relief(const TArray<int32>& Hauteur, const FVector2D& Q)
{
    const double Z = Altitude(Hauteur, Q.X, Q.Y);
    const double DistanceBase = FMath::Min(FVector2D::Distance(Q, FVector2D(FPaysage::BaseOuest.X, FPaysage::BaseOuest.Y)),
        FVector2D::Distance(Q, FVector2D(FPaysage::BaseEst.X, FPaysage::BaseEst.Y)));
    const double Agitation = FMath::SmoothStep(4.0, 6.0, DistanceBase);
    const double Ancrage = FMath::Abs(FMath::Sin(PI * Q.X) * FMath::Sin(PI * Q.Y));
    return Z + 21.0 * Ancrage * Agitation * FMath::PerlinNoise2D(Q * .81);
}

void TriangleEau(FGeometrie& Riviere, const FVector& A, const FVector& B, const FVector& C,
    const float (&Immersion)[3], EAspect Aspect)
{
    const FVector Sommets[] = {A, B, C};
    FVector Contour[4];
    float Bord[4];
    int32 Nombre = 0;
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector& P = Sommets[I];
        const FVector& Q = Sommets[(I + 1) % 3];
        const float Projet = Immersion[I];
        const float Voisin = Immersion[(I + 1) % 3];
        const bool DansEau = Projet > 0.f;
        if (DansEau)
        {
            Bord[Nombre] = Projet;
            Contour[Nombre++] = P;
        }
        if (DansEau != (Voisin > 0.f))
        {
            Bord[Nombre] = 0.f;
            Contour[Nombre++] = FMath::Lerp(P, Q, Projet / (Projet - Voisin));
        }
    }
    if (Nombre < 3) return;

    const int32 Premier = Riviere.Sommets.Num();
    for (int32 I = 0; I < Nombre; ++I)
    {
        const FVector& P = Contour[I];
        const FVector2D Q(P.X / Pas, P.Y / Pas);
        const float ProfondeurEau = FMath::SmoothStep(0.f, 115.f, Bord[I]);
        const float Veine = FMath::PerlinNoise2D(FVector2D(Q.X * .47 + Q.Y * .21, Q.Y * .16 - Q.X * .12));
        const float Remous = FMath::PerlinNoise2D(FVector2D(Q.X * 1.04 - Q.Y * .32, Q.Y * .55 + Q.X * .41));
        const float Ecume = (1.f - FMath::SmoothStep(0.f, 16.f, Bord[I]))
            * FMath::SmoothStep(.13f, .52f, Veine + Remous * .42f);
        const FLinearColor Fond = Aspect == EAspect::Salines ? FLinearColor(.025f, .148f, .174f) : FLinearColor(.012f, .094f, .132f);
        const FLinearColor Lisiere = FMath::Lerp(FLinearColor(.097f, .265f, .244f),
            FLinearColor(.145f, .322f, .285f), FMath::Clamp(.48f + Veine, 0.f, 1.f));
        const FLinearColor Surface = FMath::Lerp(Lisiere, Fond, ProfondeurEau);
        const FLinearColor Couleur = FMath::Lerp(Surface, FLinearColor(.32f, .405f, .385f), Ecume * .38f);
        const FVector Normale(Veine * .043, Remous * .03, 1.0);
        Riviere.Ajouter({P.X, P.Y, NiveauEau + .35}, Normale.GetSafeNormal(), Couleur);
    }
    for (int32 I = 1; I + 1 < Nombre; ++I)
    {
        Riviere.Triangle(Premier, Premier + I, Premier + I + 1);
    }
}

void Modeler(const TArray<int32>& Sol, const TArray<int32>& Hauteur, const TBitArray<>& Pavage, EAspect Aspect, FGeometrie& Terrain, FGeometrie& Riviere)
{
    TArray<FLinearColor> Couleurs;
    TArray<float> Lit;
    Couleurs.Reserve(Total);
    Lit.Reserve(Total);
    for (int32 I = 0; I < Total; ++I)
    {
        const FVector2D Q(I % Largeur, I / Largeur);
        const float Nuance = .5f + .5f * FMath::PerlinNoise2D(Q * .37);
        Couleurs.Add(Teinte(Sol[I], Hauteur[I], Nuance, Aspect));
        Lit.Add(Sol[I] == Eau || Sol[I] == Gue ? 1.f : 0.f);
    }

    constexpr int32 Resolution = 3;
    constexpr int32 Colonnes = (Largeur+10) * Resolution + 1;
    constexpr int32 Lignes = (Profondeur+10) * Resolution + 1;
    constexpr double Ecart = Pas / Resolution;
    TArray<float> Immersion;
    Immersion.Reserve(Colonnes * Lignes);
    Terrain.Sommets.Reserve(Colonnes * Lignes);
    Terrain.Normales.SetNumUninitialized(Colonnes * Lignes);
    Terrain.Couleurs.Reserve(Colonnes * Lignes);
    Terrain.UV0.Reserve(Colonnes * Lignes);
    Terrain.Triangles.Reserve((Colonnes - 1) * (Lignes - 1) * 6);

    for (int32 Y = 0; Y < Lignes; ++Y)
    for (int32 X = 0; X < Colonnes; ++X)
    {
        const FVector2D Q(X / double(Resolution) - 5.0, Y / double(Resolution) - 5.0);
        const int32 Tuile=Index(FMath::Clamp(FMath::RoundToInt(Q.X),0,Largeur-1),FMath::Clamp(FMath::RoundToInt(Q.Y),0,Profondeur-1));
        const double Z = Pavage[Tuile]?Hauteur[Tuile]:Relief(Hauteur, Q);
        const FVector2D Distorsion(FMath::PerlinNoise2D(Q * 1.37), FMath::PerlinNoise2D(Q * 1.37 + FVector2D(8.7, 3.1)));
        FLinearColor Couleur = Fondre(Couleurs, Q + Distorsion * .42);
        const float Source = Fondre(Lit, Q + Distorsion * .17);
        const float ProfondeurRendue = float(NiveauEau-Z);
        Immersion.Add(ProfondeurRendue);
        const float Rive = FMath::SmoothStep(.015f, .31f, Source)
            * (1.0 - FMath::SmoothStep(8.0, 142.0, FMath::Abs(Z - NiveauEau)));
        const FLinearColor Sediment = Aspect == EAspect::Salines ? FLinearColor(.39f, .34f, .22f) : FLinearColor(.24f, .19f, .114f);
        Couleur = FMath::Lerp(Couleur, Sediment, Rive * .76f);
        Couleur = FMath::Lerp(Couleur, FLinearColor(.30f, .18f, .088f),
            TraceSentier(Q, Aspect) * .81f * (1.f - Rive));
        const FVector2D Champ = Q + Distorsion * 1.12;
        const float Humidite = FMath::PerlinNoise2D(Champ * .119 + FVector2D(2.4, 17.1));
        const float Poussiere = FMath::PerlinNoise2D(FVector2D(Champ.X * .54 + Champ.Y * .22, Champ.Y * .31));
        const float Detail = FMath::PerlinNoise2D(Champ * 1.46);
        const float Prairie = FMath::SmoothStep(-.055f, .065f, Couleur.G - Couleur.R);
        const float PositionHumide = FMath::SmoothStep(-.15f, .37f, Humidite);
        const FLinearColor Nuance = FMath::Lerp(FLinearColor(1.19f, .91f, .76f),
            FLinearColor(.76f, 1.08f, .89f), PositionHumide);
        Couleur *= FMath::Lerp(FLinearColor::White, Nuance, .23f + .63f * Prairie);
        Couleur *= 1.f + .23f * Humidite + .17f * Poussiere + .09f * Detail;
        if (!Pavage[Tuile])
        {
            const float Argile = FMath::SmoothStep(.14f, .5f, Poussiere - Humidite * .62f);
            const float Herbage = FMath::SmoothStep(.13f, .47f, Humidite + Detail * .33f) * Prairie;
            const FLinearColor Ocre = Aspect == EAspect::Salines ? FLinearColor(.37f, .326f, .232f)
                : FLinearColor(.31f, .234f, .139f);
            Couleur = FMath::Lerp(Couleur, Ocre, Argile * .36f * (1.f - Rive));
            Couleur = FMath::Lerp(Couleur, FLinearColor(.16f, .235f, .089f), Herbage * .25f);
        }
        Couleur.A = 1.f;
        Terrain.Sommets.Add(FVector(Q.X * Pas, Q.Y * Pas, Z));
        Terrain.Couleurs.Add(Couleur);
        Terrain.UV0.Add(Q * (Pas / 1150.0));
    }

    for (int32 Y = 0; Y < Lignes; ++Y)
    for (int32 X = 0; X < Colonnes; ++X)
    {
        const int32 I = Y * Colonnes + X;
        const FVector& A = Terrain.Sommets[I];
        const double Ouest = Terrain.Sommets[X > 0 ? I - 1 : I].Z;
        const double Est = Terrain.Sommets[X + 1 < Colonnes ? I + 1 : I].Z;
        const double Nord = Terrain.Sommets[Y > 0 ? I - Colonnes : I].Z;
        const double Sud = Terrain.Sommets[Y + 1 < Lignes ? I + Colonnes : I].Z;
        Terrain.Normales[I] = FVector(Ouest - Est, Nord - Sud, 2 * Ecart).GetSafeNormal();
        if (A.Z > NiveauEau + 160.0)
        {
            const float RocAffleurant = FMath::SmoothStep(.12, .43, 1.0 - Terrain.Normales[I].Z);
            const float Grain = .57f + .43f * FMath::PerlinNoise2D(FVector2D(A.X, A.Y) / (Pas * 2.44));
            const FLinearColor Pierre = Aspect == EAspect::Plateaux ? FLinearColor(.32f, .215f, .158f)
                : FLinearColor(.32f, .31f, .273f);
            Terrain.Couleurs[I] = FMath::Lerp(Terrain.Couleurs[I], Pierre, RocAffleurant * Grain * .58f);
        }
        if (X + 1 == Colonnes || Y + 1 == Lignes) continue;
        const int32 B = I + 1;
        const int32 C = I + Colonnes + 1;
        const int32 D = I + Colonnes;
        Terrain.Triangle(I, B, C);
        Terrain.Triangle(I, C, D);
        if (Immersion[I] > 0.f || Immersion[B] > 0.f || Immersion[C] > 0.f || Immersion[D] > 0.f)
        {
            const float PartieEst[] = {Immersion[I], Immersion[B], Immersion[C]};
            const float PartieOuest[] = {Immersion[I], Immersion[C], Immersion[D]};
            TriangleEau(Riviere, A, Terrain.Sommets[B], Terrain.Sommets[C], PartieEst, Aspect);
            TriangleEau(Riviere, A, Terrain.Sommets[C], Terrain.Sommets[D], PartieOuest, Aspect);
        }
    }
}

void Facette(FGeometrie& Decor, const FVector& A, const FVector& B, const FVector& C, FLinearColor Couleur)
{
    const FVector Normale = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
    const int32 Premier = Decor.Ajouter(A, Normale, Couleur);
    Decor.Ajouter(B, Normale, Couleur);
    Decor.Ajouter(C, Normale, Couleur);
    Decor.Triangle(Premier, Premier + 1, Premier + 2);
}

void Bloc(FGeometrie& Decor, FRandomStream& Alea, const FVector& Centre, double Rayon, double Taille, FLinearColor Couleur, bool Filon=false)
{
    constexpr int32 Cotes = 8;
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
        if (Filon)
        {
            const FVector Z(0,0,1.8);
            const FVector A=FMath::Lerp(Sommet,Epaule[I],.46)+Z;
            const FVector B=FMath::Lerp(Sommet,Epaule[J],.56)+Z;
            const FVector C=FMath::Lerp(Sommet,Epaule[I],.71)+Z;
            const FVector D=FMath::Lerp(Sommet,Epaule[J],.81)+Z;
            const FLinearColor OrVif(.99f,.575f,.063f);
            Facette(Decor,A,C,D,OrVif);
            Facette(Decor,A,D,B,FLinearColor(.99f,.74f,.193f));
        }
    }
}

void Rameau(FGeometrie& Bois, const FVector& Pied, const FVector& Pointe, double Rayon, double Bout, FLinearColor Ecorce)
{
    constexpr int32 Faces = 6;
    const FVector Axe = (Pointe - Pied).GetSafeNormal();
    FVector U, V;
    Axe.FindBestAxisVectors(U, V);
    const int32 Debut = Bois.Sommets.Num();
    for (int32 I = 0; I < Faces; ++I)
    {
        const double Angle = I * 2.0 * PI / Faces;
        const FVector N = U * FMath::Cos(Angle) + V * FMath::Sin(Angle);
        const float Patine = I % 3 == 0 ? .77f : 1.08f;
        const FLinearColor Couleur(Ecorce.R * Patine, Ecorce.G * Patine, Ecorce.B * Patine);
        Bois.Ajouter(Pied + N * Rayon, N, Couleur);
        Bois.Ajouter(Pointe + N * Bout, N, Couleur);
    }
    const bool Direct = FVector::DotProduct(FVector::CrossProduct(U, V), Axe) > 0;
    for (int32 I = 0; I < Faces; ++I)
    {
        const int32 A = Debut + I * 2;
        const int32 B = Debut + ((I + 1) % Faces) * 2;
        if (Direct)
        {
            Bois.Triangle(A, B, B + 1);
            Bois.Triangle(A, B + 1, A + 1);
        }
        else
        {
            Bois.Triangle(A, B + 1, B);
            Bois.Triangle(A, A + 1, B + 1);
        }
    }
}

void Bouquet(FGeometrie& Feuilles, FRandomStream& Alea, const FVector& Centre, const FVector& Rayons, FLinearColor Teinte)
{
    constexpr int32 Cotes = 7;
    constexpr int32 Niveaux = 3;
    const int32 Debut = Feuilles.Sommets.Num();
    const float Pigment = Alea.FRandRange(.82f, 1.23f);
    const double Rotation = Alea.FRandRange(0.f, 2.f * PI);
    const double Torsion = Alea.FRandRange(-.55f, .62f);
    const FVector Fleche(Alea.FRandRange(-.24f, .24f), Alea.FRandRange(-.24f, .24f), 0);
    const int32 Fond = Feuilles.Ajouter(Centre - FVector(0, 0, Rayons.Z * .87), -FVector::UpVector, Teinte * .73f);
    for (int32 I = 0; I < Niveaux; ++I)
    for (int32 J = 0; J < Cotes; ++J)
    {
        const double Angle = Rotation + I * Torsion + 2.0 * PI * (J + .27 * I) / Cotes;
        const double Z = -.61 + .59 * I + .127 * FMath::Sin(Angle * 3.0 + I * .76);
        const double Lobes = 1.0 + .17 * FMath::Cos(Angle * 3.0 + I * .59) + .09 * FMath::Sin(Angle * 5.0 - I);
        const double Ceinture = FMath::Sqrt(1.0 - Z * Z) * Lobes;
        const FVector N(FMath::Cos(Angle) * Ceinture, FMath::Sin(Angle) * Ceinture, Z);
        const double Exposition = .92 + .16 * Z + .15 * FMath::Sin(Angle * 3.0 + 1.84 * I);
        const float Ton = Pigment * Exposition * Alea.FRandRange(.85f, 1.15f);
        const FVector Position = Centre + (N + Fleche * (Z + .36)) * Rayons;
        const FVector Normale = (N + FVector(0, 0, .28)).GetSafeNormal();
        Feuilles.Ajouter(Position, Normale, FLinearColor(Teinte.R * Ton, Teinte.G * Ton, Teinte.B * Ton));
    }
    const FVector Pointe = Centre + (Fleche + FVector(0, 0, 1.0)) * Rayons;
    const int32 Sommet = Feuilles.Ajouter(Pointe, FVector::UpVector, Teinte * (1.13f * Pigment));
    for (int32 J = 0; J < Cotes; ++J)
    {
        const int32 A = Debut + 1 + J;
        const int32 B = Debut + 1 + (J + 1) % Cotes;
        Feuilles.Triangle(Fond, B, A);
        for (int32 I = 0; I < Niveaux - 1; ++I)
        {
            const int32 P = A + I * Cotes;
            const int32 Q = B + I * Cotes;
            Feuilles.Triangle(P, Q, Q + Cotes);
            Feuilles.Triangle(P, Q + Cotes, P + Cotes);
        }
        Feuilles.Triangle(A + (Niveaux - 1) * Cotes, B + (Niveaux - 1) * Cotes, Sommet);
    }

    for (int32 Grappe = 0; Grappe < 4; ++Grappe)
    {
        const double Angle = Rotation + Grappe * 2.399963;
        const double Z = Alea.FRandRange(-.32f, .82f);
        const FVector VersBord(FMath::Cos(Angle), FMath::Sin(Angle), 0);
        const FVector Tangente(-VersBord.Y, VersBord.X, 0);
        const FVector Radiale = VersBord * FMath::Sqrt(1.0 - Z * Z) + FVector(0, 0, Z);
        const FVector Ancre = Centre + (Radiale * Alea.FRandRange(.76f, .96f) + Fleche * Z) * Rayons;
        for (int32 Feuille = 0; Feuille < 3; ++Feuille)
        {
            const double Ouverture = (Feuille - 1) * Alea.FRandRange(.40f, .72f);
            const FVector Direction = (VersBord + Tangente * Ouverture
                + FVector(0, 0, Alea.FRandRange(-.18f, .64f))).GetSafeNormal();
            const FVector Traverse = FVector::CrossProduct(FVector::UpVector, Direction).GetSafeNormal();
            const FVector N = FVector::CrossProduct(Direction, Traverse).GetSafeNormal();
            const double Longueur = Rayons.X * Alea.FRandRange(.24f, .47f);
            const double LargeurFeuille = Longueur * Alea.FRandRange(.18f, .38f);
            const FVector Pied = Ancre + Tangente * (Ouverture * Longueur * .32);
            const FVector Milieu = Pied + Direction * (Longueur * .47);
            const float Eclat = Pigment * Alea.FRandRange(.89f, 1.21f);
            const int32 A = Feuilles.Ajouter(Pied, N, Teinte * (.73f * Eclat));
            Feuilles.Ajouter(Milieu + Traverse * LargeurFeuille, N, Teinte * (1.05f * Eclat));
            Feuilles.Ajouter(Pied + Direction * Longueur, N, Teinte * (1.18f * Eclat));
            Feuilles.Ajouter(Milieu - Traverse * LargeurFeuille, N, Teinte * (.87f * Eclat));
            Feuilles.Ajouter(Milieu + N * (LargeurFeuille * .34), N, Teinte * (1.24f * Eclat));
            Feuilles.Triangle(A, A + 4, A + 1);
            Feuilles.Triangle(A + 1, A + 4, A + 2);
            Feuilles.Triangle(A + 2, A + 4, A + 3);
            Feuilles.Triangle(A + 3, A + 4, A);
        }
    }
}

void Arbre(FGeometrie& Futaie, FRandomStream& Alea, const FVector& Pied, double Taille, bool Elance, EAspect Aspect)
{
    const double Hauteur = (Elance ? 730.0 : 505.0) * Taille;
    const double Portee = (Elance ? 81.0 : 156.0) * Taille;
    const FLinearColor Ecorce(.177f, .111f, .065f);
    const FLinearColor Vert = Aspect == EAspect::Plateaux ? FLinearColor(.107f, .175f, .057f)
        : Aspect == EAspect::Salines ? FLinearColor(.121f, .217f, .097f) : FLinearColor(.087f, .198f, .049f);
    const FLinearColor Olive = FMath::Lerp(Vert, FLinearColor(.23f, .27f, .081f), Alea.FRandRange(.03f, .48f));
    const FVector Coude(Alea.FRandRange(-.075f, .075f) * Hauteur, Alea.FRandRange(-.063f, .063f) * Hauteur, .49 * Hauteur);
    const FVector Tronc = Pied + Coude;
    const FVector Cime = Pied + FVector(Coude.X * 1.44, Coude.Y * 1.44, Hauteur);
    Rameau(Futaie, Pied, Tronc, (Elance ? 12 : 18) * Taille, 9.0 * Taille, Ecorce);
    Rameau(Futaie, Tronc, Cime, 9.0 * Taille, 1.0 * Taille, Ecorce);
    const double Azimut = Alea.FRandRange(0.f, 2.f * PI);
    for (int32 I = 0; I < 5; ++I)
    {
        const double Orientation = Azimut + I * 2.399963;
        const double Etage = .32 + .115 * I;
        const FVector Direction(FMath::Cos(Orientation), FMath::Sin(Orientation), 0);
        const FVector Amorce = Etage < .49 ? FMath::Lerp(Pied, Tronc, Etage / .49) : FMath::Lerp(Tronc, Cime, (Etage - .49) / .51);
        const double Envergure = Portee * Alea.FRandRange(.77f, 1.15f) * (1.0 - .075 * I);
        const FVector Fourche = Amorce + Direction * (Envergure * .55) + FVector(0, 0, Hauteur * .12);
        const FVector Bout = Fourche + Direction * (Envergure * .46) + FVector(0, 0, Hauteur * .12);
        Rameau(Futaie, Amorce, Fourche, 7.0 * Taille, 4.0 * Taille, Ecorce);
        Rameau(Futaie, Fourche, Bout, 4.0 * Taille, 1.2 * Taille, Ecorce);
        const FVector Ramille(-Direction.Y, Direction.X, 0);
        const FVector Touffe = Fourche + Ramille * Envergure * .45 + FVector(0, 0, Hauteur * .081);
        Rameau(Futaie, Fourche, Touffe, 2.9 * Taille, .8 * Taille, Ecorce);
        const double Volume = Portee * Alea.FRandRange(.43f, .73f);
        Bouquet(Futaie, Alea, Bout, FVector(Volume, Volume * .85, Volume * (Elance ? 1.53 : .73)), Olive);
        Bouquet(Futaie, Alea, Touffe, FVector(Volume * .67, Volume * .79, Volume * (Elance ? 1.37 : .65)), Vert);
    }
    Bouquet(Futaie, Alea, Cime - FVector(0, 0, .075 * Hauteur),
        FVector(Portee * .71, Portee * .69, Hauteur * (Elance ? .23 : .19)), Olive);
}

void CourPlantee(FGeometrie& Decor, FGeometrie& Futaie, const FVector& Position, FRandomStream& Alea, EAspect Aspect)
{
    const bool Argile = Alea.FRand() < .36f;
    const int32 Cotes = Argile ? 8 : 10;
    const double Rayon = Alea.FRandRange(68.f, 92.f);
    const double Rebord = Argile ? 19.0 : 13.0;
    const FLinearColor Pierre = Argile ? FLinearColor(.32f, .143f, .079f) : FLinearColor(.40f, .37f, .28f);
    const FLinearColor Terre(.105f, .081f, .051f);
    const FVector Sol = Position + FVector(0, 0, Rebord - 4.0);
    const int32 Centre = Decor.Ajouter(Sol, FVector::UpVector, Terre);
    const int32 Debut = Decor.Sommets.Num();
    for (int32 I = 0; I < Cotes; ++I)
    {
        const double Angle = I * 2.0 * PI / Cotes;
        const FVector VersBord(FMath::Cos(Angle), FMath::Sin(Angle), 0);
        const float Patine = Alea.FRandRange(.88f, 1.17f);
        Decor.Ajouter(Position + VersBord * Rayon, (VersBord + FVector(0,0,.24)).GetSafeNormal(), Pierre * (.78f * Patine));
        Decor.Ajouter(Position + VersBord * Rayon + FVector(0,0,Rebord),
            (VersBord + FVector(0,0,1.3)).GetSafeNormal(), Pierre * Patine);
        Decor.Ajouter(Position + VersBord * (Rayon - 8.0) + FVector(0,0,Rebord), FVector::UpVector, Pierre * (1.11f * Patine));
        Decor.Ajouter(Sol + VersBord * (Rayon - 9.0), FVector::UpVector, Terre * Patine);
    }
    for (int32 I = 0; I < Cotes; ++I)
    {
        const int32 A = Debut + I * 4;
        const int32 B = Debut + ((I + 1) % Cotes) * 4;
        for (int32 J = 0; J < 3; ++J)
        {
            Decor.Triangle(A + J, B + J, B + J + 1);
            Decor.Triangle(A + J, B + J + 1, A + J + 1);
        }
        Decor.Triangle(Centre, A + 3, B + 3);
    }

    const FLinearColor Vert(.117f, .224f, .065f);
    const double Rotation = Alea.FRandRange(0.f, 2.f * PI);
    const double Taille = Alea.FRandRange(.42f, .68f);
    const bool Elance = Taille > .56 || Argile;
    Arbre(Futaie, Alea, Sol, Taille, Elance, Aspect);
    for (int32 I = 0; I < 5; ++I)
    {
        const double Angle = Rotation + I * (2.0 * PI / 5.0);
        const FVector VersBord(FMath::Cos(Angle), FMath::Sin(Angle), 0);
        const FVector Pied = Sol + VersBord * (Rayon * .54);
        const double Volume = Alea.FRandRange(12.f, 20.f);
        Bouquet(Decor, Alea, Pied + FVector(0,0,Volume * .73), FVector(Volume, Volume, Volume * .85), Vert);
        const FVector Fleur = Pied + FVector(0,0,Volume * 1.39);
        const FLinearColor Petale = (I % 2 == 0) ? FLinearColor(.51f, .161f, .175f) : FLinearColor(.69f, .47f, .18f);
        Facette(Decor, Fleur - FVector(5,0,1), Fleur + FVector(0,-4,2), Fleur + FVector(6,0,0), Petale);
        Facette(Decor, Fleur - FVector(5,0,1), Fleur + FVector(6,0,0), Fleur + FVector(0,5,3), Petale * .87f);
    }
}

void Planter(FGeometrie& Futaie, FGeometrie& Decor, const TArray<int32>& Hauteur, int32 X, int32 Y, int32 Type, FRandomStream& Alea, EAspect Aspect)
{
    if (Type == Bois)
    {
        FRandomStream Foret(Index(X, Y) + 17119);
        const FVector2D Centre(X, Y);
        const float Masse = FMath::PerlinNoise2D(Centre * .38);
        const int32 Arbres = Masse > .18f && Foret.FRand() < .42f ? 2 : 1;
        const double Angle = Foret.FRandRange(0.f, 2.f * PI);
        for (int32 I = 0; I < Arbres; ++I)
        {
            const double Direction = Angle + PI * I;
            const double Rayon = Foret.FRandRange(.12f, .36f);
            const FVector2D Q = Centre + FVector2D(FMath::Cos(Direction), FMath::Sin(Direction)) * Rayon;
            const FVector Position(Q.X * Pas, Q.Y * Pas, Relief(Hauteur, Q) - 7.0);
            const double Taille = I == 0 ? Foret.FRandRange(.61f, 1.08f) : Foret.FRandRange(.36f, .56f);
            const bool Elance = Foret.FRand() < (Aspect == EAspect::Plateaux ? .69f : .38f);
            Arbre(Futaie, Foret, Position, Taille, Elance, Aspect);
        }
        return;
    }
    if(Type==Gue)
    {
        FRandomStream Galets(Index(X,Y)+197);
        for (int32 I = 0; I < 8; ++I)
        {
            double Rayon=Galets.FRandRange(7,29);
            FVector P(X*Pas+Galets.FRandRange(-145,145),Y*Pas+Galets.FRandRange(-145,145),NiveauEau-3.);
            auto C=FMath::Lerp(FLinearColor(.085f,.096f,.078f),FLinearColor(.47f,.39f,.24f),Galets.FRand());
            Bloc(Decor,Galets,P,Rayon,Rayon*.45,C);
            Facette(Decor,P+FVector(-Rayon,0,5),P+FVector(0,-Rayon,5),P+FVector(Rayon*1.6,0,5),FLinearColor(.25f,.46f,.43f));
        }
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
    FLinearColor TeinteBloc = Type == Or ? FLinearColor(.17f, .136f, .118f)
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
        const FVector Centre(U * Pas, V * Pas, Relief(Hauteur, FVector2D(U, V)) - 3.0);
        const double Rayon = Alea.FRandRange(30, 66) * (Type == Falaise || I == 0 ? 1.48 : .88);
        const double Profil = Type == Falaise ? Alea.FRandRange(.65f, 2.35f) : Alea.FRandRange(.57f, 1.45f);
        if(Type!=Vivres) Bloc(Decor, Alea, Centre, Rayon, Rayon * Profil, TeinteBloc, Type==Or);
        if (Type == Or)
        {
            Bloc(Decor, Alea, Centre + FVector(Rayon * -.36, Rayon * .20, Rayon * Profil * .56),
                Rayon * .41, Rayon * .53, FLinearColor(.92f, .54f, .046f));
        }
        if (Type == Vivres)
        {
            FRandomStream Feuillage(X*991+Y*83+I);
            for (int32 J=0;J<160;++J)
            {
                const float A=J*2.39996f;
                const float R=FMath::Sqrt(J/160.f);
                const FVector Direction(FMath::Cos(A),FMath::Sin(A),0);
                const FVector Tangente(-Direction.Y,Direction.X,0);
                const float Z=FMath::Sqrt(1.f-R*R);
                const FVector P=Centre+(Direction*R+FVector(0,0,Z*.84))*Rayon*Feuillage.FRandRange(.48f,1.08f);
                const float Taille=Feuillage.FRandRange(8.f,18.f);
                const FLinearColor C=FMath::Lerp(FLinearColor(.025f,.047f,.005f),FLinearColor(.29f,.35f,.036f),Feuillage.FRandRange(.04f,.93f)*Z);
                Facette(Decor,P-Tangente*Taille,P+Tangente*Taille,P+Direction*Taille*1.6+FVector(0,0,Taille),C);
                if(J%13==0) Bloc(Decor,Feuillage,P+FVector(0,0,6),5,8,FLinearColor(.62f,.042f,.013f));
            }
        }
    }
}

void Touffes(FGeometrie& Decor, const TArray<int32>& Hauteur, int32 X, int32 Y, EAspect Aspect)
{
    const FVector2D Case(X, Y);
    const float Densite = FMath::PerlinNoise2D(Case * .42);
    const int32 Nombre = FMath::RoundToInt(4.f + 5.f * Densite);
    FRandomStream Herbe(Index(X, Y) + 441);
    for (int32 I = 0; I < Nombre; ++I)
    {
        const FVector2D Q = Case + FVector2D(Herbe.FRand(), Herbe.FRand()) - FVector2D(.5, .5);
        if (TraceSentier(Q, Aspect) > .3f) continue;
        const double Z = Relief(Hauteur, Q);
        if (Z < NiveauEau + 11.0) continue;
        const FVector Base(Q.X * Pas, Q.Y * Pas, Z - 5.0);
        if (I == 0 && FMath::Abs(Densite) > .16f)
        {
            FRandomStream Litiere(Index(X, Y) + 9287);
            const double Rayon = Litiere.FRandRange(6.f, 19.f);
            const FLinearColor Roche = Aspect == EAspect::Plateaux ? FLinearColor(.30f, .203f, .134f)
                : FLinearColor(.313f, .307f, .229f);
            Bloc(Decor, Litiere, Base + FVector(0, 0, 2), Rayon, Rayon * .42, Roche);
        }
        const FVector Normale(.12, .06, .99);
        const FLinearColor Pointe = Aspect == EAspect::Plateaux
            ? FLinearColor(.36f, .28f, .105f) : FLinearColor(.29f, .34f, .091f);
        for (int32 Brin = 0; Brin < 4; ++Brin)
        {
            const double Angle = Herbe.FRandRange(0.f, 2.f * PI);
            const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0);
            const FVector P = Base + Direction * Herbe.FRandRange(2.f, 16.f);
            const int32 A = Decor.Ajouter(P, Normale, FLinearColor(.065f, .085f, .022f));
            Decor.Ajouter(P + FVector(-Direction.Y, Direction.X, 0) * 5, Normale, FLinearColor(.113f, .13f, .033f));
            Decor.Ajouter(P + Direction * 11 + FVector(0, 0, Herbe.FRandRange(10.f, 26.f)), Normale, Pointe);
            // Conserver la normale éclairée sur la face visible depuis la caméra sud.
            if(Direction.Y * 26. > 11.) Decor.Triangle(A,A+1,A+2);
            else Decor.Triangle(A,A+2,A+1);
        }
        if (I % 4 == 0 && Densite > .17f)
        {
            const FVector Tige = Base + FVector(3, -2, 22);
            const FLinearColor Fleur = Aspect == EAspect::Salines ? FLinearColor(.70f, .61f, .42f)
                : FLinearColor(.49f, .32f, .43f);
            Facette(Decor, Base, Base + FVector(2, 0, 5), Tige, FLinearColor(.21f, .29f, .073f));
            Facette(Decor, Tige + FVector(-4, 0, -1), Tige + FVector(3, -4, 0), Tige + FVector(4, 3, 0), Fleur);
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
            Lumiere->SetWorldRotation(FRotator(-36,-49,0));
            Lumiere->SetCastShadows(true);
            Lumiere->SetDynamicShadowDistanceMovableLight(30000);
            Lumiere->SetIntensity(6.6f);
            Lumiere->SetLightColor(FLinearColor(1.f, .88f, .71f));
            Lumiere->SetAtmosphereSunLight(true);
        }

        // L'appoint reprÃƒÂ©sente la lumiÃƒÂ¨re diffuse renvoyÃƒÂ©e par le ciel et le terrain.
        ADirectionalLight* Appoint = Monde->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-28, 143, 0));
        if (Appoint)
        {
            Acteurs.Add(Appoint);
            UDirectionalLightComponent* Lumiere = Appoint->FindComponentByClass<UDirectionalLightComponent>();
            Lumiere->SetMobility(EComponentMobility::Movable);
            Lumiere->SetAtmosphereSunLight(false);
            Lumiere->SetCastShadows(false);
            Lumiere->SetWorldRotation(FRotator(-25,142,0));
            Lumiere->SetIntensity(2.05f);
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
            Lumiere->SetIntensity(2.f);
            Lumiere->SetLowerHemisphereColor(FLinearColor(.28f, .30f, .34f));
            Lumiere->SetLightColor(FLinearColor(.64f, .78f, 1.f));
            Lumiere->SetRealTimeCaptureEnabled(true);
        }
    }
}
}

double FPaysage::AltitudeVisuelle(const FVector2D& Q) const
{
    const int32 X=FMath::RoundToInt(Q.X),Y=FMath::RoundToInt(Q.Y);
    if(DansCarte(X,Y) && Urbain.Num()==Total && Urbain[Index(X,Y)])return Hauteur[Index(X,Y)]+2.3;
    return FMath::Max(NiveauEau-9.,Relief(Hauteur,Q));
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

bool FPaysage::Creer(UWorld* Monde, int32 Carte, bool Siege)
{
    FPaysage Donnees;
    const TArray<FEntreeAtlas> Atlas = LireAtlas();
    if (!Monde || !Atlas.IsValidIndex(Carte) || !Munir(Donnees.Sol, Donnees.Hauteur, (!Siege && Carte>=3 ? FString(TEXT("Libre")) : FString()) + Atlas[Carte].Fichier)
        || !Donnees.BasesConnectees())
    {
        return false;
    }

    UMaterialInterface* Materiau = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SeuilU2/M_Relief.M_Relief"));
    if (!Materiau)
    {
        Materiau = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
    }
    if (!Materiau)
    {
        return false;
    }

    UMaterialInterface* Terres = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SeuilU2/Atelier/M_Prairie.M_Prairie"));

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
    // Le sol reçoit les ombres. Éviter les auto-ombres sur l'eau et les brins.
    Maillage->SetCastShadow(false);
    Maillage->RegisterComponent();

    UProceduralMeshComponent* Foret = NewObject<UProceduralMeshComponent>(Support, TEXT("Futaie"));
    Foret->SetupAttachment(Maillage);
    Foret->SetCastShadow(true);
    Foret->SetCastContactShadow(false);
    Foret->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Support->AddInstanceComponent(Foret);
    Foret->RegisterComponent();

    const EAspect Aspect = Atlas[Carte].Aspect;
    FGeometrie Terrain, Riviere, Decor, Futaie;
    TBitArray<> Monuments = Siege ? CasesMonuments(Carte) : TBitArray<>(false,Total);
    TArray<FString> Rues;
    TArray<FIntPoint> Jardins;
    Ilots.Reset();
    Urbain.Init(false,Total);
    if(Siege) FFileHelper::LoadFileToStringArray(Rues,*(FPaths::ProjectContentDir()/TEXT("Vallees/Quartiers.csv")));
    for(int32 I=1;I<Rues.Num();++I)
    {
        TArray<FString> C;
        Rues[I].ParseIntoArray(C,TEXT(","),false);
        if(C.Num()!=6 || FCString::Atoi(*C[0])!=Carte) continue;
        FIlot Bloc{FCString::Atoi(*C[1]),FCString::Atoi(*C[2]),FCString::Atoi(*C[3]),FCString::Atoi(*C[5]),C[4]};
        if(Bloc.Taille<1 || Bloc.Taille>Largeur || Bloc.X<0 || Bloc.Y<0 || Bloc.X>Largeur-Bloc.Taille || Bloc.Y>Profondeur-Bloc.Taille)return false;
        if (Bloc.Nom == TEXT("Jardin"))
        {
            if (Bloc.Taille != 1 || Sol[Index(Bloc.X, Bloc.Y)] != Libre) return false;
            Jardins.Add(FIntPoint(Bloc.X, Bloc.Y));
            continue;
        }
        Ilots.Add(Bloc);
        for(int32 Y=Bloc.Y;Y<Bloc.Y+Bloc.Taille;++Y)
        for(int32 X=Bloc.X;X<Bloc.X+Bloc.Taille;++X)
        {
            Monuments[Index(X,Y)]=true;
            Urbain[Index(X,Y)]=true;
        }
    }
    Modeler(Sol, Hauteur, Urbain, Aspect, Terrain, Riviere);
    FRandomStream Alea(11939 + Carte);
    for (int32 Y = 0; Y < Profondeur; ++Y)
    for (int32 X = 0; X < Largeur; ++X)
    {
        const int32 Type = Sol[Index(X, Y)];
        if (Type == Libre && !Urbain[Index(X,Y)]) Touffes(Decor, Hauteur, X, Y, Aspect);
        if (!Monuments[Index(X, Y)]) Planter(Futaie, Decor, Hauteur, X, Y, Type, Alea, Aspect);
    }
    for (const FIntPoint& Jardin : Jardins)
    {
        FRandomStream Plantation(479 + Index(Jardin.X, Jardin.Y));
        const double Z = Hauteur[Index(Jardin.X,Jardin.Y)] + 5.0;
        const double X = Jardin.X * Pas + Plantation.FRandRange(-17.f, 17.f);
        const double Y = Jardin.Y * Pas + Plantation.FRandRange(-17.f, 17.f);
        CourPlantee(Decor, Futaie, FVector(X, Y, Z), Plantation, Aspect);
    }
    Terrain.Envoyer(*Maillage, 0, Terres ? Terres : Materiau, false);
    auto* Courant=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Atelier/M_Courant.M_Courant"));
    Riviere.UV0.Reserve(Riviere.Sommets.Num());
    for (const FVector& P : Riviere.Sommets)
    {
        const FVector2D Q(P.X / Pas, P.Y / Pas);
        const FVector2D Courbe(FMath::PerlinNoise2D(Q * .068 + FVector2D(4.3, 1.7)),
            FMath::PerlinNoise2D(Q * .081 + FVector2D(23.2, 6.7)));
        const FVector2D Onde(FMath::PerlinNoise2D(Q * .207), FMath::PerlinNoise2D(Q * .173 + FVector2D(10.3, 9.1)));
        const FVector2D Flux(.48 * Q.X + .47 * Q.Y, .43 * Q.Y - .53 * Q.X);
        Riviere.UV0.Add(Flux * (Pas / 1550.0) + Courbe * 1.48 + Onde * .36);
    }
    Riviere.Envoyer(*Maillage, 1, Courant?Courant:Materiau, false);
    Decor.Envoyer(*Maillage, 2, Materiau, false);
    Futaie.Envoyer(*Foret, 0, Materiau, false);
    Eclairer(Monde, Acteurs);
    return true;
}

