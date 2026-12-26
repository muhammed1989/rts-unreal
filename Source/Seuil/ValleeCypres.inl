// Profil d'escarmouche. Les acteurs temporaires suivent le cycle de vie du paysage.
void AmbianceCypres(UWorld* Monde,TArray<TWeakObjectPtr<AActor>>& Acteurs)
{
    if(!TActorIterator<AExponentialHeightFog>(Monde))
    {
        if(auto* Brume=Monde->SpawnActor<AExponentialHeightFog>())
        {
            Acteurs.Add(Brume);
            auto* F=Brume->GetComponent();
            F->SetMobility(EComponentMobility::Movable);
            F->SetFogDensity(.006f);
            F->SetFogHeightFalloff(.18f);
            F->SetFogInscatteringColor(FLinearColor(.61f,.69f,.78f));
            F->SetStartDistance(3800.f);
            F->SetFogMaxOpacity(.085f);
        }
    }

    auto* Volume=Monde->SpawnActor<APostProcessVolume>();
    if(!Volume)
    {
        UE_LOG(LogTemp,Error,TEXT("AGENT3_VALLEE volume indisponible"));
        return;
    }
    Acteurs.Add(Volume);
    Volume->bUnbound=true;
    Volume->Priority=5.f;
    auto& Post=Volume->Settings;
    Post.bOverride_ColorSaturation=Post.bOverride_ColorContrast=true;
    Post.ColorSaturation=FVector4(1,1,1,.94);
    Post.ColorContrast=FVector4(1,1,1,1.015);
    // SSAO à rayon métrique constant sous le zoom RTS. Lumen masque le SSAO classique.
    Post.bOverride_DynamicGlobalIlluminationMethod=true;
    Post.DynamicGlobalIlluminationMethod=EDynamicGlobalIlluminationMethod::None;
    Post.bOverride_AmbientOcclusionIntensity=Post.bOverride_AmbientOcclusionRadius=true;
    Post.bOverride_AmbientOcclusionRadiusInWS=Post.AmbientOcclusionRadiusInWS=true;
    Post.bOverride_AmbientOcclusionQuality=true;
    Post.AmbientOcclusionIntensity=.78f;
    Post.AmbientOcclusionRadius=95.f;
    Post.AmbientOcclusionQuality=70.f;
    UE_LOG(LogTemp,Display,TEXT("AGENT3_VALLEE ciel=%d brume=%d volume=%d saturation=%.3f contraste=%.3f ao=%.2f rayon=%.0f"),
           TActorIterator<ASkyAtmosphere>(Monde)?1:0,TActorIterator<AExponentialHeightFog>(Monde)?1:0,
           int(Volume->bEnabled),Post.ColorSaturation.W,Post.ColorContrast.W,Post.AmbientOcclusionIntensity,Post.AmbientOcclusionRadius);
}
