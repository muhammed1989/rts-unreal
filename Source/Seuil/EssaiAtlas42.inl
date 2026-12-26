// Tests de carte sur la grille et le moteur de déplacement de la partie.
bool Grille42=Paysage.BasesConnectees();
int Pente42=0;
for(int I=0;I<Paysage.Sol.Num();++I){
    if(Paysage.Sol[I]!=0 && Paysage.Sol[I]!=3)continue;
    for(int D:{1,Colonnes}){
        const int J=I+D;
        if(!Paysage.Sol.IsValidIndex(J) || (D==1 && J%Colonnes==0))continue;
        if(Paysage.Sol[J]==0 || Paysage.Sol[J]==3)
            Pente42=FMath::Max(Pente42,FMath::Abs(Paysage.Hauteur[I]-Paysage.Hauteur[J]));
    }
}
int Bases42=0;
for(int Taille42:{0,1,2,3}){
    if((Taille42==3)!=(Colonnes==320))continue;
    FPartieSolo Choix42;
    Choix42.Joueurs=8;
    Choix42.Taille=Taille42;
    FEmpire Essai42;
    if(!Essai42.Init(0,Paysage.Sol,Paysage.Hauteur,false,Choix42)){Grille42=false;continue;}
    for(const auto& P:Essai42.Pions)if(P.Modele=="Hall"){
        const int Q=P.CaseIndex;
        int Masque=0;
        bool Plat=true;
        for(int Y=-7;Y<=7;++Y)for(int X=-7;X<=7;++X){
            const int I=Q+X+Y*Colonnes;
            Masque|=1<<Paysage.Sol[I];
            if(Paysage.Hauteur[I]!=Paysage.Hauteur[Q])Plat=false;
        }
        if(Plat && (Masque & 240)==240 && Essai42.TerrainLibre(Q+6,5) && Essai42.TerrainLibre(Q-6,16))++Bases42;
        else UE_LOG(LogTemp,Error,TEXT("ATLAS42 base non conforme taille=%d x=%d y=%d plat=%d ressources=%d"),Taille42,Q%Colonnes,Q/Colonnes,Plat,Masque);
    }
}
int Trajets42=0;
int Arrivees42=0;
int Ports42=0;
if(FPaysage::Istanbul(Carte) || Carte==12){
    for(int Rive:{-1,1}){
        bool Place=false;
        for(int Q=0;Q<Paysage.Sol.Num() && !Place;++Q)
            if((Q%Colonnes-(FPaysage::BaseEst.X+FPaysage::BaseOuest.X)/2)*Rive>0 &&
                Paysage.Sol[Q]==0 && Jeu.TerrainLibre(Q,13))Place=true;
        Ports42+=int(Place);
    }
    Grille42=Grille42 && Ports42==2;
}
for(int Camp42:{0,1}){
    FEmpire Essai42=Jeu;
    const int But42=((Paysage.Rives52.IsEmpty()?Camp42:1-Camp42)?FPaysage::BaseOuest.X+6:FPaysage::BaseEst.X-6)+FPaysage::BaseEst.Y*Colonnes;
    for(int J=0;J<Essai42.Pions.Num();++J){
        if(!Essai42.Pions[J].Eclaireur || Essai42.Pions[J].Camp!=Camp42)continue;
        // Les ordres locaux ne pilotent que le camp 0. Essai sur une copie isolée.
        auto& Mobile42=Essai42.Pions[J];
        Mobile42.Camp=0;
        if(Camp42==1){
            Mobile42.Eclaireur=false;
            Mobile42.Modele=TEXT("Cannon");
        }
        // Pas de cible volontaire pendant la traversée de contrôle.
        Mobile42.Force=0;
        Essai42.Ordre({J},But42);
        if(!Mobile42.Chemin.IsEmpty() && Mobile42.Chemin.Last()==But42){
            bool Continu=true;
            int Avant=Mobile42.CaseIndex;
            for(int Case42:Mobile42.Chemin){
                if(FMath::Abs(Avant%Colonnes-Case42%Colonnes)+FMath::Abs(Avant/Colonnes-Case42/Colonnes)>1 ||
                    (Paysage.Sol[Case42]!=0 && Paysage.Sol[Case42]!=3))Continu=false;
                Avant=Case42;
            }
            if(Continu)++Trajets42;
            for(int T=0;T<1600 && Essai42.Pions[J].CaseIndex!=But42 && Essai42.Fin<0;++T)
                Essai42.Pas(false);
            if(Essai42.Pions[J].CaseIndex==But42)++Arrivees42;
        }
        break;
    }
}
UE_LOG(LogTemp,Display,TEXT("ATLAS42 arrivees=%d rives=%d"),Arrivees42,Ports42);
Grille42=Grille42 && Arrivees42==2 && Pente42<=65 && Bases42==(Colonnes==320?8:24) && Trajets42==2;
if(FPaysage::Istanbul(Carte) && Paysage.VersionDetroit==FPaysage::VersionCollines){
    int Parois=0,Sommet=0;
    for(int I=0;I<Paysage.Sol.Num();++I){
        Parois+=int(Paysage.Sol[I]==2);
        Sommet=FMath::Max(Sommet,Paysage.Hauteur[I]);
    }
    const int Nord52=(FPaysage::BaseEst.X+FPaysage::BaseOuest.X)/2+
        (FPaysage::BaseOuest.Y-(Colonnes==320?40:26))*Colonnes;
    const bool Doux=Parois==0 && Sommet>=220 && Sommet<=720 && Paysage.Sol[Nord52]==0;
    Grille42&=Doux;
    UE_LOG(LogTemp,Display,TEXT("TEPE52 falaises=%d hauteur_max_cm=%d doux=%d"),Parois,Sommet,Doux);
}
if(!Paysage.Rives52.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("TestMer52"))){
    FEmpire Mer=Jeu;
    int Port=-1,Bateau=-1,Depart=-1,Arrivee=-1,Frappe=-1;
    const int Ville=Mer.Pions.IndexOfByPredicate([](const FPion& P){return P.Modele=="Hall" && !P.Camp;});
    const int PV=Mer.Pions[Ville].PV;
    for(int T=0;T<8500 && Mer.Fin<0;++T){
        Mer.Pas(false);
        for(const auto& P:Mer.Pions)if(P.Camp==1){
            if(P.Modele=="ChantierNaval" && Port<0)Port=T;
            if(P.Role30=="Transport" && Bateau<0)Bateau=T;
            if(P.Abri30>=0 && Depart<0 && Mer.Pions[P.Abri30].Navire)Depart=T;
            if(Depart>=0 && P.Abri30<0 && !P.Navire && !P.Batiment && P.Force>0 &&
               Paysage.Rives52[P.CaseIndex]==1 && Arrivee<0)Arrivee=T;
        }
        if(Mer.Pions[Ville].PV<PV){Frappe=T;break;}
    }
    const bool Succes=Port>=0 && Bateau>Port && Depart>Bateau && Arrivee>Depart && Frappe>Arrivee;
    Grille42&=Succes;
    UE_LOG(LogTemp,Display,TEXT("MER52 port=%d bateau=%d embarquement=%d arrivee=%d frappe=%d age=%d ok=%d"),
        Port,Bateau,Depart,Arrivee,Frappe,Mer.Ere(1),Succes);
}
UE_LOG(LogTemp,Display,TEXT("ATLAS42 carte=%d grille=%d bases=%d pente=%d trajets=%d"),Carte,Grille42,Bases42,Pente42,Trajets42);
Centre=FVector((FPaysage::BaseOuest.X+FPaysage::BaseEst.X)*150.,300.*(FPaysage::BaseEst.Y-4),0);
Zoom=Carte==13?30900:Carte==11?18300:Carte==15?20700:25500;
if(FPaysage::Istanbul(Carte) && Paysage.VersionDetroit!=3601){
    const double Echelle=Colonnes==320?1.55:1.;
    const int X0=(FPaysage::BaseEst.X+FPaysage::BaseOuest.X)/2,Y0=FPaysage::BaseOuest.Y;
    auto Eau51=[&](int X,int Y){
        const int Type=Paysage.Sol[X+Y*Colonnes];
        return Type==1 || Type==3;
    };
    // Coupes réelles de la grille, entre les ponts et à l'ouest du confluent.
    const bool Tepe=Paysage.VersionDetroit==FPaysage::VersionCollines;
    int O=X0+(Tepe?FMath::RoundToInt(11*Echelle):0),E=O;
    const int Sud=Y0+FMath::RoundToInt(8*Echelle);
    while(O>0 && Eau51(O,Sud))--O;
    while(E+1<Colonnes && Eau51(E,Sud))++E;
    const int XCorne=X0-FMath::RoundToInt((Tepe?32:24)*Echelle);
    int A=Y0,B=Y0,C=Y0;
    while(A>0 && !Eau51(XCorne,A))--A;
    B=A;
    while(B>0 && Eau51(XCorne,B))--B;
    while(C+1<LignesCarte && !Eau51(XCorne,C))++C;
    // Vérifier la largeur sur la rive à l'est de la pointe arrondie.
    const bool Proportions=A>B && C+1<LignesCarte && E-O-1>=3*(A-B) && C-A-1>=32*Echelle;
    Grille42&=Proportions;
    UE_LOG(LogTemp,Display,TEXT("DETROIT51 carte=%d largeur=%d bosphore=%d corne=%d presquile=%d ok=%d"),Carte,Colonnes,E-O-1,A-B,C-A-1,Proportions);
    if(!Proportions)UE_LOG(LogTemp,Error,TEXT("Proportions du detroit hors limites"));
    Centre.X-=3600*Echelle;
    Zoom=Colonnes==320?34500:26500;
}
if(Carte==9 || Carte==13)Centre.Y-=2400;
Cadrer();
if(FPaysage::Istanbul(Carte) && FParse::Param(FCommandLine::Get(),TEXT("Panorama51"))){
    // Montrer tout l'estuaire et les deux départs dans le même plan de contrôle.
    const double Distance=Colonnes==320?63600.:42800.;
    const FVector PointVue((Colonnes*.5-10)*300.,(FPaysage::BaseEst.Y-8)*300.,0.);
    const FRotator Angle(-68.,-90.,0.);
    Vue->SetActorLocationAndRotation(PointVue-Angle.Vector()*Distance,Angle);
}
if(FPaysage::Istanbul(Carte) && FParse::Param(FCommandLine::Get(),TEXT("Corne52"))){
    const bool Grand=Colonnes==320;
    const double Echelle=Grand?1.55:1.;
    const FVector PointVue(((Grand?155.5:107.5)-19*Echelle)*300.,(FPaysage::BaseEst.Y-7*Echelle)*300.,0.);
    const FRotator Angle(-44.,-90.,0.);
    Vue->SetActorLocationAndRotation(PointVue-Angle.Vector()*(28000.*Echelle),Angle);
}
// Photographies optionnelles, uniquement dans le contrôle de carte hors partie.
if((Carte==7 || Carte==11) && Colonnes==224){
    if(FParse::Param(FCommandLine::Get(),TEXT("VuePilote45"))){
        Centre=Carte==7?FVector(105*300,33*300,0):FVector(108*300,59*300,0);
        Zoom=Carte==7?11400:11900;
        Cadrer();
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("Detail45"))){
        FVector Oeil=Carte==7?FVector(104*300,29*300,1390):FVector(105*300,62*300,945);
        FVector Vise=Carte==7?FVector(117*300,20*300,345):FVector(111*300,50*300,463);
        FParse::Value(FCommandLine::Get(),TEXT("OeilX="),Oeil.X);
        FParse::Value(FCommandLine::Get(),TEXT("OeilY="),Oeil.Y);
        FParse::Value(FCommandLine::Get(),TEXT("OeilZ="),Oeil.Z);
        FParse::Value(FCommandLine::Get(),TEXT("ViseX="),Vise.X);
        FParse::Value(FCommandLine::Get(),TEXT("ViseY="),Vise.Y);
        FParse::Value(FCommandLine::Get(),TEXT("ViseZ="),Vise.Z);
        Vue->SetActorLocationAndRotation(Oeil,(Vise-Oeil).Rotation());
    }
}
