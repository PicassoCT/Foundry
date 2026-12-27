#!/usr/bin/env python3
"""Exercise both traveling fronts in the actual window shader via probe.py.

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


def check(draw, signs, seconds):
    spacing = seconds / 8
    plain = draw(0, False)
    n = len(plain)
    y, x = (np.indices((n, n)) + .5) / n
    inside = (x > .14) & (x < .86) & (y > .14) & (y < .86)
    assert np.ptp(plain[inside]) < 4, 'plain atlas unexpectedly contains wave geometry'
    hits = {'amber': 0, 'cyan': 0}
    visible = []
    for j, sign in enumerate(signs):
        frame = 9*j
        image = draw(frame, spacing=seconds)
        assert np.array_equal(image, draw(frame+144, spacing=seconds)), f'loop mismatch at {frame}'
        age = (frame/144 + .23 - x + .18*(y-.5)) % 1
        r, g, b = image.transpose(2, 0, 1)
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
    print(f"{seconds:.2f} s spacing, tracked fronts at {hits['amber']} amber and {hits['cyan']} cyan positions.")
    print(f'Live machinery visible through {min(visible):.0%}–{max(visible):.0%} of the covered area.')
    print(f'{len(visible)} pulse and {len(signs)} loop checks passed.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        draw, signs = load_probe(Path(tmp))
        for seconds in (3.84, 2.56, 4.96):
            check(draw, signs, seconds)
