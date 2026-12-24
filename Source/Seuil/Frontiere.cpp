#include "Frontiere.h"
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

const FLinearColor Fond(.006f,.026f,.032f,.95f), Turquoise(.11f,.79f,.68f), OrFin(.92f,.61f,.21f), Blanc(.97f,.93f,.8f), Rouge(1,.23f,.12f);
const FLinearColor Couleurs[]={FLinearColor(.15f,.23f,.11f),FLinearColor(.02f,.23f,.36f),FLinearColor(.27f,.22f,.21f),FLinearColor(.33f,.56f,.58f),FLinearColor(.02f,.085f,.03f),Rouge,OrFin,Blanc};
const FKey Chiffres[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
}

AFrontMode::AFrontMode(){DefaultPawnClass=nullptr; HUDClass=AFrontHUD::StaticClass();}
void AFrontMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    if(!MapName.Contains(TEXT("Frontiere"))) HUDClass=ASeuilHUD::StaticClass();
}
void AFrontHUD::BeginPlay()
{
    Super::BeginPlay();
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
    if(Test || Charge) Action(100);
}
void AFrontHUD::Cadrer()
{
    Centre.X=FMath::Clamp(Centre.X,Zoom*.91f,18900.-Zoom*.91f);
    Centre.Y=FMath::Clamp(Centre.Y,Zoom*.72f,14100.-Zoom*.72f);
    Vue->SetActorLocationAndRotation(Centre+FVector(0,Zoom*.78f,Zoom),FRotator(-52.05,-90,0));
}
void AFrontHUD::Demarrer()
{
    Partie=Paysage.Creer(GetWorld(),Carte) && Paysage.BasesConnectees() && Jeu.Init(Civ,Paysage.Sol,Paysage.Hauteur);
    if(!Partie){Rapport=TEXT("Échec du chargement des données"); UE_LOG(LogTemp,Error,TEXT("RTS_INIT_FAIL"));return;}
    if(Test)
    {
        const bool Ok=FEmpire::Tester();
        if(FParse::Param(FCommandLine::Get(),TEXT("Serie")))
        {
            for(int32 I=0;I<Peuples.Num();++I)
            {
                FEmpire S;
                if(!S.Init(I,Paysage.Sol,Paysage.Hauteur)){UE_LOG(LogTemp,Error,TEXT("RTS_INIT_FAIL"));continue;}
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
        FEmpire Essai=Jeu;
        int32 T=0;
        bool Festival=false;
        for(;T<6500 && Essai.Fin<0;++T)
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
        if(FParse::Param(FCommandLine::Get(),TEXT("VueGue"))){Centre=FVector(9600,7200,0); Zoom=9800; Cadrer();}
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
                P.Pos=FVector2D(3+I%20*.77f,21+I/20*.82f);
                Jeu.Pions.Add(P);
            }
        }
        Centre.X=3600; Zoom=7500; Cadrer();
    }
    PhotoSeule=FParse::Param(FCommandLine::Get(),TEXT("SansHUD"));
    int32 Avance=0;
    FParse::Value(FCommandLine::Get(),TEXT("Avance="),Avance);
    for(int32 I=0;I<Avance && Jeu.Fin<0;++I) Jeu.Pas(true);
    if(FParse::Param(FCommandLine::Get(),TEXT("Bourg")))
    {
        Vue->SetActorLocationAndRotation(FVector(3710,9600,2240),FRotator(-39,-112,0));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("Rive")))
    {
        Vue->SetActorLocationAndRotation(FVector(11400,11100,4070),FRotator(-42,-114,0));
    }
    Actualiser(1);
}
FVector AFrontHUD::Position(const FVector2D& P) const
{
    int32 I=FMath::Clamp(FMath::RoundToInt(P.Y),0,47)*64+FMath::Clamp(FMath::RoundToInt(P.X),0,63);
    return FVector(P*300.,Paysage.Hauteur[I]);
}
void AFrontHUD::Actualiser(float Delta)
{
    while(Corps.Num()<Jeu.Pions.Num())
    {
        const FPion& P=Jeu.Pions[Corps.Num()];
        FString Nom=P.Modele;
        const int32 Style=P.Camp?(Civ+1)%Peuples.Num():Civ;
        bool Siege=Nom=="Hall";
        const auto& StyleData=Identites[Style];
        if(Siege) Nom=StyleData.Centre;
        if(Nom=="RoyalKeep") Nom="Barracks";
        if(Nom=="ImperialPalace") Nom="Hall";
        if(Nom=="Guard" && !P.Camp) Nom=StyleData.Garde;
        if(Nom=="Guard" && P.Camp==1) Nom="GuardC";
        auto& Mesh=Modeles.FindOrAdd(Nom);
        const bool Humain=Nom.StartsWith("Guard") || Nom=="Worker";
        if(!Humain && !Mesh)
        {
            const FString Path=FString::Printf(TEXT("/Game/SeuilU2/Modeles/%s/%s/StaticMeshes/%s.%s"),*Nom,*Nom,*Nom,*Nom);
            Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Mesh) UE_LOG(LogTemp,Error,TEXT("RTS_MESH %s"),*Nom);
        }
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
        auto* M=A->GetStaticMeshComponent();
        M->SetMobility(EComponentMobility::Movable);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetStaticMesh(Mesh);
        auto& Rig=Silhouettes.AddDefaulted_GetRef();
        if(Humain)
        {
            const FString Cle=Nom=="Worker"?TEXT("Artisan"):TEXT("Fantassin");
            const FString Chemin=FString::Printf(TEXT("/Game/SeuilU2/Armatures/%s/SkeletalMeshes/%s.%s"),*Cle,*Cle,*Cle);
            if(auto* Asset=LoadObject<USkeletalMesh>(nullptr,*Chemin))
            {
                auto* B=NewObject<UPoseableMeshComponent>(A);
                B->SetupAttachment(M);
                B->SetCanEverAffectNavigation(false);
                B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                B->SetSkinnedAssetAndUpdate(Asset);
                B->SetBoundsScale(1.25f);
                B->RegisterComponent();
                Rig.Lier(B,Asset);
                auto* Tissu=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Armatures/M_Habit.M_Habit"));
                if(auto* Mat=B->CreateDynamicMaterialInstance(0,Tissu))
                {
                    const FLinearColor Livrees[]={{.018f,.38f,.43f},{.06f,.19f,.8f},{.65f,.34f,.03f}};
                    Mat->SetVectorParameterValue(TEXT("Livree"),P.Camp?FLinearColor(.73f,.045f,.022f):Livrees[Style%3]);
                }
            }
            else UE_LOG(LogTemp,Error,TEXT("RTS_NO_SKIN %s"),*Chemin);
        }
        const double Scale=P.Modele=="RoyalKeep"?1.38:P.Modele=="ImperialPalace"?.78:Siege ? StyleData.Echelle : P.Batiment?(Nom=="Keep"?.37:Nom=="Hall"?.58:.62f):1.16;
        A->SetActorScale3D(FVector(Scale));
        A->SetActorRotation(FRotator(0,P.Batiment?0:P.Camp?68:-68,0));
        if(Siege || P.Modele=="RoyalKeep" || P.Modele=="ImperialPalace")
        {
            for(int32 Cote:{-1,1})
            {
                auto* Aile=NewObject<UStaticMeshComponent>(A);
                Aile->SetupAttachment(M);
                Aile->SetMobility(EComponentMobility::Movable);
                Aile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                const FString Annexe=StyleData.Aile;
                const FString Cle=FString::Printf(TEXT("/Game/SeuilU2/Modeles/%s/%s/StaticMeshes/%s.%s"),*Annexe,*Annexe,*Annexe,*Annexe);
                Aile->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Cle));
                Aile->SetRelativeLocation(FVector(Cote*505./Scale,-80./Scale,15./Scale));
                Aile->SetRelativeScale3D(FVector(.46/Scale));
                Aile->SetRelativeRotation(FRotator(0,Cote*22,0));
                Aile->RegisterComponent();
            }
        }
        if(Siege || P.Modele=="RoyalKeep" || P.Modele=="ImperialPalace")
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
        auto& Cycle=Cycles.AddDefaulted_GetRef();
        Cycle.X=Corps.Num()*1.97;
        if(!Humain && !P.Batiment && Nom!="Cannon")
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
        Corps.Add(A); Affiches.Add(Position(P.Pos));
    }
    // Les unités empruntant exactement la même route se répartissent en rangs.
    TMap<FIntPoint,int32> Rangs;
    for(int32 I=0;I<Corps.Num();++I)
    {
        auto& P=Jeu.Pions[I]; auto* A=Corps[I];
        if(P.PV<=0){if(!A->IsHidden()){A->SetActorHiddenInGame(true);if(Silhouettes[I].Peau)Silhouettes[I].Peau->SetComponentTickEnabled(false);}continue;}
        FVector But=Position(P.Pos);
        if(P.Batiment && P.Modele!="Bazaar") But.Z-=P.Modele=="Hall"&&Civ==2?62:33;
        if(Charge && I>=Corps.Num()-160) But.X+=105*FMath::Sin(Image*.045+I*.2f);
        if(!P.Batiment)
        {
            FIntPoint Cle(FMath::RoundToInt(But.X/36.),FMath::RoundToInt(But.Y/36.));
            const int32 Rang=Rangs.FindOrAdd(Cle)++;
            if(Rang>0)
            {
                static const FIntPoint Places[]={{1,0},{-1,0},{0,1},{1,1},{-1,1},{0,-1},{1,-1},{-1,-1}};
                const auto Place=Places[(Rang-1)%8];
                const double Pas=101.*(1+(Rang-1)/8);
                But+=FVector(Place.X*Pas,Place.Y*Pas,0);
            }
            But.Z=Paysage.AltitudeVisuelle(FVector2D(But)/300.);
        }
        FVector V=But-Affiches[I];
        const FVector Avant=Affiches[I];
        Affiches[I]=FMath::VInterpTo(Avant,But,Delta,8);
        if(!P.Batiment)
        {
            const bool Bouge=V.Size2D()>8;
            bool Outil=P.Ouvrier && P.Ressource>=0 && !P.Retour && !P.Chemin.IsValidIndex(P.Prochain);
            FVector Cap=V;
            if(!Bouge && Outil)Cap=Position(FVector2D(P.Ressource%64,P.Ressource/64))-But;
            if(!Bouge && Jeu.Pions.IsValidIndex(P.Cible))Cap=Position(Jeu.Pions[P.Cible].Pos)-But;
            if(Cap.Size2D()>8) A->SetActorRotation(FMath::RInterpTo(A->GetActorRotation(),FRotator(0,Cap.Rotation().Yaw-90,0),Delta,11));
            auto& C=Cycles[I];
            const double Parcours=(Affiches[I]-Avant).Size2D();
            // En bataille dense, échelonner les mises à jour de la pose sur deux trames.
            const bool Differer=Corps.Num()>85 && ((I+Image)%2==1);
            C.X+=Parcours*(P.Modele=="Rider"?.027:.044)+Delta*Vitesse*(Bouge?0:Outil?5.4:2.1);
            C.Y=FMath::FInterpTo(C.Y,Bouge?1.:0.,Delta,14.);
            C.Z=FMath::FInterpTo(C.Z,Outil?1.:0.,Delta,9.);
            const float Attaque=!P.Ouvrier && P.Horloge>0 ? FMath::Clamp((P.Horloge-3)*.33f,0.f,1.f):0.f;
            if(P.Modele=="Cannon") Affiches[I]-=A->GetActorRightVector()*Attaque*14;
            auto* M=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
            if(Corps.Num()>85 && M->CastShadow) M->SetCastShadow(false);
            auto& Rig=Silhouettes[I];
            if(Rig.Peau)
            {
                if(Corps.Num()>85 && Rig.Peau->CastShadow)Rig.Peau->SetCastShadow(false);
                if(!Differer)Rig.Animer(C,Attaque,P.Modele=="Worker",Delta*(Corps.Num()>85?2:1));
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
        }
        A->SetActorLocation(Affiches[I]);
    }
}
int32 AFrontHUD::Viser() const
{
    FVector R,D;
    if(!GetOwningPlayerController()->DeprojectMousePositionToWorld(R,D)||D.Z>=0) return -1;
    double Z=0;
    int32 I=-1;
    for(int32 J=0;J<3;++J)
    {
        FVector P=R+D*((Z-R.Z)/D.Z);
        int32 X=FMath::RoundToInt(P.X/300), Y=FMath::RoundToInt(P.Y/300);
        if(X<0||Y<0||X>=64||Y>=48) return -1;
        I=X+Y*64; Z=Paysage.Hauteur[I];
    }
    return I;
}

void AFrontHUD::Action(int32 Id)
{
    if(Id==100){Demarrer();return;}
    if(Id==101){Civ=(Civ+1)%Peuples.Num();return;}
    if(Id==102){Carte=(Carte+1)%Cartes.Num();return;}
    if(Id==103){UGameplayStatics::OpenLevel(this,TEXT("/Game/SeuilU2/Frontiere"));return;}
    if(Id==104){Pause=!Pause;return;}
    if(Id==105){Vitesse=Vitesse>=4?.5:Vitesse*2;return;}
    if(Id==106){Aide=!Aide;return;}
    if(Id==107){GetOwningPlayerController()->ConsoleCommand(TEXT("quit"));return;}
    if(Pause||Jeu.Fin!=-1) return;
    if(Id==4||Id==5||Id==6||Id==7||Id==12){Pose=Id;return;}
    Pose=-1;
    Jeu.Commander(Id,24*64+9);
}
void AFrontHUD::Entree(float Delta)
{
    auto* PC=GetOwningPlayerController();
    auto Touche=[PC](FKey T){return PC->WasInputKeyJustPressed(T);};
    float X=0,Y=0;
    PC->GetMousePosition(X,Y);
    Souris=FVector2D(X/K,Y/K);
    if(Touche(EKeys::LeftMouseButton))
        for(const auto& B:Boutons) if(B.Key.IsInsideOrOn(Souris)){Action(B.Value);return;}
    if(!Partie)
    {
        if(Touche(EKeys::Left)||Touche(EKeys::Right)) Action(101);
        if(Touche(EKeys::Up)||Touche(EKeys::Down)) Action(102);
        if(Touche(EKeys::Enter)) Action(100);
        return;
    }
    if(Jeu.Fin!=-1){if(Touche(EKeys::Enter)) Action(103);return;}
    if(Touche(EKeys::SpaceBar)) Action(104);
    if(Touche(EKeys::Tab)) Action(105);
    if(Touche(EKeys::Escape)){if(Pose>=0) Pose=-1; else Action(104);}
    if(Pause)return;
    const FVector D(PC->IsInputKeyDown(EKeys::Right)-PC->IsInputKeyDown(EKeys::Left),
                    PC->IsInputKeyDown(EKeys::Down)-PC->IsInputKeyDown(EKeys::Up),0);
    Centre+=D*Zoom*.82*Delta;
    Zoom=FMath::Clamp(Zoom*(1-PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis)*.12f),2100.,10500.);
    if(Touche(EKeys::Home)) Centre=FVector(2700,7200,0);
    Cadrer();
    Sel.RemoveAll([&](int32 I){return Jeu.Pions[I].PV<=0;});
    for(int32 I=0;I<10;++I) if(Touche(Chiffres[I]))
    {
        if(PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl)) Groupes[I]=Sel;
        else Sel=Groupes[I];
    }
    if(Touche(EKeys::F)||Touche(EKeys::G))
    {
        Sel.Reset();
        for(int32 I=0;I<Jeu.Pions.Num();++I)
        {
            auto& P=Jeu.Pions[I];
            if(P.PV>0&&!P.Camp&&!P.Batiment&&P.Ouvrier==Touche(EKeys::F)) Sel.Add(I);
        }
    }
    Survol=Viser();
    bool Mini=Souris.X>=20 && Souris.X<276 && Souris.Y>=H-212 && Souris.Y<H-20;
    if(Mini) Survol=int32((Souris.X-20)/4)+64*int32((Souris.Y-H+212)/4);
    if(Touche(EKeys::RightMouseButton))
    {
        if(Pose>=0)Pose=-1;
        else if(Survol>=0)Jeu.Ordre(Sel,Survol);
    }
    if(Touche(EKeys::LeftMouseButton))
    {
        if(Mini) {Centre=FVector(Survol%64*300,Survol/64*300,0); Cadrer();}
        else if(Pose>=0 && Survol>=0){Jeu.Commander(Pose,Survol);Pose=-1;}
        else {Origine=Souris;Cadre=true;}
    }
    if(Cadre && PC->WasInputKeyJustReleased(EKeys::LeftMouseButton))
    {
        Cadre=false;
        FBox2D R(ForceInit); R+=Souris;R+=Origine;
        Sel.Reset();
        double Min=62;
        const bool Glisse=(Souris-Origine).Size()>9;
        for(int32 I=0;I<Corps.Num();++I)
        {
            auto& P=Jeu.Pions[I];
            if(P.PV<=0 || P.Camp)continue;
            FVector2D E;
            if(!PC->ProjectWorldLocationToScreen(Affiches[I]+FVector(0,0,P.Batiment?250:85),E))continue;
            E/=K;
            if(Glisse){if(!P.Batiment && R.IsInsideOrOn(E))Sel.Add(I);}
            else if((Souris-E).Size()<Min){Min=(Souris-E).Size();Sel={I};}
        }
    }
}
void AFrontHUD::Tick(float Delta)
{
    Super::Tick(Delta);
    ++Image;
    if(!Test&&!Charge && !Peuples.IsEmpty() && !Cartes.IsEmpty())Entree(Delta);
    if(Partie&&!Pause && Jeu.Fin<0)
    {
        if(!Charge)
        {
            Reste+=FMath::Min(.25f,Delta)*Vitesse;
            while(Reste>=.2 && Jeu.Fin<0){Jeu.Pas(Test);Reste-=.2;}
        }
        Actualiser(Delta);
    }
    if(Test && Affiches.Num()>1 && FParse::Param(FCommandLine::Get(),TEXT("Suivi")))
    {
        int32 Index=1;
        FParse::Value(FCommandLine::Get(),TEXT("Pion="),Index);
        const FVector C=Affiches[Affiches.IsValidIndex(Index)?Index:1];
        Vue->SetActorLocationAndRotation(C+FVector(495,755,446),FRotator(-22,-123,0));
    }
    if(Test && FParse::Param(FCommandLine::Get(),TEXT("SuiviGarde")))
    {
        for(int i=Corps.Num()-1;i>=0;--i)
        {
            const auto& P=Jeu.Pions[i];
            if(!P.Camp && P.PV>0 && P.Modele.StartsWith("Guard"))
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
        if(!Photo.IsEmpty() && (Image==85 || (Image>=94 && Image<=148 && (Image-94)%3==0 && FParse::Param(FCommandLine::Get(),TEXT("SeriePas")))))
    {
        const FString Cliche=Image==85?Photo:Photo.Replace(TEXT(".png"),*FString::Printf(TEXT("-%03d.png"),Image));
        FScreenshotRequest::RequestScreenshot(Cliche,true,false);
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
    Super::DrawHUD();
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
        Rect(X,Y,W,D,On?FLinearColor(.028f,.19f,.175f):FLinearColor(.018f,.062f,.07f,.98f));
        Rect(X,Y,3,D,On?OrFin:Turquoise);
        Txt(X+12,Y+D*.5-10,S,On?Blanc:OrFin,.95f,W-23);
    };
    if(Peuples.IsEmpty()||Cartes.IsEmpty()){Txt(100,100,TEXT("Données de campagne indisponibles"),Rouge);return;}
    if(!Partie)
    {
        Rect(0,0,L,H,Fond);
        float X=L/2-330,Y=H/2-270;
        for(int32 I=0;I<40;++I)
        {
            double Angle=I*UE_TWO_PI/40.;
            double Rayon=I%5?275:335;
            for(float C:{X-335,X+995})
                DrawLine(C*K,(Y+255)*K,(C+Rayon*FMath::Cos(Angle))*K,(Y+255+Rayon*FMath::Sin(Angle))*K,FLinearColor(.025f,.15f,.14f,.55f),K);
        }
        Rect(X,Y,660,2,OrFin);
        Txt(X,Y+30,TEXT("LES ROYAUMES DU SEUIL"),OrFin,2,660);
        Txt(X,Y+103,TEXT("ESCARMOUCHE     /     1 CONTRE 1     /     ADVERSAIRE IA"),Turquoise,.9f);
        Txt(X,Y+179,TEXT("Civilisation     ·     flèches gauche et droite"),Blanc);
        Bouton(101,X,Y+214,660,55,Peuples[Civ]);
        Txt(X,Y+272,Identites[Civ].Bonus,Turquoise,.81f);
        Txt(X,Y+300,TEXT("Champ de bataille     ·     flèches haut et bas"),Blanc);
        Bouton(102,X,Y+329,660,55,Cartes[Carte]);
        Bouton(100,X,Y+449,484,60,TEXT("Entrée     •     Déployer la cité"));
        Bouton(107,X+504,Y+449,156,60,TEXT("Quitter"));
        Txt(X,Y+525,Rapport,Rouge);
        return;
    }
    auto* PC=GetOwningPlayerController();
    for(int32 I=0;I<Corps.Num();++I)
    {
        const auto& P=Jeu.Pions[I];if(P.PV<=0)continue;
        FVector2D E;
        if(!PC->ProjectWorldLocationToScreen(Affiches[I]+FVector(0,0,P.Batiment?745:258),E))continue;
        E/=K;
        const bool Choisi=Sel.Contains(I);
        const float W=Choisi||P.PV<P.MaxPV?40:14;
        if(P.Batiment)
        {
            const FLinearColor Identite=P.Camp?Rouge:FLinearColor::FromSRGBColor(FColor::FromHex(Identites[Civ].Couleur));
            Rect(E.X-1,E.Y-39,2,38,OrFin);
            for(int32 J=0;J<19;++J) Rect(E.X+1,E.Y-39+J,25-abs(J-9),1.2f,Identite);
            Txt(E.X+6,E.Y-41,P.Camp?TEXT("•"):Peuples[Civ].Left(1),Blanc,.76f);
        }
        Rect(E.X-W/2-1,E.Y-1,W+2,6,Fond);
        Rect(E.X-W/2,E.Y,W*P.PV/FMath::Max(1,P.MaxPV),4,P.Camp?Rouge:Choisi?Blanc:Turquoise);
        if(Choisi)Rect(E.X-3,E.Y-9,6,6,OrFin);
    }
    if(Cadre)Rect(Origine.X,Origine.Y,Souris.X-Origine.X,Souris.Y-Origine.Y,FLinearColor(.08f,.72f,.67f,.23f));
    Rect(0,0,L,65,Fond);Rect(0,64,L,1,OrFin);
    Txt(20,18,FString::Printf(TEXT("%s   /   Âge %d"),*Peuples[Civ],Jeu.Age),OrFin,1.08f,244);
    const TCHAR* Noms[]={TEXT("Vivres"),TEXT("Bois"),TEXT("Or"),TEXT("Pierre")};
    for(int32 I=0;I<4;++I)Txt(280+I*149,20,FString::Printf(TEXT("%s   %d"),Noms[I],Jeu.Stock[I]),Blanc,1,140);
    Txt(892,20,FString::Printf(TEXT("Population  %d / %d"),Jeu.Pop,Jeu.Limite),Turquoise,1,220);
    Bouton(106,L-420,10,112,43,TEXT("Aide"));Bouton(105,L-300,10,110,43,FString::Printf(TEXT("× %g"),Vitesse));
    Bouton(104,L-182,10,165,43,TEXT("Pause  [Espace]"));
    Rect(12,H-220,272,208,Fond);
    for(int32 I=0;I<Paysage.Sol.Num();++I)Rect(20+I%64*4,H-212+I/64*4,4.2f,4.2f,Couleurs[Paysage.Sol[I]]);
    for(auto& P:Jeu.Pions)if(P.PV>0)Rect(19+P.Pos.X*4,H-213+P.Pos.Y*4,P.Batiment?7:4,P.Batiment?7:4,P.Camp?Rouge:Turquoise);
    Rect(17+Centre.X/75,H-215+Centre.Y/75,6,6,Blanc);
    Rect(296,H-160,L-800,148,Fond);
    FString Nom=Sel.Num()?Jeu.Pions[Sel[0]].Nom:TEXT("Conseil de la cité");
    if(Sel.Num()) Nom+=FString::Printf(TEXT("  %d/%d PV"),Jeu.Pions[Sel[0]].PV,Jeu.Pions[Sel[0]].MaxPV);
    Txt(314,H-147,FString::Printf(TEXT("%s     /     %d sélectionnés"),*Nom,Sel.Num()),Turquoise,1,465);
    Txt(314,H-113,Jeu.FileInfo,Blanc,.94f,L-842);
    Txt(314,H-80,Pose>=0?TEXT("Choisir un emplacement • Clic droit pour annuler"):Jeu.Alerte,OrFin,.95f,L-842);
    Txt(314,H-45,TEXT("[F] Ouvriers    [G] Armée    Clic droit pour donner un ordre    Ctrl + chiffre pour grouper"),Blanc,.78f,L-842);
    Rect(L-490,H-525,478,513,Fond);
    Txt(L-474,H-515,Sel.IsEmpty()?TEXT("DÉVELOPPEMENT"):Jeu.Pions[Sel[0]].Ouvrier?TEXT("CHANTIERS  /  Clic droit sur une ressource"):TEXT("ORDRES  /  Clic droit pour avancer"),Turquoise,.87f,440);
    TArray<int32> Ordres;
    if(Sel.Num())
    {
        const auto& P=Jeu.Pions[Sel[0]];
        if(P.Ouvrier) Ordres={4,5,6,7,12};
        else if(P.Modele=="Hall") Ordres={0,1,3};
        else Ordres={2,8,9,10,11};
    }
    for(int32 I=0;I<Jeu.Actions.Num();++I) Ordres.AddUnique(I);
    for(int32 I=0;I<Ordres.Num();++I)
    {
        const int32 Id=Ordres[I];
        Bouton(Id,L-476,H-484+I*36,450,33,Jeu.Actions[Id]);
        if(Boutons.Last().Key.IsInsideOrOn(Souris))
        {
            Rect(296,H-215,L-800,48,Fond);
            Txt(314,H-201,Jeu.Actions[Id],Blanc,1,L-835);
        }
    }
    if(Aide)
    {
        Rect(16,90,600,202,Fond);
        Txt(32,106,TEXT("Détruire la halle adverse à l’est. Protéger la vôtre."),OrFin);
        Txt(32,146,TEXT("Rouge : vivres     Vert : bois     Jaune : or     Blanc : pierre"),Blanc,.9f);
        Txt(32,183,TEXT("Flèches et molette • Début recentre • Tab change la vitesse"),Blanc,.9f);
        Txt(32,220,TEXT("Traversez aux gués. La montée ralentit les troupes."),Blanc,.9f);
        Txt(32,257,TEXT("La foire accélère temporairement l’économie."),Turquoise,.9f);
    }
    if(Pause||Jeu.Fin>=0)
    {
        Boutons.Reset();Rect(0,0,L,H,FLinearColor(.003f,.011f,.013f,.78f));
        float X=L/2-228,Y=H/2-125;
        Txt(X,Y,Jeu.Fin==0?TEXT("VICTOIRE"):Jeu.Fin==1?TEXT("DÉFAITE"):TEXT("PAUSE"),OrFin,2);
        if(Jeu.Fin<0)Bouton(104,X,Y+72,456,48,TEXT("Reprendre"));
        Bouton(103,X,Y+132,456,48,TEXT("Retour au choix de la partie"));
        Bouton(107,X,Y+192,456,48,TEXT("Quitter"));
    }
}
