#pragma once
#include "Demeures.h"
#include "Topkapi.h"
#include "Engine/Texture2D.h"

struct FAtelier24 : FDemeures
{
    void Caserne(FColor Clan,bool Pierre)
    {
        const FColor Mur=Pierre?FColor(197,161,123):FColor(143,89,50), Boiserie(83,42,23);
        Bloc({0,0,20},{796,762,65},{147,116,82});
        for(int I=-4;I<=4;++I)for(int J=-4;J<=4;++J)
            Bloc({I*81.,J*81.,53},{79,79,6},FColor(172+I*3,140+J*2,107));
        for(int S:{-1,1}){
            Bloc({S*359.,0,160},{70,740,228},Mur);
            Bloc({S*244.,356,131},{312,54,183},Mur);
            Bloc({S*243.,356,219},{310,64,16},Boiserie);
            for(int I=0;I<6;++I)Bloc({S*(102+I*48.),356,242},{28,52,34},Mur);
            for(int I=-6;I<7;++I)Bloc({S*359.,I*54.,292},{63,30,39},Mur);
            Bloc({S*343.,315,211},{132,138,341},Mur);
            for(int I=0;I<5;++I)Bloc({S*343.,315,96.+I*65},{142,146,10},Boiserie);
            Bloc({S*343.,387,275},{64,8,105},Clan);
            Bloc({S*343.,394,271},{11,8,60},{231,186,82});
            Couverture({S*343.,315,376},89,4);
            Bloc({S*116.,344,158},{52,98,256},Mur);
            Bloc({S*116.,396,163},{25,7,122},Boiserie);
            for(int J=0;J<6;++J)Bloc({S*(94.-J*8),343,202.+J*10},{22,86,24},Mur);
            for(int J=0;J<3;++J)Bloc({S*243.,376,88.+J*39},{125,6,6},Boiserie);
        }
        Bloc({0,344,263},{278,108,52},Mur);
        Couverture({0,344,283},152,6);
        Bloc({0,-303,197},{760,140,300},Mur);
        for(int I=-3;I<=3;++I){
            Bloc({I*104.,-165,189},{24,124,266},Mur);
            for(int S:{-1,1})for(int J=0;J<6;++J)
                Bloc({I*104.+S*J*8,-155,243.+J*9},{23,84,38},Mur);
            Bloc({I*104.,-106,222},{29,9,65},Clan);
        }
        Bloc({0,-235,324},{798,305,46},Boiserie);
        for(int S:{-1,1})for(int I=0;I<6;++I)for(int J=-13;J<=13;++J)
            Tuile({J*30.,-236+S*(I+.5)*26.,432-(I+.5)*13},29,31,S*26.565,FColor(178+J%7,89+I*3,51),true);
        Bloc({0,-236,432},{825,25,18},{202,132,68});
        for(int I=-1;I<=1;++I){
            Bloc({-279,I*105.,92},{13,13,104},Boiserie);
            for(int J=0;J<3;++J)Forme({-277.+J*5,I*105.,146},{8,45.-J*14,45.-J*14},J==1?FColor(153,45,21):FColor(239,223,174));
        }
    }
    void Ecurie(FColor Clan){
        Logis(0,-123,573,258,233,true,Clan);
        for(int S:{-1,1}){
            for(int I=0;I<5;++I)Bloc({S*283.,I*74.,61},{19,19,152},{94,56,28});
            for(int J:{46,92}){
                Bloc({S*283.,145,double(J)},{15,302,17},{148,88,45});
                Bloc({S*191.,293,double(J)},{195,15,17},{148,88,45});
            }
            Bloc({S*100.,295,66},{21,21,163},{75,43,20});
            Forme({S*199.,194,60},{76,61,57},{209,153,61});
            for(int I=0;I<3;++I)Bloc({S*(102.+I*68),8,140},{61,18,172},{53,36,23});
            Forme({S*170.,38,162},{23,29,53},{133,65,33},{0,0,24});
            Forme({S*170.,69,198},{22,47,19},{155,81,39},{0,0,24});
            for(int I:{-1,1})Forme({S*170.+I*13,44,224},{5,6,16},{91,45,23});
        }
    }
    void Engin(){
        FColor Bois(127,69,32),Fer(58,54,51);
        for(int S:{-1,1}){
            Bloc({S*69.,0,65},{26,300,32},Bois);
            Bloc({S*69.,12,137},{28,29,162},Bois);
            Bloc({S*69.,-48,132},{23,24,185},Bois,-37,0);
            for(int I:{-1,1}){
                Forme({S*97.,I*98.,48},{17,51,51},Fer);
                Forme({S*108.,I*98.,48},{12,43,43},Bois);
                Forme({S*117.,I*98.,48},{9,12,12},Fer);
            }
            Bloc({0,S*106.,69},{163,19,24},Fer);
        }
        Bloc({0,12,193},{178,34,31},Bois);
        Bloc({0,-51,159},{24,27,249},Bois,-34);
        Forme({0,-119,266},{44,37,18},Bois);
        Forme({0,-119,289},{28,28,28},Fer);
    }
};

// Rendu orthographique des mêmes triangles pour les miniatures du panneau.
inline UTexture2D* Vignette24(const FLaine& G)
{
    constexpr int D=160;
    TArray<FVector> P; FBox Cadre(ForceInit);
    for(auto M:G.V){
        FVector Q(.866*M.X-.5*M.Y,.30*M.X+.52*M.Y-.8*M.Z,.40*M.X+.693*M.Y+.60*M.Z);
        P.Add(Q);Cadre+=Q;
    }
    const double Facteur=(D-6)/FMath::Max(1.,FMath::Max(Cadre.GetSize().X,Cadre.GetSize().Y));
    for(auto& Q:P)Q=(Q-Cadre.GetCenter())*Facteur+FVector(D/2,D/2,0);
    TArray<FColor> Pixels;Pixels.Init(FColor(0,0,0,0),D*D);
    TArray<float> Z;Z.Init(-1e8f,D*D);
    for(int I=0;I<G.T.Num();I+=3){
        int J=G.T[I];
        FVector A=P[J],B=P[G.T[I+1]],C=P[G.T[I+2]],U=B-A,W=C-A;
        double Den=U.X*W.Y-U.Y*W.X;
        if(FMath::Abs(Den)<.00001)continue;
        FColor Teinte=(G.C[J]*float(.68+.55*FMath::Max(0.,G.N[J].Dot({-.55,.36,.75})))).ToFColor(true);
        Teinte.A=255;
        for(int Y=int(FMath::Min3(A.Y,B.Y,C.Y));Y<=FMath::Max3(A.Y,B.Y,C.Y);++Y)
        for(int X=int(FMath::Min3(A.X,B.X,C.X));X<=FMath::Max3(A.X,B.X,C.X);++X){
            double R=((X-A.X)*W.Y-(Y-A.Y)*W.X)/Den,S=(U.X*(Y-A.Y)-U.Y*(X-A.X))/Den;
            if(R<0||S<0||R+S>1)continue;
            double H=A.Z+R*U.Z+S*W.Z;
            int K=X+Y*D;
            if(Z.IsValidIndex(K)&&H>Z[K]){Z[K]=H;Pixels[K]=Teinte;}
        }
    }
    auto* Img=UTexture2D::CreateTransient(D,D,PF_B8G8R8A8);
    auto& Bulk=Img->GetPlatformData()->Mips[0].BulkData;
    FMemory::Memcpy(Bulk.Lock(LOCK_READ_WRITE),Pixels.GetData(),D*D*sizeof(FColor));
    Bulk.Unlock();Img->UpdateResource();return Img;
}
