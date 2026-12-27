#version 330 core
/*FOUNDRY*/
in vec2 faceUV;
flat in float span;
flat in vec2 aspect;
flat in vec3 viewLocal;
flat in float invDiag;
out vec4 fragColor;
uniform float uTime,uTriangle,uDebug,uThreshold,uTiles;
uniform vec3 uColor;
uniform float uLayered, uConstruction;

float edge(vec2 p){
    vec2 ds=min(p,1.-p)*aspect;
    float e=min(ds.x,ds.y);
    return uTriangle>.5?min(e,(1.-p.x-p.y)*invDiag):e;
}
float bar(float x,float w,float aa){return 1.-smoothstep(w-aa,w+aa,abs(x));}
float stripe(float x){return abs(fract(x)-.5);}
const vec3 steel=vec3(.39,.46,.54),amber=vec3(1.,.61,.12),led=vec3(.26,.9,1.);

// Exact intersection with the extruded polygon. z=0 is the mouth, z=1 the floor.
void clipWall(inout vec3 hit,float dist,float approach,float along,float drift,float side){
    if(approach>1e-6){
        float z=dist/approach;
        if(z<hit.x) hit=vec3(z,along+z*drift,side);
    }
}
vec3 wall(vec3 hit,float aa){
    float z=hit.x,x=hit.y;
    float g=stripe(x*8.);
    float ribs=bar(g,.05,aa*6.);
    float flange=bar(stripe(z*3.),.11,.04);
    float seam=bar(stripe(x*34.),.15,.06);
    vec3 c=mix(vec3(.045,.068,.095),steel*.71,flange*.8+ribs*.55);
    c+=seam*flange*.115;
    c*=.47+.53*sin(clamp(z,.0,1.)*3.141593);
    float k=bar(z-.32,.032,.016);
    c+=led*k*(.36+.55*bar(stripe(x*4.-uTime*.75),.18,.03));
    c+=amber*bar(z-.79,.047,.021)*step(.57,fract(x*23.+z*1.6));
    return c*(hit.z<1.5?1.:.77);
}
vec3 casing(vec2 p,float d,float aa){
    float e=d;
    vec3 c=uColor*(.86+.25*p.x-.15*p.y);
    c+=bar(e-.005,.002,aa)*.22;
    c*=1.-.53*bar(e-.013,.003,aa);
    c+=.25*bar(e-.034,.002,aa);
    c*=1.-.6*smoothstep(.035,.044,e);
    vec2 corner=min(p,1.-p)*aspect;
    float bolt=length(corner-.023);
    c=mix(c,steel*.22,bar(bolt,.008,aa));
    c+=.61*bar(bolt,.005,aa);
    float run=abs(p.x-.5)*aspect.x;
    float tab=bar(run-.23,.08,aa)*bar(corner.y-.024,.008,aa);
    c=mix(c,mix(amber*.16,amber,smoothstep(.35,.52,fract((run+p.y)*47.))),tab);
    return c;
}
// An extra open truss above the operating level. Its shadow is offset on the floor.
float bridge(vec2 q,float aa,out vec3 color){
    float y=(q.y-.146)*aspect.y;
    float x=q.x*aspect.x;
    float rib=abs(y)-.028;
    float diag=y-.056*(2.*stripe(x*8.)-.5);
    float m=bar(rib,.006,aa);
    float web=bar(diag,.0037,aa)*bar(y,.026,aa);
    color=mix(steel*.5,steel*1.6,m);
    color+=.19*bar(rib+.003,.0015,aa);
    color=mix(color,amber,bar(stripe(x*8.),.08,.04)*m);
    float loc=fract(uTime*.125);
    float cart=bar(x-loc*aspect.x,.032,aa)*bar(y,.034,aa);
    // The limit at the right edge matches entry from the left.
    cart=max(cart,bar(x-(loc-1.)*aspect.x,.032,aa)*bar(y,.034,aa));
    cart=max(cart,bar(x-(loc+1.)*aspect.x,.032,aa)*bar(y,.034,aa));
    color=mix(color,amber*(.48+.5*bar(y,.023,aa)),cart);
    return max(cart,max(web,m));
}
// Explicit LOD keeps atlas sampling independent of ray and side-wall branches.
vec4 machine(vec2 uv,float offset,float lod){
    vec2 cell=mod(floor(uv),4.);
    float phase=mod(cell.x+2.*cell.y+floor(cell.y*.5),4.);
    vec2 pair=mod(foundryStep.xy+offset+36.*phase,144.);
    vec4 tint=foundryFrame(pair.x,uv,lod);
    if(foundryStep.z>0.)tint=mix(tint,foundryFrame(pair.y,uv,lod),foundryStep.z);
    return tint;
}
// Steel doors and diagonal webs follow the return carriage. The work bays
// are open in the middle so the older equipment remains visible and moving.
vec3 enclosure(vec3 base,vec2 uv,float age,float retire,float aa){
    float close=smoothstep(retire-.018,retire+.155,age);
    // Do not take the covers away early. They retract under the incoming jaw.
    close+=1.-smoothstep(.010,.036,age);
    if(close<=0.)return base;
    vec2 cell=fract(uv*vec2(6.,7.));
    float a=clamp(aa*6.,.004,.088);
    float jy=min(cell.y,1.-cell.y),jx=min(cell.x,1.-cell.x);
    float post=bar(jx,.035,a)*smoothstep(.0,.21,close);
    float rail=bar(jy,.047,a)*smoothstep(.0,.21,close);
    float diag=abs(cell.y-.5)-(.5-abs(cell.x-.5));
    float gusset=bar(diag,.036,a)*smoothstep(.12,.32,close);
    float reach=1.-smoothstep(close-.03,close+.03,cell.x);
    float steelBar=max(max(rail,post),gusset)*reach;
    // Each pair of shutters is pushed out from its frame, leaving a slit.
    float travel=.21*smoothstep(.22,.96,close);
    float door=1.-smoothstep(travel-a,travel+a,jy);
    float bevel=bar(jy-travel,.014,a);
    float rivet=1.-smoothstep(.024,.043+a,length(vec2(jx-.073,jy-.077)));
    vec3 sheet=mix(vec3(.113,.17,.221),steel,.24+.19*cell.x);
    sheet+=vec3(.08,.095,.102)*bar(jy-.135,.013,a);
    sheet+=bevel*.23+rivet*.26;
    float seam=bar(jx,.014,a);
    sheet*=1.-seam*.63;
    base=mix(base,sheet,door*smoothstep(.18,.36,close));
    vec3 beamColor=mix(steel*.62,steel*1.35,bar(jy,.016,a)+bar(jx,.013,a));
    base=mix(base,beamColor,steelBar);
    float indicator=bar(jy-.1,.017,a)*bar(cell.x-.76,.079,a)*door;
    base+=indicator*led*(.48+.38*sin(6.283185*(foundryCycle()*4.+floor(uv.x*6.)*.37)));
    return base;
}
// Each traveling edge is a physical service rail with segmented amber weld
// heads or cyan return clamps. The same rail can straddle the cycle seam.
vec3 carriage(vec3 base,float dist,float along,vec3 signal,float aa,float dir){
    float w=abs(dist);
    if(w>.037)return base;
    float cycle=foundryCycle();
    float station=fract(along*6.+dir*cycle*2.);
    float h=abs(station-.5);
    float pod=bar(h,.14,.012+aa*4.);
    float mask=bar(w,.010+.010*pod,aa);
    base*=1.-.40*bar(dist-.006,.015,aa*2.);
    vec3 metal=mix(steel*.33,steel*1.46,bar(w-.007,.0019,aa));
    metal+=signal*bar(w,.0019,aa)*(.36+.52*bar(stripe(along*16.-cycle*4.),.28,.045));
    vec3 trolley=mix(steel*.29,signal*.92,bar(h,.111,.008)*bar(w,.015,aa));
    trolley=mix(trolley,steel*.17,bar(h,.079,.005)*bar(w,.010,aa));
    trolley+=signal*bar(h,.032,.01)*bar(w,.004,aa);
    metal=mix(metal,trolley,pod);
    base=mix(base,metal,mask);
    float bit=bar(h,.026,.008)*bar(dist-.016*dir,.006,aa);
    // Short, periodic weld flashes stay attached to the assembly tips.
    float flash=dir>0.?pow(max(0.,cos(6.283185*(cycle*16.+along*3.))),6.):0.;
    float glow=bar(h,.088,.025)*bar(dist-.016*dir,.014,aa*2.);
    return base+bit*signal*1.4+vec3(1.,.89,.59)*flash*(.5*glow+bit);
}

void main(){
    vec2 p=faceUV;
    if(uTriangle>.5 && p.x+p.y>1.) discard;
    float threshold=max(1.,uThreshold);
    float open=smoothstep(threshold,threshold*1.26,span);
    if(uDebug>.5){fragColor=vec4(1.-open,open,0.,1.);return;}
    // No texture lookups or interior shading below the face threshold.
    if(open<=0.){fragColor=vec4(uColor,1.);return;}
    float aa=clamp(.65/max(span,1.),.0004,.007);
    float d=edge(p);
    const float inset=.045;
    vec3 color=casing(p,d,aa);
    if(d>inset){
        vec2 ray=(p-viewLocal.xy)*viewLocal.z;
        vec2 back=p+ray;
        vec3 hit=vec3(1.,0.,0.);
        clipWall(hit,p.x-inset/aspect.x,-ray.x,p.y*aspect.y,ray.y*aspect.y,0.);
        clipWall(hit,1.-p.x-inset/aspect.x,ray.x,p.y*aspect.y,ray.y*aspect.y,1.);
        clipWall(hit,p.y-inset/aspect.y,-ray.y,p.x*aspect.x,ray.x*aspect.x,2.);
        clipWall(hit,1.-p.y-inset/aspect.y,ray.y,p.x*aspect.x,ray.x*aspect.x,3.);
        if(uTriangle>.5)clipWall(hit,1.-p.x-p.y-inset/invDiag,ray.x+ray.y,
            p.x*aspect.x,ray.x*aspect.x,4.);
        vec3 girder;
        float scale=max(uTiles,.25);
        float lod=clamp(log2(320.*scale*(1.+viewLocal.z)/max(span,1.)),0.,2.);
        bool layers=uLayered>.5;
        float gain=smoothstep(.0,.07,uConstruction);
        float spacing=foundrySpacing(uConstruction);
        // Keep the wave in a single, continuous surface coordinate system.
        vec2 surface=p+ray*.65;
        float age=foundryAge(surface);
        float sink=smoothstep(spacing,spacing+.12,age)*(1.-smoothstep(.75,.94,age));
        float incoming=1.-smoothstep(0.,.08,age);
        float level=layers?.57+.26*sink+.084*incoming:1.;
        if(hit.x<1.) color=wall(hit,aa);
        else if(layers){
            vec2 older=(back-.5)*aspect*scale;
            vec2 oldUV=vec2(older.y,-older.x)+.5;
            // Keep the old belts, reactors, and ant lanes running at depth.
            vec4 raw=machine(oldUV,72.,min(2.,lod+.15));
            float gray=dot(raw.rgb,vec3(.27,.58,.15));
            color=vec3(.065,.106,.157)*(1.-raw.a)+mix(gray*vec3(.66,.79,.92),raw.rgb,.63)*.76;
            color*=.54+.46*smoothstep(inset,inset+.08,edge(back));
        }
        if(hit.x>=level){
            vec2 plane=p+ray*level;
            vec2 tile=(plane-.5)*aspect*scale+.5;
            if(layers)tile-=vec2(.016,.038)*sink;
            vec4 pin=machine(tile,0.,lod);
            float ao=smoothstep(inset,inset+.111,edge(plane));
            pin.rgb*=mix(vec3(.33,.41,.55),vec3(.95,.97,1.),ao);
            if(layers){
                pin*=foundryCoverage(surface,uConstruction);
                pin.rgb*=1.-.40*sink;
                color=pin.rgb+color*(1.-pin.a);
            } else color=pin.rgb+vec3(.09,.12,.17)*(1.-pin.a);
        }
        if(layers && hit.x>.505 && gain>0.){
            vec2 deck=(p+ray*.505-.5)*aspect*scale+.5;
            float along=deck.y;
            vec3 fixedDeck=enclosure(color,deck,age,spacing,aa*scale);
            float weld=(fract(age-.021+.5)-.5);
            float seal=age-spacing-.065;
            vec3 surfaceColor=carriage(fixedDeck,weld,along,amber,aa,1.);
            surfaceColor=carriage(surfaceColor,seal,along,led,aa,-1.);
            color=mix(color,surfaceColor,gain);
        }
        if(hit.x>.41)color*=1.-.32*bridge(p+ray*.59-vec2(.014,.045),.009,girder);
        if(hit.x>.34){
            float opacity=bridge(p+.34*ray,aa,girder);
            color=mix(color,girder,opacity*smoothstep(115.,175.,span));
        }
        // The narrow strip of light is mounted on the lip, in front of both layers.
        color+=led*.53*bar(d-inset-.003,.0014,aa);
        color*=.81+.19*smoothstep(inset,inset+.022,d);
    }
    fragColor=vec4(mix(uColor,color,open),1.);
}
