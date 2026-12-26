// Profils en couleurs linéaires. Coordonnées locales en cases, hauteurs en centimètres.
namespace Atlas42
{
struct FClimat
{
    const TCHAR* Nom;
    FLinearColor Sol, Roc, Soleil, Ciel;
    float Brume;
    int Arbres; // densité relative des bosquets
};
const FClimat Profils[]={
    {TEXT("Istanbul · Le Bosphore"),{.28f,.32f,.115f},{.53f,.44f,.32f},{1,.82f,.59f},{.60f,.78f,1},.006f,120},
    {TEXT("Rome · Sept Collines"),{.37f,.31f,.112f},{.45f,.31f,.20f},{1,.85f,.66f},{.67f,.80f,.99f},.005f,110},
    {TEXT("Cordoue · Sierra Morena"),{.365f,.29f,.097f},{.44f,.207f,.104f},{1,.84f,.62f},{.61f,.76f,1},.004f,145},
    {TEXT("Kyoto · Vallée des érables"),{.235f,.295f,.118f},{.28f,.295f,.254f},{1,.91f,.78f},{.67f,.79f,.96f},.016f,235},
    {TEXT("Pétra · Canyon rouge"),{.58f,.365f,.19f},{.52f,.184f,.078f},{1,.80f,.62f},{.74f,.81f,1},.004f,22},
    {TEXT("Venise · La Lagune"),{.35f,.352f,.19f},{.415f,.405f,.31f},{1,.95f,.8f},{.56f,.80f,1},.012f,90},
    {TEXT("Samarcande · Route de la Soie"),{.46f,.354f,.112f},{.34f,.31f,.28f},{1,.87f,.69f},{.54f,.74f,1},.005f,55},
    {TEXT("Carcassonne · L’Aude"),{.202f,.32f,.098f},{.36f,.34f,.275f},{1,.93f,.8f},{.65f,.81f,1},.007f,220},
    {TEXT("Gondar · Hauts plateaux"),{.341f,.278f,.088f},{.315f,.202f,.134f},{1,.81f,.63f},{.65f,.80f,1},.007f,90},
    {TEXT("Mont-Saint-Michel · La Baie"),{.313f,.345f,.216f},{.28f,.30f,.297f},{.96f,.965f,1},{.59f,.77f,.94f},.015f,85}
};
constexpr int Debut=7;
int Id(EAspect A){return A==EAspect::SeptCollines?0:int(A)-int(EAspect::Historique);}
const FClimat* Profil(EAspect A){return Id(A)>=0 && Id(A)<int(UE_ARRAY_COUNT(Profils))?&Profils[Id(A)]:nullptr;}

struct FRepere
{
    double OX,OY,SX,SY;
    FRepere(int W):OX(W==320?155.5:107.5),OY(W==320?90:63),SX(W==320?87./183.:1.),SY(63./OY){}
    FVector2D Local(double X,double Y)const{return {(X-OX)*SX,(Y-OY)*SY};}
};
double Route(int K,double X)
{
    switch(K){
    case 1:return 4.*FMath::Sin(.138*X);
    case 3:return 2.8*FMath::Sin(.16*X);
    case 7:return 4.*FMath::Sin(.18*X);
    case 9:return 8.*FMath::Sin(.124*X);
    default:return 1.8*FMath::Sin(.17*X);
    }
}
// Une seule échelle pour les deux axes. Les centres des camps restent ceux de
// FPaysage. Les distances côtières ne dépendent pas de la taille des clairières.
struct FDetroit
{
    bool Mer, Passage;
    double Altitude;
};

FDetroit Bosphore(FVector2D P,bool Atlas,double Grain)
{
    const double X=P.X,Y=P.Y;
    // Le chenal s'élargit vers Haydarpasa et se resserre au nord de la pointe.
    // Les deux rives ont des caps distincts. Dans ces unités 25 cases environ
    // représentent la sortie sud, et 7 l'embouchure de la Corne d'Or.
    const double Sud=FMath::SmoothStep(-36.,8.,Y);
    const double Axe=1.2+5.4*FMath::Sin(.102*Y+.32)+2.*FMath::Sin(.19*Y)
                     + (Atlas ? -2. : 1.) + .65*Grain;
    const double Rayon=7.6+5.1*Sud+.65*FMath::Sin(.23*Y)+.44*Grain;
    const double Ouest=Axe-Rayon-3.4*FMath::SmoothStep(4.,17.,Y);
    const double Est=Axe+Rayon+1.6*FMath::Sin(.31*Y+.8);
    const bool Canal=X>=Ouest && X<=Est;

    // Eyüp, les deux coudes de l'estuaire, Galata et la pointe du Sérail.
    const double T=FMath::Clamp((-X-10.)/62.,0.,1.);
    const double Chenal=-12.-31.*T-9.*FMath::Sin(3.14159*T)+2.6*FMath::Sin(6.28*T)-1.4*FMath::Sin(12.56*T)
                         +.65*Grain+(Atlas?3.*T:0.);
    const double Demi=(3.55-1.85*T+.32*FMath::Sin(18.*T))*
                      FMath::Sqrt(FMath::Clamp((X+73.)*.18,0.,1.));
    const bool Corne=X<0 && FMath::Abs(Y-Chenal)<Demi;
    // Une presqu'île profonde et deux baies distinctes, sans découpe au droit des halls.
    const double Cote=18.+24.*FMath::SmoothStep(10.,55.,FMath::Abs(X))
        +4.6*FMath::Sin(X*.105)+1.4*FMath::Sin(X*.29)+2.4*Grain
        +(X>0?7.:0.)+(Atlas?6.:0.);
    const bool Marmara=Y>Cote;
    const double Galata=FMath::Max(0.,1.-FVector2D(X+20.,Y+23.).Size()/13.);
    const double Scutari=FMath::Max(0.,1.-FVector2D(X-31.,Y+30.).Size()/18.);
    return {Canal||Corne||Marmara,Canal&&!Marmara,535.*Galata+625.*Scutari};
}

#include "YediTepe.inl"

void Generer(int K,int W,int H,TArray<int32>& Types,TArray<int32>& Z,int Carte,bool CollinesActives)
{
    const FRepere R(W);
    const bool Detroit=K==0 && Carte!=INDEX_NONE;
    const bool Doux=Detroit && CollinesActives;
    const double Echelle=YediTepe::Echelle(W);
    Types.Init(Libre,W*H);
    Z.Init(0,W*H);
    for(int J=0;J<H;++J)for(int I=0;I<W;++I){
        const int Q=I+J*W;
        const FVector2D P=R.Local(I,J);
        const double X=P.X,Y=P.Y,U=FMath::Abs(X),V=FMath::Abs(Y),D=P.Size();
        const double Bruit=FMath::PerlinNoise2D(P*.087+FVector2D(K*7.1,4.7));
        const double Dent=FMath::PerlinNoise2D(P*.25);
        const double L=FMath::Abs(Y-Route(K,X));
        const double Flanc=FMath::Abs(V-24.-3.*FMath::Sin(X*.14));
        const double Ravin=FMath::Abs(X+3.1*FMath::Sin(.33*Y)+1.4*Dent);
        const double Bord=FMath::Max(U-72.,V-39.)+5*Bruit;
        double Alt=95.+61*Bruit;
        bool Mer=false,Roc=false,Passage=false;
        auto Colline=[&](double A,double B,double Rayon){
            return 1.-FMath::SmoothStep(0.,Rayon,FVector2D(X-A,Y-B).Size());
        };
        switch(K){
        case 0:
            if(Detroit){
                const FVector2D Local((I-R.OX)/Echelle,(J-R.OY)/Echelle);
                if(Doux){
                    const auto Rives=YediTepe::Tracer(Local,Carte==Debut,W==320,Bruit+.42*Dent);
                    Mer=Rives.Mer;
                    Passage=Rives.Passage;
                    Alt=24.+Rives.Altitude;
                    break;
                }
                const auto Cote=Bosphore(Local,Carte==Debut,Bruit+.35*Dent);
                Mer=Cote.Mer;
                Passage=Cote.Passage;
                Alt+=Cote.Altitude+270.*Colline(-18,10,14);
                Roc=(Y<-48+4*Bruit && U>19 && U<47) || (U>69+8*Bruit && Y<17);
                break;
            }
            // Anciennes sauvegardes de la variante Atlas.
            Mer=FMath::Abs(X-6.*FMath::Sin(Y*.091))<8.+2.*Bruit ||
                (X<0 && X>-36 && FMath::Abs(Y+11.-.51*X)<4.+.08*X+Bruit) || Y>48+6*Bruit;
            Alt+=360*(Colline(-18,17,14)+Colline(18,-15,14));
            Roc=Bord>6 && Y<0;
            break;
        case 1:{
            Mer=FMath::Abs(X+7.*FMath::Sin(Y*.147)+4.)<3.2;
            constexpr int Collines[][2]={{-18,-16},{-19,13},{-6,-23},{7,-13},{18,-4},{14,14},{1,22}};
            for(auto& C:Collines)Alt+=505*Colline(C[0],C[1],13);
            Roc=Y < -34+7*Bruit || Bord>14;
            break;}
        case 2:
            Mer=FMath::Abs(Y-16.-4.*FMath::Sin(X*.17))<2.8;
            Alt+=FMath::Clamp((-Y-4.)*31.,0.,925.);
            Roc=(Y<-12+5*Bruit && FMath::Abs(Ravin-16)>3.4 && Ravin>3.1 && U<28+6*Bruit) || Y<-36+6*Bruit;
            break;
        case 3:
            Mer=FMath::Abs(U-11.-4.*FMath::Sin(Y*.139+X*.05))<2.5;
            Alt+=260*(1.-Colline(0,0,33));
            Roc=Bord>-4 || (FVector2D(U-21,V-15).Size()<5.2+4*Bruit);
            break;
        case 4:
            Roc=(FMath::Abs(D-19.+5.7*Bruit+2*Dent)<5.9 && L>3.4+Bruit && Ravin>3.5) || Bord>-8;
            Mer=Colline(0,-6,6)>.46;
            Alt+=130*(1.-Colline(0,0,18));
            break;
        case 5:
            Mer=(U<28 && (FMath::Abs(U-12.-3*Bruit)<4.4 || FMath::Abs(U-24.)<2.1 ||
                 (V>8 && FMath::Abs(V-17+3*Bruit)<5 && U>3))) || Bord>0 || (V>28 && D<39);
            Alt=25.+17*Bruit;
            break;
        case 6:
            Alt+=145*FMath::Sin(X*.085)*FMath::Sin(Y*.09);
            Roc=V>31+7*Bruit+3*Dent || Bord>5;
            break;
        case 7:
            Mer=FMath::Abs(X+16.-3.*FMath::Sin(.19*Y))<2.3;
            Alt+=510*Colline(4,0,16)+260*Colline(-8,21,15);
            Roc=(FMath::Abs(D-13.+Bruit)<2.7 && U>4 && L>4) || Bord>6;
            break;
        case 8:{
            const double Rive=FMath::Abs(D+3*Bruit-15.);
            Alt+=735*(1.-FMath::SmoothStep(8.,23.,D));
            Roc=(Rive<3.4 && U>3.3 && L>3.3) || Bord>0 ||
                (FVector2D(U-23,V-12).Size()<5.4+4*Bruit);
            break;}
        case 9:
            Mer=(D>9.+Bruit && U<30.+4*Bruit && L>3.1 && Flanc>2.9 && U>2.8) || Y<-34+5*Bruit;
            Alt=22.+14*Bruit+433*Colline(0,0,9);
            break;
        }
        // Les accès des deux côtés ont le même gabarit, même sur les cartes réduites.
        const double Base=FMath::Max(FMath::Abs(U-43.5)/R.SX,V/R.SY);
        const double Plat=FMath::Max(FMath::Max((43.5-U)/R.SX-13.,(U-43.5)/R.SX-27.),V/R.SY-24.);
        const int Ligne=J-int(R.OY);
        const int DistancePont=FMath::Min(FMath::Abs(Ligne-FMath::RoundToInt(YediTepe::Sud*Echelle)),
                                          FMath::Abs(Ligne-FMath::RoundToInt(YediTepe::Nord*Echelle)));
        const bool Axe=Doux ? (DistancePont<=3 || YediTepe::Chemin(FVector2D(I,J),W)<1.9) :
            Detroit ? (FMath::Abs(Ligne)<=3 || FMath::Abs(Ligne+FMath::RoundToInt(33.*Echelle))<=3) :
            L<=2.65 || (Flanc<2.7 && K!=4 && K!=8);
        if(Plat<.6+1.6*Bruit){
            // Réserver aussi les deux parvis sud des petits formats, en retrait
            // du détroit. Aucune connexion créée entre les deux continents.
            if(!Detroit || (Doux && Plat<=0. && U>35.))Mer=false;
            Roc=false;
        }
        if(Axe && U<44)Roc=false;
        if(!Detroit && ((D<8.7 && K!=4 && K!=0 && K!=1) || (U>=3.3 && U<=7.6 && V>=3 && V<=6.5))){Mer=false;Roc=false;}
        Alt=FMath::Lerp(96.,FMath::Max(20.,Alt),FMath::SmoothStep(0.,7.,Plat));
        if(Mer){
            // Ne jamais transformer l'axe de la Corne d'Or en gué longitudinal.
            const bool Pont=Doux ? false :
                Detroit ? (Passage && (FMath::Abs(Ligne)<=1 ||
                FMath::Abs(Ligne+FMath::RoundToInt(33.*Echelle))<=1)) :
                (Axe && U<44 && K!=4) || (K==2 && (Ravin<3.1 || FMath::Abs(Ravin-16)<3.4));
            Types[Q]=Pont?Gue:Eau;
            Z[Q]=Pont?-32:-185;
        }else if(Roc){
            Types[Q]=Falaise;
            const double Pic=K==6?2150.:K==4?1150.:K==8?890.:1470.;
            Z[Q]=FMath::RoundToInt(Alt+Pic*(.86+.56*Bruit+.23*Dent));
        }else{
            const float Masse=FMath::PerlinNoise2D(P*.177+FVector2D(38.,K*9.));
            if(!Axe && (!Detroit || V>8 || U>26) && Base>21 && Plat>1 && D>10 && U>4 &&
               Masse>(Detroit?.398:.43)-Profils[K].Arbres*.0013)
                Types[Q]=Bois;
            Z[Q]=FMath::RoundToInt(Alt);
        }
    }
    // Le talus monte vers l'intérieur du massif. Le relief reste perceptible jusque sur la crête.
    TArray<int> Epaisseur;
    Epaisseur.Init(10,W*H);
    for(int Q=0;Q<W*H;++Q){
        if(Types[Q]!=Falaise)Epaisseur[Q]=0;
        if(Q%W)Epaisseur[Q]=FMath::Min(Epaisseur[Q],1+Epaisseur[Q-1]);
        if(Q>=W)Epaisseur[Q]=FMath::Min(Epaisseur[Q],1+Epaisseur[Q-W]);
    }
    for(int Q=W*H-1;Q>=0;--Q){
        if(Types[Q]!=Falaise)continue;
        if(Q%W<W-1)Epaisseur[Q]=FMath::Min(Epaisseur[Q],1+Epaisseur[Q+1]);
        if(Q<W*(H-1))Epaisseur[Q]=FMath::Min(Epaisseur[Q],1+Epaisseur[Q+W]);
        const double T=FMath::SmoothStep(0.,K==8?3.:K==4?5.:9.,double(Epaisseur[Q]));
        Z[Q]=FMath::RoundToInt(190.+Z[Q]*(.24+.84*T));
    }
    // Limiter le dénivelé des cellules ouvertes à 65 cm pour un pas de 3 m.
    for(int Pass=0;Pass<2;++Pass){
        for(int I=0;I<W*H;++I)if(Types[I]!=Falaise && Types[I]!=Eau){
            if(I%W && Types[I-1]!=Falaise && Types[I-1]!=Eau)Z[I]=FMath::Min(Z[I],Z[I-1]+65);
            if(I>=W && Types[I-W]!=Falaise && Types[I-W]!=Eau)Z[I]=FMath::Min(Z[I],Z[I-W]+65);
        }
        for(int I=W*H-1;I>=0;--I)if(Types[I]!=Falaise && Types[I]!=Eau){
            if(I%W<W-1 && Types[I+1]!=Falaise && Types[I+1]!=Eau)Z[I]=FMath::Min(Z[I],Z[I+1]+65);
            if(I<W*(H-1) && Types[I+W]!=Falaise && Types[I+W]!=Eau)Z[I]=FMath::Min(Z[I],Z[I+W]+65);
        }
    }
    // Quatre emplacements par rive, réservés aux alliances du salon.
    for(int S:{-1,1}){
        const int BX=W==320?(S<0?64:247):(S<0?64:151);
        const int BY=int(R.OY);
        for(FIntPoint Decal:{FIntPoint(0,0),FIntPoint(0,-16),FIntPoint(0,16),FIntPoint(S*17,0)}){
            const int Q=BX+Decal.X+(BY+Decal.Y)*W;
            for(int DY=-7;DY<=7;++DY)for(int DX=-7;DX<=7;++DX){
                const int I=Q+S*DX+W*DY;
                if(DX>=4 && DY>=4 && DX+DY<=13)Types[I]=Bois;
                if(DX>=4 && DX<=5 && DY>=-4 && DY<=-3)Types[I]=Vivres;
                if(DX>=-5 && DX<=-4 && DY>=5 && DY<=6)Types[I]=Or;
                if(DX>=-7 && DX<=-6 && DY>=-5 && DY<=-4)Types[I]=Pierre;
            }
        }
        // Deux gisements contestés de chaque côté du chemin haut.
        for(int DY:{-1,1})for(int X=4;X<=6;++X)for(int Y=4;Y<=5;++Y){
            const int Ecart=Detroit?FMath::RoundToInt(22.*Echelle):0;
            const int Q=int(R.OX+S*.5)+S*(X+Ecart)+(int(R.OY)+Y*DY)*W;
            if(Types[Q]==Libre)Types[Q]=DY<0?Or:Pierre;
        }
    }
    // Supprimer les poches isolées du plateau jouable sans ouvrir de passage artificiel.
    TArray<int> File;
    File.Reserve(W*H);
    File.Add(64+int(R.OY)*W);
    TBitArray<> Vu(false,W*H);
    Vu[File[0]]=true;
    if(Doux){
        File.Add((W==320?247:151)+int(R.OY)*W);
        Vu[File[1]]=true;
        // La presqu’île au nord de l’estuaire reste accessible par la mer,
        // même si un bois ferme son accès à pied en amont de la Corne d’or.
        const int Nord=int(R.OX)+(int(R.OY)+FMath::RoundToInt(YediTepe::Sud*YediTepe::Echelle(W)))*W;
        if(Praticable(Types[Nord])){File.Add(Nord);Vu[Nord]=true;}
    }
    for(int I=0;I<File.Num();++I){
        const int Q=File[I];
        for(int Delta:{1,-1,W,-W}){
            const int N=Q+Delta;
            if(Types.IsValidIndex(N) && !Vu[N] && FMath::Abs(N%W-Q%W)<=1 && Praticable(Types[N])){
                Vu[N]=true;File.Add(N);
            }
        }
    }
    for(int I=0;I<W*H;++I)if(!Vu[I] && Praticable(Types[I])){
        // Les trouées enclavées dans un bois restent boisées, sans piton artificiel.
        if(Doux){Types[I]=Bois;continue;}
        Types[I]=Z[I]<48?Eau:Falaise;
        Z[I]=Types[I]==Eau?-170:Z[I]+500;
    }
}
}
