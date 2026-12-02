"""Small SVG writer for the charts and fractals; uses only the standard library."""

from pathlib import Path
from xml.etree import ElementTree as ET


class Drawing:
    def __init__(self, width, height, title):
        self.root = ET.Element("svg", xmlns="http://www.w3.org/2000/svg",
                               viewBox=f"0 0 {width} {height}",
                               width=str(width), height=str(height))
        ET.SubElement(self.root, "title").text = title
        self.add("rect", x=0, y=0, width=width, height=height, fill="#ffffff")

    def add(self, tag, **attrs):
        return ET.SubElement(self.root, tag, {
            key.replace("_", "-"): str(value) for key, value in attrs.items()
        })

    def line(self, x1, y1, x2, y2, color="#26374a", width=1, **attrs):
        self.add("line", x1=x1, y1=y1, x2=x2, y2=y2,
                 stroke=color, stroke_width=width, **attrs)

    def polyline(self, points, color, width=2, **attrs):
        self.add("polyline", points=" ".join(f"{x:.3f},{y:.3f}" for x, y in points),
                 fill="none", stroke=color, stroke_width=width,
                 stroke_linejoin="round", stroke_linecap="round", **attrs)

    def text(self, x, y, label, size=17, anchor="start", bold=False):
        self.add("text", x=x, y=y, fill="#192d43", font_size=size,
                 font_family="Segoe UI, Arial, sans-serif", text_anchor=anchor,
                 font_weight="bold" if bold else "normal").text = label

    def write(self, path):
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        ET.ElementTree(self.root).write(path, encoding="utf-8", xml_declaration=True)
