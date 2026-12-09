import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

from matplotlib import pyplot as plt

# Подписи для порядков входных данных
ORDER_LABELS = {
    "random": "Random (mean of 100)",
    "ascending": "Ascending",
    "descending": "Descending",
}

# Стиль по умолчанию: цвет, маркер, тип линии (любые значения matplotlib)
DEFAULT_STYLES = {
    "random": {"color": "tab:blue", "marker": "o", "linestyle": "-"},
    "ascending": {"color": "tab:orange", "marker": "*", "linestyle": "--"},
    "descending": {"color": "tab:green", "marker": "^", "linestyle": ":"},
}


def read_results(path):
    results = {}
    with path.open(newline="", encoding="utf-8") as file:
        for row in csv.DictReader(file):
            key = row["algorithm"], row["input_order"]
            point = int(row["size"]), float(row["comparisons"]), float(row["copies"])
            results.setdefault(key, []).append(point)
    return results


def plot_results(results, output, styles=None):
    merged_styles = {order: dict(style) for order, style in DEFAULT_STYLES.items()}
    for order, style in (styles or {}).items():
        merged_styles.setdefault(order, {}).update(style)

    algorithms = [
        ("selection", "Selection sort"),
        ("shell", "Shell sort"),
        ("heap", "Heap sort"),
    ]
    figure, axes = plt.subplots(2, 3, figsize=(12, 6.5), layout="constrained")
    for column, (algorithm, title) in enumerate(algorithms):
        axes[0, column].set_title(title)
        for row, metric in enumerate(("Comparisons", "Copies")):
            axis = axes[row, column]
            for order, style in merged_styles.items():
                if (algorithm, order) not in results:
                    continue
                points = sorted(results[algorithm, order])
                sizes = [point[0] for point in points]
                values = [point[row + 1] for point in points]
                axis.plot(
                    sizes,
                    values,
                    label=ORDER_LABELS.get(order, order),
                    **style,
                )
            axis.set_xscale("log")
            axis.set_yscale("log")
            axis.set_xticks(
                [1000, 5000, 10000, 25000, 50000], ["1k", "5k", "10k", "25k", "50k"]
            )
            axis.tick_params(axis="x", which="minor", labelbottom=False)
            axis.grid(alpha=0.25)
            if column == 0:
                axis.set_ylabel(metric)
            if row == 1:
                axis.set_xlabel("Input size")

    handles, labels = axes[0, 0].get_legend_handles_labels()
    figure.legend(handles, labels, loc="outside lower center", ncols=3, frameon=False)
    figure.savefig(output, dpi=160)
    plt.close(figure)


if __name__ == "__main__":
    report_dir = Path(__file__).resolve().parent / "report"
    custom_styles = {
        "random": {"color": "pink", "marker": "$\u2665$", "linestyle": "-."},
        "ascending": {"color": "#6d3aba"},  # меняем только цвет
        "descending": {"color": "#5e9fea", "marker": "^", "linewidth": 2},
    }
    plot_results(
        read_results(report_dir / "results.csv"),
        report_dir / "operations.png",
        styles=custom_styles,
    )