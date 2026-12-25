// Valens: two tiers of arches with clear spans on the crossing streets.
{
    const double Z=Hauteur[CaseLocale(36,40)]+105;
    FByzance Pont{Futaie,FVector(64*Pas,61*Pas,Z)};
    for(int I=-2;I<=2;++I){
        const double X=I*600.;
        Pont.Blocage(X,0,-620,126,126,1257,Pont.Rouge);
        for(int J=0;J<8;++J)Pont.Blocage(X,0,J*83,135,137,19,Pont.Pierre);
        if(I==2)continue;
        for(int N=0;N<2;++N){
            const double Y=N*314+66;
            for(int J=0;J<20;++J){
                auto A=[&](int K,double R,double D){
                    const double T=K*PI/20.;
                    return FVector(X+300+R*FMath::Cos(T),D,Y+R*FMath::Sin(T));
                };
                for(int S:{-1,1}){
                    const int P=S>0?J+1:J,Q=S>0?J:J+1;
                    Pont.Face(A(P,236,S*61),A(P,299,S*61),A(Q,299,S*61),A(Q,236,S*61),J%3?Pont.Pierre:Pont.Rouge);
                }
                Pont.Face(A(J,236,-61),A(J,236,61),A(J+1,236,61),A(J+1,236,-61),Pont.Rouge);
            }
            Pont.Blocage(X+300,0,Y+230,600,122,67,Pont.Pierre);
        }
    }
    Pont.Blocage(0,0,668,2550,153,42,Pont.Rouge);
    FRandomStream Verger(145308);
    auto PlanterCour=[&](double X,double Y,bool Fin){
        const FVector2D Q(X+28,Y+21);
        Arbre(Futaie,Verger,FVector(Q.X*Pas,Q.Y*Pas,Relief(Hauteur,Q)-6),Verger.FRandRange(.48f,.73f),Fin,Aspect);
    };
    for(int I=0;I<11;++I){
        PlanterCour(30.2+I,45.68,I%2==0);
        PlanterCour(30.2+I,48.55,I%3!=0);
        PlanterCour(31.3+I,41.08,I%4==0);
    }
    for(int I=0;I<8;++I){
        PlanterCour(71.37,53.35+I,true);
        PlanterCour(76.61,52.4+I*.67,I%3!=0);
    }
    for(int I=0;I<5;++I)PlanterCour(78.65+I*.65,51.58,true);
    // Blachernae palace, at the high north-west corner.
    FByzance Palais{Futaie,FVector(68*Pas,51*Pas,630)};
    for(int I=-1;I<=1;++I){
        double X=I*285;
        int H=I?450:580;
        Palais.Blocage(X,0,-74,279,665,H+74,Palais.Rouge);
        for(int N=1;N<6;++N)Palais.Blocage(X,0,N*72,283,671,11,Palais.Pierre);
        for(int N=-2;N<=2;++N)for(int J=0;J<3;++J)
            Palais.Blocage(X+N*51,339,64+123*J,27,15,84,Palais.Ombre);
        Palais.Blocage(X,0,H,315,691,36,Palais.Plomb);
        Palais.Calotte(X,0,H+74,I?108:157,I?88:132,18);
    }
    // A public square with a banded porphyry column on the Mese.
    FByzance Place{Futaie,FVector(65*Pas,70*Pas,Hauteur[CaseLocale(37,49)])};
    for(int J=0;J<4;++J)Place.Blocage(0,0,J*23,268-33*J,268-33*J,24,Place.Pierre);
    for(int J=0;J<9;++J){
        Place.Blocage(0,0,92+58*J,82,82,58,FLinearColor(.29f,.08f,.062f));
        Place.Blocage(0,0,142+58*J,91,91,8,Place.Plomb);
    }
    Place.Blocage(0,0,614,141,141,42,Place.Pierre);
    Place.Blocage(0,0,655,15,15,121,Place.Or);
    Place.Blocage(0,0,727,86,15,15,Place.Or);
}