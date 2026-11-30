"""Texturas de detalle procedurales (en gris, que se repiten sin costuras) y sus mapas de normales.

No llevan color: el color sale del material o del color de vértice, y la textura solo añade
la veta de la madera, el tejido de la tela, las fibras del papel... Así se puede cambiar la paleta
sin rehacer texturas. Se guardan en Art/Textures como T_<Tipo>_H.png (detalle) y
T_<Tipo>_N.png (normales, formato DirectX/Unreal: verde invertido).
"""

import os

import numpy as np
import bpy

SIZE = 512

# tipo: (repeticiones por metro, fuerza del detalle en el color, fuerza del relieve)
KINDS = {  # (repeticiones, fuerza del color, fuerza del relieve): algo más marcado para un acabado más real
    "wood": (1.0, 0.2, 0.45),
    "fabric": (8.0, 0.22, 0.6),
    "knit": (5.0, 0.24, 0.7),
    "paper": (3.0, 0.14, 0.3),
    "cardboard": (2.5, 0.26, 0.55),
    "wallpaper": (1.0, 0.18, 0.3),
    "plaster": (1.5, 0.14, 0.35),
    "metal": (3.0, 0.18, 0.25),
    "fur": (6.0, 0.28, 0.8),
    "skin": (3.0, 0.03, 0.03),
    "ghost": (2.0, 0.25, 0.1),
}


def _noise(rng, size, falloff=2.0, lo=1, hi=None):
    """Ruido que se repite: espectro aleatorio filtrado y FFT inversa."""
    fx = np.fft.fftfreq(size) * size
    kx, ky = np.meshgrid(fx, fx)
    k = np.sqrt(kx ** 2 + ky ** 2)
    k[0, 0] = 1
    amp = 1.0 / (k ** falloff)
    if lo:
        amp[k < lo] = 0
    if hi:
        amp[k > hi] = 0
    ph = rng.uniform(0, 2 * np.pi, (size, size))
    spec = amp * np.exp(1j * ph)
    img = np.real(np.fft.ifft2(spec))
    img -= img.min()
    img /= max(img.max(), 1e-9)
    return img


def _norm(a):
    a = a - a.min()
    return a / max(a.max(), 1e-9)


def height(kind, size=SIZE, seed=1):
    rng = np.random.default_rng(seed)
    u = np.linspace(0, 1, size, endpoint=False)
    x, y = np.meshgrid(u, u)
    if kind == "wood":
        warp = _noise(rng, size, 2.2, 1, 40) * 6.0
        rings = np.sin((y * 9 + warp * 0.5 + _noise(rng, size, 1.6, 2, 120) * 0.6) * 2 * np.pi)
        fine = _noise(rng, size, 0.8, 30, None)
        h = 0.55 + 0.3 * rings * 0.5 + 0.25 * (fine - 0.5)
        # vetas finas a lo largo de X
        streak = _noise(np.random.default_rng(seed + 7), size, 1.0, 4, None)
        h += 0.06 * np.sin(y * 2 * np.pi * 90 + streak * 8)
    elif kind == "fabric":
        warp = np.sin(x * 2 * np.pi * 32) * 0.5 + 0.5
        weft = np.sin(y * 2 * np.pi * 32) * 0.5 + 0.5
        check = (np.floor(x * 32) + np.floor(y * 32)) % 2
        h = np.where(check > 0, warp, weft) * 0.7 + 0.3 * _noise(rng, size, 1.0, 20, None)
    elif kind == "knit":
        vx = np.abs(np.sin(x * 2 * np.pi * 16))
        vy = (y * 24 + np.abs(((x * 16) % 1) - 0.5) * 1.2) % 1
        h = (1 - np.abs(vy - 0.5) * 2) * 0.7 * vx ** 0.3 + 0.3 * _noise(rng, size, 1.2, 10, None)
    elif kind == "paper":
        h = 0.6 * _noise(rng, size, 1.5, 2, None) + 0.4 * _noise(rng, size, 0.6, 60, None)
    elif kind == "cardboard":
        flutes = np.sin(x * 2 * np.pi * 20) * 0.5 + 0.5
        h = 0.25 * flutes + 0.5 * _noise(rng, size, 1.4, 2, None) + 0.25 * _noise(rng, size, 0.7, 50, None)
    elif kind == "wallpaper":
        # estrellitas suaves, como un papel pintado infantil
        sx, sy = ((x * 8 + 0.5) % 1) - 0.5, ((y * 8 + 0.5) % 1) - 0.5
        r = np.sqrt(sx ** 2 + sy ** 2)
        ang = np.arctan2(sy, sx)
        star = np.clip(1 - r / (0.12 + 0.05 * np.cos(5 * ang)), 0, 1)
        h = 0.5 + 0.4 * np.clip(star * 3, 0, 1) + 0.2 * _noise(rng, size, 1.2, 4, None)
    elif kind == "plaster":
        h = 0.7 * _noise(rng, size, 1.8, 2, None) + 0.3 * _noise(rng, size, 0.9, 40, None)
    elif kind == "metal":
        streak = _noise(rng, size, 1.0, 2, None)
        h = 0.5 + 0.5 * (np.repeat(streak[:1, :], size, axis=0) * 0.6 + streak * 0.4) - 0.25
    elif kind == "fur":
        n1 = _noise(rng, size, 0.9, 20, None)
        n2 = _noise(rng, size, 1.6, 3, 40)
        h = 0.6 * n1 + 0.4 * n2
    elif kind == "skin":
        h = 0.5 + 0.5 * (_noise(rng, size, 1.2, 8, None) - 0.5)
    elif kind == "ghost":
        h = _noise(rng, size, 2.0, 1, 30)
    else:
        h = _noise(rng, size)
    return _norm(h)


def normal_from_height(h, strength=4.0):
    dx = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * strength
    dy = (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)) * strength
    nz = np.ones_like(h)
    n = np.stack([-dx, dy, nz], axis=-1)  # verde invertido (DirectX, como espera Unreal)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


def _save(name, rgb, path, non_color):
    size = rgb.shape[0]
    img = bpy.data.images.get(name) or bpy.data.images.new(name, size, size, alpha=False)
    if img.size[0] != size:
        img.scale(size, size)
    rgba = np.concatenate([rgb, np.ones((size, size, 1))], axis=-1)
    img.pixels.foreach_set(rgba[::-1].astype(np.float32).ravel())  # Blender empieza por abajo
    img.filepath_raw = path
    img.file_format = "PNG"
    img.save()
    if non_color:
        img.colorspace_settings.name = "Non-Color"
    return img


_CACHE = {}


def get(kind, out_dir):
    """Devuelve (imagen de detalle, imagen de normales) para un tipo, creándolas si hace falta."""
    if kind in _CACHE:
        return _CACHE[kind]
    os.makedirs(out_dir, exist_ok=True)
    h = height(kind, seed=sum(ord(c) for c in kind))
    tag = kind.capitalize()
    himg = _save("T_%s_H" % tag, np.repeat(h[..., None], 3, axis=-1), os.path.join(out_dir, "T_%s_H.png" % tag), True)
    nimg = _save("T_%s_N" % tag, normal_from_height(h, KINDS[kind][2] * 6), os.path.join(out_dir, "T_%s_N.png" % tag), True)
    _CACHE[kind] = (himg, nimg)
    return _CACHE[kind]
