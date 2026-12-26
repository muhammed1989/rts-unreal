#include "Frontiere.h"
#include "Scalability.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "NavigationSystem.h"
#include "VieQuartier.h"
#include "SiegeFX.h"
#include "Livrees44.h"
#include "Uniforme26.h"
#include "DrawDebugHelpers.h"
#include "ImageUtils.h"
#include "InputKeyEventArgs.h"
#include "AtlasTactique.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Quartier.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

namespace {
const int& Colonnes=FPaysage::Largeur;
const int& LignesCarte=FPaysage::Profondeur;
double UniteMini=300.*224/256.;

const FLinearColor Fond(.006f,.026f,.032f,.95f), Turquoise(.11f,.79f,.68f), OrFin(.92f,.61f,.21f), Blanc(.97f,.93f,.8f), Rouge(1,.23f,.12f);
const FKey Chiffres[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
}

void ACommandantSeuil::FlushPressedKeys(){
    CtrlG=CtrlD=false;
    Super::FlushPressedKeys();
}
bool ACommandantSeuil::InputKey(const FInputKeyEventArgs& Params){
    const FKey K=Params.Key;
    if(K==EKeys::LeftControl)CtrlG=Params.Event!=IE_Released;
    if(K==EKeys::RightControl)CtrlD=Params.Event!=IE_Released;
    if(Params.Event==IE_Pressed){
        static const FKey Pave[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        for(int I=0;I<10;++I)if(K==Chiffres[I]||K==Pave[I]){
            auto* VueJeu=Cast<AFrontHUD>(GetHUD());
            if(VueJeu && VueJeu->Partie && !VueJeu->Fondation && VueJeu->Jeu.Fin<0){
                VueJeu->Groupe(I,CtrlG||CtrlD);return true;
            }
        }
    }
    return Super::InputKey(Params);
}
AFrontMode::AFrontMode(){PlayerControllerClass=ACommandantSeuil::StaticClass();DefaultPawnClass=nullptr; HUDClass=AFrontHUD::StaticClass();}
void AFrontMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    if(!MapName.Contains(TEXT("Frontiere"))) HUDClass=ASeuilHUD::StaticClass();
}
void AFrontHUD::BeginPlay()
{
    Super::BeginPlay();
    InitialiserSons();
    auto* PC=GetOwningPlayerController();
    PC->bShowMouseCursor=true;
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    auto* Cam=GetWorld()->SpawnActor<ACameraActor>();
    Vue=Cam;
    auto* Lens=Cam->GetCameraComponent();
    Lens->SetFieldOfView(56);
    Lens->bConstrainAspectRatio=false;
    auto& Post=Lens->PostProcessSettings;
    Post.bOverride_AutoExposureMinBrightness=Post.bOverride_AutoExposureMaxBrightness=true;
    Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=0;
    Post.bOverride_DepthOfFieldFstop=true;Post.DepthOfFieldFstop=22;
    Post.bOverride_MotionBlurAmount=true;Post.MotionBlurAmount=0;
    Post.bOverride_AutoExposureBias=true; Post.AutoExposureBias=-.52f;
    Cadrer();
    PC->SetViewTarget(Cam);
    Identites=FEmpire::Identites(); Peuples=FEmpire::Peuples(); Cartes=FPaysage::Cartes();
    if(Peuples.IsEmpty() || Cartes.IsEmpty()){UE_LOG(LogTemp,Error,TEXT("RTS_DATA_MISSING"));return;}
    const auto* Args=FCommandLine::Get();
    Test=FParse::Param(Args,TEXT("EssaiRTS"));
    Charge=FParse::Param(Args,TEXT("ChargeRTS"));
    FParse::Value(Args,TEXT("PhotoRTS="),Photo);
    FParse::Value(Args,TEXT("Peuple="),Civ);
    FParse::Value(Args,TEXT("Vallee="),Carte);
    if(!Peuples.IsValidIndex(Civ)) Civ=0;
    if(!Cartes.IsValidIndex(Carte)) Carte=0;
    if(Test && FParse::Param(Args,TEXT("Equipes35")))Portail.Solo={true,true,100,1,1};
    if(Test && FParse::Param(Args,TEXT("Huit36"))){Portail.Solo.Joueurs=8;Portail.Solo.Couleurs[0]=6;Portail.Solo.Couleurs[6]=0;Portail.Solo.Difficulte=2;Portail.Solo.Vitesse=2;}
    if(Test){
        FParse::Value(Args,TEXT("Style48="),Portail.Style48);
        Portail.Style48=FMath::Clamp(Portail.Style48,0,25);
        int Indice48=-1;
        if(FParse::Value(Args,TEXT("Maquette48="),Indice48))Portail.Maquette48=FMath::Clamp(Indice48,0,98);
        if(FParse::Param(Args,TEXT("Options48"))){Portail.Options48();return;}
    }
    if(Test && FParse::Param(Args,TEXT("Metropoles36"))){Portail.Metropoles();return;}
    if(Test && FParse::Param(Args,TEXT("Solo36"))){Portail.UnJoueur();return;}
    if(Test && FParse::Param(Args,TEXT("Grande38")))Portail.Solo.Taille=3;
    if(Test && FParse::Param(Args,TEXT("Prep35"))){
        int Liste=-1;FParse::Value(Args,TEXT("Liste38="),Liste);
        if(Liste>=0)Portail.Preparer(Liste);else Portail.Preparer();
        return;
    }
    if(Test && FParse::Param(Args,TEXT("Reprise36"))){Action(121);return;}
    if(FParse::Param(Args,TEXT("Assaut21")))Action(120);
    else if(Test || Charge) Action(FParse::Param(Args,TEXT("Campagne"))?120:100);
}
void AFrontHUD::Panorama(){
    VueSiege=true;
    Centre=Position({70.,65.});Zoom=6470;Cadrer();
}
void AFrontHUD::Cadrer()
{
    Centre.X=FMath::Clamp(Centre.X,300.*Jeu.Solo.MargeX(),300.*(Colonnes-1-Jeu.Solo.MargeX()));
    Centre.Y=FMath::Clamp(Centre.Y,300.*Jeu.Solo.MargeY(),300.*(LignesCarte-1-Jeu.Solo.MargeY()));
    double Relief=0;
    if(Paysage.Hauteur.Num()==Colonnes*LignesCarte)
    {
        const FVector2D Focus(Centre.X/300.,Centre.Y/300.);
        Relief=Paysage.AltitudeVisuelle(Focus);
        const double Arriere=Paysage.AltitudeVisuelle({Focus.X,FMath::Min(double(LignesCarte-1),Focus.Y+Zoom*.78/300.)});
        Relief=FMath::Max(Relief,Arriere+650.-Zoom);
    }
    if(Jeu.Siege && VueGalata54){
        const FVector Cible54(Centre.X,Centre.Y,FMath::Max(1650.,Relief+300.));
        const FRotator Angle54(-29.5,79.2,0.);
        Vue->SetActorLocationAndRotation(Cible54-Angle54.Vector()*Zoom,Angle54);
        return;
    }
    if(VueSiege){
        const FVector Cible(Centre.X,Centre.Y,Relief+290);
        const FRotator Angle(-29.,10.,0.);
        Vue->SetActorLocationAndRotation(Cible-Angle.Vector()*Zoom,Angle);
        return;
    }
    // Redresser la caméra progressivement à l'échelle stratégique.
    const double Pente=FMath::Lerp(.78,.32,FMath::SmoothStep(11000.,33000.,Zoom));
    const double D=Zoom+Relief+250;
    const double DemiAngle=.532*FMath::Clamp(double(H)/FMath::Max(1.,double(L)),.45,.82);
    const double Nord=1.-Pente*DemiAngle;
    const double MargeX=FMath::Min(28600.,D*.532*FMath::Sqrt(1+Pente*Pente)/Nord);
    const double Haut=FMath::Min(21200.,D*DemiAngle*(1+Pente*Pente)/Nord);
    const double Bas=FMath::Min(21200.,D*DemiAngle*(1+Pente*Pente)/(1+Pente*DemiAngle));
    // Recaler aussi le rectangle de la mini-carte sur le centre réel.
    FVector Regard(FMath::Clamp(Centre.X,MargeX,300.*(Colonnes-1)-MargeX),
                   FMath::Clamp(Centre.Y,Haut,300.*(LignesCarte-1)-Bas),0);
    Centre=Regard;
    Vue->SetActorLocationAndRotation(Regard+FVector(0,Zoom*Pente,Zoom+Relief),FRotator(-FMath::RadiansToDegrees(FMath::Atan(1./Pente)),-90,0));
}
void AFrontHUD::Voisins(int32 Id){
    const auto& P=Jeu.Pions[Id];
    Sel.Reset();
    for(int I=0;I<Jeu.Pions.Num();++I){
        const auto& U=Jeu.Pions[I];
        if(!U.Camp && U.Abri30<0 && !U.Batiment && U.PV>0 && U.Nom==P.Nom && U.Eclaireur==P.Eclaireur && (P.Pos-U.Pos).SizeSquared()<=144.)Sel.Add(I);
    }
}
void AFrontHUD::Groupe(int32 Id,bool Creer){
    auto& Liste=Groupes[Id];
    if(Creer){
        if(Sel.IsEmpty())return;
        Liste=Sel;
    }
    Liste.RemoveAll([&](int I){return !Jeu.Pions.IsValidIndex(I)||Jeu.Pions[I].PV<=0||Jeu.Pions[I].Abri30>=0;});
    if(Liste.IsEmpty())return;
    RetourGroupe=FString::Printf(TEXT("Groupe %d %s • %d sélectionnés"),Id,Creer?TEXT("enregistré"):TEXT("rappelé"),Liste.Num());
    FinGroupe=FPlatformTime::Seconds()+1.75;
    Cadre=false;OrdreDonne=false;Sel=Liste;Catalogue=false;Pose=-1;DepotChoisi=-1;
    double Maintenant=FPlatformTime::Seconds();
    if(!Creer && Numero==Id && Maintenant-Rappel<.42){
        Centre=Position(Jeu.Pions[Sel[0]].Pos);Centre.Z=0;Cadrer();
    }
    Numero=Creer?-1:Id;Rappel=Maintenant;
}
#include "Sauvegarde36.inl"
#include "Convoyeur39.inl"
#include "VerificationCaserne.inl"

void AFrontHUD::Demarrer(bool Siege)
{
    VueGalata54=false;
    for(auto& G:Groupes)G.Reset();
    Dernier=Numero=-1;
    if(Reprise.IsEmpty())Paysage.VersionDetroit=FPaysage::VersionCollines;
    FPaysage::Format(Siege || Portail.Solo.Taille==3,Siege);
    UniteMini=300.*Colonnes/256.;
    Partie=Paysage.Creer(GetWorld(),Carte,Siege) && Paysage.BasesConnectees(Siege) && Jeu.Init(Civ,Paysage.Sol,Paysage.Hauteur,Siege,Portail.Solo) && Jeu.OuvrirPort(Paysage);
    if(!Partie){Rapport=TEXT("Échec du chargement des données"); UE_LOG(LogTemp,Error,TEXT("RTS_INIT_FAIL"));return;}
    Vitesse=Jeu.Solo.Vitesse==0?.5:Jeu.Solo.Vitesse==2?2.:1.;
    Jeu.Marches=Portail.Marches && !FParse::Param(FCommandLine::Get(),TEXT("Conquete"));
    if(Siege){
        Jeu.Constantinople();
    }
    if(!Charge){
        // Laisser le bas du champ à la fiche, sans masquer les gisements du départ.
        Action(113);
    }
    Jeu.Paturages();
    Fondation=!Siege && !Charge && FParse::Param(FCommandLine::Get(),TEXT("Fondation"));
    Exploration=FExploration{};
    Convoyeurs39.Reset();Livraisons39.Reset();
    for(auto& Base:Bases39)Base=-1;
    for(const auto& P:Jeu.Pions)if(P.Batiment && P.Modele=="Hall" && P.Camp>=0 && P.Camp<8 && Bases39[P.Camp]<0)Bases39[P.Camp]=P.CaseIndex;
    if(!Reprise.IsEmpty()){
        FMemoryReader Ar(Reprise);
        Ar<<Vitesse<<Zoom<<Centre;
        Exploration.Archiver(Ar);
        if(!Jeu.EtatSolo(Ar) || !Ar.AtEnd()){Partie=false;return;}
        Cadrer();
        Jeu.Alerte=TEXT("Escarmouche reprise");
    }
    Exploration.Voir(Jeu.Pions);
    UE_LOG(LogTemp,Display,TEXT("RTS_MODE siege=%d fondation=%d adversaire_visible=%d"),Siege,Fondation,Exploration.Visible(Jeu.Pions[6].CaseIndex));
    Atlas=AtlasTactique(Paysage);
    for(const TCHAR* Nom:{TEXT("House"),TEXT("Barracks"),TEXT("Bazaar"),TEXT("Keep"),TEXT("Hall"),TEXT("Guard"),TEXT("GuardB"),TEXT("GuardC"),TEXT("Rider"),TEXT("Worker"),TEXT("Cannon"),TEXT("GrandeCoupole"),TEXT("GalereAmirale"),TEXT("Felouque"),TEXT("ChantierNaval"),TEXT("JanissaireOrta"),TEXT("Sipahi"),TEXT("KonakCivil"),TEXT("Mouton")}){
        auto* ImageOrdre=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portail/Ordres")/(FString(Nom)+TEXT(".png")));
        if(ImageOrdre)Portraits.Add(Nom,ImageOrdre);
    }
    if(Civ==0)for(const TCHAR* Nom:{TEXT("Janissaire-U28"),TEXT("Cavalier-U28")}){
        if(!Portraits.Contains(Nom)){
            auto* Illustration=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits28")/(FString(Nom)+TEXT(".png")));
            if(Illustration)Portraits.Add(Nom,Illustration);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_PORTRAITS %d"),Portraits.Num());
    FLaine Moulin;
    Moulin.MiniatureMoulin();
    Portraits.Add(TEXT("Moulin"),Vignette24(Moulin));
    const TCHAR* Ateliers[]={TEXT("Mercier"),TEXT("Teinturerie"),TEXT("Entrepot")};
    int32 AteliersPlaces=0;
    TMap<FString,UStaticMesh*> Series;
    for(const auto& Ilot:Paysage.Ilots)
    {
        if(Ilot.Nom=="Forum" || Ilot.Nom=="Galere" || Ilot.Nom=="Felouque")continue;
        const int Cellule=Ilot.X+Ilot.Y*Colonnes;
        if(Paysage.Theodose.Contains(Cellule)){
            Fortifications.Add(Cellule,Paysage.ConstruireMur(GetWorld(),Cellule));continue;
        }
        const int32 Parcelle=VieQuartier::Variante(Ilot);
        const bool Boutique=Ilot.Taille==2 && Parcelle<8;
        if(Boutique)++AteliersPlaces;
        const FString TypeMaison=Boutique?FString(Ateliers[Parcelle%3]):Ilot.Nom;
        auto*& Serie=Series.FindOrAdd(TypeMaison);
        if(!Serie)
        {
            const FString& Nom=TypeMaison;
            const bool Ancien=Nom=="Konak" || Nom=="Han" || Nom=="Yali" || Nom=="Lokanta" || Nom=="Cesme";
            const FString Path=FString::Printf(TEXT("/Game/SeuilU2/%s/%s/StaticMeshes/%s.%s"),Boutique?TEXT("Ateliers"):Ancien?TEXT("Mahalle"):TEXT("Port"),*Nom,*Nom,*Nom);
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Mesh){UE_LOG(LogTemp,Error,TEXT("RTS_MESH %s"),*Path); continue;}
            Serie=Mesh;
        }
        auto* Batiment=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Piece=Batiment->GetStaticMeshComponent();
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetStaticMesh(Serie);
        #include "Facades54.inl"
        const double Demi=(Ilot.Taille-1)*.5;
        FVector Lieu=Position({Ilot.X+Demi,Ilot.Y+Demi});
        const int32 Emplacement=Ilot.X+Colonnes*Ilot.Y;
        if(Jeu.MurIntact(Emplacement)) Fortifications.Add(Emplacement,Batiment);
        if(Ilot.Nom=="Ponton")Lieu.Z=94;
        if(Ilot.Nom=="Quai"){
            Lieu.Y+=53;
            Batiment->SetActorScale3D(FVector(1,1.42,1));
        }
        if(Ilot.Taille==2)Batiment->SetActorTransform(VieQuartier::Maison(Ilot,Lieu));
        else Batiment->SetActorLocationAndRotation(Lieu,FRotator(0,Ilot.Angle,0));
    }
    UE_LOG(LogTemp,Display,TEXT("RTS_ATELIERS %d"),AteliersPlaces);
    UE_LOG(LogTemp,Display,TEXT("RTS_QUARTIER %d"),Paysage.Ilots.Num());
    if(!Paysage.Ilots.IsEmpty())
    {
        TArray<FString> Promenades;
        FFileHelper::LoadFileToStringArray(Promenades,*(FPaths::ProjectContentDir()/TEXT("Vallees/Promenades.csv")));
        auto* Marchand=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/SeuilU2/Port/Tisserand/SkeletalMeshes/Tisserand.Tisserand"));
        auto* Civil=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/SeuilU2/Mahalle/Batelier/SkeletalMeshes/Batelier.Batelier"));
        auto* Habit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Armatures/M_Habit.M_Habit"));
        auto AjouterCivil=[&](int32 I,FVector Debut,FVector Fin,bool Poste)
        {
            if(!Civil)return;
            auto* Acteur=GetWorld()->SpawnActor<AActor>();
            auto* Peau=NewObject<UPoseableMeshComponent>(Acteur);
            Acteur->SetRootComponent(Peau);
            Peau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Peau->SetCanEverAffectNavigation(false);
            auto* Personne=Marchand && I%2 ? Marchand : Civil;
            Peau->SetSkinnedAssetAndUpdate(Personne);
            Peau->RegisterComponent();
            auto& Passant=Passants.AddDefaulted_GetRef();
            Passant.CorpsCivil.Lier(Peau,Personne);
            Passant.Debut=Debut;
            Passant.Fin=Fin;
            Passant.AuPoste=Poste;
            Passant.Phase=I*2.39;
            if(auto* Teinte=Peau->CreateDynamicMaterialInstance(0,Habit)){
                const FLinearColor Tissus[]={{.34f,.11f,.032f},{.32f,.22f,.093f},{.16f,.19f,.068f}};
                Teinte->SetVectorParameterValue(TEXT("Livree"),Tissus[I%3]);
            }
        };
        for(int32 I=1;I<Promenades.Num();++I)
        {
            TArray<FString> C;
            Promenades[I].ParseIntoArray(C,TEXT(","));
            if(C.Num()!=5 || FCString::Atoi(*C[0])!=Carte)continue;
            AjouterCivil(I,Position({52+FCString::Atod(*C[1]),21+FCString::Atod(*C[2])}),
                Position({52+FCString::Atod(*C[3]),21+FCString::Atod(*C[4])}),false);
        }
        for(const auto& Lot:Paysage.Ilots)
        {
            if(Lot.Nom==TEXT("Etal")){
                const FVector Cible=Position({double(Lot.X),double(Lot.Y)});
                AjouterCivil(Lot.X,Cible+VieQuartier::Comptoir(Lot),Cible,true);
            }
            if(Lot.Nom==TEXT("Ponton") && Lot.Y==90){
                const FVector Pied(Lot.X*300,Lot.Y*300,195);
                AjouterCivil(Lot.X,Pied,Pied+FVector(Lot.X%2?84:-84,0,0),true);
                AjouterCivil(Lot.X+1,Pied+FVector(0,109,0),Pied+FVector(0,600,0),false);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("RTS_PASSANTS %d"),Passants.Num());
    }
    TArray<FString> SitesCSV;
    if(Siege) FFileHelper::LoadFileToStringArray(SitesCSV,*(FPaths::ProjectContentDir()/TEXT("Vallees/Sites.csv")));
    for(int32 Row=1;Row<SitesCSV.Num();++Row)
    {
        TArray<FString> Champs;
        SitesCSV[Row].ParseIntoArray(Champs,TEXT(","));
        if(Champs.Num()!=4||FCString::Atoi(*Champs[0])!=Carte)continue;
        int32 SX=52+FCString::Atoi(*Champs[1]),SY=21+FCString::Atoi(*Champs[2]);
        if(SX<0||SY<0||SX>=Colonnes||SY>=LignesCarte) continue;
        FString Modele=Champs[3].TrimStartAndEnd();
        if(Siege && Modele=="Galata")SY-=FPlan50::Nord;
        if(Modele=="GrandeCoupole" || Modele=="Hippodrome" || (Carte==3 && Modele=="Galata")){
            Sites.Add(Position(FVector2D(SX,SY)));
            continue;
        }
        FString Asset=FString::Printf(TEXT("/Game/SeuilU2/Cites/%s/StaticMeshes/%s.%s"),*Modele,*Modele,*Modele);
        auto* MeshSite=LoadObject<UStaticMesh>(nullptr,*Asset);
        if(!MeshSite){UE_LOG(LogTemp,Error,TEXT("RTS_SITE_ABSENT %s"),*Asset);continue;}
        auto* Monument=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* Composant=Monument->GetStaticMeshComponent();
        Composant->SetMobility(EComponentMobility::Movable);
        Composant->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Composant->SetStaticMesh(MeshSite);
        Sites.Add(Position(FVector2D(SX,SY)));
        Monument->SetActorLocation(Sites.Last());
        UE_LOG(LogTemp,Display,TEXT("RTS_SITE %s"),*Modele);
    }
    TArray<FString> Vues;
    if(Siege) FFileHelper::LoadFileToStringArray(Vues,*(FPaths::ProjectContentDir()/TEXT("Vallees/Belvederes.csv")));
    for(int32 I=1;I<Vues.Num();++I){
        TArray<FString> V;
        Vues[I].ParseIntoArray(V,TEXT(","));
        if(V.Num()==4 && FCString::Atoi(*V[0])==Carte)
            Sites.Add(Position({52+FCString::Atod(*V[1]),21+FCString::Atod(*V[2])}));
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Atlas42"))){
        #include "EssaiAtlas42.inl"
    }
    else if(Test && (FParse::Param(FCommandLine::Get(),TEXT("Huit36")) || !Reprise.IsEmpty())){
        bool Ok=Jeu.NbCamps==8 && Vitesse==2 && Jeu.Solo.Couleurs[0]==6;
        if(Jeu.Solo.Taille==3){
            const int DistanceBases=Jeu.Pions[6].CaseIndex-Jeu.Pions[0].CaseIndex;
            Ok&=Paysage.Sol.Num()==76800 && DistanceBases==183 && Paysage.BasesConnectees();
            UE_LOG(LogTemp,Display,TEXT("CARTE38 cases=%d ecart=%d"),Paysage.Sol.Num(),DistanceBases);
        }
        if(Reprise.IsEmpty()){
            for(int T=0;T<210;++T)Jeu.Pas(false);
            Jeu.Ordre({1},Jeu.Pions[1].CaseIndex+6*Colonnes);
            Ok=Jeu.Commander(1,Jeu.Pions[0].CaseIndex) && Ok;
            Ok=FichierSolo(false) && Ok;
        }
        Ok=Ok && Jeu.Temps()==210 && Jeu.FileActive(1).Num()>0 && !Jeu.Pions[1].Chemin.IsEmpty();
        UE_LOG(LogTemp,Display,TEXT("RTS_TEST %d Huit36 charge=%d camps=%d t=%d pions=%d"),Ok,!Reprise.IsEmpty(),Jeu.NbCamps,Jeu.Temps(),Jeu.Pions.Num());
    }
    else if(Test && FParse::Param(FCommandLine::Get(),TEXT("Agent3"))){
        const bool Ottomans=VerifierCaserne(0);
        const bool Francais=VerifierCaserne(1);
        UE_LOG(LogTemp,Display,TEXT("RTS_TEST %d Agent3"),Ottomans && Francais);
    }
    else if(Test && FParse::Param(FCommandLine::Get(),TEXT("Osman30"))){
        const bool Ok=FEmpire::Test30() && (!FParse::Param(FCommandLine::Get(),TEXT("Strategie30")) || FEmpire::TestIA30());
        UE_LOG(LogTemp,Display,TEXT("RTS_TEST %d Osman30"),Ok);
    }
    else if(Test)
    {
        const bool PortOK=Jeu.TesterPort();
        UE_LOG(LogTemp,Display,TEXT("RTS_PORT %d murs=%d"),PortOK,Jeu.Murs.Num());
        FEmpire Epreuve=Jeu;
        bool Scenario=true;
        if(Siege){
            int32 Canon=Epreuve.Pions.IndexOfByPredicate([](const FPion& P){return P.Modele=="Cannon";});
            const int Grand=FPaysage::CaseLocale(26,47),Petit=Grand-5;
            Epreuve.Ordre({Canon},Grand);
            for(int T=0;T<1500 && Epreuve.MurIntact(Petit);++T)Epreuve.Pas();
            const auto* Second=Epreuve.Murs.Find(Grand);
            const bool Double=Epreuve.PremiereBreche && !Epreuve.MarcheOuverte && !Epreuve.MurIntact(Petit) && Second && Second->PV==Second->MaxPV;
            UE_LOG(LogTemp,Display,TEXT("RTS_DOUBLE %d sections=%d"),Double,Epreuve.Exterieurs.Num());
            Epreuve.Ordre({Canon},Grand);
            int32 Depart=-1;
            int32 Salves=0;
            for(int32 I=0;I<1500 && !Epreuve.MarcheOuverte;++I){
                Epreuve.Pas();
                if(Epreuve.Pions[Canon].Feu==Epreuve.Temps()){
                    ++Salves;if(Depart<0)Depart=Epreuve.Pions[Canon].CaseIndex;
                }
            }
            const auto& Piece=Epreuve.Pions[Canon];
            const bool Riposte=Piece.PV<Piece.MaxPV && Piece.PV>0;
            UE_LOG(LogTemp,Display,TEXT("RTS_RIPOSTE %d canonPV=%d"),Riposte,Piece.PV);
            const bool Stable=Depart==Epreuve.Pions[Canon].CaseIndex;
            UE_LOG(LogTemp,Display,TEXT("RTS_CANON stable=%d coups=%d"),Stable,Salves);
            TArray<int32> Assaut;
            for(int32 I=0;I<Epreuve.Pions.Num();++I){
                const auto& P=Epreuve.Pions[I];
                if(!P.Camp && !P.Navire && !P.Batiment && !P.Ouvrier && !P.Eclaireur)Assaut.Add(I);
            }
            Epreuve.Ordre(Assaut,FPaysage::CaseLocale(79,54));
            for(int32 I=0;I<900 && Epreuve.Fin<0;++I)Epreuve.Pas();
            UE_LOG(LogTemp,Display,TEXT("RTS_SIEGE breche=%d fin=%d palais=%d"),Epreuve.MarcheOuverte,Epreuve.Fin,Epreuve.Pions[6].PV);
            Scenario=Double && Riposte && Stable && Salves>=5 && Salves<=9 && Epreuve.MarcheOuverte && Epreuve.Fin==0;
        }else Scenario=!Epreuve.Fonder(-1) && Epreuve.Fonder(FPaysage::CaseLocale(12,42)) && !Exploration.Visible(Jeu.Pions[6].CaseIndex);
        if(!Siege){
            FExploration VueTest=Exploration;
            const int32 Est=Epreuve.Pions[6].CaseIndex;
            Epreuve.Ordre({5},Est);
            for(int32 I=0;I<550 && !VueTest.Visible(Est);++I){
                Epreuve.Pas();
                VueTest.Voir(Epreuve.Pions);
            }
            const bool Decouvert=VueTest.Visible(Est);
            VueTest.Voir(Jeu.Pions);
            Scenario=Scenario && Decouvert && !VueTest.Visible(Est) && VueTest.Explore(Est);
            UE_LOG(LogTemp,Display,TEXT("RTS_DECOUVERTE %d"),Scenario);
        }
        const bool Travail=Jeu.TesterTravail();
        UE_LOG(LogTemp,Display,TEXT("RTS_TEST_TRAVAIL %d"),Travail);
        const bool Ok=FEmpire::Tester() && PortOK && Scenario && Travail;
        if(FParse::Param(FCommandLine::Get(),TEXT("Serie")))
        {
            for(int32 I=0;I<Peuples.Num();++I)
            {
                FEmpire S;
                if(!S.Init(I,Paysage.Sol,Paysage.Hauteur)||!S.OuvrirPort(Paysage)){UE_LOG(LogTemp,Error,TEXT("RTS_INIT_FAIL"));continue;}
                bool Fete=false;
                int32 Etapes=0;
                for(;Etapes<7000 && S.Fin<0;++Etapes)
                {
                    S.Pas(true);
                    Fete|=S.FileInfo.Contains(TEXT("Foire +"));
                }
                UE_LOG(LogTemp,Display,TEXT("RTS_SERIE civ=%d map=%d age=%d end=%d fair=%d ticks=%d"),I,Carte,S.Age,S.Fin,Fete,Etapes);
            }
        }
        FEmpire Essai=Siege?Epreuve:Jeu;
        int32 T=0;
        bool Festival=false;
        for(;!Siege && T<6500 && Essai.Fin<0;++T)
        {
            Essai.Pas(true);
            Festival|=Essai.FileInfo.Contains(TEXT("Foire +"));
        }
        UE_LOG(LogTemp,Display,TEXT("RTS_DUEL age=%d end=%d ticks=%d pop=%d fair=%d"),Essai.Age,Essai.Fin,T,Essai.Pop,Festival);
        FEmpire Attente=Jeu;
        for(T=0;T<6500 && Attente.Fin<0;++T) Attente.Pas(false);
        UE_LOG(LogTemp,Display,TEXT("RTS_IDLE end=%d ticks=%d"),Attente.Fin,T);
        if(FParse::Param(FCommandLine::Get(),TEXT("FinAuto"))) Jeu=Essai;
        if(FParse::Param(FCommandLine::Get(),TEXT("FinInactif"))) Jeu=Attente;
        if(FParse::Param(FCommandLine::Get(),TEXT("VueGue"))){Centre=FVector(15600+16800,6300+12600,0); Zoom=9800; Cadrer();}
        Rapport=Ok?TEXT("Simulation validée"):TEXT("Simulation en échec");
        UE_LOG(LogTemp,Display,TEXT("RTS_TEST %d civ=%d map=%d"),Ok,Civ,Carte);
    }
    if(Charge)
    {
        const FPion* Unite=Jeu.Pions.FindByPredicate([](const FPion& P){return !P.Batiment;});
        if(Unite)
        {
            FPion P=*Unite;
            P.Modele=TEXT("Guard");
            for(int32 I=0;I<160;++I)
            {
                P.Pos=FVector2D(55+I%20*.77f,60+I/20*.82f);
                Jeu.Pions.Add(P);
            }
        }
        Centre.X=19200; Zoom=7500; Cadrer();
    }
    PhotoSeule=FParse::Param(FCommandLine::Get(),TEXT("SansHUD"));
    int32 Avance=0;
    FParse::Value(FCommandLine::Get(),TEXT("Avance="),Avance);
    for(int32 I=0;I<Avance && Jeu.Fin<0;++I) Jeu.Pas(true);
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Hameau22"))){
        Centre=Position(Jeu.Pions[0].Pos); Zoom=3160;Cadrer();
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("Bourg")))
    {
        Vue->SetActorLocationAndRotation(FVector(15600+5610,6300+17300,4300),FRotator(-39,-112,0));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("Rive")))
    {
        Vue->SetActorLocationAndRotation(FVector(15600+18600,6300+16500,4070),FRotator(-42,-114,0));
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Groupes"))){
        for(int I=0;I<Jeu.Pions.Num();++I)if(!Jeu.Pions[I].Camp){
            if(Jeu.Pions[I].Modele=="Cannon"){Voisins(I);Groupe(3,true);}
            if(Jeu.Pions[I].Modele=="GuardB"){Voisins(I);Groupe(1,true);}
        }
        Sel.Reset();Groupe(1,false);
        UE_LOG(LogTemp,Display,TEXT("RTS_GROUPES %d %d"),Sel.Num(),Groupes[3].Num());
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Percee"))){

        for(int32 I=0;I<Jeu.Pions.Num();++I)if(Jeu.Pions[I].Modele=="Cannon")Sel.Add(I);
        Jeu.Ordre(Sel,FPaysage::CaseLocale(27,44));
        for(int32 J=0;J<430 && Jeu.Pions[Sel[0]].Feu<0;++J)Jeu.Pas();
        if(FParse::Param(FCommandLine::Get(),TEXT("Boulet"))){Jeu.Pas();Jeu.Pas();Vitesse=0;UE_LOG(LogTemp,Display,TEXT("RTS_VOL %d"),Jeu.Boulets.Num());}
        else for(int32 J=0;J<16;++J)Jeu.Pas();
        Centre=FVector(15600+23*300,6300+44*300,0);Zoom=5100;Cadrer();
    }
    if(Test && Paysage.Ilots.Num() && FParse::Param(FCommandLine::Get(),TEXT("Traverse")))
    {
        // Isoler le test de circulation du combat de la garnison.
        FEmpire Marche=Jeu;Marche.PassageTest(FPaysage::CaseLocale(27,44));
        for(auto& Defense:Marche.Pions)if(Defense.Camp)Defense.Force=0;
        int32 Cavalier=Marche.Pions.IndexOfByPredicate([](const FPion& P){return P.Eclaireur && !P.Camp;});
        if(Cavalier>=0){
            for(FIntPoint Point:{FIntPoint(62,47),FIntPoint(70,47),FIntPoint(79,47),FIntPoint(76,67),FIntPoint(41,58)}){
                const int32 X=Point.X;
                const int32 But=FPaysage::CaseLocale(X,Point.Y);
                Marche.Ordre({Cavalier},But);
                int32 Pas=0;
                while(Marche.Pions[Cavalier].CaseIndex!=But && Pas++<360)Marche.Pas(false);
                UE_LOG(LogTemp,Display,TEXT("RTS_RUE x=%d atteint=%d pas=%d"),X,Marche.Pions[Cavalier].CaseIndex==But,Pas);
            }
        }
    }
    if(Test && Paysage.Ilots.Num() && FParse::Param(FCommandLine::Get(),TEXT("Quartiers")))
    {
        Centre=FVector(15600+18900,6300+15800,0); Zoom=12400; Cadrer();
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("PortVue")))
        Vue->SetActorLocationAndRotation(FVector(15600+21000,6300+25700,3890),FRotator(-32,-112,0));
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("VilleVue")))
        Vue->SetActorLocationAndRotation(FVector(15600+19600,6300+27850,12800),FRotator(-47,-94,0));
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Panorama")))
    {
        Vue->SetActorLocationAndRotation(FVector(15600+16650,6300+22800,46800),FRotator(-77.8,-90,0));
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Visite")) && Sites.Num())
    {
        int32 IdSite=0;
        FParse::Value(FCommandLine::Get(),TEXT("Site="),IdSite);
        FVector Cible=Sites[FMath::Clamp(IdSite,0,Sites.Num()-1)];
        Vue->SetActorLocationAndRotation(Cible+FVector(1150,2288,1845),FRotator(-31,-116.7,0));
    }
    if(Test && !Jeu.Murs.IsEmpty()){
        const auto* Options=FCommandLine::Get();
        const int32 B=Jeu.Pions.IndexOfByPredicate([](const FPion& P){return P.Navire && !P.Camp && P.Modele=="Galere";});
        const bool Ouvre=FParse::Param(Options,TEXT("Ouverture"));
        if(B>=0 && (FParse::Param(Options,TEXT("Bombarde")) || Ouvre)){
            Sel={B};Jeu.Ordre(Sel,FPaysage::CaseLocale(59,66));
            for(int32 J=0;J<(Ouvre?60:9);J++)Jeu.Pas(false);
            Centre=FVector(15600+59*300,6300+68*300,0);Zoom=3020;Cadrer();
        }
        if(B>=0 && FParse::Param(Options,TEXT("Flotte"))){
            Sel={B};Jeu.Ordre(Sel,FPaysage::CaseLocale(70,70));
            Centre=FVector(15600+66*300,6300+71*300,0);Zoom=4300;Cadrer();
        }
        if(FParse::Param(Options,TEXT("Sentier")) || FParse::Param(Options,TEXT("Verger"))){
            const FVector C=FParse::Param(Options,TEXT("Sentier"))?FVector(15600+75*300,6300+57*300,195):FVector(15600+49*300,6300+46*300,195);
            Vue->SetActorLocationAndRotation(C+FVector(640,2310,2030),FRotator(-38,-105.5,0));
        }
    }
    if(Test && Siege){
        const auto* ArgsVue=FCommandLine::Get();
        if(FParse::Param(ArgsVue,TEXT("CentreVille"))){Centre=FVector(113*300,68*300,0);Zoom=10100;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Vigie"))){Centre=FVector(78*300,65*300,0);Zoom=2700;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Nord"))){Centre=FVector(113*300,59*300,0);Zoom=5900;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Theodose"))){Centre=FVector(128*300,74*300,0);Zoom=7550;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Tribunes"))){
            const FVector Foyer(126*300,76*300,575);
            const FVector Oeil=Foyer+FVector(-2050,7050,3830);
            Vue->SetActorLocationAndRotation(Oeil,(Foyer-Oeil).Rotation());
        }
        if(FParse::Param(ArgsVue,TEXT("Valens"))){Centre=FVector(89*300,60*300,0);Zoom=7420;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Rives"))){
            const FVector Foyer(125*300,68*300,250);
            const FVector Oeil=Foyer+FVector(0,12900,28800);
            Vue->SetActorLocationAndRotation(Oeil,(Foyer-Oeil).Rotation());
        }
        if(FParse::Param(ArgsVue,TEXT("Chrysopolis"))){Centre=FVector(165*300,62*300,0);Zoom=9500;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Galata"))){Centre=FVector(121*300,29*300,0);Zoom=6200;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Garnison"))){Centre=FVector(130*300,79*300,0);Zoom=2920;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("Detroit"))){Centre=FVector(121*300,65*300,0);Zoom=22400;Cadrer();}
        if(FParse::Param(ArgsVue,TEXT("GrandAngle"))){Centre=FVector(156*300,61*300,0);Zoom=49300;Cadrer();}
    }
    if(Siege && FParse::Param(FCommandLine::Get(),TEXT("Assaut21"))){
        Jeu.Assaut();Panorama();
        if(Test && FParse::Param(FCommandLine::Get(),TEXT("Batterie22"))){
            for(const auto& Canon:Jeu.Pions)if(!Canon.Camp && Canon.Modele=="Cannon" && Canon.PV>0){
                const FVector Visee=Position(Canon.Pos)+FVector(0,0,115);
                const FVector Oeil=Visee+FVector(760,-930,650);
                Vue->SetActorLocationAndRotation(Oeil,(Visee-Oeil).Rotation());
                break;
            }
        }
    }
    Actualiser(1);
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Eclaireur")))Action(115);
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Trajet")))
    {
        Jeu.Ordre({1,2,3,4},FPaysage::CaseLocale(12,52));
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Recolteurs")))
    {
        Sel={1,2,3,4};
        for(int i=1;i<=4;++i)
        {
            int Mine=-1;
            double Distance=1.e9;
            for(int j=0;j<Paysage.Sol.Num();++j)if(Paysage.Sol[j]==3+i && Jeu.Restant(j)>0)
            {
                double D=(Jeu.Pions[i].Pos-FVector2D(j%Colonnes,j/Colonnes)).SizeSquared();
                if(D<Distance){Mine=j;Distance=D;}
            }
            if(Mine>=0)Jeu.Ordre({i},Mine);
        }
        Action(113);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Halle")))Sel={0};
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Mixte33"))){
        Sel.Reset();
        for(int I=0;I<Jeu.Pions.Num();++I){
            const auto& P=Jeu.Pions[I];
            if(!P.Camp && !P.Batiment && !P.Ouvrier && !P.Navire && P.PV>0)Sel.Add(I);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("Filtre33")) && Sel.Num()){
            const auto GroupeInitial=Sel;
            Action(1000+Sel.Last());
            const bool Filtre=Sel.Num()>0 && Sel.Num()<GroupeInitial.Num() && Sel.Contains(GroupeInitial.Last()) &&
                !Sel.ContainsByPredicate([&](int I){return Jeu.Pions[I].Nom!=Jeu.Pions[GroupeInitial.Last()].Nom;});
            UE_LOG(LogTemp,Display,TEXT("RTS_FILTRE %d depart=%d reste=%d"),Filtre,GroupeInitial.Num(),Sel.Num());
        }
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Soldats32"))){
        Sel.Reset();
        for(int I=0;I<Jeu.Pions.Num();++I)if(!Jeu.Pions[I].Camp && Jeu.Pions[I].Nom.Contains(TEXT("Janissaire")))Sel.Add(I);
    }
    if(Test && Siege){
        const auto* Opt=FCommandLine::Get();
        const int Base=Jeu.Pions[0].CaseIndex;
        if(FParse::Param(Opt,TEXT("Maisons19"))||FParse::Param(Opt,TEXT("Travaux19"))){
            const int Q=Base-8+5*Colonnes;
            Sel={1};
            Jeu.Commander(4,Q,Sel);
            Jeu.Commander(4,Jeu.AlignerMaison(Q-3),Sel);
            for(int T=0;T<320 && Jeu.FileActive(0).Num();++T){
                if(FParse::Param(Opt,TEXT("Travaux19")) && Jeu.FileActive(0).Num()==1 && Jeu.FileActive(0)[0].Temps<40)break;
                Jeu.Pas();
            }
            Centre=Position({double(Q%Colonnes-1),double(Q/Colonnes+1)});Zoom=2700;Cadrer();
        }
        if(FParse::Param(Opt,TEXT("Berger19"))){Sel={1};Centre=Position({double(Base%Colonnes-4),double(Base/Colonnes+1)});Zoom=3350;Cadrer();}
        if(FParse::Param(Opt,TEXT("Retour19")) && Jeu.Moutons.Num()>=4){
            for(int I=1;I<=4;++I)Jeu.Ordre({I},Jeu.Moutons[I-1]);
            for(int T=0;T<160;++T){Jeu.Pas();if(Jeu.Pions[1].Retour && Jeu.Pions[1].CaseIndex%Colonnes>=Base%Colonnes-3)break;}
            Centre=Position(Jeu.Pions[0].Pos);Zoom=4000;Cadrer();
        }
        if(FParse::Param(Opt,TEXT("Moulin25"))){
            const int Q=Base-8+5*Colonnes;
            Sel={1};
            Jeu.Commander(16,Q,Sel);
            if(!FParse::Param(Opt,TEXT("Chantier25")))
                for(int T=0;T<230 && Jeu.FileActive(0).Num();++T)Jeu.Pas();
            Centre=Position({double(Q%Colonnes-1),double(Q/Colonnes+1)});Zoom=2700;Cadrer();
        }
        if(FParse::Param(Opt,TEXT("Moulin20"))){
            int Q=Base-8+5*Colonnes;
            Jeu.Commander(16,Q,{1});
            for(int T=0;T<180 && Jeu.FileActive(0).Num();++T)Jeu.Pas();
            int Proie=Jeu.Moutons[0];
            auto Ecart=[Q](int I){return FMath::Abs(I%Colonnes-Q%Colonnes)+FMath::Abs(I/Colonnes-Q/Colonnes);};
            for(int I:Jeu.Moutons)if(Ecart(I)<Ecart(Proie))Proie=I;
            Jeu.Ordre({1},Proie);
            Centre=Position({double(Q%Colonnes+1),double(Q/Colonnes+1)});Zoom=2600;Cadrer();
        }
        if(FParse::Param(Opt,TEXT("Galop20")))Jeu.Ordre({5},Jeu.Pions[5].CaseIndex+14*Colonnes);
        if(FParse::Param(Opt,TEXT("Laine20"))||FParse::Param(Opt,TEXT("Viande20"))){
            Jeu.Ordre({1},Jeu.Moutons[0]);
            for(int T=0;T<160;++T){
                Jeu.Pas();
                if(FParse::Param(Opt,TEXT("Viande20"))?Jeu.Brebis[0].Sol:Jeu.Brebis[0].Berger>=0)break;
            }
            Vitesse=.5;
        }
        if(FParse::Param(Opt,TEXT("Baies21"))){
            int Fruit=-1,Proche=MAX_int32;
            for(int I=0;I<Paysage.Sol.Num();++I)if(Paysage.Sol[I]==5 && Jeu.Restant(I)>0){
                int D=FMath::Abs(I%Colonnes-Base%Colonnes)+FMath::Abs(I/Colonnes-Base/Colonnes);
                if(D<Proche){Fruit=I;Proche=D;}
            }
            if(Fruit>=0){
                Jeu.Ordre({1},Fruit);
                for(int T=0;T<180 && !Jeu.Pions[1].Charge;++T)Jeu.Pas();
                Vitesse=.5;
            }
        }
        if(FParse::Param(Opt,TEXT("Transport21"))){
            Jeu.Ordre({1},Jeu.Moutons[0]);
            for(int T=0;T<240 && !Jeu.Pions[1].Retour;++T)Jeu.Pas();
            Vitesse=.24;
        }
        if(FParse::Param(Opt,TEXT("Sahi21"))){
            auto Batir=[&](int Id,int Q){
                if(!Jeu.Commander(Id,Q,{1}))return false;
                for(int T=0;T<240 && Jeu.FileActive(0).Num();++T)Jeu.Pas();
                return Jeu.Pions.Last().CaseIndex==Q;
            };
            bool Pret=Batir(5,Base+7*Colonnes) && Batir(7,Base-8+5*Colonnes);
            if(Pret){
                int Fort=Jeu.Pions.Num()-1;
                Sel={Fort-1};
                const int Avant=Jeu.Pions.Num();
                Action(10);
                FEmpire Copie=Jeu;
                for(int T=0;T<155 && Copie.Pions.Num()==Avant;++T)Copie.Pas();
                bool Sorti=Copie.Pions.Num()==Avant+1 && Copie.Pions.Last().Modele=="Cannon";
                UE_LOG(LogTemp,Display,TEXT("RTS_SAHI21 fort=%d recrute=%d nom=%s"),Sel[0]==Fort,Sorti,*Copie.Pions.Last().Nom);
                Centre=Position(Jeu.Pions[Fort].Pos);Zoom=4000;Cadrer();
            }else UE_LOG(LogTemp,Error,TEXT("RTS_SAHI21 %s"),*Jeu.Alerte);
        }
        if(FParse::Param(Opt,TEXT("Clic21"))){
            Jeu.Brebis[0].Camp=-1;
            Jeu.Ordre({1},Jeu.Moutons[0]+Colonnes);
            Vitesse=2;
            Centre=Position({double(Jeu.Moutons[0]%Colonnes),double(Jeu.Moutons[0]/Colonnes)});
            Zoom=3900;Cadrer();
        }
        if(FParse::Param(Opt,TEXT("Centre19"))){Sel={0};Action(1);Action(1);Centre=Position(Jeu.Pions[0].Pos);Zoom=4200;Cadrer();}
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Caserne18"))){
        const int Base=Jeu.Pions[0].CaseIndex;
        Jeu.Commander(5,Base+7*Colonnes);
        for(int T=0;T<170 && Jeu.FileActive(0).Num();++T)Jeu.Pas();
        int Atelier=Jeu.Pions.IndexOfByPredicate([](const FPion& P){return P.Modele=="Barracks"&&!P.Camp && P.PV>0;});
        if(Atelier>=0){
            Sel={Atelier};Action(2);Action(8);
            for(int T=0;T<63;++T)Jeu.Pas();
            const auto& P=Jeu.Pions.Last();
            UE_LOG(LogTemp,Display,TEXT("RTS_GARDE_SORTIE %d"),P.Modele=="Guard" && P.CaseIndex/Colonnes>Jeu.Pions[Atelier].CaseIndex/Colonnes);
            Centre=Position(Jeu.Pions[Atelier].Pos);Zoom=3800;Cadrer();
        }
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Production18"))){
        const int Base=Jeu.Pions[0].CaseIndex,Avant=Jeu.Pions.Num();
        Jeu.Commander(1,Base);Jeu.Commander(1,Base);
        Jeu.Commander(4,Base-8+5*Colonnes,{1});
        for(int T=0;T<46;++T)Jeu.Pas();
        int Recrue=Jeu.Pions.IsValidIndex(Avant)?Jeu.Pions[Avant].CaseIndex:-1;
        UE_LOG(LogTemp,Display,TEXT("RTS_SORTIE devant=%d decalage=%d"),Recrue/Colonnes>Base/Colonnes,Recrue/Colonnes-Base/Colonnes);
        if(Recrue>=0)Sel={Avant};
        Centre=Position(Jeu.Pions[0].Pos)+FVector(0,600,0);Zoom=4000;Cadrer();Vitesse=.5;
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("FileDemo"))){
        Sel={0};Jeu.Ordre(Sel,FPaysage::CaseLocale(-20,48));
        for(int I=0;I<3;++I)Action(1);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Arsenal24"))){
        bool Ok=Jeu.ArsenalTest();
        UE_LOG(LogTemp,Display,TEXT("RTS_LOT24 ok=%d"),Ok);
        FString Focus=TEXT("Keep");
        FParse::Value(FCommandLine::Get(),TEXT("Focus24="),Focus);
        for(int I=0;I<Jeu.Pions.Num();++I)if(!Jeu.Pions[I].Camp && Jeu.Pions[I].Modele==Focus){
            Sel={I};
            Centre=Position(Jeu.Pions[I].Pos);Zoom=Focus=="House"?2650:Focus=="Keep"?3150:2350;
            if(Focus=="House")Centre.X+=300;
            if(FParse::Param(FCommandLine::Get(),TEXT("Facade24"))){
                FVector Visee=Centre+FVector(0,0,255);
                FVector Oeil=Visee+FVector(590,1860,1040);
                Vue->SetActorLocationAndRotation(Oeil,(Visee-Oeil).Rotation());
                Sel={I};
                break;
            }
            Cadrer();
            if(FParse::Param(FCommandLine::Get(),TEXT("Ouvrier24")))Sel={1};
            break;
        }
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Bourg37"))){
        for(int T=0;T<3200 && Jeu.Age<2;++T)Jeu.Pas(true);
        UE_LOG(LogTemp,Display,TEXT("BOURG37 age=%d peuple=%d"),Jeu.Age,Civ);
        Sel={1};Vitesse=0;
    }
    if(Test && FParse::Value(FCommandLine::Get(),TEXT("Units46="),Vue46)){
        Vitesse=0;
        Premiere46=Jeu.Pions.Num();
        const auto Point46=Jeu.Pions[0].Pos+FVector2D(0,Vue46==4?4.6:7.);
        auto Ajouter46=[&](const TCHAR* Mode,double X,double Y,bool Tir=false,int Camp46=0){
            FPion P46;
            P46.Modele=Mode; P46.Ouvrier=P46.Modele=="Worker";P46.Fusil=Tir;P46.Camp=Camp46;
            P46.PV=P46.MaxPV=100;
            P46.Pos=Point46+FVector2D(X/300.,Y/300.);
            P46.CaseIndex=FMath::RoundToInt(P46.Pos.X)+Colonnes*FMath::RoundToInt(P46.Pos.Y);
            Jeu.Pions.Add(P46);
        };
        if(Vue46==1 || Vue46==4){
            Ajouter46(TEXT("Guard"),-165,0);
            Ajouter46(TEXT("Guard"),0,35,true);
            Ajouter46(TEXT("Guard"),165,0,false,1);
        }
        if(Vue46==2 || Vue46==4 || Vue46==5)Ajouter46(TEXT("Rider"),Vue46==4?450:0,0);
        if(Vue46==3){Ajouter46(TEXT("Worker"),-148,0);Ajouter46(TEXT("Worker"),140,0);}
        Centre=Position(Point46);
        const FVector Cible46=Centre+FVector(0,Vue46==4?-625:0,(Vue46==2 || Vue46==5)?155:108);
        const FVector Oeil46=Cible46+(Vue46==4?FVector(610,2430,2560):(Vue46==2 || Vue46==5)?FVector(550,445,124):FVector(100,560,101));
        Vue->SetActorLocationAndRotation(Oeil46,(Cible46-Oeil46).Rotation());
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Livrees44"))){
        const auto Base44=Jeu.Pions[0].Pos;
        for(int J=0;J<6;++J){
            FPion P44;
            P44.Modele=J==0||J==5?TEXT("Catapult"):TEXT("Guard");
            P44.Role30=J==5?TEXT("Belier"):TEXT("");
            P44.PV=P44.MaxPV=100;
            P44.Pos=Base44+FVector2D((J-2.5)*1.12,4.7);
            P44.CaseIndex=FMath::RoundToInt(P44.Pos.X)+Colonnes*FMath::RoundToInt(P44.Pos.Y);
            Jeu.Pions.Add(P44);
        }
        Vitesse=0;
        Centre=Position(Base44)+FVector(0,565,256);
        const FVector Oeil44=Centre+FVector(900,3240,2010);
        Vue->SetActorLocationAndRotation(Oeil44,(Centre-Oeil44).Rotation());
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("SiegeFX"))){
        CibleFX=Jeu.Expo30(3,3);
        Centre=Position(Jeu.Pions[CibleFX].Pos); Zoom=2900; Vitesse=1;
        const FVector Aim=Centre+FVector(0,0,208),Eye=Aim+FVector(1050,1820,1280);
        Vue->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Raid40"))){
        const int R=Jeu.Pions.IndexOfByPredicate([](const FPion& P){return P.Camp==1 && P.Modele=="Rider";});
        if(R>=0){
            auto& Cavalier=Jeu.Pions[R];
            const bool Duel=FParse::Param(FCommandLine::Get(),TEXT("Lances40"));
            Cavalier.CaseIndex=Jeu.Pions[0].CaseIndex+4*Colonnes;
            Cavalier.Pos=Jeu.Pions[0].Pos+FVector2D(0,4);
            Cavalier.Cible=0;Cavalier.Chemin.Reset();
            if(Duel){
                auto& Ami=Jeu.Pions[5];Ami.Pos=Cavalier.Pos+FVector2D(1,0);Ami.CaseIndex=Cavalier.CaseIndex+1;
                Cavalier.Cible=5;Ami.Cible=R;
            }else{
                Cavalier.CaseIndex-=Colonnes;Cavalier.Pos.Y-=1;
                Jeu.Abriter30({1,2,3,4},0);Sel={0};
            }
            Centre=Position(Cavalier.Pos);Centre.Y-=Duel?0:510;Zoom=Duel?1900:3600;Vitesse=Duel?.54:.64;Cadrer();
        }
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Berger37"))){
        const int M=Jeu.Moutons[0];
        Jeu.Ordre({1,2,3,4},M);
        for(int I=0;I<65 && !Jeu.Brebis[0].Sol;++I)Jeu.Pas();
        for(int I=0;I<6;++I)Jeu.Pas();
        UE_LOG(LogTemp,Display,TEXT("BERGER37 fixe=%d sol=%d vivres=%d"),M==Jeu.Moutons[0],Jeu.Brebis[0].Sol,Jeu.Restant(M));
        Centre=Position({double(M%Colonnes)+1.,double(M/Colonnes)});Zoom=2700;Vitesse=0;Cadrer();
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Falaises35"))){
        Centre=FVector(26700,12300,0); Zoom=4200; Cadrer();
    }
    else if(Test && FParse::Param(FCommandLine::Get(),TEXT("Equipes35"))){
        bool Ok=true;
        for(int I=0;I<4;++I){
            FEmpire Simulation;
            const FPartieSolo Param={bool(I&1),bool(I&2),50*(I+1),I%3,-1};
            const bool Passe=Simulation.Init(Civ,Paysage.Sol,Paysage.Hauteur,false,Param) && Simulation.TesterSolo();
            UE_LOG(LogTemp,Display,TEXT("SOLO35 config=%d ok=%d"),I,Passe);
            Ok&=Passe;
        }
        UE_LOG(LogTemp,Display,TEXT("RTS_TEST %d Equipes35 map=%d"),Ok,Carte);
        Centre=Position({64.,71.});Zoom=7800;Cadrer();
    }
    else if(Test && FParse::Param(FCommandLine::Get(),TEXT("Osman30"))){
        if(FParse::Param(FCommandLine::Get(),TEXT("Charge30"))){
            Jeu.Charge30();
            Centre=Position({75,64});Zoom=32000;Cadrer();Sel.Reset();
        }else{
        int N=1,E=4;FParse::Value(FCommandLine::Get(),TEXT("Planche="),N);FParse::Value(FCommandLine::Get(),TEXT("Epoque="),E);
        int J=Jeu.Expo30(N,FMath::Clamp(E,1,4));Sel={FParse::Param(FCommandLine::Get(),TEXT("Batisseur30"))?1:J};
        Centre=Position(Jeu.Pions[J].Pos);
        if(FParse::Param(FCommandLine::Get(),TEXT("Vue34"))){Zoom=11200;Cadrer();}
        else {
        FVector V=Centre+FVector(0,0,N==15?502:N==1?317:245);
        FVector Eye=V+FVector(1050,1820,1280)*(N==15?1.6:N==1?1.49:1.22);
        Vue->SetActorLocationAndRotation(Eye,(V-Eye).Rotation());
        }
    }
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Revue26")) && Jeu.Pions.Num()>=5){
        int Premier=Jeu.Pions.Num()-5;
        int Decalage=1;
        FParse::Value(FCommandLine::Get(),TEXT("RevueCentre="),Decalage);
        FVector Cible=Position(Jeu.Pions[Premier+FMath::Clamp(Decalage,0,4)].Pos)+FVector(0,0,158);
        const bool Duo=FParse::Param(FCommandLine::Get(),TEXT("Duo29"));
        if(Duo)Cible=(Position(Jeu.Pions[Premier+2].Pos)+Position(Jeu.Pions[Premier+3].Pos))*.5+FVector(0,0,166);
        const FVector Oeil=Cible+(Duo?FVector(-173,652,117):FParse::Param(FCommandLine::Get(),TEXT("Detail29"))?FVector(72,407,59):Decalage==1?FVector(335,1210,370):FVector(145,645,154));
        Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
        if(FParse::Param(FCommandLine::Get(),TEXT("Tactique29"))){Centre=Cible-FVector(0,0,158);Zoom=2350;Cadrer();}
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("PlanDemo"))){
        Sel={1};Action(4);Survol=FPaysage::CaseLocale(-16,40);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Conseil")))Action(106);
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Chantier"))){Sel={1};Catalogue=true;Onglet=1;}
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Ouvriers")))Sel={1,2,3,4};
    if(Test && Siege){
        const auto* Options=FCommandLine::Get();
        if(FParse::Param(Options,TEXT("Escorte"))){Centre=FVector(36.5*300,66*300,0);Zoom=1590;Cadrer();}
        if(FParse::Param(Options,TEXT("Faubourg"))){Centre=FVector(113*300,68*300,0);Zoom=4900;Cadrer();}
        if(FParse::Param(Options,TEXT("Metiers"))){
            const auto Cible=Position(Jeu.Pions[1].Pos)+FVector(0,0,85);
            const auto Oeil=Cible+FVector(740,810,450);
            Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
        }
        if(FParse::Param(Options,TEXT("Arsenal"))||FParse::Param(Options,TEXT("Amiral"))){
            const bool Ok=Jeu.ConstruireFlotteTest();
            UE_LOG(LogTemp,Display,TEXT("RTS_ARSENAL %d"),Ok);
            for(int I=0;I<Jeu.Pions.Num();++I)if(Jeu.Pions[I].Modele=="ChantierNaval")Sel={I};
            Centre=FVector(30*300,87*300,0);Zoom=3750;Cadrer();
            if(FParse::Param(Options,TEXT("Amiral"))){
                FVector Cible(9000,26100,335),Oeil=Cible+FVector(1260,1860,850);
                Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
            }
        }
        if(FParse::Param(Options,TEXT("Murs18"))||FParse::Param(Options,TEXT("Tours18"))){
            const bool Pres=FParse::Param(Options,TEXT("Tours18"));
            const FVector Cible=Position({75.,65.})+FVector(0,0,295);
            const FVector Oeil=Cible+(Pres?FVector(-2950,3450,1630):FVector(-5200,5900,4650));
            Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
        }
        if(FParse::Param(Options,TEXT("Ports17"))){
            for(int I=0;I<Jeu.Pions.Num();++I)if(!Jeu.Pions[I].Camp && Jeu.Pions[I].Modele=="ChantierNaval")Sel={I};
            Centre=FVector(30*300,87*300,0);Zoom=6000;Cadrer();
        }
        if(FParse::Param(Options,TEXT("Ville17"))){Centre=FVector(129*300,83*300,0);Zoom=6500;Cadrer();}
        if(FParse::Param(Options,TEXT("Front17"))){Centre=FVector(81*300,65*300,0);Zoom=5600;Cadrer();}
        if(FParse::Param(Options,TEXT("Sipahi19"))){
            const auto Cible=Position(Jeu.Pions[5].Pos)+FVector(0,0,167);
            const auto Oeil=Cible+FVector(540,730,295);
            Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
        }
        if(FParse::Param(Options,TEXT("Ortas"))){
            const auto Cible=Position({36.5,66.})+FVector(0,0,100);
            const auto Oeil=Cible+FVector(714,1038,498);
            Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
        }
        if(FParse::Param(Options,TEXT("Marche15"))){
            for(int J=1;J<=4;++J)Jeu.Ordre({J},Jeu.Pions[J].CaseIndex+7*Colonnes);
            Centre=FVector(30*300,70*300,0);Zoom=2250;Cadrer();
        }
        if(FParse::Param(Options,TEXT("Bosquet"))){
            const auto Cible=Position({22.,57.})+FVector(0,0,290);
            const auto Oeil=Cible+FVector(-1190,1710,815);
            Vue->SetActorLocationAndRotation(Oeil,(Cible-Oeil).Rotation());
        }
        if(FParse::Param(Options,TEXT("Lisiere"))){Centre=FVector(22*300,57*300,0);Zoom=3900;Cadrer();}
    }
    if(Test && Siege){
        const auto* Args50=FCommandLine::Get();
        if(FParse::Param(Args50,TEXT("TestHalage50")) && !Jeu.TesterHalage50(false))
            UE_LOG(LogTemp,Error,TEXT("HALAGE50 ECHEC"));
        const int Vue53=FParse::Param(Args50,TEXT("Raid53"))?1:FParse::Param(Args50,TEXT("Sortie53"))?2:0;
        if(Vue53 || FParse::Param(Args50,TEXT("VueHalage50"))){
            if(!Jeu.TesterHalage50(true,Vue53))UE_LOG(LogTemp,Error,TEXT("HALAGE50 VUE ECHEC"));
            Vitesse=(!Vue53 && FParse::Param(Args50,TEXT("Convoi55")))?1.:0.;
            const FVector Foyer50=Vue53==1?FVector(136*300,22*300,220):Vue53==2?FVector(111*300,35*300,220):FVector(123*300,29*300,220);
            const FVector Oeil50=Foyer50+(Vue53==1?FVector(1600,-5900,4520):Vue53==2?FVector(4700,-10300,7200):FVector(2900,-15000,10000));
            Centre=Foyer50;
            Vue->SetActorLocationAndRotation(Oeil50,(Foyer50-Oeil50).Rotation());
            if(!Vue53)Action(540);
            if(FParse::Param(Args50,TEXT("Traction54"))){
                const auto& Rail54=Jeu.Halage50.Plan;
                double Ecart54=1.e10;
                for(const auto& Tr54:Jeu.Halage50.Convoi){
                    if(!Tr54.Value.SurRails())continue;
                    const double Delta54=FMath::Abs(Tr54.Value.S-Rail54.Abscisses.Last()*.45);
                    if(Delta54>=Ecart54)continue;
                    Ecart54=Delta54;
                    Centre=Rail54.Point(Tr54.Value.S+650.);
                    const FVector Vue54(400,-3900,2150);
                    Vue->SetActorLocationAndRotation(Centre+Vue54,(-Vue54).Rotation());
                }
            }
        }
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Hauteurs54"))){
        // R16 UE, hauteur en centimètres avec échelle Z de 32, niveau marin à 32768.
        // Les deux résolutions partagent le même domaine et le même centre de case.
        for(int Taille54:{1009,2017}){
            TArray<uint8> Brut54;
            Brut54.Reserve(2*Taille54*Taille54);
            const auto Sample54=[&](int X,int Y){
                const int Cell=FMath::Clamp(X,0,Colonnes-1)+Colonnes*FMath::Clamp(Y,0,LignesCarte-1);
                return Paysage.Sol[Cell]==1?-1400.:Paysage.AltitudeVisuelle({double(X),double(Y)});
            };
            for(int Y=0;Y<Taille54;++Y)for(int X=0;X<Taille54;++X){
                const double U=double(X)*Colonnes/(Taille54-1)-.5,V=double(Y)*LignesCarte/(Taille54-1)-.5;
                const int I=FMath::FloorToInt(U),J=FMath::FloorToInt(V);
                const double Z54=FMath::Lerp(FMath::Lerp(Sample54(I,J),Sample54(I+1,J),U-I),
                    FMath::Lerp(Sample54(I,J+1),Sample54(I+1,J+1),U-I),V-J);
                const int Code54=FMath::Clamp(FMath::RoundToInt(32768.+Z54*4.),0,65535);
                Brut54.Add(uint8(Code54));Brut54.Add(uint8(Code54>>8));
            }
            const FString Fichier54=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Constantinople_%d.r16"),Taille54);
            if(!FFileHelper::SaveArrayToFile(Brut54,*Fichier54)){UE_LOG(LogTemp,Error,TEXT("R16 echec %s"),*Fichier54);}
            else UE_LOG(LogTemp,Display,TEXT("R16 %d pas %.5f %.5f Z=32"),Taille54,300.*Colonnes/(Taille54-1),300.*LignesCarte/(Taille54-1));
        }
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Atlas54"))){
        Centre=FVector(166*300,67*300,0);Zoom=59800;Cadrer();
    }
    if(Test && Siege && FParse::Param(FCommandLine::Get(),TEXT("Portrait54"))){
        Sel.Reset();
        for(int I=0;I<Jeu.Pions.Num() && Sel.Num()<7;++I)
            if(!Jeu.Pions[I].Camp && Jeu.Pions[I].PV>0 && Jeu.Pions[I].Nom.Contains(TEXT("Janissaire")))Sel.Add(I);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Ouvriere49")))Sel={2};
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Expo48"))){
        // Planche de comparaison en lecture seule. Pas de pions ni d'obstacles simulés.
        Vitesse=0;
        int An48=4,Role48=0,Total48=0;
        FParse::Value(FCommandLine::Get(),TEXT("Age48="),An48);
        FParse::Value(FCommandLine::Get(),TEXT("Role48="),Role48);
        const FVector2D OrigineExpo48=Jeu.Pions[0].Pos+FVector2D(0,13.);
        for(int NumeroExpo48=0;NumeroExpo48<25;++NumeroExpo48){
            const auto Place=OrigineExpo48+FVector2D((2-NumeroExpo48%5)*5.8,(NumeroExpo48/5-2)*4.65);
            auto* Vue48=GetWorld()->SpawnActor<AStaticMeshActor>();
            auto* Pied48=Vue48->GetStaticMeshComponent();
            Pied48->SetMobility(EComponentMobility::Movable);
            Pied48->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Pied48->SetCanEverAffectNavigation(false);
            Vue48->SetActorLocation(FVector(Place*300.,Paysage.AltitudeVisuelle(Place)+15.));
            if(FLivrees44::Edifice(Vue48,101+NumeroExpo48,Role48,An48,Jeu.Teinte(0)))++Total48;
        }
        Centre=Position(OrigineExpo48);
        const FVector Focus48=Centre+FVector(0,0,180);
        const FVector Cam48=Focus48+FVector(0,7900,9400);
        Vue->SetActorLocationAndRotation(Cam48,(Focus48-Cam48).Rotation());
        UE_LOG(LogTemp,Display,TEXT("EXPO48 total=%d age=%d role=%d"),Total48,An48,Role48);
    }
    #include "Bataille48.inl"
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("SansCarte"))) MiniVisible=false;
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Duel39"))){
        int Depots=0,Actifs=0,Visibles=0;
        for(int T=0;T<155;++T){
            TArray<int> Charges;
            for(int I=0;I<Jeu.Pions.Num();++I){
                const auto& P=Jeu.Pions[I];
                if(P.Camp==1 && P.Ouvrier && P.Retour && P.Charge>0)Charges.Add(I);
            }
            Pas39(false);
            for(int I:Charges)if(Jeu.Pions[I].Charge==0 && !Jeu.Pions[I].Retour)++Depots;
        }
        for(const auto& P:Jeu.Pions)if(P.Camp==1 && P.Ouvrier && P.PV>0){
            Actifs+=P.Ressource>=0 || P.Retour;
            Visibles+=!Masque(P);
        }
        Action(821);
        UE_LOG(LogTemp,Display,TEXT("DUEL39 civ=%d base=%d actifs=%d depots=%d visibles=%d"),Jeu.Culture(1),Bases39[1],Actifs,Depots,Visibles);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Mine39"))){
        const int Base=Jeu.Pions[0].CaseIndex;
        const int Filon=Base-4+6*Colonnes;
        int Mine=Base-7+6*Colonnes;
        bool Construit=Jeu.Commander(27,Mine,{1});
        for(int T=0;T<240 && Jeu.FileActive(0).Num();++T)Pas39(false);
        Construit=Construit && Jeu.Pions.ContainsByPredicate([&](const FPion& B){return B.Modele=="Mine" && B.CaseIndex==Mine;});
        Jeu.Ordre({1},Filon);
        for(int T=0;T<360 && !Livraisons39.Contains(Mine);++T)Pas39(false);
        Centre=Position({double(Mine%Colonnes+1),double(Mine/Colonnes+1)});Zoom=2690;Cadrer();Vitesse=.6;
        UE_LOG(LogTemp,Display,TEXT("MINE39 construction=%d cible=%d depot=%d type=%d"),Construit,Mine,Livraisons39.Contains(Mine),Livraisons39.FindRef(Mine).Y);
    }
}
FVector AFrontHUD::Position(const FVector2D& P) const
{
    int32 I=FMath::Clamp(FMath::RoundToInt(P.Y),0,LignesCarte-1)*Colonnes+FMath::Clamp(FMath::RoundToInt(P.X),0,Colonnes-1);
    return FVector(P*300.,Paysage.Hauteur[I]);
}
void AFrontHUD::Actualiser(float Delta)
{
    if(!SiegeFX)SiegeFX=MakeShared<FFrontFX43>();
    auto& Effets=*SiegeFX;
    Effets.Debut(GetWorld(),Delta*Vitesse,Centre,Zoom,Vue->GetActorRotation());
    for(auto It=Effets.Secousses.CreateIterator();It;++It){
        It.Value()*=exp(-Delta*Vitesse*12.);
        if(It.Value().SizeSquared()<.25)It.RemoveCurrent();
    }
    for(int Q:Jeu.Champs30){
        if(!Champs30.Contains(Q)){
            auto* Champ=GetWorld()->SpawnActor<AStaticMeshActor>();
            auto* SolChamp=Champ->GetStaticMeshComponent();
            SolChamp->SetMobility(EComponentMobility::Movable);
            SolChamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Champ->SetActorLocation(Position({double(Q%Colonnes),double(Q/Colonnes)}));
            FAtelier24 Culture;
            Culture.Bloc({0,0,4},{286,286,13},FColor(103,64,35));
            for(int J=-4;J<=4;++J)for(int RangBle=-7;RangBle<=7;++RangBle)
                Culture.Bloc({J*30.,RangBle*17.,23},{11,12,30.+(J*RangBle)%12},FColor(206,162,69));
            Culture.Fixer(Champ);Champs30.Add(Q,Champ);
        }
        Champs30[Q]->SetActorHiddenInGame(!Jeu.Restant(Q));Paysage.Sol[Q]=Jeu.Restant(Q)?5:0;
    }
    HorlogeRue+=Delta*Vitesse;
    const FVector Oeil55=Vue->GetActorLocation();
    const bool Siege55=Jeu.Siege && !FParse::Param(FCommandLine::Get(),TEXT("SansBudget55"));
    if(Test && Jeu.Siege && (Image==120 || Image==350)){
        double Trajet55=0.;
        for(const auto& Tr55:Jeu.Halage50.Convoi)Trajet55+=Tr55.Value.S;
        UE_LOG(LogTemp,Display,TEXT("CONVOI55 image=%d budget=%d tour=%d distance=%.1f"),Image,int(Siege55),Jeu.Temps(),Trajet55);
    }
    int Projectile=0;
    for(const auto& Tir:Jeu.Boulets){
        const double U=(Jeu.Temps()-Tir.Depart+Reste*5.)/FEmpire::Vol;
        if(U<0 || U>=1)continue;
        if(!Projectiles.IsValidIndex(Projectile)){
            auto* B=GetWorld()->SpawnActor<AStaticMeshActor>();
            B->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            B->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            FLaine Boulet;
            Boulet.Forme({0,0,0},{34,34,34},{47,40,33});
            Boulet.Fixer(B);
            Projectiles.Add(B);
        }
        const FVector ButTir=Position(Tir.Mur>=0?Tir.But:Jeu.Pions[Tir.Cible].Pos)+FVector(0,0,Tir.Mur>=0?390:110);
        FVector OrigineTir=Position(Tir.Origine)+FVector(0,0,126);
        OrigineTir+=(ButTir-OrigineTir).GetSafeNormal()*175;
        auto* Boule=Projectiles[Projectile++];
        Boule->SetActorHiddenInGame(false);
        Boule->SetActorScale3D(FVector(Tir.Pierre?1.32:1.));
        const double ArcFX=Tir.Pierre?3600:1450;
        Effets.Boulet(FMath::Lerp(OrigineTir,ButTir,U)+FVector(0,0,ArcFX*U*(1.-U)),(ButTir-OrigineTir+FVector(0,0,ArcFX*(1.-2.*U))).GetSafeNormal());
        Boule->SetActorLocation(FMath::Lerp(OrigineTir,ButTir,U)+FVector(0,0,ArcFX*U*(1.-U)));
    }
    while(Projectile<Projectiles.Num())Projectiles[Projectile++]->SetActorHiddenInGame(true);
    const auto& SitesBatir=Jeu.FileActive(0);
    int ICh=-1,Etape=-1;
    if(SitesBatir.Num()){
        const auto& C=SitesBatir[0];
        if(const auto* Plan=Jeu.Fiche(C.Action)){
            ICh=C.CaseIndex;
            Etape=C.SurPlace?1+int(3.*(Plan->Temps-C.Temps)/FMath::Max(1,Plan->Temps)):0;
        }
    }
    if(ICh!=DernierSite || Etape!=AncienneEtape){
        if(Poutres.IsValid())Poutres->Destroy();
        DernierSite=ICh;AncienneEtape=Etape;
        if(ICh>=0){
            Poutres=Paysage.Echafaudage(GetWorld(),ICh,Etape);
            if(Etape>0)Jouer(TEXT("chantier"),2,.46f);
        }
    }
    for(int J=0;J<Jeu.Moutons.Num();++J){
        int I=Jeu.Moutons[J];
        auto& Animal=Troupeau.FindOrAdd(J);
        const auto& B=Jeu.Brebis[J];
        if(I<0 || (!Jeu.Siege && B.Camp!=0 && !Exploration.Visible(I))){
            if(Animal.Corps)Animal.Corps->SetActorHiddenInGame(true);
            continue;
        }
        FVector Q=Position({double(I%Colonnes),double(I/Colonnes)});
        if(Vue46==3 && J==0)Q=Centre+FVector(0,72,0);
        if(!Animal.Corps)Animal.Creer(GetWorld(),J,Q);
        Animal.Corps->SetActorHiddenInGame(false);
        if(Vue46==3 && J==0)Animal.Corps->SetActorLocationAndRotation(Q,FRotator(0,40,0));
        Animal.Animer(Q,B,Delta*Vitesse,HorlogeRue,Jeu.Restant(I),Jeu);
    }
    if(Jeu.Siege)Paysage.ChaineVisible50(Jeu.Halage50.Fermee);
    for(auto& Paire:Ailes)Paire.Value->SetRelativeRotation(FRotator(HorlogeRue*31,0,0));
    for(const auto& Pair:Fortifications)
    {
        const auto& Mur=Jeu.Murs.FindChecked(Pair.Key);
        if(Mur.PV==Mur.MaxPV)continue;
        auto* Bloc=Pair.Value;
        if(Effets.Batiment(Bloc,-1-Pair.Key,Mur.PV,Mur.MaxPV,Position({double(Pair.Key%Colonnes),double(Pair.Key/Colonnes)}),0,true,Test))Jouer(TEXT("kalkan"),4,.9f);
    }
    int Rang55=0;
    for(auto& Passant:Passants)
    {
        ++Rang55;
        auto* Peau=Passant.CorpsCivil.Peau;
        if(!Peau)continue;
        const FVector D=Passant.Fin-Passant.Debut;
        const double DistanceRue=FMath::Max(1.,D.Size());
        // Les passants ralentissent devant les commerces et lèvent le bras à l'arrêt.
        const double T=HorlogeRue*265./DistanceRue+Passant.Phase;
        const double U=Passant.AuPoste?0.:FMath::Clamp(.5-.64*FMath::Cos(T),0.,1.);
        FVector Lieu=Passant.Debut+D*U;
        if(!Passant.AuPoste && Lieu.Y<88.5*300)
            Lieu.Z=Paysage.AltitudeVisuelle(FVector2D(Lieu)/300.)+4;
        const bool HorsChamp=FVector::DistSquared2D(Vue->GetActorLocation(),Lieu)>FMath::Square(14000.);
        Peau->SetVisibility(!HorsChamp);
        if(HorsChamp)continue;
        const double Sens=Passant.AuPoste?1.:FMath::Sin(T);
        const double MarcheRue=Passant.AuPoste?0.:FMath::Clamp(FMath::Min(U,1.-U)*12.,0.,1.);
        const double Geste=HorlogeRue*3.1+Passant.Phase;
        const double Salut=(1.-MarcheRue)*FMath::SmoothStep(-.2,.75,FMath::Sin(Geste*.43));
        const double CapRue=D.Rotation().Yaw+(Sens>0?-90:90)+17.*Salut*FMath::Sin(Geste);
        Peau->SetWorldLocationAndRotation(Lieu,FMath::RInterpTo(Peau->GetComponentRotation(),FRotator(0,CapRue,0),Delta,9));
        const double Foulee=U*DistanceRue*.043*(Sens>0?1.:-1.);
        const int Pas55=Siege55 && FVector::DistSquared(Oeil55,Lieu)>FMath::Square(10500.)?4:1;
        if(Image<2 || (Image+Rang55)%Pas55==0)
            Passant.CorpsCivil.Animer({MarcheRue>0?Foulee:Geste,MarcheRue,Salut},0,true,Delta*Pas55);
    }
    while(Corps.Num()<Jeu.Pions.Num())
    {
        const FPion& P=Jeu.Pions[Corps.Num()];
        FString Nom=P.Planche?FString(TEXT("Barracks")):P.Modele;
        const int32 Style=Jeu.Culture(P.Camp);
        bool Siege=Nom=="Hall";
        const auto& StyleData=Identites[Style];
        if(Siege) Nom=StyleData.Centre=="Hall"?TEXT("KonakCivil"):StyleData.Centre;
        if(Nom=="Rider")Nom=TEXT("Sipahi");
        if(Nom=="Stable")Nom=TEXT("House");
        if(Nom=="Catapult"||Nom=="Falconet")Nom=TEXT("Cannon");
        if(Nom=="Moulin")Nom=TEXT("Konak");
        const bool Civil=Nom=="KonakCivil" || Nom=="Sipahi";
        const bool MaisonNeuve=Nom=="House" && StyleData.Centre=="Hall" && P.CaseIndex%4!=0;
        if(MaisonNeuve) Nom=P.CaseIndex%3==0?TEXT("Mercier"):P.CaseIndex%3==1?TEXT("Teinturerie"):TEXT("Entrepot");
        else if(Nom=="House" && StyleData.Centre=="Hall")Nom=TEXT("Konak");
        if(Nom=="RoyalKeep") Nom="Keep";
        if(Nom=="ImperialPalace") Nom="Barracks";
        if(Nom=="Guard") Nom=StyleData.Garde;

        auto& Mesh=Modeles.FindOrAdd(Nom);
        const bool Humain=Nom.StartsWith("Guard") || Nom=="Worker" || Nom=="Sipahi";
        if(!Humain && !Mesh)
        {
            const FString Mer=Nom=="Galere"?TEXT("GalereAmirale"):Nom;
            const FString Path=Civil?FString::Printf(TEXT("/Game/SeuilU2/Civils/%s/StaticMeshes/%s.%s"),*Nom,*Nom,*Nom):(Nom=="Galere"||Nom=="ChantierNaval")?FString::Printf(TEXT("/Game/SeuilU2/Arsenal/%s/StaticMeshes/%s.%s"),*Mer,*Mer,*Mer):MaisonNeuve?FString::Printf(TEXT("/Game/SeuilU2/Ateliers/%s/StaticMeshes/%s.%s"),*Nom,*Nom,*Nom):P.Navire?FString::Printf(TEXT("/Game/SeuilU2/Port/%s/StaticMeshes/%s.%s"),*Nom,*Nom,*Nom):(Nom=="Konak" || Nom=="Yali")?FString::Printf(TEXT("/Game/SeuilU2/Mahalle/%s/StaticMeshes/%s.%s"),*Nom,*Nom,*Nom):Nom=="GrandeCoupole"?FString(TEXT("/Game/SeuilU2/Cites/GrandeCoupole/StaticMeshes/GrandeCoupole.GrandeCoupole")):FString::Printf(TEXT("/Game/SeuilU2/Modeles/%s/%s/StaticMeshes/%s.%s"),*Nom,*Nom,*Nom,*Nom);
            Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Mesh) UE_LOG(LogTemp,Error,TEXT("RTS_MESH %s"),*Nom);
        }
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* M=A->GetStaticMeshComponent();
        M->SetMobility(EComponentMobility::Movable);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        // Les habillages procéduraux ne doivent pas initialiser les matériaux Nanite du substitut.
        const bool Remplace44=P.Batiment && Style>0 && !Jeu.Siege && FLivrees44::Genre(P.Modele)>=0;
        if(Remplace44 || P.Planche || P.Modele=="Catapult")M->bDisallowNanite=true;
        M->SetStaticMesh(P.Modele=="Catapult"?nullptr:Mesh);
        auto& Rig=Silhouettes.AddDefaulted_GetRef();
        if(Humain)
        {
            const FString Cle46=Nom=="Sipahi"?(Style==1||Style==2||P.RangMonte>=2?TEXT("Chevalier"):TEXT("Sipahi")):
                P.Ouvrier?(Corps.Num()%2?TEXT("Paysan"):TEXT("Maraichere")):
                P.Fusil?TEXT("Fusilier"):Style==0?TEXT("Orta"):TEXT("Garde");
            if(auto* B=Unites46.FindOrAdd(Corps.Num()).Lier(A,Cle46,Jeu.Teinte(P.Camp)))
                Rig.Lier(B,CastChecked<USkeletalMesh>(B->GetSkinnedAsset()));
        }
        const double Scale=Humain?1.12:Nom=="KonakCivil"?1.:MaisonNeuve?.94:(Nom=="Galere"||Nom=="ChantierNaval")?1.:P.Navire?.76:(Nom=="Konak" || Nom=="Yali")?.94:Nom=="GrandeCoupole"?1.12:P.Modele=="RoyalKeep"?.56:P.Modele=="ImperialPalace"?1.27:Siege ? StyleData.Echelle : P.Batiment?(Nom=="Keep"?.37:Nom=="Hall"?.58:.62f):1.16;
        A->SetActorScale3D(FVector(Scale));
        if(P.Modele=="Falconet")A->SetActorScale3D(FVector(.79));
        if(!P.Planche && (P.Modele=="Catapult"||P.Modele=="Stable"||(P.Modele=="Keep" && Style==0))){
            M->SetVisibility(false,false);
            A->SetActorScale3D(FVector(1.));
            if(P.Modele=="Keep"){
                FTopkapi Art;Art.Palais(Jeu.Teinte(P.Camp));Art.Fixer(A);
            }else{
                FLivrees44 Art;
                if(P.Modele=="Stable"){Art.Ecurie(Jeu.Teinte(P.Camp));Art.Fixer(A);}
                else if(P.Role30=="Belier")Art.Belier(A,Style,Jeu.Teinte(P.Camp));
                else Art.Machine(A,Style,Jeu.Teinte(P.Camp));
            }
        }
        if(P.Modele=="Cannon" && !P.Camp && Civ==0){
#include "Sahi.inl"
        }
        if(!P.Planche && P.Modele=="Moulin"){M->SetVisibility(false,false);A->SetActorScale3D(FVector(1.));Ailes.Add(Corps.Num(),FLaine().Ailes(A));}
        if(P.Modele=="House" && Mesh){
            const auto Taille=Mesh->GetBounds().BoxExtent*2;
            if(Taille.X>1 && Taille.Y>1)A->SetActorScale3D(FVector(612./Taille.X,612./Taille.Y,Scale));
        }
        A->SetActorRotation(FRotator(0,P.Navire?(P.Camp?180:0):P.Batiment?0:P.Camp?68:-68+(Humain?(Corps.Num()*29%41)-20:0),0));
        if(!Remplace44 && ((Siege && !Civil) || Nom=="GrandeCoupole" || P.Modele=="RoyalKeep" || P.Modele=="ImperialPalace"))
        {
            for(int32 Cote:{-1,1})
            {
                auto* Aile=NewObject<UStaticMeshComponent>(A);
                Aile->SetupAttachment(M);
                Aile->SetMobility(EComponentMobility::Movable);
                Aile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                const FString Annexe=P.Modele=="RoyalKeep"?FString(TEXT("Barracks")):P.Modele=="ImperialPalace"?FString(TEXT("House")):StyleData.Aile;
                const FString Cle=FString::Printf(TEXT("/Game/SeuilU2/Modeles/%s/%s/StaticMeshes/%s.%s"),*Annexe,*Annexe,*Annexe,*Annexe);
                Aile->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Cle));
                Aile->SetRelativeLocation(FVector(Cote*505./Scale,-80./Scale,15./Scale));
                Aile->SetRelativeScale3D(FVector(.46/Scale));
                Aile->SetRelativeRotation(FRotator(0,Cote*22,0));
                Aile->RegisterComponent();
            }
        }
        if(!Remplace44 && ((Siege && !Civil) || Nom=="GrandeCoupole" || P.Modele=="RoyalKeep" || P.Modele=="ImperialPalace"))
        {
            auto* Cour=NewObject<UStaticMeshComponent>(A);
            Cour->SetupAttachment(M);
            Cour->SetMobility(EComponentMobility::Movable);
            Cour->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cour->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SeuilU2/Atelier/Parvis/StaticMeshes/Parvis.Parvis")));
            Cour->SetRelativeScale3D(FVector(1./Scale));
            Cour->SetRelativeLocation(FVector(0,0,(Nom=="Barracks"?65:37)/Scale));
            Cour->RegisterComponent();
        }
        // FVector ne met pas à zéro ses composantes par défaut. Ne pas déformer
        // le squelette en interpolant depuis un état de marche ou de travail indéfini.
        Cycles.Emplace(Corps.Num()*1.97,0.,0.);
        if(!Humain && !Civil && !P.Batiment && !P.Navire && Nom!="Cannon")
        {
            const FString Cle=FString::Printf(TEXT("/Game/SeuilU2/Modeles/%s/%s/Textures/%s_Palette.%s_Palette"),*Nom,*Nom,*Nom,*Nom);
            auto* Texture=LoadObject<UTexture2D>(nullptr,*Cle);
            auto* Peau=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Atelier/M_Mouvement.M_Mouvement"));
            if(Texture && Peau)
            {
                M->SetBoundsScale(1.62f);
                for(int32 J=0;J<M->GetNumMaterials();++J)
                {
                    const FString Slot=M->GetMaterial(J)->GetName();
                    const bool Metal=Slot.Contains(TEXT("Steel")) || Slot.Contains(TEXT("Copper"));
                    auto* Anim=M->CreateDynamicMaterialInstance(J,Peau);
                    Anim->SetTextureParameterValue(TEXT("Palette"),Texture);
                    Anim->SetScalarParameterValue(TEXT("Roughness"),Metal?.39f:.81f);
                    Anim->SetScalarParameterValue(TEXT("Metallic"),Metal?.57f:0.f);
                    Anim->SetScalarParameterValue(TEXT("TypeCorps"),P.Ouvrier?1:Nom=="Rider"?2:0);
                }
            }
        }
        if(Test && FParse::Param(FCommandLine::Get(),TEXT("Revue26")) && Corps.Num()>=Jeu.Pions.Num()-5)
            A->SetActorRotation(FRotator(0,P.RangMonte?(FParse::Param(FCommandLine::Get(),TEXT("Duo29"))?-42:40):5,0));
        Corps.Add(A); Affiches.Add(Position(P.Pos));Decalages.Add(FVector::ZeroVector);
    }
    // Les unités empruntant exactement la même route se répartissent en rangs.
    // Budget visuel de poses. Ne modifie ni les pas de simulation ni les ordres.
    const auto Qualite47=Scalability::GetQualityLevels();
    const int Seuil47=Qualite47.ViewDistanceQuality<=1?56:(Qualite47.ViewDistanceQuality==2?85:112);
    if(Test && Image==85)
        UE_LOG(LogTemp,Display,TEXT("VISUEL47 TSR=%.1f GI=%d ombres=%d feuillage=%d poses=%d"),
            Qualite47.ResolutionQuality,Qualite47.GlobalIlluminationQuality,Qualite47.ShadowQuality,Qualite47.FoliageQuality,Seuil47);
    TMap<FIntPoint,int32> Rangs;
    for(int32 I=0;I<Corps.Num();++I)
    {
        auto& P=Jeu.Pions[I]; auto* A=Corps[I];
        #include "Attelage54.inl"
        if(P.PV>0 && (Masque(P)||P.Abri30>=0)){A->SetActorHiddenInGame(true);continue;}
        if(P.PV>0 && A->IsHidden()){A->SetActorHiddenInGame(false);Affiches[I]=Position(P.Pos);}
        if(P.Batiment && P.PV<P.MaxPV){
            if(Effets.Batiment(A,I,P.PV,P.MaxPV,Position(P.Pos),P.Planche?P.Planche*10+Jeu.Ere(P.Camp):0,!Masque(P),Test))Jouer(TEXT("kalkan"),4,.9f);
            if(P.PV<=0)continue;
        }
        if(P.PV<=0){if(!A->IsHidden()){
            if(auto* U46=Unites46.Find(I);U46 && U46->Chute(Delta*Vitesse))continue;
            A->SetActorHiddenInGame(true);if(Silhouettes[I].Peau)Silhouettes[I].Peau->SetComponentTickEnabled(false);}continue;}
        const bool Costume48=P.Batiment && P.Camp==0 && Portail.Style48>0 && !Jeu.Siege;
        auto Habiller48=[&](){
            return FLivrees44::Edifice(A,100+Portail.Style48,FLivrees44::Genre(P.Modele),Jeu.Ere(P.Camp),
                Jeu.Teinte(P.Camp),I==0?Portail.Maquette48:-1,P.Planche!=0);
        };
        if(P.Planche){
            #include "Rendu30.inl"
            if(Costume48)Habiller48();
            if(P.Modele=="Mine"){
                auto& Atelier=Convoyeurs39.FindOrAdd(I);
                if(!Atelier)Atelier=MakeShared<FConvoyeur39>();
                const auto* Lot=Livraisons39.Find(P.CaseIndex);
                Atelier->Poser(A,Lot?Jeu.Temps()+Reste*5.-Lot->X:-1.,Lot?Lot->Y:0);
            }
        }else if(Costume48 && Habiller48()){
            // L'acteur racine conserve l'emprise et le comportement de la civilisation jouée.
        }else if(P.Batiment && Jeu.Culture(P.Camp)>0 && !Jeu.Siege &&
                FLivrees44::Edifice(A,Jeu.Culture(P.Camp),FLivrees44::Genre(P.Modele),Jeu.Ere(P.Camp),Jeu.Teinte(P.Camp))){
            // Les acteurs existants conservent leur collision et leur emprise.
        }else if(P.Batiment && ((!Jeu.Siege && P.Modele=="Hall") || P.Modele=="House" || P.Modele=="Barracks")){
            const int Epoque=Jeu.Ere(P.Camp);
            static const FName Etapes[]={TEXT("Hameau22"),TEXT("Bourg22"),TEXT("Fort22"),TEXT("Empire22")};
            if(!A->Tags.Contains(Etapes[Epoque-1])){
                for(auto Cle:Etapes)A->Tags.Remove(Cle);
                A->Tags.Add(Etapes[Epoque-1]);
                const int Culture=Jeu.Culture(P.Camp);
                const FColor Clan=Jeu.Teinte(P.Camp);
                if((P.Modele=="House" && Culture==0 && Epoque>=3)||P.Modele=="Barracks"){
                    auto* Racine=A->GetRootComponent();
                    TArray<USceneComponent*> Pieces;
                    Racine->GetChildrenComponents(false,Pieces);
                    for(auto* M:Pieces)if(M->ComponentHasTag(TEXT("Charpente")))M->DestroyComponent();
                    Racine->SetVisibility(false,true);
                    FAtelier24 Art;
                    if(P.Modele=="House")Art.Maison(Epoque,Clan);
                    else Art.Caserne(Clan,Epoque>=3);
                    auto* Morceau=Art.Fixer(A);
                    Morceau->ComponentTags.Add(TEXT("Charpente"));
                    Morceau->SetRelativeScale3D(FVector(1)/A->GetActorScale3D());
                }else FCharpente().Changer(A,Epoque,P.Modele,Clan);
                if(Test)UE_LOG(LogTemp,Display,TEXT("RTS_BOIS22 %s age=%d camp=%d"),*P.Modele,Epoque,P.Camp);
            }
        }
        // Interpolation temporelle entre deux états, indépendante de la fréquence du rendu.
        const bool Interpole=!P.Batiment && PositionsAvantPas.IsValidIndex(I);
        const FVector2D Q=Interpole?FMath::Lerp(PositionsAvantPas[I],P.Pos,FMath::Clamp(Reste*5.,0.,1.)):P.Pos;
        FVector But=Position(Q);
        if(P.Guetteur){
            if(auto** Tour=Fortifications.Find(P.CaseIndex)){
                FVector Orig,Dim;(*Tour)->GetActorBounds(false,Orig,Dim);
                But.Z=Orig.Z+Dim.Z-(Paysage.Theodose.Contains(P.CaseIndex)?76.:18.)*(*Tour)->GetActorScale3D().Z;
                if(Test && Image==85 && P.CaseIndex==FPaysage::CaseLocale(27,44))
                    UE_LOG(LogTemp,Display,TEXT("RTS_GARDE %s mur=%s dim=%s"),*But.ToString(),*Orig.ToString(),*Dim.ToString());
            }
            if(Jeu.Pions.IsValidIndex(P.Cible)){
                const auto D=Position(Jeu.Pions[P.Cible].Pos)-But;
                A->SetActorRotation(FRotator(0,D.Rotation().Yaw-90,0));
            }
            Affiches[I]=But;A->SetActorLocation(But);
            if(Silhouettes[I].Peau)Silhouettes[I].Animer(FVector::ZeroVector,P.Horloge>16?1.:0.,false,Delta*Vitesse);
            continue;
        }
        if(P.Navire){
            FRotator Rotation50;
            if(Jeu.Siege && Jeu.Halage50.Pose(I,FMath::Clamp(Reste*5.,0.,1.),But,Rotation50)){
                Affiches[I]=But;
                A->SetActorLocationAndRotation(But,Rotation50);
                continue;
            }
            const double Phase=HorlogeRue*1.81+I*3.;
            But.Z=(Jeu.Siege?0.:-60.)+5*FMath::Sin(Phase);
            const FVector Cap=But-Affiches[I];
            const double Direction=Cap.Size2D()>1.?Cap.Rotation().Yaw:A->GetActorRotation().Yaw;
            A->SetActorRotation(FMath::RInterpTo(A->GetActorRotation(),FRotator(1.1*FMath::Sin(Phase),Direction,2.4*FMath::Cos(Phase*.72)),Delta,4.));
            Affiches[I]=But;
            A->SetActorLocation(But);
            continue;
        }
        const bool Habille44=P.Batiment && A->Tags.Contains(TEXT("Livree44"));
        if(P.Planche || Habille44)But.Z+=16;
        if(P.Modele=="ChantierNaval"){
            const int D=Jeu.Cale(P.CaseIndex)-P.CaseIndex;
            A->SetActorRotation(FRotator(0,(P.Planche?180:0)+(D==3? -90:D==-3?90:D>0?0:180),0));
            But.Z-=12;
        }else if(!Habille44 && P.Modele=="Hall" && Identites[Jeu.Culture(P.Camp)].Centre=="Hall")But.Z-=5;
        else if(!Habille44 && !P.Planche && P.Batiment && P.Modele!="Bazaar") But.Z-=P.Modele=="Hall"&&Civ==2?62:33;
        if(Charge && I>=Corps.Num()-160) But.X+=105*FMath::Sin(Image*.045+I*.2f);
        if(!P.Batiment)
        {
            FIntPoint Cle(FMath::RoundToInt(But.X/36.),FMath::RoundToInt(But.Y/36.));
            const int32 Rang=Rangs.FindOrAdd(Cle)++;
            FVector RangCible=FVector::ZeroVector;
            if(Rang>0)
            {
                static const FIntPoint Places[]={{1,0},{-1,0},{0,1},{1,1},{-1,1},{0,-1},{1,-1},{-1,-1}};
                const auto Place=Places[(Rang-1)%8];
                const double Pas=101.*(1+(Rang-1)/8);
                RangCible=FVector(Place.X*Pas,Place.Y*Pas,0);
            }
            if(P.Ouvrier && P.Ressource>=0 && !P.Retour){
                const int J=Jeu.Moutons.IndexOfByKey(P.Ressource);
                if(J<0 && P.Metier==0 && !P.Chemin.IsValidIndex(P.Prochain)){
                    FVector Fruit=Position({double(P.Ressource%Colonnes),double(P.Ressource/Colonnes)});
                    RangCible+=Fruit+(But-Fruit).GetSafeNormal2D()*159-But;
                }
                if(J>=0 && Troupeau.Contains(J) && Troupeau[J].Corps){
                    const FVector LieuBete=Troupeau[J].Corps->GetActorLocation();
                    if(Jeu.Brebis[J].Berger==I)RangCible=LieuBete+FVector(-168,54,0)-But;
                    else if(Jeu.Brebis[J].Sol && !P.Chemin.IsValidIndex(P.Prochain)){
                        FVector D=(But-LieuBete).GetSafeNormal2D();
                        RangCible+=LieuBete+D*108-But;
                    }
                }
            }
            Decalages[I]=FMath::VInterpTo(Decalages[I],RangCible,Delta,9);
            But+=Decalages[I];
            But.Z=Paysage.AltitudeVisuelle(FVector2D(But)/300.);
        }
        FVector V=But-Affiches[I];
        const FVector Avant=Affiches[I];
        Affiches[I]=Interpole?But:FMath::VInterpTo(Avant,But,Delta,8);
        if(!P.Batiment)
        {
            const bool AuTravail=P.Ouvrier && P.Ressource>=0 && !P.Retour && !P.Chemin.IsValidIndex(P.Prochain)
                && FMath::Abs(P.CaseIndex%Colonnes-P.Ressource%Colonnes)+FMath::Abs(P.CaseIndex/Colonnes-P.Ressource/Colonnes)<=1;
            const bool Bouge=!AuTravail && V.Size2D()>Delta*12.;
            const bool Bati=P.Ouvrier && Jeu.FileActive(0).Num() && Jeu.FileActive(0)[0].Ouvrier==I && Jeu.FileActive(0)[0].SurPlace;
            bool Outil=AuTravail;
            FVector Cap=V;
            if(P.Ouvrier && Jeu.Brebis.ContainsByPredicate([I](const FBrebis& B){return B.Berger==I;})){Outil=false;Cap=FVector(1,.6,0);}
            if(!Bouge && Outil)Cap=Position(FVector2D(P.Ressource%Colonnes,P.Ressource/Colonnes))-But;
            if(Bati){
                const int QSite=Jeu.FileActive(0)[0].CaseIndex;
                Cap=Position({double(QSite%Colonnes),double(QSite/Colonnes)})-But;
                Outil=true;
            }
            if(P.Fusil && P.Impact>=0 && Jeu.Temps()-P.Feu<6)Cap=Position({double(P.Impact%Colonnes),double(P.Impact/Colonnes)})-But;
            if(P.Mur>=0)Cap=Position({double(P.Mur%Colonnes),double(P.Mur/Colonnes)})-But;
            if(!Outil && !Bouge && Jeu.Pions.IsValidIndex(P.Cible))Cap=Position(Jeu.Pions[P.Cible].Pos)-But;
            if(AuTravail && Outil){
                int J=Jeu.Moutons.IndexOfByKey(P.Ressource);
                if(J>=0 && Troupeau.Contains(J) && Troupeau[J].Corps)Cap=Troupeau[J].Corps->GetActorLocation()-But;
                Cap.Z=0;
            }
            if(Jeu.Pions.IsValidIndex(P.Face40))Cap=Position(Jeu.Pions[P.Face40].Pos)-But;
            if(Cap.Size2D()>Delta*12.) A->SetActorRotation(FMath::RInterpTo(A->GetActorRotation(),FRotator(0,Cap.Rotation().Yaw-90,0),Delta,11));
            auto& C=Cycles[I];
            const double Parcours=(Affiches[I]-Avant).Size2D();
            // En bataille dense, échelonner les mises à jour de la pose sur deux trames.
            const bool Reduit=Corps.Num()>(Silhouettes[I].Peau?Seuil47:85) && !P.Ouvrier;
            // LOD temporel de la pose uniquement. La position et le cycle avancent chaque image.
            const double Dist55=Siege55?FVector::DistSquared(Oeil55,Affiches[I]):0.;
            const int Pas55=Dist55>FMath::Square(22000.)?6:Dist55>FMath::Square(13000.)?4:(Reduit?2:1);
            const bool Differer=(I+Image)%Pas55!=0 && (!Siege55 || Image>1);
            C.X+=Parcours*(P.Modele=="Rider"?.018:P.Ouvrier?.031:.032)+Delta*Vitesse*(Bouge?0:Outil?5.4:2.1);
            C.Y=FMath::FInterpTo(C.Y,Bouge?1.:0.,Delta,14.);
            C.Z=FMath::FInterpTo(C.Z,Outil?1.:0.,Delta,9.);
            const double Phase40=Jeu.Temps()-P.Feu+Reste*5.;
            const float Attaque=!P.Ouvrier && Phase40>=0 && Phase40<3. ? FMath::Clamp(Phase40<.7?Phase40/.7:(3.-Phase40)/2.3,0.,1.):0.;
            if(P.Ouvrier){
                bool Berger=Jeu.Brebis.ContainsByPredicate([I](const FBrebis& B){return B.Berger==I;});
                const bool Porte=P.Viande && P.Charge>0 && Silhouettes[I].Peau;
                if(Test && Image==85 && I==1)UE_LOG(LogTemp,Display,TEXT("RTS_PANIER visible=%d viande=%d trajet=%d"),Porte,P.Charge,P.Prochain);
                if(Porte && !Paniers.Contains(I))Paniers.Add(I,FLaine().Quartiers(A));
                if(auto** Panier=Paniers.Find(I)){
                    (*Panier)->SetVisibility(Porte);
                    if(Porte){
                        const auto Main=Silhouettes[I].Peau->GetSocketTransform(TEXT("hand_l"),RTS_Actor);
                        (*Panier)->SetRelativeLocation(Main.GetLocation()+FVector(0,6,3));
                    }
                }
                if(Berger && !Cannes.Contains(I))Cannes.Add(I,FLaine().Houlette(A));
                if(auto** Canne=Cannes.Find(I)){
                    (*Canne)->SetVisibility(Berger);
                    if(Berger && Silhouettes[I].Peau){
                        auto* PeauBerger=Silhouettes[I].Peau;
                        const FVector Poignet=PeauBerger->GetSocketTransform(TEXT("hand_r"),RTS_Actor).GetLocation();
                        (*Canne)->SetRelativeLocation(Poignet+FVector(0,3,-8));
                    }
                }
            }
            if(P.Modele=="Cannon" && P.Impact>=0) Affiches[I]-=A->GetActorRightVector()*FMath::Max(0.,1.-(Jeu.Temps()-P.Feu+Reste*5.)/2.)*21.;
            auto* M=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
            if(Corps.Num()>85 && M->CastShadow) M->SetCastShadow(false);
            auto& Rig=Silhouettes[I];
            if(Rig.Peau)
            {
                const bool Ombre=Dist55<FMath::Square(18500.) &&
                    (!P.Camp || FVector::DistSquared(Affiches[I],Centre)<FMath::Square(2900.));
                if(Rig.Peau->CastShadow!=Ombre)Rig.Peau->SetCastShadow(Ombre);
                const int Bete=Outil && P.Ressource>=0?Jeu.Moutons.IndexOfByKey(P.Ressource):-1;
                const bool AGenoux=Outil && !Bati && Jeu.Restant(P.Ressource)>0 &&
                    (Bete>=0?Jeu.Brebis[Bete].Sol:Paysage.Sol[P.Ressource]==5);
                if(Test && I==1 && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_GESTE outil=%d bas=%d res=%d cap=%s yaw=%.1f vis=%s"),Outil,AGenoux,P.Ressource,*Cap.ToString(),A->GetActorRotation().Yaw,*Rig.Peau->GetRightVector().ToString());
                if(P.Fusil){
                    const double Duree=Jeu.Temps()-P.Feu+Reste*5.;
                    Rig.Visee=FMath::FInterpTo(Rig.Visee,(Duree<2.1 || (P.Cible>=0 && !Bouge && Duree>5.5))?1.:0.,Delta,13.);
                    Rig.Recul=FMath::Max(0.,1.-Duree/1.3);
                    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Visee29")))Rig.Visee=1.;
                }
                if(Vue46==5 && I==Premiere46){
                    C.X=Image*.13; C.Y=1.;
                }
                if(!Differer && P.Modele=="Rider")Unites46.FindChecked(I).Allure(C.X,C.Y,HorlogeRue,Attaque,false);
                else if(!Differer)Rig.Animer(C,Attaque,P.Modele=="Worker",Delta*Pas55,AGenoux);
                if(P.Fusil && !Differer)Unites46.FindChecked(I).Epauler(Rig.Visee,Rig.Recul);
                if(Rig.Arme && !Differer){
                    FVector Main=Rig.Peau->GetSocketTransform(TEXT("hand_r"),RTS_Actor).GetLocation();
                    Rig.Arme->SetRelativeLocation(Main);
                    Rig.Arme->SetRelativeRotation(FRotator(0,0,15+48*Attaque));
                }
            }
            else for(int32 J=0;!Differer && J<M->GetNumMaterials();++J)
            {
                if(auto* Anim=Cast<UMaterialInstanceDynamic>(M->GetMaterial(J)))
                {
                    Anim->SetScalarParameterValue(TEXT("Phase"),C.X);
                    Anim->SetScalarParameterValue(TEXT("Vitesse"),C.Y);
                    Anim->SetScalarParameterValue(TEXT("Geste"),C.Z);
                    Anim->SetScalarParameterValue(TEXT("Choc"),Attaque);
                }
            }
            if(!Differer && P.Modele=="Catapult")FLivrees44::Animer(A,Rig.Peau,Attaque);
        }
        if(P.Modele=="Rider" && Effets.Dessiner && V.Size2D()>1 && (Image+I)%5==0 && FVector::Dist2D(Centre,But)<Zoom)
            Effets.Choc(Affiches[I],V.GetSafeNormal2D(),4,.49);
        if(Vue46==5 && I==Premiere46 && (Image==45 || Image==65 || Image==85)){
            auto* Skin46=Silhouettes[I].Peau;
            if(Skin46)UE_LOG(LogTemp,Display,TEXT("GALOP46 frame=%d hoof=%s tail=%s"),Image,
                *Skin46->GetSocketTransform(TEXT("hoof0"),RTS_Component).GetLocation().ToString(),
                *Skin46->GetSocketTransform(TEXT("brush"),RTS_Component).GetLocation().ToString());
        }
        if(Vue46 && I>=Premiere46)A->SetActorRotation(FRotator::ZeroRotator);
        A->SetActorLocation(Affiches[I]+Effets.Secousses.FindRef(I,FVector::ZeroVector));
    }
    Effets.Fin();
}
void AFrontHUD::ImpactsFX(){
    if(!SiegeFX)return;
    auto& Fx=*SiegeFX;
    for(const auto& Coup:Jeu.OnCombatHit){
        const auto O=Position(Coup.Location);
        if(Coup.Avant<=Coup.Apres || FVector::Dist2D(O,Centre)>Zoom*1.25)continue;
        const int Q=FMath::RoundToInt(Coup.Location.Y)*Colonnes+FMath::RoundToInt(Coup.Location.X);
        int Victime=Jeu.Pions.IndexOfByPredicate([&](const auto& U){return U.Pos.Equals(Coup.Location,.01) && U.PV==Coup.Apres;});
        const bool Mur=Jeu.Murs.Contains(Q);
        const bool B=Mur || (Victime>=0 && Jeu.Pions[Victime].Batiment);
        FVector Dir(0,-1,0);
        double PorteeFX=0.;
        bool Belier=false;
        for(int I=0;I<Jeu.Pions.Num();++I){
            const auto& U=Jeu.Pions[I];
            if(U.Impact!=Q || U.Feu!=Coup.Tour)continue;
            Dir=(O-Position(U.Pos)).GetSafeNormal2D();
            PorteeFX=FVector::Dist2D(O,Position(U.Pos));
            Belier=U.Role30=="Belier";
            if(Belier)Fx.Secousses.Add(I,-Dir*102);
            break;
        }
        if(!B && Victime>=0)Fx.Secousses.Add(Victime,Dir*(Coup.Type=="Cavalerie"?48:26));
        double Bord=Mur?122:B?322:32;
        if(B && Corps.IsValidIndex(Victime)){
            FVector Milieu,Dimensions;
            Corps[Victime]->GetActorBounds(false,Milieu,Dimensions);
            Bord=.91/FMath::Max(FMath::Abs(Dir.X)/FMath::Max(1.,Dimensions.X),FMath::Max(.001,FMath::Abs(Dir.Y)/FMath::Max(1.,Dimensions.Y)));
        }
        const FVector Point=O+FVector(0,0,B?195:128)-Dir*Bord;
        if(Coup.Type=="Canon" || Coup.Type=="Navire" || Coup.Type=="Pierre"){
            Fx.Choc(O,Dir,1,18);
            if(B)Fx.Choc(Point,Dir,2,.81);
            Jouer(TEXT("kalkan"),4,.79f);
        }else if(Coup.Type=="Fleche" && B)Fx.Choc(Point,Dir,3,2.1,FMath::Max(0.,PorteeFX-Bord));
        else if(Coup.Type!="Zone")Fx.Choc(Point,Dir,B?2:0,B?.83:.25);
        if(Belier && FVector::Dist2D(O,Centre)<Zoom*.45)Fx.Camera=5.;
    }
}
// En coordonnées HUD, viser le corps projeté, indépendamment de la case au sol.
static double DistanceCorps(APlayerController* PC,FVector2D Point,float Echelle,FVector Pied,FVector Haut,double Largeur)
{
    FVector2D A,B,C;
    if(!PC->ProjectWorldLocationToScreen(Pied,A) || !PC->ProjectWorldLocationToScreen(Haut,B)
        || !PC->ProjectWorldLocationToScreen(Pied+PC->PlayerCameraManager->GetActorRightVector()*Largeur,C))return 2.;
    const double Rayon=FMath::Max(8.,(A-C).Size()/Echelle);
    A/=Echelle;B/=Echelle;
    double U=FMath::Clamp(FVector2D::DotProduct(Point-A,B-A)/FMath::Max(1.,(B-A).SizeSquared()),0.,1.);
    return (Point-A-(B-A)*U).Size()/Rayon;
}

int AFrontHUD::ViserUnite(FVector2D Point) const
{
    double Score=1.;int Id=-1;
    for(int I=0;I<Affiches.Num();++I){
        const auto& P=Jeu.Pions[I];
        if(P.Camp || P.PV<=0 || P.Batiment || P.Navire || P.Abri30>=0)continue;
        bool Cheval=P.Modele=="Rider";
        double D=DistanceCorps(GetOwningPlayerController(),Point,K,Affiches[I]+FVector(0,0,28),
            Affiches[I]+FVector(0,0,Cheval?329:Silhouettes[I].Accroupi>.5?116:199),Cheval?102:57);
        if(D<Score){Score=D;Id=I;}
    }
    return Id;
}

int AFrontHUD::ViserBete(FVector2D Point) const
{
    double Score=1.;int Id=-1;
    for(const auto& Ligne:Troupeau){
        auto* A=Ligne.Value.Corps;
        if(!A || A->IsHidden() || Jeu.Moutons[Ligne.Key]<0)continue;
        const bool Sol=Jeu.Brebis[Ligne.Key].Sol;
        FVector CentreBete=A->GetActorLocation()+FVector(0,0,Sol?20:92);
        FVector Axe=A->GetActorRightVector()*66;
        double D=DistanceCorps(GetOwningPlayerController(),Point,K,CentreBete-Axe,CentreBete+Axe,70);
        if(D<Score){Score=D;Id=Jeu.Moutons[Ligne.Key];}
    }
    return Id;
}

int32 AFrontHUD::Viser() const
{
    FVector R,D;
    if(!GetOwningPlayerController()->DeprojectMousePositionToWorld(R,D)||D.Z>=0) return -1;
    double Z=Paysage.AltitudeVisuelle({Centre.X/300.,Centre.Y/300.});
    int32 I=-1;
    for(int32 J=0;J<3;++J)
    {
        FVector P=R+D*((Z-R.Z)/D.Z);
        int32 X=FMath::RoundToInt(P.X/300), Y=FMath::RoundToInt(P.Y/300);
        if(X<0||Y<0||X>=Colonnes||Y>=LignesCarte) return -1;
        I=X+Y*Colonnes; Z=Paysage.Hauteur[I];
    }
    return I;
}

void AFrontHUD::ValiderChantier()
{
    const bool Ouvriers=Sel.ContainsByPredicate([&](int I){return Jeu.Pions[I].Ouvrier;});
    if(Jeu.Commander(Pose,Survol,Catalogue || !Ouvriers?TArray<int32>{}:Sel)){
        Pose=-1;
        OrdreDonne=true;
        Catalogue=false;
        Reponse(3);
    }
}
void AFrontHUD::Action(int32 Id)
{
    if(Id==999)return;
    if(Id==828){Villages39=!Villages39;return;}
    if(Id>=820 && Id<828){
        const int Camp=Id-820,Base=Bases39[Camp];
        if(Camp==0){Action(113);return;}
        if(!Jeu.Siege && Camp<Jeu.NbCamps && Paysage.Sol.IsValidIndex(Base)){
            VueGalata54=VueSiege=false;Zoom=7350;
            Centre=Position({double(Base%Colonnes),double(Base/Colonnes)})+FVector(0,480,0);
            Centre.Z=0;Cadrer();
            if(!Villages39 && Jeu.Equipe(Camp)!=Jeu.Equipe(0) && !Exploration.Visible(Base))
                Jeu.Alerte=TEXT("Brouillard de guerre   ·   F10 pour afficher les villages");
        }
        return;
    }
    if(Id==805){Classement38=!Classement38;return;}
    if(Id==806){AvisActifs38=!AvisActifs38;return;}
    if(Id==807){Silence=!Silence;return;}
    if(Id==809){Bords38=!Bords38;return;}
    if(Id==808){
        if(Paysage.Sol.IsValidIndex(Lieu38)){
            Centre=Position({double(Lieu38%Colonnes),double(Lieu38/Colonnes)});Centre.Z=0;Cadrer();
        }
        return;
    }
    if(Id>=810 && Id<=813){
        TArray<int32> GroupeStock;
        for(int I=0;I<Jeu.Pions.Num();++I){
            const auto& P=Jeu.Pions[I];
            if(P.PV<=0 || P.Camp || !P.Ouvrier || P.Ressource<0)continue;
            const int T=Jeu.Moutons.Contains(P.Ressource)?5:Paysage.Sol.IsValidIndex(P.Ressource)?Paysage.Sol[P.Ressource]:0;
            const int Genre=T==4?1:T==5?0:T==6?2:T==7?3:-1;
            if(Genre==Id-810)GroupeStock.Add(I);
        }
        if(GroupeStock.Num()){
            Sel=MoveTemp(GroupeStock);OrdreDonne=false;Catalogue=false;Pose=-1;DepotChoisi=-1;Agneau=-1;
            Centre=Position(Jeu.Pions[Sel[0]].Pos);Centre.Z=0;Cadrer();
        }else Jeu.Alerte=TEXT("Aucun villageois affecté à cette ressource");
        return;
    }
    if(Id==814){Jeu.Alerte=FichierSolo(false)?TEXT("Escarmouche enregistrée"):TEXT("Échec de la sauvegarde");Pause=false;return;}
    if(Jeu.Siege && Id==540){VueSiege=false;VueGalata54=true;Centre=FVector(105*300,39*300,0);Zoom=24500;Cadrer();return;}
    if(Jeu.Siege && Id>=50000){
        const int J=Id-50000;
        if(!Pause && !Aide && Jeu.Pions.IsValidIndex(J) && !Jeu.Pions[J].Camp && Jeu.Pions[J].PV>0){
            Sel={J};Catalogue=false;OrdreDonne=false;Pose=-1;DepotChoisi=-1;Agneau=-1;
            Centre=Position(Jeu.Pions[J].Pos);Cadrer();
        }
        return;
    }
    if(Id>=1000){
        const int I=Id-1000;
        if(!Pause && !Aide && Sel.Contains(I) && Jeu.Pions.IsValidIndex(I)){
            const auto Nom=Jeu.Pions[I].Nom;
            Sel.RemoveAll([&](int J){return !Jeu.Pions.IsValidIndex(J) || Jeu.Pions[J].Nom!=Nom;});
            OrdreDonne=false;Catalogue=false;Pose=-1;
        }
        return;
    }
    if(Id>=125 && Id<=129){
        if(Pause || Aide || Jeu.Fin>=0)return;
        if(Id==129){Pose=-1;OrdreDonne=false;Catalogue=false;return;}
        if(Sel.IsEmpty() || !Jeu.Pions.IsValidIndex(Sel[0]))return;
        if(Id==125){Centre=Position(Jeu.Pions[Sel[0]].Pos);Centre.Z=0;Cadrer();}
        if(Id==126)Voisins(Sel[0]);
        if(Id==127){
            for(int I:Sel)if(Jeu.Pions.IsValidIndex(I)){
                auto& P=Jeu.Pions[I];
                if(P.Camp || P.Batiment || P.Ouvrier)continue;
                P.Chemin.Reset();P.Prochain=0;P.Destination=P.Cible=P.Mur=-1;
            }
        }
        if(Id==128){
            for(int J=1;J<=10;++J)if(Groupes[J%10].IsEmpty()){Groupe(J%10,true);return;}
            Jeu.Alerte=TEXT("Groupes complets · Ctrl + chiffre pour remplacer");
        }
        return;
    }
    if(Id==124){
        Depart30=INDEX_NONE;
        if(Sel.Num()==1 && Jeu.Pions.IsValidIndex(Sel[0]) && Jeu.Pions[Sel[0]].Batiment)
            Jeu.Sortir30(Sel[0]);
        return;
    }
    if(Id==123){
        if(Sel.Num()==1 && Jeu.Pions.IsValidIndex(Sel[0]) && Jeu.Pions[Sel[0]].Batiment){
            Depart30=Depart30==Sel[0]?INDEX_NONE:Sel[0];
            Pose=INDEX_NONE;
        }
        return;
    }
    Depart30=INDEX_NONE;
    if(Id==122){VueGalata54=false;VueSiege=!VueSiege;Cadrer();return;}
    if(Id==116){
        for(int32 J=1;J<=Jeu.Pions.Num();++J){
            const int32 I=(NavireActif+J)%Jeu.Pions.Num();
            const auto& P=Jeu.Pions[I];
            if(P.Navire && !P.Camp && P.PV>0){
                NavireActif=I;Sel={I};Centre=Affiches[I];Centre.Z=0;
                Zoom=4780;Catalogue=false;Pose=-1;Cadrer();return;
            }
        }
        Jeu.Alerte=TEXT("Aucun navire disponible");return;
    }
    if(Id==115)
    {
        for(int i=0;i<Corps.Num();++i)
        {
            const FPion& P=Jeu.Pions[i];
            if(!P.Camp && P.Eclaireur && P.PV>0)
            {
                Sel={i};Centre=Affiches[i];Centre.Z=0;Cadrer();Catalogue=false;Pose=-1;
                return;
            }
        }
        return;
    }
    if(Id==114){
        OrdreDonne=false;
        Sel.Reset();
        for(int i=0;i<Jeu.Pions.Num();++i){
            const auto& P=Jeu.Pions[i];
            if(P.PV>0&&!P.Camp&&P.Ouvrier&&P.Abri30<0&&P.Refuge<0&&P.Ressource<0&&!P.Retour&&!P.Chemin.IsValidIndex(P.Prochain))Sel.Add(i);
        }
        if(Sel.Num()){Centre=Affiches[Sel[0]];Centre.Z=0;Cadrer();}
        return;
    }
    if(Id==108){MiniVisible=!MiniVisible;return;}
    if(Id>=130 && Id<140){Groupe(Id-130,false);return;}
    if(Id==121 && !Partie){if(!FichierSolo(true))Rapport=TEXT("Sauvegarde absente ou incompatible");return;}
    if(Id==121){Sel.Reset();Catalogue=false;Pose=-1;return;}
    if(Id==109){Catalogue=!Catalogue;return;}
    if(Id>=110 && Id<=112){Onglet=Id-110;Catalogue=true;return;}
    if(Id==113){VueGalata54=VueSiege=false;Zoom=7350;Centre=Position(Jeu.Pions[0].Pos)+FVector(0,480,0);Centre.Z=0;Cadrer();return;}
    if(Id==120){Civ=0;Carte=3;Demarrer(true);return;}
    if(Id==100){Demarrer();return;}
    if(Id==101){Civ=(Civ+1)%Peuples.Num();return;}
    if(Id==102){Carte=(Carte+1)%Cartes.Num();return;}
    if(Id==103){UGameplayStatics::OpenLevel(this,TEXT("/Game/SeuilU2/Frontiere"));return;}
    if(Id==104){Pause=!Pause;return;}
    if(Id==105){Vitesse=Vitesse>=4?.5:Vitesse*2;return;}
    if(Id==106){Aide=!Aide;return;}
    if(Id==107){GetOwningPlayerController()->ConsoleCommand(TEXT("quit"));return;}
    if(Pause||Jeu.Fin!=-1) return;
    if(!Jeu.Actions.IsValidIndex(Id))return;
    if(const auto* Fiche=Jeu.Fiche(Id); Fiche && Fiche->Genre==TEXT("Batiment")){
        if(Jeu.Actions[Id].Contains(TEXT("manque"))){Jeu.Alerte=Jeu.Actions[Id];return;}
        Pose=Id;Catalogue=false;Aide=false;return;}
    Pose=-1;
    if(Id==10 && Civ!=0){
        if(!Sel.Num() || Jeu.Pions[Sel[0]].Modele!="Keep"){
            int Fort=Jeu.Pions.IndexOfByPredicate([](const FPion& B){return !B.Camp && B.PV>0 && B.Modele=="Keep";});
            if(Fort<0){Jeu.Alerte=TEXT("Artillerie • construisez le bâtiment suivant après la caserne • ")+Jeu.Fiche(7)->Nom;return;}
            Sel={Fort};Catalogue=false;
        }
    }
    Jeu.Commander(Id,Jeu.Pions[Sel.Num() && Jeu.Pions[Sel[0]].Batiment?Sel[0]:0].CaseIndex);
}

void AFrontHUD::Entree(float Delta)
{
    auto* PC=GetOwningPlayerController();
    const bool AppuiGauche=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool Pression=AppuiGauche && !GaucheAvant;
    GaucheAvant=AppuiGauche;
    auto Touche=[PC,Pression](FKey T){return (T==EKeys::LeftMouseButton && Pression) || PC->WasInputKeyJustPressed(T);};
    float X=0,Y=0;
    const FVector2D Precedent=Souris;
    const bool Dedans=PC->GetMousePosition(X,Y) && X>=0 && Y>=0 && X<L*K && Y<H*K;
    Souris=FVector2D(X/K,Y/K);
    if(!Partie)
    {
        const int32 Id=Portail.Input(PC,Souris,L,H,Civ,Carte,Peuples.Num(),Cartes.Num());
        if(Id>0)Action(Id);
        return;
    }
    if(Fondation){
        Survol=Viser();
        if(Touche(EKeys::Enter) || (Dedans && Touche(EKeys::LeftMouseButton))){
            Fondation=!Jeu.Fonder(Touche(EKeys::Enter)?FPaysage::CaseLocale(12,42):Survol);
            UE_LOG(LogTemp,Display,TEXT("RTS_FONDE %d"),!Fondation);
        }
        if(Touche(EKeys::Escape))Action(103);
        return;
    }
    if(Touche(EKeys::F3)){PhotoSeule=!PhotoSeule;Boutons.Reset();Palette=FBox2D(ForceInit);}
    if(Touche(EKeys::F4)){
        if(Jeu.Siege && (PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift)))Panorama();
        else Action(122);
    }
    if(Touche(EKeys::H)||Touche(EKeys::F7)||Touche(EKeys::F6)||Touche(EKeys::F8)||Touche(EKeys::F5))VueGalata54=VueSiege=false;
    if(PhotoSeule && (Touche(EKeys::Escape)||Touche(EKeys::J)||Touche(EKeys::F10)))PhotoSeule=false;
    if(!PhotoSeule && Touche(EKeys::LeftMouseButton))
        for(const auto& B:Boutons) if(B.Key.IsInsideOrOn(Souris)){Action(B.Value);return;}
    if(Jeu.Fin!=-1){if(Touche(EKeys::Enter)) Action(103);return;}
    if(Touche(EKeys::SpaceBar) || Touche(EKeys::F10)) Action(104);
    if(Pause && !Jeu.Siege && Touche(EKeys::F5)){Action(814);return;}
    if(Touche(EKeys::Tab)) Action(105);
    if(Touche(EKeys::Escape)){if(Pause)Action(104);else if(Depart30>=0)Depart30=-1;else if(Pose>=0)Pose=-1;else if(Catalogue)Catalogue=false;else if(Aide)Aide=false;else if(Sel.Num())Sel.Reset();else Action(104);}
    if(Pause)return;
    if(Touche(EKeys::F9)){Silence=!Silence;Jeu.Alerte=Silence?TEXT("Son coupé"):TEXT("Son activé");}
    if(Touche(EKeys::N))Action(116);
    if(Touche(EKeys::F2) && Jeu.Siege){
        Action(540);
    }
    if(Touche(EKeys::F8)&&Jeu.Siege){Centre=FVector(30*300,84*300,0);Zoom=4500;Cadrer();}
    if(Touche(EKeys::F7)&&Jeu.Siege){Centre=FVector(78*300,65*300,0);Zoom=5500;Cadrer();}
    if(Touche(EKeys::F6)&&Jeu.Siege){Centre=FVector(156*300,61*300,0);Zoom=49300;Cadrer();}
    if(!Jeu.Siege && Touche(EKeys::F5)){
        Jeu.Alerte=FichierSolo(false)?TEXT("Escarmouche enregistrée"):TEXT("Échec de la sauvegarde");
        return;
    }
    if(Touche(EKeys::F5)&&Sites.Num()){SiteActuel=(SiteActuel+1)%Sites.Num(); Centre=Sites[SiteActuel]; Centre.Z=0; Zoom=2400; Cadrer();}
    if(Touche(EKeys::E))Action(115);
    if(Touche(EKeys::J))Action(106);
    if(Touche(EKeys::M))Action(108);
    if(Touche(EKeys::B))Action(109);
    if(Touche(EKeys::H)||Touche(EKeys::Home))Action(113);
    const float CarteX54=Jeu.Siege?20.f:L-276;
    const bool Mini=!PhotoSeule && MiniVisible && Souris.X>=CarteX54 && Souris.X<CarteX54+256 && Souris.Y>=H-210 && Souris.Y<H-18;
    const bool Barre=!PhotoSeule && ((Palette.bIsValid && Palette.IsInsideOrOn(Souris)) || (Souris.Y<72 && (Souris.X<330||Souris.X>L-310||FMath::Abs(Souris.X-L*.5)<60))
        || (Jeu.Siege ? ((Souris.X<513 && Souris.Y<135) ||
            (Souris.Y>H-(Catalogue || DepotChoisi>=0 || (Sel.Num() && Jeu.Pions.IsValidIndex(Sel[0]) && Jeu.Pions[Sel[0]].Batiment)?261:147) && FMath::Abs(Souris.X-L*.5)<294) ||
            (Souris.X<(MiniVisible?332:464) && Souris.Y>H-(MiniVisible?258:55))) :
            ((Souris.Y>H-210 && Souris.X<904) || (Souris.Y>H-246 && Souris.X<188)))
        || (!Jeu.Siege && Souris.X>L-236 && Souris.Y>=132 && Souris.Y<166+(Classement38?27*Jeu.NbCamps:0))
        || (MiniVisible && (Jeu.Siege?Souris.X<332:Souris.X>L-290) && Souris.Y>H-260)

        || (Aide && Souris.X<620 && Souris.Y<481));
    auto Bas=[PC](FKey T){return PC->IsInputKeyDown(T);};
    FVector D((Bas(EKeys::Right)||Bas(EKeys::D))-(Bas(EKeys::Left)||Bas(EKeys::Q)||Bas(EKeys::A)),
        (Bas(EKeys::Down)||Bas(EKeys::S))-(Bas(EKeys::Up)||Bas(EKeys::Z)||Bas(EKeys::W)),0);
    if(Mini && Touche(EKeys::LeftMouseButton))GlisseCarte=true;
    if(!Bas(EKeys::LeftMouseButton))GlisseCarte=false;
    if(GlisseCarte)
    {
        Centre=FVector((Souris.X-CarteX54)*UniteMini-150,(Souris.Y-H+210)*UniteMini-150,0);
        Cadrer();return;
    }
    if(Dedans && Bas(EKeys::MiddleMouseButton))
    {
        if(!Touche(EKeys::MiddleMouseButton))
            Centre+=FVector(Precedent.X-Souris.X,(Precedent.Y-Souris.Y)*((VueSiege||VueGalata54)?2.06:1.269),0).RotateAngleAxis(VueGalata54?169.2:VueSiege?100.:0.,FVector::UpVector)*Zoom*1.35/L;
    }
    else
    {
        if(D.IsNearlyZero() && Dedans && !Cadre && Bords38 && GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->HasFocus())
            D=FVector((Souris.X>L-12)-(Souris.X<12),0,0);
        if(D.IsNearlyZero() && Dedans && !Cadre && Bords38 && (Souris.Y<7 || Souris.Y>H-7)
            && GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->HasFocus())D.Y=Souris.Y<7?-1:1;
        Centre+=D.GetSafeNormal().RotateAngleAxis(VueGalata54?169.2:VueSiege?100.:0.,FVector::UpVector)*Zoom*(Bas(EKeys::LeftShift)||Bas(EKeys::RightShift)?2.4:1.26)*Delta;
    }
    const double Ancien=Zoom;
    Zoom=FMath::Clamp(Zoom*FMath::Pow(.855,double(PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis))),1350.,Jeu.Siege?68500.:34500.);
    if(Zoom!=Ancien && Dedans && !Barre)
    {
        FVector R,V;
        if(PC->DeprojectMousePositionToWorld(R,V)&&V.Z<-.01)
        {
            FVector Point=R-V*((R.Z-Paysage.AltitudeVisuelle({Centre.X/300.,Centre.Y/300.}))/V.Z);Point.Z=0;
            Centre+=(Point-Centre)*(1-Zoom/Ancien);
        }
    }
    Cadrer();
    Sel.RemoveAll([&](int32 I){return !Jeu.Pions.IsValidIndex(I) || Jeu.Pions[I].PV<=0 || Jeu.Pions[I].Abri30>=0;});

    if(Touche(EKeys::F)||Touche(EKeys::G))
    {
        OrdreDonne=false;Catalogue=false;
        Sel.Reset();
        for(int32 I=0;I<Jeu.Pions.Num();++I)
        {
            auto& P=Jeu.Pions[I];
            if(P.PV>0&&P.Abri30<0&&!P.Camp&&!P.Batiment&&!P.Navire&&P.Ouvrier==Touche(EKeys::F)) Sel.Add(I);
        }
    }
    Survol=Viser();
    if(Pose==4 && !Mini && !Barre)Survol=Jeu.AlignerMaison(Survol);
    if(Mini) Survol=int32((Souris.X-CarteX54)*Colonnes/256)+Colonnes*int32((Souris.Y-H+210)*LignesCarte/192);
    if(Barre && !Mini && !Cadre){Survol=-1;return;}
    if(!Mini && !Barre && Pose<0 && Survol>=0 && !Jeu.Restant(Survol)){
        const int CX=Survol%Colonnes,CY=Survol/Colonnes;
        double DistanceMin=FMath::Clamp(95000./Zoom,7.,38.);
        for(int DepotY=FMath::Max(0,CY-3);DepotY<=FMath::Min(CY+3,LignesCarte-1);++DepotY)
        for(int DepotX=FMath::Max(0,CX-3);DepotX<=FMath::Min(CX+3,Colonnes-1);++DepotX){
            const int I=DepotX+DepotY*Colonnes;
            if(Jeu.Restant(I)<=0)continue;
            FVector2D E;
            if(!PC->ProjectWorldLocationToScreen(Position({double(DepotX),double(DepotY)})+FVector(0,0,Paysage.Sol[I]==4?220:55),E))continue;
            const double DepotD=(E/K-Souris).Size();
            if(DepotD<DistanceMin){Survol=I;DistanceMin=DepotD;}
        }
    }
    if(!Mini && !Barre && Pose<0){
        int Bete=ViserBete(Souris);
        if(Bete>=0)Survol=Bete;
        else if(Survol>=0 && Jeu.Moutons.Contains(Survol))Survol=Viser();
    }
    if(!Mini && !Barre && Fortifications.Num() && Sel.Num()){
        double Meilleur=FMath::Clamp(93000./Zoom,10.,52.);
        for(const auto& Pair:Fortifications){
            if(!Jeu.MurIntact(Pair.Key))continue;
            FVector2D E;
            if(PC->ProjectWorldLocationToScreen(Pair.Value->GetActorLocation()+FVector(0,0,240),E)){
                const double D2=(E/K-Souris).Size();
                if(D2<Meilleur){Survol=Pair.Key;Meilleur=D2;}
            }
        }
    }
    bool ViseHostile40=false;
    if(!Mini && !Barre && Sel.Num()){
        double Score=1.;
        for(int32 J=0;J<Jeu.Pions.Num();++J){
            const auto& P=Jeu.Pions[J];
            if(!P.Camp || P.Allie || P.PV<=0 || P.Abri30>=0 || Masque(P) || !Affiches.IsValidIndex(J))continue;
            FVector2D E;
            if(!PC->ProjectWorldLocationToScreen(Affiches[J]+FVector(0,0,P.Navire?245:P.Batiment?325:105),E))continue;
            double Rayon=FMath::Clamp((P.Navire || P.Batiment?280000.:95000.)/Zoom,12.,P.Batiment?110.:58.);
            double Dist=(E/K-Souris).Size()/Rayon;
            if(P.Modele=="Rider")Dist=FMath::Min(Dist,DistanceCorps(PC,Souris,K,Affiches[J],Affiches[J]+FVector(0,0,254),153));
            if(Dist<Score){Survol=P.CaseIndex;Score=Dist;ViseHostile40=true;}
        }
    }
    if(Sel.Num())Agneau=-1;
    if(Agneau>=0 && (Jeu.Brebis[Agneau].Sol || Jeu.Brebis[Agneau].Camp!=0))Agneau=-1;
    if(Depart30>=0 && (Sel.Num()!=1 || Sel[0]!=Depart30))Depart30=INDEX_NONE;
    if(Civ==0 && Pose<0 && Survol>=0 && Sel.Num()==1 && Jeu.Pions.IsValidIndex(Sel[0]) &&
        Jeu.Pions[Sel[0]].Batiment && !Jeu.Pions[Sel[0]].Camp &&
        (Touche(EKeys::RightMouseButton) || (Depart30==Sel[0] && Touche(EKeys::LeftMouseButton))))
    {
        Jeu.Rallier30(Sel[0],Survol);
        Depart30=INDEX_NONE;
        Repere=Survol;
        Echeance=GetWorld()->GetTimeSeconds()+.9;
        return;
    }
    if(Touche(EKeys::RightMouseButton))
    {
        if(!ViseHostile40 && Pose<0 && Survol>=0 && Sel.ContainsByPredicate([&](int32 I){
            const auto& P=Jeu.Pions[I];
            return !P.Batiment && !P.Navire && P.Abri30<0;
        })){
            int32 Abri=INDEX_NONE;
            double Meilleur=1.;
            for(int32 I=0;I<Jeu.Pions.Num();++I){
                const auto& P=Jeu.Pions[I];
                if(!Paysage.Rives52.IsEmpty() && !P.Camp && P.Role30=="Transport" && P.PV>0 && Affiches.IsValidIndex(I)){
                    double Note=P.CaseIndex==Survol?0.:Mini?2.:DistanceCorps(PC,Souris,K,Affiches[I],Affiches[I]+FVector(0,0,320),205);
                    if(Note<Meilleur){Abri=I;Meilleur=Note;}
                    continue;
                }
                if(P.Camp || !P.Batiment || P.PV<=0 || !Affiches.IsValidIndex(I))continue;
                int32 Type=P.Modele=="Hall"?1:0;
                for(int32 Id=0;!Type && Id<Jeu.Actions.Num();++Id){
                    const auto* Plan=Jeu.Fiche(Id);
                    if(Plan && Plan->Modele==P.Modele && Plan->Genre=="Batiment")Type=Plan->Planche;
                }
                if(!P.Places && Type!=1)continue;
                if(Type==1 && !Sel.ContainsByPredicate([&](int U){return Jeu.Pions[U].Ouvrier;}))continue;
                const double Score=P.CaseIndex==Survol?0.:Mini?2.:DistanceCorps(PC,Souris,K,Affiches[I],
                    Affiches[I]+FVector(0,0,Type==15?880:440),Type==15?169:Type==1?570:285);
                if(Score<Meilleur){Abri=I;Meilleur=Score;}
            }
            if(Abri>=0){
                Jeu.Alerte=Jeu.Pions[Abri].Navire?TEXT("Embarquement"):TEXT("Mise à l’abri dans la garnison");Jeu.Abriter30(Sel,Abri);
                Catalogue=false;
                return;
            }
        }
        if(Agneau>=0 && Pose<0){
            int But=Survol;
            for(const auto& B:Jeu.Pions)if(!B.Camp && B.PV>0 && (B.Modele=="Hall"||B.Modele=="Moulin") &&
                FMath::Abs(B.CaseIndex%Colonnes-But%Colonnes)<=2 && FMath::Abs(B.CaseIndex/Colonnes-But/Colonnes)<=2)But=B.CaseIndex;
            bool Ok=Jeu.Guider(Agneau,But);
            Jeu.Alerte=Ok?TEXT("Mouton en route"):TEXT("Destination inaccessible");
            if(Ok){Repere=But;Echeance=GetWorld()->GetTimeSeconds()+.65;}
            return;
        }
        DepotChoisi=Jeu.Restant(Survol)>0?Survol:-1;
        if(Pose>=0)Pose=-1;
        else if(Survol>=0 && Sel.Num()){const bool Attaque=Jeu.MurIntact(Survol)||Jeu.Pions.ContainsByPredicate([&](const FPion& P){return P.Camp && !P.Allie && P.PV>0 && P.CaseIndex==Survol;});
            Reponse(Attaque?2:Jeu.Moutons.Contains(Survol)?1:Jeu.Restant(Survol)>0?Paysage.Sol[Survol]:1);
            Jeu.Ordre(Sel,Survol);OrdreDonne=true;Catalogue=false;Repere=Survol;Echeance=GetWorld()->GetTimeSeconds()+.65;}
    }
    if(Touche(EKeys::LeftMouseButton))
    {
        DepotChoisi=(!Mini && Pose<0 && Jeu.Restant(Survol)>0)?Survol:-1;
        if(Mini) {Centre=FVector(Survol%Colonnes*300,Survol/Colonnes*300,0); Cadrer();}
        else if(Pose>=0 && Survol>=0){
            if(Paysage.Urbain[Survol])Jeu.Alerte=TEXT("Rue pavée · construisez hors du quartier");
            else ValiderChantier();
        }
        else {Origine=Souris;Cadre=true;Catalogue=false;OrdreDonne=false;
            ClicUnite=ViserUnite(Souris);
            if(ClicUnite>=0)DepotChoisi=-1;
        }
    }
    if(Cadre && PC->WasInputKeyJustReleased(EKeys::LeftMouseButton))
    {
        Cadre=false;
        FBox2D R(ForceInit); R+=Souris;R+=Origine;
        Sel.Reset();
        double Min=62;
        const bool Glisse=(Souris-Origine).Size()>9;
        if(Glisse)DepotChoisi=-1;
        else if(ClicUnite>=0 && Jeu.Pions.IsValidIndex(ClicUnite) && Jeu.Pions[ClicUnite].PV>0){
            Sel={ClicUnite};Min=0;DepotChoisi=-1;
        }
        ClicUnite=-1;
        Agneau=-1;
        if(DepotChoisi>=0){
            int J=Jeu.Moutons.IndexOfByKey(DepotChoisi);
            if(J>=0 && !Jeu.Brebis[J].Sol && Jeu.Brebis[J].Camp==0){
                Agneau=J;Jeu.Alerte=TEXT("Mouton • clic droit pour le guider vers le centre ou le moulin");
            }
            return;
        }
        for(int32 I=0;I<Corps.Num();++I)
        {
            auto& P=Jeu.Pions[I];
            if(P.PV<=0 || P.Camp || P.Abri30>=0)continue;
            FVector2D E;
            if(!PC->ProjectWorldLocationToScreen(Affiches[I]+FVector(0,0,P.Navire?230:P.Batiment?250:85),E))continue;
            E/=K;
            if(Glisse){if(!P.Batiment && R.IsInsideOrOn(E))Sel.Add(I);}
            else {
                double DistanceEcran=(Souris-E).Size();
                if(P.Batiment && P.CaseIndex==Survol)DistanceEcran=0.;
                else if(P.Batiment)DistanceEcran*=.60;
                if(DistanceEcran<Min){Min=DistanceEcran;Sel={I};}
            }
        }
        const int Choix=!Glisse && Sel.Num()==1 && !Jeu.Pions[Sel[0]].Batiment?Sel[0]:-1;
        double Maintenant=FPlatformTime::Seconds();
        if(Choix>=0 && Choix==Dernier && Maintenant-Clic<=.42){Voisins(Choix);Dernier=-1;}
        else Dernier=Choix;
        Clic=Maintenant;
    }
}
void AFrontHUD::Tick(float Delta)
{
    Super::Tick(Delta);
    ++Image;
    if(Test && Image==10 && Jeu.Siege && FParse::Param(FCommandLine::Get(),TEXT("Groupes"))){
        auto Taper=[&](FKey T,EInputEvent E){
            GetOwningPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
                 FInputDeviceId::CreateFromInternalId(0),T,E,E==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        Sel=Groupes[1];Sel.Append(Groupes[3]);
        const auto Mixte=Sel;
        Taper(EKeys::LeftControl,IE_Pressed);Taper(EKeys::One,IE_Pressed);Taper(EKeys::One,IE_Released);Taper(EKeys::LeftControl,IE_Released);
        Sel.Reset();Taper(EKeys::NumPadOne,IE_Pressed);Taper(EKeys::NumPadOne,IE_Released);
        UE_LOG(LogTemp,Display,TEXT("RTS_MIXTE ctrl1=%d effectif=%d"),Sel==Mixte && Sel.Num()==8,Sel.Num());
    }
    if(!Test && !Charge && FParse::Param(FCommandLine::Get(),TEXT("Pilotage")))
    {
        auto Appui=[&](FKey T,int Debut,int Fin){
            if(Image==Debut || Image==Fin)
                GetOwningPlayerController()->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),T,Image==Debut?IE_Pressed:IE_Released,
                    Image==Debut?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if(FParse::Param(FCommandLine::Get(),TEXT("Campagne")))Appui(EKeys::Down,5,7);
        if(!FParse::Param(FCommandLine::Get(),TEXT("Fiche")))Appui(EKeys::Enter,28,30);
        Appui(EKeys::Enter,10,12);if(!FParse::Param(FCommandLine::Get(),TEXT("Fiche")))Appui(EKeys::Enter,21,23);
        Appui(EKeys::D,32,49);Appui(EKeys::Z,35,44);
        Appui(EKeys::M,52,54);Appui(EKeys::F,56,58);
        if(Sites.Num()){Appui(EKeys::F5,58,60);}
        Appui(EKeys::H,68,70);Appui(EKeys::E,91,93);if(Fortifications.Num())Appui(EKeys::N,108,110);
        if(Image==62 || Image==78 || Image==100 || Image==114)
            UE_LOG(LogTemp,Display,TEXT("RTS_INPUT frame=%d game=%d x=%.0f y=%.0f map=%d selected=%d"),Image,Partie,Centre.X,Centre.Y,MiniVisible,Sel.Num());
    }

    if(!Test&&!Charge && !Peuples.IsEmpty() && !Cartes.IsEmpty())Entree(Delta);
    if(Partie&&!Pause)
    {
        if(!Charge && !Fondation && Jeu.Fin<0)
        {
            Reste+=FMath::Min(.25f,Delta)*Vitesse;
            while(Reste>=.2 && Jeu.Fin<0)
            {
                PositionsAvantPas.Reset(Jeu.Pions.Num());
                for(const auto& P:Jeu.Pions)PositionsAvantPas.Add(P.Pos);
                const int Avant=Jeu.Pions.Num(),AncienAge=Jeu.Age,Vie=Jeu.Pions[0].PV;
                if(CibleFX>=0){
                    const auto& B=Jeu.Pions[CibleFX];
                    const int T=Jeu.Temps();
                    int D=T==1?100:T==6?200:T==15?420:T==24?240:T==33?240:0;
                    if(D)Jeu.Boulets.Add(FEmpire::FBoulet{B.Pos+FVector2D(-4.,2.),B.Pos,CibleFX,-1,D,T,false});
                }
                Pas39(Debut48<0 && CibleFX<0 && Test && !Jeu.Siege && !FParse::Param(FCommandLine::Get(),TEXT("Raid40")) && !FParse::Param(FCommandLine::Get(),TEXT("Duel39")));Reste-=.2;
                SonsDuTour(Avant,AncienAge,Vie);ImpactsFX();
                if(Debut48>=0)Coups48+=Jeu.OnCombatHit.Num();
                for(const auto& U:Jeu.Pions)if(U.Fusil && U.Feu==Jeu.Temps() && U.Impact>=0){
                    FVector Debut=Position(U.Pos)+FVector(0,0,146);
                    FVector Cible=Position({double(U.Impact%Colonnes),double(U.Impact/Colonnes)})+FVector(0,0,146);
                    if(FVector::Dist2D(Centre,Debut)<Zoom*1.6){
                        DrawDebugLine(GetWorld(),Debut,Cible,FColor(255,199,97),false,.095f,0,3.f);
                        DrawDebugPoint(GetWorld(),Debut+(Cible-Debut).GetSafeNormal()*80,8,FColor(255,177,47),false,.12f);
                    }
                }
                for(const auto& Tir:Jeu.Boulets){
                    int T=Jeu.Temps()-Tir.Depart;
                    if((T!=0 && T!=FEmpire::Vol)||(Tir.Pierre && !T))continue;
                    const FVector Debut=Position(Tir.Origine)+FVector(0,0,131);
                    const FVector But=Position(Tir.Mur>=0?Tir.But:Jeu.Pions[Tir.Cible].Pos)+FVector(0,0,Tir.Mur>=0?390:110);
                    FVector Dir=(But-Debut).GetSafeNormal();
                    FVector Lieu=T==0?Debut+Dir*221:But-Dir*(Tir.Mur>=0?145:0);
                    if(FVector::Dist2D(Centre,Lieu)<Zoom*1.75){
                        if(!T && SiegeFX)SiegeFX->Choc(Lieu,Dir,5,.65);
                    }
                }
                if(!Jeu.Siege) Exploration.Voir(Jeu.Pions);
            }
        }
        Actualiser(Delta);
        if(Debut48>=0 && (Image==85 || Image%60==0)){
            int Vivants=0,Visibles=0,Vie48=0;
            for(int J=Debut48;J<Debut48+240;++J){
                const auto& U=Jeu.Pions[J];
                Vivants+=U.PV>0;Vie48+=FMath::Max(U.PV,0);
                Visibles+=U.PV>0 && !Corps[J]->IsHidden() && Silhouettes[J].Peau!=nullptr;
            }
            UE_LOG(LogTemp,Display,TEXT("BATAILLE48 image=%d tour=%d vivants=%d visibles=%d pv=%d coups=%d"),Image,Jeu.Temps(),Vivants,Visibles,Vie48,Coups48);
        }
        if(!Test && SiegeFX->Camera>0)Vue->AddActorWorldOffset(FVector(0,0,SiegeFX->Camera*sin(72*SiegeFX->Temps)));
        if(CibleFX>=0){
            auto* Z=SiegeFX->Zones.Find(CibleFX);
            const int T=Jeu.Temps();
            if(Z && PhotosFX<4 && (PhotosFX==0?T>=13:PhotosFX==1?T>=22:Z->Mort>=0 && SiegeFX->Temps-Z->Mort>=(PhotosFX==2?.70:4.3))){
                const TCHAR* Noms[]={TEXT("Siege_75.png"),TEXT("Siege_40.png"),TEXT("Siege_Collapse.png"),TEXT("Siege_Ruins.png")};
                FString Dossier=FPaths::ProjectSavedDir();
                FParse::Value(FCommandLine::Get(),TEXT("PhotosFX="),Dossier);
                UE_LOG(LogTemp,Display,TEXT("SIEGE43 collision=%d nav=%d cache=%d echelle=%.4f"),Corps[CibleFX]->GetActorEnableCollision(),Corps[CibleFX]->GetRootComponent()->CanEverAffectNavigation(),Corps[CibleFX]->IsHidden(),Corps[CibleFX]->GetActorScale3D().Z);
                UE_LOG(LogTemp,Display,TEXT("SIEGE43 %s phase=%d PV=%d fumee=%d fragments=%d Niagara=%d"),Noms[PhotosFX],Z->Phase,Jeu.Pions[CibleFX].PV,SiegeFX->Fumees,SiegeFX->Fragments,SiegeFX->Nuages);
                FScreenshotRequest::RequestScreenshot(Dossier/Noms[PhotosFX++],false,false);
            }
        }
    }
    Ecouter();
    if(Test && Affiches.Num()>1 && FParse::Param(FCommandLine::Get(),TEXT("Suivi")))
    {
        int32 Index=1;
        FParse::Value(FCommandLine::Get(),TEXT("Pion="),Index);
        const FVector C=Affiches[Affiches.IsValidIndex(Index)?Index:1];
        Vue->SetActorLocationAndRotation(C+FVector(495,755,446),FRotator(-22,-123,0));
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Galop20"))){
        FVector But=Affiches[5]+FVector(0,0,164),Oeil=But+FVector(865,361,364);
        Vue->SetActorLocationAndRotation(Oeil,(But-Oeil).Rotation());
    }
    if(Test && (FParse::Param(FCommandLine::Get(),TEXT("Laine20"))||FParse::Param(FCommandLine::Get(),TEXT("Viande20"))) && Troupeau.Contains(0) && Troupeau[0].Corps){
        FVector But=(Troupeau[0].Corps->GetActorLocation()+Affiches[1])*.5+FVector(0,0,85),Oeil=But+FVector(151,861,511);
        Vue->SetActorLocationAndRotation(Oeil,(But-Oeil).Rotation());
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Transport21"))){
        FVector But=Affiches[1]+FVector(0,0,119),Oeil=But+Corps[1]->GetActorRightVector()*545-Corps[1]->GetActorForwardVector()*285+FVector(0,0,226);
        Vue->SetActorLocationAndRotation(Oeil,(But-Oeil).Rotation());
    }
    if(Test && Image==85 && FParse::Param(FCommandLine::Get(),TEXT("Raid40"))){for(const auto& P:Jeu.Pions)if(P.Modele=="Hall"||P.Modele=="Rider")UE_LOG(LogTemp,Display,TEXT("DEFENSE40 %s pv=%d face=%d tour=%d feu=%d"),*P.Modele,P.PV,P.Face40,Jeu.Temps(),P.Feu);}
    if(Test && Image==145 && FParse::Param(FCommandLine::Get(),TEXT("TestSon21")))FPlatformMisc::RequestExit(false);
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Baies21"))){
        FVector But=Affiches[1]+FVector(0,0,85),Oeil=But+FVector(531,833,474);
        Vue->SetActorLocationAndRotation(Oeil,(But-Oeil).Rotation());
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Ordre23"))){
        if(Image==10){Sel={1};OrdreDonne=false;}
        if(Image==20){
            bool Ouvert=Palette.bIsValid!=0;
            Action(4);Survol=Jeu.Pions[0].CaseIndex-8+5*Colonnes;
            if(Pose==4)ValiderChantier();
            UE_LOG(LogTemp,Display,TEXT("RTS_ORDRE23 ouvert=%d chantier=%d"),Ouvert,Jeu.FileActive(0).Num());
        }
        if(Image==32){
            UE_LOG(LogTemp,Display,TEXT("RTS_ORDRE23 ferme=%d selection=%d"),!Palette.bIsValid,Sel.Num()==1 && Sel[0]==1);
            const FVector Avant=Centre;
            Action(122);Action(122);
            UE_LOG(LogTemp,Display,TEXT("RTS_ANGLE23 retour=%d"),!VueSiege && Centre.Equals(Avant,1.));
            if(FParse::Param(FCommandLine::Get(),TEXT("Angle23")))Action(122);
        }
    }
    if(Test && Image==85 && Silhouettes.IsValidIndex(1)){
        UE_LOG(LogTemp,Display,TEXT("RTS_GENOU %.2f charge=%d"),Silhouettes[1].Accroupi,Jeu.Pions[1].Charge);
        if(FParse::Param(FCommandLine::Get(),TEXT("Clic21")) && Troupeau.Contains(0)){
            FVector2D Humain,Bete;
            auto* Controle=GetOwningPlayerController();
            Controle->ProjectWorldLocationToScreen(Affiches[1]+FVector(0,0,106),Humain);
            Controle->ProjectWorldLocationToScreen(Troupeau[0].Corps->GetActorLocation()+FVector(0,0,92),Bete);
            int Id=ViserUnite(Humain/K);
            UE_LOG(LogTemp,Display,TEXT("RTS_CLIC21 humain=%d animal=%d ralliement=%d"),Id,ViserBete(Bete/K)==Jeu.Moutons[0],Jeu.DernierRalliement);
            if(Id==1)Jeu.Ordre({Id},Jeu.Pions[Id].CaseIndex+3*Colonnes);
        }
    }
    if(Test && Image==117 && FParse::Param(FCommandLine::Get(),TEXT("Clic21")))
        UE_LOG(LogTemp,Display,TEXT("RTS_DEPART21 distance=%d"),Jeu.Pions[1].CaseIndex/Colonnes-Jeu.Moutons[0]/Colonnes);
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("SuiviGarde")))
    {
        for(int i=Corps.Num()-1;i>=0;--i)
        {
            const auto& P=Jeu.Pions[i];
            if(!P.Camp && P.PV>0 && P.Modele.StartsWith("Guard") && (!FParse::Param(FCommandLine::Get(),TEXT("Sabre")) || i%2==0 || P.Modele=="GuardC"))
            {
                Vue->SetActorLocationAndRotation(Affiches[i]+FVector(445,590,340),FRotator(-18,-127,0));
                break;
            }
        }
    }
    if(Test && Image==85 && FParse::Param(FCommandLine::Get(),TEXT("Positions")))
        {
            for(int i=0;i<Corps.Num();++i)
                if(Silhouettes[i].Peau && Jeu.Pions[i].PV>0)
                    UE_LOG(LogTemp,Display,TEXT("POSE %d %s %d %s move=%.1f tool=%.1f"),i,*Jeu.Pions[i].Modele,Jeu.Pions[i].Camp,*Affiches[i].ToString(),Cycles[i].Y,Cycles[i].Z);
        }
        if(Test && Image==85 && FParse::Param(FCommandLine::Get(),TEXT("Navigation")))
    {
        Zoom=10500;
        Centre=FVector(18000,12000,0);Cadrer();
        bool Est=Centre.X==18000 && Centre.Y==12000;
        Action(113);Action(108);Action(109);
        UE_LOG(LogTemp,Display,TEXT("RTS_NAV east=%d home=%d map=%d orders=%d"),Est,Centre.X==Jeu.Pions[0].Pos.X*300 && Centre.Y==Jeu.Pions[0].Pos.Y*300,MiniVisible,Catalogue);
    }
    if(Test && Image==85 && FParse::Param(FCommandLine::Get(),TEXT("Atlas42"))){
        const bool Ok42=Paysage.VerifierNav(GetWorld());
        UE_LOG(LogTemp,Display,TEXT("ATLAS42 Recast=%d carte=%d"),Ok42,Carte);
    }
    if(!Photo.IsEmpty() && (Image==85 || (Image>=86 && Image<=145 && FParse::Param(FCommandLine::Get(),TEXT("SeriePas")))))
    {
        const FString Cliche=Image==85?Photo:Photo.Replace(TEXT(".png"),*FString::Printf(TEXT("-%03d.png"),Image));
        FScreenshotRequest::RequestScreenshot(Cliche,true,false);
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Charge30"))){
        if(Image==100)DebutMesure=FPlatformTime::Seconds();
        if(Image==300)UE_LOG(LogTemp,Display,TEXT("OS30 PERF 200 batiments %.2f fps"),200/(FPlatformTime::Seconds()-DebutMesure));
    }
    if(Test && Jeu.Pions.IsValidIndex(1) && (Image==82 || Image==290)){
        auto* NS=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
        FNavLocation NavPoint;
        bool Hit=NS && NS->ProjectPointToNavigation(Position(Jeu.Pions[1].Pos),NavPoint,FVector(450,450,900));
        UE_LOG(LogTemp,Display,TEXT("OS30 projection navigation=%d nav=%d systeme=%d"),Hit,NS && NS->GetDefaultNavDataInstance()!=nullptr,NS!=nullptr);
    }
    if(Charge && Image==80)
    {
        int32 Nombre=0;
        for(auto& Rig:Silhouettes)if(Rig.Peau)++Nombre;
        UE_LOG(LogTemp,Display,TEXT("RTS_RIG count=%d"),Nombre);
        DebutMesure=FPlatformTime::Seconds();
    }
    if(Charge && Image==280)
    {
        UE_LOG(LogTemp,Display,TEXT("RTS_PERF 160 moving %.2f fps"),200/(FPlatformTime::Seconds()-DebutMesure));
        GetOwningPlayerController()->ConsoleCommand(TEXT("quit"));
    }
}

void AFrontHUD::DrawHUD()
{
    if(CibleFX>=0)return;
    Super::DrawHUD();
    if(GetOwningPlayerController())GetOwningPlayerController()->CurrentMouseCursor=EMouseCursor::Default;
    if(Jeu.Fin>=0)PhotoSeule=false;
    if(Commandes30 && (!Canvas || PhotoSeule || !Partie || Fondation || Peuples.IsEmpty() || Cartes.IsEmpty()))
        Commandes30->SetVisibility(ESlateVisibility::Collapsed);
    if(!Canvas || PhotoSeule)return;
    K=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);L=Canvas->SizeX/K;H=Canvas->SizeY/K;
    Boutons.Reset();
    auto Rect=[&](float X,float Y,float W,float D,FLinearColor C){DrawRect(C,X*K,Y*K,W*K,D*K);};
    auto Txt=[&](float X,float Y,const FString& S,FLinearColor C,float Taille=1.f,float Max=1600.f)
    {
        float W,D;
        GetTextSize(S,W,D,GEngine->GetLargeFont(),1);
        DrawText(S,C,X*K,Y*K,GEngine->GetLargeFont(),K*FMath::Min(Taille,Max/FMath::Max(W,1.f)));
    };
    auto Bouton=[&](int32 Id,float X,float Y,float W,float D,const FString& S)
    {
        FBox2D R(FVector2D(X,Y),FVector2D(X+W,Y+D));
        Boutons.Emplace(R,Id);
        bool On=R.IsInsideOrOn(Souris)||Pose==Id;
        if(Jeu.Siege){
            Rect(X,Y,W,D,On?OrFin:FLinearColor(.27f,.198f,.103f));
            Rect(X+1,Y+1,W-2,D-2,On?FLinearColor(.12f,.09f,.055f):FLinearColor(.012f,.014f,.018f,.99f));
            Rect(X+2,Y+2,W-4,2,FLinearColor(.25f,.2f,.15f,.46f));
            float TW,TH;
            GetTextSize(S,TW,TH,GEngine->GetLargeFont(),1);
            const float E=FMath::Min(.93f,(W-12)/FMath::Max(TW,1.f));
            Txt(X+(W-TW*E)/2,Y+(D-TH*E)/2,S,On?Blanc:FLinearColor(.9f,.74f,.46f),E);
            return;
        }
        Rect(X,Y,W,D,On?FLinearColor(.028f,.19f,.175f):FLinearColor(.018f,.062f,.07f,.98f));
        Rect(X,Y,3,D,On?OrFin:Turquoise);
        Txt(X+12,Y+D*.5-10,S,On?Blanc:OrFin,.95f,W-23);
    };
    if(Peuples.IsEmpty()||Cartes.IsEmpty()){Txt(100,100,TEXT("Données de campagne indisponibles"),Rouge);return;}
    if(!Partie)
    {
        Portail.Draw(this,Canvas,Souris,L,H,K,Identites,Cartes,Civ,Carte,Rapport);
        return;
    }
    auto* PC=GetOwningPlayerController();
    if(Sel.Num()==1 && Jeu.Pions.IsValidIndex(Sel[0]) && !Catalogue && Pose<0 && !Pause && !Aide){
        const auto& B=Jeu.Pions[Sel[0]];
        if(B.Batiment && !B.Camp && B.PV>0){
            const double R=B.Planche?(B.Planche==1?2.:B.Planche==2?1.:1.35):
                B.Modele=="Hall"?2.:B.Modele=="House"?1.:B.Modele=="Keep"?2.:1.5;
            auto Contour=[&](double Rayon,bool Portee){
                const FVector2D Coins[]={{0,-Rayon},{Rayon,0},{0,Rayon},{-Rayon,0}};
                const FVector2D Angles[]={{-Rayon,-Rayon},{Rayon,-Rayon},{Rayon,Rayon},{-Rayon,Rayon}};
                const auto* Points=Portee?Coins:Angles;
                const int N=Portee?FMath::CeilToInt(Rayon*3):6;
                for(int Face=0;Face<4;++Face){
                    for(int Segment=0;Segment<N;++Segment){
                        const auto A=B.Pos+Points[Face],D=Points[(Face+1)%4]-Points[Face];
                        FVector2D M,T;
                        if(PC->ProjectWorldLocationToScreen(Position(A+D*(double(Segment)/N))+FVector(0,0,9),M)
                            && PC->ProjectWorldLocationToScreen(Position(A+D*((Segment+(Portee?.66:1.))/N))+FVector(0,0,9),T)){
                            DrawLine(M.X,M.Y,T.X,T.Y,Portee?(B.Soin?Turquoise:OrFin):Blanc,K*(Portee?1.4f:2.f));
                        }
                    }
                }
            };
            Contour(R,false);
            if(B.Soin || B.Force>0)Contour(B.Soin?B.Rayon:Jeu.PorteeCombat(B),true);
        }
    }
    for(int32 I=0;I<Corps.Num();++I)
    {
        const auto& P=Jeu.Pions[I];if(P.PV<=0 || Masque(P))continue;
        FVector2D E;
        if(!PC->ProjectWorldLocationToScreen(Affiches[I]+FVector(0,0,P.Navire?740:P.Batiment?745:258),E))continue;
        E/=K;
        const bool Choisi=Sel.Contains(I);
        const float W=Choisi||P.PV<P.MaxPV?40:14;
        // A shield remains identifiable when walls hide a soldier at strategic zoom.
        if(P.Camp && !P.Allie && !P.Batiment && !P.Navire){
            const float X=E.X,Y=E.Y-9;
            const float R=Zoom>12000?3.5f:6.f;
            for(int J=0;J<2;++J){
                const float D=R-J;
                Rect(X-D,Y-D,D*2,D*1.35,J?Rouge:Fond);
                for(int B=0;B<4;++B)Rect(X-D*(4-B)*.25,Y+D*.35+B*D*.18,2*D*(4-B)*.25,D*.22,J?Rouge:Fond);
            }
            if(Zoom<12000){Rect(X-1,Y-4,2,7,Blanc);Rect(X-3,Y-2,6,1.5,Blanc);}
            if(P.PV==P.MaxPV)continue;
        }
        if(P.Batiment)
        {
            const FLinearColor Identite=FLinearColor::FromSRGBColor(Jeu.Teinte(P.Camp));
            Rect(E.X-1,E.Y-39,2,38,OrFin);
            for(int32 J=0;J<19;++J) Rect(E.X+1,E.Y-39+J,25-abs(J-9),1.2f,Identite);
            Txt(E.X+6,E.Y-41,P.Camp?TEXT("•"):Peuples[Civ].Left(1),Blanc,.76f);
        }
        Rect(E.X-W/2-1,E.Y-1,W+2,6,Fond);
        Rect(E.X-W/2,E.Y,W*P.PV/FMath::Max(1,P.MaxPV),4,Choisi?Blanc:FLinearColor::FromSRGBColor(Jeu.Teinte(P.Camp)));
        if(Choisi)Rect(E.X-3,E.Y-9,6,6,OrFin);
    }
    if(Cadre)Rect(Origine.X,Origine.Y,Souris.X-Origine.X,Souris.Y-Origine.Y,FLinearColor(.08f,.72f,.67f,.23f));
    if(Repere>=0 && Echeance>GetWorld()->GetTimeSeconds())
    {
        FVector2D E;
        if(PC->ProjectWorldLocationToScreen(Position(FVector2D(Repere%Colonnes,Repere/Colonnes)),E))
        {
            const float R=K*(10+35*(Echeance-GetWorld()->GetTimeSeconds()));
            for(int j=0;j<4;++j)
            {
                double A=j*UE_HALF_PI;
                DrawLine(E.X+R*FMath::Cos(A),E.Y+R*.68*FMath::Sin(A),E.X-R*FMath::Sin(A),E.Y+R*.68*FMath::Cos(A),OrFin,3*K);
            }
        }
    }
    const FLinearColor Nuit=Jeu.Siege?FLinearColor(.009f,.011f,.015f,.93f):FLinearColor(.004f,.012f,.024f,.95f),Filet(.41f,.285f,.108f,.9f),Ivoire(.96f,.87f,.61f);
    auto Panneau=[&](float x,float y,float w,float h){
        if(Jeu.Siege){
            Rect(x+2,y+3,w,h,FLinearColor(0,0,0,.4f));
            Rect(x,y+h-1,w,1,Filet);
        }
        Rect(x,y,w,h,Nuit);Rect(x,y,w,1.3f,Filet);Rect(x,y,1,h,Filet);Rect(x+w-1,y,1,h,Filet);
    };
    auto Trait=[&](float x,float y,float u,float v,FLinearColor c,float e){DrawLine(x*K,y*K,u*K,v*K,c,K*e);};
    auto Rond=[&](float x,float y,float r,FLinearColor c){
        for(int i=-int(r);i<=int(r);i++){
            float l=FMath::Sqrt(FMath::Max(0.f,r*r-i*i));
            Rect(x-l,y+i,2*l,1.15f,c);
        }
    };
    for(const auto& Pair:Fortifications){
        const auto& M=Jeu.Murs.FindChecked(Pair.Key);
        if(!M.PV || (M.PV==M.MaxPV && Pair.Key!=Survol))continue;
        FVector2D E;
        if(!PC->ProjectWorldLocationToScreen(Pair.Value->GetActorLocation()+FVector(0,0,560),E))continue;
        E/=K;
        Rect(E.X-29,E.Y-1,58,7,Nuit);
        Rect(E.X-28,E.Y,56.f*M.PV/M.MaxPV,5,OrFin);
    }
    for(int32 I=0;I<Jeu.Pions.Num();++I){
        const auto& P=Jeu.Pions[I];
        if(P.Impact<0 || Jeu.Temps()-P.Feu>=3 || P.PorteeMur()>1)continue;
        if(!P.Guetteur && !P.Fusil && !P.Navire && !P.Batiment && P.Rayon<=1 && P.Modele!="GuardB"){
            const double U=(Jeu.Temps()-P.Feu+Reste*5.)/2.;
            if(U<1.){
                const FVector D=Position({double(P.Impact%Colonnes),double(P.Impact/Colonnes)})-Affiches[I];
                FVector2D E;
                if(PC->ProjectWorldLocationToScreen(Affiches[I]+D.GetSafeNormal2D()*FMath::Min(D.Size2D()*.5,P.Modele=="Rider"?176.:96.)+FVector(0,0,P.Modele=="Rider"?175:110),E)){
                    E/=K;
                    for(int N=0;N<6;++N){
                        const auto V=FVector2D(FMath::Cos(N*2.4),FMath::Sin(N*2.4));
                        const auto A=E+V*(13*U),B=A+V*(8*(1.-U));
                        Trait(A.X,A.Y,B.X,B.Y,FLinearColor(1,.75,.32f,1.-U),2);
                    }
                }
            }
            continue;
        }
        const double T=FMath::Clamp((Jeu.Temps()-P.Feu+Reste*5.)/2.,0.,1.);
        const FVector A=Affiches[I]+FVector(0,0,P.Modele=="Hall"?720:126);
        const FVector B=Position({double(P.Impact%Colonnes),double(P.Impact/Colonnes)})+FVector(0,0,136);
        FVector2D E,F;
        if(PC->ProjectWorldLocationToScreen(A,E) && PC->ProjectWorldLocationToScreen(B,F)){
            E/=K;F/=K;
            FVector2D Point=E+(F-E)*T-FVector2D(0,160*T*(1.-T));
            if(P.Modele=="Hall"){
                const auto D=(F-E).GetSafeNormal();
                for(int N=0;N<P.Salve40;++N){
                    auto Q=Point+FVector2D(-D.Y,D.X)*((N-(P.Salve40-1)*.5)*8*(1.-.75*T));
                    auto Lame=Q-D*23;
                    Trait(Lame.X,Lame.Y,Q.X,Q.Y,Nuit,3);
                    Trait(Lame.X,Lame.Y,Q.X,Q.Y,OrFin,1.4f);
                    Rond(Q.X,Q.Y,2,Blanc);
                }
                continue;
            }
            if(P.Guetteur){const auto D=(F-E).GetSafeNormal();Trait(Point.X,Point.Y,Point.X-D.X*24,Point.Y-D.Y*24,Rouge,3);}
            Rond(Point.X,Point.Y,6,P.Guetteur?Rouge:OrFin);Rond(Point.X,Point.Y,3,Blanc);
            if(T>.92)for(int J=0;J<9;J++)Trait(F.X,F.Y,F.X+19*FMath::Cos(J*2.4),F.Y+19*FMath::Sin(J*2.4),OrFin,2);
        }
    }
    for(const auto& Tir:Jeu.Boulets){
        const double T=FMath::Clamp((Jeu.Temps()-Tir.Depart+Reste*5.)/FEmpire::Vol,0.,1.);
        FVector A=Position(Tir.Origine)+FVector(0,0,126);
        FVector B=Position(Tir.Mur>=0?Tir.But:Jeu.Pions[Tir.Cible].Pos)+FVector(0,0,Tir.Mur>=0?390:110);
        A+=(B-A).GetSafeNormal()*175;
        FVector2D Precedent;
        bool Visible=false;
        for(int J=0;J<=12;++J){
            const double U=FMath::Max(0.,T-(12-J)*.023);
            FVector2D E;
            if(!PC->ProjectWorldLocationToScreen(A+(B-A)*U+FVector(0,0,(Tir.Pierre?3600:1450)*U*(1.-U)),E)){Visible=false;continue;}
            E/=K;
            if(Visible && T<1){
                const float Opacite=.035f*J;
                Trait(Precedent.X,Precedent.Y,E.X,E.Y,FLinearColor(.24f,.18f,.13f,Opacite),6);
                Trait(Precedent.X,Precedent.Y,E.X,E.Y,FLinearColor(1,.58f,.22f,Opacite),2);
            }
            Precedent=E;Visible=true;
            if(J<12){
                if(T<1 && U>0)Rond(E.X+FMath::Sin(U*32)*2,E.Y-(12-J)*.9,10-J*.57,FLinearColor(.71f,.66f,.58f,.13f));
            }
            else if(T<1){Rond(E.X,E.Y,8,OrFin);Rond(E.X,E.Y,6,Nuit);Rond(E.X-2,E.Y-2,2,Blanc);}
            else{
                const double Choc=FMath::Clamp((Jeu.Temps()-Tir.Depart+Reste*5.-FEmpire::Vol)*.5,0.,1.);
                for(int N=0;N<15;++N){
                    FVector2D V(FMath::Cos(N*2.4),FMath::Sin(N*2.4));
                    auto Bout=E+V*((14+Choc*44)*(.65+.2*(N%4)))+FVector2D(0,Choc*Choc*15);
                    auto Base=Bout-V*(14*(1.-Choc));
                    Trait(Base.X,Base.Y,Bout.X,Bout.Y,FLinearColor(1,.52f,.11f,1.-Choc),2);
                }
            }
        }
    }
    auto Sujet=[&](float x,float y,FLinearColor c){
        Rond(x,y-5,3.8f,c);Rect(x-5,y,10,6,c);Rect(x-7,y+3,14,5,c);
    };
    auto Icone=[&](int Type,float x,float y,float Echelle=1.f){
        auto LigneIcone=[&](float a,float b,float u,float v,FLinearColor teinte,float e){
            Trait(x+(a-x)*Echelle,y+(b-y)*Echelle,x+(u-x)*Echelle,y+(v-y)*Echelle,teinte,e*Echelle);
        };
        auto PointIcone=[&](float a,float b,float r,FLinearColor teinte){
            Rond(x+(a-x)*Echelle,y+(b-y)*Echelle,r*Echelle,teinte);
        };
        auto BlocIcone=[&](float a,float b,float u,float v,FLinearColor teinte){
            Rect(x+(a-x)*Echelle,y+(b-y)*Echelle,u*Echelle,v*Echelle,teinte);
        };
        if(Type==0){
            LigneIcone(x,y,x+4,y-10,OrFin,2);LigneIcone(x+3,y-7,x+12,y-11,FLinearColor(.24f,.63f,.1f),5);
            for(int j:{-1,1}){PointIcone(x+4*j,y+2,7,FLinearColor(.73f,.043f,.027f));PointIcone(x+4*j-2,y-1,2,FLinearColor(1,.41f,.13f));}
        }else if(Type==1){
            for(int j:{0,1,2}){
                float U=x-9+j*4,V=y+4+(j==1?-6:1);
                LigneIcone(U,V,U+13,V-7,FLinearColor(.53f,.19f,.04f),8);
                LigneIcone(U,V-2,U+13,V-9,FLinearColor(.92f,.48f,.12f),2);
                PointIcone(U,V,4,FLinearColor(.92f,.55f,.22f));PointIcone(U,V,2,FLinearColor(.42f,.14f,.026f));
            }
        }else{
            for(int j:{0,1,2}){
                float U=x+(j-1)*7,V=y+(j==1?-6:4);
                auto C=Type==2?FLinearColor(.98f,.51f,.025f):FLinearColor(.45f,.54f,.64f);
                BlocIcone(U-6,V-2,12,7,C*.63f);BlocIcone(U-5,V-4,9,6,C);BlocIcone(U-3,V-5,7,2,Type==2?FLinearColor(1,.87f,.26f):Blanc);
            }
        }
    };
    if(Fondation){
        Panneau(L/2-325,24,650,80);
        Txt(L/2-295,35,TEXT("Fonder votre cité   ·   cliquez sur un terrain libre près du départ"),OrFin,1.08f,600);
        Txt(L/2-295,68,TEXT("À 4 cases du centre au maximum   /   Entrée : emplacement conseillé   /   Échap : retour"),Blanc,.87f,600);
        for(int32 X=60;X<=68;++X)for(int32 Y=59;Y<=67;++Y){
            const int32 Case=X+Y*Colonnes;
            FVector2D E;
            if(Jeu.Fondable(Case) && PC->ProjectWorldLocationToScreen(Position({double(X),double(Y)}),E)){
                E/=K;
                const bool Defaut=X==64 && Y==63;
                Rond(E.X,E.Y,Defaut?8:4,Nuit);
                Rond(E.X,E.Y,Defaut?6:2,Defaut?OrFin:Turquoise);
            }
        }
        const bool OK=Jeu.Fondable(Survol);
        if(Survol>=0)Rond(Souris.X,Souris.Y,8,OK?Turquoise:Rouge);
        return;
    }
    const TCHAR* Ages[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};
    Panneau(L/2-56,0,112,45);
    Boutons.Emplace(FBox2D(FVector2D(L/2-56,0),FVector2D(L/2+56,45)),106);
    Txt(L/2-39,9,TEXT("ÂGE"),Ivoire,.98f);
    Txt(L/2+6,4,Ages[FMath::Clamp(Jeu.Age-1,0,3)],OrFin,1.5);
    const int32 Secondes=Jeu.RestantSecondes();
    if(Jeu.Siege){
        const auto& Mission=Jeu.Halage50;
        const int N=Mission.Passes.Num();
        Panneau(16,16,494,115);
        Rect(18,18,490,34,FLinearColor(.1f,.075f,.045f,.34f));
        Rond(38,34,13,Filet);Rond(38,34,12,Nuit);
        for(int J=0;J<8;++J){
            const float A=J*PI/4, R=J%2?6.f:10.f;
            Trait(38,34,38+R*FMath::Cos(A),34+R*FMath::Sin(A),Ivoire,1.4f);
        }
        Txt(60,23,TEXT("CAMPAGNE DE 1453   ·   CONTOURNER LA CHAÎNE"),Ivoire,1.03f,376);
        Txt(450,24,FString::Printf(TEXT("%02d:%02d"),Secondes/60,Secondes%60),OrFin,.95f,52);
        Rect(24,52,478,1,Filet);
        auto Objectif54=[&](float Y,const FString& Texte,bool Fait){
            const FLinearColor C=Fait?FLinearColor(.48f,.72f,.28f):OrFin;
            for(float S:{-1.f,1.f}){
                Trait(32,Y,38,Y+6*S,C,1.4f);Trait(38,Y+6*S,44,Y,C,1.4f);
            }
            if(Fait)Rond(38,Y,3,C);
            Txt(56,Y-10,Texte,Fait?C:Blanc,.94f,443);
        };
        Objectif54(67,FString::Printf(TEXT("Haler les navires derrière la tour de Galata    %d / 12"),N),N==12);
        Objectif54(91,TEXT("Saper les murailles maritimes de la Corne d’Or"),Mission.Breche);
        FString Etat54=Jeu.MarcheOuverte?TEXT("Détruire le palais byzantin"):Jeu.PremiereBreche?TEXT("Percer le mur intérieur"):TEXT("Percer la première enceinte");
        if(Jeu.Blocage53>Jeu.Temps())Etat54+=FString::Printf(TEXT("   ·   Piste bloquée %d s"),(Jeu.Blocage53-Jeu.Temps()+4)/5);
        else if(N<12)Etat54+=Jeu.TraceSentier?FString::Printf(TEXT("   ·   Traction %d/6"),Jeu.Traction53):FString(TEXT("   ·   120 bois et 60 or"));
        Objectif54(115,Etat54,Jeu.Fin==0);
    }else{
        Panneau(12,12,315,59);
        Txt(24,18,Jeu.Marches?FString::Printf(TEXT("%s   %02d:%02d    %d / %d"),*Peuples[Civ],Secondes/60,Secondes%60,Jeu.Points[0],Jeu.MeilleurRival()):Peuples[Civ],OrFin,1.0,290);
        Txt(24,43,Jeu.Marches?TEXT("Tenir le centre ou détruire la halle"):TEXT("Détruire les halles adverses"),Blanc,.87f,290);
    }
    Bouton(106,L-320,12,97,37,TEXT("Aide [J]"));Bouton(105,L-219,12,70,37,FString::Printf(TEXT("× %g"),Vitesse));
    Bouton(104,L-145,12,133,37,TEXT("Menu  [F10]"));
    int Recolte[4]={},Inactifs=0;
    const TCHAR* Noms[]={TEXT("Vivres"),TEXT("Bois"),TEXT("Or"),TEXT("Pierre")};
    auto Genre=[&](int I){if(I<0)return -1;if(Jeu.Moutons.Contains(I))return 0;int T=Paysage.Sol.IsValidIndex(I)?Paysage.Sol[I]:0;return T==4?1:T==5?0:T==6?2:T==7?3:-1;};
    for(const auto& P:Jeu.Pions)if(!P.Camp && P.PV>0 && P.Ouvrier)
    {
        if(P.Abri30>=0 || P.Refuge>=0)continue;
        int R=Genre(P.Ressource);
        if(R>=0)++Recolte[R];else if(!P.Chemin.IsValidIndex(P.Prochain)&&!P.Retour && !(Jeu.FileActive(0).Num() && Jeu.FileActive(0)[0].SurPlace && &P==&Jeu.Pions[Jeu.FileActive(0)[0].Ouvrier]))++Inactifs;
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("DepotSeul")))DepotChoisi=FPaysage::CaseLocale(-20,48);
    if(Agneau>=0 && !Sel.Num()){DepotChoisi=Jeu.Moutons[Agneau];if(Jeu.Brebis[Agneau].Sol || Jeu.Brebis[Agneau].Camp!=0)Agneau=-1;}
    const int RessourceVue=Genre(DepotChoisi);
    // Colonne économique, puis fiche de sélection et grille de commandes.
    const float Centre54=L*.5f-292;
    if(!Jeu.Siege){
    const float BasStock=H-209;
    Panneau(12,BasStock,176,197);
    Rect(13,BasStock+1,174,3,OrFin);
    Sujet(32,BasStock+22,OrFin);
    Txt(50,BasStock+12,FString::Printf(TEXT("%d / %d"),Jeu.Pop,Jeu.Limite),Jeu.Pop>=Jeu.Limite?OrFin:Ivoire,.98f,82);
    Bouton(114,12,BasStock-37,176,33,FString::Printf(TEXT("Inactifs    %d"),Inactifs));
    for(int i=0;i<4;i++){
        const float V=BasStock+41+i*38;
        const FBox2D ZoneStock(FVector2D(12,V),FVector2D(188,V+37));
        const bool Dessus=ZoneStock.IsInsideOrOn(Souris);
        Boutons.Emplace(ZoneStock,810+i);
        Rect(18,V,163,1,Filet);
        if(Dessus)Rect(17,V+1,166,36,FLinearColor(.025f,.14f,.145f));
        Icone(i,34,V+18,.84f);
        Txt(56,V+8,FString::FromInt(Jeu.Stock[i]),Ivoire,1.f,64);
        Sujet(139,V+18,Turquoise);
        Txt(152,V+9,FString::FromInt(Recolte[i]),Turquoise,.9f,31);
        if(Dessus && !Pause && !Aide){
            Panneau(12,BasStock-100,300,58);
            Txt(23,BasStock-94,Noms[i],OrFin,1.f);
            Txt(23,BasStock-70,TEXT("Cliquer pour retrouver les récolteurs"),Ivoire,.86f,272);
        }
    }
    }
    // Les notifications observent les transitions de la simulation.
    const double Maintenant=FPlatformTime::Seconds();
    auto Signaler=[&](const FString& Texte,int CaseSignal,FLinearColor Couleur){
        Avis38=Texte; Lieu38=CaseSignal; Encre38=Couleur; FinAvis38=Maintenant+5.;
    };
    for(int C=0;C<Jeu.NbCamps;++C){
        const int Epoque=Jeu.Ere(C);
        if(Eres38[C]>0 && Epoque>Eres38[C] && Identites.IsValidIndex(Jeu.Culture(C)))
            Signaler(FString::Printf(TEXT("%s   ·   Âge %s"),*Identites[Jeu.Culture(C)].Nom,Ages[FMath::Clamp(Epoque-1,0,3)]),-1,OrFin);
        Eres38[C]=Epoque;
    }
    const int Avant=Vie38.Num();
    Vie38.SetNum(Jeu.Pions.Num());
    for(int I=0;I<Jeu.Pions.Num();++I){
        const auto& P=Jeu.Pions[I];
        if(I<Avant && Vie38[I]>P.PV && P.CaseIndex>=0 && (!P.Camp || P.Allie) && Maintenant>=ProchaineAlerte38){
            Signaler(P.Allie?TEXT("Allié attaqué"):P.Batiment?TEXT("Votre cité est attaquée"):TEXT("Troupes attaquées"),P.CaseIndex,Rouge);
            Jouer(TEXT("boru"),6,.62f);ProchaineAlerte38=Maintenant+8.;
        }
        Vie38[I]=P.PV;
    }
    if(AvisActifs38 && Maintenant<FinAvis38 && !Aide && !Pause){
        const float U=L/2-195;
        Panneau(U,126,390,36);Rect(U,126,4,36,Encre38);
        Txt(U+15,133,Avis38,Ivoire,1.f,238);
        if(Lieu38>=0)Bouton(808,U+245,126,145,36,TEXT("Voir sur la carte"));
    }
    if(!Jeu.Siege && !Aide && !Pause){
        Bouton(805,L-236,132,224,31,Classement38?TEXT("Joueurs    ·    Voir les cités   −"):TEXT("Joueurs    +"));
        if(Classement38){
            for(int C=0;C<Jeu.NbCamps;++C){
                const float V=166+27*C;
                const int Culture=Jeu.Culture(C);
                if(!Identites.IsValidIndex(Culture))continue;
                const auto Couleur=FLinearColor::FromSRGBColor(Jeu.Teinte(C));
                const FBox2D LigneCamp(FVector2D(L-236,V),FVector2D(L-12,V+25));
                Boutons.Emplace(LigneCamp,820+C);
                const bool SurCamp=LigneCamp.IsInsideOrOn(Souris);
                Rect(L-236,V,224,25,SurCamp?FLinearColor(.02f,.135f,.14f):FLinearColor(.003f,.011f,.023f,.86f));
                if(SurCamp)Txt(L-384,V+2,TEXT("Voir le village  ›"),OrFin,.88f,140);
                Rect(L-236,V,4,25,Couleur);
                Txt(L-225,V+3,FString::Printf(TEXT("%d"),Jeu.Solo.Equipes[C]),Couleur,.92f);
                Txt(L-204,V+3,Identites[Culture].Nom,Ivoire,.91f,104);
                Txt(L-103,V+3,C==0?TEXT("Vous"):Jeu.Equipe(C)==Jeu.Equipe(0)?TEXT("Allié"):TEXT("Rival"),Couleur,.83f,49);
                Txt(L-48,V+3,Ages[FMath::Clamp(Jeu.Ere(C)-1,0,3)],OrFin,.94f);
            }
        }
    }
    if(MiniVisible)
    {
        const double XCarte=Jeu.Siege?20.:L-276.;
        Panneau(XCarte-8,H-216,272,204);
        if(Atlas)DrawTexture(Atlas,(XCarte)*K,(H-210)*K,256*K,192*K,0,0,1,1);
        if(Jeu.Marches){
            const double Bord=256.*FPaysage::DebutMarches()/Colonnes;
            const double FinBord=256.*FPaysage::FinMarches()/Colonnes;
            for(double U:{XCarte+Bord,XCarte+FinBord})
                for(int J=0;J<192;J+=8)Rect(U,H-210+J,1,4,OrFin);
            for(int J:{64,128})Rect(XCarte+Bord,H-210+J,FinBord-Bord,1,OrFin);
        }
        for(const auto& Site:Sites){
            const double SX=XCarte+(Site.X+150)/UniteMini,SY=H-210+(Site.Y+150)/UniteMini;
            Rond(SX,SY,5,Nuit);
            for(float Sens:{-1.f,1.f}){
                Trait(SX-4,SY,SX,SY+4*Sens,OrFin,1.6f);
                Trait(SX,SY+4*Sens,SX+4,SY,OrFin,1.6f);
            }
        }
        for(const auto& P:Jeu.Pions)if(P.PV>0 && !Masque(P)){
            const int Index=int(&P-Jeu.Pions.GetData());
            const FVector Coord=Affiches.IsValidIndex(Index)?Affiches[Index]:Position(P.Pos);
            float x=XCarte+(Coord.X+150)/UniteMini,y=H-210+(Coord.Y+150)/UniteMini,r=P.Batiment?4:2;
            Rect(x-r-1,y-r-1,2*r+2,2*r+2,Nuit);Rect(x-r,y-r,2*r,2*r,FLinearColor::FromSRGBColor(Jeu.Teinte(P.Camp)));
        }
        if(Jeu.Solo.Taille){
            float DX=300*Jeu.Solo.MargeX()/UniteMini,DY=300*Jeu.Solo.MargeY()/UniteMini;
            Rect(XCarte,H-210,256,DY,Nuit);Rect(XCarte,H-18-DY,256,DY,Nuit);
            Rect(XCarte,H-210,DX,192,Nuit);Rect(XCarte+256-DX,H-210,DX,192,Nuit);
        }
        // Les positions de départ restent repérables même en brouillard strict.
        if(!Jeu.Siege)for(int C=0;C<Jeu.NbCamps;++C){
            const int Q=Bases39[C];if(Q<0)continue;
            const float U=XCarte+(300*(Q%Colonnes)+150)/UniteMini;
            const float V=H-210+(300*(Q/Colonnes)+150)/UniteMini;
            Rond(U,V,8,Nuit);Rond(U,V,6.6f,FLinearColor::FromSRGBColor(Jeu.Teinte(C)));
            Rect(U-4,V-4,2,9,Blanc);Rect(U-2,V-4,5,4,Blanc);
        }
        const double X=XCarte+(Centre.X+150)/UniteMini,Y=H-210+(Centre.Y+150)/UniteMini;
        double X1=FMath::Max(XCarte,X-Zoom*.009*64./Colonnes),X2=FMath::Min(XCarte+256.,X+Zoom*.009*64./Colonnes);
        double Y1=FMath::Max(H-210.,Y-Zoom*.014*64./Colonnes*H/L),Y2=FMath::Min(H-18.,Y+Zoom*.009*64./Colonnes*H/L);
        Rect(X1,Y1,X2-X1,1.5,Blanc);Rect(X1,Y2,X2-X1,1.5,Blanc);
        Rect(X1,Y1,1.5,Y2-Y1,Blanc);Rect(X2,Y1,1.5,Y2-Y1,Blanc);
    }
    if(MiniVisible && AvisActifs38 && Lieu38>=0 && Maintenant<FinAvis38){
        const double U=(Jeu.Siege?20.:L-276.)+(300*(Lieu38%Colonnes)+150)/UniteMini;
        const double V=H-210+(300*(Lieu38/Colonnes)+150)/UniteMini;
        const double Rayon=5.+11.*FMath::Frac(Maintenant*1.6);
        for(int I=0;I<28;++I){
            const double T=I*PI/14;
            Rond(U+Rayon*FMath::Cos(T),V+Rayon*FMath::Sin(T),1.6f,OrFin);
        }
    }
    int Rang=0;
    for(int J=1;J<=10;++J){
        int I=J%10;
        Groupes[I].RemoveAll([&](int U){return !Jeu.Pions.IsValidIndex(U)||Jeu.Pions[U].PV<=0;});
        if(Groupes[I].Num()){
            Bouton(130+I,L-75-73*(Rang%5),55+34*(Rang/5),69,30,FString::Printf(TEXT("%d · %d"),I,Groupes[I].Num()));
            ++Rang;
        }
    }
    if(Jeu.Siege){
        const float Bas54=MiniVisible?H-216:H-50;
        Bouton(108,12,Bas54-(MiniVisible?36:0),118,32,MiniVisible?TEXT("Masquer [M]"):TEXT("Carte [M]"));
        Bouton(114,134,Bas54-(MiniVisible?36:0),150,32,FString::Printf(TEXT("Inactifs    %d"),Inactifs));
        if(MiniVisible)Bouton(540,287,H-252,40,40,TEXT("F2"));
        const int Ids54[]={113,115,116,122};
        const TCHAR* Touches54[]={TEXT("H"),TEXT("E"),TEXT("N"),TEXT("F4")};
        const TCHAR* Aide54[]={TEXT("Ma cité"),TEXT("Éclaireur"),TEXT("Navire suivant"),TEXT("Caméra de bataille")};
        for(int J=0;J<4;++J){
            const float V=MiniVisible?H-192+J*46:H-50,U=MiniVisible?287:288+J*44;
            Bouton(Ids54[J],U,V,40,40,Touches54[J]);
            if(Boutons.Last().Key.IsInsideOrOn(Souris)){
                Panneau(U+44,V,150,37);Txt(U+52,V+8,Aide54[J],Ivoire,.91f,134);
            }
        }
    }else{
    const float Ligne=MiniVisible?H-255:H-50;
    Bouton(108,L-141,Ligne,129,35,MiniVisible?TEXT("Masquer [M]"):TEXT("Carte [M]"));
    Bouton(113,L-284,Ligne,139,35,TEXT("Ma cité [H]"));
    if(Jeu.Pions.ContainsByPredicate([](const FPion& P){return P.Navire && !P.Camp && P.PV>0;}))
        Bouton(116,L-284,Ligne-80,272,35,TEXT("Navire suivant   [N]"));
    if(Jeu.Pions.ContainsByPredicate([](const FPion& P){return P.Eclaireur && P.Camp==0 && P.PV>0;}))
        Bouton(115,L-284,Ligne-40,139,35,TEXT("Éclaireur [E]"));
    Bouton(122,L-141,Ligne-40,129,35,TEXT(""));
    // Caméra en laiton et objectif
    Rect(L-130,Ligne-28,16,12,OrFin);
    Rect(L-126,Ligne-31,7,3,OrFin);
    Rond(L-122,Ligne-22,5,Nuit);Rond(L-122,Ligne-22,3,Turquoise);
    Txt(L-108,Ligne-32,VueSiege?TEXT("Vue haute [F4]"):TEXT("Bataille [F4]"),Blanc,.93f,91);
    }
    const bool Selection=Sel.Num() && Jeu.Pions.IsValidIndex(Sel[0]);
    const bool Edifice30=Civ==0 && Selection && Sel.Num()==1 && Jeu.Pions[Sel[0]].Batiment && !Catalogue;
    const bool Panache=Selection && Sel.ContainsByPredicate([&](int I){return Jeu.Pions[I].Nom!=Jeu.Pions[Sel[0]].Nom;});
    const float Quai=Jeu.Siege?H-257:H-209;
    const float Decal54=Jeu.Siege?Centre54-94:0;
    const bool Court54=Jeu.Siege && !Catalogue && RessourceVue<0 && (!Selection || !Jeu.Pions[Sel[0]].Batiment);
    if(Jeu.Siege){
        const float Bas54=H-52;
        const float Y54=Court54?H-147:H-261;
        Panneau(Centre54,Y54,584,H-Y54-8);
        Rect(Centre54+4,Y54+4,576,1,Filet);
        for(float Bord54:{Centre54+7,Centre54+577}){
            Rond(Bord54,Y54+7,4,Filet);Rond(Bord54,Y54+7,2,Ivoire);
        }
        Rect(Centre54+8,Bas54,568,1,Filet);
        const int Types54[]={2,1,3,0};
        for(int J=0;J<5;++J){
            const float X54=Centre54+10+J*110;
            if(J)Rect(X54,Bas54+9,1,23,Filet);
            if(J==4){
                Sujet(X54+21,Bas54+22,OrFin);
                Txt(X54+40,Bas54+12,FString::Printf(TEXT("%d / %d"),Jeu.Pop,Jeu.Limite),Jeu.Pop>=Jeu.Limite?Rouge:Ivoire,.98f,85);
                continue;
            }
            const int T=Types54[J];
            const FBox2D Zone54(FVector2D(X54,Bas54+1),FVector2D(X54+109,H-9));
            Boutons.Emplace(Zone54,810+T);
            if(Zone54.IsInsideOrOn(Souris) && !Pause && !Aide){
                Rect(X54+1,Bas54+2,108,39,FLinearColor(.085f,.06f,.03f));
                Panneau(Centre54,Y54-42,360,36);
                Txt(Centre54+12,Y54-34,FString::Printf(TEXT("%s    ·    %d à la récolte    ·    Cliquer pour centrer"),Noms[T],Recolte[T]),Ivoire,.91f,335);
            }
            Icone(T,X54+23,Bas54+21,.9f);
            Txt(X54+45,Bas54+11,FString::FromInt(Jeu.Stock[T]),Ivoire,1.08f,61);
        }
        if(Court54){
            const int Premier54=Selection?Sel[0]:Jeu.Pions.IndexOfByPredicate([](const FPion& U){return !U.Camp && U.PV>0 && U.Nom.Contains(TEXT("Janissaire"));});
            auto Portrait54=[&](int Id,float X,float Y,float Dim){
                const auto& P54=Jeu.Pions[Id];
                FString Cle=P54.Nom.Contains(TEXT("Janissaire"))?TEXT("Janissaire-U28"):P54.Modele=="Galere"?TEXT("GalereAmirale"):P54.Modele=="Rider"?TEXT("Cavalier-U28"):P54.Modele;
                Rect(X,Y,Dim,Dim,Filet);Rect(X+1,Y+1,Dim-2,Dim-2,FLinearColor(.027f,.025f,.022f));
                if(auto* Pic=Portraits.FindRef(Cle).Get())DrawTexture(Pic,(X+2)*K,(Y+2)*K,(Dim-4)*K,(Dim-4)*K,0,0,1,1);
                else Txt(X+3,Y+9,P54.Nom.Left(3),Ivoire,.92f,Dim-5);
                Rect(X+2,Y+Dim-5,(Dim-4)*P54.PV/FMath::Max(1,P54.MaxPV),3,FLinearColor(.22f,.61f,.13f));
            };
            if(Premier54>=0)Portrait54(Premier54,Centre54+14,Y54+12,74);
            Txt(Centre54+101,Y54+10,Selection?FString::Printf(TEXT("%s   × %d"),Panache?TEXT("Groupe mixte"):*Jeu.Pions[Sel[0]].Nom,Sel.Num()):FString(TEXT("Armée ottomane   ·   Galata")),Ivoire,1.02f,303);
            if(Selection){
                int PV54=0,Max54=0;
                for(int Id:Sel){PV54+=Jeu.Pions[Id].PV;Max54+=Jeu.Pions[Id].MaxPV;}
                Txt(Centre54+412,Y54+10,FString::Printf(TEXT("%d / %d PV"),PV54,Max54),OrFin,.9f,154);
            }
            TArray<int> Liste54;
            if(Selection){
                for(int Id:Sel)if(!Liste54.ContainsByPredicate([&](int J){return Jeu.Pions[J].Nom==Jeu.Pions[Id].Nom;}))Liste54.Add(Id);
                for(int Id:Sel)if(Liste54.Num()<9)Liste54.AddUnique(Id);
            }else{
                for(int Id=0;Id<Jeu.Pions.Num() && Liste54.Num()<9;++Id){
                    const auto& U=Jeu.Pions[Id];
                    if(!U.Camp && U.PV>0 && !U.Batiment && !U.Ouvrier &&
                        !Liste54.ContainsByPredicate([&](int J){return Jeu.Pions[J].Nom==U.Nom;}))Liste54.Add(Id);
                }
            }
            for(int J=0;J<FMath::Min(9,Liste54.Num());++J){
                const int Id=Liste54[J];
                const float X=Centre54+101+52*J,Y=Y54+36;
                Portrait54(Id,X,Y,47);
                const FBox2D Zone(FVector2D(X,Y),FVector2D(X+47,Y+47));
                if(!Pause && !Aide && (Panache || !Selection))Boutons.Emplace(Zone,Selection?1000+Id:50000+Id);
                if(Zone.IsInsideOrOn(Souris)){
                    Panneau(X,Y54-38,210,34);Txt(X+10,Y54-31,Jeu.Pions[Id].Nom,Ivoire,.95f,187);
                }
            }
            if(Selection && Liste54.Num()<=5){
                const auto& U=Jeu.Pions[Sel[0]];
                Txt(Centre54+369,Y54+45,U.Ouvrier?FString::Printf(TEXT("Charge    %d"),U.Charge):U.Sahi53?FString::Printf(TEXT("Şahi   ·   %d s"),(U.Horloge+4)/5):FString::Printf(TEXT("Attaque %d   ·   Portée %d"),U.Force,U.Navire?U.PorteeMer:Jeu.PorteeCombat(U)),Ivoire,.92f,193);
            }
        }
    }
    if(!Court54){
    Panneau(Decal54+192,Quai,385,197);
    Rect(Decal54+193,Quai+1,383,3,OrFin);
    if(Selection){
        const auto& P=Jeu.Pions[Sel[0]];
        int Vie=0,MaxVie=0;
        const bool Mixte=Panache;
        for(int I:Sel)if(Jeu.Pions.IsValidIndex(I)){
            const auto& U=Jeu.Pions[I];Vie+=U.PV;MaxVie+=U.MaxPV;
        }
        Txt(Decal54+206,Quai+13,FString::Printf(TEXT("%s   × %d"),Mixte?TEXT("Groupe mixte"):*P.Nom,Sel.Num()),OrFin,1.14f,221);
        Txt(Decal54+434,Quai+14,FString::Printf(TEXT("%d / %d PV"),Vie,MaxVie),Ivoire,.91f,132);
        Rect(Decal54+206,Quai+44,355,4,Filet);Rect(Decal54+206,Quai+44,355.f*Vie/FMath::Max(1,MaxVie),4,Turquoise);
        if(P.Batiment){
            FString Capacites;
            if(P.Places>0){
                int Occupants=0;
                for(const auto& U:Jeu.Pions)if(U.Abri30==Sel[0] && U.PV>0)++Occupants;
                Capacites=FString::Printf(TEXT("Garnison %d/%d   "),Occupants,P.Places);
            }
            if(P.Soin)Capacites+=FString::Printf(TEXT("Soins   ·   rayon de %d cases"),P.Rayon);
            else if(P.Force>0)Capacites+=FString::Printf(TEXT("Attaque %d   ·   portée %d"),P.Force,Jeu.PorteeCombat(P));
            if(Capacites.IsEmpty())Capacites=P.Modele=="Moulin"?TEXT("Dépôt de vivres"):P.Modele=="Mine"?TEXT("Dépôt de pierre et d’or"):P.Modele=="Lumber"?TEXT("Dépôt de bois"):TEXT("Production et recherches");
            Txt(Decal54+206,Quai+57,Capacites,Ivoire,.93f,284);
        }
        else if(P.Role30=="Transport" && !Paysage.Rives52.IsEmpty()){
            int N=0;
            for(const auto& U:Jeu.Pions)if(U.Abri30==Sel[0] && U.PV>0)++N;
            Txt(Decal54+206,Quai+57,FString::Printf(TEXT("À bord %d/%d  ·  clic droit sur la rive pour débarquer"),N,P.Places),Ivoire,.93f,355);
        }
        else Txt(Decal54+206,Quai+57,P.Ouvrier?TEXT("Clic droit pour récolter ou se déplacer"):TEXT("Clic droit pour avancer ou attaquer"),Ivoire,.93f,355);
        if(!P.Batiment && !Catalogue){
            TArray<int> Types,Comptes;
            for(int I:Sel){
                const int IndexType=Types.IndexOfByPredicate([&](int J){return Jeu.Pions[J].Nom==Jeu.Pions[I].Nom;});
                if(IndexType<0){Types.Add(I);Comptes.Add(1);}else ++Comptes[IndexType];
            }
            FString Detail;
            for(int J=0;J<FMath::Min(6,Types.Num());++J){
                const auto& Unite=Jeu.Pions[Types[J]];
                const float U=Decal54+206+J*59,V=Quai+88;
                const FBox2D Zone(FVector2D(U,V),FVector2D(U+55,V+55));
                const bool Vise=Zone.IsInsideOrOn(Souris);
                if(Mixte && !Pause && !Aide)Boutons.Emplace(Zone,1000+Types[J]);
                Rect(U,V,55,55,Vise?OrFin:Filet);Rect(U+1,V+1,53,53,Nuit);
                FString Cle=Unite.Modele;
                if(Unite.Nom.Contains(TEXT("Janissaire")))Cle=TEXT("Janissaire-U28");
                if(auto* Pic=Portraits.FindRef(Cle).Get())DrawTexture(Pic,(U+3)*K,(V+2)*K,46*K,46*K,0,0,1,1);
                else Txt(U+4,V+11,Unite.Nom.Left(3),OrFin,1.f,44);
                Rect(U+29,V+34,25,20,Nuit);
                Txt(U+31,V+35,FString::FromInt(Comptes[J]),Blanc,.87f,23);
                if(Vise)Detail=Unite.Nom;
            }
            if(Detail.IsEmpty()){
                if(Mixte)Detail=TEXT("Cliquez sur un type pour le sélectionner");
                else if(P.Ouvrier){
                    int ChargeTotale=0;
                    for(int I:Sel)ChargeTotale+=Jeu.Pions[I].Charge;
                    Detail=FString::Printf(TEXT("Ressources transportées   %d"),ChargeTotale);
                }else Detail=FString::Printf(TEXT("Attaque   %d   ·   par unité"),P.Force);
            }
            Txt(Decal54+206,Quai+156,Detail,OrFin,.95f,355);
        }
    }else if(RessourceVue>=0){
        const int Brebis=Jeu.Moutons.IndexOfByKey(DepotChoisi);
        Icone(RessourceVue,Decal54+226,Quai+36);
        Txt(Decal54+261,Quai+23,Brebis>=0?(Jeu.Brebis[Brebis].Sol?TEXT("Viande"):TEXT("Mouton")):Noms[RessourceVue],OrFin,1.15f,260);
        Txt(Decal54+206,Quai+68,FString::Printf(TEXT("Quantité restante    %d"),Jeu.Restant(DepotChoisi)),Ivoire,1.f,340);
        if(Agneau>=0)Txt(Decal54+206,Quai+103,TEXT("Clic droit pour guider le troupeau"),Turquoise,.95f,355);
        if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_DEPOT unique=%d reste=%d"),DepotChoisi,Jeu.Restant(DepotChoisi));
    }else{
        Txt(Decal54+206,Quai+15,TEXT("Votre cité"),OrFin,1.14f,350);
        Txt(Decal54+206,Quai+58,TEXT("Sélectionnez une unité ou un bâtiment"),Ivoire,.96f,355);
    }
    if((!Selection && RessourceVue<0) || Edifice30 || Catalogue)
        Txt(Decal54+206,Quai+92,Jeu.FileInfo,Blanc,.91f,284);
    if((Edifice30 || (Sel.Num()==1 && Jeu.Pions[Sel[0]].Modele=="Hall")) && !Aide && !Pause && Pose<0){
        Bouton(123,Decal54+204,Quai+144,163,40,Depart30>=0?TEXT("Annuler [Échap]"):TEXT("Ralliement"));
        int32 Nombre=0;
        for(const auto& Pion:Jeu.Pions)if(Pion.Abri30==Sel[0] && Pion.PV>0)++Nombre;
        if(Nombre)Bouton(124,Decal54+373,Quai+144,192,40,FString::Printf(TEXT("Sortir la garnison (%d)"),Nombre));
    }
    }
    TArray<int32> Ordres;
    if(Catalogue)
    {
        Bouton(110,Decal54+203,Quai+145,110,38,TEXT("Économie"));
        Bouton(111,Decal54+318,Quai+145,130,38,TEXT("Bâtiments"));
        Bouton(112,Decal54+453,Quai+145,112,38,TEXT("Armée"));
        if(Onglet==0)Ordres={0,1,3};
        if(Onglet==1){
            if(Civ==0)Ordres=Jeu.Options30(Sel,true);
            else Ordres={4,16,26,27,5,17,6,7,12,13};
        }
        if(Onglet==2)Ordres={2,19,8,9,20,21,18,10,11};
    }
    else if(Selection && !Panache)
    {
        const auto& P=Jeu.Pions[Sel[0]];
        if(Civ==0){
            if(P.Batiment || (P.Ouvrier && !OrdreDonne))Ordres=Jeu.Options30(Sel,P.Ouvrier);
        }
        else if(P.Ouvrier && !OrdreDonne)Ordres={4,16,26,27,5,17,6,7,12,13};
        else if(P.Modele=="Hall")Ordres={0,1,3};
        else if(P.Modele=="ChantierNaval")Ordres={15,14};
        else if(P.Modele=="Bazaar")Ordres={3};
        else if(P.Modele=="Keep")Ordres={8,18,10,12};
        else if(P.Modele=="Barracks")Ordres={2,19,11};
        else if(P.Modele=="Stable")Ordres={9,20,21};
    }
    FString Info=Depart30>=0?FString(TEXT("Point de ralliement   •   Cliquez sur le terrain")):FPlatformTime::Seconds()<FinGroupe?RetourGroupe:Pose==13?TEXT("Chantier naval   •   Cliquez sur la rive face à l’eau libre   •   F8 en campagne"):Pose>=0?TEXT("Choisissez le terrain   •   Annuler avec le clic droit"):Jeu.Alerte.EndsWith(Identites[Civ].Bonus)?FString():Jeu.Alerte;
    if(Sel.Num() && Jeu.Pions[Sel[0]].Navire)
        Info=Jeu.Pions[Sel[0]].Role30=="Transport" && !Paysage.Rives52.IsEmpty()?
            TEXT("Sélectionnez les troupes puis clic droit sur le transport près de la rive"):
            TEXT("Clic droit · naviguer sur l’eau ou viser un ennemi ou un rempart");
    if(Jeu.MurIntact(Survol))
        Info=FString::Printf(TEXT("%s   %d PV   ·   Clic droit pour attaquer"),Jeu.Exterieurs.Contains(Survol)?TEXT("Mur extérieur"):Paysage.Theodose.Contains(Survol)?TEXT("Grand mur"):TEXT("Rempart"),Jeu.Murs.FindChecked(Survol).PV);
    // Les portraits sont calculés hors jeu depuis les mêmes maillages que les bâtiments.
    // Montrer les plans de cette époque même si les matériaux manquent.
    Ordres.RemoveAll([&](int32 Id){
        const auto* Plan=Jeu.Fiche(Id);
        return Plan && Plan->Genre=="Batiment" && Plan->Age>Jeu.Age;
    });
    auto ChargerPlanche30=[&](int32 Id){
        if(Id<0)return;
        const auto* Plan=Jeu.Fiche(Id);
        if(!Plan || Plan->Planche<1 || Plan->Planche>17 || Plan->Genre!=TEXT("Batiment"))return;
        const int32 Niveau=FMath::Clamp(Jeu.Age,Plan->Planche==17?3:1,4);
        const FString Cle=FString::Printf(TEXT("OS_%02d_%d"),Plan->Planche,Niveau);
        if(!Portraits.Contains(Cle)){
            auto* Pic=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Osmanli")/(Cle+TEXT(".png")));
            Portraits.Add(Cle,Pic);
            if(!Pic)UE_LOG(LogTemp,Warning,TEXT("Portrait absent %s"),*Cle);
        }
        if(auto* Pic=Portraits.FindRef(Cle).Get(); Pic && Portraits.FindRef(Plan->Modele).Get()!=Pic)
            Portraits.Add(Plan->Modele,Pic);
    };
    ChargerPlanche30(Pose);
    if(Edifice30){
        const auto& B=Jeu.Pions[Sel[0]];
        if(B.Planche>0){
            for(int Id:Jeu.Options30({},true))if(Jeu.Fiche(Id)->Planche==B.Planche){ChargerPlanche30(Id);break;}
        }
        if(auto* Pic=Portraits.FindRef(B.Modele).Get())DrawTexture(Pic,(498+Decal54)*K,(Quai+52)*K,64*K,64*K,0,0,1,1);
    }
    // La file de recrutement reste visible pendant les autres ordres.
    if(!Pause && !Aide){
        const auto& Attente=Jeu.Recrues(Sel.Num() && Jeu.Pions[Sel[0]].Modele=="ChantierNaval");
        int LigneFile=0;
        for(int Type:{1,0,3,2}){
            const auto& File=Jeu.FileActive(Type);
            if(!File.Num())continue;
            const auto& Cmd=File[0];
            ChargerPlanche30(Cmd.Action);
            const auto* Plan=Jeu.Fiche(Cmd.Action);
            if(!Plan)continue;
            const bool Route=Type==0 && Cmd.Ouvrier>=0 && !Cmd.SurPlace;
            const float Fraction=Route?0.f:FMath::Clamp(1.f-(Cmd.Temps-float(Reste*5))/FMath::Max(1,Plan->Temps),0.f,1.f);
            const float U=Jeu.Siege?L-380:910.f,V=H-(Jeu.Siege?269.f:65.f)-58.f*LigneFile++;
            Boutons.Emplace(FBox2D(FVector2D(U,V),FVector2D(U+(File.Num()>1?366:315),V+53)),999);
            Panneau(U,V,315,53);
            FString Cle=Plan->Requis=="Stable"?Plan->Nom:Plan->Modele=="Rider"?TEXT("Sipahi"):Cmd.Action==14?TEXT("GalereAmirale"):Cmd.Action==8 && Civ==0?TEXT("JanissaireOrta"):Plan->Modele;
            if(Cle.IsEmpty())Cle=Civ==0?TEXT("KonakCivil"):TEXT("Hall");
            if(auto* Pic=Portraits.Find(Cle))DrawTexture(Pic->Get(),(U+4)*K,(V+4)*K,44*K,44*K,0,0,1,1);
            Txt(U+53,V+6,Plan->Nom,Blanc,.94f,151);
            Txt(U+205,V+6,Route?FString(TEXT("En route")):FString::Printf(TEXT("%d %% · %d s"),int(Fraction*100),(Cmd.Temps+4)/5),OrFin,.89f,100);
            Rect(U+53,V+32,249,10,Filet);
            Rect(U+53,V+32,249*Fraction,10,Turquoise);
            if(File.Num()>1){
                Panneau(U+318,V,48,53);
                Txt(U+326,V+15,FString::Printf(TEXT("+%d"),File.Num()-1),OrFin,.94f,38);
            }
            if(Type==1 || Type==3 || Type==2){
                int CentreFile=Cmd.CaseIndex;
                if(Type==1 && !Jeu.Pions.ContainsByPredicate([&](const FPion& B){return !B.Camp && B.PV>0 && B.CaseIndex==CentreFile && B.Modele==Plan->Requis;})){
                    for(const auto& B:Jeu.Pions)if(!B.Camp && B.PV>0 && B.Modele==Plan->Requis){CentreFile=B.CaseIndex;break;}
                }
                if(CentreFile<0)CentreFile=Jeu.Pions[0].CaseIndex;
                FVector2D E;
                if(PC->ProjectWorldLocationToScreen(Position({double(CentreFile%Colonnes),double(CentreFile/Colonnes)})+FVector(0,0,855),E)){
                    E/=K;
                    const float X=E.X-123,Y=FMath::Max(64.f,float(E.Y)-42)+(Type==2?54:0);
                    Panneau(X,Y,246,49);
                    Txt(X+9,Y+4,Plan->Nom,Blanc,.98f,130);
                    Txt(X+144,Y+4,FString::Printf(TEXT("%d %% · %d s"),int(Fraction*100),(Cmd.Temps+4)/5),OrFin,.92f,94);
                    Rect(X+9,Y+30,228,11,Filet);Rect(X+9,Y+30,228*Fraction,11,Turquoise);
                }
            }
            if(Type==0 && Cmd.CaseIndex>=0){
                const int Q=Cmd.CaseIndex;
                FVector2D E;
                if(PC->ProjectWorldLocationToScreen(Position({double(Q%Colonnes),double(Q/Colonnes)})+FVector(0,0,155),E)){
                    E/=K;
                    Rect(E.X-55,E.Y,110,12,Nuit);
                    Rect(E.X-53,E.Y+2,106*Fraction,8,Turquoise);
                }
            }
            if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_PROGRES type=%d taux=%d"),Type,int(Fraction*100));
        }
        auto Ecran=[&](double A,double B,FVector2D& E){
            if(!PC->ProjectWorldLocationToScreen(Position({A,B})+FVector(0,0,8),E))return false;
            E/=K;return true;
        };
        const int32 Cible30=Edifice30 && Jeu.Pions[Sel[0]].Point30>=0?Jeu.Pions[Sel[0]].Point30:
            (Selection && Sel[0]==0 && Jeu.Restant(Jeu.Ralliement)>0?Jeu.Ralliement:INDEX_NONE);
        if(Paysage.Sol.IsValidIndex(Cible30)){
            FVector2D A,B;
            const auto Base=Jeu.Pions[Sel[0]].Pos;
            if(Ecran(Base.X,Base.Y,A) && Ecran(Cible30%Colonnes,Cible30/Colonnes,B)){
                for(int N=0;N<22;++N){
                    auto P=A+(B-A)*(N/22.),Q=A+(B-A)*((N+.66)/22.);
                    Trait(P.X,P.Y,Q.X,Q.Y,Turquoise,2);
                }
                Trait(B.X,B.Y,B.X,B.Y-38,Blanc,2);
                Rect(B.X,B.Y-38,19,12,Turquoise);
            }
        }
        if(Pose>=0 && Survol>=0 && Paysage.Sol.IsValidIndex(Survol)){
            if(Pose==13){
                for(int Y=FMath::Max(0,Survol/Colonnes-9);Y<=Survol/Colonnes+9;++Y)
                for(int X=FMath::Max(0,Survol%Colonnes-12);X<=FMath::Min(Colonnes-1,Survol%Colonnes+12);++X){
                    const int Q=X+Y*Colonnes;
                    if(!Paysage.Sol.IsValidIndex(Q)||Paysage.Sol[Q]||Paysage.Urbain[Q]||Jeu.Cale(Q)<0||!Jeu.TerrainLibre(Q,13))continue;
                    FVector2D V;
                    if(Ecran(X,Y,V)){Rond(V.X,V.Y,5,Nuit);Rond(V.X,V.Y,3,Turquoise);}
                }
            }
            const auto* Plan=Jeu.Fiche(Pose);
            const bool Libre=!Paysage.Urbain[Survol] && Jeu.TerrainLibre(Survol,Pose);
            const auto Teinte=Libre?Turquoise:Rouge;
            double CX=Survol%Colonnes,CY=Survol/Colonnes;
            auto Grille=[&](double X1,double Y1,double X2,double Y2,bool Fort){
                FVector2D P,Q;
                if(Ecran(X1,Y1,P) && Ecran(X2,Y2,Q))
                    Trait(P.X,P.Y,Q.X,Q.Y,Fort?Teinte:FLinearColor(1.f,.92f,.71f,.38f),Fort?3.f:1.f);
            };
            for(int N=0;N<=5;++N){
                const double T=N-2.5;
                Grille(CX+T,CY-2.5,CX+T,CY+2.5,false);
                Grille(CX-2.5,CY+T,CX+2.5,CY+T,false);
            }
            const double R=Plan && Plan->Planche>0?
                (Plan->Planche==1?2.:Plan->Planche==2?1.:1.35):(Pose==4?1.:Pose==12?2.5:Pose==7?2.:1.5);
            for(double T:{-R,R}){
                Grille(CX+T,CY-R,CX+T,CY+R,true);Grille(CX-R,CY+T,CX+R,CY+T,true);
            }
            FVector2D Point;
            if(Plan && Ecran(CX,CY,Point)){
                if(auto* Pic=Portraits.FindRef(Plan->Modele).Get()){
                    FVector2D Bord;
                    const float Taille=Plan->Planche && Ecran(CX+R,CY,Bord)?
                        FMath::Clamp(float((Bord-Point).Size())*2.35f,65.f,345.f):108.f;
                    const auto Filtre=Libre?FLinearColor(.68f,1.f,.92f,.72f):FLinearColor(1.f,.28f,.22f,.72f);
                    DrawTexture(Pic,(Point.X-Taille*.5)*K,(Point.Y-Taille*.76)*K,Taille*K,Taille*K,0,0,1,1,Filtre);
                }
                Panneau(Point.X-88,Point.Y+19,176,27);
                Txt(Point.X-80,Point.Y+22,Libre?Plan->Nom:FString(TEXT("Terrain indisponible")),Teinte,.93f,160);
            }
            if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_PLAN libre=%d"),Libre);
        }
        if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_FILE %d cible=%d"),Attente.Num(),Jeu.Ralliement);
    }
    if(!Ordres.IsEmpty()){
        const FColor Clan=Civ==1?FColor(28,78,157):Civ==2?FColor(204,147,32):FColor(9,124,129);
        if(!Portraits.Contains(TEXT("Catapult"))){
            for(int Id:{9,20,21}){
                const auto* Plan=Jeu.Fiche(Id);
                FUniforme26 U;U.Cheval(Plan->Age-1,Civ==0);
                Portraits.Add(Plan->Nom,Vignette24(U));
            }
            FUniforme26 Epee;Epee.Portrait(false,Clan);
            Portraits.Add(TEXT("Guard"),Vignette24(Epee));
            if(Civ==0){
                FUniforme26 Elite;Elite.Portrait(true,Clan);
                Portraits.Add(TEXT("JanissaireOrta"),Vignette24(Elite));
            }
            if(Civ!=0){FAtelier24 E;E.Ecurie(Clan);Portraits.Add(TEXT("Stable"),Vignette24(E));}
            FAtelier24 C;C.Engin();Portraits.Add(TEXT("Catapult"),Vignette24(C));
            FTopkapi S;S.Palais(Clan);Portraits.Add(TEXT("Saray"),Vignette24(S));
        }
        const FString Etape=FString::Printf(TEXT("Miniatures%d"),Jeu.Age);
        for(int32 Id:Ordres){
            ChargerPlanche30(Id);
            if(const auto* R=Jeu.Fiche(Id);Civ==0 && R && R->Genre=="Recherche"){
                for(int i:Jeu.Options30({},true))if(Jeu.Fiche(i)->Modele==R->Requis)ChargerPlanche30(i);
            }
        }
        if(Civ!=0 && !Portraits.Contains(Etape)){
            FAtelier24 B;B.Caserne(Clan,Jeu.Age>=3);
            auto* Pic=Vignette24(B);Portraits.Add(Etape,Pic);Portraits.Add(TEXT("Barracks"),Pic);
        }
    }
    if(Ordres.Num() && Pose<0 && !Pause && !Aide && Jeu.Fin<0){
        if(!Commandes30){
            Commandes30=CreateWidget<UCommandes30>(PC,UCommandes30::StaticClass());
            if(Commandes30)Commandes30->AddToViewport(20);
        }
        if(Commandes30){
            const FString Titre=Catalogue?TEXT("Conseil de la cité"):Jeu.Pions[Sel[0]].Nom;
            Commandes30->Afficher(Jeu,Ordres,Titre,Portraits,L,H,K,Souris,Boutons,Palette);
        }
    }
    else{
        if(Commandes30)Commandes30->SetVisibility(ESlateVisibility::Collapsed);
        #include "Palette.inl"
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Viseur"))){
        Survol=FPaysage::CaseLocale(27,44);
        FVector2D E;
        if(PC->ProjectWorldLocationToScreen(Position({79.,65.})+FVector(0,0,220),E))Souris=E/K;
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("Berger19")) && Jeu.Moutons.Num()){
        Survol=Jeu.Moutons[0];
        if(PC->ProjectWorldLocationToScreen(Position({double(Survol%Colonnes),double(Survol/Colonnes)})+FVector(0,0,108),Souris))Souris/=K;
    }
    const bool MurVise=Jeu.MurIntact(Survol);
    const bool Hostile=MurVise || Jeu.Pions.ContainsByPredicate([&](const FPion& P){
        return P.Camp && !P.Allie && P.PV>0 && P.CaseIndex==Survol && !Masque(P);
    });
    if(!Pause && !Aide && Pose<0 && Survol>=0 && Hostile && Sel.ContainsByPredicate([&](int I){
        return Jeu.Pions.IsValidIndex(I) && !Jeu.Pions[I].Batiment && (!MurVise || !Jeu.Pions[I].Ouvrier);
    })){
        float X=Souris.X+25,Y=Souris.Y-23;
        Rond(X,Y,23,Nuit);Rond(X,Y,20,FLinearColor(.47f,.032f,.012f));
        Trait(X-10,Y+11,X+11,Y-11,Blanc,5);
        Trait(X-11,Y+1,X,Y+12,OrFin,4);
        Trait(X-12,Y+13,X-6,Y+7,OrFin,4);
        Trait(X-2,Y+3,X+12,Y-12,Ivoire,2);
        if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_ATTAQUE case=%d"),Survol);
    }
    if(!Pause && !Aide && !Cadre && !GlisseCarte && !Hostile && Pose<0 && Jeu.Restant(Survol)>0 && Genre(Survol)>=0
        && !(Palette.bIsValid && Palette.IsInsideOrOn(Souris)) && !(MiniVisible && (Jeu.Siege?Souris.X<332:Souris.X>L-290) && Souris.Y>H-260)
        && Sel.ContainsByPredicate([&](int I){return Jeu.Pions.IsValidIndex(I) && Jeu.Pions[I].Ouvrier;})){
        // Laisser le pointeur sur la cible, déporter le pictogramme vers l’extérieur.
        const float X=Souris.X+(Souris.X>L-46?-30:30),Y=Souris.Y+(Souris.Y<50?29:-29);
        Rond(X,Y,11,OrFin);Rond(X,Y,10,Nuit);Icone(Genre(Survol),X,Y,.56f);
        if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_CURSEUR %d"),Genre(Survol));
    }
    if(!Info.IsEmpty())
    {
        float Y=82;
        float Largeur,Hauteur;
        GetTextSize(Info,Largeur,Hauteur,GEngine->GetLargeFont(),.9f);
        float W=FMath::Min(862.f,Largeur+32);
        if(!Catalogue && !Ordres.Num())Y=82;
        float X=Y==82?(L-W)*.5:244;
        if(Jeu.Siege){W=FMath::Min(W,float(L-1050.f));X=(L-W)*.5f;}
        Rect(X,Y,W,32,Jeu.Siege?Nuit:Fond);Txt(X+14,Y+6,Info,OrFin,.88f,W-24);
    }
    if(Aide)
    {
        Panneau(16,90,625,243);
        Txt(32,294,TEXT("Double clic • Même type à 12 cases    Ctrl + chiffre • Groupe    2 appuis • Vue"),Blanc,.85f);
        Txt(32,106,Jeu.Siege?TEXT("Ouvrez une brèche puis détruisez le palais au sud-est de la coupole."):Jeu.Marches?TEXT("Majorité militaire par secteur central = 1 pt/s. Égalité prolongée."):TEXT("Détruire la halle adverse à l’est. Protéger la vôtre."),OrFin);
        Txt(32,146,TEXT("Rouge : vivres     Vert : bois     Jaune : or     Blanc : pierre"),Blanc,.9f);
        Txt(32,183,TEXT("ZQSD ou flèches • Maj accélère • Molette pour zoomer"),Blanc,.9f);
        Txt(32,220,Sites.Num()?TEXT("F3 Interface • F4 Angle • F5 Sites • F6 Rives • F7 Front • F8 Port • F9 Son"):TEXT("F4 Angle • F5 Sauvegarder • H revient à la cité"),Blanc,.9f);
        Txt(32,257,TEXT("M Carte    B Ordres    F Villageois    G Armée    Tab Vitesse"),Turquoise,.9f);
    }
    if(Aide)
    {
        const auto Guide=Jeu.Conseil();
        Panneau(16,298,600,181);
        Txt(32,311,Jeu.Age<4?TEXT("PROCHAIN ÂGE"):TEXT("OBJECTIF IMPÉRIAL"),Turquoise,.86f,165);
        Txt(211,307,Guide.Objectif,OrFin,1.15f,260);
        if(Guide.Disponible)Bouton(Guide.Action,480,304,124,34,Guide.Action==12?TEXT("Placer"):TEXT("Lancer"));
        for(int i=0;i<4;++i)
        {
            const float X=34+143*i;
            int Prix=Guide.Prix[i];
            Icone(i,X+9,363);
            Txt(X+29,351,Prix?FString::Printf(TEXT("%d / %d"),Jeu.Stock[i],Prix):TEXT("—"),Blanc,.94f,100);
            Rect(X,384,126,4,Filet);
            if(Prix)Rect(X,384,126.f*FMath::Min(Jeu.Stock[i],Prix)/Prix,4,Turquoise);
        }
        Txt(32,398,Guide.Etat,Guide.Disponible?Turquoise:OrFin,.95f,566);
        Txt(32,435,Guide.Priorite,Blanc,.94f,566);
    }
    if(Pause||Jeu.Fin>=0)
    {
        Boutons.Reset();Rect(0,0,L,H,FLinearColor(.003f,.011f,.013f,.78f));
        float X=L/2-228,Y=H/2-125;
        Txt(X,Y,Jeu.Fin==0?TEXT("VICTOIRE"):Jeu.Fin==1?TEXT("DÉFAITE"):TEXT("PAUSE"),OrFin,2);
        if(Jeu.Fin>=0)Txt(X,Y+62,Jeu.Alerte,Blanc,1,450);
        if(Jeu.Fin<0){
            Y=H/2-236;
            Panneau(X-24,Y-22,504,522);
            Txt(X,Y,TEXT("Pause   ·   Options"),OrFin,1.65f);
            Bouton(104,X,Y+54,456,42,TEXT("Reprendre   [Espace]"));
            Bouton(807,X,Y+107,221,42,Silence?TEXT("Son   ·   coupé"):TEXT("Son   ·   activé"));
            Bouton(108,X+235,Y+107,221,42,MiniVisible?TEXT("Minicarte   ·   oui"):TEXT("Minicarte   ·   non"));
            Bouton(805,X,Y+160,221,42,Classement38?TEXT("Joueurs   ·   visibles"):TEXT("Joueurs   ·   masqués"));
            Bouton(806,X+235,Y+160,221,42,AvisActifs38?TEXT("Alertes   ·   oui"):TEXT("Alertes   ·   non"));
            Bouton(809,X,Y+213,221,42,Bords38?TEXT("Défilement aux bords   ·   oui"):TEXT("Défilement aux bords   ·   non"));
            Bouton(105,X+235,Y+213,221,42,FString::Printf(TEXT("Vitesse   × %g"),Vitesse));
            if(!Jeu.Siege){
                Bouton(828,X,Y+266,456,36,Villages39?TEXT("Villages adverses   ·   visibles"):TEXT("Villages adverses   ·   brouillard de guerre"));
                Bouton(814,X,Y+307,456,36,TEXT("Sauvegarder et reprendre   [F5]"));
            }
            Bouton(103,X,Y+347,456,48,TEXT("Retour à l’accueil"));
            Bouton(107,X,Y+409,456,48,TEXT("Quitter le jeu"));
            return;
        }
        Bouton(103,X,Y+132,456,48,TEXT("Retour au choix de la partie"));
        Bouton(107,X,Y+192,456,48,TEXT("Quitter"));
    }
}
