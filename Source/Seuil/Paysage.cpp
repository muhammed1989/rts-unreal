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

    // Souligner le bord découpé du polygone sans déplacer la rive ni le gué.
    for (int32 I=0; I<Nombre; ++I)
    {
        const int32 J=(I+1)%Nombre;
        if (Bord[I]!=0.f || Bord[J]!=0.f) continue;
        FVector Debut=Contour[I], Fin=Contour[J];
        Debut.Z=Fin.Z=NiveauEau+1.6;
        const FVector VersLit=FVector::CrossProduct(FVector::UpVector,Fin-Debut).GetSafeNormal();
        const double LargeurTrait=FMath::Min(10.,FVector::Distance(Debut,Fin)*.18);
        const FLinearColor Mousse(.46f,.63f,.49f), Clair(.14f,.38f,.34f);
        const int32 Ruban=Riviere.Ajouter(Debut,FVector::UpVector,Mousse);
        Riviere.Ajouter(Fin,FVector::UpVector,Mousse);
        Riviere.Ajouter(Fin+VersLit*LargeurTrait,FVector::UpVector,Clair);
        Riviere.Ajouter(Debut+VersLit*LargeurTrait,FVector::UpVector,Clair);
        Riviere.Triangle(Ruban,Ruban+1,Ruban+2);
        Riviere.Triangle(Ruban,Ruban+2,Ruban+3);
    }
    const int32 Premier = Riviere.Sommets.Num();
    for (int32 I = 0; I < Nombre; ++I)
    {
        const FVector& P = Contour[I];
        const FVector2D Q(P.X / Pas, P.Y / Pas);
        const float ProfondeurLocale = FMath::SmoothStep(0.f, 95.f, Bord[I]);
        const float Ondes = FMath::Sin(Q.Y * 12.3 + Q.X * 3.45 + FMath::PerlinNoise2D(Q * 2.73) * 8.3);
        const float Reflet = FMath::SmoothStep(.63f, 1.f, Ondes) * (.016f + .027f * ProfondeurLocale);
        const FLinearColor Fond = Aspect == EAspect::Salines ? FLinearColor(.017f, .14f, .17f) : FLinearColor(.012f, .093f, .135f);
        const FLinearColor Lisiere(.105f, .33f, .289f);
        const FLinearColor Couleur = FMath::Lerp(FMath::Lerp(Lisiere, Fond, ProfondeurLocale),
            FLinearColor(.31f, .43f, .45f), Reflet);
        const FVector Normale(FMath::PerlinNoise2D(Q * 2.8) * .044, Ondes * .016, 1.0);
        const double Surface = NiveauEau;
        Riviere.Ajouter({P.X, P.Y, Surface + .35}, Normale.GetSafeNormal(), Couleur);
    }
    for (int32 I = 1; I + 1 < Nombre; ++I)
    {
        Riviere.Triangle(Premier, Premier + I, Premier + I + 1);
        // Fins reflets parallèles au lieu de grandes taches interpolées.
        const FVector Milieu=(Contour[0]+Contour[I]+Contour[I+1])/3.;
        const float Vague=FMath::PerlinNoise2D(FVector2D(Milieu.X*.003,Milieu.Y*.011));
        if(Vague>.08 && Bord[0]+Bord[I]+Bord[I+1]>42){
            const FVector P(Milieu.X,Milieu.Y,NiveauEau+1.4);
            const FVector D(11+26*Vague,3+Vague,0);
            const FLinearColor Ecume(.057f,.205f,.236f);
            int k=Riviere.Ajouter(P-D,FVector::UpVector,Ecume);
            Riviere.Ajouter(P+D,FVector::UpVector,Ecume);
            Riviere.Ajouter(P+FVector(0,3.8,0),FVector::UpVector,Ecume);
            Riviere.Triangle(k,k+1,k+2);
        }
    }
}

void Modeler(const TArray<int32>& Sol, const TArray<int32>& Hauteur, EAspect Aspect, FGeometrie& Terrain, FGeometrie& Riviere)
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
        const double Z = Relief(Hauteur, Q);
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
        const float Patine = 1.f + .18f * FMath::PerlinNoise2D(Q * 1.81)
            + .09f * FMath::PerlinNoise2D(Q * 8.3);
        Couleur *= Patine;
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
    const float Image = Alea.FRandRange(.82f, 1.23f);
    const double Rotation = Alea.FRandRange(0.f, 2.f * PI);
    const int32 Fond = Feuilles.Ajouter(Centre - FVector(0, 0, Rayons.Z * .89), -FVector::UpVector, Teinte * .73f);
    for (int32 I = 0; I < Niveaux; ++I)
    for (int32 J = 0; J < Cotes; ++J)
    {
        const double Z = -.56 + .57 * I;
        const double Angle = Rotation + 2.0 * PI * (J + .25 * I) / Cotes;
        const double Ceinture = FMath::Sqrt(1.0 - Z * Z) * Alea.FRandRange(.72f, 1.19f);
        const FVector N(FMath::Cos(Angle) * Ceinture, FMath::Sin(Angle) * Ceinture, Z);
        const float Lumiere = Image * (.84f + .11f * I) * Alea.FRandRange(.84f, 1.15f);
        const FLinearColor Palette(Teinte.R * Lumiere, Teinte.G * Lumiere, Teinte.B * Lumiere);
        Feuilles.Ajouter(Centre + N * Rayons, N.GetSafeNormal(), Palette);
    }
    // Petits éventails orientés vers la lumière, avec un contour irrégulier.
    FRandomStream Ramure(Debut*11+57);
    for (int32 K = 0; K < 12; ++K)
    {
        const double A = K * 2.399963 + Rotation;
        const double Z=Ramure.FRandRange(-.49f,.99f);
        const double Rayon=FMath::Sqrt(1-Z*Z);
        const FVector D(FMath::Cos(A),FMath::Sin(A),0);
        const FVector N=D*Rayon+FVector(0,0,Z);
        const FVector Tangente(-D.Y,D.X,0);
        const FVector P=Centre+N*Rayons*Ramure.FRandRange(.83f,1.08f);
        const double W=Rayons.X*Ramure.FRandRange(.12f,.31f);
        const float Intensite=Ramure.FRandRange(.7f,1.64f)*(.93f+.27f*Z);
        const FLinearColor C=Teinte*Intensite;
        const FVector Pointe=P+D*1.72*W+FVector(0,0,.57*W);
        Facette(Feuilles,P-Tangente*W,Pointe,P+Tangente*W,C);
        Facette(Feuilles,P+Tangente*W,P-D*1.8*W-FVector(0,0,W),P-Tangente*W,C*.85f);
    }
    const int32 Sommet = Feuilles.Ajouter(Centre + FVector(0, 0, Rayons.Z), FVector::UpVector, Teinte * 1.12f);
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
    Modeler(Sol, Hauteur, Aspect, Terrain, Riviere);
    const TBitArray<> Monuments = CasesMonuments(Carte);
    FRandomStream Alea(11939 + Carte);
    for (int32 Y = 0; Y < Profondeur; ++Y)
    for (int32 X = 0; X < Largeur; ++X)
    {
        const int32 Type = Sol[Index(X, Y)];
        if (Type == Libre) Touffes(Decor, Hauteur, X, Y, Aspect);
        if (!Monuments[Index(X, Y)]) Planter(Futaie, Decor, Hauteur, X, Y, Type, Alea, Aspect);
    }
    Terrain.Envoyer(*Maillage, 0, Terres ? Terres : Materiau, false);
    auto* Courant=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Atelier/M_Courant.M_Courant"));
    for(const FVector& P:Riviere.Sommets)Riviere.UV0.Add(FVector2D(P)/1550.);
    Riviere.Envoyer(*Maillage, 1, Courant?Courant:Materiau, false);
    Decor.Envoyer(*Maillage, 2, Materiau, false);
    for(const FVector& P:Futaie.Sommets)Futaie.UV0.Add(FVector2D(P.X+P.Z*.39,P.Y-P.Z*.32)/357.);
    Futaie.Envoyer(*Foret, 0, Terres?Terres:Materiau, false);
    Eclairer(Monde, Acteurs);
    return true;
}

