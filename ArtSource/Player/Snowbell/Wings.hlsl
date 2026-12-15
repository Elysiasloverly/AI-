// Flutter the crystal tips only. Keep the root registered to the back seam.
float t = saturate((abs(XY.x)-5.65)*.076);
float f = step(abs(ZT.y-16.5),.65);
float k = sin(ClockT*3.6 + ZT.x*.206 + t*.45);
return float3(0.,f*t*.70*k, f*t*.64*sin(ClockT*3.6+t*.75));
