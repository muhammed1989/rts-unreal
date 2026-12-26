// Inclus par Marine.cpp. Toute la progression dépend des pas de simulation (5 Hz).
bool FEmpire::OrdreHalage50(int Index,int But)
{
    auto& H=Halage50;
    auto& B=Pions[Index];
    if(H.SurRails(Index)){
        Alerte=TEXT("Halage en cours · ordre disponible à la remise à l’eau");
        return true;
    }
    const auto& P=H.Plan;
    if(H.Bloque(But) || (H.Fermee && But==P.Ancre)){
        Alerte=TEXT("Chaîne verrouillée · visez la Corne d’Or pour haler");
        return true;
    }
    const bool VisePiste=P.Dans(But,EZone50::Couloir);
    const bool Detour=H.Fermee && P.Dans(But,EZone50::Corne) && !P.Dans(B.CaseIndex,EZone50::Corne);
    if(!VisePiste && !Detour)return false;
    if(H.Passes.Contains(Index) || H.Passes.Num()>=H.Objectif){
        if(P.Dans(But,EZone50::Corne))return false;
        Alerte=TEXT("Traversée déjà comptée");
        return true;
    }
    int Reserves=H.Passes.Num();
    for(const auto& Pair:H.Convoi)
        if(Pair.Key!=Index && Pions[Pair.Key].PV>0 && Pair.Value.Etat!=EEtat50::Libre)++Reserves;
    if(Reserves>=H.Objectif){
        Alerte=TEXT("Les douze places du convoi sont réservées");
        return true;
    }
    auto& Stock53=Camps[0].Stock;
    if(!TraceSentier && (Stock53[1]<120 || Stock53[2]<60)){
        Alerte=TEXT("Rondins et suif · 120 bois et 60 or nécessaires");return true;
    }
    if(!Cap(B,P.Depart,0)){Alerte=TEXT("Rejoignez le Bosphore pour commencer le halage");return true;}
    B.Mur=-1;B.Cible=-1;
    if(!TraceSentier){Stock53[1]-=120;Stock53[2]-=60;TraceSentier=true;}
    H.Convoi.Add(Index,FTransit50{});
    Alerte=TEXT("Cap sur le couloir de Galata");
    return true;
}

bool FEmpire::AvancerHalage50(int Index)
{
    auto& H=Halage50;
    auto* T=H.Convoi.Find(Index);
    if(!T)return false;
    auto& B=Pions[Index];
    const auto& P=H.Plan;
    if(T->Etat==EEtat50::Libre){H.Convoi.Remove(Index);return false;}
    if(T->Etat==EEtat50::Approche){
        if(B.CaseIndex!=P.Depart){
            // Retenir les suivants en rade, pas sur le premier rondin.
            const int Reste=B.Chemin.Num()-B.Prochain;
            if(Reste<=6)for(const auto& Pair:H.Convoi){
                const FPion& Autre=Pions[Pair.Key];
                if(Autre.PV<=0 || Pair.Key==Index)continue;
                if(Pair.Value.SurRails() && Pair.Value.S<2040.)return true;
                if(Pair.Value.Etat==EEtat50::Attente)return true;
                if(Pair.Value.Etat!=EEtat50::Approche)continue;
                const int Dist=Autre.Chemin.Num()-Autre.Prochain;
                if(Dist<Reste || (Dist==Reste && Pair.Key<Index))return true;
            }
            return false;
        }
        T->Etat=EEtat50::Attente;
        B.Chemin.Reset();
    }
    if(T->Etat==EEtat50::Attente){
        for(const auto& Pair:H.Convoi)
            if(Pair.Value.SurRails() && Pions[Pair.Key].PV>0 && Pair.Value.S<2880.)return true;
        T->Etat=EEtat50::Traction;
    }
    T->Avant=T->S;
    // 30 cm par pas (1,5 m/s), contre 72 ou 102 cm en navigation.
    if(Tour<Blocage53)return true;
    if(!Traction53){
        if(Tour%25==0){Alerte=TEXT("Affectez des fantassins au treuil de Galata");H.Signaler(P.Case(84,17-FPlan50::Nord));}
        return true;
    }
    T->S=FMath::Min(P.Abscisses.Last(),T->S+5.*Traction53);
    const FVector V=P.Point(T->S);
    B.Pos=FVector2D(V)/P.Pas;
    B.CaseIndex=FMath::RoundToInt(B.Pos.X)+NX*FMath::RoundToInt(B.Pos.Y);
    if(T->S>=P.Abscisses.Last()-740.)T->Etat=EEtat50::MiseAEau;
    if(T->S<P.Abscisses.Last())return true;
    check(B.CaseIndex==P.Arrivee);
    T->Etat=EEtat50::Libre;
    H.Passes.Add(Index);
    const int N=H.Passes.Num();
    // Disperser les navires à flot pour dégager la cale.
    const int Mouillage=P.Case(44+4*((N-1)%4),30-5*((N-1)/4));
    if(!Cap(B,Mouillage,0))Cap(B,P.Case(52,27),0);
    H.Signaler(N==H.Objectif?P.Case(49,37):P.Arrivee);
    if(N==H.Objectif)H.Fermee=false;
    H.SecteurLibre=N==H.Objectif && H.Breche;
    Alerte=FString::Printf(TEXT("Galata · %d/12 navires%s"),N,
        H.SecteurLibre?TEXT(" · secteur libéré"):N==12?TEXT(" · sapez la muraille maritime"):TEXT(""));
    if(N==1){
        Alerte=TEXT("Alerte Corne d’Or · renforts génois en route");
        UE_LOG(LogTemp,Display,TEXT("SIEGE53 alerte=Corne tour=%d"),Tour);
    }
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 livres=%d/12 unite=%d tour=%d"),N,Index,Tour);
    return true;
}

void FEmpire::BrecheHalage50(int I)
{
    auto& H=Halage50;
    if(H.Breche || I<H.Plan.Case(43,37) || I>H.Plan.Case(79,37) || Exterieurs.Contains(I))return;
    H.Breche=true;
    H.SecteurLibre=H.Passes.Num()==H.Objectif;
    H.Signaler(I);
    Alerte=H.SecteurLibre?TEXT("Corne d’Or · secteur libéré"):TEXT("Muraille maritime sapée · terminez le halage");
}

// Essai autonome, sur copies de la simulation. Les captures n'utilisent aucune pose forcée.
bool FEmpire::TesterHalage50(bool Panorama,int Vue53)
{
    const auto& P=Halage50.Plan;
    const int Id=Pions.IndexOfByPredicate([](const FPion& B){return B.Navire && !B.Camp && B.Modele=="Galere";});
    const int Cible=P.Case(49,37);
    if(Id<0 || !Siege || !MurIntact(Cible) || !MurIntact(P.Ancre) || !Navigable(P.Depart) ||
        !Navigable(P.Arrivee) || !P.Dans(P.Arrivee,EZone50::Corne) || P.Axe.Num()!=193)return false;
    FEmpire Copie=*this;
    const int Porte=P.Case(26,47);
    auto* Canon=Copie.Pions.FindByPredicate([](const FPion& G){return G.Sahi53;});
    if(!Canon || Copie.Murs.FindChecked(Porte).PV!=6000 || Copie.Murs.FindChecked(Porte-5).PV!=4500 ||
        Copie.Murs.FindChecked(Cible).PV!=3200 || Copie.Murs.FindChecked(P.Case(27,44)).PV!=9000)return false;
    Copie.Frapper(*Canon,Porte);
    if(Canon->Horloge!=90 || Copie.Boulets.IsEmpty() || Copie.Boulets.Last().Degats!=1215)return false;
    FPion Azab=FPion{};
    Azab.Force=100;
    Copie.Frapper(Azab,Porte-5);
    Azab.Horloge=0;
    Copie.Frapper(Azab,P.Case(27,44));
    if(Copie.Murs.FindChecked(Porte-5).PV!=4480 || Copie.Murs.FindChecked(P.Case(27,44)).PV!=8985)return false;
    UE_LOG(LogTemp,Display,TEXT("SIEGE53 Saint-Romain=1215 recharge=90 normaux=20/15"));
    auto& Nav=Copie.Pions[Id];
    if(!Copie.Cap(Nav,P.Depart,0) || Copie.Cap(Nav,P.Arrivee,0))return false;
    Copie.Percer(P.Ancre,10000);
    if(!Copie.Halage50.Fermee || !Copie.MurIntact(P.Ancre))return false;
    FEmpire Essai=*this;
    TArray<int> Flotte;
    for(int J=0;J<Pions.Num();++J)if(Pions[J].Navire && !Pions[J].Camp)Flotte.Add(J);
    if(Flotte.Num()!=12)return false;
    // Le premier navire de la série est déjà à la cale.
    Flotte.Swap(0,2);
    Copie.Camps[0].Stock[1]=119;
    Copie.Ordre(Flotte,P.Arrivee);
    if(Copie.TraceSentier || Copie.Halage50.Convoi.Num())return false;
    Essai.Ordre(Flotte,P.Arrivee);
    auto& H=Essai.Halage50;
    if(H.Convoi.Num()!=12)return false;
    if(Essai.Camps[0].Stock[1]!=200 || Essai.Camps[0].Stock[2]!=120)return false;
    FEmpire Perte=Essai;
    Perte.Pas();
    Perte.Pions[Flotte[0]].PV=0;
    Perte.Pas();
    if(Perte.Blocage53<=Perte.Tour || Perte.Halage50.Convoi.Contains(Flotte[0]))return false;
    UE_LOG(LogTemp,Display,TEXT("SIEGE53 chaine=1 cout=120/60 epave=100 traction=%d"),Perte.Traction53);
    bool Huit=false,Incline=false;
    for(int K=0;K<4000 && H.Passes.Num()<12;++K){
        Essai.Pas();
        if((Vue53==1 && Essai.Blocage53>Essai.Tour) || (Vue53==2 && H.Passes.Num()==1)){
            *this=MoveTemp(Essai);return true;
        }
        for(const auto& Tr:H.Convoi)if(Tr.Value.SurRails()){
            FVector V;FRotator Angle;
            if(!H.Pose(Tr.Key,1.,V,Angle) || V.ContainsNaN() || Angle.ContainsNaN() || Tr.Value.S-Tr.Value.Avant>30.001)return false;
            Incline|=FMath::Abs(Angle.Pitch)>3.;
            for(const auto& Autre:H.Convoi)
                if(Autre.Key!=Tr.Key && Autre.Value.SurRails() && FMath::Abs(Tr.Value.S-Autre.Value.S)<2850.)return false;
        }
        if(H.Passes.Num()==8 && !Huit){
            Huit=H.Fermee && !H.SecteurLibre;
            UE_LOG(LogTemp,Display,TEXT("HALAGE50 jalon=8/12 verrou=%d"),H.Fermee);
            if(Panorama && !Vue53){*this=MoveTemp(Essai);return Huit && Incline;}
        }
    }
    if(Vue53)return false;
    if(!Huit || !Incline || H.Fermee || H.Passes.Num()!=12 || H.SecteurLibre || !Essai.Navigable(P.Case(70,23)))return false;
    Essai.Ordre(Flotte,Cible);
    for(int K=0;K<420 && !H.Breche;++K)Essai.Pas();
    if(!H.SecteurLibre || Essai.MurIntact(Cible) || H.Passes.Num()!=12)return false;
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 OK 12/12 pente=1 chaine=0 breche=1 secteur=1"));
    return true;
}
