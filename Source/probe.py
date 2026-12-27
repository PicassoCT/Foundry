#!/usr/bin/env python3
"""Offscreen desktop GL test for the Foundry shaders. Run with --help for options.
Linux + libEGL + libGL (Mesa llvmpipe works), Python 3, numpy, Pillow.
The optional input PNG is the unflipped RGB or RGBA atlas as loaded by Recoil.
"""
import argparse, ctypes as C, math, os
from pathlib import Path
import numpy as np
from PIL import Image

ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('atlas', type=Path, nargs='?', help='PNG or packed .rgba atlas, or omit to use a test pattern')
ap.add_argument('--dir', type=Path, default=Path(__file__).resolve().parents[1] / 'LuaUI' / 'Foundry',
                help='folder containing Window.vert, Window.frag, Foundry.glsl')
ap.add_argument('--out', type=Path, default=Path('proof.png'))
ap.add_argument('--size', type=int, default=900, help='square render size')
ap.add_argument('--yaw', type=float, default=-27, help='degrees from normal toward the right')
ap.add_argument('--tilt', type=float, default=23, help='degrees from normal toward the bottom')
ap.add_argument('--coverage', type=float, default=.82, help='projected fraction of viewport')
ap.add_argument('--skew', type=float, default=0, help='horizontal shift of the bottom edge in panel widths')
ap.add_argument('--time', type=float, default=3, help='simulation seconds')
ap.add_argument('--threshold', type=float, default=90, help='pixel span for opening a window')
ap.add_argument('--depth', type=float, default=.26)
ap.add_argument('--tiles', type=float, default=1)
ap.add_argument('--panels', action='store_true', help='show three face variants, two triangles and small panels in the same scene')
ap.add_argument('--variant', type=float, default=0., help='stable face seed, 0 to 1')
ap.add_argument('--attribute', action='store_true', help='use vertex attribute 1 instead of the seed uniform')
ap.add_argument('--detail-triangle', action='store_true', help='allow full windows on large triangular faces')
ap.add_argument('--triangle', action='store_true')
ap.add_argument('--debug', action='store_true', help='render the size mask')
ap.add_argument('--check', action='store_true', help='check size gating, progress independence and atlas mapping')
ap.add_argument('--spacing', type=float, default=3.84, help='seconds between the build and subsidence heads (2.56 to 4.96)')
ap.add_argument('--layers', action='store_true', help='sweep the build and subsidence fronts across a recessed deck')
ap.add_argument('--progress', type=float, default=1.0, help='housing gauge and wall light level (0–1)')
ap.add_argument('--movie', type=Path, help='optional 8 s H.264 loop with a periodic camera')
ap.add_argument('--fps', type=int, default=36, choices=[18,24,30,36,48,60])
a = ap.parse_args()
N = a.size

# Bind just the entry points needed here. No OpenGL Python package is required.
os.environ.setdefault('EGL_PLATFORM', 'surfaceless')
E, G = C.CDLL('libEGL.so.1'), C.CDLL('libGL.so.1')
P, I, U, F, S = C.c_void_p, C.c_int, C.c_uint, C.c_float, C.c_char_p
def call(name, result, types, *args):
    fn = getattr(E if name.startswith('egl') else G, name)
    fn.restype, fn.argtypes = result, types
    return fn(*args)

def egl(name, types, *args, ptr=False):
    val = call('egl'+name, P if ptr else U, types, *args)
    if not val:
        error = call('eglGetError', I, [])
        raise RuntimeError(f'EGL {name} failed: 0x{error:x}')
    return val

def ints(*values):
    return (I*(len(values)+1))(*values, 0x3038)

d = egl('GetDisplay', [P], None, ptr=True)
egl('Initialize', [P,P,P], d, None, None)
egl('BindAPI', [U], 0x30a2)  # Desktop OpenGL
conf, count = P(), I()
attrs = ints(0x3033,1, 0x3040,8, 0x3024,8, 0x3023,8, 0x3022,8)
egl('ChooseConfig', [P,P,P,I,P], d, attrs, C.byref(conf), 1, C.byref(count))
assert count.value
pb = egl('CreatePbufferSurface',[P,P,P],d,conf,ints(0x3057,N,0x3056,N),ptr=True)
ctx = egl('CreateContext',[P,P,P,P],d,conf,None,ints(0x3098,3,0x30fb,3,0x30fd,1),ptr=True)
egl('MakeCurrent',[P,P,P,P],d,pb,pb,ctx)
def gl(name, types=(), *args, ret=None):
    return call('gl'+name,ret,types,*args)
print(' / '.join(gl('GetString',[U],p,ret=S).decode() for p in (0x1f01,0x1f02)))
def check_gl():
    err = gl('GetError',ret=U)
    if err: raise RuntimeError(f'GL error 0x{err:x}')

def status(kind, obj, param):
    ok = I()
    gl('Get'+kind+'iv',[U,U,P],obj,param,C.byref(ok))
    if not ok.value:
        text = C.create_string_buffer(16384)
        gl('Get'+kind+'InfoLog',[U,I,P,P],obj,len(text),None,text)
        raise RuntimeError(text.value.decode())

program = gl('CreateProgram',ret=U)
for fn, ty in [('Window.vert',0x8b31), ('Window.frag',0x8b30)]:
    src = (a.dir/fn).read_bytes().replace(b'/*FOUNDRY*/',(a.dir/'Foundry.glsl').read_bytes())
    if a.attribute and fn=='Window.vert':
        src=src.replace(b'#version 330 core',b'#version 330 core\n#define FOUNDRY_VARIANT_ATTRIBUTE',1)
    shader = gl('CreateShader',[U],ty,ret=U)
    gl('ShaderSource',[U,I,P,P],shader,1,C.byref(S(src)),None)
    gl('CompileShader',[U],shader)
    status('Shader',shader,0x8b81)
    gl('AttachShader',[U,U],program,shader)
    gl('DeleteShader',[U],shader)
gl('LinkProgram',[U],program)
status('Program',program,0x8b82)
gl('UseProgram',[U],program)
def loc(name):
    return gl('GetUniformLocation',[U,S],program,name.encode(),ret=I)
def uniform(name,*values):
    gl(f'Uniform{len(values)}f',[I]+[F]*len(values),loc(name),*values)
def bind(what,target=None):
    obj = U()
    gl('Gen'+what+'s',[I,P],1,C.byref(obj))
    if target is None: gl('Bind'+what,[U],obj)
    else: gl('Bind'+what,[U,U],target,obj)

bind('VertexArray')
bind('Buffer',0x8892)
verts = np.array([0,0,1,0,1,1, 0,0,1,1,0,1],np.float32)
gl('BufferData',[U,C.c_ssize_t,P,U],0x8892,verts.nbytes,verts.ctypes.data,0x88e4)
gl('EnableVertexAttribArray',[U],0)
gl('VertexAttribPointer',[U,I,U,U,I,P],0,2,0x1406,0,0,None)
if a.atlas and a.atlas.suffix=='.rgba':
    edge=math.isqrt(a.atlas.stat().st_size//4)
    if edge not in (1968,3936,7872) or a.atlas.stat().st_size!=edge*edge*4:
        raise ValueError('Expected packed Foundry RGBA data')
    rgb=np.memmap(a.atlas,dtype=np.uint8,mode='r').reshape(edge,edge,4)
elif a.atlas:
    with Image.open(a.atlas) as im:
        if im.size not in [(3936,3936),(1968,1968)] or im.mode not in ['RGB','RGBA']:
            raise ValueError(f'Expected 3936x3936 or 1968x1968 RGB(A), got {im.size} {im.mode}')
        rgb = np.asarray(im)
else:
    # Top left cyan, bottom right orange. Four wrapped pixels on each side.
    yy,xx=np.mgrid[-4:324,-4:324] % 320
    grid=(xx%32<2) | (yy%32<2)
    cell = np.full((328,328,3),[18,31,42],dtype=np.uint8)
    cell[grid]=[78,105,117]
    cell[(xx-85)**2+(yy-85)**2 < 48**2]=[37,226,240]
    cell[(abs(xx-236)<40) & (abs(yy-236)<40)]=[255,139,47]
    rgb=np.tile(cell,(12,12,1))
rgb=np.ascontiguousarray(rgb)
bind('Texture',0x0de1)
fmt=0x1907 if rgb.shape[-1]==3 else 0x1908
gl('TexImage2D',[U,I,I,I,I,I,U,U,P],0x0de1,0,fmt,rgb.shape[1],rgb.shape[0],0,fmt,0x1401,rgb.ctypes.data)
gl('GenerateMipmap',[U],0x0de1)
gl('TexParameteri',[U,U,I],0x0de1,0x2801,0x2703)
gl('Uniform1i',[I,I],loc('foundryAtlas'),0)
gl('Viewport',[I]*4,0,0,N,N)
gl('ClearColor',[F]*4,.032,.050,.073,1.)
gl('PixelStorei',[U,I],0x0d05,1)
check_gl()

def unit(x): return x/np.linalg.norm(x)
def render(coverage,yaw,tilt,skew,triangle,debug,*,progress=a.progress,depth=a.depth,tiles=a.tiles):
    # Same world axes as the Recoil example, camera up points toward -Z.
    u,v=np.array([1.,0.,0.]),np.array([skew,0.,1.])
    origin=-(u+v)/2
    normal=unit(np.array([math.tan(math.radians(yaw)),1.,math.tan(math.radians(tilt))]))
    right=unit(np.cross(-normal,[0,0,-1]))
    up=np.cross(normal,right)
    # Vary distance while holding the FOV fixed. Fit the quad to the target extent.
    points=np.array([origin,origin+u,origin+v,origin+u+v])
    focal=1/math.tan(math.radians(16))
    lo,hi=np.max(points@normal)+.05,1e5
    for _ in range(50):
        dist=(lo+hi)/2
        proj=focal*(points@np.stack([right,up]).T)/(dist-points@normal)[:,None]
        if np.max(np.ptp(proj,axis=0)) > 2*coverage: lo=dist
        else: hi=dist
    eye=normal*dist
    vp=np.eye(4)
    vp[0,:3],vp[1,:3],vp[2,:3],vp[3,:3]=focal*right,focal*up,-normal,-normal
    vp[2,3],vp[3,3]=dist-.2,dist
    vp[:2]-=np.outer((np.max(proj,axis=0)+np.min(proj,axis=0))/2,vp[3])
    mat=np.ascontiguousarray(vp.T,dtype=np.float32)
    gl('UniformMatrix4fv',[I,I,U,P],loc('uVP'),1,0,mat.ctypes.data)
    uniform('uOrigin',*origin)
    uniform('uAxisU',*u)
    uniform('uAxisV',*v)
    uniform('uEye',*eye)
    uniform('uViewport',N,N)
    uniform('uTime',a.time%8)
    f=(a.time%8)*18
    uniform('foundryStep',int(f),(int(f)+1)%144,f%1)
    uniform('uThreshold',a.threshold)
    uniform('uDepth',depth)
    uniform('uDetailedTriangle',float(a.detail_triangle))
    uniform('uTiles',tiles)
    uniform('uDebug',float(debug))
    uniform('uColor',.34,.39,.44)
    uniform('uConstruction',progress)
    uniform('uLayered',int(a.layers))
    uniform('uWaveSeconds',a.spacing)
    gl('Clear',[U],0x4000)
    def face(x,y,w,h,key,isTriangle):
        uniform('uOrigin',*(origin+x*u+y*v))
        uniform('uAxisU',*(u*w))
        uniform('uAxisV',*(v*h))
        if a.attribute:
            gl('VertexAttrib1f',[U,F],1,key)
        else:
            uniform('uVariant',key)
        uniform('uTriangle',float(isTriangle))
        gl('DrawArrays',[U,I,I],4,0,6)
    if a.panels:
        # Draw three different full windows plus two single triangles.
        face(0,0,.49,.445,0.,False)
        face(.51,0,.49,.445,.371,False)
        face(0,.465,.49,.445,.756,False)
        face(.51,.465,.49,.445,.182,True)
        face(1.,.91,-.49,-.445,.829,True)
        for i in range(12):
            face(i/12,.93,.076,.07,(i*37%101)/101,False)
    else:
        face(0.,0.,1.,1.,a.variant,triangle)
    result=np.empty((N,N,3),dtype=np.uint8)
    gl('ReadPixels',[I,I,I,I,U,U,P],0,0,N,N,0x1907,0x1401,result.ctypes.data)
    check_gl()
    return result[::-1]

result=render(a.coverage,a.yaw,a.tilt,a.skew,a.triangle,a.debug)
Image.fromarray(result).save(a.out)
print('Wrote',a.out)
if a.check:
    panels=a.panels
    a.panels=False
    if not 10<=a.threshold<N/2: raise ValueError('For --check use 10 <= threshold < size/2')
    for span,expected in [(a.threshold*.45,0),(a.threshold*1.8,1)]:
        frame=render(span/N,0,0,0,False,True)
        color=frame[N//2,N//2]
        print(f'{span:.1f} px, threshold {a.threshold}, debug RGB',*color)
        assert int(color[expected]) > int(color[1-expected])+16, 'unexpected debug color'
    detail=a.detail_triangle
    for permit in (False,True):
        a.detail_triangle=permit
        face=render(.9,0,0,0,True,True)
        color=face[N//3,N//3]
        if a.threshold < .4*N:
            assert color[int(permit)]>color[1-int(permit)]+16, 'triangle fallback failed'
    a.detail_triangle=detail
    print('Near/far and single triangle fallback checks passed')

    # Force an axial view with no parallax. In the clear part of the window
    # the assembly is identical at every unit progress. The housing can vary.
    pitch=rgb.shape[0]//12
    side=pitch*40//41
    pad=(pitch-side)//2
    width=side/(1.-2.*.045)
    native=N%2==0 and 1.26*a.threshold<width<=N
    coverage=width/N if native else .9
    def center(progress):
        frame=render(coverage,0,0,0,False,False,progress=progress,depth=0.,tiles=1.)
        half=side//4 if native else N//5
        crop=slice(N//2-half,N//2+half)
        return frame[crop,crop]
    fixed=center(0.)
    assert np.array_equal(fixed,center(1.)), 'unit progress changes the assembly'
    print('Progress independence passed')
    if native and not a.variant:
        # The unoccluded material has a 1:1 test region. Above, the progress
        # independence test used the complete moving assembly.
        layers=a.layers
        a.layers=False
        fixed=center(0.)
        a.layers=layers
        # Compare opaque texels directly at 1:1, excluding the rim shadow.
        def patch(index):
            y,x=divmod(index%144,12)
            y,x=y*pitch+pad+side//4,x*pitch+pad+side//4
            return rgb[y:y+side//2,x:x+side//2]
        f=(a.time%8)*18
        left,right=patch(int(f)),patch(int(f)+1)
        ref=(left[:,:,:3]*(1-f%1)+right[:,:,:3]*(f%1))*[.994,.997,1.]
        error=np.abs(ref-fixed)
        if rgb.shape[-1]==4:
            error=error[(left[:,:,3]==255)&(right[:,:,3]==255)]
        if error.size:
            assert error.max()<=2., f'opaque texel mismatch up to {error.max():.2f}'
            print('Source-frame mapping passed on',error.size//3,'opaque texels')

    a.panels=panels

if a.movie:
    import subprocess
    if N % 2:
        raise ValueError('H.264 output needs an even --size')
    period=8*a.fps
    def draw_at(i):
        # The camera and the entire baked assembly share one period.
        a.time=i/a.fps
        phi=2*math.pi*(i%period)/period
        return render(a.coverage,a.yaw+7*math.sin(phi),
                      a.tilt+3*math.sin(2*phi),a.skew,a.triangle,a.debug)
    fs=['ffmpeg','-loglevel','error','-y','-f','rawvideo','-video_size',f'{N}x{N}',
        '-pixel_format','rgb24','-framerate',str(a.fps),'-i','pipe:0',
        '-vf','scale=out_color_matrix=bt709,format=yuv420p','-an','-c:v','libx264',
        '-preset','veryfast','-crf','16','-colorspace','bt709','-color_trc','bt709',
        '-color_primaries','bt709','-threads','3','-movflags','+faststart',str(a.movie)]
    first=draw_at(0)
    cuts=[]
    def delta(a,b):
        return np.abs(a[::3,::3].astype(np.int16)-b[::3,::3]).mean()
    with subprocess.Popen(fs,stdin=subprocess.PIPE) as pipe:
        previous=None
        for i in range(period):
            frame=draw_at(i) if i else first
            if previous is not None:
                cuts.append(delta(frame,previous))
            previous=frame
            pipe.stdin.write(np.ascontiguousarray(frame).data)
            if i%a.fps==0:
                print(f'{i//a.fps} s',flush=True)
        pipe.stdin.close()
        if pipe.wait()!=0:
            raise RuntimeError('FFmpeg encode failed')
    # Evaluate the next instant without appending a duplicate first frame.
    for i in (0,period//4,period//2,period*3//4):
        if not np.array_equal(draw_at(i),draw_at(i+period)):
            raise ValueError(f'Pixel mismatch at frame {i} after one cycle')
    seam=delta(previous,first)
    print(f'Four phase checks passed. Wrap {seam:.3f}, median {np.median(cuts):.3f}, max {max(cuts):.3f}')
    if seam>1.5*max(cuts):
        raise ValueError('Excess motion at the join')
