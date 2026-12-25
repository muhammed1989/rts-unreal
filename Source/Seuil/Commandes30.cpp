#include "Commandes30.h"
#include "Regles.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"

void UCommandes30::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    Toiles=WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget=Toiles;
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCommandes30::Afficher(const FEmpire& Jeu, const TArray<int32>& Ordres, const FString& Titre,
    const TMap<FString,TObjectPtr<UTexture2D>>& Portraits, float L, float H, float K,
    const FVector2D& Souris, TArray<TPair<FBox2D,int32>>& Boutons, FBox2D& Palette)
{
    if(!Toiles)return;
    if(GetVisibility()!=ESlateVisibility::HitTestInvisible)SetVisibility(ESlateVisibility::HitTestInvisible);
    // Le HUD travaille en 1600 × 900 au minimum. Les positions UMG incluent déjà le DPI.
    constexpr float X=220,Col=82,Row=74;
    const int32 Colonnes=FMath::Clamp(Ordres.Num(),3,7);
    const float W=16+Col*Colonnes,D=Ordres.IsEmpty()?88.f:43+Row*((Ordres.Num()+Colonnes-1)/Colonnes);
    const bool Conseil=Titre==TEXT("Conseil de la cité");
    const float Y=H-D-(Conseil?190.f:62.f);
    const float E=K/FMath::Max(.01f,UWidgetLayoutLibrary::GetViewportScale(this));
    Palette=FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+D));
    const FBox2D Fermer(FVector2D(X+W-44,Y+5),FVector2D(X+W-10,Y+33));
    Boutons.Emplace(Fermer,121);
    auto Zone=[&](int32 J){
        const FVector2D P(X+9+Col*(J%Colonnes),Y+37+Row*(J/Colonnes));
        return FBox2D(P,P+FVector2D(78,70));
    };
    auto Portrait=[&](int32 Id)->UTexture2D*{
        const auto* R=Jeu.Fiche(Id);
        if(!R)return nullptr;
        FString Cle=R->Modele;
        if(Id==8)Cle=TEXT("Janissaire-U28");
        if(Id==21)Cle=TEXT("Cavalier-U28");
        if(Id==0)Cle=TEXT("KonakCivil");
        if(Id==3)Cle=TEXT("Bazaar");
        if(Id==11)Cle=TEXT("GuardC");
        if(Id==14)Cle=TEXT("GalereAmirale");
        if(Id==19)Cle=TEXT("Cannon");
        if(Cle==TEXT("Rider"))Cle=R->Nom;
        if(R->Genre=="Recherche")Cle=R->Requis;
        if(!Portraits.FindRef(Cle))Cle=R->Modele;
        return Portraits.FindRef(Cle).Get();
    };
    int32 Cible=Fermer.IsInsideOrOn(Souris)?-2:INDEX_NONE;
    uint32 Signature=HashCombine(GetTypeHash(L),GetTypeHash(H));
    const bool Test=FParse::Param(FCommandLine::Get(),TEXT("EssaiRTS"));
    for(int32 J=0;J<Ordres.Num();++J)
    {
        const int32 Id=Ordres[J];
        const auto CaseOrdre=Zone(J);
        if(Jeu.Fiche(Id))Boutons.Emplace(CaseOrdre,Id);
        if(CaseOrdre.IsInsideOrOn(Souris) || (Test && (
            (Id==10 && FParse::Param(FCommandLine::Get(),TEXT("Sahi21"))) ||
            (J==1 && FParse::Param(FCommandLine::Get(),TEXT("Apercu"))) ||
            ((Id==8 || Id==21) && FParse::Param(FCommandLine::Get(),TEXT("Portrait28"))))))Cible=Id;
        if(Jeu.Actions.IsValidIndex(Id))Signature=HashCombine(Signature,GetTypeHash(Jeu.Actions[Id]));
        Signature=HashCombine(Signature,PointerHash(Portrait(Id)));
    }
    if(Cible>=0)
        if(const auto* R=Jeu.Fiche(Cible))
        {
            const int32 Prix[]={R->Vivres,R->Bois,R->Or,R->Pierre};
            for(int32 I=0;I<4;++I)Signature=HashCombine(Signature,Jeu.Stock.IsValidIndex(I) && Jeu.Stock[I]<Prix[I]?1u:0u);
        }
    if(Echelle==E && Survol==Cible && Empreinte==Signature && Liste==Ordres &&
        DernierTitre==Titre && DernierAge==Jeu.Age)return;
    Echelle=E;Survol=Cible;Empreinte=Signature;Liste=Ordres;DernierTitre=Titre;DernierAge=Jeu.Age;

    // Réutiliser les widgets, même quand le pointeur passe rapidement de carte en carte.
    int32 NbImages=0,NbTextes=0,Plan=0;
    auto Poser=[&](UWidget* Element,float U,float V,float Large,float Haut){
        UCanvasPanelSlot* Ancrage=CastChecked<UCanvasPanelSlot>(Element->Slot.Get());
        Ancrage->SetPosition(FVector2D(U*E,V*E));
        Ancrage->SetSize(FVector2D(Large*E,Haut*E));
        Ancrage->SetZOrder(Plan++);
        Element->SetVisibility(ESlateVisibility::HitTestInvisible);
    };
    using C=FLinearColor;
    const C Nuit(.005f,.023f,.031f,.98f),Fond(.012f,.049f,.063f),Actif(.019f,.14f,.151f),
        Filet(.09f,.25f,.245f),OrFin(.94f,.65f,.24f),Blanc(.96f,.9f,.73f),
        Vert(.19f,.81f,.72f),Rouge(1.f,.24f,.13f);
    auto Rect=[&](float U,float V,float Large,float Haut,C Couleur,UTexture2D* Texture=nullptr){
        if(!Images30.IsValidIndex(NbImages))
        {
            auto* Nouveau=WidgetTree->ConstructWidget<UImage>();
            Toiles->AddChildToCanvas(Nouveau);
            Images30.Add(Nouveau);
        }
        auto* Im=Images30[NbImages++].Get();
        Im->SetBrushResourceObject(Texture);
        Im->SetColorAndOpacity(Couleur);
        Poser(Im,U,V,Large,Haut);
    };
    auto Texte=[&](float U,float V,float Large,float Haut,const FString& Chaine,C Couleur,
                   int32 Taille,bool Centre=false,bool Retour=false){
        if(!Textes30.IsValidIndex(NbTextes))
        {
            auto* Cadre=WidgetTree->ConstructWidget<UScaleBox>();
            Cadre->SetStretch(EStretch::ScaleToFit);
            Cadre->SetStretchDirection(EStretchDirection::DownOnly);
            Cadre->AddChild(WidgetTree->ConstructWidget<UTextBlock>());
            Toiles->AddChildToCanvas(Cadre);
            Textes30.Add(Cadre);
        }
        auto* Cadre=Textes30[NbTextes++].Get();
        auto* Libelle=CastChecked<UTextBlock>(Cadre->GetContent());
        auto* Alignement=CastChecked<UScaleBoxSlot>(Libelle->Slot.Get());
        Alignement->SetHorizontalAlignment(Centre?HAlign_Center:HAlign_Left);
        Alignement->SetVerticalAlignment(VAlign_Center);
        Libelle->SetText(FText::FromString(Chaine));
        Libelle->SetFont(FCoreStyle::GetDefaultFontStyle(Taille>13?TEXT("Bold"):TEXT("Regular"),
            FMath::Max(8,FMath::RoundToInt(Taille*E))));
        Libelle->SetColorAndOpacity(FSlateColor(Couleur));
        Libelle->SetWrapTextAt(Retour?Large*E:0.f);
        Poser(Cadre,U,V,Large,Haut);
    };
    const TCHAR* Ages[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};
    Rect(X,Y,W,D,Filet);
    Rect(X+1,Y+1,W-2,D-2,Nuit);
    Rect(X+1,Y+1,W-2,3,Vert);
    Texte(X+11,Y+4,W-60,30,Titre,OrFin,13);
    Rect(X+W-44,Y+5,34,28,Cible==-2?Actif:Fond);
    Texte(X+W-44,Y+5,34,28,TEXT("×"),Cible==-2?OrFin:Blanc,17,true);
    for(int32 J=0;J<Ordres.Num();++J)
    {
        const int32 Id=Ordres[J];
        const auto* R=Jeu.Fiche(Id);
        const FVector2D P=Zone(J).Min;
        const float U=float(P.X),V=float(P.Y);
        const bool Choisi=Id==Cible;
        const bool Manque=!R || (Jeu.Actions.IsValidIndex(Id) && Jeu.Actions[Id].Contains(TEXT("manque")));
        Rect(U,V,78,70,Choisi?OrFin:Filet);
        Rect(U+1,V+1,76,68,Choisi?Actif:Fond);
        if(auto* Pic=Portrait(Id))
        {
            const float Rapport=float(Pic->GetSizeX())/FMath::Max(1,Pic->GetSizeY());
            const float Large=FMath::Min(74.f,50.f*Rapport);
            const float Haut=Large/FMath::Max(.01f,Rapport);
            Rect(U+39-Large/2,V+26-Haut/2,Large,Haut,C::White,Pic);
        }
        Rect(U+1,V+51,76,18,Nuit);
        Texte(U+2,V+51,74,18,R?R->Nom:FString(TEXT("Âge maximal")),Choisi?OrFin:Blanc,10,true);
        if(R && (Id==0 || R->Age>Jeu.Age))
        {
            Rect(U+2,V+2,29,21,Nuit);
            Texte(U+2,V+2,29,21,Ages[FMath::Clamp(Id==0?Jeu.Age:R->Age-1,0,3)],Blanc,11,true);
        }
        if(Manque)Rect(U+68,V+4,6,6,Rouge);
    }
    if(Ordres.IsEmpty())
        Texte(X+14,Y+47,W-28,35,TEXT("Clic droit sur le terrain pour rallier"),Vert,12);
    if(Cible>=0)
    {
        constexpr float Large=448,Info=238;
        const float U=FMath::Min(X+W+8,L-Large-12),V=Y+D-Info;
        const auto* R=Jeu.Fiche(Cible);
        const float Haut=R?Info:54.f;
        Rect(U,V,Large,Haut,Filet);
        Rect(U+1,V+1,Large-2,Haut-2,Nuit);
        Rect(U,V,3,Haut,OrFin);
        Texte(U+17,V+8,340,32,R?R->Nom:FString(TEXT("Âge maximal")),OrFin,17);
        if(R)
        {
            Texte(U+363,V+10,69,29,FString::Printf(TEXT("%d s"),(R->Temps+4)/5),Blanc,13,true);
            const bool Batiment=R->Genre==TEXT("Batiment");
            FString Description=R->Description;
            if(Description.IsEmpty())
            {
                if(Cible==8)Description=TEXT("Janissaire de la caserne. Combat au corps à corps.");
                else if(Cible==21)Description=TEXT("Garde lourde à cheval pour tenir la ligne.");
                else if(Cible==0)Description=TEXT("Débloque les techniques et unités de l’âge suivant.");
                else if(Cible==1)Description=TEXT("Récolte les ressources et bâtit votre cité.");
                else if(Cible==3)Description=TEXT("Organise une foire pour stimuler votre économie.");
                else if(Cible==11)Description=TEXT("Renforce les attaques des troupes terrestres.");
                else if(!R->Requis.IsEmpty())Description=FString::Printf(TEXT("Disponible à partir de l’âge %s."),Ages[FMath::Clamp(R->Age-1,0,3)]);
            }
            Texte(U+17,V+43,413,58,Description,Blanc,13,false,true);
            const int32 Prix[]={R->Vivres,R->Bois,R->Or,R->Pierre};
            const TCHAR* Noms[]={TEXT("vivres"),TEXT("bois"),TEXT("or"),TEXT("pierre")};
            int32 Nombre=0;
            for(int32 I=0;I<4;++I)
            {
                if(Prix[I]<=0)continue;
                const float A=U+17+104*Nombre++;
                Rect(A,V+106,100,29,Fond);
                Texte(A+3,V+106,94,29,FString::Printf(TEXT("%d %s"),Prix[I],Noms[I]),
                      Jeu.Stock.IsValidIndex(I) && Jeu.Stock[I]<Prix[I]?Rouge:Blanc,12,true);
            }
            if(!Nombre)Texte(U+17,V+106,200,29,TEXT("Sans coût"),Vert,12);
            FString Stats=FString::Printf(TEXT("Âge %s"),Ages[FMath::Clamp(R->Age-1,0,3)]);
            if(R->PV>0)Stats+=FString::Printf(TEXT("     ·     %d PV"),R->PV);
            if(R->Force>0)Stats+=FString::Printf(TEXT("     ·     Attaque %d"),R->Force);
            Texte(U+17,V+140,414,28,Stats,Blanc,13);
            Rect(U+17,V+173,413,1,Filet);
            FString Etat=Batiment?TEXT("Cliquez puis choisissez le terrain"):TEXT("Cliquez pour lancer la production");
            bool Bloque=false;
            if(Jeu.Actions.IsValidIndex(Cible))
            {
                const FString& Action=Jeu.Actions[Cible];
                const int32 Manque=Action.Find(TEXT("manque"));
                Bloque=Manque!=INDEX_NONE;
                if(Bloque)Etat=Action.Mid(Manque);
                else if(Action.EndsWith(TEXT("acquis")))Etat=TEXT("Déjà acquis");
                else if(Action.EndsWith(TEXT("en cours")))Etat=TEXT("En cours");
            }
            Texte(U+17,V+179,411,51,Etat,Bloque?Rouge:Vert,13,false,true);
            if(Batiment || Cible==8 || Cible==21)
            {
                if(auto* Pic=Portrait(Cible))
                {
                    const float Ratio=float(Pic->GetSizeX())/FMath::Max(1,Pic->GetSizeY());
                    const float Hauteur=FMath::Min(H-V-Info-228.f,(Large-12)/FMath::Max(.01f,Ratio));
                    if(Hauteur>100)
                    {
                        Rect(U,V+Info,Large,Hauteur+12,Nuit);
                        Rect(U+(Large-Hauteur*Ratio)/2,V+Info+6,Hauteur*Ratio,Hauteur,C::White,Pic);
                    }
                }
            }
        }
    }
    for(int32 I=NbImages;I<Images30.Num();++I)Images30[I]->SetVisibility(ESlateVisibility::Collapsed);
    for(int32 I=NbTextes;I<Textes30.Num();++I)Textes30[I]->SetVisibility(ESlateVisibility::Collapsed);
}