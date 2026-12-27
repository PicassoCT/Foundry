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
 V project(V a){return {(a.x-cam.x*a.z)*scale-.5f,(a.y-cam.y*a.z)*scale-.5f,a.z+lift};}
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
   if(fold<.999f)for(int j:{-1,1})for(int i=-1;i<=1;i++){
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
 void base(); void relay(); void services(); void foundry();
 void machine(int lane, int serial, f age);
 void scene(){base();services();lift=218;relay();lift=0;foundry();}
 // Identify the frontmost workpiece at every sample when running the audit.
 int owner=0;
 f lift=0;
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
 scene();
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
   // Ambient light falls off down the lift. The reactor, welds and power
   // leads continue to emit through the closing trusses.
   if(p.part)co=co*(.53f+.47f*S(24,151,p.z));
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

// Center of a part in screen coordinates at a given elevation. The slide
// path and the moving print tools share this orthographic projection.
V station(f x, f y, f z){return cam*z+V{x,y,0};}
constexpr f DX=185;
f laneX(int i){return 104+i*DX;}
void Stage::services(){
 // Permanent carrier tracks cross both boundaries of the texture.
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
 truss({0,618},{640,618},32,13);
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
   bug({x,619,10},0,7.5f,0,0,(i%2?blue:navy));
 }
 // The feed tunnel, drive shafts, bus bars and exit hatch are the permanent
 // boundary of the modeled factory. Moving parts enter and leave under a roof.
 for(int i=0;i<3;i++){
   f x=laneX(i);
   V top=station(x,128,199),end=station(x,550,77);
   box(top.up(-5).xy(0,-38),174,102,5,rim,0,2,0,5);
   for(int s:{-1,1})box(top.up(-5).xy(61*s,34),52,47,5,rim,0,1);
   box(top.up(-5).xy(0,52),83,14,5,iron,0,1);
   box(end.up(-5),174,105,5,iron,0,2,0,7);
   for(int side:{-1,1}){
     f edge=x+80*side;
     V run=station(edge,345,163);
     box(run.up(-8),12,337,8,dark,0,2);
     box(run,6,323,2,iron,0,.7f);
     for(int k=0;k<16;k++){
       f a=fract(t*.5f-k/8.f+i*.25f);
       V contact=run.xy(0,k*20-150);
       box(contact.up(2),3.7,14,1,mix(iron,sky,.45f+.55f*sm(2*a)),0,.4f,.12f+.55f*sq(a));
     }
     for(int k=0;k<4;k++){
       V p=run.xy(0,k*102-151);
       box(p.up(3),19,15,7,iron,0,1.3,0,3);
       box(p.up(10),12,8,2,ink);
       box(p.up(12),9,4,1,k%2?mint:yellow,0,.3,.45);
     }
     // Serrated drive below the descending crossbeams
     box({x+side*54,344,0},19,330,4,dark);
     for(int k=0;k<22;k++)
       box({x+side*54,173+16*k+16*fract(t*2),4},16,6,2,iron);
     box({x+side*36,350,0},3,336,3,rim);
   }
   for(int y=218;y<501;y+=51){
     for(int side:{-1,1}){
       V n{x+side*36,f(y),2};
       beam(n,n.xy(-side*36,25),4,2,iron);
       beam(n,n.xy(-side*36,-26),4,2,iron);
       nut(n.up(3),2.8);
     }
   }
   // A narrow supply bus connects the three infeed drives.
   V hv=top.up(2).xy(0,-18);
   beam(hv.xy(-92.5,0),hv.xy(92.5,0),10,3,dark);
   beam(hv.xy(-92.5,0).up(3),hv.xy(92.5,0).up(3),5,1,iron);
   if(i!=1)axle(hv.xy(i?92.5:-92.5,0).up(5),9,t*PI,brass);
   for(int j=0;j<5;j++){
     V lead=hv.xy(37*(fract(t)+j)-92.5f,0).up(4);
     box(lead,13,2.4,1,arc,0,.4f,.55f);
   }
   for(int s:{-1,1}){
     V e=hv.xy(s*59,0);
     beam(e,e.xy(0,34),10,5,dark);
     beam(e.up(5),e.up(5).xy(0,34),3,1,mint,.4,.32);
     axle(e.up(5),9,t*PI,white);
   }
   // Arm and folded carrier magazines
   for(int side:{-1,1}){
     V m=top.xy(57*side,26);
     box(m,37,42,7,dark,0,2,0,7);
     for(int k=0;k<4;k++)box(m.up(7).xy(0,k*8-12),28,4,3,k==3?yellow:rim);
     V b=end.xy(63*side,0);
     box(b,29,77,6,dark,0,2,0,4);
     for(int k=0;k<7;k++){
       V p=b.up(6).xy(0,-29+10*k);
       box(p,21,6,2,iron,.15f*side);
       box(p.up(2),12,2,1,k==i+1?yellow:sky,.15f*side,.5f,.2f+.25f*cos(t*T-k));
     }
   }
   // An open slot shows the actual arriving stock below the lintel.
   for(int s:{-1,1}){
     V post=top.xy(s*39,30);
     box(post,6,40,9,dark);box(post.up(9),3,33,1,rim);
   }
   box(top.xy(0,7),82,13,9,iron,0,1.2,0,4);
   for(int j=-2;j<=2;j++){
     V gate=top.xy(13*j,7).up(9);
     box(gate,6,8,2,dark,0,.4f);
     box(gate.up(2),3.7f,4,1,mint,0,.4,.15f+.48f*sq(cos(PI*t-j*.8f)));
   }
   V lip=top.xy(0,58).up(10);
   box(lip,172,26,6,dark,0,2,0,4);
   box(lip.up(6),161,19,3,iron,0,1.4);
   box(lip.up(9),144,8,1,ink);
   for(int k=0;k<15;k++){
     f v=1-abs(k-7)/7.f;
     f pulse=.22f+.78f*sq(.5f+.5f*cos(T*(v-t+i*.33f)));
     box(lip.up(10).xy((k-7)*9.6f,0),6,4.5,1,yellow,0,.4f,.4f*pulse);
   }
   for(int side:{-1,1})nut(lip.up(9).xy(side*76,0),3);
   // Continuous cooling manifold. Enclosed machines travel beneath it.
   V head=station(x,507,95);
   box(head.up(-8),174,20,8,dark,0,2,0,5);
   box(head,163,14,3,iron);
   for(int c=-7;c<=7;c++){
     V p=head.xy(10.3f*c,0).up(3);
     box(p,6,6,1,c%3?rim:mint,.45f,.6f,c%3?0:.55f);
   }
   V seal=end.up(1);
   box(seal,89,62,7,dark,0,2,0,11);
   box(seal.up(7),82,56,3,iron,0,1.5,0,9);
   for(int j=-3;j<=3;j++)for(int k=-1;k<=1;k++){
     V tile=seal.xy(j*10.35f,14*k+((j&1)-.5f)*6).up(10);
     disc(tile,6.85f,2.1,dark,6,.45);
     disc(tile.up(2.1),5.81f,2.3,rim,6,.8);
     disc(tile.up(4.4),3.6f,1.1,(k==0 && abs(j)<=i?sky:iron),6,.7);
   }
   for(int s:{-1,1})for(int y:{-1,1})nut(seal.up(10).xy(s*34,y*21));
   box(end.up(2).xy(0,42),167,11,4,dark);
   for(int j=0;j<12;j++){
     V p=end.up(6).xy(13*j-71,42);
     box(p,10,5,1,sky,0,.4,.15f+.56f*sq(cos(t*PI-.27f*j)));
   }
 }
}

// Unwrapped cohort time. A cassette lives for three four-second strokes.
// The repeat changes serials by two while age, geometry and marking agree.
f cycle(int lane,f t){return t*.25f+.54f-lane/3.f;}
f drop(f a){return S(.805f,1,a)+S(1.805f,2,a)+S(2.805f,3,a);}
V bed(int lane,f a){
 f h=drop(a);
 return station(laneX(lane),249+102*h,138-42*h);
}
// The previous machine catches these two lugs on the incoming crossbeam.
V carriage(int lane,f a){return bed(lane,a).xy(0,-158*(1-S(.065f,.335f,a)));}
V lug(int lane,f a,int side){return carriage(lane,a).xy(34*side,37).up(10);}
f wind(f a){return S(.43f,.735f,a);}
f radius(int lane){return 34.f+lane*1.25f;}
V nozzle(int lane,f a,int side){
 f angle=PI*.5f-side*PI*wind(a);
 return bed(lane,a).up(13)+ang(angle,radius(lane));
}
V armStock(int lane,f a,int side){
 f u=S(.105f+.018f*side,.36f+.018f*side,a);
 return bed(lane,a).xy(side*(54+7*(1-u)),-125*(1-u));
}
V tool(int lane,f a,int side){
 V pivot=armStock(lane,a,side);
 V folded=pivot.xy(-side*4,-12).up(23);
 f child=a-1;
 V grip=lug(lane,child,side);
 V target=mix(grip,nozzle(lane,child,side),S(.335f,.43f,child));
 // Rising out of its socket, the head crosses the step in height once.
 V p=mix(folded,target,pulse(.902f,1.083f,1.735f,1.939f,a));
 // Later the same tools draw the protective steel wings together.
 f latch=pulse(2.06f,2.2f,2.65f,2.785f,a);
 f close=S(2.2f,2.65f,a);
 V clamp=pivot.xy(-side*(8+29*close),-4).up(33);
 return mix(p,clamp,latch);
}
void Stage::foundry(){
 for(int lane=0;lane<3;lane++){
   f u=cycle(lane,t);
   // No modulo on parts. Iterate the living serial numbers, including
   // the generation that started before the first frame of the loop.
   for(int serial=int(floor(u))-2;serial<=int(floor(u));serial++)
     machine(lane,serial,u-serial);
 }
 owner=0;
}
void Stage::machine(int lane,int serial,f a){
 // Four serial slots per lane keep three living generations distinct.
 // At t+8 the whole population shifts by two serial numbers.
 int tag=1+32*(lane*4+(serial%4+4)%4);
 bool odd=(serial%2!=0);
 V badge=odd?yellow:V{33,196,192};
 V badgeLow=odd?ochre:V{17,98,118};
 V P=bed(lane,a),B=carriage(lane,a);
 f power=S(.705f,.785f,a);
 f beat=.62f+.38f*sin(T*(a*6+.22f*lane));
 f R=radius(lane);
 owner=tag;
 // A single open ladder frame, including the reel spindles and sockets.
 // The colored spine and the stud pattern stay with it all the way down.
 for(int s:{-1,1}){
   V v=B.xy(0,s*36);
   box(v,114,14,7,dark,0,1.6f,0,3);
   box(v.up(7),98,10,2.5f,badge,0,.8f,0,2);
   box(v.up(9.5f),46,4,1,ink);
   for(int k=-1;k<=1;k++)box(v.up(10.5f).xy(k*13,0),8,2.65f,.7f,abs(k)<=lane/2.f?arc:iron,0,.4f,.34f*power);
   nut(v.xy(s*34,0).up(10),3.7f);
   box(B.xy(s*38,0),8,72,6,iron,0,1.25f);
   beam(B.xy(-34,s*30),B.xy(34,-s*30),9,4,dark);
   beam(B.xy(-34,s*30).up(4),B.xy(34,-s*30).up(4),4,1,rim);
 }
 disc(B.up(4),33,2,iron,12);
 ring(B.up(6),32,26,1,dark);
 disc(B.up(6),25,1,ink,18);
 for(int j=0;j<6;j++)beam(B.up(7),B.up(7)+ang(j*T/6,30),1.8f,.55f,rim,.3f);
 // Nineteen couriers leave the magazine in a queue. The front row lands
 // first. The same six-sided bodies become the core and its honeycomb.
 int id=0;
 for(int col=-2;col<=2;col++){
   int rows=5-abs(col);
   for(int j=0;j<rows;j++){
     ++id;
     owner=tag+id;
     f yy=((rows-1)*.5f-j)*14.06f;
     V seat=B.xy(col*12.18f,yy).up(7.6f);
     f order=(28.12f-yy)/56.24f;
     f delay=.115f*order+.005f*(col+2);
     f march=S(.108f+delay,.407f+delay,a);
     f fold=S(.372f+delay,.444f+delay,a);
     V from=station(laneX(lane)+col*13.8f,130-5*j,153);
     V p=mix(from,seat,march);
     p.x+=sin(T*(march*1.5f+id*.17f))*2.45f*sin(PI*march);
     p.z+=4*sin(PI*march);
     f light=power*(.074f+.072f*sin(T*(a*7+.1f*id)));
     V shell=abs(yy)+abs(col)*11<17?sky:blue;
     if(col==0 && !j)shell=badge;
     if(lane==1 && col!=0 && abs(yy)>10)shell=odd?brass:navy;
     if(lane==2 && (id%3)==0)shell=badge;
     if(!col && j==2){shell=mix(badge,mint,power);light=power*(.72f+beat*.4f);}
     bug(p,PI*.5f*(1-fold),7.88f,fold,id*3.1f,shell,light);
   }
 }
 // The printer on serial n-1 feeds the circumferential coils on serial n.
 // Geometry is deposited only along the swept arc, up to the tool position.
 owner=tag+20;
 f w=wind(a);
 for(int s:{-1,1}){
   auto windArc=[&](f outer,f inner,f z,f h,V color,f start,f stop,f emission=0.f){
     f end=min(stop,w);
     if(end-start<.00005f)return;
     // Keep a fixed angular tessellation at the already-printed end.
     int m=48;
     for(int k=0;k<m;k++){
       f lo=max(start,k/f(m)),hi=min(end,(k+1)/f(m));
       if(hi<=lo)continue;
       f angle=PI*.5f-PI*s*(s>0?hi:lo);
       ring(P.up(z),outer,inner,h,color,1,angle,(hi-lo)*PI,emission,.25f);
     }
   };
   windArc(R+4.4f,R-4.1f,7,5,dark,0,1);
   windArc(R+3.1f,R+.4f,12,2,brass,0,1);
   windArc(R-.45f,R-2.55f,12,2,mix(iron,mint,power),0,1,power*(.21f+.27f*beat));
   int segments=4+lane*2;
   for(int k=0;k<segments;k++){
     f v=k/f(segments);
     windArc(R+4.85f,R-.12f,14,2.7f,(k&1)?white:badge,v,v+.55f/segments);
   }
 }
 // Spin the printed commutator only after both half-rings have met.
 if(w>0){
   f start=max(0.f,a-.735f);
   f rot=start*PI*(odd?1:-1)*S(0,.1f,start);
   f span=PI*w;
   for(int s:{-1,1})for(int j=0;j<3;j++){
     f angle=PI*j/3,len=min(PI*.2f,span-angle);if(len<=0)continue;
     ring(P.up(14),R-2.7f,R-5.3f,1.8f,white,12,PI*.5f+rot+(s>0?angle:-angle-len),len,.28f*power);
   }
 }
 // The center line winds a copper alternator. The right line deposits
 // six ceramic shields. The trailing edge of the nozzle bounds every pass.
 if(lane!=0 && w>0){
   int count=(lane==1?10:4);
   f rot=max(0.f,a-.735f)*PI*(odd?1:-1)*S(.735f,.835f,a);
   for(int s:{-1,1})for(int j=0;j<count;j++){
     f start=(j+.26f)/count;
     f laid=S(start,start+.51f/count,w);
     if(laid<=0)continue;
     f r=R-3;
     f a0=PI*.5f-s*PI*(start+.24f/count)+rot;
     f depth=laid*(lane==1?12:15);
     V v=P.up(17)+ang(a0,r);
     beam(v,v-ang(a0,depth),lane==1?6.8f:14.f,3,dark);
     beam(v.up(3),v.up(3)-ang(a0,depth),lane==1?5.3f:12.f,2,lane==1?brass:white);
     beam(v.up(5),v.up(5)-ang(a0,depth*.84f),lane==1?2:6,1,lane==1?hot:badge,.4f,.22f*power);
   }
 }
 // The new frame's bottom rail latches onto the previous frame. These
 // sliding links span the depth step and keep it live until the old clamps
 // take the load. Their collars and cables ride with the new crossbeam.
 for(int s:{-1,1}){
   owner=tag+27+(s>0);
   V root=B.xy(31*s,36).up(15);
   f engage=pulse(.57f,.755f,1.655f,1.80f,a);
   V socket=bed(lane,a+1).xy(36*s,-34).up(13);
   V end=mix(root,socket,engage);
   V mid=mix(root,end,.5f).xy(s*14*engage,0);
   for(auto [p,q]:{pair{root,mid},pair{mid,end}}){
     beam(p,q,10,5,ink);
     beam(p.up(5),q.up(5),7.2f,2,iron);
     beam(p.up(7),q.up(7),3.2f,.8f,sky,.4f,.35f);
   }
   beam(root,end,5,4,rim);
   disc(mid.up(8),4.6f,2.6f,iron,8);
   disc(mid.up(10.6f),2.7f,1,arc,8,.35f,0,.57f*engage);
   disc(end.up(5),6.2f,4,badge,8);
   nut(end.up(9),2.6f);
   axle(root.up(7),6.4f,engage*PI,badge);
   f u=fract(t*2);
   spark((u<.5f?mix(end,mid,2*u):mix(mid,root,u*2-1)).up(8),2.3f*engage*sin(PI*u),arc,.93f);
 }
 // Each tool passes through two roles. It seats the next reactor, then
 // clamps its own cover in place before the return stroke.
 for(int s:{-1,1}){
   owner=tag+21+(s>0);
   V side=armStock(lane,a,s);
   V root=side.xy(0,14).up(11);
   box(side,24,80,7,dark,0,1.45f,0,6);
   box(side.up(7),18,72,4,iron,0,1.4f,0,4);
   for(int j:{-1,1}){
     V pin=side.xy(0,j*32).up(11);
     box(pin,22,12,5,badge,0,1,0,2);
     nut(pin.up(5),2.3f);
   }
   for(int k=-2;k<=2;k++)
     box(side.up(11).xy(7*s,9*k),2.4,6,1,white,0,.45f,.13f);
   // Line pays out from this side's drum, and stays fastened to the hub.
   f wire=S(1.03f,1.38f,a);
   V spool=side.xy(0,26).up(13);
   axle(spool,7,s*wire*PI,brass);
   V plug=P.xy(s*(R*.67f),R*.67f).up(17);
   V tip=mix(spool.up(5),plug,wire);
   beam(spool.up(5),tip,5,2.3f,ink);
   beam(spool.up(7.3f),tip.up(2.3f),2.5f,.8f,arc,.4f,.52f*wire);
   disc(tip.up(2.8f),3.5f,1.7f,brass,6,.45);
   // The clamp grips the moving end rail. Five nested bars and the
   // two diagonal stays telescope out of the side magazine with it.
   owner=tag+23+(s>0);
   f coverSlide=S(2.2f,2.65f,a);
   V rail=side.xy(-s*(8+29*coverSlide),0).up(25);
   for(int j=-2;j<=2;j++){

     V e=rail.xy(0,11*j);
     // A telescopic crossbar emerges from its socket as the tool pulls.
     V backing=side.xy(-s*3,11*j).up(25);
     V far=e.xy(-s*4,0);
     beam(backing,far,7.5f,3,dark);
     beam(backing.up(3),far.up(3),5.2f,2,(j==0)?badge:rim);

   }
   box(rail.up(5),7,57,3,iron,0,1,0,2);
   for(int j:{-1,1})nut(rail.up(8).xy(0,23*j),2.6f);
   // Extra diagonal struts are extended across the grille by the rack.
   for(int j:{-1,1}){
     V f0=side.xy(-s*4,j*22).up(33);
     V foot=mix(f0,rail.up(8),S(2.34f,2.74f,a));
     beam(f0,foot,4,2.6f,iron);
     beam(f0.up(2.6f),foot.up(2.6f),2,.5f,white,.4);
     disc(foot.up(3.1f),3,2,badge,8);
   }
   owner=tag+25+(s>0);
   V head=tool(lane,a,s);
   f reach=pulse(.902f,1.083f,1.735f,1.939f,a);
   V elbow=mix(side.xy(9*s,-29).up(17),
               mix(root,head,.47f).xy(s*(10+7*sin(PI*wind(a-1))),-15).up(8),reach);
   V wrist=head.up(9);
   // Nested actuators: base cylinder and sliding silver piston.
   auto piston=[&](V a,V b,f w,V paint){
     V m=mix(a,b,.65f);
     beam(a,b,w*.83f,6,dark);
     beam(a.up(6),b.up(6),w*.63f,2,rim);
     beam(a,m,w,8,paint,1.25f);
     beam(a.up(8),m.up(8),w*.42f,1.1f,badgeLow);
     beam(mix(a,m,.85f).up(8),m.up(8),w*.92f,1.4f,white);
   };
   piston(root.up(14),elbow.up(10),13,yellow);
   piston(elbow.up(14),wrist.up(2),10.8f,white);
   axle(root.up(20),11,s*(a*PI),badge);
   axle(elbow.up(21),8.65f,s*(a*PI),yellow);
   disc(head,3.8,11,brass,8);
   disc(wrist.up(2),7.1,7,ink,8,1);
   disc(wrist.up(9),5.4,2.4,white,8,.6);
   disc(wrist.up(11.4),3.25,1.55,arc,8,.4,0,.3f+reach*.7f);
   // Feedstock follows the articulated arm into the nozzle. Lit grains
   // settle in the coil at the point where the new geometry is printed.
   f deposit=pulse(1.385f,1.43f,1.73f,1.76f,a);
   if(deposit>0){
     for(int j=0;j<23;j++){
       f u=fract(t*1.5f+j/23.f);
       V path=u<.5f?mix(root.up(31),elbow.up(31),2*u):
                      mix(elbow.up(31),wrist.up(19),2*u-1);
       spark(path,.86f*deposit,hot,.8f);
     }
     spark(head.up(4),6.6f*deposit,mint,2.5f);
     for(int j=0;j<32;j++){
       f u=fract(t*3.f+rnd(j+299));
       V q=head.up(14+10*u)+ang(T*rnd(2*j+11),u*(9+11*rnd(j)));
       spark(q,1.38f*sin(PI*u)*deposit,j%3?hot:mint,1.5f);
     }
   }
 }
}
