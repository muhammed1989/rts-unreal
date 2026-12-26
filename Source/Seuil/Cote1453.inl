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
            Terre.Couleurs[I].A=float(Zones.At({P.X,P.Y},0,P.Z-NiveauEau,PisteOuest(FVector2D(P)/Pas)).track);
        }
        // A single water sheet. Opaque land clips it at the actual waterline.
        for(const auto& P:{FVector2D(-5,-5),FVector2D(Largeur+5,-5),
                           FVector2D(Largeur+5,Profondeur+5),FVector2D(-5,Profondeur+5)})
            Mer.Ajouter(FVector(P*Pas,NiveauEau+.35),FVector::UpVector,FLinearColor::White);
        Mer.Triangle(0,1,2);
        Mer.Triangle(0,2,3);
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
