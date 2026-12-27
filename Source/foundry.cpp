/* Foundry | periodic orthographic microfactory. C++17, GNU C++ -O3 -fopenmp -ffast-math -std=c++17
   World is 640 units square on a torus, +Z toward the viewer. */
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <array>
#include <omp.h>
using namespace std;
using f=float;
constexpr f PI=3.14159265359f,T=PI*2, L=640;
f sat(f x){return min(1.f,max(0.f,x));}
f fract(f x){return x-floor(x);}
f sm(f x){x=sat(x);return x*x*(3-2*x);}
f S(f a,f b,f x){return sm((x-a)/(b-a));}
f lin(f a,f b,f x){return sat((x-a)/(b-a));}
f sq(f x){return x*x;}
f pulse(f a,f b,f c,f d,f x){return S(a,b,x)*S(d,c,x);}
template<class X> X mix(X a,X b,f t){return a+(b-a)*t;}
unsigned hash1(unsigned x){x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU; return x^(x>>16);}
f rnd(int i){return (hash1(i)&0xffffff)/16777216.f;}
struct V{
 f x=0,y=0,z=0;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator-()const{return {-x,-y,-z};}
 V operator*(f a)const{return {x*a,y*a,z*a};}
 V operator/(f a)const{return *this*(1/a);}
 V operator*(V a)const{return {x*a.x,y*a.y,z*a.z};}
 V&operator+=(V a){return *this=*this+a;}
 f dot(V a)const{return x*a.x+y*a.y+z*a.z;}
 f len()const{return sqrt(dot(*this));}
 V unit()const{return *this/max(.00001f,len());}
 V cross(V a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
 V up(f a)const{return {x,y,z+a};}
 V xy(f a,f b)const{return {x+a,y+b,z};}
 V zz(f a)const{return {x,y,a};}
 f high()const{return max(x,max(y,z));}
};
V Z{0,0,1},X{1},Y{0,1},W{1,1,1};
V ang(f a,f r=1){return V{cos(a)*r,sin(a)*r};}
V iron{76,92,111}, dark{31,42,58}, ink{14,20,34}, rim{149,176,195}, white{225,230,224}, yellow{255,153,23}, ochre{195,81,18}, brass{211,144,74}, red{242,55,26}, blue{37,91,251}, navy{24,42,144}, sky{93,193,255}, mint{62,248,232}, arc{121,249,255},hot{255,172,49},glow{255,99,16};
int wrap(int x,int n){return x>=0?(x<n?x:x-n):x+n;}
struct Pixel{V col,emit;f z=-1000, alpha=0; int part=0;};
struct Paint{V rgb,emit;f alpha;};
V cam=V{.115,.285,1};
V eye=cam.unit(), sun=V{-.55,-.77,1.15}.unit(), halfv=(sun+eye).unit();
struct Stage{
 int n; f scale,t; vector<Pixel> g; f cover=1;
 Stage(int N,f sec):n(N),scale(N/L),t(sec),g(n*n){}
 Pixel& at(int x,int y){return g[wrap(y,n)*n+wrap(x,n)];}
 V project(V a){return {(a.x-cam.x*a.z)*scale-.5f,(a.y-cam.y*a.z)*scale-.5f,a.z};}
 Paint tint(V a,V c,f e){
   f d=max(0.f,a.dot(sun)), spec=max(0.f,a.dot(halfv)),graze=1.f-max(0.f,a.dot(eye));
   f diff=.40f+.74f*d+.12f*max(0.f,a.x-.4f*a.y);
   V color=c*V{diff+.025f,diff+.012f,diff+.07f*(1-d)}+V{46,62,81}*sq(graze)+V{160,171,180}*(powf(spec,24.f)*.38f+powf(spec,82.f)*.7f);
   if(e>0)color=mix(color,c+W*(38*e),sat(e*1.6f));
   return {color,c*e,cover};
 }
 void tri(V a,V b,V c,Paint k){
   a=project(a);b=project(b);c=project(c);
   V u=b-a,v=c-a;
   f det=u.x*v.y-u.y*v.x;
   if(abs(det)<1.e-7f)return;
   int x0=ceil(min({a.x,b.x,c.x})),x1=floor(max({a.x,b.x,c.x}));
   int y0=ceil(min({a.y,b.y,c.y})),y1=floor(max({a.y,b.y,c.y}));
   if(x0>x1||y0>y1)return;
   f ia=v.y/det,ib=-v.x/det,ic=-u.y/det,id=u.x/det;
   for(int y=y0;y<=y1;y++){
    f A=ib*(y-a.y),B=id*(y-a.y);
    for(int x=x0;x<=x1;x++){
     f m=(x-a.x)*ia+A,h=(x-a.x)*ic+B;
     if(m<-.000015f||h<-.000015f||m+h>1.000015f)continue;
     auto &p=at(x,y);f z=a.z+u.z*m+v.z*h;
     if(z>=p.z-.0005f)p={k.rgb,k.emit,z,k.alpha,owner};
    }
   }
 }
 void quad(V a,V b,V c,V d,V co,f e=0){
  V normal=(b-a).cross(d-a).unit();
  if(normal.dot(cam)<0)normal=-normal;
  Paint p=tint(normal,co,e);
  tri(a,b,c,p);tri(a,c,d,p);
 }
 // Closed chamfered prism with variable bevel width
 void prism(V *v,int m,f h,V co,f r=0,f e=0){
   V mid{};for(int i=0;i<m;i++)mid+=v[i];mid=mid/m;
   V top[100]; r=min(r,h);
   for(int i=0;i<m;i++){
     V a=(v[i]-v[(i+m-1)%m]).unit(),b=(v[(i+1)%m]-v[i]).unit();
     V in=Z.cross(a+b)*(r/max(.04f,1+a.dot(b)));
     top[i]=v[i]+in+Z*h;
   }
   for(int i=0;i<m;i++){
    int j=(i+1)%m;
    V a=v[i],b=v[j],c=b.up(h-r),d=a.up(h-r);
    if(h>r)quad(a,b,c,d,co*.84f,e*.72f);
    if(r>0)quad(d,c,top[j],top[i],co*1.05f+W*9,e);
    tri(mid.up(h),top[i],top[j],tint(Z,co,e));
   }
 }
 void box(V p,f w,f l,f h,V co,f a=0,f r=1,f e=0,f cut=0){
   if(min(w,l)<.001f)return;
   V u=ang(a),v=Z.cross(u);w*=.5f;l*=.5f;r=min({r,w*.91f,l*.91f});cut=min({cut,w*.88f,l*.88f});
   if(cut>.01f){
    V q[]={p-u*(w-cut)-v*l,p+u*(w-cut)-v*l,p+u*w-v*(l-cut),p+u*w+v*(l-cut),p+u*(w-cut)+v*l,p-u*(w-cut)+v*l,p-u*w+v*(l-cut),p-u*w-v*(l-cut)};
    prism(q,8,h,co,r,e);
   }else{
    u=u*w;v=v*l;V q[]={p-u-v,p+u-v,p+u+v,p-u+v};prism(q,4,h,co,r,e);
   }
 }
 void beam(V a,V b,f w,f h,V co,f r=.7f,f e=0){
  V d=b-a,u=V{-d.y,d.x}.unit()*(w*.5f);
  if(u.dot(u)<.00001f)return;
  if(abs(d.z)<.001f){V q[]={a-u,b-u,b+u,a+u};prism(q,4,h,co,min(r,w*.45f),e);return;}
  quad(a-u,b-u,(b-u).up(h),(a-u).up(h),co*.78f,e);
  quad(a+u,b+u,(b+u).up(h),(a+u).up(h),co*.78f,e);
  quad((a-u).up(h),(b-u).up(h),(b+u).up(h),(a+u).up(h),co,e);
 }
 void disc(V p,f R,f h,V co,int m=24,f r=.8f,f a=0,f e=0){
   if(R<.04f)return;
   V v[100];for(int i=0;i<m;i++)v[i]=p+ang(a+T*i/m,R);
   prism(v,m,h,co,min(.46f*R,r),e);
 }
 void ring(V p,f R,f r,f h,V co,int m=48,f a=0,f span=T,f e=0,f bevel=.6f){
   if(R<=r||span<.0001f)return;
   f b=min({bevel,(R-r)*.4f,h});
   V x=ang(a);
   for(int i=1;i<=m;i++){
    V y=ang(a+span*i/m),u=p+x*R,v=p+y*R,s=p+x*r,l=p+y*r;
    quad(u,v,v.up(h-b),u.up(h-b),co*.76f,e);
    quad(s,l,l.up(h-b),s.up(h-b),co*.66f,e);
    V u1=p.up(h)+x*(R-b),v1=p.up(h)+y*(R-b),s1=p.up(h)+x*(r+b),l1=p.up(h)+y*(r+b);
    if(b>.001f){
     quad(u.up(h-b),v.up(h-b),v1,u1,co*1.07f,e);
     quad(s.up(h-b),l.up(h-b),l1,s1,co*1.07f,e);
    }
    quad(s1,u1,v1,l1,co,e);
    if(span<T-.001f){
     if(i==1)quad(u,s,s.up(h),u.up(h),co*.68f,e);
     if(i==m)quad(v,l,l.up(h),v.up(h),co*.68f,e);
    }
    x=y;
   }
 }
 void spark(V p,f R,V c,f e=1){
   if(R<=.08f)return;
   V q=project(p);f size=max(.71f,R*scale);e*=sat(R*scale/.71f);
   for(int y=ceil(q.y-size);y<=q.y+size;y++)for(int x=ceil(q.x-size);x<=q.x+size;x++){
    f d=(sq(x-q.x)+sq(y-q.y))/sq(size);if(d>1)continue;
    auto&px=at(x,y);
    if(px.z<=q.z) px={c+W*(85*e*(1-d)),c*(e*(1-d*.75f)),q.z,1,owner};
   }
 }
 void nut(V p,f R=2){
  disc(p,R,1.15,rim,8,.35);disc(p.up(1.16f),R*.55f,.15f,ink,6,.01f);
 }
 void axle(V p,f R,f a=0,V color=yellow){
   disc(p,R,3,ink,32,1);
   disc(p.up(3),R*.82f,3.8,iron,24,1);
   ring(p.up(6.8),R*.75f,R*.52f,1.4,color,28);
   disc(p.up(6.8),R*.46f,2.7,rim,6,.7,a);
   box(p.up(9.6),R*.48f,R*.14f,.15,ink,a,0);
 }
 // A courier folds alternating tripods into the six sides of its tile.
 void bug(V p,f a,f radius,f fold=0,f phase=0,V shell=blue,f energy=0){
   if(radius<.15f)return;
   f s=radius/10.f;
   V u=ang(a),v=Z.cross(u); f stride=sin(t*T*7+phase)*.31f*(1-fold);
   if(fold<.96f)for(int j:{-1,1})for(int i=-1;i<=1;i++){
    V hip=p+(v*(j*.57f)+u*(i*.45f))*radius;
    V elbow=p+(v*(j*1.22f)+u*(i*.86f+stride*j*(i==0?-1:1)))*radius;
    V tip=elbow+(v*(j*.26f)+u*(i*.44f-.15f))*radius;
    elbow=mix(elbow,hip,fold);tip=mix(tip,hip,fold);
    beam(hip.up(1*s),elbow.up(2.5*s),2.25f*s,s*1.85f,ink);
    beam(elbow.up(2.5*s),tip,1.65f*s,s*1.35f,dark);
    if(radius>4)spark(elbow.up(4.5*s),.94f*s,brass,.08f);
   }
   disc(p.up(.5f*s),radius,3.3f*s,ink,6,.65f*s,a);
   disc(p.up(3.84f*s),radius*.97f,3*s,shell,6,1.34f*s,a,energy);
   if(radius>4){
    disc(p.up(6.87f*s),radius*.66f,.6f*s,mix(shell,sky,.17f),6,.22f*s,a,energy);
    box(p.up(7.5f*s)+u*(2.2f*s),3.7f*s,8.5f*s,.5f*s,navy,a,0);
    for(int j:{-1,1})spark(p.up(8.15f*s)+u*(2.45f*s)+v*(j*2.35f*s),s*1.29f,arc,.6f+energy);
    beam(p.up(7.6f*s)-u*(3.25f*s),p.up(7.6f*s)-u*(7.2f*s),s*1.5f,s*.24f,white,0,.1f);
   }
 }
 int owner=0;
 void load(f age,int serial);
 void base(); void circuit();void relay();void foundry();void colony();
 void render(string prefix,int idx,int output);
};
void Stage::base(){
 // Fine satin machine bed. Background geometry is ignored on the RGBA pass.
 cover=0;
 for(int y=0;y<n;y++) for(int x=0;x<n;x++){
  f u=(x+.5f)/scale, v=(y+.5f)/scale;
  f m=min(abs(fmod(u+20,80.f)-40),abs(fmod(v+25,80.f)-40));
  f grid=.35f*S(.69f,.04f,m);
  f paint=(8*sin(u*T/L*2)+7*cos((v+u)*T/L))*.34f;
  V c=V{196,204,205}+W*(paint-grid*70);
  g[y*n+x]={c,{},-2,0};
 }
 for(int y=0;y<8;y++)for(int x=0;x<8;x++){
  V p{x*80.f+20,y*80.f+15,-1.9f};
  disc(p,2.4,.15,iron,8,0);
  disc(p.up(.2),1.2,.3,rim,6,.1);
 }
 cover=1;
}
struct Lpix{V rgb;f a;};
vector<V> blur(const vector<V>&s,int n,int r){
 vector<V>a(n*n),b(n*n);
 for(int j=0;j<2;j++){
  const auto&in=j?b:s;
  for(int y=0;y<n;y++){
    V add{};
    for(int k=-r;k<=r;k++)add+=in[y*n+wrap(k,n)];
    for(int x=0;x<n;x++){
     a[x*n+y]=add/(2*r+1);
     add+=in[y*n+wrap(x+r+1,n)]-in[y*n+wrap(x-r,n)];
    }
  }
  a.swap(b);
 }
 return b;
}
void Stage::render(string prefix,int idx,int output){
 base(); circuit(); relay(); colony(); foundry();
 int k=n/2;
 vector<V> er(k*k);
 for(int y=0;y<n;y++)for(int x=0;x<n;x++) er[(y/2)*k+x/2]+=g[y*n+x].emit*.25f;
 auto rays=[&](int r){return blur(blur(er,k,r),k,r);};
 auto glow1=rays(max(1,int(scale*1.35))),glow2=rays(max(2,int(scale*5.25))),glow3=rays(max(4,int(scale*18.0)));
 vector<pair<int,int>>dirs;
 for(f distance:{2.2f,6.f,14.f,30.f}){
  for(int i=0;i<8;i++){
   V dir=ang(i*PI*.25f+distance*.21f,distance*scale);
   dirs.push_back({round(dir.x),round(dir.y)});
  }
 }
 vector<pair<int,int>> shadows;
 for(int j=-1;j<=1;j++){
  for(f d:{2.f,5.f,9.f,14.f,21.f,30.f,44.f}){
   V dir=ang(PI+.9f+j*.14f,d*scale);
   shadows.push_back({round(dir.x),round(dir.y)});
  }
 }
 vector<unsigned char> data(n*n*7);
 vector<V> shade(n*n);
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
   auto &p=g[y*n+x];
   f occ=0,shadow=0;
   int i=0;
   for(f d:{2.2f,6.f,14.f,30.f}){
    for(int j=0;j<8;j++){
     auto [dx,dy]=dirs[i++];
     occ+=sat((at(x+dx,y+dy).z-p.z-.28f)/d);
    }
   }
   for(int j=0;j<3;j++){
    f maxo=0;
    for(int r=0;r<7;r++){
     auto [dx,dy]=shadows[j*7+r];f d=(f[]){2,5,9,14,21,30,44}[r];
     maxo=max(maxo,sat((at(x+dx,y+dy).z-p.z-d*1.1f)/(d*.26f+.3f)));
    }
    shadow+=maxo/3;
   }
   shade[y*n+x]={occ,shadow,0};
 }
 int sr=max(1,int(scale*1.52f));
 auto soft=blur(blur(shade,n,sr),n,sr);
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
   auto &p=g[y*n+x];
   V ambient=mix(shade[y*n+x],soft[y*n+x],p.z<0?.93f:.56f);
   f fac=max(.16f,1.f-ambient.x*.034f);
   f shadow=ambient.y;
   f noise=(rnd(x+y*n)-.5f)*4.5f;
   int b=(y/2)*k+x/2;
   V bloom=glow1[b]*.51f+glow2[b]*.48f+glow3[b]*.64f;
   V co=p.col*fac*(W-V{.42f,.38f,.31f}*shadow)+W*noise+bloom;
   co+=p.emit*(.52f+1-fac+.28f*shadow);
   // Film contrast and slight blue in the shadows
   co=co*1.068f-V{10,9,7};
   f a=p.alpha;
   V trans=co;
   if(!a){
     f sa=sat((1-fac)*.64f+shadow*.35f);
     f ga=sat(bloom.high()/238.f);
     a=sat(sa+ga);
     trans=(V{6,10,19}*sa+bloom)/max(.001f,a);
   }
   auto cv=[](f v){return (unsigned char)min(255.f,max(0.f,v+.5f));};
   unsigned char*d=data.data()+7*(y*n+x);
   d[0]=cv(co.x);d[1]=cv(co.y);d[2]=cv(co.z);
   d[3]=cv(trans.x);d[4]=cv(trans.y);d[5]=cv(trans.z);d[6]=cv(a*255);
 }
 string file=prefix+to_string(idx)+".raw";
 FILE *fp=fopen(file.c_str(),"wb");if(!fp)abort();fwrite(data.data(),1,data.size(),fp);fclose(fp);
}
#ifndef FOUNDRY_AUDIT
int main(int argc,char**argv){
 if(argc<7){fprintf(stderr,"usage: foundry N first last step fps output-prefix [threads]\n");return 1;}
 int n=atoi(argv[1]),a=atoi(argv[2]),b=atoi(argv[3]),step=atoi(argv[4]),fps=atoi(argv[5]);string dest=argv[6];
 omp_set_num_threads(argc>7?atoi(argv[7]):7);
 #pragma omp parallel for schedule(dynamic)
 for(int i=a;i<b;i+=step){Stage(n,(i%(fps*8))/f(fps)).render(dest,i,0);fprintf(stderr,"%d ",i);}
}
#endif
// One batch of 37 couriers is also the receiver's working floor during
// the following lap. Each carrier leaves intact underneath the collar.
f crane(f u){return pulse(.49f,.69f,.78f,.964f,u);}
f hoist(f u){return pulse(.454f,.513f,.669f,.721f,u);}
V cargoCenter(f a){
 V A{151,324,0},B{433,324,0};
 return mix(A,B,S(.49f,.69f,a)).up(18+31*hoist(a)+
      13*S(.62f,.72f,a)-6.8f*S(.72f,.91f,a));
}
void Stage::load(f age,int serial){
 const V A{151,324,0},B{433,324,0};
 const V cargo=cargoCenter(age);
 const f settle=S(.732f,.97f,age);
 const f twist=settle*PI/3;
 const f spread=S(.83f,.976f,age);
 const int batch=1+64*((serial%2+2)%2);
 int index=0;
 for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){
   int d=max({abs(i),abs(j),abs(i+j)}); if(d>3)continue;
   owner=batch+index++;
   int seed=(i+4)*13+j+5;
   f x=i*15.25f,y=(j+i*.5f)*17.61f;
   int side=i==0 ? (j%2?1:-1) : (i>0?1:-1);
   f arrive=.146f+(53-y)*.00128f+abs(i)*.035f;
   f build=lin(arrive-.128f,arrive,age);
   if(build<=0)continue;
   f exit=S(1.305f+.016f*(3-d),1.444f,age);
   V offset=(ang(twist,x)+ang(twist+PI/2,y))*(1+.155f*spread);
   V part=mix(A.xy(side*92,y).up(18),cargo+offset,build);
   if(exit>0){
     f theta=(d?atan2(offset.y,offset.x):PI*.5f)+exit*.22f;
     f rad=mix(offset.len(),96.f,exit);
     part=B.up(24.2f-14*S(71,90,rad)-23*S(88,96,rad))+ang(theta,rad);
   }
   f lock=S(.75f,1.f,build)*(1-S(.0f,.26f,exit));
   // Legs are stowed while traveling under the intake and outlet covers.
   f stow=1-S(.012f,.18f,build);
   f fold=max(lock,max(stow,S(.73f,.96f,exit)));
   f size=10.06f+1.36f*spread;
   V col=mix(blue,sky,.13f+.32f*(d==3));
   if(d==1)col=mix(col,white,.4f);
   if(d==0)col=brass;
   col=mix(col,d==3?blue:mix(iron,sky,.45f),spread*.87f);
   if(build<1&&lock>0)for(int m=0;m<10;m++){
     int r=seed*127+m;
     V q=part+ang(rnd(r)*T,(1-lock)*9+8);
     spark(q.up((1-lock)*8+6),(1.f+rnd(r+2))*sin(PI*lock),m%2?arc:hot,.74f);
   }
   f charge=spread*(1-exit)*(.13f+.12f*cos(17*age-1.6f*d));
   bug(part,twist+(side>0?PI:0)*(1-lock)+exit*PI,size,fold,seed,col,charge);
   if(d==3 && seed%3==0)spark(part.up(8),1.3f*lock,arc,.5f*lock);
 }
 // Outer clips slide around the perimeter and retract into their end
 // sockets. Conductors pay out from the central worker, then reel back.
 f ready=pulse(.354f,.447f,1.228f,1.293f,age);
 if(ready>.001f){
   owner=batch+37;
   V p=cargo.up(8.3f+1.36f*spread);
   for(int i=0;i<6;i++){
     f q=twist+i*T/6;
     f radius=60+10*spread;
     V joint=p+ang(q,radius);
     V rimEnd=mix(joint,p+ang(q+PI/3,radius),S(.32f,1,ready));
     beam(joint,rimEnd,6,3,i%3?white:yellow);
     if(ready>.32f&&ready<.99f)spark(rimEnd.up(3),2.1f,hot,1);
     V a=p+ang(q+PI/6,17),b=p+ang(q+PI/6,17+(33+6*spread)*ready);
     beam(a,b,5,2.2f,navy);
     beam(a.up(2.3f),b.up(2.3f),1.8f,.2f,arc,0,.37);
   }
   f hub=S(0,.35f,ready);
   disc(cargo,17*hub,(12+1.36f*spread)*hub,dark,12,1.2f,twist);
   if(hub>.01f){
     ring(p.up(4),15*hub,10*hub,2,white,12,twist);
     disc(p.up(4),8*hub,1.7,arc,6,.7,twist,ready);
   }
 }
 owner=0;
}
void Stage::foundry(){
 V A{151,324,0},B{433,324,0};
 f clock=fract(t/8);
 f grip=pulse(.40,.49,.695,.76,clock);
 f move=crane(clock);
 f up=hoist(clock);
 V target=mix(A,B,move);
 // Rings in the receiving shaft recede below a sliding iris.
 disc(B,104,4,ink,64,1);
 for(int j=0;j<5;j++){
  f ro=84-13*j;
  ring(B.up(4),ro,ro-10,15-j*2,ink+iron*(.40f-.08f*j),64);
  for(int m=0;m<10;m++){
   f q=m*T/10+.08f*j;
   ring(B.up(19-j*2),ro-1,ro-3,1,blue*(1-.15f*j),4,q,.41f,.56f-.068f*j);
   box(B.up(19-j*2)+ang(q,ro-5),8,3,1.3,iron*(.9f-.15f*j),q,.5f);
  }
 }
 f open=pulse(.38,.60,.875,.986,clock);
 for(int j=0;j<12;j++){
  f q=j*T/12+.50f*open;
  V a=B.up(20)+ang(q,open*86);
  V pts[]={a,a+ang(q-.34f,84),a+ang(q+.17f,84)};
  if(open<.991f){
   // constrain blades to shutter disc
   for(auto &p:pts)if((p-B.zz(20)).len()>84)p=B.zz(20)+(p-B.zz(20)).unit()*84;
   tri(pts[0],pts[1],pts[2],tint(Z,iron*(.55f+.06f*(j%3)),0));
   beam(pts[0],pts[1],1.7,.3,dark);
  }
 }
 // A temporary work floor. The next swarm plates over the old shutter.
 if(open<.999f){

  for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){
   int h=max({abs(i),abs(j),abs(i+j)});if(h>3)continue;
   f x=17.8f*i,y=20.55f*(j+i*.5f);

   f a=atan2(y,x)+.16f*open;
   V base=B.zz(20.3f)+ang(a,hypot(x,y)+open*88.f);
   // The steel shutters slide radially into the rim. They stay full size.
   f radius=hypot(x,y)+open*88.f;
   if(radius<95.f){
    base.z=20.3f-5*S(72,94,radius);
    disc(base,11.6f,1.9f,ink,6,.45);
    disc(base.up(2),10.4f,1.5f,(h%2?iron:rim)*.85f,6,.4);
    disc(base.up(3.5),4.5f,.35f,dark,6,.1);
   }
  }
 }
 ring(B.up(3),106,84,21,iron,64,0,T,0,3);
 ring(B.up(24),90,85,3,ink);
 ring(B.up(27),89,87,1,sky,56,0,T,.8f);
 for(int j=0;j<16;j++){
  f q=j*T/16.f;
  ring(B.up(24),104,92,4,(j%4==0)?yellow:rim,5,q+.02f,T/16-.04f,0,1.2f);
  nut(B.up(28)+ang(q+PI/16,98),2.35);
  if(j%2==0){
   box(B.up(4)+ang(q,108),14,25,17,dark,q,2,0,4);
   box(B.up(21)+ang(q,108),11,19,3,iron,q,1);
   box(B.up(24)+ang(q,108),4,13,1,mix(hot,mint,open),q,.2,.9);
  }
 }
 // The printer bed, its four stops and etched guides
 box(A,174,174,7,iron,0,2,0,26);
 box(A.up(7),165,165,5,dark,0,1.3,0,24);
 disc(A.up(12),79,4,ink,48);
 for(int j=0;j<12;j++){
  f q=j*T/12;
  ring(A.up(16),78,72,2,(j%3==0)?yellow:iron,4,q+.02f,.48f);
  ring(A.up(16),69,67,1,mint,4,q+.03f,.46,.43f);
 }
 for(int j=-4;j<=4;j++){
  f y=j*13.f,x=sqrt(65*65-y*y);
  beam(A.xy(-x,y).up(16),A.xy(x,y).up(16),.95f,.4,iron);
  beam(A.xy(y,-x).up(16),A.xy(y,x).up(16),.95f,.4,iron);
 }
 for(int i:{-1,1})for(int j:{-1,1})nut(A.up(12).xy(69*i,69*j),4);
 // Permanent feed magazines, rails and gantry. The head homes on the
 // return stroke while its previous batch travels toward the receiving shaft.
 f pass=pulse(.095f,.397f,.720f,.961f,clock);
 f hy=68-136*pass;
 f print=pulse(.088,.115,.40,.421,clock);
 f hx=sin(pass*PI*7)*sqrt(max(0.f,65*65-hy*hy))*print;
 V head=A.xy(hx,hy).up(41);
 for(int s:{-1,1}){
  V p=A.xy(s*92,0);
  box(p,26,197,11,dark,0,1.6f,0,4);
  // Overhanging cartridge covers hide the loading end of each transfer.
  box(p.up(29),29,178,9,iron,0,1.6,0,4);
  for(int j=0;j<13;j++){
   V q=p.xy(0,j*13-78).up(38);
   box(q,22,10,1.4,dark,0,.4);
   box(q.xy(s*8,0).up(1.4),3,8,1,mix(iron,mint,print),0,.25,print*.64);
  }
  box(p.up(39.6),7,188,3,rim,0,.8);
  for(int end:{-1,1}){
   box(p.xy(0,end*94),25,15,43,iron,0,2,0,3);
   box(p.xy(0,end*94).up(43),13,5,1,yellow);
  }
  V carriage=p.xy(0,hy).up(43);
  box(carriage,23,35,11,dark,0,2,0,5);
  box(carriage.up(11),20,28,4,yellow,0,1.5,0,3);
  for(int j:{-1,1}){
   nut(carriage.up(15).xy(0,j*9),2);
   V a=carriage.xy(0,j*6).up(3),b=a.xy(-s*92,0);
   beam(a,b,5.6,4,iron);beam(a.up(4),b.up(4),2,2,rim);
  }
 }
 disc(head.up(-8),6,15,brass,12);
 box(head.up(3),26,32,13,dark,0,2,0,6);
 box(head.up(16),22,28,5,white,0,2,0,4);
 for(int i=-1;i<=1;i++)box(head.up(21).xy(i*4,-4),2.2,12,1,iron);
 box(head.up(21).xy(0,8),14,4,1,arc,0,.4,.15f+1.55f*print);
 if(print>0){
  V tip=head.up(-7).xy(0,15);
  spark(tip,5.6f*print,arc,5*print);
  for(int i=0;i<54;i++){
   f u=fract(t*(4+(i%5))+rnd(i));
   V d=ang(rnd(i*77)*T+u*.36f,u*(16+rnd(i*89)*28));
   beam(tip+d*.7f,tip+d,1.45f*(1-u)*print,.5f,i%3?hot:arc,0,2.1f*print);
  }
 }
 // While the new load gathers on the left, last cycle's load powers
 // the shaft on the right. Reindexing never replaces visible geometry.
 int lap=int(floor(t/8));
 load(clock,lap);
 if(clock<.46f)load(1+clock,lap-1);
 // Mirrored articulated cranes grasp the two opposite edges.
 for(int s:{-1,1}){
   V foot{292,324+147.f*s,0};
   V end=target.xy(0,s*(64+(1-grip)*51)).up(37+31*up+13*move*(1-up));
   V base=foot.up(18); V delta=(end-base).zz(0);
   V elbow=mix(base,end,.5f)+Z.cross(delta).unit()*(s*(1-2*move)*37.f)+X*(sin(move*PI)*49);
   elbow=elbow.up(13);
   box(foot,62,47,10,iron,0,2,0,10);
   for(int i:{-1,1})for(int j:{-1,1})nut(foot.xy(i*22,j*14).up(10),3.2);
   disc(foot.up(10),21,12,dark);
   auto link=[&](V a,V b,f w){
    V d=(b-a).zz(0).unit(),v=Z.cross(d);
    beam(a,b,w,9,dark);beam(a.up(9),b.up(9),w-4,2,yellow);
    beam(a.up(11)+v*(w*.25f),b.up(11)+v*(w*.25f),1.7,.8,white);
    beam(mix(a,b,.28f).up(11.2),mix(a,b,.72f).up(11.2),w*.28f,.8,ochre);
    V c=a+v*(-w*.64f),e=b+v*(-w*.64f);
    beam(c,e,w*.22f,4,white);beam(c,mix(c,e,.56f),w*.36f,7,iron);
   };
   link(base,elbow,21);link(elbow.up(4),end,16);
   axle(base.up(11),19,move*PI,white);
   axle(elbow.up(15),13,move*PI);
   V clamp=end.up(-8);
   box(clamp,41,12,12,iron,0,1.6f,0,3);
   for(int i:{-1,1}){
    box(clamp.xy(i*18,-s*6).up(-7),9,22,17,dark,0,1.7);
    box(clamp.xy(i*18,-s*8).up(10),8,15,2,yellow);
   }
   axle(end.up(11),10,move*PI,mint);
 }
}
void Stage::relay(){
 // Delivery loop. Each carrier crosses to its neighbor every ten seconds.
 auto conveyor=[&](V a,V b,int count){
   V d=(b-a).unit(),v=Z.cross(d);
   beam(a,b,24,4,dark);
   for(int i=0;i<count;i++){
    V p=mix(a,b,(i+fract(t*4))/count);
    beam(p-v*9,p+v*9,4,6,iron,1);
   }
   for(int i:{-1,1}){
    beam(a+v*(12*i),b+v*(12*i),4,7,iron);
    beam(a.up(7)+v*(12*i),b.up(7)+v*(12*i),2,1,rim);
   }
   for(int i=0;i<count;i+=4){
    V p=mix(a,b,(i+.5f)/count).up(6.5);
    for(int j:{-1,1})beam(p+d*2,p+d*(-3)+v*(6*j),1.9f,1,yellow);
   }
 };
 // The left and right rails meet on the torus.
 conveyor({-84,57},{120,57},12);
 conveyor({120,57},{181,92},4);
 conveyor({500,92},{556,57},4);
 V pivot{210,92,0};
 f r=fract(t), kick=pulse(.82,.996,1.05,1.3,r)+S(.31,.045,r);
 f theta=.115f-.42f*kick;
 V u=ang(theta);
 box(pivot,74,25,5,iron,0,2,0,6);
 for(int i=0;i<8;i++){
  V p=pivot.xy((i-3.5f)*8,0);
  box(p.up(5),3,18,1,ink,.45f);
 }
 beam(pivot.up(8)-u*36,pivot.up(8)+u*46,12,5,yellow,1);
 beam(pivot.up(13)-u*36,pivot.up(13)+u*46,5,1,ochre,0);
 axle(pivot.up(14),10,theta,white);
 box(pivot.up(13)+u*37,23,21,5,dark,theta,2,0,4);
 for(int h:{-1,1})
  box(pivot.up(18)+u*37+Z.cross(u)*(h*10),23,3,3,white,theta);
 // A Geneva-style transfer wheel. Each spoke has a saddle for a folded carrier.
 V C{446,92,0};
 f rot=t*PI*.25f;
 disc(C,35,7,iron,32);
 ring(C.up(1),67,53,4,dark);
 ring(C.up(5),64,60,1,rim);
 for(int i=0;i<8;i++){
  f a=i*PI/4+rot;V v=ang(a);
  beam(C.up(6)+v*16,C.up(6)+v*59,11,6,iron);
  beam(C.up(12)+v*16,C.up(12)+v*59,5,1,rim);
  ring(C.up(10),48,43,4,iron,6,a,PI/4);
  V m=C.up(11)+v*58;
  disc(m,16,6,dark,8,1.5,a);
  ring(m.up(6),15,11.8,3,(i%2)?white:yellow,10,a+.19f*PI,PI*1.62f);
  nut(C.up(14)+v*46,2.4);
 }
 axle(C.up(14),23,-rot);
 ring(C.up(23),13,10,1,blue,24,rot,T*.70f,.3);
 // One-armed feeder under the launch trajectory
 V ram{330,88,0};
 box(ram,75,36,6,iron,0,2,0,7);
 box(ram.up(6),63,30,4,ink,0,2,0,4);
 for(int h:{-1,1}){
  V m=ram.up(10).xy(0,h*9);
  box(m,58,4,3,rim);
 }
 f ramX=22*cos(T*t);
 box(ram.up(13).xy(ramX,0),17,36,7,yellow,0,1.2f,0,3);
 box(ram.up(20).xy(ramX,0),9,22,2,dark);
 V piv{292,42,4};
 V e=ram.up(22).xy(ramX,0);
 beam(e,piv.up(8),9,5,white);axle(piv.up(12),14,rot*2);
 axle(e.up(5),7.4,rot*2);
 for(int j=0;j<10;j++){
  f x=j+r; V p; f a=0,fold=0;
  if(x<1.6f)p={x*75,57,9};
  else if(x<2){p=mix(V{120,57,9},V{181,92,14},(x-1.6f)/.4f);a=.52f*sin(PI*(x-1.6f)/.4f);}
  else if(x<3){
    f w=S(2,2.75,x);
    p=mix(V{181,92,14},pivot.up(19)+u*37,w);
    a=theta*w;fold=S(2.46,2.83,x);
  }else if(x<4){
    V begin=pivot.up(19)+ang(-.305,37);
    p=mix(begin,C.xy(-58,0).up(17),r);
    p.y-=43*sin(PI*r);p.z+=46*sin(PI*r);
    a=2*PI*r-.305f*(1-r);fold=1;
  }else if(x<8){
    a=PI+(x-4)*PI/4;p=C.up(17)+ang(a,58);
    a-=PI;fold=1;
  }else if(x<9){
    p=mix(V{504,92,17},V{556,57,9},r);a=PI+PI*sm(r);fold=1-sm(r);
  }else p={556+84*r,57,9};
  bug(p,a,10.2f,fold,j*T,blue,.12f*fold);
 }
 // Spring loaded stop & return mechanism
 for(int i=0;i<11;i++){
  V a{221+f(i%2)*9,107+i*(3.25f+kick),3},b{221+f((i+1)%2)*9,107+(i+1)*(3.25f+kick),3};
  beam(a,b,3.8,3,iron);
 }
 box({225,147,1},36,11,7,dark,0,1.4);
}
void Stage::circuit(){
 V core{91,158,0};
 auto conduit=[&](vector<V> path,f off){
  f run=0;
  for(int i=1;i<int(path.size());i++){
   V a=path[i-1],b=path[i];
   beam(a,b,11,5,dark,1);beam(a.up(5),b.up(5),6,1,navy);
   beam(a.up(6),b.up(6),2.6,1,sky,0,.26f);
   f len=(b-a).len();
   for(f lead=45*fract(t*2+off-run/45);lead<len+9;lead+=45){
    f lo=max(0.f,lead-9),hi=min(len,lead);
    if(hi>lo)beam(mix(a,b,lo/len).up(7),mix(a,b,hi/len).up(7),4.3f,.6f,arc,0,1.12f);
   }
   run+=len;
   if(i+1<int(path.size())){
    disc(b,9,7,iron,8);disc(b.up(7),5,1,ink,8);
    disc(b.up(8),2.8,1,arc,6,0,0,.55f);
   }
  }
 };
 conduit({core,{163,158},{198,193},{198,249}},0);
 conduit({core,{143,106},{167,106},{188,127},{188,171},{221,204},{258,204},{292,177}},.4);
 conduit({{292,177},{355,177},{389,211},{506,211},{545,250},{545,342},{514,373}},0);
 conduit({{292,471},{359,471},{396,434},{448,434},{466,416}},0);
 conduit({{61,301},{33,273},{33,237},{93,177}},.2);
 f clock=fract(t/4+.14f);
 f ready=pulse(.02,.23,.81,.998,clock);
 f spin=clock*T;
 disc(core,54,9,ink,12);
 ring(core.up(9),52,44,6,iron,12,0,T,0,2);
 ring(core.up(15),47,45,2,sky,48,0,T,.27f+.64f*ready);
 for(int i=0;i<12;i++){
  f a=T*i/12;
  V p=core+ang(a,51);
  box(p,11,14,17,(i%3?iron:yellow),a,1.5f,0,2);
  nut(p.up(17),2.5);
  f u=.76f+.24f*sm(ready*1.6f-.6f*rnd(i+59));
  if(u>.01f){
   V q=core.up(9+u*5)+ang(a,33+(1-u)*45);
   box(q,14*u,13*u,14*u,iron,a,1.6f,0,3);
   for(int j:{-1,0,1}){
    box(q.up(14*u)+ang(a+PI/2,j*3.6),10*u,2.6*u,2,brass,a,.5);
   }
  }
 }
 {
  f r=.9f+.10f*ready;
  disc(core.up(9),25*r,13*r,dark,32);
  for(int i=0;i<3;i++){
   ring(core.up(10+15*r),26*r,21*r,3,white,10,spin*2+T*i/3,1.6);
   ring(core.up(13+15*r),25*r,23*r,1.2,mint,10,spin*2+T*i/3,1.21,.89);
  }
  disc(core.up(10+14*r),15*r,3,mint,12,2,spin,1+sin(spin*4)*.5);
  disc(core.up(13+14*r),10*r,4,white,6,1,spin*3,1.7);
 }
 for(int i=0;i<175;i++){
  f u=fract(t*(1+(i%3)*.25f)+rnd(i*17));
  f dist=(18+(1-ready)*24)*(1-u)+u*13;
  f a=rnd(i+77)*T+u*5;
  spark(core.up(23+u*14)+ang(a,dist),1.54f*sin(PI*u),i%3?mint:hot,.86);
 }
}
void Stage::colony(){
 // An earlier generation, held together by continuous edge-spanning trusses.
 auto truss=[&](V a,V b,int count,f w){
  V d=(b-a).unit(),v=Z.cross(d)*w;
  for(int s:{-1,1}){
   beam(a+v*s,b+v*s,6,6,dark);
   beam((a+v*s).up(6),(b+v*s).up(6),3,1,rim);
  }
  for(int i=0;i<count;i++){
   V p=mix(a,b,f(i)/count)+v*(i%2?1:-1);
   V q=mix(a,b,f(i+1)/count)-v*(i%2?1:-1);
   beam(p,q,5,4,iron);
   nut(p.up(7),2.6f);
  }
 };
 truss({597,0},{597,640},32,13);
 truss({0,591},{640,591},32,13);
 truss({5,399},{5,205},10,11);
 // Structural hexes from the previous lamination remain below the new one.
 auto plate=[&](V a,f r,f rot=0){
  disc(a,r,3,iron,6,.6,rot);
  disc(a.up(3),r*.88f,1,rim,6,.6,rot);
  disc(a.up(4),r*.60f,.5,iron,6,.1,rot);
  for(int i=0;i<3;i++)box(a.up(4.5f)+ang(rot+T*i/3,r*.61f),r*.5f,2,1,rim,rot+T*i/3,.2f);
  disc(a.up(5.5),r*.18f,1,dark,6,.3,rot);
 };
 for(int j=0;j<3;j++)for(int i=0;i<14;i++){
   V p{178+i*22.05f,520+25.46f*j+12.73f*(i%2),0};plate(p,14.55);
 }
 // Twin cooling rails and screw lift
 for(int s:{-1,1}){
  f x=597+19.f*s;
  for(int i=0;i<20;i++){
    box({x,16+i*32.f,0},5,30,6,iron,0,1.3);
    box({x,16+i*32.f,6},3,20,1,(i%3?white:yellow),0,.3);
  }
 }
 for(int j=0;j<8;j++){
   f y=80*fract(t*.5f)+j*80;
   V m{597,y,10};
   bug(m,PI/2,9,0,0,blue);
   bug(V{625,80*(1-fract(t*.5f))+j*80+16,10},-PI/2,5.8,0,0,navy);
 }
 // Coils are wound around the vertical carrier line.
 for(int i=0;i<9;i++){
   f y=171+i*11;
   beam({569,y,23},{625,y+9,23},6.8,4,ochre);
   beam({569,y,27},{625,y+9,27},3,1,brass);
   f w=fract(t*2-.11f*i);
   spark({575+45*w,y+1+8*w,29},1.6f,mint,1.2f);
 }
 for(int j:{-1,1}){
  V p{597,220.f+59*j,10};
  box(p,71,17,19,dark,0,2,0,4);
  box(p.up(19),65,12,4,iron,0,1.15f,0,3);
  for(int s:{-1,1})nut(p.up(23).xy(s*26,0),3);
  for(int i=-2;i<=2;i++)box(p.up(23).xy(i*7,0),3.7,5.7,1,mint,0,.4,.32);
 }
 // A row of carts with a latching piston, traveling across the lower seam.
 for(int i=0;i<16;i++){
   f x=fmodf(i*40.f+40*t,640.f);
   bug({x,593,10},0,7.5f,0,0,(i%2?blue:navy));
 }
 // Opposed ratchets and a compressor
 auto gear=[&](V c,int count,f radius,f a,V color){
  disc(c,radius,6,dark,count*2);
  for(int j=0;j<count;j++){
   f b=a+j*T/count;
   box(c+ang(b,radius),8,6.6,8,color,b,.8);
  }
  ring(c.up(5),radius,radius-6,5,color,32);
  for(int j=0;j<5;j++){
   f b=a+j*T/5;
   beam(c.up(7)+ang(b,5),c.up(7)+ang(b,radius-4),6,4,color);
   nut(c.up(11)+ang(b,radius-5),1.6f);
  }
  axle(c.up(11),radius*.39f,a,white);
 };
 gear({69,519,0},16,36,t*PI/2,iron);
 gear({128,519,0},8,19,-t*PI+PI/8,brass);
 V crank=V{69,519,17}+ang(t*PI/2,23);
 V press{79+24*cos(t*PI/2),465,15};
 box({79,465,0},112,27,6,iron,0,2,0,5);
 box({79,465,6},103,9,3,ink);
 box(press.up(-6),38,29,9,yellow,0,1.5,0,5);
 beam(crank,press.up(4),10,6,white);
 axle(crank.up(6),8,t*PI/2);
 axle(press.up(10),8,t*PI/2);
 // Independent heads travel in the same direction. Blue hexapods crawl out
 // from under the upper lip. The second pass stiffens them into a steel
 // truss and feeds them into the lower return channel. No reversed playback.
 f cycle=fract(t*.125f+.33f);
 for(int col=0;col<14;col++){
  f x=178+22.05f*col;
  f phase=fract(cycle-(col+1)/15.f);
  for(int row=0;row<3;row++){
   V site{x,520+25.46f*row+12.73f*(col%2),8};
   f age=fract(phase-.028f*(2-row));
   if(age>.70f)continue;
   f arrive=S(0,.103f,age),depart=S(.525f+.027f*(2-row),.70f,age);
   f cure=S(.30f,.55f,age);
   V q=mix(V{x,499,9},site,arrive);
   q=mix(q,V{x,594,8},depart);
   V coat=mix(col%3==0?blue:navy,rim,cure*.87f);
   bug(q,PI/2*(1-arrive+depart),13.3f,arrive*(1-depart),row+col,coat,.11f);
   if(arrive>.93f&&depart<.55f){
    V t0=q.up(11.5f);
    for(int j=0;j<3;j++)beam(t0,t0+ang(T*j/3,11*cure),2.1f,1.4,white);
   }
  }
  f extend=pulse(.23f,.30f,.49f,.54f,phase);
  if(extend>.001f&&col>0){
    V u{x-22,510.f+61*(col%2),22},v{x,510.f+61*((col+1)%2),22};
    v=mix(u,v,extend);
    beam(u,v,5,4,dark);beam(u.up(4),v.up(4),2.7f,1.4f,white);
    nut(u.up(5.5),3.1f);
  }
 }
 for(int j:{-1,1}){
  V p{324,545+47.f*j,20};
  box(p,353,29,6,dark,0,1.6f,0,6);
  box(p.up(6),350,15,4,iron);
  for(int i=0;i<14;i++){
   V a{178+22.05f*i,p.y,30};
   box(a,17,7,1,dark);
   box(a.up(1),11,3,1,j<0?yellow:mint,0,.35,.3);
  }
  // Each shuttle returns around the back of its rail during the short
  // pause between passes, instead of teleporting to its starting point.
  f along=fract(cycle-(j<0?.075f:.56f));
  f carriage=166+316*(along<.90f?along/.90f:1-sm((along-.90f)/.10f));
  f lift=pulse(0,.044f,.85f,.90f,along);
  V q=p.up(-7+19*lift).xy(carriage-324,0);
  box(q,27,24,7,iron,0,1.8,0,4);
  box(q.up(7),21,19,3,j<0?yellow:sky,0,1.4,0,4);
  nut(q.up(10),4);
  V tip=q.xy(0,-j*24*lift).up(-5);
  beam(q,tip,8,5,white);
  if(lift>.99f){
   spark(tip.up(6),3,j<0?hot:mint,1.6);
   for(int i=0;i<12;i++){
    f w=fract(t*4+rnd(i));
    V delta=ang((rnd(i+190)-.5f)*2.1f-j*PI/2,w*16);
    beam(tip.up(6)+delta*.45f,tip.up(6)+delta,1.3f*(1-w),.7,j<0?hot:arc,0,1.4);
   }
  }
 }
 // A branching stream of small workers joins the load line.
 vector<V> lane={{595,398,13},{588,437,13},{545,480,9},{531,493,9},{531,551,9},{507,574,9},{483,574,9}};
 for(int j=1;j<int(lane.size());j++){
  V p=lane[j-1],q=lane[j];beam(p.up(-7),q.up(-7),18,4,iron);beam(p.up(-3),q.up(-3),13,1,dark);
  disc(q.up(-7),9,5,iron);
 }
 for(auto p:{lane.front(),lane.back()}){
   box(p.up(9),27,26,6,dark,0,1.4f,0,4);
   box(p.up(15),22,20,2,iron,0,.9f,0,4);
   for(int i=-1;i<=1;i++)box(p.up(17).xy(i*5,0),2.4f,11,1,mint,0,.35f,.2f);
 }
 for(int i=0;i<8;i++){
   f v=fract(t*.5f+i*.125f)*6;
   int j=int(v);
   V p=mix(lane[j],lane[j+1],v-j);
   V delta=lane[j+1]-lane[j];
   bug(p,atan2(delta.y,delta.x),6.5f,0,i,blue);
 }
 // The supply line continues across both sides of the tile.
 for(int j=0;j<16;j++){
  f x=fmodf(j*40.f+80*t,640.f);
  V a{x,628-7*cos(x*2*T/640),0};
  V delta={1,.1374f*sin(x*2*T/640)};
  bug(a,atan2(delta.y,delta.x),5.2f,0,0,blue);
  spark(a+delta*6.4f+Z*4,2,hot,.6);
 }
}
