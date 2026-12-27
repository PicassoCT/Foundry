// Make two spatially and temporally periodic PNG source buffers.
// Input is foundry.cpp rendered at 36 fps and 1280 samples per axis.
// Compile with g++ -O3 -std=c++17 pack.cpp -o pack
#include <algorithm>
#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <cstdio>
#include <thread>
#include <chrono>
#include <cstring>
using namespace std;
using B=unsigned char;
// -DFOUNDRY_DETAIL builds a 2x inspection master from the same raw frames.
#ifdef FOUNDRY_DETAIL
constexpr int factor=2;
#else
constexpr int factor=1;
#endif
constexpr int N=1280,S=320*factor,G=4*factor,P=S+G*2,A=P*12;
constexpr int samples=N/S,area=samples*samples;
struct Texel {B c[7];};
vector<B>rgb(A*A*3),rgba(A*A*4);
using Frame=vector<Texel>;
void fetch(int idx,Frame& a){
 string path="frames/f"+to_string(idx)+".raw";
 for(int i=0;;i++){
  FILE *fp=fopen(path.c_str(),"rb");
  if(fp){
    auto r=fread(a.data(),7,N*N,fp);fclose(fp);
    if(r==N*N)return;
  }
  if(i>=300){cerr<<"Missing frame "<<path<<endl;exit(1);}
  this_thread::sleep_for(chrono::seconds(1));
 }
}
void save(const char *file,vector<B>&buf){
 FILE*fp=fopen(file,"wb");if(!fp)abort();fwrite(buf.data(),1,buf.size(),fp);fclose(fp);
}
void resolve(Frame& hi,Frame& lo){
 for(int y=0;y<S;y++)for(int x=0;x<S;x++){
   unsigned c[7]={};
   for(int j=0;j<samples;j++)for(int i=0;i<samples;i++){
    auto p=hi[(y*samples+j)*N+x*samples+i].c;
    for(int k=0;k<3;k++){
     c[k]+=p[k];
     c[k+3]+=unsigned(p[k+3])*p[6];
    }
    c[6]+=p[6];
   }
   auto q=lo[y*S+x].c;
   for(int k=0;k<3;k++){
    q[k]=(c[k]+area/2)/area;
    q[k+3]=(c[k+3]+c[6]/2)/max(1u,c[6]);
   }
   q[6]=(c[6]+area/2)/area;
   // Remove quantized bloom speckle where the pixel is nearly transparent.
   if(q[6]<3){q[6]=0;q[3]=q[4]=q[5]=0;}
 }
 // Bleed live RGB into invisible texels, leaving the actual alpha alone.
 vector<B> done(S*S);
 for(int i=0;i<S*S;i++)done[i]=lo[i].c[6]?1:0;
 for(int k=1;k<=G;k++)for(int y=0;y<S;y++)for(int x=0;x<S;x++){
  int i=y*S+x;
  if(done[i])continue;
  for(int j:{y*S+(x+1)%S,y*S+(x+S-1)%S,(y+1)%S*S+x,(y+S-1)%S*S+x})
    if(done[j]&&done[j]<=k){
     memcpy(lo[i].c+3,lo[j].c+3,3);
     done[i]=k+1;
     break;
    }
 }
}
int main(){
 Frame in(N*N),f[4];
 for(auto&im:f)im.resize(S*S);
 for(int i=0;i<36;i++){
   for(int k=0;k<4;k++){
    int idx=i+k*36;
    fetch(idx*2,in);resolve(in,f[k]);
   }
   // The trains already match. Phase-lock indirect light and subpixel shadows too.
   // Preserve the full eight-second animation in the interior.
   for(int y=0;y<S;y++)for(int x=0;x<S;x++){
    int d=min({x,y,S-1-x,S-1-y});if(d>=10*factor)continue;
    int o=y*S+x;
    float w=clamp((d-G)/(6.f*factor),0.f,1.f);w=w*w*(3-2*w);
    for(int k=1;k<4;k++)for(int c=0;c<7;c++){
     B&r=f[k][o].c[c];r=(B)(.5f+w*r+(1-w)*f[0][o].c[c]);
    }
   }
   for(int k=0;k<4;k++){
    int idx=i+k*36;
    for(int y=0;y<P;y++)for(int x=0;x<P;x++){
     int o=(idx/12*P+y)*A+idx%12*P+x;
     auto c=f[k][((y-G+S)%S)*S+(x-G+S)%S].c;
     memcpy(rgb.data()+o*3,c,3);memcpy(rgba.data()+o*4,c+3,4);
    }
   }
   cerr<<i<<" ";
 }
 save("atlas.rgb",rgb);save("atlas.rgba",rgba);return 0;
}
