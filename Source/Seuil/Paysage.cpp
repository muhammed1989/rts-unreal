#include "Paysage.h"
#include "VieQuartier.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Scalability.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/StaticMesh.h"
#include "../../Tools/FoliageGrounding/HismAdapter.h"
#include "../../Tools/FoliageGrounding/Coast.h"

namespace
{
const int32& Largeur = FPaysage::Largeur;
const int32& Profondeur = FPaysage::Profondeur;
const int32& Total = FPaysage::Surface;
constexpr double Pas = FPaysage::Pas;
double NiveauEau = -60.0;
int32 ResolutionSiege54=FPlan50::Echantillons;
enum class EAspect { Vallee, Plateaux, Salines, Istanbul, Rome, Athenes, Paris, Historique, SeptCollines=64 };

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

#include "Atlas42.inl"

int32 Index(int32 X, int32 Y)
{
    return X + Y * Largeur;
}

bool Munir(TArray<int32>& Sol, TArray<int32>& Hauteur, const FString& Fichier,bool Siege)
{
    TArray<FString> Lignes;
    if (!FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectContentDir() / TEXT("Vallees") / Fichier))
        || Lignes.Num() != 112*84 + 1 || Lignes[0] != TEXT("x,y,sol,hauteur_cm"))
    {
        return false;
    }

    Sol.Reserve(Total);
    Hauteur.Reserve(Total);
    for (int32 I = 0; I < 112*84; ++I)
    {
        TArray<FString> Champs;
        Lignes[I + 1].ParseIntoArray(Champs, TEXT(","), false);
        int32 X, Y, Type, Z;
        if (Champs.Num() != 4 || !LexTryParseString(X, *Champs[0]) || !LexTryParseString(Y, *Champs[1])
            || !LexTryParseString(Type, *Champs[2]) || !LexTryParseString(Z, *Champs[3])
            || X != I % 112 || Y != I / 112 || Type < Libre || Type > Pierre)
        {
            return false;
        }
        Sol.Add(Type);
        Hauteur.Add(Z);
    }
    const auto Ancien=MoveTemp(Sol);
    const auto ReliefInitial=MoveTemp(Hauteur);
    Sol.SetNumUninitialized(Total);
    Hauteur.SetNumUninitialized(Total);
    for(int32 Y=0;Y<Profondeur;++Y)for(int32 X=0;X<Largeur;++X){
        // Keep both starting clearings intact. Insert 96 columns between the villages.
        const int XLocal=X-52;
        const int32 U=(Siege || Largeur==224)?XLocal:XLocal<=24?XLocal:XLocal>=184?XLocal-96:
            24+FMath::RoundToInt((XLocal-24)*.4);
        const int32 V=Y-FPaysage::BaseOuest.Y+42,I=X+Y*Largeur;
        const int32 D=FMath::Max(FMath::Max(-U,U-111),FMath::Max(-V,V-83));
        if(D<=0){
            Sol[I]=Ancien[U+112*V]; Hauteur[I]=ReliefInitial[U+112*V];continue;
        }
        // Prolonger les cours d'eau aux lisières et ouvrir des vallons exploitables.
        const FVector2D Q(X,Y);
        const double N=FMath::PerlinNoise2D(Q*.071);
        const double J=FMath::PerlinNoise2D(Q*.133);
        const int32 A=FMath::Clamp(U+FMath::RoundToInt(N*D*.6),0,111);
        const int32 B=FMath::Clamp(V+FMath::RoundToInt(J*D*.6),0,83);
        const int32 Ref=A+112*B;
        const bool Mer=Ancien[Ref]==1 || Ancien[Ref]==3;
        const double Poids=FMath::SmoothStep(0.,8.,double(D));
        Hauteur[I]=Mer?-190:FMath::RoundToInt(FMath::Lerp(double(ReliefInitial[Ref]),290.+296.*N+118.*J,Poids));
        Sol[I]=Mer?1:(J>.49 && D>=3?4:0);
        if(!Mer && D>6 && X%16<2 && Y%14<2)Sol[I]=5+((X/16+Y/14)%3);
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
    constexpr double Centre = 63.0;
    constexpr double Debut = 64.0;
    constexpr double Fin = 151.0;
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

float TraceSentier(const FVector2D& Q, EAspect Aspect,double EcartHalage=10000.)
{
    if(EcartHalage<1080.)return float(1.-FMath::SmoothStep(820.,1080.,EcartHalage));
    if(Aspect==EAspect::SeptCollines)
        return 1.f-FMath::SmoothStep(.22f,1.21f,float(Atlas42::YediTepe::Chemin(Q,Largeur)));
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
            Resultat[Index(X + K+52, Y + J+21-(Champs[3]==TEXT("Galata")?FPlan50::Nord:0))] = true;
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

double PoidsDuPavage(const TBitArray<>& Pavage, const FVector2D& Q)
{
    if (Pavage.Num() != Total) return 0.0;
    const int32 X = FMath::FloorToInt(Q.X);
    const int32 Y = FMath::FloorToInt(Q.Y);
    const auto Bit = [&](int32 A, int32 B)
    {
        return DansCarte(A, B) && Pavage[Index(A, B)] ? 1.0 : 0.0;
    };
    const double U = FMath::SmoothStep(0.0, 1.0, Q.X - X);
    const double V = FMath::SmoothStep(0.0, 1.0, Q.Y - Y);
    return FMath::Lerp(FMath::Lerp(Bit(X, Y), Bit(X + 1, Y), U),
        FMath::Lerp(Bit(X, Y + 1), Bit(X + 1, Y + 1), U), V);
}

double ReliefPave(const TArray<int32>& Hauteur, const FVector2D& Q, double Poids)
{
    if (Poids <= 0.0) return Relief(Hauteur, Q);
    const auto Plateau = [](double Coordonnee)
    {
        const double Origine = FMath::FloorToInt(Coordonnee);
        return Origine + FMath::SmoothStep(.22, .78, Coordonnee - Origine);
    };
    const double X = FMath::Lerp(Q.X, Plateau(Q.X), Poids);
    const double Y = FMath::Lerp(Q.Y, Plateau(Q.Y), Poids);
    const double Z = Altitude(Hauteur, X, Y);
    return Poids >= 1.0 ? Z : FMath::Lerp(Relief(Hauteur,Q), Z, Poids);
}

void TriangleEau(FGeometrie& Riviere, const FVector& A, const FVector& B, const FVector& C,
    const float (&Immersion)[3], EAspect Aspect, bool Siege)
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
        const int K44=Atlas42::Id(Aspect);
        const float Turbidite=(K44==5 || K44==9)?.218f:(K44==0?.161f:.144f);
        const FLinearColor Fond=Siege?FLinearColor(.012f,.094f,.132f):
            FLinearColor(.024f,Turbidite+.061f*Veine+.043f*Remous,.168f);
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

// Coordonnées de campagne. Interpolation du tracé de Theodose.inl entre les tours.
double DistanceEnceinte(const FVector2D& Q)
{
    const int Origine=FPaysage::CaseLocale(0,0);
    const double Y=Q.Y-Origine/Largeur;
    const auto Limite=[](int J){return J<44?27+(44-J)*2/3:J<57?27-(J-44)/3:23-(J-57)/7;};
    const int I=FMath::FloorToInt(Y);
    return Origine%Largeur+FMath::Lerp(double(Limite(I)),double(Limite(I+1)),Y-I)-Q.X;
}

float PisteOuest(const FVector2D& Q)
{
    const double Y=Q.Y-FPaysage::CaseLocale(0,0)/Largeur;
    if(Y<28. || Y>79.)return 0.f;
    const double D=DistanceEnceinte(Q);
    if(D<10. || D>37.)return 0.f;
    const double T=FMath::Max(0.,D-11.);
    const double Bord=.29*FMath::PerlinNoise2D(Q*.97);
    // Trois pistes de terre rejoignent les franchissements de la fosse.
    const double Talweg=Y-44.+T*.09-.54*FMath::Sin(T*.37);
    const double Rampe=Y-47.+T*.29+.49*FMath::Sin(T*.33);
    const double Sud=Y-64.+T*.32-.71*FMath::Sin(T*.48);
    const double Ecart=FMath::Min3(FMath::Abs(Talweg),FMath::Abs(Rampe),FMath::Abs(Sud));
    const double Usure=1.-FMath::SmoothStep(.16,.88,Ecart+Bord);
    const double Orniere=1.-FMath::SmoothStep(.02,.23,FMath::Abs(Ecart-.23+Bord*.25));
    return float((Usure*.77+Orniere*.22)*FMath::SmoothStep(10.,11.4,D)*(1.-FMath::SmoothStep(26.,37.,D)));
}

#include "Courbes44.inl"
#include "Patine45.inl"

void Modeler(const TArray<int32>& Sol, const TArray<int32>& Hauteur, const TBitArray<>& Pavage, EAspect Aspect, FGeometrie& Terrain, FGeometrie& Riviere, bool Siege,const FPlan50& Piste)
{
    TArray<FLinearColor> Couleurs;
    TArray<float> Lit, Couvert, Carrieres;
    TArray<float> Escarpe, Rives, Passages;
    for(int I=0;I<Total;++I){
        Escarpe.Add(Sol[I]==Falaise?1.f:0.f);
        Rives.Add(Sol[I]==Eau?1.f:0.f);
        Passages.Add(Sol[I]==Gue?1.f:0.f);
    }
    // Deux passes séparées des limites de collision pour atténuer la grille.
    auto Filtrer=[](TArray<float>& M){
        const TArray<float> Copie=M;
        for(int Y=1;Y<Profondeur-1;++Y)for(int X=1;X<Largeur-1;++X){
            const int I=Index(X,Y);
            M[I]=(Copie[I]*4+Copie[I+1]+Copie[I-1]+Copie[I+Largeur]+Copie[I-Largeur])*.125f;
        }
    };
    if(!Siege){
        Filtrer(Rives);Filtrer(Rives);
        Filtrer(Escarpe);Filtrer(Escarpe);
    }
    Carrieres.Reserve(Total);
    // Sentiers de desserte vers les ressources proches des deux halles.
    TArray<TPair<FVector2D,FVector2D>> Sentes;
    for(const FIntPoint& Base : {FPaysage::BaseOuest,FPaysage::BaseEst})
    {
        if(Siege)break;
        for(int TypeRessource : {Bois,Vivres,Or,Pierre})
        {
            double Meilleur=81.;
            FVector2D Destination=FVector2D::ZeroVector;
            const FVector2D Depart(Base.X,Base.Y+2.);
            for(int Y=Base.Y-8;Y<=Base.Y+8;++Y)
            for(int X=Base.X-8;X<=Base.X+8;++X)
            {
                if(!DansCarte(X,Y) || Sol[Index(X,Y)]!=TypeRessource)continue;
                const double D=(FVector2D(X,Y)-Depart).SizeSquared();
                if(D<Meilleur){Meilleur=D;Destination=FVector2D(X,Y);}
            }
            if(Meilleur<81. && Meilleur>1.)Sentes.Emplace(Depart,Destination);
        }
    }
    Couvert.Reserve(Total);
    Couleurs.Reserve(Total);
    Lit.Reserve(Total);
    for (int32 I = 0; I < Total; ++I)
    {
        const FVector2D Q(I % Largeur, I / Largeur);
        const float Nuance = .5f + .5f * FMath::PerlinNoise2D(Q * .37);
        Couleurs.Add(Teinte(Sol[I], Hauteur[I], Nuance, Aspect));
        Lit.Add(Sol[I] == Eau || Sol[I] == Gue ? 1.f : 0.f);
        Couvert.Add(Sol[I] == Bois ? 1.f : 0.f);
        Carrieres.Add(Sol[I]==Or || Sol[I]==Pierre ? 1.f:0.f);
    }

    constexpr int32 Resolution = Relief45::ResolutionSol;
    const int32 Colonnes = Siege?ResolutionSiege54:(Largeur+10) * Resolution + 1;
    const int32 Lignes = Siege?ResolutionSiege54:(Profondeur+10) * Resolution + 1;
    const double Rx=(Colonnes-1)/double(Largeur+10);
    const double Ry=(Lignes-1)/double(Profondeur+10);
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
        const FVector2D Q(X / Rx - 5.0, Y / Ry - 5.0);
        const double Poids = PoidsDuPavage(Pavage, Q);
        double Z = ReliefPave(Hauteur, Q, Poids);
        double EcartHalage=10000.;
        if(Siege)Z=Piste.Lit(Q,Z,EcartHalage);
        const float Eau44=Fondre(Rives,Q),Roc44=Fondre(Escarpe,Q),Gue44=Fondre(Passages,Q);
        if(!Siege){
            Z=Relief44::Talus(Hauteur,Q,Z,Eau44,Roc44,Gue44);
            if(Relief44::Pont(Aspect))Z-=Gue44*68.;
        }
        if(Siege && Z<NiveauEau){
            const double Bruit=FMath::PerlinNoise2D(Q*.28);
            double Large=0.;
            for(int K=0;K<8;++K){
                const double Phi=K*UE_DOUBLE_PI*.25;
                Large+=Fondre(Rives,Q+FVector2D(FMath::Cos(Phi),FMath::Sin(Phi))*(4.+.55*Bruit));
            }
            const double D=NiveauEau-Z;
            const double Fond=FMath::Lerp(85.+30.*Bruit,1400.,FMath::SmoothStep(.53,1.,Large*.125));
            Z=NiveauEau-FMath::Lerp(D,Fond,FMath::SmoothStep(0.,69.,D));
        }
        float Piste44=0;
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
            TraceSentier(Q, Aspect,EcartHalage) * .81f * (1.f - Rive));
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
        if (Poids < 1.0)
        {
            const float Argile = FMath::SmoothStep(.14f, .5f, Poussiere - Humidite * .62f);
            const float Herbage = FMath::SmoothStep(.13f, .47f, Humidite + Detail * .33f) * Prairie;
            const FLinearColor Ocre = Aspect == EAspect::Salines ? FLinearColor(.37f, .326f, .232f)
                : FLinearColor(.31f, .234f, .139f);
            Couleur = FMath::Lerp(Couleur, Ocre, Argile * .36f * (1.f - Rive));
            Couleur = FMath::Lerp(Couleur, FLinearColor(.16f, .235f, .089f), Herbage * .25f);
        }
        if (Poids < 1.0 && Z > NiveauEau + 20.0)
        {
            const float BoisLocal = Fondre(Couvert, Champ * .28 + Q * .72);
            const float Ombre = FMath::SmoothStep(.13f, .83f, BoisLocal) * (1.f - float(Poids));
            const FLinearColor Litiere = FMath::Lerp(FLinearColor(.071f, .065f, .034f),
                FLinearColor(.155f, .117f, .054f), FMath::Clamp(.49f + Poussiere, 0.f, 1.f));
            Couleur = FMath::Lerp(Couleur, Litiere, Ombre * .76f);
        }
        if(Poids<.98 && Z>NiveauEau+20.)
        {
            const float Masse=Fondre(Carrieres,Q+Distorsion*.21);
            const float Zone=FMath::SmoothStep(.013f,.55f,Masse);
            const float Humus=FMath::Clamp(.43f+Humidite*.63f+Detail*.14f,0.f,1.f);
            const FLinearColor HerbeLocale=FMath::Lerp(FLinearColor(.276f,.245f,.126f),FLinearColor(.105f,.205f,.067f),Humus);
            const float Vigueur=(Aspect==EAspect::Salines || Aspect==EAspect::Plateaux)?.17f:.42f;
            const float Melange=Vigueur*(1.f-Rive)*(1.f-float(Poids))*(1.f-TraceSentier(Q,Aspect));
            Couleur=FMath::Lerp(Couleur,HerbeLocale*(.96f+.24f*Detail),Melange);
            float Trace=0.f;
            if(FMath::Abs(Q.Y-FPaysage::BaseOuest.Y)<10.)
            for(const auto& Sente:Sentes)
            {
                const FVector2D P=Q-Sente.Key;
                if(P.SizeSquared()>120.)continue;
                const FVector2D Axe=Sente.Value-Sente.Key;
                const double T=FMath::Clamp(FVector2D::DotProduct(Axe,P)/Axe.SizeSquared(),0.,1.);
                const double Rayon=(P-Axe*T+Distorsion*.19).Size();
                const float Chemin=1.f-FMath::SmoothStep(.11f,.54f,float(Rayon));
                Trace=FMath::Max(Trace,Chemin);
            }
            Piste44=Trace;
            const float Passage=FMath::Max(Trace,Zone)*(1.f-Rive)*(1.f-float(Poids));
            const FLinearColor TerreNue=FMath::Lerp(FLinearColor(.44f,.314f,.181f),FLinearColor(.237f,.197f,.152f),Zone);
            Couleur=FMath::Lerp(Couleur,TerreNue*(1.f+.29f*Detail),Passage*.88f);
        }
        if(Siege && Poids<1. && Z>NiveauEau+20.){
            const float Usure=PisteOuest(Q)*float(1.-Poids)*(1.f-Rive);
            Couleur=FMath::Lerp(Couleur,FLinearColor(.364f,.218f,.105f)*(1.f+.29f*Detail),Usure);
        }
        if (Poids > 0.0)
        {
            const FLinearColor Pierre = FMath::Lerp(FLinearColor(.202f, .183f, .15f),
                FLinearColor(.41f, .358f, .288f), FMath::Clamp(.45f + Poussiere * .69f + Detail * .43f, 0.f, 1.f));
            // Les bandes claires suivent les façades des ruelles et leurs carrefours.
            const double BordX=Q.X-.31*FMath::Sin(Q.Y*.47);
            const double BordY=Q.Y-.36*FMath::Sin(Q.X*.51);
            const double Rue=FMath::Min(FMath::Abs(FMath::Sin((BordX-2.)*PI/6.)),
                FMath::Abs(FMath::Sin((BordY-2.)*PI/5.)));
            const float Usure=1.f-FMath::SmoothStep(.11f,.54f,float(Rue));
            Couleur = FMath::Lerp(Couleur, Pierre*(.81f+.45f*Usure), Poids * .97);
        }
        if(!Siege){
            if(const auto* Bio=Atlas42::Profil(Aspect)){
                const float PoidsSol=Atlas42::Id(Aspect)==4?.84f:.58f;
                Couleur=FMath::Lerp(Couleur,Bio->Sol*(.90f+.44f*Poussiere+.21f*Humidite),PoidsSol);
            }
            Couleur=Relief44::Terroir(Couleur,Q,Aspect,Z,Fondre(Couvert,Q*.985+Champ*.015),
                Eau44,Gue44,Piste44,Fondre(Carrieres,Q),Roc44);
            if(Relief45::Pilote(Aspect))
                Couleur=Relief45::Patine(Couleur,Q,Aspect,Eau44,Roc44,Fondre(Couvert,Q));
        }
        Couleur.A = 1.f;
        Terrain.Sommets.Add(FVector(Q.X * Pas, Q.Y * Pas, Z));
        Terrain.Couleurs.Add(Couleur);
        Terrain.UV0.Add(Q * (Pas / (Relief45::Pilote(Aspect)?698.:1150.)));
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
        Terrain.Normales[I] = FVector((Ouest - Est)*Rx, (Nord - Sud)*Ry, 2 * Pas).GetSafeNormal();
        if (A.Z > NiveauEau + 160.0)
        {
            const float RocAffleurant = FMath::SmoothStep(.12, .43, 1.0 - Terrain.Normales[I].Z);
            const float Grain = .57f + .43f * FMath::PerlinNoise2D(FVector2D(A.X, A.Y) / (Pas * 2.44));
            const FLinearColor Pierre = Aspect == EAspect::Plateaux ? FLinearColor(.32f, .215f, .158f)
                : FLinearColor(.32f, .31f, .273f);
            // Plans de rupture clairs, joints sombres et pieds de pente ombrés.
            const float Pente=FMath::SmoothStep(.019,.235,1.-Terrain.Normales[I].Z);
            const float Creux=FMath::Clamp(float((Ouest+Est+Nord+Sud-4.*A.Z)/145.),-1.f,1.f);
            const float Banc=FMath::Abs(FMath::Sin(float(.038*A.Z+.0017*A.X-.0011*A.Y)+Grain*3.f));
            const float Joint=1.f-FMath::SmoothStep(.07f,.36f,Banc);
            const float Cassure=FMath::Clamp(.80f+.48f*Grain-.37f*Joint-.18f*Creux,.38f,1.3f);
            const float RocheVisible=.32f*Pente+.61f*RocAffleurant;
            Terrain.Couleurs[I] = FMath::Lerp(Terrain.Couleurs[I], Pierre*Cassure, RocheVisible);
            Terrain.Couleurs[I] *= 1.f-.13f*Creux*Pente;
            if(const auto* Bio=Atlas42::Profil(Aspect)){
                auto& Ton=Terrain.Couleurs[I];
                Ton=FMath::Lerp(Ton,Bio->Roc*Cassure,FMath::Max(Pente,FMath::SmoothStep(640.f,1080.f,float(A.Z))));
                if(Aspect==EAspect::SeptCollines){
                    // Les reliefs praticables gardent de l'herbe même en hauteur.
                    const float Flanc=FMath::SmoothStep(.006f,.020f,float(1.-Terrain.Normales[I].Z));
                    const float BancClair=Flanc*FMath::SmoothStep(.53f,.82f,Grain)*.6f;
                    Ton=FMath::Lerp(Ton,FLinearColor(.54f,.48f,.36f)*Cassure,BancClair);
                    Ton*=.95f+.22f*FMath::SmoothStep(85.f,429.f,float(A.Z));
                }
                if(Atlas42::Id(Aspect)==6)
                    Ton=FMath::Lerp(Ton,FLinearColor(.89f,.94f,1.)*Cassure,FMath::SmoothStep(1260.f,1810.f,float(A.Z)+Grain*350));
            }
            Terrain.Couleurs[I].A=1.f;
        }
        if(!Siege){
            // Occlusion de contact le long des parois exposées ou dans les creux.
            const float Courbure=FMath::Clamp(float((Nord+Sud+Ouest+Est-4*A.Z)/130.),-1.f,1.f);
            const float Ciel=FMath::Clamp(float(Terrain.Normales[I].Z),.22f,1.f);
            Terrain.Couleurs[I]*=(.78f+.22f*Ciel-.22f*Courbure);
            Terrain.Couleurs[I].A=1.f;
        }
        if (X + 1 == Colonnes || Y + 1 == Lignes) continue;
        const int32 B = I + 1;
        const int32 C = I + Colonnes + 1;
        const int32 D = I + Colonnes;
        Terrain.Triangle(I, B, C);
        Terrain.Triangle(I, C, D);
        if (!Siege && (Immersion[I] > 0.f || Immersion[B] > 0.f || Immersion[C] > 0.f || Immersion[D] > 0.f))
        {
            const float PartieEst[] = {Immersion[I], Immersion[B], Immersion[C]};
            const float PartieOuest[] = {Immersion[I], Immersion[C], Immersion[D]};
            TriangleEau(Riviere, A, Terrain.Sommets[B], Terrain.Sommets[C], PartieEst, Aspect, Siege);
            TriangleEau(Riviere, A, Terrain.Sommets[C], Terrain.Sommets[D], PartieOuest, Aspect, Siege);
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

// Procedural masonry for the 1453 scenario, dimensions in centimetres.
struct FByzance
{
    FGeometrie& G;
    FVector O;
    const FLinearColor Pierre{.61f,.48f,.33f}, Rouge{.39f,.136f,.064f}, Plomb{.15f,.185f,.20f}, Ombre{.036f,.029f,.024f}, Or{.88f,.51f,.11f};
    void Face(FVector A,FVector B,FVector C,FVector D,FLinearColor T){
        Facette(G,O+A,O+B,O+C,T);
        Facette(G,O+A,O+C,O+D,T);
    }
    void Blocage(double X,double Y,double Z,double L,double P,double H,FLinearColor T,double Angle=0){
        FVector U(FMath::Cos(Angle),FMath::Sin(Angle),0),V(-U.Y,U.X,0),W(0,0,H);
        U*=L*.5;V*=P*.5;
        FVector B(X,Y,Z);
        const FVector Coins[]={B-U-V,B+U-V,B+U+V,B-U+V};
        for(int I=0;I<4;++I){
            const auto A=Coins[I],C=Coins[(I+1)%4];
            Face(A,C,C+W,A+W,T);
        }
        Face(Coins[0]+W,Coins[1]+W,Coins[2]+W,Coins[3]+W,T);
    }
    void Calotte(double X,double Y,double Z,double R,double H,int N){
        for(int I=0;I<N;++I){
            const double A=2.*PI*I/N,B=2.*PI*(I+1)/N;
            auto Point=[&](double Angle,double F){
                return FVector(X+R*FMath::Cos(Angle)*FMath::Cos(F),Y+R*FMath::Sin(Angle)*FMath::Cos(F),Z+H*FMath::Sin(F));
            };
            const FVector Bas(0,0,-R*.28);
            Face(Point(A,0)+Bas,Point(B,0)+Bas,Point(B,0),Point(A,0),Pierre);
            Blocage(X+R*FMath::Cos(A),Y+R*FMath::Sin(A),Z-R*.255,10,R*3./N,R*.21,Ombre,A);
            for(int J=0;J<8;++J){
                double F=J*PI/16,E=(J+1)*PI/16;
                Face(Point(A,F),Point(B,F),Point(B,E),Point(A,E),Plomb*(I%2?.94f:1.13f));
            }
        }
        Blocage(X,Y,Z+H-3,13,13,32,Or);
    }
    void Sophie(){
        Blocage(0,0,-65,1420,1210,91,Pierre);
        Blocage(0,0,24,1280,1060,362,Rouge);
        for(int I=0;I<6;++I)Blocage(0,0,51+I*57,1290,1070,11,Pierre);
        Blocage(0,0,385,1320,1090,25,Plomb);
        Blocage(0,0,409,748,748,295,Rouge);
        for(int S:{-1,1}){
            Calotte(S*387,0,532,296,228,28);
            for(int D:{-1,1}){
                Blocage(S*340,D*355,338,144,167,430,Pierre);
                Blocage(S*340,D*355,760,155,179,25,Plomb);
                Calotte(S*507,D*342,442,137,109,16);
            }
            for(int I=-6;I<=6;++I){
                double X=I*93;
                Blocage(X,S*544,43,33,83,338,Pierre);
                for(int J=0;J<2;++J)Blocage(X+43,S*538,92+148*J,34,11,91,Ombre);
            }
            for(int I=-4;I<=4;++I){
                double X=I*55;
                Blocage(X,S*378,423,25,10,223-FMath::Abs(I)*19,Ombre);
                Blocage(S*649,I*102,68,17,45,213,Ombre);
            }
        }
        Calotte(0,0,757,331,226,40);
        Blocage(0,0,1004,11,11,66,Or);
        Blocage(0,0,1042,47,10,10,Or);
    }
    // Three storeys on the curved retaining wall. Local X points outwards.
    void Arcade(double X,double Y,double Angle,double Portee){
        const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
        auto Pilier=[&](double U,double V,double Z,double L,double D,double H,FLinearColor Couleur){
            Blocage(X+C*U-S*V,Y+S*U+C*V,Z,L,D,H,Couleur,Angle);
        };
        Pilier(-21,0,-36,53,Portee+1,388,Rouge);
        for(int Etage=0;Etage<3;++Etage){
            const double Bas=Etage*110.;
            Pilier(5,0,Bas,32,Portee+2,12,Pierre);
            Pilier(7,0,Bas+11,7,Portee*.72,65,Ombre);
            Pilier(14,-Portee*.5,Bas+10,18,12,75,Pierre);
            Pilier(14,-Portee*.5,Bas+73,24,17,8,Pierre);
            for(int J=0;J<8;++J){
                const double A=PI*J/8,B=PI*(J+1)/8;
                auto Q=[&](double T,double R){
                    return FVector(X+12*C-S*R*FMath::Cos(T),Y+12*S+C*R*FMath::Cos(T),Bas+75+R*FMath::Sin(T));
                };
                Facette(G,O+Q(A,0),O+Q(A,Portee*.35),O+Q(B,Portee*.35),Ombre);
                Face(Q(A,Portee*.35),Q(A,Portee*.46),Q(B,Portee*.46),Q(B,Portee*.35),J%2?Pierre:Rouge);
            }
        }
        Pilier(0,0,329,72,Portee+2,18,Pierre);
        Pilier(-15,0,349,66,Portee+2,21,Rouge);
    }
    void Course(){
        Blocage(0,-201,-85,1230,1970,96,Pierre);
        Blocage(0,-150,11,868,2050,6,FLinearColor(.43f,.28f,.147f));
        for(int S:{-1,1})for(int I=0;I<24;++I){
            if(I==8 || I==19)continue;
            double Y=I*78-1135;
            for(int J=0;J<8;++J)Blocage(S*(414+J*25),Y,8,26,78,34+J*36,Pierre*(I%3?.84f:.95f));
            Arcade(S*640,Y,S<0?PI:0.,78);
            if(I%8!=1){
                Blocage(S*595,Y,295,22,22,129,Pierre);
                Blocage(S*612,Y,421,115,79,22,Rouge);
            }
        }
        for(int I=0;I<32;++I){
            const double A=PI*(I+.5)/32;
            Arcade(640*FMath::Cos(A),694+640*FMath::Sin(A),A,64);
            for(int J=0;J<8;++J){
                double R=414+J*25;
                Blocage(R*FMath::Cos(A),694+R*FMath::Sin(A),4,26,R*.102,38+J*36,Pierre,A);
            }
            const FVector Centre(0,694,14);
            Facette(G,Centre+O,Centre+O+FVector(416*FMath::Cos(A-.051),416*FMath::Sin(A-.051),0),Centre+O+FVector(416*FMath::Cos(A+.051),416*FMath::Sin(A+.051),0),FLinearColor(.43f,.28f,.147f));
        }
        for(int I=-5;I<=5;++I){
            Blocage(I*101,-1140,0,96,125,183,Pierre);
            Blocage(I*101,-1075,4,70,10,135,Ombre);
            Blocage(I*101,-1140,180,102,148,34,Rouge);
        }
        Blocage(0,-157,17,92,1470,28,Rouge);
        for(int S:{-1,1}){
            double Y=-157+S*555;
            Blocage(0,Y,42,158,158,36,Pierre);
            Blocage(0,Y,78,109,109,62,Plomb);
            for(int I=0;I<22;++I)Blocage(0,Y,140+I*19,65-I*1.6,65-I*1.6,20,S<0?Rouge:Pierre);
            Blocage(0,Y,558,17,17,23,Or);
        }
        for(int J=0;J<30;++J)Blocage(0,-157,42+J*6,39,23,8,Plomb,J*.4);
    }
};

void Bloc(FGeometrie& Decor, FRandomStream& Alea, const FVector& Centre, double Rayon, double Taille, FLinearColor Couleur)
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

#include "Nature.inl"
#include "Paysages30.inl"

void Aiguilles(FGeometrie& Bois, FRandomStream& Alea, const FVector& Racine, const FVector& Direction,
    double Portee, const FLinearColor& Vert)
{
    const FVector Traverse(-Direction.Y, Direction.X, 0.0);
    const FVector Normal = (FVector::UpVector + Direction * .32).GetSafeNormal();
    for (int32 J = 0; J < 7; ++J)
    {
        const double U = .20 + J * .105;
        const double V = (J % 2 == 0 ? 1.0 : -1.0) * Portee * Alea.FRandRange(.09f, .23f) * (1.0 - .41 * U);
        const FVector P = Racine + Direction * (U * Portee) + FVector::UpVector * (Portee * U * .26);
        const FVector Q = P + Traverse * V + Direction * (Portee * Alea.FRandRange(.18f, .31f));
        const int32 Debut = Bois.Ajouter(P - Direction * (Portee * .10), Normal, Vert * .71f);
        Bois.Ajouter(Q - FVector::UpVector * (Portee * .063), Normal, Vert * .89f);
        Bois.Ajouter(Q + Direction * (Portee * .22) + FVector::UpVector * (Portee * .09), Normal, Vert * 1.22f);
        Bois.Ajouter(P + Traverse * (V * .24) + FVector::UpVector * (Portee * .13), Normal, Vert);
        Bois.Triangle(Debut, Debut + 1, Debut + 2);
        Bois.Triangle(Debut, Debut + 2, Debut + 3);
    }
}

void Arbre(FGeometrie& Futaie, FRandomStream& Alea, const FVector& Pied, double Taille, bool Elance, EAspect Aspect)
{
    const double Hauteur = (Elance ? 805.0 : 665.0) * Taille;
    const double Portee = (Elance ? 142.0 : 219.0) * Taille;
    const FLinearColor Ecorce(.177f, .111f, .065f);
    const FLinearColor Vert = Aspect == EAspect::Plateaux ? FLinearColor(.107f, .175f, .057f)
        : Aspect == EAspect::Salines ? FLinearColor(.121f, .217f, .097f) : FLinearColor(.087f, .198f, .049f);
    const float Essence=Alea.FRand();
    const double Floraison=FMath::PerlinNoise2D(FVector2D(Pied)/1250.+FVector2D(7.7,4.2));
    const bool EnFleurs=!Elance && Floraison>.18 && Essence>.59f && Aspect!=EAspect::Salines;
    FLinearColor Olive = EnFleurs ? FLinearColor(.64f,.234f,.278f) : Elance ? FMath::Lerp(FLinearColor(.031f,.094f,.059f),Vert,Essence)
        : Essence>.76f ? FMath::Lerp(Vert,FLinearColor(.35f,.239f,.047f),(Essence-.76f)*3.95f)
        : FMath::Lerp(FLinearColor(.038f,.143f,.084f),FLinearColor(.167f,.264f,.052f),Essence);
    const int Climat42=Atlas42::Id(Aspect);
    if(Climat42==3 && !Elance)Olive=FMath::Lerp(FLinearColor(.43f,.035f,.01f),FLinearColor(.86f,.306f,.029f),Essence);
    if(Climat42==2)Olive=FLinearColor(.242f,.31f,.136f)*(.72f+.47f*Essence);
    if(Climat42==3 && Elance){
        for(int J=0;J<6;++J){
            FVector Tete=Pied+FVector(75*FMath::Cos(double(J)),75*FMath::Sin(double(J)),Hauteur*(.65+.06*J));
            Rameau(Futaie,Pied,Tete,7,3,FLinearColor(.205f,.31f,.065f));
            for(int N=0;N<3;++N)Aiguilles(Futaie,Alea,Tete-FVector(0,0,N*112),FVector(FMath::Cos(2.*N),FMath::Sin(2.*N),.2),89,Olive);
        }
        return;
    }
    if(Climat42==1 || Climat42==0 || Climat42==2){
        const bool Fin=Climat42==0;
        const double H42=Hauteur*(Climat42==2?.53:1.);
        const auto Sommet=Pied+FVector(0,0,H42*.76);
        Rameau(Futaie,Pied,Sommet,18*Taille,9*Taille,Ecorce);
        for(int N=0;N<6;++N){
            const auto D=FVector(FMath::Cos(N*2.4),FMath::Sin(N*2.4),0);
            const auto Bout=Sommet+D*(Fin?15.:132.)*Taille+FVector(0,0,Fin?(N-3)*78.*Taille:32*FMath::Sin(2.*N));
            Rameau(Futaie,Sommet-FVector(0,0,110*Taille),Bout,9,3,Ecorce);
            Bouquet(Futaie,Alea,Bout,(Fin?FVector(89-8*N,89-8*N,178):FVector(158,152,91))*Taille,Olive);
        }
        return;
    }
    const FVector Coude(Alea.FRandRange(-.075f, .075f) * Hauteur, Alea.FRandRange(-.063f, .063f) * Hauteur, .49 * Hauteur);
    const FVector Tronc = Pied + Coude;
    const FVector Cime = Pied + FVector(Coude.X * 1.44, Coude.Y * 1.44, Hauteur);
    Rameau(Futaie, Pied, Tronc, (Elance ? 12 : 18) * Taille, 9.0 * Taille, Ecorce);
    Rameau(Futaie, Tronc, Cime, 9.0 * Taille, 1.0 * Taille, Ecorce);
    const double Azimut = Alea.FRandRange(0.f, 2.f * PI);
    for(int I=0;I<3;++I){
        const double A=Azimut+I*2.0944;
        const FVector Racine=Pied+FVector(FMath::Cos(A),FMath::Sin(A),.18)*(48.*Taille);
        Rameau(Futaie,Pied+Coude*.16,Racine,11.*Taille,2.*Taille,Ecorce*.74f);
    }
    for (int32 I = 0; I < 5; ++I)
    {
        const double Orientation = Azimut + I * 2.399963;
        const double Etage = .28 + .111 * I + Alea.FRandRange(-.042f, .047f);
        const FVector Direction(FMath::Cos(Orientation), FMath::Sin(Orientation), 0);
        const FVector Amorce = Etage < .49 ? FMath::Lerp(Pied, Tronc, Etage / .49) : FMath::Lerp(Tronc, Cime, (Etage - .49) / .51);
        const double Envergure = Portee * Alea.FRandRange(.70f, 1.30f) * (1.0 - (Elance ? .142 : .073) * I);
        const FVector Fourche = Amorce + Direction * (Envergure * .55) + FVector(0, 0, Hauteur * .12);
        const FVector Bout = Fourche + Direction * (Envergure * .46) + FVector(0, 0, Hauteur * .12);
        Rameau(Futaie, Amorce, Fourche, 7.0 * Taille, 4.0 * Taille, Ecorce);
        Rameau(Futaie, Fourche, Bout, 4.0 * Taille, 1.2 * Taille, Ecorce);
        const FVector Ramille(-Direction.Y, Direction.X, 0);
        const FVector Touffe = Fourche + Ramille * Envergure * .45 + FVector(0, 0, Hauteur * .081);
        Rameau(Futaie, Fourche, Touffe, 2.9 * Taille, .8 * Taille, Ecorce);
        const double Volume = Envergure * Alea.FRandRange(.54f, .84f);
        if (Elance)
        {
            Aiguilles(Futaie, Alea, Amorce, Direction, Envergure * 1.24, Olive);
            Aiguilles(Futaie, Alea, Fourche, Ramille, Envergure * .68, Vert);
            Bouquet(Futaie, Alea, Bout, FVector(Volume * .90, Volume * .73, Volume * .83), Olive);
        }
        else
        {
            const FLinearColor Bourgeon = FMath::Lerp(EnFleurs?FLinearColor(.99f,.71f,.64f):Vert, Olive, Alea.FRandRange(.36f, .77f));
            Bouquet(Futaie, Alea, Bout, FVector(Volume, Volume * .83, Volume * .67), Olive);
            Bouquet(Futaie, Alea, Touffe, FVector(Volume * .62, Volume * .82, Volume * .52), Bourgeon);
        }
    }
    Bouquet(Futaie, Alea, Cime - FVector(0, 0, .073 * Hauteur),
        FVector(Portee * (Elance ? .41 : .57), Portee * .52, Hauteur * (Elance ? .13 : .16)), Olive);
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

#include "Rives44.inl"
#include "Relief45.inl"

void Planter(FGeometrie& Futaie, FGeometrie& Decor, const TArray<int32>& SolVoisin, const TArray<int32>& Hauteur, int32 X, int32 Y, int32 Type, FRandomStream& Alea, EAspect Aspect)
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
            const double Taille = I == 0 ? Foret.FRandRange(.65f, 1.19f) : Foret.FRandRange(.36f, .56f);
            const bool Elance = Foret.FRand() < (Aspect == EAspect::Plateaux ? .69f : .38f);
            Arbre(Futaie, Foret, Position, Taille, Elance, Aspect);
        }
        return;
    }
    if(Type==Gue)
    {
        if(Relief44::Pont(Aspect))return;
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
    if(Type==Falaise && X>0 && Y>0 && X+1<Largeur && Y+1<Profondeur)
    {
        const FVector2D Gradient(Hauteur[Index(X+1,Y)]-Hauteur[Index(X-1,Y)],
                                 Hauteur[Index(X,Y+1)]-Hauteur[Index(X,Y-1)]);
        const double Denivele=Gradient.Size();
        // Les strates massives ne couvrent que les ruptures, pas le sommet entier.
        if(const auto* Climat=Atlas42::Profil(Aspect)){
            if(Denivele>255.)Relief44::Corniche(Futaie,Hauteur,X,Y,Gradient,Climat->Roc,Atlas42::Id(Aspect)==6);
            return;
        }
        if(Denivele>184.)
        {
            // Le grand axe de la strate suit la courbe de niveau.
            const FVector2D Amont=Gradient/Denivele;
            const FVector2D Ligne(Amont.Y,-Amont.X);
            const double Axe=FMath::Atan2(Ligne.Y,Ligne.X);
            FRandomStream BancRoc(Index(X,Y)+782329);
            for(int K=0;K<2;++K)
            {
                const double Ecart=K==0?-.19:.22;
                const FVector2D Q=FVector2D(X,Y)+Ligne*Ecart+Amont*BancRoc.FRandRange(-.16f,.12f);
                const double R=BancRoc.FRandRange(116.f,177.f);
                const double H=FMath::Clamp(Denivele*.43,103.,263.)*BancRoc.FRandRange(.76f,1.22f);
                Strate30(Futaie,BancRoc,FVector(Q*Pas,Relief(Hauteur,Q)-19.),
                    Axe+BancRoc.FRandRange(-.27f,.27f),R,H,false,true);
            }
        }
    }
    if (Type == Falaise && Alea.FRand() < .71f)
    {
        // Éboulis au contact de la prairie. Aucun ajout sur la case de passage.
        FRandomStream Talus(Index(X,Y)+175247);
        for(const FIntPoint& D : {FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)})
        {
            if(!DansCarte(X+D.X,Y+D.Y) || SolVoisin[Index(X+D.X,Y+D.Y)]!=Libre)continue;
            for(int K=0;K<5;++K)
            {
                const double T=Talus.FRandRange(-.33f,.33f);
                const double S=Talus.FRandRange(.22f,.39f);
                const FVector2D Q(X+D.X*S-D.Y*T,Y+D.Y*S+D.X*T);
                const double R=Talus.FRandRange(12.f,43.f);
                Bloc(Decor,Talus,FVector(Q*Pas,Relief(Hauteur,Q)-4.),R,R*.91,
                    FLinearColor(.29f,.253f,.192f)*Talus.FRandRange(.58f,1.28f));
            }
        }
        return;
    }

    if(Type==Falaise)
    {
        const FLinearColor C=Aspect==EAspect::Plateaux ? FLinearColor(.44f,.24f,.133f) : FLinearColor(.39f,.34f,.24f);
        for(int I=0;I<2;++I){
            const FVector2D Q(X+Alea.FRandRange(-.30f,.30f),Y+Alea.FRandRange(-.30f,.30f));
            const double R=Alea.FRandRange(44.f,98.f);
            if(I==0)
            {
                const double Direction=FMath::PerlinNoise2D(Q*.09)*2.5;
                Strate30(Futaie,Alea,FVector(Q*Pas,Relief(Hauteur,Q)-5.),Direction,R*1.72,R*Alea.FRandRange(1.05f,2.23f),false,true);
            }
            else Bloc(Decor,Alea,FVector(Q*Pas,Relief(Hauteur,Q)-3.),R,R*Alea.FRandRange(.65f,2.35f),C);
        }
        return;
    }
    // Petits massifs répartis autour de la case effectivement récoltable.
    FRandomStream Local(Index(X,Y)+59929);
    const double Angle=Local.FRandRange(0.f,2.f*PI);
    auto Pied=[&](double A,double R){
        const FVector2D Q=FVector2D(X,Y)+FVector2D(FMath::Cos(A),FMath::Sin(A))*(R/Pas);
        return FVector(Q*Pas,Relief(Hauteur,Q)-3.);
    };
    if(Type==Vivres)
    {
        for(int I=0;I<3;++I)
            Grenadier(Futaie,Local,Pied(Angle+I*2.0944,66.),I==0?81.:Local.FRandRange(46.f,64.f));
        return;
    }
    // Un front de taille partagé par les cases voisines, avec un sommet irrégulier.
    const double Veine=.34+FMath::PerlinNoise2D(FVector2D(X,Y)*.14)+Local.FRandRange(-.7f,.7f);
    const double TailleRoc=Local.FRandRange(.76f,1.13f);
    const double Sommet=(Type==Or?198.:168.)*TailleRoc*Local.FRandRange(.72f,1.32f);
    Strate30(Futaie,Local,Pied(Angle,Local.FRandRange(13.f,45.f)),Veine,147.*TailleRoc,Sommet,Type==Or,false);
    Strate30(Futaie,Local,Pied(Angle+PI,91.),Veine+.53,93.,Sommet*.54,Type==Or,false);
    for(int I=0;I<5;++I){
        const double A=Angle+I*2.399963;
        Affleurement(Futaie,Local,Pied(A,Local.FRandRange(78.f,121.f)),
            Local.FRandRange(36.f,65.f),Type==Or,Angle+Local.FRandRange(-.48f,.48f));
    }
    for(int I=0;I<15;++I){
        const double R=Local.FRandRange(5.f,20.f);
        const FVector Base=Pied(Angle+I*2.399963,Local.FRandRange(120.f,161.f));
        Bloc(Futaie,Local,Base,R,R*.71,FLinearColor(.215f,.193f,.158f));
    }
}

#include "Prairie47.inl"
#include "Cote1453.inl"

void Touffes(FGeometrie& Decor, const TArray<int32>& Hauteur, int32 X, int32 Y, EAspect Aspect, bool Lisiere,
             FGeometrie& Brins48,FPrairie47& Prairie,const Relief45::FRelief& Surface47,bool PiloteActif)
{
    if(TraceSentier(FVector2D(X,Y),Aspect)<.18f)Prairie30(Brins48,Hauteur,X,Y,Lisiere);
    const FVector2D Case(X, Y);
    const float Densite = FMath::PerlinNoise2D(Case * .42);
    const int32 Nombre = FMath::RoundToInt((Lisiere ? 4.7f : 3.8f) + 5.f * Densite);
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
        const float Sec = FMath::SmoothStep<float>(-.2f, .41f, float(Densite + Herbe.FRandRange(-.31f, .24f)));
        const FLinearColor Pointe = FMath::Lerp(Lisiere ? FLinearColor(.18f, .266f, .073f)
            : FLinearColor(.27f, .33f, .093f), FLinearColor(.57f, .416f, .176f), Sec);
        if (Lisiere && I == 0 && Densite > .30f)
        {
            Bouquet(Decor, Herbe, Base + FVector(0,0,24), FVector(33,22,23), FLinearColor(.126f,.173f,.047f));
        }
        if(Prairie.Motte)Prairie.Semer(Q,Index(X,Y),I,Surface47,PiloteActif);
        for (int32 Brin = 0; Brin < 4; ++Brin)
        {
            // Garder les mêmes tirages pour les fleurs et roches de la passe historique.
            if(Prairie.Motte){Herbe.FRand();Herbe.FRand();Herbe.FRand();continue;}
            const double Angle = Herbe.FRandRange(0.f, 2.f * PI);
            const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0);
            const FVector P = Base + Direction * Herbe.FRandRange(2.f, 16.f);
            const int32 A = Brins48.Ajouter(P, Normale, FLinearColor(.065f, .085f, .022f));
            Brins48.Ajouter(P + FVector(-Direction.Y, Direction.X, 0) * 5, Normale, FLinearColor(.113f, .13f, .033f));
            Brins48.Ajouter(P + Direction * 11 + FVector(0, 0, Herbe.FRandRange(10.f, 26.f)), Normale, Pointe);
            // Conserver la normale éclairée sur la face visible depuis la caméra sud.
            if(Direction.Y * 26. > 11.) Brins48.Triangle(A,A+1,A+2);
            else Brins48.Triangle(A,A+2,A+1);
        }
        if (I % 4 == 0 && Densite > .17f)
        {
            const FVector Tige = Base + FVector(3, -2, 22);
            const FLinearColor Fleur = Aspect == EAspect::Salines ? FLinearColor(.70f, .61f, .42f)
                : FLinearColor(.49f, .32f, .43f);
            Facette(Brins48, Base, Base + FVector(2, 0, 5), Tige, FLinearColor(.21f, .29f, .073f));
            Facette(Brins48, Tige + FVector(-4, 0, -1), Tige + FVector(3, -4, 0), Tige + FVector(4, 3, 0), Fleur);
        }
    }
}

#include "ValleeCypres.inl"
#include "Galata52.inl"

void Eclairer(UWorld* Monde, TArray<TWeakObjectPtr<AActor>>& Acteurs, bool Cypres)
{
    if (!TActorIterator<ADirectionalLight>(Monde))
    {
        ADirectionalLight* Soleil = Monde->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-47, -38, 0));
        if (Soleil)
        {
            Acteurs.Add(Soleil);
            UDirectionalLightComponent* Lumiere = Soleil->FindComponentByClass<UDirectionalLightComponent>();
            Lumiere->SetMobility(EComponentMobility::Movable);
            Lumiere->SetWorldRotation(FRotator(Cypres?-31:-36,-49,0));
            Lumiere->SetCastShadows(true);
            Lumiere->SetDynamicShadowDistanceMovableLight(30000);
            if(Cypres){
                Lumiere->ContactShadowLengthInWS=true;
                Lumiere->ContactShadowLength=Scalability::GetQualityLevels().ShadowQuality>=2?28.f:0.f;
                Lumiere->ContactShadowCastingIntensity=.72f;
                Lumiere->MarkRenderStateDirty();
            }
            Lumiere->SetIntensity(Cypres?6.35f:6.6f);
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
            // Éviter de compter deux fois le rebond de ciel sous Lumen.
            Lumiere->SetIntensity(Cypres?(Scalability::GetQualityLevels().GlobalIlluminationQuality>0?1.38f:2.45f):2.05f);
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

void FPaysage::ChaineVisible50(bool Visible)const
{
    if(Chaine50.IsValid() && Chaine50->IsVisible()!=Visible)Chaine50->SetVisibility(Visible);
}

double FPaysage::AltitudeVisuelle(const FVector2D& Q) const
{
    const double Poids = PoidsDuPavage(Urbain, Q);
    double Ecart=0.;
    const double Z=ReliefPave(PentesGalata.IsEmpty()?Hauteur:PentesGalata, Q, Poids) + 2.3 * Poids;
    return FMath::Max(NiveauEau-9.,Plan50.Abscisses.IsEmpty()?Z:Plan50.Lit(Q,Z,Ecart));
}

TArray<FString> FPaysage::Cartes()
{
    TArray<FString> Noms;
    for (FEntreeAtlas& Entree : LireAtlas())
    {
        Noms.Add(MoveTemp(Entree.Nom));
    }
    if(Noms.Num()==Atlas42::Debut)for(const auto& P:Atlas42::Profils)Noms.Add(P.Nom);
    return Noms;
}

bool FPaysage::ApercuHistorique(int32 Carte,TArray<uint8>& Mini,bool Immense)
{
    const int K=Istanbul(Carte)?0:Carte-Atlas42::Debut;
    if(K<0 || K>=int(UE_ARRAY_COUNT(Atlas42::Profils)))return false;
    TArray<int> Types,Z;
    const int W=Immense?320:224,H=Immense?240:168;
    Atlas42::Generer(K,W,H,Types,Z,Carte,true);
    Mini.Init(0,56*42);
    for(int Y=0;Y<42;++Y)for(int X=0;X<56;++X){
        const int I=(2*X+1)*W/112+W*((2*Y+1)*H/84);
        Mini[X+56*Y]=Types[I]==Eau?1:Types[I]==Falaise?2:Types[I]==Bois?4:Z[I]>370?3:0;
    }
    return true;
}

bool FPaysage::VerifierNav(UWorld* Monde) const
{
    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(Monde);
    if(!Nav || !Nav->GetDefaultNavDataInstance())return false;
    FNavLocation A,B;
    auto Projeter=[&](FIntPoint P,FNavLocation& Sortie){
        return Nav->ProjectPointToNavigation(FVector(P.X*Pas,P.Y*Pas,Hauteur[P.X+P.Y*Largeur]),Sortie,FVector(180,180,450));
    };
    if(!Projeter(BaseOuest+FIntPoint(5,0),A) || !Projeter(BaseEst-FIntPoint(5,0),B))return false;
    auto* Trajet=UNavigationSystemV1::FindPathToLocationSynchronously(Monde,A.Location,B.Location);
    const bool Continu=Trajet && Trajet->IsValid() && !Trajet->IsPartial();
    if(Rives52.IsEmpty())return Continu;
    if(Continu)return false;
    for(auto Base:{BaseOuest,BaseEst}){
        if(!Projeter(Base+FIntPoint(-5,0),A) || !Projeter(Base+FIntPoint(5,0),B))return false;
        auto* Local=UNavigationSystemV1::FindPathToLocationSynchronously(Monde,A.Location,B.Location);
        if(!Local || !Local->IsValid() || Local->IsPartial())return false;
    }
    return true;
}

bool FPaysage::BasesConnectees(bool Siege) const
{
    if (Sol.Num() != Total)
    {
        return false;
    }
    const int32 Depart = Siege?CaseLocale(-22,42):Index(BaseOuest.X, BaseOuest.Y);
    const int32 Arrivee = Siege?CaseLocale(79,54):Index(BaseEst.X, BaseEst.Y);
    if (!Praticable(Sol[Depart]) || !Praticable(Sol[Arrivee]))
    {
        return false;
    }

    if(!Rives52.IsEmpty()){
        if(Rives52[Depart]!=1 || Rives52[Arrivee]!=2 || Sol.Contains(Gue))return false;
        // La même étendue navigable doit desservir les deux rives.
        TBitArray<> Vu(false,Total);
        for(int I=0;I<Total;++I)if(!Vu[I] && Sol[I]==Eau){
            int Bords=0;
            TArray<int> Mer;Mer.Add(I);Vu[I]=true;
            for(int N=0;N<Mer.Num();++N){
                int Q=Mer[N];
                for(int D:{1,-1,Largeur,-Largeur}){
                    int J=Q+D;
                    if(!Sol.IsValidIndex(J) || FMath::Abs(J%Largeur-Q%Largeur)>1 || Vu[J])continue;
                    if(Sol[J]==Eau){Vu[J]=true;Mer.Add(J);}
                    else if(Sol[J]==Libre)Bords|=Rives52[J];
                }
            }
            if(Bords==3)return true;
        }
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

#include "Muraille.inl"
AActor* FPaysage::Echafaudage(UWorld* Monde,int I,int Phase) const{
    FGeometrie G;
    FByzance B{G,FVector::ZeroVector};
    const FLinearColor BoisBrut(.38f,.19f,.065f),Planches(.61f,.36f,.15f),Calcaire(.52f,.45f,.34f);
    B.Blocage(0,0,-38,524,524,48,Calcaire);
    for(int S:{-1,1}){
        B.Blocage(0,S*210,9,465,37,42+Phase*37,Calcaire);
        B.Blocage(S*210,0,9,37,421,42+Phase*37,Calcaire);
        for(int P:{-1,0,1}){
            B.Blocage(P*235,S*235,0,19,19,125+Phase*65,BoisBrut);
            B.Blocage(S*235,P*235,0,18,18,125+Phase*65,BoisBrut);
        }
        for(int T=0;T<=Phase;++T){
            B.Blocage(0,S*229,80+T*64,530,48,11,Planches);
            B.Blocage(S*229,0,80+T*64,48,530,11,Planches);
        }
        for(int P=0;P<5;++P)B.Blocage(335*S,0,P*15,49,310-P*14,13,Planches);
    }
    for(const FVector& V:G.Sommets)G.UV0.Add(FVector2D(V.X+.46*V.Z,V.Y-.73*V.Z)/315.);
    auto* A=Monde->SpawnActor<AActor>();
    auto* M=NewObject<UProceduralMeshComponent>(A);A->SetRootComponent(M);
    M->SetCanEverAffectNavigation(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->RegisterComponent();
    const int X=I%Largeur,Y=I/Largeur;
    A->SetActorLocation(FVector(X*Pas,Y*Pas,AltitudeVisuelle({double(X),double(Y)})));
    G.Envoyer(*M,0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Atelier/M_Prairie.M_Prairie")),false);
    return A;
}


bool FPaysage::Creer(UWorld* Monde, int32 Carte, bool Siege)
{
    NiveauEau=Siege?0.:-60.;
    ResolutionSiege54=Siege && FParse::Param(FCommandLine::Get(),TEXT("Relief2017"))?2017:FPlan50::Echantillons;
    if(Siege){UE_LOG(LogTemp,Display,TEXT("RELIEF54 terrain=%dx%d"),ResolutionSiege54,ResolutionSiege54);}
    FPaysage Donnees;
    const TArray<FEntreeAtlas> Atlas = LireAtlas();
    if(!Monde)return false;
    const bool Detroits=!Siege && Istanbul(Carte) && VersionDetroit!=3601;
    const bool SeptCollines=Detroits && VersionDetroit==VersionCollines;
    const int K42=Detroits?0:Carte-Atlas42::Debut;
    if(Siege && K42>=0)return false;
    if(K42>=0 && K42<int(UE_ARRAY_COUNT(Atlas42::Profils)))
        Atlas42::Generer(K42,Largeur,Profondeur,Donnees.Sol,Donnees.Hauteur,Detroits?Carte:INDEX_NONE,SeptCollines);
    else if(!Atlas.IsValidIndex(Carte) || !Munir(Donnees.Sol,Donnees.Hauteur,
        (!Siege && Carte>=3 ? FString(TEXT("Libre")) : FString()) + Atlas[Carte].Fichier,Siege))return false;
    if(SeptCollines){
        // Composantes des deux continents, même après épuisement des ressources.
        Donnees.Rives52.Init(0,Total);
        uint8 Rive=0;
        for(auto Base:{BaseOuest,BaseEst}){
            TArray<int> File;
            int Q=Index(Base.X,Base.Y);
            if(Donnees.Rives52[Q])return false;
            Donnees.Rives52[Q]=++Rive;
            File.Add(Q);
            for(int N=0;N<File.Num();++N){
                int I=File[N];
                for(int D:{1,-1,Largeur,-Largeur}){
                    int J=I+D;
                    if(!Donnees.Sol.IsValidIndex(J) || FMath::Abs(J%Largeur-I%Largeur)>1 ||
                       Donnees.Rives52[J] || Donnees.Sol[J]==Eau || Donnees.Sol[J]==Falaise)continue;
                    Donnees.Rives52[J]=Rive;File.Add(J);
                }
            }
        }
    }
    if(!Siege && !Donnees.BasesConnectees(false))return false;
    Rives52=MoveTemp(Donnees.Rives52);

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
    Plan50=FPlan50{};
    Chaine50.Reset();
    Sol = MoveTemp(Donnees.Sol);
    Hauteur = MoveTemp(Donnees.Hauteur);
    // La rive asiatique d'une partie libre ménage une base. En campagne le détroit
    // et la Corne d'Or sont continus, sans les gués d'équilibrage.
    if(Siege)for(int32 I=0;I<Total;++I){
        int32 X=I%Largeur-52,Y=I/Largeur-21;
        const int32 Rive=FMath::RoundToInt(98.4+1.5*FMath::Sin(.33*Y)+.25*FMath::Max(0,39-Y));
        if(Sol[I]==3 || (Y>=27 && Y<=54 && X>=85 && X<=Rive)
            || (X>=83 && X<98 && Y>=56 && (Y>=67 || X>83+FMath::RoundToInt(2.*FMath::Sin((66-Y)*.3))))){
            Sol[I]=1;
            Hauteur[I]=-182;
        }
    }

    TArray<FIlot> Asie;
    if(Siege){
        #include "Corne54.inl"
        #include "Asie.inl"
        // A navigable bay south of the Ottoman camp, opening onto Marmara.
        for(int X=0;X<150;++X){
            const int Plage=X<36?85+FMath::Max(0,24-X)/4:
                X<73?85+(X-36)*2/3+FMath::RoundToInt(2.*FMath::Sin((X-36)*.25)):111;
            for(int Y=Plage;Y<Profondeur;++Y){
                int I=Index(X,Y);
                Sol[I]=1;Hauteur[I]=-FMath::Min(215,92+(Y-Plage)*33);
            }
            if(X<65)for(int Y=Plage-5;Y<Plage;++Y){
                int I=Index(X,Y);Sol[I]=0;Hauteur[I]=32+(Plage-1-Y)*29;
            }
        }
        // Broad western staging ground, with four deposits and a clear siege road.
        for(int Y=23;Y<=63;++Y)for(int X=-43;X<=15;++X){
            const int I=CaseLocale(X,Y);
            const double R=FMath::Max(FMath::Abs(X+22)/14.,FMath::Abs(Y-42)/12.);
            const double A=FMath::Min(FMath::SmoothStep(1.,1.5,R),FMath::SmoothStep(2.,6.,FMath::Abs(Y-44.)));
            if(A<.8){
                Sol[I]=0;
                Hauteur[I]=FMath::RoundToInt(FMath::Lerp(180.,double(Hauteur[I]),A));
            }
        }
        for(const auto& P:TArray<FIntVector>{{-30,39,4},{-20,48,5},{-26,48,6},{-26,36,7},{-8,39,4},{4,51,6}})
            for(int X=0;X<2;++X)for(int Y=0;Y<2;++Y)Sol[CaseLocale(P.X+X,P.Y+Y)]=P.Z;
        for(int Y=36;Y<=40;++Y)for(int X=-33;X<=-30;++X)Sol[CaseLocale(X,Y)]=4;
    }
    UProceduralMeshComponent* Maillage = NewObject<UProceduralMeshComponent>(Support, TEXT("Terrain"));
    Support->SetRootComponent(Maillage);
    Support->AddInstanceComponent(Maillage);
    // Le sol reçoit les ombres. Éviter les auto-ombres sur l'eau et les brins.
    Maillage->SetCastShadow(Siege && Carte==3);
    Maillage->SetCanEverAffectNavigation(false);
    Maillage->RegisterComponent();

    UProceduralMeshComponent* Foret = NewObject<UProceduralMeshComponent>(Support, TEXT("Futaie"));
    Foret->SetupAttachment(Maillage);
    Foret->SetCastShadow(true);
    Foret->SetCastContactShadow(false);
    Foret->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Support->AddInstanceComponent(Foret);
    Foret->RegisterComponent();

    const EAspect Aspect = SeptCollines?EAspect::SeptCollines:K42>=0?EAspect(int(EAspect::Historique)+K42):Atlas[Carte].Aspect;
    FGeometrie Terrain, Riviere, Decor, Futaie, Brins48;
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
        FIlot Bloc{52+FCString::Atoi(*C[1]),21+FCString::Atoi(*C[2]),FCString::Atoi(*C[3]),FCString::Atoi(*C[5]),C[4]};
        if(Bloc.Y<21+37 && Bloc.X>=52+60)Bloc.Y-=FPlan50::Nord;
        if(Bloc.Taille<1 || Bloc.Taille>Largeur || Bloc.X<0 || Bloc.Y<0 || Bloc.X>Largeur-Bloc.Taille || Bloc.Y>Profondeur-Bloc.Taille)return false;
        if (Bloc.Nom == TEXT("Jardin"))
        {
            if (Bloc.Taille != 1 || Sol[Index(Bloc.X, Bloc.Y)] != Libre) return false;
            Jardins.Add(FIntPoint(Bloc.X, Bloc.Y));
            continue;
        }
        // Connect the old core to the western neighbourhoods.
        if(Bloc.X==94 && Bloc.Y>58 && Bloc.Y<87 && (Bloc.Nom=="Courtine" || Bloc.Nom=="Bastion" || Bloc.Nom=="Seuil")){
            Sol[Index(Bloc.X,Bloc.Y)]=0;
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
    if(Siege){
        Ilots.Append(Asie);
        for(const auto& Lot:Asie)for(int Y=Lot.Y;Y<Lot.Y+Lot.Taille;++Y)
            for(int X=Lot.X;X<Lot.X+Lot.Taille;++X){Monuments[Index(X,Y)]=true;Urbain[Index(X,Y)]=true;}
        #include "Theodose.inl"
        #include "Quartiers.inl"
        for(const auto& Lot:Ilots){
            const bool Quai54=Lot.Nom=="Quai" || Lot.Nom=="Ponton";
            if(!Quai54 && (Lot.Y>=58 || Lot.X<112))continue;
            int Z54=0;
            for(int Y=Lot.Y;Y<Lot.Y+Lot.Taille;++Y)for(int X=Lot.X;X<Lot.X+Lot.Taille;++X)
                Z54+=Hauteur[Index(X,Y)];
            for(int Y=Lot.Y;Y<Lot.Y+Lot.Taille;++Y)for(int X=Lot.X;X<Lot.X+Lot.Taille;++X)
                if(Sol[Index(X,Y)]!=Eau)Hauteur[Index(X,Y)]=Quai54?245:Z54/(Lot.Taille*Lot.Taille);
        }
        TracerHalage50();
        UE_LOG(LogTemp,Display,TEXT("RTS_ASIE maisons=%d"),Asie.Num());
    }
    // La simulation garde Hauteur. Seul le coeur des massifs inaccessibles monte.
    // Le premier anneau reste intact pour raccorder pistes, berges et bâtiments.
    TArray<int32> RocVisuel=Hauteur;
    PentesGalata.Reset();
    if(Siege && Carte==3){
        // Les ruelles du CSV sont toutes à 1,5 m, même entre deux parcelles
        // à 9 m. Raccorder leurs altitudes sans toucher aux parcelles ni au halage.
        for(int Iter=0;Iter<10;++Iter)
        for(int Y=17-FPlan50::Nord;Y<=26-FPlan50::Nord;++Y)for(int X=61;X<=79;++X){
            const int Q=CaseLocale(X,Y);
            if(Sol[Q]!=Libre || Monuments[Q] || Hauteur[Q]>200 ||
               Plan50.Dans(Q,EZone50::Couloir))continue;
            int Z=0;
            for(int D:{-1,1,-Largeur,Largeur})Z+=RocVisuel[Q+D];
            RocVisuel[Q]=FMath::Max(Hauteur[Q],(Z+2)/4);
        }
        PentesGalata=RocVisuel;
    }
    for(int Y=1;Y<Profondeur-1;++Y)
    for(int X=1;X<Largeur-1;++X)
    {
        const int I=Index(X,Y);
        if(Sol[I]!=Falaise || Hauteur[I]<400 || Plan50.Dans(I,EZone50::Couloir))continue;
        bool Interieur=true;
        for(int V=-1;V<=1;++V)
        for(int U=-1;U<=1;++U)
        {
            const int J=Index(X+U,Y+V);
            if(Sol[J]!=Falaise || Urbain[J] || Monuments[J])Interieur=false;
        }
        if(!Interieur)continue;
        const FVector2D Q(X,Y);
        const double Crete=1.-FMath::Abs(FMath::PerlinNoise2D(Q*.153)*1.7);
        const double Dent=FMath::PerlinNoise2D(Q*.48);
        const double Gain=Atlas42::Profil(Aspect)?.67:Aspect==EAspect::Plateaux?1.18:.93;
        RocVisuel[I]+=FMath::RoundToInt(Gain*FMath::Clamp(150.+201.*Crete+124.*Dent,75.,420.));
    }
    Relief45::FRelief Pilote;
    const bool V2=!Siege && Relief45::Pilote(Aspect);
    if(V2 && !Pilote.Charger(Aspect)){
        UE_LOG(LogTemp,Error,TEXT("PILOTE45 import incomplet, vérifier Content/SeuilU2/Relief45"));
        return false;
    }
    Modeler(Sol, RocVisuel, Urbain, Aspect, Terrain, Riviere, Siege,Plan50);
    TUniquePtr<FCote1453> Rivage1453;
    if(Siege){
        Rivage1453=MakeUnique<FCote1453>();
        if(!Rivage1453->Charger(Pilote,Aspect)){
            UE_LOG(LogTemp,Error,TEXT("COTE1453 missing materials or rocks"));
            return false;
        }
        Rivage1453->Zones.Structures(*this,Largeur);
        Rivage1453->Zones.HaulRoute(Plan50.Axe,FPlan50::Rayon);
        Rivage1453->Preparer(Terrain,Riviere);
    }
    Pilote.Surface=&Terrain;
    FPrairie47 Prairie;
    Prairie.Preparer(false);
    if(Siege)Rivage1453->Caler(Pilote,Plan50,Support,Prairie.DebutFondu);
    if(!Siege && !SeptCollines)Relief44::Ponts(Futaie,Sol,Aspect,Detroits);
    FRandomStream Alea(11939 + Carte);
    for (int32 Y = 0; Y < Profondeur; ++Y)
    for (int32 X = 0; X < Largeur; ++X)
    {
        const int32 Type = Sol[Index(X, Y)];
        // Thin only the remote hinterland. Keep coast and built plots at full density.
        if(Siege && X>240 && Type==Libre && Hauteur[Index(X,Y)]>450 && !Urbain[Index(X,Y)]
           && ((uint32(X)*73856093u ^ uint32(Y)*19349663u)%7u)!=0)continue;
        if(Siege && Plan50.Dans(Index(X,Y),EZone50::Couloir))continue;
        // Trunk jitter up to 108 cm plus crown. Guard legacy tufts and rubble too.
        if(Siege && (Type==Bois || Type==Libre || Type==Falaise) &&
            Rivage1453->Zones.At({double(X)*Pas,double(Y)*Pas},Type==Bois?435.:225.,200.).haul<=180.)continue;
        if(Siege && (Type==Falaise || Type==Libre) && !Monuments[Index(X,Y)] && !Urbain[Index(X,Y)]
           && X>0 && Y>0 && X+1<Largeur && Y+1<Profondeur){
            Rivage1453->Roches(Pilote,X,Y,Type==Falaise);
            if(Type==Falaise)continue;
        }
        if(V2){
            if(Type==Falaise){Pilote.Paroi(RocVisuel,Sol,X,Y);continue;}
            if(Type==Bois){Pilote.Bosquet(Futaie,RocVisuel,X,Y,Aspect);continue;}
            if(Type==Libre)Pilote.Rivage(Futaie,Brins48,Sol,X,Y);
        }
        if (Type == Libre && !Urbain[Index(X,Y)])
        {
            const bool Lisiere = (X > 0 && Sol[Index(X-1,Y)] == Bois)
                || (X+1 < Largeur && Sol[Index(X+1,Y)] == Bois)
                || (Y > 0 && Sol[Index(X,Y-1)] == Bois)
                || (Y+1 < Profondeur && Sol[Index(X,Y+1)] == Bois);
            if(V2)Pilote.SousBois(Futaie,Brins48,RocVisuel,X,Y,Lisiere,Aspect);
            else if(!Siege && X>0 && X+1<Largeur && Y>0 && Y+1<Profondeur)
                Relief44::Lisieres(Futaie,Brins48,Sol,RocVisuel,X,Y,Aspect,Lisiere);
            if(Siege)Rivage1453->Herbe(Prairie,Pilote,X,Y,Lisiere);
            else Touffes(Decor, Hauteur, X, Y, Aspect, Lisiere, Brins48, Prairie, Pilote, V2);
            if(Siege && !Monuments[Index(X,Y)])Glacis(Brins48,RocVisuel,X,Y);
        }
        if (!Monuments[Index(X, Y)]) Planter(Futaie, Decor, Sol, RocVisuel, X, Y, Type, Alea, Aspect);
    }
    for (const FIntPoint& Jardin : Jardins)
    {
        FRandomStream Plantation(479 + Index(Jardin.X, Jardin.Y));
        const double Z = Hauteur[Index(Jardin.X,Jardin.Y)] + 5.0;
        const double X = Jardin.X * Pas + Plantation.FRandRange(-17.f, 17.f);
        const double Y = Jardin.Y * Pas + Plantation.FRandRange(-17.f, 17.f);
        CourPlantee(Decor, Futaie, FVector(X, Y, Z), Plantation, Aspect);
    }
    if(Siege){
        FByzance{Futaie,FVector(128*Pas,69*Pas,Hauteur[CaseLocale(76,48)])}.Sophie();
        FByzance{Futaie,FVector(126*Pas,78*Pas,Hauteur[CaseLocale(74,57)])}.Course();
        #include "Assises54.inl"
        if(Carte==3)TourDeGalata({Futaie,FVector(121*Pas,(44-FPlan50::Nord)*Pas,Hauteur[CaseLocale(69,23-FPlan50::Nord)])});
        #include "Jardins.inl"
        #include "VieUrbaine.inl"
        #include "Fosses.inl"
        #include "Valens.inl"
    }
    if(Siege)UE_LOG(LogTemp,Display,TEXT("COTE1453 waterVertices=%d rocks=%d grass=%d"),Riviere.Sommets.Num(),Rivage1453->Blocs,Prairie.Plants.Num());
    if(V2||Siege)Pilote.Installer(Support);
    Prairie.Installer(Support);
    Terrain.Envoyer(*Maillage, 0, (V2||Siege) ? Pilote.SolPBR : (Terres ? Terres : Materiau), false);
    Terrain=FGeometrie{};
    // Une surface de navigation par bloc, sans les détails des berges et du couvert végétal.
    constexpr int BlocNav=24;
    for(int Y0=0;Y0<Profondeur;Y0+=BlocNav)for(int X0=0;X0<Largeur;X0+=BlocNav){
        FGeometrie MaillageNav;
        int W=FMath::Min(BlocNav,Largeur-X0),H=FMath::Min(BlocNav,Profondeur-Y0);
        for(int Y=0;Y<=H;++Y)for(int X=0;X<=W;++X){
            double U=X0+X-.5,V=Y0+Y-.5;
            MaillageNav.Ajouter({U*Pas,V*Pas,AltitudeVisuelle({U,V})},FVector::UpVector,FLinearColor::White);
        }
        for(int Y=0;Y<H;++Y)for(int X=0;X<W;++X){
            int Code=Sol[Index(X0+X,Y0+Y)];
            if(Code!=0 && Code!=3)continue;
            int Q=Y*(W+1)+X;
            MaillageNav.Triangle(Q,Q+1,Q+W+2);MaillageNav.Triangle(Q,Q+W+2,Q+W+1);
        }
        if(!MaillageNav.Triangles.Num())continue;
        auto* NavSol=NewObject<UProceduralMeshComponent>(Support);
        NavSol->SetupAttachment(Maillage);NavSol->SetVisibility(false);NavSol->SetCastShadow(false);
        NavSol->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        NavSol->SetCollisionResponseToAllChannels(ECR_Ignore);
        NavSol->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        MaillageNav.Envoyer(*NavSol,0,nullptr,true);
        Support->AddInstanceComponent(NavSol);NavSol->RegisterComponent();
    }
    if(auto* Navigation=FNavigationSystem::GetCurrent<UNavigationSystemV1>(Support->GetWorld())){
        auto* Limites=Support->GetWorld()->SpawnActor<ANavMeshBoundsVolume>();
        if(Limites){
            const auto Emprise=Maillage->Bounds;
            auto* Zone30=NewObject<UBoxComponent>(Limites);
            Zone30->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Zone30->SetCanEverAffectNavigation(false);
            Zone30->SetBoxExtent(Emprise.BoxExtent+FVector(100,100,1500));
            Zone30->SetWorldLocation(Emprise.Origin);
            Limites->AddInstanceComponent(Zone30);Zone30->RegisterComponent();
            Navigation->OnNavigationBoundsUpdated(Limites);

            Navigation->Build();
            UE_LOG(LogTemp,Display,TEXT("OS30 bounds %s nav=%d"),*Limites->GetComponentsBoundingBox(true).ToString(),Navigation->GetDefaultNavDataInstance()!=nullptr);
        }
    }
    auto* Courant=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Atelier/M_Courant.M_Courant"));
    Riviere.UV0.Reserve(Riviere.Sommets.Num());
    for (const FVector& P : Riviere.Sommets)
    {
        const FVector2D Q(P.X / Pas, P.Y / Pas);
        const FVector2D Courbe(FMath::PerlinNoise2D(Q * .068 + FVector2D(4.3, 1.7)),
            FMath::PerlinNoise2D(Q * .081 + FVector2D(23.2, 6.7)));
        const FVector2D Onde(FMath::PerlinNoise2D(Q * .207), FMath::PerlinNoise2D(Q * .173 + FVector2D(10.3, 9.1)));
        const FVector2D Flux(.48 * Q.X + .47 * Q.Y, .43 * Q.Y - .53 * Q.X);
        if(V2)Riviere.UV0.Add(Q*.153+Courbe*.48+Onde*.21);
        else if(Siege)Riviere.UV0.Add(FVector2D(P)/950.);
        else {
            // Les remous à trois échelles brisent la répétition de la texture du courant.
            const FVector2D Clapot(FMath::PerlinNoise2D(Q*.52),FMath::PerlinNoise2D(Q*.64+FVector2D(13.,5.)));
            Riviere.UV0.Add(Flux*.407+Courbe*1.63+Onde*.72+Clapot*.133);
        }
    }
    Riviere.Envoyer(*Maillage, 1, (V2||Siege)?Pilote.Courant:(Courant?Courant:Materiau), false);
    Riviere=FGeometrie{};
    #include "Piste50.inl"
    Decor.Envoyer(*Maillage, 2, Materiau, false);
    Decor=FGeometrie{};
    if(!Brins48.Sommets.IsEmpty()){
        auto* Herbe48=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Prairie47/M_Lisieres48.M_Lisieres48"));
        Brins48.Envoyer(*Maillage,3,Herbe48?Herbe48:Materiau,false);
        UE_LOG(LogTemp,Display,TEXT("HERBE48 triangles=%d mat=%d"),Brins48.Triangles.Num()/3,Herbe48!=nullptr);
        Brins48=FGeometrie{};
    }
    // Oblique projection retains grain on both the crown and vertical branches.
    Futaie.UV0.Reserve(Futaie.Sommets.Num());
    for(const FVector& V:Futaie.Sommets)
        Futaie.UV0.Add(FVector2D(V.X+.46*V.Z,V.Y-.73*V.Z)/315.);
    Futaie.Envoyer(*Foret, 0, Terres?Terres:Materiau, false);
    const bool Cypres=Carte==0 && !Siege;
    Eclairer(Monde, Acteurs, Cypres || K42>=0);
    if(Siege && Carte==3)LumiereGalata(Monde,Acteurs);
    if(Cypres || K42>=0)AmbianceCypres(Monde,Acteurs);
    if(const auto* Climat=Atlas42::Profil(Aspect)){
        for(auto Ref:Acteurs){
            if(auto* Soleil=Cast<ADirectionalLight>(Ref.Get())){
                auto* Lampe=Soleil->FindComponentByClass<UDirectionalLightComponent>();
                Lampe->SetLightColor(Lampe->CastShadows?Climat->Soleil:Climat->Ciel);
                if(V2 && Lampe->CastShadows){
                    Lampe->SetWorldRotation(Pilote.Canyon?FRotator(-26.,-34.,0.):FRotator(-22.,-28.,0.));
                    Lampe->SetIntensity(Pilote.Canyon?7.15f:7.8f);
                    Lampe->SetDynamicShadowDistanceMovableLight(44000);
                }
            }
            if(auto* Ciel=Cast<ASkyLight>(Ref.Get()))Ciel->GetLightComponent()->SetLightColor(Climat->Ciel);
            if(auto* Brume=Cast<AExponentialHeightFog>(Ref.Get())){
                Brume->GetComponent()->SetFogDensity(Climat->Brume);
                Brume->GetComponent()->SetFogInscatteringColor(Climat->Ciel);
                Brume->GetComponent()->SetFogMaxOpacity(.055f+Climat->Brume*5);
                if(V2){
                    auto* Voile=Brume->GetComponent();
                    Voile->SetStartDistance(3100.f);
                    Voile->SetFogHeightFalloff(.095f);
                    Voile->SetFogDensity(Pilote.Canyon?.027f:.029f);
                    Voile->SetFogMaxOpacity(SeptCollines?.135f:Pilote.Canyon?.25f:.31f);
                    Voile->SetFogInscatteringColor(Pilote.Canyon?FLinearColor(.89f,.59f,.34f):FLinearColor(.48f,.68f,.85f));
                }
            }
        }
    }
    return true;
}

