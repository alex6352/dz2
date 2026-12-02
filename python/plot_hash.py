"""Plot mean successful and unsuccessful search lengths from the C++ CSVs."""

import argparse
import csv
from itertools import chain
from pathlib import Path

from drawing import Drawing

LABELS = {
    "chain": "Обычные цепочки",
    "sorted_chain": "Сортированные цепочки",
    "linear": "Линейное",
    "quadratic": "Квадратичное",
    "pseudorandom": "Псевдослучайное",
    "double": "Двойное",
    "ordered_quadratic": "Упоряд. квадратичное",
    "ordered_double": "Упоряд. двойное",
}
COLORS = ("#205a8d", "#aa3b26", "#287550", "#80499b", "#9d650d", "#176d76")
DASH = ("", "7 5", "", "7 5", "", "3 4")


def read(path):
    with path.open(newline="", encoding="utf-8") as file:
        rows = {}
        for row in csv.DictReader(file):
            rows.setdefault(row["method"], []).append(
                (int(row["n"]), float(row["successful"]), float(row["unsuccessful"]))
            )
    return {method: sorted(values) for method, values in rows.items()}


def chart(data, title, capacity):
    width = 1120
    picture = Drawing(width, 535, title)
    picture.text(width / 2, 35, title, 26, "middle", True)
    picture.text(width / 2, 62, f"Размер таблицы N = {capacity}", 17, "middle")
    picture.text(28, 89, "Среднее число проб", 16)
    series = list(data)
    for metric, left, subtitle in [(1, 60, "Успешный поиск"),
                                   (2, 625, "Неуспешный поиск")]:
        right, top, bottom = left + 460, 137, 383
        counts = [point[0] for point in data[series[0]]]
        peak = max(row[metric] for row in chain.from_iterable(data.values()))
        step = next(s for s in (0.5, 1, 2, 5, 10, 20, 50, 100) if 5 * s >= peak)
        upper = step * 5

        def x(n):
            return left + 8 + (right - left - 16) * (n - counts[0]) / (counts[-1] - counts[0])

        def y(m):
            return bottom - (bottom - top) * m / upper

        picture.text((left + right) / 2, 116, subtitle, 20, "middle", True)
        for tick in range(6):
            value = tick * step
            picture.line(left, y(value), right, y(value), "#dce3eb")
            picture.text(left - 9, y(value) + 5, f"{value:g}".replace(".", ","), 15, "end")
        for count in counts:
            picture.line(x(count), top, x(count), bottom, "#edf0f4")
            picture.text(x(count), bottom + 22, str(count), 15, "middle")
        picture.line(left, top, left, bottom)
        picture.line(left, bottom, right, bottom)
        picture.text((left + right) / 2, bottom + 50, "Число ключей n", 16, "middle")
        for i, method in enumerate(series):
            points = [(x(row[0]), y(row[metric])) for row in data[method]]
            style = {"stroke_dasharray": DASH[i]} if DASH[i] else {}
            picture.polyline(points, COLORS[i], width=3, **style)
            for px, py in points:
                picture.add("circle", cx=px, cy=py, r=3.0, fill=COLORS[i])
    for i, method in enumerate(series):
        x0, y0 = 112 + (i % 3) * 327, 471 + (i // 3) * 32
        style = {"stroke_dasharray": DASH[i]} if DASH[i] else {}
        picture.line(x0, y0 - 5, x0 + 29, y0 - 5, COLORS[i], width=3, **style)
        picture.text(x0 + 40, y0, LABELS[method], 17)
    return picture


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=Path("results"))
    args = parser.parse_args()
    for name, title, capacity in [("chaining", "Прямое связывание", 10),
                                  ("open_addressing", "Открытая адресация", 101)]:
        try:
            picture = chart(read(args.out / f"{name}.csv"), title, capacity)
        except (OSError, ValueError, KeyError) as error:
            parser.exit(1, f"Cannot read experiment results: {error}\n")
        path = args.out / f"{name}.svg"
        picture.write(path)
        print(path)


if __name__ == "__main__":
    main()
