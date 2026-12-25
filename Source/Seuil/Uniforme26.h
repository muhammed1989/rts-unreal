#pragma once
#include "Atelier24.h"
#include "Galop.h"

struct FUniforme26 : FCharpente
{
    const FColor Ornement{235,174,66},Rouge{161,29,25}, Ombre{60,31,24}, Acier{149,162,165}, Ivoire{253,234,184};
    // Un pan par côté, avec doublure et galon. Coordonnées locales du torse.
    void Dolman()
    {
        for(int S:{-1,1}){
            for(int I=0;I<16;++I){
                double U=I/15.;
                double X=S*(17+12*U*U);
                double Y=-7-13*U*U;
                double Z=139-79*U;
                Forme({X,Y,Z},{6+4*U,15+2*U,7},I==15?Ornement:Rouge,{},10);
                Forme({X+S*4,Y+12,Z},{1.6,2.1,5},Ornement,{},8);
            }
            for(int I=0;I<3;++I){
                Forme({S*(23.+I*2),0,140.-5*I},{12,16,6},I==1?FColor(117,81,47):FColor(86,68,53),{},12);
                Forme({S*(23.+I*2),0,137.-5*I},{12,16,2},Ornement,{},12);
            }
            for(int I=0;I<7;++I)Forme({S*(13.-I*.6),15,133.-4*I},{2,2,2},Ornement,{},8);
        }
        Forme({0,-21,112},{28,6,28},Ornement,{},16);
        Forme({0,-24,112},{26,6,26},Ombre,{},16);
        Forme({0,-29,112},{10,4,10},Ornement,{},14);
        Bloc({-26,-8,83},{4,6,74},Ombre,24);
        Bloc({-26,3,111},{13,11,4},Ornement,24);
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
