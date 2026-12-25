#include "Regles.h"
#include "Algo/Reverse.h"
#include "Paysage.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace {
constexpr int32 NX=FPaysage::Largeur;
int32 EcartMer(int32 A,int32 B){return FMath::Abs(A%NX-B%NX)+FMath::Abs(A/NX-B/NX);}
FVector2D XYMer(int32 I){return FVector2D(I%NX,I/NX);}
}

bool FEmpire::OuvrirPort(const FPaysage& Carte)
{
    if(Carte.Ilots.IsEmpty())return true;
    TArray<FString> Lignes;
    if(!FFileHelper::LoadFileToStringArray(Lignes,*(FPaths::ProjectContentDir()/TEXT("Rules/Marine.csv"))))return false;
    TMap<FString,TArray<FString>> Specs;
    for(int32 I=1;I<Lignes.Num();++I){
        TArray<FString> C;
        Lignes[I].ParseIntoArray(C,TEXT(","),false);
        if(C.Num()!=7)return false;
        Specs.Add(C[0],C);
    }
    for(const auto& Lot:Carte.Ilots){
        const int32 Case=Lot.X+NX*Lot.Y;
        if(Lot.Nom=="Ponton"){Pontons.Add(Case);continue;}
        const auto* Ligne=Specs.Find(Lot.Nom);
        if(!Ligne)continue;
        const auto& C=*Ligne;
        const int32 PV=FCString::Atoi(*C[2]);
        if(PV<1)return false;
        if(C[6]=="mur"){
            Murs.Add(Case,FRempart{PV,PV});
            Sol[Case]=2;
            continue;
        }
        if(Sol[Case]!=1)return false;
        FPion B;
        B.Navire=true;
        B.Modele=Lot.Nom; B.Nom=C[1]; B.PV=B.MaxPV=PV;
        B.Force=FCString::Atoi(*C[3]); B.PorteeMer=FCString::Atoi(*C[4]);
        B.Cadence=FCString::Atoi(*C[5]);
        B.Camp=Lot.X-52>=FCString::Atoi(*C[6])?1:0;
        B.CaseIndex=Case; B.Pos=XYMer(Case);
        Pions.Add(B);
    }
    return true;
}

bool FEmpire::TesterPort() const
{
    if(Murs.IsEmpty())return true;
    FEmpire S=*this;
    for(auto& G:S.Pions)if(G.Guetteur)G.Force=0;
    const int32 B=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Navire && P.CaseIndex==FPaysage::CaseLocale(60,71);});
    const int32 E=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Navire && P.Camp==1;});
    const int32 R=S.Pions.IndexOfByPredicate([](const FPion& P){return P.Eclaireur && P.Camp==0;});
    if(B<0||R<0||E<0)return false;
    FEmpire Passage=S;
    const bool Detroit=Passage.Cap(Passage.Pions[B],FPaysage::CaseLocale(95,10),0);
    const bool Corne=Passage.Cap(Passage.Pions[B],FPaysage::CaseLocale(63,32),0);
    UE_LOG(LogTemp,Display,TEXT("RTS_DETROIT nord=%d corne=%d"),Detroit,Corne);
    if(!Detroit || !Corne)return false;
    const int32 Mur=FPaysage::CaseLocale(59,66);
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
    for(int32 I=0;I<100 && S.MurIntact(Mur);++I)S.Pas(false);
    if(S.Bloquee(Mur)||S.MurIntact(Mur))return false;
    S.Ordre({R},Mur);
    for(int32 I=0;I<710 && S.Pions[R].CaseIndex!=Mur;++I)S.Pas(false);
    if(S.Pions[R].CaseIndex!=Mur)return false;
    S.Ordre({R},Mur+NX);
    for(int32 I=0;I<10;++I)S.Pas(false);
    if(S.Pions[R].CaseIndex!=Mur+NX)return false;
    S.Ordre({B},S.Pions[E].CaseIndex);
    for(int32 I=0;I<110 && S.Pions[E].PV>0;++I)S.Pas(false);
    if(S.Pions[E].PV>0)return false;
    FEmpire Terre=*this;
    for(auto& G:Terre.Pions)if(G.Guetteur)G.Force=0;
    Terre.Ordre({R},Mur);
    for(int32 I=0;I<1050 && Terre.MurIntact(Mur);++I)Terre.Pas(false);
    return !Terre.Bloquee(Mur);
}

bool FEmpire::Navigable(int32 I) const
{
    return Sol.IsValidIndex(I) && Sol[I]==1 && !Pontons.Contains(I);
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
    const bool Canon=P.Modele=="Cannon";
    Mur->PV=FMath::Max(0,Mur->PV-(Canon?P.Force/3:P.Force));
    P.Horloge=P.Navire?P.Cadence:Canon?16:6;
    P.Impact=Cible;P.Feu=Tour;
    if(!Mur->PV){
        Sol[Cible]=0;
        P.Mur=-1;
        Alerte=TEXT("Brèche ouverte · envoyez vos troupes dans la ville");
    }
}

void FEmpire::Naviguer(int32 Index)
{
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
    if(B.Cible<0 && B.Mur<0 && !B.Chemin.IsValidIndex(B.Prochain) && Tour%11==Index%11){
        int32 D=(B.Camp && Tour>900)?36:B.PorteeMer+1;
        for(int32 J=0;J<Pions.Num();++J){
            const auto& A=Pions[J];
            if(A.PV<=0 || A.Camp==B.Camp || !A.Navire)continue;
            const int32 E=EcartMer(B.CaseIndex,A.CaseIndex);
            if(E<D){D=E;B.Cible=J;}
        }
    }
    if(B.Cible>=0){
        auto& A=Pions[B.Cible];
        if(EcartMer(B.CaseIndex,A.CaseIndex)<=B.PorteeMer){
            if(B.Horloge==0){
                B.Horloge=B.Cadence;B.Feu=Tour;B.Impact=A.CaseIndex;
                A.PV=FMath::Max(0,A.PV-B.Force);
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
