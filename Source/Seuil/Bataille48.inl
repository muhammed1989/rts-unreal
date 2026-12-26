// Uniquement en test. Deux lignes de 120 combattants, simulation et dégâts standard.
if(Test && !Siege && FParse::Param(FCommandLine::Get(),TEXT("Bataille48"))){
    int Meilleur=MAX_int32;
    FIntPoint Sol48(0,0);
    for(int y=20;y<LignesCarte-20;y+=2)for(int x=24;x<Colonnes-24;x+=2){
        int Cout=0;
        for(int dy=-5;dy<=5;++dy)for(int dx=-10;dx<=10;++dx){
            int J=x+dx+(y+dy)*Colonnes;
            Cout+=(Paysage.Sol[J]!=0?5000:0)+FMath::Abs(Paysage.Hauteur[J]-Paysage.Hauteur[x+y*Colonnes]);
        }
        for(const auto& U:Jeu.Pions)if(FVector2D::Distance(FVector2D(x,y),U.Pos)<14.)Cout+=25000;
        if(Cout<Meilleur){Meilleur=Cout;Sol48={x,y};}
    }
    Debut48=Jeu.Pions.Num();
    for(int Camp48=0;Camp48<2;++Camp48)for(int J=0;J<120;++J){
        const int Ligne=J/20, Col=J%20;
        const bool Cavalier=Col<3 || Col>=17;
        FPion Soldat;
        Soldat.Camp=Camp48;
        Soldat.Fusil=!Cavalier && Ligne>=4;
        Soldat.Modele=Cavalier?TEXT("Rider"):Soldat.Fusil?TEXT("GuardB"):TEXT("Guard");
        Soldat.PV=Soldat.MaxPV=Cavalier?170:Soldat.Fusil?90:125;
        Soldat.Force=Cavalier?22:Soldat.Fusil?17:15;
        Soldat.Pos=FVector2D(Sol48.X+(Col-9.5)*.84,Sol48.Y+(Camp48?-1:1)*(.46+Ligne*.83));
        Soldat.CaseIndex=FMath::RoundToInt(Soldat.Pos.X)+Colonnes*FMath::RoundToInt(Soldat.Pos.Y);
        Soldat.Cible=Debut48+(1-Camp48)*120+Col;
        Soldat.Horloge=J%4;
        Jeu.Pions.Add(MoveTemp(Soldat));
    }
    Exploration.Voir(Jeu.Pions);
    Centre=Position(FVector2D(Sol48.X,Sol48.Y));Zoom=6280;Cadrer();Vitesse=1.;
    UE_LOG(LogTemp,Display,TEXT("BATAILLE48 debut=240 terrain=%d centre=%d,%d"),Meilleur,Sol48.X,Sol48.Y);
}
