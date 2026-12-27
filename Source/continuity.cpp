// Build beside foundry.cpp with g++ -O2 -std=gnu++17 -fopenmp continuity.cpp -o check
// Use unwrapped time so the CLI's wrapping cannot conceal a broken handoff.
#define FOUNDRY_AUDIT
#include "foundry.cpp"
#include <cassert>

// Serial parity selects IDs 1..38 or 65..102. The last ID is the temporary
// conductor and perimeter assembly, which covers worker 19 while clamped.
struct Plate {
 array<int,39> pixels{};
 int area=0,workers=0;
 f left=L,right=0,top=L,bottom=0;
 Plate(const Stage& g,int serial){
   const int offset=64*(serial&1);
   for(int y=0;y<g.n;y++)for(int x=0;x<g.n;x++){
     const auto& p=g.g[y*g.n+x];
     const int id=p.part-offset;
     if(id<1||id>38)continue;
     if(!pixels[id]++ && id<=37)workers++;
     area++;
     // Project the visible samples back onto the workshop axes.
     f u=(x+.5f)/g.scale+cam.x*p.z,v=(y+.5f)/g.scale+cam.y*p.z;
     left=min(left,u);right=max(right,u);
     top=min(top,v);bottom=max(bottom,v);
   }
 }
 void intact(f age) const{
   // Measurements at 640 samples. The worker field spans approximately
   // 110 x 120 units before the frame extends and the workers spread out.
   V center=cargoCenter(age);
   assert(area>9000 && right-left>104 && bottom-top>104);
   assert(abs((right+left)*.5f-center.x)<5 && abs((bottom+top)*.5f-center.y)<5);
   for(int id=1;id<=37;id++)if(id!=19)assert(pixels[id]>10);
   assert(pixels[19]>10 || pixels[38]>1000);
 }
};

static void compare(const Stage& x,const Stage& y,bool nextLap){
 int wrong=0,paint=0;
 for(size_t i=0;i<x.g.size();i++){
   const Pixel &a=x.g[i],&b=y.g[i];
   if(!a.part&&!b.part)continue;
   int expected=a.part;
   if(nextLap && expected)expected=1+((expected-1)^64);
   if(expected!=b.part)wrong++;
   if(abs(a.z-b.z)>.15f || (a.col-b.col).len()>5.f)paint++;
 }
 // Allow minor subpixel edge changes from single-precision time.
 assert(wrong*1000<int(x.g.size()));
 assert(paint*1000<int(x.g.size())*2);
}

int main(){
 // The first worker is already modeled just after age .018, beneath
 // its magazine. The last group must clear the collar before age 1.46.
 for(f age:{.0183f,.020f,1.437f,1.444f,1.4599f}){
   Stage g(1280,8*age);
   g.base();g.foundry();
   assert(Plate(g,0).area==0);
   assert(Plate(g,1).workers>=36); // The other batch is still in view.
 }
 puts("Intake and outlet fully covered at bake resolution.");
 for(f age:{.353f,.48f,.5f,.55f,.59f,.63f,.69f,.75f,.84f,.95f,1.f,1.2f,1.298f}){
   Stage g(640,8*age);
   g.foundry();
   Plate p(g,0);
   p.intact(age);
   if(age==.353f || age==1.298f)assert(p.workers==37);
   if(age==1.298f){
     Plate next(g,1);
     assert(next.workers==37 && next.right<250 && p.left>350);
   }
 }
 puts("37-worker plate retains its footprint in flight and after seating. Both batches coexist.");
 // The previous load remains the receiver's working floor. Its visible
 // owners must remain identical through the actual handoff at t = 8 s.
 Stage before(640,8.f-.0001f),after(640,8.f+.0001f);
 before.foundry();after.foundry();
 compare(before,after,false);
 assert(Plate(before,0).workers==36 && Plate(after,0).workers==36);
 for(int i=0;i<144;i++){
   f time=i/18.f;
   Stage x(320,time),y(320,time+8);
   x.foundry();y.foundry();
   compare(x,y,true);
 }
 puts("Same visible IDs across the seam. All 144 phases match after one serial shift.");
}
