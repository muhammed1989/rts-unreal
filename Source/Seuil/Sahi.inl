// Construction dans le repère du canon (+Y vers la bouche). Le recul entraîne tout l'affût.
FLaine Habillage;
Habillage.Fanion(A);
const FColor Chene(111,55,29),Noyer(74,38,25),Laiton(224,167,68),Email(10,133,138);
auto FaceSahi=[&](FVector Orig,FVector U,FVector V,FColor Teinte){
    const int Base=Habillage.V.Num();
    FVector Normale=FVector::CrossProduct(U,V).GetSafeNormal();
    for(FVector Point:{Orig,Orig+U,Orig+U+V,Orig+V}){
        Habillage.V.Add(Point);
        Habillage.N.Add(Normale);
        Habillage.C.Add(FLinearColor::FromSRGBColor(Teinte));
    }
    Habillage.T.Append({Base,Base+2,Base+1,Base,Base+3,Base+2});
};
auto PoutreSahi=[&](FVector Deb,FVector Fin,double Rayon,FColor Teinte){
    const FVector Longueur=Fin-Deb;
    FVector Largeur,Hauteur;
    Longueur.GetSafeNormal().FindBestAxisVectors(Largeur,Hauteur);
    Hauteur=FVector::CrossProduct(Longueur.GetSafeNormal(),Largeur);
    Largeur*=Rayon;Hauteur*=Rayon;
    for(int Sens:{-1,1}){
        FaceSahi(Deb+Largeur*Sens-Hauteur*Sens,Hauteur*(2.*Sens),Longueur,Teinte);
        FaceSahi(Deb+Hauteur*Sens+Largeur*Sens,Largeur*(-2.*Sens),Longueur,Teinte);
        FaceSahi((Sens==1?Fin:Deb)-Largeur-Hauteur*Sens,Largeur*2.,Hauteur*(2.*Sens),Teinte);
    }
};
for(double Main:{-1.,1.}){
    const FVector Sommet(49.*Main,-38.,174.);
    PoutreSahi({42.*Main,-133.,23.},{42.*Main,43.,77.},7.,Noyer);
    PoutreSahi({42.*Main,-120.,30.},Sommet,6.,Chene);
    PoutreSahi({47.*Main,26.,74.},Sommet,6.,Chene);
    PoutreSahi({49.*Main,-38.,67.},Sommet,5.,Noyer);
    Habillage.Forme(Sommet+FVector(Main*7.,0,0),{4,5,5},Laiton);
}
PoutreSahi({-64,-38,169},{64,-38,169},7.,Chene);
PoutreSahi({-34,-38,169},{34,-38,169},7.6,Email);
for(double X:{-33.,0.,33.})PoutreSahi({X-2.,-38,169},{X+2.,-38,169},8.,Laiton);
// Les bagues restent ouvertes et s'arrêtent en retrait de la bouche.
auto BagueSahi=[&](double Y,double Rayon,double Demi,FColor Teinte){
    const FVector Axe=FVector(0,1,.21).GetSafeNormal();
    const FVector Milieu(0,Y,111.+.21*Y);
    auto Delta=[&](int J){
        const double Angle=J*PI/16.;
        return (FVector(1,0,0)*FMath::Cos(Angle)+FVector::CrossProduct(Axe,FVector(1,0,0))*FMath::Sin(Angle))*Rayon;
    };
    for(int J=0;J<32;++J){
        const FVector R=Delta(J),Arc=Delta(J+1)-R;
        FaceSahi(Milieu+R-Axe*Demi,Arc,Axe*(2.*Demi),Teinte);
        FaceSahi(Milieu+R+Axe*Demi,Arc,-R*.18,Laiton);
        FaceSahi(Milieu+R-Axe*Demi,-R*.18,Arc,Laiton);
    }
};
for(double Y:{-62.,23.,122.}){
    const double Rayon=Y<0?37.:Y<50?32.:29.;
    BagueSahi(Y,Rayon,8.,Email);
    for(double Bord:{-8.,8.})BagueSahi(Y+Bord,Rayon+1.,1.8,Laiton);
}
Habillage.Fixer(A);
