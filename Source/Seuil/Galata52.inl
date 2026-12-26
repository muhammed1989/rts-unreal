// Galata, campagne uniquement. Décor sans collision sur les neuf cases du site.
// Maçonnerie en assises décalées, galerie ajourée et couverture à joints debout.
void TourDeGalata(FByzance B)
{
    const int Premier54=B.G.Sommets.Num();
    using C=FLinearColor;
    const C Calcaire(.48f,.367f,.24f), Clair(.65f,.52f,.36f), Joint(.23f,.162f,.106f),
        Creux(.018f,.012f,.009f), Ardoise(.072f,.096f,.121f), Bronze(.57f,.30f,.063f);
    auto P=[](double A,double R,double Z){return FVector(R*cos(A),R*sin(A),Z);};
    auto Bande=[&](double A,double D,double R,double S,double Z,double H,C T){
        B.Face(P(A,R,Z),P(D,R,Z),P(D,S,H),P(A,S,H),T);
    };
    auto Cercle=[&](double R,double S,double Z,double H,C T){
        for(int I=0;I<48;++I)Bande(I*PI/24.,(I+1)*PI/24.,R,S,Z,H,T);
    };
    auto Anneau=[&](double R,double S,double Z,double H,C T){
        Cercle(R,S,Z-8,Z,T*.73f);Cercle(S,S,Z,Z+H,T);Cercle(S,R,Z+H,Z+H+6,T);
    };
    Cercle(376,326,-290,145,Joint);
    Cercle(326,291,145,318,Calcaire);
    Anneau(325,347,145,26,Clair);
    Cercle(289,289,318,1310,Joint);
    FRandomStream Patine(1453);
    for(int J=0;J<27;++J){
        const double Z=312+37*J;
        for(int I=0;I<24;++I){
            const double A=(I+.5*(J%2))*PI/12.;
            const C T=Calcaire*Patine.FRandRange(.82f,1.1f);
            for(int K=0;K<2;++K)
                Bande(A+K*PI/24.,A+(K+1)*PI/24.-(K?.005:0),294,294,Z,Z+35,T);
        }
    }
    for(int Z:{318,748,1130,1290})Anneau(290,306,Z,16,Clair);
    // Arc en plein cintre dans un repère tangent. Intrados réel entre
    // le fond de baie sombre et les claveaux en saillie.
    auto Baie=[&](double A,double R,double Z,double W,double H,double Prof,bool Porte){
        const FVector U=P(A,1,0),V(-U.Y,U.X,0);
        auto Q=[&](double X,double Y,double D){return U*(R+D)+V*X+FVector(0,0,Z+Y);};
        B.Face(Q(-W,0,0),Q(W,0,0),Q(W,H,0),Q(-W,H,0),Porte?Joint:Creux);
        for(int S:{-1,1}){
            const FVector E=Q(S*(W+5),0,Prof*.5);
            B.Blocage(E.X,E.Y,Z,Prof+5,10,H,Clair,A);
        }
        for(int J=0;J<8;++J){
            const double L=J*PI/8.,D=(J+1)*PI/8.;
            auto Arc=[&](double T,double R0,double F){return Q(R0*cos(T),H+R0*sin(T),F);};
            Facette(B.G,B.O+Q(0,H,0),B.O+Arc(L,W,0),B.O+Arc(D,W,0),Creux);
            B.Face(Arc(L,W,0),Arc(D,W,0),Arc(D,W,Prof),Arc(L,W,Prof),Joint);
            B.Face(Arc(L,W,Prof),Arc(L,W+11,Prof),Arc(D,W+11,Prof),Arc(D,W,Prof),J%2?Clair:Calcaire);
        }
        const FVector Appui=Q(0,0,Prof*.5);
        B.Blocage(Appui.X,Appui.Y,Z-8,Prof+14,2*W+25,9,Clair,A);
    };
    // Le seuil doit dépasser la corniche du soubassement.
    B.Blocage(0,325,57,144,61,126,Calcaire);
    Baie(PI*.5,357,75,53,107,17,true);
    for(int I=-3;I<=3;++I)
        B.Blocage(I*14,360,76,13,6,104+(3-FMath::Abs(I))*8,Creux*2.f);
    for(int Z:{100,158})B.Blocage(0,364,Z,97,5,7,Ardoise);
    B.Blocage(0,369,116,7,6,15,Bronze);
    for(int I=0;I<6;++I)B.Blocage(0,414-I*13,12*I,151,38,14,Calcaire);
    for(int I=0;I<10;++I){
        Baie(I*PI/5.,296,482,15,66,9,false);
        Baie((I+.5)*PI/5.,296,890,21,79,11,false);
    }
    // Double belvédère, noyau ombré en retrait sous l'avant-toit.
    for(int I=0;I<32;++I){
        const double A=I*PI/16.;
        B.Blocage(306*cos(A),306*sin(A),1255,58,25,66,Calcaire,A);
    }
    for(int Etage=0;Etage<2;++Etage){
        const double Z=1310.+Etage*189.,R=Etage?260.:298.;
        Cercle(Etage?266:290,R+45,Z,Z+24,Calcaire);
        Anneau(R-44,R+51,Z+24,16,Clair);
        Cercle(R-45,R-45,Z+39,Z+198,Creux);
        for(int I=0;I<16;++I){
            const double A=I*PI/8.;
            Baie(A,R-40,Z+42,Etage?35:42,93,40,false);
            const double T=A+PI/16.;
            for(int K=0;K<3;++K){
                const double L=K==1?28.:41.;
                B.Blocage(R*cos(T),R*sin(T),Z+(K==0?40:K==1?55:145),L,L,K==1?90:15,Clair,T);
            }
        }
        Cercle(R,R,Z+175,Z+196,Calcaire);
        if(Etage==0){
            // Garde-corps ajouré sur le chemin de ronde. La lisse haute
            // dessine une ligne continue même au zoom de stratégie.
            for(int I=0;I<48;++I){
                const double T=I*PI/24.;
                B.Blocage(341*cos(T),341*sin(T),Z+40,7,7,45,Ardoise,T);
            }
            Cercle(345,345,Z+76,Z+86,Ardoise);
            Cercle(345,336,Z+86,Z+87,Bronze*.61f);
        }
    }
    Anneau(225,321,1688,29,Clair);
    Cercle(226,349,1700,1734,Joint);
    Cercle(349,349,1734,1749,Ardoise);
    for(int I=0;I<32;++I){
        const double A=I*PI/16.,D=(I+1)*PI/16.;
        const C T=Ardoise*Patine.FRandRange(.87f,1.18f);
        Bande(A,D,349,271,1749,1825,T);
        Bande(A,D,271,12,1825,2335,T);
        Bande(A,A+.019,355,276,1750,1826,Ardoise*1.7f);
        Bande(A,A+.019,276,14,1826,2336,Ardoise*1.7f);
    }
    Cercle(25,13,2327,2365,Bronze);Cercle(13,1,2365,2445,Bronze);
    // Fût de 14 m et flèche à 52 m. Ne transformer que les sommets de la tour.
    const FVector Echelle54(700./289.,700./289.,5200./2445.);
    for(int J=Premier54;J<B.G.Sommets.Num();++J){
        B.G.Sommets[J]=B.O+(B.G.Sommets[J]-B.O)*Echelle54;
        B.G.Normales[J]=(B.G.Normales[J]/Echelle54).GetSafeNormal();
    }
    UE_LOG(LogTemp,Display,TEXT("GALATA54 H=5200 fût=1400 sol=%.0f"),B.O.Z);
}

void LumiereGalata(UWorld* Monde,TArray<TWeakObjectPtr<AActor>>& Acteurs)
{
    for(auto Ref:Acteurs){
        if(auto* Soleil=Cast<ADirectionalLight>(Ref.Get())){
            auto* L=Soleil->FindComponentByClass<UDirectionalLightComponent>();
            if(L->CastShadows){
                L->SetWorldRotation(FRotator(-31.,-51.,0.));
                L->SetLightColor(FLinearColor(1.f,.82f,.62f));
                L->SetIntensity(7.5f);
                L->SetDynamicShadowDistanceMovableLight(44000);
            }else L->SetIntensity(1.48f);
        }
        if(auto* Ciel=Cast<ASkyLight>(Ref.Get()))Ciel->GetLightComponent()->SetIntensity(1.6f);
        if(auto* Air=Cast<ASkyAtmosphere>(Ref.Get())){
            auto* Atmos=Air->FindComponentByClass<USkyAtmosphereComponent>();
            Atmos->SetAerialPerspectiveStartDepth(.235f); // km
            Atmos->SetAerialPespectiveViewDistanceScale(.48f);
        }
    }
    if(!TActorIterator<AExponentialHeightFog>(Monde)){
        if(auto* Brume=Monde->SpawnActor<AExponentialHeightFog>()){
            Acteurs.Add(Brume);
            auto* F=Brume->GetComponent();
            F->SetMobility(EComponentMobility::Movable);
            F->SetStartDistance(23500.f);
            F->SetFogDensity(.004f);
            F->SetFogMaxOpacity(.075f);
            F->SetFogHeightFalloff(.19f);
            F->SetFogInscatteringColor(FLinearColor(.46f,.58f,.72f));
        }
    }
    if(auto* V=Monde->SpawnActor<APostProcessVolume>()){
        Acteurs.Add(V);
        V->bUnbound=true; V->Priority=6.f;
        auto& Post=V->Settings;
        // Même verrou EV que la caméra. Le volume disparaît avec la campagne.
        Post.bOverride_AutoExposureMinBrightness=Post.bOverride_AutoExposureMaxBrightness=true;
        Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=0.f;
        Post.bOverride_ColorContrast=true;
        Post.ColorContrast=FVector4(1,1,1,1.052);
        Post.bOverride_ColorSaturation=true;
        Post.ColorSaturation=FVector4(.95,.88,.86,.81);
        Post.bOverride_ColorGain=true;
        Post.ColorGain=FVector4(1.025,1.,.945,1.);
        const auto* Nettete=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Tonemapper.Sharpen"));
        UE_LOG(LogTemp,Display,TEXT("GALATA52 soleil=31 brume=235m contraste=1.052 EV=0 sharpen=%.2f"),Nettete?Nettete->GetFloat():-1.f);
    }
}
