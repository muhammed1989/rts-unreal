#pragma once

#include "Regles.h"
#include "Units46.h"

namespace VoixVillage49
{
    // À la naissance, SonsDuTour peut précéder la création de la peau par Actualiser.
    inline bool Maraichere(int32 Index, const TMap<int, FPeau46>& Unites)
    {
        const FPeau46* Rig = Unites.Find(Index);
        if (Rig && IsValid(Rig->Peau))
        {
            if (const auto* Modele = Rig->Peau->GetSkinnedAsset())
            {
                const FName Nom = Modele->GetFName();
                if (Nom == TEXT("Maraichere")) return true;
                if (Nom == TEXT("Paysan")) return false;
            }
        }
        return Index % 2 == 0;
    }

    // Une seule réponse par ordre. Dans un groupe mixte, donner la parole
    // à tour de rôle aux deux voix réellement présentes.
    inline bool Voix(const TArray<int32>& Selection, const TArray<FPion>& Pions,
                     const TMap<int, FPeau46>& Unites, int32 Tour)
    {
        const bool Premiere = Maraichere(Selection[0], Unites);
        if (Tour % 2 == 0) return Premiere;
        for (int32 Index : Selection)
        {
            if (!Pions.IsValidIndex(Index)) continue;
            const auto& P = Pions[Index];
            if (P.Ouvrier && P.PV > 0 && !P.Camp && Maraichere(Index, Unites) != Premiere)
                return !Premiere;
        }
        return Premiere;
    }
}
