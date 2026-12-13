"""Regression tests for plotting warnings and preservation of raw measurements."""

import importlib.util
from pathlib import Path
import shutil
import tempfile
import unittest
import warnings

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("benchmark_plot", ROOT / "scripts/plot.py")
plot = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(plot)


class PlotTests(unittest.TestCase):
    def test_known_statistics_and_negative_dot_result(self):
        frame = plot.load_csv(ROOT / "data/sample/fake_benchmark/raw_dot.csv", "dot")
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            summary = plot.summarize(frame, "dot")
        reduction = summary[summary.variant == "reduction"].iloc[0]
        self.assertEqual(reduction.time_s_median, 2)
        self.assertAlmostEqual(reduction.time_s_iqr, .4)
        self.assertEqual(reduction.speedup, 2)
        self.assertEqual(reduction.efficiency, 1)
        self.assertEqual(reduction.result_median, -10)

    def test_quality_warnings(self):
        frame = plot.load_csv(ROOT / "data/sample/fake_benchmark/raw_dot.csv", "dot")
        frame["rel_error"] = frame["rel_error"].astype(float)
        frame.loc[frame.variant == "seq", "time_s"] = [1, 2, 3, 4, 5]
        frame.loc[frame.variant == "reduction", "time_s"] = .001
        frame.loc[frame.variant == "atomic", "rel_error"] = 1e-5
        with warnings.catch_warnings(record=True) as messages:
            warnings.simplefilter("always")
            plot.summarize(frame, "dot")
        text = "\n".join(str(message.message) for message in messages)
        for phrase in ["IQR/median > 5%", "measurement < 10 ms", "rel_error > 1e-9", "speedup > threads"]:
            self.assertIn(phrase, text)

    def test_staged_collection_preserves_existing_raw(self):
        # Use workspace build/ instead of the OS temp directory on Windows.
        build = ROOT / "build"
        build.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=build) as directory:
            batch = Path(directory)
            (batch / "staging").mkdir()
            staged = batch / "staging/dot_100_2.csv"
            shutil.copyfile(ROOT / "data/sample/fake_benchmark/raw_dot.csv", staged)
            plot.collect_staged_dot(batch)
            raw = batch / "raw_dot.csv"
            original = raw.read_bytes()
            plot.collect_staged_dot(batch)
            self.assertEqual(raw.read_bytes(), original)
            changed = plot.load_csv(staged, "dot")
            changed.loc[0, "time_s"] += 1
            changed.to_csv(staged, index=False)
            with self.assertRaisesRegex(ValueError, "differs from staged"):
                plot.collect_staged_dot(batch)
            self.assertEqual(raw.read_bytes(), original)


if __name__ == "__main__":
    unittest.main()
