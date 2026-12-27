# Foundry

A looping nanotech construction effect for Recoil games. All machinery and swarms are rendered into a flipbook. The game controls playback, the amount of completed construction and the surface it occupies.

[Watch the eight-second loop](Preview/Foundry-Loop.mp4) · [Watch the layered window](Preview/Foundry-Interior.mp4) · [Window still](Preview/Window.png) · [See a triangular face](Preview/Triangle.png)

![Hexagonal robots assemble a panel while a second swarm lays the structure over an older deck.](Preview/Foundry.png)

## Try it

Extract the entire archive and open **Viewer.html** in a browser. Use **Layered** and drag **Build progress** while the machinery keeps running. Set **3 × 3** to watch the carriers move between cells. Space pauses playback. The arrow keys step through the 144 frames.

**Preview/Foundry-Loop.mp4** shows one continuous eight-second cycle at 960 × 960 and 36 fps. The two window stills are real offscreen shader renders. The browser viewer previews the atlas and a planar approximation of the construction mask.

## In Recoil

1. Merge the included **LuaUI** directory into the game or a local test copy. For a minimal installation keep only the transparent atlas and the code. The example uses GL4 VAOs and GLSL 330.
2. Enable **Foundry window demo**, select a visible unit and zoom in. A test face floats above the first selected unit. On a unit under construction the build percentage controls how much of the old deck the active layer covers.
3. For an actual model, replace the demonstration call to `drawFace` with the world-space corners of the designated panels. Update the coordinates with the unit or piece transform. The demo leaves the game's unit renderer and default construction effects untouched.

Use the upper left point A and the two full edge vectors B − A and C − A. The fourth point of a parallelogram is B + C − A. For triangle ABC pass `true` as the fourth argument. Subdivide other planar shapes into triangles. Offset a surface slightly along its normal when drawing over an existing coplanar face. For many panels, move the origin and axis uniforms into instance attributes and submit a batch.

The shader estimates the short screen-space altitude of each face. Both halves of a quad share the same measurement. At or below **90 pixels** the shader returns the base color without sampling the atlas. The room fades in through **113.4 pixels**. Perspective rays intersect the side walls, the older deck, the active layer and the overhead truss. These details live inside a single drawn face. They do not change the mesh silhouette or the game collision volume.

| Control | Default in demo | Effect |
|---|---:|---|
| `uThreshold` | 90 | Short projected dimension in pixels |
| `uDepth` | 0.26 | Room depth in units of the shorter edge length |
| `uTiles` | 1 | Repetitions across a square face |
| `uConstruction` | Unit progress | 0 exposes old steel, 1 covers it with the live course |
| `uLayered` | 1 | Use 0 for a single deck |
| `uDebug` | 0 | Set to 1 to inspect the red-to-green size decision |
| `uColor` | Steel gray | Surface color below the threshold and around the opening |

## Use only the animation

**Foundry.lua** provides a sampler include, texture paths and `F.step(offsetSeconds, interpolate, seconds)`. Insert **Foundry.glsl** after the GLSL version declaration. Bind the chosen texture to `foundryAtlas` and upload the three values from `F.step` to `foundryStep`. The time argument is optional and defaults to interpolated game time.

- `sampleFoundry(tileUV)` repeats the same scene.
- `sampleFoundryStaggered(tileUV)` offsets neighboring cells by multiples of two seconds. Keep tile UVs continuous.
- `foundryOverlay(existing, tileUV, surfaceUV, progress)` lays the animated material over an existing premultiplied surface. Use normalized 0–1 surface coordinates for one continuous build front. Use unwrapped coordinates for tileUV.

The PNG stores straight alpha. The GLSL helpers return premultiplied RGBA. For a transparent pass use `GL.ONE, GL.ONE_MINUS_SRC_ALPHA`. Use the same time offset on adjoining panels. For unrelated units choose separate offsets to vary timing. Turn interpolation off to reduce the live layer to one texture sample.

## Atlas layout

| Property | Full size | Optional compact |
|---|---:|---:|
| Texture | 3936 × 3936 | 1968 × 1968 |
| Content per frame | 320 × 320 | 160 × 160 |
| Wrap gutter per side | 4 px | 2 px |
| Cell pitch | 328 px | 164 px |
| Estimated RGBA8 with mips | 78.8 MiB | 19.7 MiB |

The 12 × 12 grid runs left to right, then top to bottom. Row zero is at texture coordinate t = 0. The sequence plays at 18 fps. After frame 143 it returns to 0 with no duplicate endpoint. Use ordinary bilinear or trilinear filtering. Mip selection in the sampler is limited to the safe gutter range. Set `FOUNDRY_INVERT_UPLOAD` to 1 for a loader that flips PNGs.

**Foundry-RGB.png** includes the pale machine bed. **Foundry-RGBA.png** leaves gaps for an underlying surface. For the compact option, copy **Optional/Compact/Foundry-RGBA.png** over the same filename in your game's **LuaUI/Foundry** folder. Keep the original archive intact for the full-size viewer. The sampler detects compact resolution.

## Rebuild and verification

The optional **Source** folder contains the procedural 3D renderer, atlas packer and a Linux offscreen OpenGL probe. Run the following in a fresh copy of that folder with GNU C++, OpenMP, Bash and FFmpeg. Intermediate frames require about 3.1 GiB.

```bash
mkdir -p frames
g++ -std=gnu++17 -O2 -fno-inline-functions -march=native -ffast-math -fopenmp foundry.cpp -o foundry
./foundry 1280 0 288 1 36 frames/f 7
bash make-atlas.sh output
bash compact.sh output/Compact
```

With Python 3, NumPy, Pillow, EGL and desktop OpenGL available, test the packaged shaders from the archive root.

```bash
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --progress .8 --check --out window.png
python3 Source/probe.py LuaUI/Foundry/Foundry-RGB.png --triangle --out triangle.png
```

The atlases passed wrap-gutter and staggered phase checks on all 144 frames. The shader compiled and rendered offscreen with Mesa. The widget was exercised against mocked Recoil calls. A live Recoil session and specific game material pipelines remain untested.
