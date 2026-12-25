// Theodosian land walls, Blachernai, Mese and the slopes above the Marmara.
// Local atlas coordinates. All plots outside the old centre have a playable footprint.
{
    const int32 OrigineX = FPaysage::CaseLocale(0,0) % Largeur;
    const int32 OrigineY = FPaysage::CaseLocale(0,0) / Largeur;
    auto CaseOuest=[](int X,int Y){return FPaysage::CaseLocale(X,Y);};
    auto Limite=[](int Y){
        if(Y<44)return 27+(44-Y)*2/3;
        if(Y<57)return 27-(Y-44)/3;
        return 23-(Y-57)/7;
    };
    auto Sud=[](int X){return 66+FMath::RoundToInt(16.*FMath::Pow(FMath::Clamp((42-X)/22.,0.,1.),1.8));};
    auto Nord=[](int X){return 26+FMath::Abs(X-39);};
    auto Cote=[](int X,int Y){
        const double Lykos=Y-44.-.55*(X-27.);
        const double Crete=415.*FMath::Exp(-FMath::Square((Y-34.)/9.))+275.*FMath::Exp(-FMath::Square((Y-59.)/8.));
        return FMath::RoundToInt(244.+Crete+77.*FMath::Sin(.4*X)-90.*FMath::Exp(-FMath::Square(Lykos/3.)));
    };
    for(int X=19;X<=49;++X)for(int Y=25;Y<=101;++Y){
        const int I=CaseOuest(X,Y);
        if(X<42 && Y>Sud(X)){
            Sol[I]=1;Hauteur[I]=-215;continue;
        }
        if((X>=42 && Y>=37) || Y<Nord(X) || X<Limite(Y))continue;
        const double F=FMath::Clamp((Sud(X)-Y)/6.,0.,1.);
        Hauteur[I]=FMath::RoundToInt(FMath::Lerp(155.,double(Cote(X,Y)),F));
        Sol[I]=0;
        Urbain[I]=(Y==47 || X==39 || (X>=36 && Y<=33));
    }
    auto PoserOuest=[&](int X,int Y,int Taille,const TCHAR* Nom,int Angle){
        const int I=CaseOuest(X,Y);
        const int Niveau=Hauteur[I];
        Ilots.Add({X+OrigineX,Y+OrigineY,Taille,Angle,Nom});
        for(int A=0;A<Taille;++A)for(int B=0;B<Taille;++B){
            const int J=CaseOuest(X+A,Y+B);
            Hauteur[J]=Niveau;
            Sol[J]=2; Monuments[J]=true;Urbain[J]=true;
        }
    };
    auto MurOuest=[&](int X,int Y,bool Tour,int Angle){
        const int I=CaseOuest(X,Y);
        if(Monuments[I] || Sol[I]==1)return;
        PoserOuest(X,Y,1,Tour?TEXT("Bastion"):TEXT("Courtine"),Angle);
    };
    for(int Y=26;Y<=82;++Y){
        const int X=Limite(Y);
        if(Y>Sud(X) || Y<Nord(X))continue;
        const bool Porte=Y==47||Y==64||Y==77;
        const int Niveau=Hauteur[CaseOuest(X,Y)];
        for(int D=1;D<=11;++D){
            int J=CaseOuest(X-D,Y);
            if(Sol[J]==1 || Monuments[J])continue;
            const bool Traverse=(Y>=43 && Y<=45)||Porte;
            const int Prof=(D>=8 && D<=10 && !Traverse)?(D==9?236:164):0;
            const double F=D/12.;
            const int Versant=FMath::RoundToInt(FMath::Lerp(double(Niveau),double(Hauteur[CaseOuest(X-12,Y)]),F));
            Hauteur[J]=FMath::Max(18,Versant-Prof);
            Sol[J]=0;
            Urbain[J]=Traverse;
        }
        for(int D:{0,5}){
            const int J=CaseOuest(X-D,Y);
            if(Monuments[J] || Sol[J]==1)continue;
            const bool Avant=D!=0;
            const bool Tour=!Porte && (Avant?Y%6==0:Y%6==3);
            // Les portes sont fermées dans la simulation après validation du terrain.
            PoserOuest(X-D,Y,1,Tour?TEXT("Bastion"):TEXT("Courtine"),90);
            Theodose.Add(J,FLigne{Avant,Tour,Porte});
            if(Porte)Sol[J]=0;
        }
    }
    for(int X=20;X<42;++X){
        const int Y=Sud(X);
        for(int B=Y;B>=Sud(X+1);--B)MurOuest(X,B,X%5==0 && Y==B,0);
    }
    for(int X=39;X<=49;++X){
        MurOuest(X,Nord(X),X%4==0,0);
        if(X<49)MurOuest(X,Nord(X)+1,false,90);
    }
    FRandomStream Quartier(14530529);
    const TCHAR* Styles[]={TEXT("MaisonOcre"),TEXT("MaisonRose"),TEXT("MaisonSaule"),TEXT("Konak"),TEXT("Yali"),TEXT("Han"),TEXT("Lokanta")};
    int Nombre=0;
    for(int Y=28;Y<78;Y+=3)for(int X=22+(Y%2);X<47;X+=3){
        if(X>=41 && Y>34)continue;
        if(Y>=42 && Y<=47 && X<=31)continue;
        if(Y==46 || Y==40 || Y==49 || (X>=36 && Y<=31))continue;
        if(X<Limite(Y)+2 || Y+2>=Sud(X+1) || Y<=Nord(X+1)+1)continue;
        bool Constructible = true;
        for (int A=0;A<2;++A) for (int B=0;B<2;++B){
            const int I=CaseOuest(X+A,Y+B);
            Constructible &= Sol[I]==0 && !Monuments[I];
        }
        if(!Constructible)continue;
        if(Quartier.FRand()>.83f){
            Jardins.Add(FIntPoint(X+OrigineX,Y+OrigineY));continue;
        }
        const int Facade=Quartier.RandRange(0,6);
        const int Orientation=90*Quartier.RandRange(0,3);
        if(X==40 && Y==58)continue; // dégagement de la rue vers le port
        PoserOuest(X,Y,2,Styles[Facade],Orientation);
        ++Nombre;
    }
    for(int X=28;X<=41;++X)for(int Y=46;Y<=50;++Y)Urbain[CaseOuest(X,Y)]=true;
    // Reserve piers, but leave the arcades between them traversable.
    for(int X=32;X<=40;X+=2){
        Sol[CaseOuest(X,40)]=2;
        Monuments[CaseOuest(X,40)]=true;
    }
    for(int X=39;X<=41;++X)for(int Y=29;Y<=31;++Y){
        const int I=CaseOuest(X,Y);
        Sol[I]=2;Monuments[I]=true;Hauteur[I]=630;
    }
    Sol[CaseOuest(37,49)]=2;
    Monuments[CaseOuest(37,49)]=true;
    UE_LOG(LogTemp,Display,TEXT("RTS_OUEST maisons=%d"),Nombre);
}