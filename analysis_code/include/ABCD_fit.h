#ifndef ABCD_FIT_H
#define ABCD_FIT_H

#include <string>
#include <vector>
#include <cmath>
#include <stdexcept>

#include <RooWorkspace.h>
#include <RooAbsData.h>
#include <RooArgList.h>
#include <RooRealVar.h>
#include <RooAbsBinning.h>
#include <RooAbsCategory.h>
#include <RooStats/ProfileLikelihoodTestStat.h>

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
        for (int i = 1; i <= 2; i++) {
            for (const std::string& name : { "ABCD_T_AB", "ABCD_T_CD", "ABCD_p" }) {
                if (w->var((name + "_region" + std::to_string(i)).c_str()) == nullptr) {
                    throw std::runtime_error("[ABCD fit] rebuild the workspace with T_AB, T_CD and p before running CLs");
                }
            }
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


#endif
