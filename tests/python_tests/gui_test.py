import os
import unittest

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PyQt6.QtWidgets import QApplication

from gui.gui import ResultWindow


class TestResultWindow(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.application = QApplication.instance() or QApplication([])

    def test_draw_result_handles_network_without_edges(self):
        window = ResultWindow()
        try:
            window.show_result({"nets": [{"net_id": "N1", "edges": []}]})
            self.assertEqual(window.axes.get_title(), "Дерево Штейнера")
        finally:
            window.close()

    def test_draw_result_displays_edges(self):
        window = ResultWindow()
        try:
            window.show_result(
                [{"net_id": "N1", "edges": [{"from": {"x": 0, "y": 0}, "to": {"x": 2, "y": 1}}]}]
            )
            self.assertEqual(len(window.axes.collections), 2)
        finally:
            window.close()


if __name__ == "__main__":
    unittest.main()
