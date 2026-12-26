#pragma once
#include "Engine/Texture2D.h"
#include "Paysage.h"

// Un fond cartographique mis en cache. Les unités sont tracées séparément.
inline UTexture2D* AtlasTactique(const FPaysage& Pays)
{
    // Limiter la texture de la campagne à 1000 × 750 pour une vignette de 256 × 192.
    const int Grille=Pays.Plan50.Axe.IsEmpty()?8:2;
    const int W=Grille*FPaysage::Largeur,H=Grille*FPaysage::Profondeur;
    UTexture2D* T=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
    T->SRGB=true;
    auto* Pixels=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)
    {
        const double X=(x+.5)/Grille-.5,Y=(y+.5)/Grille-.5;
        auto Index=[](int a,int b){return FMath::Clamp(a,0,FPaysage::Largeur-1)+FPaysage::Largeur*FMath::Clamp(b,0,FPaysage::Profondeur-1);};
        const int i=Index(x/Grille,y/Grille);
        int Type=Pays.Sol[i];
        double Z=Pays.AltitudeVisuelle({X,Y});
        double Pente=Z-Pays.AltitudeVisuelle({X-.25,Y-.25});
        double Eau=0;
        for(int a=0;a<2;++a)for(int b=0;b<2;++b)
        {
            int u=FMath::FloorToInt(X)+a,v=FMath::FloorToInt(Y)+b;
            if(Pays.Sol[Index(u,v)]==1)Eau+=(1-FMath::Abs(u-X))*(1-FMath::Abs(v-Y));
        }
        FLinearColor C=FMath::Lerp(FLinearColor(.12f,.17f,.082f),FLinearColor(.32f,.276f,.153f),FMath::Clamp(Z/530.,0.,1.));
        if(Type==2)C=FLinearColor(.14f,.109f,.092f);
        if(Type==4)C=FLinearColor(.018f,.064f,.034f);
        C*=FMath::Clamp(.92+Pente*.011,.52,1.42);
        if(Eau>.36)C=Eau<.51?FLinearColor(.18f,.37f,.31f):FLinearColor(.014f,.12f,.22f);
        if(Type==3)C=FLinearColor(.63f,.49f,.25);
        if(Type>=5 && (Grille==2 || FMath::Square(x%8-4)+FMath::Square(y%8-4)<11))
            C=Type==5?FLinearColor(.84f,.24f,.1f):Type==6?FLinearColor(1,.71f,.023f):FLinearColor(.8f,.86f,.89f);
        if(Grille==2 && Type<5)C=FMath::Lerp(C,Eau>.36?FLinearColor(.07f,.127f,.154f):FLinearColor(.29f,.22f,.13f),.51f);
        C.A=1; Pixels[x+y*W]=C.ToFColorSRGB();
    }
    T->GetPlatformData()->Mips[0].BulkData.Unlock();
    T->UpdateResource();
    return T;
}
