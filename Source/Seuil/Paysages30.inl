// Massifs stratifiés. Une face de taille claire pour la pierre, un filon
// discontinu qui traverse le sommet pour l'or. Dimensions en centimètres.
void Strate30(FGeometrie& G, FRandomStream& Flux, FVector Centre, double Azimut,
              double Rayon, double H, bool Doree, bool FalaiseLocale)
{
    const FVector U(FMath::Cos(Azimut),FMath::Sin(Azimut),0);
    const FVector V(-U.Y,U.X,0), Z=FVector::UpVector;
    const FLinearColor Fond=Doree ? FLinearColor(.178f,.154f,.137f) :
        (FalaiseLocale ? FLinearColor(.327f,.272f,.218f) : FLinearColor(.48f,.506f,.522f));
    const FLinearColor Ambre(.99f,.49f,.026f), Reflet(1.f,.812f,.268f);
    const FVector2D Plan[]={{-1,-.38},{-.65,-.69},{.12,-.64},{.94,-.48},
                            {1,.19},{.55,.61},{-.53,.67},{-.94,.42}};
    FVector Rangs[5][8];
    const FVector Dessus=Centre+Z*H+V*(Rayon*.14);
    for(int K=0;K<8;++K)
    {
        const FVector2D D=Plan[K];
        const FVector Bord=(U*D.X+V*D.Y)*(Rayon*Flux.FRandRange(.88f,1.12f));
        const double Coupe=H*(.41+.20*D.X+Flux.FRandRange(-.08f,.08f));
        Rangs[0][K]=Centre+Bord-Z*(H*.52);
        Rangs[1][K]=Centre+Bord*.95+Z*Coupe;
        Rangs[2][K]=Centre+Bord*.89+Z*(Coupe+.105*H);
        Rangs[3][K]=Centre+Bord*.83+Z*(H*(.77+.22*D.Y));
        Rangs[4][K]=Dessus+Bord*.64+Z*(H*(.18*D.Y-.08+.05*D.X));
    }
    const float Tons[]={.56f,.36f,.81f,1.13f};
    for(int K=0;K<8;++K)
    {
        const int J=(K+1)%8;
        for(int Etage=0;Etage<4;++Etage)
        {
            const FLinearColor C=(Doree && Etage==1 && K!=5)?Ambre: Fond*(Tons[Etage]*Flux.FRandRange(.78f,1.16f));
            Facette(G,Rangs[Etage][K],Rangs[Etage][J],Rangs[Etage+1][J],C);
            Facette(G,Rangs[Etage][K],Rangs[Etage+1][J],Rangs[Etage+1][K],Doree && Etage==1?Reflet:C*.94f);
        }
        const FVector A=Rangs[4][K],B=Rangs[4][J];
        Facette(G,A,B,Dessus,Fond*Flux.FRandRange(.89f,1.22f));
        if(Doree && (K==0 || K==3 || K==6))
        {
            const FVector Trace=FMath::Lerp(A,B,.52);
            const FVector Haut=Z*1.35;
            Facette(G,A+Haut,Trace+Haut,Dessus+Haut,Reflet);
            Facette(G,Rangs[3][K]+Haut,Trace+Haut,A+Haut,Ambre);
        }
    }
}

// Sous-bois et petites clairières fleuries, indépendants du hasard de simulation.
void Prairie30(FGeometrie& G,const TArray<int32>& Alt,int X,int Y,bool Bordure)
{
    const FVector2D CasePrairie(X,Y);
    const float Tache=FMath::PerlinNoise2D(CasePrairie*.27+FVector2D(8.7,1.3));
    if(!Bordure && Tache<.34f)return;
    FRandomStream Flux(Index(X,Y)+35823);
    if(Flux.FRand()>(Bordure?.56f:.25f))return;
    const FLinearColor Fleurs=Tache>.46f ? FLinearColor(.61f,.41f,.59f) : FLinearColor(.86f,.72f,.42f);
    for(int K=0;K<9;++K)
    {
        const FVector2D Q=CasePrairie+FVector2D(Flux.FRandRange(-.39f,.39f),Flux.FRandRange(-.29f,.29f));
        const double SolLocal=Relief(Alt,Q);
        if(SolLocal<NiveauEau+26.)continue;
        const FVector Pied(Q*Pas,SolLocal-4.);
        const FVector Cime=Pied+FVector(6,2,Flux.FRandRange(17.f,36.f));
        const FVector Aile(4,3,0);
        Facette(G,Pied-Aile,Pied+Aile,Cime,FLinearColor(.116f,.219f,.039f));
        if(K%3==0 || !Bordure)
        {
            const FVector A(6,0,1),B(0,5,0);
            Facette(G,Cime-A,Cime-B,Cime+A,Fleurs);
            Facette(G,Cime+A,Cime+B,Cime-A,Fleurs*.78f);
        }
    }
}
