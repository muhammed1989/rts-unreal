// Dry stone footings follow the actual terrain triangles under each corner.
for(const auto& Lot54:Ilots){
    if(Lot54.Y>=37 || Lot54.X<112 || Lot54.X>137 || Lot54.Taille!=2)continue;
    const FVector2D Q54(Lot54.X+.5,Lot54.Y+.5);
    const double Assise54=Hauteur[Index(Lot54.X,Lot54.Y)];
    const FLinearColor Pierre54(.32f,.247f,.174f);
    FByzance Mur54{Futaie,FVector(Q54*Pas,Assise54)};
    for(int A54=-2;A54<=2;++A54)for(int B54=-2;B54<=2;++B54){
        const FVector2D Centre54=Q54+FVector2D(A54,B54)*(118./Pas);
        double Bas54=Assise54-50.;
        for(int I54:{-1,1})for(int J54:{-1,1})
            Bas54=FMath::Min(Bas54,Pilote.SolVisuel(Centre54+FVector2D(I54,J54)*.21)-68.);
        Mur54.Blocage(A54*118.,B54*118.,Bas54-Assise54,119.,119.,Assise54-Bas54-14.,Pierre54*((A54+B54)%2?.91f:1.f));
    }
    Mur54.Blocage(0,0,-15,596,596,15,FLinearColor(.41f,.34f,.25f));
}
{
    const FVector2D Tour54(121,28);
    FByzance Socle54{Futaie,FVector(Tour54*Pas,Hauteur[CaseLocale(69,7)])};
    for(int I54=0;I54<40;++I54){
        const double A54=2.*PI*I54/40.;
        const FVector D54(FMath::Cos(A54),FMath::Sin(A54),0.);
        const auto Point54=[&](double Angle54,double Z54){
            return FVector(908.*FMath::Cos(Angle54),908.*FMath::Sin(Angle54),Z54);};
        const FVector U54=Point54(A54,0.),V54=Point54(A54+PI/20.,0.);
        const FLinearColor Gris54(.415f,.346f,.246f);
        Socle54.Face(U54-FVector(0,0,500),V54-FVector(0,0,500),V54,U54,Gris54*.79f);
        Socle54.Face(U54,V54,V54*.71,U54*.71,Gris54);
        Socle54.Blocage(D54.X*897,D54.Y*897,-30,62,143,32,Gris54*(I54%3?.92f:1.f),A54);
    }
    // Broken outcrops below the crest. Respect the full clearance of the towpath.
    FRandomStream Banc54(145354);
    for(int I54=0;I54<176;++I54){
        const FVector2D Q54=Tour54+FVector2D(Banc54.FRandRange(-10.f,12.f),Banc54.FRandRange(-8.f,10.f));
        const double Z54=Pilote.SolVisuel(Q54);
        if(Z54<5 || Z54>1250 || Urbain[Index(FMath::RoundToInt(Q54.X),FMath::RoundToInt(Q54.Y))])continue;
        const double L54=Banc54.FRandRange(147.f,358.f);
        const auto Mask54=Rivage1453->Zones.At({Q54.X*Pas,Q54.Y*Pas},L54*.65,Z54);
        if(Mask54.stone<.9 || Mask54.haul<=180.)continue;
        const FVector2D D54=Q54-Tour54;
        const double H54=L54*Banc54.FRandRange(.52f,1.08f);
        Pilote.Poser(Banc54.RandRange(0,2),Q54,Z54-H54*.67,L54,L54*.64,H54,90.+FMath::RadiansToDegrees(FMath::Atan2(D54.Y,D54.X)),Banc54);
    }
}
