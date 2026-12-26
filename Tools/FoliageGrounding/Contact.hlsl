// UE Material Custom, output Float3. UV and HalfSizeCm are float2.
// Mask channels R = boot / dust, G = path, B = foundation / palisade.
// Use local UVs (0..1), Noise01 (0..1), UpDot and Life01 (1 fresh, 0 expired).
// HalfSizeCm = half extents of the actual footprint excluding the 48 cm border.
float2 p = UV * 2.0 - 1.0;
float noise = saturate(Noise01) - 0.5;
float rim = 1.0 - smoothstep(0.90,1.0,max(abs(p.x),abs(p.y)));
float fade = rim * smoothstep(0.60,0.87,UpDot) * saturate(Life01);
float foot = 1.0-smoothstep(0.16,0.92,length(p*float2(1.05,0.94))+0.18*noise);
float path = 1.0-smoothstep(0.25,0.91,abs(p.x)+0.26*noise);
float2 q = abs(p)*(HalfSizeCm+48.0)-HalfSizeCm;
float sdf = length(max(q,0.0))+min(max(q.x,q.y),0.0);
float base = 1.0-smoothstep(0.0,41.0,abs(sdf)+4.0*noise);
// Large footprints still need a contact band. The SDF already fades before the border.
return float3(foot*fade,path*fade,base*saturate(Life01)*smoothstep(0.60,0.87,UpDot));
