#ifndef ABCD_FIT_H
#define ABCD_FIT_H

#include <string>
#include <vector>
#include <cmath>
#include <stdexcept>
#include <memory>

#include <RooWorkspace.h>
#include <RooAbsData.h>
#include <RooArgList.h>
#include <RooRealVar.h>
#include <RooAbsBinning.h>
#include <RooAbsCategory.h>
#include <RooFitResult.h>
#include <RooMinimizer.h>
#include <RooStats/ModelConfig.h>
#include <RooStats/ProfileLikelihoodTestStat.h>
#include <Math/Minimizer.h>

inline void Restore_ABCD_parameters(RooWorkspace* w_, const RooArgSet* saved_parameters_) {
    // restore values, fixed flags and errors after the fit
    RooArgList saved_parameters(*saved_parameters_);
    for (int i = saved_parameters.getSize() - 1; i >= 0; i--) {
        const RooRealVar* saved_parameter = (const RooRealVar*)saved_parameters.at(i);
        RooRealVar* parameter = w_->var(saved_parameter->GetName());
        parameter->setVal(saved_parameter->getVal());
        parameter->setConstant(saved_parameter->isConstant());
        if (saved_parameter->hasError()) parameter->setError(saved_parameter->getError());
        else parameter->removeError();
        if (saved_parameter->hasAsymError()) parameter->setAsymError(saved_parameter->getAsymErrorLo(), saved_parameter->getAsymErrorHi());
        else parameter->removeAsymError();
    }
}

inline void Set_ABCD_boundaries(RooWorkspace* w, RooAbsData& data, RooArgSet* saved_parameters_) {
    double counts[8] = { 0.0 };
    const RooAbsBinning& binning = w->var("obs_x_Belle_II")->getBinning();
    // get observed counts in each bin
    for (int j = 0; j < data.numEntries(); j++) {
        const RooArgSet* row = data.get(j);
        const RooRealVar* observable = dynamic_cast<const RooRealVar*>(row->find("obs_x_Belle_II"));
        const RooAbsCategory* channel = dynamic_cast<const RooAbsCategory*>(row->find("channelCat"));
        if (observable == nullptr || (channel != nullptr && std::string(channel->getCurrentLabel()) != "Belle_II")) {
            throw std::runtime_error("[ABCD fit] unexpected observable or channel in the dataset");
        }
        double value = observable->getVal();
        double weight = data.weight();
        if (!std::isfinite(value) || value < binning.lowBound() || value > binning.highBound() || !std::isfinite(weight) || weight < 0.0) {
            throw std::runtime_error("[ABCD fit] invalid bin coordinate or negative/nonfinite event count");
        }
        int bin = binning.binNumber(value);
        if (bin < 0 || bin >= 8) throw std::runtime_error("[ABCD fit] invalid bin index");
        counts[bin] += weight;
        if (!std::isfinite(counts[bin])) throw std::runtime_error("[ABCD fit] nonfinite event count");
    }

    for (int i = 1; i <= 2; i++) {
        std::string suffix = "_region" + std::to_string(i);
        RooRealVar* T_AB = w->var(("ABCD_T_AB" + suffix).c_str());
        RooRealVar* T_CD = w->var(("ABCD_T_CD" + suffix).c_str());
        RooRealVar* p = w->var(("ABCD_p" + suffix).c_str());
        if (!T_AB || !T_CD || !p) throw std::runtime_error("[ABCD fit] rebuild the workspace with T_AB, T_CD and p before running CLs");
        // keep externally fixed regions
        if (T_AB->isConstant() || T_CD->isConstant() || p->isConstant()) continue;
        double nA = counts[4 * (i - 1)];
        double nB = counts[4 * (i - 1) + 1];
        double nC = counts[4 * (i - 1) + 2];
        double nD = counts[4 * (i - 1) + 3];

        // fix empty pairs at zero background
        if (nA == 0.0 && nB == 0.0) {
            saved_parameters_->addClone(*T_AB);
            T_AB->setVal(0.0);
            T_AB->setConstant(true);
        }
        if (nC == 0.0 && nD == 0.0) {
            saved_parameters_->addClone(*T_CD);
            T_CD->setVal(0.0);
            T_CD->setConstant(true);
        }
        if (nA == 0.0 && nB == 0.0 && nC == 0.0 && nD == 0.0) {
            saved_parameters_->addClone(*p);
            p->setVal(0.5);
            p->setConstant(true);
        }
        else if (nA == 0.0 && nC == 0.0) {
            saved_parameters_->addClone(*p);
            p->setVal(0.0);
            p->setConstant(true);
        }
        else if (nB == 0.0 && nD == 0.0) {
            saved_parameters_->addClone(*p);
            p->setVal(1.0);
            p->setConstant(true);
        }
    }
}

class ABCDProfileLikelihoodTestStat : public RooStats::ProfileLikelihoodTestStat {
private:
    RooWorkspace* w;

public:
    ABCDProfileLikelihoodTestStat(RooAbsPdf& pdf_, RooWorkspace& w_) : RooStats::ProfileLikelihoodTestStat(pdf_), w(&w_) {
        RooRealVar* observable = w->var("obs_x_Belle_II");
        if (observable == nullptr || observable->getBinning().numBins() != 8) {
            throw std::runtime_error("[ABCD fit] expected the eight-bin Belle_II model");
        }
        // create a new NLL for each dataset
        RooStats::ProfileLikelihoodTestStat::SetAlwaysReuseNLL(false);
        SetReuseNLL(false);
    }

    double Evaluate(RooAbsData& data, RooArgSet& paramsOfInterest) override {
        RooArgSet saved_parameters;
        double test_statistic;
        try {
            Set_ABCD_boundaries(w, data, &saved_parameters);
            // use the same boundaries for both fits
            test_statistic = RooStats::ProfileLikelihoodTestStat::Evaluate(data, paramsOfInterest);
        }
        catch (...) {
            Restore_ABCD_parameters(w, &saved_parameters);
            throw;
        }
        Restore_ABCD_parameters(w, &saved_parameters);
        return test_statistic;
    }
};

void Fit_ABCD(RooWorkspace* w, RooStats::ModelConfig* model, RooAbsData& data, int* fit_status_, int* covariance_quality_, double* fitted_mu_, double* fitted_mu_error_, double* fit_edm_, double* fitted_mu_upper_error_ = nullptr) {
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

    // get MINOS error
    if (fitted_mu_upper_error_ != nullptr) {
        *fitted_mu_upper_error_ = NAN;

        if (*fit_status_ == 0) {
            ROOT::Math::Minimizer* minimizer = minim.fitter()->GetMinimizer();
            int mu_index = minimizer->VariableIndex("mu");
            double error_low, error_high;
            bool success = minimizer->GetMinosError(mu_index, error_low, error_high, 2);
            if (success && minimizer->MinosStatus() == 0) *fitted_mu_upper_error_ = error_high;

            // restore best fit parameters
            allParams->assignValueOnly(fitres->floatParsFinal());
        }
    }

    // restore ABCD parameters
    Restore_ABCD_parameters(w, &saved_parameters);
}

#endif
