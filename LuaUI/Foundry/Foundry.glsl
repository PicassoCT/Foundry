// Fragment include, GLSL 1.50+. Insert after your #version and extensions.
// Input UV counts tiles, +Y down. To use +Y up, pass vec2(uv.x, -uv.y).
// Set FOUNDRY_INVERT_UPLOAD to 1 if your loader stores PNG row 0 at t=1.
#ifndef FOUNDRY_INVERT_UPLOAD
#define FOUNDRY_INVERT_UPLOAD 0
#endif

uniform sampler2D foundryAtlas;
uniform vec3 foundryStep;  // frame A, frame B, fraction toward B
const float foundrySize = 320.0;
const float foundryPad = 4.0;
const float foundryPitch = foundrySize + 2.0 * foundryPad;
const float foundryGrid = 12.0;

vec4 foundryFrame(float frame, vec2 uv, float lod) {
    vec2 cell = vec2(mod(frame, foundryGrid), floor(frame / foundryGrid));
    // Map edges to texel boundaries. Filter taps across the wrap hit the gutters.
    vec2 st = (cell * foundryPitch + foundryPad + fract(uv) * foundrySize)
            / (foundryPitch * foundryGrid);
#if FOUNDRY_INVERT_UPLOAD
    st.y = 1.0 - st.y;
#endif
    // Half-size atlas keeps identical normalized UVs and one fewer useful mip.
    float level = textureSize(foundryAtlas, 0).x == 1968 ? max(0.0, lod - 1.0) : lod;
    vec4 c = textureLod(foundryAtlas, st, level);
    return vec4(c.rgb * c.a, c.a);
}

// Explicit LOD for non-uniform control flow, e.g. after a ray/wall test.
vec4 foundrySampleLod(vec2 tileUV, vec2 frames, float lod) {
    vec4 a = foundryFrame(frames.x, tileUV, lod);
    if (foundryStep.z <= 0.0) return a;
    return mix(a, foundryFrame(frames.y, tileUV, lod), foundryStep.z);
}

// Returns PREMULTIPLIED color. For a surface shader, use
//     vec4 ink = sampleFoundry(tileUV) * buildOpacity;
//     baseRGB = ink.rgb + baseRGB * (1.0 - ink.a);
// Call in uniform control flow so screen derivatives stay valid.
vec4 foundrySampleAt(vec2 tileUV, vec2 frames) {
    // Evaluate footprint before fract(). Four px of padding leave one at mip 2.
    vec2 dx = dFdx(tileUV * foundrySize);
    vec2 dy = dFdy(tileUV * foundrySize);
    float lod = 0.5 * log2(clamp(max(dot(dx, dx), dot(dy, dy)), 1.0, 16.0));
    return foundrySampleLod(tileUV, frames, lod);
}

vec4 sampleFoundry(vec2 tileUV) {
    return foundrySampleAt(tileUV, foundryStep.xy);
}

// Keep UVs unwrapped. Each direction visits all four phases in a 4x4 block.
// The border animation has a two-second period shared by these phases.
vec2 foundryStaggeredFrames(vec2 tileUV) {
    vec2 cell = mod(floor(tileUV), 4.0);
    float phase = mod(cell.x + 2.0 * cell.y + floor(0.5 * cell.y), 4.0);
    return mod(foundryStep.xy + 36.0 * phase, 144.0);
}
vec4 sampleFoundryStaggered(vec2 tileUV) {
    return foundrySampleAt(tileUV, foundryStaggeredFrames(tileUV));
}

float foundryCycle() {
    return (foundryStep.x + foundryStep.z) / 144.;
}

// Surface coordinates stay continuous across neighboring tiles. The two
// heads straddle the loop seam, so all their distances are circular.
float foundryAge(vec2 face) {
    return fract(foundryCycle() + .23 - face.x + .18*(face.y-.5));
}
float foundrySpacing(float seconds) {
    return seconds > 0. ? clamp(seconds*.125,.32,.62) : .48;
}
float foundrySink(float age,float spacing) {
    return smoothstep(spacing-.052,spacing+.090,age);
}
vec2 foundryDrop(float sink) { return vec2(.011,.043)*sink; }

float fnBar(float d,float w,float aa) {
    return 1.-smoothstep(w-aa,w+aa,abs(d));
}
float fnBox(vec2 p,vec2 size,float cut,float aa) {
    vec2 d=abs(p)-size;
    return 1.-smoothstep(-aa,aa,max(max(d.x,d.y),d.x+d.y+cut));
}
vec4 fnOver(vec4 back,vec3 color,float coverage) {
    return mix(back,vec4(color,1.),clamp(coverage,0.,1.));
}
const vec3 fnSteel=vec3(.39,.48,.575), fnDark=vec3(.034,.064,.112);
const vec3 fnGold=vec3(1.,.565,.065), fnIce=vec3(.095,.88,1.);

// Telescoping braces and shutters sit ABOVE the recessed, still-running
// machines. Their coverage is geometric. No timing change is applied to
// either the live feed or its carriers as they pass the blue return head.
vec4 foundryShield(vec4 base,vec2 coord,float age,float spacing,float aa) {
    float lag=age-spacing;
    if(lag<-.014) return base;
    float lock=smoothstep(-.012,.013,lag);
    float travel=smoothstep(.002,.124,lag);
    vec2 pitch=vec2(5.,6.);
    vec2 g=coord*pitch;
    vec2 bay=floor(g);
    vec2 p=fract(g)-.5;
    float a=clamp(aa*5.5,.003,.085);
    vec2 e=.5-abs(p);
    // Opposed leaves slide from their housings. The center stays open.
    float y=e.y-.163*travel;
    float blade=(1.-smoothstep(-a,a,y))*lock;
    vec3 sheet=mix(vec3(.10,.158,.22),vec3(.245,.326,.398),e.y*3.+.16);
    sheet+=.13*fnBar(y+.009,.008,a);
    sheet-=.075*fnBar(y+.035,.008,a);
    sheet-=.06*fnBar(e.x-.081,.009,a);
    float vents=fnBar(p.x+.285,.09,a)*fnBar(y+.067,.017,a);
    sheet=mix(sheet,fnDark,vents);
    float power=.69+.31*sin(6.2831853*(foundryCycle()*5.-bay.x*.25-bay.y*.19));
    sheet+=fnIce*vents*power*fnBar(fract(p.x*19.)-.5,.32,a*3.);
    // Truss shadows travel across the moving deck, leaving gaps between stays.
    float diag=abs(abs(p.x)-abs(p.y))*.7071;
    float brace=fnBar(diag,.012,a)*lock;
    float shade=max(fnBar(diag,.029,a*1.6),max(fnBar(e.x,.035,a),fnBar(y,.023,a)));
    base.rgb*=1.-shade*.48*lock;
    vec3 member=fnSteel*(.67+.55*fnBar(diag,.004,a*.7));
    base=fnOver(base,member,brace);
    base=fnOver(base,sheet,blade);
    float edge=min(e.x*1.33,e.y);
    float frame=fnBar(edge,.035,a)*lock;
    vec3 steel=fnSteel*(.44+.82*fnBar(edge-.013,.012,a));
    steel*=1.-.53*fnBar(edge,.004,a*.6);
    base=fnOver(base,steel,frame);
    float gusset=1.-smoothstep(.102-a,.102+a,e.x+e.y);
    vec3 bolt=vec3(.22,.29,.36)+.18*fnBar(length(e)-.039,.014,a);
    bolt+=.21*fnBar(length(e),.017,a);
    return fnOver(base,bolt,gusset*lock);
}

// An opaque central spar hides the join between a sunk deck and the new
// sheet fed over it. Split rollers and moving weld tips ride on the spar.
vec4 foundryHead(vec4 base,float distance,float along,float aa,bool build) {
    float d=fract(distance+.5)-.5;
    if(abs(d)>.067)return base;
    float time=foundryCycle();
    vec3 code=build?fnGold:fnIce;
    float s=build?1.:-1.;
    vec2 q=vec2(d,(fract(7.*along+s*2.*time)-.5)/7.);
    float x=abs(d);
    float pod=fnBox(q,vec2(.023,.026),.008,aa);
    float shadow=fnBox(q+vec2(.006,-.007),vec2(.027,.031),.009,aa*3.);
    base.rgb*=1.-.56*max(shadow,fnBar(d+.005,.018,aa*4.));
    float track=fnBar(x,.0125,aa);
    vec3 rail=mix(fnDark,fnSteel*1.55,fnBar(x-.009,.00175,aa));
    rail+=code*(.85*fnBar(x-.005,.0013,aa)+.26*fnBar(x,.0016,aa));
    float runner=fnBar(fract(27.*along+s*5.*time)-.5,.27,aa*12.);
    rail+=code*runner*fnBar(d,.0016,aa);
    base=fnOver(base,rail,track);
    float cap=fnBox(q,vec2(.020,.023),.007,aa);
    float face=fnBox(q,vec2(.0155,.017),.006,aa);
    vec3 paint=mix(fnDark,code*(.88-6.*q.y),cap);
    paint=mix(paint,fnSteel*.37,face);
    paint+=fnSteel*.57*fnBar(abs(q.x)-.011,.0014,aa)*face;
    float bolt=length(q*vec2(1.,.95));
    paint+=fnSteel*.75*fnBar(bolt-.007,.0015,aa);
    paint+=code*fnBar(bolt,.0046,aa);
    base=fnOver(base,paint,pod);
    // The pair of shoes on each trolley contacts the material on the
    // trailing side. All sparks originate at those shoes.
    vec2 tip=vec2(q.x-.024,abs(q.y)-.013);
    base=fnOver(base,fnSteel*1.29,fnBox(tip,vec2(.005,.0045),.002,aa));
    tip.x-=.004;
    float flash=build?pow(max(0.,cos(6.2831853*(time*16.+along*3.))),5.):.2;
    vec3 light=mix(code,vec3(1.,.95,.77),build?.71:.21);
    base=fnOver(base,light*1.22,fnBar(length(tip),.003,aa));
    base.rgb+=base.a*code*(.23+flash*.72)*exp(-dot(tip,tip)*6800.);
    if(build && d>.022 && abs(q.y)<.045){
        for(int k=0;k<4;k++){
            float f=float(k);
            float life=fract(time*(17.+f)+f*.31);
            vec2 spark=tip-vec2(.017+.004*f,.016*cos(4.3*f+1.))*life;
            float heat=fnBar(length(spark),.0014,aa)*(1.-life);
            base=fnOver(base,vec3(1.7,1.31,.43),heat);
        }
    }
    return base;
}
vec4 foundryFronts(vec4 deck,vec2 surface,vec2 scaffold,float age,float spacing,float aa) {
    vec4 result=foundryShield(deck,scaffold,age,spacing,aa);
    result=foundryHead(result,age-spacing,surface.y,aa,false);
    return foundryHead(result,age,surface.y,aa,true);
}
vec3 foundryLight(float sink) {
    return mix(vec3(1.),vec3(.46,.60,.735),sink);
}

// Behind the amber spar, interlocking feed shoes seat the upper sheet
// over the previous one. Lag is measured from the spar, not the tile seam.
float foundrySeat(float age,vec2 surface) {
    float row=abs(fract(surface.y*21.)-.5);
    float tooth=.017+.018*smoothstep(.15,.43,row);
    return age-tooth;
}
float foundryLip(float seat,float aa) {
    return smoothstep(-aa,aa,seat);
}
vec4 foundryInstall(vec4 ink,float seat,float aa) {
    if(seat>.016)return ink;
    float metal=fnBar(seat-.003,.004,aa);
    vec3 shoe=fnSteel*(.48+.85*fnBar(seat-.005,.0015,aa));
    shoe+=fnGold*.58*fnBar(seat,.001,aa);
    return fnOver(ink,shoe,metal)*foundryLip(seat,aa);
}
// A new deck occludes its predecessor at full brightness. The old one
// remains visible through cutouts until the back louvers shut on descent.
vec4 foundryBacking(vec4 previous,vec2 grid,float age,float spacing,float sink,float seat,float aa) {
    previous.rgb*=foundryLight(1.);
    previous=foundryShield(previous,grid,age+1.,spacing,aa);
    previous.rgb*=1.-.52*smoothstep(-.018,.001,seat);
    float slit=abs(fract(grid.y*18.)-.5);
    float close=1.-smoothstep(.5-.6*sink,.5-.6*sink+.06,slit);
    return previous*close;
}

// Drop-in material pass for a flat surface. Keep surfaceUV unwrapped over
// the whole wall. Only tileUV controls the number of repeated machines.
vec4 foundryOverlayAt(vec4 existing,vec2 tileUV,vec2 surfaceUV,float progress,float spacingSeconds) {
    float spacing=foundrySpacing(spacingSeconds);
    float age=foundryAge(surfaceUV);
    float sink=foundrySink(age,spacing);
    float aa=clamp(.65*max(length(dFdx(surfaceUV)),length(dFdy(surfaceUV))),.0004,.007);
    // Use the unshifted footprint. The edge under the head is not a mip filter.
    vec2 dx=dFdx(tileUV*foundrySize),dy=dFdy(tileUV*foundrySize);
    float lod=.5*log2(clamp(max(dot(dx,dx),dot(dy,dy)),1.,16.));
    vec2 uv=tileUV-foundryDrop(sink);
    vec4 ink=foundrySampleLod(uv,foundryStaggeredFrames(uv),lod);
    ink.rgb*=foundryLight(sink);
    float seat=foundrySeat(age,surfaceUV);
    ink=foundryInstall(ink,seat,aa);
    if(ink.a<1. && sink<1.){
        vec2 below=tileUV-foundryDrop(1.);
        vec4 prior=foundrySampleLod(below,foundryStaggeredFrames(below),lod);
        ink+=foundryBacking(prior,surfaceUV,age,spacing,sink,seat,aa)*(1.-ink.a);
    }
    ink=foundryFronts(ink,surfaceUV,surfaceUV,age,spacing,aa)*clamp(progress,0.,1.);
    return ink+existing*(1.-ink.a);
}
vec4 foundryOverlay(vec4 existing, vec2 tileUV, vec2 surfaceUV, float progress) {
    return foundryOverlayAt(existing,tileUV,surfaceUV,progress,3.84);
}
