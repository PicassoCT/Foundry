// Build beside foundry.cpp with g++ -O2 -std=gnu++17 -fopenmp continuity.cpp -o check
// Test unwrapped time. This bypasses the production CLI's frame-index modulo.
#define FOUNDRY_AUDIT
#include "foundry.cpp"
#include <cassert>

static int visible(const Stage& g) {
 int count=0;
 for(auto& px:g.g) count+=px.part!=0;
 return count;
}
static void compare(const Stage& x,const Stage& y,int shift){
 // Rasterization may put a point on opposite sides of a triangle boundary
 // after tiny float changes. Reject any substantial ownership or pose jump.
 int wrong=0,paint=0;
 for(size_t i=0;i<x.g.size();i++){
   auto& a=x.g[i]; auto& b=y.g[i];
   int expected=a.part;
   if(expected && shift)expected=1+((expected-1)^64);
   if(expected!=b.part)wrong++;
   if(expected||b.part){
     if(abs(a.z-b.z)>.15f || (a.col-b.col).len()>5.f)paint++;
   }
 }
 assert(wrong*1000 < int(x.g.size()));
 assert(paint*1000 < int(x.g.size())*2);
}
int main(){
 for(int lane=0;lane<3;lane++)for(int serial:{0,1}){
   auto timeAt=[&](f age){return 4*(age+serial-.54f+lane/3.f);};
   for(f age:{0.f,.001f,2.999f,3.f}){
     // No other machine or relay may mask a bad birth/retirement.
     Stage g(1280,timeAt(age));g.base();g.services();g.machine(lane,serial,age);
     assert(!visible(g));
   }
   for(f age:{1.f,2.f}){
     constexpr f eps=.00001f;
     Stage x(640,timeAt(age-eps)),y(640,timeAt(age+eps));
     x.machine(lane,serial,age-eps); y.machine(lane,serial,age+eps);
     assert(visible(x)>4000);
     compare(x,y,0);
   }
   // The printer's head must stay on the advancing edge of the next coil.
   // In the preceding stroke both grippers must track the incoming lugs.
   for(int s:{-1,1}){
     for(int i=0;i<=100;i++){
       f grip=.084f+.251f*i/100;
       f arc=.43f+.305f*i/100;
       assert((tool(lane,1+grip,s)-lug(lane,grip,s)).len()<.002f);
       assert((tool(lane,1+arc,s)-nozzle(lane,arc,s)).len()<.002f);
     }
   }
   // All nineteen individual carriers are visible as part of the assembly
   // before the induction windings and grille obscure them.
   Stage core(640,timeAt(.56f));
   core.machine(lane,serial,.56f);
   bool seen[32]={};
   for(auto& p:core.g)if(p.part)seen[(p.part-1)%32]=true;
   for(int i=0;i<=28;i++)assert(seen[i]);
 }
 puts("All six frame types enter and leave under cover. Both handoffs preserve part IDs.");
 puts("19 carriers per core, both grippers and both print heads checked.");
 for(int i=0;i<144;i++){
   f time=i/18.f;
   Stage x(320,time),y(320,time+8);
   x.foundry();y.foundry();
   compare(x,y,2);
 }
 puts("144 unwrapped phases matched after the two-serial shift.");
}
