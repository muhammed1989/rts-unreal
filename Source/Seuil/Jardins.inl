// Jardins du promontoire. Coordonnées locales de la campagne, en cases.
// Les massifs longent les murs. Le milieu des voies reste libre.
{
    FRandomStream JardinImperial(1453);
    const FLinearColor Chaux(.54f,.414f,.267f), Brique(.39f,.128f,.059f);
    auto ParterreImperial = [&](double Est, double Sud, bool Vertical, int32 Rang, double Port)
    {
        const FVector2D Q(Est+52.,Sud+21.);
        const FVector Axe = Vertical ? FVector(0,1,0) : FVector(1,0,0);
        const FVector Travers(-Axe.Y,Axe.X,0);
        const double Orientation = Vertical ? HALF_PI : 0.;
        const FVector Pied(Q.X*Pas,Q.Y*Pas,Relief(Hauteur,Q));
        FByzance JardinByz{Futaie,Pied};
        // Deux lits de maçonnerie et une couvertine en terre cuite.
        JardinByz.Blocage(0,0,-94,266,84,119,Chaux,Orientation);
        JardinByz.Blocage(0,0,25,270,88,7,Brique,Orientation);
        JardinByz.Blocage(0,0,32,274,92,6,Chaux,Orientation);
        JardinByz.Blocage(0,0,38,253,73,3,FLinearColor(.096f,.052f,.023f),Orientation);
        if(Port>0.)
            Arbre(Futaie,JardinImperial,Pied+FVector(0,0,37),Port,true,Aspect);
        for(int32 N=-3;N<=3;++N)
        {
            if(!N && Port>0.)continue;
            const FVector Racine=Pied+Axe*(N*35.)+FVector(0,0,51);
            const FLinearColor Feuille=FMath::Lerp(FLinearColor(.046f,.133f,.027f),
                FLinearColor(.28f,.36f,.076f),JardinImperial.FRandRange(.12f,.85f));
            Bouquet(Futaie,JardinImperial,Racine,FVector(31,30,25),Feuille);
            if((N+Rang)%3==0)
            {
                const FLinearColor Fleur=Rang%2 ? FLinearColor(.77f,.38f,.085f) : FLinearColor(.69f,.22f,.19f);
                Bouquet(Futaie,JardinImperial,Racine+Travers*11.+FVector(0,0,21),FVector(13,11,8),Fleur);
            }
        }
    };
    // Au levant du palais, une allée descend par degrés vers la mer.
    for(int32 N=0;N<6;++N)
        ParterreImperial(81.31,50.85+N,true,N,N%2==0?.62+.035*N:0.);
    // Côté nord de Sainte-Sophie, interrompre les plantations devant les rues.
    for(int32 N : {0,1,3,4,5})
        ParterreImperial(73.+N,45.31,false,N,(N==0||N==5)?.58:0.);
    // Les deux dernières plates-bandes encadrent la descente vers le port.
    ParterreImperial(80.31,61.,true,1,.48);
    ParterreImperial(80.31,62.,true,2,0.);
}
