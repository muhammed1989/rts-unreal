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
    if(H.Bloque(But)){
        if(Cap(B,P.Ancre,B.PorteeMer)){
            H.Convoi.Remove(Index);
            B.Mur=P.Ancre;B.Cible=-1;
            Alerte=TEXT("Chaîne · visez le point d’ancrage sur la muraille");
        }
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
    if(!Cap(B,P.Depart,0)){Alerte=TEXT("Rejoignez le Bosphore pour commencer le halage");return true;}
    B.Mur=-1;B.Cible=-1;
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
    T->S=FMath::Min(P.Abscisses.Last(),T->S+30.);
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
    const int Mouillage=P.Case(48+5*((N-1)%6),N<=6?32:29);
    if(!Cap(B,Mouillage,0))Cap(B,P.Case(62,32),0);
    H.Signaler(N==H.Objectif?P.Case(63,37):P.Arrivee);
    if(N==H.Objectif)H.Fermee=false;
    H.SecteurLibre=N==H.Objectif && H.Breche;
    Alerte=FString::Printf(TEXT("Galata · %d/12 navires%s"),N,
        H.SecteurLibre?TEXT(" · secteur libéré"):N==12?TEXT(" · sapez la muraille maritime"):TEXT(""));
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 livres=%d/12 unite=%d tour=%d"),N,Index,Tour);
    return true;
}

void FEmpire::BrecheHalage50(int I)
{
    auto& H=Halage50;
    if(I==H.Plan.Ancre && H.Fermee){
        H.Fermee=false;
        H.Signaler(I);
        Alerte=TEXT("Ancrage détruit · la chaîne est ouverte");
    }
    if(H.Breche || I<H.Plan.Case(43,37) || I>H.Plan.Case(79,37) || Exterieurs.Contains(I))return;
    H.Breche=true;
    H.SecteurLibre=H.Passes.Num()==H.Objectif;
    H.Signaler(I);
    Alerte=H.SecteurLibre?TEXT("Corne d’Or · secteur libéré"):TEXT("Muraille maritime sapée · terminez le halage");
}

// Essai autonome, sur copies de la simulation. Les captures n'utilisent aucune pose forcée.
bool FEmpire::TesterHalage50(bool Panorama)
{
    const auto& P=Halage50.Plan;
    const int Id=Pions.IndexOfByPredicate([](const FPion& B){return B.Navire && !B.Camp && B.Modele=="Galere";});
    const int Cible=P.Case(63,37);
    if(Id<0 || !Siege || !MurIntact(Cible) || !MurIntact(P.Ancre) || !Navigable(P.Depart) ||
        !Navigable(P.Arrivee) || !P.Dans(P.Arrivee,EZone50::Corne) || P.Axe.Num()!=193)return false;
    FEmpire Copie=*this;
    auto& Nav=Copie.Pions[Id];
    if(!Copie.Cap(Nav,P.Depart,0) || Copie.Cap(Nav,P.Arrivee,0))return false;
    // Un tir sur la chaîne doit cibler son ancrage et rouvrir le passage sans créditer de halage.
    Nav.CaseIndex=P.Case(85,35);Nav.Pos=XYMer(Nav.CaseIndex);
    Copie.Ordre({Id},P.Case(80,34));
    if(Nav.Mur!=P.Ancre)return false;
    for(int K=0;K<190 && Copie.Halage50.Fermee;++K)Copie.Pas();
    if(Copie.Halage50.Fermee || !Copie.Halage50.Passes.IsEmpty() || Copie.Halage50.Breche ||
        !Copie.Cap(Copie.Pions[Id],P.Arrivee,0))return false;
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 passage verrouille puis rouvert par tir sur ancre"));
    FEmpire Essai=*this;
    const FPion Modele=Pions[Id];
    TArray<int> Flotte;
    for(int J=0;J<12;++J){
        FPion B=Modele;
        B.CaseIndex=P.Case(91+J%3*4,17-J/3*4);
        if(!Navigable(B.CaseIndex))return false;
        B.Pos=XYMer(B.CaseIndex);
        Flotte.Add(Essai.Pions.Add(B));
    }
    Essai.Ordre(Flotte,P.Arrivee);
    auto& H=Essai.Halage50;
    if(H.Convoi.Num()!=12)return false;
    Essai.Ordre({Id},P.Arrivee);
    if(H.Convoi.Contains(Id))return false;
    FEmpire Perte=Essai;
    Perte.Pas();
    Perte.Pions[Flotte[0]].PV=0;
    Perte.Ordre({Id},P.Arrivee);
    if(!Perte.Halage50.Convoi.Contains(Id) || !Perte.Halage50.Passes.IsEmpty())return false;
    Perte.Ordre({Id},P.Case(95,10));
    if(Perte.Halage50.Convoi.Contains(Id))return false;
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 limite=12 perte=1 remplacement=1 annulation=1"));
    bool Huit=false,Incline=false;
    for(int K=0;K<2200 && H.Passes.Num()<12;++K){
        Essai.Pas();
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
            if(Panorama){*this=MoveTemp(Essai);return Huit && Incline;}
        }
    }
    if(!Huit || !Incline || H.Fermee || H.Passes.Num()!=12 || H.SecteurLibre || !Essai.Navigable(P.Case(80,33)))return false;
    Essai.Ordre(Flotte,Cible);
    for(int K=0;K<160 && !H.Breche;++K)Essai.Pas();
    if(!H.SecteurLibre || Essai.MurIntact(Cible) || H.Passes.Num()!=12)return false;
    UE_LOG(LogTemp,Display,TEXT("HALAGE50 OK 12/12 pente=1 chaine=0 breche=1 secteur=1"));
    return true;
}
