// Parement, muret d'avant-fosse et vegetation basse du fosse occidental.
{
    const int32 Origine = FPaysage::CaseLocale(0, 0);
    const FVector2D Decalage(Origine % Largeur, Origine / Largeur);
    FRandomStream VegetationFosse(145329);
    const FLinearColor Calcaire(.48f, .414f, .318f);
    const FLinearColor Moellon(.321f, .273f, .205f);
    const FLinearColor Mortier(.247f, .216f, .166f);
    const FLinearColor Brique(.39f, .158f, .095f);
    const FLinearColor Chaux(.54f, .483f, .374f);
    const auto LimiteEntiere = [](int32 Y)
    {
        if (Y < 44) return 27 + (44 - Y) * 2 / 3;
        if (Y < 57) return 27 - (Y - 44) / 3;
        return 23 - (Y - 57) / 7;
    };
    const auto Ligne = [&](double Y)
    {
        const int32 Debut = FMath::FloorToInt(Y);
        return FMath::Lerp(double(LimiteEntiere(Debut)), double(LimiteEntiere(Debut + 1)), Y - Debut);
    };
    const auto Local = [&](double XRelatif, double Y)
    {
        return Decalage + FVector2D(Ligne(Y) + XRelatif, Y);
    };
    const auto HauteurFosse = [&](double XRelatif, double Y)
    {
        const FVector2D Q = Local(XRelatif, Y);
        return ReliefPave(Hauteur, Q, PoidsDuPavage(Urbain, Q));
    };
    const auto PointFosse = [&](double XRelatif, double Y, double Z)
    {
        const FVector2D Q = Local(XRelatif, Y);
        return FVector(Q.X * Pas, Q.Y * Pas, Z);
    };
    const auto SurTerre = [&](double XRelatif, double Y)
    {
        const FVector2D Q = Local(XRelatif,Y);
        const int32 X = FMath::RoundToInt(Q.X), Sud = FMath::RoundToInt(Q.Y);
        return DansCarte(X,Sud) && Sol[Index(X,Sud)] != Eau && HauteurFosse(XRelatif,Y) > NiveauEau + 5.0;
    };
    const auto Dalle = [&](const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FLinearColor& Couleur)
    {
        Facette(Futaie, A, B, C, Couleur);
        Facette(Futaie, A, C, D, Couleur);
    };
    const auto Pierre = [&](double Y0, double Y1, double X0, double X1, double Niveau, double Taille, FLinearColor Couleur)
    {
        const double Z0 = HauteurFosse(-7.0,Y0) + Niveau;
        const double Z1 = HauteurFosse(-7.0,Y1) + Niveau;
        const FVector A = PointFosse(X0,Y0,Z0), B = PointFosse(X1,Y0,Z0);
        const FVector C = PointFosse(X1,Y1,Z1), D = PointFosse(X0,Y1,Z1);
        const FVector H(0,0,Taille);
        Dalle(A,A+H,D+H,D,Couleur * .89f);
        Dalle(B,C,C+H,B+H,Couleur * .96f);
        Dalle(A,B,B+H,A+H,Couleur * .82f);
        Dalle(C,D,D+H,C+H,Couleur * .94f);
        Dalle(A+H,B+H,C+H,D+H,Couleur * 1.08f);
    };
    const auto Parement = [&](double Y0, double Y1, double X, double HautX, bool FaceOuest)
    {
        if(!SurTerre(X,Y0)||!SurTerre(X,Y1))return;
        auto Bord=[&](double F,double Y){
            const double U=FMath::Lerp(X,HautX,F);
            return PointFosse(U,Y,HauteurFosse(U,Y)+5.0);
        };
        for(int J=0;J<6;++J){
            const double U=J/6.,V=(J+1)/6.;
            const FVector A=Bord(U,Y0), B=Bord(V,Y0), C=Bord(V,Y1), D=Bord(U,Y1);
            const FLinearColor T=J==4?Brique:Moellon*(.85f+.05f*(J%3));
            if(FaceOuest)Dalle(A,B,C,D,T);
            else Dalle(D,C,B,A,T);
        }
    };

    for (int32 Y = 29; Y <= 75; ++Y)
    {
        if ((Y >= 43 && Y <= 45) || Y == 47 || Y == 64) continue;
        const double Nord = Y - .5;
        const double Sud = Y + .5;
        if (!SurTerre(-7.16,Nord) || !SurTerre(-6.84,Nord)
            || !SurTerre(-7.16,Sud) || !SurTerre(-6.84,Sud)) continue;
        for (int32 Segment = 0; Segment < 2; ++Segment)
        {
            const double Y0 = Nord + Segment * .5;
            const double Y1 = Y0 + .5;
            Pierre(Y0,Y1,-7.12,-6.88,-13.0,70.0,Mortier);
            for (int32 Lit = 0; Lit < 3; ++Lit)
            {
                const double Longueur = Lit == 1 ? .1666666667 : .25;
                const int32 Nombre = Lit == 1 ? 3 : 2;
                for (int32 J = 0; J < Nombre; ++J)
                {
                    const double A = Y0 + J * Longueur + .004;
                    const double B = Y0 + (J + 1) * Longueur - .004;
                    const FLinearColor Matiere = Lit == 1 ? Brique : FMath::Lerp(Moellon,Calcaire,VegetationFosse.FRandRange(.48f,.94f));
                    Pierre(A,B,-7.127,-6.873,Lit==0?0.0:Lit==1?21.0:32.0,Lit==0?19.0:Lit==1?9.0:23.0,Matiere);
                }
            }
            Pierre(Y0,Y1,-7.157,-6.843,55.0,8.0,Chaux);
            Pierre(Y0+.123,Y0+.365,-7.104,-6.896,63.0,26.0,Calcaire);
            Pierre(Y0+.109,Y0+.379,-7.12,-6.88,89.0,5.0,Chaux);
            Parement(Y0,Y1,-7.64,-7.23,true);
            Parement(Y0,Y1,-10.03,-10.97,false);
        }

        for (int32 Touffe = 0; Touffe < 15; ++Touffe)
        {
            const double X = VegetationFosse.FRandRange(-9.85f,-8.19f);
            const double SudHerbe = Y + VegetationFosse.FRandRange(-.34f,.34f);
            if (!SurTerre(X,SudHerbe)) continue;
            const FVector Racine = PointFosse(X,SudHerbe,HauteurFosse(X,SudHerbe)-2.0);
            const FLinearColor Herbe = FMath::Lerp(FLinearColor(.107f,.179f,.048f),
                FLinearColor(.38f,.294f,.106f),VegetationFosse.FRandRange(.17f,.83f));
            for (int32 Brin = 0; Brin < 5; ++Brin)
            {
                const double A = VegetationFosse.FRandRange(0.f,2.f * PI);
                const FVector Direction(FMath::Cos(A),FMath::Sin(A),0);
                const FVector Perpendiculaire(-Direction.Y,Direction.X,0);
                const FVector Base = Racine + Direction * VegetationFosse.FRandRange(3.f,13.f);
                const FVector Pointe = Base + Direction * VegetationFosse.FRandRange(8.f,23.f)
                    + FVector(0,0,VegetationFosse.FRandRange(18.f,37.f));
                Facette(Brins48,Base-Perpendiculaire*3,Base+Perpendiculaire*3,Pointe,Herbe);
            }
        }
    }
}
