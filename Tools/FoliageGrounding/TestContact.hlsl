float3 Mask(float2 UV,float2 HalfSizeCm,float Noise01,float UpDot,float Life01){
#include "Contact.hlsl"
}
float4 main(float2 uv:TEXCOORD0):SV_Target{
    return float4(Mask(uv,float2(450.,300.),.5,1.,1.),1.);
}
