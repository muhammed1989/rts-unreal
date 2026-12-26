// Visible only while the real hull is moving along the haul route.
// One non-colliding section per team. The tag belongs to this ship, not the HUD.
if(Jeu.Siege && P.Navire && P.Camp==0){
    static const FName Tag54(TEXT("Attelage54"));
    auto* Equipe54=A->FindComponentByTag<UProceduralMeshComponent>(Tag54);
    const auto& Piste54=Jeu.Halage50.Plan;
    const auto* Transit54=Jeu.Halage50.Convoi.Find(I);
    const double Avance54=Transit54?FMath::Lerp(Transit54->Avant,Transit54->S,FMath::Clamp(Reste*5.,0.,1.)):0.;
    const bool Galere54=P.Modele=="Galere";
    const double Tete54=Avance54+(Galere54?1170.:930.);
    // The lines come off at the slipway. Do not send animals into the water.
    const bool Tire54=P.PV>0 && Transit54 && Transit54->SurRails() &&
        Tete54<Piste54.Abscisses.Last()-180. && Piste54.Point(Tete54).Z>86.;
    if(!Tire54){
        if(Equipe54)Equipe54->DestroyComponent();
    }else{
        const FVector Origine54=Piste54.Point(Tete54);
        // Distance drives all limbs. No marching in place on pause or during a raid.
        if(!Equipe54 || FVector::DistSquared(Equipe54->GetComponentLocation(),Origine54)>=16.){
            FLaine Art54;
            Art54.V.Reserve(6200);Art54.N.Reserve(6200);Art54.C.Reserve(6200);if(!Equipe54)Art54.T.Reserve(26000);
            auto Tige54=[&](FVector Deb54,FVector Fin54,double R054,double R154,FColor Teinte54){
                const int Index54=Art54.V.Num();
                const FVector Axe54=(Fin54-Deb54).GetSafeNormal();
                FVector D154,D254;Axe54.FindBestAxisVectors(D154,D254);
                const FLinearColor Couleur54=FLinearColor::FromSRGBColor(Teinte54);
                constexpr int Nb54=7;
                for(int J54=0;J54<Nb54;++J54){
                    const double Theta54=2.*PI*J54/Nb54;
                    const FVector N54=D154*FMath::Cos(Theta54)+D254*FMath::Sin(Theta54);
                    Art54.V.Add(Deb54+R054*N54);Art54.V.Add(Fin54+R154*N54);
                    Art54.N.Add(N54);Art54.N.Add(N54);
                    Art54.C.Add(Couleur54);Art54.C.Add(Couleur54);
                    const int A54=Index54+J54*2,B54=Index54+((J54+1)%Nb54)*2;
                    if(!Equipe54)Art54.T.Append({A54,B54,A54+1,B54,B54+1,A54+1});
                }
            };
            const FColor Fer54(54,44,37),Miel54(215,151,64),Corde54(203,166,107),Os54(255,235,191);
            const FColor Bois54(125,68,31),Cuir54(70,36,23),Botte54(40,28,21),Lin54(247,223,174);
            const FVector Etrave54=Piste54.Point(Avance54)-Origine54;
            const FRotator Cap54=(Piste54.Point(Avance54+280.)-Piste54.Point(Avance54-280.)).Rotation();
            // Le berceau suit la coque rigide. Deux patins, cinq traverses et des cales obliques.
            auto Chariot54=[&](double X54,double Y54,double Z54){
                return Etrave54+Cap54.RotateVector({X54,Y54,Z54});
            };
            const double Long54=Galere54?438.:267.,Large54=Galere54?158.:118.;
            for(int J54=-2;J54<=2;++J54){
                const double X54=Long54*.43*J54;
                Tige54(Chariot54(X54,-Large54,-3),Chariot54(X54,Large54,-3),14,14,Miel54);
                for(double Cote54:{-1.,1.}){
                    Tige54(Chariot54(X54,Cote54*Large54,-3),Chariot54(X54,Cote54*Large54*.58,55),12,10,Bois54);
                }
            }
            auto Appui54=[&](double S54,double V54){
                FVector AuSol54=Piste54.Ancrage(S54,V54);
                AuSol54.Z=Paysage.AltitudeVisuelle(FVector2D(AuSol54)/300.);
                return AuSol54-Origine54;
            };
            for(double Bord54:{-1.,1.}){
                const double YPatin54=Bord54*Large54*.86;
                Tige54(Chariot54(-Long54,YPatin54,-17),Chariot54(Long54,YPatin54,-17),16,16,Bois54);
                const double Voie54=Bord54*Piste54.FileBoeuf;
                const double Temps54=Avance54*(2.*PI/184.)+Bord54*.76;
                const double Hausse54=3.*FMath::Cos(2.*Temps54);
                const FVector Sol54=Appui54(Tete54,Voie54);
                const FRotator Sens54=(Piste54.Ancrage(Tete54+105.,Voie54)-Piste54.Ancrage(Tete54-105.,Voie54)).Rotation();
                const FColor Robe54=Bord54<0?FColor(155,76,37):FColor(187,121,68);
                const FColor Cou54=Bord54<0?FColor(99,47,24):FColor(126,65,35);
                auto Pied54=[&](double X54,double Y54,double Z54){return Sol54+Sens54.RotateVector({X54,Y54,Z54});};
                auto Ovale54=[&](FVector Centre54,FVector Rayons54,FColor C54,double Inclinaison54=0.,int Seg54=8){
                    // Même ordre de sommets que FLaine. La connectivité ne change jamais en marche.
                    static const FLaine Unite8=[](){FLaine U;U.Forme(FVector::ZeroVector,FVector::OneVector,FColor::White,FRotator::ZeroRotator,8);return U;}();
                    static const FLaine Unite12=[](){FLaine U;U.Forme(FVector::ZeroVector,FVector::OneVector,FColor::White,FRotator::ZeroRotator,12);return U;}();
                    const auto& Unite55=Seg54==12?Unite12:Unite8;
                    const FQuat Rotation55=(Sens54+FRotator(Inclinaison54,0,0)).Quaternion();
                    const auto Couleur55=FLinearColor::FromSRGBColor(C54);
                    const int Base55=Art54.V.Num();
                    for(const FVector& U55:Unite55.V){
                        Art54.V.Add(Centre54+Rotation55.RotateVector(U55*Rayons54));
                        Art54.N.Add(Rotation55.RotateVector((U55/Rayons54).GetSafeNormal()));
                        Art54.C.Add(Couleur55*float(.87+.13*U55.Z));
                    }
                    if(!Equipe54)for(int Index55:Unite55.T)Art54.T.Add(Base55+Index55);
                };
                // Barrel, haunches, muscular withers, folded dewlap, lowered forehead.
                Ovale54(Pied54(-4,0,113+Hausse54),{114,51,54},Robe54,1.,12);
                Ovale54(Pied54(-74,0,119+Hausse54),{52,51,50},Robe54);
                Ovale54(Pied54(57,0,124+Hausse54),{65,57,62},Cou54);
                Ovale54(Pied54(105,0,119+Hausse54),{60,39,44},Cou54,-15.);
                Ovale54(Pied54(100,0,88+Hausse54),{34,16,31},Cou54,-20.);
                const double H54=109+Hausse54*1.7;
                Ovale54(Pied54(149,0,H54),{40,32,35},Robe54,-28.);
                Ovale54(Pied54(172,0,H54-19),{25,25,26},Os54,-28.);
                Ovale54(Pied54(188,0,H54-28),{12,24,14},Fer54);
                const FVector Queue54=Pied54(-138,13.*FMath::Sin(Temps54),49);
                Tige54(Pied54(-105,0,138),Queue54,6,3,Robe54);
                Ovale54(Queue54,{8,7,17},Cou54);
                for(double Flanc54:{-1.,1.}){
                    Ovale54(Pied54(158,Flanc54*28,H54+3),{6,5,5},Botte54);
                    Ovale54(Pied54(121,Flanc54*35,H54+8),{16,20,7},Cou54);
                    const FVector Corne54=Pied54(141,Flanc54*59,H54+34);
                    Tige54(Pied54(143,Flanc54*19,H54+21),Corne54,12,8,Os54);
                    Tige54(Corne54,Pied54(163,Flanc54*78,H54+60),8,.5,Os54);
                    for(double Train54:{-1.,1.}){
                        const double Phase54=Temps54+(Flanc54<0?PI:0.)+(Train54<0?PI*.72:0.);
                        const double X54=Train54*73.,Y54=Flanc54*31.;
                        const double Pas54=FMath::Sin(Phase54)*32.,Leve54=FMath::Max(0.,FMath::Cos(Phase54))*20.;
                        const FVector Genou54=Pied54(X54+Train54*10+Pas54*.55,Y54,49+Leve54*.5);
                        const FVector Sabot54=Pied54(X54+Pas54,Y54,10+Leve54);
                        Ovale54(Pied54(X54,Y54,94+Hausse54),{32,24,44},Robe54);
                        Tige54(Pied54(X54,Y54,94),Genou54,22,12,Robe54);
                        Tige54(Genou54,Sabot54,12,8,Cou54);
                        Ovale54(Sabot54,{15,11,10},Botte54);
                    }
                }
                // Neck yoke with two iron-bound ends and a low towline to the bow.
                Tige54(Pied54(97,-75,158+Hausse54),Pied54(97,75,158+Hausse54),11,11,Bois54);
                for(double Flanc54:{-1.,1.}){
                    Tige54(Pied54(97,Flanc54*44,158+Hausse54),Pied54(102,Flanc54*30,84+Hausse54),7,6,Cuir54);
                    Ovale54(Pied54(97,Flanc54*71,158+Hausse54),{12,9,12},Miel54);
                }
                const FVector Noeud54=Pied54(-141,-Bord54*70,103);
                const FVector Proue54=Etrave54+Cap54.RotateVector({Galere54?554.:326.,-Bord54*68,87});
                Tige54(Pied54(97,-Bord54*70,158+Hausse54),Noeud54,5.,5.,Corde54);
                const FVector Mou54=(Noeud54+Proue54)*.5-FVector(0,0,11);
                Tige54(Noeud54,Mou54,5.,5.,Corde54);
                Tige54(Mou54,Proue54,5.,5.,Corde54);

                // Infantry on the flanks, both arms braced against a second line.
                const double Escorte54=Tete54-288.,Marche54=Avance54*(2.*PI/136.)+Bord54*.9;
                const double Bob54=4.*FMath::Cos(Marche54*2.);
                const FVector Base54=Appui54(Escorte54,Voie54);
                const FRotator Tangente54=(Piste54.Ancrage(Escorte54+52.,Voie54)-Piste54.Ancrage(Escorte54-52.,Voie54)).Rotation();
                auto Homme54=[&](double X54,double Y54,double Z54){return Base54+Tangente54.RotateVector({X54,Y54,Z54});};
                const FColor Tunique54=Jeu.Teinte(P.Camp);
                const FColor Acier54(157,157,150);
                Ovale54(Homme54(2,0,85+Bob54),{24,31,26},Tunique54);
                Ovale54(Homme54(16,0,120+Bob54),{23,34,41},Tunique54,-25.);
                Ovale54(Homme54(9,0,102+Bob54),{25,32,8},Cuir54);
                Ovale54(Homme54(35,0,161+Bob54),{18,17,20},Corde54);
                Ovale54(Homme54(33,0,172+Bob54),{21,22,18},Acier54);
                Ovale54(Homme54(33,0,170+Bob54),{22,23,5},Miel54);
                Tige54(Homme54(33,0,183+Bob54),Homme54(32,0,198+Bob54),10,1,Acier54);
                for(double Flanc54:{-1.,1.}){
                    const double D54=Flanc54*FMath::Sin(Marche54),Haut54=16.*FMath::Max(0.,Flanc54*FMath::Cos(Marche54));
                    const FVector Pli54=Homme54(8+16*D54,Flanc54*13,45+Haut54*.6);
                    const FVector Talon54=Homme54(29*D54,Flanc54*13,8+Haut54);
                    Tige54(Homme54(0,Flanc54*13,84+Bob54),Pli54,14,10,Fer54);
                    Tige54(Pli54,Talon54,11,7,Cuir54);
                    Ovale54(Talon54,{15,8,8},Botte54);
                    const FVector Coude54=Homme54(-9,Flanc54*36,116+Bob54);
                    const FVector Main54=Homme54(22,Flanc54*21,136+Bob54);
                    Tige54(Homme54(25,Flanc54*27,143+Bob54),Coude54,13,9,Lin54);
                    Tige54(Coude54,Main54,10,7,Cuir54);
                    Ovale54(Main54,{9,8,9},Corde54);
                    Tige54(Main54,Proue54,3.,3.,Corde54);
                }
            }
            if(!Equipe54){
                Equipe54=NewObject<UProceduralMeshComponent>(A);
                Equipe54->ComponentTags.Add(Tag54);
                Equipe54->SetupAttachment(A->GetRootComponent());
                Equipe54->SetAbsolute(true,true,true);
                Equipe54->SetMobility(EComponentMobility::Movable);
                Equipe54->SetCanEverAffectNavigation(false);
                Equipe54->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Equipe54->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/M_Relief.M_Relief")));
                Equipe54->SetRelativeLocation(Origine54);
                Equipe54->CreateMeshSection_LinearColor(0,Art54.V,Art54.T,Art54.N,{},Art54.C,{},false,false);
                Equipe54->RegisterComponent();
            }else{
                Equipe54->SetWorldLocation(Origine54);
                Equipe54->UpdateMeshSection_LinearColor(0,Art54.V,Art54.N,{},Art54.C,{},false);
            }
        }
    }
}
