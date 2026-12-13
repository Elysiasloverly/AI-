// UV.x packs face index plus bevel coordinate. Lapis shadow, polished brass, moon opal.
float id=floor((UV.x+.01)*.5);
float u=UV.x-2.*id;
float shine=pow(saturate(.5+.5*cos(UV.y*22.+id*1.5-ClockT*4.)),9.);
float3 c=id<.5?float3(2.6,1.02,.16):id<1.5?float3(4.2,2.8,1.25):id<2.5?float3(.44,.12,.034):
         id<3.5?float3(.041,.019,.205):id<4.5?float3(.24,.06,.67):float3(.056,.65,1.72);
return c*(.58+.42*u)+float3(.69,1.32,1.52)*shine*(id>2.5?.21:.61);
