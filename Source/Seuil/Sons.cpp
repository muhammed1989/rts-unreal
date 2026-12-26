#include "Frontiere.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"

void AFrontHUD::InitialiserSons(){
    if(!FApp::CanEverRenderAudio())return;
    Canaux.Add(TEXT("sonnaille"),1);
    TArray<FString> Lignes;
    FFileHelper::LoadFileToStringArray(Lignes,*(FPaths::ProjectContentDir()/TEXT("SonsPrives/index.csv")));
    for(const auto& Ligne:Lignes){
        FString Cle,N;
        if(Ligne.Split(TEXT(","),&Cle,&N))Canaux.Add(Cle,FCString::Atoi(*N));
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_AUDIO banque=%d"),Canaux.Num());
}
void AFrontHUD::Jouer(const FString& Cle,int Piste,float Volume){
    const int N=Canaux.FindRef(Cle);
    if(!N || Silence || (Piste==1 && Civ!=0))return;
    double T=FPlatformTime::Seconds();
    auto& Ancien=Lecteurs[Piste];
    if(Ancien.IsValid() && Piste>0 && T<ProchainSon[Piste])return;
    TArray<uint8> Octets;
    if(Cle==TEXT("sonnaille")){
        // Deux impacts du battant sur une petite cloche de bronze.
        Octets.SetNumUninitialized(48000*2);
        for(int I=0;I<48000;++I){
            double Tps=I/48000.;
            auto Coup=[](double S){
                if(S<0)return 0.;
                return FMath::Min(1.,S*900.)*FMath::Exp(-5.8*S)*
                    (.46*FMath::Sin(2*PI*847*S)+.26*FMath::Sin(2*PI*1309*S)
                    +.19*FMath::Exp(-9*S)*FMath::Sin(2*PI*2306*S));
            };
            int16 Valeur=int16(26300*(Coup(Tps)+.58*Coup(Tps-.164)));
            FMemory::Memcpy(Octets.GetData()+I*2,&Valeur,2);
        }
    }
    else if(!FFileHelper::LoadFileToArray(Octets,*(FPaths::ProjectContentDir()/TEXT("SonsPrives")/(Cle+TEXT(".pcm"))))||Octets.IsEmpty())return;
    if(Ancien.IsValid())Ancien->Stop();
    auto* Son=NewObject<USoundWaveProcedural>(this);
    Son->SetSampleRate(48000);
    Son->NumChannels=N;
    Son->Duration=float(Octets.Num())/(96000.f*N);
    Son->bLooping=false;
    Son->QueueAudio(Octets.GetData(),Octets.Num());
    auto* Audio=UGameplayStatics::SpawnSound2D(this,Son,Volume);
    Ancien=Audio;
    FinSon[Piste]=T+Son->Duration+.05;
    ProchainSon[Piste]=T+(Piste==1?.44:.18);
    if(Test)UE_LOG(LogTemp,Display,TEXT("RTS_SON %s actif=%d octets=%d"),*Cle,Audio && Audio->IsPlaying(),Octets.Num());
}
void AFrontHUD::Ecouter(){
    if(Canaux.IsEmpty())return;
    const double T=FPlatformTime::Seconds();
    for(int I=0;I<9;I++)if(Lecteurs[I].IsValid() && (Silence || T>=FinSon[I] || (!Partie && I>0))){
        Lecteurs[I]->Stop();Lecteurs[I].Reset();
    }
    if(!Silence && !Lecteurs[0].IsValid() && T>=ProchainSon[0])Jouer(TEXT("village"),0,.178f);
    if(!Partie){DerniereSelection.Reset();return;}
    if(Sel!=DerniereSelection){
        DerniereSelection=Sel;
        if(Sel.Num() && Jeu.Pions.IsValidIndex(Sel[0]) && !Jeu.Pions[Sel[0]].Batiment)Reponse(0);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Ecoute")) && Image==36)Jouer(TEXT("top"),3,.32f);
}
void AFrontHUD::Reponse(int OrdreSon){
    if(!Sel.Num()||!Jeu.Pions.IsValidIndex(Sel[0]))return;
    const FPion& P=Jeu.Pions[Sel[0]];
    if(P.Batiment)return;
    const bool Femme=P.Ouvrier && Sel[0]%2;
    const FString Genre=P.Ouvrier?(Femme?TEXT("koylu_kadin"):TEXT("koylu")):P.Navire || P.Modele=="Cannon"?TEXT("reis"):P.Modele=="Rider"?TEXT("sipahi"):P.Modele=="GuardB"?TEXT("okcu"):TEXT("piyade");
    int Clip=1+(Alternance++%2);
    if(OrdreSon==1)Clip=Genre=="reis"?2:Genre=="okcu"?11:4;
    if(OrdreSon==2)Clip=Genre=="reis"?15:Genre=="sipahi"?13:Genre=="okcu"?6:P.Ouvrier?4:9;
    if(P.Ouvrier){
        if(OrdreSon==3)Clip=Femme?3:11;
        if(OrdreSon==4)Clip=5;
        if(OrdreSon==5)Clip=Femme?14:3;
        if(OrdreSon==6)Clip=8;
        if(OrdreSon==7)Clip=Femme?9:10;
    }
    Jouer(FString::Printf(TEXT("%s_%02d"),*Genre,Clip),1,.86f);
    if(OrdreSon==1)Jouer(TEXT("marche"),2,.55f);
    if(OrdreSon==2)Jouer(TEXT("hucum"),2,.3f);
    if(OrdreSon==6)Jouer(TEXT("altin"),2,.3f);
}
void AFrontHUD::SonsDuTour(int Avant,int AncienAge,int Vie){
    if(Silence||Canaux.IsEmpty())return;
    if(Jeu.DernierRalliement==Jeu.Temps())Jouer(TEXT("sonnaille"),5,.56f);
    if(Jeu.Fin>=0){Jouer(TEXT("cloche"),2,.7f);if(!Jeu.Fin)Jouer(TEXT("zafer"),1,.85f);return;}
    if(AncienAge!=Jeu.Age)Jouer(TEXT("cloche"),2,.7f);
    if(Jeu.Pions[0].PV<Vie && Jeu.Temps()>=ProchainRaid){Jouer(TEXT("baskin"),1,.8f);ProchainRaid=Jeu.Temps()+75;}
    for(int I=Avant;I<Jeu.Pions.Num();++I){
        const auto& P=Jeu.Pions[I];if(P.Camp)continue;
        Jouer(P.Batiment?TEXT("ev"):P.Ouvrier?TEXT("yeni_isci"):TEXT("asker"),1,.8f);
        Jouer(P.Batiment?TEXT("cloche"):TEXT("isci"),2,.48f);
    }
    for(const auto& P:Jeu.Pions)if(P.Feu==Jeu.Temps() && (P.Pos-FVector2D(Centre.X/300.,Centre.Y/300.)).SizeSquared()<400.){
        if(P.Modele=="Hall" || P.Role30=="Arc")Jouer(TEXT("ok"),4,.48f);
        else if(P.Fusil)Jouer(TEXT("top"),3,.12f);
        else if(P.Modele=="Cannon"||P.Modele=="Falconet"||P.Navire)Jouer(TEXT("top"),3,.38f);
        else if(P.Guetteur)Jouer(TEXT("ok"),4,.18f);
        else if(!P.Batiment)Jouer(P.Choc40?TEXT("kalkan"):P.Camp?TEXT("celik"):TEXT("savur"),P.Camp?7:8,.68f);
    }
}
