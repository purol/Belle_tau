#ifndef QQBARSCALE_H
#define QQBARSCALE_H

#include <stdio.h>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>

#include "TH1D.h"
#include "Fit/Fitter.h"
#include "Math/Functor.h"

inline std::string GetQQbarSelection() {
    // select UUBAR, DDBAR, SSBAR and CCBAR MC
    return "(0.5 < MySampleType) && (2.5 < MyEventType) && (MyEventType < 6.5)";
}

static const TH1D* qqbar_fit_data = nullptr;
static const TH1D* qqbar_fit_nonqq = nullptr;
static const TH1D* qqbar_fit_qq = nullptr;

inline double QQbarScaleChi2(const double* fit_parameters_) {
    double data_MC_constant = fit_parameters_[0];
    double qqbar_scale = fit_parameters_[1];
    if (data_MC_constant <= 0.0 || qqbar_scale < 0.0) return 1.0e30;
    double chi2 = 0.0;
    for (int bin = 1; bin <= qqbar_fit_data->GetNbinsX(); bin++) {
        double data = qqbar_fit_data->GetBinContent(bin);
        double nonqq = qqbar_fit_nonqq->GetBinContent(bin);
        double qq = qqbar_fit_qq->GetBinContent(bin);
        double variance = std::pow(qqbar_fit_data->GetBinError(bin), 2) + std::pow(data_MC_constant, 2) * (std::pow(qqbar_fit_nonqq->GetBinError(bin), 2) + std::pow(qqbar_scale * qqbar_fit_qq->GetBinError(bin), 2));
        double residual = data - data_MC_constant * (nonqq + qqbar_scale * qq);
        if (variance == 0.0 && residual == 0.0) continue;
        if (!std::isfinite(variance) || variance <= 0.0) return 1.0e30;
        chi2 += residual * residual / variance;
    }
    if (!std::isfinite(chi2)) return 1.0e30;
    return chi2;
}

inline bool FitQQbarScale(const TH1D* data_, const TH1D* nonqq_, const TH1D* qq_, double* qqbar_scale_, double* data_MC_constant_, double* fit_chi2_, int* fit_ndf_, int* fit_bins_, int* fit_status_) {
    *qqbar_scale_ = NAN;
    *data_MC_constant_ = NAN;
    *fit_chi2_ = NAN;
    *fit_bins_ = 0;
    *fit_ndf_ = 0;
    *fit_status_ = -1;

    double nonqq_squared = 0.0, qq_squared = 0.0, nonqq_times_qq = 0.0;
    for (int bin = 1; bin <= data_->GetNbinsX(); bin++) {
        double data = data_->GetBinContent(bin);
        double nonqq = nonqq_->GetBinContent(bin);
        double qq = qq_->GetBinContent(bin);
        double data_error = data_->GetBinError(bin);
        double nonqq_error = nonqq_->GetBinError(bin);
        double qq_error = qq_->GetBinError(bin);
        for (double value : { data, nonqq, qq, data_error, nonqq_error, qq_error }) {
            if (!std::isfinite(value) || value < 0.0) return false;
        }
        // keep the original bins; skip only completely empty bins
        if (data == 0.0 && nonqq == 0.0 && qq == 0.0 && data_error == 0.0 && nonqq_error == 0.0 && qq_error == 0.0) continue;
        if (data_error == 0.0 && nonqq_error == 0.0 && qq_error == 0.0) return false;
        (*fit_bins_)++;
        nonqq_squared += nonqq * nonqq;
        qq_squared += qq * qq;
        nonqq_times_qq += nonqq * qq;
    }
    *fit_ndf_ = *fit_bins_ - 2;
    if (*fit_ndf_ <= 0 || data_->Integral() <= 0.0 || nonqq_->Integral() + qq_->Integral() <= 0.0) return false;
    // the two MC shapes must distinguish the scale from the normalization
    if (nonqq_squared * qq_squared - nonqq_times_qq * nonqq_times_qq <= 1.0e-10 * nonqq_squared * qq_squared) {
        printf("Cannot distinguish qqbar scale from normalization.\n");
        return false;
    }

    // fit data = data_MC_constant * (nonqq + qqbar_scale * qq)
    qqbar_fit_data = data_;
    qqbar_fit_nonqq = nonqq_;
    qqbar_fit_qq = qq_;
    ROOT::Math::Functor chi2(QQbarScaleChi2, 2);
    ROOT::Fit::Fitter fitter;
    double initial_parameters[2] = { data_->Integral() / (nonqq_->Integral() + qq_->Integral()), 1.0 };
    fitter.Config().SetParamsSettings(2, initial_parameters);
    fitter.Config().ParSettings(0).SetName("data_MC_constant");
    fitter.Config().ParSettings(0).SetLowerLimit(0.0);
    fitter.Config().ParSettings(1).SetName("qqbar_scale");
    fitter.Config().ParSettings(1).SetLowerLimit(0.0);
    fitter.Config().SetMinimizer("Minuit2", "Migrad");
    fitter.Config().MinimizerOptions().SetTolerance(1.0e-4);
    fitter.Config().SetMinosErrors(false);
    fitter.Config().SetParabErrors(false);
    bool fit_valid = fitter.FitFCN(chi2, nullptr, *fit_bins_, true);
    *fit_status_ = fitter.Result().Status();
    if (!fit_valid || !fitter.Result().IsValid() || *fit_status_ != 0) return false;

    // keep the fitted scale fixed; do not propagate the parameter errors
    *data_MC_constant_ = fitter.Result().Parameter(0);
    *qqbar_scale_ = fitter.Result().Parameter(1);
    *fit_chi2_ = fitter.Result().MinFcnValue();
    if (!std::isfinite(*data_MC_constant_) || *data_MC_constant_ <= 0.0 || !std::isfinite(*qqbar_scale_) || *qqbar_scale_ < 0.0 || !std::isfinite(*fit_chi2_) || *fit_chi2_ >= 1.0e30) return false;
    return true;
}


inline const char* QQbarScaleHeader() {
    return "region,weight_name,var1,var2,fit_min,fit_max,nbins,fit_bins,scale,constant,chi2,ndf,status,valid";
}

inline bool ReadQQbarScale(const std::string& path_, const std::string& weight_name_, const std::string& var1_, const std::string& var2_, double& scale_) {
    std::ifstream input(path_);
    std::string line;
    if (!std::getline(input, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != QQbarScaleHeader()) return false;
    bool found = false;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::stringstream stream(line);
        std::vector<std::string> fields;
        std::string field;
        while (std::getline(stream, field, ',')) fields.push_back(field);
        if (fields.size() != 14) return false;
        if (fields.at(1) != weight_name_) continue;
        if (found || fields.at(2) != var1_ || fields.at(3) != var2_ || fields.at(12) != "0" || fields.at(13) != "1") return false;
        try {
            size_t end = 0;
            scale_ = std::stod(fields.at(8), &end);
            if (end != fields.at(8).size() || !std::isfinite(scale_) || scale_ < 0.0) return false;
            const double constant = std::stod(fields.at(9), &end);
            if (end != fields.at(9).size() || !std::isfinite(constant) || constant <= 0.0) return false;
        }
        catch (...) {
            return false;
        }
        found = true;
    }
    return found;
}

#endif
