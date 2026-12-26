#pragma once
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"

// Deux sections partagées par tous les foyers. Aucune collision, même sur les décombres.
struct FFrontFX43 {
    using V=FVector;
    using C=FLinearColor;
    struct FStream {
        TArray<V> P,N;
        TArray<int32> T;
        TArray<FVector2D> UV;
        TArray<C> Teintes;
        void Reset(){P.Reset();N.Reset();T.Reset();UV.Reset();Teintes.Reset();}
        void Face(V A,V B,V D,V E,C Teinte){
            const int I=P.Num();
            V Norm=V::CrossProduct(D-A,B-A).GetSafeNormal();
            P.Append({A,B,D,E});UV.Append({{0,0},{1,0},{1,1},{0,1}});
            for(int J=0;J<4;++J){N.Add(Norm);Teintes.Add(Teinte);}
            T.Append({I,I+1,I+2,I,I+2,I+3});
        }
        void Pierre(V O,V Dim,FQuat Q,C K,int Graine){
            FRandomStream R(Graine);
            V Bas[6],Sommet[6];
            for(int I=0;I<6;++I){
                double A=PI*I/3.+R.FRandRange(-.16,.16);
                V D(cos(A)*Dim.X,sin(A)*Dim.Y,0);
                Bas[I]=O+Q.RotateVector(D*R.FRandRange(.37,.68)-V(0,0,.42*Dim.Z));
                Sommet[I]=O+Q.RotateVector(D*R.FRandRange(.21,.56)+V(0,0,Dim.Z*R.FRandRange(.22,.63)));
            }
            for(int I=0;I<6;++I){
                const int J=(I+1)%6;
                Face(Bas[I],Sommet[I],Sommet[J],Bas[J],K*R.FRandRange(.72f,1.08f));
            }
            Face(Sommet[3],Sommet[2],Sommet[1],Sommet[0],K);
            Face(Sommet[0],Sommet[5],Sommet[4],Sommet[3],K*.91f);
            Face(Bas[0],Bas[1],Bas[2],Bas[3],K*.66f);
            Face(Bas[3],Bas[4],Bas[5],Bas[0],K*.64f);
        }
        void Bloc(V O,V Dim,FQuat Q,C K){
            V X=Q.GetAxisX()*Dim.X*.5,Y=Q.GetAxisY()*Dim.Y*.5,Z=Q.GetAxisZ()*Dim.Z*.5;
            Face(O-X-Y+Z,O-X+Y+Z,O+X+Y+Z,O+X-Y+Z,K);
            Face(O-X-Y-Z,O+X-Y-Z,O+X+Y-Z,O-X+Y-Z,K);
            Face(O-X-Y-Z,O-X-Y+Z,O+X-Y+Z,O+X-Y-Z,K);
            Face(O-X+Y-Z,O+X+Y-Z,O+X+Y+Z,O-X+Y+Z,K);
            Face(O-X-Y-Z,O-X+Y-Z,O-X+Y+Z,O-X-Y+Z,K);
            Face(O+X-Y-Z,O+X-Y+Z,O+X+Y+Z,O+X+Y-Z,K);
        }
        void Trait(V A,V B,double R,C K){
            Bloc((A+B)*.5,{(B-A).Size(),R,R},(B-A).Rotation().Quaternion(),K);
        }
        void Envoyer(UProceduralMeshComponent* M,int Index){
            if(!P.Num()){if(M->GetProcMeshSection(Index))M->ClearMeshSection(Index);return;}
            M->CreateMeshSection_LinearColor(Index,P,T,N,UV,Teintes,{},false,false);
        }
    } Dur,Brume;
    struct FZone {
        V Base,Rayon;
        double Mort=-1.;
        int Graine=0;
        bool Mur=false;
        int Phase=-1;
    };
    struct FCollision {
        V O,Dir;
        double Debut,Vie;
        int Sorte,Graine;
        double Portee;
    };
    TArray<FCollision> Chocs;
    TMap<int,FZone> Zones;
    TMap<int,V> Secousses;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<TWeakObjectPtr<UPointLightComponent>> Lampes;
    TStrongObjectPtr<UNiagaraSystem> Poussiere;
    V Droite,Haut,Focus;
    double Temps=0,Prochain=0,Zoom=0,Camera=0,ProchainePoussiere=0;
    int Lumieres=0,Fumees=0,Fragments=0,Nuages=0,Detail=0;
    bool Dessiner=false;
    void Initialiser(UWorld* W){
        AActor* S=W->SpawnActor<AActor>();
        auto* M=NewObject<UProceduralMeshComponent>(S);
        S->SetRootComponent(M);
        M->SetMobility(EComponentMobility::Movable);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);M->SetCastShadow(false);
        M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/M_Relief.M_Relief")));
        M->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/SiegeFX/M_Cendres.M_Cendres")));
        M->RegisterComponent();Mesh=M;
        Lire();Poussiere.Reset(LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/SeuilU2/SiegeFX/NS_Eboulement.NS_Eboulement")));
        for(int I=0;I<4;++I){
            auto* L=NewObject<UPointLightComponent>(S);
            L->SetMobility(EComponentMobility::Movable);L->SetCastShadows(false);
            L->SetLightColor(C(1,.285f,.054f));L->SetAttenuationRadius(610);
            L->SetVisibility(false);L->RegisterComponent();Lampes.Add(L);
        }
        UE_LOG(LogTemp,Display,TEXT("SIEGE43 niagara=%d voile=%d"),Poussiere.IsValid(),M->GetMaterial(1)!=nullptr);
    }
    void Debut(UWorld* W,double Dt,V Centre,double Distance,FRotator Vue){
        if(!Mesh.IsValid())Initialiser(W);
        Focus=Centre;Zoom=Distance;Temps+=Dt;
        Camera=FMath::Max(0.,Camera-32*Dt);
        Droite=Vue.Quaternion().GetAxisY();Haut=Vue.Quaternion().GetAxisZ();
        Dessiner=Temps>=Prochain;
        if(!Dessiner)return;
        Prochain=Temps+(Zoom<5600?.033:.066);
        Dur.Reset();Brume.Reset();Fumees=Fragments=Lumieres=Detail=0;
        Chocs.RemoveAllSwap([&](const FCollision& E){return Temps-E.Debut>=E.Vie;});
    }
    void Halo(V O,double Energie){
        if(Lumieres>=Lampes.Num() || Zoom>9500 || !Lampes[Lumieres].IsValid())return;
        auto* L=Lampes[Lumieres++].Get();L->SetWorldLocation(O);L->SetIntensity(Energie);L->SetVisibility(true);
    }
    void Voile(V O,double X,double Z,C K,double Angle=0){
        if(Brume.P.Num()>=3072 || K.A<.008)return;
        V U=(Droite*FMath::Cos(Angle)+Haut*FMath::Sin(Angle))*X;
        V D=(Haut*FMath::Cos(Angle)-Droite*FMath::Sin(Angle))*Z;
        Brume.Face(O-U-D,O+U-D,O+U+D,O-U+D,K);
    }
    void Choc(V O,V Dir,int Sorte,double Vie,double Portee=0.){
        if(Chocs.Num()>=192 || V::Dist2D(O,Focus)>Zoom*1.35)return;
        Chocs.Add({O,Dir.GetSafeNormal2D(),Temps,Vie,Sorte,int(Temps*100)+int(O.X),Portee});
        if((Sorte==1 || Sorte==2) && V::Dist2D(O,Focus)<Zoom*.53 && Zoom<5500)Camera=Sorte==1?7:4;
        Prochain=Temps;
    }
    void Panache(V O,double R,int N,bool Noir,double Age,double Opacite){
        for(int I=0;I<N;++I){
            double U=FMath::Frac(Age*.39+double(I)/N);
            V P=O+V((.28*FMath::Sin(4*U+I)+U*.86)*R,.28*R*FMath::Cos(I*6.7+U),R*U*2.85);
            const double D=R*(.43+.75*U);
            C K=Noir?C(.046f,.039f,.037f):C(.205f,.194f,.176f);
            K.A=Opacite*FMath::Sin(U*PI);
            Voile(P,D,D*1.08,K,I+U);++Fumees;
        }
    }
    void Feu(V O,double R,int Nb,double G){
        for(int I=0;I<Nb;++I){
            double U=FMath::Frac(Temps*1.58+I*.233);
            V P=O+V(FMath::Sin(G+I*3.+U*4)*R*.46,FMath::Cos(I+G)*R*.25,R*(.23+U));
            Voile(P,R*(.54-U*.31),R*.95,C(3.9f,.45f,.026f,.81*(1.-U)),.27*FMath::Sin(Temps*5+G+I));
            Voile(P-V(0,0,R*.27),R*.22,R*.47,C(5.,2.1f,.19f,.91*(1.-U)));
            double T=FMath::Frac(Temps*.65+I*.273);
            V Etincelle=O+V(R*(T+.6*FMath::Sin(G+I+T*3)),.27*R*FMath::Sin(I*3.),R*(1+2.25*T));
            Voile(Etincelle,4,11,C(5,1.3f,.09f,1-T),-.25);
        }
    }

    // Les âges proviennent du temps de simulation. Le rendu peut changer de cadence sans changer les trajectoires.
    void Fin(){
        if(!Dessiner || !Mesh.IsValid())return;
        for(const auto& E:Chocs){
            const double T=Temps-E.Debut,U=T/E.Vie;
            const V O=E.O;
            FRandomStream R(E.Graine);
            const int Type=E.Sorte;
            if(Type==4 || Type==5){ // Sabots et bouche à feu.
                const double D=(Type==4?47:129)*(.38+U);
                Voile(O+V(33*U,0,1.1*D),D,.71*D,C(.38f,.275f,.16f,.46*(1-U)),E.Graine);
                if(Type==4){
                    V X(28,0,0),Y(0,36,0),L=O+V(0,0,5);
                    Brume.Face(L-X-Y,L+X-Y,L+X+Y,L-X+Y,C(.09f,.052f,.026f,.55*(1.-U)));
                }
                if(Type==5 && T<.13){Voile(O,103,103,C(6.,2.,.18f,.86f));Halo(O,3600);}
                continue;
            }
            if(Type==3){
                const V D=E.Dir*118-V(0,0,21);
                const double Vol=FMath::Clamp(T/.16,0.,1.);
                V Pointe=O-E.Dir*(E.Portee*(1-Vol))+V(0,0,(1-Vol)*(Vol*440.-45));
                Dur.Trait(Pointe-D,Pointe,5,C(.19f,.084f,.026f));
                Dur.Trait(Pointe-D,Pointe-D*.82,9,C(.8f,.52f,.25));
                Voile(Pointe+V(0,0,18),19,40,C(4,.59f,.05f,.97*(1-U)));
                if(Vol<1)Voile(Pointe-D*.34,14,23,C(4.,1.43f,.22f,.85f));
                continue;
            }
            if(Type==1){
                const double D=140.*(1.-U*.2);
                for(int I=0;I<5;++I){
                    V X=V(1,0,0)*D*R.FRandRange(.65f,1.f),Y=V(0,1,0)*D*.8;
                    V P=O+V(R.FRandRange(-49,49),R.FRandRange(-52,52),6+I*.5);
                    Brume.Face(P-X-Y,P+X-Y,P+X+Y,P-X+Y,C(.024f,.014f,.01f,.68*(1-U)));
                }
                if(T<.17){Halo(O+V(0,0,100),5700);Voile(O+V(0,0,100),154,154,C(5,1.9f,.18f,.9f));}
                if(T<.46)for(int I=0;I<20;++I){
                    V A=O+V(cos(I*PI*.1),sin(I*PI*.1),0)*(32+675*T)+V(0,0,21);
                    Voile(A,78,32,C(.67f,.48f,.29f,.4*(1-T/.46)));
                }
                if(T>1.3)continue;
            }
            const int Nombre=Type==1?21:Type==2?10:6;
            for(int I=0;I<Nombre && Dur.P.Num()<62000;++I){
                double A=I*2.399+E.Graine;
                V Dir=V(cos(A),sin(A),0);
                const double Vit=R.FRandRange(140,510);
                V Lieu=O+(Dir-E.Dir*.36)*T*Vit+V(0,0,24+T*(R.FRandRange(110,535)-490*T));
                if(Type==0){
                    if(Lieu.Z>O.Z-128)Voile(Lieu,3,18,C(4.5,2.1f,.38f,1-U),A);
                }else if(Lieu.Z>=O.Z){
                    Dur.Bloc(Lieu,Type==2?V(62,9,10):V(26,19,17),FQuat(Dir,T*12),Type==2?C(.18f,.067f,.024f):C(.22f,.19f,.15f));
                }
                if(I<5 && Type!=0)Voile(O+Dir*(T*113)+V(0,0,T*156+30),66+T*82,65+T*99,C(.35f,.25,.16f,.46*FMath::Max(0.,1.-T)));
            }
        }
        for(int I=Lumieres;I<Lampes.Num();++I)if(Lampes[I].IsValid())Lampes[I]->SetVisibility(false);
        Dur.Envoyer(Mesh.Get(),0);Brume.Envoyer(Mesh.Get(),1);
    }
    void Boulet(V O,V D){
        if(!Dessiner || Zoom>10500)return;
        for(int I=0;I<7;++I){
            V P=O-D*(I*25.)+V(0,0,7*sin(I*2.+Temps*13)+3*I);
            Voile(P,23+I*6,20+I*7,C(.29f,.25,.215f,.38-I*.045),I*2.);
        }
        Voile(O-D*32,18,19,C(3.,.85f,.13f,.89f));
    }

    struct FMorceau {
        V Centre;
        int Index,Nb;
    };
    TArray<uint8> Cache;
    TMap<int,TArray<FMorceau>> Modeles;
    void Lire(){
        if(!FFileHelper::LoadFileToArray(Cache,*(FPaths::ProjectContentDir()/TEXT("Osmanli/Fracture43.bin"))))return;
        FMemoryReader F(Cache);
        while(!F.AtEnd() && !F.IsError()){
            int Id=0,N=0;F<<Id<<N;
            if(N<1 || N>144)break;
            auto& Serie=Modeles.FindOrAdd(Id);
            for(int J=0;J<N;++J){
                float X=0,Y=0,Z=0;int Count=0;
                F<<X<<Y<<Z<<Count;
                if(Count<3 || Count%3 || Count>100000 || F.Tell()+6*Count>F.TotalSize()){Modeles.Reset();return;}
                Serie.Add({V(X,Y,Z),int(F.Tell()),Count});F.Seek(F.Tell()+6*Count);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("SIEGE43 variantes=%d"),Modeles.Num());
    }
    void Fracturer(const FZone& Z,double T,const FTransform& Tr,int Modele,bool Proche){
        // Chute libre en cm/s², impulsion horizontale, rebond amorti sur le lit de gravats.
        const auto* Serie=Modeles.Find(Modele);
        const bool Source=Serie && Proche && Dur.P.Num()<48000;
        const int N=Source?Serie->Num():Proche?62:18;
        FRandomStream R(Z.Graine);
        for(int I=0;I<N;++I){
            const auto* Piece=Source?&(*Serie)[I]:nullptr;
            const double A=2.*PI*(I%12)/12.;
            V O=Piece?Tr.TransformPosition(Piece->Centre):Z.Base+V(FMath::Clamp(cos(A)*1.5,-1.,1.)*Z.Rayon.X*.84,FMath::Clamp(sin(A)*1.5,-1.,1.)*Z.Rayon.Y*.84,(.12+.35*(I/12))*Z.Rayon.Z);
            V Axe=(O-Z.Base).GetSafeNormal2D();
            if(Axe.IsNearlyZero())Axe=V(1,0,0);
            const double H=FMath::Max(0.,O.Z-Z.Base.Z);
            double t=FMath::Max(0.,T-R.FRandRange(0,.29)-FMath::Clamp(H/(Z.Rayon.Z*2.),0.,1.)*.22);
            const double Sol=FMath::Min(H,39.+R.FRandRange(0,39));
            const double Vz=R.FRandRange(-38,84);
            const double Chute=(Vz+sqrt(Vz*Vz+1960*(H-Sol)))/980.;
            const double Dt=FMath::Min(t,Chute),Rebond=FMath::Max(0.,t-Chute);
            O+=Axe*(R.FRandRange(-192,81)*Dt);
            O.Z+=Vz*Dt-490.*Dt*Dt+34*sin(Rebond*14)*exp(-9*Rebond);
            O.Z-=FMath::Max(0.,T-1.6)*195;
            FQuat Q(V(-Axe.Y,Axe.X,0),R.FRandRange(-2.2,1.3)*Dt);
            if(Piece){
                const auto* Data=reinterpret_cast<const int16*>(Cache.GetData()+Piece->Index);
                auto Point=[&](int J){return O+Q.RotateVector(Tr.TransformVector(V(Data[3*J],Data[3*J+1],Data[3*J+2])*.1));};
                const C Teinte=(H>Z.Rayon.Z*1.12?C(.37f,.105f,.034f):C(.42f,.326f,.219f))*float(.93-.58*FMath::Min(1.,t));
                for(int J=0;J<Piece->Nb;J+=3){
                    V B=Point(J),D=Point(J+1),E=Point(J+2);
                    if(FMath::Max3(B.Z,D.Z,E.Z)<Z.Base.Z)continue;
                    V Norm=V::CrossProduct(E-B,D-B).GetSafeNormal();
                    int K=Dur.P.Num();Dur.P.Append({B,D,E});Dur.T.Append({K,K+1,K+2});
                    for(int L=0;L<3;++L){Dur.N.Add(Norm);Dur.Teintes.Add(Teinte);Dur.UV.Add(FVector2D::ZeroVector);}
                }
            }else{
                Dur.Bloc(O,V(Z.Rayon.X*.52,Z.Rayon.Y*.42,Z.Rayon.Z*.39),Q,C(.23f,.185f,.135f));
            }
            ++Fragments;
        }
    }
    void Ruines(const FZone& Z,double T,bool Proche){
        FRandomStream R(Z.Graine+73);
        const double Taille=FMath::Max(Z.Rayon.X,Z.Rayon.Y);
        const double S=FMath::Clamp(Taille/376.,.55,1.5);
        // Lit de cendres, pierres et vestiges du soubassement.
        V X(1.38*Z.Rayon.X,0,0),Y(0,1.38*Z.Rayon.Y,0),O=Z.Base+V(0,0,8);
        Brume.Face(O-X-Y,O+X-Y,O+X+Y,O-X+Y,C(.016f,.01f,.006f,.93f));
        for(int I=0;I<(Proche?214:26);++I){
            const double A=I*2.39996;
            V Dir(cos(A),sin(A),0);
            double D=R.FRandRange(.04,1.);
            V Point=Z.Base+V(Dir.X*Z.Rayon.X,Dir.Y*Z.Rayon.Y,0)*D;
            const bool Poutre=I%16==0,Tuile=!Poutre && I%3==0;
            V Dim=Poutre?V(246,21,24):Tuile?V(49,31,9):V(R.FRandRange(38,109),R.FRandRange(29,74),R.FRandRange(24,56));
            if(!Proche)Dim*=1.56;
            C K=Poutre?C(.048f,.026f,.016f):Tuile?C(.24f,.062f,.025f):C(.19f,.155f,.13f);
            K*=R.FRandRange(.42,1.46);
            const double AuSol=S*(Dim.Z*.31+(1.-D)*R.FRandRange(21,101));
            double t=FMath::Max(0.,T-R.FRandRange(.06,.68));
            const double H=R.FRandRange(.26,1.52)*Z.Rayon.Z;
            const double Vz=R.FRandRange(8,345);
            const double Fin=(Vz+sqrt(Vz*Vz+1960*H))/980.;
            const double Dt=FMath::Min(t,Fin);
            double Vitesse=R.FRandRange(-79,120);
            if(I%9==0)Vitesse+=185;
            Point+=Dir*Dt*Vitesse*S;
            Point.Z+=AuSol+H+Dt*(Vz-490*Dt);
            if(t>Fin)Point.Z+=FMath::Abs(sin((t-Fin)*17))*42*exp(-7*(t-Fin));
            FRotator Rotation(R.FRandRange(-19,19),A*57+R.FRandRange(0,60),R.FRandRange(-26,26));
            const FQuat Q=FQuat(Dir,7*(Dt-Fin))*Rotation.Quaternion();
            if(Poutre || Tuile || !Proche)Dur.Bloc(Point,Dim*S,Q,K);
            else Dur.Pierre(Point,Dim*S,Q,K,Z.Graine+I);
            ++Fragments;
        }
        for(int I=0;I<(Proche?18:6);++I){
            const double D=I*2.399;
            double X0=FMath::Clamp(cos(D)*1.5,-1.,1.)*.86*Z.Rayon.X,Y0=FMath::Clamp(sin(D)*1.5,-1.,1.)*.86*Z.Rayon.Y;
            double Hauteur=(I%5?R.FRandRange(26,97):R.FRandRange(88,140))*S;
            for(int J=0;J<(Proche?4:1);++J){
                double Pas=Hauteur/(Proche?4:1);
                V Pt=Z.Base+V(X0+J*4,Y0-Pas*.09*J,Pas*(J+.44));
                Dur.Bloc(Pt,V((112-J*11)*S,52*S,Pas*.95),FRotator(I%3*5,D*57.+J*4,-6.).Quaternion(),C(.134f,.108f,.087f)*(1.f-J*.16f));
            }
        }
        if(T<2.8){
            for(int I=0;I<(Proche?42:8);++I){
                double U=FMath::Clamp((T-.04-R.FRandRange(.0,.32))/2.,0.,1.);
                V L=Z.Base+V(cos(I*2.4),sin(I*2.4),0)*Taille*sqrt(U)*R.FRandRange(1.05,2.4);
                L.Z+=Taille*(.33+U*R.FRandRange(.25,2.23));
                double B=Taille*(.38+U*.5);
                Voile(L,B,B*.92,C(.42f,.33f,.23f,.58*sin(PI*sqrt(U))),I+U);++Fumees;
            }
        }
        if(T<22.){
            for(int I=0;I<(Proche?4:1);++I){
                V L=Z.Base+V(cos(2.4*I),sin(2.4*I),0)*Taille*.54+V(0,0,62);
                Panache(L,Taille*.37,Proche?7:4,I%2==0,Temps+I,.34*(1.-T/22.));
                if(T<7 && I%2==0)Feu(L,46*S,3,I);
            }
        }
    }

    bool Batiment(AActor* Acteur,int Id,int PV,int Max,V Sol,int Modele,bool Visible,bool Journal){
        if(PV>=Max || Max<=0)return false;
        const bool Mur=Id<0;
        auto& Z=Zones.FindOrAdd(Id);
        if(Z.Phase<0){
            V Centre,Etendue;Acteur->GetActorBounds(false,Centre,Etendue);
            Z.Base=Sol;Z.Graine=Id*71+17;Z.Mur=Mur;
            Z.Rayon=V(FMath::Clamp(Etendue.X,87.,870.),FMath::Clamp(Etendue.Y,87.,870.),FMath::Clamp(Etendue.Z,90.,710.));
        }
        const int Palier=PV<=0?3:PV*100<=40*Max?2:PV*100<=75*Max?1:0;
        const double Distance=V::Dist2D(Sol,Focus);
        Visible&=Distance<Zoom*1.25;
        bool Debris=false;
        if(Z.Phase!=Palier){
            if(Journal)UE_LOG(LogTemp,Display,TEXT("SIEGE43 id=%d pv=%d/%d phase=%d scaleZ=%.4f extension=%.1f,%.1f,%.1f"),Id,PV,Max,Palier,Acteur->GetActorScale3D().Z,Z.Rayon.X,Z.Rayon.Y,Z.Rayon.Z);
            const bool Vu=Z.Phase>=0;
            Z.Phase=Palier;
            if(PV<=0){
                Z.Mort=Temps;
                Acteur->SetActorEnableCollision(false);
                if(auto* Root=Acteur->GetRootComponent())Root->SetCanEverAffectNavigation(false);
                Acteur->SetActorHiddenInGame(true);
                if(Visible && (Vu || Temps>.3)){
                    Debris=true;
                    if(Poussiere.IsValid() && Temps>=ProchainePoussiere && Zoom<8600){
                        auto* FX=UNiagaraFunctionLibrary::SpawnSystemAtLocation(Acteur->GetWorld(),Poussiere.Get(),Sol+V(0,0,74),FRotator::ZeroRotator,V(2.),true,true,ENCPoolMethod::AutoRelease,false);
                        if(FX){++Nuages;ProchainePoussiere=Temps+.23;}
                    }
                    Camera=Distance<Zoom*.49?8:Camera;
                }
            }
        }
        if(!Dessiner || !Visible || Dur.P.Num()>86000)return Debris;
        const bool Proche=Zoom<7600 && Distance<Zoom*.78 && Detail++<7;
        if(PV<=0){
            const double T=Temps-Z.Mort;
            if(T<2.35)Fracturer(Z,T,Acteur->GetActorTransform(),Modele,Proche);
            Ruines(Z,T,Proche);
            return Debris;
        }
        const auto B=Z.Rayon;
        FRandomStream R(Z.Graine);
        // Fractures sur les murs extérieurs et ardoises soulevées.
        for(int I=0;I<(Proche?3+Palier*4:1);++I){
            V P=Sol+V(B.X*(I%2?1.:-1.)*R.FRandRange(.41,.78),B.Y*.94,B.Z*R.FRandRange(.33,.63));
            for(int J=0;J<5;++J){
                V Q=P+V(R.FRandRange(-21,21),0,-B.Z*.063);
                Dur.Trait(P,Q,2.3+Palier*1.1,C(.025f,.013f,.008f));P=Q;
            }
        }
        if(!Palier)return false;
        const bool Brasier=Palier==2;
        const double Rf=FMath::Clamp(B.X*.27,60.,175.);
        for(int I=0;I<(Proche?(Brasier?6:2):1);++I){
            V Foyer=Sol+V((I%2?-.66:.66)*B.X,(I/2-1)*B.Y*.64,B.Z*(Mur?1.87:1.13));
            if(!Mur && I<2){
                Foyer.Y=Sol.Y-B.Y*.56;
                Foyer.Z=Sol.Z+B.Z*1.72;
            }
            if(!Mur && Modele/10==3 && I>=2)Foyer.X=Sol.X+B.X*(I%2?.71:.04);
            Feu(Foyer,Rf*(Brasier?1.54:1.04),Proche?6:2,Z.Graine+I);
            Panache(Foyer+V(0,0,Rf*.86),Rf*(Brasier?2.16:1.61),Proche?9:4,Brasier,Temps+.87*I,Brasier?.42:.33);
            if(!I && Proche)Halo(Foyer+V(0,0,69),(Brasier?5300:2400)*(1.+.23*sin(Temps*13+Id)));
        }
        return false;
    }
};
