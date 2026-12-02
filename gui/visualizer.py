import json
import sys
from pathlib import Path
from typing import Any

import matplotlib.pyplot as plt
from matplotlib.backends.backend_qtagg import FigureCanvasQTAgg, NavigationToolbar2QT
from matplotlib.figure import Figure
from matplotlib.patches import Rectangle
from PyQt6.QtCore import Qt
from PyQt6.QtGui import QAction
from PyQt6.QtWidgets import (
    QApplication,
    QFileDialog,
    QHBoxLayout,
    QLabel,
    QMainWindow,
    QMessageBox,
    QPushButton,
    QVBoxLayout,
    QWidget,
)


class TreeVisualizerWindow(QMainWindow):
    def __init__(self, file_path: Path | None = None, parent_manager: list["TreeVisualizerWindow"] | None = None):
        super().__init__()
        self.parent_manager = parent_manager
        self.current_file: Path | None = None
        self.data: dict[str, Any] = {}

        self.setWindowTitle("Визуализатор дерева Штейнера")
        self.resize(1050, 780)

        self._init_ui()
        if file_path is not None:
            self.load_file(file_path)

    def _init_ui(self) -> None:
        menu_bar = self.menuBar()
        file_menu = menu_bar.addMenu("Файл")

        open_here_action = QAction("Открыть в этом окне...", self)
        open_here_action.triggered.connect(lambda: self.open_file_dialog(new_window=False))
        file_menu.addAction(open_here_action)

        open_new_action = QAction("Открыть в новом окне...", self)
        open_new_action.triggered.connect(lambda: self.open_file_dialog(new_window=True))
        file_menu.addAction(open_new_action)

        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        main_layout = QVBoxLayout(central_widget)

        top_bar = QHBoxLayout()
        self.btn_open_current = QPushButton("Открыть файл")
        self.btn_open_current.clicked.connect(lambda: self.open_file_dialog(new_window=False))

        self.btn_open_new = QPushButton("Открыть в новом окне")
        self.btn_open_new.clicked.connect(lambda: self.open_file_dialog(new_window=True))

        self.status_label = QLabel("Файл не загружен")
        self.status_label.setAlignment(Qt.AlignmentFlag.AlignRight | Qt.AlignmentFlag.AlignVCenter)

        top_bar.addWidget(self.btn_open_current)
        top_bar.addWidget(self.btn_open_new)
        top_bar.addStretch()
        top_bar.addWidget(self.status_label)
        main_layout.addLayout(top_bar)

        self.figure = Figure(figsize=(8, 6), dpi=100)
        self.canvas = FigureCanvasQTAgg(self.figure)
        self.toolbar = NavigationToolbar2QT(self.canvas, self)

        main_layout.addWidget(self.toolbar)
        main_layout.addWidget(self.canvas)

    def open_file_dialog(self, new_window: bool = False) -> None:
        file_str, _ = QFileDialog.getOpenFileName(
            self,
            "Выберите JSON файл (входной конфиг или результат)",
            "",
            "JSON Files (*.json);;All Files (*)",
        )
        if not file_str:
            return

        selected_path = Path(file_str)
        if new_window:
            win = TreeVisualizerWindow(file_path=selected_path, parent_manager=self.parent_manager)
            if self.parent_manager is not None:
                self.parent_manager.append(win)
            win.show()
        else:
            self.load_file(selected_path)

    def load_file(self, file_path: Path) -> None:
        try:
            with open(file_path, "r", encoding="utf-8") as f:
                self.data = json.load(f)
        except Exception as exc:
            QMessageBox.critical(self, "Ошибка чтения", f"Не удалось прочитать файл:\n{exc}")
            return

        self.current_file = file_path
        self.setWindowTitle(f"Визуализатор — {file_path.name}")
        self.render_data()

    def render_data(self) -> None:
        self.figure.clear()
        ax = self.figure.add_subplot(111)

        if not isinstance(self.data, dict):
            self.status_label.setText("Некорректный формат JSON")
            self.canvas.draw()
            return

        nets = self.data.get("nets", [])
        has_edges = any("edges" in net for net in nets)
        has_input_schema = (
            "grid" in self.data
            or "design" in self.data
            or "obstacles" in self.data
            or any("pins" in net or "terminals" in net for net in nets)
        )

        if has_input_schema and not has_edges:
            self.draw_input_config(ax)
            mode_text = "Режим: Входной конфиг"
        elif has_edges:
            if has_input_schema:
                self.draw_grid_and_obstacles(ax)
            self.draw_output_solution(ax)
            mode_text = "Режим: Результат маршрутизации"
        else:
            self.draw_input_config(ax)
            mode_text = "Режим: Конфигурация"

        file_name = self.current_file.name if self.current_file else ""
        self.status_label.setText(f"{file_name} | {mode_text}")
        ax.grid(True, linestyle="--", alpha=0.4)
        ax.set_aspect("equal", adjustable="box")
        self.figure.tight_layout()
        self.canvas.draw()

    def _get_grid_dimensions(self) -> tuple[float | None, float | None]:
        """Извлекает размеры сетки из старого ('grid') или нового ('design') формата."""
        if "design" in self.data and isinstance(self.data["design"], dict):
            design = self.data["design"]
            return design.get("grid_width"), design.get("grid_height")
        if "grid" in self.data and isinstance(self.data["grid"], dict):
            grid = self.data["grid"]
            return grid.get("width"), grid.get("height")
        return None, None

    def draw_grid_and_obstacles(self, ax) -> None:
        """Отрисовка границ поля и препятствий с поддержкой разных схем JSON."""
        width, height = self._get_grid_dimensions()
        if width is not None and height is not None:
            ax.set_xlim(0, width)
            ax.set_ylim(0, height)
            ax.plot([0, width, width, 0, 0], [0, 0, height, height, 0], color="black", linewidth=1.2)

        obstacles = self.data.get("obstacles", [])
        layer_styles = {
            "L1": {"facecolor": "#d9534f", "edgecolor": "#a94442", "hatch": ""},
            "L2": {"facecolor": "#5bc0de", "edgecolor": "#2a6496", "hatch": "//"},
        }
        seen_obs_labels: set[str] = set()

        for obs in obstacles:
            x = obs.get("x_start", obs.get("x", obs.get("x1")))
            y = obs.get("y_start", obs.get("y", obs.get("y1")))
            if x is None or y is None:
                continue

            w = obs.get("width")
            h = obs.get("height")
            if w is None:
                x_end = obs.get("x_end", obs.get("x2"))
                if x_end is not None:
                    w = x_end - x
            if h is None:
                y_end = obs.get("y_end", obs.get("y2"))
                if y_end is not None:
                    h = y_end - y

            if w is None or h is None:
                continue

            layer = obs.get("layer", "")
            style = layer_styles.get(layer, {"facecolor": "#d9534f", "edgecolor": "#a94442", "hatch": ""})
            obs_label_key = f"Препятствие ({layer})" if layer else "Препятствие"
            legend_label = obs_label_key if obs_label_key not in seen_obs_labels else None
            seen_obs_labels.add(obs_label_key)

            rect = Rectangle(
                (x, y),
                w,
                h,
                facecolor=style["facecolor"],
                edgecolor=style["edgecolor"],
                hatch=style["hatch"],
                alpha=0.4,
                label=legend_label,
                zorder=2,
            )
            ax.add_patch(rect)

            obs_id = obs.get("id")
            if obs_id:
                label_txt = f"{obs_id}\n({layer})" if layer else str(obs_id)
                ax.text(
                    x + w / 2,
                    y + h / 2,
                    label_txt,
                    ha="center",
                    va="center",
                    fontsize=7,
                    color="#222222",
                    alpha=0.85,
                    zorder=3,
                )

    def draw_input_config(self, ax) -> None:
        """Отрисовка входного файла конфигурации (сетка, препятствия, терминалы/пины цепей)."""
        self.draw_grid_and_obstacles(ax)

        nets = self.data.get("nets", [])
        colors = plt.get_cmap("tab10")
        layer_markers = {"L1": "o", "L2": "s", "L3": "^"}

        for i, net in enumerate(nets):
            net_id = net.get("net_id", f"Net_{i}")
            weight = net.get("weight")
            nodes = net.get("terminals") if "terminals" in net else net.get("pins", [])
            if not nodes:
                continue

            color = colors(i % 10)
            net_label = f"{net_id} (w={weight}, пины: {len(nodes)})" if weight is not None else f"{net_id} (пины: {len(nodes)})"

            # Группируем точки по слоям, чтобы задать разные маркеры (круг для L1, квадрат для L2)
            by_layer: dict[str, list[dict[str, Any]]] = {}
            for node in nodes:
                layer = node.get("layer", "default")
                by_layer.setdefault(layer, []).append(node)

            first_group = True
            for layer, layer_nodes in by_layer.items():
                xs = [p["x"] for p in layer_nodes]
                ys = [p["y"] for p in layer_nodes]
                marker = layer_markers.get(layer, "o")
                ax.scatter(
                    xs,
                    ys,
                    color=color,
                    marker=marker,
                    s=75,
                    edgecolors="black",
                    linewidths=0.6,
                    zorder=4,
                    label=net_label if first_group else None,
                )
                first_group = False

                for p in layer_nodes:
                    px, py = p["x"], p["y"]
                    pin_id = p.get("id", net_id)
                    p_layer = p.get("layer")
                    annot_text = f"{pin_id} [{p_layer}]" if p_layer else str(pin_id)
                    ax.annotate(
                        annot_text,
                        (px, py),
                        textcoords="offset points",
                        xytext=(5, 5),
                        fontsize=7.5,
                        color=color,
                        fontweight="bold",
                    )

        if nets or self.data.get("obstacles"):
            ax.legend(loc="upper left", bbox_to_anchor=(1.02, 1.0), borderaxespad=0.0, fontsize=8)
        ax.set_title("Входной конфиг (терминалы и препятствия)")

    def draw_output_solution(self, ax) -> None:
        """Отрисовка выходного файла с построенными рёбрами дерева Штейнера."""
        colors = plt.get_cmap("tab10")

        nets = self.data.get("nets", [])
        for i, net in enumerate(nets):
            net_id = net.get("net_id", f"Net_{i}")
            edges = net.get("edges", [])
            color = colors(i % 10)

            points_x = []
            points_y = []
            for j, edge in enumerate(edges):
                p1 = edge.get("from", {})
                p2 = edge.get("to", {})
                x1, y1 = p1.get("x", 0), p1.get("y", 0)
                x2, y2 = p2.get("x", 0), p2.get("y", 0)
                ax.plot(
                    [x1, x2],
                    [y1, y2],
                    color=color,
                    linewidth=2.0,
                    label=net_id if j == 0 else None,
                    zorder=3,
                )
                points_x.extend([x1, x2])
                points_y.extend([y1, y2])

            if points_x:
                ax.scatter(points_x, points_y, color=color, s=40, zorder=4)

        if nets:
            ax.legend(loc="upper left", bbox_to_anchor=(1.02, 1.0), borderaxespad=0.0, fontsize=8)
        ax.set_title("Построенные деревья Штейнера")

    def closeEvent(self, event) -> None:
        if self.parent_manager is not None and self in self.parent_manager:
            self.parent_manager.remove(self)
        super().closeEvent(event)


def main() -> int:
    app = QApplication(sys.argv)
    windows: list[TreeVisualizerWindow] = []

    initial_path: Path | None = None
    if len(sys.argv) > 1:
        candidate = Path(sys.argv[1])
        if candidate.is_file():
            initial_path = candidate
    else:
        default_test = Path(__file__).resolve().parent / "test.json"
        if default_test.is_file():
            initial_path = default_test

    main_win = TreeVisualizerWindow(file_path=initial_path, parent_manager=windows)
    windows.append(main_win)
    main_win.show()

    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
