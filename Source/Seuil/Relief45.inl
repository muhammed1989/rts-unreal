namespace Relief45
{
struct FRelief
{
    UStaticMesh* Formes[3]={};
    TArray<FTransform> Lots[3];
    UMaterialInterface* Courant=nullptr;
    UMaterialInterface* Pierre=nullptr;
    UMaterialInterface* SolPBR=nullptr;
    int Bords=0,Parois=0,BoisDenses=0;
    bool Canyon=false,CapBas=false;
    const FGeometrie* Surface=nullptr;
    // Le talus visuel est décalé par rapport à la grille. Reprendre le triangle du rendu
    // et sa diagonale exacte pour éviter les pierres flottantes au niveau de la rive.
    double SolVisuel(FVector2D P)const
    {
        const bool Campagne54=Largeur==FPlan50::Largeur && Profondeur==FPlan50::HauteurGrille;
        const int W=Campagne54?ResolutionSiege54:(Largeur+10)*ResolutionSol+1;
        const double X=(P.X+5.)*((W-1)/double(Largeur+10));
        const double Y=(P.Y+5.)*(Campagne54?(W-1)/double(Profondeur+10):double(ResolutionSol));
        const int I=int(Y)*W+int(X);
        const double DX=X-int(X),DY=Y-int(Y);
        const auto& T=Surface->Sommets;
        return T[I].Z*(1.-FMath::Max(DX,DY))+T[I+W+1].Z*FMath::Min(DX,DY)
              +T[I+(DX>DY?1:W)].Z*FMath::Abs(DX-DY);
    }

    bool Charger(EAspect A)
    {
        Canyon=Atlas42::Id(A)==4;
        CapBas=A==EAspect::SeptCollines;
        const TCHAR* Noms[]={TEXT("Corniche"),TEXT("Aiguille"),TEXT("Banc")};
        for(int I=0;I<3;++I){
            const FString Cle=FString::Printf(TEXT("/Game/SeuilU2/Relief45/%s.%s"),Noms[I],Noms[I]);
            Formes[I]=LoadObject<UStaticMesh>(nullptr,*Cle);
            if(!Formes[I] || Formes[I]->GetBounds().BoxExtent.GetMin()<=0)return false;
        }
        Pierre=LoadObject<UMaterialInterface>(nullptr,Canyon?TEXT("/Game/SeuilU2/Relief45/M_Gres.M_Gres"):
            TEXT("/Game/SeuilU2/Relief45/M_Calcaire.M_Calcaire"));
        SolPBR=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Relief45/M_Limon.M_Limon"));
        Courant=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Relief45/M_Eaux.M_Eaux"));
        return Pierre && SolPBR && Courant;
    }

    void Poser(int I,const FVector2D& Q,double Bas,double Large,double Epais,double H,double Angle,FRandomStream& R)
    {
        const auto B=Formes[I]->GetBounds();
        const FVector Echelle=FVector(Large,Epais,H)/(2.*B.BoxExtent);
        const FQuat Rotation=FRotator(R.FRandRange(-9.f,9.f),Angle,R.FRandRange(-8.f,8.f)).Quaternion();
        const FVector Milieu(Q*Pas,Bas+H*.5);
        Lots[I].Emplace(Rotation,Milieu-Rotation.RotateVector(B.Origin*Echelle),Echelle);
    }

    void Paroi(const TArray<int>& Alt,const TArray<int>& Types,int X,int Y)
    {
        ++Parois;
        const int I=Index(X,Y);
        FRandomStream R(12103+I*349);
        const FVector2D Q(X,Y);
        const auto Z=[&](int U,int V){return Alt[Index(FMath::Clamp(U,0,Largeur-1),FMath::Clamp(V,0,Profondeur-1))];};
        const FVector2D Monte(Z(X+1,Y)-Z(X-1,Y),Z(X,Y+1)-Z(X,Y-1));
        const double Azimut=FMath::RadiansToDegrees(FMath::Atan2(Monte.Y,Monte.X))+90.;
        const float Bloc=FMath::PerlinNoise2D(Q*.167+FVector2D(2.4,6.1));
        const float Joint=FMath::PerlinNoise2D(Q*.43+FVector2D(31,4));
        const double Crete=FMath::Clamp(.74+1.02*Bloc+.42*Joint,.36,1.55);
        const bool Mur=Monte.Size()>395.;
        // Failles hautes espacées de larges assises et contreforts. Le socle se prolonge sous la pente.
        const bool Dent=Bloc>.09f && Joint>-.04f && R.FRand()<(Canyon?.57f:.33f);
        const double Assise=FMath::SmoothStep(155.,1100.,double(Alt[I]));
        const double H=(Canyon?710.:560.)*Crete*Assise*(Dent?1.54:.67)+R.FRandRange(69,241);
        const double L=Dent?R.FRandRange(415,632):R.FRandRange(567,1040);
        const auto U=Monte.GetSafeNormal();
        const auto Axe=FVector2D(U.Y,-U.X);
        const auto Centre=Q+U*.21+Axe*R.FRandRange(-.36f,.36f);
        const double Pied=Alt[I]-FMath::Max(210.,Monte.Size()*.46)-R.FRandRange(39,142);
        const double Epaisseur=Mur?R.FRandRange(330,521):L*R.FRandRange(.61f,.9f);
        Poser(Dent?1:(Joint>.06f?2:0),Centre,Pied,L,Epaisseur,Alt[I]+H-Pied,Azimut+R.FRandRange(-19,19),R);
        if(Mur || Joint>.23f){
            Poser(2,Q-U*.15+Axe*.34,Pied,L*.75,Epaisseur*.73,Alt[I]-Pied+H*.41,Azimut+R.FRandRange(-28,28),R);
        }
        for(const auto D:{FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)}){
            if(!DansCarte(X+D.X,Y+D.Y))continue;
            const int J=Index(X+D.X,Y+D.Y);
            if(Types[J]==Falaise)continue;
            const FVector2D N(D.X,D.Y),T(-N.Y,N.X);
            // Larges roches saillantes, puis éboulis plus fins au raccord terrain/roche.
            const double Bord=FMath::RadiansToDegrees(FMath::Atan2(T.Y,T.X));
            // Ancrer les formes basses jusqu'au sol voisin, même au débouché du détroit.
            const double Ressaut=FMath::Clamp(double(Alt[I]-Alt[J]),145.,980.);
            for(int Flanc:{-1,1}){
                const auto P=Q+N*.42+T*(Flanc*.28);
                const double Taille=R.FRandRange(.76f,1.08f)*Ressaut;
                Poser(0,P,Alt[J]-158.,R.FRandRange(241,407),245.,Taille+211.,Bord+R.FRandRange(-24,24),R);
                Poser(2,P+N*.25,Alt[J]-94.,R.FRandRange(170,360),205.,Taille*.42+119.,Bord+R.FRandRange(-37,37),R);
            }
            Poser(2,Q+N*.29+T*.13,Alt[J]-67.,R.FRandRange(360,680),R.FRandRange(187,331),
                R.FRandRange(208,485),Bord+R.FRandRange(-18,18),R);
            for(int M=0;M<7;++M){
                const double S=R.FRandRange(43,147);
                Poser(M==0?0:2,Q+N*R.FRandRange(.51f,.79f)+T*(M-3)*.153,Alt[J]-S*.28,S,S*.91,S*R.FRandRange(.72f,1.37f),Azimut+R.FRandRange(-42,42),R);
            }
        }
    }

    // Le sous-bois reste sur la cellule récoltable. Aucun tronc décoratif sur une voie libre.
    void Bosquet(FGeometrie& G,const TArray<int>& Alt,int X,int Y,EAspect A)
    {
        ++BoisDenses;
        const FVector2D Q(X,Y);
        FRandomStream R(632017+Index(X,Y)*17);
        const double Angle=R.FRandRange(-PI,PI);
        const auto D=FVector2D(FMath::Cos(Angle),FMath::Sin(Angle));
        const double H=R.FRandRange(.76f,1.26f)*(Canyon?.71:1.);
        const auto Racine=[&](FVector2D U){return FVector(U*Pas,Relief(Alt,U)-11.);};
        const auto Pied=Racine(Q+D*.12);
        // Mélanger les silhouettes dans une même cépée, sans dupliquer la ressource.
        const bool Fin=!Canyon && R.FRand()<.58f;
        Arbre(G,R,Pied,H,Fin,Fin?A:EAspect::Rome);
        const auto Jeune=Racine(Q-D*.33);
        const FLinearColor Feuille=Canyon?FLinearColor(.24f,.275f,.093f):FLinearColor(.092f,.216f,.063f);
        const double Taille=H*R.FRandRange(.49f,.81f);
        Rameau(G,Jeune,Jeune+FVector(0,0,410*Taille),10,4,FLinearColor(.12f,.079f,.041f));
        for(int I=0;I<3;++I){
            const auto Couronne=Jeune+FVector(64*FMath::Cos(Angle+2*I),64*FMath::Sin(Angle+2*I),341.+I*51)*Taille;
            Bouquet(G,R,Couronne,FVector(128,133,132)*Taille,Feuille*(.68f+I*.28f));
        }
        if(R.FRand()<.55f)Relief44::Haie(G,R,Racine(Q+FVector2D(-D.Y,D.X)*.36),.79,Canyon);
    }

    // Palmes arquées au revers nord de la source, entre la pente humide et le plan d'eau.
    void Palmier(FGeometrie& G,FRandomStream& R,const FVector& Base,double H)
    {
        const double A=R.FRandRange(0,6.28f);
        const FVector Courbe(FMath::Cos(A),FMath::Sin(A),0);
        const auto Tronc=[&](double T){return Base+H*(T*FVector::UpVector+Courbe*(.26*T-.17*T*T));};
        for(int I=0;I<13;++I){
            const double R0=H*(.032-.00075*I);
            Rameau(G,Tronc(I/13.),Tronc((I+1)/13.),R0,R0*.82,
                   FLinearColor(.225f,.132f,.066f)*R.FRandRange(.76f,1.31f));
        }
        const FVector Pied=Tronc(1.);
        for(int F=0;F<22;++F){
            const double Az=A+F*2.39996;
            const FVector U(FMath::Cos(Az),FMath::Sin(Az),0),V(-U.Y,U.X,0);
            const double T=F/22.,L=H*R.FRandRange(.38f,.55f);
            const auto Palmito=[&](double D){
                return Pied+L*(U*D*(.49+.55*T)+FVector::UpVector*(D*(1.44-T)-D*D*.94));
            };
            const auto Feuille=FMath::Lerp(FLinearColor(.197f,.34f,.052f),FLinearColor(.042f,.143f,.044f),float(T));
            const FLinearColor Ton=(F>=19?FLinearColor(.389f,.264f,.085f):Feuille)*R.FRandRange(.75f,1.44f);
            for(int I=0;I<11;++I){
                const double D=I/11.;
                const auto P=Palmito(D),Q=Palmito(D+1./11.);
                const double W=L*R.FRandRange(.105f,.186f)*FMath::Sin((.05+.91*D)*PI);
                for(int S:{-1,1}){
                    const auto Bout=Q+V*(S*W)+U*(.7*W)-FVector::UpVector*(W*.57);
                    if(S>0)Facette(G,P,Q,Bout,Ton);
                    else Facette(G,Q,P,Bout,Ton*.83f);
                }
            }
        }
    }

    // Deux faces et des normales de canopée pour capter le soleil sur les deux côtés du brin.
    static void Brin(FGeometrie& G,const FVector& Bas,const FVector& Haut,const FVector& Axe,FLinearColor C)
    {
        const FVector VersCiel=FVector::UpVector;
        const int J=G.Ajouter(Bas-Axe,VersCiel,C*.42f);
        G.Ajouter(Bas+Axe,VersCiel,C*.68f);
        G.Ajouter(Haut,VersCiel,C*1.48f);
        if(FVector::CrossProduct(Axe,Haut-Bas).Z<0)G.Triangle(J,J+2,J+1);
        else G.Triangle(J,J+1,J+2);
    }

    void SousBois(FGeometrie& G,FGeometrie& Brins48,const TArray<int>& Alt,int X,int Y,bool Bordure,EAspect A)
    {
        const FVector2D Q(X,Y);
        FRandomStream R(953+Index(X,Y)*101);
        const float Tache=FMath::PerlinNoise2D(Q*.24+FVector2D(38.1,81.));
        if((!Bordure && (Tache<.17f || R.FRand()>.48f)) || Relief44::DistanceRoute(Q,A)<.94f)return;
        const auto U=Q+FVector2D(R.FRandRange(-.34f,.34f),R.FRandRange(-.34f,.34f));
        if(R.FRand()<(Bordure?.49f:.15f))
            Relief44::Haie(G,R,FVector(U*Pas,Relief(Alt,U)-11.),R.FRandRange(.51f,1.12f),Canyon);
        const FLinearColor Ton=Canyon?FLinearColor(.57f,.376f,.105f):FLinearColor(.247f,.341f,.074f);
        for(int I=0;I<(Bordure?17:9);++I){
            const auto P=U+FVector2D(R.FRandRange(-.24f,.24f),R.FRandRange(-.24f,.24f));
            const FVector Racine(P*Pas,SolVisuel(P)-7.);
            const FVector Axe(4.*FMath::Cos(I*2.4),4.*FMath::Sin(I*2.4),0);
            Brin(Brins48,Racine,Racine+FVector(-Axe.Y*3+9,Axe.X*3,R.FRandRange(29,66)),Axe,Ton);
        }
    }

    void Rivage(FGeometrie& G,FGeometrie& Brins48,const TArray<int>& Types,int X,int Y)
    {
        const int I=Index(X,Y);
        const FVector2D Q(X,Y);
        FRandomStream R(23884+I*99);
        for(const auto D:{FIntPoint(0,1),FIntPoint(0,-1),FIntPoint(-1,0),FIntPoint(1,0)}){
            if(!DansCarte(X+D.X,Y+D.Y) || Types[Index(X+D.X,Y+D.Y)]!=Eau)continue;
            ++Bords;
            const FVector2D N(D.X,D.Y),T(-N.Y,N.X);
            const float Masse=FMath::PerlinNoise2D(Q*.26+FVector2D(37.1,14.2));
            if(Canyon && D.Y==1){
                const auto P=Atlas42::FRepere(Largeur).Local(X,Y);
                if(P.Y<-6.3 && (P.X<-.9 || P.X>1.) && (Largeur!=320 || X%2==0)){
                    const auto Racine=Q+N*.44+T*R.FRandRange(-.14f,.14f);
                    Palmier(G,R,FVector(Racine*Pas,SolVisuel(Racine)-55.),R.FRandRange(395,696));
                }
            }
            const int Nombre=CapBas?(Masse>.09f?3:0):Masse>.03f?6:2;
            for(int M=0;M<Nombre;++M){
                const auto P=Q+N*R.FRandRange(.30f,.71f)+T*R.FRandRange(-.49f,.49f);
                const double Rayon=CapBas?R.FRandRange(24,73):M==0 && Masse>.16f?R.FRandRange(118,213):R.FRandRange(32,109);
                const double Bas=SolVisuel(P)-Rayon*.52;
                Poser(M==0?0:2,P,Bas,Rayon,Rayon*.91,Rayon*R.FRandRange(.82f,1.24f),R.FRandRange(-180,180),R);
            }
            if(Masse>.11f && !Canyon)continue;
            const auto Foyer=Q+N*.29+T*R.FRandRange(-.34f,.34f);
            Relief44::Haie(G,R,FVector(Foyer*Pas,SolVisuel(Foyer)-23),R.FRandRange(.52f,1.21f),false);
            for(int J=0;J<19;++J){
                const auto P=Foyer+T*R.FRandRange(-.22f,.22f)+N*R.FRandRange(-.10f,.24f);
                const FVector Base(P*Pas,SolVisuel(P)-12.);
                const FVector Haut=Base+FVector(R.FRandRange(-22,20),R.FRandRange(-24,18),R.FRandRange(53,144));
                const FVector Axe(6.*FMath::Cos(double(J)),6.*FMath::Sin(double(J)),0);
                Brin(Brins48,Base,Haut,Axe*.64,FLinearColor(.295f,.37f,.105f)*R.FRandRange(.91f,1.62f));
                if(J%4==0)Brin(Brins48,Haut,Haut+FVector(1,1,29),Axe*.62,FLinearColor(.55f,.375,.145f));
            }
        }
    }

    void Installer(AActor* Support)
    {
        int TotalRoches=0;
        for(int I=0;I<3;++I){
            if(Lots[I].IsEmpty())continue;
            auto* Pierres=NewObject<UInstancedStaticMeshComponent>(Support);
            Pierres->SetupAttachment(Support->GetRootComponent());
            Pierres->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Pierres->SetCanEverAffectNavigation(false);
            Pierres->SetStaticMesh(Formes[I]);
            Pierres->SetMaterial(0,Pierre);
            Pierres->SetCastShadow(true);
            Support->AddInstanceComponent(Pierres);
            Pierres->AddInstances(Lots[I],false,false,false);
            Pierres->RegisterComponent();
            TotalRoches+=Lots[I].Num();
        }
        UE_LOG(LogTemp,Display,TEXT("PILOTE45 parois=%d berges=%d instances=%d bois=%d lots=3"),Parois,Bords,TotalRoches,BoisDenses);
    }
};
}
