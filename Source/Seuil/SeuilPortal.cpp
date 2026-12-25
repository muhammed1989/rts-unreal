#include "SeuilPortal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "ImageUtils.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/GameUserSettings.h"

namespace {
FString PortalFile(const TCHAR* Name){return FPaths::ProjectContentDir()/TEXT("Portail")/Name;}
FVector2D LocalPortal(FVector2D P,float L,float H){return (P-FVector2D(L,H)*.5f)*.8f+FVector2D(640,360);}
}
int32 FSeuilPortal::Hit(FVector2D P,int32 Nations,int32 Maps) const
{
    auto In=[&](int X,int Y,int W,int D){return P.X>=X&&P.X<X+W&&P.Y>=Y&&P.Y<Y+D;};
    if(Screen==Page::Home){
        for(int I=0;I<5;I++)if(In(73,307+54*I,386,50))return I;
    }else if(Screen==Page::Exit){
        if(In(390,379,230,54))return 90;
        if(In(660,379,230,54))return 91;
    }else{
        if(In(48,622,166,52))return 90;
        if(Screen==Page::Setup){
            for(int I=0;I<Nations;I++)if(In(55,161+81*I,330,74))return 10+I;
            for(int I=0;I<Maps;I++)if(In(844,158+45*I,380,42))return 40+I;
            if(In(55,547,350,48))return 92;
            for(int I=0;I<4;++I)if(In(55+380*(I%2),429+55*(I/2),365,48))return 93+I;
            if(In(844,540,380,48))return 97;
            if(In(876,616,348,62))return 91;
        }
        if(Screen==Page::Campagne && In(690,463,278,60))return 120;
        if(Screen==Page::Options){
            for(int I=0;I<3;I++)if(In(358+192*I,302,176,58))return 70+I;
            if(In(358,398,560,56))return 73;
        }
    }
    return -1;
}

int32 FSeuilPortal::Input(APlayerController* PC,FVector2D Mouse,float L,float H,int32& Civ,int32& Map,int32 Nations,int32 Maps)
{
    auto Key=[&](FKey T){return PC->WasInputKeyJustPressed(T);};
    int Id=Key(EKeys::LeftMouseButton)?Hit(LocalPortal(Mouse,L,H),Nations,Maps):-1;
    if(Key(EKeys::Escape)||Key(EKeys::RightMouseButton))Id=Screen==Page::Home?4:90;
    if(Key(EKeys::F4))Id=Screen==Page::Home?2:90;
    int V=int(Key(EKeys::Down))-int(Key(EKeys::Up));
    int U=int(Key(EKeys::Right))-int(Key(EKeys::Left));
    if(Screen==Page::Home)Focus=(Focus+5+V)%5;
    if(Screen==Page::Setup&&Nations&&Maps){
        Civ=(Civ+Nations+U)%Nations;
        Map=(Map+Maps+V)%Maps;
    }
    if(Key(EKeys::Enter)||Key(EKeys::SpaceBar)){
        if(Screen==Page::Home)Id=Focus;
        else if(Screen==Page::Campagne)Id=120;
        else Id=(Screen==Page::Setup||Screen==Page::Exit)?91:90;
    }
    if(Id==92 || (Screen==Page::Setup && Key(EKeys::T)))Marches=!Marches;
    else if(Id==93)Solo.Allie=!Solo.Allie;
    else if(Id==94)Solo.Renfort=!Solo.Renfort;
    else if(Id==95)Solo.Plafond=Solo.Plafond%200+50;
    else if(Id==96)Solo.Taille=(Solo.Taille+1)%3;
    else if(Id==97)Solo.Rival=Solo.Rival+1>=Nations?-1:Solo.Rival+1;
    else if(Id==90)Screen=Page::Home;
    else if(Id==91)return Screen==Page::Exit?107:100;
    else if(Id==120 && Screen==Page::Campagne)return 120;
    else if(Id>=0&&Id<5){
        Focus=Id;
        Screen=Id==0?Page::Setup:Id==1?Page::Campagne:Id==2?Page::Options:Id==3?Page::Credits:Page::Exit;
    }
    else if(Id>=70&&Id<=73){
        if(auto* Settings=UGameUserSettings::GetGameUserSettings()){
            if(Id==73)Settings->SetFullscreenMode(Settings->GetFullscreenMode()==EWindowMode::Windowed?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            else {Settings->SetOverallScalabilityLevel(Id-69);Settings->SetResolutionScaleValueEx(100.f);}
            Settings->ApplySettings(false);
        }
    }
    else if(Id>=40)Map=Id-40;
    else if(Id>=10)Civ=Id-10;
    return 0;
}

void FSeuilPortal::Draw(AHUD* Hud,UCanvas* Canvas,FVector2D Mouse,float L,float H,float K,const TArray<FPeupleEmpire>& Peoples,const TArray<FString>& Maps,int32 Civ,int32 Map,const FString& Error)
{
    if(!Loaded){
        Loaded=true;
        Background.Reset(FImageUtils::ImportFileAsTexture2D(PortalFile(TEXT("estuaire.png"))));
        Badges.Reset(FImageUtils::ImportFileAsTexture2D(PortalFile(TEXT("armoiries.png"))));
    }
    const float S=K*1.25f,X=L*K*.5f-640*S,Y=H*K*.5f-360*S;
    const FLinearColor Gold=FLinearColor::FromSRGBColor(FColor(233,190,120)),Ivory=FLinearColor::FromSRGBColor(FColor(255,241,210));
    const FLinearColor Deep(.003f,.011f,.016f,.96f),Teal(.008f,.085f,.085f,.92f),Muted(.51f,.61f,.59f);
    int Hover=Hit(LocalPortal(Mouse,L,H),Peoples.Num(),Maps.Num());
    auto Box=[&](float A,float B,float W,float D,FLinearColor C){Hud->DrawRect(C,X+A*S,Y+B*S,W*S,D*S);};
    static const TStrongObjectPtr<UFont> Cinzel([](){
        auto* Font=NewObject<UFont>();
        Font->FontCacheType=EFontCacheType::Runtime;
        Font->GetMutableInternalCompositeFont()=FCompositeFont(FName("Regular"),PortalFile(TEXT("Cinzel.ttf")),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        return Font;
    }());
    auto Text=[&](float A,float B,const FString& Str,float Size,FLinearColor C,bool Title=false){
        const FSlateFontInfo Font=Title?FSlateFontInfo(Cinzel.Get(),Size*S*.75f):FSlateFontInfo(GEngine->GetLargeFont(),Size*S*.75f);
        FCanvasTextItem Item(FVector2D(X+A*S,Y+B*S),FText::FromString(Str),Font,C);
        Canvas->DrawItem(Item);
    };
    Hud->DrawRect(Deep,0,0,L*K,H*K);
    if(Background.IsValid()){
        float W=Background->GetSizeX(),D=Background->GetSizeY(),Scale=FMath::Max(L*K/W,H*K/D);
        Hud->DrawTexture(Background.Get(),(L*K-W*Scale)/2,(H*K-D*Scale)/2,W*Scale,D*Scale,0,0,1,1);
    }
    if(Screen==Page::Home){
        for(int I=0;I<256;I++){
            float T=I/255.f;
            Hud->DrawRect(FLinearColor(.001f,.006f,.011f,.89f*(1-FMath::SmoothStep(.08f,.63f,T))),FMath::RoundToFloat(I*L*K/256),0,FMath::RoundToFloat((I+1)*L*K/256)-FMath::RoundToFloat(I*L*K/256),H*K);
        }
        auto Star=[&](float A,float B,float R){
            for(int J=0;J<8;J++){
                double T=J*PI/4;
                float D=R*(J%2?.48f:1.f);
                Hud->DrawLine(X+A*S,Y+B*S,X+(A+D*FMath::Cos(T))*S,Y+(B+D*FMath::Sin(T))*S,Gold,1.4*S);
            }
        };
        Box(115,92,111,1,Gold);Box(298,92,111,1,Gold);Star(262,92,26);
        for(int I=0;I<48;I++){
            double T=I*PI/24,U=T+PI/24;
            Hud->DrawLine(X+(262+18*FMath::Cos(T))*S,Y+(92+18*FMath::Sin(T))*S,X+(262+18*FMath::Cos(U))*S,Y+(92+18*FMath::Sin(U))*S,Gold,S*.65f);
        }
        Text(89,119,TEXT("LES ROYAUMES"),48,Ivory,true);
        Text(89,159,TEXT("DU SEUIL"),77,Gold,true);
        const TCHAR* Labels[]={TEXT("Partie libre"),TEXT("Campagne"),TEXT("Options"),TEXT("Crédits"),TEXT("Quitter")};
        for(int I=0;I<5;I++){
            float B=307+I*54;
            const bool Actif=Focus==I;
            if(Actif || Hover==I)Box(73,B,386,50,Teal);
            if(Actif){Star(100,B+25,11);Star(432,B+25,5);}
            Text(129,B+10,Labels[I],22,Actif||Hover==I?Gold:Ivory,true);
        }
        Text(77,653,TEXT("↑ ↓    Naviguer        Entrée    Choisir"),14,Muted);
        if(!Error.IsEmpty())Text(75,601,Error,15,Gold);
        return;
    }
    Hud->DrawRect(FLinearColor(.002f,.009f,.014f,Screen==Page::Setup?.96f:.64f),0,0,L*K,H*K);
    auto Button=[&](int Id,float A,float B,float W,float D,const FString& Name,bool Active=false){
        Box(A,B,W,D,Active?Gold:(Id==Hover?Teal:Deep));
        Box(A,B,W,1,Gold);Box(A,B+D-1,W,1,Gold);
        Text(A+18,B+D/2-13,Name,19,Active?Deep:Ivory,true);
    };
    if(Screen!=Page::Exit)Button(90,48,622,166,52,TEXT("Accueil"));
    if(Screen==Page::Setup){
        Text(55,40,TEXT("Partie libre"),39,Ivory,true);
        Text(55,124,TEXT("I    CIVILISATION"),15,Gold);
        Text(428,124,TEXT("II    ATOUTS"),15,Gold);
        Text(844,124,TEXT("III    TERRAIN"),15,Gold);
        for(int I=0;I<Peoples.Num();I++){
            float B=161+81*I;
            if(Civ==I||Hover==10+I)Box(55,B,330,74,Teal);
            Box(55,B+73,330,1,Gold);
            int Index=Peoples[I].Nom.Contains(TEXT("Ottoman"))?1:Peoples[I].Nom.StartsWith(TEXT("Fran"))?0:3;
            if(Badges.IsValid())Hud->DrawTexture(Badges.Get(),X+69*S,Y+(B+9)*S,48*S,56*S,(66+Index%3*501.f)/Badges->GetSizeX(),(9+Index/3*516.f)/Badges->GetSizeY(),400.f/Badges->GetSizeX(),478.f/Badges->GetSizeY());
            Text(129,B+24,Peoples[I].Nom,20,Ivory);
        }
        if(Peoples.IsValidIndex(Civ)){
            const auto& P=Peoples[Civ];
            const auto Accent=FLinearColor::FromSRGBColor(FColor::FromHex(P.Couleur));
            const bool Mines=P.BonusOr>0, Raid=P.BonusCavalerie>0;
            const FString Style=Mines?TEXT("Or et infanterie"):Raid?TEXT("Cavalerie mobile"):TEXT("Défense des passages");
            Box(428,169,4,62,Accent);
            Text(446,166,Style,22,Ivory,true);
            Text(446,202,P.Bonus,16,Muted);
            Text(446,228,Mines?TEXT("Risque • mines exposées aux raids"):Raid?TEXT("Risque • charges bloquées aux gués"):TEXT("Risque • forts contournés par le flanc"),14,Gold);
            Text(428,260,TEXT("UNITÉ DISTINCTIVE"),13,Gold);
            Text(428,283,FName::NameToDisplayString(P.Speciale.ToString(),false),20,Ivory,true);
            Text(428,337,TEXT("MONUMENT"),13,Gold);
            Text(428,360,FName::NameToDisplayString(P.Monument.ToString(),false),20,Ivory,true);

        }
        Button(93,55,429,365,48,Solo.Allie?TEXT("Allié IA   + 1"):TEXT("Allié IA   ·   Aucun"),Solo.Allie);
        Button(94,435,429,365,48,Solo.Renfort?TEXT("Adversaires IA   × 2"):TEXT("Adversaire IA   × 1"),Solo.Renfort);
        Button(95,55,484,365,48,FString::Printf(TEXT("Population max.   %d"),Solo.Plafond));
        Button(96,435,484,365,48,FString::Printf(TEXT("Terrain   %d × %d"),224-2*Solo.MargeX(),168-2*Solo.MargeY()));
        for(int I=0;I<Maps.Num();I++){
            const FString Nom=Maps[I]==TEXT("Istanbul")?TEXT("Détroits du Bosphore"):Maps[I];
            Button(40+I,844,158+45*I,380,42,Nom,I==Map);
        }
        Text(850,493,FString::Printf(TEXT("%d contre %d"),1+int(Solo.Allie),1+int(Solo.Renfort)),24,Gold,true);
        Button(97,844,540,380,48,FString(TEXT("Rival   ·   "))+(Peoples.IsValidIndex(Solo.Rival)?Peoples[Solo.Rival].Nom:FString(TEXT("Automatique"))));
        Text(250,637,TEXT("← →   Peuple         ↑ ↓   Carte         Entrée   Jouer"),16,Muted);
        Button(92,55,547,350,48,Marches?TEXT("Marches · 15 min   [T]"):TEXT("Conquête · libre   [T]"),Marches);
        Text(423,551,Marches?TEXT("Tenez le tiers central avec vos troupes."):TEXT("Sans limite de temps."),16,Ivory);
        Text(423,575,Marches?TEXT("Ou détruisez les halles adverses."):TEXT("Détruisez les halles adverses."),16,Muted);
        Text(55,598,Error,15,Gold);
        Button(91,876,616,348,62,TEXT("Lancer la partie"),true);
        return;
    }
    Box(269,154,742,402,Deep);Box(269,154,742,1,Gold);Box(269,555,742,1,Gold);
    if(Screen==Page::Campagne){
        Text(318,198,TEXT("Campagne"),20,Gold,true);
        Text(318,241,TEXT("Constantinople 1453"),43,Ivory,true);
        Text(319,309,TEXT("Ottomans"),21,Gold,true);
        Text(319,360,TEXT("Ouvrez une brèche dans les remparts."),20,Ivory);
        Text(319,393,TEXT("Détruisez le palais avant 15 minutes."),20,Ivory);
        Text(319,478,TEXT("Entrée pour jouer"),15,Muted);
        Button(120,690,463,278,60,TEXT("Lancer le siège"),true);
        if(!Error.IsEmpty())Text(318,522,Error,14,Gold);
    }else if(Screen==Page::Options){
        Text(358,200,TEXT("Options graphiques"),32,Gold,true);
        const TCHAR* Profiles[]={TEXT("Bas"),TEXT("Moyen"),TEXT("Élevé")};
        auto* Settings=UGameUserSettings::GetGameUserSettings();
        for(int I=0;I<3;I++)Button(70+I,358+192*I,302,176,58,Profiles[I],Settings&&Settings->GetOverallScalabilityLevel()==I+1);
        Button(73,358,398,560,56,TEXT("Plein écran / Fenêtre"));
    }else if(Screen==Page::Credits){
        Text(344,219,TEXT("Les Royaumes du Seuil"),32,Gold,true);
        Text(344,310,TEXT("Moteur     ·     Unreal Engine 5.9"),18,Ivory);
        Text(344,363,TEXT("Illustration et blasons     ·     OpenAI ImageGen"),18,Ivory);
        Text(344,416,TEXT("Cinzel     ·     The Cinzel Project Authors     ·     SIL OFL 1.1"),17,Muted);
    }else{
        Text(390,249,TEXT("Quitter le jeu ?"),32,Gold,true);
        Button(90,390,379,230,54,TEXT("Annuler"));Button(91,660,379,230,54,TEXT("Quitter"),true);
    }
}
