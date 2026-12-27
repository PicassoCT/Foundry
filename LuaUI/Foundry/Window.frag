#version 330 core
flat in float panelVariant;
#define FOUNDRY_VARIANT panelVariant
/*FOUNDRY*/
in vec2 faceUV;
flat in float span;
flat in vec2 aspect;
flat in vec3 viewLocal;
flat in float invDiag;
out vec4 fragColor;
uniform float uTime,uTriangle,uDebug,uThreshold,uTiles;
uniform vec3 uColor;
uniform float uLayered, uConstruction, uWaveSeconds, uDetailedTriangle;

float edge(vec2 p){
    vec2 ds=min(p,1.-p)*aspect;
    float e=min(ds.x,ds.y);
    return uTriangle>.5?min(e,(1.-p.x-p.y)*invDiag):e;
}
float bar(float x,float w,float aa){return 1.-smoothstep(w-aa,w+aa,abs(x));}
float stripe(float x){return abs(fract(x)-.5);}
float progress(){return clamp(uConstruction,0.,1.);}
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
    c+=led*k*(.42+.58*progress())*(.36+.55*bar(stripe(x*4.-uTime*.75),.18,.03));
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
    // A flush progress indicator stays on the lip, clear of the machinery.
    float g=(p.x-.5)*aspect.x/.25+.5;
    float bezel=bar(g-.5,.52,aa*4.)*bar(p.y*aspect.y-.023,.008,aa);
    float slots=bar(stripe(g*12.),.36,clamp(aa*48.,.018,.3));
    float fill=clamp(12.*progress()-floor(12.*g),0.,1.);
    vec3 meter=mix(vec3(.032,.059,.084),led,.095+fill*.8);
    c=mix(c,vec3(.043,.062,.088),bezel);
    c+=meter*slots*bar(g-.5,.5,aa*4.)*bar(p.y*aspect.y-.023,.004,aa);
    return c;
}

// Fixed steel bed visible through transparent gaps. This plane has its own
// parallax and does not contain another copy of the active machinery.
vec3 bed(vec2 p,float aa){
    vec2 q=(p-.5)*aspect;
    vec2 plate=abs(fract(q*4.+.5)-.5)*.25;
    float seam=max(plate.x,plate.y);
    float joint=bar(seam-.125,.0028,aa);
    float lip=bar(seam-.119,.0014,aa);
    float bolt=length(plate-.105);
    vec3 c=mix(vec3(.165,.226,.287),steel*.72,.45+.37*p.x-.24*p.y);
    c*=1.-.56*joint-.44*bar(bolt,.0057,aa);
    c+=.072*lip+.13*bar(bolt,.0031,aa);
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
    float loc=foundryCycle();
    float cart=bar(x-loc*aspect.x,.032,aa)*bar(y,.034,aa);
    // The limit at the right edge matches entry from the left.
    cart=max(cart,bar(x-(loc-1.)*aspect.x,.032,aa)*bar(y,.034,aa));
    cart=max(cart,bar(x-(loc+1.)*aspect.x,.032,aa)*bar(y,.034,aa));
    color=mix(color,amber*(.48+.5*bar(y,.023,aa)),cart);
    return max(cart,max(web,m));
}
// No texture samples or interior ray tests on small faces and isolated
// triangles. Below the limit for resolving even a single rivet use paint.
vec3 closedPanel(vec2 p,float d,float aa) {
    if(span<6.)return uColor;
    float detail=smoothstep(6.,26.,span);
    vec2 grid=vec2(1.,1.73205081);
    vec2 uv=(p-.5)*aspect*8.;
    vec2 a=uv-grid*floor(uv/grid+.5);
    vec2 b=uv-grid*(floor(uv/grid)+.5);
    vec2 q=dot(a,a)<dot(b,b)?a:b;
    vec2 cell=uv-q;
    float hex=fnHex(q);
    float w=clamp(aa*8.,.008,.18);
    float shine=.90-.31*q.y-.15*q.x;
    float bevel=fnBar(hex-.416,.026,w);
    float rim=fnBar(hex-.357,.014,w);
    float stud=fnBar(length(q),.062,w);
    float core=fnBar(length(q),.027,w);
    float phase=fract(foundryCycle()+.111*cell.x-.05*cell.y);
    float warm=smoothstep(.04,.18,phase)*(1.-smoothstep(.18,.4,phase));
    vec3 plate=uColor*shine+bevel*.18-rim*.065+stud*.16-core*.26;
    plate+=mix(fnIce*.034,fnGold*.28,warm)*(.26+bevel+.51*stud);
    plate=mix(fnDark,plate,1.-smoothstep(.448-w,.448+w,hex));
    vec3 frame=uColor*(.68+bar(d-.018,.004,aa)*.83);
    frame+=fnIce*.42*bar(d-.032,.002,aa);
    plate=mix(frame,plate,smoothstep(.038-aa,.038+aa,d));
    return mix(uColor,plate,detail);
}

void main(){
    vec2 p=faceUV;
    if(uTriangle>.5 && p.x+p.y>1.) discard;
    float threshold=max(1.,uThreshold);
    float open=(uTriangle>.5 && uDetailedTriangle<.5)?0.:
               smoothstep(threshold,threshold*1.26,span);
    if(uDebug>.5){fragColor=vec4(1.-open,open,0.,1.);return;}
    float aa=clamp(.65/max(span,1.),.0004,.007);
    float d=edge(p);
    vec3 shell=uColor;
    if(open<1.)shell=closedPanel(p,d,aa);
    if(open<=0.){fragColor=vec4(shell,1.);return;}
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
        // A ray can meet the wall before reaching the active plane.
        // Through a gap, continue that same ray to the wall or the steel bed.
        bool layered=uLayered>.5;
        // The amber head presents a new course at the front. Under the
        // cyan head its depth increases continuously. The old course stays
        // at depth until the next incoming spar crosses that point.
        float spacing=foundrySpacing(uWaveSeconds);
        float age=foundryAge(p);
        float sink=layered?foundrySink(age,spacing):0.;
        float level=layered?mix(.42,.89,sink):1.;
        vec2 scaffold=(p+.295*ray-.5)*aspect+.5;
        if(hit.x<level){
            color=wall(hit,aa);
        } else {
            vec2 plane=p+ray*level;
            float scale=max(uTiles,.25)/(1.-2.*inset);
            vec2 tile=fnLayout((plane-.5)*aspect*scale+.5-foundryDrop(sink));
            float lod=clamp(log2(foundrySize*scale*(1.+level*viewLocal.z)/max(span,1.)),0.,2.);
            // A single frame pair contains incoming stock and older assemblies.
            vec4 pin=foundrySampleLod(tile,foundryStaggeredFrames(tile),lod);
            float ao=smoothstep(inset,inset+.092,edge(plane));
            pin.rgb*=foundryLight(sink)*mix(vec3(.38,.47,.59),vec3(.994,.997,1.),ao);
            if(layered){
                float seat=foundrySeat(age,p);
                pin=foundryInstall(pin,seat,aa);
                // At a cutout the ray can still hit last cycle's deck.
                // Its transform and frame equal the cyan head's final pose.
                if(pin.a<1. && sink<1. && hit.x>=.89){
                    vec2 prior=p+.89*ray;
                    vec2 uv=fnLayout((prior-.5)*aspect*scale+.5-foundryDrop(1.));
                    vec4 old=foundrySampleLod(uv,foundryStaggeredFrames(uv),lod);
                    float occ=smoothstep(inset,inset+.092,edge(prior));
                    old.rgb*=mix(vec3(.38,.47,.59),vec3(.994,.997,1.),occ);
                    pin+=foundryBacking(old,p,scaffold,age,spacing,sink,seat,aa)*(1.-pin.a);
                }
            }
            color=pin.rgb;
            if(pin.a<1.){
                vec3 under=vec3(.09,.12,.17);
                if(layered) under=hit.x<1.?wall(hit,aa):bed(back,aa)*(.52+.48*ao);
                color+=under*(1.-pin.a);
            }
        }
        // Project independent, near-field stays onto the working deck.
        if(layered && hit.x>.295){
            color=foundryFronts(vec4(color,1.),p,scaffold,age,spacing,aa).rgb;
        }
        if(layered && hit.x>.25){
            vec3 girder;
            color*=1.-.32*bridge(p+ray*.59-vec2(.014,.045),.009,girder);
            float opacity=bridge(p+.25*ray,aa,girder);
            color=mix(color,girder,opacity*smoothstep(115.,175.,span));
        }
        // The narrow strip of light is mounted on the lip.
        color+=led*.53*bar(d-inset-.003,.0014,aa);
        color*=.81+.19*smoothstep(inset,inset+.022,d);
    }
    fragColor=vec4(mix(shell,color,open),1.);
}
