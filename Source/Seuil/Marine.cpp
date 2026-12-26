#include "Regles.h"
#include "Algo/Reverse.h"
#include "Paysage.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace {
const int32& NX=FPaysage::Largeur;
// These two docks only exist in the 224-wide siege.
constexpr int32 Chantiers[] = {30+84*224,130+88*224};
int32 EcartMer(int32 A,int32 B){return FMath::Abs(A%NX-B%NX)+FMath::Abs(A/NX-B/NX);}
FVector2D XYMer(int32 I){return FVector2D(I%NX,I/NX);}
}

bool FEmpire::OuvrirPort(const FPaysage& Carte)
{
    Rives52=Carte.Rives52;
    Plages52.Reset();
    if(!Rives52.IsEmpty()){
        for(int I=0;I<Sol.Num();++I)if(Sol[I]==0 && Rives52[I] && Cale(I)>=0)Plages52.Add(I);
        MajInterface();
    }
    if(Carte.Ilots.IsEmpty())return true;
    Halage50.Plan=Carte.Plan50;
    Halage50.Fermee=!Carte.Plan50.Axe.IsEmpty();
    if(Halage50.Fermee)Halage50.Signaler(FPlan50::Depart);
    TArray<FString> Lignes;
    if(!FFileHelper::LoadFileToStringArray(Lignes,*(FPaths::ProjectContentDir()/TEXT("Rules/Marine.csv"))))return false;
    TMap<FString,TArray<FString>> Specs;
    for(int32 I=1;I<Lignes.Num();++I){
        TArray<FString> C;
        Lignes[I].ParseIntoArray(C,TEXT(","),false);
        if(C.Num()!=7)return false;
        Specs.Add(C[0],C);
    }
    const int32 OrigineX = FPaysage::CaseLocale(0,0) % NX;
    bool FlottePresente[2] = {};
    for(const auto& Lot:Carte.Ilots){
        const int32 Case=Lot.X+NX*Lot.Y;
        if(Lot.Nom=="Ponton"){Pontons.Add(Case);continue;}
        const auto* Ligne=Specs.Find(Lot.Nom);
        if(!Ligne)continue;
        const auto& C=*Ligne;
        const int32 PV=FCString::Atoi(*C[2]);
        if(PV<1)return false;
        if(C[6]=="mur"){
            int Resistance=PV;
            if(const auto* Profil=Carte.Theodose.Find(Case);Profil && Profil->Avant){
                Exterieurs.Add(Case);
                Resistance=PV/2;
            }
            Murs.Add(Case,FRempart{Resistance,Resistance});
            Sol[Case]=2;
            continue;
        }
        FPion B;
        B.Camp = Lot.X - OrigineX >= FCString::Atoi(*C[6]) ? 1 : 0;
        int32 Mouillage = Case;
        if (B.Camp == 0)
        {
            const int32 Place = Lot.Nom == TEXT("Galere") ? 0 : 1;
            if (FlottePresente[Place]) continue;
            FlottePresente[Place] = true;
            // Le mouillage est défini dans Quartiers.csv.
        }
        if (!Navigable(Mouillage)) return false;
        B.Navire=true;
        B.Modele=Lot.Nom; B.Nom=C[1]; B.PV=B.MaxPV=PV;
        B.Force=FCString::Atoi(*C[3]); B.PorteeMer=FCString::Atoi(*C[4]);
        B.Cadence=FCString::Atoi(*C[5]);
        B.CaseIndex=Mouillage; B.Pos=XYMer(Mouillage);
        Pions.Add(B);
    }
    for (int32 Camp = 0; Camp < 2; ++Camp)
    {
        const int32 Case = Chantiers[Camp];
        if (Sol[Case] != 0 || Bloquee(Case) || Cale(Case) < 0) return false;
        Creer(Camp, Regles.FindChecked(TEXT("ChantierNaval")), Case);
    }
    return FlottePresente[0] && FlottePresente[1];
}

int32 FEmpire::Cale(int32 I,bool Libre) const
{
    if(!Sol.IsValidIndex(I))return -1;
    for(int D:{NX,1,-1,-NX}){
        if(!Navigable(I+D)||!Navigable(I+D*2)||!Navigable(I+D*3)||EcartMer(I,I+D*3)!=3)continue;
        if(!Libre)return I+D*3;
        for(int J=3;J<=8;++J){
            const int Q=I+D*J;
            if(!Navigable(Q)||EcartMer(I,Q)!=J)break;
            if(!Pions.ContainsByPredicate([Q](const FPion& B){return B.Navire && B.PV>0 && EcartMer(B.CaseIndex,Q)<5;}))return Q;
        }
    }
    return -1;
}

bool FEmpire::ConstruireFlotteTest()
{
    if (!Siege || Compter(0, TEXT("ChantierNaval")) != 1 || Compter(1, TEXT("ChantierNaval")) != 1) return false;
    const int32 Galeres = Compter(0, TEXT("Galere"));
    const int32 Felouques = Compter(0, TEXT("Felouque"));
    const int32 Adverses = Compter(1, TEXT("Felouque"));
    for (int32 Camp = 0; Camp < 2; ++Camp)
    {
        if (Cale(Chantiers[Camp], true) < 0 || !Pions.ContainsByPredicate([Camp](const FPion& P)
            { return P.Camp == Camp && P.PV > 0 && P.Modele == TEXT("ChantierNaval") && P.CaseIndex == Chantiers[Camp]; }))
            return false;
    }
    if (!Planifier(0, 14, Chantiers[0]) || !Planifier(0, 15, Chantiers[0])
        || !Planifier(1, 15, Chantiers[1])) return false;
    const int32 Avant = Pions.Num();
    for (int32 T = 0; T < 155; ++T) Pas();
    if (Compter(0, TEXT("Galere")) != Galeres + 1 || Compter(0, TEXT("Felouque")) != Felouques + 1
        || Compter(1, TEXT("Felouque")) != Adverses + 1) return false;
    for (int32 I = Avant; I < Pions.Num(); ++I)
    {
        const FPion& B = Pions[I];
        if (!B.Navire || B.PV <= 0 || !Navigable(B.CaseIndex) || EcartMer(B.CaseIndex, Chantiers[B.Camp]) > 8)
            return false;
    }
    return Pions.Num() == Avant + 3;
}

bool FEmpire::TesterPort() const
{
    if (Murs.IsEmpty()) return true;
    FEmpire S = *this;
    const int32 Mur = FPaysage::CaseLocale(59,66);
    const int32 B = S.Pions.IndexOfByPredicate([](const FPion& P){return P.Navire && P.Camp == 0 && P.Modele == TEXT("Galere");});
    const int32 E = S.Pions.IndexOfByPredicate([](const FPion& P){return P.Navire && P.Camp == 1;});
    const int32 R = S.Pions.IndexOfByPredicate([](const FPion& P){return P.Eclaireur && P.Camp == 0;});
    if (B < 0 || R < 0 || E < 0 || S.Compter(0, TEXT("Galere")) != (Siege?11:1) || S.Compter(0, TEXT("Felouque")) != 1)
        return false;
    for (const FPion& P : Pions)
    {
        if (!P.Navire || P.Camp != 0) continue;
        if (!Navigable(P.CaseIndex) || (!Siege && EcartMer(P.CaseIndex, Chantiers[0]) > 12)
            || EcartMer(P.CaseIndex, Mur) <= P.PorteeMer) return false;
    }
    if (!S.ConstruireFlotteTest())
    {
        UE_LOG(LogTemp, Error, TEXT("RTS_CALE echec"));
        return false;
    }
    for (int32 I = 0; I < Pions.Num(); ++I)
    {
        const FPion& G = Pions[I];
        if (G.Camp == 1 && G.PV > 0 && !G.Navire && !G.Batiment && S.Pions[I].CaseIndex != G.CaseIndex)
            return false;
    }
    UE_LOG(LogTemp, Display, TEXT("RTS_CALE depart=12 chantiers=2 production=3 garnison_en_place=1"));
    for (int32 I = 0; I < S.Pions.Num(); ++I)
    {
        FPion& P = S.Pions[I];
        if (P.Guetteur) P.Force = 0;
        if (P.Navire && I != B && I != E) P.PV = 0;
    }
    // The test ship orders and scout traversal must be isolated from the city garrison.
    for (FPion& P : S.Pions)
        if (P.Camp == 1 && !P.Navire && !P.Batiment) P.Force = 0;
    // Isoler le tir sur la muraille du duel naval, désormais plus court que le bombardement.
    const int FeuGrec=S.Pions[E].Force;
    S.Pions[E].Force=0;
    // Check access from the campaign anchorage before the harbour duel.
    FEmpire Passage=S;
    const bool Detroit=Passage.Cap(Passage.Pions[B],FPaysage::CaseLocale(95,10),0);
    const bool Corne=Passage.Cap(Passage.Pions[B],FPaysage::CaseLocale(63,32),0);
    UE_LOG(LogTemp,Display,TEXT("RTS_DETROIT nord=%d corne=%d"),Detroit,Corne);
    if(!Detroit || Corne==Halage50.Fermee)return false;
    S.Pions[B].CaseIndex=FPaysage::CaseLocale(60,71);
    S.Pions[B].Pos=XYMer(S.Pions[B].CaseIndex);
    if(!S.MurIntact(Mur)||!S.Bloquee(Mur))return false;
    S.Ordre({B},FPaysage::CaseLocale(50,50));
    if(S.Pions[B].Destination!=-1)return false;
    S.Ordre({B},FPaysage::CaseLocale(55,71));
    if(S.Pions[B].Destination!=-1)return false;
    const int32 Mer=FPaysage::CaseLocale(58,74);
    S.Ordre({B},Mer);
    for(int32 I=0;I<60 && S.Pions[B].CaseIndex!=Mer;++I){
        S.Pas(false);
        if(!S.Navigable(S.Pions[B].CaseIndex))return false;
    }
    if(S.Pions[B].CaseIndex!=Mer)return false;
    S.Ordre({B},Mur);
    for(int32 I=0;I<1800 && S.MurIntact(Mur);++I)S.Pas(false);
    if(S.Bloquee(Mur)||S.MurIntact(Mur)){
        UE_LOG(LogTemp,Warning,TEXT("SIEGE53 tir mer mur=%d galere=%d"),S.Murs.FindChecked(Mur).PV,S.Pions[B].PV);
        return false;
    }
    S.PassageTest(FPaysage::CaseLocale(26,47));
    S.Ordre({R},Mur);
    for(int32 I=0;I<710 && S.Pions[R].CaseIndex!=Mur;++I)S.Pas(false);
    if(S.Pions[R].CaseIndex!=Mur){UE_LOG(LogTemp,Error,TEXT("RTS_ACCES mer %d"),S.Pions[R].CaseIndex);return false;}
    S.Ordre({R},Mur+NX);
    for(int32 I=0;I<10;++I)S.Pas(false);
    if(S.Pions[R].CaseIndex!=Mur+NX)return false;
    S.Pions[E].Force=FeuGrec;
    UE_LOG(LogTemp,Display,TEXT("SIEGE53 passage mer=1 feu=%d"),FeuGrec);
    S.Ordre({B},S.Pions[E].CaseIndex);
    for(int32 I=0;I<110 && S.Pions[E].PV>0;++I)S.Pas(false);
    if(S.Pions[E].PV>0){UE_LOG(LogTemp,Warning,TEXT("SIEGE53 duel %d %d"),S.Pions[B].PV,S.Pions[E].PV);return false;}
    FEmpire Terre=*this;
    for(auto& G:Terre.Pions)if(G.Camp==1 && !G.Navire && !G.Batiment)G.Force=0;
    Terre.PassageTest(FPaysage::CaseLocale(26,47));
    const int Sape=Terre.Pions.IndexOfByPredicate([](const FPion& U){return U.Sapeur53;});
    if(Sape<0)return false;
    Terre.Ordre({Sape},Mur);
    for(int32 I=0;I<4000 && Terre.MurIntact(Mur);++I)Terre.Pas(false);
    UE_LOG(LogTemp,Display,TEXT("SIEGE53 sape mur=%d"),Terre.Murs.FindChecked(Mur).PV);
    return !Terre.Bloquee(Mur);
}

bool FEmpire::Navigable(int32 I) const
{
    if(!Rives52.IsEmpty() && (I%NX<Solo.MargeX() || I%NX>=NX-Solo.MargeX() ||
       I/NX<Solo.MargeY() || I/NX>=FPaysage::Profondeur-Solo.MargeY()))return false;
    return Sol.IsValidIndex(I) && Sol[I]==1 && !Pontons.Contains(I) && !Halage50.Bloque(I);
}

bool FEmpire::Cap(FPion& B,int32 But,int32 Rayon)
{
    if(!Sol.IsValidIndex(But))return false;
    TArray<int32> File,Parent;
    Parent.Init(-1,Sol.Num());
    File.Add(B.CaseIndex);
    Parent[B.CaseIndex]=B.CaseIndex;
    for(int32 J=0;J<File.Num();++J){
        const int32 I=File[J];
        if(EcartMer(I,But)<=Rayon){
            B.Chemin.Reset();
            for(int32 K=I;K!=B.CaseIndex;K=Parent[K])B.Chemin.Add(K);
            Algo::Reverse(B.Chemin);
            B.Prochain=0;B.Destination=But;
            return true;
        }
        for(const int32 V:{I+1,I-1,I+NX,I-NX}){
            if(!Navigable(V) || Parent[V]!=-1 || EcartMer(I,V)!=1)continue;
            Parent[V]=I;File.Add(V);
        }
    }
    return false;
}

void FEmpire::Frapper(FPion& P,int32 Cible)
{
    auto* Mur=Murs.Find(Cible);
    if(!Mur || Mur->PV<=0 || P.Horloge>0)return;
    const bool Canon=P.PorteeMur()>1;
    P.Horloge=P.Sahi53?90:P.Navire?P.Cadence:Canon?16:6;
    int Degats=P.Fusil?2:P.Force;
    if(Siege){
        const bool Piece=Canon || P.Navire || P.Sapeur53 || P.Role30=="Belier";
        const int Armure=Mur->MaxPV==4500?80:Mur->MaxPV==9000?85:50;
        if(P.Sahi53)Degats=Mur->MaxPV==6000?1215:900-900*Armure/1000;
        else if(Piece){
            if(Canon)Degats=P.Force*4;
            if(P.Sapeur53)Degats=75;
            if(Mur->MaxPV==6000)Degats=Degats*135/100;
        }else Degats=FMath::Max(1,Degats*(100-Armure)/100);
    }
    P.Feu=Tour;
    if(Canon){
        Boulets.Add(FBoulet{P.Pos,XYMer(Cible),-1,Cible,Siege?Degats:P.Force/3,Tour,P.Modele=="Catapult"});
        return;
    }
    P.Impact=Cible;
    Percer(Cible,Degats,P.Navire?TEXT("Navire"):P.Fusil?TEXT("Fusil"):P.Modele=="Rider"?TEXT("Cavalerie"):TEXT("Melee"));
}

void FEmpire::Percer(int32 Cible,int32 Degats,const TCHAR* Type)
{
    auto* Mur=Murs.Find(Cible);
    if(!Mur || Mur->PV<=0)return;
    if(Siege && Halage50.Fermee && Cible==Halage50.Plan.Ancre)return;
    Blesser41(Mur->PV,Degats,Type,XYMer(Cible));
    if(!Mur->PV){
        Sol[Cible]=0;
        if(Exterieurs.Contains(Cible)){
            PremiereBreche=true;
            Alerte=TEXT("Première enceinte percée • visez le grand mur derrière la brèche");
        }else Alerte=TEXT("Brèche ouverte · envoyez vos troupes dans la ville");
        if(Siege)BrecheHalage50(Cible);
    }
}

#include "Marine50.inl"

void FEmpire::Naviguer(int32 Index)
{
    if(Siege && AvancerHalage50(Index))return;
    auto& B=Pions[Index];
    if(B.Mur>=0){
        if(!MurIntact(B.Mur)){B.Mur=-1;B.Chemin.Reset();}
        else if(EcartMer(B.CaseIndex,B.Mur)<=B.PorteeMer){
            Frapper(B,B.Mur);
            return;
        }
    }
    if(B.Cible>=0 && (!Pions.IsValidIndex(B.Cible)||Pions[B.Cible].PV<=0)){
        B.Cible=-1;B.Chemin.Reset();
    }
    if(B.Force>0 && B.Cible<0 && B.Mur<0 && !B.Chemin.IsValidIndex(B.Prochain) && Tour%11==Index%11){
        int32 D=(B.Camp && Tour>900)?36:B.PorteeMer+1;
        for(int32 J=0;J<Pions.Num();++J){
            const auto& A=Pions[J];
            if(A.PV<=0 || Equipe(A.Camp)==Equipe(B.Camp) || !A.Navire)continue;
            const int32 E=EcartMer(B.CaseIndex,A.CaseIndex);
            if(E<D){D=E;B.Cible=J;}
        }
    }
    if(B.Cible>=0){
        auto& A=Pions[B.Cible];
        if(EcartMer(B.CaseIndex,A.CaseIndex)<=B.PorteeMer){
            if(B.Horloge==0){
                B.Horloge=B.Cadence;B.Feu=Tour;B.Impact=A.CaseIndex;
                Blesser41(A.PV,B.Force,TEXT("Navire"),A.Pos);
                if(!A.PV && A.Navire){
                    Camps[B.Camp].Stock[2]+=55;
                    Alerte=B.Camp?TEXT("Un de vos navires a sombré"):TEXT("Prise navale · +55 or");
                }
            }
            return;
        }
        if(!B.Chemin.IsValidIndex(B.Prochain) || (B.Destination!=A.CaseIndex && Tour%5==Index%5))
            if(!Cap(B,A.CaseIndex,B.PorteeMer))B.Cible=-1;
    }
    if(!B.Chemin.IsValidIndex(B.Prochain))return;
    const int32 I=B.Chemin[B.Prochain];
    const FVector2D But=XYMer(I);
    const double Pas=B.Modele=="Felouque"?.34:.24;
    if((But-B.Pos).Size()<=Pas){
        B.CaseIndex=I; B.Pos=But; ++B.Prochain;
    }else B.Pos+=(But-B.Pos).GetSafeNormal()*Pas;
}
