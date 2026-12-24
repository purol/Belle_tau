#include <iostream>
#include <string>
#include <cmath>
#include <cstdio>
#include <memory>
#include <cstdint>

#include <TFile.h>
#include <TTree.h>
#include <TString.h>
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

# define CLsCut 0.10

void Fit_Toy(RooWorkspace* w, RooStats::ModelConfig* model, RooAbsData& data, int* fit_status_, int* covariance_quality_, double* fitted_mu_, double* fitted_mu_error_, double* fit_edm_) {
    RooArgSet saved_parameters;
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
    Restore_ABCD_parameters(w, &saved_parameters);
}


void Get_ToyCLs(RooWorkspace* w, RooStats::ModelConfig* sbModel, RooAbsData& data, double mu, int ntoys,
    int toy_index, TFile* output_, double* cls_, double* cls_error_) {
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

    // save the full result before reading CLs
    output_->cd();
    if (result) result->Write(Form("result_mu_%d_0", toy_index));

    *cls_ = NAN;
    *cls_error_ = NAN;
    if (result && result->ArraySize() > 0) {
        *cls_ = result->GetYValue(0);
        *cls_error_ = result->GetYError(0);
    }
    delete result;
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
        // generate each bin from its expectation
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
    * argv[8]: random seed
    * argv[9]: injected mu step
    * argv[10]: background expectation (MC or ABCD)
    */

    if (argc != 11) {
        printf("10 arguments are required.\n");
        return 1;
    }

    double mu_injected = std::stod(argv[4]);
    int first_index = std::stoi(argv[5]);
    int n_toys = std::stoi(argv[6]);
    int cls_toys = std::stoi(argv[7]);
    unsigned int base_seed = std::stoul(argv[8]);
    double injection_step = std::stod(argv[9]);
    std::string bkg_type = argv[10];
    if (bkg_type != "MC" && bkg_type != "ABCD") return 1;
    if (injection_step <= 0.0 || cls_toys < 1) return 1;
    int mu_index = (int)std::lround(mu_injected / injection_step);

    // reserve 10000 seeds per injected mu
    if (first_index < 0 || n_toys < 1 || first_index > 10000 - n_toys) return 1;

    ROOT::Math::MinimizerOptions::SetDefaultMinimizer("Minuit2", "Minimize"); // default: Minuit Migrad
    ROOT::Math::MinimizerOptions::SetDefaultStrategy(1); // default 1
    ROOT::Math::MinimizerOptions::SetDefaultTolerance(0.001);
    RooStats::UseNLLOffset(true); // default off
    RooMsgService::instance().setGlobalKillBelow(RooFit::WARNING);

    // get workspace
    TFile input((std::string(argv[1]) + "/" + argv[2]).c_str());
    RooWorkspace* w = (RooWorkspace*)input.Get("combined");
    if (!w) return 1;

    RooStats::ModelConfig* model = (RooStats::ModelConfig*)w->obj("ModelConfig");
    RooRealVar* poi = w->var("mu");
    RooRealVar* observable = w->var("obs_x_Belle_II");
    if (!model || !poi || !w->cat("channelCat")) return 1;
    if (!observable || observable->getBinning().numBins() != 8) return 1;

    // read MC histograms
    std::string histogram_name = argv[2];
    histogram_name.replace(0, 9, "histogram_output");
    std::string histogram_path = std::string(argv[1]) + "/" + histogram_name;
    TFile histograms(histogram_path.c_str());
    TH1* background = (TH1*)histograms.Get("bkg_MC_th1d");
    TH1* signal = (TH1*)histograms.Get("signal_MC_th1d");
    if (!background || !signal) return 1;
    if (background->GetNbinsX() != 8 || signal->GetNbinsX() != 8) return 1;

    // get background expectation
    double bkg_expected[8];
    for (int i = 0; i < 8; i++) bkg_expected[i] = background->GetBinContent(i + 1);

    // assume ABCD independence
    if (bkg_type == "ABCD") {
        for (int i = 1; i <= 2; i++) {
            double N_B = bkg_expected[4 * (i - 1) + 1];
            double N_C = bkg_expected[4 * (i - 1) + 2];
            double N_D = bkg_expected[4 * (i - 1) + 3];
            if (N_D <= 0.0) return 1;
            bkg_expected[4 * (i - 1)] = N_B * N_C / N_D;
        }
    }

    double expected[8];
    for (int i = 0; i < 8; i++) {
        expected[i] = bkg_expected[i] + mu_injected * signal->GetBinContent(i + 1);
        if (expected[i] < 0.0 || !std::isfinite(expected[i])) return 1;
    }

    poi->setVal(1.0);
    poi->setConstant(false);
    // save the nominal starting values
    w->saveSnapshot("ToyMC_nominal", w->allVars());

    // define output
    std::string filename = std::string(argv[3]) + "/ToyMC_" + argv[4] + "_" + argv[5] + ".root";
    TFile output(filename.c_str(), "RECREATE");
    if (output.IsZombie()) return 1;

    int toy_index, fit_status, covQual, cls_status, covered, at_boundary;
    unsigned int seed;
    double mu_fitted, mu_error, edm, cls, cls_error, seconds;
    double counts[8];
    TTree tree("toys", "Toy MC fit and coverage results");
    tree.Branch("mu_injected", &mu_injected);
    tree.Branch("toy_index", &toy_index);
    tree.Branch("seed", &seed);
    tree.Branch("mu_fitted", &mu_fitted);
    tree.Branch("mu_error", &mu_error);
    tree.Branch("fit_status", &fit_status);
    tree.Branch("covQual", &covQual);
    tree.Branch("edm", &edm);
    tree.Branch("at_boundary", &at_boundary);
    tree.Branch("cls", &cls);
    tree.Branch("cls_error", &cls_error);
    // status: 0 success, 1 fit failure, 2 invalid CLs
    tree.Branch("cls_status", &cls_status);
    tree.Branch("covered", &covered);
    tree.Branch("seconds", &seconds);
    tree.Branch("counts", counts, "counts[8]/D");

    // run toys
    for (toy_index = first_index; toy_index < first_index + n_toys; toy_index++) {
        TStopwatch sw;
        sw.Start();
        mu_fitted = mu_error = edm = cls = cls_error = NAN;
        fit_status = covQual = covered = at_boundary = -1;
        cls_status = 1;
        seed = Get_ToySeed(argv[2], base_seed, mu_index, toy_index);
        RooRandom::randomGenerator()->SetSeed(seed);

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

        // test the injected mu
        if (fit_status == 0) {
            Get_ToyCLs(w, model, *data, mu_injected, cls_toys, toy_index, &output, &cls, &cls_error);
            if (std::isfinite(cls) && cls >= 0.0) {
                cls_status = 0;
                covered = cls >= CLsCut;
            }
            else cls_status = 2;
        }

        // save result
        sw.Stop();
        seconds = sw.RealTime();
        output.cd();
        tree.Fill();
        tree.AutoSave("SaveSelf");
        printf("injected mu: %lf, toy: %d, fitted mu: %lf, CLs: %lf, fit status: %d, CLs status: %d, covered: %d, consumed time: %lf (s)\n", mu_injected, toy_index, mu_fitted, cls, fit_status, cls_status, covered, seconds);
        fflush(stdout);
    }
    output.cd();
    tree.Write("", TObject::kOverwrite);
    output.Flush();
    if (output.TestBit(TFile::kWriteError)) return 1;

    printf("Successfully completed ToyMC.\n");
    return 0;
}
