// UE Material Custom, Float3. Local X across the haul, Y along it.
// UV, SizeCm (full dimensions), AlongCm (distance at UV.y=0), Noise01,
// UpDot, WaterCm (ground Z minus water Z), Life01, Split01 (ox=1), PitchCm.
// Output R haul, G hoof, B landing. Blend only the selected channel.
float2 p=2.0*UV-1.0;
float2 cm=p*0.5*SizeCm;
float n=saturate(Noise01)-0.5;
float support=smoothstep(0.65,0.89,UpDot)*smoothstep(0.,18.,WaterCm);
float rim=1.-smoothstep(.85,1.,max(abs(p.x),abs(p.y)));
float wet=1.-smoothstep(8.,85.,WaterCm);
float pitch=max(1.,PitchCm);
float station=AlongCm+UV.y*SizeCm.y;
float d=abs(frac(station/pitch+.5)-.5)*pitch;
float width=max(1.,fwidth(station));
float tie=1.-smoothstep(8.,17.+width,d);
tie=lerp(tie,25./pitch,smoothstep(.15,.43,width/pitch));
float rail=1.-smoothstep(12.,37.,abs(abs(cm.x)-.25*SizeCm.x)+n*7.);
float bed=(1.-smoothstep(.68,.99,abs(p.x)+n*.06))*max(.63*tie,rail);
float2 h=float2(abs(p.x)-.32,p.y);
float ox=(1.-smoothstep(.65,1.,length(h*float2(3.35,1.22))+.16*n))
         *smoothstep(.025,.10,abs(p.x));
float horseshoe=1.-smoothstep(.09,.26,abs(length(p*float2(1.36,1.30))-.68)+.1*n);
horseshoe*=1.-smoothstep(.24,.62,-p.y);
float hoof=lerp(horseshoe,ox,saturate(Split01));
float beach=1.-smoothstep(.35,.99,length(p)+.21*n);
return saturate(float3(bed,hoof*rim,beach*rim*(.6+.4*wet))*support*saturate(Life01));
