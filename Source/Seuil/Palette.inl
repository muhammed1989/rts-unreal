// Même emprise que la grille UMG, y compris sans sélection.
{
    const float CommandesX54=Jeu.Siege?L-332:581;
    Palette=FBox2D(FVector2D(CommandesX54+0,Quai),FVector2D(CommandesX54+320,Quai+197));
    Panneau(CommandesX54+0,Quai,320,197);
    Rect(CommandesX54+1,Quai+1,318,2,Jeu.Siege?Filet:Turquoise);
    if(!Aide && !Pause && Jeu.Fin<0){
        const auto* Unite=Selection?&Jeu.Pions[Sel[0]]:nullptr;
        Txt(CommandesX54+11,Quai+10,Pose>=0?FString(TEXT("Placement")):Panache?FString(TEXT("Armée")):Unite?Unite->Nom:Agneau>=0?FString(TEXT("Troupeau")):FString(TEXT("Commandes")),OrFin,1.f,245);
        if(Selection && Pose<0)Bouton(121,CommandesX54+276,Quai+5,34,28,TEXT("×"));
        if(Pose>=0){
            Txt(CommandesX54+12,Quai+48,TEXT("Cliquez sur le terrain pour bâtir"),Ivoire,.96f,288);
            Bouton(129,CommandesX54+10,Quai+95,298,42,TEXT("Annuler le placement"));
        }else if(Unite && !Unite->Batiment){
            Bouton(125,CommandesX54+10,Quai+42,145,42,TEXT("Centrer"));
            if(Panache)Bouton(113,CommandesX54+160,Quai+42,148,42,TEXT("Ma cité [H]"));
            else Bouton(126,CommandesX54+160,Quai+42,148,42,TEXT("Même type"));
            if(Unite->Ouvrier)Bouton(129,CommandesX54+10,Quai+91,145,42,TEXT("Construire"));
            else Bouton(127,CommandesX54+10,Quai+91,145,42,TEXT("Arrêter"));
            Bouton(128,CommandesX54+160,Quai+91,148,42,TEXT("Créer groupe"));
            Txt(CommandesX54+12,Quai+151,TEXT("Ctrl + chiffre pour créer un groupe"),Ivoire,.9f,290);
        }else if(!Unite){
            Bouton(109,CommandesX54+10,Quai+42,298,42,Catalogue?TEXT("Fermer [B]"):TEXT("Développer [B]"));
            Bouton(114,CommandesX54+10,Quai+91,145,42,TEXT("Inactifs"));
            Bouton(115,CommandesX54+160,Quai+91,148,42,TEXT("Éclaireur [E]"));
            Bouton(113,CommandesX54+10,Quai+140,298,42,TEXT("Ma cité [H]"));
        }else Txt(CommandesX54+12,Quai+56,TEXT("Aucune production disponible"),Ivoire,.92f,287);
    }
}
