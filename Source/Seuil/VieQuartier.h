#pragma once
#include "CoreMinimal.h"
#include "Paysage.h"

// Même repère pour les façades importées et les ajouts procéduraux.
namespace VieQuartier
{
inline int32 Variante(const FPaysage::FIlot& Lot)
{
    return (Lot.X*37+Lot.Y*71+Lot.X*Lot.Y*7)%17;
}

inline FTransform Maison(const FPaysage::FIlot& Lot, FVector Lieu)
{
    const int Variation=(Lot.X*41+Lot.Y*13)%17;
    const double AxeX=(Lot.X+.5)*.51,AxeY=(Lot.Y+.5)*.47;
    const double Courbe=FMath::Cos(AxeX)-FMath::Cos(AxeY);
    const double Cap=Lot.Angle+Courbe*11.+(Variation-8)*.72;
    const double Pied=.925-.052*FMath::Abs(Courbe);
    Lieu+=FVector(92.*FMath::Sin(AxeY),108.*FMath::Sin(AxeX),-11);
    return FTransform(FRotator(0,Cap,0),Lieu,FVector(Pied,Pied,.78+.025*Variation));
}

// Décrire la position et l'orientation du vendeur dans les axes de son comptoir.
inline FVector Comptoir(const FPaysage::FIlot& Lot)
{
    return FVector(0,119,0).RotateAngleAxis(Lot.Angle,FVector::UpVector);
}
}
