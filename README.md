# Foundry

A looping nanotech construction effect for Recoil games. The **amber** carriage brings new work into service. A **cyan** carriage follows it across the same panel. The work deck lowers as struts and steel shutters close above it. Watch the conveyors, crane arms and light pulses through the openings. The older factory keeps operating.

[Download the two-cycle mobile preview](https://raw.githubusercontent.com/PicassoCT/Foundry/main/Preview/Foundry-Mobile.mp4) · [Window shader loop](Preview/Foundry-Interior.mp4) · [One work cell](Preview/Foundry-Loop.mp4) · [Triangular face](Preview/Triangle.png)

![A live factory recedes beneath cross-bracing and paired shutters.](Preview/Window.png)

## Try it

Extract the archive and open **Viewer.html** in a browser. **Layered** starts with a 3.84-second delay between assembly and descent. Adjust **Wave spacing** between two and six seconds or choose **3 × 3** to see how the transport lines connect. Space pauses playback. The arrow keys step through the 144 frames.

The shader uses a continuously animated lower deck offset by four seconds and rotated a quarter turn. The upper course moves in depth as the two traveling fronts pass each point. Both waves come from the same eight-second clock. The camera, machinery and cover motion in the preview all return to the same phase together.

| Preview | Contents |
|---|---|
| Foundry-Mobile.mp4 | Two consecutive cycles with the join at eight seconds, 640 × 640, 24 fps |
| Foundry-Interior.mp4 | One offscreen window shader cycle, 960 × 960, 36 fps |
| Foundry-Loop.mp4 | One machine tile without a window, 960 × 960, 18 fps |
| Viewer.html | Interactive 2D approximation with adjustable timing and tile count |

![Workers crawl out of side magazines onto the printer bed.](Preview/Foundry.png)

## In Recoil

1. Merge the included **LuaUI** directory into the game or a local test copy. For a minimal installation keep only the transparent atlas and the code. The example uses GL4 VAOs and GLSL 330.
2. Enable **Foundry window demo**, select a visible unit and zoom in. A test face floats above the first selected unit. Unit build progress changes the delay before each station starts to descend. The waves continue even at constant progress.
3. For an actual model, replace the demonstration call to `drawFace` with the world-space corners of the designated panels. Update the coordinates with the unit or piece transform. The demo leaves the game's unit renderer and default construction effects untouched.

Use the upper left point A and the two full edge vectors B − A and C − A. The fourth point of a parallelogram is B + C − A. For triangle ABC pass `true` as the fourth argument. Subdivide other planar shapes into triangles. Offset a surface slightly along its normal when drawing over an existing coplanar face. For many panels, move the origin and axis uniforms into instance attributes and submit a batch.

The shader estimates the short screen-space altitude of each face. Both halves of a quad share the same measurement. At or below **90 pixels** the shader returns the base color without sampling the atlas. The room fades in through **113.4 pixels**. Perspective rays intersect the side walls, the older deck, the active layer and the overhead truss. These details live inside a single drawn face. They do not change the mesh silhouette or the game collision volume.

| Control | Default in demo | Effect |
|---|---:|---|
| `uThreshold` | 90 | Short projected dimension in pixels |
| `uDepth` | 0.26 | Room depth in units of the shorter edge length |
| `uTiles` | 1 | Repetitions across a square face |
| `uConstruction` | Unit progress | 0 shows only the older deck. At 1, descent trails assembly by 3.84 seconds |
| `uLayered` | 1 | Use 0 for a single deck |
| `uDebug` | 0 | Set to 1 to inspect the red-to-green size decision |
| `uColor` | Steel gray | Surface color below the threshold and around the opening |

## Use only the animation

**Foundry.lua** provides a sampler include, texture paths and `F.step(offsetSeconds, interpolate, seconds)`. Insert **Foundry.glsl** after the GLSL version declaration. Bind the chosen texture to `foundryAtlas` and upload the three values from `F.step` to `foundryStep`. The time argument is optional and defaults to interpolated game time.

- `sampleFoundry(tileUV)` repeats the same scene.
- `sampleFoundryStaggered(tileUV)` offsets neighboring cells by multiples of two seconds. Keep tile UVs continuous.
- `foundryOverlay(existing, tileUV, surfaceUV, progress)` lays the animated material over an existing premultiplied surface. Pass a live lower layer as `existing`. Keep surface coordinates continuous across the panel for both waves and use unwrapped coordinates for tileUV.

The PNG stores straight alpha. The GLSL helpers return premultiplied RGBA. For a transparent pass use `GL.ONE, GL.ONE_MINUS_SRC_ALPHA`. Use the same time offset on adjoining panels. For unrelated units choose separate offsets to vary timing. Turning interpolation off uses one texture sample per deck. The layered window normally uses four samples for the two decks together.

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

The optional **Source** folder contains the procedural 3D renderer, atlas packer and a Linux offscreen OpenGL probe. Run the following in a fresh copy of that folder with GNU C++, OpenMP, Bash and FFmpeg. Intermediate frames require about 1.6 GiB.

```bash
mkdir -p frames
g++ -std=gnu++17 -O2 -fno-inline-functions -march=native -ffast-math -fopenmp foundry.cpp -o foundry
./foundry 1280 0 288 2 36 frames/f 7
bash make-atlas.sh output
bash compact.sh output/Compact
```

With Python 3, NumPy, Pillow, EGL and desktop OpenGL available, test the packaged shaders from the archive root.

```bash
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --progress .8 --check --out window.png
python3 Source/probe.py LuaUI/Foundry/Foundry-RGB.png --triangle --out triangle.png
```

To render the moving window, install FFmpeg and run the following command at the repository root. The movie test compares matching frames one cycle apart at four phases, then compares the last-to-first step to the others. It keeps the duplicate endpoint out of the encoded loop.

```bash
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --time 2.45 --size 960 --yaw -10 --tilt 9 --depth .19 --coverage .95 --tiles 1.29 --check --out window.png --movie window.mp4 --fps 36
```

The atlases passed wrap-gutter and staggered phase checks on all 144 frames. The shader compiled and rendered offscreen with Mesa. The widget was exercised against mocked Recoil calls. A live Recoil session and specific game material pipelines remain untested.
