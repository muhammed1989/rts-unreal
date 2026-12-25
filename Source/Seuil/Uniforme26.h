#pragma once
#include "Atelier24.h"
#include "Galop.h"

struct FUniforme26 : FCharpente
{
    const FColor Ornement{235,174,66},Rouge{161,29,25}, Ombre{60,31,24}, Acier{149,162,165}, Ivoire{253,234,184};
    // Un pan par côté, avec doublure et galon. Coordonnées locales du torse.
    void Integrer(const FGalop::FPeau& M){
        int Base=V.Num();
        V.Append(M.P);N.Append(M.N);C.Append(M.Teintes);
        for(int I:M.Faces)T.Add(Base+I);
    }
    void Dolman()
    {
        FGalop::FPeau M;
        const FLinearColor Soie(.31f,.009f,.006f),Bord(.65f,.29f,.047f),Cuir(.08f,.026f,.009f);
        for(double K:{-1.,1.}){
            // Pans de caftan évasés
            for(int J=0;J<10;J++){
                double A=PI*J/12.,X=K*FMath::Sin(A),Y=-FMath::Cos(A);
                auto Point=[&](double Z,double L,double D){return FVector(X*L,Y*D-3,Z);};
                M.Profil(Soie*float(.86+.13*FMath::Cos(J*2.)),{{Point(140,20,14),4,4},{Point(123,21,17),4,4},
                    {Point(102,18,14),4,4},{Point(80,24,17),5,5},{Point(54,34,22),6,6},{Point(50,34,22),5,5}});
                M.Trait(Point(53,34,22),Point(51,34,22),6,Bord);
            }
            M.Profil(Bord,{{{K*17,10,140},1,1},{{K*18,11,124},1,1},{{K*16,9,101},1,1},{{K*29,13,51},1,1}});
            for(int J=0;J<3;J++){
                double X=K*(21+J*2.),Z=146.-J*4.;
                M.Profil(Cuir,{{{X,0,Z},7,10},{{X,0,Z-4},10,14},{{X,0,Z-5},10,14}},16);
                M.Profil(Bord,{{{X,0,Z-4},10.3,14.4},{{X,0,Z-5},10.3,14.4}},16);
            }
        }
        // Plis obliques plus serrés à la ceinture et encolure croisée.
        const int Base=M.P.Num();
        for(int J=0;J<=36;J++){
            double U=J/36.,Z=97.+U*49;
            double R=21+3.5*FMath::Sin(U*PI)-12*FMath::Pow(U,8.);
            for(int I=0;I<56;I++){
                double A=2*PI*I/56.,X=FMath::Cos(A),Y=FMath::Sin(A);
                double Phase=A*13+2*U+FMath::Sin(4*A+U*7);
                double Pli=.63*FMath::Sin(Phase)+.55*(1-U)*FMath::Cos(U*33+5*X);
                M.P.Add({X*(R+Pli),Y*(R*.78+Pli),Z});
                M.N.Add(FVector(X-.25*Y*FMath::Cos(Phase),Y+.25*X*FMath::Cos(Phase),.5*FMath::Pow(U,6.)).GetSafeNormal());
                M.Teintes.Add(Soie*float(.72+.24*Pli+.05*FMath::Sin(J*157.+I*79.)));
                if(J){
                    int L=Base+(J-1)*56+I,H=Base+(J-1)*56+(I+1)%56;
                    M.Faces.Append({L,H,L+56,H,H+56,L+56});
                }
            }
        }
        for(double K:{-1.,1.}){
            M.Profil(Cuir,{{{K*10,8,145},2,2},{{K*6,16,137},2.4,2.4},{{0,19,126},1.5,1.5}});
            M.Trait({K*6,18,137},{0,20,126},.64,Bord);
            M.Profil(Bord,{{{K*12,15,134},.6,.6},{{K*13,17,121},.6,.6},{{K*11,15,102},.6,.6}});
        }
        for(int J=0;J<5;J++){
            double Z=107.+J*4.4;
            M.Profil(Cuir,{{{-10,17,Z},.65,.65},{{0,20,Z-1},.74,.74},{{10,17,Z},.65,.65}});
            for(double K:{-1.,1.})M.Ovale({K*10,17,Z},{1.05,1,1.05},Bord);
        }
        M.Profil(Cuir,{{{0,0,94},23,18},{{0,0,102},22,18}},24);
        M.Ovale({0,18,98},{4,1,3},Bord);
        M.Ovale({0,-24,112},{25,4,25},Cuir,20);
        M.Ovale({0,-27,112},{10,4,10},Bord);
        Integrer(M);
    }
    void Portrait(bool Janissaire,FColor Camp)
    {
        const FColor Chair(193,127,83);
        Forme({0,0,45},{32,17,44},Janissaire?Rouge:Camp,{},16);
        Forme({0,0,82},{16,15,23},Chair,{},18);
        Forme({0,1,69},{15,15,12},Ombre);
        for(int S:{-1,1}){
            Forme({S*6.,14,84},{2,2,1.4},Ombre);
            Forme({S*6.,14,88},{5,2,1.3},Ombre);
            Forme({S*6.,16,75},{8,2,2.4},Ombre,{S*16.,0,0});
            Forme({S*28.,0,50},{12,19,21},Acier);
            for(double Z:{55.,61.})Forme({S*28.,0,Z},{13,19,3},Ornement);
        }
        Forme({0,16,80},{3,4,5},Chair);
        if(Janissaire){
            for(int J=0;J<10;++J)Forme({0,-J*.6,95.+J*4.},{17.+J*.34,17,7},Ivoire,{},16);
            Forme({0,0,94},{18,18,5},Ornement);
            Bloc({0,17,105},{4,4,30},Ornement);
            Bloc({-25,24,57},{9,9,121},Ombre,0,-18);
            Bloc({-21,26,69},{5,6,96},Acier,0,-18);
        }else{
            Forme({0,0,98},{20,20,18},Acier,{},18);
            Forme({0,0,94},{21,21,4},Ornement,{},18);
            Forme({0,0,114},{6,6,11},Ornement);
            Forme({24,19,29},{26,7,26},Ornement,{},20);
            Forme({24,22,29},{23,7,23},Camp,{},20);
            Forme({24,26,29},{10,7,10},Acier,{},14);
            Bloc({-37,25,26},{6,7,40},Ombre);
            Bloc({-37,25,41},{35,8,7},Ornement);
            Bloc({-37,25,84},{13,7,81},{208,220,232});
            Bloc({-34,29,84},{4,2,80},{255,255,255});
            Forme({-37,25,124},{6,3,10},{218,230,240});
        }
    }
    void Cheval(int Rang,bool Ottoman)
    {
        FGalop Modele;
        Modele.Creer(nullptr,false,Rang,Ottoman);
        const FRotator R(0.,18.,22.);
        for(auto* M:{&Modele.Corps,&Modele.Tete,&Modele.Soldat,&Modele.Membres}){
            const int Debut=V.Num();
            for(auto I:M->Faces)T.Add(Debut+I);
            for(auto Q:M->P)V.Add(R.RotateVector(Q));
            for(auto Q:M->N)N.Add(R.RotateVector(Q));
            C.Append(M->Teintes);
        }
    }
};
