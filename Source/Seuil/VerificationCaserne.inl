// Essai autonome demandé par -EssaiRTS -Agent3. Aucun changement dans la partie affichée.
namespace
{
bool VerifierCaserne(int32 Civ)
{
    FEmpire S;
    auto Echec=[&](const TCHAR* Etape){
        UE_LOG(LogTemp,Error,TEXT("AGENT3_CASERNE civ=%d echec=%s tour=%d message=%s"),Civ,Etape,S.Temps(),*S.Alerte);
        return false;
    };
    TArray<int32> Terrain;
    Terrain.Init(0,FPaysage::Surface);
    if(!S.Init(Civ,Terrain,Terrain) || !S.Pions.IsValidIndex(1))return Echec(TEXT("initialisation"));
    const auto Peuples=FEmpire::Identites();
    if(!Peuples.IsValidIndex(Civ))return Echec(TEXT("peuple"));
    const auto& P=Peuples[Civ];
    const bool Ottoman=Civ==0;
    if(P.Faiblesse.IsEmpty() || P.BonusOr!=(Ottoman?25:0) || P.BonusCavalerie!=(Ottoman?0:20) ||
       P.Speciale!=(Ottoman?TEXT("Janissaire"):TEXT("ChevalierRoyal")))return Echec(TEXT("fiche"));
    const auto* B=S.Fiche(5);
    const auto* U=S.Fiche(2);
    const int Bois=Ottoman?150:110, Vie=Ottoman?1200:410, Arme=Ottoman?20:25;
    if(!B || !U || B->Modele!="Barracks" || U->Requis!=B->Modele || B->Age!=1 ||
       B->Temps!=(Ottoman?90:85) || U->Temps!=(Ottoman?45:55) ||
       U->Nom!=(Ottoman?TEXT("Yaya"):TEXT("Épéiste")))return Echec(TEXT("regles"));
    const int L=FPaysage::Largeur, Q=30*L+40;
    S.Pions[1].CaseIndex=Q+2*L;
    S.Pions[1].Pos=FVector2D(40,32);
    auto Attendu=S.Stock;
    if(S.Commander(2,Q) || S.Stock!=Attendu || !S.Recrues().IsEmpty())return Echec(TEXT("prerequis"));
    Attendu[1]-=Bois;
    if(!S.Commander(5,Q,{1}) || S.Stock!=Attendu || S.FileActive(0).Num()!=1)return Echec(TEXT("debit"));
    // Une seconde parcelle libre, mais plus assez de bois.
    if(S.Commander(5,Q+10,{2}) || S.Stock!=Attendu || S.FileActive(0).Num()!=1)return Echec(TEXT("fonds"));
    for(int I=0;I<B->Temps;++I)S.Pas(false);
    const int Bat=S.Pions.IndexOfByPredicate([Q](const FPion& X){
        return !X.Camp && X.Batiment && X.Modele=="Barracks" && X.CaseIndex==Q;
    });
    if(Bat<0 || !S.FileActive(0).IsEmpty() || S.Pions[Bat].PV!=Vie || S.Pions[Bat].MaxPV!=Vie ||
       S.Stock!=Attendu)return Echec(TEXT("livraison"));
    Attendu[0]-=50;
    Attendu[1]-=Arme;
    if(!S.Commander(2,Q,{Bat}) || S.Stock!=Attendu || S.Recrues().Num()!=1 ||
       S.Recrues()[0].CaseIndex!=Q)return Echec(TEXT("recrutement"));
    auto CompterRecrues=[&](){
        int N=0;
        for(const auto& X:S.Pions)if(!X.Camp && X.Nom==U->Nom && X.PV==120 && X.MaxPV==120)++N;
        return N;
    };
    for(int I=1;I<U->Temps;++I)S.Pas(false);
    if(CompterRecrues()!=0)return Echec(TEXT("production anticipee"));
    S.Pas(false);
    if(CompterRecrues()!=1 || !S.Recrues().IsEmpty() || S.Stock!=Attendu)return Echec(TEXT("production"));
    UE_LOG(LogTemp,Display,TEXT("AGENT3_CASERNE OK %s bois=%d pv=%d tours=%d unite=%s vivres=50 bois=%d tours=%d pv=120 refus=2 bonus=%s"),
           *P.Nom,Bois,Vie,B->Temps,*U->Nom,Arme,U->Temps,*P.Bonus);
    return true;
}
}
