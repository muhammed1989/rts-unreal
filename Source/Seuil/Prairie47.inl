// Un seul lot par carte, sans collision ni influence sur Recast ou les ressources.
struct FPrairie47
{
    UStaticMesh* Motte=nullptr;
    TArray<FTransform> Plants;
    float Densite=0;
    int32 Distance=0,DebutFondu=0;

    void Preparer(bool Siege)
    {
        if(Siege || FParse::Param(FCommandLine::Get(),TEXT("SansPrairie47")))return;
        const int Niveau=FMath::Clamp(Scalability::GetQualityLevels().FoliageQuality,0,3);
        if(!Niveau)return;
        static const int Portee[]={0,7100,9000,11200};
        Distance=Portee[Niveau];
        DebutFondu=SeuilGrass::SelectBudget(Niveau).fadeStart;
        const auto* Echelle=IConsoleManager::Get().FindConsoleVariable(TEXT("grass.DensityScale"));
        Densite=Echelle?FMath::Clamp(Echelle->GetFloat(),0.f,1.f):Niveau/3.f;
        Motte=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SeuilU2/Prairie47/SM_Touffe.SM_Touffe"));
    }

    void Semer(const FVector2D& Q,int Cle,int Numero,const Relief45::FRelief& Sol47,bool PiloteActif)
    {
        // Les pilotes possèdent déjà des roseaux et un sous-bois. Ne pas doubler ces lisières.
        FRandomStream Flux(Cle*137+Numero*911+83571);
        if(Flux.FRand()>Densite*(PiloteActif?.52f:1.f))return;
        const double Z=Sol47.SolVisuel(Q);
        if(Z<NiveauEau+14.)return;
        // Ne pas placer le brin sur un talus où la touffe flotterait.
        const FVector2D Est(.1,0.),Nord(0.,.1);
        const double DX=Sol47.SolVisuel(Q+Est)-Sol47.SolVisuel(Q-Est);
        const double DY=Sol47.SolVisuel(Q+Nord)-Sol47.SolVisuel(Q-Nord);
        if(DX*DX+DY*DY>27.*27.)return;
        const float Facteur=Flux.FRandRange(.88f,1.44f);
        const float H=Flux.FRandRange(.55f,1.03f);
        Plants.Emplace(FRotator(0,Flux.FRand()*360.,0),FVector(Q*Pas,Z-1.6),FVector(Facteur,Facteur,H));
    }

    void Installer(AActor* Support)
    {
        if(!Motte || Plants.IsEmpty())return;
        auto* Lot=NewObject<UHierarchicalInstancedStaticMeshComponent>(Support,TEXT("Prairie47"));
        Lot->SetupAttachment(Support->GetRootComponent());
        Lot->bEnableDensityScaling=false;
        Lot->SetStaticMesh(Motte);
        Lot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Lot->SetCanEverAffectNavigation(false);
        Lot->SetGenerateOverlapEvents(false);
        Lot->SetCastShadow(false);
        Lot->SetAffectDistanceFieldLighting(false);
        Lot->SetCullDistances(DebutFondu,Distance);
        Lot->InstancingRandomSeed=4701;
        Support->AddInstanceComponent(Lot);
        Lot->AddInstances(Plants,false,false,false);
        Lot->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("VISUEL47 HISM=%d densite=%.2f distance=%d"),Plants.Num(),Densite,Distance);
        Plants.Empty();
    }
};
