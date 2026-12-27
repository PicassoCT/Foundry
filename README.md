# Foundry

A tileable nanotech construction effect for Recoil games. Two moving fronts pass across the whole factory. **Amber lays new machinery over the previous generation. Cyan follows 3.84 seconds later** and lowers the same machinery behind steel braces. Watch the rotors and hexapods through the slots as the next deck moves in.

[Watch two sweeps on mobile](https://raw.githubusercontent.com/PicassoCT/Foundry/main/Preview/Foundry-Mobile.mp4) · [Window shader loop](Preview/Foundry-Interior.mp4) · [Follow one machine for 12 seconds](https://raw.githubusercontent.com/PicassoCT/Foundry/main/Preview/Foundry-Lineage.mp4) · [Bare tile](Preview/Foundry-Loop.mp4) · [Triangle](Preview/Triangle.png)

![Amber weld heads advance over a live factory. The cyan clamps close steel trusses over the older deck.](Preview/Window.png)

## Two scales of construction

The **panel** repeats every eight seconds. The amber rail seats a new sheet with an interlocking edge. The cyan rail pushes it deeper as the shutters slide shut. The deck stays down until another sheet covers it. The recessed surface keeps the same orientation, belt directions and animation clock. With the transparent atlas the outgoing deck remains visible through cutouts in the new one.

Inside the **machinery**, a different operation takes twelve seconds. Follow the amber crossbar down the middle line. The previous machine pulls it out of the magazine. Nineteen hexapods fold into its core. Two print heads wind a copper coil around them. Four seconds later, the amber machine uses its own arms to build the next one.

## Follow the handoff

The three assembly lines start their strokes 1⅓ seconds apart. The three lines wind different parts on the same chassis. Each frame keeps its color, hexapods, arms, spools and fastening points as it descends. The links between frames carry power until the clamps can take over.

| Age of one machine | What to watch |
|---|---|
| 0–4 s | The older arms pull in a ladder frame. Two side modules slide into place. The hexapods seat themselves and the arms deposit the new ring. |
| 4–8 s | The machine pays out cable, draws in the next frame, then prints its successor’s coil. Look for current passing along the links. |
| 8–12 s | The same arms close two grilles. Diagonal stays extend. The live core rotates behind the braces and passes under the exit manifold. |

A machine lives longer than the eight-second texture loop. The renderer tracks it by lane and serial number on a continuous clock. Every eight seconds the next two serials occupy the corresponding positions. Their markings alternate amber and turquoise. In **Foundry-Lineage.mp4** the atlas wraps about 4.83 seconds into the shot, during the middle machine’s shift as the builder. The annotated shot and **Foundry-Loop.mp4** expose the underlying machinery without the panel rails.

The supply tracks, housings, drive mechanisms and return conveyors are permanent. Stock comes from covered magazines. Finished machines leave below the exit housing. The simulation tracks visible parts and tool paths. It does not simulate the upstream factory, individual atoms or a complete energy budget.

## Inspect the tile

Download the repository, extract it and open **Viewer.html** alongside its **LuaUI** directory. The viewer starts in **Waves**. Drag **Wave spacing** to vary the delay from 2.56 to 4.96 seconds. **Atlas** exposes the machinery for inspection. Press **G** to pause and jump 72 frames. Follow the same colored frame one station lower. Press **Space** to play or pause and use the arrow keys to step through the wrap. Choose **3 × 3** to inspect transport across staggered neighbors. Quarter speed makes the handoff easier to see. The browser uses a 2D preview. The window movie shows the actual GLSL projection.

![One amber machine winds a coil on its successor. Neighboring lines are staggered.](Preview/Foundry.png)

## In Recoil

1. Merge the included **LuaUI** directory into the game or a local test copy. For a minimal installation keep only the transparent atlas and the code. The example uses GL4 VAOs and GLSL 330.
2. Enable **Foundry window demo**, select a visible unit and zoom in. A test face floats above the first selected unit. Build progress drives the casing gauge and wall lights. The assembly keeps its own clock.
3. For an actual model, replace the demonstration call to `drawFace` with the world-space corners of the designated panels. Update the coordinates with the unit or piece transform. The demo leaves the game's unit renderer and default construction effects untouched.

Use the upper left point A and the two full edge vectors B − A and C − A. The fourth point of a parallelogram is B + C − A. For triangle ABC pass `true` as the fourth argument. Subdivide other planar shapes into triangles. Offset a surface slightly along its normal when drawing over an existing coplanar face. For many panels, move the origin and axis uniforms into instance attributes and submit a batch.

The shader estimates the short screen-space altitude of each face. Both halves of a quad share the same measurement. At or below **90 pixels** the shader returns the base color without sampling the atlas. The room fades in through **113.4 pixels**. Perspective rays intersect the casing walls, the animated machinery and a stationary steel floor visible through openings. The atlas tracks individual machine generations. The shader handles the two passes across the face. These details live inside a single drawn face. They do not change the mesh silhouette or the game collision volume.

| Control | Default in demo | Effect |
|---|---:|---|
| `uThreshold` | 90 | Short projected dimension in pixels |
| `uDepth` | 0.26 | Room depth in units of the shorter edge length |
| `uTiles` | 1 | Repetitions across a square face |
| `uConstruction` | Unit progress | Housing gauge and wall illumination |
| `uLayered` | 1 | Enable both moving fronts. Use 0 to inspect the bare machine atlas |
| `uWaveSeconds` | 3.84 | Delay between rails. Values above zero clamp to 2.56–4.96 s. An unset uniform uses 3.84 s |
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
python3 lineage.py --out Foundry-Lineage.mp4
```

The C++ test bypasses playback wrapping. It checks all six chassis variants against the inlet and outlet roofs at bake resolution, compares part IDs through both handoffs and checks both gripper and nozzle paths. It also compares 144 unwrapped phases eight seconds apart, allowing for floating-point rasterization differences. The optional annotated close-up uses Python 3 and FFmpeg with libass and libx264.

With Python 3, NumPy, Pillow, EGL and desktop OpenGL available, test the texture boundaries and packaged shaders from the archive root.

```bash
python3 Source/check_atlas.py
python3 Source/check_waves.py
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --progress .8 --check --out window.png
python3 Source/probe.py LuaUI/Foundry/Foundry-RGB.png --layers --triangle --out triangle.png
```

The wave test injects timed light pulses into both halves of a test atlas. It checks the direction and spacing of both rails, verifies that the same pulses are visible behind the grille, and checks repetition at 16 phases for each of three spacings.

To render the moving window, install FFmpeg and run the following command at the repository root. The movie test compares matching frames one cycle apart at four phases, then compares the last-to-first step to the others. It keeps the duplicate endpoint out of the encoded loop.

```bash
python3 Source/probe.py LuaUI/Foundry/Foundry-RGBA.png --layers --spacing 3.84 --time .12 --size 960 --yaw -10 --tilt 9 --depth .19 --coverage .95 --tiles 1.04 --check --out window.png --movie window.mp4 --fps 36
```

For a sharper inspection render, run the following in **Source** after generating the raw frames. This creates a 7872 × 7872 temporary atlas. Run in a separate build directory with access to the frames if you want to keep the smaller raw buffers.

```bash
g++ -std=gnu++17 -O3 -DFOUNDRY_DETAIL pack.cpp -o pack
./pack
python3 probe.py atlas.rgba --layers --spacing 3.84 --time .12 --size 1080 --yaw -8 --tilt 8 --depth .19 --coverage .965 --tiles 1.04 --check --out detail.png --movie detail.mp4 --fps 36
```

The atlases passed wrap-gutter and staggered phase checks on all 144 frames. The shader compiled and rendered offscreen with Mesa. The widget was exercised against mocked Recoil calls. A live Recoil session and specific game material pipelines remain untested.
