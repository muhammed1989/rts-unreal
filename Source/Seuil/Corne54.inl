// The southern bank stays put. Shift the northern bank up to the first
// water cell in each column, tapering to zero at the head of the estuary.
{
    check(Largeur==FPlan50::Largeur && Profondeur==FPlan50::HauteurGrille);
    for(int X=22;X<98;++X){
        int Bord=0;
        if(X>=85)Bord=27;
        else while(Bord<37 && Sol[CaseLocale(X,Bord)]!=Eau)++Bord;
        if(Bord==37)continue;
        const int Delta=FMath::RoundToInt(FPlan50::Nord*FMath::SmoothStep(21.,41.,double(X)));
        for(int Y=-21;Y<Bord-Delta;++Y){
            const int I=CaseLocale(X,Y),J=CaseLocale(X,Y+Delta);
            Sol[I]=Sol[J];
            Hauteur[I]=Hauteur[J];
        }
        for(int Y=Bord-Delta;Y<Bord;++Y){
            const int I=CaseLocale(X,Y);
            Sol[I]=Eau;
            Hauteur[I]=-FMath::Min(222,108+(Y-Bord+Delta)*31);
        }
    }
    // Continuous deep channel at the northern and southern map edges.
    for(int Y=-21;Y<Profondeur-21;++Y){
        const int Debut=Y<11?89:Y<=54?85:98;
        for(int X=Debut;X<98;++X){
            const int I=CaseLocale(X,Y);
            Sol[I]=Eau;
            Hauteur[I]=-205;
        }
    }
    // Clear the former sandbars and keep both moorings above the sea.
    for(int Y=11;Y<=36;++Y)for(int X=50;X<=85;++X){
        if(X<85-(Y-10)*2 && !(Y>=16 && Y<=35 && X>=52))continue;
        if(Y==36 && X<54)continue;
        const int I=CaseLocale(X,Y);
        Sol[I]=Eau;Hauteur[I]=-205;
    }
    // A convex headland gives the hill room to descend toward the inlet.
    for(int X=62;X<=81;++X){
        const double V=(X-71.)/10.;
        const int Fin=FMath::RoundToInt(17.8-4.9*V*V+1.1*FMath::Sin(.73*X));
        for(int Y=10;Y<=Fin;++Y){
            const int I=CaseLocale(X,Y);
            if(FPlan50::CoteChaine(X,Y)>-51)continue;
            if(Sol[I]==Eau){Sol[I]=Libre;Hauteur[I]=25+(Fin-Y)*17;}
        }
    }
    for(int Y=-17;Y<20;++Y)for(int X=48;X<=85;++X){
        const int I=CaseLocale(X,Y);
        if(Sol[I]==Eau)continue;
        const double R=FVector2D((X-69)*.76,Y-7).Size();
        const double Grain54=FMath::PerlinNoise2D(FVector2D(X,Y)*.27);
        const double Colline54=1320.-FMath::SmoothStep(2.,11.,R)*1110.+Grain54*80.;
        const double Poids=1.-FMath::SmoothStep(6.,12.,R);
        Hauteur[I]=FMath::RoundToInt(FMath::Lerp(double(Hauteur[I]),R<2.5?1320.:Colline54,Poids));
    }
    Hauteur[CaseLocale(85,10)]=265;
    Sol[CaseLocale(85,10)]=Libre;
    int Ouverture=0;
    for(int Y=36;Y>=-21 && Sol[CaseLocale(80,Y)]==Eau;--Y)++Ouverture;
    UE_LOG(LogTemp,Display,TEXT("CORNE54 grille=%dx%d largeurX80=%d galata=69,7"),Largeur,Profondeur,Ouverture);
}
