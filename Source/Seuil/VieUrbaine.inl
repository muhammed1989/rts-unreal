// Un seul lot de géométrie par matériau. Aucune collision, aucune commande de jeu.
{
    const FLinearColor Chene(.212f,.087f,.034f), Chanvre(.47f,.29f,.119f);
    const FLinearColor Lin(.83f,.664f,.397f), Fer(.052f,.055f,.054f);
    const FLinearColor Garance(.47f,.041f,.018f), Indigo(.025f,.129f,.19f), Sauge(.135f,.237f,.071f);
    const FLinearColor Draps[]={Indigo,Garance,Sauge,FLinearColor(.61f,.247f,.036f)};
    const FVector ZHaut=FVector::UpVector;
    auto Caisse=[&](FVector Pied,double Taille)
    {
        FByzance Colis{Futaie,Pied};
        Colis.Blocage(0,0,0,Taille,Taille,Taille*.85,Chanvre);
        for(double Sens:{-1.,1.})
        {
            Colis.Blocage(Sens*Taille*.34,0,-1,6,Taille+3,Taille*.85+3,Chene);
            Colis.Blocage(0,0,Taille*(.4+Sens*.31),Taille+3,Taille+4,6,Chene);
        }
        Colis.Blocage(0,0,Taille*.85,Taille*1.1,7,3,Chene,.72);
    };
    auto Tonneau=[&](FVector Pied)
    {
        Rameau(Futaie,Pied,Pied+ZHaut*38,26,32,Chene);
        Rameau(Futaie,Pied+ZHaut*38,Pied+ZHaut*76,32,26,Chanvre);
        for(int H:{12,56})Rameau(Futaie,Pied+ZHaut*H,Pied+ZHaut*(H+6),31,31,Fer);
        for(int J=0;J<6;J++)
        {
            auto Rayon=[](int K){return FVector(26,0,0).RotateAngleAxis(60*K,FVector::UpVector);};
            const FVector Haut=Pied+ZHaut*76;
            Facette(Futaie,Haut,Haut+Rayon(J),Haut+Rayon(J+1),Chene);
        }
    };

    // Les dalles suivent le relief réel. Éviter les fondations et les accès à la mer.
    FRandomStream Nuances(9124);
    TSet<int32> Pavage;
    auto Paver=[&](int32 X,int32 Y)
    {
        if(!DansCarte(X,Y))return;
        const int32 Cellule=Index(X,Y);
        if(Sol[Cellule]!=Libre || !Urbain[Cellule] || Pavage.Contains(Cellule))return;
        Pavage.Add(Cellule);
        auto Coin=[&](double U,double V){
            const FVector2D Q(X+U/Pas,Y+V/Pas);
            return FVector(Q*Pas,AltitudeVisuelle(Q)+3.);
        };
        for(int J=0;J<6;++J)for(int I=0;I<4;++I)
        {
            const double A=-150.+I*75., B=-150.+J*50.;
            const float Patine=Nuances.FRandRange(.76f,1.08f);
            const FLinearColor Dalle=(I==0 || I==3 ? FLinearColor(.296f,.237f,.174f) : FLinearColor(.48f,.402f,.289f))*Patine;
            FByzance{Futaie,FVector::ZeroVector}.Face(Coin(A+2,B+2),Coin(A+73,B+2),Coin(A+73,B+48),Coin(A+2,B+48),Dalle);
        }
    };
    TArray<FString> Chemins;
    FFileHelper::LoadFileToStringArray(Chemins,*(FPaths::ProjectContentDir()/TEXT("Vallees/Promenades.csv")));
    for(int N=1;N<Chemins.Num();++N)
    {
        TArray<FString> Champs;
        Chemins[N].ParseIntoArray(Champs,TEXT(","));
        if(Champs.Num()!=5 || FCString::Atoi(*Champs[0])!=Carte)continue;
        const FVector2D A(FCString::Atod(*Champs[1]),FCString::Atod(*Champs[2]));
        const FVector2D B(FCString::Atod(*Champs[3]),FCString::Atod(*Champs[4]));
        const int Etapes=FMath::Max(1,FMath::CeilToInt((B-A).Size()*2.));
        for(int J=0;J<=Etapes;++J)
        {
            const FVector2D Q=A+(B-A)*(double(J)/Etapes);
            if(Q.Y<66.5)Paver(52+FMath::RoundToInt(Q.X),21+FMath::RoundToInt(Q.Y));
        }
    }

    for(const FIlot& Lot:Ilots)
    {
        const FVector Base(Lot.X*Pas,Lot.Y*Pas,Hauteur[Index(Lot.X,Lot.Y)]);
        const int Style=VieQuartier::Variante(Lot);
        if(Lot.Nom==TEXT("Ponton"))
        {
            // Les extrémités restent ouvertes. Potence à palan et cargaison au départ du ponton.
            const double Bord=Lot.X%2?1.:-1.;
            const FVector Pont(Base.X,Base.Y,194);
            if(Lot.Y==90)
            {
                const FVector Pivot=Pont+FVector(84*Bord,0,0);
                const FVector Sommet=Pivot+ZHaut*428, Bec=Pivot+FVector(Bord*254,0,310);
                Rameau(Futaie,Pivot,Sommet,22,14,Chene);
                Rameau(Futaie,Pivot+ZHaut*172,Bec,15,12,Chanvre);
                Rameau(Futaie,Sommet,Bec,3,3,Fer);
                Rameau(Futaie,Pivot+ZHaut*46,Bec,7,7,Chene);
                for(double Sens:{-1.,1.})
                    Rameau(Futaie,Pivot+FVector(0,104*Sens,0),Pivot+ZHaut*138,9,9,Chene);
                const FVector Charge=Bec-ZHaut*222;
                Rameau(Futaie,Bec,Charge+ZHaut*110,3,3,Chanvre);
                Caisse(Charge,74);
                for(double Sens:{-1.,1.})
                    Rameau(Futaie,Charge+FVector(0,32*Sens,60),Charge+ZHaut*110,2,2,Chanvre);
                Tonneau(Pont+FVector(-84*Bord,63,0));
                Caisse(Pont+FVector(-86*Bord,-30,0),72);
            }
            if(Lot.Y==92)
            {
                Tonneau(Pont+FVector(83,22,0));Tonneau(Pont+FVector(82,-48,0));
                Caisse(Pont+FVector(-80,-75,0),68);
            }
        }
        else if(Lot.Nom==TEXT("Quai") && Lot.X%4==0)
        {
            const FVector Fret=Base+FVector(58,175,8);
            Caisse(Fret,77);Caisse(Fret+FVector(-83,0,0),72);
            if(Style<9)Caisse(Fret+ZHaut*66,55);
            Tonneau(Fret+FVector(-160,0,0));
        }
        else if(Lot.Nom==TEXT("Etal"))
        {
            const FVector Avant=-VieQuartier::Comptoir(Lot)/119.;
            const FVector Large=FVector::CrossProduct(ZHaut,Avant);
            for(int N=0;N<9;++N)
            {
                const FVector A=Base+Large*(N*30-135)+Avant*118+ZHaut*223;
                const FVector B=A+Large*30;
                const FVector C=Avant*38-ZHaut*30;
                const FLinearColor Tissu=N%2?Lin:Draps[Style%4];
                FByzance{Futaie,FVector::ZeroVector}.Face(A,A+C,B+C,B,Tissu);
                FByzance{Futaie,FVector::ZeroVector}.Face(A+C,A+C-ZHaut*18,B+C-ZHaut*18,B+C,Tissu);
            }
            Tonneau(Base+Large*152);
            Caisse(Base-Large*154,58);
            for(int I=-1;I<=1;++I)Paver(Lot.X+I,Lot.Y+1);
        }
        else if(Lot.Taille==2 && Style>=8)
        {
            // Les maisons de quartier ont quatre façades. Sur l'une, un balcon
            // couvert ou un auvent en lin marque la maison de l'artisan.
            const FVector CentreLot(Base.X+150,Base.Y+150,Hauteur[Index(Lot.X+1,Lot.Y+1)]);
            const FTransform Repere=VieQuartier::Maison(Lot,CentreLot);
            const double FaceRue=FMath::Cos(FMath::DegreesToRadians(double(Lot.Angle)))<-.5?-1.:1.;
            auto Point=[&](double X,double Y,double Z){
                return Repere.TransformPosition(FVector(X*FaceRue,Y*FaceRue,Z));
            };
            auto Barre=[&](FVector A,FVector B,double R){Rameau(Futaie,A,B,R,R,Chene);};
            const bool Galerie=Style%3!=0;
            const double Niveau=Galerie?257.:18.;
            const double HauteurToile=Galerie?378.:213.;
            for(double Cote:{-1.,1.}){
                Barre(Point(153*Cote,325,Niveau),Point(153*Cote,325,HauteurToile-45),7);
                Barre(Point(153*Cote,216,Niveau-62),Point(153*Cote,330,Niveau),10);
            }
            Barre(Point(-168,325,HauteurToile-45),Point(168,325,HauteurToile-45),6);
            if(Galerie){
                FByzance{Futaie,FVector::ZeroVector}.Face(Point(-162,216,257),Point(162,216,257),Point(162,333,257),Point(-162,333,257),Chene);
                for(int N=-4;N<=4;++N)Barre(Point(32*N,327,257),Point(32*N,327,318),3);
                for(int Z:{257,318})Barre(Point(-156,327,Z),Point(156,327,Z),6);
            }
            for(int N=-4;N<4;++N){
                const FLinearColor Tissu=N%2?Lin:Draps[(Style+Lot.Y)%4];
                const FVector A=Point(N*43,207,HauteurToile),B=Point((N+1)*43,207,HauteurToile);
                const FVector C=Point((N+1)*43,348,HauteurToile-49),D=Point(N*43,348,HauteurToile-49);
                FByzance{Futaie,FVector::ZeroVector}.Face(A,B,C,D,Tissu);
                FByzance{Futaie,FVector::ZeroVector}.Face(D,C,C-ZHaut*14,D-ZHaut*14,Tissu);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_PAVAGE %d"),Pavage.Num());
}
