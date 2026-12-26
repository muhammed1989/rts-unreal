// Convoyeur fixé au wagon du camp minier. Les pièces utilisent le repère du modèle OS_13.
struct FConvoyeur39
{
    TWeakObjectPtr<UProceduralMeshComponent> Tambour;
    TWeakObjectPtr<UProceduralMeshComponent> Lattes;
    TWeakObjectPtr<UProceduralMeshComponent> Or;
    TWeakObjectPtr<UProceduralMeshComponent> Pierre;
    void Monter(AActor* Batiment){
        FAtelier24 Art;
        const FColor Fer(49,52,55), Chene(144,83,38), Bronze(223,156,62);
        for(int S:{-1,1}){
            Art.Bloc({S*81.,0,0},{11,260,25},Fer);
            for(int T:{-1,1})Art.Bloc({S*81.,T*105.,-57},{14,14,114},Chene);
        }
        Art.Bloc({0,0,-12},{154,244,22},Fer);
        Art.Fixer(Batiment,{-115,-212,141});
        for(int I=0;I<12;++I){
            const double T=I*PI/6.;
            Art.Bloc({0,33.*FMath::Cos(T),33.*FMath::Sin(T)},{164,9,18},I%2?Bronze:Chene,-30.*I);
        }
        for(int S:{-1,1}){
            Art.Forme({S*84.,0,0},{10,44,44},Fer);
            for(int I=0;I<3;++I)Art.Bloc({S*95.,0,0},{8,83,8},Bronze,60.*I);
            Art.Forme({S*101.,0,0},{8,11,11},Chene);
        }
        Tambour=Art.Fixer(Batiment,{-115,-336,127});
        for(int J=0;J<10;++J)Art.Bloc({0,J*24.,0},{148,21,11},J%2?Chene:FColor(113,64,33));
        Lattes=Art.Fixer(Batiment,{-115,-331,156});
        for(int Type=0;Type<2;++Type){
            for(int J=0;J<5;++J){
                const FColor C=Type?FColor(172,182,193):FColor(255,182,16);
                Art.Forme({J%2?25.:-21.,J*19.,0},{25,22,18},C,FRotator::ZeroRotator,7,.035f);
                Art.Forme({J%2?17.:-29.,J*19.,14},{13,11,9},Type?FColor(225,229,224):FColor(255,228,108),FRotator::ZeroRotator,6);
            }
            auto* Charge=Art.Fixer(Batiment,{-115,-312,181});
            Charge->SetVisibility(false);
            if(Type)Pierre=Charge;else Or=Charge;
        }
    }
    void Poser(AActor* Batiment,double Age,int Type){
        if(!Tambour.IsValid())Monter(Batiment);
        const bool Actif=Age>=0. && Age<25.;
        const double T=Actif?Age/25.:0.;
        Tambour->SetRelativeRotation(FRotator(0,0,720.*T));
        Lattes->SetRelativeLocation({-115,-335.+24.*FMath::Frac(T*12.),156});
        Or->SetVisibility(Actif && Type==2);
        Pierre->SetVisibility(Actif && Type==3);
        if(Actif){
            auto* Lot=Type==2?Or.Get():Pierre.Get();
            Lot->SetRelativeLocation({-115,-324.+147.*T,181.});
            Lot->SetRelativeScale3D(FVector(FMath::Min(1.,8.*FMath::Min(T,1.-T))));
        }
    }
};

// Observer le déchargement sans décider du trajet, du gain ou de la cadence.
void AFrontHUD::Pas39(bool Auto){
    struct FLot { int Index,Depot,Type; };
    TArray<FLot,TInlineAllocator<16>> Retours;
    for(int I=0;I<Jeu.Pions.Num();++I){
        const auto& P=Jeu.Pions[I];
        if(P.Ouvrier && P.PV>0 && P.Retour && P.Charge>0 && (P.TypeCharge==2 || P.TypeCharge==3))
            Retours.Add(FLot{I,Jeu.DepotVivres(P),P.TypeCharge});
    }
    Jeu.Pas(Auto);
    for(const auto& Lot:Retours){
        const auto& P=Jeu.Pions[Lot.Index];
        if(P.PV>0 && !P.Retour && P.Charge==0)
            Livraisons39.Add(Lot.Depot,FIntPoint(Jeu.Temps(),Lot.Type));
    }
}
