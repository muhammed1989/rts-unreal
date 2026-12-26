// Habillage de la carte. Ni les codes de cases, ni les hauteurs de simulation ne sont écrits ici.
namespace Relief44
{
bool Pont(EAspect Aspect)
{
    const int K=Atlas42::Id(Aspect);
    return K==0 || K==1 || K==3 || K==5 || K==7;
}

// Un axe empierré, des chemins qui se séparent au passage des villages et des pistes de rive.
float DistanceRoute(const FVector2D& Q,EAspect Aspect)
{
    const int K=Atlas42::Id(Aspect);
    const Atlas42::FRepere R(Largeur);
    const FVector2D P=R.Local(Q.X,Q.Y);
    const double X=P.X;
    const double U=FMath::Abs(X);
    const double Y=P.Y;
    const double Axe=K<0?AxeSentier(Q.X,Aspect)-R.OY:Atlas42::Route(K,X);
    const double Bord=FMath::PerlinNoise2D(Q*.28)*.65+FMath::PerlinNoise2D(Q*1.17)*.17;
    double Dist=FMath::Abs((Y-Axe)/R.SY+Bord);
    if(U>41)Dist+=FMath::Max(0.,U-41.)*.56;
    if(K>=0){
        const double Courbe=FMath::Sin(X*.14);
        if(U<42 && K!=4 && K!=8)
            Dist=FMath::Min(Dist,1.35*FMath::Abs((FMath::Abs(Y)-24.-3.*Courbe)/R.SY+Bord));
        // Raccords aux traversées secondaires, avec bifurcations progressives.
        if(U>20 && U<47 && FMath::Abs(Y)<27){
            const double T=FMath::Clamp(FMath::Abs(Y)/(24.+3.*Courbe),0.,1.);
            const double Lacet=38.-10.*T+1.9*FMath::Sin(8.*T+K);
            Dist=FMath::Min(Dist,1.45*FMath::Abs((U-Lacet)/R.SX+Bord)+FMath::Max(0.,FMath::Abs(Y)-24.-3.*Courbe));
        }
    }
    return float(Dist);
}

// Lisser les coins de la grille uniquement au contact de l'eau et des escarpements.
double Talus(const TArray<int>& Alt,const FVector2D& Q,double Z,float EauLocale,float Roche,float GueLocal)
{
    const float Poids=FMath::Max(EauLocale,Roche);
    if(Poids<.001f || GueLocal>.48f)return Z;
    const FVector2D Bruit(FMath::PerlinNoise2D(Q*.51),FMath::PerlinNoise2D(Q*.53+FVector2D(8.7,21.)));
    const FVector2D A=Q+Bruit*.49;
    const double Centre=Altitude(Alt,A.X,A.Y);
    const double Pente=.25*(Altitude(Alt,A.X+.78,A.Y)+Altitude(Alt,A.X-.78,A.Y)+
                              Altitude(Alt,A.X,A.Y-.78)+Altitude(Alt,A.X,A.Y+.78));
    const double Forme=FMath::Lerp(Centre,Pente,.54);
    const double Stries=FMath::PerlinNoise2D(Q*1.36)*FMath::Min(98.,FMath::Abs(Pente-Centre)*.65);
    const double Force=FMath::SmoothStep(.002f,.45f,Poids)*(1.-FMath::SmoothStep(.08f,.48f,GueLocal));
    return FMath::Lerp(Z,Forme+Stries,Force);
}

FLinearColor Terroir(FLinearColor Fond,const FVector2D& Q,EAspect Aspect,double Z,float BoisLocal,
    float EauLocale,float GueLocal,float Sentier,float Mine,float Roche)
{
    const int K=Atlas42::Id(Aspect);
    const bool Aride=K==4 || K==2 || K==8 || Aspect==EAspect::Plateaux;
    const float Grand=FMath::PerlinNoise2D(Q*.083+FVector2D(2.4,7.3));
    const float Tache=FMath::PerlinNoise2D(Q*.34+FVector2D(5.1,13.4));
    const float Grain=FMath::PerlinNoise2D(Q*1.43);
    const float Sec=FMath::SmoothStep(-.44f,.56f,Grand+.56f*Tache+.17f*Grain+(Aride?.22f:K==6?.29f:0.f));
    FLinearColor Prairie=FMath::Lerp(FLinearColor(.108,.203,.067),FLinearColor(.43,.321,.122),Sec);
    if(K==2 && Atlas42::FRepere(Largeur).Local(Q.X,Q.Y).Y<-6.)
        Prairie=FMath::Lerp(Prairie,FLinearColor(.46,.22,.11),.49f);
    if(K==4)Prairie=FMath::Lerp(FLinearColor(.35,.163,.069),FLinearColor(.73,.48,.26),Sec);
    if(K==9 || K==5)Prairie=FMath::Lerp(FLinearColor(.13,.236,.163),FLinearColor(.55,.465,.284),Sec);
    if(K==3 || K==7)Prairie=FMath::Lerp(FLinearColor(.089,.154,.064),FLinearColor(.354,.315,.135),Sec);
    if(K==9 && Z<90.)Prairie=FMath::Lerp(Prairie,FLinearColor(.57,.489,.305),.76f);
    const float Piste=DistanceRoute(Q,Aspect);
    const float Large=1.f-FMath::SmoothStep(.52f,1.54f,Piste+.24f*Grain);
    const float Roues=1.f-FMath::SmoothStep(.035f,.255f,FMath::Abs(Piste-.34f));
    const float Corps=1.f-FMath::SmoothStep(.28f,.91f,Piste+.13f*Tache);
    const float Usure=FMath::Max(Sentier,.33f*Large+.42f*Corps+.25f*Roues);
    const float Humide=FMath::SmoothStep(.018f,.46f,EauLocale)*(1.f-GueLocal);
    const float Humus=FMath::SmoothStep(.009f,.73f,BoisLocal);
    const float Cailloux=FMath::SmoothStep(.006f,.56f,FMath::Max(Roche,Mine));
    const float Ombre=1.f-.38f*Humus-.18f*Cailloux;
    FLinearColor Terre=FMath::Lerp(Fond,Prairie,.55f);
    Terre=FMath::Lerp(Terre,FLinearColor(.125,.108,.056),Humus*.46f);
    Terre=FMath::Lerp(Terre,Aride?FLinearColor(.35,.194,.095):FLinearColor(.24,.194,.132),Cailloux*.69f);
    Terre=FMath::Lerp(Terre,FLinearColor(.176,.15,.115),Humide*.84f);
    FLinearColor Poussiere=K==4?FLinearColor(.71,.431,.234):K==9?FLinearColor(.62,.54,.36):FLinearColor(.484,.347,.224);
    if(K==1){
        const double Joint=FMath::Min(FMath::Abs(FMath::Sin(8*Q.X+Grain)),FMath::Abs(FMath::Sin(12*Q.Y)));
        Poussiere=FLinearColor(.476,.41,.327)*(.70+.38*Joint);
    }
    Terre=FMath::Lerp(Terre,Poussiere,Usure*(1.f-.94f*Humide)*(1.f-.92f*Cailloux));
    if(GueLocal>.05f && Z>NiveauEau)Terre=FMath::Lerp(Terre,FLinearColor(.378,.289,.171),GueLocal);
    return Terre*(Ombre*(.98f+.28f*Grain+.16f*Tache));
}
}
