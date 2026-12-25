// Monture29.bin, format décrit dans Tools/monture29.py. Aucun UObject en cache.
struct FModele29
{
    FPeau Pieces[3];
    bool Valide=false;
    FModele29()
    {
        TArray<uint8> Octets;
        if(!FFileHelper::LoadFileToArray(Octets,*(FPaths::ProjectContentDir()/TEXT("Figures29/Monture29.bin")))
            || Octets.Num()<4 || FMemory::Memcmp(Octets.GetData(),"M29a",4)) return;
        int32 Offset=4;
        auto Lire=[&](auto& X){
            FMemory::Memcpy(&X,Octets.GetData()+Offset,sizeof(X));
            Offset+=int32(sizeof(X));
        };
        for(auto& Piece:Pieces)
        {
            if(Octets.Num()-Offset<8)return;
            int32 Nb,Indices;
            Lire(Nb);Lire(Indices);
            if(Nb<=0 || Nb>65535 || Indices<=0 || Indices>393216 || Indices%3 ||
                Octets.Num()-Offset<Nb*18+Indices*2)return;
            Piece.P.Reserve(Nb);
            Piece.N.Reserve(Nb);
            Piece.Teintes.Reserve(Nb);
            Piece.Faces.Reserve(Indices);
            for(int32 I=0;I<Nb;++I)
            {
                float XYZ[3];
                int8 Norm[3];
                uint8 RGB[3];
                Lire(XYZ);Lire(Norm);Lire(RGB);
                const V Point(XYZ[0],XYZ[1],XYZ[2]);
                const V Direction(Norm[0],Norm[1],Norm[2]);
                if(Point.ContainsNaN() || Point.SizeSquared()>1.e6 || Direction.IsNearlyZero())return;
                Piece.P.Add(Point);
                Piece.N.Add(Direction.GetSafeNormal());
                Piece.Teintes.Emplace(RGB[0]/255.f,RGB[1]/255.f,RGB[2]/255.f);
            }
            for(int32 I=0;I<Indices;++I)
            {
                uint16 Index;
                Lire(Index);
                if(Index>=Nb)return;
                Piece.Faces.Add(int32(Index));
            }
        }
        Valide=Offset==Octets.Num();
    }
};
bool ChargerMonture29()
{
    static const FModele29 Modele;
    if(!Modele.Valide)return false; // Ancien cavalier en secours.
    int32 I=0;
    for(auto* Element:{&Corps,&Tete,&Soldat})
    {
        const auto& Piece=Modele.Pieces[I++];
        Element->P=Piece.P;
        Element->N=Piece.N;
        Element->Teintes=Piece.Teintes;
        Element->Faces=Piece.Faces;
        Element->Envoyer();
    }
    return true;
}