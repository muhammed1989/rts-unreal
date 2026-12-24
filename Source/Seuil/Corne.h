#pragma once

// Transcription de src/simulation/atlas.gd, constantinople(), 0c327d7.
// Une ligne contient les segments d'eau et de pontons du plan de campagne.
namespace Corne
{
struct FSegment { int32 X,Y,N; bool Pont; };
inline TArray<FSegment> Tracer()
{
    uint8 Grille[120][160]={};
    auto Zone=[&](int32 X,int32 Y,int32 W,int32 H,uint8 Valeur)
    {
        for(int32 J=Y; J<FMath::Min(120,Y+H); ++J)
            for(int32 I=X; I<FMath::Min(160,X+W); ++I) Grille[J][I]=Valeur;
    };
    auto Nord=[](int32 X){ return 22+(X-43)*5/11+FMath::Abs(X%23-11)/4; };
    for(int32 Y=0; Y<120; ++Y)
    {
        const int32 Ouest=112+(FMath::Abs(Y-58)%33)/5-FMath::Abs(Y-58)/5;
        const int32 Est=126+FMath::Abs(Y-37)/6+(Y%22)/7;
        Zone(Ouest,Y,Est-Ouest,1,1);
    }
    for(int32 X=0; X<125; ++X)
    {
        Zone(X,97+FMath::Abs(X%32-16)/3-FMath::Max(0,X-78)*8/9,1,120,1);
        if(X>=43) Zone(X,Nord(X),1,3+(X-43)/10,1);
    }
    for(int32 X=126; X<160; ++X) Zone(X,95+(X-126)*2/3,1,120,1);
    for(int32 X:{74,103}) Zone(X,Nord(X)-2,3,7+(X-43)/10,2);
    Zone(101,23,31,3,2);
    Zone(108,62,25,3,2);
    TArray<FSegment> Resultat;
    for(int32 Y=0; Y<120; ++Y)
    for(int32 X=0; X<160;)
    {
        int32 Debut=X;
        uint8 V=Grille[Y][X++];
        while(X<160 && Grille[Y][X]==V) ++X;
        if(V) Resultat.Add(FSegment{Debut,Y,X-Debut,V==2});
    }
    return Resultat;
}
}
