// Commands live beside the world view, opened directly by selection.
{
    Palette=FBox2D(ForceInit);
    if(!Ordres.IsEmpty() && Pose<0 && !Pause && !Aide && Jeu.Fin<0){
        constexpr float X=26,Y=128,Col=116,Row=114;
        const float W=372,D=58+Row*((Ordres.Num()+2)/3);
        Palette=FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+D));
        Panneau(X,Y,W,D);
        Rect(X+1,Y+1,W-2,3,Turquoise);
        FString Titre=Catalogue?TEXT("Conseil de la cité"):Jeu.Pions[Sel[0]].Nom;
        Txt(X+15,Y+14,Titre,OrFin,1.14f,275);
        Bouton(121,X+W-44,Y+9,34,30,TEXT("×"));
        const TCHAR* Descriptions[]={
            TEXT("Débloque les techniques et unités de l’âge suivant."),
            TEXT("Récolte les ressources et bâtit votre cité."),
            TEXT("Fantassin de mêlée pour protéger votre camp."),
            TEXT("Organise une foire pour stimuler votre économie."),
            TEXT("Accueille cinq habitants supplémentaires."),
            TEXT("Forme épéistes et artilleurs. Améliore les armes."),
            TEXT("Permet d’organiser la foire impériale."),
            TEXT("Forme les élites, catapultes et bombardiers."),
            TEXT("Unité militaire propre à votre civilisation."),
            TEXT("Raids rapides, peu de protection."),
            TEXT("Bombarde les remparts à onze cases."),
            TEXT("Renforce les attaques des troupes terrestres."),
            TEXT("Édifice défensif propre à votre civilisation."),
            TEXT("Posez sur la côte pour construire votre flotte."),
            TEXT("Galère lourde pour bombarder les défenses côtières."),
            TEXT("Navire léger pour explorer les chenaux."),
            TEXT("Dépôt de vivres et point de retour des troupeaux."),
            TEXT("Entraîne les cavaliers dès l’âge II."),
            TEXT("Lance des pierres sur les remparts à neuf cases."),
            TEXT("Pièce légère de la caserne, portée de six cases sur les murs."),
            TEXT("Cavalerie de ligne pour charger les flancs."),
            TEXT("Garde lourde, puissante mais moins rapide.")
        };
        auto Illustration=[&](int Id)->UTexture2D*{
            if(Civ!=0 || (Id!=8 && Id!=21))return nullptr;
            return Portraits.FindRef(Id==8?TEXT("Janissaire-U28"):TEXT("Cavalier-U28")).Get();
        };
        int32 SurImage=-1;
        for(int32 J=0;J<Ordres.Num();++J){
            const int32 Id=Ordres[J];
            const auto* Regle=Jeu.Fiche(Id);
            const float U=X+13+Col*(J%3),V=Y+46+Row*(J/3);
            FBox2D Zone(FVector2D(U,V),FVector2D(U+110,V+108));
            if(Test && Id==10 && FParse::Param(FCommandLine::Get(),TEXT("Sahi21")))Souris=Zone.GetCenter();
            if(Test && J==1 && FParse::Param(FCommandLine::Get(),TEXT("Apercu")))Souris=Zone.GetCenter();
            if(Test && Illustration(Id) && FParse::Param(FCommandLine::Get(),TEXT("Portrait28")))Souris=Zone.GetCenter();
            const bool Actif=Zone.IsInsideOrOn(Souris);
            if(Actif)SurImage=Id;
            const bool Manque=!Regle || Jeu.Actions[Id].Contains(TEXT("manque"));
            if(Regle)Boutons.Emplace(Zone,Id);
            Rect(U,V,110,108,Actif?OrFin:Filet);
            Rect(U+1,V+1,108,106,Actif?FLinearColor(.025f,.16f,.17f):FLinearColor(.012f,.049f,.063f));
            FString Nom=Regle?Regle->Modele:FString();
            if(Id==8 && Civ==0)Nom=TEXT("JanissaireOrta");
            if(Id==14)Nom=TEXT("GalereAmirale");
            if(Id==0)Nom=Civ==0?TEXT("KonakCivil"):TEXT("Hall");
            if(Nom=="Rider")Nom=Regle->Requis=="Stable"?Regle->Nom:FString(TEXT("Sipahi"));
            if(Id==3)Nom=TEXT("Bazaar");
            if(Id==11)Nom=TEXT("GuardC");
            if(Nom=="RoyalKeep")Nom=TEXT("Keep");
            if(Nom=="ImperialPalace")Nom=TEXT("Barracks");
            if(Id==7 && Civ==0)Nom=TEXT("Saray");
            if(Id==19)Nom=TEXT("Cannon");
            if(auto* Portrait=Illustration(Id)){
                const float Large=Id==8?.43f:.68f;
                DrawTexture(Portrait,(U+2)*K,(V+2)*K,106*K,81*K,.49f-Large*.5f,0,Large,Large*1.5f*81/106);
                if(Id==21)Rect(U+2,V+2,29,21,Nuit);
            }else if(auto* Pic=Portraits.Find(Nom)){
                DrawTexture(Pic->Get(),(U+13)*K,(V+2)*K,84*K,84*K,0,0,1,1);
            }
            if(Id==9 || Id==20 || Id==21)Txt(U+5,V+2,Ages[Regle->Age-1],Ivoire,.86f);
            if(Id==0)Txt(U+6,V+4,Ages[FMath::Clamp(Jeu.Age,0,3)],Ivoire,1.);
            Rect(U+1,V+83,108,24,Nuit);
            Txt(U+6,V+85,Regle?Regle->Nom:FString(TEXT("Âge maximal")),Actif?OrFin:Blanc,.86f,99);
            if(Manque)Rect(U+3,V+3,6,6,Rouge);
        }
        if(SurImage>=0){
            const auto* R=Jeu.Fiche(SurImage);
            const float U=X+W+10,V=Y+37;
            if(auto* Portrait=Illustration(SurImage)){
                const float Large=FMath::Min(426.f,(H-V-208.f)*1.5f);
                if(Large>150){
                    Panneau(U,V+194,Large+12,Large/1.5f+12);
                    DrawTexture(Portrait,(U+6)*K,(V+200)*K,Large*K,Large*K/1.5f,0,0,1,1);
                }
            }
            Panneau(U,V,438,194);
            Rect(U,V,3,194,OrFin);
            Txt(U+16,V+11,R?R->Nom:FString(TEXT("Âge maximal")),OrFin,1.2f,331);
            if(R){
                Txt(U+360,V+14,FString::Printf(TEXT("%d s"),(R->Temps+4)/5),Ivoire,.96f,66);
                Txt(U+16,V+46,SurImage==8 && Civ==0?TEXT("Janissaire du Saray • fusil à cinq cases."):Descriptions[SurImage],Blanc,.93f,406);
                int32 Prix[]={R->Vivres,R->Bois,R->Or,R->Pierre};
                int N=0;
                for(int T=0;T<4;++T)if(Prix[T]){
                    float A=U+27+N++*101;
                    Icone(T,A,V+89);
                    Txt(A+18,V+77,FString::FromInt(Prix[T]),Jeu.Stock[T]<Prix[T]?Rouge:Blanc,1.08f,56);
                }
                FString ResteTexte,Condition;
                if(!Jeu.Actions[SurImage].Split(TEXT(" · "),&ResteTexte,&Condition,ESearchCase::CaseSensitive,ESearchDir::FromEnd)
                    || (!Condition.StartsWith(TEXT("manque")) && Condition!=TEXT("acquis") && Condition!=TEXT("en cours")))
                    Condition=R->Genre=="Batiment"?TEXT("Cliquez puis choisissez le terrain"):TEXT("Cliquez pour lancer la production");
                if(R->PV>0)Txt(U+16,V+116,FString::Printf(TEXT("%d PV   ·   Attaque de base %d"),R->PV,R->Force),Ivoire,.91f,405);
                Txt(U+16,V+154,Condition,Condition.StartsWith(TEXT("manque"))?Rouge:Turquoise,.91f,405);
            }
        }
        if(Test && Image==85)UE_LOG(LogTemp,Display,TEXT("RTS_PALETTE nombre=%d survol=%d"),Ordres.Num(),SurImage);
    }
}
