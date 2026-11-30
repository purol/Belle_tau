#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <limits>
#include <cstdint>
#include <stdexcept>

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
#include <RooStats/FrequentistCalculator.h>
#include <RooStats/ToyMCSampler.h>
#include <RooStats/HypoTestInverter.h>
#include <RooStats/HypoTestInverterResult.h>
#include <Math/MinimizerOptions.h>

#include "ABCD_fit.h"

# define ConfidenceLevel 0.90
# define MuAbsTolerance 0.0025
# define MuRelTolerance 0.005

void Fit_Toy(RooWorkspace* w, RooStats::ModelConfig* model, RooAbsData& data, bool get_error, int* fit_status_, int* covariance_quality_, double* fitted_mu_, double* fitted_mu_error_, double* fit_edm_, RooArgSet* fitted_parameters_) {
    *fit_status_ = -1;
    *covariance_quality_ = -1;
    *fitted_mu_ = NAN;
    *fitted_mu_error_ = NAN;
    *fit_edm_ = NAN;
    RooArgSet saved_parameters;
    try {
        Set_ABCD_boundaries(w, data, &saved_parameters);
        RooArgSet globalObs;
        if (model->GetGlobalObservables()) globalObs.add(*model->GetGlobalObservables());
        std::unique_ptr<RooArgSet> allParams(model->GetPdf()->getParameters(data));
        RooStats::RemoveConstantParameters(allParams.get());
        std::unique_ptr<RooAbsReal> nll(model->GetPdf()->createNLL(data, RooFit::Constrain(*allParams), RooFit::GlobalObservables(globalObs), RooFit::Offset(true)));
        if (allParams->empty()) {
            if (std::isfinite(nll->getVal())) *fit_status_ = 0;
            else *fit_status_ = -1;
            *fit_edm_ = 0.0;
        }
        else {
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
            if (get_error && *fit_status_ == 0) minim.hesse();
            std::unique_ptr<RooFitResult> fitres(minim.save());
            *covariance_quality_ = fitres->covQual();
            *fit_edm_ = fitres->edm();
            if (!std::isfinite(fitres->minNll()) || !std::isfinite(*fit_edm_)) *fit_status_ = -1;
        }
        *fitted_mu_ = w->var("mu")->getVal();
        if (get_error && w->var("mu")->hasError()) *fitted_mu_error_ = w->var("mu")->getError();
        // save fitted values before restoring the boundary parameters
        fitted_parameters_->removeAll();
        fitted_parameters_->addClone(w->allVars());
    }
    catch (...) {
        Restore_ABCD_parameters(w, &saved_parameters);
        throw;
    }
    Restore_ABCD_parameters(w, &saved_parameters);
}


class ToyMCProfileLikelihoodTestStat : public ABCDProfileLikelihoodTestStat {
public:
    int failures = 0;

    ToyMCProfileLikelihoodTestStat(RooAbsPdf& pdf, RooWorkspace& w) : ABCDProfileLikelihoodTestStat(pdf, w) {}

    double Evaluate(RooAbsData& data, RooArgSet& paramsOfInterest) override {
        double value = ABCDProfileLikelihoodTestStat::Evaluate(data, paramsOfInterest);
        if (!std::isfinite(value) || value < 0.0) failures++;
        return value;
    }
};

void Get_ToyCLs(RooWorkspace* w, RooStats::ModelConfig* sbModel, RooAbsData& data, double mu, int ntoys, double* cls_, double* cls_error_, int* fit_failures_, int* cls_status_) {
    *cls_ = NAN;
    *cls_error_ = NAN;
    *fit_failures_ = 0;
    *cls_status_ = 0;
    int background_fit_status, signal_background_fit_status;
    int background_covariance_quality, signal_background_covariance_quality;
    double background_fitted_mu, signal_background_fitted_mu;
    double background_mu_error, signal_background_mu_error;
    double background_fit_edm, signal_background_fit_edm;
    RooArgSet background_fitted_parameters;
    RooArgSet signal_background_fitted_parameters;
    RooRealVar* poi = w->var("mu");
    w->loadSnapshot("ToyMC_start");
    poi->setVal(0.0);
    poi->setConstant(true);
    Fit_Toy(w, sbModel, data, false, &background_fit_status, &background_covariance_quality, &background_fitted_mu, &background_mu_error, &background_fit_edm, &background_fitted_parameters);
    w->loadSnapshot("ToyMC_start");
    poi->setVal(mu);
    poi->setConstant(true);
    Fit_Toy(w, sbModel, data, false, &signal_background_fit_status, &signal_background_covariance_quality, &signal_background_fitted_mu, &signal_background_mu_error, &signal_background_fit_edm, &signal_background_fitted_parameters);
    if (background_fit_status != 0 || signal_background_fit_status != 0) {
        *cls_status_ = 1;
        return;
    }
    // use fitted nuisance values for toy generation
    std::unique_ptr<RooArgSet> bNuis(sbModel->GetNuisanceParameters()->snapshot());
    std::unique_ptr<RooArgSet> sbNuis(sbModel->GetNuisanceParameters()->snapshot());
    bNuis->assignValueOnly(background_fitted_parameters);
    sbNuis->assignValueOnly(signal_background_fitted_parameters);
    w->loadSnapshot("ToyMC_start");
    std::unique_ptr<RooStats::ModelConfig> bModel((RooStats::ModelConfig*)sbModel->Clone("BonlyModel"));
    poi->setVal(0.0);
    bModel->SetSnapshot(*poi);
    poi->setVal(mu);
    sbModel->SetSnapshot(*poi);
    ToyMCProfileLikelihoodTestStat plr(*sbModel->GetPdf(), *w);
    plr.SetOneSided(true);
    plr.SetMinimizer("Minuit2");
    plr.SetStrategy(1);
    plr.SetLOffset(true);
    plr.SetTolerance(0.001);
    plr.SetPrintLevel(-1);
    if (sbModel->GetGlobalObservables()) plr.SetGlobalObservables(*sbModel->GetGlobalObservables());
    RooStats::FrequentistCalculator FreqCalc(data, *bModel, *sbModel);
    FreqCalc.SetConditionalMLEsAlt(bNuis.get());
    FreqCalc.SetConditionalMLEsNull(sbNuis.get());
    RooStats::ToyMCSampler* toymcs = (RooStats::ToyMCSampler*)FreqCalc.GetTestStatSampler();
    toymcs->SetTestStatistic(&plr);
    toymcs->SetGenerateBinned(true);
    FreqCalc.SetToys(ntoys, ntoys);
    RooStats::HypoTestInverter inverter(FreqCalc);
    inverter.SetConfidenceLevel(ConfidenceLevel);
    inverter.UseCLs(true);
    inverter.SetVerbose(false);
    inverter.SetFixedScan(1, mu, mu);
    std::unique_ptr<RooStats::HypoTestInverterResult> result(inverter.GetInterval());
    *fit_failures_ = plr.failures;
    if (!result || result->ArraySize() != 1) *cls_status_ = 2;
    else {
        *cls_ = result->CLs(0);
        *cls_error_ = result->CLsError(0);
        if (!std::isfinite(*cls_) || *cls_ < 0.0 || !std::isfinite(*cls_error_) || *cls_error_ < 0.0) *cls_status_ = 2;
        // reject failed fits in the sampling distribution
        if (*fit_failures_ != 0) *cls_status_ = 3;
    }
    return;
}

void Get_ToyLimit(RooWorkspace* w, RooStats::ModelConfig* model, RooAbsData& data, double mu_fitted, double scan_step, int cls_toys, TTree* scan_, double* scan_mu_, double* scan_cls_, double* scan_cls_error_, int* scan_fit_failures_, int* scan_status_, double* upper_limit_, double* upper_limit_low_, double* upper_limit_high_, double* upper_limit_error_, int* limit_status_, int* inner_failures_) {
    // status: 0 success, 1 fit/generation failure, 2 invalid CLs,
    // 3 failed inner fit, 4 no crossing, 5 scan did not converge
    *limit_status_ = 5;
    *inner_failures_ = 0;
    *upper_limit_ = NAN;
    *upper_limit_low_ = NAN;
    *upper_limit_high_ = NAN;
    *upper_limit_error_ = NAN;
    double low_mu = mu_fitted;
    double low_cls = 1.0;
    double low_cls_error = 0.0;
    double high_mu = 0.0;
    double high_cls = 1.0;
    double high_cls_error = 0.0;
    double maximum = w->var("mu")->getMax();
    double next_mu = std::min(maximum, mu_fitted + scan_step);

    // find two points around CLs = 0.1
    for (int i = 0; i < 64; i++) {
        *scan_mu_ = next_mu;
        Get_ToyCLs(w, model, data, *scan_mu_, cls_toys, scan_cls_, scan_cls_error_, scan_fit_failures_, scan_status_);
        scan_->Fill();
        *inner_failures_ += *scan_fit_failures_;
        if (*scan_status_ != 0) {
            if (*scan_status_ == 3) *limit_status_ = 3;
            else *limit_status_ = 2;
            return;
        }
        if (*scan_cls_ <= 1.0 - ConfidenceLevel) {
            high_mu = *scan_mu_;
            high_cls = *scan_cls_;
            high_cls_error = *scan_cls_error_;
            *limit_status_ = 0;
            break;
        }
        low_mu = *scan_mu_;
        low_cls = *scan_cls_;
        low_cls_error = *scan_cls_error_;
        if (next_mu >= maximum) {
            *limit_status_ = 4;
            return;
        }
        next_mu = std::min(maximum, mu_fitted + 2.0 * (next_mu - mu_fitted));
    }
    if (*limit_status_ != 0) return;

    // narrow the interval and interpolate the crossing
    for (int i = 0; i < 64; i++) {
        if (high_mu - low_mu <= MuAbsTolerance + MuRelTolerance * high_mu) break;
        *scan_mu_ = 0.5 * (low_mu + high_mu);
        Get_ToyCLs(w, model, data, *scan_mu_, cls_toys, scan_cls_, scan_cls_error_, scan_fit_failures_, scan_status_);
        scan_->Fill();
        *inner_failures_ += *scan_fit_failures_;
        if (*scan_status_ != 0) {
            if (*scan_status_ == 3) *limit_status_ = 3;
            else *limit_status_ = 2;
            return;
        }
        if (*scan_cls_ > 1.0 - ConfidenceLevel) {
            low_mu = *scan_mu_;
            low_cls = *scan_cls_;
            low_cls_error = *scan_cls_error_;
        }
        else {
            high_mu = *scan_mu_;
            high_cls = *scan_cls_;
            high_cls_error = *scan_cls_error_;
        }
    }
    if (high_mu - low_mu > MuAbsTolerance + MuRelTolerance * high_mu) {
        *limit_status_ = 5;
        return;
    }
    *upper_limit_low_ = low_mu;
    *upper_limit_high_ = high_mu;
    double fraction = (low_cls - (1.0 - ConfidenceLevel)) / (low_cls - high_cls);
    *upper_limit_ = low_mu + fraction * (high_mu - low_mu);
    *upper_limit_error_ = (high_mu - low_mu) * std::hypot((1.0 - fraction) * low_cls_error, fraction * high_cls_error) / (low_cls - high_cls);
}

unsigned int Get_ToySeed(const std::string& workspace, unsigned int seed, int mu_index, int toy_index) {
    std::uint32_t hash = 2166136261u;
    for (unsigned char c : workspace) hash = (hash ^ c) * 16777619u;
    // keep seeds independent of the job splitting
    return (unsigned int)(((std::uint64_t)hash + seed + mu_index * 10000ULL + toy_index) % 4294967295ULL + 1ULL);
}

void Check_MC_histogram(const TH1* histogram, const RooAbsBinning& binning) {
    if (!histogram || histogram->GetDimension() != 1 || histogram->GetNbinsX() != 8) throw std::runtime_error("expected an eight-bin MC histogram");
    for (int i = 0; i < 8; i++) {
        double value = histogram->GetBinContent(i + 1);
        if (!std::isfinite(value) || value < 0.0) throw std::runtime_error(std::string("negative or nonfinite MC expectation in ") + histogram->GetName());
        if (std::abs(histogram->GetXaxis()->GetBinLowEdge(i + 1) - binning.binLow(i)) > 1e-9 || std::abs(histogram->GetXaxis()->GetBinUpEdge(i + 1) - binning.binHigh(i)) > 1e-9) throw std::runtime_error("MC histogram binning does not match the workspace");
    }
}

std::unique_ptr<RooDataSet> Generate_MC_toy(RooWorkspace* w, RooStats::ModelConfig* model, const TH1* background, const TH1* signal, double mu, double* counts) {
    RooRealVar* observable = w->var("obs_x_Belle_II");
    RooCategory* channel = w->cat("channelCat");
    channel->setLabel("Belle_II");
    RooRealVar weight("toy_weight", "toy_weight", 1.0);
    RooArgSet row(*model->GetObservables());
    row.add(weight);
    std::unique_ptr<RooDataSet> data(new RooDataSet("toyData", "toyData", row, RooFit::WeightVar(weight)));
    for (int i = 0; i < 8; i++) {
        // generate each bin from its MC expectation
        double expected = background->GetBinContent(i + 1) + mu * signal->GetBinContent(i + 1);
        if (!std::isfinite(expected) || expected < 0.0) throw std::runtime_error("invalid injected MC expectation");
        if (expected == 0.0) counts[i] = 0.0;
        else counts[i] = RooRandom::randomGenerator()->PoissonD(expected);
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
    double injection_step = std::stod(argv[10]);
    double mu_max = 10.0 * injection_step;
    double mu_injected = std::stod(argv[4]);
    if (!std::isfinite(injection_step) || injection_step <= 0.0 || !std::isfinite(mu_max) || !std::isfinite(mu_injected) || mu_injected < 0.0 || mu_injected > mu_max) {
        printf("[ERROR] invalid injected mu or step\n");
        return 1;
    }
    int mu_index = (int)std::lround(mu_injected / injection_step);
    int first_index = std::stoi(argv[5]);
    int n_toys = std::stoi(argv[6]);
    int cls_toys = std::stoi(argv[7]);
    double scan_step = std::stod(argv[8]);
    unsigned long long seed_value = std::stoull(argv[9]);
    if (!std::isfinite(mu_injected) || mu_index < 0 || mu_index > 10 || std::abs(mu_injected - mu_index * injection_step) > 1e-8 || first_index < 0 || n_toys < 1 || first_index > 10000 - n_toys || cls_toys < 1 || !std::isfinite(scan_step) || scan_step <= 0.0 || seed_value > 4294967295ULL) {
        printf("[ERROR] invalid toy configuration\n");
        return 1;
    }
    ROOT::Math::MinimizerOptions::SetDefaultMinimizer("Minuit2", "Minimize"); // default: Minuit Migrad
    ROOT::Math::MinimizerOptions::SetDefaultStrategy(1); // default 1
    ROOT::Math::MinimizerOptions::SetDefaultTolerance(0.001);
    RooStats::UseNLLOffset(true); // default off
    RooMsgService::instance().setGlobalKillBelow(RooFit::WARNING);

    std::unique_ptr<TFile> input(TFile::Open((std::string(argv[1]) + "/" + argv[2]).c_str()));
    if (!input || input->IsZombie()) {
        printf("[ERROR] cannot open workspace file\n");
        return 1;
    }
    RooWorkspace* w = dynamic_cast<RooWorkspace*>(input->Get("combined"));
    if (!w) {
        printf("[ERROR] missing combined workspace\n");
        return 1;
    }
    RooStats::ModelConfig* model = dynamic_cast<RooStats::ModelConfig*>(w->obj("ModelConfig"));
    if (!model || !w->var("mu") || !w->var("obs_x_Belle_II") || !w->cat("channelCat")) {
        printf("[ERROR] incomplete ModelConfig\n");
        return 1;
    }
    RooRealVar* poi = w->var("mu");
    if (poi->getMin() != 0.0 || !std::isfinite(poi->getMax()) || poi->getMax() < mu_max) {
        printf("[ERROR] expected a nonnegative mu with finite maximum covering the injection range\n");
        return 1;
    }
    // The saved workspace uses two ABCD regions.
    for (int i = 1; i <= 2; i++) {
        for (const std::string& name : { "ABCD_T_AB", "ABCD_T_CD", "ABCD_p" }) {
            if (!w->var((name + "_region" + std::to_string(i)).c_str())) {
                printf("[ERROR] rebuild the ABCD workspace before running ToyMC\n");
                return 1;
            }
        }
    }

    // read MC

    // read the MC histograms for this workspace
    std::string histogram_name = argv[2];
    if (histogram_name != "workspace.root" && (histogram_name.find("workspace_") != 0 || histogram_name.size() < 15 || histogram_name.substr(histogram_name.size() - 5) != ".root")) {
        printf("[ERROR] expected workspace.root or workspace_<parameters>.root\n");
        return 1;
    }
    histogram_name.replace(0, 9, "histogram_output");
    std::string histogram_path = std::string(argv[1]) + "/" + histogram_name;
    std::unique_ptr<TFile> histograms(TFile::Open(histogram_path.c_str()));
    if (!histograms || histograms->IsZombie()) {
        printf("[ERROR] cannot open MC histogram file: %s\n", histogram_path.c_str());
        return 1;
    }
    TH1* background = dynamic_cast<TH1*>(histograms->Get("bkg_MC_th1d"));
    TH1* signal = dynamic_cast<TH1*>(histograms->Get("signal_MC_th1d"));
    Check_MC_histogram(background, w->var("obs_x_Belle_II")->getBinning());
    Check_MC_histogram(signal, w->var("obs_x_Belle_II")->getBinning());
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
        seed = Get_ToySeed(argv[2], (unsigned int)seed_value, mu_index, toy_index);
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
            std::unique_ptr<RooDataSet> data = Generate_MC_toy(w, model, background, signal, mu_injected, counts);
            // save toy auxiliary observations and reset the starting mu
            poi->setVal(1.0);
            w->saveSnapshot("ToyMC_start", w->allVars());
            // fit
            RooArgSet fitted_parameters;
            Fit_Toy(w, model, *data, true, &fit_status, &covQual, &mu_fitted, &mu_error, &edm, &fitted_parameters);
            at_boundary = (mu_fitted <= poi->getMin() + 1e-6 || mu_fitted >= poi->getMax() - 1e-6);
            // upper limit
            if (fit_status == 0) {
                Get_ToyLimit(w, model, *data, mu_fitted, scan_step, cls_toys, &scan, &scan_mu, &scan_cls, &scan_cls_error, &scan_fit_failures, &scan_status, &mu_up, &mu_up_low, &mu_up_high, &mu_up_error, &ul_status, &inner_failures);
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
