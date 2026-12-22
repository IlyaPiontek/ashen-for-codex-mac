 // Prefilter bright areas for each sample's footprint so narrow highlights
 // contribute a smooth glow instead of repeating the edges of the object.
 float radius=.002+f*f*.029;
 float mip=clamp(log2(radius/px.x*.65),1.,6.);
 vec3 highlight=textureLod(source,uv+o*radius,mip).rgb;
 glow+=min(vec3(6),max(vec3(0),highlight-.85));
