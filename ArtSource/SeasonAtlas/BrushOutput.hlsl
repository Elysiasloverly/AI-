float person=step(100.5,Mask.r)*step(Mask.r,102.5);
float behind=Parameters.ScreenPosition.w-SceneTextureLookup(GetDefaultSceneTextureUV(Parameters,PPI_SceneDepth),PPI_SceneDepth,false).r;
float transmittance = mode == 21. || mode == 26. ? .63 : .12;
OutColor=max(C,0.);
return saturate(A)*saturate(EffectState.y)*(1.-person*.92)*lerp(1.,transmittance,smoothstep(50.,245.,behind));