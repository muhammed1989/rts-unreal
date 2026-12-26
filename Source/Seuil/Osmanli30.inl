TArray<int32> FEmpire::Options30(const TArray<int32>& Selection,bool Construction) const
{
    TArray<int32> Liste;
    for(int A=0;A<Actions.Num();++A){
        auto* R=Fiche(A);
        if(!R)continue;
        if(Construction){if(R->Planche)Liste.Add(A);continue;}
        if(R->Planche || R->Requis.IsEmpty())continue;
        for(int I:Selection)if(Pions.IsValidIndex(I)){
            const auto& P=Pions[I];
            if(P.PV<=0 || P.Camp || !P.Batiment)continue;
            if(P.Modele==R->Requis || (P.Modele=="Keep" && R->Genre=="Unite" && (R->Requis=="Barracks" || R->Requis=="Stable" || R->Requis=="Archery"))){Liste.Add(A);break;}
        }
    }
    Liste.Sort([this](int X,int Y){return Fiche(X)->Planche<Fiche(Y)->Planche;});
    return Liste;
}
void FEmpire::Rallier30(int32 I,int32 Q){
    if(Pions.IsValidIndex(I) && !Pions[I].Camp && Pions[I].Batiment && Valide(Q))Pions[I].Point30=Q;
}
void FEmpire::Abriter30(const TArray<int32>& Selection,int32 Index){
    if(!Pions.IsValidIndex(Index))return;
    auto& B=Pions[Index];
    if(B.Modele=="Hall")B.Places=Osman.FindChecked(TEXT("Defense40")).Places;
    if(!B.Places || B.Camp || B.PV<=0)return;
    for(int I:Selection)if(Pions.IsValidIndex(I)){
        auto& P=Pions[I];
        if(P.Camp || P.Navire || P.Batiment || P.PV<=0 || P.Abri30>=0 || (B.Modele=="Hall"&&!P.Ouvrier) || (B.Planche==15&&(P.Modele=="Rider"||P.PorteeMur()>1)))continue;
        if(B.Navire && !Rives52.IsEmpty()){
            const int Q=Embarcadere52(Index,P.CaseIndex);
            if(Q<0){Alerte=TEXT("Approchez le transport de votre rive");continue;}
            P.Mur=-1;P.Refuge=Index;P.Cible=P.Ressource=-1;P.Retour=false;
            Bouger(P,Q);continue;
        }
        P.Mur=-1;P.Refuge=Index;P.Cible=P.Ressource=-1;P.Retour=false;
        Bouger(P,B.Modele=="Hall"?B.CaseIndex:TrouverPlace(B.CaseIndex,3));
    }
}
void FEmpire::Sortir30(int32 Index){
    if(Index<0 || !Pions.IsValidIndex(Index))return;
    for(auto& P:Pions)if(P.Abri30==Index||P.Refuge==Index){
        P.Refuge=P.Abri30=-1;
        if(Valide(Pions[Index].Point30))Bouger(P,Pions[Index].Point30);
    }
}
void FEmpire::Activite30(int I){
    auto& P=Pions[I];auto& C=Camps[P.Camp];
    if(P.Abri30>=0){
        auto& Abri=Pions[P.Abri30];
        if(Abri.PV<=0){if(Abri.Navire)P.PV=0;P.Abri30=-1;}
        else if(Abri.Navire){P.Pos=Abri.Pos;P.CaseIndex=Abri.CaseIndex;}
    }
    if(P.Refuge>=0 && EcartCentre(P.CaseIndex,Pions[P.Refuge].CaseIndex)<=3){
        if(Pions[P.Refuge].PV>0 && Algo::CountIf(Pions,[&](const FPion& U){return U.PV>0 && U.Abri30==P.Refuge;})<Pions[P.Refuge].Places){
            P.Abri30=P.Refuge;P.Chemin.Reset();
        }
        P.Refuge=-1;
    }
    if(P.Soin && Tour%5==0)for(auto& U:Pions)if(U.Camp==P.Camp && !U.Navire && !U.Batiment && U.PV>0 && Distance(U.CaseIndex,P.CaseIndex)<=P.Rayon)
        U.PV=FMath::Min(U.MaxPV,U.PV+P.Soin*(100+C.Bonus.FindRef("Fondation"))/100);
    if(P.Role30=="Peche" && Tour%25==0){
        int Quai=-1,D=MAX_int32;
        for(auto& B:Pions)if(B.PV>0 && B.Camp==P.Camp && B.Modele=="ChantierNaval" && Distance(B.CaseIndex,P.CaseIndex)<D){
            Quai=B.CaseIndex;D=Distance(Quai,P.CaseIndex);
        }
        P.Charge+=P.Gain30*(100+C.Bonus.FindRef("Filet"))/100;
        if(Quai>=0 && D<=4){C.Stock[0]+=P.Charge;P.Charge=0;}
        else if(Quai>=0 && P.Charge>=P.Gain30*3 && !P.Chemin.IsValidIndex(P.Prochain))Cap(P,Quai,4);
    }
    if(P.Role30=="Caravane" && Tour%5==0 && !P.Chemin.IsValidIndex(P.Prochain)){
        int But=-1,D=0;
        for(const auto& B:Pions)if(B.PV>0 && B.Camp==P.Camp && B.Modele=="Bazaar" && Distance(B.CaseIndex,P.CaseIndex)>D){But=B.CaseIndex;D=Distance(But,P.CaseIndex);}
        if(D>4){
            if(Valide(P.Impact) && Distance(P.Impact,P.CaseIndex)<=3)C.Stock[2]+=P.Gain30*(100+C.Bonus.FindRef("Commerce"))/100;
            P.Impact=But;Bouger(P,TrouverPlace(But,3));
        }
    }
}

int FEmpire::Expo30(int Numero,int Epoque){
    Camps[0].Age=Epoque;
    int Orig=Pions[0].CaseIndex+Largeur*10;
    for(int A=0;A<Actions.Num();++A)if(auto* R=Fiche(A);R && R->Planche==Numero){
        int I=Creer(0,*R,Orig);MajInterface();return I;
    }
    return 0;
}
bool FEmpire::Test30(){
    if(FParse::Param(FCommandLine::Get(),TEXT("Combat41")) && !Duel41())return false;
    FEmpire S;TArray<int> T;T.Init(0,NombreCases);
    if(!S.Init(0,T,T))return false;
    {
        FEmpire Raid;if(!Raid.Init(0,T,T))return false;
        const int Base=Raid.Pions[0].CaseIndex;
        const int Att=Raid.Creer(1,*Raid.Fiche(9),Base+7*Largeur);
        auto& Cavalier=Raid.Pions[Att];Cavalier.Cible=0;
        Raid.Bouger(Cavalier,Base);
        if(!Cavalier.Chemin.Num() || EcartCentre(Cavalier.Chemin.Last(),Base)!=3)return false;
        Raid.Abriter30({1,2,3,4},0);
        for(int I=1;I<=4;++I){Raid.Agir(I);if(Raid.Pions[I].Abri30!=0)return false;}
        for(int I=0;I<55 && Cavalier.PV;++I){
            Raid.Agir(Att);Raid.Agir(0);
            if(EcartCentre(Cavalier.CaseIndex,Base)<3)return false;
        }
        if(Cavalier.PV || Raid.Pions[0].PV==Raid.Pions[0].MaxPV)return false;
        Raid.Sortir30(0);Raid.Agir(0);
        if(Raid.Pions[0].Force || Raid.Pions[1].Abri30>=0)return false;
        const int Canon=Raid.Creer(1,*Raid.Fiche(10),Base+11);
        const int Garde=Raid.Creer(0,*Raid.Fiche(2),Base+12);
        Raid.Pions[Canon].Cible=Garde;
        Raid.Agir(Canon);if(Raid.Boulets.Num())return false;
        Raid.Pions[Garde].CaseIndex=Base+15;Raid.Pions[Garde].Pos=Position(Base+15);
        Raid.Agir(Canon);if(Raid.Boulets.Num()!=1)return false;
        Raid.Pions[Att].PV=100;Raid.Pions[Att].CaseIndex=Base+Largeur;
        Raid.Pions[Att].Pos=Position(Base+Largeur);
        const int Fusil=Raid.Creer(0,*Raid.Fiche(8),Base+5*Largeur);
        Raid.Ordre({Fusil},Base+Largeur);
        Raid.Agir(Fusil);
        if(Raid.Pions[Fusil].Cible!=Att || !Raid.Pions[Fusil].Fusil || Raid.Pions[Att].PV>=100)return false;
        UE_LOG(LogTemp,Display,TEXT("RAID40 garnison=4 cavalier=0 cour=libre tir_proche=0 tir_loin=1 cible_cour=1"));
    }
    auto& C=S.Camps[0];C.Stock.Init(99999,4);
    int Nb=0,U=0;
    for(int E=1;E<=4;++E){
        for(int A=1;A<70;++A){
            auto* R=S.Fiche(A);
            if(!R||!R->Planche)continue;
            if(R->Age>E && S.Blocage(0,*R).IsEmpty())return false;
            if(R->Age!=E)continue;
            if(A==26 && E==2){
                if(S.Compter(0,TEXT("Lumber"))!=1 || !S.Pions.ContainsByPredicate([R](const FPion& B){return B.Modele=="Lumber" && B.Nom==R->Nom;}))return false;
                continue;
            }
            int Q=(30+Nb/5*10)*Largeur+40+Nb%5*10;
            if(A==13){
                if(S.Planifier(0,A,Q))return false;
                for(int J=1;J<=9;++J)S.Sol[Q+J]=1;
            }
            int StockBois=C.Stock[1];
            S.Pions[1].CaseIndex=Q+2*Largeur;S.Pions[1].Pos=Position(Q+2*Largeur);
            if(!S.Commander(A,Q,{1})){UE_LOG(LogTemp,Error,TEXT("OS30 construction %d %s"),A,*S.Alerte);return false;}
            for(int J=0;J<R->Temps+2;++J)S.Produire(0);
            if(S.Pions.Last().Modele!=R->Modele||S.Pions.Last().PV!=R->PV||C.Stock[1]!=StockBois-R->Bois)return false;
            ++Nb;
        }
        if(E<4){
            if(!S.Planifier(0,0,S.Pions[0].CaseIndex))return false;
            while(C.Files[2].Num())S.Produire(0);
            if(C.Age!=E+1)return false;
        }
    }
    for(int A=1;A<70;++A)if(auto* R=S.Fiche(A);R && (R->Genre=="Unite"||R->Genre=="Navire")){
        const auto* B=S.Pions.FindByPredicate([R](const FPion& P){return P.Modele==R->Requis && !P.Camp;});
        if(!B||!S.Planifier(0,A,B->CaseIndex))return false;
        for(int J=0;J<R->Temps+2;++J)S.Produire(0);
        if(S.Pions.Last().Nom!=R->Nom){UE_LOG(LogTemp,Error,TEXT("OS30 unité %d"),A);return false;}
        S.Pions.Last().PV=0;++U;
    }
    const int TourGuet=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Planche==15;});
    const int TourCanon=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Planche==17;});
    int Soldat=S.Creer(0,*S.Fiche(2),S.Pions[TourGuet].CaseIndex+2);
    S.Abriter30({Soldat},TourGuet);S.Agir(Soldat);
    if(S.Pions[Soldat].Abri30!=TourGuet)return false;
    S.Sortir30(TourGuet);if(S.Pions[Soldat].Abri30!=-1)return false;
    const int CibleA=S.Creer(1,*S.Fiche(2),S.Pions[TourCanon].CaseIndex+4);
    const int CibleB=S.Creer(1,*S.Fiche(2),S.Pions[TourCanon].CaseIndex+5);
    S.Agir(TourCanon);
    if(S.Pions[CibleA].PV>=S.Pions[CibleA].MaxPV || S.Pions[CibleB].PV>=S.Pions[CibleB].MaxPV)return false;
    const int QTour=S.Pions[TourGuet].CaseIndex;
    if(!S.Bloquee(QTour))return false;
    S.Pions[TourGuet].PV=0;
    if(S.Bloquee(QTour))return false;
    S.Pions[TourGuet].PV=S.Pions[TourGuet].MaxPV;
    UE_LOG(LogTemp,Display,TEXT("OS30 garnison=1 zone=1 liberation=1"));
    S.Pions[CibleA].PV=S.Pions[CibleB].PV=0;
    int Recherches=0;
    for(int A=42;A<70;++A){
        auto* R=S.Fiche(A);
        const auto* B=S.Pions.FindByPredicate([R](const FPion& P){return P.Modele==R->Requis && !P.Camp;});
        if(!B || !S.Planifier(0,A,B->CaseIndex))return false;
        while(C.Files[2].Num())S.Produire(0);
        if((A<64||A>66) && C.Bonus.FindRef(R->Effet)!=R->Bonus)return false;
        ++Recherches;
    }
    const int Mosquee=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Planche==7;});
    S.Pions[1].PV=30;S.Pions[1].CaseIndex=S.Pions[Mosquee].CaseIndex+1;S.Activite30(Mosquee);
    if(S.Pions[1].PV<=30)return false;
    const int Marche=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Planche==10;});
    const int Depart=S.Pions[Marche].CaseIndex;
    S.Creer(0,*S.Fiche(6),Depart+7);
    int Marchand=S.Creer(0,*S.Fiche(37),Depart+1);
    int Avant=C.Stock[2];
    for(int J=0;J<180;++J){S.Tour=J;S.Agir(Marchand);}
    if(C.Stock[2]<=Avant){UE_LOG(LogTemp,Error,TEXT("OS30 caravane bloquée"));return false;}
    UE_LOG(LogTemp,Display,TEXT("OS30 recherches=%d soin=1 commerce=1"),Recherches);
    UE_LOG(LogTemp,Display,TEXT("OS30 batiments=%d unites=%d age=%d"),Nb,U,C.Age);
    if(Nb!=17 || U!=22)return false;
    const int Nombre=Peuples().Num();
    for(int Civ=0;Civ<Nombre;++Civ){
        FEmpire Mode;
        if(!Mode.Init(Civ,T,T))return false;
        int Offres=0;
        for(int I=0;I<Mode.Actions.Num();++I){
            const auto* Plan=Mode.Fiche(I);
            if(Plan && Plan->Genre=="Batiment" && Plan->Age==1)++Offres;
        }
        if(Offres!=5 || Mode.Fiche(17)->Age!=2 || Mode.Fiche(7)->Age!=3)return false;
        for(int Type=0;Type<4;++Type){
            FEmpire D=Mode;
            const int Q=54*Largeur+45,Source=Q-6;
            D.Sol[Source]=Type==0?5:Type==1?4:Type+4;
            D.Reserve[Source]=100;
            const int Plan=Type==0?16:Type==1?26:27;
            D.Creer(0,*D.Fiche(Plan),Q);
            FPion& V=D.Pions[1];V.CaseIndex=Source+1;V.Pos=Position(V.CaseIndex);
            D.Ordre({1},Source);
            const int Debut=D.Camps[0].Stock[Type];
            for(int Tps=0;Tps<100 && D.Camps[0].Stock[Type]==Debut;++Tps)D.Agir(1);
            if(D.Camps[0].Stock[Type]<=Debut || V.CaseIndex!=Q-3){
                UE_LOG(LogTemp,Error,TEXT("DEPOT37 civ=%d type=%d position=%d"),Civ,Type,V.CaseIndex-Q);return false;
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("DEPOT37 peuples=%d livraisons=%d age1=5"),Nombre,Nombre*4);
    return Nombre>=8;
}
void FEmpire::Charge30(){
    Camps[0].Age=4;
    int Liste[]={4,4,4,4,5,6,7,12,16,17,22,23,24,25,26,27,28,29};
    for(int I=0;I<199;++I)Creer(0,*Fiche(Liste[I%UE_ARRAY_COUNT(Liste)]),(42+(I/20)*5)*Largeur+28+(I%20)*5);
    MajInterface();
}
bool FEmpire::TestIA30(){
    FEmpire S;TArray<int> T;T.Init(0,NombreCases);
    const int O=FPaysage::BaseEst.Y*Largeur+FPaysage::BaseEst.X;
    for(int D=0;D<4;++D)for(int J=0;J<10;++J){
        int Q=O+((D%2)?1:-1)*(6+J)+((D>1)?1:-1)*5*Largeur;
        T[Q]=4+D;
    }
    for(int J=10;J<26;++J)for(int X=-14;X<14;++X)T[O+J*Largeur+X]=1;
    TArray<int> H;H.Init(0,NombreCases);
    FPartieSolo Duel;Duel.Rival=0;
    if(!S.Init(2,T,H,false,Duel))return false;
    S.Marches=false;
    for(int J=0;J<6200 && S.Fin<0;++J){
        S.Pas();
        if(J%1000==999)UE_LOG(LogTemp,Display,TEXT("OS30 IA t=%d age=%d stock=%d/%d/%d/%d pop=%d"),J,S.Camps[1].Age,S.Camps[1].Stock[0],S.Camps[1].Stock[1],S.Camps[1].Stock[2],S.Camps[1].Stock[3],S.Population(1));
        if(S.Camps[1].Age==4 && S.Compter(1,"Arsenal") && S.Compter(1,"ChantierNaval"))break;
    }
    UE_LOG(LogTemp,Display,TEXT("OS30 IA age=%d caserne=%d port=%d arsenal=%d armée=%d"),S.Camps[1].Age,S.Compter(1,"Barracks"),S.Compter(1,"ChantierNaval"),S.Compter(1,"Arsenal"),S.Population(1)-S.Compter(1,"Worker"));
    return S.Camps[1].Age>=3 && S.Compter(1,"Barracks") && S.Population(1)>S.Compter(1,"Worker")+1;
}
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOsmanIA,"Seuil.Osmanli.Strategie",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOsmanIA::RunTest(const FString&){return TestTrue(TEXT("IA ottomane"),FEmpire::TestIA30());}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOsmanTest,"Seuil.Osmanli.ConstructionProduction",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FOsmanTest::RunTest(const FString&){return TestTrue(TEXT("17 édifices et quatre âges"),FEmpire::Test30());}
#endif


