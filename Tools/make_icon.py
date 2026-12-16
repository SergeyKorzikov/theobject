"""Application icon: the projection of a hypercube standing in a quiet grey room.  usage: python make_icon.py OUT.png"""
import sys

import cairocffi as cairo
import numpy as np
import cv2

S = 1024


def plate():
    """Rounded plate with the light of a room: a bright wall, a darker floor, a soft pool of light."""
    y, x = np.mgrid[0:S, 0:S].astype(np.float32) / S
    wall = .30 + .42 * np.exp(-((x - .40) ** 2 / .11 + (y - .22) ** 2 / .16))
    floor = .20 + .30 * np.exp(-((x - .52) ** 2 / .06 + (y - .86) ** 2 / .012))
    t = 1 / (1 + np.exp(-(y - .735) * 260))
    g = wall * (1 - t) + floor * t
    g *= 1 - .35 * np.clip(np.hypot(x - .5, y - .5) - .35, 0, 1)
    rgb = np.stack([g * 1.02, g, g * .955], -1)
    # fine grain of concrete
    rng = np.random.default_rng(3)
    n = cv2.GaussianBlur(rng.standard_normal((S, S)).astype(np.float32), (0, 0), 1.1) + 2.2 * cv2.GaussianBlur(rng.standard_normal((S, S)).astype(np.float32), (0, 0), 14)
    return np.clip(rgb * (1 + .022 * n[..., None]), 0, 1)


def edges():
    """Hypercube turned in two planes, projected from R4 to R3 and then to the picture."""
    v = np.array([[(i >> k & 1) * 2 - 1 for k in range(4)] for i in range(16)], float)

    def turn(a, i, j):
        m = np.eye(4)
        m[i, i] = m[j, j] = np.cos(a)
        m[i, j], m[j, i] = -np.sin(a), np.sin(a)
        return m
    p = v @ turn(np.radians(0), 0, 3).T @ turn(np.radians(0), 2, 3).T
    w = 3.1 / (3.1 - p[:, 3])
    q = p[:, :3] * w[:, None] * .78
    a, b = np.radians(31), np.radians(-19)
    r = np.array([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]])
    r = np.array([[1, 0, 0], [0, np.cos(b), -np.sin(b)], [0, np.sin(b), np.cos(b)]]) @ r
    q = q @ r.T
    d = 8.5 / (8.5 + q[:, 2])
    s = np.stack([.5 + q[:, 0] * d * .205, .475 - q[:, 1] * d * .205], -1) * S
    e = [(i, i | 1 << k, k) for i in range(16) for k in range(4) if not i >> k & 1]
    return s, q[:, 2], e


def lines(width, alpha):
    surface = cairo.ImageSurface(cairo.FORMAT_A8, S, S)
    c = cairo.Context(surface)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    s, z, e = edges()
    for i, j, k in sorted(e, key=lambda t: -(z[t[0]] + z[t[1]])):
        near = np.clip(.5 - (z[i] + z[j]) * .16, .25, 1)
        c.set_line_width(width * (.72 + .5 * near) * (.62 if k == 3 else 1))
        c.set_source_rgba(1, 1, 1, alpha * (.45 + .55 * near) * (.62 if k == 3 else 1))
        c.move_to(*s[i])
        c.line_to(*s[j])
        c.stroke()
    a = np.frombuffer(surface.get_data(), np.uint8).reshape(S, surface.get_stride())[:, :S]
    return a.astype(np.float32) / 255


def main():
    rgb = plate()
    core = lines(13, 1)
    glow = cv2.GaussianBlur(core, (0, 0), 16) * .75 + cv2.GaussianBlur(core, (0, 0), 60) * 1.1
    rgb = rgb + glow[..., None] * np.array([.92, .97, 1.0]) * .55
    rgb = rgb * (1 - core[..., None]) + core[..., None] * np.array([1, .995, .98])
    # light of the figure on the floor
    flip = cv2.GaussianBlur(cv2.flip(core, 0), (0, 0), 22)
    rgb[int(S * .735):] += (flip[int(S * .735) - int(S * .30):S - int(S * .30)] * .22)[..., None]
    mask = cairo.ImageSurface(cairo.FORMAT_A8, S, S)
    c = cairo.Context(mask)
    m, r = S * .098, S * .185
    x0, y0, x1, y1 = m, m, S - m, S - m
    c.new_path()
    for cx, cy, a in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        c.arc(cx, cy, r, np.radians(a), np.radians(a + 90))
    c.close_path()
    c.fill()
    alpha = np.frombuffer(mask.get_data(), np.uint8).reshape(S, mask.get_stride())[:, :S].astype(np.float32) / 255
    shade = cv2.GaussianBlur(np.roll(alpha, 10, 0), (0, 0), 14) * .38
    out_a = alpha + shade * (1 - alpha)
    inner = cv2.resize((np.clip(rgb, 0, 1) * 255).astype(np.uint8), (int(x1 - x0), int(y1 - y0)), interpolation=cv2.INTER_AREA)
    full = np.zeros((S, S, 3), np.float32)
    full[int(y0):int(y0) + inner.shape[0], int(x0):int(x0) + inner.shape[1]] = inner / 255
    color = full * alpha[..., None] / np.maximum(out_a, 1e-4)[..., None]
    out = np.dstack([color[..., ::-1], out_a])
    cv2.imwrite(sys.argv[1], (np.clip(out, 0, 1) * 255).astype(np.uint8))


if __name__ == "__main__":
    main()
