bool AFrontHUD::FichierSolo(bool Lire)
{
    const FString Chemin=FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Test?TEXT("Controle36.sav"):TEXT("Escarmouche.sav"));
    TArray<uint8> Octets;
    auto Entete=[&](FArchive& Ar){
        auto& S=Portail.Solo;
        Ar<<Civ<<Carte<<S.Plafond<<S.Taille<<S.Joueurs<<S.Difficulte<<S.Vitesse;
        for(int I=0;I<8;++I)Ar<<S.Couleurs[I]<<S.Equipes[I]<<S.Peuples[I];
    };
    if(Lire){
        if(!FFileHelper::LoadFileToArray(Octets,*Chemin) || Octets.Num()<144 || Octets.Num()>64000000)return false;
        FMemoryReader Ar(Octets);
        uint32 Version=0,Controle=0;
        Ar<<Version<<Controle;
        if((Version!=3601 && Version!=3602) || Controle!=FCrc::MemCrc32(Octets.GetData()+8,Octets.Num()-8))return false;
        Entete(Ar);
        if(!Peuples.IsValidIndex(Civ) || !Cartes.IsValidIndex(Carte))return false;
        if(Version==3602 && !FPaysage::Istanbul(Carte))return false;
        Paysage.AncienDetroit=Version==3601 && FPaysage::Istanbul(Carte);
        Reprise.Append(Octets.GetData()+Ar.Tell(),Octets.Num()-int(Ar.Tell()));
        Demarrer();
        Reprise.Reset();
        return Partie;
    }
    if(!Partie || Jeu.Siege || Fondation || Jeu.Fin>=0)return false;
    FMemoryWriter Ar(Octets);
    uint32 Version=FPaysage::Istanbul(Carte) && !Paysage.AncienDetroit?3602:3601,Controle=0;
    Ar<<Version<<Controle;
    Entete(Ar);
    Ar<<Vitesse<<Zoom<<Centre;
    Exploration.Archiver(Ar);
    if(!Jeu.EtatSolo(Ar))return false;
    Controle=FCrc::MemCrc32(Octets.GetData()+8,Octets.Num()-8);
    Ar.Seek(4);Ar<<Controle;
    const FString Temp=Chemin+TEXT(".tmp");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Chemin),true);
    return FFileHelper::SaveArrayToFile(Octets,*Temp) && IFileManager::Get().Move(*Chemin,*Temp,true);
}
