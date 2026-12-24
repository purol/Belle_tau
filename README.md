# Belle II $\tau \to \mu \mu \mu$ End-to-End Data Pipeline

## Overview
This repository contains a fully automated, end-to-end data processing and analysis pipeline for the $\tau \to \mu \mu \mu$ search in the Belle II experiment. 

It handles the entire lifecycle of massive physics data: from distributed grid computing for processing **Petabyte-scale raw data and over 10 Billion Monte Carlo (MC) events**, to an automated bash-scripting orchestrator that performs machine learning (FastBDT) training, cut optimization, and final statistical upper-limit calculations.

This project relies heavily on my custom OOP-based C++ engine, **[Belle2_analysis](https://github.com/purol/Belle2_analysis)**, which is included as a submodule.

## Tech Stack & Engineering Focus
- **Distributed Computing:** KEK Internal Grid Computing Cluster (LSF Batch System)
- **Framework Integration:** Belle II Official Framework (`basf2` - Python)
- **Pipeline Orchestration:** Bash / Shell scripting (`bjobs` polling, error handling)
- **Core Engine & Statistics:** C++17, ROOT
- **Key Focus:** Massive Data Processing, Automated Batch Orchestration, Data Pipeline Reliability

## System Architecture & Workflow

The pipeline is entirely automated and divided into two main stages:

### Phase 1: Distributed Grid Computing (`./python`)
- Utilizes the official `basf2` framework via Python scripts.
- Submits thousands of jobs to the **KEK LSF grid computing system** to process **Petabytes of raw collision data and 10B+ MC events**.
- Skims and reduces the raw datasets into structured ROOT Ntuples for local analysis.

### Phase 2: "One-Touch" Automated Analysis Pipeline (`./bash/one_touch.sh`)
Once the Ntuples are prepared, the `one_touch.sh` script automates the entire downstream analysis with a single command. **This 12-hour autonomous pipeline acts as an orchestrator (similar to Apache Airflow)** with the following features:
- **Dependency Management:** Uses `bjobs` to poll the status of LSF batch jobs (checking every 5 minutes) and dynamically executes the next stage.
- **Error Handling:** Automatically stops the pipeline (`exit 1`) if any sub-job fails (`$? -ne 0`), preventing cascading failures.
- **Full Workflow Execution:** 
  1. Data Cut & Preselection (Using custom C++ string expression parser)
  2. 2D Fitting & MVA Split
  3. Hyperparameter Grid Search & FastBDT (Machine Learning) Training
  4. AUC Testing & Punzi FOM Optimization
  5. PCA & Final CLs (Statistical Upper Limit) Calculations

## Engineering Achievements
- **Processed 10 Billion+ Events:** Successfully managed and analyzed Petabyte-scale raw data, ensuring memory safety and computational efficiency using a custom C++ memory-optimized Loader class.
- **Massive Pipeline Automation:** Replaced highly manual, step-by-step physics analysis procedures with a single robust bash pipeline. This **12-hour continuous workflow completely eliminated the need for manual monitoring** and significantly improved operational efficiency.

## Toy MC Study (MC16rd)

`bash/one_touch_MC16rd_final.sh` and `bash/one_touch_MC16rd_final_ALP.sh` run a toy study after workspace creation. The study uses `bsub -q s` submission, job waiting and log checking. ALP studies run independently for every `(mass, life, A, B)` workspace.

- Injected signal strength: 11 points from zero. MC16rd uses step `0.5` (0--5). ALP lifetimes `0.1/1`, `10`, `100`, `250`, `500`, `1000` use steps `0.3`, `0.4`, `0.6`, `1`, `2`, `4` respectively (maxima 3, 4, 6, 10, 20, 40).
- Outer toys: `ToyMC_NToys=100` per injected strength and background model in one_touch (standalone submitter default: 10000).
- Batch size: `ToyMC_ToysPerJob=10`; adjust after timing representative workspaces against the queue time limit.
- Inner CLs toys: `ToyMC_CLsToys=1000` per hypothesis at the injected strength in one_touch (standalone submitter default: 10000).
- Base seed: `ToyMC_Seed=12345`; the workspace name, injection-point index and absolute toy index determine each nonzero toy seed independently of batch size.

Build the executables before running the pipeline:

```bash
make -C analysis_code ./bin/Run_ToyMC ./bin/ReadToyMC ./bin/Run_CLs
```

The standalone executables use positional arguments:

```bash
# input path, workspace file, output path, injected mu, first toy index,
# toys in this job, CLs toys per hypothesis, base seed, injected mu step, background model
./analysis_code/bin/Run_ToyMC ./Yuugi/v000 workspace.root ./Yuugi/v000/ToyMC/out 1.5 0 10 1000 12345 0.5 MC
./analysis_code/bin/Run_ToyMC ./Yuugi/v000 workspace.root ./Yuugi/v000/ToyMC_ABCD/out 1.5 0 10 1000 12345 0.5 ABCD

# ToyMC root path, output path, expected toys per injected mu, injected mu step
./analysis_code/bin/ReadToyMC ./Yuugi/v000/ToyMC/out ./Yuugi/v000/ToyMC 100 0.5
./analysis_code/bin/ReadToyMC ./Yuugi/v000/ToyMC_ABCD/out ./Yuugi/v000/ToyMC_ABCD 100 0.5
```

The submitters run both background models for each workspace. `MC` uses all eight bins of `bkg_MC_th1d` directly. `ABCD` replaces only the background in each A bin with `B * C / D` from the corresponding MC bins. Both D bins must be positive for this calculation. Both studies add the injected signal from `signal_MC_th1d` in all eight bins before drawing independent Poisson counts. Corresponding toys start from the same seed. `workspace.root` uses `histogram_output.root` from the same input directory, and `workspace_<mass>_<life>_<A>_<B>.root` uses the matching `histogram_output_<mass>_<life>_<A>_<B>.root`. Missing histograms, incompatible binning, and negative or nonfinite expectations are errors; zero-expectation bins generate zero events.

Systematic truth remains at the workspace nominal values. Global observables fluctuate for each toy; nuisances are profiled in the fits. The ABCD workspace is used for fitting and the internal CLs hypothesis toys, not for generating the outer study's event counts. Comparing the two studies tests the effect of MC nonclosure on fit bias and coverage.

For each successful fit, `Run_ToyMC` evaluates CLs once at the injected signal strength using the same one-sided `ABCDProfileLikelihoodTestStat` as `Run_CLs`. The toy covers the injected value if `CLs >= 0.10`. This tests the 90% CL exclusion decision directly. Fluctuations in a finite CLs scan can give a different decision when interpolating an upper limit. The separate `Run_CLs` scan is unchanged.

Prompt results go to `ToyMC/` and `ToyMC_ABCD/`. ALP results go to `ToyMC_<mass>_<life>_<A>_<B>/` and `ToyMC_ABCD_<mass>_<life>_<A>_<B>/`. Each directory contains the following outputs.

- `out/ToyMC_<mu>_<first_index>.root`: the `toys` tree contains counts, seeds, fit results, `cls`, `cls_error`, `cls_status` and `covered`. Each available RooStats result is saved as `result_mu_<toy_index>_0`.
- `ToyMC.root` and `ToyMC.txt`: merged results, fitted mean and its standard error, bias, coverage and failure fractions.
- `coverage_valid.pdf`, `coverage_valid.png`, `coverage_bounds.png`, `fit_failure.png` and `ul_failure.png`.

`cls_status` is 0 for a finite nonnegative CLs value, 1 for a fit failure and 2 for a missing or invalid CLs result. Failed tests have `covered = -1`. The `limits` count and `ul_failure` fraction refer to valid and failed tests, respectively. `coverage_valid` uses only valid tests. `coverage` is NaN if any test failed. The bounds treat all failed tests as excluded or covered. The 22-column text format is retained with NaN for the five upper limit quantiles and `ambiguous`.

Rebuild both toy executables before using the updated submitters. Use a separate output directory when retaining previous scan results. The reader requires single-point batches for all 11 injected values and checks for missing or duplicate toys.
