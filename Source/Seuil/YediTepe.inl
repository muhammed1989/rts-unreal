// Repère de la carte, nord en haut. Les profils sont tracés en cases du format
// standard et agrandis uniformément. Aucune coordonnée de la campagne ici.
namespace YediTepe
{
constexpr int Sud=-26, Nord=-39;
double Echelle(int W){return W==320?1.55:1.;}
struct FPoint { double Y,X; };
template<int N>
double Rive(const FPoint (&Profil)[N],double Y)
{
    if(Y<=Profil[0].Y)return Profil[0].X;
    for(int I=1;I<N;++I){
        if(Y>Profil[I].Y)continue;
        const auto& A=Profil[I-1];
        const auto& B=Profil[I];
        const auto& Avant=Profil[FMath::Max(0,I-2)];
        const auto& Apres=Profil[FMath::Min(N-1,I+1)];
        const double H=B.Y-A.Y,T=(Y-A.Y)/H;
        return FMath::CubicInterp(A.X,H*(B.X-Avant.X)/(B.Y-Avant.Y),
                                  B.X,H*(Apres.X-A.X)/(Apres.Y-A.Y),T);
    }
    return Profil[N-1].X;
}

struct FTepe { double X,Y,RX,RY,H; };
// De la pointe du Sérail aux hauteurs de l'ouest, avec une branche sud.
constexpr FTepe Collines[]={
    {-10,5,8,10,244}, {-19,1,9,8,285}, {-24,-7,9,9,321},
    {-33,-4,10,11,308}, {-39,-14,10,9,352}, {-46,-19,10,9,327},
    {-34,10,13,10,292}
};
double Croupes(FVector2D P,bool Grand)
{
    // Sur les petites cartes, condenser la ligne de crête devant le parvis ouest.
    const double X=Grand?P.X:(P.X+16.)*1.82-16.;
    const double Y=P.Y;
    double H=0.;
    for(const auto& C:Collines){
        const double U=(X-C.X+.28*(Y-C.Y))/C.RX,V=(Y-C.Y)/C.RY;
        const double A=FMath::Max(0.,1.-U*U-V*V);
        H+=C.H*A*A;
    }
    return H*(Grand?1.26:.85);
}

FDetroit Tracer(FVector2D P,bool Atlas,bool Grand,double Grain)
{
    const double X=P.X,Y=P.Y;
    // Profils ouest et est du détroit. Le cap s'arrondit vers Marmara.
    static constexpr FPoint Europe[]={
        {-70,71},{-55,56},{-49,44},{-42,26},{-35,15},{-27,6},
        {-21,-4},{-16,-16},{-13,-20},{-9,-11},{-6,-6},{-2,-2},
        {5,0},{11,-1},{16,-4},{20,-11},{24,-23},{30,-35}};
    static constexpr FPoint Asie[]={
        {-70,99},{-55,85},{-47,73},{-39,59},{-31,44},{-26,37},
        {-22,31},{-14,21},{-9,19},{-3,23},{4,26},{10,24},{15,26},
        {21,32},{27,41},{35,46},{43,60},{62,85},{80,109}};
    static constexpr FPoint Estuaire[]={
        {-56,-54},{-50,-56},{-46,-54},{-42,-57},{-36,-49},
        {-30,-39},{-25,-33},{-20,-28},{-15,-21},{-12,-15},{-10,-9}};
    const double Ecart=Atlas?1.7:0.;
    const double Sinuosite=1.6*Grain+.54*FMath::Sin(.67*Y);
    const double O=Rive(Europe,Y)+Sinuosite-Ecart;
    const double E=Rive(Asie,Y)+Sinuosite*.53+Ecart;
    const double Axe=Rive(Estuaire,Y)+.69*Grain-Ecart*.53;
    const double Demi=(1.68+2.52*FMath::SmoothStep(-49.,-15.,Y))*
                      FMath::SmoothStep(-56.,-50.,Y);
    const double Corne=FMath::Max(FMath::Abs(X-Axe)-Demi,Y+10.);
    const double Mer=23.8+2.1*FMath::Sin(.15*X)+1.2*FMath::Sin(.34*X)
        +8.*FMath::SmoothStep(43.,80.,-X)+Ecart+1.55*Grain;
    const double Cote=FMath::Min(O-X,Mer-Y);
    const double Sec=FMath::Min(FMath::Max(Cote,X-E),Corne);
    const bool EauLocale=Sec<0.;
    if(EauLocale)return {true,false,0.};

    // Dos allongés et vallons au nord. Le calcaire se lit sur les flancs,
    // les sommets restent végétalisés, sans aucun massif bloquant.
    const double Pli=.56+.25*FMath::Sin(.24*X+.18*Y+1.6*Grain)
                         +.19*FMath::Sin(.11*X-.38*Y+Grain);
    const double NordVert=FMath::SmoothStep(17.,41.,-Y);
    const double Galata=FMath::Square(FMath::Max(0.,1.-FMath::Square((X+14.)/10.)
                                                    -FMath::Square((Y+23.)/9.)));
    const double H=Croupes(P,Grand)+Galata*340.+(NordVert*465.+65.)*Pli*Pli;
    return {false,false,(65.+H+41.*Grain)*FMath::SmoothStep(0.,5.,Sec)};
}

// Les sentiers convergent vers les embarcadères, en amont du confluent.
double Chemin(FVector2D Q,int W)
{
    const FRepere R(W);
    const double S=Echelle(W);
    const double X=(Q.X-R.OX)/S,Y=(Q.Y-R.OY)/S;
    const double Base=43.5/R.SX/S;
    const double Ecart=FMath::Abs(X)-Base;
    const double Coude=3.1*FMath::Sin(.22*Y)+1.5*FMath::Sin(.41*Y);
    double D=FMath::Abs(Ecart+Coude+FMath::SmoothStep(0.,31.,-Y)*5.)
            +FMath::Max(0.,FMath::Max(Y,-42.-Y));
    for(int Passage:{Nord,Sud}){
        const double Lacet=FMath::Sin(.29*X)*1.25*FMath::SmoothStep(6.,15.,-X);
        D=FMath::Min(D,FMath::Abs(Y-Passage-Lacet)+FMath::Max(0.,FMath::Abs(X)-Base));
    }
    if(X<0){
        const double Voie=3.*FMath::Sin((X+Base)*.17);
        D=FMath::Min(D,FMath::Abs(Y-Voie)+FMath::Max(0.,FMath::Max(-Base-X,X+5.)));
        const double Versant=Y+13.+(X+24.)*.57+1.2*FMath::Sin(.27*X);
        D=FMath::Min(D,FMath::Abs(Versant)+FMath::Max(0.,FMath::Max(-44.-X,X+16.)));
    }
    return D*S;
}
}
