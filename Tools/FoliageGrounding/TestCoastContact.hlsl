float3 SampleCoast(float2 UV,float2 SizeCm,float AlongCm,float Noise01,float UpDot,
                   float WaterCm,float Life01,float Split01,float PitchCm) {
#include "CoastContact.hlsl"
}
float4 main(float2 uv:TEXCOORD0):SV_Target {
    return float4(SampleCoast(uv,float2(660.,780.),780.,.5,1.,35.,1.,uv.x,78.),1.);
}
