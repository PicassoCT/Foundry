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

// Returns PREMULTIPLIED color. For a surface shader, use
//     vec4 ink = sampleFoundry(tileUV) * buildOpacity;
//     baseRGB = ink.rgb + baseRGB * (1.0 - ink.a);
// Call in uniform control flow so screen derivatives stay valid.
vec4 foundrySampleAt(vec2 tileUV, vec2 frames) {
    // Evaluate footprint before fract(). Four px of padding leave one at mip 2.
    vec2 dx = dFdx(tileUV * foundrySize);
    vec2 dy = dFdy(tileUV * foundrySize);
    float lod = 0.5 * log2(clamp(max(dot(dx, dx), dot(dy, dy)), 1.0, 16.0));
    vec4 a = foundryFrame(frames.x, tileUV, lod);
    if (foundryStep.z <= 0.0) return a;
    return mix(a, foundryFrame(frames.y, tileUV, lod), foundryStep.z);
}

vec4 sampleFoundry(vec2 tileUV) {
    return foundrySampleAt(tileUV, foundryStep.xy);
}

// Keep UVs unwrapped. Each direction visits all four phases in a 4x4 block.
// The border animation has a two-second period shared by these phases.
vec4 sampleFoundryStaggered(vec2 tileUV) {
    vec2 cell = mod(floor(tileUV), 4.0);
    float phase = mod(cell.x + 2.0 * cell.y + floor(0.5 * cell.y), 4.0);
    vec2 frames = mod(foundryStep.xy + 36.0 * phase, 144.0);
    return foundrySampleAt(tileUV, frames);
}


// A cycle is one atlas revolution. Surface UVs can be continuous across
// multiple panels. Do not wrap either axis before computing a wave.
float foundryCycle() {
    return (foundryStep.x + foundryStep.z) / 144.;
}
float foundryAge(vec2 p) {
    return fract(foundryCycle() + .17 - dot(vec2(p.x,1.-p.y),vec2(.83,.17)));
}
// uConstruction controls how long a new station remains in service. The
// retire wave follows the assembly wave, even at constant game progress.
float foundrySpacing(float progress) {
    return mix(.24,.48,clamp(progress,0.,1.));
}
float foundryCoverage(vec2 surfaceUV,float progress) {
    float a=foundryAge(surfaceUV);
    float retire=foundrySpacing(progress);
    return smoothstep(.0,.046,a)*(1.-smoothstep(retire+.068,retire+.12,a))
           *smoothstep(.0,.07,progress);
}
// existing is premultiplied. Supply a live underlying pass if desired.
vec4 foundryOverlay(vec4 existing, vec2 tileUV, vec2 surfaceUV, float progress) {
    float age=foundryAge(surfaceUV), retire=foundrySpacing(progress);
    float sink=smoothstep(retire,retire+.12,age)*(1.-smoothstep(.7,.99,age));
    vec4 fresh=sampleFoundryStaggered(tileUV-sink*vec2(.028,.052))
             * foundryCoverage(surfaceUV,progress);
    fresh.rgb*=1.-.45*sink;
    return fresh+existing*(1.-fresh.a);
}
