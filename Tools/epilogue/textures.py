"""Ground and rock colours of the epilogue from CC0 photo sets of Poly Haven.  usage: python textures.py PH_DIR ATLAS.png"""
import pathlib
import shutil
import sys

import cv2
import numpy as np

SRC = pathlib.Path(sys.argv[1])
OUT = pathlib.Path(__file__).resolve().parents[2] / 'SourceAssets' / 'Textures'


def lin(c):
    c = c.astype(np.float32) / 255
    return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def srgb(c):
    c = np.clip(c, 0, 1)
    return np.round(np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055) * 255).astype(np.uint8)


def make(name, color, ao, size, target, sat, contrast=1.0, flat=0.6):
    """The occlusion of the surface is multiplied into the colour: the place has no normal maps, its light is baked."""
    c = lin(cv2.imread(str(SRC / color))[..., ::-1])
    if ao:
        a = cv2.imread(str(SRC / ao))[..., 0].astype(np.float32) / 255
        c = c * cv2.resize(a, (c.shape[1], c.shape[0]))[..., None]
    c = cv2.resize(c, (size, size), interpolation=cv2.INTER_AREA)
    g = c.mean(-1, keepdims=True)
    c = g + (c - g) * sat
    k = size // 4
    low = cv2.GaussianBlur(np.pad(c, ((k, k), (k, k), (0, 0)), mode='wrap'), (0, 0), size / 24)[k:-k, k:-k]
    c = c * (low.mean((0, 1)) / low) ** flat                 # large blotches would repeat with every tile
    m = c.reshape(-1, 3).mean(0)
    c = np.clip((c / m - 1) * contrast + 1, 0.02, 6) * np.array(target, np.float32)
    cv2.imwrite(str(OUT / ('T_%s_BC.jpg' % name)), srgb(c)[..., ::-1], [int(cv2.IMWRITE_JPEG_QUALITY), 91])
    print(name, size, c.reshape(-1, 3).mean(0).round(3))


make('SiteAsphalt', 'tex/clean_asphalt_diffuse_2k.jpg', 'tex/clean_asphalt_ao_2k.jpg', 2048, (.118, .122, .128), .5, 1.1)
make('SiteSoil', 'tex/forest_ground_04_diffuse_2k.jpg', 'tex/forest_ground_04_ao_2k.jpg', 2048, (.118, .090, .066), .8)
make('SiteGrass', 'tex/sparse_grass_diffuse_2k.jpg', 'tex/sparse_grass_ao_2k.jpg', 2048, (.070, .079, .032), .9)
make('SiteGravel', 'tex/brown_mud_rocks_01_diffuse_2k.jpg', 'tex/brown_mud_rocks_01_ao_2k.jpg', 1024, (.255, .245, .225), .45)
make('SiteRock', 'boulder_01/textures/boulder_01_diff_1k.jpg', None, 1024, (.22, .205, .185), .6, 1.0, 0.0)
if len(sys.argv) > 2:
    shutil.copy(sys.argv[2], OUT / 'T_SiteTrees_BCA.png')
