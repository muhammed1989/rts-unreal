#pragma once
#include "Laine.h"

// Un maillage par édifice. Les cotes sont en centimètres monde.
struct FCharpente : FLaine
{
    void Bloc(FVector P,FVector D,FColor Couleur,double Pente=0,double Biais=0)
    {
        const FRotator R(Biais,0,Pente);
        const auto Base=FLinearColor::FromSRGBColor(Couleur);
        for(int I=0;I<3;++I)for(int S:{-1,1}){
            FVector A=FVector::ZeroVector,B=A,H=A;
            A[I]=S;B[(I+1)%3]=D[(I+1)%3]*S*.5;H[(I+2)%3]=D[(I+2)%3]*.5;
            const int K=V.Num();
            for(auto Q:{-B-H,B-H,B+H,-B+H}){
                V.Add(P+R.RotateVector(Q+A*D[I]*.5));
                N.Add(R.RotateVector(A));C.Add(Base);
            }
            T.Append({K,K+2,K+1,K,K+3,K+2});
        }
    }
    // Profil bombé et nez en saillie. Une seule section pour toute la couverture.
    void Tuile(FVector P,double Largeur,double Longueur,double Angle,FColor Terre,bool Argile)
    {
        const FRotator Rotation(0,Angle<0?180:0,FMath::Abs(Angle));
        const FLinearColor Mat=FLinearColor::FromSRGBColor(Terre);
        auto Sommet=[&](double X,double Y,double Z,FVector Norm,float Lumiere){
            V.Add(P+Rotation.RotateVector({X,Y,Z}));
            N.Add(Rotation.RotateVector(Norm));C.Add(Mat*Lumiere);
        };
        double H=Largeur*.5,L=Longueur*.5;
        int K=V.Num();
        for(int J=0;J<=4;++J){
            double U=J*.5-1.;
            double Bombement=Argile?7*(1.-U*U):1.4*(1.-U*U);
            FVector Norm=FVector((Argile?.65:.15)*U,0,1).GetSafeNormal();
            double Nez=L-3*U*U;
            Sommet(U*H,-L,Bombement-3,Norm,.56f);
            Sommet(U*H,Nez,Bombement+3,Norm,1.08f);
            Sommet(U*H,Nez,Bombement-6,{0,1,0},.52f);
            if(J<4){
                int A=K+3*J;
                T.Append({A,A+1,A+3,A+1,A+4,A+3,A+1,A+2,A+4,A+2,A+5,A+4});
            }
        }
    }
    void Logis(double X,double Y,double W,double D,double Z,bool Bourg,FColor Clan)
    {
        const FColor Bois(90,49,28),Ombre(44,30,25);
        Bloc({X,Y,43},{W+24,D+22,92},{117,105,87});
        Bloc({X,Y,Z*.5+34},{W,D,Z-68},Bourg?FColor(217,185,137):Bois);
        for(int S:{-1,1}){
            const double F=Y+S*D*.5;
            if(!Bourg)for(int I=0;I<10;++I){
                FColor Latte(141+I*7%25,84+I*5%22,46);
                double Q=84+(Z-84)*(I+.5)/10;
                Bloc({X,F,Q},{W,12,(Z-84)/10-2},Latte);
                Bloc({X+S*W*.5,Y,Q},{12,D,(Z-84)/10-2},Latte);
            }
            for(int I=-2;I<=2;++I){
                Bloc({X+I*W/4,F,48+Z*.5},{18,24,Z-60},Bois);
                Bloc({X+S*W*.5,Y+I*D/4,48+Z*.5},{24,18,Z-60},Bois);
            }
            for(double Q:{95.,Z-8}){
                Bloc({X,F,Q},{W+34,28,20},Bois);
                Bloc({X+S*W*.5,Y,Q},{28,D,20},Bois);
            }
            for(int I:{-1,1}){
                const double U=X+I*W*.36;
                Bloc({U,F+S*13,Z-75},{64,14,74},Ombre);
                Bloc({U,F+S*23,Z-75},{6,8,74},Bois);
                Bloc({U,F+S*22,Z-115},{80,24,8},Bois);
            }
            Bloc({X,F+S*15,140},{90,14,176},Ombre);
            for(int J=-2;J<=2;++J)Bloc({X+J*15,F+S*24,140},{13,9,168},{123,69,34});
            for(int J=0;J<3;++J)Bloc({X,F+S*(35+J*17.),53-J*13.},{114,25,18},{152,130,103});
            Bloc({X,F+S*37,240},{132,83,10},Clan,S*20);
            const double Taux=Bourg?.67:.82;
            const double L=D*.5+39;
            const double Angle=S*FMath::RadiansToDegrees(FMath::Atan(Taux));
            const double Long=L*FMath::Sqrt(1+Taux*Taux);
            Bloc({X,Y+S*L*.5,Z+Taux*(D-L)*.5},{W+74,Long,18},Bois,Angle);
            const int ColonnesToit=FMath::RoundToInt((W+70)/32.);
            const double PasToit=(W+70)/ColonnesToit;
            for(int I=0;I<9;++I){
                double U=L*(I+.5)/9;
                for(int J=0;J<ColonnesToit;++J){
                    int B=(I*17+J*13+I*J)%38;
                    if(J==0||J==ColonnesToit-1)B=5;
                    Tuile({X+(J+.5-ColonnesToit*.5)*PasToit,Y+S*U,Z+Taux*(D*.5-U)+20+(B%3)*.65},
                         PasToit-.45,Long/9+2,Angle,Bourg?FColor(148+B,62+B,36+B/2):FColor(158+B,112+B,54+B),Bourg);
                }
            }
            if(Bourg)for(int J:{-1,1})
                Bloc({X+J*W*.125,F+S*13,Z*.5+80},{13,13,Z*.62},Bois,0,J*30);
            for(int I=0;I<9;++I)
                Bloc({X+S*(W*.5-5),Y,Z+(I+.5)*Taux*D/18},{16,D*(9-I)/9,D*Taux/18+1},Bois);
        }
        Bloc({X,Y,Z+D*(Bourg?.335:.41)+17},{W+90,22,22},Bois);
        if(Bourg)for(int J=-7;J<=7;++J)Bloc({X+J*(W+90)/15,Y,Z+D*.335+24},{(W+90)/15-1,32,19},{178,83,43});
        if(Bourg){
            Bloc({X+W*.28,Y+80,Z+D*.29},{51,54,238},{147,111,85});
            Bloc({X+W*.28,Y+80,Z+D*.29+117},{68,68,16},{192,143,97});
            Bloc({X+W*.28,Y+80,Z+D*.29+126},{41,41,4},{45,32,28});
        }
    }
    void Changer(AActor* A,int Age,const FString& Type,FColor Clan)
    {
        auto* Racine=CastChecked<UStaticMeshComponent>(A->GetRootComponent());
        TArray<USceneComponent*> Pieces;
        Racine->GetChildrenComponents(false,Pieces);
        for(auto* M:Pieces)if(M->ComponentHasTag(TEXT("Charpente")))M->DestroyComponent();
        Racine->SetVisibility(Age>=3,true);
        if(Age==3)return;
        const bool Hall=Type=="Hall", Mil=Type=="Barracks",Bourg=Age==2;
        double Bord=Hall?565:Mil?355:252;
        if(Age<=2){
            Logis(0,Hall?-112:0,Hall?640:Mil?536:463,Hall?470:390,(Hall?355:258)+(Bourg?64:0),Bourg,Clan);
            if(Hall)Logis(-398,68,218,292,235,Bourg,Clan);
            if(Hall||Mil)for(int S:{-1,1}){
                for(int I=0;I<14;++I){
                    double X=S*(113+I*(Bord-113)/13);
                    Bloc({X,Bord,87},{(Bord-113)/13-2,21,145.+(I%3)*8},{124,75,39});
                }
                Bloc({S*(Bord+100)*.5,Bord+13,115},{Bord-84,14,15},{79,44,24});
            }
        }
        if(Age==4 && Hall){
            // Portail impérial, passage central libre.
            for(int S:{-1,1}){
                Bloc({S*159.,Bord,172},{37,52,365},{113,58,31});
                for(double Q:{56.,292.,336.})Bloc({S*159.,Bord,Q},{50,62,18},{211,166,88});
                Bloc({S*159.,Bord+32,221},{44,7,111},Clan);
                Bloc({0,Bord+S*54,392},{442,136,18},{88,46,24},S*30);
                for(int I=-8;I<=8;++I)for(int J=0;J<4;++J)
                    Tuile({I*26.,Bord+S*(J+.5)*29,441.-(J+.5)*16.74},25.5,36,S*30,{174,78,43},true);
            }
            Bloc({0,Bord,340},{407,62,46},{105,50,27});
            Bloc({0,Bord+32,331},{391,5,7},{222,169,74});
            Bloc({0,Bord,448},{466,24,20},{198,99,48});
        }
        if(Age==4||Hall||Mil)for(int S:{-1,1}){
            double X=S*(Bord-18),Z=Age==4?459:295;
            Bloc({X,Bord-12,Z/2},{12,12,Z},{88,49,24});
            Bloc({X,Bord-12,Z},{84,13,10},{218,167,71});
            Bloc({X,Bord-12,Z-69},{70,7,130},Clan);
            Bloc({X,Bord-12,Z-119},{71,9,7},{237,189,78});
            Forme({X,Bord-12,Z+11},{10,10,14},{224,178,65});
        }
        auto* Piece=Fixer(A);
        Piece->ComponentTags.Add(TEXT("Charpente"));
        Piece->SetRelativeScale3D(FVector(1)/A->GetActorScale3D());
    }
};
