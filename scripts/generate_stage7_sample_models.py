#!/usr/bin/env python3
"""Generate simple low-poly OBJ sample models for stage 7 B.

These are deliberately basic primitives. They are meant to prove the
Blender-free fallback path and the OBJ -> Sprite3D pipeline; final art can
replace them with cleaned-up Blender models.
"""

from __future__ import annotations

import itertools
import math
import os
import struct
import zlib
from dataclasses import dataclass
from typing import Iterable, Sequence


Vec3 = tuple[float, float, float]


def add(a: Vec3, b: Vec3) -> Vec3:
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a: Vec3, b: Vec3) -> Vec3:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a: Vec3, s: float) -> Vec3:
    return (a[0] * s, a[1] * s, a[2] * s)


def dot(a: Vec3, b: Vec3) -> float:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a: Vec3, b: Vec3) -> Vec3:
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def length(a: Vec3) -> float:
    return math.sqrt(dot(a, a))


def normalize(a: Vec3) -> Vec3:
    n = length(a)
    if n < 1e-9:
        return (0.0, 1.0, 0.0)
    return (a[0] / n, a[1] / n, a[2] / n)


def midpoint(points: Sequence[Vec3]) -> Vec3:
    n = float(len(points))
    return (
        sum(p[0] for p in points) / n,
        sum(p[1] for p in points) / n,
        sum(p[2] for p in points) / n,
    )


def write_solid_png(path: str, rgb: tuple[float, float, float], size: int = 8) -> None:
    """Write a tiny solid-color PNG using only the standard library.

    Cocos2d-x 4.0's OBJ loader reads MTL map_Kd but does not apply Kd as a
    vertex/material color, so every material needs a small texture.
    """
    color = bytes(max(0, min(255, int(round(channel * 255.0)))) for channel in rgb)
    raw = b"".join(b"\x00" + color * size for _ in range(size))

    def chunk(tag: bytes, data: bytes) -> bytes:
        return (
            struct.pack(">I", len(data))
            + tag
            + data
            + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
        )

    png = (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw))
        + chunk(b"IEND", b"")
    )
    with open(path, "wb") as f:
        f.write(png)


@dataclass
class Triangle:
    material: str
    p0: Vec3
    p1: Vec3
    p2: Vec3
    normal: Vec3


class ObjBuilder:
    def __init__(self, name: str) -> None:
        self.name = name
        self.triangles: list[Triangle] = []
        self.materials: dict[str, tuple[float, float, float]] = {}
        # Materials that reuse an already-existing texture instead of writing
        # another identical solid-colour PNG next to this model.
        self.texture_files: dict[str, str] = {}

    def material(self, name: str, hex_color: str) -> None:
        h = hex_color.lstrip("#")
        self.materials[name] = (
            int(h[0:2], 16) / 255.0,
            int(h[2:4], 16) / 255.0,
            int(h[4:6], 16) / 255.0,
        )

    def material_rgb(self, name: str, rgb: tuple[float, float, float]) -> None:
        self.materials[name] = rgb

    def reuse_texture(self, material: str, filename: str) -> None:
        self.texture_files[material] = filename

    def tri(
        self,
        material: str,
        p0: Vec3,
        p1: Vec3,
        p2: Vec3,
        hint: Vec3,
    ) -> None:
        normal = normalize(cross(sub(p1, p0), sub(p2, p0)))
        if length(normal) < 1e-9:
            return
        if dot(normal, hint) < 0.0:
            p1, p2 = p2, p1
            normal = mul(normal, -1.0)
        self.triangles.append(Triangle(material, p0, p1, p2, normal))

    def quad(
        self,
        material: str,
        p0: Vec3,
        p1: Vec3,
        p2: Vec3,
        p3: Vec3,
        hint: Vec3,
    ) -> None:
        self.tri(material, p0, p1, p2, hint)
        self.tri(material, p0, p2, p3, hint)

    def box(
        self,
        material: str,
        center: Vec3,
        size: Vec3,
    ) -> None:
        cx, cy, cz = center
        sx, sy, sz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5
        # 8 corners
        p000 = (cx - sx, cy - sy, cz - sz)
        p001 = (cx - sx, cy - sy, cz + sz)
        p010 = (cx - sx, cy + sy, cz - sz)
        p011 = (cx - sx, cy + sy, cz + sz)
        p100 = (cx + sx, cy - sy, cz - sz)
        p101 = (cx + sx, cy - sy, cz + sz)
        p110 = (cx + sx, cy + sy, cz - sz)
        p111 = (cx + sx, cy + sy, cz + sz)
        # +X / -X
        self.quad(material, p100, p101, p111, p110, (1, 0, 0))
        self.quad(material, p000, p010, p011, p001, (-1, 0, 0))
        # +Y / -Y
        self.quad(material, p010, p110, p111, p011, (0, 1, 0))
        self.quad(material, p000, p001, p101, p100, (0, -1, 0))
        # +Z / -Z
        self.quad(material, p001, p011, p111, p101, (0, 0, 1))
        self.quad(material, p000, p100, p110, p010, (0, 0, -1))

    def ellipsoid(
        self,
        material: str,
        center: Vec3,
        radii: Vec3,
        segments: int = 8,
        rings: int = 6,
    ) -> None:
        vertices: list[list[Vec3]] = []
        for i in range(rings + 1):
            theta = math.pi * i / rings
            y = math.cos(theta)
            r = math.sin(theta)
            row: list[Vec3] = []
            for j in range(segments):
                phi = 2.0 * math.pi * j / segments
                x = r * math.cos(phi)
                z = r * math.sin(phi)
                row.append(
                    (
                        center[0] + x * radii[0],
                        center[1] + y * radii[1],
                        center[2] + z * radii[2],
                    )
                )
            vertices.append(row)
        for i in range(rings):
            for j in range(segments):
                j2 = (j + 1) % segments
                p0 = vertices[i][j]
                p1 = vertices[i + 1][j]
                p2 = vertices[i + 1][j2]
                p3 = vertices[i][j2]
                hint = sub(midpoint((p0, p1, p2, p3)), center)
                self.quad(material, p0, p1, p2, p3, hint)

    def cylinder(
        self,
        material: str,
        center: Vec3,
        radius: float,
        height: float,
        segments: int = 10,
    ) -> None:
        y0 = center[1] - height * 0.5
        y1 = center[1] + height * 0.5
        bottom: list[Vec3] = []
        top: list[Vec3] = []
        for j in range(segments):
            phi = 2.0 * math.pi * j / segments
            x = center[0] + radius * math.cos(phi)
            z = center[2] + radius * math.sin(phi)
            bottom.append((x, y0, z))
            top.append((x, y1, z))
        for j in range(segments):
            j2 = (j + 1) % segments
            radial = (
                math.cos(2.0 * math.pi * (j + 0.5) / segments),
                0.0,
                math.sin(2.0 * math.pi * (j + 0.5) / segments),
            )
            self.quad(material, bottom[j], bottom[j2], top[j2], top[j], radial)
        c_bottom = (center[0], y0, center[2])
        c_top = (center[0], y1, center[2])
        for j in range(segments):
            j2 = (j + 1) % segments
            self.tri(material, c_bottom, bottom[j2], bottom[j], (0, -1, 0))
            self.tri(material, c_top, top[j], top[j2], (0, 1, 0))

    def ring(
        self,
        material: str,
        center: Vec3,
        inner_radius: float,
        outer_radius: float,
        height: float,
        segments: int = 16,
    ) -> None:
        y0 = center[1] - height * 0.5
        y1 = center[1] + height * 0.5
        inner_b: list[Vec3] = []
        inner_t: list[Vec3] = []
        outer_b: list[Vec3] = []
        outer_t: list[Vec3] = []
        for j in range(segments):
            phi = 2.0 * math.pi * j / segments
            c, s = math.cos(phi), math.sin(phi)
            inner_b.append((center[0] + inner_radius * c, y0, center[2] + inner_radius * s))
            inner_t.append((center[0] + inner_radius * c, y1, center[2] + inner_radius * s))
            outer_b.append((center[0] + outer_radius * c, y0, center[2] + outer_radius * s))
            outer_t.append((center[0] + outer_radius * c, y1, center[2] + outer_radius * s))
        for j in range(segments):
            j2 = (j + 1) % segments
            radial = (
                math.cos(2.0 * math.pi * (j + 0.5) / segments),
                0.0,
                math.sin(2.0 * math.pi * (j + 0.5) / segments),
            )
            # top and bottom annulus
            self.quad(material, inner_t[j], outer_t[j], outer_t[j2], inner_t[j2], (0, 1, 0))
            self.quad(material, inner_b[j], inner_b[j2], outer_b[j2], outer_b[j], (0, -1, 0))
            # outer wall
            self.quad(material, outer_b[j], outer_b[j2], outer_t[j2], outer_t[j], radial)
            # inner wall
            self.quad(material, inner_b[j], inner_t[j], inner_t[j2], inner_b[j2], mul(radial, -1.0))

    def frustum(
        self,
        material: str,
        center: Vec3,
        bottom_radius: float,
        top_radius: float,
        height: float,
        segments: int = 8,
    ) -> None:
        y0 = center[1] - height * 0.5
        y1 = center[1] + height * 0.5
        bottom: list[Vec3] = []
        top: list[Vec3] = []
        for j in range(segments):
            phi = 2.0 * math.pi * j / segments
            c, s = math.cos(phi), math.sin(phi)
            bottom.append((center[0] + bottom_radius * c, y0, center[2] + bottom_radius * s))
            top.append((center[0] + top_radius * c, y1, center[2] + top_radius * s))
        for j in range(segments):
            j2 = (j + 1) % segments
            radial = (
                math.cos(2.0 * math.pi * (j + 0.5) / segments),
                0.0,
                math.sin(2.0 * math.pi * (j + 0.5) / segments),
            )
            self.quad(material, bottom[j], bottom[j2], top[j2], top[j], radial)
        c_bottom = (center[0], y0, center[2])
        c_top = (center[0], y1, center[2])
        for j in range(segments):
            j2 = (j + 1) % segments
            self.tri(material, c_bottom, bottom[j2], bottom[j], (0, -1, 0))
            self.tri(material, c_top, top[j], top[j2], (0, 1, 0))

    def write(self, obj_path: str) -> None:
        mtl_path = os.path.splitext(obj_path)[0] + ".mtl"
        mtl_name = os.path.basename(mtl_path)
        out_dir = os.path.dirname(obj_path)
        with open(mtl_path, "w", encoding="utf-8", newline="\n") as f:
            for name, rgb in self.materials.items():
                texture_name = self.texture_files.get(name)
                if texture_name is None:
                    texture_name = f"{self.name}_{name}.png"
                    write_solid_png(os.path.join(out_dir, texture_name), rgb)
                elif not os.path.exists(os.path.join(out_dir, texture_name)):
                    raise FileNotFoundError(
                        f"{self.name}: reused texture not found: {texture_name}"
                    )
                f.write(f"newmtl {name}\n")
                f.write("Ka 0.200000 0.200000 0.200000\n")
                f.write(f"Kd {rgb[0]:.6f} {rgb[1]:.6f} {rgb[2]:.6f}\n")
                f.write("Ks 0.000000 0.000000 0.000000\n")
                f.write("Ns 1.000000\n")
                f.write("d 1.000000\n")
                f.write("illum 2\n")
                f.write(f"map_Kd {texture_name}\n\n")

        # Group triangles by material for compact OBJ output.
        grouped: dict[str, list[Triangle]] = {}
        for tri in self.triangles:
            grouped.setdefault(tri.material, []).append(tri)

        with open(obj_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(f"mtllib {mtl_name}\n")
            f.write(f"o {self.name}\n")
            f.write("s off\n")
            v_index = 1
            vt_index = 1
            vn_index = 1
            for material in self.materials:
                tris = grouped.get(material)
                if not tris:
                    continue
                f.write(f"usemtl {material}\n")
                for tri in tris:
                    f.write(f"v {tri.p0[0]:.6f} {tri.p0[1]:.6f} {tri.p0[2]:.6f}\n")
                    f.write(f"v {tri.p1[0]:.6f} {tri.p1[1]:.6f} {tri.p1[2]:.6f}\n")
                    f.write(f"v {tri.p2[0]:.6f} {tri.p2[1]:.6f} {tri.p2[2]:.6f}\n")
                    # Cocos2d-x 4.0 selects a textured shader only when the mesh
                    # has a TEX_COORD attribute. The tiny textures are solid
                    # colors, so per-face UVs are enough to carry material color.
                    f.write("vt 0.000000 0.000000\n")
                    f.write("vt 1.000000 0.000000\n")
                    f.write("vt 0.000000 1.000000\n")
                    f.write(f"vn {tri.normal[0]:.6f} {tri.normal[1]:.6f} {tri.normal[2]:.6f}\n")
                    f.write(
                        f"f {v_index}/{vt_index}/{vn_index} "
                        f"{v_index + 1}/{vt_index + 1}/{vn_index} "
                        f"{v_index + 2}/{vt_index + 2}/{vn_index}\n"
                    )
                    v_index += 3
                    vt_index += 3
                    vn_index += 1


def make_chef() -> ObjBuilder:
    b = ObjBuilder("chef")
    b.material("fur", "#D4975E")
    b.material("apron", "#2F6F6E")
    b.material("dark", "#3D2A27")
    b.material("cream", "#F6D8A3")
    b.material("white", "#FFF7EA")
    b.material("eye", "#241A18")

    # Body / head / ears
    b.ellipsoid("fur", (0.0, 0.38, 0.0), (0.27, 0.34, 0.22), 8, 6)
    b.ellipsoid("fur", (0.0, 0.80, 0.0), (0.31, 0.275, 0.265), 8, 6)
    for sign in (-1, 1):
        b.ellipsoid("fur", (sign * 0.23, 1.03, 0.0), (0.115, 0.10, 0.09), 8, 5)

    # Face
    for sign in (-1, 1):
        b.ellipsoid("eye", (sign * 0.13, 0.85, 0.25), (0.0325, 0.0375, 0.0325), 6, 4)
    b.ellipsoid("cream", (0.0, 0.74, 0.23), (0.14, 0.10, 0.07), 8, 5)
    b.ellipsoid("dark", (0.0, 0.78, 0.30), (0.0475, 0.0375, 0.0325), 6, 4)

    # Feet and arms
    for sign in (-1, 1):
        b.ellipsoid("dark", (sign * 0.16, 0.10, 0.04), (0.105, 0.10, 0.12), 8, 5)
        b.ellipsoid("fur", (sign * 0.31, 0.47, 0.06), (0.06, 0.18, 0.06), 6, 5)

    # Short apron and neck straps
    b.box("apron", (0.0, 0.42, 0.23), (0.30, 0.40, 0.03))
    for sign in (-1, 1):
        b.box("apron", (sign * 0.11, 0.66, 0.22), (0.04, 0.18, 0.025))

    # Chef hat: base + puffy top + band
    b.cylinder("white", (0.0, 1.12, 0.0), 0.18, 0.08, 10)
    b.ellipsoid("white", (0.0, 1.22, 0.0), (0.23, 0.11, 0.21), 8, 5)
    b.cylinder("cream", (0.0, 1.075, 0.0), 0.19, 0.025, 10)
    return b


def add_plate(b: ObjBuilder) -> None:
    b.material("plate", "#F7F3E6")
    b.material("rim", "#FFF0D7")
    b.cylinder("plate", (0.0, 0.01, 0.0), 0.20, 0.02, 16)
    b.ring("rim", (0.0, 0.025, 0.0), 0.17, 0.21, 0.03, 16)


def make_plate() -> ObjBuilder:
    b = ObjBuilder("plate_clean")
    add_plate(b)
    return b


def make_dirty_plate() -> ObjBuilder:
    b = ObjBuilder("plate_dirty")
    add_plate(b)
    b.material("stain", "#8C6A45")
    b.material("stain_dark", "#5B4230")
    b.ellipsoid("stain", (0.04, 0.045, 0.02), (0.075, 0.008, 0.055), 8, 4)
    b.ellipsoid("stain_dark", (-0.06, 0.045, -0.04), (0.045, 0.008, 0.04), 8, 4)
    b.box("stain", (0.02, 0.048, -0.07), (0.06, 0.012, 0.025))
    return b


def make_station_outline() -> ObjBuilder:
    b = ObjBuilder("station_outline")
    b.material("outline", "#F7BC71")
    # Four thin bars around a 1x1 station; no solid cover.
    b.box("outline", (0.0, 0.0, -0.48), (1.0, 0.025, 0.04))
    b.box("outline", (0.0, 0.0, 0.48), (1.0, 0.025, 0.04))
    b.box("outline", (-0.48, 0.0, 0.0), (0.04, 0.025, 0.92))
    b.box("outline", (0.48, 0.0, 0.0), (0.04, 0.025, 0.92))
    return b


def make_trash_bin() -> ObjBuilder:
    b = ObjBuilder("trash_bin")
    b.material("bin", "#434B53")
    b.material("rim", "#6E7780")
    b.material("inside", "#1B2025")
    b.material("band", "#B95743")
    b.material("pedal", "#343B42")

    # Tapered can body. The top cap is covered by the dark opening disk.
    b.frustum("bin", (0.0, 0.24, 0.0), 0.27, 0.33, 0.48, 12)
    # Dark interior, slightly above the body cap, so the bin reads as open.
    b.cylinder("inside", (0.0, 0.485, 0.0), 0.265, 0.012, 12)
    # Rolled rim around the opening.
    b.ring("rim", (0.0, 0.50, 0.0), 0.255, 0.35, 0.05, 12)
    # Red band matching the stall's red accent.
    b.ring("band", (0.0, 0.38, 0.0), 0.315, 0.338, 0.055, 12)
    # Side handles and a front foot pedal.
    for sign in (-1, 1):
        b.box("rim", (sign * 0.34, 0.40, 0.0), (0.05, 0.12, 0.16))
    b.box("pedal", (0.0, 0.045, 0.34), (0.20, 0.04, 0.10))
    b.box("pedal", (0.0, 0.14, 0.33), (0.035, 0.18, 0.035))
    return b


def make_cutting_board() -> ObjBuilder:
    b = ObjBuilder("cutting_board")
    b.material("wood", "#A97A45")
    b.material("wood_dark", "#7E552E")
    b.material("wood_light", "#C99A5F")
    b.material("steel", "#C9CED2")
    b.material("steel_dark", "#8F969B")
    b.material("handle", "#3B2C23")

    # Thick wooden board with a darker underside and a handle on the right.
    b.box("wood_dark", (0.0, 0.01, 0.0), (0.70, 0.02, 0.52))
    b.box("wood", (0.0, 0.04, 0.0), (0.68, 0.08, 0.50))
    b.box("wood", (0.40, 0.04, 0.0), (0.14, 0.06, 0.18))
    b.box("handle", (0.40, 0.075, 0.0), (0.07, 0.012, 0.09))
    # A knife resting along the front edge, with a steel blade and dark handle.
    b.box("steel", (-0.08, 0.086, 0.205), (0.38, 0.012, 0.09))
    b.box("steel_dark", (-0.08, 0.093, 0.205), (0.38, 0.004, 0.02))
    b.box("handle", (0.18, 0.092, 0.205), (0.16, 0.03, 0.08))
    # Two subtle grain lines on the empty board surface.
    b.box("wood_light", (-0.04, 0.081, -0.16), (0.46, 0.003, 0.018))
    b.box("wood_light", (-0.04, 0.081, 0.11), (0.46, 0.003, 0.018))
    return b


def make_wash_sink() -> ObjBuilder:
    b = ObjBuilder("wash_sink")
    b.material("ceramic", "#6FAEB6")
    b.material("ceramic_dark", "#3F747C")
    b.material("water", "#2C5960")
    b.material("metal", "#B9C1C6")
    b.material("metal_dark", "#7C858B")
    b.material("soap", "#D7C16B")

    # Rectangular basin with a raised rim and a dark water surface.
    b.box("ceramic", (0.0, 0.04, 0.0), (0.78, 0.08, 0.62))
    b.box("ceramic_dark", (0.0, 0.066, 0.0), (0.64, 0.02, 0.48))
    b.box("water", (0.0, 0.073, 0.0), (0.58, 0.004, 0.42))
    # Faucet at the back, with a short spout over the basin.
    b.cylinder("metal", (0.0, 0.27, -0.30), 0.035, 0.34, 10)
    b.box("metal", (0.0, 0.43, -0.18), (0.06, 0.06, 0.28))
    b.box("metal_dark", (0.0, 0.31, -0.30), (0.12, 0.05, 0.12))
    b.cylinder("metal_dark", (0.0, 0.078, 0.0), 0.055, 0.01, 10)
    # A small soap bottle on the back-right corner.
    b.cylinder("soap", (0.30, 0.12, -0.22), 0.045, 0.14, 8)
    b.cylinder("metal_dark", (0.30, 0.20, -0.22), 0.018, 0.04, 8)
    return b


def make_rice(name: str, color: str, grain_color: str) -> ObjBuilder:
    b = ObjBuilder(name)
    b.material("rice", color)
    b.material("grain", grain_color)
    b.ellipsoid("rice", (0.0, 0.065, 0.0), (0.15, 0.065, 0.12), 8, 5)
    grains = [
        (0.0, 0.125, 0.0), (0.07, 0.115, 0.03), (-0.06, 0.115, 0.04),
        (0.04, 0.12, -0.06), (-0.04, 0.12, -0.05), (0.0, 0.12, 0.07),
    ]
    for center in grains:
        b.box("grain", center, (0.045, 0.016, 0.026))
    return b


def make_egg(name: str, state: str) -> ObjBuilder:
    b = ObjBuilder(name)
    if state == "raw":
        b.material("shell", "#E8C69A")
        b.material("shell_light", "#FFF0D7")
        b.ellipsoid("shell", (0.0, 0.11, 0.0), (0.09, 0.13, 0.09), 8, 6)
        b.ellipsoid("shell_light", (-0.025, 0.145, 0.045), (0.025, 0.035, 0.018), 6, 4)
    elif state == "raw_cracked":
        # 入锅后的生鸡蛋：没有完整蛋壳，蛋白摊开、蛋黄隆起。
        b.material("white", "#F4EAD5")
        b.material("yolk", "#F1AE3A")
        b.ellipsoid("white", (0.0, 0.045, 0.0), (0.18, 0.010, 0.14), 10, 4)
        b.ellipsoid("white", (0.10, 0.043, -0.05), (0.08, 0.008, 0.07), 8, 3)
        b.ellipsoid("white", (-0.11, 0.042, 0.06), (0.07, 0.008, 0.06), 8, 3)
        b.ellipsoid("white", (0.02, 0.042, 0.11), (0.06, 0.007, 0.05), 8, 3)
        b.ellipsoid("yolk", (0.02, 0.070, 0.02), (0.055, 0.028, 0.05), 8, 5)
    else:
        white = "#F7F3E6" if state == "cooked" else "#4A3B35"
        yolk = "#FFC32D" if state == "cooked" else "#2A211D"
        b.material("egg_white", white)
        b.material("egg_yolk", yolk)
        b.ellipsoid("egg_white", (0.0, 0.045, 0.0), (0.14, 0.028, 0.11), 8, 4)
        b.ellipsoid("egg_white", (0.07, 0.04, -0.04), (0.07, 0.025, 0.06), 8, 4)
        b.ellipsoid("egg_yolk", (0.02, 0.065, 0.02), (0.045, 0.022, 0.04), 8, 4)
    return b


def make_beef(name: str, state: str) -> ObjBuilder:
    b = ObjBuilder(name)
    if state == "whole":
        b.material("beef", "#B94137")
        b.material("fat", "#F0C9A8")
        b.box("beef", (0.0, 0.045, 0.0), (0.30, 0.08, 0.21))
        b.box("fat", (0.02, 0.088, 0.02), (0.16, 0.012, 0.035))
        b.box("fat", (-0.04, 0.088, -0.045), (0.10, 0.012, 0.025))
        return b
    color = {"cut": "#B94137", "cooked": "#8A4A35", "burnt": "#332824"}[state]
    b.material("beef", color)
    pieces = [
        (0.0, 0.035, 0.0), (0.085, 0.035, 0.04), (-0.075, 0.035, 0.035),
        (0.03, 0.035, 0.09), (-0.02, 0.035, -0.085), (0.09, 0.035, -0.07),
    ]
    for center in pieces:
        b.box("beef", center, (0.075, 0.065, 0.075))
    return b


def make_mushroom(name: str, state: str) -> ObjBuilder:
    b = ObjBuilder(name)
    if state == "whole":
        b.material("cap", "#8B5A3C")
        b.material("stem", "#F0D6AC")
        b.ellipsoid("cap", (0.0, 0.15, 0.0), (0.15, 0.065, 0.13), 8, 5)
        b.cylinder("stem", (0.0, 0.075, 0.0), 0.035, 0.12, 8)
        return b
    color = {"cut": "#8B5A3C", "cooked": "#6B4834", "burnt": "#332824"}[state]
    b.material("cap", color)
    b.material("stem", "#F0D6AC" if state == "cut" else "#A58B66")
    pieces = [
        (0.0, 0.035, 0.0), (0.09, 0.035, 0.04), (-0.08, 0.035, 0.035),
        (0.03, 0.035, 0.09), (-0.02, 0.035, -0.08),
    ]
    for i, center in enumerate(pieces):
        b.box("cap" if i < 3 else "stem", center, (0.085, 0.06, 0.075))
    return b


def add_dish_food(b: ObjBuilder, kind: str) -> None:
    if kind == "fried_egg":
        b.material("egg_white", "#F7F3E6")
        b.material("egg_yolk", "#FFC32D")
        b.ellipsoid("egg_white", (0.0, 0.07, 0.0), (0.14, 0.025, 0.12), 8, 4)
        b.ellipsoid("egg_white", (0.06, 0.065, -0.04), (0.07, 0.02, 0.06), 8, 4)
        b.ellipsoid("egg_yolk", (0.02, 0.09, 0.02), (0.045, 0.025, 0.04), 8, 4)
        return
    if kind == "burnt":
        b.material("burnt", "#2E2522")
        b.material("char", "#1E1816")
        b.ellipsoid("burnt", (0.0, 0.085, 0.0), (0.13, 0.05, 0.11), 8, 4)
        for center in [(0.06, 0.12, 0.02), (-0.05, 0.115, -0.04), (0.0, 0.13, 0.07)]:
            b.box("char", center, (0.055, 0.018, 0.035))
        return
    if kind == "grilled_pepper":
        b.material("pepper", "#6F7A3A")
        b.material("char", "#3B322B")
        b.frustum("pepper", (0.0, 0.16, 0.0), 0.06, 0.03, 0.22, 8)
        b.cylinder("char", (0.0, 0.27, 0.0), 0.012, 0.05, 6)
        b.box("char", (0.0, 0.15, 0.055), (0.02, 0.12, 0.012))
        return
    if kind == "grilled_mushroom":
        # Grilled mushroom is plated after cutting and cooking: use the same
        # five-piece cut/cooked silhouette as mushroom_cooked.obj.
        b.material("cap", "#6B4834")
        b.material("stem", "#A58B66")
        pieces = [
            (0.0, 0.085, 0.0), (0.09, 0.085, 0.04), (-0.08, 0.085, 0.035),
            (0.03, 0.085, 0.09), (-0.02, 0.085, -0.08),
        ]
        for i, center in enumerate(pieces):
            b.box("cap" if i < 3 else "stem", center, (0.085, 0.06, 0.075))
        return
    if kind in ("pepper_beef_skewer", "mushroom_beef_skewer"):
        b.material("skewer", "#C99B63")
        b.box("skewer", (0.0, 0.06, 0.0), (0.34, 0.02, 0.025))
        b.material("beef", "#8A4A35")
        b.material("pepper", "#5F9E3E")
        b.material("cap", "#8B5A3C")
        for i in range(3):
            x = -0.10 + i * 0.10
            b.box("beef", (x, 0.085, 0.0), (0.07, 0.05, 0.07))
            if kind == "pepper_beef_skewer":
                b.box("pepper", (x + 0.05, 0.09, 0.0), (0.045, 0.04, 0.06))
            else:
                b.box("cap", (x + 0.05, 0.09, 0.0), (0.05, 0.045, 0.065))
        return
    # rice-based dishes
    b.material("rice", "#F7E7C2")
    b.material("grain", "#FFF4D8")
    b.ellipsoid("rice", (0.0, 0.085, 0.0), (0.14, 0.055, 0.11), 8, 5)
    for center in [(0.0, 0.14, 0.0), (0.07, 0.13, 0.03), (-0.06, 0.13, 0.04)]:
        b.box("grain", center, (0.045, 0.016, 0.026))
    if kind in ("egg_fried_rice", "beef_egg_fried_rice"):
        b.material("egg", "#FFC32D")
        for center in [(0.06, 0.14, -0.03), (-0.05, 0.135, -0.05), (0.0, 0.145, 0.06)]:
            b.box("egg", center, (0.055, 0.03, 0.045))
    if kind in ("beef_fried_rice", "beef_egg_fried_rice"):
        b.material("beef", "#8A4A35")
        for center in [(0.08, 0.13, 0.04), (-0.07, 0.13, -0.02), (0.01, 0.14, -0.07)]:
            b.box("beef", center, (0.055, 0.035, 0.055))


def make_dish(name: str, kind: str) -> ObjBuilder:
    b = ObjBuilder(name)
    add_plate(b)
    add_dish_food(b, kind)
    return b


def make_dish_food(name: str, kind: str) -> ObjBuilder:
    """Finished dish contents without the plate, for use in the wok/grill."""
    b = ObjBuilder(name)
    add_dish_food(b, kind)
    for material in b.materials:
        b.reuse_texture(material, f"dish_{kind}_{material}.png")
    return b


def make_pepper_whole() -> ObjBuilder:
    b = ObjBuilder("pepper_whole")
    b.material("pepper", "#60A63E")
    b.material("stem", "#4E6B2E")
    b.frustum("pepper", (0.0, 0.14, 0.0), 0.065, 0.035, 0.28, 8)
    b.cylinder("stem", (0.0, 0.31, 0.0), 0.012, 0.06, 6)
    return b


def make_pepper_cut() -> ObjBuilder:
    b = ObjBuilder("pepper_cut")
    b.material("pepper", "#60A63E")
    pieces = [
        ((0.0, 0.03, 0.0), (0.09, 0.05, 0.07)),
        ((0.10, 0.03, 0.03), (0.07, 0.05, 0.06)),
        ((-0.08, 0.03, 0.04), (0.07, 0.05, 0.06)),
        ((0.03, 0.03, 0.10), (0.06, 0.05, 0.07)),
        ((-0.02, 0.03, -0.09), (0.07, 0.05, 0.06)),
    ]
    for center, size in pieces:
        b.box("pepper", center, size)
    return b


def make_pepper_state(name: str, color: str) -> ObjBuilder:
    b = ObjBuilder(name)
    b.material("pepper", color)
    b.material("stem", "#3E342B")
    b.frustum("pepper", (0.0, 0.14, 0.0), 0.065, 0.035, 0.28, 8)
    b.cylinder("stem", (0.0, 0.31, 0.0), 0.012, 0.06, 6)
    return b


# --- Stage 8: combined in-wok/in-grill models -------------------------------
#
# A wok/grill can hold a partial recipe: any two or three ingredients from
# the same level, with each ingredient independently raw, cooked or burnt.
# These models compose the existing ingredient geometry so the pan shows all
# current pieces instead of only the first one. When every part is cooked and
# the set already matches a recipe, the game switches to the matching
# dish_food_*.obj (finished dish contents without the plate). These are
# visual-only; recipe matching and heating rules are unchanged. Both sets
# reuse the existing ingredient/dish material textures, so no duplicate PNGs
# are written.

COMBO_INGREDIENT_ORDER = ["rice", "egg", "beef", "pepper", "mushroom"]
COMBO_STATES = ("raw", "cooked", "burnt")

# Only combinations that can occur in the two level maps:
#   Rice stall: rice, egg, beef
#   Grill stall: beef, pepper, mushroom
COMBO_SETS = [
    ("rice", "egg"),
    ("rice", "beef"),
    ("egg", "beef"),
    ("rice", "egg", "beef"),
    ("beef", "pepper"),
    ("beef", "mushroom"),
    ("pepper", "mushroom"),
    ("beef", "pepper", "mushroom"),
]


def make_piece_model(ingredient: str, state: str) -> ObjBuilder:
    """Build one ingredient at the requested raw/cooked/burnt state."""
    if ingredient == "rice":
        colors = {
            "raw": ("#E8D7B0", "#FFF0D7"),
            "cooked": ("#F7E7C2", "#FFF8E8"),
            "burnt": ("#3A2E28", "#2A211D"),
        }
        rice, grain = colors[state]
        return make_rice(f"rice_{state}", rice, grain)
    if ingredient == "egg":
        if state == "raw":
            return make_egg("egg_raw_cracked", "raw_cracked")
        return make_egg(f"egg_{state}", state)
    if ingredient == "beef":
        if state == "raw":
            return make_beef("beef_cut", "cut")
        return make_beef(f"beef_{state}", state)
    if ingredient == "pepper":
        if state == "raw":
            return make_pepper_whole()
        color = "#6F7A3A" if state == "cooked" else "#2E2825"
        return make_pepper_state(f"pepper_{state}", color)
    if ingredient == "mushroom":
        if state == "raw":
            return make_mushroom("mushroom_cut", "cut")
        return make_mushroom(f"mushroom_{state}", state)
    raise ValueError(f"unknown ingredient: {ingredient}")


def make_combo_model(name: str, pieces: list[tuple[str, str]]) -> ObjBuilder:
    """Compose several ingredient models into one pan-content model."""
    offsets = {
        2: [(-0.11, 0.0, -0.02), (0.11, 0.0, 0.03)],
        3: [(-0.18, 0.0, 0.05), (0.0, 0.0, -0.12), (0.18, 0.0, 0.05)],
    }[len(pieces)]

    out = ObjBuilder(name)
    for index, (ingredient, state) in enumerate(pieces):
        source = make_piece_model(ingredient, state)
        prefix = f"{ingredient}_{state}_"
        for material, rgb in source.materials.items():
            combined_material = prefix + material
            out.material_rgb(combined_material, rgb)
            out.reuse_texture(combined_material, f"{source.name}_{material}.png")
        offset = offsets[index]
        for tri in source.triangles:
            out.triangles.append(
                Triangle(
                    prefix + tri.material,
                    add(tri.p0, offset),
                    add(tri.p1, offset),
                    add(tri.p2, offset),
                    tri.normal,
                )
            )
    return out


def make_combo_models() -> dict[str, ObjBuilder]:
    models: dict[str, ObjBuilder] = {}
    for combo in COMBO_SETS:
        ordered = sorted(combo, key=COMBO_INGREDIENT_ORDER.index)
        for states in itertools.product(COMBO_STATES, repeat=len(ordered)):
            pieces = list(zip(ordered, states))
            name = "mix_" + "_".join(f"{ingredient}_{state}" for ingredient, state in pieces)
            models[name + ".obj"] = make_combo_model(name, pieces)
    return models


def main() -> None:
    out_dir = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Resources", "stall")
    os.makedirs(out_dir, exist_ok=True)
    models = {
        "chef.obj": make_chef(),
        "plate_clean.obj": make_plate(),
        "plate_dirty.obj": make_dirty_plate(),
        "station_outline.obj": make_station_outline(),
        "trash_bin.obj": make_trash_bin(),
        "cutting_board.obj": make_cutting_board(),
        "wash_sink.obj": make_wash_sink(),
        "pepper_whole.obj": make_pepper_whole(),
        "pepper_cut.obj": make_pepper_cut(),
        "pepper_cooked.obj": make_pepper_state("pepper_cooked", "#6F7A3A"),
        "pepper_burnt.obj": make_pepper_state("pepper_burnt", "#2E2825"),
        "rice_raw.obj": make_rice("rice_raw", "#E8D7B0", "#FFF0D7"),
        "rice_cooked.obj": make_rice("rice_cooked", "#F7E7C2", "#FFF8E8"),
        "rice_burnt.obj": make_rice("rice_burnt", "#3A2E28", "#2A211D"),
        "egg_raw.obj": make_egg("egg_raw", "raw"),
        "egg_raw_cracked.obj": make_egg("egg_raw_cracked", "raw_cracked"),
        "egg_cooked.obj": make_egg("egg_cooked", "cooked"),
        "egg_burnt.obj": make_egg("egg_burnt", "burnt"),
        "beef_whole.obj": make_beef("beef_whole", "whole"),
        "beef_cut.obj": make_beef("beef_cut", "cut"),
        "beef_cooked.obj": make_beef("beef_cooked", "cooked"),
        "beef_burnt.obj": make_beef("beef_burnt", "burnt"),
        "mushroom_whole.obj": make_mushroom("mushroom_whole", "whole"),
        "mushroom_cut.obj": make_mushroom("mushroom_cut", "cut"),
        "mushroom_cooked.obj": make_mushroom("mushroom_cooked", "cooked"),
        "mushroom_burnt.obj": make_mushroom("mushroom_burnt", "burnt"),
        "dish_fried_egg.obj": make_dish("dish_fried_egg", "fried_egg"),
        "dish_fried_rice.obj": make_dish("dish_fried_rice", "fried_rice"),
        "dish_egg_fried_rice.obj": make_dish("dish_egg_fried_rice", "egg_fried_rice"),
        "dish_beef_fried_rice.obj": make_dish("dish_beef_fried_rice", "beef_fried_rice"),
        "dish_beef_egg_fried_rice.obj": make_dish("dish_beef_egg_fried_rice", "beef_egg_fried_rice"),
        "dish_grilled_pepper.obj": make_dish("dish_grilled_pepper", "grilled_pepper"),
        "dish_grilled_mushroom.obj": make_dish("dish_grilled_mushroom", "grilled_mushroom"),
        "dish_pepper_beef_skewer.obj": make_dish("dish_pepper_beef_skewer", "pepper_beef_skewer"),
        "dish_mushroom_beef_skewer.obj": make_dish("dish_mushroom_beef_skewer", "mushroom_beef_skewer"),
        "dish_burnt.obj": make_dish("dish_burnt", "burnt"),
        "dish_food_fried_egg.obj": make_dish_food("dish_food_fried_egg", "fried_egg"),
        "dish_food_fried_rice.obj": make_dish_food("dish_food_fried_rice", "fried_rice"),
        "dish_food_egg_fried_rice.obj": make_dish_food("dish_food_egg_fried_rice", "egg_fried_rice"),
        "dish_food_beef_fried_rice.obj": make_dish_food("dish_food_beef_fried_rice", "beef_fried_rice"),
        "dish_food_beef_egg_fried_rice.obj": make_dish_food("dish_food_beef_egg_fried_rice", "beef_egg_fried_rice"),
        "dish_food_grilled_pepper.obj": make_dish_food("dish_food_grilled_pepper", "grilled_pepper"),
        "dish_food_grilled_mushroom.obj": make_dish_food("dish_food_grilled_mushroom", "grilled_mushroom"),
        "dish_food_pepper_beef_skewer.obj": make_dish_food("dish_food_pepper_beef_skewer", "pepper_beef_skewer"),
        "dish_food_mushroom_beef_skewer.obj": make_dish_food("dish_food_mushroom_beef_skewer", "mushroom_beef_skewer"),
    }
    models.update(make_combo_models())
    for filename, builder in models.items():
        path = os.path.join(out_dir, filename)
        builder.write(path)
        print(f"{filename}: {len(builder.triangles)} triangles")


if __name__ == "__main__":
    main()
