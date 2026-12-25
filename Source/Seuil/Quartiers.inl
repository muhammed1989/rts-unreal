// Rues et remparts du centre de Constantinople, en coordonnees locales.
{
    const int32 OrigineX = CaseLocale(0, 0) % Largeur;
    const int32 OrigineY = CaseLocale(0, 0) / Largeur;
    const int32 Depart = CaseLocale(-22, 42);
    const FIntPoint Buts[] = {{62,47},{70,47},{79,47},{76,67},{41,58},{79,54}};
    const FIntPoint PasCardinaux[] = {{1,0},{-1,0},{0,1},{0,-1}};
    const auto Parcourable = [&](int32 I) { return Sol[I] == 0 || Sol[I] == 3; };
    const auto Parcours = [&]()
    {
        TArray<int32> Parents, File;
        Parents.Init(INDEX_NONE, Total);
        if (!Parcourable(Depart)) return Parents;
        Parents[Depart] = Depart;
        File.Add(Depart);
        for (int32 Tete = 0; Tete < File.Num(); ++Tete)
        {
            const int32 P = File[Tete];
            const int32 X = P % Largeur;
            const int32 Y = P / Largeur;
            for (const FIntPoint& D : PasCardinaux)
            {
                if (!DansCarte(X + D.X, Y + D.Y)) continue;
                const int32 Q = Index(X + D.X, Y + D.Y);
                if (Parents[Q] != INDEX_NONE || !Parcourable(Q)) continue;
                Parents[Q] = P;
                File.Add(Q);
            }
        }
        return Parents;
    };

    const TArray<int32> Reseau = Parcours();
    TBitArray<> Voies(false, Total);
    for (const FIntPoint& But : Buts)
    {
        int32 I = CaseLocale(But.X, But.Y);
        Voies[I] = true;
        while (Reseau[I] != INDEX_NONE && Reseau[I] != I)
        {
            I = Reseau[I];
            Voies[I] = true;
        }
    }

    TArray<FString> Promenades;
    FFileHelper::LoadFileToStringArray(Promenades, *(FPaths::ProjectContentDir() / TEXT("Vallees/Promenades.csv")));
    for (int32 I = 1; I < Promenades.Num(); ++I)
    {
        TArray<FString> C;
        Promenades[I].ParseIntoArray(C, TEXT(","), false);
        if (C.Num() != 5 || FCString::Atoi(*C[0]) != Carte) continue;
        const FVector2D A(FCString::Atod(*C[1]), FCString::Atod(*C[2]));
        const FVector2D B(FCString::Atod(*C[3]), FCString::Atod(*C[4]));
        // Suivre les promenades existantes et laisser libres leurs carrefours.
        for (int32 J = 0; J <= 100; ++J)
        {
            const FVector2D P = FMath::Lerp(A, B, J / 100.0);
            const int32 X = FMath::RoundToInt(P.X), Y = FMath::RoundToInt(P.Y);
            if (DansCarte(X + OrigineX, Y + OrigineY)) Voies[CaseLocale(X, Y)] = true;
        }
    }
    const FIntPoint Acces[] = {{52,37},{68,37},{50,66},{63,66},{76,66},{82,47},{82,58},{42,47},{42,58}};
    for (const FIntPoint& Porte : Acces)
    {
        for (int32 Y = -1; Y <= 1; ++Y)
        for (int32 X = -1; X <= 1; ++X)
            Voies[CaseLocale(Porte.X + X,Porte.Y + Y)] = true;
    }
    for (int32 Y = 52; Y <= 60; ++Y)
    for (int32 X = 77; X <= 81; ++X)
        Voies[CaseLocale(X, Y)] = true;

    TBitArray<> Indisponible(false, Total);
    // Garder le terre-plein entre les deux enceintes et les débouchés libres.
    for(const auto& Ligne:Theodose)if(!Ligne.Value.Avant)
        for(int D=-2;D<=11;++D)Indisponible[Ligne.Key-D]=true;
    for(int Y=43;Y<=47;++Y)for(int X=21;X<=31;++X)
        Indisponible[CaseLocale(X,Y)]=true;
    TMap<int32, int32> Murs;
    for (int32 I = 0; I < Ilots.Num(); ++I)
    {
        const FIlot& Bloc = Ilots[I];
        if (Bloc.Nom == TEXT("Forum")) continue;
        for (int32 Y = Bloc.Y; Y < Bloc.Y + Bloc.Taille; ++Y)
        for (int32 X = Bloc.X; X < Bloc.X + Bloc.Taille; ++X)
            Indisponible[Index(X, Y)] = true;
        if (Bloc.Nom == TEXT("Courtine") || Bloc.Nom == TEXT("Bastion"))
            Murs.Add(Index(Bloc.X, Bloc.Y), I);
    }
    for (const FIntPoint& Jardin : Jardins)
        Indisponible[Index(Jardin.X, Jardin.Y)] = true;

    int32 Courbes = 0;
    int32 Panneaux = 0;
    const auto Inflexion = [&](FIntPoint A, FIntPoint B, FIntPoint D)
    {
        const bool Horizontale = A.Y == B.Y;
        const int32 Longueur = Horizontale ? B.X - A.X : B.Y - A.Y;
        const FIntPoint Direction = Horizontale ? FIntPoint(1,0) : FIntPoint(0,1);
        for (int32 J = 0; J <= Longueur; ++J)
        {
            const FIntPoint P = A + Direction * J;
            const int32 I = CaseLocale(P.X, P.Y);
            const int32 Q = CaseLocale(P.X + D.X, P.Y + D.Y);
            if (!Murs.Contains(I) || Indisponible[Q] || Voies[Q] || Sol[Q] != 0
                || P == FIntPoint(59,66) || P == FIntPoint(27,44))
                return;
        }
        for (int32 J = 0; J <= Longueur; ++J)
        {
            const FIntPoint P = A + Direction * J;
            const int32 I = CaseLocale(P.X, P.Y);
            const int32 Q = CaseLocale(P.X + D.X, P.Y + D.Y);
            const int32 Origine = Murs.FindChecked(I);
            const bool Angle = J == 0 || J == Longueur;
            FIlot Panneau = Ilots[Origine];
            Panneau.X += D.X;
            Panneau.Y += D.Y;
            if (Angle)
            {
                Ilots[Origine].Nom = TEXT("Bastion");
                Panneau.Nom = TEXT("Bastion");
                Ilots.Add(MoveTemp(Panneau));
            }
            else
            {
                Ilots[Origine] = MoveTemp(Panneau);
                Sol[I] = 0;
                Indisponible[I] = false;
            }
            Sol[Q] = 2;
            Indisponible[Q] = true;
            Urbain[Q] = true;
            Monuments[Q] = true;
            ++Panneaux;
        }
        ++Courbes;
    };

    // Courtines en retrait, suivant les terrasses au-dessus de la Corne d'Or et les quais.
    Inflexion({43,37},{46,37},{0,1});
    Inflexion({54,37},{58,37},{0,1});
    Inflexion({60,37},{64,37},{0,1});
    Inflexion({73,37},{77,37},{0,1});
    Inflexion({82,39},{82,42},{-1,0});
    Inflexion({82,50},{82,55},{-1,0});
    Inflexion({82,61},{82,62},{-1,0});
    Inflexion({45,66},{47,66},{0,-1});
    Inflexion({53,66},{55,66},{0,-1});
    Inflexion({69,66},{71,66},{0,-1});
    Inflexion({78,66},{80,66},{0,-1});

    // Les maisons bordent les voies. Chaque rue garde un chemin vers les points du scenario.
    const TCHAR* Styles[] = {TEXT("MaisonRose"),TEXT("MaisonOcre"),TEXT("MaisonSaule"),TEXT("MaisonBleue"),
        TEXT("Konak"),TEXT("Han"),TEXT("Yali"),TEXT("Lokanta")};
    FRandomStream Lots(145314);
    TArray<FIntPoint> Candidats;
    for (int32 Y = 28; Y <= 77; ++Y)
    for (int32 X = 25; X <= 80; ++X)
    {
        const bool Ouest = X <= 40 && Y >= 33;
        const bool Centre = X >= 43 && Y >= 38 && Y <= 64;
        if (Ouest || Centre) Candidats.Add(FIntPoint(X, Y));
    }
    for (int32 I = Candidats.Num() - 1; I > 0; --I)
        Candidats.Swap(I, Lots.RandRange(0, I));

    int32 Habitations = 0;
    for (const FIntPoint& P : Candidats)
    {
        const int32 X = P.X, Y = P.Y;
        const int32 Cases[] = {CaseLocale(X,Y),CaseLocale(X+1,Y),CaseLocale(X,Y+1),CaseLocale(X+1,Y+1)};
        int32 Min = MAX_int32, Max = MIN_int32, Somme = 0;
        bool Libre = true;
        bool Quartier = false;
        for (int32 I : Cases)
        {
            Libre &= Sol[I] == 0 && !Indisponible[I] && !Voies[I];
            Quartier |= Urbain[I];
            Min = FMath::Min(Min, Hauteur[I]);
            Max = FMath::Max(Max, Hauteur[I]);
            Somme += Hauteur[I];
        }
        if (!Libre || !Quartier || Max - Min > 140) continue;
        const FIntPoint Abords[] = {{X-1,Y},{X-1,Y+1},{X+2,Y},{X+2,Y+1},
            {X,Y-1},{X+1,Y-1},{X,Y+2},{X+1,Y+2}};
        bool Desserte = false;
        for (const FIntPoint& AccesLot : Abords)
            Desserte |= Voies[CaseLocale(AccesLot.X, AccesLot.Y)];
        if (!Desserte) continue;

        const int32 Niveau = Somme / 4;
        Ilots.Add({OrigineX+X,OrigineY+Y,2,90*Lots.RandRange(0,3),Styles[Lots.RandRange(0,7)]});
        for (int32 I : Cases)
        {
            Indisponible[I] = true;
            Monuments[I] = true;
            Urbain[I] = true;
            Sol[I] = 2;
            Hauteur[I] = Niveau;
        }
        if (++Habitations >= 38) break;
    }

    int32 Cours = 0;
    for (const FIntPoint& P : Candidats)
    {
        const int32 X = P.X, Y = P.Y;
        const int32 I = CaseLocale(X,Y);
        if (!Urbain[I] || Sol[I] != 0 || Voies[I] || Indisponible[I]) continue;
        int32 RuesVoisines = 0, Facades = 0;
        bool ProcheJardin = false;
        for (const FIntPoint& D : PasCardinaux)
        {
            const int32 J = CaseLocale(X+D.X,Y+D.Y);
            RuesVoisines += Voies[J] ? 1 : 0;
            Facades += Indisponible[J] && Sol[J] == 2 ? 1 : 0;
        }
        for (const FIntPoint& Jardin : Jardins)
            ProcheJardin |= FMath::Abs(Jardin.X - X - OrigineX) + FMath::Abs(Jardin.Y - Y - OrigineY) < 4;
        if (RuesVoisines != 1 || Facades < 2 || ProcheJardin) continue;
        Jardins.Add(FIntPoint(X+OrigineX,Y+OrigineY));
        if (++Cours >= 11) break;
    }

    const TArray<int32> Apres = Parcours();
    int32 Tests = 0;
    int32 Accessibles = 0;
    for (const FIntPoint& But : Buts)
    {
        const int32 I = CaseLocale(But.X, But.Y);
        if (Reseau[I] != INDEX_NONE)
        {
            ++Tests;
            if (Apres[I] != INDEX_NONE) ++Accessibles;
        }
    }
    ensureMsgf(Accessibles == Tests, TEXT("Les rues doivent conserver les trajets du siege."));
    UE_LOG(LogTemp, Display, TEXT("RTS_QUARTIERS maisons=%d inflexions=%d panneaux=%d cours=%d acces=%d/%d"),
        Habitations, Courbes, Panneaux, Cours, Accessibles, Tests);
}
