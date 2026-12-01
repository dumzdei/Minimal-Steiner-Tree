import io
import json
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

import pipeline


class TestPipeline(unittest.TestCase):
    def test_ensure_executable_returns_true_for_existing_file(self):
        with tempfile.TemporaryDirectory() as directory:
            executable = Path(directory) / "SteinerTree.exe"
            executable.touch()

            self.assertTrue(pipeline.ensure_executable(executable))

    def test_run_pipeline_rejects_missing_input(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "output.json"

            with redirect_stdout(io.StringIO()) as captured:
                result = pipeline.run_pipeline(Path(directory) / "missing.json", output)

        self.assertFalse(result)
        self.assertIn("не найден", captured.getvalue())

    def test_run_pipeline_validates_generated_output(self):
        input_data = {"nets": [{"net_id": "N1", "terminals": [{"x": 0, "y": 0}, {"x": 2, "y": 0}]}]}
        output_data = {"nets": [{"net_id": "N1", "edges": [{"from": {"x": 0, "y": 0}, "to": {"x": 2, "y": 0}}]}]}

        with tempfile.TemporaryDirectory() as directory:
            directory_path = Path(directory)
            input_path = directory_path / "input.json"
            output_path = directory_path / "nested" / "output.json"
            input_path.write_text(json.dumps(input_data), encoding="utf-8")

            def run_solver(*args, **kwargs):
                output_path.write_text(json.dumps(output_data), encoding="utf-8")
                return __import__("subprocess").CompletedProcess(args[0], 0, "completed", "")

            with patch("pipeline.ensure_executable", return_value=True), patch("pipeline.subprocess.run", side_effect=run_solver):
                with redirect_stdout(io.StringIO()) as captured:
                    result = pipeline.run_pipeline(input_path, output_path, directory_path / "solver.exe")

        self.assertTrue(result)
        self.assertIn("[УСПЕХ]", captured.getvalue())

    def test_run_pipeline_reports_solver_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            directory_path = Path(directory)
            input_path = directory_path / "input.json"
            input_path.write_text('{"nets": []}', encoding="utf-8")

            completed = __import__("subprocess").CompletedProcess(["solver"], 1, "", "failure")
            with patch("pipeline.ensure_executable", return_value=True), patch("pipeline.subprocess.run", return_value=completed):
                with redirect_stdout(io.StringIO()) as captured:
                    result = pipeline.run_pipeline(input_path, directory_path / "output.json", directory_path / "solver.exe")

        self.assertFalse(result)
        self.assertIn("кодом ошибки 1", captured.getvalue())


if __name__ == "__main__":
    unittest.main()
