// Lots visibles dans ce jalon. Les autres gardent le volume du prototype.
const int N=P.Planche;
const bool Disponible=N==1||N==2||N==3||N==11||N==12||N==13||N==4||N==5||N==6||N==9||N==7||N==8||N==10||N==14||N==15||N==16||N==17;
if(Disponible){
    const int Epoque=Jeu.Ere(P.Camp);
    const FString Cle30=FString::Printf(TEXT("OS_%02d_%d"),N,Epoque);
    const FName Etiquette(*Cle30);
    if(!A->Tags.Contains(Etiquette)){
        auto& Modele30=Modeles.FindOrAdd(Cle30);
        if(!Modele30){
            FString Path30=FString::Printf(TEXT("/Game/SeuilU2/Batiments30/%s.%s"),*Cle30,*Cle30);
            Modele30=LoadObject<UStaticMesh>(nullptr,*Path30);
        }
        if(Modele30){
            auto* Bloc30=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
            // Le substitut initial reste exclu dans Frontiere.cpp. Le lot statique peut utiliser Nanite.
            Bloc30->bDisallowNanite=FParse::Param(FCommandLine::Get(),TEXT("SansArchitecture47"));
            Bloc30->SetStaticMesh(Modele30);
            Bloc30->SetCollisionResponseToAllChannels(ECR_Ignore);
            Bloc30->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            Bloc30->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Bloc30->SetCanEverAffectNavigation(true);
            A->SetActorRotation(FRotator(0,180,0));
            // Les paquets antérieurs à la nouvelle cuisson conservent leur faïence commune.
            const bool Cypres30=(Carte==0 || Carte>=7) && !Jeu.Siege &&
                FPackageName::DoesPackageExist(TEXT("/Game/SeuilU2/Batiments30/M_FaienceCypres"));
            const TCHAR* Materiau30=Cypres30
                ? TEXT("/Game/SeuilU2/Batiments30/M_FaienceCypres.M_FaienceCypres")
                : TEXT("/Game/SeuilU2/Batiments30/M_Faience.M_Faience");
            auto* Mat30=LoadObject<UMaterialInterface>(nullptr,Materiau30);
            if(Test && Mat30)UE_LOG(LogTemp,Display,TEXT("AGENT3_MATIERE %s"),*Mat30->GetName());
            if(auto* Instance=Bloc30->CreateDynamicMaterialInstance(0,Mat30))
                Instance->SetVectorParameterValue(TEXT("Livree"),FLinearColor::FromSRGBColor(Jeu.Teinte(P.Camp)));
            const double Facteur=N==1?1.67:N==2?.91:N==13?.77:1.12;
            A->SetActorScale3D(FVector(Facteur));
            A->Tags.Add(Etiquette);
            if(Test)UE_LOG(LogTemp,Display,TEXT("OS30 rendu %s"),*Cle30);
        }
    }
}
