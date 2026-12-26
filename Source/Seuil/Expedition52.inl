// Les plages sont calculées sur la carte, sans inclure les marges du salon.
// Refuge/Abri30, la file du chantier et la route en mer sont ceux du joueur.
int FEmpire::Embarcadere52(int N,int Origine) const
{
    const int Mer=Pions[N].CaseIndex;
    int Choix=-1,Score=MAX_int32;
    for(int Y=-3;Y<=3;++Y)for(int X=-3;X<=3;++X){
        const int Q=Mer+X+Y*Largeur;
        if(!Valide(Q) || EcartCentre(Mer,Q)>3 || Rives52[Q]!=Rives52[Origine] || Bloquee(Q))continue;
        int Note=Distance(Origine,Q);
        if(Note<Score){Choix=Q;Score=Note;}
    }
    return Choix;
}

void FEmpire::Debarquer52(int N,int Plage)
{
    for(auto& P:Pions)if(P.Abri30==N){
        P.Abri30=-1;P.CaseIndex=Plage;P.Pos=Position(Plage);P.Chemin.Reset();
        P.Prochain=0;P.Destination=Plage;
    }
}

bool FEmpire::Expedition52(int Camp,int But)
{
    if(But<0)return false;
    auto& Etat=Camps[Camp];
    const int Base=Pions[Etat.Centre].CaseIndex, Cible=Pions[But].CaseIndex;
    if(Rives52[Base]==Rives52[Cible])return false;
    if(Etat.Age<2 || Pions[Etat.Centre].PV<=0)return true;
    int Port=-1,N=-1;
    for(int I=0;I<Pions.Num();++I){
        auto& P=Pions[I];
        if(P.Camp!=Camp || P.PV<=0)continue;
        if(P.Modele=="ChantierNaval" && Rives52[P.CaseIndex]==Rives52[Base])Port=P.CaseIndex;
        if(P.Navire && P.Role30=="Transport")N=I;
    }
    auto Plage=[&](int Q,int Vers,bool Quai){
        int Choix=-1,Score=MAX_int32;
        for(int I:Plages52){
            if(Rives52[Q]!=Rives52[I] || Sol[I]!=0)continue;
            const int Note=Distance(I,Q)*2+Distance(I,Vers);
            if(Note>=Score || Bloquee(I) || (Quai && !EspaceLibre(I,13)))continue;
            Choix=I;Score=Note;
        }
        return Choix;
    };
    if(Port<0 && Etat.Files[0].IsEmpty()){
        const int I=Plage(Base,Cible,true);
        if(I>=0)Planifier(Camp,13,I);
    }
    if(N<0 && Port>=0 && Etat.Files[3].IsEmpty() && Cale(Port,true)>=0)Planifier(Camp,15,Port);

    int Effectif=0;
    for(auto& P:Pions){
        if(P.Camp!=Camp || P.PV<=0 || P.Ouvrier || P.Batiment || P.Navire || P.Eclaireur || P.Force<=0)continue;
        if(P.Abri30>=0){if(P.Abri30==N)++Effectif;continue;}
        if(Rives52[P.CaseIndex]==Rives52[Cible] && P.Cible<0){
            P.Cible=But;Bouger(P,Cible);
        }
    }
    if(N<0)return true;
    auto& Nav=Pions[N];
    if(Nav.Chemin.IsValidIndex(Nav.Prochain))return true;
    if(Effectif>0){
        const int I=Plage(Cible,Base,false);
        if(I<0)return true;
        if(Distance(Nav.CaseIndex,I)<=2){
            Debarquer52(N,I);
            if(Port>=0)Cap(Nav,Port,1);
            return true;
        }
        if(Effectif>=FMath::Min(3,Nav.Places) || Tour>2600){
            if(Cap(Nav,I,1)){
                for(auto& P:Pions)if(P.Refuge==N)P.Refuge=-1;
                return true;
            }
        }
    }
    if(Port<0)return true;
    if(Distance(Nav.CaseIndex,Port)>1){Cap(Nav,Port,1);return true;}
    for(auto& P:Pions){
        if(P.PV<=0 || P.Camp!=Camp || P.Navire || P.Batiment || P.Ouvrier || P.Eclaireur ||
           P.Force<=0 || P.Abri30>=0 || P.Cible>=0 || Rives52[P.CaseIndex]!=Rives52[Base])continue;
        if(P.Refuge==N && P.Chemin.IsValidIndex(P.Prochain))continue;
        const int Q=Embarcadere52(N,P.CaseIndex);
        if(Q>=0){P.Mur=-1;P.Refuge=N;Bouger(P,Q);}
    }
    return true;
}
