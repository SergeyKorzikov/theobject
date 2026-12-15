"""Builds the engine texture sets from CC0 downloads and from authored height fields.

Outputs SourceAssets/Textures/T_<set>_{BC,N,ORM}.jpg  (BC sRGB, N DirectX green, ORM = AO / roughness / metallic linear).
Usage: python prepare_textures.py <folder with unpacked ambientCG archives>
"""
import pathlib
import sys

import cv2
import numpy as np

OUT = pathlib.Path(__file__).resolve().parents[1] / 'SourceAssets' / 'Textures'
Q = [int(cv2.IMWRITE_JPEG_QUALITY), 92]


def lin(c):
    c = c.astype(np.float32) / 255
    return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def srgb(c):
    c = np.clip(c, 0, 1)
    return np.round(np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055) * 255).astype(np.uint8)


def save(name, bc, n, orm):
    OUT.mkdir(parents=True, exist_ok=True)
    cv2.imwrite(str(OUT / f'T_{name}_BC.jpg'), bc[..., ::-1], Q)
    cv2.imwrite(str(OUT / f'T_{name}_N.jpg'), n[..., ::-1], [Q[0], 95])
    cv2.imwrite(str(OUT / f'T_{name}_ORM.jpg'), orm[..., ::-1], Q)
    print(name, bc.shape, 'mean linear albedo', lin(bc).reshape(-1, 3).mean(0).round(3))


def external(src, name, folder, target, size=2048, sat=0.35, contrast=1.0, rough_mean=None, rough_gain=1.0, metal=0.0, square=True, flatten=0.0):
    d = src / folder
    stem = folder[2:]
    r = lambda k: cv2.imread(str(d / f'{stem}_{k}.jpg'))
    c = r('Color')[..., ::-1]
    n = r('NormalDX')[..., ::-1]
    ro = r('Roughness')[..., 0].astype(np.float32) / 255
    ao = r('AmbientOcclusion')
    ao = np.ones_like(ro) if ao is None else ao[..., 0].astype(np.float32) / 255
    if square and c.shape[0] != c.shape[1]:
        # half height sheet: repeat to a square so that one tile size drives both axes
        c, n, ro, ao = (np.concatenate([a, a], 0) for a in (c, n, ro, ao))
    if c.shape[0] != size:
        c, n, ro, ao = (cv2.resize(a, (size, size), interpolation=cv2.INTER_AREA) for a in (c, n, ro, ao))
    L = lin(c)
    g = L.mean(-1, keepdims=True)
    L = g + (L - g) * sat
    if flatten > 0:
        # remove recognisable large blotches, they repeat every tile
        k = size // 4
        big = np.pad(L, ((k, k), (k, k), (0, 0)), mode='wrap')
        low = cv2.GaussianBlur(big, (0, 0), size / 45)[k:-k, k:-k]
        L = L * (low.mean((0, 1)) / low) ** flatten
    m = L.reshape(-1, 3).mean(0)
    L = (L / m - 1) * contrast + 1
    L = L * np.array(target, np.float32)
    if rough_mean is not None:
        ro = np.clip((ro - ro.mean()) * rough_gain + rough_mean, .02, 1)
    orm = np.stack([ao, ro, np.full_like(ro, metal)], -1)
    save(name, srgb(L), n, np.round(orm * 255).astype(np.uint8))


def normal_from_height(h, span_m, strength=1.0):
    """DirectX convention: green decreases where the surface faces the top of the image."""
    n = h.shape[0]
    px = span_m / n
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (2 * px) * strength
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / (2 * px) * strength   # positive: rises towards the bottom
    v = np.stack([-dx, -dy, np.ones_like(h)], -1)
    v /= np.linalg.norm(v, axis=-1, keepdims=True)
    return np.round((v * .5 + .5) * 255).astype(np.uint8)


def noise(n, cells, rng):
    """Periodic value noise."""
    g = rng.random((cells, cells)).astype(np.float32)
    x = (np.arange(n) + .5) / n * cells
    i = np.floor(x).astype(int)
    f = x - i
    f = f * f * (3 - 2 * f)
    a, b = i % cells, (i + 1) % cells
    top = g[a][:, a] * (1 - f)[None, :] + g[a][:, b] * f[None, :]
    bot = g[b][:, a] * (1 - f)[None, :] + g[b][:, b] * f[None, :]
    return top * (1 - f)[:, None] + bot * f[:, None]


def worley(n, cells, rng):
    """Periodic distance to the nearest and second nearest feature point (cell units)."""
    p = rng.random((cells, cells, 2)).astype(np.float32)
    ys, xs = np.mgrid[0:n, 0:n].astype(np.float32)
    x, y = (xs + .5) / n * cells, (ys + .5) / n * cells
    ix, iy = np.floor(x).astype(int), np.floor(y).astype(int)
    d1 = np.full((n, n), 9., np.float32)
    d2 = d1.copy()
    for oy in (-1, 0, 1):
        for ox in (-1, 0, 1):
            cx, cy = ix + ox, iy + oy
            q = p[cy % cells, cx % cells]
            d = np.hypot(cx + q[..., 0] - x, cy + q[..., 1] - y)
            d2 = np.where(d < d1, d1, np.minimum(d2, d))
            d1 = np.minimum(d1, d)
    return d1, d2


def leather(n, rng):
    d1, d2 = worley(n, 150, rng)
    cracks = np.clip((d2 - d1) * 3.0, 0, 1)
    return cracks * .00022 + (noise(n, 24, rng) + .5 * noise(n, 61, rng)) * .0006


def quilt():
    """1.2 m: two by two stitched panels, each split into eight puffed triangles (U01)."""
    n = 2048
    rng = np.random.default_rng(601)
    ys, xs = np.mgrid[0:n, 0:n].astype(np.float32)
    u, v = (xs + .5) / n * 1.2, (ys + .5) / n * 1.2
    c = .30
    a, b = (u / c) % 1, (v / c) % 1
    # distances to the seams in metres
    d = np.minimum.reduce([np.minimum(a, 1 - a) * c, np.minimum(b, 1 - b) * c, np.abs(a - b) * c / np.sqrt(2), np.abs(a + b - 1) * c / np.sqrt(2),
                           np.abs(a - .5) * c, np.abs(b - .5) * c])
    puff = 1 - np.exp(-d / .012)
    h = .016 * puff + .006 * np.clip(d / .05, 0, 1)
    stitch = np.exp(-(d / .0016) ** 2)
    h -= .0015 * stitch
    # panel joints every 0.6 m with rounded piping
    pa, pb = (u / .6) % 1, (v / .6) % 1
    e = np.minimum(np.minimum(pa, 1 - pa), np.minimum(pb, 1 - pb)) * .6
    pipe = np.clip(1 - (e / .009) ** 2, 0, 1) ** .5
    h = np.where(e < .012, .012 * pipe - .004, h)
    h += leather(n, rng) * (1 - stitch * .5)
    ao = np.clip(.35 + .65 * (1 - np.exp(-d / .018)), 0, 1) * np.clip(e / .02 + .4, 0, 1)
    ro = np.clip(.44 + .10 * (noise(n, 9, rng) - .5) + .08 * stitch, 0, 1)
    tone = .019 * (.85 + .3 * noise(n, 13, rng)) * (.75 + .25 * ao)
    bc = np.stack([tone, tone * 1.10, tone * 1.18], -1)
    save('RubberPanel', srgb(bc), normal_from_height(h, 1.2), np.round(np.stack([ao, ro, np.zeros_like(ro)], -1) * 255).astype(np.uint8))


def squares():
    """1.2 m: four soft square cushions with wrinkles pulled towards the corners (U01)."""
    n = 2048
    rng = np.random.default_rng(733)
    ys, xs = np.mgrid[0:n, 0:n].astype(np.float32)
    u, v = (xs + .5) / n * 1.2, (ys + .5) / n * 1.2
    a, b = (u / .6) % 1, (v / .6) % 1
    e = np.minimum(np.minimum(a, 1 - a), np.minimum(b, 1 - b)) * .6
    h = .022 * (1 - np.exp(-e / .030))
    r = np.hypot(a - .5, b - .5)
    th = np.arctan2(b - .5, a - .5)
    corner = np.clip((np.minimum(np.minimum(np.hypot(a, b), np.hypot(1 - a, b)), np.minimum(np.hypot(a, 1 - b), np.hypot(1 - a, 1 - b)))) / .33, 0, 1)
    wr = np.sin(th * 34 + 5 * noise(n, 18, rng)) * np.sin(th * 13 + 2)
    h += .0016 * wr * (1 - corner) * np.clip(e / .03, 0, 1)
    pipe = np.clip(1 - (e / .008) ** 2, 0, 1) ** .5
    h = np.where(e < .011, .011 * pipe - .003, h)
    h += leather(n, rng) + .0022 * noise(n, 11, rng)
    ao = np.clip(.40 + .60 * (1 - np.exp(-e / .030)), 0, 1)
    ro = np.clip(.42 + .12 * (noise(n, 7, rng) - .5) + .05 * r, 0, 1)
    tone = .018 * (.85 + .3 * noise(n, 11, rng)) * (.75 + .25 * ao)
    bc = np.stack([tone, tone * 1.08, tone * 1.16], -1)
    save('RubberSquare', srgb(bc), normal_from_height(h, 1.2), np.round(np.stack([ao, ro, np.zeros_like(ro)], -1) * 255).astype(np.uint8))


def formwork():
    """4 x 4 m sheet: 2 x 1 m casting boards, 4 mm joints, conical tie holes, slight tone steps between boards.
    BC is a neutral multiplier (0.5 grey = 1.0), it is laid over any concrete."""
    n = 2048
    rng = np.random.default_rng(77)
    ys, xs = np.mgrid[0:n, 0:n].astype(np.float32)
    u, v = (xs + .5) / n * 4, (ys + .5) / n * 4
    e = np.minimum(np.minimum(u % 2, 2 - u % 2), np.minimum(v % 1, 1 - v % 1))
    joint = np.exp(-(e / .0042) ** 2)
    h = -.0022 * joint + .0006 * np.exp(-((e - .010) / .006) ** 2)
    hx = np.abs((u % 2 + .3333) % .6667 - .3333)
    hy = np.abs((v % 1 + .25) % .5 - .25)
    d = np.hypot(hx, hy)
    hole = np.clip((.019 - d) / .005, 0, 1)
    rim = np.exp(-((d - .0225) / .0035) ** 2)
    h += -.010 * hole + .0004 * rim
    board = rng.uniform(-1, 1, (4, 2))[(v).astype(int) % 4, (u / 2).astype(int) % 2]
    cloud = noise(n, 5, rng) * .6 + noise(n, 13, rng) * .4 - .5
    drip = cv2.GaussianBlur(rng.random((n, n)).astype(np.float32), (0, 0), sigmaX=5, sigmaY=90)
    drip = (drip - drip.mean()) / drip.std()
    k = 1 + .045 * board + .10 * cloud + .018 * drip - .34 * joint - .62 * hole - .05 * np.exp(-e / .03)
    ao = np.clip(1 - .45 * joint - .75 * hole, 0, 1)
    ro = np.clip(.5 + .06 * cloud + .05 * board + .1 * joint, 0, 1)
    g = np.clip(k * .5, 0, 1)
    bc = np.round(np.repeat(g[..., None], 3, -1) * 255).astype(np.uint8)
    save('Formwork', bc, normal_from_height(h, 4.0, .8), np.round(np.stack([ao, ro, np.zeros_like(ro)], -1) * 255).astype(np.uint8))


def flat():
    n = 64
    save('Flat', np.full((n, n, 3), 255, np.uint8), np.dstack([np.full((n, n), 128, np.uint8), np.full((n, n), 128, np.uint8), np.full((n, n), 255, np.uint8)]),
         np.dstack([np.full((n, n), 255, np.uint8), np.full((n, n), 128, np.uint8), np.zeros((n, n), np.uint8)]))


if __name__ == '__main__':
    src = pathlib.Path(sys.argv[1])
    external(src, 'ConcreteLight', 'x_Concrete034_2K-JPG', (.40, .392, .368), rough_mean=.5, rough_gain=1.4, contrast=1.0, flatten=.4)
    external(src, 'ConcreteWall', 'x_Concrete016_2K-JPG', (.315, .318, .308), sat=.25, rough_mean=.5, rough_gain=.5, contrast=1.15, flatten=.94)
    external(src, 'ConcreteDark', 'x_Concrete017_2K-JPG', (.135, .143, .146), sat=.35, rough_mean=.5, rough_gain=.6, contrast=.85, flatten=.6)
    external(src, 'Plaster', 'x_Plaster001_2K-JPG', (.687, .658, .605), sat=.5, rough_mean=.5, rough_gain=1.0, contrast=.55)
    external(src, 'MetalBrushed', 'x_Metal009_1K-JPG', (.297, .306, .316), size=1024, sat=.5, rough_mean=.5, rough_gain=1.2, metal=1.0)
    external(src, 'MetalDark', 'x_Metal038_1K-JPG', (.118, .121, .122), size=1024, sat=.5, rough_mean=.5, rough_gain=1.4, metal=1.0)
    quilt()
    squares()
    formwork()
    flat()
