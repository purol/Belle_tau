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

`bash/one_touch_MC16rd_final.sh` and `bash/one_touch_MC16rd_final_ALP.sh` run a toy study after workspace creation. The existing positional arguments, `bsub -q s` submission, job waiting and log checking are also used for this stage. ALP studies run independently for every `(mass, life, A, B)` workspace.

- Injected signal strength: 11 points from zero. MC16rd uses step `0.5` (0--5). ALP lifetimes `0.1/1`, `10`, `100`, `250`, `500`, `1000` use steps `0.3`, `0.4`, `0.6`, `1`, `2`, `4` respectively (maxima 3, 4, 6, 10, 20, 40). The injection step is separate from the initial UL scan step.
- Outer toys: `ToyMC_NToys=100` per injected strength in one_touch (standalone submitter default: 10000).
- Batch size: `ToyMC_ToysPerJob=10`; adjust after timing representative workspaces against the queue time limit.
- Inner CLs toys: `ToyMC_CLsToys=1000` for each hypothesis at each tested strength in one_touch (standalone submitter default: 10000).
- Base seed: `ToyMC_Seed=12345`; the workspace name, injection-point index and absolute toy index determine each nonzero toy seed independently of batch size.

Build the executables before running the pipeline:

```bash
make -C analysis_code ./bin/Run_ToyMC ./bin/ReadToyMC ./bin/Run_CLs
```

The standalone executables use positional arguments:

```bash
# input path, workspace file, output path, injected mu, first toy index,
# toys in this job, CLs toys per hypothesis, initial scan step, base seed, injected mu step
./analysis_code/bin/Run_ToyMC ./Yuugi/v000 workspace.root ./Yuugi/v000/ToyMC/out 1.5 0 10 1000 0.1 12345 0.5

# ToyMC root path, output path, expected toys per injected mu, injected mu step
./analysis_code/bin/ReadToyMC ./Yuugi/v000/ToyMC/out ./Yuugi/v000/ToyMC 100 0.5
```

Generation uses the eight bin contents of `bkg_MC_th1d` and `signal_MC_th1d` directly: each count is an independent `Poisson(background_MC + injected_mu * signal_MC)` draw, including signal in the control regions. There is no preliminary fit to `obsData` and no adjustment of the MC background to enforce the ABCD relation. MC nonclosure is therefore preserved. The existing argument positions are preserved; the injection step is appended: `workspace.root` uses `histogram_output.root` from the same input directory, and `workspace_<mass>_<life>_<A>_<B>.root` uses the matching `histogram_output_<mass>_<life>_<A>_<B>.root`. Missing histograms, incompatible binning, and negative or nonfinite expectations are errors; zero-expectation bins generate zero events.

Systematic truth remains at the workspace nominal values. Global observables fluctuate for each toy; nuisances are profiled in the fits. The ABCD workspace is used for fitting and the internal CLs hypothesis toys, not for generating the outer study's event counts. Coverage thus tests the ABCD analysis against the specified MC background, including any nonclosure. The output stores toy counts, seeds, fit results and CLs scan points. File checksums and run metadata are not stored or compared.

Each fitted outer toy serves as the observation for a 90% CLs upper limit. As in `Run_CLs.cc`, RooStats handles the conditional fits and uses `ABCDProfileLikelihoodTestStat` for the one-sided test. Each batch writes the full `HypoTestInverterResult` as `result_mu_<toy_index>_<scan_index>` before reading CLs. The `scan` tree records every point, including negative and nonfinite CLs values. Only finite, nonnegative CLs values update the upper limit bracket.

The scan brackets the `CLs=0.1` crossing and refines it to `0.0025 + 0.005 * mu_high` before interpolation. The scan can extend to the workspace POI maximum. The output includes per-point CLs errors and a local UL error estimate.

Outputs are written under `ToyMC/` or `ToyMC_<mass>_<life>_<A>_<B>/`:

- `out/ToyMC_<mu>_<first_index>.root`: toy fits, ULs, statuses, seeds and scan points.
- `ToyMC.root` and `ToyMC.txt`: merged results, fitted mean and its standard error, bias, UL median and central 68%/95% intervals, coverage and failure fractions.
- `fitted_mu_mean.png`, `fitted_mu_bias.png`, `upper_limit.png`, `coverage_valid.png`, `coverage_bounds.png`, `fit_failure.png` and `ul_failure.png`.

`ul_status` is 0 on success, 1 for fit failure, 2 for an unresolved scan due to invalid CLs, 4 for no crossing before the POI maximum and 5 for nonconvergence. Only older results use status 3. Failed calculations remain in the output. `coverage` is reported only when every toy at that injection has a valid UL. Otherwise it is NaN, `coverage_valid` describes the successful subset, and `coverage_low/high` bound the full-ensemble coverage by treating unresolved toys as all excluded/all covered. These bounds describe missing results, not a statistical confidence interval. `ambiguous` counts valid limits whose final numerical bracket contains the injected strength. The nonnegative POI boundary can produce a positive fitted mean at zero injection.

The merge copies the `toys` and `scan` trees and checks for missing or duplicate toys. The full RooStats objects remain in the batch files. The checker reads the latest LSF report in the ReadToyMC log. Use a new output directory or Analysis_VerName when changing the injection grid so old batches are not mixed with new results. Use one output directory per workspace and run configuration; input-file and configuration matching is not checked by the reader. Resubmission keeps the existing logs and replaces the ROOT output of each batch. Statistical fit/UL failures remain in the result and failure fractions.
