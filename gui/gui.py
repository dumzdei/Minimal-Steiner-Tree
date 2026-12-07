"""@file gui.py
@brief Графический редактор входных JSON и просмотрщик результата.
@details Интерфейс позволяет открыть и сохранить конфигурацию, асинхронно
запустить C++-вычислитель, проверить JSON-результат и отрисовать его рёбра.
"""

import json
import sys
from pathlib import Path
from typing import Any

if getattr(sys, "frozen", False):
    PROJECT_ROOT = Path(sys.executable).resolve().parents[1]
else:
    PROJECT_ROOT = Path(__file__).resolve().parents[1]
if str(PROJECT_ROOT) not in sys.path:
    sys.path.insert(0, str(PROJECT_ROOT))

from validator.validator import validate

from matplotlib.backends.backend_qtagg import FigureCanvasQTAgg, NavigationToolbar2QT
from matplotlib.collections import LineCollection
from matplotlib.figure import Figure
from matplotlib.patches import Rectangle
from matplotlib.ticker import MultipleLocator
from PyQt6.QtCore import QDir, QPoint, QProcess, QSize, Qt
from PyQt6.QtGui import (
    QAction,
    QColor,
    QFileSystemModel,
    QFont,
    QIcon,
    QPainter,
    QPen,
    QPixmap,
    QPolygon,
    QTextCursor,
)
from PyQt6.QtWidgets import (
    QApplication,
    QFileDialog,
    QFrame,
    QHeaderView,
    QLabel,
    QListWidget,
    QListWidgetItem,
    QMainWindow,
    QMessageBox,
    QPlainTextEdit,
    QSplitter,
    QStatusBar,
    QTableWidget,
    QTableWidgetItem,
    QTabWidget,
    QToolBar,
    QToolButton,
    QTreeView,
    QVBoxLayout,
    QWidget,
)

INPUT_DIR = PROJECT_ROOT / "input"
OUTPUT_DIR = PROJECT_ROOT / "output"
RESULT_PATH = OUTPUT_DIR / "result.json"
DEFAULT_EXECUTABLE = PROJECT_ROOT / ("SteinerTree.exe" if sys.platform == "win32" else "SteinerTree")
NET_COLORS = ["#1f77b4", "#d62728", "#2ca02c", "#9467bd", "#ff7f0e", "#17becf"]
LAYER_ACCENTS = ["#2b5b84", "#b85d19", "#2e7d32", "#6a1b9a", "#00838f"]


class PlotTab(QWidget):
    """@brief Отдельная вкладка с холстом Matplotlib и панелью инструментов."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.figure = Figure(figsize=(8.5, 7.5), dpi=100)
        self.axes = self.figure.add_subplot(111)
        self.canvas = FigureCanvasQTAgg(self.figure)
        self.toolbar = NavigationToolbar2QT(self.canvas, self)

        layout = QVBoxLayout(self)
        layout.setContentsMargins(4, 4, 4, 4)
        layout.addWidget(self.toolbar)
        layout.addWidget(self.canvas)


class ResultWindow(QMainWindow):
    """@brief Окно визуализации терминалов, MST и дерева Штейнера."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.result_data: dict[str, Any] | None = None
        self.input_data: dict[str, Any] | None = None
        self.layer_order: list[str] = []
        self.setWindowTitle("Результат — Steiner Tree")
        self.resize(1460, 880)

        self._create_layer_panel()
        self._create_plot_tabs()
        self._create_stats_panel()

        splitter = QSplitter(Qt.Orientation.Horizontal)
        splitter.addWidget(self.layer_panel)
        splitter.addWidget(self.view_tabs)
        splitter.addWidget(self.stats_panel)
        splitter.setSizes([190, 860, 410])
        self.setCentralWidget(splitter)

        self._draw_placeholder()

    def _create_layer_panel(self) -> None:
        """@brief Создаёт минималистичную левую панель слоёв с белыми подписями."""
        self.layer_panel = QFrame()
        self.layer_panel.setFrameShape(QFrame.Shape.StyledPanel)
        self.layer_panel.setMinimumWidth(160)
        self.layer_panel.setMaximumWidth(260)
        self.layer_panel.setStyleSheet("QFrame { background-color: #1e1e1e; border: 1px solid #3c3c3c; }")

        layout = QVBoxLayout(self.layer_panel)
        layout.setContentsMargins(8, 8, 8, 8)
        layout.setSpacing(6)

        title = QLabel("Слои")
        title.setStyleSheet("font-weight: bold; font-size: 13px; color: #ffffff; border: none;")
        layout.addWidget(title)

        self.layer_list = QListWidget()
        self.layer_list.setIconSize(QSize(34, 16))
        self.layer_list.setSelectionMode(QListWidget.SelectionMode.NoSelection)
        self.layer_list.setFocusPolicy(Qt.FocusPolicy.NoFocus)
        self.layer_list.setStyleSheet(
            "QListWidget { border: 1px solid #3c3c3c; border-radius: 4px; background: #252526; color: #ffffff; font-size: 12px; }"
            "QListWidget::item { padding: 6px 4px; border-bottom: 1px solid #333333; color: #ffffff; }"
            "QListWidget::indicator { width: 15px; height: 15px; }"
        )
        self.layer_list.itemChanged.connect(self.draw_result)
        layout.addWidget(self.layer_list, stretch=1)

    def _create_plot_tabs(self) -> None:
        """@brief Создаёт центральную область с тремя вкладками графиков."""
        self.view_tabs = QTabWidget()
        self.tab_terminals = PlotTab(self)
        self.tab_mst = PlotTab(self)
        self.tab_steiner = PlotTab(self)

        self.view_tabs.addTab(self.tab_terminals, "1. Терминалы и препятствия")
        self.view_tabs.addTab(self.tab_mst, "2. MST")
        self.view_tabs.addTab(self.tab_steiner, "3. Дерево Штейнера")

    def _create_stats_panel(self) -> None:
        """@brief Создаёт правую панель с параметрами алгоритма и таблицей метрик."""
        self.stats_panel = QFrame()
        self.stats_panel.setFrameShape(QFrame.Shape.StyledPanel)
        self.stats_panel.setMinimumWidth(350)
        self.stats_panel.setMaximumWidth(520)
        self.stats_panel.setStyleSheet("QFrame { background-color: #1e1e1e; border: 1px solid #3c3c3c; }")

        layout = QVBoxLayout(self.stats_panel)
        layout.setContentsMargins(8, 8, 8, 8)
        layout.setSpacing(8)

        algo_title = QLabel("Parameters & Summary")
        algo_title.setStyleSheet("font-weight: bold; font-size: 13px; color: #ffffff; border: none;")
        layout.addWidget(algo_title)

        self.algo_info_label = QLabel("No data")
        self.algo_info_label.setWordWrap(True)
        self.algo_info_label.setTextInteractionFlags(Qt.TextInteractionFlag.TextSelectableByMouse)
        self.algo_info_label.setStyleSheet(
            "QLabel { background-color: #252526; color: #ffffff; border: 1px solid #3c3c3c; "
            "border-radius: 4px; padding: 8px; font-size: 11px; line-height: 1.35; }"
        )
        layout.addWidget(self.algo_info_label)

        table_title = QLabel("Nets Breakdown")
        table_title.setStyleSheet("font-weight: bold; font-size: 13px; color: #ffffff; border: none;")
        layout.addWidget(table_title)

        self.nets_table = QTableWidget(0, 5)
        self.nets_table.setHorizontalHeaderLabels(["Net", "Pins", "MST", "Steiner", "Gain"])
        self.nets_table.verticalHeader().setVisible(False)
        self.nets_table.setEditTriggers(QTableWidget.EditTrigger.NoEditTriggers)
        self.nets_table.setSelectionBehavior(QTableWidget.SelectionBehavior.SelectRows)
        self.nets_table.setAlternatingRowColors(True)
        self.nets_table.setStyleSheet(
            "QTableWidget { border: 1px solid #3c3c3c; border-radius: 4px; font-size: 11px; "
            "background-color: #252526; alternate-background-color: #2d2d30; color: #ffffff; gridline-color: #3c3c3c; }"
            "QHeaderView::section { background-color: #333337; color: #ffffff; font-weight: bold; padding: 4px; border: none; border-bottom: 1px solid #3c3c3c; }"
        )
        self.nets_table.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        layout.addWidget(self.nets_table, stretch=1)

    def _make_layer_swatch(self, index: int, is_dashed: bool) -> QIcon:
        """@brief Рисует мини-иконку стиля слоя."""
        pixmap = QPixmap(34, 16)
        pixmap.fill(Qt.GlobalColor.transparent)
        painter = QPainter(pixmap)
        painter.setRenderHint(QPainter.RenderHint.Antialiasing)

        color = QColor(LAYER_ACCENTS[index % len(LAYER_ACCENTS)])
        fill = QColor(color)
        fill.setAlpha(75)
        painter.setBrush(fill)
        painter.setPen(QPen(color, 1.2))
        painter.drawRect(1, 2, 12, 12)

        line_pen = QPen(color, 2.2)
        if is_dashed:
            line_pen.setStyle(Qt.PenStyle.DashLine)
        painter.setPen(line_pen)
        painter.drawLine(16, 8, 33, 8)

        painter.end()
        return QIcon(pixmap)

    def _is_layer_dashed(self, layer_id: str) -> bool:
        return (self.layer_order.index(layer_id) % 2 == 1) if layer_id in self.layer_order else (layer_id == "L2")

    def _populate_layers(self, design: dict[str, Any], obstacles: list[dict[str, Any]], nets: list[dict[str, Any]]) -> None:
        """@brief Собирает список всех слоёв и оставляет только их короткие имена."""
        prev_states = {
            str(self.layer_list.item(row).data(Qt.ItemDataRole.UserRole)): self.layer_list.item(row).checkState()
            for row in range(self.layer_list.count())
        }

        ordered_layers: list[str] = []

        def add_layer(lid: Any) -> None:
            if lid and str(lid) not in ordered_layers:
                ordered_layers.append(str(lid))

        for layer_obj in design.get("layers", []):
            if isinstance(layer_obj, dict):
                add_layer(layer_obj.get("id"))

        for obs in obstacles:
            if isinstance(obs, dict):
                add_layer(obs.get("layer"))

        for net in nets:
            if not isinstance(net, dict):
                continue
            for term in net.get("terminals", []):
                if isinstance(term, dict):
                    add_layer(term.get("layer"))
            for tree_key in ("mst", "steiner"):
                tree = net.get(tree_key)
                if isinstance(tree, dict):
                    for edge in tree.get("edges", []):
                        for end_key in ("from", "to"):
                            pt = edge.get(end_key)
                            if isinstance(pt, dict):
                                add_layer(pt.get("layer"))

        self.layer_order = ordered_layers or ["L1", "L2"]
        self.layer_list.blockSignals(True)
        self.layer_list.clear()

        for idx, lid in enumerate(self.layer_order):
            item = QListWidgetItem(self._make_layer_swatch(idx, self._is_layer_dashed(lid)), lid)
            item.setData(Qt.ItemDataRole.UserRole, lid)
            item.setFlags(Qt.ItemFlag.ItemIsEnabled | Qt.ItemFlag.ItemIsUserCheckable)
            item.setForeground(QColor("#ffffff"))
            item.setCheckState(prev_states.get(lid, Qt.CheckState.Checked))
            self.layer_list.addItem(item)

        self.layer_list.blockSignals(False)

    def _visible_layers(self) -> set[str]:
        return {
            str(self.layer_list.item(row).data(Qt.ItemDataRole.UserRole))
            for row in range(self.layer_list.count())
            if self.layer_list.item(row).checkState() == Qt.CheckState.Checked
        }

    def show_result(self, data: dict[str, Any], input_data: dict[str, Any] | None = None) -> str:
        """@brief Загружает выходные данные в окно, выводит на передний план и возвращает сводку."""
        self.result_data = data
        self.input_data = input_data
        self._populate_layers(
            data.get("design", {}),
            data.get("obstacles", []),
            data.get("nets", []),
        )
        summary = self._update_summary_widgets()
        self.draw_result()
        self.show()
        self.raise_()
        self.activateWindow()
        return summary

    def _get_steiner_params(self) -> dict[str, Any]:
        """@brief Извлекает steiner_params из результата или входного JSON."""
        for source in (self.result_data, self.input_data):
            if isinstance(source, dict) and isinstance(source.get("steiner_params"), dict):
                return source["steiner_params"]
        return {}

    def _update_summary_widgets(self) -> str:
        """@brief Обновляет карточку параметров, таблицу метрик и возвращает текстовую сводку."""
        if not isinstance(self.result_data, dict):
            return ""

        design = self.result_data.get("design", {})
        obstacles = self.result_data.get("obstacles", [])
        nets = self.result_data.get("nets", [])
        params = self._get_steiner_params()

        total_terminals = 0
        total_mst_cost = 0.0
        total_steiner_cost = 0.0
        total_sp_count = 0
        total_steiner_vias = 0
        log_lines: list[str] = []

        self.nets_table.setRowCount(len(nets) + 1)

        for row, net in enumerate(nets):
            if not isinstance(net, dict):
                continue
            net_id = str(net.get("net_id", f"N{row + 1}"))
            weight = float(net.get("weight", 1.0))
            terms = net.get("terminals", [])
            total_terminals += len(terms)

            mst = net.get("mst") if isinstance(net.get("mst"), dict) else {}
            steiner = net.get("steiner") if isinstance(net.get("steiner"), dict) else {}

            mst_cost = float(mst.get("total_cost", 0.0))
            st_cost = float(steiner.get("total_cost", 0.0))
            total_mst_cost += mst_cost
            total_steiner_cost += st_cost

            mst_vias = len(mst.get("vias", []))
            st_vias = len(steiner.get("vias", []))
            total_steiner_vias += st_vias

            sp_points = {
                (float(pt.get("x", 0)), float(pt.get("y", 0)))
                for edge in steiner.get("edges", [])
                for end_key in ("from", "to")
                if isinstance((pt := edge.get(end_key)), dict) and int(pt.get("sp", 0)) == 1
            }
            total_sp_count += len(sp_points)

            diff_pct = ((mst_cost - st_cost) / mst_cost * 100.0) if mst_cost > 0 else 0.0

            net_item = QTableWidgetItem(f"{net_id} (w={weight:g})")
            net_item.setForeground(QColor("#ffffff"))
            font = net_item.font()
            font.setBold(True)
            net_item.setFont(font)

            self.nets_table.setItem(row, 0, net_item)
            self.nets_table.setItem(row, 1, self._centered_item(str(len(terms))))
            self.nets_table.setItem(row, 2, self._centered_item(f"{mst_cost:.1f}"))
            self.nets_table.setItem(row, 3, self._centered_item(f"{st_cost:.1f}"))

            gain_item = self._centered_item(f"{diff_pct:+.1f}%")
            gain_item.setForeground(QColor("#57e389" if diff_pct > 0 else "#ffffff"))
            self.nets_table.setItem(row, 4, gain_item)

            log_lines.append(
                f"  {net_id} (w={weight:g}, pins={len(terms)}): "
                f"MST={mst_cost:.2f} (via:{mst_vias}) -> Steiner={st_cost:.2f} "
                f"(+{len(sp_points)} SP, via:{st_vias}, gain {diff_pct:+.1f}%)"
            )

        total_diff_pct = ((total_mst_cost - total_steiner_cost) / total_mst_cost * 100.0) if total_mst_cost > 0 else 0.0

        sum_row = len(nets)
        bold_font = QFont()
        bold_font.setBold(True)

        sum_items = [
            f"TOTAL ({len(nets)})",
            str(total_terminals),
            f"{total_mst_cost:.1f}",
            f"{total_steiner_cost:.1f}",
            f"{total_diff_pct:+.1f}%",
        ]
        for col, text_val in enumerate(sum_items):
            cell = self._centered_item(text_val)
            cell.setFont(bold_font)
            cell.setBackground(QColor("#333337"))
            cell.setForeground(QColor("#57e389" if col == 4 and total_diff_pct > 0 else "#ffffff"))
            self.nets_table.setItem(sum_row, col, cell)

        def fmt_val(val: Any) -> str:
            if isinstance(val, bool):
                return "true" if val else "false"
            if isinstance(val, list):
                return ", ".join(str(x) for x in val) if val else "none"
            return str(val)

        info_rows: list[str] = []

        # Каждый параметр алгоритма отдельным пунктом на английском языке
        param_keys = [
            "algorithm",
            "hanan_grid_enabled",
            "point_generation",
            "obstacle_aware",
            "multi_layer",
            "routing_model",
            "mst_method",
            "mst_baseline",
            "improvement_iterations",
            "convergence_tol",
            "allow_diagonal",
            "bend_penalty",
            "preferred_direction_enforcement",
            "max_steiner_points",
            "min_improvement_percent",
            "post_optimization",
            "post_opt_methods",
        ]
        for key in param_keys:
            if key in params:
                info_rows.append(f"<b>{key}:</b> {fmt_val(params[key])}")

        for key, val in params.items():
            if key not in param_keys:
                info_rows.append(f"<b>{key}:</b> {fmt_val(val)}")

        # Сводка по сетке и результатам (каждый пункт отдельно)
        if info_rows:
            info_rows.append("<hr>")
        info_rows.extend([
            f"<b>grid_width:</b> {design.get('grid_width', '?')}",
            f"<b>grid_height:</b> {design.get('grid_height', '?')}",
            f"<b>grid_unit:</b> {design.get('grid_unit', 1)}",
            f"<b>layers:</b> {len(self.layer_order)}",
            f"<b>obstacles:</b> {len(obstacles)}",
            f"<b>via_cost:</b> {design.get('via_cost', 0)}",
            f"<b>mst_total_cost:</b> {total_mst_cost:.2f}",
            f"<b>steiner_total_cost:</b> {total_steiner_cost:.2f} ({total_diff_pct:+.2f}%)",
            f"<b>steiner_points:</b> {total_sp_count}",
            f"<b>vias:</b> {total_steiner_vias}",
        ])

        exec_time = (
            self.result_data.get("execution_time_ms")
            or self.result_data.get("runtime_ms")
            or self.result_data.get("elapsed_ms")
            or self.result_data.get("time_ms")
        )
        if exec_time is not None:
            info_rows.append(f"<b>execution_time_ms:</b> {exec_time}")

        self.algo_info_label.setText("<br>".join(info_rows))

        algo_str = params.get("algorithm", "n/a")
        header_log = (
            f"Summary [{algo_str}]: grid {design.get('grid_width', '?')}x{design.get('grid_height', '?')} "
            f"(unit={design.get('grid_unit', 1)}, via_cost={design.get('via_cost', 0)}) | "
            f"MST={total_mst_cost:.2f} -> Steiner={total_steiner_cost:.2f} "
            f"(SP={total_sp_count}, via={total_steiner_vias}, gain {total_diff_pct:+.2f}%)"
        )
        return "\n".join([header_log] + log_lines)

    def _centered_item(self, text: str) -> QTableWidgetItem:
        item = QTableWidgetItem(text)
        item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
        item.setForeground(QColor("#ffffff"))
        return item

    def draw_result(self) -> None:
        """@brief Перерисовывает все три вкладки из сохранённого результата."""
        if not isinstance(self.result_data, dict):
            self._draw_placeholder()
            return

        design = self.result_data.get("design", {})
        obstacles = self.result_data.get("obstacles", [])
        nets = self.result_data.get("nets", [])

        self._render_canvas(self.tab_terminals, "Терминалы и препятствия", None, design, obstacles, nets)
        self._render_canvas(self.tab_mst, "Минимальное остовное дерево (MST)", "mst", design, obstacles, nets)
        self._render_canvas(self.tab_steiner, "Дерево Штейнера", "steiner", design, obstacles, nets)

    def _layer_alpha(self, layer_id: str, visible_layers: set[str], active_alpha: float) -> float:
        """@brief Возвращает прозрачность: активный слой — полная, выключенный — полупрозрачная."""
        if layer_id in visible_layers:
            return active_alpha
        return active_alpha * 0.14

    def _render_canvas(
        self,
        tab: PlotTab,
        title: str,
        tree_key: str | None,
        design: dict[str, Any],
        obstacles: list[dict[str, Any]],
        nets: list[dict[str, Any]],
    ) -> None:
        ax = tab.axes
        ax.clear()

        visible_layers = self._visible_layers()
        grid_w = float(design.get("grid_width", 100))
        grid_h = float(design.get("grid_height", 100))
        grid_unit = float(design.get("grid_unit", 1))
        if grid_unit <= 0:
            grid_unit = 1.0

        # 1. Препятствия с учётом видимости слоёв
        for obs in obstacles:
            try:
                x1, y1 = float(obs["x_start"]), float(obs["y_start"])
                x2, y2 = float(obs["x_end"]), float(obs["y_end"])
            except (KeyError, TypeError, ValueError):
                continue
            layer = str(obs.get("layer", "L1"))
            alpha = self._layer_alpha(layer, visible_layers, 0.35)

            is_dashed = self._is_layer_dashed(layer)
            ax.add_patch(
                Rectangle(
                    (min(x1, x2), min(y1, y2)),
                    abs(x2 - x1),
                    abs(y2 - y1),
                    facecolor="#95a5a6" if is_dashed else "#7f8c8d",
                    edgecolor="#2c3e50",
                    hatch="///" if is_dashed else None,
                    alpha=alpha,
                    zorder=1,
                )
            )
            obs_id = str(obs.get("id", ""))
            if obs_id:
                ax.text(
                    (x1 + x2) / 2,
                    (y1 + y2) / 2,
                    f"{obs_id}\n({layer})" if layer else obs_id,
                    ha="center",
                    va="center",
                    fontsize=7.5,
                    color="#1f2d3d",
                    alpha=min(1.0, alpha * 2.5),
                    zorder=2,
                )

        segments_solid: list[list[tuple[float, float]]] = []
        colors_solid: list[tuple[float, float, float, float]] = []
        segments_dashed: list[list[tuple[float, float]]] = []
        colors_dashed: list[tuple[float, float, float, float]] = []

        sp_x: list[float] = []
        sp_y: list[float] = []
        sp_alphas: list[float] = []

        via_x: list[float] = []
        via_y: list[float] = []
        via_alphas: list[float] = []

        total_cost_sum = 0.0
        total_vias_sum = 0
        unique_sp_coords: set[tuple[float, float]] = set()

        def rgba(hex_color: str, alpha_val: float) -> tuple[float, float, float, float]:
            c = QColor(hex_color)
            return (c.redF(), c.greenF(), c.blueF(), alpha_val)

        # 2. Сети, терминалы и рёбра
        for index, net in enumerate(nets):
            if not isinstance(net, dict):
                continue
            color_hex = NET_COLORS[index % len(NET_COLORS)]
            net_id = str(net.get("net_id", f"N{index + 1}"))
            pins_count = len(net.get("terminals", []))

            ax.scatter([], [], color=color_hex, edgecolor="#111111", marker="o", s=26, label=f"{net_id} (pins: {pins_count})")

            for term in net.get("terminals", []):
                try:
                    tx, ty = float(term["x"]), float(term["y"])
                except (KeyError, TypeError, ValueError):
                    continue
                t_layer = str(term.get("layer", "L1"))
                t_alpha = self._layer_alpha(t_layer, visible_layers, 1.0)

                ax.scatter(
                    [tx],
                    [ty],
                    color=color_hex,
                    edgecolor="#111111",
                    linewidth=0.85,
                    marker="o",
                    s=24,
                    alpha=t_alpha,
                    zorder=5,
                )
                t_id = str(term.get("id", ""))
                label_txt = f"{t_id}({t_layer})" if t_layer else t_id
                if label_txt:
                    ax.annotate(
                        label_txt,
                        (tx, ty),
                        xytext=(3, 3),
                        textcoords="offset points",
                        fontsize=7.0,
                        color="#111111",
                        alpha=t_alpha,
                        zorder=6,
                    )

            if tree_key is None or not isinstance((tree := net.get(tree_key)), dict):
                continue

            total_cost_sum += float(tree.get("total_cost", 0.0))

            for edge in tree.get("edges", []):
                try:
                    start, end = edge["from"], edge["to"]
                    x1, y1 = float(start["x"]), float(start["y"])
                    x2, y2 = float(end["x"]), float(end["y"])
                except (KeyError, TypeError, ValueError):
                    continue

                layer = str(edge.get("layer") or start.get("layer") or "L1")
                e_alpha = self._layer_alpha(layer, visible_layers, 0.95)

                for pt, px, py in ((start, x1, y1), (end, x2, y2)):
                    if int(pt.get("sp", 0)) == 1:
                        unique_sp_coords.add((px, py))
                        sp_x.append(px)
                        sp_y.append(py)
                        sp_alphas.append(e_alpha)

                if self._is_layer_dashed(layer):
                    segments_dashed.append([(x1, y1), (x2, y2)])
                    colors_dashed.append(rgba(color_hex, e_alpha))
                else:
                    segments_solid.append([(x1, y1), (x2, y2)])
                    colors_solid.append(rgba(color_hex, e_alpha))

            vias = tree.get("vias", [])
            total_vias_sum += len(vias)
            for via in vias:
                try:
                    vx, vy = float(via["x"]), float(via["y"])
                except (KeyError, TypeError, ValueError):
                    continue
                v_alpha = max(
                    self._layer_alpha(str(via.get("from_layer", "L1")), visible_layers, 0.45),
                    self._layer_alpha(str(via.get("to_layer", "L2")), visible_layers, 0.45),
                )
                via_x.append(vx)
                via_y.append(vy)
                via_alphas.append(v_alpha)

        if segments_solid:
            ax.add_collection(LineCollection(segments_solid, colors=colors_solid, linewidths=2.1, linestyles="solid", zorder=3))
        if segments_dashed:
            ax.add_collection(LineCollection(segments_dashed, colors=colors_dashed, linewidths=2.1, linestyles="dashed", zorder=3))

        if sp_x:
            ax.scatter(
                sp_x,
                sp_y,
                facecolors=[(1.0, 1.0, 1.0, a) for a in sp_alphas],
                edgecolors=[(0.07, 0.07, 0.07, a) for a in sp_alphas],
                linewidth=1.2,
                s=26,
                zorder=4,
            )
        if unique_sp_coords:
            ax.scatter([], [], facecolors="#ffffff", edgecolors="#111111", linewidth=1.2, s=26, label=f"Steiner points ({len(unique_sp_coords)})")

        if via_x:
            ax.scatter(
                via_x,
                via_y,
                facecolors=[(0.35, 0.38, 0.43, a) for a in via_alphas],
                edgecolors=[(0.20, 0.22, 0.25, min(1.0, a * 1.4)) for a in via_alphas],
                linewidth=0.9,
                marker="D",
                s=34,
                zorder=6,
            )
        if total_vias_sum > 0:
            ax.scatter([], [], facecolors="#59616d", edgecolors="#33383f", alpha=0.45, linewidth=0.9, marker="D", s=34, label=f"Via ({total_vias_sum})")

        # 3. Координатная сетка
        ax.set_xlim(0, grid_w)
        ax.set_ylim(0, grid_h)
        ax.xaxis.set_minor_locator(MultipleLocator(grid_unit))
        ax.yaxis.set_minor_locator(MultipleLocator(grid_unit))
        major_step = max(grid_unit, round(max(grid_w, grid_h) / 10 / grid_unit) * grid_unit)
        ax.xaxis.set_major_locator(MultipleLocator(major_step))
        ax.yaxis.set_major_locator(MultipleLocator(major_step))

        ax.grid(False, which="major")
        ax.grid(True, which="minor", linestyle=":", linewidth=0.45, alpha=0.45, color="#b0b8c1", zorder=0)

        if tree_key == "mst":
            full_title = f"{title} — cost: {total_cost_sum:.2f} | via: {total_vias_sum}"
        elif tree_key == "steiner":
            full_title = f"{title} — cost: {total_cost_sum:.2f} | SP: {len(unique_sp_coords)} | via: {total_vias_sum}"
        else:
            full_title = f"{title} — nets: {len(nets)} | obstacles: {len(obstacles)}"

        ax.set_title(full_title, fontsize=11)
        ax.set_xlabel("X")
        ax.set_ylabel("Y")
        ax.set_aspect("equal", adjustable="box")

        ax.legend(
            loc="upper left",
            bbox_to_anchor=(1.02, 1.0),
            borderaxespad=0.0,
            fontsize=8,
            framealpha=0.92,
        )

        tab.figure.tight_layout()
        tab.canvas.draw_idle()

    def _draw_placeholder(self) -> None:
        """@brief Отображает подсказку до загрузки корректного результата."""
        for tab in (self.tab_terminals, self.tab_mst, self.tab_steiner):
            tab.axes.clear()
            tab.axes.text(0.5, 0.5, "Запустите расчёт, чтобы увидеть результат", ha="center", va="center", transform=tab.axes.transAxes)
            tab.axes.set_axis_off()
            tab.canvas.draw_idle()


class SteinerTreeWindow(QMainWindow):
    """@brief Главное окно подготовки, выполнения и проверки расчёта."""

    def __init__(self) -> None:
        super().__init__()
        self.input_editors: dict[QPlainTextEdit, Path] = {}
        self.result_window = ResultWindow(self)
        self.process: QProcess | None = None

        self.setWindowTitle("Steiner Tree")
        self.resize(1600, 950)
        self.setMinimumSize(1050, 650)
        self._create_actions()
        self._create_menu()
        self._create_toolbar()
        self._create_layout()
        self.setStatusBar(QStatusBar(self))
        self._log("Выберите JSON-файл.")

    def _create_actions(self) -> None:
        self.open_action = QAction("Открыть файл...", self, shortcut="Ctrl+O", triggered=self.open_input)
        self.save_action = QAction("Сохранить", self, shortcut="Ctrl+S", triggered=self.save_input)
        self.save_as_action = QAction("Сохранить как...", self, shortcut="Ctrl+Shift+S", triggered=self.save_input_as)
        self.open_result_action = QAction("Открыть результат", self, triggered=self.open_result)
        self.run_action = QAction("Запустить", self, shortcut="F5", triggered=self.run)
        self.validate_action = QAction("Проверить текущий результат", self, shortcut="F6", triggered=self.validate_result)
        self.exit_action = QAction("Выход", self, shortcut="Ctrl+Q", triggered=self.close)
        self.about_action = QAction("О программе", self, triggered=self.show_about)

    def _create_menu(self) -> None:
        file_menu = self.menuBar().addMenu("Файл")
        file_menu.addAction(self.open_action)
        file_menu.addSeparator()
        file_menu.addAction(self.save_action)
        file_menu.addAction(self.save_as_action)
        file_menu.addSeparator()
        file_menu.addAction(self.open_result_action)
        file_menu.addSeparator()
        file_menu.addAction(self.exit_action)

        run_menu = self.menuBar().addMenu("Запуск")
        run_menu.addAction(self.run_action)
        run_menu.addSeparator()
        run_menu.addAction(self.validate_action)

        help_menu = self.menuBar().addMenu("Справка")
        help_menu.addAction(self.about_action)

    def _create_toolbar(self) -> None:
        toolbar = QToolBar("Основные действия", self)
        toolbar.setMovable(False)
        toolbar.addAction(self.open_action)
        toolbar.addAction(self.save_action)

        self.run_button = QToolButton()
        self.run_button.setText("Запуск")
        self.run_button.setIcon(self._green_play_icon())
        self.run_button.setToolButtonStyle(Qt.ToolButtonStyle.ToolButtonTextBesideIcon)
        self.run_button.clicked.connect(self.run)
        toolbar.addWidget(self.run_button)
        self.addToolBar(toolbar)

    def _green_play_icon(self) -> QIcon:
        pixmap = QPixmap(18, 18)
        pixmap.fill(Qt.GlobalColor.transparent)
        painter = QPainter(pixmap)
        painter.setRenderHint(QPainter.RenderHint.Antialiasing)
        painter.setBrush(QColor("#22a447"))
        painter.setPen(Qt.PenStyle.NoPen)
        painter.drawPolygon(QPolygon([QPoint(4, 2), QPoint(4, 16), QPoint(16, 9)]))
        painter.end()
        return QIcon(pixmap)

    def _create_layout(self) -> None:
        self.file_model = QFileSystemModel(self)
        self.file_model.setRootPath(str(PROJECT_ROOT))
        self.file_model.setFilter(QDir.Filter.AllDirs | QDir.Filter.Files | QDir.Filter.NoDotAndDotDot)
        self.file_tree = QTreeView()
        self.file_tree.setModel(self.file_model)
        self.file_tree.setRootIndex(self.file_model.index(str(INPUT_DIR)))
        self.file_tree.setHeaderHidden(True)
        for col in (1, 2, 3):
            self.file_tree.setColumnHidden(col, True)
        self.file_tree.setAnimated(True)
        self.file_tree.clicked.connect(self._open_tree_file)

        explorer = QWidget()
        explorer_layout = QVBoxLayout(explorer)
        explorer_layout.setContentsMargins(4, 4, 4, 4)
        explorer_layout.addWidget(QLabel("Обозреватель решений"))
        explorer_layout.addWidget(self.file_tree)

        self.tabs = QTabWidget()
        self.tabs.setTabsClosable(True)
        self.tabs.tabCloseRequested.connect(self.close_tab)
        self.tabs.currentChanged.connect(self._tab_changed)

        self.log_output = QPlainTextEdit(readOnly=True)
        self.log_output.setFont(QFont("Consolas", 9))
        self.log_output.setMaximumBlockCount(2000)
        log_frame = QFrame()
        log_layout = QVBoxLayout(log_frame)
        log_layout.setContentsMargins(4, 4, 4, 4)
        log_layout.addWidget(QLabel("Вывод"))
        log_layout.addWidget(self.log_output)

        main_splitter = QSplitter(Qt.Orientation.Horizontal)
        main_splitter.addWidget(explorer)
        main_splitter.addWidget(self.tabs)
        main_splitter.setSizes([330, 1270])

        overall_splitter = QSplitter(Qt.Orientation.Vertical)
        overall_splitter.addWidget(main_splitter)
        overall_splitter.addWidget(log_frame)
        overall_splitter.setSizes([720, 230])
        self.setCentralWidget(overall_splitter)

    def _log(self, message: str) -> None:
        self.log_output.appendPlainText(message.rstrip())
        cursor = self.log_output.textCursor()
        cursor.movePosition(QTextCursor.MoveOperation.End)
        self.log_output.setTextCursor(cursor)

    def _active_editor(self) -> QPlainTextEdit | None:
        widget = self.tabs.currentWidget()
        return widget if isinstance(widget, QPlainTextEdit) and widget in self.input_editors else None

    def _tab_changed(self, _: int) -> None:
        editor = self._active_editor()
        path = self.input_editors.get(editor) if editor is not None else None
        self.setWindowTitle(f"Steiner Tree — {path.name}" if path else "Steiner Tree")

    def _mark_modified(self) -> None:
        editor = self.sender()
        if isinstance(editor, QPlainTextEdit) and editor in self.input_editors:
            index = self.tabs.indexOf(editor)
            if index >= 0 and not self.tabs.tabText(index).endswith(" *"):
                self.tabs.setTabText(index, f"{self.input_editors[editor].name} *")

    def _open_tree_file(self, index: Any) -> None:
        path = Path(self.file_model.filePath(index))
        if path.is_file() and path.suffix.lower() == ".json":
            if path.parent == OUTPUT_DIR:
                self.load_result(path)
            else:
                self.load_input(path)

    def close_tab(self, index: int) -> None:
        widget = self.tabs.widget(index)
        if isinstance(widget, QPlainTextEdit) and widget in self.input_editors:
            del self.input_editors[widget]
            self.tabs.removeTab(index)
            widget.deleteLater()

    def open_input(self) -> None:
        filename, _ = QFileDialog.getOpenFileName(self, "Открыть входной JSON", str(INPUT_DIR), "JSON (*.json);;Все файлы (*)")
        if filename:
            self.load_input(Path(filename))

    def load_input(self, path: Path) -> None:
        """@brief Открывает проверенный входной JSON в новой или существующей вкладке."""
        path = path.resolve()
        for editor, open_path in self.input_editors.items():
            if open_path == path:
                self.tabs.setCurrentWidget(editor)
                return
        try:
            text = path.read_text(encoding="utf-8")
            json.loads(text)
        except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
            self._show_error("Не удалось открыть входной JSON", str(error))
            return
        editor = QPlainTextEdit()
        editor.setFont(QFont("Consolas", 10))
        editor.setPlainText(text)
        editor.textChanged.connect(self._mark_modified)
        self.input_editors[editor] = path
        self.tabs.addTab(editor, path.name)
        self.tabs.setCurrentWidget(editor)
        self._log(f"Открыт входной файл: {path.relative_to(PROJECT_ROOT)}")
        self.statusBar().showMessage(f"Открыт {path.name}")

    def save_input(self) -> bool:
        """@brief Сохраняет активный входной JSON по исходному пути."""
        editor = self._active_editor()
        if editor is None:
            self._show_error("Нет входного файла", "Откройте и выберите входной JSON-файл.")
            return False
        return self._write_input(editor, self.input_editors[editor])

    def save_input_as(self) -> bool:
        """@brief Запрашивает путь и сохраняет активный JSON под новым именем."""
        editor = self._active_editor()
        if editor is None:
            self._show_error("Нет входного файла", "Откройте и выберите входной JSON-файл.")
            return False
        filename, _ = QFileDialog.getSaveFileName(self, "Сохранить входной JSON", str(INPUT_DIR / "design.json"), "JSON (*.json)")
        if not filename:
            return False
        path = Path(filename).with_suffix(".json").resolve()
        self.input_editors[editor] = path
        return self._write_input(editor, path)

    def _write_input(self, editor: QPlainTextEdit, path: Path) -> bool:
        """@brief Валидирует и форматированно записывает содержимое редактора."""
        try:
            data = json.loads(editor.toPlainText())
            formatted = json.dumps(data, ensure_ascii=False, indent=2) + "\n"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(formatted, encoding="utf-8")
        except (OSError, json.JSONDecodeError) as error:
            self._show_error("Не удалось сохранить входной JSON", str(error))
            return False
        editor.blockSignals(True)
        editor.setPlainText(formatted)
        editor.blockSignals(False)
        index = self.tabs.indexOf(editor)
        if index >= 0:
            self.tabs.setTabText(index, path.name)
        self.setWindowTitle(f"Steiner Tree — {path.name}")
        self._log(f"Сохранён входной файл: {path.relative_to(PROJECT_ROOT)}")
        self.statusBar().showMessage(f"Сохранён {path.name}")
        return True

    def open_result(self) -> None:
        if not RESULT_PATH.is_file():
            self._show_error("Файл результата не найден", "Сначала запустите расчёт.")
            return
        self.load_result(RESULT_PATH)

    def _read_active_input_data(self) -> dict[str, Any] | None:
        """@brief Возвращает распарсенный JSON из активной вкладки ввода (если есть)."""
        editor = self._active_editor()
        if editor is None:
            return None
        try:
            parsed = json.loads(editor.toPlainText())
            return parsed if isinstance(parsed, dict) else None
        except json.JSONDecodeError:
            return None

    def load_result(self, path: Path) -> bool:
        """@brief Загружает выходной JSON и открывает его визуализацию."""
        path = path.resolve()
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
            if not isinstance(data, dict) or not isinstance(data.get("nets"), list):
                raise ValueError("ожидается JSON-объект с массивом 'nets'")
        except (OSError, UnicodeDecodeError, json.JSONDecodeError, ValueError) as error:
            self._show_error("Не удалось открыть результат", str(error))
            return False

        self._log(f"Открыт результат: {path.relative_to(PROJECT_ROOT)}; сетей: {len(data['nets'])}")
        summary = self.result_window.show_result(data, self._read_active_input_data())
        if summary:
            self._log(summary)
        return True

    def run(self) -> None:
        """@brief Сохраняет ввод и запускает C++-расчёт отдельным процессом."""
        if self.process is not None or not self.save_input():
            return
        editor = self._active_editor()
        if editor is None:
            return
        if not DEFAULT_EXECUTABLE.is_file():
            self._show_error("Программа не собрана", f"Соберите проект, чтобы создать {DEFAULT_EXECUTABLE.name}.")
            return

        RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
        self._log("=" * 60)
        self._log("Запуск расчёта...")
        self.process = QProcess(self)
        self.process.setWorkingDirectory(str(PROJECT_ROOT))
        self.process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        self.process.readyReadStandardOutput.connect(self._read_process_output)
        self.process.errorOccurred.connect(self._process_error)
        self.process.finished.connect(self._run_finished)
        self._set_running(True)
        self.process.start(str(DEFAULT_EXECUTABLE), [str(self.input_editors[editor]), str(RESULT_PATH)])

    def _read_process_output(self) -> None:
        if self.process is not None:
            text = bytes(self.process.readAllStandardOutput()).decode("utf-8", errors="replace")
            if text:
                self._log(text)

    def _process_error(self, _: QProcess.ProcessError) -> None:
        if self.process is not None:
            self._log(f"Ошибка запуска: {self.process.errorString()}")

    def _run_finished(self, exit_code: int, _: QProcess.ExitStatus) -> None:
        self._read_process_output()
        self._set_running(False)
        self.process = None
        if exit_code == 0:
            self._log("Расчёт успешно завершён.")
            self.statusBar().showMessage("Расчёт успешно завершён")
            self.load_result(RESULT_PATH)
        else:
            self._log(f"Расчёт завершился с кодом {exit_code}.")
            self.statusBar().showMessage("Расчёт завершился с ошибкой")
            self._show_error("Ошибка расчёта", "Подробности приведены в окне вывода.")

    def _set_running(self, running: bool) -> None:
        self.run_button.setEnabled(not running)
        self.run_action.setEnabled(not running)
        self.validate_action.setEnabled(not running)
        self.statusBar().showMessage("Выполняется расчёт..." if running else "Готово")

    def validate_result(self) -> None:
        """@brief Проверяет текущий результат относительно активного входа."""
        if not self.save_input():
            return
        editor = self._active_editor()
        if editor is None:
            return
        if not RESULT_PATH.is_file():
            self._show_error("Файл результата не найден", "Сначала запустите расчёт.")
            return
        try:
            is_valid, message = validate(self.input_editors[editor], RESULT_PATH)
        except (OSError, ValueError) as error:
            self._show_error("Не удалось выполнить проверку", str(error))
            return
        if is_valid:
            self._log(f"Проверка пройдена: {message}")
            QMessageBox.information(self, "Проверка результата", message)
        else:
            self._log(f"Проверка не пройдена: {message}")
            self._show_error("Проверка результата", message)

    def _show_error(self, title: str, message: str) -> None:
        self._log(f"Ошибка: {message}")
        QMessageBox.critical(self, title, message)

    def show_about(self) -> None:
        QMessageBox.about(self, "О программе", "Steiner Tree\n\nРедактирование входных данных, запуск и визуализация дерева Штейнера.")

    def closeEvent(self, event: Any) -> None:
        if self.process is not None:
            answer = QMessageBox.question(self, "Расчёт выполняется", "Завершить выполняющийся расчёт и выйти?")
            if answer != QMessageBox.StandardButton.Yes:
                event.ignore()
                return
            self.process.kill()
        event.accept()


def main() -> int:
    """@brief Создаёт приложение Qt и запускает главное окно."""
    app = QApplication(sys.argv)
    app.setApplicationName("Steiner Tree")
    window = SteinerTreeWindow()
    window.show()
    return app.exec()


if __name__ == "__main__":
    raise SystemExit(main())
