// Le pivot des pièces de port est au pied. Mesurer le sommet sans le soubassement enterré.
if(Siege && Carte==3 && !FParse::Param(FCommandLine::Get(),TEXT("SansHauteurs54")) &&
   (TypeMaison==TEXT("Bastion") || TypeMaison==TEXT("Courtine") || TypeMaison==TEXT("Seuil"))){
    const double Haut54=Piece->CalcBounds(FTransform::Identity).GetBox().Max.Z;
    const double Cible54=TypeMaison==TEXT("Bastion")?1950.:TypeMaison==TEXT("Seuil")?1210.:1090.;
    if(Haut54>1.){
        Batiment->SetActorScale3D(FVector(1.,1.,Cible54/Haut54));
        if(Test)UE_LOG(LogTemp,Display,TEXT("HAUTEUR54 %s sommet=%.1f"),*TypeMaison,Haut54*Batiment->GetActorScale3D().Z);
    }
}
// Dans la boucle des îlots, après SetStaticMesh. Les toits gardent leur matériau.
if(Siege && Carte==3 && !FParse::Param(FCommandLine::Get(),TEXT("SansFacades54"))){
    const bool Port54=TypeMaison==TEXT("MaisonRose") || TypeMaison==TEXT("MaisonOcre") ||
        TypeMaison==TEXT("MaisonSaule") || TypeMaison==TEXT("MaisonBleue");
    const bool Bois54=TypeMaison==TEXT("Konak") || TypeMaison==TEXT("Han") ||
        TypeMaison==TEXT("Yali") || TypeMaison==TEXT("Lokanta");
    const bool Mer54=TypeMaison==TEXT("Bastion") || TypeMaison==TEXT("Courtine") || TypeMaison==TEXT("Seuil");
    if(Port54 || Bois54 || Mer54){
        const FString Nom54=Mer54?TEXT("M_Rade"):Port54?TEXT("M_Port"):TEXT("M_Mahalle");
        const FString Cle54=FString::Printf(TEXT("/Game/SeuilU2/Facades54/%s.%s"),*Nom54,*Nom54);
        {
            auto* Surface54=FindObject<UMaterialInterface>(nullptr,*Cle54);
            if(!Surface54 && FPackageName::DoesPackageExist(Cle54.Left(Cle54.Find(TEXT(".")))))
                Surface54=LoadObject<UMaterialInterface>(nullptr,*Cle54);
            if(Surface54){
                for(int Indice54=0;Indice54<Piece->GetNumMaterials();++Indice54){
                    auto* Avant54=Piece->GetMaterial(Indice54);
                    if(Avant54 && Avant54->GetName().Contains(TEXT("_Ornement"))){
                        Piece->SetMaterial(Indice54,Surface54);
                        if(Test)UE_LOG(LogTemp,Display,TEXT("FACADE54 %s %s"),*TypeMaison,*Nom54);
                    }
                }
            }
        }
    }
}
