import csv
import html
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parent
RESULTS = ROOT / "results.csv"
PLOTS = ROOT / "plots"

COLORS = {
    "quick_sort": "#1f77b4",
    "merge_sort": "#ff7f0e",
    "string_quick_sort": "#2ca02c",
    "string_merge_sort": "#d62728",
    "msd_radix_sort": "#9467bd",
    "msd_radix_quick_sort": "#8c564b",
}


def read_rows():
    with RESULTS.open(newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def nice_name(name):
    return name.replace("_", " ")


def scale(value, source_min, source_max, target_min, target_max):
    if source_max == source_min:
        return (target_min + target_max) / 2
    part = (value - source_min) / (source_max - source_min)
    return target_min + part * (target_max - target_min)


def polyline(points):
    return " ".join(f"{x:.2f},{y:.2f}" for x, y in points)


def make_svg(rows, dataset, metric, ylabel, filename):
    width = 1100
    height = 680
    left = 88
    right = 250
    top = 58
    bottom = 86
    plot_w = width - left - right
    plot_h = height - top - bottom

    grouped = defaultdict(list)
    for row in rows:
        if row["dataset"] == dataset:
            grouped[row["algorithm"]].append((int(row["size"]), float(row[metric])))

    all_x = [x for values in grouped.values() for x, _ in values]
    all_y = [y for values in grouped.values() for _, y in values]
    x_min, x_max = min(all_x), max(all_x)
    y_min, y_max = 0.0, max(all_y) * 1.08

    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="white"/>',
        '<style>text{font-family:Arial,Helvetica,sans-serif;fill:#222}.title{font-size:24px;font-weight:700}.axis{font-size:14px}.tick{font-size:12px;fill:#555}.legend{font-size:13px}.grid{stroke:#ddd;stroke-width:1}.axisline{stroke:#222;stroke-width:1.5}</style>',
        f'<text class="title" x="{left}" y="34">{html.escape(dataset)}: {html.escape(ylabel)}</text>',
    ]

    for i in range(6):
        value = y_min + (y_max - y_min) * i / 5
        y = scale(value, y_min, y_max, top + plot_h, top)
        parts.append(f'<line class="grid" x1="{left}" y1="{y:.2f}" x2="{left + plot_w}" y2="{y:.2f}"/>')
        parts.append(f'<text class="tick" x="{left - 10}" y="{y + 4:.2f}" text-anchor="end">{value:.0f}</text>')

    for size in range(500, 3001, 500):
        x = scale(size, x_min, x_max, left, left + plot_w)
        parts.append(f'<line class="grid" x1="{x:.2f}" y1="{top}" x2="{x:.2f}" y2="{top + plot_h}"/>')
        parts.append(f'<text class="tick" x="{x:.2f}" y="{top + plot_h + 24}" text-anchor="middle">{size}</text>')

    parts.append(f'<line class="axisline" x1="{left}" y1="{top + plot_h}" x2="{left + plot_w}" y2="{top + plot_h}"/>')
    parts.append(f'<line class="axisline" x1="{left}" y1="{top}" x2="{left}" y2="{top + plot_h}"/>')
    parts.append(f'<text class="axis" x="{left + plot_w / 2}" y="{height - 28}" text-anchor="middle">Размер массива</text>')
    parts.append(f'<text class="axis" transform="translate(24 {top + plot_h / 2}) rotate(-90)" text-anchor="middle">{html.escape(ylabel)}</text>')

    legend_x = left + plot_w + 30
    legend_y = top + 10

    for index, algorithm in enumerate(sorted(grouped)):
        values = sorted(grouped[algorithm])
        points = [
            (
                scale(x, x_min, x_max, left, left + plot_w),
                scale(y, y_min, y_max, top + plot_h, top),
            )
            for x, y in values
        ]
        color = COLORS.get(algorithm, "#333")
        parts.append(f'<polyline fill="none" stroke="{color}" stroke-width="2.2" points="{polyline(points)}"/>')
        for x, y in points:
            parts.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="2.7" fill="{color}"/>')

        y = legend_y + index * 28
        parts.append(f'<line x1="{legend_x}" y1="{y}" x2="{legend_x + 22}" y2="{y}" stroke="{color}" stroke-width="3"/>')
        parts.append(f'<text class="legend" x="{legend_x + 32}" y="{y + 4}">{html.escape(nice_name(algorithm))}</text>')

    parts.append("</svg>")
    (PLOTS / filename).write_text("\n".join(parts), encoding="utf-8")


def main():
    PLOTS.mkdir(exist_ok=True)
    rows = read_rows()
    datasets = sorted({row["dataset"] for row in rows})

    for dataset in datasets:
        make_svg(rows, dataset, "time_us", "Время, мкс", f"{dataset}_time.svg")
        make_svg(rows, dataset, "char_comparisons", "Посимвольные сравнения", f"{dataset}_comparisons.svg")


if __name__ == "__main__":
    main()
