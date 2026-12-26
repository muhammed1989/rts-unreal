// Pièces procédurales locales. La chaîne peut être retirée sans toucher au terrain.
if(Siege){
    FGeometrie Maillons50;
    const auto& P50=Plan50;
    const FLinearColor Bois50(.245f,.125f,.054f),Fer50(.064f,.066f,.065f);
    FVector Precedent50=FVector::ZeroVector;
    for(double S=0.;S<P50.Abscisses.Last();S+=P50.PasRondin){
        const FVector C=P50.Point(S)-FVector(0,0,19.);
        const FVector Axe=(P50.Point(S+90.)-P50.Point(S-90.)).GetSafeNormal();
        const FVector Cote=FVector::CrossProduct(Axe,FVector::UpVector).GetSafeNormal();
        if(C.Z>-19.){
            Rameau(Decor,C-Cote*P50.DemiRondin,C+Cote*P50.DemiRondin,18.,18.,Bois50);
            if(S>0.)for(double K:{-165.,165.})Rameau(Decor,C+Cote*K-FVector(0,0,16.),Precedent50+Cote*K-FVector(0,0,16.),14.,14.,Bois50);
        }
        Precedent50=C;
    }
    const FVector A(137*Pas,31*Pas,AltitudeVisuelle(FVector2D(137,31))+142.);
    const FVector B(106*Pas,58*Pas,AltitudeVisuelle(FVector2D(106,58))+184.);
    Rameau(Decor,A-FVector(0,0,210),A+FVector(0,0,44),82.,68.,Bois50);
    Rameau(Decor,A-FVector(0,0,18),A+FVector(0,0,20),78.,78.,Fer50);
    auto Lien50=[&](double U){
        const double T=U*2.-1.;
        return FVector(FMath::Lerp(A.X,B.X,U),FMath::Lerp(A.Y,B.Y,U),
            40.+(T<0?A.Z-40.:B.Z-40.)*T*T*T*T);
    };
    const int Anneaux54=FMath::CeilToInt(FVector::Dist2D(A,B)/60.);
    for(int J=0;J<Anneaux54;++J){
        const FVector D=Lien50(double(J)/Anneaux54),F=Lien50(double(J+1)/Anneaux54);
        const FVector L=(F-D).GetSafeNormal();
        const FVector V=J%2?FVector(1,0,0):FVector::CrossProduct(L,FVector(1,0,0)).GetSafeNormal();
        auto Bord=[&](double T){return (D+F)*.5+(F-D)*(.72*FMath::Cos(T))+V*(19.*FMath::Sin(T));};
        for(int K=0;K<10;++K)Rameau(Maillons50,Bord(K*PI/5.),Bord((K+1)*PI/5.),7.,7.,Fer50);
        if(J%5==2)Rameau(Maillons50,D-FVector(82,0,12),D+FVector(82,0,-12),23.,23.,Bois50);
    }
    auto* Chaine=NewObject<UProceduralMeshComponent>(Support,TEXT("Chaine50"));
    Chaine->SetupAttachment(Maillage);
    Support->AddInstanceComponent(Chaine);
    Chaine->SetCanEverAffectNavigation(false);
    Chaine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Chaine->RegisterComponent();
    Maillons50.Envoyer(*Chaine,0,Materiau,false);
    Chaine50=Chaine;
}
