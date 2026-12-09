"""Small synthetic fixtures exercise the checker; no analysis results are produced."""
import importlib.util
import io
import json
from contextlib import redirect_stdout
from pathlib import Path
from types import SimpleNamespace
import tempfile
import unittest
from unittest.mock import patch

import numpy as np
import pandas as pd
import uproot
from scipy.spatial.distance import pdist, squareform

SCRIPT = Path(__file__).resolve().parents[2] / "analysis_code/src/Variable_Check_MC16rd.py"
spec = importlib.util.spec_from_file_location("variable_check", SCRIPT)
check = importlib.util.module_from_spec(spec)
spec.loader.exec_module(check)


class VariableCheck(unittest.TestCase):
    def test_active_lists(self):
        workflow = SCRIPT.parents[2] / "bash/one_touch_MC16rd.sh"
        variables, background = check.read_workflow(workflow)
        self.assertEqual([len(variables[r]) for r in ("one", "two")], [25, 25])
        self.assertIn("missingEnergyOfEventCMS", variables["one"])
        self.assertIn("visibleEnergyOfEventCMS", variables["two"])
        self.assertNotIn("data", background)

    def test_workflow_is_read_without_execution(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            path = root / "one_touch.sh"
            script = ('export MC_version="MC16rd"\nexport Signal_Type="SIGNAL"\n'
                      'Background_Types=("BB"\n)\ninput_variables_one=(\n"x"\n)\n'
                      'input_variables_two=(\n"y"\n)\n')
            path.write_text(script + 'touch "' + str(root / "must-not-exist") + '"\n')
            self.assertEqual(check.read_workflow(path)[0], {"one": ["x"], "two": ["y"]})
            self.assertFalse((root / "must-not-exist").exists())
            path.write_text(script.replace('"x"', '"$INPUT"'))
            with self.assertRaises(ValueError):
                check.read_workflow(path)

    def test_thresholds_and_undefined_values(self):
        self.assertEqual(check.spearman_status(-0.95, 0.95, 0.9), "FAIL")
        self.assertEqual(check.spearman_status(0.99, 0.5, 0.9), "PASS")
        self.assertEqual(check.spearman_status(0.9, -0.9, 0.9), "PASS")
        self.assertEqual(check.spearman_status(np.nan, 0.5, 0.9), "UNDEFINED")
        self.assertEqual(check.distance_status(0.099, 0.099, 0.1), "PASS")
        self.assertEqual(check.distance_status(0.1, 0.01, 0.1), "FAIL")
        self.assertEqual(check.distance_status(np.nan, 0.01, 0.1), "UNDEFINED")

    def test_weighted_separation(self):
        signal = np.array([0., 1.])
        background = np.array([0., 1., 3.])
        # In-range probabilities are (3/4, 1/4) and (1/4, 3/4).
        score, outside = check.separation(signal, background, np.array([3., 1.]),
                                          np.array([1., 3., 4.]), bins=2)
        self.assertAlmostEqual(score, 0.25, places=8)
        self.assertEqual(outside, 0.5)
        scaled, _ = check.separation(signal, background, np.array([30., 10.]),
                                     np.array([2., 6., 8.]), bins=2)
        self.assertAlmostEqual(score, scaled)
        identical, _ = check.separation(signal, signal, np.ones(2), np.ones(2), bins=2)
        self.assertEqual(identical, 0)
        invalid, _ = check.separation(signal, np.array([3.]), np.ones(2), np.ones(1), bins=2)
        self.assertTrue(np.isnan(invalid))

    def test_u_moment_against_u_centering(self):
        rng = np.random.default_rng(14)
        a = squareform(pdist(rng.normal(size=(20, 2))))
        b = squareform(pdist(rng.normal(size=(20, 1))))
        def center(d):
            n = len(d)
            result = d - d.sum(axis=1)[:, None] / (n - 2) - d.sum(axis=0)[None, :] / (n - 2)
            result += d.sum() / ((n - 1) * (n - 2))
            np.fill_diagonal(result, 0)
            return result
        expected = np.sum(center(a) * center(b)) / (20 * 17)
        self.assertAlmostEqual(check.RepeatedDistanceCorrelation._u_moment(a, b), expected, places=12)

    def test_joint_dependence_and_parallel_repeatability(self):
        # Neither binary coordinate predicts their product, but the pair determines it.
        x = np.tile([-1., -1., 1., 1.], 30)
        y = np.tile([-1., 1., -1., 1.], 30)
        df = pd.DataFrame({"x": x, "y": y, "M": x * y, "weight": np.ones(len(x))})
        with redirect_stdout(io.StringIO()):
            first = check.RepeatedDistanceCorrelation(df, 300, 4, 42, 1)
            second = check.RepeatedDistanceCorrelation(df, 300, 4, 42, 2)
        self.assertLess(first.stats(["x"])["estimate"], 0.1)
        self.assertGreater(first.stats(["x", "y"])["estimate"], 0.1)
        self.assertEqual(first.stats(["x", "y"]), second.stats(["x", "y"]))

    def test_weights_reject_non_mc16rd_and_unknown_processes(self):
        df = pd.DataFrame({"MySampleType": [4., 4.], "MyEventType": [0., 33.], "MyEnergyType": [1., 1.]})
        weights = check.calculate_weights(df)
        self.assertAlmostEqual(weights.iloc[1], 0.49841 / 1.94598541618)
        for column, value in (("MySampleType", -1.), ("MyEventType", 32.), ("MyEnergyType", 6.)):
            bad = df.copy()
            bad.loc[0, column] = value
            with self.assertRaises(ValueError):
                check.calculate_weights(bad)

    def test_resolution_and_region_boundaries(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "M_deltaE_result.txt"
            path.write_text("0 1 2 0\n0 1 2 0\n0\n0.1 0.1 0.1\n0.1 0.1 0.1\n")
            resolution = check.ReadResolution(path)
            df = pd.DataFrame({"M": [0.] * 6, "deltaE": [-15., -10., -5., 0., 9., 10.]})
            self.assertEqual(check.region_mask(df, resolution, "one").tolist(), [False, False, False, True, True, False])
            self.assertEqual(check.region_mask(df, resolution, "two").tolist(), [False, True, False, False, False, False])
            path.write_text("0 1 2 1\n0 1 2 0\n0\n")
            with self.assertRaises(ValueError):
                check.ReadResolution(path)

    def test_root_read_and_fixed_list_report(self):
        rng = np.random.default_rng(6)
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for sample, event_type in (("SIGNAL", 0.), ("BB", 33.)):
                directory = root / sample / "final_output"
                directory.mkdir(parents=True)
                arrays = {"x": rng.uniform(0, 1, 80), "M": rng.uniform(-1, 1, 80),
                          "deltaE": np.repeat([0., -10.], 40), "MySampleType": np.full(80, 4.),
                          "MyEventType": np.full(80, event_type), "MyEnergyType": np.ones(80)}
                arrays["y"] = arrays["x"].copy()
                with uproot.recreate(directory / "small.root") as file:
                    file.mktree("tau_lfv", arrays)
            variables = {"one": ["x", "y"], "two": ["y", "x"]}
            resolution = {"M": {"peak": 0, "left_sigma": 1, "right_sigma": 1},
                          "deltaE": {"peak": 0, "left_sigma": 1, "right_sigma": 1}}
            with redirect_stdout(io.StringIO()):
                frames, inventory = check.read_samples(root, variables, ["BB"], resolution)
            self.assertEqual([len(frames[r]) for r in ("one", "two")], [80, 80])
            self.assertEqual(len(inventory), 2)
            args = SimpleNamespace(bins=10, spearman_threshold=0.9, distance_threshold=0.1,
                                   distance_max_events=32, distance_repeats=2, distance_seed=42,
                                   distance_workers=1, output_path=root)
            with redirect_stdout(io.StringIO()), patch.object(check, "plot_results"):
                result = check.check_region(frames["one"], variables["one"], "one", args)
            self.assertEqual(result["spearman_status"], "FAIL")
            self.assertEqual(result["variables"], ["x", "y"])
            report = pd.read_csv(root / "Input_check_one.csv")
            self.assertEqual(set(report["varname"]), {"x", "y"})
            self.assertEqual(report["prefix_size"].tolist(), [1, 2])
            self.assertIn("Overall: FAIL", (root / "input_check_report_one.txt").read_text())
            workflow = root / "one_touch.sh"
            workflow.write_text('export MC_version="MC16rd"\nexport Signal_Type="SIGNAL"\n'
                                'Background_Types=("BB"\n)\ninput_variables_one=(\n"x" "y"\n)\n'
                                'input_variables_two=(\n"y" "x"\n)\n')
            (root / "M_deltaE_result.txt").write_text("0 1 1 0\n0 1 1 0\n0\n0.1 0.1 0.1\n0.1 0.1 0.1\n")
            command = [str(SCRIPT), "--input_path", str(root), "--one_touch", str(workflow),
                       "--bins", "10", "--distance_max_events", "32", "--distance_repeats", "2"]
            with redirect_stdout(io.StringIO()), patch("sys.argv", command):
                self.assertEqual(check.main(), 0)
            output = root / "Variable_check"
            manifest = json.loads((output / "input_check.json").read_text())
            self.assertEqual(manifest["results"]["one"]["overall"], "FAIL")
            self.assertEqual(manifest["results"]["two"]["variables"], ["y", "x"])
            self.assertEqual(len(manifest["input_files"]), 2)
            for region in ("one", "two"):
                self.assertTrue((output / f"separation_power_region_{region}.pdf").read_bytes().startswith(b"%PDF"))
                for name in ("signal", "background"):
                    self.assertGreater((output / f"spearman_correlation_region_{region}_{name}.png").stat().st_size, 0)
            with self.assertRaises(ValueError):
                check.read_samples(root, variables, ["MUMU"], resolution)


if __name__ == "__main__":
    unittest.main()
