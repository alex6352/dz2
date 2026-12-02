"""Build and compare Koch and Hilbert curves and draw the Sierpinski curve."""

import argparse
from math import cos, radians, sin, sqrt
from pathlib import Path

from drawing import Drawing


def koch_rule(angle):
    theta = radians(angle)
    scale = 1 / (2 + 2 * cos(theta))
    rotation = complex(cos(theta), -sin(theta))

    def split(a, b):
        unit = (b - a) * scale
        p = a + unit
        q = p + unit * rotation
        r = b - unit
        return (a, p, q, r, b)

    return split


def koch_recursive(vertices, depth, split):
    points = [vertices[0]]
    visits = 0

    def draw(a, b, level):
        nonlocal visits
        visits += 1
        if level == 0:
            points.append(b)
            return
        children = split(a, b)
        for start, end in zip(children, children[1:]):
            draw(start, end, level - 1)

    for a, b in zip(vertices, vertices[1:]):
        draw(a, b, depth)
    return points, visits


def koch_iterative(vertices, depth, split):
    points = [vertices[0]]
    visits = 0
    stack = list(reversed([(a, b, depth) for a, b in zip(vertices, vertices[1:])]))
    while stack:
        a, b, level = stack.pop()
        visits += 1
        if level == 0:
            points.append(b)
        else:
            children = split(a, b)
            for i in range(3, -1, -1):
                stack.append((children[i], children[i + 1], level - 1))
    return points, visits


def koch(angle, depth):
    vertices = (0j, 1 + 0j, complex(0.5, sqrt(3) / 2), 0j)
    split = koch_rule(angle)
    points, recursive = koch_recursive(vertices, depth, split)
    iterative_points, iterative = koch_iterative(vertices, depth, split)
    expected_segments = 3 * 4**depth
    expected_visits = 4**(depth + 1) - 1
    if (points != iterative_points or len(points) != expected_segments + 1
            or recursive != expected_visits or iterative != expected_visits):
        raise RuntimeError("Koch comparison failed")
    return [(p.real, p.imag) for p in points], recursive, iterative


def shift(origin, direction, distance):
    return (origin[0] + distance * direction[0],
            origin[1] + distance * direction[1])


def hilbert_recursive(depth):
    points = []
    visits = 0

    def draw(level, origin, u, v):
        nonlocal visits
        visits += 1
        if level == 0:
            points.append(origin)
            return
        half = 1 << (level - 1)
        top = shift(origin, v, half)
        end = shift(shift(origin, u, 2 * half - 1), v, half - 1)
        draw(level - 1, origin, v, u)
        draw(level - 1, top, u, v)
        draw(level - 1, shift(top, u, half), u, v)
        draw(level - 1, end, (-v[0], -v[1]), (-u[0], -u[1]))

    draw(depth, (0, 0), (1, 0), (0, 1))
    return points, visits


def hilbert_iterative(depth):
    """Convert each Hilbert index to (x, y), two bits at a time."""
    side = 1 << depth
    points = []
    visits = 0
    for index in range(side * side):
        x = y = 0
        quadrant_code = index
        block = 1
        while block < side:
            visits += 1
            rx = (quadrant_code >> 1) & 1
            ry = (quadrant_code ^ rx) & 1
            if ry == 0:
                if rx == 1:
                    x, y = block - 1 - x, block - 1 - y
                x, y = y, x
            x += block * rx
            y += block * ry
            quadrant_code >>= 2
            block *= 2
        points.append((x, y))
    return points, visits


def hilbert(depth):
    points, calls = hilbert_recursive(depth)
    iterative_points, iterations = hilbert_iterative(depth)
    size = 4**depth
    adjacent = all(abs(a[0] - b[0]) + abs(a[1] - b[1]) == 1
                   for a, b in zip(points, points[1:]))
    if (points != iterative_points or len(points) != size or len(set(points)) != size
            or not adjacent or calls != (4**(depth + 1) - 1) // 3
            or iterations != depth * size):
        raise RuntimeError("Hilbert comparison failed")
    return points, calls, iterations


def sierpinski(depth):
    """Four rotated motifs of the closed Sierpinski curve (Wirth, section 3.3)."""
    directions = ((1, 0), (1, 1), (0, 1), (-1, 1),
                  (-1, 0), (-1, -1), (0, -1), (1, -1))
    points = [(0, 0)]

    def line(direction, length=1):
        points.append(shift(points[-1], directions[direction % 8], length))

    def motif(kind, level):
        if level == 0:
            return
        turn = 2 * kind
        motif(kind, level - 1)
        line(7 - turn)
        motif((kind + 1) % 4, level - 1)
        line(-turn, 2)
        motif((kind - 1) % 4, level - 1)
        line(1 - turn)
        motif(kind, level - 1)

    for kind in range(4):
        motif(kind, depth)
        line(7 - 2 * kind)
    if points[0] != points[-1] or len(points) - 1 != 4**(depth + 1):
        raise RuntimeError("Sierpinski closure check failed")
    return points


def panel(drawing, points, label, x, y, width, height, color):
    drawing.text(x + width / 2, y + 22, label, 22, "middle", True)
    y += 38
    height -= 42
    xs, ys = zip(*points)
    lx, hx = min(xs), max(xs)
    ly, hy = min(ys), max(ys)
    scale = min((width - 30) / max(hx - lx, 1e-12),
                (height - 20) / max(hy - ly, 1e-12))
    cx = x + width / 2
    cy = y + height / 2
    transformed = [(cx + (a - (lx + hx) / 2) * scale,
                    cy - (b - (ly + hy) / 2) * scale) for a, b in points]
    drawing.polyline(transformed, color, width=1.5)
    if len(points) == 1:
        drawing.add("circle", cx=cx, cy=cy, r=4, fill=color)


def koch_picture(path, depth, angles):
    width = 360 * len(angles)
    drawing = Drawing(width, 395, "Снежинка Коха")
    for i, angle in enumerate(angles):
        points, recursive, iterative = koch(angle, depth)
        print(f"Koch {angle:g} deg, d={depth}: {len(points) - 1} segments; "
              f"recursive visits={recursive}, stack visits={iterative}")
        panel(drawing, points, f"Кох   {angle:g}°   n = {depth}", i * 360, 12,
              360, 360, ("#205a8d", "#287550", "#aa3b26")[i % 3])
    drawing.write(path)


def hilbert_picture(path, depth):
    points, recursive, iterative = hilbert(depth)
    print(f"Hilbert d={depth}: {len(points)} points, {len(points) - 1} segments; "
          f"recursive calls={recursive}, loop steps={iterative}")
    drawing = Drawing(565, 540, "Кривая Гильберта")
    panel(drawing, points, f"Гильберт   n = {depth}", 25, 10, 515, 510, "#205a8d")
    drawing.write(path)


def sierpinski_picture(path, depth):
    points = sierpinski(depth)
    print(f"Sierpinski d={depth}: {len(points) - 1} segments; closed")
    drawing = Drawing(565, 540, "Кривая Серпинского")
    panel(drawing, points, f"Серпинский   n = {depth}", 25, 10, 515, 510, "#287550")
    drawing.write(path)


def all_pictures(out):
    koch_picture(out / "koch_angles.svg", 4, (35, 60, 90))
    hilbert_picture(out / "hilbert.svg", 4)
    sierpinski_picture(out / "sierpinski.svg", 3)
    for depth in (1, 2, 3, 4, 5):
        _, calls, iterations = hilbert(depth)
        print(f"Hilbert comparison: d={depth}, calls={calls}, steps={iterations}")


def valid_depth(value):
    depth = int(value)
    if not 0 <= depth <= 7:
        raise argparse.ArgumentTypeError("depth must be between 0 and 7")
    return depth


def valid_angle(value):
    angle = float(value.replace(",", "."))
    if not 0 < angle < 120:
        raise argparse.ArgumentTypeError("angle must be between 0 and 120 degrees")
    return angle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("all", "koch", "hilbert", "sierpinski"):
        command = commands.add_parser(name)
        command.add_argument("--out", type=Path, default=Path("results"))
        if name != "all":
            command.add_argument("--depth", type=valid_depth, default=4)
        if name == "koch":
            command.add_argument("--angle", type=valid_angle, default=60)
    args = parser.parse_args()
    if args.command == "all":
        all_pictures(args.out)
    elif args.command == "koch":
        koch_picture(args.out / "koch_custom.svg", args.depth, (args.angle,))
    elif args.command == "hilbert":
        hilbert_picture(args.out / "hilbert.svg", args.depth)
    else:
        sierpinski_picture(args.out / "sierpinski.svg", args.depth)


if __name__ == "__main__":
    main()
