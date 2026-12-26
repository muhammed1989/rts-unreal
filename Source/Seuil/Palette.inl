// Même emprise que la grille UMG, y compris sans sélection.
{
    Palette=FBox2D(FVector2D(581,Quai),FVector2D(901,Quai+197));
    Panneau(581,Quai,320,197);
    Rect(582,Quai+1,318,3,Turquoise);
    if(!Aide && !Pause && Jeu.Fin<0){
        const auto* Unite=Selection?&Jeu.Pions[Sel[0]]:nullptr;
        Txt(592,Quai+10,Pose>=0?FString(TEXT("Placement")):Panache?FString(TEXT("Armée")):Unite?Unite->Nom:Agneau>=0?FString(TEXT("Troupeau")):FString(TEXT("Commandes")),OrFin,1.f,245);
        if(Selection && Pose<0)Bouton(121,857,Quai+5,34,28,TEXT("×"));
        if(Pose>=0){
            Txt(593,Quai+48,TEXT("Cliquez sur le terrain pour bâtir"),Ivoire,.96f,288);
            Bouton(129,591,Quai+95,298,42,TEXT("Annuler le placement"));
        }else if(Unite && !Unite->Batiment){
            Bouton(125,591,Quai+42,145,42,TEXT("Centrer"));
            if(Panache)Bouton(113,741,Quai+42,148,42,TEXT("Ma cité [H]"));
            else Bouton(126,741,Quai+42,148,42,TEXT("Même type"));
            if(Unite->Ouvrier)Bouton(129,591,Quai+91,145,42,TEXT("Construire"));
            else Bouton(127,591,Quai+91,145,42,TEXT("Arrêter"));
            Bouton(128,741,Quai+91,148,42,TEXT("Créer groupe"));
            Txt(593,Quai+151,TEXT("Ctrl + chiffre pour créer un groupe"),Ivoire,.9f,290);
        }else if(!Unite){
            Bouton(109,591,Quai+42,298,42,Catalogue?TEXT("Fermer [B]"):TEXT("Développer [B]"));
            Bouton(114,591,Quai+91,145,42,TEXT("Inactifs"));
            Bouton(115,741,Quai+91,148,42,TEXT("Éclaireur [E]"));
            Bouton(113,591,Quai+140,298,42,TEXT("Ma cité [H]"));
        }else Txt(593,Quai+56,TEXT("Aucune production disponible"),Ivoire,.92f,287);
    }
}
