#pragma once
#include "Engine/Texture2D.h"
#include "Paysage.h"

// Un fond cartographique mis en cache. Les unités sont tracées séparément.
inline UTexture2D* AtlasTactique(const FPaysage& Pays)
{
    constexpr int W=8*FPaysage::Largeur,H=8*FPaysage::Profondeur;
    UTexture2D* T=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
    T->SRGB=true;
    auto* Pixels=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)
    {
        const double X=(x+.5)/8-.5,Y=(y+.5)/8-.5;
        auto Index=[](int a,int b){return FMath::Clamp(a,0,FPaysage::Largeur-1)+FPaysage::Largeur*FMath::Clamp(b,0,FPaysage::Profondeur-1);};
        const int i=Index(x/8,y/8);
        int Type=Pays.Sol[i];
        double Z=Pays.AltitudeVisuelle({X,Y});
        double Pente=Z-Pays.AltitudeVisuelle({X-.25,Y-.25});
        double Eau=0;
        for(int a=0;a<2;++a)for(int b=0;b<2;++b)
        {
            int u=FMath::FloorToInt(X)+a,v=FMath::FloorToInt(Y)+b;
            if(Pays.Sol[Index(u,v)]==1)Eau+=(1-FMath::Abs(u-X))*(1-FMath::Abs(v-Y));
        }
        FLinearColor C=FMath::Lerp(FLinearColor(.12,.17,.082),FLinearColor(.32,.276,.153),FMath::Clamp(Z/530.,0.,1.));
        if(Type==2)C=FLinearColor(.14,.109,.092);
        if(Type==4)C=FLinearColor(.018,.064,.034);
        C*=FMath::Clamp(.92+Pente*.011,.52,1.42);
        if(Eau>.36)C=Eau<.51?FLinearColor(.18,.37,.31):FLinearColor(.014,.12,.22);
        if(Type==3)C=FLinearColor(.63,.49,.25);
        if(Type>=5 && FMath::Square(x%8-4)+FMath::Square(y%8-4)<11)
            C=Type==5?FLinearColor(.84,.24,.1):Type==6?FLinearColor(1,.71,.023):FLinearColor(.8,.86,.89);
        C.A=1; Pixels[x+y*W]=C.ToFColorSRGB();
    }
    T->GetPlatformData()->Mips[0].BulkData.Unlock();
    T->UpdateResource();
    return T;
}
