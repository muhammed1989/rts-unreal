#include "Regles.h"
#include "Paysage.h"
#include "Algo/Count.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    const int32& Largeur = FPaysage::Largeur;
    const int32& HauteurGrille = FPaysage::Profondeur;
    const int32& NombreCases = FPaysage::Surface;
    const TCHAR* Ressources[] = {TEXT("vivres"), TEXT("bois"), TEXT("or"), TEXT("pierre")};
    const TCHAR* Ages[] = {TEXT("Village"), TEXT("Bourgs"), TEXT("Forteresses"), TEXT("Empires")};

    bool Valide(int32 Index)
    {
        return Index >= 0 && Index < NombreCases;
    }

    FVector2D Position(int32 Index)
    {
        return FVector2D(Index % Largeur, Index / Largeur);
    }

    int32 Distance(int32 A, int32 B)
    {
        return FMath::Abs(A % Largeur - B % Largeur) + FMath::Abs(A / Largeur - B / Largeur);
    }

    int EcartCentre(int Q,int Centre)
    {
        return FMath::Max(FMath::Abs(Q%Largeur-Centre%Largeur),FMath::Abs(Q/Largeur-Centre/Largeur));
    }

    int32 Cout(const FRegleEmpire& Donnee, int32 Index)
    {
        const int32 Couts[] = {Donnee.Vivres, Donnee.Bois, Donnee.Or, Donnee.Pierre};
        return Couts[Index];
    }

    int32 Ressource(int32 Terrain)
    {
        switch (Terrain)
        {
        case 4: return 1;
        case 5: return 0;
        case 6: return 2;
        case 7: return 3;
        default: return INDEX_NONE;
        }
    }

    TArray<FPeupleEmpire> ChargerPeuples()
    {
        FString Csv;
        if (!FFileHelper::LoadFileToString(Csv, *(FPaths::ProjectContentDir() / TEXT("Rules/Peuples.csv"))))
            return {};

        FString Nations;
        if(!FFileHelper::LoadFileToString(Nations,*(FPaths::ProjectContentDir()/TEXT("Osmanli/Nations37.csv"))))return {};
        Csv=Csv.TrimEnd()+TEXT("\n")+Nations;
        UDataTable* Table = NewObject<UDataTable>();
        Table->RowStruct = FPeupleEmpire::StaticStruct();
        if (!Table->CreateTableFromCSVString(Csv).IsEmpty()) return {};

        TArray<FPeupleEmpire> Liste;
        Table->ForeachRow<FPeupleEmpire>(TEXT("Peuples"), [&Liste](const FName&, const FPeupleEmpire& Peuple)
        {
            Liste.Add(Peuple);
        });
        Liste.Sort([](const FPeupleEmpire& A, const FPeupleEmpire& B)
        {
            return A.Ordre < B.Ordre;
        });
        for (int32 Index = 0; Index < Liste.Num(); ++Index)
        {
            if (Liste[Index].Ordre != Index || Liste[Index].Nom.IsEmpty()) return {};
        }
        return Liste;
    }

    int32 TypeFile(const FRegleEmpire& Donnee)
    {
        if (Donnee.Genre == TEXT("Batiment")) return 0;
        if (Donnee.Genre == TEXT("Navire")) return 3;
        if (Donnee.Genre == TEXT("Unite")) return 1;
        return 2;
    }
}

const TArray<FName>& FEmpire::Commandes()
{
    static const TArray<FName> Liste = {
        TEXT("Age2"), TEXT("Worker"), TEXT("Guard"), TEXT("Foire"), TEXT("House"),
        TEXT("Barracks"), TEXT("Bazaar"), TEXT("Keep"), TEXT("Janissaire"), TEXT("Rider"),
        TEXT("Cannon"), TEXT("Acier"), TEXT("Monument"), TEXT("ChantierNaval"), TEXT("Galere"), TEXT("Felouque"), TEXT("Moulin"), TEXT("Stable"), TEXT("Catapult"), TEXT("Falconet"), TEXT("Lancer"), TEXT("Cuirassier")
    };
    return Liste;
}

TArray<FPeupleEmpire> FEmpire::Identites(){return ChargerPeuples();}

TArray<FString> FEmpire::Peuples()
{
    static const TArray<FString> Noms = []
    {
        TArray<FString> Liste;
        for (const FPeupleEmpire& Peuple : ChargerPeuples()) Liste.Add(Peuple.Nom);
        return Liste;
    }();
    return Noms;
}

bool FEmpire::Init(int32 Civ, const TArray<int32>& InSol, const TArray<int32>& InHauteur, bool Campagne, FPartieSolo Options)
{
    *this = FEmpire{};
    if (InSol.Num() != NombreCases || InHauteur.Num() != NombreCases)
    {
        Alerte = TEXT("Grille invalide");
        return false;
    }

    FString Csv;
    if (!FFileHelper::LoadFileToString(Csv, *(FPaths::ProjectContentDir() / TEXT("Rules/Empire.csv"))))
    {
        Alerte = TEXT("Règles des peuples introuvables");
        return false;
    }

    UDataTable* Table = NewObject<UDataTable>();
    Table->RowStruct = FRegleEmpire::StaticStruct();
    FString Unites;
    if(!FFileHelper::LoadFileToString(Unites,*(FPaths::ProjectContentDir()/TEXT("Osmanli/Unites37.csv"))))return false;
    Csv=Csv.TrimEnd()+TEXT("\n")+Unites;
    Table->bIgnoreMissingFields=true;
    const TArray<FString> Erreurs = Table->CreateTableFromCSVString(Csv);
    if (!Erreurs.IsEmpty())
    {
        Alerte = FString::Join(Erreurs, TEXT(" / "));
        return false;
    }
    Table->ForeachRow<FRegleEmpire>(TEXT("Empire"), [this](const FName& Cle, const FRegleEmpire& Donnee)
    {
        Regles.Add(Cle, Donnee);
    });
    if (Regles.Num() < 16 || !Regles.Contains(TEXT("Scout")))
    {
        Alerte = TEXT("Table des règles incomplète");
        return false;
    }

    if(!FFileHelper::LoadFileToString(Csv,*(FPaths::ProjectContentDir()/TEXT("Osmanli/Empire30.csv"))))return false;
    auto* OT=NewObject<UDataTable>();OT->RowStruct=FRegleEmpire::StaticStruct();
    for(const FString& Msg:OT->CreateTableFromCSVString(Csv)){UE_LOG(LogTemp,Error,TEXT("OS30 %s"),*Msg);return false;}
    OT->ForeachRow<FRegleEmpire>(TEXT("Osmanli"),[this](FName Key,const FRegleEmpire& R){Osman.Add(Key,R);});
    if(!Osman.Contains(TEXT("Defense40")) || !Osman.Contains(TEXT("Troupeau")) || !Osman.Contains(TEXT("Scierie")) || !Osman.Contains(TEXT("30")))return false;
    const TArray<FPeupleEmpire> ListePeuples = ChargerPeuples();
    if (ListePeuples.Num() < 2 || !ListePeuples.IsValidIndex(Civ))
    {
        Alerte = TEXT("Peuple introuvable");
        return false;
    }
    if(const auto* Modele=Regles.Find(TEXT("Cannon"))){
        auto Sahi=*Modele;Sahi.Nom=TEXT("Şahi");
        Regles.Add(TEXT("Sahi"),Sahi);
    }
    Camps[0].Peuple = ListePeuples[Civ];
    if(!Campagne)Solo=Options;
    if(Solo.Allie || Solo.Renfort){
        Solo.Joueurs=2+int(Solo.Allie)+int(Solo.Renfort);
        Solo.Equipes[2]=Solo.Allie?1:2;
    }
    NbCamps=FMath::Clamp(Solo.Joueurs,2,8);
    if(Solo.Taille<0 || Solo.Taille>3 || Solo.Difficulte<0 || Solo.Difficulte>2)return false;
    const int Rival=ListePeuples.IsValidIndex(Solo.Rival)?Solo.Rival:(Civ+1)%ListePeuples.Num();
    bool Opposition=false;
    for(int C=1;C<8;++C){
        int Choix=Solo.Peuples[C];
        if(!ListePeuples.IsValidIndex(Choix))Choix=(Rival+C-1)%ListePeuples.Num();
        Camps[C].Peuple=ListePeuples[Choix];
        Opposition|=C<NbCamps && Equipe(C)!=0;
    }
    if(!Opposition)return false;
    for (const FCamp& Camp : Camps)
    {
        if (!Regles.Contains(Camp.Peuple.Speciale) || !Regles.Contains(Camp.Peuple.Monument))
        {
            Alerte = TEXT("Règles spécifiques incomplètes pour ") + Camp.Peuple.Nom;
            return false;
        }
    }

    Sol = InSol;
    Hauteur = InHauteur;
    Reserve.Init(0, NombreCases);
    for (int32 Index = 0; Index < NombreCases; ++Index)
    {
        const int X=Index%Largeur,Y=Index/Largeur;
        if(X<Solo.MargeX() || X>=Largeur-Solo.MargeX() || Y<Solo.MargeY() || Y>=HauteurGrille-Solo.MargeY())Sol[Index]=1;
        if (Ressource(Sol[Index]) != INDEX_NONE) Reserve[Index] = 900;
    }

    for (int32 Camp = 0; Camp < NbCamps; ++Camp)
    {
        FCamp& Etat = Camps[Camp];
        Etat.Stock = {140, 180, 35, 40};
        const int Chef=Equipe(Camp);
        const bool Ouest=Chef==0 || (Chef!=Equipe(1) && Chef%2==0);
        const FIntPoint B = Ouest ? FPaysage::BaseOuest : FPaysage::BaseEst;
        if(Camp && !Campagne){
            for(int& Montant:Etat.Stock)Montant=Montant*(Solo.Difficulte==0?80:Solo.Difficulte==2?140:100)/100;
        }
        int32 Base = Campagne ? (Camp?FPaysage::CaseLocale(79,54):FPaysage::CaseLocale(-22,42)) : B.Y * Largeur + B.X;
        if(Camp>0 && (Camp>=2 || Ouest))
        {
            // Search the same connected plain as the partner, outside the initial village.
            TArray<int> File{Base};
            TBitArray<> Vu(false,NombreCases);
            Vu[Base]=true;
            int Autre=-1,Score=MAX_int32;
            const int Objectif=Base+(Camp<4?16:Camp<6?-16:0)*Largeur+(Camp>=6?(Ouest?-17:17):0);
            for(int N=0;N<File.Num();++N){
                const int Q=File[N];
                if(Distance(Q,Base)>=12){
                    const int Cout=Distance(Q,Objectif);
                    if(Cout<Score){
                        bool Libre=true;
                        for(int J=0;J<Camp;++J)if(Distance(Q,Pions[Camps[J].Centre].CaseIndex)<13)Libre=false;
                        for(int Y=-3;Y<=3 && Libre;++Y)for(int X=-3;X<=3;++X){
                            const int I=Q+X+Y*Largeur;
                            if(Sol[I]!=0 || Bloquee(I)){Libre=false;break;}
                        }
                        if(Libre){Score=Cout;Autre=Q;}
                    }
                }
                for(int D:{-1,1,-Largeur,Largeur}){
                    const int I=Q+D;
                    if(!Vu[I] && Distance(I,Base)<=29 && !Bloquee(I)){Vu[I]=true;File.Add(I);}
                }
            }
            if(Autre<0)return false;
            Base=Autre;
        }
        if (Bloquee(Base))
        {
            Alerte = TEXT("Centre du village sur une case bloquée");
            return false;
        }
        Etat.Centre = Creer(Camp, Etat.Peuple.Ordre==0?*Regle(30,Camp):Regles.FindChecked(TEXT("Hall")), Base);
        if(Campagne && Camp)continue;
        for (int32 Ouvrier = 0; Ouvrier < 4; ++Ouvrier)
        {
            const int32 Place = TrouverPlace(Base + Ouvrier - 1 + 3 * Largeur, 3);
            if (Place == INDEX_NONE)
            {
                Alerte = TEXT("Place insuffisante autour du centre");
                return false;
            }
            Creer(Camp, Regles.FindChecked(TEXT("Worker")), Place);
        }
        // Les canons du siège sont déployés deux lignes au sud-est du centre.
        const int32 Depart = TrouverPlace(Base + (Ouest?5:-5) + (Campagne?0:2*Largeur), Camp && !Campagne?5:1);
        if(Depart==INDEX_NONE){Alerte=TEXT("Départ de l’éclaireur bloqué");return false;}
        const int32 Cavalier=Creer(Camp,Regles.FindChecked(TEXT("Scout")),Depart);
        Pions[Cavalier].Eclaireur=true;
    }
    Alerte = Camps[0].Peuple.Nom + TEXT(" · ") + Camps[0].Peuple.Bonus;
    MajInterface();
    return true;
}

const FRegleEmpire* FEmpire::Regle(int32 Action, int32 Camp) const
{
    if(Action==15 && !Rives52.IsEmpty())return Osman.Find(TEXT("15"));
    if(Action==26 && Camps[Camp].Age>=Osman.FindChecked(TEXT("Scierie")).Age)return Osman.Find(TEXT("Scierie"));
    if(Action==26 || Action==27 || Action==16)return Osman.Find(FName(*FString::FromInt(Action)));
    if(Camps[Camp].Peuple.Ordre==0){
        if(!Action)return Osman.Find(FName(*FString::Printf(TEXT("Age%d"),Camps[Camp].Age+1)));
        if(auto* O=Osman.Find(FName(*FString::FromInt(Action))))return O;
    }
    if (!Commandes().IsValidIndex(Action)) return nullptr;
    if (Action == 0)
    {
        if (Camps[Camp].Age >= 4) return nullptr;
        return Regles.Find(FName(*FString::Printf(TEXT("Age%d"), Camps[Camp].Age + 1)));
    }
    if(Camps[Camp].Peuple.Ordre==0){
        if(Action==9)return Regles.Find(TEXT("Akinci"));
        if(Action==20)return Regles.Find(TEXT("Sipahi"));
        if(Action==21)return Regles.Find(TEXT("Kapikulu"));
    }
    if(Action==7){
        const int Culture=Camps[Camp].Peuple.Ordre;
        return Regles.Find(Culture==0?TEXT("Saray"):Culture==1?TEXT("Chateau"):TEXT("Keep"));
    }
    if (Action==10 && Camps[Camp].Peuple.Nom==TEXT("Ottomans"))return Regles.Find(TEXT("Sahi"));
    if (Action == 8) return Regles.Find(Camps[Camp].Peuple.Speciale);
    if (Action == 12) return Regles.Find(Camps[Camp].Peuple.Monument);
    return Regles.Find(Commandes()[Action]);
}

int32 FEmpire::Compter(int32 Camp, const FString& Modele) const
{
    return Algo::CountIf(Pions, [Camp, &Modele](const FPion& Pion)
    {
        return Pion.PV > 0 && Pion.Camp == Camp && Pion.Modele == Modele;
    });
}

int32 FEmpire::Population(int32 Camp) const
{
    return Algo::CountIf(Pions, [Camp](const FPion& Pion)
    {
        return Pion.PV > 0 && Pion.Camp == Camp && !Pion.Batiment && !Pion.Navire;
    });
}

bool FEmpire::Fondable(int32 Case) const
{
    if(!Valide(Case) || Sol[Case]!=0 || Distance(Case,FPaysage::CaseLocale(12,42))>4)return false;
    for(const auto& P:Pions)if(!P.Batiment && EcartCentre(Case,P.CaseIndex)<(P.Eclaireur?4:3))return false;
    return true;
}
bool FEmpire::Fonder(int32 Case)
{
    if(!Fondable(Case))return false;
    auto& Centre=Pions[Camps[0].Centre];
    Centre.CaseIndex=Case;
    Centre.Pos=Position(Case);
    Alerte=TEXT("Halle fondée · envoyez vos villageois récolter");
    return true;
}

void FEmpire::Constantinople()
{
    Siege=true;
    Marches=false;
    Camps[0].Age=4;
    Camps[0].Stock={260,320,180,120};
    Camps[1].Peuple.Nom=TEXT("Byzance");
    Camps[1].Age=3;
    for(auto& P:Pions)if(P.Camp && !P.Navire && P.Modele!=TEXT("ChantierNaval"))P.PV=0;
    auto& Coeur=Pions[Camps[1].Centre];
    Coeur.CaseIndex=FPaysage::CaseLocale(79,54);
    Coeur.Pos=Position(Coeur.CaseIndex);
    Coeur.Nom=TEXT("Palais byzantin");
    Coeur.PV=Coeur.MaxPV=1453;
    const auto Local=[](int X,int Y){return FPaysage::CaseLocale(X,Y);};
    for(auto& Paire:Murs){
        const int I=Paire.Key;
        const int PV=I==Local(26,47)?6000:Exterieurs.Contains(I)?4500:
            I>=Local(43,37) && I<=Local(80,37)?3200:9000;
        Paire.Value={PV,PV};
    }
    // Recherche en anneaux, sans placer deux soldats sur la même case.
    auto Rang=[&](int Camp,const TCHAR* Cle,const TCHAR* Nom,int N,int X,int Y){
        const int Origine=Local(X,Y);
        for(int D=0;D<=14 && N>0;++D)
        for(int DY=-D;DY<=D && N>0;++DY)
        for(int DX=-D;DX<=D && N>0;++DX){
            const int Q=Origine+DX+DY*Largeur;
            if(FMath::Max(FMath::Abs(DX),FMath::Abs(DY))!=D || Bloquee(Q) ||
               Pions.ContainsByPredicate([Q](const FPion& A){return A.PV>0 && A.CaseIndex==Q;}))continue;
            FPion& U=Pions[Creer(Camp,Regles.FindChecked(FName(Cle)),Q)];
            U.Nom=Nom;
            U.Genois53=U.Nom==TEXT("Mercenaire génois");
            U.Sapeur53=U.Nom==TEXT("Sapeur");
            U.Raid53=U.Nom==TEXT("Éclaireur varègue");
            if(U.Sahi53)U.PV=U.MaxPV=350;
            if(!Camp)++Renforts;
            --N;
        }
        ensure(N==0);
    };
    Rang(0,TEXT("Sahi"),TEXT("Şahi"),1,-14,44);
    Rang(0,TEXT("Cannon"),TEXT("Bombarde légère"),4,-16,41);
    Rang(0,TEXT("Janissaire"),TEXT("Janissaire"),26,-12,38);
    Rang(0,TEXT("Guard"),TEXT("Azab"),44,-7,44);
    Rang(0,TEXT("Guard"),TEXT("Sapeur"),7,-13,48);
    Rang(0,TEXT("Sipahi"),TEXT("Sipahi"),14,-8,52);
    // Affectation par présence au poste de traction de Galata.
    Rang(0,TEXT("Guard"),TEXT("Azab du halage"),6,84,17-FPlan50::Nord);
    Rang(1,TEXT("Guard"),TEXT("Garde impériale"),10,31,44);
    Rang(1,TEXT("Guard"),TEXT("Garde impériale"),6,77,58);
    Rang(1,TEXT("Guard"),TEXT("Éclaireur varègue"),2,75,22-FPlan50::Nord);
    Rang(1,TEXT("Guard"),TEXT("Mercenaire génois"),6,29,44);
    Rang(1,TEXT("Guard"),TEXT("Mercenaire génois"),4,63,38);
    Rang(1,TEXT("Worker"),TEXT("Ouvrier byzantin"),6,74,53);
    for(int X:{26,27,27,27,27,27,27,45,54,63,72,78}){
        const int Y=X==26?47:X==27?44:37;
        int Place=-1,Best=999;
        for(const auto& Pair:Murs){
            const int Q=Pair.Key;
            const int D=Distance(Q,Local(X,Y));
            if(D>=Best || Exterieurs.Contains(Q) || Pions.ContainsByPredicate([Q](const FPion& G){
                return G.Guetteur && Distance(G.CaseIndex,Q)<5;}))continue;
            Best=D;Place=Q;
        }
        if(Place<0)continue;
        FPion& G=Pions[Creer(1,Regles.FindChecked(TEXT("Guard")),Place)];
        G.Guetteur=true;G.Nom=TEXT("Arbalétrier du rempart");G.Force=3;
    }
    const auto* Amiral53=Pions.FindByPredicate([](const FPion& B){return !B.Camp && B.Navire && B.Modele=="Galere";});
    if(!ensure(Amiral53))return;
    const FPion Galere=*Amiral53;
    for(int J=0;J<10;++J){
        FPion B=Galere;
        B.CaseIndex=Local(91+J%3*4,17-FPlan50::Nord-J/3*4);
        B.Pos=Position(B.CaseIndex);
        Pions.Add(B);
    }
    int Grecs=0;
    for(auto& B:Pions)if(B.Navire && B.Camp){
        B.Nom=TEXT("Feu grégeois");B.Force=85;B.PorteeMer=5;++Grecs;
    }
    if(Grecs==3){
        FPion B=*Pions.FindByPredicate([](const FPion& A){return A.Navire && A.Camp;});
        const int Q=Local(58,74);
        if(Navigable(Q)){B.CaseIndex=Q;B.Pos=Position(Q);Pions.Add(B);}
    }
    for(int Camp=0;Camp<2;++Camp){
        int N=0,Mer=0;
        for(const auto& U:Pions)if(U.Camp==Camp && U.PV>0 && !U.Batiment){++N;if(U.Navire)++Mer;}
        UE_LOG(LogTemp,Display,TEXT("SIEGE53 camp=%d total=%d navires=%d"),Camp,N,Mer);
    }
    Alerte=TEXT("Galata · clic droit dans la Corne d’Or · 120 bois et 60 or");
    MajInterface();
}

// Variante jouable isolée de la campagne économique. Les ordres et les dégâts
// passent par la même simulation que dans une partie lancée depuis le portail.
void FEmpire::Siege53()
{
    const auto& P=Halage50.Plan;
    for(auto It=Halage50.Convoi.CreateIterator();It;++It){
        if(Pions[It.Key()].PV>0)continue;
        if(It.Value().SurRails()){
            Blocage53=Tour+100;
            Alerte=TEXT("Épave · dégagement de la piste en 20 s");
            Halage50.Signaler(Pions[It.Key()].CaseIndex);
        }
        It.RemoveCurrent();
    }
    const int Poste=P.Case(84,17-FPlan50::Nord);
    Traction53=0;
    TSet<int> Repares;
    for(auto& G:Pions){
        if(G.PV<=0 || G.Batiment || G.Navire || G.Abri30>=0 || G.Guetteur)continue;
        if(!G.Camp){
            if((G.Modele=="Guard" || G.Modele=="GuardB") && Distance(G.CaseIndex,Poste)<=5)
                Traction53=FMath::Min(6,Traction53+1);
            continue;
        }
        if(G.Raid53 && TraceSentier && !Halage50.Convoi.IsEmpty()){
            if(!ProchainRaid53)ProchainRaid53=Tour+300;
            if(Tour>=ProchainRaid53){
                if(Distance(G.CaseIndex,Poste)>3){
                    if(!G.Chemin.IsValidIndex(G.Prochain))Bouger(G,Poste);
                }else{
                    Blocage53=Tour+30;
                    UE_LOG(LogTemp,Display,TEXT("SIEGE53 raid tour=%d piste=30"),Tour);
                    ProchainRaid53=Tour+300;
                    Alerte=TEXT("Raid sur les rondins · piste bloquée 6 s");
                    Halage50.Signaler(Poste);
                    for(const auto& Tr:Halage50.Convoi)if(Tr.Value.SurRails() && Tr.Value.S<3000.){
                        auto& B=Pions[Tr.Key];
                        Blesser41(B.PV,120,TEXT("Fleche"),B.Pos);break;
                    }
                }
            }
        }
        if(!G.Genois53 || Tour%5)continue;
        int But=-1,D=12;
        for(auto& Pair:Murs){
            const int E=Distance(G.CaseIndex,Pair.Key);
            if(Pair.Value.PV>0 && Pair.Value.PV<Pair.Value.MaxPV && E<D){D=E;But=Pair.Key;}
        }
        if(But>=0 && D<=2){
            if(Repares.Contains(But))continue;
            Repares.Add(But);
            auto& M=Murs.FindChecked(But);
            M.PV=FMath::Min(M.MaxPV,M.PV+8);
        }else if(!G.Chemin.IsValidIndex(G.Prochain) && G.Cible<0){
            if(But>=0)Bouger(G,But);
            else if(!Halage50.Passes.IsEmpty() && Distance(G.CaseIndex,P.Case(63,39))>6)
                Bouger(G,P.Case(63,39));
        }
    }
}

void FEmpire::Assaut()
{
    if(!Siege)return;
    if(Renforts){
        for(int I=0;I<Pions.Num();++I)if(Pions[I].Sahi53 || (!Pions[I].Camp && Pions[I].Modele=="Cannon"))
            Ordre({I},FPaysage::CaseLocale(26,47));
        return;
    }
    const int Porte=FPaysage::CaseLocale(27,44)-5;
    if(!MurIntact(Porte))return;
    TArray<int> Cavaliers,Milice,AvantGarde;
    auto Rang=[&](int Camp,const TCHAR* Cle,int X,int Y){
        int Q=TrouverPlace(Porte+X+Y*Largeur,2);
        if(Q<0)return -1;
        const int J=Creer(Camp,Regles.FindChecked(Cle),Q);
        if(!Camp)++Renforts;
        return J;
    };
    for(int R=0;R<2;++R)for(int Y=-7;Y<=7;++Y){
        if(R && Y%4==0)continue;
        int G=Rang(1,TEXT("Guard"),-2-R,Y);
        if(G>=0)Milice.Add(G);
    }
    for(int Y=-10;Y<=10;++Y){
        const int J=Rang(0,TEXT("Janissaire"),-7-(Y%2==0),Y);
        if(J>=0){AvantGarde.Add(J);Bouger(Pions[J],Porte-4+Y*Largeur);}
        if(FMath::Abs(Y)>=2){
            int K=Rang(0,Y%3==0?TEXT("Kapikulu"):Y%3==1?TEXT("Sipahi"):TEXT("Akinci"),-9-((Y+12)%3==0),Y);
            if(K>=0)Cavaliers.Add(K);
        }
        if(FMath::Abs(Y)>2){
            int G=Rang(0,TEXT("Guard"),-11,Y);
            if(G>=0)Bouger(Pions[G],Porte-5+Y*Largeur);
        }
    }
    for(int Y=-10;Y<=10;++Y)if(FMath::Abs(Y)>=4){
        int G=Rang(0,TEXT("Guard"),-12-((Y+13)%3),Y);
        if(G>=0)Bouger(Pions[G],Porte-6+Y*Largeur);
    }
    for(int J:Cavaliers)if(Milice.Num()){
        int Cible=Milice[0];
        for(int G:Milice)if(Distance(Pions[J].CaseIndex,Pions[G].CaseIndex)<Distance(Pions[J].CaseIndex,Pions[Cible].CaseIndex))Cible=G;
        Pions[J].Cible=Cible;Bouger(Pions[J],Pions[Cible].CaseIndex);
    }
    for(int G:Milice)if(AvantGarde.Num()){
        int But=AvantGarde[0];
        for(int J:AvantGarde)if(Distance(Pions[G].CaseIndex,Pions[J].CaseIndex)<Distance(Pions[G].CaseIndex,Pions[But].CaseIndex))But=J;
        Pions[G].Cible=But;Bouger(Pions[G],Pions[But].CaseIndex);
    }
    int Batteries=0;
    for(int Y:{-5,-2,2,5}){
        int J=Rang(0,TEXT("Sahi"),-10,Y);
        if(J<0)continue;
        int Vise=Porte;
        for(int I:Exterieurs)if(Distance(I,Porte+Y*Largeur)<Distance(Vise,Porte+Y*Largeur))Vise=I;
        Ordre({J},Vise);Pions[J].Horloge=3+Batteries*3;++Batteries;
    }
    MajInterface();
    Alerte=TEXT("Assaut • F4 vue de siège • F3 interface • H village");
    UE_LOG(LogTemp,Display,TEXT("RTS_ASSAUT renforts=%d defense=%d canons=%d"),Renforts,Milice.Num(),Batteries);
}

int32 FEmpire::Capacite(int32 Camp) const
{
    if(!Camps[Camp].Peuple.Ordre)return FMath::Min(Solo.Plafond,(Siege?6:0)+(Camp?0:Renforts)+Regle(30,Camp)->Bonus*Compter(Camp,"Hall")+Regle(4,Camp)->Bonus*Compter(Camp,"House"));
    return FMath::Min(Solo.Plafond,(Siege?16:8) + (Camp?0:Renforts) + 5 * Compter(Camp, TEXT("House")));
}

FString FEmpire::Blocage(int32 Camp, const FRegleEmpire& Donnee) const
{
    const FCamp& Etat = Camps[Camp];
    TArray<FString> Manques;
    if(Donnee.Requis=="Smith" && Etat.Bonus.FindRef(Donnee.Effet)>=Donnee.Bonus*(Etat.Age-1))return TEXT("niveau maximal pour cet âge");
    if(Donnee.Requis!="Smith" && Donnee.Genre=="Recherche" && Etat.Bonus.Contains(Donnee.Effet))return TEXT("déjà acquis");
    if(Siege && Donnee.Nom==TEXT("Şahi")){
        int N=0;
        for(const auto& U:Pions)if(U.Camp==Camp && U.Sahi53 && U.PV>0)++N;
        for(const auto& C:Etat.Files[1])if(C.Action==10)++N;
        if(N>=2)return TEXT("Deux Şahi au maximum");
    }
    if(Donnee.Effet=="Hero" && (Etat.Files[1].ContainsByPredicate([](const FCommande& C){return C.Action==38;}) || Pions.ContainsByPredicate([Camp](const FPion& P){return P.Camp==Camp && P.PV>0 && P.Role30=="Hero";})))return TEXT("agha unique");
    if (Etat.Age < Donnee.Age) Manques.Add(FString::Printf(TEXT("âge %s"), Ages[Donnee.Age - 1]));
    if (!Donnee.Requis.IsEmpty() && Compter(Camp, Donnee.Requis) == 0 && !(Donnee.Genre=="Unite" && !Etat.Peuple.Ordre && (Donnee.Requis=="Stable"||Donnee.Requis=="Barracks"||Donnee.Requis=="Archery") && Compter(Camp,"Keep")))
    {
        const FRegleEmpire* Requis = Donnee.Requis=="Keep"?Regle(7,Camp):Regles.Find(FName(*Donnee.Requis));
        if(!Etat.Peuple.Ordre)for(auto& R:Osman)if(R.Value.Planche && R.Value.Modele==Donnee.Requis){Requis=&R.Value;break;}
        Manques.Add(Requis ? Requis->Nom : Donnee.Requis);
    }
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const int32 Manque = Cout(Donnee, Index) - Etat.Stock[Index];
        if (Manque > 0) Manques.Add(FString::Printf(TEXT("%d %s"), Manque, Ressources[Index]));
    }
    const int32 File = TypeFile(Donnee);
    if (Etat.Files[File].Num() >= 4) Manques.Add(TEXT("file pleine"));
    if (File == 1 && Population(Camp) + Etat.Files[1].Num() >= Capacite(Camp))
    {
        Manques.Add(TEXT("place en population"));
    }
    return FString::Join(Manques, TEXT(", "));
}

bool FEmpire::Bloquee(int32 Index) const
{
    if (!Valide(Index) || Sol[Index] == 1 || Sol[Index] == 2 || Sol[Index] >= 4) return true;
    return Pions.ContainsByPredicate([Index](const FPion& Pion)
    {
        return Pion.PV > 0 && Pion.Batiment && Pion.CaseIndex == Index;
    });
}

int32 FEmpire::TrouverPlace(int32 Origine, int32 Rayon) const
{
    if (!Valide(Origine)) return INDEX_NONE;
    const int32 X = Origine % Largeur;
    const int32 Y = Origine / Largeur;
    int32 Meilleur = INDEX_NONE;
    int32 Note = Rayon + 1;
    for (int32 Ligne = FMath::Max(0, Y - Rayon); Ligne <= FMath::Min(HauteurGrille - 1, Y + Rayon); ++Ligne)
    {
        for (int32 Col = FMath::Max(0, X - Rayon); Col <= FMath::Min(Largeur - 1, X + Rayon); ++Col)
        {
            const int32 Case = Ligne * Largeur + Col;
            const int32 Ecart = Distance(Case, Origine);
            if (Ecart < Note && !Bloquee(Case))
            {
                Meilleur = Case;
                Note = Ecart;
            }
        }
    }
    return Meilleur;
}

int32 FEmpire::ChercherRessource(int32 Origine, int32 Type) const
{
    int32 Trouvee = INDEX_NONE;
    int32 Meilleure = MAX_int32;
    for (int32 Case = 0; Case < NombreCases; ++Case)
    {
        if (Reserve[Case] <= 0 || Ressource(Sol[Case]) != Type) continue;
        const int32 Ecart = Distance(Origine, Case);
        if (Ecart >= Meilleure || TrouverPlace(Case, 1) == INDEX_NONE) continue;
        Trouvee = Case;
        Meilleure = Ecart;
    }
    return Trouvee;
}

int32 FEmpire::Creer(int32 Camp, const FRegleEmpire& Donnee, int32 CaseIndex)
{
    FPion Pion;
    Pion.Contre=Donnee.Contre;Pion.Planche=Donnee.Planche;Pion.Places=Donnee.Places;Pion.Rayon=Donnee.Portee;Pion.Zone=Donnee.Zone;
    Pion.Role30=Donnee.Effet;Pion.Gain30=Donnee.Bonus;
    if(Pion.Role30=="Transport")Pion.Places=Donnee.Bonus;
    if(Donnee.Modele=="Mosque" || Donnee.Effet=="Imam")Pion.Soin=Donnee.Bonus;
    Pion.Camp = Camp;
    Pion.Allie=Camp>0 && !Equipe(Camp);
    Pion.PV = Pion.MaxPV = Donnee.PV;
    Pion.CaseIndex = CaseIndex;
    Pion.Pos = Position(CaseIndex);
    Pion.Modele = Donnee.Modele;
    Pion.Nom = Donnee.Nom;
    Pion.Sahi53=Siege && Donnee.Nom==TEXT("Şahi");
    if(Donnee.Modele=="Rider" && Donnee.Requis=="Stable")Pion.RangMonte=Donnee.Age-1;
    Pion.Fusil=Donnee.Modele=="GuardB" && Camps[Camp].Peuple.Ordre==0 && !Donnee.Genre.Equals(TEXT("Batiment"));
    Pion.Batiment = Donnee.Genre == TEXT("Batiment");
    if (Pion.Batiment)
    {
        const auto& E=Camps[Camp];
        Pion.MaxPV += Pion.MaxPV * (E.Peuple.BonusBatiments+E.Bonus.FindRef("Imar")+(Pion.Planche==15?E.Bonus.FindRef("Creneaux"):0)) / 100;
        Pion.PV = Pion.MaxPV;
    }
    Pion.Ouvrier = Donnee.Modele == TEXT("Worker") && Donnee.Effet!="Imam";
    if(!Donnee.Effet.IsEmpty())Pion.Fusil=Donnee.Effet=="Fusil";
    Pion.Force = Donnee.Force;
    if(Pion.Modele=="Hall")Pion.Places=Osman.FindChecked(TEXT("Defense40")).Places;
    return Pions.Add(MoveTemp(Pion));
}

int FEmpire::AlignerMaison(int I) const {
    if(!Valide(I))return I;
    int But=I,Meilleur=3;
    auto Accoler=[&](int Q){
        const int DX=I%Largeur-Q%Largeur,DY=I/Largeur-Q/Largeur;
        if(!DX && !DY)return;
        int C=Q+(FMath::Abs(DX)>=FMath::Abs(DY)?(DX>0?2:-2):(DY>0?2:-2)*Largeur);
        if(Valide(C) && Distance(Q,C)==2 && Distance(C,I)<Meilleur && TerrainLibre(C,4)){
            But=C;Meilleur=Distance(C,I);
        }
    };
    for(const auto& P:Pions)if(!P.Camp && P.PV>0 && P.Modele=="House")Accoler(P.CaseIndex);
    for(const auto& C:Camps[0].Files[0])if(C.Action==4)Accoler(C.CaseIndex);
    return But;
}

bool FEmpire::EspaceLibre(int32 CaseIndex, int32 Action) const
{
    const auto Proche=[CaseIndex,Action](int32 Autre,bool Grand,bool Maison)
    {
        const int32 Marge=Grand || Action==12 ? 5 : Action==7 ? 4 : Maison && Action==4 ? 2 : 3;
        return FMath::Max(FMath::Abs(CaseIndex%Largeur-Autre%Largeur),
                           FMath::Abs(CaseIndex/Largeur-Autre/Largeur))<Marge;
    };
    for(const auto& P:Pions)
        if(P.PV>0 && P.Batiment && Proche(P.CaseIndex,P.MaxPV>=1000 || P.Modele==TEXT("Keep"),P.Modele=="House"))return false;
    for(const auto& Etat:Camps)
        for(const auto& C:Etat.Files[0])
            if(Proche(C.CaseIndex,C.Action==12 || C.Action==7,C.Action==4))return false;
    return true;
}

bool FEmpire::Planifier(int32 Camp, int32 Action, int32 CaseIndex)
{
    if (Fin >= 0) return false;
    const FRegleEmpire* Donnee = Regle(Action, Camp);
    if (!Donnee)
    {
        if (Camp == 0 && Action == 0) Alerte = TEXT("Âge des Empires atteint");
        return false;
    }
    FCamp& Etat = Camps[Camp];
    const int32 File = TypeFile(*Donnee);
    FString Manque = Blocage(Camp, *Donnee);
    if (Manque.IsEmpty())
    {
        if (File == 0)
        {
            if (Bloquee(CaseIndex) || Sol[CaseIndex] != 0 ||
                Etat.Files[0].ContainsByPredicate([CaseIndex](const FCommande& Entree)
                {
                    return Entree.CaseIndex == CaseIndex;
                }))
            {
                Manque = TEXT("une case de terre constructible");
            }
            else if(!Rives52.IsEmpty() && Rives52[CaseIndex]!=Rives52[Pions[Etat.Centre].CaseIndex] &&
                !Pions.ContainsByPredicate([&](const FPion& P){return P.Camp==Camp && P.Ouvrier && P.PV>0 &&
                    P.Abri30<0 && Rives52[P.CaseIndex]==Rives52[CaseIndex];}))Manque=TEXT("débarquez un villageois sur cette rive");
            else if(Action==13 && Cale(CaseIndex)<0) Manque=TEXT("un rivage avec trois cases d’eau libre");
            else if(!EspaceLibre(CaseIndex,Action)) Manque=TEXT("plus d’espace entre les bâtiments");
        }
        if(File==3 && (!Pions.ContainsByPredicate([&](const FPion& B){return B.Camp==Camp && B.PV>0 && B.Modele=="ChantierNaval" && B.CaseIndex==CaseIndex;}))) Manque=TEXT("sélectionnez un chantier naval");
        if (File == 2 && Etat.Files[2].ContainsByPredicate([Action](const FCommande& Entree)
        {
            return Entree.Action == Action;
        }))
        {
            Manque = TEXT("recherche déjà en file");
        }
        if (Action == 3 && Etat.Foire > 0) Manque = TEXT("foire déjà active");
        if (Action == 11 && Etat.Acier) Manque = TEXT("recherche terminée");
        if (Action == 12 && Etat.Peuple.Ordre!=0 && (Pions.ContainsByPredicate([Camp, Donnee](const FPion& Pion)
        {
            return Pion.PV > 0 && Pion.Camp == Camp && Pion.Nom == Donnee->Nom;
        }) || Etat.Files[0].ContainsByPredicate([](const FCommande& Entree)
        {
            return Entree.Action == 12;
        }))) Manque = TEXT("monument déjà construit ou en file");
    }
    if (!Manque.IsEmpty())
    {
        if (Camp == 0) Alerte = FString::Printf(TEXT("%s · %s"), *Donnee->Nom, *Manque);
        return false;
    }
    for (int32 Index = 0; Index < 4; ++Index) Etat.Stock[Index] -= Cout(*Donnee, Index);
    const int Gain=Etat.Bonus.FindRef(File==0?"Genie":Donnee->Requis=="Barracks"?"Exercice":"");
    Etat.Files[File].Add({Action, CaseIndex, FMath::Max(1, Donnee->Temps*100/(100+Gain))});
    if (Camp == 0) Alerte = Donnee->Nom + TEXT(" en file");
    return true;
}

void FEmpire::Paturages(){
    if(!Moutons.IsEmpty())return;
    for(int Camp=0;Camp<(Siege?1:NbCamps);++Camp){
        const int Base=Pions[Camps[Camp].Centre].CaseIndex;
        int Nombre=0;
        for(int D=5;D<=9 && Nombre<4;++D)for(int Y:{1,2,0,3,-1,4}){
            const int Q=Base+(Camp?D:-D)+Y*Largeur;
            if(Nombre==4 || !Valide(Q) || Sol[Q]!=0 || Bloquee(Q) || Bloquee(Q+Largeur)
                || Pions.ContainsByPredicate([Q](const FPion& P){return P.CaseIndex==Q;})
                || Moutons.ContainsByPredicate([Q](int Autre){return Distance(Q,Autre)<2;}))continue;
            Brebis.AddDefaulted_GetRef().Camp=Camp;Moutons.Add(Q);Reserve[Q]=Osman.FindChecked(TEXT("Troupeau")).Vivres;Sol[Q]=5;++Nombre;
        }
    }
    const int Ouest=Pions[0].CaseIndex;
    for(int D:{-17,17})for(int Y:{-13,12}){
        for(int X=0;X<9;++X){
            int Q=Ouest+D+Y*Largeur+X;
            if(!Valide(Q)||Distance(Ouest,Q)>31||Sol[Q]!=0||Bloquee(Q)||Bloquee(Q+Largeur))continue;
            Moutons.Add(Q);Brebis.AddDefaulted();Reserve[Q]=Osman.FindChecked(TEXT("Troupeau")).Vivres;Sol[Q]=5;break;
        }
    }
}

// Un indice stable par animal. Seule la case de la réserve se déplace.
int FEmpire::DepotVivres(const FPion& P) const
{
    int Base=Pions[Camps[P.Camp].Centre].CaseIndex;
    if(!P.Ouvrier)return Base;
    const int Origine=P.Retour || !Valide(P.Ressource)?P.CaseIndex:P.Ressource;
    const int Type=P.Retour?P.TypeCharge:P.Metier>=0?P.Metier:Valide(P.Ressource)?Ressource(Sol[P.Ressource]):-1;
    int Cout=MAX_int32;
    for(const auto& B:Pions)if(B.PV>0 && B.Camp==P.Camp && B.Accepte(B.Modele,Type)){
        const int D=Distance(B.CaseIndex,Origine);
        if(D<Cout || (D==Cout && B.Modele!="Hall")){Base=B.CaseIndex;Cout=D;}
    }
    return Base;
}

bool FEmpire::Guider(int Id,int But,int Berger)
{
    if(!Brebis.IsValidIndex(Id)||!Valide(But))return false;
    auto& B=Brebis[Id];
    if(B.Sol || B.Camp!=(Berger>=0?Pions[Berger].Camp:0))return false;
    const int I=Moutons[Id];
    FPion Mobile;
    Mobile.CaseIndex=I;
    if(Pions.ContainsByPredicate([But](const FPion& P){return P.PV>0 && P.Batiment && P.CaseIndex==But;})){
        int Place=-1;
        const int Rayon=Osman.FindChecked(TEXT("Troupeau")).Portee;
        if(Berger>=0 && EcartCentre(I,But)<=Rayon)Place=I;
        else{
            int Cout=MAX_int32;
            for(int Y=-Rayon;Y<=Rayon;++Y)for(int X=-Rayon;X<=Rayon;++X){
                const int Q=But+Y*Largeur+X;
                if(!Valide(Q) || Distance(But,Q)!=FMath::Abs(Y)+FMath::Abs(X) || EcartCentre(Q,But)<4)continue;
                if(I!=Q && (Bloquee(Q) || Sol[Q]!=0 || Brebis.ContainsByPredicate([Q](const FBrebis& A){return A.But==Q;})))continue;
                const int Note=Distance(I,Q)+3*EcartCentre(Q,But);
                if(Note>=Cout)continue;
                if(I!=Q){Bouger(Mobile,Q);if(Mobile.Chemin.IsEmpty())continue;}
                Place=Q;Cout=Note;
            }
        }
        Mobile.Chemin.Reset();
        if(Place<0)return false;
        But=Place;
    }
    if(I!=But){
        if(Bloquee(But))return false;
        Bouger(Mobile,But);
        if(Mobile.Chemin.IsEmpty())return false;
    }
    B.Route=MoveTemp(Mobile.Chemin);B.But=But;B.Berger=Berger;B.Pas=0;B.Attente=0;
    return true;
}

void FEmpire::Transhumance()
{
    for(int J=0;J<Brebis.Num();++J){
        auto& B=Brebis[J];
        if(B.Sol)continue;
        int& I=Moutons[J];
        if(B.Berger<0 && Tour%4==0){
            int D=7,Camp=B.Camp;
            for(const auto& P:Pions){
                if(P.PV<=0 || P.Navire || P.Guetteur || (P.Batiment && P.Modele!="Hall" && P.Modele!="Moulin"))continue;
                int E=Distance(I,P.CaseIndex);
                if(E<D || (E==D && P.Camp==B.Camp)){Camp=P.Camp;D=E;}
            }
            if(B.Camp!=Camp){
                if(!Camp)DernierRalliement=Tour;
                B.Camp=Camp;B.But=-1;B.Route.Reset();
                if(!Camp)Alerte=TEXT("Mouton rallié • sélectionnez-le puis indiquez sa destination");
            }
        }
        if(B.Berger>=0){
            const auto& P=Pions[B.Berger];
            if(P.PV<=0 || P.Ressource!=I || P.Retour){
                B.Berger=B.But=-1;B.Route.Reset();continue;
            }
            if(Distance(P.CaseIndex,I)>1){
                if(!P.Chemin.IsValidIndex(P.Prochain))Bouger(Pions[B.Berger],I);
                continue;
            }
            if(I==B.But){
                if(++B.Attente>=8){B.Sol=true;B.Berger=B.But=-1;}
                continue;
            }
        }
        if(!B.Route.IsValidIndex(B.Pas) || Tour%4!=0)continue;
        const int Q=B.Route[B.Pas];
        if(Bloquee(Q)){
            if(!Guider(J,B.But,B.Berger)){B.Berger=B.But=-1;B.Route.Reset();}
            continue;
        }
        ++B.Pas;
        Sol[I]=B.Fond;B.Fond=Sol[Q];Sol[Q]=5;
        Reserve[Q]=Reserve[I];Reserve[I]=0;
        if(Ralliement==I)Ralliement=Q;
        for(auto& P:Pions)if(P.PV>0 && P.Ouvrier && P.Ressource==I){
            P.Ressource=Q;
            if(!P.Retour && !P.Chemin.IsValidIndex(P.Prochain))Bouger(P,Q);
        }
        I=Q;
        if(I==B.But && B.Berger<0)B.But=-1;
    }
}

bool FEmpire::Commander(int32 Action, int32 CaseIndex,const TArray<int32>& Selection)
{
    const auto* Plan=Regle(Action,0);
    const bool Construction=Plan && TypeFile(*Plan)==0;
    int Batisseur=-1;
    if(Construction){
        int Meilleur=MAX_int32;
        for(int I=0;I<Pions.Num();++I){
            const auto& P=Pions[I];
            if(P.PV<=0 || P.Camp || !P.Ouvrier || (!Selection.IsEmpty() && !Selection.Contains(I)))continue;
            int Score=Distance(P.CaseIndex,CaseIndex)+(P.Ressource>=0?15:0);
            if(Score<Meilleur){Batisseur=I;Meilleur=Score;}
        }
        if(Batisseur<0){Alerte=TEXT("Sélectionnez un villageois pour construire");return false;}
    }
    if(!Construction && Plan)for(int I:Selection)if(Pions.IsValidIndex(I)&&Pions[I].Batiment&&!Pions[I].Camp){CaseIndex=Pions[I].CaseIndex;break;}
    const bool Ok=Planifier(0,Action,CaseIndex);
    if(Ok && Construction){
        auto& File=Camps[0].Files[0];
        File.Last().Ouvrier=Batisseur;
        if(File.Num()==1)Alerte=TEXT("Le villageois rejoint le chantier");
    }
    MajInterface();
    return Ok;
}

bool FEmpire::TesterTravail() const{
    if(!Siege)return true;
    FEmpire S=*this;
    const int O=1,Base=S.Pions[0].CaseIndex,Q=Base-8+5*Largeur;
    int Avant=S.Stock[1];
    if(!S.Commander(4,Q,{O})){UE_LOG(LogTemp,Warning,TEXT("RTS_FAIL19 0 %s"),*S.Alerte);return false;}
    S.Pas();
    auto& F=S.Camps[0].Files[0];
    if(!F.Num() || F[0].Ouvrier!=O || F[0].SurPlace || F[0].Temps!=S.Fiche(4)->Temps){UE_LOG(LogTemp,Warning,TEXT("RTS_FAIL19 1 %s"),*S.Alerte);return false;}
    FEmpire Annulation=S;Annulation.Ordre({O},Base+5*Largeur);Annulation.Pas();
    if(Annulation.Stock[1]!=Avant||Annulation.FileActive(0).Num()){UE_LOG(LogTemp,Warning,TEXT("RTS_FAIL19 2 %s"),*S.Alerte);return false;}
    const int Voisin=S.AlignerMaison(Q-3);
    if(Voisin!=Q-2 || !S.Commander(4,Voisin,{O})){UE_LOG(LogTemp,Warning,TEXT("RTS_FAIL19 3 %s"),*S.Alerte);return false;}
    bool SurPlace=false;
    for(int T=0;T<350 && F.Num();++T){
        S.Pas();
        if(F.Num() && F[0].SurPlace){
            if(Distance(S.Pions[O].CaseIndex,F[0].CaseIndex)>2)return false;
            SurPlace=true;
        }
    }
    const bool Maisons=SurPlace && S.Compter(0,TEXT("House"))==Compter(0,TEXT("House"))+2;
    if(Moutons.Num()<4)return false;
    FEmpire Berger=*this;
    FEmpire Ferme=*this;
    if(!Ferme.Commander(16,Q,{O}))return false;
    for(int T=0;T<200 && Ferme.FileActive(0).Num();++T)Ferme.Pas();
    if(Ferme.Compter(0,TEXT("Moulin"))!=1)return false;
    int Vivres=Ferme.Stock[0];
    int Proie=Moutons[0];
    for(int I:Moutons)if(Distance(I,Q)<Distance(Proie,Q))Proie=I;
    Ferme.Ordre({O},Proie);
    bool Transporte=false;
    for(int T=0;T<360 && Ferme.Stock[0]==Vivres;++T){
        Ferme.Pas();
        const auto& Porteur=Ferme.Pions[O];
        if(Porteur.Viande && Porteur.Retour && Porteur.Charge==24)Transporte=true;
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_VIANDE21 transport=%d remis=%d"),Transporte,!Ferme.Pions[O].Viande);
    if(!Transporte || Ferme.Pions[O].Viande)return false;
    bool Proche=EcartCentre(Ferme.Pions[O].CaseIndex,Q)==3;
    UE_LOG(LogTemp,Display,TEXT("RTS_MOULIN20 proche=%d gain=%d"),Proche,Ferme.Stock[0]-Vivres);
    if(!Proche || Ferme.Stock[0]<=Vivres)return false;
    FEmpire Guide=*this;
    Guide.Brebis[0].Camp=-1;
    Guide.Pions[5].CaseIndex=Moutons[0]+Largeur;
    Guide.Transhumance();
    if(Guide.Brebis[0].Camp!=0 || !Guide.Guider(0,Base))return false;
    int Arrivee=Guide.Brebis[0].But;
    for(int T=0;T<200 && Guide.Moutons[0]!=Arrivee;++T)Guide.Pas();
    if(Guide.Moutons[0]!=Arrivee || Guide.Restant(Arrivee)!=Osman.FindChecked(TEXT("Troupeau")).Vivres || Guide.Brebis[0].Sol)return false;
    UE_LOG(LogTemp,Display,TEXT("RTS_GUIDE20 capture=1 retour=1 vivant=1"));
    const int Nourriture=Berger.Stock[0];
    Berger.Ordre({O},Moutons[0]);
    int Depots=0;
    for(int T=0;T<800 && Berger.Stock[0]<Nourriture+Restant(Moutons[0]);++T){
        const int Ancien=Berger.Stock[0];Berger.Pas();
        if(Berger.Moutons[0]>=0 && Berger.Moutons[0]!=Moutons[0])return false;
        if(Berger.Stock[0]>Ancien && EcartCentre(Berger.Pions[O].CaseIndex,Base)==3)++Depots;
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_DEPOT19 %d"),Depots);
    const int Gain=Berger.Stock[0]-Nourriture;
    UE_LOG(LogTemp,Display,TEXT("RTS_TRAVAIL chantier=%d mitoyennes=%d moutons=%d vivres=%d"),SurPlace,Maisons,Moutons.Num(),Gain);
    FEmpire Groupe=*this;
    Groupe.Ordre({1,2,3,4},Moutons[0]);
    for(int T=0;T<950 && Groupe.Stock[0]<Nourriture+360;++T)Groupe.Pas();
    int Actifs=0;
    for(int I=1;I<=4;++I)if(Groupe.Pions[I].Ressource>=0)++Actifs;
    UE_LOG(LogTemp,Display,TEXT("RTS_GROUPE19 actifs=%d gain=%d"),Actifs,Groupe.Stock[0]-Nourriture);
    return Actifs==4 && Groupe.Stock[0]>=Nourriture+360 && Maisons && Depots>=6 && Gain>=Restant(Moutons[0]) && Berger.Brebis[0].Sol && Berger.Moutons[0]<0;
}

void FEmpire::Produire(int32 Camp)
{
    FCamp& Etat = Camps[Camp];
    for (int32 Type = 0; Type < 4; ++Type)
    {
        TArray<FCommande>& File = Etat.Files[Type];
        if(File.IsEmpty())continue;
        FCommande& C=File[0];
        if(Type==0 && C.Ouvrier>=0){
            auto& B=Pions[C.Ouvrier];
            bool Annule=B.PV<=0;
            if(!Annule && C.Poste<0){
                // Chercher une place atteignable au bord du chantier, face à la caméra.
                for(int D:{2*Largeur,2,-2,-2*Largeur,Largeur,-1,1,-Largeur}){
                    const int Q=C.CaseIndex+D;
                    if(!Valide(Q)||Bloquee(Q)||Distance(C.CaseIndex,Q)>2)continue;
                    FPion Test=B;
                    Bouger(Test,Q);
                    if(Test.Chemin.IsEmpty() && B.CaseIndex!=Q)continue;
                    B.Ressource=B.Cible=B.Mur=-1;B.Retour=false;
                    Bouger(B,Q);C.Poste=Q;break;
                }
                Annule=C.Poste<0;
            }
            if(!Annule && B.CaseIndex!=C.Poste){
                C.SurPlace=false;
                if(B.Chemin.IsValidIndex(B.Prochain))continue;
                Annule=true;
            }
            if(Annule){
                if(const auto* R=Regle(C.Action,Camp))for(int K=0;K<4;++K)Etat.Stock[K]+=Cout(*R,K);
                File.RemoveAt(0);Alerte=TEXT("Chantier inaccessible ou bâtisseur perdu • coût remboursé");continue;
            }
            C.SurPlace=true;
        }
        if(--File[0].Temps>0)continue;
        const FCommande Entree = File[0];
        File.RemoveAt(0);
        const FRegleEmpire* Donnee = Regle(Entree.Action, Camp);
        if (!Donnee) continue;
        bool Termine = true;
        if (Type == 0)
        {
            if (Bloquee(Entree.CaseIndex)) Termine = false;
            else Creer(Camp, *Donnee, Entree.CaseIndex);
        }
        else if(Type==3){
            const int32 Place=Cale(Entree.CaseIndex,true);
            if(Place<0 || !Pions.ContainsByPredicate([&](const FPion& B){return B.Camp==Camp && B.PV>0 && B.Modele=="ChantierNaval" && B.CaseIndex==Entree.CaseIndex;}))Termine=false;
            else{
                int32 Id=Creer(Camp,*Donnee,Place);
                auto& B=Pions[Id];B.Navire=true;B.MaxPV+=B.MaxPV*Etat.Bonus.FindRef("Coque")/100;B.PV=B.MaxPV;
                B.PorteeMer=B.Rayon?B.Rayon:B.Modele=="Galere"?8:6;B.Cadence=B.Modele=="Galere"?11:8;
            }
        }
        else if (Type == 1)
        {
            const FPion* Lieu=Pions.FindByPredicate([&](const FPion& B){
                return B.CaseIndex==Entree.CaseIndex && B.PV>0 && B.Camp==Camp && (B.Modele==Donnee->Requis || (B.Modele=="Keep" && !Etat.Peuple.Ordre && (Donnee->Requis=="Barracks"||Donnee->Requis=="Stable"||Donnee->Requis=="Archery")));
            });
            if(!Lieu)Lieu = Pions.FindByPredicate([Camp, Donnee](const FPion& Pion)
            {
                return Pion.PV > 0 && Pion.Camp == Camp && Pion.Modele == Donnee->Requis;
            });
            int32 Place=INDEX_NONE;
            if(Lieu && Camp==0){
                const int O=Lieu->CaseIndex;
                const int D=Lieu->Modele=="Hall"?4:3;
                for(int Y:{D,D+1,D-1,D+2}){
                    for(int X:{0,-1,1,-2,2,-3,3}){
                        int Q=O+Y*Largeur+X;
                        if(!Valide(Q) || Distance(O,Q)!=Y+FMath::Abs(X) || Bloquee(Q))continue;
                        if(Pions.ContainsByPredicate([Q](const FPion& U){
                            return U.PV>0 && (U.Batiment?Distance(U.CaseIndex,Q)<3:U.CaseIndex==Q);
                        }))continue;
                        Place=Q;break;
                    }
                    if(Place>=0)break;
                }
            }
            if(Lieu && Place<0)Place=TrouverPlace(Lieu->CaseIndex,4);
            if (Place == INDEX_NONE) Termine = false;
            else {
                const int Destination=Lieu?Lieu->Point30:-1;
                const int32 Id=Creer(Camp,*Donnee,Place);
                if(Camp==0 && Valide(Destination))Ordre({Id},Destination);
                else if(Camp==0 && Pions[Id].Ouvrier && Restant(Ralliement)>0)Ordre({Id},Ralliement);
            }
        }
        else if (Entree.Action == 0){
            ++Etat.Age;
            for(auto& Depot:Pions)if(Depot.Camp==Camp && Depot.Modele=="Lumber")Depot.Nom=Regle(26,Camp)->Nom;
        }
        else if(Donnee->Effet=="Achat")Etat.Stock[1]+=Donnee->Bonus;
        else if(Donnee->Effet=="Vente")Etat.Stock[2]+=Donnee->Bonus;
        else if(Donnee->Effet=="Champ"){
            int Q=TrouverPlace(Entree.CaseIndex+3*Largeur,4);
            if(Q<0)Termine=false;else{Sol[Q]=5;Reserve[Q]=Donnee->Bonus;Champs30.AddUnique(Q);}
        }
        else if(!Donnee->Effet.IsEmpty()){
            Etat.Bonus.FindOrAdd(Donnee->Effet)+=Donnee->Bonus;
            for(auto& P:Pions)if(P.Camp==Camp && P.PV>0 && ((P.Batiment && Donnee->Effet=="Imar")||(P.Modele=="Tower" && Donnee->Effet=="Creneaux")||(P.Navire && Donnee->Effet=="Coque"))){
                int Gain=P.MaxPV*Donnee->Bonus/100;P.PV+=Gain;P.MaxPV+=Gain;
            }
        }
        else if (Entree.Action == 3) Etat.Foire = 300;
        else if (Entree.Action == 11) Etat.Acier = true;

        if (!Termine)
        {
            for (int32 Index = 0; Index < 4; ++Index) Etat.Stock[Index] += Cout(*Donnee, Index);
        }
        if (Camp == 0)
        {
            Alerte = Donnee->Nom + (Termine ? TEXT(" · terminé") : TEXT(" · production annulée et remboursée"));
        }
    }
}

void FEmpire::Bouger(FPion& Pion, int32 Destination)
{
    const int CentreDepot=DepotVivres(Pion);
    TArray<int,TInlineAllocator<8>> Cours;
    for(const auto& B:Pions)if(B.PV>0 && B.Modele=="Hall" && (Equipe(B.Camp)!=Equipe(Pion.Camp) || B.CaseIndex==Destination))Cours.Add(B.CaseIndex);
    const bool ToutAutour=(Pion.Ouvrier && Pion.Retour && Destination==CentreDepot) || Cours.Contains(Destination);
    Pion.Destination = Destination;
    Pion.Chemin.Reset();
    Pion.Prochain = 0;
    if (!Valide(Destination) || !Valide(Pion.CaseIndex)) return;
    const int32 Rayon=Pion.Mur==Destination ? Pion.PorteeMur() : (Bloquee(Destination)?1:0);
    const int32 Depart = Pion.CaseIndex;
    Pion.Pos = Position(Depart);

    TArray<int32> CoutCase, Parent, Ouvert;
    TBitArray<> Marquee(false, NombreCases);
    CoutCase.Init(MAX_int32, NombreCases);
    Parent.Init(INDEX_NONE, NombreCases);
    CoutCase[Depart] = 0;
    Ouvert.Add(Depart);
    Marquee[Depart] = true;

    // Une seule recherche vers le périmètre complet, angles inclus.
    auto Estimation=[&](int Q){
        if(!ToutAutour)return Distance(Q,Destination);
        const int X=FMath::Abs(Q%Largeur-Destination%Largeur);
        const int Y=FMath::Abs(Q/Largeur-Destination/Largeur);
        return FMath::Max(0,X-3)+FMath::Max(0,Y-3);
    };
    int32 Arrivee = INDEX_NONE;
    int CoutDepot=MAX_int32;
    while (!Ouvert.IsEmpty())
    {
        int32 Meilleur = 0;
        int32 Priorite = MAX_int32;
        for (int32 Index = 0; Index < Ouvert.Num(); ++Index)
        {
            const int32 Case = Ouvert[Index];
            const int32 Note = CoutCase[Case] + 10 * Estimation(Case);
            if (Note < Priorite)
            {
                Priorite = Note;
                Meilleur = Index;
            }
        }
        const int32 Case = Ouvert[Meilleur];
        Ouvert.RemoveAtSwap(Meilleur, 1, EAllowShrinking::No);
        Marquee[Case] = false;
        if(ToutAutour && Priorite>=CoutDepot)break;
        if(ToutAutour && EcartCentre(Case,Destination)==3 && !Bloquee(Case)){
            int Note=CoutCase[Case];
            for(const auto& Autre:Pions)if(&Autre!=&Pion && Autre.PV>0 &&
                (Autre.CaseIndex==Case || (Autre.Retour && !Autre.Chemin.IsEmpty() && Autre.Chemin.Last()==Case)))Note+=12;
            if(Note<CoutDepot){Arrivee=Case;CoutDepot=Note;}
            if(Note==CoutCase[Case])break;
        }
        if (!ToutAutour && Distance(Case, Destination) <= Rayon)
        {
            Arrivee = Case;
            break;
        }

        const int32 Voisins[] = {Case - 1, Case + 1, Case - Largeur, Case + Largeur};
        for (const int32 Voisin : Voisins)
        {
            if (!Valide(Voisin) || Distance(Case, Voisin) != 1 || Bloquee(Voisin)) continue;
            if(Cours.ContainsByPredicate([&](int Q){return EcartCentre(Voisin,Q)<3 && EcartCentre(Case,Q)>=3;}))continue;
            const int32 Difficulte = 10 + FMath::Abs(Hauteur[Voisin] - Hauteur[Case]) / 30;
            const bool SousToit=Pion.Ouvrier && Pion.Metier>=0 && !Pion.Camp &&
                FMath::Abs(Voisin%Largeur-CentreDepot%Largeur)<=2 &&
                FMath::Abs(Voisin/Largeur-CentreDepot/Largeur)<=2;
            if(ToutAutour && SousToit && EcartCentre(Case,CentreDepot)>=3)continue;
            const int32 Nouveau = CoutCase[Case] + Difficulte + (SousToit?120:0) + (Sol[Voisin] == 3 ? 4 : 0);
            if (Nouveau >= CoutCase[Voisin]) continue;
            CoutCase[Voisin] = Nouveau;
            Parent[Voisin] = Case;
            if (!Marquee[Voisin])
            {
                Ouvert.Add(Voisin);
                Marquee[Voisin] = true;
            }
        }
    }

    for (int32 Case = Arrivee; Case != INDEX_NONE && Case != Depart; Case = Parent[Case])
    {
        Pion.Chemin.Insert(Case, 0);
    }
}

bool FEmpire::AuContact40(const FPion& Pion) const
{
    return Pions.ContainsByPredicate([&](const FPion& E){
        return E.PV>0 && !E.Batiment && !E.Navire && !E.Guetteur && E.Abri30<0 && Equipe(E.Camp)!=Equipe(Pion.Camp) && (Pion.Pos-E.Pos).SizeSquared()<4.;
    });
}

void FEmpire::Ordre(const TArray<int32>& Selection, int32 CaseIndex)
{
    if(MurIntact(CaseIndex) && Exterieurs.Contains(CaseIndex-5) && MurIntact(CaseIndex-5)){
        CaseIndex-=5;
        Alerte=TEXT("Tir sur le premier rempart qui protège la grande enceinte");
    }
    if (!Valide(CaseIndex) || Fin >= 0) return;
    int32 Cible = INDEX_NONE;
    for (int32 Index = 0; Index < Pions.Num(); ++Index)
    {
        const FPion& Pion = Pions[Index];
        if (Pion.PV > 0 && Pion.Abri30<0 && Equipe(Pion.Camp)!=0 && Pion.CaseIndex == CaseIndex)
        {
            Cible = Index;
            break;
        }
    }
    for (const int32 Index : Selection)
    {
        if (!Pions.IsValidIndex(Index)) continue;
        FPion& Pion = Pions[Index];
        if (Pion.Abri30>=0 || Pion.Camp != 0 || Pion.PV <= 0 || (Pion.Batiment && Pion.Modele!="Hall")) continue;
        if(Pion.Ouvrier){
            auto& File=Camps[0].Files[0];
            for(int J=File.Num()-1;J>=0;--J)if(File[J].Ouvrier==Index){
                if(const auto* R=Regle(File[J].Action,0))for(int K=0;K<4;++K)Camps[0].Stock[K]+=Cout(*R,K);
                File.RemoveAt(J);Alerte=TEXT("Nouvel ordre • chantier annulé et remboursé");
            }
        }
        if(Pion.Modele=="Hall" && Reserve[CaseIndex]<=0){Ralliement=-1;continue;}
        if(Pion.Modele=="Hall" && Reserve[CaseIndex]>0){Ralliement=CaseIndex;Alerte=TEXT("Les nouveaux villageois rejoindront cette ressource");continue;}
        
        if(!Pion.Navire && !Pion.Batiment){
            const int Nav=Pions.IndexOfByPredicate([CaseIndex](const FPion& B){return !B.Camp && B.PV>0 && B.Role30=="Transport" && B.CaseIndex==CaseIndex;});
            if(Nav>=0){Abriter30({Index},Nav);continue;}
        }
        if(Pion.Navire){
            if(Siege && OrdreHalage50(Index,CaseIndex))continue;
            if(Pion.Role30=="Transport" && !Bloquee(CaseIndex)){
                if(Distance(Pion.CaseIndex,CaseIndex)>3){Alerte=TEXT("Approchez le transport du rivage");continue;}
                Debarquer52(Index,CaseIndex);
                Alerte=TEXT("Débarquement");continue;
            }
            const bool ViseMur=MurIntact(CaseIndex);
            if(!ViseMur && Cible<0 && !Navigable(CaseIndex)){
                Alerte=TEXT("Navire · visez l’eau, une cible ennemie ou les remparts");
                continue;
            }
            if(!Cap(Pion,CaseIndex,(ViseMur||Cible>=0)?Pion.PorteeMer:0)){
                Alerte=TEXT("Destination hors de portée depuis cette mer");
                continue;
            }
            if(Siege)Halage50.Convoi.Remove(Index);
            Pion.Mur=ViseMur?CaseIndex:-1;
            Pion.Cible=ViseMur?-1:Cible;
            Alerte=ViseMur?TEXT("Bombardement du rempart"):Cible>=0?TEXT("Engagement naval"):TEXT("Cap fixé");
            continue;
        }
        Pion.Mur=(!Pion.Ouvrier && Pion.Force>0 && MurIntact(CaseIndex))?CaseIndex:-1;
        Pion.Refuge=-1;Pion.Cible = Pion.Mur>=0?-1:Cible;
        Pion.Ressource = Pion.Ouvrier && Reserve[CaseIndex] > 0 ? CaseIndex : INDEX_NONE;
        Pion.Metier=Pion.Ressource>=0?Ressource(Sol[CaseIndex]):-1;
        Pion.Retour = false;
        if(Pion.PorteeMur()>1 && Cible>=0 && AuContact40(Pion))Alerte=TEXT("Artillerie au contact · reculez pour tirer");
        if (Pion.Ouvrier && Pion.Charge > 0 && Cible == INDEX_NONE && Pion.Ressource != INDEX_NONE)
        {
            Pion.Retour = true;
            Bouger(Pion, DepotVivres(Pion));
        }
        else Bouger(Pion, CaseIndex);
    }
}

void FEmpire::Blesser41(int32& PV,int32 Degats,const TCHAR* Type,FVector2D Lieu)
{
    if(PV<=0 || Degats<=0)return;
    const int32 Avant=PV;
    PV=FMath::Max(0,PV-Degats);
    if(!Type)return; // Ouverture technique d'une breche.
    OnCombatHit.Add(FImpact41{Type,Lieu,Avant,PV,Tour});
    UE_LOG(LogTemp,Verbose,TEXT("OnCombatHit(%s, %.2f %.2f) tour=%d PV=%d->%d"),Type,Lieu.X,Lieu.Y,Tour,Avant,PV);
}

void FEmpire::Agir(int32 Index)
{
    FPion& Pion = Pions[Index];
    if (Pion.PV <= 0) return;
    FCamp& Etat = Camps[Pion.Camp];
    if (Pion.Horloge > 0) --Pion.Horloge;
    Activite30(Index);
    if(Pion.Abri30>=0)return;
    if(Pion.Navire){Naviguer(Index);return;}
    if(Pion.Guetteur){
        if(!MurIntact(Pion.CaseIndex)){Pion.PV=0;return;}
        if(Pion.Horloge>0 || !Pion.Force)return;
        int32 D=Exterieurs.Contains(Pion.CaseIndex)?7:Pion.Force==2?7:13,But=-1;
        for(int32 J=0;J<Pions.Num();++J){
            const auto& A=Pions[J];
            if(A.Camp || A.PV<=0 || A.Batiment || A.Abri30>=0)continue;
            const int32 E=Distance(Pion.CaseIndex,A.CaseIndex);
            if(E<D){D=E;But=J;}
        }
        if(But>=0){
            auto& A=Pions[But];
            Pion.Cible=But; Pion.Impact=A.CaseIndex; Pion.Feu=Tour; Pion.Horloge=19;
            Blesser41(A.PV,Pion.Force,TEXT("Fleche"),A.Pos);
        }else Pion.Cible=-1;
        return;
    }
    Pion.Face40=-1;
    const bool Centre40=Pion.Modele=="Hall";
    if(Centre40){
        const auto& R=Osman.FindChecked(TEXT("Defense40"));
        Pion.Places=R.Places;Pion.Rayon=R.Portee;
        Pion.Salve40=Algo::CountIf(Pions,[&](const FPion& U){return U.PV>0 && U.Abri30==Index && U.Ouvrier;});
        Pion.Force=R.Force*Pion.Salve40;
    }
    const bool Piece40=Pion.PorteeMur()>1;
    const bool Verrou40=Piece40 && AuContact40(Pion);
    if(Verrou40 && (Pion.Cible>=0 || Pion.Mur>=0 || !Pion.Chemin.IsValidIndex(Pion.Prochain))){
        Pion.Chemin.Reset();return;
    }
    if(Pion.Mur>=0){
        if(!MurIntact(Pion.Mur)){Pion.Mur=-1;Pion.Chemin.Reset();}
        else if(Piece40 && (Pion.Pos-Position(Pion.Mur)).SizeSquared()<4.)return;
        else if(Distance(Pion.CaseIndex,Pion.Mur)<=Pion.PorteeMur()){
            Pion.Chemin.Reset(); Frapper(Pion,Pion.Mur);return;
        }
    }
    const int32 Portee = PorteeCombat(Pion);

    const bool Reconnaitre=Pion.Eclaireur && Pion.Cible<0 && Pion.Chemin.IsValidIndex(Pion.Prochain);
    auto Ecart40=[&](const FPion& A){
        // CaseIndex reste la case de depart pendant un pas. Verifier aussi la distance reelle.
        if(Portee==1 && !A.Batiment && (A.Pos-Pion.Pos).SizeSquared()>1.000001)return 2;
        if(A.Modele=="Hall" && Portee==1)return FMath::Max(1,EcartCentre(Pion.CaseIndex,A.CaseIndex)-2);
        return Distance(Pion.CaseIndex,A.CaseIndex);
    };
    if (!Verrou40 && !Reconnaitre && Pion.Force > 0 && (!Pion.Ouvrier || Pion.Cible != INDEX_NONE))
    {
        int32 Cible = Pion.Cible;
        if (!Pions.IsValidIndex(Cible) || Pions[Cible].PV <= 0 || Pions[Cible].Abri30>=0)
        {
            Cible = INDEX_NONE;
            Pion.Cible = INDEX_NONE;
        }
        int32 Proximite = Cible != INDEX_NONE && Ecart40(Pions[Cible]) <= Portee
            ? 0 : Portee + 1;
        for (int32 Ennemi = 0; Ennemi < Pions.Num(); ++Ennemi)
        {
            const FPion& Adversaire = Pions[Ennemi];
            if (Adversaire.PV <= 0 || Adversaire.Abri30>=0 || Adversaire.Guetteur || Equipe(Adversaire.Camp)==Equipe(Pion.Camp) || (Adversaire.Navire && Portee==1)) continue;
            if(Centre40 && Adversaire.Batiment)continue;
            const int32 Ecart = Ecart40(Adversaire);
            if (Ecart < Proximite)
            {
                Proximite = Ecart;
                Cible = Ennemi;
            }
        }
        if (Cible != INDEX_NONE)
        {
            FPion& Adversaire = Pions[Cible];
            if (Ecart40(Adversaire) <= Portee)
            {
                Pion.Face40=Cible;
                if(Piece40 && (Adversaire.Pos-Pion.Pos).SizeSquared()<4.)return;
                if (Pion.Horloge == 0)
                {
                    if(Pion.PorteeMur()>1){
                        Pion.Feu=Tour;
                        Boulets.Add(FBoulet{Pion.Pos,Adversaire.Pos,Cible,-1,Pion.Sahi53?900:Pion.Force*2*(100+Etat.Bonus.FindRef("Poudre")+Etat.Bonus.FindRef("Fonte"))/300+(Etat.Acier?5:0),Tour,Pion.Modele=="Catapult"});
                    }else {
                        Pion.Feu=Tour;Pion.Impact=Adversaire.CaseIndex;Pion.Choc40=Adversaire.Batiment;
                        const int Mod=Etat.Bonus.FindRef(Portee>1?"Trait":"Lame");
                        const auto& Def=Camps[Adversaire.Camp].Bonus;
                        const int Resist=Def.FindRef(Adversaire.Modele=="Keep"?"Rempart":"Armure")+(Adversaire.Modele.StartsWith("Guard")?Def.FindRef("Cotte"):0);
                        const bool Contre=(Pion.Role30=="Pique" && Adversaire.Modele=="Rider") ||
                            (Pion.Modele=="Rider" && (Adversaire.Modele=="GuardB" || Adversaire.PorteeMur()>1)) ||
                            (Pion.Role30=="Arc" && Adversaire.Role30=="Pique") ||
                            ((Pion.Role30=="Perce" || Pion.Fusil) && Adversaire.RangMonte>=2) ||
                            (Pion.Zone && (Adversaire.Navire||Adversaire.PorteeMur()>1)) ||
                            (Pion.Role30=="Belier" && Adversaire.Batiment);
                        int Moral=0;
                        if(!Etat.Peuple.Ordre)for(const auto& Ami:Pions)if(Ami.PV>0 && Ami.Camp==Pion.Camp && Ami.Role30=="Imam" && Distance(Ami.CaseIndex,Pion.CaseIndex)<=Ami.Rayon){Moral=Ami.Gain30;break;}
                        int Dmg=FMath::Max(1,Pion.Force*(100+Mod+Moral-Resist)/100)+(Etat.Acier?5:0);
                        if(Contre)Dmg+=Dmg*Pion.Contre/100;
                        const TCHAR* Type41=Pion.Fusil?TEXT("Fusil"):Portee>1?TEXT("Fleche"):
                            Pion.Modele=="Rider"?TEXT("Cavalerie"):TEXT("Melee");
                        if(Adversaire.Sahi53 && Portee==1)Dmg*=3;
                        Blesser41(Adversaire.PV,Dmg,Type41,Adversaire.Pos);
                        if(Pion.Zone)for(auto& E:Pions)if(&E!=&Adversaire && E.PV>0 && E.Abri30<0 && Equipe(E.Camp)!=Equipe(Pion.Camp) && Distance(E.CaseIndex,Adversaire.CaseIndex)<=Pion.Zone)
                            Blesser41(E.PV,Dmg/2,TEXT("Zone"),E.Pos);
                    }
                    Pion.Horloge = Pion.Sahi53?90:Centre40?Osman.FindChecked(TEXT("Defense40")).Temps:Pion.Zone?22:Pion.Modele=="Catapult"?14:Pion.PorteeMur()>1?11:Pion.Fusil?8:6;
                }
                return;
            }
            if (!Pion.Batiment && (Pion.Destination != Adversaire.CaseIndex ||
                (Pion.Prochain >= Pion.Chemin.Num() && Tour % 19 == Index % 19)))
            {
                Bouger(Pion, Adversaire.CaseIndex);
            }
        }
    }
    if (Pion.Batiment) return;

    if (Pion.Chemin.IsValidIndex(Pion.Prochain))
    {
        const int32 CaseSuivante = Pion.Chemin[Pion.Prochain];
        if (Bloquee(CaseSuivante))
        {
            Bouger(Pion, Pion.Destination);
            return;
        }
        const FVector2D But = Position(CaseSuivante);
        const double Denivele = FMath::Abs(Hauteur[CaseSuivante] - Hauteur[Pion.CaseIndex]);
        const double VitesseBase = Pion.Sahi53?.075:Pion.Modele == TEXT("Rider") ?
            (Pion.Eclaireur ? .50 : Pion.RangMonte==1?.44:Pion.RangMonte==3?.29:.36) * (1.0 + (Etat.Peuple.BonusCavalerie+Etat.Bonus.FindRef("Haras")) / 100.0) : (Pion.Ouvrier ? 1.0/3.0 : 0.20);
        const double Vitesse = VitesseBase /
            (1.0 + Denivele / 190.0 + (Sol[CaseSuivante] == 3 ? 0.3 : 0.0));
        const FVector2D Ecart = But - Pion.Pos;
        if (Ecart.Size() <= Vitesse + 1.e-6)
        {
            Pion.Pos = But;
            Pion.CaseIndex = CaseSuivante;
            ++Pion.Prochain;
        }
        else Pion.Pos += Ecart.GetSafeNormal() * Vitesse;
        return;
    }

    if (!Pion.Ouvrier || Pion.Ressource == INDEX_NONE) return;
    const int32 Centre = DepotVivres(Pion);
    if (Pion.Retour)
    {
        if (EcartCentre(Pion.CaseIndex,Centre)!=3 || Bloquee(Pion.CaseIndex))
        {
            if (Tour % 37 == Index % 37) Bouger(Pion, Centre);
            return;
        }
        const int32 Type = Pion.TypeCharge;
        if (Pion.Charge > 0 && Type != INDEX_NONE)
        {
            const int Gain=Etat.Bonus.FindRef(Type==0?"Nourriture":Type==1?"Bois":"Minerai")+Etat.Bonus.FindRef(Type==0?"Irrigation":Type==1?"Scie":"Puits");
            Etat.Stock[Type] += Pion.Charge*(100+Gain)/100 + (Type == 2 ? Pion.Charge * Etat.Peuple.BonusOr / 100 : 0)
                + (Etat.Foire > 0 ? Pion.Charge / 2 : 0);
        }
        Pion.Viande=false;
        Pion.Charge = 0;
        Pion.TypeCharge = INDEX_NONE;
        Pion.Retour = false;
        if (Reserve[Pion.Ressource] > 0) Bouger(Pion, Pion.Ressource);
        else{
            const int Source=Pion.Ressource;
            Pion.Ressource=INDEX_NONE;
            if(Pion.Metier>=0){
                int Q=ChercherRessource(Source,Pion.Metier);
                if(Pion.Metier==0){
                    int D=15;
                    for(int M:Moutons)if(M>=0 && Restant(M)>0 && Distance(M,Source)<D){Q=M;D=Distance(M,Source);}
                }
                if(Q>=0 && Distance(Q,Source)<=14){
                    Bouger(Pion,Q);
                    if(!Pion.Chemin.IsEmpty() || Distance(Q,Pion.CaseIndex)<=1)Pion.Ressource=Q;
                }
                if(Pion.Ressource<0 && !Pion.Camp)Alerte=TEXT("Gisement épuisé • villageois disponible près du centre");
            }
        }
        return;
    }

    if (Distance(Pion.CaseIndex, Pion.Ressource) > 1)
    {
        if (Tour % 41 == Index % 41) Bouger(Pion, Pion.Ressource);
        return;
    }
    if (Pion.Horloge > 0) return;
    const int Animal=Moutons.IndexOfByKey(Pion.Ressource);
    if(Animal>=0 && !Brebis[Animal].Sol){
        auto& B=Brebis[Animal];
        if(B.Berger>=0)return;
        if(!Pion.Camp && B.Camp!=0)DernierRalliement=Tour;
        B.Camp=Pion.Camp;
        if(!Guider(Animal,Centre,Index)){
            Pion.Ressource=-1;
            if(!Pion.Camp)Alerte=TEXT("Aucun chemin de retour pour ce mouton");
        }
        return;
    }
    const int32 TypeRecolte = Ressource(Sol[Pion.Ressource]);
    if (Pion.Charge > 0 && Pion.TypeCharge != TypeRecolte)
    {
        Pion.Retour = true;
        Bouger(Pion, Centre);
        return;
    }
    const int32 Recolte = FMath::Min(6, Reserve[Pion.Ressource]);
    Reserve[Pion.Ressource] -= Recolte;
    if(!Reserve[Pion.Ressource] && Champs30.Contains(Pion.Ressource))Sol[Pion.Ressource]=0;
    if(!Reserve[Pion.Ressource] && Animal>=0){
        Sol[Pion.Ressource]=Brebis[Animal].Fond;
        Moutons[Animal]=-1;
    }
    if(Animal>=0 && Recolte>0)Pion.Viande=true;
    Pion.Charge += Recolte;
    Pion.TypeCharge = TypeRecolte;
    Pion.Horloge = 5;
    if (Pion.Charge >= 24*(100+Etat.Bonus.FindRef("Charge"))/100 || Reserve[Pion.Ressource] == 0)
    {
        Pion.Retour = true;
        Bouger(Pion, Centre);
    }
}

int32 FEmpire::MeilleurRival() const
{
    int Score=0;
    for(int C=1;C<NbCamps;++C)if(Equipe(C) && Pions[Camps[C].Centre].PV>0)Score=FMath::Max(Score,Points[Equipe(C)]);
    return Score;
}

FColor FEmpire::Teinte(int32 C) const
{
    static const FColor Tons[]={{9,171,166},{215,53,43},{51,118,241},{249,203,45},{80,182,62},{146,77,222},{244,124,39},{239,104,181}};
    return Tons[FMath::Clamp(Solo.Couleurs[C],0,7)];
}

int32 FEmpire::Ennemi(int32 C) const
{
    int Meilleur=INDEX_NONE,D=MAX_int32;
    for(int I=0;I<NbCamps;++I){
        int J=Camps[I].Centre;
        if(Equipe(I)==Equipe(C) || Pions[J].PV<=0)continue;
        int E=Distance(Pions[J].CaseIndex,Pions[Camps[C].Centre].CaseIndex);
        if(E<D){D=E;Meilleur=J;}
    }
    return Meilleur;
}

bool FEmpire::TesterSolo() const
{
    FEmpire S=*this;
    for(int C=0;C<NbCamps;++C){
        if(Population(C)!=5 || Equipe(Pions[Ennemi(C)].Camp)==Equipe(C))return false;
        S.Renforts=500;
    }
    if(S.Capacite(0)!=Solo.Plafond || (Solo.Taille && !Bloquee(0)))return false;
    S.Renforts=0;
    for(int I=0;I<450;++I)S.Pas(false);
    for(int C=1;C<NbCamps;++C){
        UE_LOG(LogTemp,Display,TEXT("SOLO35 camp=%d team=%d population=%d"),C,Equipe(C),S.Population(C));
        if(S.Population(C)<=5)return false;
    }
    S=*this;
    S.Pions[Camps[1].Centre].PV=0; S.Pas(false);
    if(Solo.Renfort){
        if(S.Fin!=-1 || S.Ennemi(0)!=Camps[NbCamps-1].Centre)return false;
        S.Pions[Camps[NbCamps-1].Centre].PV=0; S.Pas(false);
    }
    if(S.Fin!=0)return false;
    S=*this;
    S.Pions[Camps[0].Centre].PV=0; S.Pas(false);
    if(Solo.Allie){
        if(S.Fin!=-1)return false;
        S.Pions[Camps[2].Centre].PV=0; S.Pas(false);
    }
    return S.Fin==1;
}

void FEmpire::IA30(int Camp){
#include "Strategie30.inl"
}
#include "Expedition52.inl"

void FEmpire::IA(int32 Camp)
{
    const bool OutreMer=!Rives52.IsEmpty() && Expedition52(Camp,Ennemi(Camp));
    if(!Camps[Camp].Peuple.Ordre && !Siege){IA30(Camp);return;}
    FCamp& Etat = Camps[Camp];
    const int32 Base = Pions[Etat.Centre].CaseIndex;
    const int32 NombreOuvriers = Compter(Camp, TEXT("Worker"));
    const int32 Soldats = Population(Camp) - NombreOuvriers;
    int32 Menace = INDEX_NONE;
    int32 Proximite = 11;
    int32 Ouvrier = 0;
    for (int32 Index = 0; Index < Pions.Num(); ++Index)
    {
        FPion& Pion = Pions[Index];
        if (Pion.PV <= 0 || Pion.Navire) continue;
        if (Pion.Camp != Camp)
        {
            if(Equipe(Pion.Camp)==Equipe(Camp))continue;
            const int32 Ecart = Distance(Pion.CaseIndex, Base);
            if (!Pion.Batiment && !Pion.Ouvrier && Ecart < Proximite)
            {
                Menace = Index;
                Proximite = Ecart;
            }
            continue;
        }
        if (!Pion.Ouvrier) continue;
        const int32 Type = Ouvrier % 6 == 4 ? 0 : (Ouvrier % 6 == 5 ? 1 : Ouvrier % 6);
        ++Ouvrier;
        if (Pion.Ressource != INDEX_NONE || Pion.Retour || Pion.Chemin.IsValidIndex(Pion.Prochain)) continue;
        Pion.Metier=Type;
        Pion.Ressource = ChercherRessource(Base, Type);
        if (Pion.Ressource != INDEX_NONE) Bouger(Pion, Pion.Ressource);
    }

    auto Construire = [this, Camp, Base](int32 Action)
    {
        if (!Camps[Camp].Files[0].IsEmpty()) return;
        const int32 Sens=Camp==0?1:-1;
        for(int32 Rayon=5;Rayon<=11;++Rayon)
        for(int32 J=0;J<8*Rayon;++J)
        {
            const int32 K=(J+Action*Rayon*2+Rayon)%(8*Rayon);
            const int32 Bord=K/(2*Rayon), T=K%(2*Rayon)-Rayon;
            const int32 DX=Bord==0?T:Bord==1?Rayon:Bord==2?-T:-Rayon;
            const int32 DY=Bord==0?-Rayon:Bord==1?T:Bord==2?Rayon:-T;
            const int32 Index=Base+Sens*DX+DY*Largeur;
            if(Sol[Index]!=0 || Bloquee(Index) || !EspaceLibre(Index,Action))continue;
            Planifier(Camp, Action, Index);
            return;
        }
    };

    if (Compter(Camp, TEXT("House")) == 0 || Population(Camp) + 2 >= Capacite(Camp))
        Construire(4);
    if (Compter(Camp, TEXT("Barracks")) == 0) Construire(5);
    if (Etat.Age >= 2 && Compter(Camp, TEXT("Bazaar")) == 0) Construire(6);
    if (Etat.Age >= 3 && Compter(Camp, TEXT("Keep")) == 0) Construire(7);
    if (Etat.Age >= 4 && Etat.Stock[1] > 300 && Tour < 3300) Construire(12);

    if (Etat.Age < 4)
    {
        if (Etat.Files[2].IsEmpty()) Planifier(Camp, 0, INDEX_NONE);
    }
    else if (Etat.Files[2].IsEmpty())
    {
        if (!Etat.Acier) Planifier(Camp, 11, INDEX_NONE);
        else if (Etat.Foire == 0) Planifier(Camp, 3, INDEX_NONE);
    }
    if (Etat.Age == 2 && Etat.Files[2].IsEmpty() && Etat.Foire == 0 && Etat.Stock[2] >= 100)
    {
        Planifier(Camp, 3, INDEX_NONE);
    }

    if (Etat.Files[1].IsEmpty())
    {
        if (NombreOuvriers < 6 && (NombreOuvriers < 4 || Etat.Stock[0] >= 85))
        {
            Planifier(Camp, 1, INDEX_NONE);
        }
        else if (Etat.Age == 4 || Menace != INDEX_NONE || ((Soldats < 2 || (OutreMer && Etat.Age>=2 && Soldats<6)) && Etat.Stock[0] >= 125))
        {
            const int32 Arme = Etat.Age == 4 && Compter(Camp, TEXT("Cannon")) < 4 ? 10 :
                (Etat.Age >= 2 ? 8 : 2);
            if (!Planifier(Camp, Arme, INDEX_NONE)) Planifier(Camp, 2, INDEX_NONE);
        }
    }

    if(OutreMer)return;
    const bool Offensive = Etat.Age == 4 && (Soldats >= 4 || (Soldats > 0 && Tour > 3300));
    for (int32 Index = 0; Index < Pions.Num(); ++Index)
    {
        FPion& Pion = Pions[Index];
        if (Pion.Camp != Camp || Pion.PV <= 0 || Pion.Ouvrier || Pion.Batiment || Pion.Navire || Pion.Mur>=0) continue;
        if(Pions.IsValidIndex(Pion.Face40) && Pions[Pion.Face40].PV>0 && Pions[Pion.Face40].Abri30<0)continue;
        if (Menace != INDEX_NONE || Offensive)
        {
            const int32 Cible = Menace != INDEX_NONE ? Menace : Ennemi(Camp);
            if (Pion.Cible != Cible)
            {
                Pion.Cible = Cible;
                Bouger(Pion, Pions[Cible].CaseIndex);
            }
        }
        else if (Pion.Cible != INDEX_NONE && Distance(Pion.CaseIndex, Base) > 5)
        {
            Pion.Cible = INDEX_NONE;
            Bouger(Pion, Base);
        }
        else if (Pion.Cible != INDEX_NONE && !Offensive && Menace == INDEX_NONE)
        {
            Pion.Cible = INDEX_NONE;
        }
    }
}

FEmpire::FConseil FEmpire::Conseil() const
{
    FConseil C;
    const auto& Camp=Camps[0];
    const int32 Niveau=FMath::Clamp(Camp.Age-1,0,3);
    const TCHAR* Or[]={
        TEXT("Réservez le bois de la maison et récoltez des vivres."),
        TEXT("Profitez du bonus minier pour financer l’âge III et les janissaires."),
        TEXT("Gardez de l’or pour l’âge IV et de la pierre pour le Hisar."),
        TEXT("La Tophane forme le Şahi. La mosquée soigne vos troupes.")};
    const TCHAR* Cheval[]={
        TEXT("Gardez du bois pour la maison et des vivres pour les recrues."),
        TEXT("Élevez une écurie pour vos cavaliers avant le prochain âge."),
        TEXT("Réservez la pierre du château pour les chevaliers royaux."),
        TEXT("Préservez les vivres de la cavalerie et le bois des bombardiers.")};
    const TCHAR* Defense[]={
        TEXT("Coupez du bois pour la maison et une caserne près du gué."),
        TEXT("Réservez l’or de l’âge III avant de former les hallebardiers."),
        TEXT("Exploitez la pierre pour fortifier le passage et atteindre l’âge IV."),
        TEXT("Protégez les carrières pour financer le palais et les forts.")};
    C.Priorite=Camp.Peuple.BonusOr>0?Or[Niveau]:Camp.Peuple.BonusCavalerie>0?Cheval[Niveau]:Defense[Niveau];
    if(Niveau==3)
    {
        const auto* Monument=Regle(12,0);
        C.Action=Monument && Pions.ContainsByPredicate([Monument](const FPion& P){
            return P.Camp==0 && P.PV>0 && P.Nom==Monument->Nom;
        })?10:12;
    }
    const auto* R=Regle(C.Action,0);
    if(!R)return C;
    C.Objectif=R->Nom;
    const auto& File=Camp.Files[TypeFile(*R)];
    for(int i=0;i<File.Num();++i)if(File[i].Action==C.Action)
    {
        C.Etat=i?TEXT("En attente dans la file"):FString::Printf(TEXT("En cours   ·   %d s restantes"),(File[i].Temps+4)/5);
        return C;
    }
    for(int i=0;i<4;++i)C.Prix[i]=Cout(*R,i);
    FString Manque=Blocage(0,*R);
    C.Disponible=Manque.IsEmpty();
    C.Etat=C.Disponible?FString::Printf(TEXT("Prêt   ·   %d s"),(R->Temps+4)/5):TEXT("Il manque   ·   ")+Manque;
    return C;
}

void FEmpire::MajInterface()
{
    const FCamp& Etat = Camps[0];
    Age = Etat.Age;
    Stock = Etat.Stock;
    Pop = Population(0);
    Limite = Capacite(0);
    Actions.Reset();
    for (int32 Action = 0; Action < (Etat.Peuple.Ordre==0?70:28); ++Action)
    {
        const FRegleEmpire* Donnee = Regle(Action, 0);
        if (!Donnee)
        {
            Actions.Add(TEXT("Âge des Empires atteint"));
            continue;
        }

        TArray<FString> Detail;
        for (int32 Index = 0; Index < 4; ++Index)
        {
            const int32 Prix = Cout(*Donnee, Index);
            if (Prix > 0) Detail.Add(FString::Printf(TEXT("%d %s"), Prix, Ressources[Index]));
        }
        Detail.Add(FString::Printf(TEXT("%d s"), (Donnee->Temps + 4) / 5));
        FString Libelle = Donnee->Nom + TEXT(" · ") + FString::Join(Detail, TEXT(", "));
        const FString Manque = Blocage(0, *Donnee);
        if (!Manque.IsEmpty()) Libelle += TEXT(" · manque ") + Manque;
        if (Action == 3 && Etat.Foire > 0) Libelle += TEXT(" · en cours");
        if (Action == 11 && Etat.Acier) Libelle += TEXT(" · acquis");
        Actions.Add(MoveTemp(Libelle));
    }

    TArray<FString> Files;
    for (const TArray<FCommande>& File : Etat.Files)
    {
        if (File.IsEmpty()) continue;
        if (const FRegleEmpire* Donnee = Regle(File[0].Action, 0))
        {
            Files.Add(FString::Printf(TEXT("%s %d s (%d)"),
                *Donnee->Nom, (File[0].Temps + 4) / 5, File.Num()));
        }
    }
    if (Etat.Foire > 0)
    {
        Files.Add(FString::Printf(TEXT("Foire +50 %% · %d s"), (Etat.Foire + 4) / 5));
    }
    FileInfo = Files.IsEmpty() ? TEXT("Aucune commande en cours") : FString::Join(Files, TEXT("  /  "));
}

void FEmpire::Pas(bool AutoJoueur)
{
    OnCombatHit.Reset();
    if (Fin >= 0 || !Pions.IsValidIndex(Camps[1].Centre)) return;
    ++Tour;
    Transhumance();
    for(int32 I=Boulets.Num()-1;I>=0;--I){
        const auto& B=Boulets[I];
        if(Tour-B.Depart==Vol){
            const TCHAR* Type41=B.Pierre?TEXT("Pierre"):TEXT("Canon");
            if(B.Mur>=0)Percer(B.Mur,B.Degats,Type41);
            else if(Pions.IsValidIndex(B.Cible)){
                auto& P=Pions[B.Cible]; if(P.Abri30<0)Blesser41(P.PV,B.Degats,Type41,P.Pos);
            }
        }
        if(Tour-B.Depart>=Vol+2)Boulets.RemoveAtSwap(I);
    }
    const int Cycle=Solo.Difficulte==0?27:Solo.Difficulte==2?11:17;
    for (int32 Camp = 0; Camp < NbCamps; ++Camp)
    {
        if (Camps[Camp].Foire > 0) --Camps[Camp].Foire;
        Produire(Camp);
        if ((!Siege || !Camp) && (Camp > 0 || AutoJoueur) && Tour % Cycle == (Camp * 3)%Cycle && Ennemi(Camp)>=0) IA(Camp);
    }
    if(Siege)Siege53();
    if(Siege && MarcheOuverte && Tour%15==1){
        for(auto& G:Pions)if(G.Camp && G.PV>0 && !G.Navire && !G.Batiment && !G.Guetteur){
            int32 D=G.Nom==TEXT("Garde urbaine")?7:10;
            G.Cible=INDEX_NONE;
            for(int32 J=0;J<Pions.Num();++J){
                const auto& A=Pions[J];
                if(A.Camp||A.PV<=0||A.Navire||A.Abri30>=0)continue;
                const int32 E=Distance(G.CaseIndex,A.CaseIndex);
                if(E<D){D=E;G.Cible=J;}
            }
        }
    }
    for (int32 Index = 0; Index < Pions.Num(); ++Index) Agir(Index);
    if(Siege && !MarcheOuverte){
        for(const auto& Pair:Murs)if(Pair.Value.PV<=0 && !Exterieurs.Contains(Pair.Key)){MarcheOuverte=true;break;}
        auto& Palais=Pions[Camps[1].Centre];
        if(!MarcheOuverte && Palais.PV<=0){
            Palais.PV=1;
            Alerte=TEXT("Ouvrez une brèche pour faire tomber le palais");
        }
    }
    for(int Camp=0;Camp<NbCamps;++Camp)if(Pions[Camps[Camp].Centre].PV<=0 && !Camps[Camp].Peuple.Ordre){
        int Relais=Pions.IndexOfByPredicate([Camp](const FPion& B){return B.Camp==Camp && B.Planche==1 && B.PV>0;});
        if(Relais>=0)Camps[Camp].Centre=Relais;
    }
    bool Vivant[8]={};
    for(int C=0;C<NbCamps;++C)Vivant[Equipe(C)]|=Pions[Camps[C].Centre].PV>0;
    bool Opposition=false;
    for(int E=1;E<NbCamps;++E)Opposition|=Vivant[E];
    if (!Vivant[0])
    {
        Fin = 1;
        Alerte = TEXT("Défaite · votre centre a été détruit");
    }
    else if (!Opposition)
    {
        Fin = 0;
        Alerte = Siege?TEXT("Victoire · Constantinople est prise"):TEXT("Victoire · le centre adverse a été détruit");
    }
    if(Siege && Fin<0 && Tour>=FinDesMarches){
        Fin=1;
        Alerte=TEXT("Le siège est levé · Constantinople a tenu quinze minutes");
    }
    if(Marches && Fin<0 && Tour%5==0)
    {
        int32 Presence[3][8]={};
        for(const auto& P:Pions)
        {
            if(P.PV<=0 || P.Ouvrier || P.Batiment || P.Navire)continue;
            const int32 X=P.CaseIndex%Largeur;
            if(X<FPaysage::DebutMarches() || X>=FPaysage::FinMarches()) continue;
            const int32 Secteur=FMath::Clamp((P.CaseIndex/Largeur)*3/FPaysage::Profondeur,0,2);
            ++Presence[Secteur][Equipe(P.Camp)];
        }
        for(const auto& Zone:Presence){
            int Force=0,Leader=-1;
            for(int E=0;E<NbCamps;++E)if(Vivant[E]){
                if(Zone[E]>Force){Force=Zone[E];Leader=E;}
                else if(Zone[E]==Force)Leader=-1;
            }
            if(Leader>=0)++Points[Leader];
        }
        if(Tour>=FinDesMarches){
            int Record=-1,Leader=-1;
            for(int E=0;E<NbCamps;++E)if(Vivant[E]){
                if(Points[E]>Record){Record=Points[E];Leader=E;}
                else if(Points[E]==Record)Leader=-1;
            }
            if(Leader>=0){
                Fin=Leader==0?0:1;
                Alerte=FString::Printf(TEXT("Contrôle des marches   %d  /  %d"),Points[0],MeilleurRival());
            }
        }
    }
    MajInterface();
}

int FEmpire::PorteeCombat(const FPion& Pion) const
{
    const auto& Etat=Camps[Pion.Camp];
    return Pion.Rayon ? Pion.Rayon+(Pion.Zone?Etat.Bonus.FindRef("Calibre"):Pion.Modele=="GuardB"?Etat.Bonus.FindRef("Visee"):0) : Pion.Modele == TEXT("Cannon") ? 8 : Pion.Modele=="Catapult"?7:Pion.Modele=="Falconet"||Pion.Fusil?5:
        (Pion.Modele == TEXT("GuardB") || Pion.Batiment ? 3 : 1);
}

bool FEmpire::Tester()
{
    TArray<int32> Terrain, Altitude;
    Terrain.Init(0, NombreCases);
    Altitude.Init(0, NombreCases);
    for (const int32 X : {FPaysage::BaseOuest.X, FPaysage::BaseEst.X})
    {
        for (int32 Type = 0; Type < 4; ++Type)
        {
            Terrain[(FPaysage::BaseOuest.Y - 4 + Type * 3) * Largeur + X - 4] = Type + 4;
            Terrain[(FPaysage::BaseOuest.Y - 4 + Type * 3) * Largeur + X + 4] = Type + 4;
        }
    }

    const TArray<FString> Noms = Peuples();
    if (Noms.Num() < 3 || Noms[0] != TEXT("Ottomans") || Noms[1] != TEXT("Français") ||
        Noms[2] != TEXT("Germains")) return false;

    FEmpire Commerce;
    if (!Commerce.Init(0, Terrain, Altitude)) return false;
    for(int Peuple=0;Peuple<Noms.Num();++Peuple)
    {
        FEmpire Exemple;
        if(!Exemple.Init(Peuple,Terrain,Altitude))return false;
        for(int Niveau=1;Niveau<=4;++Niveau)
        {
            Exemple.Camps[0].Age=Niveau;
            auto Guide=Exemple.Conseil();
            auto* R=Exemple.Regle(Niveau==4?12:0,0);
            if(!R || Guide.Objectif!=R->Nom || Guide.Priorite.IsEmpty())return false;
            for(int i=0;i<4;++i)if(Guide.Prix[i]!=Cout(*R,i))return false;
        }
    }
    {
        FEmpire Epreuve=Commerce;
        Epreuve.Tour=FinDesMarches-1;
        Epreuve.Pas(false);
        if(Epreuve.Fin!=-1 || Epreuve.Points[0] || Epreuve.Points[1])return false;
        const int32 CaseTest=(FPaysage::DebutMarches()+FPaysage::FinMarches())/2+Largeur*FPaysage::BaseOuest.Y;
        Epreuve.Creer(0,Epreuve.Regles.FindChecked(TEXT("Guard")),CaseTest);
        FEmpire Libre=Epreuve;
        Libre.Marches=false;
        for(int i=0;i<5;i++){Epreuve.Pas(false);Libre.Pas(false);}
        if(Epreuve.Fin!=0 || Epreuve.Points[0]!=1 || Libre.Fin!=-1 || Libre.Points[0])return false;
    }
    FCamp& Camp = Commerce.Camps[0];
    Camp.Age = 2;
    const int32 Base = Commerce.Pions[Camp.Centre].CaseIndex;
    const int32 Villageois = Camp.Centre + 1;
    const int32 Bois = Base - 4 * Largeur - 4;
    const int32 PlaceMarche = Base + 5;
    if(Commerce.EspaceLibre(Base+2,6) || !Commerce.EspaceLibre(PlaceMarche,6))return false;
    {
        FEmpire Recrues=Commerce;
        Recrues.Ordre({Camp.Centre},Bois);
        const int32 Avant=Recrues.Pions.Num();
        if(!Recrues.Planifier(0,1,Base))return false;
        for(int I=0;I<65 && Recrues.Pions.Num()==Avant;++I)Recrues.Pas(false);
        const bool Affecte=Recrues.Pions.Num()>Avant && Recrues.Pions[Avant].Ressource==Bois;
        UE_LOG(LogTemp,Display,TEXT("RTS_RALLIEMENT %d"),Affecte);
        if(!Affecte)return false;
    }
    // Deux cases planes en six pas, même avec une réévaluation économique.
    {
        FEmpire Marche=Commerce;
        auto& Pieton=Marche.Pions[Villageois];
        Pieton.Pos=Position(Base+1);
        Pieton.CaseIndex=Base+1;
        Marche.Ordre({Villageois},Base+3);
        Marche.IA(0);
        if(Pieton.Destination!=Base+3)return false;
        for(int32 I=0;I<6;++I)Marche.Agir(Villageois);
        if(Pieton.CaseIndex!=Base+3)return false;
        int32 E=Marche.Pions.IndexOfByPredicate([](const FPion& P){return P.Eclaireur && P.Camp==0;});
        if(E<0 || Marche.Pions[E].Modele!=TEXT("Rider"))return false;
        const int32 But=Marche.Pions[E].CaseIndex+2;
        Marche.Ordre({E},But);
        for(int32 I=0;I<4;++I)Marche.Agir(E);
        if(Marche.Pions[E].CaseIndex!=But)return false;
    }
    Commerce.Creer(0, Commerce.Regles.FindChecked(TEXT("Bazaar")), PlaceMarche);
    if (!Commerce.Planifier(0, 3, INDEX_NONE)) return false;
    for (int32 Etape = 0; Etape < Commerce.Regle(3, 0)->Temps; ++Etape) Commerce.Produire(0);
    if (Camp.Foire != 300) return false;

    for(int Direction:{1,-1,Largeur,-Largeur,Largeur+1,Largeur-1,-Largeur+1,-Largeur-1,0}){
        FEmpire Essai=Commerce;
        Essai.Camps[0].Foire=0;
        auto& V=Essai.Pions[Villageois];
        int Sens=Direction?Direction:-Largeur;
        for(int Y=-7;Y<=7;++Y)for(int X=-7;X<=7;++X){
            int Q=Base+X+Y*Largeur;
            Essai.Sol[Q]=0;Essai.Hauteur[Q]=0;
        }
        for(auto& Autre:Essai.Pions)if(&Autre!=&V && Autre.CaseIndex!=Base && EcartCentre(Autre.CaseIndex,Base)<=7)Autre.PV=0;
        V.CaseIndex=Base+6*Sens;V.Pos=Position(V.CaseIndex);
        V.Metier=V.TypeCharge=1;V.Ressource=V.CaseIndex;V.Charge=24;V.Retour=true;
        Essai.Sol[V.Ressource]=5;Essai.Reserve[V.Ressource]=180;
        Essai.Bouger(V,Base);
        if(!Direction){
            Essai.Sol[Base+3*Sens]=1; // obstacle apparu en cours de trajet
        }
        int Avant=Essai.Camps[0].Stock[1];
        for(int T=0;T<70 && V.Charge;++T)Essai.Agir(Villageois);
        if(V.Charge || Essai.Camps[0].Stock[1]!=Avant+24 || V.Destination!=V.Ressource ||
            (Direction?V.CaseIndex!=Base+3*Sens:V.CaseIndex/Largeur!=Base/Largeur-3 || V.CaseIndex==Base+3*Sens))return false;
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_DEPOT25 faces=4 angles=4 obstacle=1"));
    auto DeposerApresReaffectation = [&Commerce, &Camp, Base, Villageois, Bois](int32 GainAttendu)
    {
        FPion& Pion = Commerce.Pions[Villageois];
        Pion.CaseIndex = Base + 1;
        Pion.Pos = Position(Pion.CaseIndex);
        Pion.Charge = 24;
        Pion.TypeCharge = 2;
        const int32 AvantOr = Camp.Stock[2];
        const int32 AvantBois = Camp.Stock[1];
        Commerce.Ordre({Villageois}, Bois);
        for(int T=0;T<50 && Pion.Charge>0;++T)Commerce.Agir(Villageois);
        return EcartCentre(Pion.CaseIndex,Base)==3 && Pion.Charge == 0 && Pion.Destination == Bois &&
            Camp.Stock[2] - AvantOr == GainAttendu && Camp.Stock[1] == AvantBois;
    };
    if (!DeposerApresReaffectation(42)) return false;
    Camp.Foire = 1;
    Commerce.Pas();
    if (Camp.Foire != 0 || !DeposerApresReaffectation(30)) return false;

    for (int32 Gagnant = 0; Gagnant < 2; ++Gagnant)
    {
        FEmpire Partie;
        if (!Partie.Init(Gagnant, Terrain, Altitude)) return false;
        Partie.Marches=false;
        // Réserves suffisantes pour quatre âges sur ce terrain de test à deux gisements par type.
        for(auto& Q:Partie.Reserve)if(Q>0)Q=9000;
        for (int32 Etape = 0; Etape < 4800 && Partie.Fin < 0; ++Etape)
        {
            Partie.Pas(true);
            if (Partie.Camps[0].Age == 4 && Partie.Camps[1].Age == 4) break;
        }
        UE_LOG(LogTemp,Display,TEXT("RTS_PROGRESSION ages=%d,%d fin=%d"),Partie.Camps[0].Age,Partie.Camps[1].Age,Partie.Fin);
        if (Partie.Camps[0].Age != 4 || Partie.Camps[1].Age != 4 || Partie.Fin >= 0) return false;

        // Isoler la résolution du combat après la progression autonome des deux villages.
        const int32 Perdant = 1 - Gagnant;
        const int32 Centre = Partie.Camps[Perdant].Centre;
        Partie.Pions[Centre].PV = 1;
        // Position de batterie dégagée, hors de la cour et de la zone de contact.
        int Place=INDEX_NONE;
        for(int D=4;D<=7 && Place<0;++D)for(int Axe:{1,-1,Largeur,-Largeur}){
            const int Q=Partie.Pions[Centre].CaseIndex+D*Axe;
            if(!Partie.Bloquee(Q) && !Partie.Pions.ContainsByPredicate([&](const FPion& U){
                return U.PV>0 && U.Camp==Perdant && (U.Pos-Position(Q)).SizeSquared()<4.;
            })){Place=Q;break;}
        }
        if (Place == INDEX_NONE) return false;
        const int32 Canon = Partie.Creer(Gagnant, Partie.Regles.FindChecked(TEXT("Cannon")), Place);
        Partie.Pions[Canon].Cible = Centre;
        for(int T=0;T<=Vol && Partie.Fin<0;++T)Partie.Pas(true);
        if (Partie.Fin != Gagnant) return false;
    }
    return true;
}


bool FEmpire::ArsenalTest()
{
    auto& C=Camps[0];
    C.Stock={2000,2000,2000,2000};
    C.Age=4;
    int Base=Pions[C.Centre].CaseIndex;
    if(Planifier(0,9,Base)||Planifier(0,8,Base)||Planifier(0,18,Base))return false;
    for(auto T: {TPair<int,int>(4,-9),TPair<int,int>(4,-7),TPair<int,int>(5,-3),TPair<int,int>(17,2),TPair<int,int>(7,7)}){
        int Q=Base+T.Value-6*Largeur;
        if(T.Key==4)Q=Base+(T.Value+9)+7*Largeur;
        if(T.Key==5)Q=Base-6+3*Largeur;
        Creer(0,*Regle(T.Key,0),Q);
    }
    if(!Blocage(0,*Regle(8,0)).IsEmpty()||!Blocage(0,*Regle(9,0)).IsEmpty())return false;
    for(int Rang=1;Rang<=3;++Rang){
        FEmpire Epreuve=*this;
        auto& Etat=Epreuve.Camps[0];
        int Id=Rang==1?9:Rang==2?20:21;
        int Q=Epreuve.Pions.FindByPredicate([](const FPion& B){return !B.Camp && B.Modele=="Stable";})->CaseIndex;
        Etat.Age=Rang;
        if(Epreuve.Commander(Id,Q))return false;
        Etat.Age=Rang+1;
        if(!Epreuve.Commander(Id,Q))return false;
        for(int T=0;T<125;++T)Epreuve.Produire(0);
        const auto& Recrue=Epreuve.Pions.Last();
        if(Recrue.RangMonte!=Rang || Distance(Q,Recrue.CaseIndex)>8)return false;
        UE_LOG(LogTemp,Display,TEXT("RTS_CAV26 %s age=%d pv=%d attaque=%d"),*Recrue.Nom,Etat.Age,Recrue.PV,Recrue.Force);
    }
    int Elite=-1;
    for(int Id:{8,9,18,19,10,2}){
        const auto& R=*Regle(Id,0);
        const int Q=Pions.FindByPredicate([&](const FPion& B){return !B.Camp && B.Modele==R.Requis;})->CaseIndex;
        int N=Pions.Num();
        if(!Commander(Id,Q))return false;
        for(int T=0;T<R.Temps+2;++T)Produire(0);
        if(Pions.Num()!=N+1||Pions.Last().Nom!=R.Nom||Distance(Q,Pions.Last().CaseIndex)>8)return false;
        if(Id==8)Elite=N;
    }
    MajInterface();
    UE_LOG(LogTemp,Display,TEXT("RTS_ARSENAL24 %s recrues=6 fusil=%d"),*Regle(7,0)->Nom,Pions[Elite].Fusil);
    FEmpire Duel=*this;
    const int Q=Duel.Pions[Elite].CaseIndex;
    const int But=Duel.Creer(1,Duel.Regles.FindChecked(TEXT("Guard")),Q+5);
    Duel.Pions[Elite].Cible=But;
    if(C.Peuple.Ordre==0){
        int Avant=Duel.Pions[But].PV;
        Duel.Agir(Elite);
        if(Duel.Pions[Elite].Impact!=Q+5||Duel.Pions[But].PV>=Avant)return false;
    }
    const int Cat=Duel.Pions.IndexOfByPredicate([](const FPion& P){return P.Modele=="Catapult";});
    Duel.Pions[But].CaseIndex=Duel.Pions[Cat].CaseIndex+6;
    Duel.Pions[But].Pos=Position(Duel.Pions[But].CaseIndex);
    Duel.Pions[Cat].Cible=But;
    Duel.Agir(Cat);
    if(FParse::Param(FCommandLine::Get(),TEXT("Revue26"))){
        int J=0;
        for(int Id:{9,20,21,8,2}){
            int PlaceRevue=Base+12*Largeur+J++-2;
            Creer(0,*Regle(Id,0),PlaceRevue);
        }
    }
    return Duel.Boulets.Num() && Duel.Boulets.Last().Pierre;
}

#include "Combat41.inl"
#include "Osmanli30.inl"

#include "EtatSolo36.inl"
