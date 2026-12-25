// Une seule section de rendu par matériau, même pour les fruits et les filons.
// La silhouette de chaque rameau se découpe sur un coeur sombre et irrégulier.
void Foliole(FGeometrie& G, const FVector& Pied, const FVector& Axe, const FVector& LargeurLocale, FLinearColor C)
{
    const FVector Dos = FVector::CrossProduct(Axe, LargeurLocale).GetSafeNormal();
    const FVector Milieu = Pied + Axe * .49 + FVector::UpVector * (Axe.Size() * .12);
    const int32 Debut = G.Ajouter(Pied, Dos, C * .48f);
    G.Ajouter(Milieu - LargeurLocale, (Dos - LargeurLocale.GetSafeNormal() * .41).GetSafeNormal(), C);
    G.Ajouter(Pied + Axe, Dos, C * 1.26f);
    G.Ajouter(Milieu + LargeurLocale, (Dos + LargeurLocale.GetSafeNormal() * .41).GetSafeNormal(), C * .80f);
    G.Triangle(Debut, Debut + 1, Debut + 2);
    G.Triangle(Debut, Debut + 2, Debut + 3);
}

void Bouquet(FGeometrie& G, FRandomStream& Alea, const FVector& Centre, const FVector& Rayons, FLinearColor Teinte)
{
    constexpr int32 N = 8;
    const double Rotation = Alea.FRandRange(0.f, 2.f * PI);
    const FLinearColor Base = Teinte * Alea.FRandRange(.74f, 1.08f);
    const int32 Debut = G.Ajouter(Centre - FVector(0,0,Rayons.Z*.69), -FVector::UpVector, Base * .22f);
    G.Ajouter(Centre + FVector(0,0,Rayons.Z*.74), FVector::UpVector, Base * .86f);
    for(int32 I = 0; I < N; ++I)
    {
        const double A = Rotation + 2. * PI * I / N;
        const FVector D(FMath::Cos(A), FMath::Sin(A), 0);
        const double R = Alea.FRandRange(.48f, .86f);
        G.Ajouter(Centre + Rayons * (D * R - FVector(0,0,.32)), D, Base * .31f);
        G.Ajouter(Centre + Rayons * (D * R * .92 + FVector(0,0,Alea.FRandRange(.15f,.55f))),
            (D + FVector::UpVector).GetSafeNormal(), Base * Alea.FRandRange(.39f,.79f));
    }
    for(int32 I = 0; I < N; ++I)
    {
        const int32 P = Debut + 2 + I*2, Q = Debut + 2 + ((I+1)%N)*2;
        G.Triangle(Debut,Q,P);
        G.Triangle(P,Q,Q+1);
        G.Triangle(P,Q+1,P+1);
        G.Triangle(P+1,Q+1,Debut+1);
        const double Angle = Rotation + I * 2.399963;
        const FVector D(FMath::Cos(Angle), FMath::Sin(Angle), 0), T(-D.Y,D.X,0);
        const double Z = (I-2)*.138 + Alea.FRandRange(-.09f,.09f);
        const FVector Attache = Centre + Rayons * (D * (.56-.35*Z) + FVector(0,0,Z*.84));
        for(int32 J : {-1,1})
        {
            const double Pente = Z*.68 + Alea.FRandRange(-.27f,.43f);
            const FVector Axe = Rayons * (D + T*(J*.54) + FVector(0,0,Pente)) * Alea.FRandRange(.37f,.72f);
            const FVector Bord = FVector::CrossProduct(FVector::UpVector,Axe) * Alea.FRandRange(.26f,.48f);
            const FLinearColor Ton = FMath::Lerp(Base,FLinearColor(.34f,.39f,.069f),Alea.FRandRange(.01f,.24f));
            Foliole(G,Attache,Axe,Bord,Ton*float(.86+Z*.58));
        }
    }
}

// Grenades en grappes, avec le calice sec en bout de fruit.
void Fruit(FGeometrie& G, FVector P, double R, FLinearColor C)
{
    const int32 D = G.Ajouter(P-FVector(0,0,R),-FVector::UpVector,C*.42f);
    G.Ajouter(P+FVector(0,0,R),FVector::UpVector,C*1.35f);
    for(int I=0;I<6;++I){
        const double A=PI*I/3.;
        const FVector Axe(FMath::Cos(A),FMath::Sin(A),0);
        G.Ajouter(P+Axe*R,Axe,C);
    }
    for(int I=0;I<6;++I){
        const int A=D+I+2,B=D+(I+1)%6+2;
        G.Triangle(D,B,A);
        G.Triangle(D+1,A,B);
    }
    const FVector Haut=P+FVector(0,0,R);
    Facette(G,Haut-FVector(R*.25,0,1),Haut+FVector(R*.22,0,0),Haut+FVector(0,1,R*.39),FLinearColor(.24f,.071f,.015f));
}

void Grenadier(FGeometrie& G, FRandomStream& Alea, FVector Pied, double Rayon)
{
    const FLinearColor BoisSec(.183f,.083f,.028f);
    for(int I=0;I<8;++I){
        const double A=I*2.399963 + Alea.FRandRange(-.2f,.2f);
        const FVector D(FMath::Cos(A),FMath::Sin(A),0), T(-D.Y,D.X,0);
        const FVector Coude=Pied+(D*.21+FVector(0,0,.49))*Rayon;
        const FVector Bout=Pied+(D*Alea.FRandRange(.37f,.79f)+FVector(0,0,Alea.FRandRange(.73f,1.42f)))*Rayon;
        Rameau(G,Pied,Coude,Rayon*.052,Rayon*.035,BoisSec);
        Rameau(G,Coude,Bout,Rayon*.035,.8,BoisSec);
        const FLinearColor Vert=FMath::Lerp(FLinearColor(.025f,.093f,.015f),FLinearColor(.19f,.32f,.039f),Alea.FRand());
        Bouquet(G,Alea,Bout,FVector(.53,.46,.54)*Rayon,Vert);
        const FVector Grappe=Bout+D*(Rayon*.39)+FVector(0,0,Rayon*.15);
        for(int S:{-1,1}){
            const FVector Q=Grappe+T*(Rayon*.092*S)+FVector(0,0,Rayon*.06*S);
            Fruit(G,Q,Rayon*Alea.FRandRange(.097f,.145f),S<0?FLinearColor(.78f,.029f,.014f):FLinearColor(.61f,.075f,.009f));
        }
    }
}

// Affleurement incliné. Les deux lèvres de la fissure sont communes aux
// faces voisines pour que la veine épouse la cassure, sans décalque flottant.
void Affleurement(FGeometrie& G, FRandomStream& Alea, FVector Pied, double Rayon, bool Dore, double Azimut)
{
    constexpr int N=10;
    FVector Anneaux[6][N];
    const FVector Sens(FMath::Cos(Azimut),FMath::Sin(Azimut),0);
    const FVector Normal(-Sens.Y,Sens.X,0);
    const double H=Rayon*Alea.FRandRange(.76f,1.52f);
    const FLinearColor Fond=Dore?FLinearColor(.167f,.155f,.144f):FLinearColor(.324f,.341f,.36f);
    for(int I=0;I<N;++I){
        const double A=2.*PI*I/N;
        const double U=FMath::Cos(A), V=FMath::Sin(A);
        const FVector Bord=(Sens*U+Normal*(V*.72))*Rayon*Alea.FRandRange(.80f,1.18f);
        const double Niveau=.49+.17*V+Alea.FRandRange(-.16f,.16f);
        const double Epaisseur=Alea.FRandRange(.03f,.127f);
        Anneaux[0][I]=Pied+Bord*.86-FVector(0,0,H*.36);
        Anneaux[1][I]=Pied+Bord+FVector(0,0,H*Niveau);
        Anneaux[2][I]=Anneaux[1][I]-Bord*.046+FVector(0,0,H*Epaisseur*.45);
        Anneaux[3][I]=Anneaux[1][I]-Bord*.11+FVector(0,0,H*Epaisseur);
        Anneaux[4][I]=Pied+Bord*.67+FVector(0,0,H*(.86+.17*V));
        Anneaux[5][I]=Pied+Bord*.47+FVector(0,0,H*(.95+.19*V+.07*U));
    }
    for(int I=0;I<N;++I){
        const int J=(I+1)%N;
        for(int K=0;K<5;++K){
            const FLinearColor C=K==1 && Dore ? FLinearColor(.94f,.43f,.029f)
                : K==2 && Dore ? FLinearColor(.99f,.72f,.196f)
                : Fond*((K==1?.37f:K==2?.59f:K==0?.72f:1.04f)*Alea.FRandRange(.72f,1.23f));
            Facette(G,Anneaux[K][I],Anneaux[K][J],Anneaux[K+1][J],C);
            Facette(G,Anneaux[K][I],Anneaux[K+1][J],Anneaux[K+1][I],C*Alea.FRandRange(.87f,1.14f));
        }
        const FVector Sommet=Pied+FVector(0,0,H);
        Facette(G,Anneaux[5][I],Anneaux[5][J],Sommet,Fond*Alea.FRandRange(.89f,1.21f));
        if(Dore && (I==1 || I==6)){
            const FVector Z(0,0,1.1);
            const FVector Fente=FMath::Lerp(Anneaux[5][I],Anneaux[5][J],.31);
            Facette(G,Anneaux[5][I]+Z,Fente+Z,Sommet+Z,FLinearColor(.9f,.53f,.065f));
            Facette(G,Anneaux[3][I]+Z,Fente+Z,Anneaux[5][I]+Z,FLinearColor(.91f,.48f,.036f));
        }
    }
}

// Croissance au pied des deux courtines et sur le glacis. Faible hauteur
// pour conserver les jambes des fantassins visibles en contre-plongée.
void Glacis(FGeometrie& G, const TArray<int32>& Hauteur, int X, int Y)
{
    constexpr int Origine=FPaysage::CaseLocale(0,0);
    const int Rang=Y-Origine/Largeur;
    if(Rang<29 || Rang>75)return;
    const FVector2D Cellule(X,Y);
    const double D=DistanceEnceinte(Cellule);
    if(D<.5 || D>21.5 || (D>6.5 && D<10.5))return;
    if(D<11. && ((Rang>=43 && Rang<=45)||Rang==47||Rang==64))return;
    const bool PiedMur=D<1.6 || (D>5.4 && D<6.4);
    FRandomStream Prairie(Index(X,Y)+145300);
    const float Densite=FMath::PerlinNoise2D(Cellule*.39);
    if(!PiedMur && Densite<-.14f)return;
    const int Nombre=PiedMur?12:5+FMath::RoundToInt(Densite*9);
    for(int I=0;I<Nombre;++I){
        const FVector2D Q=Cellule + FVector2D(Prairie.FRandRange(-.48f,.48f),Prairie.FRandRange(-.48f,.48f));
        if(PisteOuest(Q)>.23f)continue;
        const double Z=Relief(Hauteur,Q);
        if(Z<NiveauEau+20.)continue;
        const FVector P(Q*Pas,Z-3.);
        if(I==0 && PiedMur && Densite>-.12f){
            Bouquet(G,Prairie,P+FVector(0,0,24),FVector(42,65,41),FLinearColor(.107f,.176f,.039f));
        }
        const float Sec=Prairie.FRand();
        const FLinearColor Pointe=FMath::Lerp(FLinearColor(.24f,.32f,.048f),FLinearColor(.63f,.44f,.153f),Sec);
        for(int J=0;J<6;++J){
            const double A=J*2.399963+Sec*PI;
            const FVector R(FMath::Cos(A),FMath::Sin(A),0);
            const FVector Racine=P+R*Prairie.FRandRange(2.f,14.f);
            const FVector Bout=Racine+R*11.+FVector(3,4,Prairie.FRandRange(16.f,44.f));
            const FVector Normale(-.6,.0,.8);
            const int Debut=G.Ajouter(Racine,Normale,FLinearColor(.059f,.082f,.018f));
            G.Ajouter(Racine+FVector(1,5,0),Normale,Pointe*.52f);
            G.Ajouter(Bout,Normale,Pointe);
            G.Triangle(Debut,Debut+2,Debut+1);
            if(J==0 && Sec>.66f)
                Facette(G,Bout-FVector(0,1.8,4),Bout+FVector(1,1,11),Bout+FVector(0,2,0),FLinearColor(.69f,.49f,.19f));
        }
    }
}
