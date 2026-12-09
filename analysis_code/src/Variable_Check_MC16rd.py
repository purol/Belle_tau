#!/usr/bin/env python3
import uproot
import pandas as pd
import re
import shlex
import json
import hashlib
from pathlib import Path
import argparse
from concurrent.futures import ThreadPoolExecutor
import tqdm
import sys
import numpy as np
import scipy
from scipy.spatial.distance import pdist, squareform
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import seaborn as sns

# Check the fixed classifier inputs against the reconstructed mass.
DCOR_TARGET_COLUMNS = ("M",)

# MC16rd luminosities (ab-1) and generated equivalent luminosities (ab-1).
# Values follow analysis_code/include/constants.h.
LUMINOSITY_MC16RD = {1: 0.49841, 2: 0.061, 7: 0.01976}  # 4S, off, 5S

# MyEventType -> generated luminosity. Event types follow MyObtainWeight.h.
BACKGROUND_LUMINOSITY_MC16RD = {
    1: {
        1: 1.94633937621,  # CHG
        2: 1.94563145615,  # MIX
        3: 1.94633637827,  # UUBAR
        4: 1.94633884394,  # DDBAR
        5: 1.94633884394,  # SSBAR
        6: 1.94633711858,  # CHARM
        7: 1.94633884394,  # MUMU
        8: 0.0486578614459,  # EE
        9: 0.486566030869,  # EEEE
        10: 0.486578551736,  # EEMUMU
        16: 0.973157373475,  # GG
        22: 1.94633937621,  # TAUPAIR
        33: 1.94598541618,  # BB
        34: 0.453130660382,  # hhISR
        35: 1.94633637827,  # llXX
        36: 1.94633779618,  # UDSC
    },
    2: {
        3: 0.239977757314,  # UUBAR
        4: 0.239977757314,  # DDBAR
        5: 0.239977757314,  # SSBAR
        6: 0.239977757314,  # CHARM
        7: 0.239977757314,  # MUMU
        8: 0.00599944393284,  # EE
        9: 0.0586445594131,  # EEEE
        10: 0.0586450400904,  # EEMUMU
        16: 0.119988878657,  # GG
        22: 0.239977757314,  # TAUPAIR
        34: 0.0599961249791,  # hhISR
        35: 0.238369538444,  # llXX
        36: 0.239977757314,  # UDSC
    },
    7: {
        3: 0.0785390801196,  # UUBAR
        4: 0.0785390801196,  # DDBAR
        5: 0.0785390801196,  # SSBAR
        6: 0.0785390801196,  # CHARM
        7: 0.0785390801196,  # MUMU
        8: 0.00196347700299,  # EE
        9: 0.0196347700299,  # EEEE
        10: 0.0196347700299,  # EEMUMU
        16: 0.0392695400598,  # GG
        22: 0.0785390801196,  # TAUPAIR
        33: 0.0785390801196,  # BB
        34: 0.0196347700299,  # hhISR
        35: 0.0785390801196,  # llXX
        36: 0.0785390801196,  # UDSC
    },
}

BR_SIGNAL = 1e-8
TAU_CROSSSECTION_4S = 0.919  # nb
SIGNAL_MC16RD_EVENTS = {1: 4632618, 2: 564223, 7: 186901}
SIGNAL_ENERGY_GEV = {
    1: 10.58,
    2: 10.52,
    7: (10.657 * 3.544 + 10.706 * 1.628 + 10.751 * 9.880 + 10.810 * 4.713) / 19.764,
}


def signal_scale_mc16rd(energy_type):
    cross_section = TAU_CROSSSECTION_4S * (10.58 / SIGNAL_ENERGY_GEV[energy_type]) ** 2
    tau_pairs = LUMINOSITY_MC16RD[energy_type] / 1e-9 * cross_section
    return tau_pairs * BR_SIGNAL * 2.0 / SIGNAL_MC16RD_EVENTS[energy_type]


# Same distance-correlation estimator as Variable_Importance_MC16rd.py.
class RepeatedDistanceCorrelation:
    """Estimate full weighted dCor from repeated, bounded-size candidate samples.

    Candidate entries are sampled with replacement in proportion to their weights.
    Each batch uses unbiased U-statistic estimates of the three squared
    distance-covariance components. Pool components before taking the dCor
    ratio: increasing repeats then converges to full-data weighted dCor.
    Memory depends on max_events squared, but not on the full candidate count or
    the number of repeats.
    """

    def __init__(self, df, max_events, repeats, seed, workers=1):
        missing = [column for column in DCOR_TARGET_COLUMNS if column not in df.columns]
        if missing:
            raise ValueError(f"Missing dCor target columns: {missing}")
        target_columns = list(DCOR_TARGET_COLUMNS)
        valid = np.isfinite(df[target_columns + ["weight"]].to_numpy(dtype=float)).all(axis=1)
        valid &= df["weight"].to_numpy(dtype=float) > 0
        self.sample = df.loc[valid]
        if len(self.sample) < 5:
            raise ValueError("Distance correlation needs at least five positive-weight events.")

        weights = self.sample["weight"].to_numpy(dtype=float, copy=True)
        weights /= weights.sum()
        self.weights = weights
        self.target = self._standardize(self.sample[target_columns].to_numpy(dtype=float))
        if self.target is None:
            raise ValueError(f"A dCor target column has no variation: {target_columns}")

        self.max_events = max_events
        self.repeats = repeats
        self.seed = seed
        self.workers = min(workers, repeats)
        self.cache = {}
        print(f"Configured distance correlation: {max_events} entries per draw, {repeats} draws, {self.workers} worker(s), {len(self.sample)} valid entries")

    def _standardize(self, values):
        if not np.isfinite(values).all():
            return None
        means = np.average(values, axis=0, weights=self.weights)
        scales = np.sqrt(np.average((values - means) ** 2, axis=0, weights=self.weights))
        if np.any(scales <= 0):
            return None
        return (values - means) / scales

    @staticmethod
    def _u_moment(a, b):
        """Unbiased estimate of the full empirical squared distance covariance."""
        n = len(a)
        a_rows = a.sum(axis=1)
        b_rows = b.sum(axis=1)
        ab = np.einsum("ij,ij->", a, b)
        row_product = a_rows @ b_rows
        pair = ab / (n * (n - 1))
        triple = (row_product - ab) / (n * (n - 1) * (n - 2))
        quadruple = (a_rows.sum() * b_rows.sum() - 4 * row_product + 2 * ab) / (n * (n - 1) * (n - 2) * (n - 3))
        return float(pair + quadruple - 2 * triple)

    @staticmethod
    def _ratio(covariance, x_variance, y_variance):
        if x_variance <= 0 or y_variance <= 0:
            return np.nan
        return float(np.sqrt(np.clip(covariance / np.sqrt(x_variance * y_variance), 0, 1)))

    def _batch_moments(self, values, indices):
        # Both input arrays are read-only across workers; distance matrices are local.
        a = squareform(pdist(values[indices], metric="euclidean"))
        b = squareform(pdist(self.target[indices], metric="euclidean"))
        covariance = self._u_moment(a, b)
        x_variance = self._u_moment(a, a)
        y_variance = self._u_moment(b, b)
        return covariance, x_variance, y_variance

    def _iter_batch_moments(self, values):
        rng = np.random.default_rng(self.seed)

        def draw_indices():
            return rng.choice(len(self.sample), size=self.max_events, p=self.weights)

        if self.workers == 1:
            for _ in range(self.repeats):
                yield self._batch_moments(values, draw_indices())
            return

        # Submit at most one batch per worker, then collect in draw order.
        # This preserves the sequential RNG stream and bounds peak memory.
        with ThreadPoolExecutor(max_workers=self.workers) as executor:
            pending = [executor.submit(self._batch_moments, values, draw_indices())
                       for _ in range(self.workers)]
            for repeat in range(self.repeats):
                slot = repeat % self.workers
                moments = pending[slot].result()
                if repeat + self.workers < self.repeats:
                    pending[slot] = executor.submit(self._batch_moments, values, draw_indices())
                yield moments

    def stats(self, columns):
        key = tuple(columns)
        if key in self.cache:
            return self.cache[key]

        values = self._standardize(self.sample[list(key)].to_numpy(dtype=float))
        if values is None:
            result = {"estimate": np.nan, "batch_mean": np.nan, "batch_std": np.nan}
        else:
            moment_sum = np.zeros(3, dtype=float)
            batch_mean = 0.0
            batch_m2 = 0.0
            batch_valid = True
            for repeat, (covariance, x_variance, y_variance) in enumerate(self._iter_batch_moments(values)):
                moment_sum += (covariance, x_variance, y_variance)
                score = self._ratio(covariance, x_variance, y_variance)
                if np.isfinite(score):
                    delta = score - batch_mean
                    batch_mean += delta / (repeat + 1)
                    batch_m2 += delta * (score - batch_mean)
                else:
                    batch_valid = False

            # A mean of batch dCor values is not consistent for full-data dCor.
            # The ratio of pooled covariance/variance terms is consistent.
            pooled = moment_sum / self.repeats
            result = {
                "estimate": self._ratio(*pooled),
                "batch_mean": batch_mean if batch_valid else np.nan,
                "batch_std": float(np.sqrt(batch_m2 / (self.repeats - 1))) if batch_valid and self.repeats > 1 else (0.0 if batch_valid else np.nan),
            }
        self.cache[key] = result
        return result


def make_distance_evaluators(df, max_events, repeats, seed, workers):
    return {
        1: RepeatedDistanceCorrelation(df[df["label"] == 1], max_events, repeats, seed, workers),
        0: RepeatedDistanceCorrelation(df[df["label"] == 0], max_events, repeats, seed + 1, workers),
    }


def calculate_weights(df: pd.DataFrame) -> pd.Series:
    """Match the MC16rd MC_weight entries in MyObtainWeight.h."""
    sample_type = df["MySampleType"].to_numpy()
    event_type = df["MyEventType"].to_numpy()
    energy_type = df["MyEnergyType"].to_numpy()

    weights = np.zeros(len(df), dtype=np.float64)
    is_mc16rd = (3.5 < sample_type) & (sample_type < 4.5)
    if not np.all(is_mc16rd):
        raise ValueError("Only MC16rd samples (MySampleType = 4) are supported.")
    matched = np.zeros(len(df), dtype=bool)
    for energy, luminosity in LUMINOSITY_MC16RD.items():
        energy_mask = is_mc16rd & (energy - 0.5 < energy_type) & (energy_type < energy + 0.5)
        signal_mask = energy_mask & (-0.5 < event_type) & (event_type < 0.5)
        weights[signal_mask] = signal_scale_mc16rd(energy)
        matched |= signal_mask

        for event, generated_luminosity in BACKGROUND_LUMINOSITY_MC16RD[energy].items():
            event_mask = energy_mask & (event - 0.5 < event_type) & (event_type < event + 0.5)
            weights[event_mask] = luminosity / generated_luminosity
            matched |= event_mask

    if np.any(is_mc16rd & ~matched):
        unknown = df.loc[is_mc16rd & ~matched, ["MyEnergyType", "MyEventType"]]
        raise ValueError(f"No MC16rd weight for energy/event types: {unknown.drop_duplicates().to_dict('records')}")

    return pd.Series(weights, index=df.index)


def read_workflow(path):
    """Read literal configuration values without executing the one-touch script."""
    text = Path(path).read_text(encoding="utf-8")

    def read_array(name):
        matches = re.findall(r"^\s*(?:export\s+)?" + re.escape(name)
                             + r"=\((.*?)^\s*\)", text, flags=re.MULTILINE | re.DOTALL)
        if len(matches) != 1:
            raise ValueError(f"Expected one literal {name} array in {path}")
        values = shlex.split(matches[0], comments=True)
        if not values or len(values) != len(set(values)):
            raise ValueError(f"Empty or duplicated entries in {name}")
        if any(not re.fullmatch(r"[A-Za-z0-9_]+", value) for value in values):
            raise ValueError(f"Unsupported nonliteral value in {name}")
        return values

    def read_scalar(name):
        matches = re.findall(r"^\s*(?:export\s+)?" + re.escape(name) + r"=(.*)$",
                             text, flags=re.MULTILINE)
        if len(matches) != 1:
            raise ValueError(f"Expected one {name} assignment in {path}")
        values = shlex.split(matches[0], comments=True)
        if len(values) != 1 or not re.fullmatch(r"[A-Za-z0-9_]+", values[0]):
            raise ValueError(f"Unsupported nonliteral value in {name}")
        return values[0]

    if read_scalar("MC_version") != "MC16rd" or read_scalar("Signal_Type") != "SIGNAL":
        raise ValueError("Use the prompt MC16rd one-touch script.")
    variables = {region: read_array("input_variables_" + region) for region in ("one", "two")}
    background = read_array("Background_Types")
    if any(name.lower() in ("data", "signal", "alp") for name in background):
        raise ValueError("Background_Types must contain only background MC samples.")
    return variables, background


def ReadResolution(file_path):
    lines = Path(file_path).read_text().splitlines()
    result = {}
    for index, variable in enumerate(("M", "deltaE")):
        values = [float(value) for value in lines[index].split()]
        if len(values) != 4 or not np.isfinite(values).all():
            raise ValueError(f"Invalid {variable} resolution row in {file_path}")
        peak, left, right, status = values
        if left <= 0 or right <= 0 or status != 0:
            raise ValueError(f"Invalid width or failed {variable} fit in {file_path}")
        result[variable] = {"peak": peak, "left_sigma": left, "right_sigma": right}
    return result


def region_mask(df, resolution, region):
    mass, energy = resolution["M"], resolution["deltaE"]
    lower = 5 if region == "one" else 15
    upper = energy["peak"] + 5 * energy["right_sigma"] if region == "one" else energy["peak"] - 5 * energy["left_sigma"]
    return ((df["M"] > mass["peak"] - 20 * mass["left_sigma"])
            & (df["M"] < mass["peak"] + 20 * mass["right_sigma"])
            & (df["deltaE"] > energy["peak"] - lower * energy["left_sigma"])
            & (df["deltaE"] < upper))


def read_samples(input_path, variables, background, resolution):
    branches = list(dict.fromkeys([*variables["one"], *variables["two"], "M", "deltaE",
                                  "MySampleType", "MyEventType", "MyEnergyType"]))
    frames = {"one": [], "two": []}
    inventory = []
    for sample in ["SIGNAL", *background]:
        directory = input_path / sample / "final_output"
        paths = sorted(directory.rglob("*.root"))
        if not paths:
            raise ValueError(f"No input ROOT files found in {directory}")
        print(f"Reading {sample}: {len(paths)} files", flush=True)
        for path in tqdm.tqdm(paths, desc=sample, unit="file"):
            before = path.stat()
            with uproot.open(path) as file:
                tree = file["tau_lfv"]
                missing = sorted(set(branches) - set(tree.keys()))
                if missing:
                    raise ValueError(f"{path}: missing branches {missing}")
                counts = {"one": 0, "two": 0}
                for arrays in tree.iterate(expressions=branches, library="np", step_size="100 MB"):
                    df = pd.DataFrame({name: arrays[name] for name in branches})
                    metadata = df[["M", "deltaE", "MySampleType", "MyEventType", "MyEnergyType"]]
                    if not np.isfinite(metadata.to_numpy(dtype=float)).all():
                        raise ValueError(f"{path}: nonfinite mass, energy or sample identifiers")
                    df["weight"] = calculate_weights(df)
                    is_signal = df["MyEventType"].between(-0.5, 0.5, inclusive="neither")
                    if not np.all(is_signal == (sample == "SIGNAL")):
                        raise ValueError(f"{path}: process identifiers disagree with sample directory")
                    if not np.all(np.isfinite(df["weight"]) & (df["weight"] > 0)):
                        raise ValueError(f"{path}: invalid MC weights")
                    df["label"] = int(sample == "SIGNAL")
                    for region in frames:
                        columns = list(dict.fromkeys([*variables[region], "M", "label", "weight"]))
                        selected = df.loc[region_mask(df, resolution, region), columns].copy()
                        invalid = [column for column in variables[region]
                                   if not np.isfinite(selected[column].to_numpy(dtype=float)).all()]
                        if invalid:
                            raise ValueError(f"{path}: nonfinite inputs in region {region}: {invalid}")
                        counts[region] += len(selected)
                        frames[region].append(selected)
                inventory.append({"path": str(path.resolve()), "size": before.st_size,
                                  "mtime_ns": before.st_mtime_ns, "entries": int(tree.num_entries),
                                  "region_entries": counts})
            after = path.stat()
            if (after.st_size, after.st_mtime_ns) != (before.st_size, before.st_mtime_ns):
                raise ValueError(f"Input changed while being read: {path}")
    return {region: pd.concat(items, ignore_index=True) for region, items in frames.items()}, inventory


def separation(signal, background, signal_weights, background_weights, bins=1000):
    # Use the same histogram range, normalization and regularization as the original study.
    h_s, edges = np.histogram(signal, bins=bins, weights=signal_weights)
    h_b, _ = np.histogram(background, bins=edges, weights=background_weights)
    outside = float(background_weights[(background < edges[0]) | (background > edges[-1])].sum()
                    / background_weights.sum())
    if h_s.sum() <= 0 or h_b.sum() <= 0:
        return np.nan, outside
    widths = np.diff(edges)
    h_s = h_s / (h_s.sum() * widths)
    h_b = h_b / (h_b.sum() * widths)
    return float(0.5 * np.sum((h_s - h_b) ** 2 / (h_s + h_b + 1e-10) * widths)), outside


def distance_status(signal, background, threshold):
    if not np.isfinite([signal, background]).all():
        return "UNDEFINED"
    return "PASS" if signal < threshold and background < threshold else "FAIL"


def spearman_status(signal, background, threshold):
    if not np.isfinite([signal, background]).all():
        return "UNDEFINED"
    return "FAIL" if abs(signal) > threshold and abs(background) > threshold else "PASS"


def combined_status(statuses):
    if "FAIL" in statuses:
        return "FAIL"
    return "UNDEFINED" if "UNDEFINED" in statuses else "PASS"


def variable_label(name):
    match = re.fullmatch(r"(CleoConeCS|KSFWVariables)__bo(.*?)__cm__spcleanMask__bc", name)
    return match[1] + "(" + match[2] + ")" if match else name.replace("__bocleanMask__bc", "")


def plot_results(summary, matrices, region, output_path):
    plot_df = summary.sort_values("separation", ascending=True, kind="stable")
    fig, ax = plt.subplots(figsize=(12, max(6, 0.3 * len(plot_df))))
    ax.barh([variable_label(name) for name in plot_df["varname"]], plot_df["separation"], color="steelblue")
    ax.set_xlabel("Separation power $S$")
    ax.set_title(f"Current Input Variables - Region {region}")
    fig.tight_layout()
    fig.savefig(output_path / f"separation_power_region_{region}.png", dpi=150)
    fig.savefig(output_path / f"separation_power_region_{region}.pdf")
    plt.close(fig)
    for name, matrix in matrices.items():
        fig, ax = plt.subplots(figsize=(20, 18))
        labels = [variable_label(variable) for variable in matrix.columns]
        sns.heatmap(matrix, ax=ax, annot=False, cmap="coolwarm", vmin=-1, vmax=1,
                    xticklabels=labels, yticklabels=labels)
        ax.set_title(f"Spearman Correlation - Region {region}, {name}")
        ax.tick_params(axis="x", labelrotation=90)
        ax.tick_params(axis="y", labelrotation=0)
        fig.tight_layout()
        fig.savefig(output_path / f"spearman_correlation_region_{region}_{name}.png", dpi=150)
        fig.savefig(output_path / f"spearman_correlation_region_{region}_{name}.pdf")
        plt.close(fig)


def check_region(df, variables, region, args):
    print(f"\n--- Checking fixed inputs for Region {region} ---", flush=True)
    classes = {"signal": df[df["label"] == 1], "background": df[df["label"] == 0]}
    for name, sample in classes.items():
        if len(sample) < 5:
            raise ValueError(f"Region {region}: at least five {name} entries are required")
    signal, background = classes["signal"], classes["background"]
    rows = []
    for variable in variables:
        score, outside = separation(signal[variable].to_numpy(), background[variable].to_numpy(),
                                    signal["weight"].to_numpy(), background["weight"].to_numpy(), args.bins)
        rows.append({"varname": variable, "separation": score,
                     "background_weight_fraction_outside_signal_range": outside})
    summary = pd.DataFrame(rows).sort_values("separation", ascending=False, kind="stable")

    # Spearman is unweighted, as in the original variable-selection procedure.
    matrices = {name: sample[variables].corr(method="spearman") for name, sample in classes.items()}
    pairs = []
    for index, first in enumerate(variables):
        for second in variables[index + 1:]:
            rho_s = matrices["signal"].loc[first, second]
            rho_b = matrices["background"].loc[first, second]
            pairs.append({"variable_1": first, "variable_2": second, "signal_rho": rho_s,
                          "background_rho": rho_b,
                          "status": spearman_status(rho_s, rho_b, args.spearman_threshold)})
    pairs = pd.DataFrame(pairs, columns=["variable_1", "variable_2", "signal_rho", "background_rho", "status"])

    evaluators = make_distance_evaluators(df, args.distance_max_events, args.distance_repeats,
                                         args.distance_seed, args.distance_workers)
    print(f"Region {region}: checking the full set of {len(variables)} inputs against M", flush=True)
    full = {name: evaluators[label].stats(variables) for name, label in (("signal", 1), ("background", 0))}
    full_status = distance_status(full["signal"]["estimate"], full["background"]["estimate"], args.distance_threshold)

    # Keep every current input, including failed ones, in all subsequent prefixes.
    prefix = []
    for rank, (index, row) in enumerate(summary.iterrows(), start=1):
        variable = row["varname"]
        prefix.append(variable)
        print(f"Region {region}: {rank}/{len(variables)} {variable}", flush=True)
        for name, label in (("signal", 1), ("background", 0)):
            individual = evaluators[label].stats([variable])
            joint = evaluators[label].stats(prefix)
            for metric in ("estimate", "batch_mean", "batch_std"):
                summary.loc[index, f"{name}_dcor_{metric}"] = individual[metric]
                summary.loc[index, f"prefix_{name}_dcor_{metric}"] = joint[metric]
        summary.loc[index, "prefix_size"] = rank
        summary.loc[index, "prefix_dcor_status"] = distance_status(
            summary.loc[index, "prefix_signal_dcor_estimate"],
            summary.loc[index, "prefix_background_dcor_estimate"], args.distance_threshold)
        summary.loc[index, "individual_dcor_status"] = distance_status(
            summary.loc[index, "signal_dcor_estimate"], summary.loc[index, "background_dcor_estimate"],
            args.distance_threshold)

    spearman = combined_status(pairs["status"].tolist())
    prefixes = combined_status(summary["prefix_dcor_status"].tolist())
    overall = combined_status([full_status, spearman, prefixes,
                               "PASS" if np.isfinite(summary["separation"]).all() else "UNDEFINED"])
    output = args.output_path
    summary.to_csv(output / f"Input_check_{region}.csv", index=False)
    pairs.to_csv(output / f"Spearman_pairs_{region}.csv", index=False)
    for name, matrix in matrices.items():
        matrix.to_csv(output / f"spearman_correlation_region_{region}_{name}.csv")
    lines = [f"Current input check - Region {region}",
             "Input stage: final_output; all candidates, before BDT cuts and random BCS.",
             "All three MC16rd collision-energy categories are included when present.",
             f"Separation: {args.bins} weighted bins over each variable's signal range.",
             "Background outside that range is excluded from S; its weight fraction is recorded in CSV.",
             f"Spearman: FAIL only if the same pair has |rho| > {args.spearman_threshold:g} in both classes.",
             f"dCor: require the pooled estimate < {args.distance_threshold:g} in both classes.",
             "dCor batch_std is the draw-to-draw spread, not an uncertainty on the pooled estimate.",
             "PASS is a numerical diagnostic, not a statistical proof of independence.",
             "No variables are removed or replaced.", ""]
    for name, sample in classes.items():
        lines.append(f"{name}: {len(sample)} candidates; sum of weights = {sample['weight'].sum():.12g}")
        lines.append(f"Full-set {name} dCor: {full[name]['estimate']:.8g}; batch mean = {full[name]['batch_mean']:.8g}; batch std = {full[name]['batch_std']:.8g}")
    lines += [f"Full-set dCor: {full_status}", f"All Spearman pairs: {spearman}",
              f"All cumulative dCor checks (descending current S): {prefixes}", f"Overall: {overall}", "",
              "Spearman pairs failing or undefined:"]
    for row in pairs[pairs["status"] != "PASS"].itertuples(index=False):
        lines.append(f"{row.variable_1} / {row.variable_2}: signal={row.signal_rho:.8g}, background={row.background_rho:.8g}, {row.status}")
    lines += ["", "Per-variable and cumulative checks:", summary.to_string(index=False)]
    (output / f"input_check_report_{region}.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    plot_results(summary, matrices, region, output)
    print(f"Region {region}: full-set dCor {full_status}, Spearman {spearman}, cumulative dCor {prefixes}; overall {overall}", flush=True)
    return {"overall": overall, "full_dcor_status": full_status, "full_dcor": full,
            "spearman_status": spearman, "prefix_dcor_status": prefixes,
            "variables": variables, "order_by_current_separation": summary["varname"].tolist(),
            "candidate_counts": {name: len(sample) for name, sample in classes.items()}}


def main():
    parser = argparse.ArgumentParser(description="Check the fixed prompt MC16rd classifier inputs on current ntuples.")
    parser.add_argument("--input_path", type=Path, required=True, help="One-touch result directory containing M_deltaE_result.txt")
    parser.add_argument("--one_touch", type=Path, default=Path(__file__).resolve().parents[2] / "bash/one_touch_MC16rd.sh",
                        help="Prompt MC16rd script supplying the current input and background lists; never executed")
    parser.add_argument("--output_path", type=Path, help="Default: <input_path>/Variable_check")
    parser.add_argument("--bins", type=int, default=1000)
    parser.add_argument("--spearman_threshold", type=float, default=0.9)
    parser.add_argument("--distance_threshold", type=float, default=0.1)
    parser.add_argument("--distance_max_events", type=int, default=6000, help="Entries sampled with replacement per draw")
    parser.add_argument("--distance_repeats", type=int, default=10)
    parser.add_argument("--distance_workers", type=int, default=1, help="Concurrent draws; memory scales with workers times draw size squared")
    parser.add_argument("--distance_seed", type=int, default=42)
    args = parser.parse_args()
    if args.bins < 1 or args.distance_max_events < 5 or args.distance_repeats < 1 or args.distance_workers < 1 or args.distance_seed < 0:
        parser.error("Require bins >= 1, draw size >= 5, repeats/workers >= 1, and seed >= 0.")
    if not 0 < args.distance_threshold <= 1 or not 0 <= args.spearman_threshold <= 1:
        parser.error("Require 0 < distance_threshold <= 1 and 0 <= spearman_threshold <= 1.")
    args.input_path = args.input_path.resolve()
    args.one_touch = args.one_touch.resolve()
    args.output_path = (args.output_path or args.input_path / "Variable_check").resolve()
    variables, background = read_workflow(args.one_touch)
    resolution_path = args.input_path / "M_deltaE_result.txt"
    resolution = ReadResolution(resolution_path)
    print(f"Workflow: {args.one_touch}")
    print(f"Inputs: {len(variables['one'])} in region one, {len(variables['two'])} in region two")
    print(f"Output: {args.output_path}")
    args.output_path.mkdir(parents=True, exist_ok=True)
    frames, inventory = read_samples(args.input_path, variables, background, resolution)
    results = {region: check_region(frames[region], variables[region], region, args) for region in ("one", "two")}
    provenance = {"arguments": {key: str(value) if isinstance(value, Path) else value for key, value in vars(args).items()},
                  "sha256": {str(path): hashlib.sha256(path.read_bytes()).hexdigest()
                             for path in (Path(__file__).resolve(), args.one_touch, resolution_path)},
                  "resolution": resolution, "background_samples": background, "input_files": inventory,
                  "versions": {"python": sys.version, "numpy": np.__version__, "pandas": pd.__version__,
                               "uproot": uproot.__version__, "scipy": scipy.__version__,
                               "matplotlib": matplotlib.__version__, "seaborn": sns.__version__},
                  "results": results}
    # Undefined diagnostics are recorded as null, never as successful checks.
    def finite_json(value):
        if isinstance(value, dict):
            return {key: finite_json(item) for key, item in value.items()}
        if isinstance(value, list):
            return [finite_json(item) for item in value]
        return None if isinstance(value, float) and not np.isfinite(value) else value
    (args.output_path / "input_check.json").write_text(json.dumps(finite_json(provenance), indent=2, allow_nan=False) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, KeyError, OSError, IndexError) as error:
        print(f"Error: {error}", file=sys.stderr)
        sys.exit(1)


