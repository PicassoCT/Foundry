"""Validate the shipped texture's wrapped borders, stagger and loop step."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image


def check(path):
    with Image.open(path) as image:
        pixels = np.asarray(image)
    size, width, channels = pixels.shape
    assert width == size and size in (1968, 3936)
    pitch = size // 12
    gutter = pitch // 82
    tiles = pixels.reshape(12, pitch, 12, pitch, channels)
    tiles = tiles.transpose(0, 2, 1, 3, 4).reshape(144, pitch, pitch, channels)
    inside = tiles[:, gutter:-gutter, gutter:-gutter]
    delta = []
    for i, frame in enumerate(inside):
        wrapped = np.pad(frame, ((gutter, gutter), (gutter, gutter), (0, 0)), mode='wrap')
        assert np.array_equal(tiles[i], wrapped), f'bad wrap padding on frame {i}'
        for strip in (inside[:, :gutter], inside[:, -gutter:],
                      inside[:, :, :gutter], inside[:, :, -gutter:]):
            assert np.array_equal(strip[i], strip[i-36]), f'phase mismatch on frame {i}'
        delta.append(np.abs(frame.astype(np.int16)-inside[i-1]).mean())
    assert min(delta) > 0, 'unexpected duplicate frame'
    assert delta[0] <= 1.5 * max(delta[1:]), 'excessive change across the loop'
    print(f'{path} passed. Mean absolute change at wrap {delta[0]:.3f}, '
          f'median {np.median(delta):.3f}, peak {max(delta):.3f}')


if __name__ == '__main__':
    root = Path(__file__).resolve().parents[1]
    for path in sys.argv[1:] or sorted(root.glob('**/Foundry-RGB*.png')):
        check(path)
