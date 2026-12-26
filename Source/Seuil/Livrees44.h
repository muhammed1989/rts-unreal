#pragma once
#include "Atelier24.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

// Les fichiers sont indexés une seule fois par civilisation. Un seul modèle décompressé par changement d’âge.
struct FLivrees44 : FAtelier24 {
    struct FLot {
        TArray<uint8> Octets;
        TMap<int,FIntVector> Index;
        int32 Fonctions[76]={};
        bool Charger(int Pays){
            const FString Nom=Pays>=101?FString::Printf(TEXT("Osmanli/Styles48/%d.bin"),Pays-100):
                FString::Printf(TEXT("Osmanli/Livrees44/%d.bin"),Pays);
            if(!FFileHelper::LoadFileToArray(Octets,*(FPaths::ProjectContentDir()/Nom)))return false;
            FMemoryReader R(Octets);
            if(Pays>=101){
                if(R.TotalSize()<int64(sizeof(Fonctions)))return false;
                for(auto& K:Fonctions)R<<K;
            }
            while(R.TotalSize()-R.Tell()>=12){
                int Cle=0,Taille=0,Brut=0;R<<Cle<<Taille<<Brut;
                if(Taille<1 || Taille>R.TotalSize()-R.Tell() || Brut<=0 || Brut>8000000)return false;
                Index.Add(Cle,FIntVector(int(R.Tell()),Taille,Brut)); R.Seek(R.Tell()+Taille);
            }
            UE_LOG(LogTemp,Display,TEXT("LIVREE44 pays=%d variantes=%d"),Pays,Index.Num());
            return R.AtEnd();
        }
    };
    static int Genre(const FString& Modele){
        static const TArray<FString> Noms={"Hall","House","Barracks","Bazaar","Keep","Stable","ChantierNaval","GrandeCoupole","RoyalKeep","Moulin","Archery","Arsenal","Mosque","Academy","Smith","Lumber","Mine","Tower","BombardTower"};
        return Modele=="ImperialPalace"?8:Noms.IndexOfByKey(Modele);
    }
    static bool Edifice(AActor* A,int Pays,int Type,int Age,FColor Clan,int Catalogue=-1,bool Retourner=false){
        const bool Atlas=Pays>=101 && Pays<=125;
        if((!Atlas && (Pays<=0 || Pays>7)) || Type<0 || Type>=(Atlas?19:10) || Age<1 || Age>4)return false;
        const FName Tag(*FString::Printf(TEXT("Maison44_%d_%d_%d_%d"),Pays,Type,Age,Catalogue));
        if(A->Tags.Contains(Tag))return true;
        static TMap<int,FLot> Lots;
        if(!Lots.Contains(Pays) && !Lots.Add(Pays).Charger(Pays)){
            UE_LOG(LogTemp,Warning,TEXT("LIVREE44 lot absent %d"),Pays);
            return false;
        }
        const auto& Lot=Lots.FindChecked(Pays);
        const FIntVector* Entree=nullptr;
        if(Atlas)Entree=Lot.Index.Find(Catalogue>=0?1000+Catalogue:Lot.Fonctions[Type*4+Age-1]);
        else for(int D=0;D<4 && !Entree;++D)for(int Sens:{-1,1}){
            int E=Age+D*Sens;
            if(E>=1 && E<=4)Entree=Lot.Index.Find(Type*10+E);
            if(Entree)break;
        }
        if(!Entree)return false;
        if(Atlas)UE_LOG(LogTemp,Display,TEXT("STYLE48 style=%d fonction=%d age=%d modele=%d"),Pays-100,Type,Age,
            Catalogue>=0?Catalogue:Lot.Fonctions[Type*4+Age-1]-1000);
        TArray<uint8> Buffer;Buffer.SetNumUninitialized(Entree->Z);
        if(!FCompression::UncompressMemory(NAME_Zlib,Buffer.GetData(),Buffer.Num(),Lot.Octets.GetData()+Entree->X,Entree->Y))return false;
        FMemoryReader R(Buffer);
        int Nb=0,Indices=0;R<<Nb<<Indices;
        if(Nb<3 || Nb>65535 || Indices<3 || Indices%3 || 8+13*Nb+2LL*Indices!=Buffer.Num())return false;
        static const double Largeurs[]={1008,604,786,762,856,754,795,914,926,584,752,790,806,760,658,620,640,489,573};
        FLivrees44 Art;
        const double Echelle=Largeurs[Type]/6840.;
        Art.V.Reserve(Nb);Art.N.Reserve(Nb);Art.C.Reserve(Nb);Art.T.Reserve(Indices);
        for(int J=0;J<Nb;++J){
            int16 X=0,Y=0,Z=0;int8 Nx=0,Ny=0,Nz=0;uint8 R0=0,G0=0,B0=0,Alpha=0;
            R<<X<<Y<<Z<<Nx<<Ny<<Nz<<R0<<G0<<B0<<Alpha;
            Art.V.Add(FVector(X,Y,Z*(Type==0?.89:1.))*Echelle);
            Art.N.Add(FVector(Nx,Ny,Nz).GetSafeNormal());
            Art.C.Add(Alpha?FLinearColor(R0/255.f,G0/255.f,B0/255.f):FLinearColor::FromSRGBColor(Clan));
        }
        for(int J=0;J<Indices;++J){uint16 Id=0;R<<Id;if(Id>=Nb)return false;Art.T.Add(Id);}
        if(Type==0 && !Atlas){
            // Dallage décalé à l'entrée et deux bannières brodées aux couleurs du camp.
            FRandomStream Graines(154+Pays);
            for(int J=0;J<6;++J)for(int K=-4;K<=4;++K){
                uint8 Valeur=Graines.RandRange(115,164);
                Art.Bloc({K*78.+(J%2)*31,218.+J*48,20.},{76,46,9},FColor(Valeur+47,(Valeur+47)*9/10,(Valeur+47)*8/10));
            }
            for(int S:{-1,1}){
                const FColor Or=Galon(Pays);
                Art.Barre({S*387.,421,19},{S*387.,421,264},5,{94,65,41});
                Art.Forme({S*387.,421,269},{9,9,13},Or);
                Art.Barre({S*438.,421,251},{S*336.,421,251},3,Or);
                for(int J=-4;J<=4;++J){
                    double Long=128.-(Pays%2?FMath::Abs(J):4-FMath::Abs(J))*6.;
                    Art.Bloc({S*387.+J*10,428.+sin(J*1.6)*2,249.-Long*.5},{10.4,4,Long},FMath::Abs(J)==4?Or:FColor(174,30,17));
                }
                Art.Forme({S*387.,436,201},{13,2,13},Or);
                Art.Forme({S*387.,438,201},{8,2,8},{155,25,15});
            }
        }
        auto* Racine=A->GetRootComponent();
        TArray<USceneComponent*> Enfants;Racine->GetChildrenComponents(false,Enfants);
        for(auto* M:Enfants)if(M->ComponentHasTag(TEXT("Atelier44")))M->DestroyComponent();
        Racine->SetVisibility(false,true);
        auto* Module=Art.Fixer(A);
        auto* Matiere=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SeuilU2/Batiments30/M_FaienceCypres.M_FaienceCypres"));
        if(Matiere)if(auto* Peinture=Module->CreateDynamicMaterialInstance(0,Matiere))
            Peinture->SetVectorParameterValue(TEXT("Livree"),FLinearColor::FromSRGBColor(Clan));
        Module->SetRelativeScale3D(FVector(1.)/A->GetActorScale3D());
        if(Retourner)Module->SetRelativeRotation(FRotator(0,180,0));
        Module->SetCanEverAffectNavigation(false);Module->ComponentTags.Add(TEXT("Atelier44"));
        A->Tags.Add(Tag);A->Tags.AddUnique(TEXT("Livree44"));
        return true;
    }
    static FColor Galon(int Pays){
        static const FColor Ornements[]={{217,161,67},{245,214,138},{191,198,200},{247,228,190},{216,164,89},{165,99,53},{237,180,83},{222,157,48}};
        return Ornements[FMath::Clamp(Pays,0,7)];
    }
    void Barre(FVector A,FVector B,double Rayon,FColor Teinte,int Faces=8){
        FVector X,Y;
        (B-A).GetSafeNormal().FindBestAxisVectors(X,Y);
        const int Base=V.Num();
        for(int I=0;I<Faces;++I){
            const double Phi=2.*PI*I/Faces;
            const FVector Normal=X*cos(Phi)+Y*sin(Phi);
            for(FVector P:{A,B}){
                V.Add(P+Rayon*Normal);N.Add(Normal);C.Add(FLinearColor::FromSRGBColor(Teinte));
            }
            int J=Base+I*2,K=Base+(I+1)%Faces*2;
            T.Append({J,J+1,K,K,J+1,K+1});
        }
    }
    void Cercle(FVector O,double R,double Largeur,FColor Teinte){
        FVector Dernier=O+FVector(0,R,0);
        for(int J=1;J<=20;++J){
            FVector Pt=O+FVector(0,R*cos(PI*J*.1),R*sin(PI*J*.1));
            Barre(Dernier,Pt,Largeur,Teinte,6);Dernier=Pt;
        }
    }
    void Machine(AActor* A,int Pays,FColor Clan){
        const FColor Bois(119,70,37),Noix(78,39,22),Laiton=Galon(Pays),Fer(58,55,49),Chanvre(178,132,76);
        for(int S:{-1,1}){
            Bloc({S*78.,0,62},{22,326,23},Bois);
            Bloc({S*78.,-13,176},{19,22,220},Bois);
            for(int J:{-1,1}){
                const FVector O(S*107.,J*107.,48.);
                Cercle(O,42,6,Noix);Cercle(O,47,2,Fer);
                Barre(O-FVector(31*S,0,0),O+FVector(14*S,0,0),10,Fer);
                Forme(O+FVector(15*S,0,0),{6,9,9},Laiton);
                for(int K=0;K<10;++K)Barre(O,O+FVector(0,42*cos(PI*K*.2),42*sin(PI*K*.2)),3.1,Bois,5);
                Barre({S*78.,J*148.,70},{S*78.,-13,262},11,Bois);
                Barre({S*78.,J*151.,80},{S*78.,-13,288},1.6,Chanvre);
                Bloc({S*78.,J*124.,62},{25,13,26},Fer);
            }
            for(int J:{96,240,270})Bloc({S*78.,-13.,double(J)},{22,26,10},Fer);
            for(int J=0;J<4;++J)Bloc({S*90.,-13,235.-J*30},{4,20,27},J==2?Laiton:Clan);
            Bloc({0,S*145.,62},{174,19,24},Noix);
        }
        for(int K=-4;K<=4;++K)Bloc({K*14.,0,65},{13,264,10},Bois);
        Barre({-106,-13,272},{106,-13,272},9,Fer);
        for(int S:{-1,1})Forme({S*102.,-13,272},{9,13,13},Laiton);
        Fixer(A);
        // Le balancier tourne autour de l'axe du chevalet, indépendamment du train roulant.
        Bloc({0,0,79},{18,19,341},Bois);
        for(int S:{-1,1}){
            Bloc({S*23.,0,-67},{11,19,71},Noix);
            Barre({0,0,244},{S*16.,-21,281},2.1,Chanvre);
            Barre({0,0,231},{S*7.,13,266},1.6,Chanvre);
        }
        Bloc({0,0,-94},{71,65,56},Noix);
        for(int S:{-1,1})Bloc({S*24.,0,-94},{8,69,60},Fer);
        for(int Z:{189,199,215,225})Bloc({0,0,double(Z)},{20,21,6},Z==215?Laiton:Clan);
        Forme({0,-14,276},{23,19,22},Fer);
        auto* Bras=Fixer(A,{0,-13,272});Bras->ComponentTags.Add(TEXT("Balancier44"));
    }
    void Belier(AActor* A,int Pays,FColor Clan){
        const FColor Bois(108,64,33),Fer(72,63,57);
        for(int S:{-1,1}){
            Bloc({S*78.,0,59},{20,345,26},Bois);
            for(int J:{-1,1}){
                Barre({S*75.,J*109.,51},{S*75.,J*109.,151},10,Bois);
                Barre({S*75.,J*109.,151},{0,J*109.,204.},9,Bois);
                Forme({S*97.,J*116.,41},{14,41,41},Bois);
                Cercle({S*97.,J*116.,41},40,4,Fer);
                Barre({0,J*101.,191},{0,J*101.,106},4,Fer);
            }
            for(int J=0;J<19;++J)Bloc({S*48.,J*18.-162.,175},{116,17,8},J%6==0?Clan:Bois,0,-S*32.);
            for(int J:{-1,1})Bloc({S*48.,J*154.,182},{116,10,7},Galon(Pays),0,-S*32.);
        }
        Barre({0,-172,100},{0,208,100},23,Bois,12);
        Barre({0,185,100},{0,229,100},26,Fer,12);
        Forme({0,227,100},{25,13,25},Fer);
        Fixer(A);
    }
    void Habit(AActor* A,int Pays,FColor Clan,bool Civil,bool Tireur,int Variante){
        FColor Gal=Galon(Pays);
        if(Civil){
            const FColor Paille(183,139,79);
            if(Variante%2==0){
                Forme({0,0,20},{22,23,2.1},Paille,FRotator::ZeroRotator,16);
                Forme({0,0,22},{14,15,7},Paille);
                Forme({0,0,23},{14.4,15.2,2},Clan);
            }else{
                Forme({0,-3,19},{13,14,9},Gal);
                Forme({0,-12,14},{9,7,9},Clan);
            }
        }else{
            FColor Acier(91,100,107);
            Forme({0,0,17},{14,15,12},Acier,FRotator::ZeroRotator,16);
            Forme({0,0,16},{14.8,15.8,3},Gal);
            if(Pays==0 || Pays==6 || Pays==5){
                Forme({0,0,15},{16.2,17.4,4.6},Pays==5?FColor(89,52,32):FColor(233,219,187));
                Forme({0,0,24},{8,9,10},Clan);
                Forme({0,0,33},{2.5,2.5,4},Gal);
            }else{
                if(Pays==3 || Pays==2)Forme({0,0,16},{19,20,1.9},Acier,FRotator::ZeroRotator,16);
                Barre({0,0,27},{0,-4,36},2,Gal);
                for(int J=0;J<6;++J)Forme({0,-3.-J*2.7,33.+sin(J*.73)*5},{2.6,4,5},J<2?Gal:Clan,FRotator(0,0,18),6);
            }
        }
        Fixer(A)->ComponentTags.Add(TEXT("Coiffe44"));
        if(!Civil && !Tireur){
            const bool Rond=Pays==0 || Pays>=4;
            Forme({0,0,0},{5,26,Rond?26.:35.},Gal,FRotator::ZeroRotator,16);
            Forme({0,0,0},{5.6,24,Rond?24.:32.},Clan,FRotator::ZeroRotator,16);
            if(Rond)Cercle({0,0,0},24,1.7,Gal);
            else for(int S:{-1,1})Bloc({S*5.7,0,0},{1,4,54},Gal);
            Forme({0,0,0},{10,8,8},Gal);
            for(int K=0;K<12;++K)Forme({0,21*cos(K*PI/6),21*sin(K*PI/6)},{5,1.3,1.3},Gal,FRotator::ZeroRotator,6);
            Fixer(A)->ComponentTags.Add(TEXT("Rondache44"));
        }
    }
    static void Animer(AActor* A,UPoseableMeshComponent* Peau,double Attaque){
        for(USceneComponent* M:A->GetRootComponent()->GetAttachChildren()){
            if(!M)continue;
            if(M->ComponentHasTag(TEXT("Balancier44")))M->SetRelativeRotation(FRotator(0,0,-53+116*Attaque));
            if(!Peau)continue;
            if(M->ComponentHasTag(TEXT("Coiffe44"))){
                M->SetRelativeLocation(Peau->GetSocketTransform(TEXT("head"),RTS_Actor).GetLocation());
            }else if(M->ComponentHasTag(TEXT("Rondache44"))){
                FVector Main=Peau->GetSocketTransform(TEXT("hand_l"),RTS_Actor).GetLocation();
                M->SetRelativeLocation(Main+FVector(Main.X<0?-7:7,4,6));M->SetRelativeRotation(FRotator(0,(Main.X<0?-1:1)*(-24.-32*Attaque),0));
            }
        }
    }
};
