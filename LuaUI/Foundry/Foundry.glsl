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

// Existing surface and result are premultiplied. The atlas already contains
// every generation. Keep the surfaceUV argument for older material callers.
// Progress controls opacity of the whole effect, with no age mask or UV shift.
vec4 foundryOverlay(vec4 existing, vec2 tileUV, vec2 surfaceUV, float progress) {
    vec4 ink = sampleFoundryStaggered(tileUV) * clamp(progress, 0., 1.);
    return ink + existing * (1. - ink.a);
}
