// Rive orientale du Bosphore, en coordonnées locales du scénario de 1453.
// Profil nord-sud : étranglement, pointe de Chrysopolis, baie et cap méridional.
{
    const int32 OrigineX = CaseLocale(0,0) % Largeur;
    const int32 OrigineY = CaseLocale(0,0) / Largeur;
    // Keep the village plans and coastal offsets in their original local space.
    const auto CaseAsie=[](int Est,int Sud){return FPaysage::CaseLocale(Est+FPlan50::EstAsie,Sud);};
    const int LimiteEst=Largeur-OrigineX-FPlan50::EstAsie;
    for(int Y=0;Y<Profondeur;++Y)for(int X=98+OrigineX;X<98+OrigineX+FPlan50::EstAsie;++X){
        Sol[Index(X,Y)]=Eau;
        Hauteur[Index(X,Y)]=-220;
    }
    const FIntPoint Caps[] = {
        {115,-21},{111,-11},{116,0},{114,10},{112,15},{114,20},
        {107,27},{105,32},{100,36},{99,40},{102,43},{101,48},
        {105,53},{104,57},{109,63},{115,66},{112,69},{108,73},
        {107,80},{110,83},{117,84},{121,86},{126,92},{133,104},{141,114},{150,122},{145,132},{155,146},{143,158},{139,166},{144,175},{159,188},{163,202},{154,218},{140,240},{146,253},{165,272},{157,305},{169,320},{180,353}
    };
    FRandomStream Bosquets(145303);
    int32 SegmentAsie=1;
    for(int32 Sud=-21;Sud<=Profondeur-1-OrigineY;++Sud)
    {
        while(SegmentAsie+1<int(UE_ARRAY_COUNT(Caps)) && Sud>Caps[SegmentAsie].Y)++SegmentAsie;
        const FIntPoint A=Caps[SegmentAsie-1], B=Caps[SegmentAsie];
        const int32 Bord=FMath::RoundToInt(A.X+(B.X-A.X)*double(Sud-A.Y)/(B.Y-A.Y));
        for(int32 Est=98;Est<LimiteEst;++Est)
        {
            const int32 Cellule=CaseAsie(Est,Sud);
            const int32 Recul=Est-Bord;
            if(Recul<0)
            {
                Sol[Cellule]=1;
                Hauteur[Cellule]=FMath::Max(-220,-80+Recul*38);
                continue;
            }
            const double Pente=FMath::Sin(Est*.19+Sud*.23)+FMath::Cos(Sud*.30);
            const double Colline=FMath::SmoothStep(7.,23.,double(Recul));
            const bool Bourg=(Sud>=34 && Sud<=48 && Est<=127) ||
                (Sud>=64 && Sud<=84 && Est<=137);
            Hauteur[Cellule]=FMath::RoundToInt(14.+FMath::Min(28,Recul)*13.+Colline*(340.+104.*Pente)*(Bourg?.21:1.));
            if(!Bourg && Recul>14){
                const double Dos=FMath::Sin(Est*.031+Sud*.019)*FMath::Cos(Sud*.044)+.32*FMath::PerlinNoise2D(FVector2D(Est,Sud)*.057);
                const double Cretes=FMath::Clamp(4100.+1920.*Dos,1700.,6400.);
                Hauteur[Cellule]=FMath::RoundToInt(FMath::Lerp(double(Hauteur[Cellule]),Cretes,FMath::SmoothStep(14.,88.,double(Recul))));
            }
            const bool Allee=Sud==41 || Sud==75 || Est==Bord+2;
            Sol[Cellule]=!Allee && Recul>=2 && Bosquets.FRand()<(Bourg?.12f:(Est>139?.007f:.31f+.06f*float(Pente))) ? 4 : 0;
        }
    }

    // Rues décalées, un axe public dégagé entre les rangées centrales.
    const TCHAR* ToitsAsie[]={TEXT("MaisonOcre"),TEXT("MaisonBleue"),TEXT("Yali"),TEXT("MaisonRose"),
        TEXT("Konak"),TEXT("MaisonSaule"),TEXT("Lokanta"),TEXT("Han")};
    const FIntPoint RuesAsie[]={{105,35},{102,38},{104,42},{105,46},
        {116,66},{112,71},{110,76},{111,81}};
    for(int32 R=0;R<8;++R)
    {
        for(int32 Lot=0;Lot<8;++Lot)
        {
            const int32 Est=RuesAsie[R].X+Lot*3+(Lot>=4?1:0);
            const int32 Sud=RuesAsie[R].Y;
            check(Est>=98 && Est+1<=139 && Sud>=-21 && Sud+1<=104);
            const int32 Niveau=(Hauteur[CaseAsie(Est,Sud)]+Hauteur[CaseAsie(Est+1,Sud+1)])/2;
            for(int32 J=0;J<2;++J)
            for(int32 I=0;I<2;++I)
            {
                const int32 Cellule=CaseAsie(Est+I,Sud+J);
                check(Sol[Cellule]!=1);
                Sol[Cellule]=2;
                Hauteur[Cellule]=Niveau;
            }
            const int32 Direction=Lot==0?90:((R%2==0)?0:180);
            Asie.Add(FIlot{Est+OrigineX+FPlan50::EstAsie,Sud+OrigineY,2,Direction,ToitsAsie[(Lot*3+R*5+Lot/3)%8]});
        }
    }

    // Deux faubourgs en retrait, desservis par des sentes obliques laissees libres.
    const FIntPoint Faubourgs[]={{122,27},{117,31},{126,50},{115,54},{128,61},{118,87},{126,90}};
    for (int32 Rang=0; Rang<UE_ARRAY_COUNT(Faubourgs); ++Rang)
    for (int32 Lot=0; Lot<4; ++Lot)
    {
        const int32 X=Faubourgs[Rang].X+Lot*3;
        const int32 Y=Faubourgs[Rang].Y+(Lot/2);
        if(X+1>=LimiteEst)continue;
        const int32 C[]={CaseAsie(X,Y),CaseAsie(X+1,Y),CaseAsie(X,Y+1),CaseAsie(X+1,Y+1)};
        bool Libre=true;
        int32 Somme=0;
        for(int32 I:C){Libre &= Sol[I]==0 || Sol[I]==4;Somme+=Hauteur[I];}
        if(!Libre)continue;
        for(int32 I:C){Sol[I]=2;Hauteur[I]=Somme/4;}
        Asie.Add(FIlot{X+OrigineX+FPlan50::EstAsie,Y+OrigineY,2,90*((Rang+Lot)%4),ToitsAsie[(Rang+2*Lot)%8]});
    }

}
