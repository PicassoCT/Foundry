#!/usr/bin/env python3
"""Track the amber machine in the middle lane through a 12-second lifespan.

Run after the 1280px bake. Uses the Python standard library and FFmpeg with
libass and libx264. Optional typefaces are Space Grotesk, Inter and DM Mono.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile

FPS, STROKE = 18, 72
COUNT = STROKE * 3
# Nearest source frame to serial 1's arrival in lane 1. Absolute time keeps
# running across the eight-second texture boundary.
FIRST = round((1 - .54 + 1/3) * STROKE)
WIDTH, HEIGHT, HEADER = 720, 1080, 84
CROP_W, CROP_H = 240, 288   # extent in the renderer's 640-unit projection
SCALE = WIDTH / CROP_W


def smooth(a, b, x):
    u = min(1., max(0., (x-a)/(b-a)))
    return u*u*(3 - 2*u)


def track(frame):
    """Match carriage(), bed() and drop() from foundry.cpp, in screen units."""
    age = (FIRST + frame)/STROKE + .54 - 1/3 - 1
    drop = sum(smooth(s+.805, s+1, age) for s in range(3))
    chassis = 249 + 102*drop - 158*(1-smooth(.065, .335, age))
    # Keep both the parent and child in shot during each transfer. Aim the
    # guides at the hatch when the crossbars are still behind a cover.
    y = (261 + 40*smooth(.1, 1, age) + 126*smooth(1.5, 2.25, age)
         + 37*smooth(2.38, 3, age))
    top = round((y - CROP_H/2)*2)  # pixel offset in a 1280px frame
    focus = round(HEADER + SCALE*(min(500, max(193, chassis-3)) - top/2))
    return top, focus


def timestamp(frame):
    # Put subtitle boundaries between adjacent sample timestamps.
    ticks = max(0, round((frame - .25) * 100/FPS))
    return f'0:00:{ticks//100:02d}.{ticks%100:02d}'


def guides():
    """FFmpeg's ASS renderer draws vector guides and type after the crop."""
    white, amber, grey = "F4F7FA", "FFB54B", "C6D3DD"
    lines = ['''[Script Info]
ScriptType: v4.00+
PlayResX: 720
PlayResY: 1080
WrapStyle: 2
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Base,Inter,32,&H00FFFFFF,&H00000000,&H00140D08,&H00000000,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text''']

    def event(data, start=0, stop=COUNT):
        lines.append(f'Dialogue: 0,{timestamp(start)},{timestamp(stop)},Base,,0,0,0,,{data}')

    def color(rgb):
        return r'\1c&H' + rgb[4:6] + rgb[2:4] + rgb[:2] + '&'

    def label(x, y, text, size, rgb, start=0, end=COUNT, font='Space Grotesk', bold=True, align=4, spacing=0):
        tags = (rf'\an{align}\pos({x},{y})\fn{font}\fs{size}\b{int(bold)}'
                rf'\fsp{spacing}' + color(rgb))
        event('{' + tags + '}' + text, start, end)

    def shape(paths, rgb, start=0, end=COUNT, edge=0):
        data = ' '.join('m ' + ' l '.join(f'{x} {y}' for x,y in path) for path in paths)
        tags = rf'\pos(0,0)\bord{edge}\p1' + color(rgb)
        event('{' + tags + '}' + data, start, end)

    def bar(x, y, w, h):
        return [(x,y), (x+w,y), (x+w,y+h), (x,y+h)]

    # The small mark matches the three folds of the viewer's hexagonal logo.
    mark = [[(20,1),(37,10),(32,14),(20,7),(8,14),(3,10)],
            [(3,15),(8,18),(8,26),(18,32),(18,38),(3,30)],
            [(37,15),(32,18),(32,26),(22,32),(22,38),(37,30)]]
    shape([[(x+28,y+22) for x,y in path] for path in mark], amber)
    shape([[(48,34),(55,38),(55,46),(48,50),(41,46),(41,38)]], white)
    label(79, 42, 'FOUNDRY', 36, white, spacing=2)
    label(689, 42, 'AMBER FRAME', 25, amber, font='DM Mono', bold=False, align=6, spacing=1)
    stages = [
        ('Assembly', '19 hexagonal workers lock into the amber frame.'),
        ('Handoff', 'Its arms draw in a new frame and print the coil.'),
        ('Enclosure', 'The core keeps running behind the steel grilles.'),
    ]
    for i, (title, detail) in enumerate(stages):
        a,b = i*STROKE, (i+1)*STROKE
        label(31, 997, f'0{i+1}', 37, amber, a,b, 'DM Mono', False)
        label(92, 996, title, 44, white, a,b)
        label(32, 1040, detail, 29, grey, a,b, 'Inter', False)
    shape([bar(243*k, 948, 234, 5) for k in range(3)], '394757')

    for i in range(COUNT):
        section, tick = divmod(i, STROKE)
        bars = [bar(243*k, 948, 234, 5) for k in range(section)]
        bars.append(bar(section*243, 948, round(234*(tick+1)/STROKE), 5))
        shape(bars, amber, i, i+1)
        _, y = track(i)
        # Leave the full width of the moving machinery free. The chevrons
        # stay over the permanent rails on either side of the tracked lane.
        left = [(67,y-19), (85,y-19), (108,y), (85,y+19),
                (67,y+19), (89,y)]
        shape([left, [(WIDTH-x,yp) for x,yp in left]], amber, i, i+1, 4)
    return '\n'.join(lines) + '\n'


def build(source, output):
    paths = [source/f'f{2*((FIRST+i) % 144)}.raw' for i in range(COUNT)]
    for path in set(paths):
        if path.stat().st_size != 1280*1280*7:
            raise ValueError(f'Expected a 1280px Foundry frame at {path}')
    with tempfile.TemporaryDirectory() as work:
        work = Path(work)
        (work/'guides.ass').write_text(guides(), encoding='utf8')
        moves = [f'{max(0,(i-.25)/FPS):.6f} crop@lane y {track(i)[0]};'
                 for i in range(COUNT) if not i or track(i)[0]!=track(i-1)[0]]
        (work/'moves.txt').write_text('\n'.join(moves))
        filters = (f'sendcmd=f=moves.txt,crop@lane={CROP_W*2}:{CROP_H*2}:'
                   f'{2*289-CROP_W}:{track(0)[0]}:exact=1,'
                   f'scale={WIDTH}:{round(SCALE*CROP_H)}:flags=lanczos:out_color_matrix=bt709,'
                   f'format=yuv444p,pad={WIDTH}:{HEIGHT}:0:{HEADER}:color=0x0F1821,'
                   'ass=guides.ass,format=yuv420p')
        cmd = ['ffmpeg', '-y', '-loglevel', 'error', '-filter_threads', '2',
               '-f', 'rawvideo', '-video_size', '1280x1280', '-pixel_format', 'rgb24',
               '-framerate', str(FPS), '-i', 'pipe:0', '-vf', filters, '-an',
               '-c:v', 'libx264', '-threads', '3', '-preset', 'fast', '-crf', '15',
               '-colorspace', 'bt709', '-color_trc', 'bt709', '-color_primaries', 'bt709',
               '-movflags', '+faststart', '-metadata', 'title=Foundry • The amber frame',
               str(output.resolve())]
        with subprocess.Popen(cmd, cwd=work, stdin=subprocess.PIPE) as encoder:
            # Demultiplex the opaque RGB bytes from the renderer's RGB+RGBA
            # records. All framing and annotation happens inside FFmpeg.
            rgb = bytearray(1280*1280*3)
            for path in paths:
                raw = path.read_bytes()
                for channel in range(3):
                    rgb[channel::3] = raw[channel::7]
                encoder.stdin.write(rgb)
        if encoder.returncode:
            raise subprocess.CalledProcessError(encoder.returncode, cmd)


if __name__ == '__main__':
    home = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--frames', type=Path, default=home/'frames')
    parser.add_argument('--out', type=Path, default=home/'Lineage.mp4')
    args = parser.parse_args()
    build(args.frames.resolve(), args.out)
