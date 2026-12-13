// Bake angular transmittance and illumination, NOT a colour panorama.
// x = azimuth, y = altitude, z = distance through a layered bank. RGB = coverage,
// integrated skylight, thin vapour. A = high, wind-sheared cirrus (drifts independently).
// g++ -std=c++17 -O3 -fopenmp cloud_bank.cpp -o cloud_bank && ./cloud_bank
#include <algorithm>
#include <cmath>
#include <random>
#include <cstdint>
#include <vector>
#include <cstdio>
#include <array>
using namespace std;
constexpr int W=4096,H=1024,D=88;
constexpr float S=W/360.f, T=H/72.f, Z=D/20.f;
using byte_t=unsigned char;
float sat(float a){return clamp(a,0.f,1.f);}
float herm(float u){return u*u*(3-2*u);}
float lerpf(float a,float b,float t){return a+(b-a)*t;}
float ease(float a,float b,float x){return herm(sat((x-a)/(b-a)));}
float sq(float x){return x*x;}
float h(int i,int j,int k){
    uint32_t m=uint32_t(i)*0x8769f6d1u+uint32_t(j)*0x263786a7u+uint32_t(k)*0x731bc5adu;
    m=(m^(m>>16))*0x7feb352du; m=(m^(m>>15))*0x846ca68bu;
    return float(m^(m>>16))*(2.f/4294967296.f)-1.f;
}
float n(float x,float y,float z){
    int a=floor(x),b=floor(y),c=floor(z);
    x=herm(x-a); y=herm(y-b); z=herm(z-c);
    auto plane=[&](int k){return lerpf(lerpf(h(a,b,k),h(a+1,b,k),x),lerpf(h(a,b+1,k),h(a+1,b+1,k),x),y);};
    return lerpf(plane(c),plane(c+1),z);
}
float cloudnoise(float x,float y,float z){
    float r=0,w=.6f;
    for(int l=0;l<6;l++){
        r+=w*n(x,y,z);w*=.516f;
        float a=x;x=y*1.64f-x*1.23f+2.f;y=y*1.23f+a*1.64f-8.f;z=z*2.06f+13;
    }
    return r;
}
mt19937 gen(20261212);
float rnd(float a,float b){return lerpf(a,b,gen()*(1.f/4294967296.f));}
struct Puff{float x,y,z,rx,ry,rz,base,amp;};
vector<Puff> puffs;
void bank(float x,float base,float width,float height,int count,float z,float slope=0){
    auto push=[&](float a,float b,float d,float rx,float ry,float rz,float power){
        puffs.push_back({a,b,d,rx,ry,rz,base+slope*(a-x),power});};
    push(x,base+height*.115f,z,width*.42f,height*.12f,min(5.f,height*.7f),.8f);
    for(int i=0;i<count;i++){
        float f=(i+rnd(.1,.9))/count-.5f,px=x+f*width,py=base+slope*f*width;
        float sy=height*rnd(.24,.60)*(1-2.6f*f*f);
        float sx=width/count*rnd(.55,1.34);
        float pz=z+rnd(-1.2,1.2);
        push(px,py+sy*.84f,pz,sx,sy,min(5.f,sy*1.06f)+.35f,1.f);
        for(int j=0;j<11;j++){
            float ang=rnd(-.62f,3.82f);
            float u=px+sx*.79f*cos(ang),v=py+sy*(.84f+.76f*sin(ang));
            float radius=rnd(.13,.47)*sqrt(sx*sy);
            push(u,v,pz+rnd(-1.6,1.4),radius*rnd(.9,1.68),radius*rnd(.7,1.12),radius+.28f,.94f);
        }
    }
}
int main(){
    for(float a=0;a<360;a+=24)bank(a,2.3f+rnd(-.8,1),rnd(18,32),rnd(2.4,5.7),11,5);
    bank(-1,8.6,42,12.6,9,-1,.025);
    bank(16,6.6,25,3.7,7,-3,-.052);
    bank(34,8.3,12,1.1,6,-4,.06);
    bank(48,10.7,28,7.5,10,.5,.035);bank(57,10.1,13,3,6,-3,-.1);
    bank(74,8.6,40,15.7,10,0,.024);bank(68,13.,16.,11.,7,-1.5,-.04);
    bank(98,9,20,5,7,-2);
    for(float a=122;a<340;a+=rnd(26,48))bank(a,rnd(5,11),rnd(17,43),rnd(4,15),9,rnd(-3,1),rnd(-.1,.1));
    // Long broken lateral shelves above the towers and a gap for the sun.
    bank(3,25,43,4.6,8,0,-.11);bank(35,19.8,8,1.5,7,2,.024);bank(51,21,15,2.8,9,-1,.023);
    bank(73,25,22,4.3,8,2,.09);bank(79,30,51,9.9,11,-2,.06);
    bank(3,36,58,8.,9,-1,-.06);bank(21,33,21,3.4,7,0,-.01);bank(43,39,12,1.9,6,0,.09);
    for(float a=118;a<337;a+=rnd(32,61))bank(a,rnd(20,30),rnd(27,59),rnd(2,9),9,-1,rnd(-.18,.18));
    for(float a=68;a<360;a+=rnd(53,84))bank(a,rnd(42,56),rnd(42,83),rnd(3,8),9,0,rnd(-.13,.13));
    bank(50,20.85,7,2.05,3,-3,.17);
    bank(87,20.4,17,5,8,-1,.05);
    bank(28,34,37,6,11,2,.044);
    bank(8,26,12,6.2,6,1,.099);
    vector<byte_t> field(size_t(W)*H*D),sky(size_t(W)*H*4);
    auto at=[](int x,int y,int z){return (size_t(y)*W+(x&(W-1)))*D+z;};
    vector<vector<Puff>> bins(W/32*H/16);
    for(auto p:puffs)for(int i=int((p.x-p.rx*1.48f-4)*S/32)-1;i<=(p.x+p.rx*1.48f+4)*S/32;i++)
        for(int j=max(0,int((p.y-p.ry*1.5f-4)*T/16));j<H/16&&j<=(p.y+p.ry*1.5f+4)*T/16;j++)
            bins[j*(W/32)+(i&(W/32-1))].push_back(p);
    #pragma omp parallel for schedule(dynamic,2)
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        float u=(i+.5f)/S,v=(j+.5f)/T;
        float r=cosf(u*.0174532925f)*57.296f, t=sinf(u*.0174532925f)*57.296f;
        float scale=.55f+min(v,25.f)*.045f;
        float dx=cloudnoise(r*.38,t*.38,v*.38)*scale*1.98f;
        float dy=cloudnoise(r*.52+6,t*.52,v*.52)*scale*1.02f;
        float a=u+dx,b=v+dy;
        float line[D]={};
        for(auto &p:bins[j/16*(W/32)+i/32]){
            float px=a-p.x; if(px>180)px-=360; if(px< -180)px+=360;
            float s=1-sq(px/p.rx)-sq((b-p.y)/p.ry);
            if(s<=-.11f)continue;
            float half=sqrt(s+.11f)*p.rz;
            float floor=ease(p.base-.44f*scale,p.base+.46f*scale,v+dy*.4f);
            for(int k=max(0,int((p.z-half+10)*Z));k<D&&k<=(p.z+half+10)*Z;k++){
                float d=s-sq((k/Z-10-p.z)/p.rz);
                float c=sat((d+.08f)*2.8f)*p.amp*floor;
                line[k]=max(line[k],c);
            }
        }
        for(int k=0;k<D;k++)if(line[k]>.002f){
            float z=k/Z;
            float q=n(r*.81+z*.62,t*.81+z*.18,v*.81+z*.47)*.26f+
                    n(r*2.18-z*.48,t*2.18+z*.83,v*2.18+z*.88)*.15f+
                    n(r*5.4+z*1.8,t*5.4-z*2.1,v*5.4+z*.73)*.064f;
            field[at(i,j,k)]=roundf(255*sat((line[k]+q-.18f)*1.39f));
        }
        float w=cloudnoise(r*.089,t*.089,v*.18f);
        float cirrus=cloudnoise(r*.15,t*.15, (v+w*3.4f+dy*.59f)*1.08f);
        float haze=cloudnoise(r*.23+41,t*.23,v*.83+dy);
        size_t o=((H-1-j)*W+i)*4;
        sky[o]=roundf(255*sat(.50f+haze*.81f));
        sky[o+3]=roundf(255*sat(.40f+w*.82f+cirrus*.51f));
    }
    #pragma omp parallel for schedule(dynamic,2)
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        float az=i/S,v=j/T;
        float dx=-sinf((az-23.f)*.0174533f)*1.47f;
        float trans=1,rad=0;
        for(int k=0;k<D&&trans>.008f;k++){
            float density=field[at(i,j,k)]/255.f;
            if(!density)continue;
            float light=0,occlusion=0;
            for(int m=1;m<=15;m++){
                float f=m*.26f+m*m*.018f;
                int y=j+int(f*T),z=k+int(f*.62f*Z);
                if(y>=H||z>=D)break;
                light+=field[at(int(i+dx*S*f+1)-1,y,z)]*((.26f+.036f*m)/255);
                occlusion+=field[at(i,y,k)]/3825.f;
            }
            float L=.08f+.80f*expf(-light*1.36f)+.12f*(1-occlusion);
            float alpha=1-expf(-density*.68f);
            rad+=trans*alpha*L;trans*=1-alpha;
        }
        size_t o=((H-1-j)*W+i)*4;
        sky[o+2]=roundf(255*(1-trans));
        sky[o+1]=roundf(255*sat(rad/max(.002f,1-trans)));
    }
    // TGA BGRA8, linear masks only; no artwork or input images.
    byte_t header[18]={};header[2]=2;header[13]=W/256;header[15]=H/256;header[16]=32;header[17]=40;
    FILE* file=fopen("T_HanamiCloudFields.tga","wb");if(!file)return 1;
    fwrite(header,1,18,file);fwrite(sky.data(),1,sky.size(),file);fclose(file);
}