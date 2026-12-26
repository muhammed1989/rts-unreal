// The file contains only match state. Rules and scenery come from the installed game.
bool FEmpire::EtatSolo(FArchive& Ar)
{
    auto Nombre=[&](auto& Liste,int Limite){
        int N=Liste.Num();
        Ar<<N;
        if(Ar.IsError() || N<0 || N>Limite)return false;
        if(Ar.IsLoading())Liste.SetNum(N);
        return true;
    };
    Ar<<Tour<<Marches<<Ralliement<<DernierRalliement<<Renforts<<Champs30<<Sol<<Reserve<<Pontons;
    if(Ar.IsError() || Sol.Num()!=NombreCases || Reserve.Num()!=NombreCases)return false;
    for(int& Score:Points)Ar<<Score;
    for(int C=0;C<NbCamps;++C){
        auto& Etat=Camps[C];
        Ar<<Etat.Age<<Etat.Foire<<Etat.Centre<<Etat.Acier<<Etat.Stock<<Etat.Bonus;
        if(Etat.Age<1 || Etat.Age>4 || Etat.Stock.Num()!=4)return false;
        for(auto& File:Etat.Files){
            if(!Nombre(File,4096))return false;
            for(auto& T:File){
                Ar<<T.Action<<T.CaseIndex<<T.Temps<<T.Ouvrier<<T.Poste<<T.SurPlace;
                if(!Regle(T.Action,C))return false;
            }
        }
    }
    if(!Nombre(Pions,100000))return false;
    for(auto& P:Pions){
        Ar<<P.Planche<<P.Point30<<P.Abri30<<P.Places<<P.Refuge<<P.Rayon<<P.Zone<<P.Soin
          <<P.Role30<<P.Gain30<<P.Contre<<P.Navire<<P.Guetteur<<P.Mur<<P.Impact<<P.Feu
          <<P.PorteeMer<<P.Cadence<<P.Camp<<P.PV<<P.MaxPV<<P.CaseIndex<<P.Modele<<P.Nom
          <<P.Fusil<<P.RangMonte<<P.Batiment<<P.Ouvrier<<P.Eclaireur<<P.Pos<<P.Force
          <<P.Destination<<P.Horloge<<P.Cible<<P.Metier<<P.Charge<<P.TypeCharge<<P.Ressource
          <<P.Retour<<P.Viande<<P.Chemin<<P.Prochain;
        if(Ar.IsError() || P.Camp<0 || P.Camp>=NbCamps || !Valide(P.CaseIndex) || P.Pos.ContainsNaN())return false;
        P.Allie=P.Camp && !Equipe(P.Camp);
    }
    for(int C=0;C<NbCamps;++C)if(!Pions.IsValidIndex(Camps[C].Centre))return false;
    Ar<<Moutons;
    if(!Nombre(Brebis,10000) || Moutons.Num()!=Brebis.Num())return false;
    for(auto& B:Brebis)Ar<<B.Camp<<B.Berger<<B.But<<B.Pas<<B.Attente<<B.Fond<<B.Sol<<B.Route;
    if(!Nombre(Boulets,10000))return false;
    for(auto& B:Boulets)Ar<<B.Origine<<B.But<<B.Cible<<B.Mur<<B.Degats<<B.Depart<<B.Pierre;
    if(Ar.IsLoading() && !Ar.IsError())MajInterface();
    return !Ar.IsError();
}
