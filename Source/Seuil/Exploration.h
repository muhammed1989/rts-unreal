#pragma once

#include "Paysage.h"
#include "Regles.h"

struct FExploration
{
    void Archiver(FArchive& Ar){Ar<<Memoire;}
    void Voir(const TArray<FPion>& Pions)
    {
        Courante.SetRange(0, NombreCases, false);
        for (const FPion& Pion : Pions)
        {
            if ((Pion.Camp != 0 && !Pion.Allie) || Pion.PV <= 0 || !Courante.IsValidIndex(Pion.CaseIndex))
            {
                continue;
            }

            const int32 CentreX = Pion.CaseIndex % FPaysage::Largeur;
            const int32 CentreY = Pion.CaseIndex / FPaysage::Largeur;
            const int32 Rayon = Pion.Eclaireur ? 12 : Pion.Planche==15?Pion.Rayon+3:6;
            const int32 RayonCarre = Rayon * Rayon;
            const int32 XMin = FMath::Max(0, CentreX - Rayon);
            const int32 YMin = FMath::Max(0, CentreY - Rayon);
            const int32 XMax = FMath::Min(FPaysage::Largeur - 1, CentreX + Rayon);
            const int32 YMax = FMath::Min(FPaysage::Profondeur - 1, CentreY + Rayon);
            for (int32 Y = YMin; Y <= YMax; ++Y)
            {
                const int32 DY = Y - CentreY;
                for (int32 X = XMin; X <= XMax; ++X)
                {
                    const int32 DX = X - CentreX;
                    if (DX * DX + DY * DY <= RayonCarre)
                    {
                        const int32 Case = Y * FPaysage::Largeur + X;
                        Courante[Case] = true;
                        Memoire[Case] = true;
                    }
                }
            }
        }
    }

    bool Visible(int32 Case) const
    {
        return Courante.IsValidIndex(Case) && Courante[Case];
    }

    bool Explore(int32 Case) const
    {
        return Memoire.IsValidIndex(Case) && Memoire[Case];
    }

private:
    static constexpr int32 NombreCases = FPaysage::Largeur * FPaysage::Profondeur;
    TBitArray<> Courante{false, NombreCases};
    TBitArray<> Memoire{false, NombreCases};
};
