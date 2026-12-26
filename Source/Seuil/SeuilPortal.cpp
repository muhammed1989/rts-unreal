#include "SeuilPortal.h"
#include "Paysage.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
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
namespace {
bool SauvegardePresente(){
    return IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("SaveGames/Escarmouche.sav")));
}
FString Metropole(const FPeupleEmpire& P){
    if(P.Nom.Contains(TEXT("Ottoman")))return TEXT("Edirne");
    if(P.Nom.StartsWith(TEXT("Fran")))return TEXT("Paris");
    if(P.Nom.StartsWith(TEXT("Germ")))return TEXT("Aix-la-Chapelle");
    if(P.Nom.StartsWith(TEXT("Angl")))return TEXT("Londres");
    if(P.Nom.StartsWith(TEXT("Byz")))return TEXT("Constantinople");
    if(P.Nom.StartsWith(TEXT("Mong")))return TEXT("Karakorum");
    if(P.Nom.StartsWith(TEXT("Ayy")))return TEXT("Le Caire");
    if(P.Nom.StartsWith(TEXT("Vén")))return TEXT("Venise");
    return P.Nom;
}
}
bool FSeuilPortal::Opposition() const{
    for(int I=1;I<FMath::Min(8,Solo.Joueurs);++I)if(Solo.Equipes[I]!=Solo.Equipes[0])return true;
    return false;
}
// Miniature du coeur de la carte, lue une fois à chaque changement de terrain.
void FSeuilPortal::LireCarte(int32 Map){
    Apercu=Map;
    ReliefCarte.Reset();
    if(FPaysage::ApercuHistorique(Map,ReliefCarte,FPaysage::Istanbul(Map) && Solo.Taille==3))return;
    const FString Root=FPaths::ProjectContentDir()/TEXT("Vallees");
    TArray<FString> Atlas,Rows;
    if(Map<0 || !FFileHelper::LoadFileToStringArray(Atlas,*(Root/TEXT("Atlas.csv"))) || !Atlas.IsValidIndex(Map+1))return;
    FString File,Rest;
    if(!Atlas[Map+1].Split(TEXT(","),&File,&Rest) || FPaths::GetCleanFilename(File)!=File ||
       !FFileHelper::LoadFileToStringArray(Rows,*(Root/File)))return;
    ReliefCarte.Init(0,56*42);
    for(int I=1;I<Rows.Num();++I){
        TArray<FString> Fields;
        if(Rows[I].ParseIntoArray(Fields,TEXT(","),false)!=4)continue;
        const int X=FCString::Atoi(*Fields[0]),Y=FCString::Atoi(*Fields[1]),Type=FCString::Atoi(*Fields[2]),Z=FCString::Atoi(*Fields[3]);
        if(X<0 || X>=112 || Y<0 || Y>=84)continue;
        uint8& Cell=ReliefCarte[X/2+56*(Y/2)];
        if(Type==1 || Type==3)Cell=1;
        else if(Cell!=1 && (Type==2 || Type==4))Cell=Type;
        else if(Cell==0 && Z>470)Cell=3;
    }
}

namespace {
struct FListeSalon {
    int X=834,Y=234,W=390,N=0;
    FListeSalon(int Id,int Nations,int Maps){
        if(Id==93){X=550;Y=96;W=232;N=7;}
        if(Id==97)N=Maps;
        if(Id>=100 && Id<=104){
            Y=302+(Id-100)*56;
            N=Id==104?2:Id==101?4:Id==100?4:3;
        }
        if(Id>=200){
            const int Col=(Id-200)/10;
            X=Col==0?200:Col==1?462:596;
            W=Col==0?286:Col==1?128:186;
            Y=176+(Id%10)*48;
            N=Col==0?Nations+int(Id!=200):8;
        }
        Y=FMath::Max(26,Y+46+N*35<689?Y+46:Y-4-N*35);
    }
};
}
int FSeuilPortal::Valeur(int Id,int Civ,int Map) const{
    if(Id==93)return Solo.Joueurs-2;
    if(Id==97)return Map;
    if(Id==100)return Solo.Taille;
    if(Id==101)return Solo.Plafond/50-1;
    if(Id==102)return Solo.Difficulte;
    if(Id==103)return Solo.Vitesse;
    if(Id==104)return Marches?0:1;
    if(Id==200)return Civ;
    if(Id>=201 && Id<208)return Solo.Peuples[Id-200]+1;
    if(Id>=210 && Id<218)return Solo.Equipes[Id-210]-1;
    if(Id>=220 && Id<228)return Solo.Couleurs[Id-220];
    return 0;
}
void FSeuilPortal::Appliquer(int Id,int ValeurChoisie,int& Civ,int& Map){
    if(Id==93)Solo.Joueurs=ValeurChoisie+2;
    else if(Id==97){
        if(Map!=ValeurChoisie && FPaysage::Istanbul(ValeurChoisie))Solo.Taille=3;
        Map=ValeurChoisie;
    }
    else if(Id==100){Solo.Taille=ValeurChoisie;Apercu=-1;}
    else if(Id==101)Solo.Plafond=50*(1+ValeurChoisie);
    else if(Id==102)Solo.Difficulte=ValeurChoisie;
    else if(Id==103)Solo.Vitesse=ValeurChoisie;
    else if(Id==104)Marches=ValeurChoisie==0;
    else if(Id==200)Civ=ValeurChoisie;
    else if(Id>=201 && Id<208)Solo.Peuples[Id-200]=ValeurChoisie-1;
    else if(Id>=210 && Id<218)Solo.Equipes[Id-210]=ValeurChoisie+1;
    else if(Id>=220 && Id<228){
        for(int I=0;I<8;++I)if(Solo.Couleurs[I]==ValeurChoisie){
            Swap(Solo.Couleurs[I],Solo.Couleurs[Id-220]);break;
        }
    }
}

int32 FSeuilPortal::Hit(FVector2D P,int32 Nations,int32 Maps) const
{
    auto In=[&](int X,int Y,int W,int D){return P.X>=X&&P.X<X+W&&P.Y>=Y&&P.Y<Y+D;};
    if(Screen==Page::Home || Screen==Page::SoloMenu){
        for(int I=0;I<4;I++)if(In(73,316+58*I,386,52))return I;
        if(Screen==Page::SoloMenu)
            for(int I=0;I<3;++I)if(In(474,316+58*I,328,52))return 5+I;
        return -1;
    }
    if(Screen==Page::Exit){
        if(In(390,379,230,54))return 90;
        if(In(660,379,230,54))return 91;
        return -1;
    }
    if(Screen==Page::Setup && Choix>=0){
        const FListeSalon Menu(Choix,Nations,Maps);
        for(int I=0;I<Menu.N;++I)if(In(Menu.X,Menu.Y+35*I,Menu.W,35))return 300+I;
        return 399;
    }
    if(In(48,622,166,52))return 90;
    if(Screen==Page::Villes){
        for(int I=0;I<Nations;++I)if(In(55+325*(I%2),158+90*(I/2),313,80))return 10+I;
        if(In(876,616,348,62))return 89;
    }
    if(Screen==Page::Setup){
        if(In(550,96,232,42))return 93;
        for(int I=0;I<FMath::Min(8,Solo.Joueurs);++I){
            if(In(200,176+I*48,256,42))return 200+I;
            if(In(462,176+I*48,128,42))return 210+I;
            if(In(596,176+I*48,186,42))return 220+I;
        }
        if(In(54,570,260,36))return 98;
        if(Maps && In(834,234,390,44))return 97;
        for(int I=0;I<5;++I)if(In(834,302+I*56,390,48))return 100+I;
        if(In(876,616,348,62))return 91;
    }
    if(Screen==Page::Campagne && In(690,463,278,60))return 120;
    if(Screen==Page::Sauvegarde && In(690,463,278,60))return 121;
    if(Screen==Page::Options){
        for(int I=0;I<3;I++)if(In(358+192*I,302,176,58))return 70+I;
        if(In(358,398,560,56))return 73;
        if(In(358,468,560,56))return 74;
        if(In(358,556,58,50))return 75;
        if(In(860,556,58,50))return 76;
        if(In(421,556,434,50))return 77;
    }
    return -1;
}

int32 FSeuilPortal::Input(APlayerController* PC,FVector2D Mouse,float L,float H,int32& Civ,int32& Map,int32 Nations,int32 Maps)
{
    auto Key=[&](FKey T){return PC->WasInputKeyJustPressed(T);};
    int Id=Key(EKeys::LeftMouseButton)?Hit(LocalPortal(Mouse,L,H),Nations,Maps):-1;
    if(Key(EKeys::Escape)||Key(EKeys::RightMouseButton))Id=Screen==Page::Home?3:90;
    if(Key(EKeys::F4))Id=Screen==Page::Home?2:90;
    const int V=int(Key(EKeys::Down))-int(Key(EKeys::Up));
    const int U=int(Key(EKeys::Right))-int(Key(EKeys::Left));
    if(Screen==Page::Home)Focus=(Focus+4+V)%4;
    if(Screen==Page::SoloMenu)SousMenu=(SousMenu+3+V)%3;
    if(Screen==Page::Villes && Nations)Civ=(Civ+2*Nations+U+2*V)%Nations;
    if(Screen==Page::Setup && Choix>=0){
        const FListeSalon Menu(Choix,Nations,Maps);
        if(Menu.N<=0 || Id==90 || Id==399){Choix=-1;return 0;}
        const float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        const int Pas=V+int(Wheel<0)-int(Wheel>0);
        if(Pas)Curseur=FMath::Clamp(Curseur+Pas,0,Menu.N-1);
        if(Key(EKeys::Enter)||Key(EKeys::SpaceBar))Id=300+Curseur;
        if(Id>=300 && Id<300+Menu.N){
            Appliquer(Choix,Id-300,Civ,Map);
            Choix=-1;
        }
        return 0;
    }
    if(Screen==Page::Setup && Maps){
        if(V)Appliquer(97,(Map+Maps+V)%Maps,Civ,Map);
        Solo.Joueurs=FMath::Clamp(Solo.Joueurs+U,2,8);
        if(Key(EKeys::T))Id=104;
    }
    if(Key(EKeys::Enter)||Key(EKeys::SpaceBar)){
        switch(Screen){
        case Page::Home:Id=Focus;break;
        case Page::SoloMenu:Id=5+SousMenu;break;
        case Page::Campagne:Id=120;break;
        case Page::Sauvegarde:Id=121;break;
        case Page::Villes:Id=89;break;
        case Page::Setup:case Page::Exit:Id=91;break;
        default:Id=90;break;
        }
    }
    if(Id==90){
        if(Screen==Page::Setup)Screen=Page::Villes;
        else if(Screen==Page::Credits)Screen=Page::Options;
        else if(Screen==Page::Campagne || Screen==Page::Villes || Screen==Page::Sauvegarde)UnJoueur();
        else Screen=Page::Home;
    }
    else if(Id>=0 && Id<4){
        Focus=Id;
        Screen=Id==0?Page::SoloMenu:Id==1?Page::Reseau:Id==2?Page::Options:Page::Exit;
    }
    else if(Id>=5 && Id<=7){
        SousMenu=Id-5;
        Screen=Id==5?Page::Campagne:Id==6?Page::Villes:Page::Sauvegarde;
    }
    else if(Id==89 && Nations && Maps)Preparer();
    else if(Id==91){
        if(Screen==Page::Exit)return 107;
        if(Screen==Page::Setup && Opposition() && Nations && Maps)return 100;
    }
    else if(Id==120 && Screen==Page::Campagne)return 120;
    else if(Id==121 && Screen==Page::Sauvegarde && SauvegardePresente())return 121;
    else if(Id==98){for(int I=0;I<8;++I)Solo.Equipes[I]=I+1;}
    else if(Id==93 || Id==97 || (Id>=100 && Id<=104) || (Id>=200 && Id<=227)){
        Choix=Id;
        Curseur=Valeur(Id,Civ,Map);
    }
    else if(Id==74)Screen=Page::Credits;
    else if(Id>=75 && Id<=77 && Screen==Page::Options)
        Style48=Id==77?0:(Style48+(Id==75?25:1))%26;
    else if(Id>=70&&Id<=73){
        if(auto* Settings=UGameUserSettings::GetGameUserSettings()){
            if(Id==73)Settings->SetFullscreenMode(Settings->GetFullscreenMode()==EWindowMode::Windowed?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            else Settings->SetOverallScalabilityLevel(Id-69);
            Settings->ApplySettings(false);
        }
    }
    else if(Id>=10 && Id<10+Nations)Civ=Id-10;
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
    if(Screen==Page::Home || Screen==Page::SoloMenu){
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
        const TCHAR* Labels[]={TEXT("Un joueur"),TEXT("Multijoueur"),TEXT("Options"),TEXT("Quitter")};
        const TCHAR* Sous[]={TEXT("Campagne"),TEXT("Escarmouche"),TEXT("Partie enregistrée")};
        auto Ligne=[&](int Id,int A,int B,int W,const TCHAR* Nom,bool Actif){
            const bool Survole=Hover==Id || Actif;
            Box(A,B,W,52,Survole?Teal:Deep);
            Box(A,B+51,W,1,Survole?Gold:FLinearColor(.29f,.19f,.08f));
            if(Survole)Star(A+25,B+26,9);
            Text(A+48,B+10,Nom,21,Survole?Gold:Ivory,true);
        };
        for(int I=0;I<4;++I)Ligne(I,73,316+58*I,386,Labels[I],Focus==I);
        if(Screen==Page::SoloMenu){
            Box(462,341,12,1,Gold);
            for(int I=0;I<3;++I)Ligne(5+I,474,316+58*I,328,Sous[I],SousMenu==I);
        }
        Text(77,653,TEXT("↑ ↓    Naviguer        Entrée    Choisir        Échap    Retour"),14,Muted);
        if(!Error.IsEmpty())Text(75,601,Error,15,Gold);
        return;
    }
    Hud->DrawRect(FLinearColor(.002f,.009f,.014f,Screen==Page::Setup?.96f:.64f),0,0,L*K,H*K);
    auto Button=[&](int Id,float A,float B,float W,float D,const FString& Name,bool Active=false){
        Box(A,B,W,D,Active?Gold:(Id==Hover?Teal:Deep));
        Box(A,B,W,1,Gold);Box(A,B+D-1,W,1,Gold);
        Text(A+18,B+D/2-13,Name,19,Active?Deep:Ivory,true);
    };
    if(Screen!=Page::Exit)Button(90,48,622,166,52,TEXT("Retour"));
    if(Screen==Page::Villes){
        Box(38,42,1204,527,Deep);Box(38,42,1204,2,Gold);
        Text(55,59,TEXT("Métropoles"),39,Ivory,true);
        Text(55,124,TEXT("I    CIVILISATION"),15,Gold);
        Text(740,124,TEXT("II    ATOUTS"),15,Gold);
        for(int I=0;I<Peoples.Num();++I){
            const float A=55+325*(I%2),B=158+90*(I/2);
            const auto& P=Peoples[I];
            const FString Ville=Metropole(P);
            Box(A,B,313,80,Civ==I?Teal:Hover==10+I?FLinearColor(.033f,.066f,.077f):FLinearColor(.009f,.023f,.031f));
            Box(A,B+79,313,1,Civ==I?Gold:FLinearColor(.16f,.12f,.067f));
            const int Index=P.Nom.Contains(TEXT("Ottoman"))?1:P.Nom.StartsWith(TEXT("Fran"))?0:P.Nom.StartsWith(TEXT("Germ"))?3:-1;
            if(Index>=0 && Badges.IsValid()){
                Hud->DrawTexture(Badges.Get(),X+(A+14)*S,Y+(B+12)*S,48*S,56*S,(66+Index%3*501.f)/Badges->GetSizeX(),(9+Index/3*516.f)/Badges->GetSizeY(),400.f/Badges->GetSizeX(),478.f/Badges->GetSizeY());
            }else{
                const FLinearColor Fond=FMath::Lerp(Deep,FLinearColor::FromSRGBColor(FColor::FromHex(P.Couleur)),.51f);
                for(int J=0;J<17;++J){
                    const float R=22.f-.073f*J*J;
                    Box(A+38-R,B+44+J*1.35f,2*R,1.6f,Gold);
                    if(R>4)Box(A+40-R,B+44+J*1.35f,2*R-4,1.6f,Fond);
                }
                Box(A+16,B+14,44,30,Gold);Box(A+18,B+16,40,28,Fond);
                Text(A+28,B+19,Ville.Left(1),26,Ivory,true);
            }
            Text(A+74,B+12,Ville,19,Ivory,true);
            Text(A+74,B+44,P.Nom,16,Gold);
        }
        if(Peoples.IsValidIndex(Civ)){
            const auto& P=Peoples[Civ];
            Box(740,160,4,78,FLinearColor::FromSRGBColor(FColor::FromHex(P.Couleur)));
            Text(758,160,Metropole(P),27,Ivory,true);
            Text(758,206,P.Bonus,16,Muted);
            if(!P.Faiblesse.IsEmpty())Text(758,235,TEXT("Point faible · ")+P.Faiblesse,15,Ivory);
            Text(740,277,TEXT("UNITÉ DISTINCTIVE"),13,Gold);
            Text(740,302,FName::NameToDisplayString(P.Speciale.ToString(),false),20,Ivory,true);
            Text(740,373,TEXT("CONSEIL D’OUVERTURE"),13,Gold);
            const TCHAR* Conseil[]={TEXT("Protégez les mines avec votre infanterie."),TEXT("Réservez une voie libre à vos cavaliers."),
                TEXT("Verrouillez les gués avant de vous étendre."),TEXT("Gardez vos tireurs derrière la première ligne."),
                TEXT("Fortifiez les accès à votre centre."),TEXT("Envoyez un éclaireur repérer les flancs."),
                TEXT("Sécurisez une seconde source de nourriture."),TEXT("Surveillez les routes qui mènent à vos réserves.")};
            if(Civ<8)Text(740,402,Conseil[Civ],17,Ivory);
        }
        Text(55,528,TEXT("Choisissez une métropole pour définir votre civilisation et ses atouts."),16,Muted);
        Button(89,876,616,348,62,TEXT("Préparer la partie"),true);
        return;
    }
    if(Screen==Page::Setup){
        Text(54,22,TEXT("Escarmouche"),38,Ivory,true);
        Text(585,43,TEXT("UN JOUEUR    /    SALON"),14,Gold);
        Box(54,80,1170,1,Gold);
        Text(54,104,TEXT("Joueurs et alliances"),22,Gold,true);
        Box(550,96,232,42,Hover==93?Teal:FLinearColor(.014f,.035f,.043f));
        Text(564,106,FString::Printf(TEXT("%d joueurs"),Solo.Joueurs),17,Ivory);
        for(int J=0;J<5;++J)Box(757+J,115+J,10-2*J,1.3f,Gold);
        Text(62,149,TEXT("JOUEUR"),13,Muted);
        Text(214,149,TEXT("EMPIRE"),13,Muted);
        Text(476,149,TEXT("ÉQUIPE"),13,Muted);
        Text(609,149,TEXT("COULEUR"),13,Muted);
        const TCHAR* Noms[]={TEXT("Turquoise"),TEXT("Rouge"),TEXT("Bleu"),TEXT("Jaune"),TEXT("Vert"),TEXT("Violet"),TEXT("Orange"),TEXT("Rose")};
        const FColor Teintes[]={{9,171,166},{215,53,43},{51,118,241},{249,203,45},{80,182,62},{146,77,222},{244,124,39},{239,104,181}};
        auto Champ=[&](int Id,float A,float B,float W,const FString& Nom){
            Box(A,B,W,42,Hover==Id?Teal:FLinearColor(.014f,.035f,.043f));
            Text(A+14,B+10,Nom,17,Ivory);
            for(int J=0;J<5;++J)Box(A+W-25+J,B+19+J,10-2*J,1.3f,Gold);
        };
        for(int I=0;I<8;++I){
            const float B=176+48*I;
            if(I>=Solo.Joueurs){
                Box(54,B,728,42,FLinearColor(.009f,.021f,.026f,.8f));
                Text(70,B+11,FString::Printf(TEXT("%02d      Place fermée"),I+1),14,Muted);
                continue;
            }
            const int C=FMath::Clamp(Solo.Couleurs[I],0,7),P=I?Solo.Peuples[I]:Civ;
            const auto Couleur=FLinearColor::FromSRGBColor(Teintes[C]);
            Box(54,B,4,42,Couleur);
            Text(70,B+10,FString::Printf(TEXT("%02d    %s"),I+1,I?TEXT("IA"):TEXT("Vous")),17,I?Ivory:Gold);
            Champ(200+I,200,B,256,Peoples.IsValidIndex(P)?Peoples[P].Nom:FString(TEXT("Automatique")));
            Champ(210+I,462,B,128,FString::Printf(TEXT("%d"),Solo.Equipes[I]));
            Champ(220+I,596,B,186,FString(TEXT("       "))+Noms[C]);
            Box(608,B+11,19,19,Couleur);
        }
        Text(62,578,TEXT("Chacun pour soi"),16,Hover==98?Ivory:Gold,true);
        Text(270,578,TEXT("Même numéro d’équipe = alliés"),16,Muted);
        Box(805,99,1,496,FLinearColor(.16f,.12f,.067f));
        if(Apercu!=Map)LireCarte(Map);
        if(ReliefCarte.Num()==56*42){
            const FLinearColor Tons[]={FLinearColor(.32f,.32f,.133f),FLinearColor(.035f,.18f,.255f),FLinearColor(.25f,.176f,.104f),FLinearColor(.45f,.37f,.166f),FLinearColor(.057f,.139f,.061f)};
            Box(833,98,172,130,Gold);
            for(int J=0;J<42;++J)for(int I=0;I<56;){
                const int Debut=I;
                const uint8 Type=ReliefCarte[J*56+I];
                while(I<56 && ReliefCarte[J*56+I]==Type)++I;
                Box(835+3*Debut,100+J*3,(I-Debut)*3+.3f,3.3f,Tons[Type]);
            }
        }
        Text(1027,114,TEXT("Territoire"),19,Gold,true);
        Text(1027,155,TEXT("↑ ↓   Changer de carte"),15,Ivory);
        Text(1027,186,FPaysage::Istanbul(Map)?TEXT("Bosphore et Corne d’or"):Map>=7?TEXT("Atlas historique"):TEXT("Aperçu central"),14,Muted);
        Champ(97,834,234,390,Maps.IsValidIndex(Map)?Maps[Map]:FString(TEXT("Aucune carte")));
        const TCHAR* Niveaux[]={TEXT("Facile"),TEXT("Normale"),TEXT("Difficile")};
        const TCHAR* Vitesses[]={TEXT("Lente  × 0,5"),TEXT("Normale  × 1"),TEXT("Rapide  × 2")};
        auto Regle=[&](int I,const TCHAR* Nom,FString Valeur){
            float B=302+I*56;
            Champ(100+I,834,B,390,TEXT(""));
            Text(848,B+11,Nom,16,Muted);
            Text(1015,B+10,Valeur,17,Ivory);
        };
        auto FormatCarte=[](int Taille)->FString{
            const TCHAR* Formats[]={TEXT("Grande  224 × 168"),TEXT("Moyenne  192 × 144"),TEXT("Petite  160 × 120"),TEXT("Immense  320 × 240")};
            return Formats[FMath::Clamp(Taille,0,3)];
        };
        Regle(0,TEXT("Terrain"),FormatCarte(Solo.Taille));
        Regle(1,TEXT("Population max."),FString::FromInt(Solo.Plafond));
        Regle(2,TEXT("Difficulté IA"),Niveaux[FMath::Clamp(Solo.Difficulte,0,2)]);
        Regle(3,TEXT("Vitesse"),Vitesses[FMath::Clamp(Solo.Vitesse,0,2)]);
        Regle(4,TEXT("Victoire"),Marches?TEXT("Marches · 15 min"):TEXT("Conquête libre"));
        Text(250,637,!Opposition()?FString(TEXT("Choisissez au moins une équipe adverse.")):!Error.IsEmpty()?Error:
             FString(Marches?TEXT("Tenez le centre ou détruisez les halles adverses."):TEXT("Détruisez les halles adverses sans limite de temps.")),16,Gold);
        Button(91,876,616,348,62,TEXT("Lancer la partie"),Opposition());
        if(Choix>=0){
            const FListeSalon Menu(Choix,Peoples.Num(),Maps.Num());
            const int Actuel=Valeur(Choix,Civ,Map);
            Box(Menu.X-5,Menu.Y-4,Menu.W+10,Menu.N*35+12,FLinearColor(.001f,.002f,.005f,.76f));
            Box(Menu.X-2,Menu.Y-2,Menu.W+4,Menu.N*35+4,Gold);
            for(int I=0;I<Menu.N;++I){
                const int B=Menu.Y+35*I;
                FString Nom;
                if(Choix==93)Nom=FString::Printf(TEXT("%d joueurs"),I+2);
                else if(Choix==97)Nom=Maps[I];
                else if(Choix==100)Nom=FormatCarte(I);
                else if(Choix==101)Nom=FString::FromInt(50*(I+1));
                else if(Choix==102)Nom=Niveaux[I];
                else if(Choix==103)Nom=Vitesses[I];
                else if(Choix==104)Nom=I?TEXT("Conquête libre"):TEXT("Marches · 15 min");
                else if(Choix>=220)Nom=Noms[I];
                else if(Choix>=210)Nom=FString::Printf(TEXT("Équipe %d"),I+1);
                else {
                    const int P=I-int(Choix!=200);
                    Nom=Peoples.IsValidIndex(P)?Peoples[P].Nom+TEXT("  ·  ")+Metropole(Peoples[P]):FString(TEXT("Automatique"));
                }
                const bool Vise=Hover==300+I || (Hover==399 && Curseur==I);
                Box(Menu.X,B,Menu.W,35,Vise?Teal:FLinearColor(.005f,.018f,.024f));
                if(I==Actuel)Box(Menu.X,B,4,35,Gold);
                if(Choix>=220)Box(Menu.X+12,B+9,17,17,FLinearColor::FromSRGBColor(Teintes[I]));
                Text(Menu.X+(Choix>=220?40:13),B+7,Nom,16,I==Actuel?Gold:Ivory);
            }
        }
        return;
    }
    const int HauteurPanneau48=Screen==Page::Options?484:402;
    Box(269,154,742,HauteurPanneau48,Deep);Box(269,154,742,1,Gold);Box(269,153+HauteurPanneau48,742,1,Gold);
    if(Screen==Page::Reseau){
        Text(318,209,TEXT("Multijoueur"),34,Gold,true);
        Text(318,306,TEXT("Le jeu en réseau n’est pas encore disponible."),20,Ivory);
        Text(318,360,TEXT("En escarmouche, jouez avec ou contre sept IA au maximum."),17,Muted);
    }else if(Screen==Page::Sauvegarde){
        const bool Existe=SauvegardePresente();
        Text(318,209,TEXT("Partie enregistrée"),32,Gold,true);
        Text(318,306,Existe?TEXT("Dernière escarmouche enregistrée"):TEXT("Aucune escarmouche enregistrée."),20,Ivory);
        Text(318,360,TEXT("F5 en partie enregistre votre escarmouche."),17,Muted);
        if(Existe)Button(121,690,463,278,60,TEXT("Reprendre"),true);
        if(!Error.IsEmpty())Text(318,414,Error,15,Gold);
    }else if(Screen==Page::Campagne){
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
        const TCHAR* Profiles[]={TEXT("Moyen"),TEXT("Élevé"),TEXT("Épique")};
        auto* Settings=UGameUserSettings::GetGameUserSettings();
        for(int I=0;I<3;I++)Button(70+I,358+192*I,302,176,58,Profiles[I],Settings&&Settings->GetOverallScalabilityLevel()==I+1);
        Button(73,358,398,560,56,TEXT("Plein écran / Fenêtre"));
        Button(74,358,468,560,56,TEXT("Crédits"));
        static const TArray<FString> Noms48=[](){
            TArray<FString> L;
            FFileHelper::LoadFileToStringArray(L,*(FPaths::ProjectContentDir()/TEXT("Osmanli/Styles48/Styles.txt")));
            L.Insert(TEXT("Selon la civilisation"),0);
            return L;
        }();
        Text(358,528,TEXT("Architecture du joueur en escarmouche"),16,Gold);
        Button(75,358,556,58,50,TEXT("‹"));
        Button(76,860,556,58,50,TEXT("›"));
        Button(77,421,556,434,50,Noms48.IsValidIndex(Style48)?Noms48[Style48]:Noms48[0],Style48>0);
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
