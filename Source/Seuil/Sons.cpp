#include "Frontiere.h"
#include "VoixVillage49.h"
#include "AudioMixerBlueprintLibrary.h"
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
    if(!Canaux.Contains(TEXT("celik"))){UE_LOG(LogTemp,Error,TEXT("AUDIO41 index de combat absent"));}
    // Vérifier la banque en mode diagnostic. Garder les prises d’impact en mémoire.
    const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("Audio41"));
    const TSet<FString> Sources={TEXT("celik"),TEXT("savur"),TEXT("kalkan"),TEXT("ok"),TEXT("top"),TEXT("boru")};
    int Invalides=0;
    for(const auto& Ligne:Canaux){
        if(Ligne.Key=="sonnaille" || (!Audit && !Sources.Contains(Ligne.Key)))continue;
        TArray<uint8> PCM;
        if(!FFileHelper::LoadFileToArray(PCM,*(FPaths::ProjectContentDir()/TEXT("SonsPrives")/(Ligne.Key+TEXT(".pcm")))) ||
           !PCM.Num() || Ligne.Value<1 || PCM.Num()%(2*Ligne.Value) ||
           (Sources.Contains(Ligne.Key) && Ligne.Value!=1)){
            ++Invalides;UE_LOG(LogTemp,Error,TEXT("AUDIO41 PCM invalide %s"),*Ligne.Key);continue;
        }
        if(Sources.Contains(Ligne.Key))ImpactsAudio41.Add(Ligne.Key,MoveTemp(PCM));
    }
    if(Audit)UE_LOG(LogTemp,Display,TEXT("AUDIO41 fichiers=%d invalides=%d sources=%d"),Canaux.Num()-1,Invalides,ImpactsAudio41.Num());
    if(ImpactsAudio41.Num()!=Sources.Num()){UE_LOG(LogTemp,Error,TEXT("AUDIO41 banque incomplète"));return;}
    // PCM16 mono 48 kHz. Les quatre prises sont celles de la banque locale.
    // Les décalages retirent les amorces silencieuses et gardent le contact au premier plan.
    auto Composer=[&](const FString& Nom,bool Monte,bool Bois){
        TArray<uint8> Mix;Mix.SetNumZeroed(48000*2);
        auto Couche=[&](const TCHAR* Cle,int Debut,int Coupe,double Gain,double Pas){
            const auto& PCM=ImpactsAudio41.FindChecked(Cle);
            for(int I=Debut*48;I<48000;++I){
                const int J=Coupe*48+int((I-Debut*48)*Pas);
                if(J*2+1>=PCM.Num())break;
                int16 V,S;FMemory::Memcpy(&V,PCM.GetData()+J*2,2);FMemory::Memcpy(&S,Mix.GetData()+I*2,2);
                const double Fondu=FMath::Min(1.,(48000-I)/720.)*FMath::Min(1.,(I-Debut*48)/72.);
                S=int16(FMath::Clamp(S+Gain*V*Fondu,-31700.,31700.));FMemory::Memcpy(Mix.GetData()+I*2,&S,2);
            }
        };
        if(Monte){
            Couche(TEXT("kalkan"),0,35,1.08,.72);
            Couche(TEXT("kalkan"),122,36,.72,.90);
            Couche(TEXT("kalkan"),211,35,.54,.76);
        }
        Couche(TEXT("savur"),0,167,Monte?.55:.72,Monte?.92:1.07);
        Couche(Bois?TEXT("kalkan"):TEXT("celik"),Monte?51:30,Bois?35:23,Bois?1.32:1.05,Monte?.89:1.);
        Canaux.Add(Nom,1);ImpactsAudio41.Add(Nom,MoveTemp(Mix));
    };
    Composer(TEXT("charge41"),true,false);Composer(TEXT("porte41"),true,true);
    Composer(TEXT("lame41"),false,false);Composer(TEXT("bois41"),false,true);
}
void AFrontHUD::Jouer(const FString& Cle,int Piste,float Volume){
    const int N=Canaux.FindRef(Cle);
    if(!N || Silence || (Piste==1 && Civ!=0))return;
    double T=FPlatformTime::Seconds();
    auto& Ancien=Lecteurs[Piste];
    if(Ancien.IsValid() && Piste>0 && T<ProchainSon[Piste])return;
    TArray<uint8> Octets;
    if(const auto* Memoire=ImpactsAudio41.Find(Cle))Octets=*Memoire;
    else if(Cle==TEXT("sonnaille")){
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
    for(int I=0;I<int(UE_ARRAY_COUNT(Lecteurs));I++)if(Lecteurs[I].IsValid() && (Silence || T>=FinSon[I] || (!Partie && I>0))){
        Lecteurs[I]->Stop();Lecteurs[I].Reset();
    }
    // Une seule ouverture par lancement. Le canal 0 est ensuite rendu à l'ambiance.
    if(!Test && !Charge && !Partie && !Ouverture48 && !Silence){
        Ouverture48=true;
        const bool Mesurer=FParse::Param(FCommandLine::Get(),TEXT("Ecoute48"));
        if(Mesurer)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,6.f);
        Canaux.Add(TEXT("Ouverture48"),2);
        Jouer(TEXT("Ouverture48"),0,.52f);
        UE_LOG(LogTemp,Display,TEXT("OUVERTURE48 active=%d duree=%.2f"),Lecteurs[0].IsValid() && Lecteurs[0]->IsPlaying(),FinSon[0]-T);
    }
    if(Ouverture48 && !FinOuverture48 && (Partie || !Lecteurs[0].IsValid())){
        FinOuverture48=true;
        if(Lecteurs[0].IsValid()){
            Lecteurs[0]->FadeOut(.65f,0.f);
            Lecteurs[0].Reset();ProchainSon[0]=T+.65;
        }
    }
    if(Ouverture48 && Image==120 && FParse::Param(FCommandLine::Get(),TEXT("Ecoute48")))
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Accueil48"),TEXT(""));
    if(!Silence && !Lecteurs[0].IsValid() && T>=ProchainSon[0])Jouer(TEXT("village"),0,.178f);
    if(!Partie){DerniereSelection.Reset();return;}
#if !UE_BUILD_SHIPPING
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Audio41"))){
        const bool Melee=FParse::Param(FCommandLine::Get(),TEXT("EcouteMelee41"));
        if(Image==1)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,6.f);
        if(Melee && (Image==18 || Image==64 || Image==104)){
            // Sonde locale du lecteur uniquement. Aucun événement injecté dans la simulation.
            const FVector2D Lieu(Centre.X/300.+2.,Centre.Y/300.+1.);
            const FImpact41 Sonde{TEXT("Melee"),Lieu,100,Image==64?100:80,Jeu.Temps()};
            EcouterImpacts41({Sonde,Sonde});
        }
        if(Image==120)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,
            Melee?TEXT("Melee41"):FParse::Param(FCommandLine::Get(),TEXT("Lances40"))?TEXT("Charge41"):TEXT("Raid41"),TEXT(""));
    }
#endif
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
    const bool Femme=P.Ouvrier && VoixVillage49::Voix(Sel,Jeu.Pions,Unites46,Alternance);
    if(P.Ouvrier && OrdreSon==0 && Sel.Num()==1)ProchainSon[1]=0.;
    const FString Genre=P.Ouvrier?(Femme?TEXT("koylu_kadin"):TEXT("koylu")):P.Navire || P.Modele=="Cannon"?TEXT("reis"):P.Modele=="Rider"?TEXT("sipahi"):P.Modele=="GuardB" && !P.Fusil?TEXT("okcu"):TEXT("piyade");
    int Clip=1+(Alternance++%2);
    if(OrdreSon==1)Clip=Genre=="reis"?2:Genre=="okcu"?11:4;
    if(OrdreSon==2)Clip=Genre=="reis"?15:Genre=="sipahi"?13:Genre=="okcu"?6:P.Ouvrier?4:9;
    if(P.Ouvrier){
        if(OrdreSon==3)Clip=Femme?10:11;
        if(OrdreSon==4)Clip=5;
        if(OrdreSon==5)Clip=Femme?14:3;
        if(OrdreSon==6)Clip=8;
        if(OrdreSon==7)Clip=Femme?9:10;
    }
    Jouer(FString::Printf(TEXT("%s_%02d"),*Genre,Clip),1,.86f);
    if(OrdreSon==1)Jouer(TEXT("marche"),2,.55f);
    if(OrdreSon==2)Jouer(Civ==0?TEXT("hucum"):TEXT("savur"),2,Civ==0?.3f:.60f);
    if(OrdreSon==6)Jouer(TEXT("altin"),2,.3f);
}
void AFrontHUD::EcouterImpacts41(const TArray<FImpact41>& Impacts){
    // Retenir le contact le plus proche par famille et par pas de simulation.
    // La hauteur de la caméra ne réduit pas le niveau. La marge suit la largeur du champ.
    const double Rayon=FMath::Max(6000.,Zoom*1.35);
    const FImpact41* Proches[3]={};
    double Distances[3]={Rayon,Rayon,Rayon};
    for(const auto& CoupAudio:Impacts){
        if(CoupAudio.Avant<=CoupAudio.Apres || CoupAudio.Tour!=Jeu.Temps())continue;
        const int Ligne=CoupAudio.Type=="Cavalerie"?0:CoupAudio.Type=="Melee"?1:CoupAudio.Type=="Fleche"?2:-1;
        if(Ligne<0)continue;
        const double D=(CoupAudio.Location*300.-FVector2D(Centre.X,Centre.Y)).Size();
        if(D<Distances[Ligne]){Distances[Ligne]=D;Proches[Ligne]=&CoupAudio;}
    }
    for(int I=0;I<3;++I)if(const auto* CoupAudio=Proches[I]){
        const int Q=FMath::RoundToInt(CoupAudio->Location.X)+FPaysage::Largeur*FMath::RoundToInt(CoupAudio->Location.Y);
        const bool Bois=I!=2 && (Jeu.Murs.Contains(Q) || Jeu.Pions.ContainsByPredicate([Q](const FPion& B){return B.Batiment && B.CaseIndex==Q;}));
        const TCHAR* Cle=I==0?(Bois?TEXT("porte41"):TEXT("charge41")):I==1?(Bois?TEXT("bois41"):TEXT("lame41")):TEXT("ok");
        const double Gain=(I==2?.48:.82)*(1.-FMath::SmoothStep(.60,1.,Distances[I]/Rayon));
        if(Test)UE_LOG(LogTemp,Display,TEXT("AUDIO41 %s tour=%d distance=%.0f zoom=%.0f gain=%.3f pv=%d->%d"),Cle,CoupAudio->Tour,Distances[I],Zoom,Gain,CoupAudio->Avant,CoupAudio->Apres);
        Jouer(Cle,7+I,float(Gain));
    }
}
void AFrontHUD::SonsDuTour(int Avant,int AncienAge,int Vie){
    if(Silence||Canaux.IsEmpty())return;
    EcouterImpacts41(Jeu.OnCombatHit);
    if(Jeu.DernierRalliement==Jeu.Temps())Jouer(TEXT("sonnaille"),5,.56f);
    if(Jeu.Fin>=0){Jouer(TEXT("cloche"),2,1.35f);if(!Jeu.Fin)Jouer(TEXT("zafer"),1,.85f);return;}
    if(AncienAge!=Jeu.Age)Jouer(TEXT("cloche"),2,1.35f);
    if(Jeu.Pions[0].PV<Vie && Jeu.Temps()>=ProchainRaid){Jouer(TEXT("baskin"),1,.8f);ProchainRaid=Jeu.Temps()+75;}
    for(int I=Avant;I<Jeu.Pions.Num();++I){
        const auto& P=Jeu.Pions[I];if(P.Camp)continue;
        Jouer(P.Batiment?TEXT("ev"):P.Ouvrier?(VoixVillage49::Maraichere(I,Unites46)?TEXT("yeni_isci"):TEXT("koylu_02")):TEXT("asker"),1,.8f);
        Jouer(P.Batiment?TEXT("cloche"):TEXT("isci"),2,.48f);
    }
    for(const auto& P:Jeu.Pions)if(P.Feu==Jeu.Temps() && (P.Pos-FVector2D(Centre.X/300.,Centre.Y/300.)).SizeSquared()<400.){
        if(P.Fusil)Jouer(TEXT("top"),3,.12f);
        else if(P.Modele=="Cannon"||P.Modele=="Falconet"||P.Navire)Jouer(TEXT("top"),3,.38f);

    }
}
