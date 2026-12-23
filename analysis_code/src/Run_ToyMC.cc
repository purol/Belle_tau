#include <iostream>
#include <string>
#include <cmath>
#include <cstdio>
#include <memory>
#include <algorithm>
#include <cstdint>

#include <TFile.h>
#include <TTree.h>
#include <TStopwatch.h>
#include <TH1.h>
#include <RooRandom.h>
#include <RooDataSet.h>
#include <RooCategory.h>
#include <RooFitResult.h>
#include <RooMinimizer.h>
#include <RooMsgService.h>
#include <RooStats/ModelConfig.h>
#include <RooStats/HypoTestResult.h>
#include <RooStats/SamplingDistribution.h>
#include <RooStats/FrequentistCalculator.h>
#include <RooStats/ToyMCSampler.h>
#include <RooStats/HypoTestInverter.h>
#include <RooStats/HypoTestInverterResult.h>
#include <Math/MinimizerOptions.h>

#include "ABCD_fit.h"

# define ConfidenceLevel 0.90
# define MuAbsTolerance 0.0025
# define MuRelTolerance 0.005

void Fit_Toy(RooWorkspace* w, RooStats::ModelConfig* model, RooAbsData& data, int* fit_status_, int* covariance_quality_, double* fitted_mu_, double* fitted_mu_error_, double* fit_edm_) {
    RooArgSet saved_parameters;
    try {
        Set_ABCD_boundaries(w, data, &saved_parameters);
        RooArgSet globalObs;
        if (model->GetGlobalObservables()) globalObs.add(*model->GetGlobalObservables());
        std::unique_ptr<RooArgSet> allParams(model->GetPdf()->getParameters(data));
        RooStats::RemoveConstantParameters(allParams.get());
        std::unique_ptr<RooAbsReal> nll(model->GetPdf()->createNLL(data, RooFit::Constrain(*allParams), RooFit::GlobalObservables(globalObs), RooFit::Offset(true)));

        RooMinimizer minim(*nll);
        minim.setPrintLevel(-1);
        minim.setStrategy(1);
        minim.setEps(0.001);
        *fit_status_ = minim.minimize("Minuit2", "Minimize");
        if (*fit_status_ != 0) {
            minim.setStrategy(2);
            *fit_status_ = minim.minimize("Minuit2", "Minimize");
        }
        // get covariance errors after a successful minimum
        if (*fit_status_ == 0) minim.hesse();
        std::unique_ptr<RooFitResult> fitres(minim.save());
        *covariance_quality_ = fitres->covQual();
        *fit_edm_ = fitres->edm();
        if (!std::isfinite(fitres->minNll()) || !std::isfinite(*fit_edm_)) *fit_status_ = -1;

        *fitted_mu_ = w->var("mu")->getVal();
        if (w->var("mu")->hasError()) *fitted_mu_error_ = w->var("mu")->getError();
    }
    catch (...) {
        Restore_ABCD_parameters(w, &saved_parameters);
        throw;
    }
    Restore_ABCD_parameters(w, &saved_parameters);
}


void Get_ToyCLs(RooWorkspace* w, RooStats::ModelConfig* sbModel, RooAbsData& data, double mu, int ntoys,
    double* cls_, double* cls_error_, int* fit_failures_, int* cls_status_) {
    w->loadSnapshot("ToyMC_start");
    std::unique_ptr<RooStats::ModelConfig> bModel((RooStats::ModelConfig*)sbModel->Clone("BonlyModel"));
    RooRealVar* poi = (RooRealVar*)bModel->GetParametersOfInterest()->first();
    poi->setVal(0);
    bModel->SetSnapshot(*poi);

    // start to do CLs method
    ABCDProfileLikelihoodTestStat plr(*sbModel->GetPdf(), *w);
    plr.SetOneSided(true);
    plr.SetMinimizer("Minuit2");
    plr.SetStrategy(1);
    plr.SetLOffset(true);
    plr.SetTolerance(0.001);

    RooStats::FrequentistCalculator FreqCalc(data, *bModel, *sbModel);
    RooStats::ToyMCSampler* toymcs = (RooStats::ToyMCSampler*)FreqCalc.GetTestStatSampler();
    toymcs->SetTestStatistic(&plr);
    FreqCalc.SetToys(ntoys, ntoys);

    RooStats::HypoTestInverter inverter(FreqCalc);
    inverter.UseCLs(true);
    inverter.SetVerbose(false);
    inverter.SetFixedScan(1, mu, mu); // set number of points, xmin and xmax

    RooStats::HypoTestInverterResult* result = inverter.GetInterval();
    *cls_ = NAN;
    *cls_error_ = NAN;
    *fit_failures_ = 0;
    if (result && result->ArraySize() > 0) {
        *cls_ = result->GetYValue(0);
        *cls_error_ = result->GetYError(0);

        // count negative and nonfinite test statistics for the output
        RooStats::HypoTestResult* test = result->GetResult(0);
        for (auto distribution : { test->GetNullDistribution(), test->GetAltDistribution() }) {
            if (!distribution) continue;
            for (double value : distribution->GetSamplingDistribution()) {
                if (value < 0.0 || !std::isfinite(value)) (*fit_failures_)++;
            }
        }
    }
    *cls_status_ = 0;
    if (*cls_ < 0.0 || !std::isfinite(*cls_)) {
        printf("Got a confidence level of %f at x=%f (failed fit?). Skipping this point.\n", *cls_, mu);
        *cls_status_ = 2;
    }
    delete result;
}

void Get_ToyLimit(RooWorkspace* w, RooStats::ModelConfig* model, RooAbsData& data, double mu_fitted, double scan_step, int cls_toys,
    TTree* scan_, double* scan_mu_, double* scan_cls_, double* scan_cls_error_, int* scan_fit_failures_, int* scan_status_,
    double* upper_limit_, double* upper_limit_low_, double* upper_limit_high_, double* upper_limit_error_, int* limit_status_, int* inner_failures_) {
    // status: 0 success, 1 fit/generation failure, 2 invalid CLs, 4 no crossing, 5 scan did not converge
    double alpha = 1.0 - ConfidenceLevel;
    double low_mu = mu_fitted, low_cls = 1.0, low_cls_error = 0.0;
    double high_mu = 0.0, high_cls = 0.0, high_cls_error = 0.0;
    double maximum = w->var("mu")->getMax();
    double next_mu = std::min(maximum, mu_fitted + scan_step);
    bool found = false;

    // find two points around CLs = 0.1 and narrow the interval
    for (int i = 0; i < 64; i++) {
        *scan_mu_ = next_mu;
        Get_ToyCLs(w, model, data, *scan_mu_, cls_toys, scan_cls_, scan_cls_error_, scan_fit_failures_, scan_status_);
        scan_->Fill();
        *inner_failures_ += *scan_fit_failures_;

        // skip invalid CLs points
        if (*scan_status_ == 0) {
            if (*scan_cls_ > alpha) {
                low_mu = *scan_mu_;
                low_cls = *scan_cls_;
                low_cls_error = *scan_cls_error_;
            }
            else {
                high_mu = *scan_mu_;
                high_cls = *scan_cls_;
                high_cls_error = *scan_cls_error_;
                found = true;
            }
        }

        if (!found) {
            if (next_mu >= maximum) {
                *limit_status_ = (*scan_status_ == 0) ? 4 : 2;
                return;
            }
            next_mu = std::min(maximum, mu_fitted + 2.0 * (next_mu - mu_fitted));
        }
        else {
            if (high_mu - low_mu <= MuAbsTolerance + MuRelTolerance * high_mu) break;
            if (*scan_status_ == 0) next_mu = 0.5 * (low_mu + high_mu);
            else next_mu = 0.5 * (low_mu + next_mu);
        }
    }
    if (!found || high_mu - low_mu > MuAbsTolerance + MuRelTolerance * high_mu) {
        *limit_status_ = (*scan_status_ == 0) ? 5 : 2;
        return;
    }

    // get upper limit
    double fraction = (low_cls - alpha) / (low_cls - high_cls);
    *upper_limit_low_ = low_mu;
    *upper_limit_high_ = high_mu;
    *upper_limit_ = low_mu + fraction * (high_mu - low_mu);
    *upper_limit_error_ = (high_mu - low_mu) * std::hypot((1.0 - fraction) * low_cls_error, fraction * high_cls_error) / (low_cls - high_cls);
    *limit_status_ = 0;
}

unsigned int Get_ToySeed(const std::string& workspace, unsigned int seed, int mu_index, int toy_index) {
    std::uint32_t hash = 2166136261u;
    for (unsigned char c : workspace) hash = (hash ^ c) * 16777619u;
    // keep seeds independent of the job splitting
    return (unsigned int)(((std::uint64_t)hash + seed + mu_index * 10000ULL + toy_index) % 4294967295ULL + 1ULL);
}

std::unique_ptr<RooDataSet> Generate_MC_toy(RooWorkspace* w, RooStats::ModelConfig* model, const double* expected, double* counts) {
    RooRealVar* observable = w->var("obs_x_Belle_II");
    RooCategory* channel = w->cat("channelCat");
    channel->setLabel("Belle_II");
    RooRealVar weight("toy_weight", "toy_weight", 1.0);
    RooArgSet row(*model->GetObservables());
    row.add(weight);
    std::unique_ptr<RooDataSet> data(new RooDataSet("toyData", "toyData", row, RooFit::WeightVar(weight)));
    for (int i = 0; i < 8; i++) {
        // generate each bin from its MC expectation
        counts[i] = RooRandom::randomGenerator()->PoissonD(expected[i]);
        observable->setVal(observable->getBinning().binCenter(i));
        data->add(row, counts[i]);
    }
    return data;
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path
    * argv[2]: workspace root file name
    * argv[3]: output path
    * argv[4]: injected mu
    * argv[5]: first toy index
    * argv[6]: number of toys in this job
    * argv[7]: number of CLs toys per hypothesis
    * argv[8]: initial upper limit scan step
    * argv[9]: random seed
    * argv[10]: injected mu step
    */

    if (argc != 11) {
        printf("[ERROR] expected input path, workspace, output path, injected mu, first index, number of toys, CLs toys, scan step, seed and injected mu step\n");
        return 1;
    }
    double mu_injected = std::stod(argv[4]);
    int first_index = std::stoi(argv[5]);
    int n_toys = std::stoi(argv[6]);
    int cls_toys = std::stoi(argv[7]);
    double scan_step = std::stod(argv[8]);
    unsigned long long base_seed = std::stoull(argv[9]);
    double injection_step = std::stod(argv[10]);

    if (injection_step <= 0.0 || !std::isfinite(injection_step) || !std::isfinite(mu_injected) ||
        mu_injected < 0.0 || mu_injected > 10.0 * injection_step) {
        printf("[ERROR] invalid injected mu or step\n");
        return 1;
    }
    int mu_index = (int)std::lround(mu_injected / injection_step);
    if (std::abs(mu_injected - mu_index * injection_step) > 1e-8 || first_index < 0 || n_toys < 1 ||
        first_index > 10000 - n_toys || cls_toys < 1 || !std::isfinite(scan_step) || scan_step <= 0.0 || base_seed > 4294967295ULL) {
        printf("[ERROR] invalid toy configuration\n");
        return 1;
    }

    ROOT::Math::MinimizerOptions::SetDefaultMinimizer("Minuit2", "Minimize"); // default: Minuit Migrad
    ROOT::Math::MinimizerOptions::SetDefaultStrategy(1); // default 1
    ROOT::Math::MinimizerOptions::SetDefaultTolerance(0.001);
    RooStats::UseNLLOffset(true); // default off
    RooMsgService::instance().setGlobalKillBelow(RooFit::WARNING);

    // get workspace
    TFile input((std::string(argv[1]) + "/" + argv[2]).c_str());
    RooWorkspace* w = (RooWorkspace*)input.Get("combined");
    if (!w) {
        printf("[ERROR] cannot read combined workspace\n");
        return 1;
    }
    RooStats::ModelConfig* model = (RooStats::ModelConfig*)w->obj("ModelConfig");
    RooRealVar* poi = w->var("mu");
    if (!model || !poi || !w->var("obs_x_Belle_II") || !w->cat("channelCat") ||
        poi->getMin() != 0.0 || poi->getMax() < 10.0 * injection_step) {
        printf("[ERROR] incompatible workspace or injection range\n");
        return 1;
    }

    for (int i = 1; i <= 2; i++) {
        std::string suffix = "_region" + std::to_string(i);
        if (!w->var(("ABCD_T_AB" + suffix).c_str()) || !w->var(("ABCD_T_CD" + suffix).c_str()) || !w->var(("ABCD_p" + suffix).c_str())) {
            printf("[ERROR] rebuild the ABCD workspace before running ToyMC\n");
            return 1;
        }
    }

    // read MC histograms
    std::string histogram_name = argv[2];
    histogram_name.replace(0, 9, "histogram_output");
    std::string histogram_path = std::string(argv[1]) + "/" + histogram_name;
    TFile histograms(histogram_path.c_str());
    TH1* background = (TH1*)histograms.Get("bkg_MC_th1d");
    TH1* signal = (TH1*)histograms.Get("signal_MC_th1d");
    if (!background || !signal || background->GetNbinsX() != 8 || signal->GetNbinsX() != 8 || w->var("obs_x_Belle_II")->getBinning().numBins() != 8) {
        printf("[ERROR] cannot read eight-bin MC histograms from %s\n", histogram_path.c_str());
        return 1;
    }

    double expected[8];
    for (int i = 0; i < 8; i++) {
        expected[i] = background->GetBinContent(i + 1) + mu_injected * signal->GetBinContent(i + 1);
        if (expected[i] < 0.0 || !std::isfinite(expected[i])) {
            printf("[ERROR] invalid MC expectation in bin %d\n", i + 1);
            return 1;
        }
    }

    poi->setVal(1.0);
    poi->setConstant(false);
    // save the nominal starting values
    w->saveSnapshot("ToyMC_nominal", w->allVars());

    // define output

    std::string filename = std::string(argv[3]) + "/ToyMC_" + argv[4] + "_" + argv[5] + ".root";
    TFile output(filename.c_str(), "RECREATE");
    if (output.IsZombie()) {
        printf("[ERROR] cannot create toy output file\n");
        return 1;
    }
    int toy_index, fit_status, covQual, ul_status, covered, at_boundary, inner_failures;
    unsigned int seed;
    double mu_fitted, mu_error, edm, mu_up, mu_up_low, mu_up_high, mu_up_error, seconds;
    double counts[8];
    TTree tree("toys", "Toy MC fit and upper limit results");
    tree.Branch("mu_injected", &mu_injected);
    tree.Branch("toy_index", &toy_index);
    tree.Branch("seed", &seed);
    tree.Branch("mu_fitted", &mu_fitted);
    tree.Branch("mu_error", &mu_error);
    tree.Branch("fit_status", &fit_status);
    tree.Branch("covQual", &covQual);
    tree.Branch("edm", &edm);
    tree.Branch("at_boundary", &at_boundary);
    tree.Branch("mu_up", &mu_up);
    tree.Branch("mu_up_low", &mu_up_low);
    tree.Branch("mu_up_high", &mu_up_high);
    tree.Branch("mu_up_error", &mu_up_error);
    tree.Branch("ul_status", &ul_status);
    tree.Branch("covered", &covered);
    tree.Branch("inner_failures", &inner_failures);
    tree.Branch("seconds", &seconds);
    tree.Branch("counts", counts, "counts[8]/D");
    double scan_mu, scan_cls, scan_cls_error;
    int scan_fit_failures, scan_status;
    TTree scan("scan", "CLs scan points for each toy");
    scan.Branch("toy_index", &toy_index);
    scan.Branch("mu_injected", &mu_injected);
    scan.Branch("mu_test", &scan_mu);
    scan.Branch("cls", &scan_cls);
    scan.Branch("cls_error", &scan_cls_error);
    scan.Branch("failures", &scan_fit_failures);
    scan.Branch("status", &scan_status);

    // run toys

    for (toy_index = first_index; toy_index < first_index + n_toys; toy_index++) {
        TStopwatch sw;
        sw.Start();
        mu_fitted = mu_error = edm = mu_up = mu_up_low = mu_up_high = mu_up_error = NAN;
        fit_status = covQual = covered = at_boundary = -1;
        ul_status = 1;
        inner_failures = 0;
        std::fill(counts, counts + 8, 0.0);
        seed = Get_ToySeed(argv[2], (unsigned int)base_seed, mu_index, toy_index);
        RooRandom::randomGenerator()->SetSeed(seed);
        try {
            w->loadSnapshot("ToyMC_nominal");
            poi->setVal(mu_injected);
            // generate auxiliary observations from the workspace
            if (model->GetGlobalObservables() && !model->GetGlobalObservables()->empty()) {
                std::unique_ptr<RooDataSet> globals(model->GetPdf()->generateSimGlobal(*model->GetGlobalObservables(), 1));
                RooArgSet globalObs(*model->GetGlobalObservables());
                globalObs.assignValueOnly(*globals->get(0));
            }
            // generate bin counts
            std::unique_ptr<RooDataSet> data = Generate_MC_toy(w, model, expected, counts);
            // save toy auxiliary observations and reset the starting mu
            poi->setVal(1.0);
            w->saveSnapshot("ToyMC_start", w->allVars());
            // fit
            Fit_Toy(w, model, *data, &fit_status, &covQual, &mu_fitted, &mu_error, &edm);
            at_boundary = (mu_fitted <= poi->getMin() + 1e-6 || mu_fitted >= poi->getMax() - 1e-6);
            // upper limit
            if (fit_status == 0) {
                Get_ToyLimit(w, model, *data, mu_fitted, scan_step, cls_toys,
                    &scan, &scan_mu, &scan_cls, &scan_cls_error, &scan_fit_failures, &scan_status,
                    &mu_up, &mu_up_low, &mu_up_high, &mu_up_error, &ul_status, &inner_failures);
                if (ul_status == 0) covered = mu_up >= mu_injected;
            }
        }
        catch (const std::exception& error) {
            ul_status = 1;
            covered = -1;
            printf("[ERROR] toy %d: %s\n", toy_index, error.what());
        }
        // save result
        sw.Stop();
        seconds = sw.RealTime();
        output.cd();
        tree.Fill();
        tree.AutoSave("SaveSelf");
        scan.AutoSave("SaveSelf");
        printf("injected mu: %lf, toy: %d, fitted mu: %lf, upper limit: %lf, fit status: %d, UL status: %d, consumed time: %lf (s)\n", mu_injected, toy_index, mu_fitted, mu_up, fit_status, ul_status, seconds);
        fflush(stdout);
    }
    output.cd();
    tree.Write("", TObject::kOverwrite);
    scan.Write("", TObject::kOverwrite);
    output.Flush();
    if (output.TestBit(TFile::kWriteError)) {
        printf("[ERROR] failed to write toy output\n");
        return 1;
    }
    printf("Successfully completed ToyMC.\n");
    return 0;
}
