#ifndef TRIGGERCORRECTION_H
#define TRIGGERCORRECTION_H

#include <cmath>
#include <string>
#include <vector>

#include "Loader.h"

inline void DefineTriggerCategory(Loader& loader_) {
    std::string CDC_pass = "(0.5 < ifNANgiveX__boL1PSNM__boffy__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bofyo__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bostt__bc__cm__mi1__bc)";
    std::string ECL_pass = "(0.5 < ifNANgiveX__boL1PSNM__bohie__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml6__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml7__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml8__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml9__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml10__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml12__bc__cm__mi1__bc)";

    // 0: neither, 1: CDC only, 2: ECL only, 3: both
    loader_.DefineNewVariable(("(" + CDC_pass + ") + 2 * (" + ECL_pass + ")").c_str(), "trigger_category");
}

inline bool CalculateTriggerRatios(const std::vector<double>& yields_, const std::vector<double>& variances_, double* r_CDC_, double* r_ECL_, double* variance_CDC_, double* variance_ECL_, double* covariance_CDC_ECL_, std::vector<double>* derivative_CDC_, std::vector<double>* derivative_ECL_) {
    // MC 00, 01, 10, 11, data 01, 10, 11
    *r_CDC_ = 1.0;
    *r_ECL_ = 1.0;
    *variance_CDC_ = 0.0;
    *variance_ECL_ = 0.0;
    *covariance_CDC_ECL_ = 0.0;
    derivative_CDC_->assign(7, 0.0);
    derivative_ECL_->assign(7, 0.0);
    for (int i = 0; i < 7; i++) {
        if (!std::isfinite(yields_.at(i)) || yields_.at(i) < 0.0) return false;
        if (!std::isfinite(variances_.at(i)) || variances_.at(i) < 0.0) return false;
    }

    double total_E_MC = yields_.at(2) + yields_.at(3);
    double total_C_MC = yields_.at(1) + yields_.at(3);
    double total_E_data = yields_.at(5) + yields_.at(6);
    double total_C_data = yields_.at(4) + yields_.at(6);
    if (yields_.at(3) <= 0.0 || total_E_data <= 0.0 || total_C_data <= 0.0) return false;

    double eff_CDC_MC = yields_.at(3) / total_E_MC;
    double eff_ECL_MC = yields_.at(3) / total_C_MC;
    double eff_CDC_data = yields_.at(6) / total_E_data;
    double eff_ECL_data = yields_.at(6) / total_C_data;
    *r_CDC_ = eff_CDC_data / eff_CDC_MC;
    *r_ECL_ = eff_ECL_data / eff_ECL_MC;

    // derivatives include the common N11 in CDC and ECL
    derivative_CDC_->at(2) = *r_CDC_ / total_E_MC;
    derivative_CDC_->at(3) = -*r_CDC_ * (1.0 - eff_CDC_MC) / yields_.at(3);
    derivative_CDC_->at(5) = -eff_CDC_data / (total_E_data * eff_CDC_MC);
    derivative_CDC_->at(6) = (1.0 - eff_CDC_data) / (total_E_data * eff_CDC_MC);
    derivative_ECL_->at(1) = *r_ECL_ / total_C_MC;
    derivative_ECL_->at(3) = -*r_ECL_ * (1.0 - eff_ECL_MC) / yields_.at(3);
    derivative_ECL_->at(4) = -eff_ECL_data / (total_C_data * eff_ECL_MC);
    derivative_ECL_->at(6) = (1.0 - eff_ECL_data) / (total_C_data * eff_ECL_MC);
    for (int i = 0; i < 7; i++) {
        *variance_CDC_ += std::pow(derivative_CDC_->at(i), 2) * variances_.at(i);
        *variance_ECL_ += std::pow(derivative_ECL_->at(i), 2) * variances_.at(i);
        *covariance_CDC_ECL_ += derivative_CDC_->at(i) * derivative_ECL_->at(i) * variances_.at(i);
    }
    return std::isfinite(*r_CDC_) && std::isfinite(*r_ECL_) && std::isfinite(*variance_CDC_) && std::isfinite(*variance_ECL_) && std::isfinite(*covariance_CDC_ECL_);
}

inline double GetTriggerCategoryWeight(int category_, double r_CDC_, double r_ECL_) {
    double weight = 0.0;
    if (category_ == 3) weight = 1.0 - (1.0 - r_CDC_) * (1.0 - r_ECL_);
    else if (category_ == 1) weight = r_CDC_;
    else if (category_ == 2) weight = r_ECL_;
    return weight;
}

inline double GetTriggerCategoryVariance(int category_, double r_CDC_, double r_ECL_, double variance_CDC_, double variance_ECL_, double covariance_CDC_ECL_) {
    double variance = 0.0;
    if (category_ == 3) {
        variance = std::pow(1.0 - r_ECL_, 2) * variance_CDC_ + std::pow(1.0 - r_CDC_, 2) * variance_ECL_ + 2.0 * (1.0 - r_ECL_) * (1.0 - r_CDC_) * covariance_CDC_ECL_;
    }
    else if (category_ == 1) variance = variance_CDC_;
    else if (category_ == 2) variance = variance_ECL_;
    if (variance < 0.0) variance = 0.0;
    return variance;
}

#endif
