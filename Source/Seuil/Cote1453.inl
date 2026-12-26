// Campaign only. Heights here are visual samples, never navigation inputs.
struct FCote1453
{
    SeuilGrass::Coast::Mask Zones{Largeur,Profondeur};
    int32 Blocs=0;

    bool Charger(Relief45::FRelief& R,EAspect Aspect)
    {
        if(!R.Charger(Aspect))return false;
        R.Pierre=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Cote1453/M_Ecueil.M_Ecueil"));
        R.SolPBR=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Cote1453/M_Talus.M_Talus"));
        R.Courant=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Cote1453/M_Detroit.M_Detroit"));
        return R.Pierre && R.SolPBR && R.Courant;
    }

    void Preparer(FGeometrie& Terre,FGeometrie& Mer) const
    {
        for(int32 I=0;I<Terre.Sommets.Num();++I){
            const auto& P=Terre.Sommets[I];
            const FVector2D Q=FVector2D(P)/Pas;
            const auto W=Zones.At({P.X,P.Y},0,P.Z-NiveauEau,PisteOuest(Q));
            Terre.Couleurs[I].A=float(W.track);
            // M_Talus uses world mapping. UV0 carries centimetres to masonry and ditch.
            const int Y=FMath::RoundToInt(Q.Y)-FPaysage::CaseLocale(0,0)/Largeur;
            double Fosse=500.;
            if(Y>=29 && Y<=75 && (Y<43 || Y>45) && Y!=47 && Y!=64){
                const double D=DistanceEnceinte(Q);
                Fosse=Pas*FMath::Min(FMath::Abs(D-7.12),FMath::Abs(D-10.97));
            }
            Terre.UV0[I]=FVector2D(W.wall,FMath::Min(500.,Fosse));
        }
        // A single water sheet. Opaque land clips it at the actual waterline.
        for(const auto& P:{FVector2D(-5,-5),FVector2D(Largeur+5,-5),
                           FVector2D(Largeur+5,Profondeur+5),FVector2D(-5,Profondeur+5)})
            Mer.Ajouter(FVector(P*Pas,NiveauEau+.35),FVector::UpVector,FLinearColor::White);
        Mer.Triangle(0,1,2);
        Mer.Triangle(0,2,3);
    }

    void Caler(Relief45::FRelief& R,const FPlan50& P,AActor* Support,int Fondu)const
    {
        auto* Sol53=UMaterialInstanceDynamic::Create(R.SolPBR,Support);
        Sol53->SetScalarParameterValue(TEXT("FinContact"),float(Fondu));
        R.SolPBR=Sol53;
        auto* Eau53=UMaterialInstanceDynamic::Create(R.Courant,Support);
        // Derive both tide bands from the corridor, not hardcoded map coordinates.
        for(int I=0;I<2;++I){
            int J=I?P.Axe.Num()-1:0;
            while(P.Axe.IsValidIndex(J) && P.Axe[J].Z<-22.)J+=I?-1:1;
            const auto& Bord=P.Axe[FMath::Clamp(J,0,P.Axe.Num()-1)];
            Eau53->SetVectorParameterValue(I?TEXT("Sortie"):TEXT("Entree"),FLinearColor(float(Bord.X),float(Bord.Y),0.,1.));
        }
        R.Courant=Eau53;
        int Intrusions=0,Obstacles=0;
        double EcartMax=0.;
        for(double S:P.Epaves){
            if(P.EpaveBloquante(S,1650.,S-15.,S+15.) && !P.EpaveBloquante(S,1650.,S+830.,S+860.))++Obstacles;
        }
        for(double S:P.Attelages){
            for(double K:{-P.FileBoeuf,P.FileBoeuf}){
                const auto V=P.Ancrage(S,K);
                const double SolPaire=R.SolVisuel(FVector2D(V)/Pas);
                EcartMax=FMath::Max(EcartMax,FMath::Abs(V.Z-38.-SolPaire));
                const auto W=Zones.At({V.X,V.Y},60.,200.);
                if(SolPaire<=NiveauEau)++Intrusions;
                if(W.stone>0. || W.grass>0.)++Intrusions;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("SOL53 wreckTests=%d/%d groundDelta=%.1f"),Obstacles,P.Epaves.Num(),EcartMax);
        UE_LOG(LogTemp,Display,TEXT("SOL53 fade=%d contacts=%d blockedSlots=%d"),Fondu,P.Attelages.Num()*2,Intrusions);
    }

    void Herbe(FPrairie47& Lot,const Relief45::FRelief& R,int X,int Y,bool Bord) const
    {
        using namespace SeuilGrass;
        const auto Qualite=Lot.Distance>=11200?Tier::Epic:Lot.Distance>=9000?Tier::High:Tier::Medium;
        FeedCell(Lot,R,Coast::Campaign(Qualite).grass,X,Y,Bord,false,[&](FVector2D Q){
            const auto W=Zones.At({Q.X*Pas,Q.Y*Pas},50,R.SolVisuel(Q)-NiveauEau,PisteOuest(Q));
            return .30*(1.-W.grass);
        });
    }

    void Roches(Relief45::FRelief& R,int X,int Y,bool Paroi)
    {
        FRandomStream Flux(Index(X,Y)*127+1453);
        const FVector2D Q(X+Flux.FRandRange(-.32f,.32f),Y+Flux.FRandRange(-.32f,.32f));
        const double Z=R.SolVisuel(Q);
        const FVector2D U(.5,0),V(0,.5);
        const FVector2D N(R.SolVisuel(Q+U)-R.SolVisuel(Q-U),R.SolVisuel(Q+V)-R.SolVisuel(Q-V));
        const bool Raide=N.SizeSquared()>FMath::Square(Pas*.4452);
        if(!Paroi && !Raide && Z>NiveauEau+115.)return;
        const double L=Flux.FRandRange(.62f,1.f)*(Paroi?383.:Raide?195.:86.);
        const auto W=Zones.At({Q.X*Pas,Q.Y*Pas},L*.61,Z-NiveauEau,PisteOuest(Q));
        if(Flux.FRand()>=W.stone*(Paroi?1.:Raide?.57:.21))return;
        const double H=L*Flux.FRandRange(.45f,.86f);
        const double Angle=FMath::Atan2(N.Y,N.X)+UE_DOUBLE_PI*.5+Flux.FRandRange(-.28f,.28f);
        const FVector2D D=FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*(L*.34/Pas);
        const double Pied=FMath::Min3(Z,R.SolVisuel(Q-D),R.SolVisuel(Q+D));
        R.Poser(Flux.RandRange(0,2),Q,Pied-.46*H,L,L*.68,H,FMath::RadiansToDegrees(Angle),Flux);
        ++Blocs;
    }
};
