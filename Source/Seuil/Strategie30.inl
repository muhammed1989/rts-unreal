    FCamp& Etat=Camps[Camp];
    if(!Pions.IsValidIndex(Etat.Centre) || Pions[Etat.Centre].PV<=0)return;
    const int32 Base=Pions[Etat.Centre].CaseIndex;
    const int32 Adverse=Ennemi(Camp);
    const int32 EreIA=Etat.Age;
    const auto& Stocks=Etat.Stock;
    int32 Menace=-1,Proximite=13,Soldats=0,Travailleurs=0,Pecheurs=0,Commerce=0,Flotte=0;
    int32 Port=-1,Moulin=-1;
    for(int32 I=0;I<Pions.Num();++I)
    {
        const auto& P=Pions[I];
        if(P.PV<=0 || P.Abri30>=0)continue;
        if(P.Camp!=Camp){
            if(Equipe(P.Camp)==Equipe(Camp))continue;
            const int32 D=Distance(P.CaseIndex,Base);
            if(!P.Batiment && !P.Navire && P.Force>0 && !P.Ouvrier && D<Proximite){
                Menace=I;Proximite=D;
            }
        }
        else if(P.Batiment){
            if(P.Modele=="ChantierNaval")Port=P.CaseIndex;
            if(P.Modele=="Moulin")Moulin=P.CaseIndex;
        }
        else if(P.Ouvrier)++Travailleurs;
        else if(P.Role30=="Caravane")++Commerce;
        else if(P.Role30=="Peche")++Pecheurs;
        else if(P.Navire)++Flotte;
        else if(P.Force>0 && !P.Eclaireur)++Soldats;
    }

    // Conserver au moins un bûcheron et un mineur dès les premiers recrutements.
    // Ne pas interrompre un dépôt en cours. Mutualiser la recherche par ressource.
    int32 Sources[4]={-2,-2,-2,-2};
    auto Source=[&](int32 Type){
        if(Sources[Type]==-2)Sources[Type]=ChercherRessource(Base,Type);
        return Sources[Type];
    };
    constexpr int32 Metiers[]={0,1,2,0,1,0,2,3,0,1,0,2,0,3,1,2,0,0,1,2};
    int32 Numero=0;
    for(auto& P:Pions){
        if(P.Camp!=Camp || !P.Ouvrier || P.PV<=0 || P.Abri30>=0)continue;
        int32 Type=Metiers[Numero++%(sizeof(Metiers)/sizeof(Metiers[0]))];
        if(Type==3 && Stocks[3]>1300)Type=2;
        if(Type==1 && Stocks[1]>800 && Stocks[2]<500)Type=2;
        if(P.Retour || P.Chemin.IsValidIndex(P.Prochain))continue;
        if(P.Ressource>=0 && Restant(P.Ressource)>0 && Distance(P.CaseIndex,P.Ressource)<=1)continue;
        if(P.Charge>0 && P.Ressource>=0){
            P.Retour=true;Bouger(P,DepotVivres(P));continue;
        }
        P.Ressource=INDEX_NONE;
        for(int32 Essai=0;Essai<4;++Essai){
            const int32 T=(Type+Essai)%4;
            const int32 Q=Source(T);
            if(Q<0)continue;
            P.Metier=T;
            Bouger(P,Q);
            if(!P.Chemin.IsEmpty() || Distance(Q,P.CaseIndex)<=1){P.Ressource=Q;break;}
        }
    }

    // Utiliser les coûts et prérequis réels. Chercher par couronnes, sans traverser
    // les bords de la grille. Ne pas monopoliser la file si aucun quai ne convient.
    const int32 PopulationIA=Population(Camp);
    auto Construire=[&](int32 Id){
        if(!Etat.Files[0].IsEmpty())return;
        const auto* Plan=Regle(Id,Camp);
        if(!Plan || Plan->Age>EreIA || (Id!=4 && Compter(Camp,Plan->Modele)) ||
           !Blocage(Camp,*Plan).IsEmpty())return;
        int32 Origine=Base;
        if(Id==16 || Id==26 || Id==27){
            const int32 Veine=Source(Id==16?0:Id==26?1:2);
            if(Veine>=0 && Distance(Base,Veine)<=20)Origine=Veine;
        }
        const int32 RayonMax=Id==13?32:16;
        for(int32 R=Origine==Base?4:2;R<=RayonMax;++R)
        for(int32 J=0;J<8*R;++J){
            const int32 K=(J+Id*R*2+R)%(8*R);
            const int32 Bord=K/(2*R),T=K%(2*R)-R;
            const int32 X=Origine%Largeur+(Camp?-1:1)*(Bord==0?T:Bord==1?R:Bord==2?-T:-R);
            const int32 Y=Origine/Largeur+(Bord==0?-R:Bord==1?T:Bord==2?R:-T);
            if(X<1 || Y<1 || X>=Largeur-1 || Y>=HauteurGrille-1)continue;
            const int32 Q=X+Y*Largeur;
            if(Sol[Q] || (Id==13 && Cale(Q)<0) || Bloquee(Q) || !EspaceLibre(Q,Id))continue;
            if(Planifier(Camp,Id,Q))return;
        }
    };
    if(PopulationIA+3>=Capacite(Camp) && Capacite(Camp)<Solo.Plafond)Construire(4);
    if(Menace>=0)Construire(5);
    for(int32 Id:{26,16,27,5,6,22,17,28,25})Construire(Id);
    if(Rives52.IsEmpty() && Port<0 && (Tour/17)%7==0)Construire(13);
    if(EreIA>=3){
        Construire(7);
        if(Stocks[3]>900 || Compter(Camp,TEXT("Keep")) || EreIA==4)Construire(12);
        Construire(29);
    }
    const auto* Prochain=Regle(0,Camp);
    const int32 OrReserve=Prochain?Prochain->Or:0;
    const int32 VivresReserves=Prochain?Prochain->Vivres:0;
    if(Stocks[2]>=OrReserve+100 || EreIA==4){
        Construire(23);Construire(24);
    }

    // La file de recherche partage les passages d'âge, les échanges et les champs.
    if(Etat.Files[2].IsEmpty()){
        if(Prochain && Stocks[2]>=OrReserve && Stocks[0]>=VivresReserves)
            Planifier(Camp,0,Base);
        if(Etat.Files[2].IsEmpty() && Moulin>=0 && Stocks[1]>=75){
            const int32 Q=Source(0);
            if(Q<0 || Distance(Base,Q)>14 || Restant(Q)<55){
                int32 Terrain=TrouverPlace(Moulin+3*Largeur,4);
                if(Terrain>=0 && !Restant(Terrain))Planifier(Camp,64,Moulin);
            }
        }
        if(Etat.Files[2].IsEmpty() && EreIA>=2 && Compter(Camp,TEXT("Bazaar"))){
            if(Stocks[1]>420 && Stocks[2]<OrReserve+100)Planifier(Camp,65,Base);
            else if(Stocks[1]<50 && Stocks[2]>=OrReserve+60)Planifier(Camp,66,Base);
        }
        if(Etat.Files[2].IsEmpty()){
            for(int32 Id:{42,43,45,44,67,69,68,46,53,55,50,54,51,52,49,56,58,59,61,62,63,60,57,47,48}){
                const auto* Tech=Regle(Id,Camp);
                if(!Tech || Tech->Age>EreIA || Etat.Bonus.Contains(Tech->Effet))continue;
                if(Id!=42 && Stocks[2]<OrReserve+Tech->Or)continue;
                if(Blocage(Camp,*Tech).IsEmpty() && Planifier(Camp,Id,Base))break;
            }
        }
    }

    // Dégager la cale au lieu d'immobiliser le premier bateau devant le quai.
    if(Rives52.IsEmpty() && Port>=0)for(auto& Nav:Pions){
        if(!Nav.Navire || Nav.PV<=0 || Nav.Camp!=Camp || Nav.Cible>=0 ||
           Nav.Chemin.IsValidIndex(Nav.Prochain) || Distance(Port,Nav.CaseIndex)>8)continue;
        if(Nav.Force>0 && (Tour/17)%8==0 && Pions.IsValidIndex(Adverse) && Cap(Nav,Pions[Adverse].CaseIndex,Nav.PorteeMer)){
            Nav.Cible=Adverse;
            continue;
        }
        for(int32 D:{Largeur,-Largeur,1,-1}){
            const int32 Q=Nav.CaseIndex+D*7;
            if(Navigable(Q) && Distance(Port,Q)>8 && Distance(Nav.CaseIndex,Q)==7 && Cap(Nav,Q,0))break;
        }
    }
    if(Rives52.IsEmpty() && Etat.Files[3].IsEmpty() && Port>=0 && Stocks[1]>=140 && Cale(Port,true)>=0){
        if(Pecheurs<3)Planifier(Camp,39,Port);
        else if(EreIA>=2 && Flotte<3 && Stocks[2]>OrReserve+115)
            Planifier(Camp,EreIA==4?41:14,Port);
    }
    if(Etat.Files[1].IsEmpty()){
        const bool Urgence=Menace>=0 && Soldats<4;
        if(Travailleurs<4 || (!Urgence && Travailleurs<10+2*EreIA && Stocks[0]>=40))
            Planifier(Camp,1,Base);
        if(Etat.Files[1].IsEmpty() && Commerce<2 && EreIA>=2 && Stocks[1]>=175 && Stocks[2]>=45 &&
           Compter(Camp,TEXT("Bazaar")) && !Urgence)Planifier(Camp,37,Base);
        if(Etat.Files[1].IsEmpty() && (Urgence || Soldats<2*EreIA || EreIA==4 || Tour>3900)){
            const bool Epargner=Prochain && !Urgence && Soldats>=2*EreIA;
            const int32 Cycle=Soldats%6;
            for(int32 Id:{Cycle==0?10:Cycle==1?34:Cycle==2?21:Cycle==3?18:Cycle==4?8:33,
                          38,19,20,8,32,31,9,2}){
                const auto* Unite=Regle(Id,Camp);
                if(!Unite || Unite->Age>EreIA || !Compter(Camp,Unite->Requis))continue;
                if(Epargner && (Stocks[0]<VivresReserves+Unite->Vivres || Stocks[2]<OrReserve+Unite->Or))continue;
                if(!Urgence && Prochain && Unite->Or>0 && Stocks[2]<OrReserve+Unite->Or)continue;
                if(Blocage(Camp,*Unite).IsEmpty() && Planifier(Camp,Id,INDEX_NONE))break;
            }
        }
    }

    // Répondre aux incursions, puis repartir en groupe. Ne pas détourner les
    // caravanes, soigneurs ou éclaireurs de leur activité.
    if(!Rives52.IsEmpty() && Adverse>=0 && Rives52[Base]!=Rives52[Pions[Adverse].CaseIndex])return;
    const bool Offensive=(EreIA>=3 && Soldats>=6) || (Tour>2700 && Soldats>=4) ||
                         (Tour>3900 && Soldats>0);
    for(auto& P:Pions){
        if(P.Camp!=Camp || P.PV<=0 || P.Ouvrier || P.Batiment || P.Navire ||
            P.Abri30>=0 || P.Mur>=0 || P.Force<=0 || P.Eclaireur)continue;
        const int32 Cible=Menace>=0?Menace:Offensive?Adverse:INDEX_NONE;
        if(Pions.IsValidIndex(Cible) && Pions[Cible].PV>0){
            if(P.Cible!=Cible){
                P.Cible=Cible;
                Bouger(P,Pions[Cible].CaseIndex);
            }
        }
        else if(P.Cible>=0){
            P.Cible=INDEX_NONE;
            if(Distance(P.CaseIndex,Base)>5)Bouger(P,Base);
        }
    }
