#!/usr/bin/env python3
"""Exercise the two traveling heads and the returning hex ripple via probe.py.

A gray test atlas isolates the rails. Sixteen marked frames briefly change
brightness, so a moving overlay cannot stand in for live machinery underneath.
Requires the same Python packages and offscreen OpenGL support as probe.py.
"""
from pathlib import Path
import runpy
import sys
import tempfile

import numpy as np
from PIL import Image


def load_probe(work):
    # Every ninth frame is neutral. Only its immediate successor carries a
    # pulse. This sequence also distinguishes a four-second offset copy.
    signs = np.array([1, -1, 1, 1, -1, -1, 1, -1, -1, 1, 1, -1, 1, -1, -1, 1])
    # Opposite signs on the left and right catch a reoriented lower copy.
    cells = np.full((144, 2), 146, dtype=np.uint8)
    cells[1::9, 0] = 146 + signs * 96
    cells[1::9, 1] = 146 - signs * 96
    pixels = cells.reshape(12, 24).repeat(164, axis=0).repeat(82, axis=1)
    atlas = work / 'pulses.png'
    Image.fromarray(pixels).convert('RGB').save(atlas)

    # Reuse a single EGL context. Keep all probe output in the temporary folder.
    driver = Path(__file__).with_name('probe.py')
    args = sys.argv
    try:
        sys.argv = [str(driver), str(atlas), '--out', str(work / 'test.png'),
                    '--size', '384', '--layers', '--progress', '1', '--depth', '0']
        probe = runpy.run_path(str(driver))
    finally:
        sys.argv = args

    def draw(frame, layered=True, spacing=3.84):
        probe['a'].spacing = spacing
        probe['a'].time = frame / 18
        probe['a'].layers = layered
        rgb = probe['render'](1, 0, 0, 0, False, False)
        return rgb.astype(np.float32)

    return draw, signs


def hex_centers(x, y):
    """Nearest centers of the two interleaved rows of the triangular lattice."""
    q = np.stack((x, y), axis=-1)*25
    step = np.array([1., np.sqrt(3.)])
    a = np.rint(q/step)*step
    b = (np.rint(q/step-.5)+.5)*step
    def dist(p):
        return np.sum((p-q)**2, axis=-1, keepdims=True)
    centers = np.where(dist(a) < dist(b), a, b)/25
    return centers[..., 0], centers[..., 1]


def check_return(samples, spacing):
    # A quiet, neutral input isolates the copper edge of each lifted plate.
    # Compute its observed timing, including samples outside the expected
    # crest, to catch a second flash or a row that stays hot after settling.
    assert samples, 'no warm hex edges behind the cyan front'
    phase, age = np.concatenate(samples, axis=1)
    start = .10 + .58*(1-phase)
    hit = ((age-spacing)/(1-spacing)-start)/.265
    assert ((hit > 0) & (hit < 1)).mean() > .92, 'hexes lit beyond their single stroke'
    assert (hit > 1.1).mean() < .02, 'settled hexes remain hot'
    assert .12 < np.median(hit) < .75, 'hex lift out of phase'

    # Each strip spans 1/5 of the panel. Undo the cyan head's time of
    # arrival within that strip before fitting the observed crest in time.
    # A negative slope means the right-hand cells lift before their left
    # neighbors, even though the two main heads travel to the right.
    expected = .83/5 - .58*(1-spacing)
    observed = np.polyfit(phase, age + .83/5*phase, 1)[0]
    assert observed < -.01 and abs(observed-expected) < .05, 'wrong ripple direction or speed'
    print(f'Copper crest moves left in {-8*observed:.2f} s per strip, then settles.')


def check(draw, signs, seconds):
    spacing = seconds / 8
    plain = draw(0, False)
    n = len(plain)
    y, x = (np.indices((n, n)) + .5) / n
    # Exclude the overhead gantry, casing and wall highlights.
    inside = (x > .14) & (x < .86) & (y > .21) & (y < .86)
    cx, cy = hex_centers(x, y)
    row = 2*np.pi*cy
    phase = (5*cx + .27*np.sin(row) + .09*np.sin(2*row) - .16*cy) % 1
    assert np.ptp(plain[inside]) < 4, 'plain atlas unexpectedly contains wave geometry'
    hits = {'amber': 0, 'cyan': 0}
    crest = []
    visible = []
    for j, sign in enumerate(signs):
        frame = 9*j
        image = draw(frame, spacing=seconds)
        assert np.array_equal(image, draw(frame+144, spacing=seconds)), f'loop mismatch at {frame}'
        age = (frame/144 - .83*x + .17*y - .021) % 1
        r, g, b = image.transpose(2, 0, 1)
        cell_age = (frame/144 - .83*cx + .17*cy - .021) % 1
        behind = inside & (age > spacing+.06) & (age < .93)
        hot = behind & (r > b+24) & (r > g+10)
        if hot.sum() > .0005*n*n:
            crest.append(np.stack((phase[hot], cell_age[hot])))
        for name, center, signal in [('amber', 0., np.minimum(r-b, 2*(g-b))),
                                     ('cyan', spacing, np.minimum(b-r, g-r))]:
            distance = abs((age-center+.5) % 1 - .5)
            near = inside & (distance < .026)
            if near.sum() < .02*n*n:
                continue  # This rail is passing under the edge of the casing.
            amount = (signal[near] > 55).mean()
            away = (signal[inside & (distance > .07)] > 55).mean()
            assert amount > away+.03, f'{name} front missing or misplaced at {frame}'
            hits[name] += 1

        active = inside & (age > .08) & (age < spacing-.09)
        covered = inside & (age > spacing+.14) & (age < .93)
        if min(active.sum(), covered.sum()) < .015*n*n:
            continue
        assert image[covered].mean() < image[active].mean()-14, f'no descent at {frame}'
        # The pulse must be visible at the same instant in the open region
        # and through slots in the grille, while the steel itself stays opaque.
        change = (draw(frame+1, spacing=seconds) - image).mean(axis=-1) * sign
        change[x > .5] *= -1
        # The lower deck moves a little in X. Exclude the center transition.
        test = covered & (abs(x-.5) > .04)
        assert (change[test] < -12).mean() < .025, f'lower source mismatch at {frame}'
        assert np.median(change[active]) > 50, f'upper deck lost its clock at {frame}'
        through = (change[test] > 12).mean()
        assert .08 < through < .94, f'lower deck frozen or uncovered at {frame}'
        visible.append(through)

    assert min(hits.values()) >= 8, 'too few unoccluded rail observations'
    assert len(crest) >= 6, 'return wave missing or too faint'
    check_return(crest, spacing)
    print(f"{seconds:.2f} s spacing, tracked fronts at {hits['amber']} amber and {hits['cyan']} cyan positions.")
    print(f'Live machinery visible through {min(visible):.0%}–{max(visible):.0%} of the covered area.')
    print(f'{len(visible)} pulse and {len(signs)} loop checks passed.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        draw, signs = load_probe(Path(tmp))
        for seconds in (3.84, 2.56, 4.96):
            check(draw, signs, seconds)
