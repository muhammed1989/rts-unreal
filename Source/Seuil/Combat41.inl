// Regression avec les vraies fiches de cavalerie et de fantassin, sans IA.
bool FEmpire::Duel41()
{
    FEmpire S;
    TArray<int32> Terrain;
    Terrain.Init(0,NombreCases);
    if(!S.Init(0,Terrain,Terrain) || !S.Fiche(9) || !S.Fiche(2))return false;
    const int32 Q=NombreCases/2+Largeur/2;
    const int32 I=S.Creer(0,*S.Fiche(9),Q);
    const int32 J=S.Creer(1,*S.Fiche(2),Q+1);
    if(!S.Pions.IsValidIndex(I) || !S.Pions.IsValidIndex(J))return false;
    auto& A=S.Pions[I];
    auto& B=S.Pions[J];
    A.Cible=J;
    B.Cible=I;
    const int32 Initial=B.PV;
    B.Pos.X+=0.75;
    S.Agir(I);
    if(A.Feu>=0 || B.PV!=Initial || !S.OnCombatHit.IsEmpty())return false;
    B.Pos=Position(Q+1);
    int32 Coups=0;
    for(int32 T=1;T<=200 && A.PV && B.PV;++T){
        S.Tour=T;
        S.OnCombatHit.Reset();
        const int32 Avant=A.PV+B.PV;
        S.Agir(I);
        S.Agir(J);
        int32 Total=0;
        for(const auto& H:S.OnCombatHit){
            if(H.Avant<=H.Apres || H.Apres<0 || H.Tour!=T)return false;
            Total+=H.Avant-H.Apres;
            ++Coups;
            UE_LOG(LogTemp,Display,TEXT("OnCombatHit(%s, %.2f %.2f) tour=%d PV=%d->%d"),*H.Type,H.Location.X,H.Location.Y,H.Tour,H.Avant,H.Apres);
        }
        if(Total!=Avant-A.PV-B.PV)return false;
    }
    if(!Coups || (A.PV==0)==(B.PV==0))return false;
    S.OnCombatHit.Reset();
    S.Agir(I);
    S.Agir(J);
    if(!S.OnCombatHit.IsEmpty())return false;
    UE_LOG(LogTemp,Display,TEXT("COMBAT41 duel OK coups=%d cavalier=%d fantassin=%d hors_portee=0 apres_mort=0"),Coups,A.PV,B.PV);
    return true;
}
