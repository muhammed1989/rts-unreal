#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

// Y vers l'avant. Dimensions en cm avant mise à l'échelle de l'unité.
struct FGalop
{
    using V=FVector;
    using C=FLinearColor;
    struct FAnneau { V Centre; double Largeur,Epaisseur; };
    struct FPeau
    {
        UProceduralMeshComponent* Peau=nullptr;
        TArray<V> P,N;
        TArray<C> Teintes;
        TArray<int32> Faces;
        void Lier(AStaticMeshActor* A, UMaterialInterface* Matiere)
        {
            Peau=NewObject<UProceduralMeshComponent>(A);
            Peau->SetupAttachment(A->GetStaticMeshComponent());
            Peau->SetMobility(EComponentMobility::Movable);
            Peau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Peau->SetCanEverAffectNavigation(false);
            Peau->SetMaterial(0,Matiere);
            Peau->RegisterComponent();
        }

        // Sections elliptiques le long de la courbe musculaire.
        void Profil(C Teinte,std::initializer_list<FAnneau> Sections,int D=10)
        {
            const auto* S=Sections.begin();
            const int Fin=int(Sections.size())-1;
            const int Base=P.Num();
            for(int I=0;I<=Fin;++I)
            {
                const auto& A=S[FMath::Max(0,I-1)];
                const auto& B=S[FMath::Min(Fin,I+1)];
                const V T=(B.Centre-A.Centre).GetSafeNormal();
                const V Haut=V::CrossProduct(FMath::Abs(T.X)>.96?V::YAxisVector:V::XAxisVector,T).GetSafeNormal();
                const V Large=V::CrossProduct(T,Haut);
                const double Long=FMath::Max(0.01,(B.Centre-A.Centre).Size());
                for(int J=0;J<D;++J)
                {
                    const double U=2.*PI*J/D, X=FMath::Cos(U), Z=FMath::Sin(U);
                    const V Nor=(X*Large/S[I].Largeur+Z*Haut/S[I].Epaisseur-
                        T*((B.Largeur-A.Largeur)*X*X/S[I].Largeur+(B.Epaisseur-A.Epaisseur)*Z*Z/S[I].Epaisseur)/Long).GetSafeNormal();
                    P.Add(S[I].Centre+Large*(X*S[I].Largeur)+Haut*(Z*S[I].Epaisseur));
                    N.Add(Nor);
                    Teintes.Add(Teinte*float(.87+.13*Nor.Z));
                    if(I>0)
                    {
                        const int L=Base+(I-1)*D+J,R=Base+(I-1)*D+(J+1)%D;
                        Faces.Append({L,R,L+D,R,R+D,L+D});
                    }
                }
            }
        }
        void Ovale(V O,V R,C T,int D=10)
        {
            Profil(T,{{O-V(0,R.Y,0),.02,.02},{O-V(0,R.Y*.82,0),R.X*.57,R.Z*.57},
                {O-V(0,R.Y*.48,0),R.X*.88,R.Z*.88},{O,R.X,R.Z},
                {O+V(0,R.Y*.48,0),R.X*.88,R.Z*.88},{O+V(0,R.Y*.82,0),R.X*.57,R.Z*.57},{O+V(0,R.Y,0),.02,.02}},D);
        }
        void Trait(V A,V B,double R,C T,double Fin=1)
        {
            Profil(T,{{A,.02,.02},{A+(B-A)*.04,R,R},{B-(B-A)*.04,R*Fin,R*Fin},{B,.02,.02}},7);
        }
        void Envoyer()
        {
            if(!Peau)return; // Garder les triangles pour la miniature.
            if(!Peau->GetNumSections())Peau->CreateMeshSection_LinearColor(0,P,Faces,N,{},Teintes,{},false,false);
            else Peau->UpdateMeshSection_LinearColor(0,P,N,{},Teintes,{},false);
            P.Reset();N.Reset();Teintes.Reset();Faces.Reset();
        }
    };
    FPeau Corps,Tete,Soldat,Membres;
    double Phase=0,Temps=0,Course=0,Attente=0,Estoc=0;
    inline static const C Bai{.185f,.061f,.025f}, Ombre{.086f,.024f,.011f}, Noir{.014f,.009f,.009f},
        Cuir{.07f,.033f,.016f},Bronze{.69f,.37f,.089f},Fer{.20f,.24f,.28f},Clair{.58f,.64f,.64f},
        Lin{.83f,.73f,.52f},Peau{.58f,.29f,.13f},Ivoire{.95f,.89f,.72f};
    C Drap,Robe=Bai,Crins=Noir,Jarret=Ombre;
    void Creer(AStaticMeshActor* A,bool Ennemi,int Rang=0,bool Ottoman=false)
    {
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/M_Relief.M_Relief"));
        if(!M)return;
        if(A)A->GetStaticMeshComponent()->SetVisibility(false,false);
        if(A)for(auto* Element:{&Corps,&Tete,&Soldat,&Membres})Element->Lier(A,M);
        Drap=Ennemi?C(.62f,.032f,.018f):C(.012f,.28f,.32f);
        const bool Leger=Rang==1, Sipahi=Rang==2, Elite=Rang==3;
        const C Grenat(.54f,.022f,.009f),Acier(.37f,.43f,.48f),Or(.91f,.58f,.11f);
        const C Habit=Leger && Ottoman?Grenat:Elite?Fer:Drap;
        Robe=Leger?C(.62f,.60f,.53f):Sipahi?C(.30f,.095f,.028f):Elite?C(.047f,.035f,.032f):Bai;
        Crins=Leger?C(.20f,.19f,.17f):Noir;
        Jarret=Leger?C(.32f,.29f,.26f):Elite?Noir:Ombre;
        Corps.Profil(Robe,{{{0,-100,121},1,2},{{0,-94,124},22,24},{{0,-79,127},32,33},
            {{0,-61,126},35,35},{{0,-39,122},31,33},{{0,-18,117},34,35},{{0,6,118},37,38},
            {{0,35,122},36,39},{{0,55,123},31,38},{{0,72,123},22,30},{{0,82,123},1,2}},20);
        for(double K:{-1.,1.})
        {
            Corps.Ovale({21*K,49,121},{13,24,29},Robe,14);
            Corps.Ovale({19*K,-70,116},{16,23,32},Robe,14);
            Corps.Trait({K*29,37,146},{K*7,81,114},2.4,Cuir);
            Corps.Trait({K*28,39,144},{K*6,81,111},.8,Bronze);
            Corps.Ovale({K*33,-32,139},{5,22,22},Drap);
            Corps.Trait({K*37,-49,128},{K*37,-30,116},1.6,Bronze);
            Corps.Trait({K*37,-30,116},{K*37,-12,128},1.6,Bronze);
            for(int J=0;J<6;++J)Corps.Trait({K*36,-46.+J*5,126},{K*36,-46.+J*5,115},.95,Lin);
            Corps.Trait({K*34,16,145},{K*37,16,102},2.5,Cuir);
        }
        Corps.Ovale({0,80,113},{9,3,9},Bronze);
        Corps.Ovale({0,83,113},{6,2,6},Drap);
        Corps.Ovale({0,-9,152},{37,47,10},Drap,16);
        Corps.Ovale({0,-12,157},{27,34,10},Cuir,14);
        Corps.Trait({-29,-42,157},{29,-42,157},8.3,Lin);
        for(double K:{-1.,1.})Corps.Ovale({K*18,-42,157},{3,8.9,8.9},Cuir);
        // Les lames suivent séparément le bassin, le poitrail et le cou.
        if(Elite){
            for(int J=0;J<10;++J){
                double Y=-94.+J*16.5;
                double W=J==0?31.:J==9?33.:39.;
                double Z=J<3?124.:120.;
                Corps.Profil(J%2?Acier:Fer,{{{0,Y,Z},W-3,38},{{0,Y+8,Z},W,41},{{0,Y+16,Z},W+1,42}},16);
                Corps.Profil(J%3==0?Bronze:Clair,{{{0,Y+15,Z},W+1,42},{{0,Y+17,Z},W+1,42}},16);
            }
            Corps.Ovale({0,66,120},{32,21,34},Fer,14);
            Corps.Ovale({0,86,121},{13,4,13},Or);
            Corps.Ovale({0,89,121},{9,3,9},Drap);
        }
        if(Rang>0)for(double K:{-1.,1.}){
            double X=K*(Elite?42.:37.);
            Corps.Ovale({X,-34,131},{4,23,26},Drap);
            Corps.Ovale({X+K*3,-34,131},{2,10,10},Bronze);
            Corps.Trait({X,-53,116},{X,-34,103},1.7,Or);
            Corps.Trait({X,-34,103},{X,-15,116},1.7,Or);
        }
        Corps.Envoyer();

        Tete.Profil(Robe,{{{0,41,134},25,26},{{0,57,148},27,32},{{0,71,166},21,29},
            {{0,83,180},17,24},{{0,96,189},13,15},{{0,106,191},5,8}},18);
        Tete.Profil(Robe,{{{0,81,189},2,3},{{0,96,187},14,19},{{0,109,184},15,19},
            {{0,120,176},12,14},{{0,131,166},10,12},{{0,140,159},10,10},{{0,147,156},1,2}},16);
        Tete.Ovale({0,137,158},{10.4,11,9},Ombre);
        for(int J=0;J<11;++J)
        {
            const double U=J/10., Y=34.+55*U,Z=157.+49*U+7*FMath::Sin(U*PI);
            Tete.Trait({0,Y,Z},{-8,Y-7,Z-16},5,Crins,.33);
            Tete.Trait({1,Y,Z},{6,Y-7,Z-13},4,Crins,.27);
        }
        Tete.Trait({0,115,199},{0,133,178},2,Lin,.6);
        for(double K:{-1.,1.})
        {
            Tete.Profil(Jarret,{{{K*8,98,201},4,4},{{K*9,99,209},4,5},{{K*11,105,219},.3,.3}});
            Tete.Trait({K*13,105,193},{K*14,115,189},2.1,Ombre,.55);
            Tete.Ovale({K*13.9,110,188},{2,3,2.4},Noir);
            Tete.Ovale({K*15.6,111,189},{.48,.65,.65},Ivoire);
            Tete.Ovale({K*8,143,161},{2,3,1.8},Noir);
            Tete.Trait({K*8,130,153},{K*7,145,154},.9,Noir);
            Tete.Trait({K*12,98,204},{K*16,104,181},1.8,Cuir);
            Tete.Trait({K*16,104,181},{K*10,131,155},1.8,Cuir);
            Tete.Trait({K*11,125,155},{K*11,137,173},1.5,Cuir);
            Tete.Trait({K*11,137,173},{0,141,174},1.4,Bronze);
            Tete.Ovale({K*16,104,181},{2,4,4},Bronze);
            Tete.Ovale({K*11,130,155},{2,3,3},Bronze);
        }
        if(Elite){
            for(int J=0;J<5;++J){
                double Y=45+J*9.,Z=142.+J*10.,W=30.-J*2.;
                Tete.Profil(J%2?Fer:Acier,{{{0,Y,Z},W,32.-J},{{0,Y+9,Z+10},W,31.-J}},14);
                Tete.Profil(J==4?Bronze:Clair,{{{0,Y+7,Z+8},W+.6,32.-J},{{0,Y+9,Z+10},W+.6,32.-J}},14);
            }
            Tete.Profil(Acier,{{{0,99,202},13,7},{{0,114,197},12,6},{{0,136,172},7,4}},12);
            Tete.Trait({0,102,209},{0,136,176},2,Or);
            Tete.Ovale({0,113,204},{5,6,5},Drap);
        }
        Tete.Envoyer();

        Soldat.Profil(Habit,{{{0,-12,158},24,19},{{0,-12,168},23,18},{{0,-9,184},16,13},
            {{0,-6,203},23,15},{{0,-4,213},19,12},{{0,-3,216},8,9}},16);
        Soldat.Ovale({0,-9,182},{20,16,6},Cuir);
        Soldat.Ovale({0,6,182},{5,2,4},Bronze);
        for(int J=0;J<6;++J)Soldat.Trait({-12,7,188.+J*4},{12,7,188.+J*4},1.6,J%2?Fer:Bronze);
        Soldat.Ovale({0,-2,217},{9,9,13},Fer);
        Soldat.Ovale({0,1,230},{10,11,13},Peau,14);
        Soldat.Ovale({0,5,222},{9,8,7.5},Noir);
        Soldat.Trait({0,11,233},{0,14,227},2.1,Peau);
        if(Leger){
            Soldat.Ovale({0,-1,244},{13,14,13},Ottoman?Grenat:Drap,16);
            Soldat.Ovale({0,-1,237},{16,17,5},Ottoman?Ivoire:Cuir,16);
            Soldat.Ovale({0,-1,241},{15,16,4},Ottoman?Lin:Fer,16);
            Soldat.Trait({10,-7,238},{-9,11,245},3,Ottoman?Ivoire:Cuir);
            Soldat.Trait({-15,-19,209},{15,-20,209},6,Drap);
            Soldat.Trait({0,-19,209},{0,-41,173},10,Drap,1.3);
        }else if(Elite){
            Soldat.Profil(Acier,{{{0,0,234},14,15},{{0,0,245},13,13},{{0,0,258},6,6},{{0,0,271},.6,.6}},18);
            Soldat.Ovale({0,0,237},{15,16,4},Or,16);
            Soldat.Trait({0,15,236},{0,13,225},1.4,Bronze);
            Soldat.Trait({0,0,267},{0,-8,282},3,Ottoman?Or:Drap);
            for(int J=0;J<4;++J)
                Soldat.Ovale({0,-7,188.+J*6},{20.+J,16,5},J==2?Bronze:Acier,14);
        }else{
        Soldat.Profil(Fer,{{{0,-1,234},13,14},{{0,-1,244},11,12},{{0,-1,251},5,5},{{0,-1,259},.5,.5}},16);
        Soldat.Ovale({0,-1,257},{2,2,3},Bronze);
        Soldat.Ovale({0,-1,236},{14,15,4},Lin,16);
        Soldat.Ovale({0,-1,239},{13,14,3},Ivoire,16);
        if(Sipahi){
            Soldat.Trait({0,0,255},{0,-9,270},3,Drap,1.6);
            Soldat.Trait({0,-9,270},{0,-21,267},5,Drap,.1);
            Soldat.Trait({-15,6,209},{13,6,182},3.8,Bronze);
        }
        }
        if(Sipahi||Elite){
            const double R=Elite?33.:24.;
            Soldat.Ovale({-33,13,188},{5,R,R},Elite?Bronze:Cuir,16);
            Soldat.Ovale({-37,13,188},{4,R-3,R-3},Drap,16);
            Soldat.Ovale({-41,13,188},{5,R*.36,R*.36},Elite?Or:Bronze,14);
            for(int J=0;J<10;++J){
                double T=J*PI/5;
                Soldat.Ovale({-40,13+R*.7*FMath::Cos(T),188+R*.7*FMath::Sin(T)},{2,2,2},Clair,6);
            }
        }
        for(double K:{-1.,1.})
        {
            Soldat.Trait({K*1.5,12,233},{K*7,10,233},.9,Noir);
            Soldat.Ovale({K*4,11.4,231},{1.6,.6,.75},Noir);
            Soldat.Trait({K*1,13,226},{K*7,11,224},1.4,Noir);
            Soldat.Trait({K*10,-3,234},{K*10,-5,216},4,Fer);
            Soldat.Trait({K*14,-10,167},{K*40,16,144},11,Habit,.78);
            Soldat.Trait({K*40,16,144},{K*40,1,110},8,Cuir,.68);
            Soldat.Trait({K*40,17,144},{K*40,13,136},9,Noir);
            Soldat.Ovale({K*40,7,110},{6,13,5},Noir);
            Soldat.Trait({K*46,7,108},{K*40,-6,156},1.5,Bronze);
            Soldat.Trait({K*32,7,105},{K*48,7,105},1.7,Fer);
            const V Main(K*16,31,192);
            Soldat.Trait({K*18,-5,208},{K*27,1,182},8.8,Habit,.72);
            Soldat.Ovale({K*21,-4,207},{10,13,9},Leger?Habit:Fer);
            for(int J=0;J<3;++J)
            {
                Soldat.Ovale({K*(22+J),-4.+J,206.-J*3},{10.-J,13.-J,4},J==2?Bronze:Leger?Habit:Elite?Acier:Fer);
                Soldat.Ovale({K*39,11.-J*4,137.-J*3},{8,10,3},J==0?Bronze:Cuir);
            }
            Soldat.Trait({K*27,1,190},{K*28,1,194},8.9,Bronze);
            Soldat.Trait({K*20,-8,165},{K*42,13,149},6.5,Leger?Habit:Fer,.76);
            Soldat.Trait({K*27,1,182},Main,7.5,Cuir,.71);
            Soldat.Trait({K*26,6,184},{K*18,24,190},7,Fer,.82);
            Soldat.Ovale(Main,{5.8,7,5.8},Peau);
        }
        Soldat.Envoyer();
        Actualiser(0,0,0);
    }

    void Actualiser(double Parcours,double Delta,double Attaque)
    {

        Temps+=Delta;
        Attente+=Delta;
        const double Echelle=Corps.Peau?Corps.Peau->GetComponentScale().X:1.;
        const double Pas=Parcours/FMath::Max(.01,Echelle);
        Phase=FMath::Fmod(Phase+Pas/365.,1.);
        Course=FMath::FInterpTo(Course,FMath::Clamp(Pas/FMath::Max(.001,Delta*160.),0.,1.),Delta,14.);
        Estoc=FMath::FInterpTo(Estoc,Attaque,Delta,12.);
        if(Course<.001 && Estoc<.001 && Attente<.09 && Temps>0)return;
        Attente=0;
        const double Ondulation=FMath::Sin(2*PI*Phase);
        const double Z=(1-Course)*1.1*FMath::Sin(Temps*2.7)+Course*(2.-7*Ondulation);
        const double Angle=.071*Course*FMath::Cos(2*PI*Phase);
        const FQuat Rotation(V::XAxisVector,Angle);
        const V Origine=V(0,0,125+Z)-Rotation.RotateVector({0,0,125});
        if(Corps.Peau)Corps.Peau->SetRelativeLocationAndRotation(Origine,Rotation);
        auto CorpsVers=[&](V Point){return Origine+Rotation.RotateVector(Point);};
        const FQuat Cou(V::XAxisVector,Angle+.025*FMath::Sin(Temps*2)-.14*Course+.08*Ondulation*Course);
        const V Pivot(0,49,139),Nuque=CorpsVers(Pivot)-Cou.RotateVector(Pivot);
        if(Tete.Peau)Tete.Peau->SetRelativeLocationAndRotation(Nuque,Cou);
        const FQuat Dos(V::XAxisVector,-Course*.18-.05*Estoc);
        const V Selle(0,-10,162),Bassin=CorpsVers(Selle)-Dos.RotateVector(Selle)+V(0,0,Course*(4+4*Ondulation));
        if(Soldat.Peau)Soldat.Peau->SetRelativeLocationAndRotation(Bassin,Dos);
        const V Main=Bassin+Dos.RotateVector({16,31,192});
        const V Lance=V(.25,.33+Estoc*1.25,1.-Estoc*.9).GetSafeNormal();
        Membres.Trait(Main-Lance*99,Main+Lance*107,1.8,Cuir);
        Membres.Trait(Main+Lance*102,Main+Lance*126,4,Clair,.05);
        Membres.Trait(Main+Lance*96,Main+Lance*103,2.4,Bronze);
        for(double K:{-1.,1.})
        {
            const V Bride=Nuque+Cou.RotateVector({K*11,130,155});
            const V Poing=Bassin+Dos.RotateVector({K*16,31,192});
            const V Milieu=(Bride+Poing)*.5+V(K*16,0,-12);
            Membres.Trait(Bride,Milieu,.95,Cuir);
            Membres.Trait(Milieu,Poing,.95,Cuir);
            for(int I=0;I<2;++I)
            {
                const bool Avant=I==0;
                // Quatre battues distinctes. En appui, le sabot recule de la distance avancée.
                const double U=FMath::Fmod(Phase+(Avant?.62:.08)+(K>0?.125:0.),1.);
                const double T=FMath::Max(0.,(U-.26)/.74);
                const double Balancement=U<.26?47.45-U*365.:-47.45*FMath::Cos(T*PI);
                const double Levee=Course*FMath::Square(FMath::Sin(T*PI))*(Avant?43.:34.);
                const double X=K*19;
                const V Hanche=CorpsVers({X,Avant?49.:-66.,116});
                const V Pied(X,(Avant?54.:-65.)+K*5+Course*Balancement,12+Levee);
                const V Axe=Pied-Hanche;
                const V Pli=V::CrossProduct(V::XAxisVector,Axe).GetSafeNormal()*(Avant?1.:-1.);
                const double Flex=FMath::Sqrt(FMath::Max(9.,FMath::Square(57.)-Axe.SizeSquared()*.25));
                const double PliRepos=Avant?2.5:14.;
                const V Genou=(Pied+Hanche)*.5+Pli*FMath::Lerp(PliRepos,Flex*(Avant?.95:.76),Course);
                const V Coude=Hanche*.55+Genou*.45-Pli*(Avant?6.:20.);
                Membres.Profil(Robe,{{Hanche+V(0,0,16),9,12},{Hanche,14,20},{Coude,10,13},{Genou,6,6}},10);
                Membres.Ovale(Genou,{6.3,6.6,7},Jarret,10);
                Membres.Trait(Genou,Pied,5.6,Jarret,.7);
                Membres.Ovale(Pied,{5,6,6},K>0?Lin:Noir,8);
                Membres.Profil(Noir,{{Pied+V(0,3,-12),6,8},{Pied+V(0,2,-10),6,8},{Pied,5,5}},8);
            }
        }
        const V Queue=CorpsVers({0,-92,143});
        for(int J=-2;J<=2;++J)
        {
            const double M=FMath::Sin(Temps*5+J*.6);
            const V Pointe=Queue+V(J*4+5*M,-23-69*Course+J*2,-108+Course*44+J*5+6*M);
            Membres.Profil(J%2?Crins:Crins*1.35f,{{Queue,4,5},{Queue+V(J*1.6,-14,-13),4.3,5},
                {Queue+V(J*2,-21-13*Course,-38+13*Course),5,6},
                {Queue+V(J*2.7,-23-34*Course,-68+24*Course+2*M),4.6,6},
                {Pointe+V(0,5+16*Course,21-13*Course),3,3.8},{Pointe,.2,.3}},7);
        }
        Membres.Envoyer();
    }
};
