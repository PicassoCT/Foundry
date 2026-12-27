#version 330 core
// The same face axes can instead be instanced vertex attributes.
// Use UV = (0,0), (1,0), (0,1) and uTriangle=1 for triangle ABC.
layout(location=0) in vec2 uv;
// For batched panels repeat the same key on every vertex of a face.
// For one draw per panel use the default uniform path.
#ifdef FOUNDRY_VARIANT_ATTRIBUTE
layout(location=1) in float faceVariant;
#else
uniform float uVariant;
#endif
flat out float panelVariant;
uniform mat4 uVP;
uniform vec3 uOrigin, uAxisU, uAxisV, uEye;
uniform vec2 uViewport;
uniform float uTriangle, uDepth;
out vec2 faceUV;
flat out float span;
flat out vec2 aspect;
flat out vec3 viewLocal;
flat out float invDiag;

vec2 pixel(vec4 p){return p.xy/max(p.w,1e-5)*uViewport*.5;}
float wedge(vec2 a,vec2 b){return abs(a.x*b.y-a.y*b.x);}
void main(){
    vec4 a=uVP*vec4(uOrigin,1.0), du=uVP*vec4(uAxisU,0.0), dv=uVP*vec4(uAxisV,0.0);
    vec4 b=a+du,c=a+dv,d=a+du+dv;
    gl_Position=a+uv.x*du+uv.y*dv;
    faceUV=uv;
#ifdef FOUNDRY_VARIANT_ATTRIBUTE
    panelVariant=faceVariant;
#else
    panelVariant=uVariant;
#endif
    vec2 p=pixel(a),q=pixel(b),r=pixel(c),s=pixel(d);
    float shortAltitude=wedge(q-p,r-p);
    float longest=max(length(q-p),length(r-p));
    float minW=min(a.w,min(b.w,c.w));
    if(uTriangle>.5){
        longest=max(longest,length(q-r));
    }else{
        // Conservative altitude over both halves, giving ONE flat decision.
        shortAltitude=min(shortAltitude,wedge(s-q,s-r));
        longest=max(longest,max(length(s-q),length(s-r)));
        minW=min(minW,d.w);
    }
    span=minW>1e-4?shortAltitude/max(longest,1e-4):0.;
    vec3 n=cross(uAxisU,uAxisV);
    float area=length(n);
    n/=max(area,1e-9);
    vec3 gu=cross(uAxisV,n)/max(area,1e-9);
    vec3 gv=cross(n,uAxisU)/max(area,1e-9);
    float shortAxis=max(1e-7,min(length(uAxisU),length(uAxisV)));
    aspect=1./max(vec2(length(gu),length(gv))*shortAxis,vec2(.0001));
    invDiag=1./max(length(gu+gv)*shortAxis,.0001);
    vec3 e=uEye-uOrigin;
    viewLocal=vec3(dot(e,gu),dot(e,gv),
        clamp(uDepth,0.,1.5)*shortAxis/max(abs(dot(e,n)),.0001*shortAxis));
}
