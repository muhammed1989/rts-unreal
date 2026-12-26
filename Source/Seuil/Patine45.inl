// Deux territoires seulement. Les positions des dépôts, du réseau et de Recast restent celles d'Atlas42.
namespace Relief45
{
constexpr int32 ResolutionSol=3;
bool Pilote(EAspect A){const int K=Atlas42::Id(A);return K==0 || K==4;}

FLinearColor Patine(FLinearColor Fond,const FVector2D& Q,EAspect A,float EauLocale,float Roche,float CouvertLocal)
{
    const bool Canyon=Atlas42::Id(A)==4;
    const Atlas42::FRepere R(Largeur);
    const auto P=R.Local(Q.X,Q.Y);
    const double X=FMath::Abs(P.X),Y=P.Y;
    const float Plaque=FMath::PerlinNoise2D(Q*.043+FVector2D(3.21,17.1));
    const float Lande=FMath::PerlinNoise2D(Q*.132+FVector2D(23.4,8.5));
    const float Sol=FMath::PerlinNoise2D(Q*.76);
    const float Usure=.55f*Lande+.16f*Sol;
    const float T=FMath::SmoothStep(-.56f,.6f,Plaque+Usure);
    const auto Clair=Canyon?FLinearColor(.71f,.445f,.215f):FLinearColor(.52f,.435f,.174f);
    const auto Sombre=Canyon?FLinearColor(.38f,.178f,.08f):FLinearColor(.07f,.151f,.055f);
    const auto Prairie=FMath::Lerp(Sombre,Clair,T);
    const float LibreSol=(1-FMath::SmoothStep(.01f,.55f,Roche))*(1-FMath::SmoothStep(.04f,.78f,CouvertLocal));
    auto C=FMath::Lerp(Fond,Prairie,.48f*LibreSol);
    // Chaque sentier secondaire rejoint l'axe à l'extérieur du gisement et s'estompe au front de taille.
    const int K=Atlas42::Id(A);
    const double Tournant=FMath::Clamp((11.-X)/5.5,0.,1.);
    const double Piste=Atlas42::Route(K,P.X);
    const double Lacet=FMath::Lerp(Piste,-3.85,Tournant*Tournant*(3.-2.*Tournant));
    double D=FMath::Abs((Y-Piste)/R.SY+Usure);
    if(X<11 && X>4.5)D=FMath::Min(D,1.33*FMath::Abs((Y-Lacet)/R.SY+Usure));
    // Chemins bordant les halles secondaires, en dehors du parvis.
    if(X>31 && X<46 && FMath::Abs(Y)<18*R.SY){
        const double Acces=35.5+7.7*FMath::SmoothStep(0.,16.,FMath::Abs(Y)/R.SY);
        D=FMath::Min(D,1.44*FMath::Abs((X-Acces)/R.SX+Usure));
    }
    if(A==EAspect::SeptCollines)D=Atlas42::YediTepe::Chemin(Q,Largeur)*1.46+Usure*.57;
    const float Route=1.f-FMath::SmoothStep(.33f,1.42f,float(D)+Sol*.24f);
    const float Orniere=1.f-FMath::SmoothStep(.04f,.21f,FMath::Abs(float(D)-.41f));
    const auto Poussiere=Canyon?FLinearColor(.78f,.537f,.316f):FLinearColor(.605f,.462f,.29f);
    const float Centre=1.f-FMath::SmoothStep(42.f,45.f,float(X));
    C=FMath::Lerp(C,Poussiere*(1.f-.18f*Orniere+.21f*Sol),Centre*Route*LibreSol*.86f);
    const float Rive=FMath::SmoothStep(.001f,.14f,EauLocale+.012f*Sol);
    const float Humide=FMath::SmoothStep(.16f,.48f,EauLocale+.085f*Lande);
    const auto Plage=FMath::Lerp(Canyon?FLinearColor(.52f,.321f,.136f):FLinearColor(.351f,.301f,.188f),
                                  FLinearColor(.096f,.079f,.049f),Humide);
    return FMath::Lerp(C,Plage*(.91f+.29f*Sol),Rive*.9f);
}

}
