#pragma once
#include "Charpente.h"

struct FTopkapi : FCharpente
{
    // Pans fermés par des anneaux superposés. Un seul maillage pour le palais.
    void Tambour(double X,double Y,double Z,double H,double Bas,double Haut,FColor Teinte,int Faces=8,double Aspect=1.)
    {
        for(int I=0;I<Faces;++I){
            double Angle=2*PI*I/Faces;
            auto Point=[&](double Delta,double R,double E){
                return FVector(X+R*FMath::Cos(Angle+Delta),Y+Aspect*R*FMath::Sin(Angle+Delta),Z+E);
            };
            const FVector A=Point(-PI/Faces,Bas,0),B=Point(PI/Faces,Bas,0);
            const FVector D=Point(-PI/Faces,Haut,H),E=Point(PI/Faces,Haut,H);
            FVector Norm=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
            const int K=V.Num();
            for(auto P:{A,B,E,D}){
                V.Add(P);N.Add(Norm);C.Add(FLinearColor::FromSRGBColor(Teinte));
            }
            T.Append({K,K+2,K+1,K,K+3,K+2});
        }
    }

    void Palais(FColor Clan)
    {
        const FColor Marbre(235,216,179),Pierre(202,180,144),Socle(141,120,97),Ardoise(51,76,88);
        const FColor OrFin(240,183,68),Bronze(156,91,36),Cedre(92,46,25);
        Bloc({0,0,-12},{1100,1100,52},Socle);
        Bloc({0,0,16},{1060,1060,9},Marbre);
        Bloc({0,0,22},{128,934,5},Pierre);
        Bloc({0,48,22},{914,115,5},Pierre);
        for(int I=-8;I<=8;++I)for(int J=-1;J<=1;++J){
            Bloc({J*40.,I*47.,25},{39,46,3},FColor(181+(I+8)%5*6,151+J*8,117));
            Bloc({I*46.,48+J*35.,25},{45,34,3},FColor(190+J*9,155+(I+8)%4*5,122));
        }
        // Enceinte basse pour garder une vue dégagée depuis le sud.
        for(int S:{-1,1}){
            Bloc({S*518.,0,84},{48,1050,143},Pierre);
            Bloc({S*518.,0,152},{58,1060,14},Marbre);
            Bloc({0,S*489.,84},{1024,44,143},Pierre);
            Bloc({0,S*489.,152},{1040,54,14},Marbre);
            for(int I=-10;I<=10;++I){
                double Q=I*48.;
                Bloc({S*518.,Q,171},{40,26,34},Marbre);
                Bloc({Q,S*489.,171},{26,40,34},Marbre);
            }
            for(int D:{-1,1}){
                Bloc({S*496.,D*488.,103},{102,110,184},Marbre);
                Bloc({S*496.,D*488.,194},{108,117,14},Socle);
                Forme({S*496.,D*488.,200},{53,55,43},Ardoise,{},16);
                Forme({S*496.,D*488.,251},{6,6,12},OrFin);
            }
            for(int J=0;J<2;++J){
                double Y=J?211.:-106.;
                Bloc({S*216.,Y,28},{255,161,13},Socle);
                Bloc({S*216.,Y,37},{236,145,9},{86,125,52});
                for(int D:{-1,1}){
                    Forme({S*216.,Y+57*D,51},{109,16,19},{49,93,42});
                    Forme({S*216.+D*86,Y,71},{23,25,66},{27,73,43});
                    Forme({S*216.+D*38,Y,48},{22,29,14},{140,67,48});
                }
            }
            for(int J=0;J<6;++J)for(int I=0;I<8;++I){
                double Q=248+I*33.+(J%2)*14;
                Bloc({S*Q,512,37.+J*20},{32,3,19},FColor(198+(I*7+J*3)%23,179+(I+J)%4*5,145));
            }
            // Galeries latérales, les claveaux sont posés dans le plan des arches.
            int Debut=V.Num();
            for(int I=-3;I<=3;++I){
                double X=I*110.;
                Bloc({X,387,94},{16,16,145},Marbre);
                for(double Z:{39.,155.})Bloc({X,387,Z},{29,27,19},Pierre);
                if(I==3)continue;
                for(int J=0;J<11;++J){
                    double Angle=(J+.5)*PI/11;
                    Bloc({X+55+55*FMath::Cos(Angle),387,150+52*FMath::Sin(Angle)},
                          {20,19,17},J%2?Marbre:Pierre,0,Angle*180/PI);
                }
            }
            Bloc({0,434,209},{726,121,16},Cedre);
            Bloc({0,434,220},{732,123,15},Ardoise);
            Bloc({0,379,204},{723,10,9},OrFin);
            FRotator Rotation(0,-90*S,0);
            for(int I=Debut;I<V.Num();++I){
                V[I]=Rotation.RotateVector(V[I]);N[I]=Rotation.RotateVector(N[I]);
            }
        }
        // Pavillon du divan à large débord et coupole centrale.
        Bloc({0,-346,36},{636,226,34},Pierre);
        Bloc({0,-397,160},{535,106,223},Marbre);
        for(int I=-3;I<=3;++I){
            double X=I*88.;
            Bloc({X,-342,147},{55,8,159},Cedre);
            Bloc({X,-336,153},{38,7,124},Clan);
            Bloc({X,-256,157},{19,19,212},Marbre);
            for(double Z:{64.,248.})Bloc({X,-256,Z},{32,32,21},OrFin);
        }
        Bloc({0,-342,272},{691,300,28},Cedre);
        Bloc({0,-342,289},{699,306,9},OrFin);
        Tambour(0,-342,293,99,493,235,{196,131,51},4,.44);
        Bloc({0,-342,393},{339,151,10},OrFin);
        Tambour(0,-342,393,47,105,105,Marbre,16);
        Forme({0,-342,438},{113,113,91},Ardoise,{},24);
        Forme({0,-342,536},{12,12,24},OrFin);
        // Nervures du toit, bordure de cuivre et consoles du pavillon.
        for(int S:{-1,1}){
            for(int I=-12;I<=12;++I){
                Bloc({I*13.,-342+S*115.,344},{3,127,4},OrFin,S*52);
                Bloc({I*27.,-188,281},{12,9,13},OrFin);
            }
            for(int I=-3;I<=3;++I)
                Bloc({S*257.,-342+I*20.,344},{211,3,4},OrFin,0,-S*29);
            for(int J=-3;J<=3;++J)Bloc({J*88.+S*12,-238,229},{9,12,43},Bronze,0,S*32);
            for(int I=-7;I<=7;++I)Bloc({S*434.,I*49.,228},{123,3,5},Bronze);
        }
        for(int J=0;J<16;++J){
            double U=J*PI/8;
            Forme({92*FMath::Cos(U),-342+92*FMath::Sin(U),410},{7,7,17},Bronze);
        }
        // Fontaine
        Tambour(0,48,23,24,64,64,Marbre,16);
        Forme({0,48,44},{63,63,5},{34,156,169}, {},16);
        Forme({0,48,60},{12,12,28},OrFin);
        // Porte encadrée de deux tours octogonales.
        Bloc({0,443,153},{285,128,265},Marbre);
        Bloc({0,446,284},{304,139,14},Ardoise);
        Bloc({0,513,103},{134,12,175},Cedre);
        Forme({0,514,181},{67,7,65},Cedre,{},20);
        for(int J=0;J<13;++J){
            double Angle=(J+.5)*PI/13;
            Bloc({73*FMath::Cos(Angle),519,183+73*FMath::Sin(Angle)},
                 {19,17,18},J%2?Pierre:Socle,0,Angle*180/PI);
        }
        for(int S:{-1,1}){
            double X=S*165.;
            Bloc({S*75.,520,101},{18,15,167},Pierre);
            for(double Z:{72.,145.})Bloc({S*34.,521,Z},{53,5,8},Bronze);
            Tambour(X,434,12,317,100,92,Marbre);
            for(double Z:{48.,232.,310.})Tambour(X,434,Z,14,101,101,Pierre);
            Tambour(X,434,324,26,92,112,Bronze);
            Tambour(X,434,350,28,112,112,Clan);
            Tambour(X,434,378,12,114,114,OrFin);
            Tambour(X,434,390,233,114,5,Ardoise);
            Tambour(X,434,597,38,19,4,OrFin);
            Forme({X,434,639},{9,9,16},OrFin);
            for(int I=0;I<8;++I){
                double A=I*PI/4;
                Bloc({X+87*FMath::Cos(A),434+87*FMath::Sin(A),270},{12,12,46},Cedre);
            }
            for(int I=0;I<8;++I){
                double D=I*45.;
                const FRotator Rotation(0,D,0);
                for(int J=0;J<12;++J){
                    double Z=34.+J*16,R=92.4-(Z-12)*.023;
                    int Nombre=J%2?3:2;
                    for(int K=0;K<Nombre;++K){
                        int Debut=V.Num();
                        double Largeur=R*.815/Nombre;
                        double Centre=(K-(Nombre-1)*.5)*Largeur;
                        int Nuance=(I*5+J*17+K*7)%23;
                        Bloc({R,Centre,Z},{3,Largeur-1,15},FColor(216+Nuance,195+Nuance,163+Nuance));
                        for(int L=Debut;L<V.Num();++L){
                            V[L]=FVector(X,434,0)+Rotation.RotateVector(V[L]);N[L]=Rotation.RotateVector(N[L]);
                        }
                    }
                }
            }
            Bloc({X,525,164},{54,8,109},Clan);
            Bloc({X,530,121},{55,5,9},OrFin);
            for(int D:{-1,1}){
                Bloc({X+D*23,531,164},{3,4,103},OrFin);
                Bloc({X,531,166},{23,5,23},OrFin,0,D*45);
                Bloc({X,534,166},{12,3,12},Clan,0,D*45);
            }
            for(int J=0;J<5;++J){
                Bloc({S*(7.+J*13),520,97},{12,5,156},J%2?Cedre:FColor(109,55,26));
                for(double Z:{71.,145.})Forme({S*(7.+J*13),526,Z},{3,4,3},OrFin);
            }
            Forme({S*15.,525,109},{7,5,7},OrFin);
        }
    }
};
