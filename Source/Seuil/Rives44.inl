namespace Relief44
{
// Regrouper les gués contigus en rubans, avec un tablier d'un seul tenant et deux parapets.
void Ponts(FGeometrie& G,const TArray<int>& Types,EAspect Aspect,bool Detroit)
{
    if(!Pont(Aspect))return;
    const int K=Atlas42::Id(Aspect);
    const bool PierreLocale=K!=3;
    const FLinearColor Pavage=PierreLocale?FLinearColor(.41f,.364f,.304f):FLinearColor(.32f,.174f,.075f);
    const FLinearColor PierreClaire=PierreLocale?FLinearColor(.625,.539f,.395f):FLinearColor(.377f,.226f,.103f);
    const FLinearColor Assise=PierreLocale?FLinearColor(.205f,.175f,.146f):FLinearColor(.155f,.075f,.035f);
    FByzance Ouvrage{G,FVector::ZeroVector};
    TBitArray<> Vu(false,Types.Num());
    for(int Q=0;Q<Types.Num();++Q){
        if(Vu[Q] || Types[Q]!=Gue)continue;
        TArray<int> File{Q};
        Vu[Q]=true;
        int Deb=Q%Largeur,Fin=Deb;
        for(int I=0;I<File.Num();++I){
            int B=File[I];
            Deb=FMath::Min(Deb,B%Largeur);Fin=FMath::Max(Fin,B%Largeur);
            for(int D:{-1,1,-Largeur,Largeur}){
                const int N=B+D;
                if(Types.IsValidIndex(N) && !Vu[N] && Types[N]==Gue && FMath::Abs(N%Largeur-B%Largeur)<=1){
                    File.Add(N);Vu[N]=true;
                }
            }
        }
        const int W=Fin-Deb+1;
        TArray<double> Min,Max;
        Min.Init(Profondeur,W);Max.Init(-1.,W);
        for(int B:File){
            const int I=B%Largeur-Deb;
            Min[I]=FMath::Min(Min[I],double(B/Largeur)-.49);
            Max[I]=FMath::Max(Max[I],double(B/Largeur)+.49);
        }
        // Lisser sur trois sections. Les accotements restent ouverts du côté des accès.
        auto Bord=[&](const TArray<double>& L,int I){
            return .25*(L[FMath::Clamp(I-1,0,W-1)]+2.*L[I]+L[FMath::Clamp(I+1,0,W-1)]);
        };
        auto Point=[&](double X,double T,double H){
            const double U=FMath::Clamp(X,0.,double(W-1));
            const int I=int(U),J=FMath::Min(I+1,W-1);
            const double Y0=FMath::Lerp(Bord(Min,I),Bord(Min,J),U-I);
            const double Y1=FMath::Lerp(Bord(Max,I),Bord(Max,J),U-I);
            return FVector((X+Deb)*Pas,FMath::Lerp(Y0,Y1,T)*Pas,-28.+H);
        };
        FRandomStream Teinte(7022+Q);
        if(Detroit){
            // Le tablier suit les trois rangées navigables. Les flotteurs et les
            // bittes débordent uniquement sur l'eau, sans collision ajoutée.
            const FLinearColor BoisSec(.34f,.19f,.084f),Chene(.13f,.069f,.034f),Fer(.054f,.068f,.069f);
            for(int I=0;I<W*6;++I){
                const double X=I/6.-.5,FinPlanche=X+1./6.;
                const float Nuance=Teinte.FRandRange(.76f,1.15f);
                for(int J=0;J<3;++J){
                    const double T=J/3.,V=(J+1)/3.;
                    Ouvrage.Face(Point(X,T,0),Point(FinPlanche,T,0),Point(FinPlanche,V,0),Point(X,V,0),
                        BoisSec*Nuance*(J==1?1.18f:.86f));
                }
                for(int S:{-1,1}){
                    const double T=S<0?0.:1.;
                    const FVector A=Point(X,T,0),B=Point(FinPlanche,T,0);
                    const FVector M=(A+B)*.5;
                    const double Angle=FMath::Atan2(B.Y-A.Y,B.X-A.X);
                    Ouvrage.Blocage(M.X,M.Y,-66,(A-B).Size()+1,40,58,Chene,Angle);
                    Ouvrage.Blocage(M.X,M.Y,18,(A-B).Size()+1,22,17,BoisSec,Angle);
                    if(I%5==2){
                        Ouvrage.Blocage(M.X,M.Y,-80,39,39,142,Chene,Angle);
                        Ouvrage.Blocage(M.X,M.Y,62,43,43,10,Fer,Angle);
                    }
                    if(I%10==5 && I>7 && I<W*6-7){
                        Ouvrage.Blocage(M.X,M.Y+S*54,-81,122,136,54,Chene);
                        Ouvrage.Blocage(M.X,M.Y+S*54,-27,87,116,7,BoisSec);
                        Ouvrage.Blocage(M.X,M.Y+S*105,-23,102,12,8,Fer);
                    }
                }
            }
            continue;
        }
        for(int I=0;I<W*5;++I){
            const double X=I*.2-.5;
            const int Dalles=PierreLocale?13:3;
            for(int J=0;J<Dalles;++J){
                const double T=double(J)/Dalles,V=double(J+1)/Dalles;
                Ouvrage.Face(Point(X,T,0),Point(X+.2,T,0),Point(X+.2,V,0),Point(X,V,0),
                    Pavage*Teinte.FRandRange(.67f,1.15f));
            }
            for(int S:{-1,1}){
                const double T=S<0?0.:1.;
                const int Cell=Deb+I/5;
                const int Rive=FMath::RoundToInt(S<0?Min[I/5]+.49:Max[I/5]-.49)+S;
                if(!DansCarte(Cell,Rive) || Types[Index(Cell,Rive)]!=Eau)continue;
                const FVector A=Point(X,T,0),B=Point(X+.2,T,0);
                const FVector Milieu=(A+B)*.5;
                const double Angle=FMath::Atan2(B.Y-A.Y,B.X-A.X);
                const double Longueur=(A-B).Size()+2;
                Ouvrage.Blocage(Milieu.X,Milieu.Y,-150,Longueur,34,168,Assise,Angle);
                Ouvrage.Blocage(Milieu.X,Milieu.Y,17,Longueur,41,12,PierreClaire,Angle);
                if(I%9==0){
                    Ouvrage.Blocage(Milieu.X,Milieu.Y,-174,80,74,225,Assise,Angle);
                    Ouvrage.Blocage(Milieu.X,Milieu.Y,51,86,80,20,PierreClaire,Angle);
                }
            }
        }
    }
}

// Bancs inclinés, fractures obliques et petits éclats au pied de la paroi.
// Les assises sont ancrées dans la falaise et non dans la case praticable voisine.
void Corniche(FGeometrie& G,const TArray<int>& Alt,int X,int Y,const FVector2D& Gradient,
              FLinearColor Roche,bool Neige)
{
    const FVector2D Q(X,Y);
    const double Pente=Gradient.Size();
    const FVector2D V=Gradient/Pente,U(V.Y,-V.X);
    FRandomStream R(17743+Index(X,Y)*817);
    const double Veine=FMath::PerlinNoise2D(Q*.32+FVector2D(9.,3.));
    if(Veine<-.26 && R.FRand()<.69f)return;
    const double Ampleur=FMath::Clamp(.80+Veine*.69+R.FRandRange(-.21f,.31f),.37,1.42);
    const double H=FMath::Clamp(Pente*.37,114.,376.)*Ampleur;
    const double L=R.FRandRange(116.f,235.f)*Ampleur;
    const double E=R.FRandRange(.43f,.78f)*L;
    const double Angle=R.FRandRange(-.39f,.39f);
    const double Devers=R.FRandRange(-.31f,.31f);
    const FVector2D O=Q+U*R.FRandRange(-.19f,.19f)-V*.11;
    const double Sol=Relief(Alt,O);
    const FVector Origine(O*Pas,Sol-H*.39);
    const FVector Long(U+V*Angle,0.),Court(V-U*Angle,0.);
    const FVector2D Plan[]={{-1.,-.16},{-.63,-.83},{.24,-1.},{.79,-.67},{1.,.04},{.62,.65},{-.71,.62}};
    const double Niveaux[]={-1.6,.24,.31,.89,1.};
    const double Retrait[]={1.27,1.06,.95,.81,.62};
    FVector A[7][5];
    for(int I=0;I<7;++I){
        const auto D=Plan[I]*R.FRandRange(.78f,1.19f);
        const FVector Rayon=Long*(D.X*L)+Court*(D.Y*E);
        const double Coupe=Devers*D.X+D.Y*.19+R.FRandRange(-.077f,.077f);
        for(int J=0;J<5;++J){
            const double T=Niveaux[J];
            A[I][J]=Origine+Rayon*Retrait[J]+Long*(H*.12*T)+FVector(0,0,(T+Coupe)*H);
        }
    }
    const FLinearColor Ton=Roche*R.FRandRange(.65f,1.18f);
    const FLinearColor Dessus=Neige && Sol+H>1510?FLinearColor(.79f,.86f,.92f):Ton*1.23f;
    const float Patine[]={.66f,1.08f,.84f,1.15f};
    const FVector Sommet=Origine+Long*(H*.12)+FVector(0.,0.,H*1.027);
    for(int I=0;I<7;++I){
        const int M=(I+1)%7;
        for(int J=0;J<4;++J){
            const FLinearColor C=Ton*(Patine[J]*R.FRandRange(.83f,1.15f));
            Facette(G,A[I][J],A[M][J],A[M][J+1],C);
            Facette(G,A[I][J],A[M][J+1],A[I][J+1],C*.94f);
        }
        Facette(G,A[I][4],A[M][4],Sommet,Dessus);
    }
    if(Pente<435.)return;
    for(int I=0;I<4;++I){
        const auto P=Q-V*R.FRandRange(.23f,.47f)+U*R.FRandRange(-.38f,.38f);
        const double B=R.FRandRange(14.f,67.f);
        Bloc(G,R,FVector(P*Pas,Relief(Alt,P)-7.),B,B*1.16,Ton*R.FRandRange(.61f,1.02f));
    }
}

void Haie(FGeometrie& G,FRandomStream& R,const FVector& P,double Taille,bool Sec)
{
    const FLinearColor Vert=Sec?FLinearColor(.31f,.28f,.119f):FLinearColor(.126f,.264f,.058f);
    for(int J=0;J<4;++J){
        const double A=2.4*J;
        const FVector Centre=P+Taille*FVector(49*FMath::Cos(A),49*FMath::Sin(A),R.FRandRange(22.f,54.f));
        Bouquet(G,R,Centre,FVector(77,65,56)*Taille,Vert*R.FRandRange(.85f,1.62f));
    }
}

// Les bouquets bas accompagnent le chemin et les lits pierreux, sans collision.
void Lisieres(FGeometrie& G,FGeometrie& Herbe,const TArray<int>& Types,const TArray<int>& Alt,
    int X,int Y,EAspect Aspect,bool Foret)
{
    const int K=Atlas42::Id(Aspect);
    const bool Sec=K==4 || K==6 || K==2 || K==8;
    const FVector2D Q(X,Y);
    const int B=Index(X,Y);
    FRandomStream R(54131+B*11);
    bool Minerai=false,Roc=false,Rive=false;
    for(int D:{-1,1,-Largeur,Largeur}){
        const int V=Types[B+D];
        Minerai|=V==Or || V==Pierre;
        Roc|=V==Falaise;
        if(V!=Eau)continue;
        Rive=true;
        const FVector2D Dir(D==1?1.:D==-1?-1.:0.,D==Largeur?1.:D==-Largeur?-1.:0.);
        const FVector2D Lat(-Dir.Y,Dir.X);
        for(int I=0;I<5;++I){
            const auto U=Q+Dir*R.FRandRange(.28f,.78f)+Lat*R.FRandRange(-.52f,.52f);
            const double H=Relief(Alt,U);
            const double Rayon=R.FRandRange(17.f,56.f)*(I==0?1.55:1.);
            if(H<NiveauEau-Rayon*.62)continue;
            Bloc(G,R,FVector(U*Pas,H-8.),Rayon,Rayon*.83,FLinearColor(.22f,.195f,.143f)*R.FRandRange(.61f,1.44f));
        }
    }
    const float Distance=DistanceRoute(Q,Aspect);
    if(Distance<.8f)return;
    const bool Bord=Distance<2.8f;
    const float Tache=FMath::PerlinNoise2D(Q*.24+FVector2D(38.1,81.));
    const bool Dense=Foret || Roc || Rive || Minerai;
    if(!Dense && !Bord && (Tache<.13f || R.FRand()>.48f))return;
    if(R.FRand()<(Dense?.36f:Bord?.085f:.115f)){
        const auto U=Q+FVector2D(R.FRandRange(-.29f,.29f),R.FRandRange(-.29f,.29f));
        Haie(G,R,FVector(U*Pas,Relief(Alt,U)-11.),R.FRandRange(.55f,1.17f),Sec);
    }
    if(K==4 && !Rive && R.FRand()<.72f)return;
    const FLinearColor Teinte=Sec?FLinearColor(.569f,.394f,.135f):FLinearColor(.244f,.323f,.089f);
    const FLinearColor Bout=FMath::Lerp(Teinte,FLinearColor(.706f,.58f,.247f),R.FRand()*.66f);
    const FVector2D P=Q+FVector2D(R.FRandRange(-.32f,.32f),R.FRandRange(-.32f,.32f));
    const int Brins=Rive?24:Dense?15:9;
    for(int I=0;I<Brins;++I){
        const auto U=P+FVector2D(R.FRandRange(-.26f,.26f),R.FRandRange(-.23f,.23f));
        const double H=Relief(Alt,U);
        if(H<NiveauEau-7.)continue;
        const FVector Pied(U*Pas,H-4.);
        const double Taille=R.FRandRange(22.f,Rive?91.f:54.f);
        const FVector Axe(8.*FMath::Cos(I*2.4),8.*FMath::Sin(I*2.4),0);
        const int J=Herbe.Ajouter(Pied-Axe,FVector::UpVector,Teinte*.29f);
        Herbe.Ajouter(Pied+Axe,FVector::UpVector,Teinte*.44f);
        Herbe.Ajouter(Pied+FVector(-Axe.Y*2+9,Axe.X*2,Taille),FVector::UpVector,Bout);
        Herbe.Triangle(J,J+1,J+2);
    }
}
}
