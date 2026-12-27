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
    float cart=bar(x-fract(uTime*.125)*aspect.x,.032,aa)*bar(y,.034,aa);
    color=mix(color,amber*(.48+.5*bar(y,.023,aa)),cart);
    return max(cart,max(web,m));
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
        if(hit.x<1.) color=wall(hit,aa);
        else if(layers){
            // A completed steel course. Freeze a different orientation and size
            // under the moving level. Tint it to keep the depth cue visible.
            vec2 older=(back-.5)*aspect*scale;
            vec4 raw=foundryFrame(76.,vec2(-older.y,older.x)*1.27+.5,min(2.,lod+.35));
            float gray=dot(raw.rgb,vec3(.27,.58,.15));
            color=vec3(.08,.122,.18)*(1.-raw.a)+gray*vec3(.49,.60,.69);
            color*=.54+.46*smoothstep(inset,inset+.08,edge(back));
        }
        // The near assembly course occludes both the older deck and far walls.
        float level=layers?.73:1.;
        if(hit.x>=level){
            vec2 plane=p+ray*level;
            vec2 tile=(plane-.5)*aspect*scale+.5;
            vec2 cell=mod(floor(tile),4.);
            float phase=mod(cell.x+2.*cell.y+floor(cell.y*.5),4.);
            vec2 frames=mod(foundryStep.xy+36.*phase,144.);
            vec4 pin=foundryFrame(frames.x,tile,lod);
            if(foundryStep.z>0.) pin=mix(pin,foundryFrame(frames.y,tile,lod),foundryStep.z);
            float ao=smoothstep(inset,inset+.111,edge(plane));
            pin.rgb*=mix(vec3(.33,.41,.55),vec3(.95,.97,1.),ao);
            if(layers){
                float fill=foundryCoverage(plane,uConstruction);
                pin*=fill;
                color=pin.rgb+color*(1.-pin.a)+led*(fill*(1.-fill)*.23);
            } else color=pin.rgb+vec3(.09,.12,.17)*(1.-pin.a);
            color*=1.-.34*bridge(plane-vec2(.014,.045),.009,girder);
        }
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
