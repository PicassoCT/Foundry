# Foundry

A tileable nanotech construction effect for Recoil games. Two moving fronts pass across the whole factory. **Amber lays new machinery over the previous generation. Cyan follows 3.84 seconds later** and lowers the same machinery behind steel braces. Watch the rotors and hexapods through the slots as the next deck moves in.

[Watch two cycles on mobile](https://raw.githubusercontent.com/PicassoCT/Foundry/main/Preview/Foundry-Mobile.mp4) · [Window shader loop](Preview/Foundry-Interior.mp4) · [Panel variants](https://raw.githubusercontent.com/PicassoCT/Foundry/main/Preview/Foundry-Variants.mp4) · [Bare tile](Preview/Foundry-Loop.mp4) · [Triangle](Preview/Triangle.png)

![A honeycomb of cooling fins ripples to the left behind the moving construction heads.](Preview/Window.png)

## Follow the old layer

The [open factory](https://github.com/PicassoCT/Foundry/tree/b1bcddf229e24d2b9671f766b6daea21f24faf6f) returns with its overhead gantry, reactor, delivery wheel, printer and paired lifting arms. At the left printer 37 hexapods lock together. The arms carry the entire plate across the gap. It turns and spreads into the working floor of the right-hand shaft, where it stays across the eight-second loop boundary. The next batch is already forming when those workers unlock and head into the receiving collar. The magazines and tracks remain in place.

The amber and cyan rails cross the whole panel from left to right. The recessed deck shares the foreground clock, orientation and part motion. Look through the moving braces to see a copper ripple travel **right to left**. Each hexagonal cooling fin lifts once, exposes a hot underside and seats flat. It stays closed for the rest of that generation. The mechanism underneath continues working. The ripple is a visual effect, with no simulation or gameplay cost in synced Lua.

## Per-face variants and small faces

![Three seeded windows, two isolated triangular covers and a bottom row of small faces.](Preview/Variants.png)

The demo uses one stable value per panel. Use **0** for the reference layout or pass a number from 0 to 1. Orientation, animation phase, delay, hex density and the shape of the ripple follow that value. Keep the key fixed for the life of the object. Assign one shared value and one UV domain to the triangles of a single panel.

```lua
local key = F.variant(unitID, panelID)
drawFace(origin, axisU, axisV, false, key)
```

With a batched renderer, define `FOUNDRY_VARIANT_ATTRIBUTE` in the vertex shader and put the key in vertex attribute 1. It is passed flat to the fragment shader. Repeat it on every vertex belonging to the face, or use one instanced attribute per panel. The separate draw path uses `uVariant`. A standalone fragment include accepts that same uniform or a `FOUNDRY_VARIANT` expression defined before the include.

Small faces and isolated triangles receive a closed steel honeycomb with a soft traveling highlight. Below six pixels it reduces to paint. Neither path samples the atlas. This assumes the host identifies standalone triangles with `uTriangle`. For a deliberately modeled triangle large enough to expose a room, the sixth argument of `drawFace` opts into that detail.

## Inspect the tile

Download the repository, extract it and open **Viewer.html** alongside its **LuaUI** directory. The viewer starts in **Waves**. Drag **Wave spacing** to vary the delay from 2.56 to 4.96 seconds. **Atlas** exposes the machinery for inspection. Press **G** to pause and jump 72 frames. Press **Space** to play or pause and use the arrow keys to step through the wrap. Choose **3 × 3** to inspect transport across staggered neighbors. Quarter speed makes the handoff easier to see. The browser uses a 2D preview. The window movie shows the actual GLSL projection.

![The open work field with a hexapod printer, paired cranes and receiver.](Preview/Foundry.png)

## In Recoil

1. Merge the included **LuaUI** directory into the game or a local test copy. For a minimal installation keep only the transparent atlas and the code. The example uses GL4 VAOs and GLSL 330.
2. Enable **Foundry window demo**, select a visible unit and zoom in. A test face floats above the first selected unit. Build progress drives the casing gauge and wall lights. The assembly keeps its own clock.
3. For an actual model, replace the demonstration call to `drawFace` with the world-space corners of the designated panels. Update the coordinates with the unit or piece transform. The demo leaves the game's unit renderer and default construction effects untouched.

Use the upper left point A and the two full edge vectors B − A and C − A. The fourth point of a parallelogram is B + C − A. For a single triangle ABC pass `true` as the fourth argument. Use a shared panel domain when triangulating a larger surface. Offset a surface slightly along its normal when drawing over an existing coplanar face. For many panels, move the origin and axis uniforms into instance attributes and submit a batch.

The shader estimates the short screen-space altitude of each face. Both halves of a quad share the same measurement. At or below **90 pixels** the shader returns the closed cover. On larger eligible faces the room fades in through **113.4 pixels**. Perspective rays intersect the casing walls, the animated machinery and a stationary steel floor visible through openings. The atlas tracks individual machine generations. The shader handles the two passes across the face. These details live inside a single drawn face. They do not change the mesh silhouette or the game collision volume.

| Control | Default in demo | Effect |
|---|---:|---|
| `uThreshold` | 90 | Short projected dimension in pixels |
| `uDepth` | 0.19 | Room depth in units of the shorter edge length |
| `uTiles` | 1.17 | Repetitions across a square face |
| `uConstruction` | Unit progress | Housing gauge and wall illumination |
| `uLayered` | 1 | Enable both moving fronts. Use 0 to inspect the bare machine atlas |
| `uWaveSeconds` | 3.84 | Reference delay between rails. Nonzero variants offset it by up to 0.72 s. Values above zero clamp to 2.56–4.96 s. An unset uniform uses 3.84 s |
| `uVariant` | Stable unit and panel key | 0 selects the linked layout. All generated values stay in 0–1 |
| `uTriangle` | 0 | Set to 1 for an isolated triangle |
| `uDetailedTriangle` | 0 | Set to 1 to permit a window on a large triangle |
| `uDebug` | 0 | Set to 1 to inspect the red-to-green size decision |
| `uColor` | Steel gray | Surface color below the threshold and around the opening |

## Use only the animation

**Foundry.lua** provides a sampler include, texture paths and `F.step(offsetSeconds, interpolate, seconds)`. Insert **Foundry.glsl** after the GLSL version declaration. Bind the chosen texture to `foundryAtlas` and upload the three values from `F.step` to `foundryStep`. The time argument is optional and defaults to interpolated game time.

- `sampleFoundry(tileUV)` repeats the same scene.
- `sampleFoundryStaggered(tileUV)` offsets neighboring cells by multiples of two seconds. Keep tile UVs continuous.
- `foundryOverlay(existing, tileUV, surfaceUV, progress)` lays the animated material over an existing premultiplied surface. Use continuous `surfaceUV` across the entire panel for one pair of rails, and unwrapped `tileUV` for repeating machines. Progress sets the opacity of the whole overlay.
- `foundryOverlayAt(existing, tileUV, surfaceUV, progress, seconds)` also sets the delay between the two fronts.

The PNG stores straight alpha. The GLSL helpers return premultiplied RGBA. For a transparent pass use `GL.ONE, GL.ONE_MINUS_SRC_ALPHA`. Use the same time offset on adjoining panels. For unrelated units choose separate offsets to vary timing. The window uses two samples per visible deck with frame interpolation and one without it. An opening over the previous deck can require a second pair. Both projections use the same clock. The per-face size test still runs before the first texture read.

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
g++ -std=gnu++17 -O2 -fopenmp continuity.cpp -o check
./check
```

The C++ test checks that arriving and departing carriers are covered, that both 37-worker sets coexist, and that the same part IDs cross the eight-second seam. It compares all 144 phases on an unwrapped clock.

With Python 3, NumPy, Pillow, EGL and desktop OpenGL available, test the texture boundaries and packaged shaders from the archive root.

```bash
python3 Source/check_atlas.py
python3 Source/check_waves.py
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --progress .8 --check --out window.png
python3 Source/probe.py LuaUI/Foundry/Foundry-RGB.png --layers --triangle --out triangle.png
```

The wave test measures the direction and settling of the copper crest, then injects timed light pulses into both halves of a test atlas. It checks the direction and spacing of both rails, verifies that the same pulses are visible behind the grille, and checks repetition at 16 phases for each of three spacings.

To render the moving window, install FFmpeg and run the following command at the repository root. The movie test compares matching frames one cycle apart at four phases, then compares the last-to-first step to the others. It keeps the duplicate endpoint out of the encoded loop.

```bash
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --spacing 3.84 --time 1.83 --size 960 --yaw -10 --tilt 9 --depth .19 --coverage .95 --tiles 1.17 --check --out window.png --movie window.mp4 --fps 36
```

To inspect the attribute path and both fallback cases together, use the following command. The first three faces use the same material with different keys. The fourth area contains two standalone triangles. The small faces along the bottom fall beneath the projected-size threshold.

```bash
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --panels --attribute --layers --time 2.45 --size 864 --yaw -3 --tilt 7 --depth .19 --coverage .94 --tiles 1.17 --check --out variants.png --movie variants.mp4 --fps 24
```

For a sharper inspection render, run the following in **Source** after generating the raw frames. This creates a 7872 × 7872 temporary atlas. Run in a separate build directory with access to the frames if you want to keep the smaller raw buffers.

```bash
g++ -std=gnu++17 -O3 -DFOUNDRY_DETAIL pack.cpp -o pack
./pack
python3 probe.py atlas.rgba --layers --spacing 3.84 --time 2.45 --size 1080 --yaw -10 --tilt 9 --depth .19 --coverage .95 --tiles 1.17 --check --out detail.png --movie detail.mp4 --fps 36
```

The atlases passed wrap-gutter and staggered phase checks on all 144 frames. The shader compiled and rendered offscreen with Mesa. The widget was exercised against mocked Recoil calls. A live Recoil session and specific game material pipelines remain untested.
