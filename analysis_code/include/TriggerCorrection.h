#ifndef TRIGGERCORRECTION_H
#define TRIGGERCORRECTION_H

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "Loader.h"

inline void DefineTriggerCategory(Loader& loader_) {
    std::string CDC_pass = "(0.5 < ifNANgiveX__boL1PSNM__boffy__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bofyo__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bostt__bc__cm__mi1__bc)";
    std::string ECL_pass = "(0.5 < ifNANgiveX__boL1PSNM__bohie__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml6__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml7__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml8__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml9__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml10__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml12__bc__cm__mi1__bc)";

    // 0: neither, 1: CDC only, 2: ECL only, 3: both
    loader_.DefineNewVariable(("(" + CDC_pass + ") + 2 * (" + ECL_pass + ")").c_str(), "trigger_category");
}

inline bool CalculateTriggerRatios(const std::vector<double>& yields_, const std::vector<double>& variances_, double* r_CDC_, double* r_ECL_, double* variance_CDC_, double* variance_ECL_, double* covariance_CDC_ECL_) {
    // MC 00, 01, 10, 11, data 01, 10, 11
    *r_CDC_ = 1.0;
    *r_ECL_ = 1.0;
    *variance_CDC_ = 0.0;
    *variance_ECL_ = 0.0;
    *covariance_CDC_ECL_ = 0.0;
    std::vector<double> derivative_CDC(7, 0.0);
    std::vector<double> derivative_ECL(7, 0.0);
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
    derivative_CDC.at(2) = *r_CDC_ / total_E_MC;
    derivative_CDC.at(3) = -*r_CDC_ * (1.0 - eff_CDC_MC) / yields_.at(3);
    derivative_CDC.at(5) = -eff_CDC_data / (total_E_data * eff_CDC_MC);
    derivative_CDC.at(6) = (1.0 - eff_CDC_data) / (total_E_data * eff_CDC_MC);
    derivative_ECL.at(1) = *r_ECL_ / total_C_MC;
    derivative_ECL.at(3) = -*r_ECL_ * (1.0 - eff_ECL_MC) / yields_.at(3);
    derivative_ECL.at(4) = -eff_ECL_data / (total_C_data * eff_ECL_MC);
    derivative_ECL.at(6) = (1.0 - eff_ECL_data) / (total_C_data * eff_ECL_MC);
    for (int i = 0; i < 7; i++) {
        *variance_CDC_ += std::pow(derivative_CDC.at(i), 2) * variances_.at(i);
        *variance_ECL_ += std::pow(derivative_ECL.at(i), 2) * variances_.at(i);
        *covariance_CDC_ECL_ += derivative_CDC.at(i) * derivative_ECL.at(i) * variances_.at(i);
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

inline EventWeight GetTriggerWeight(const std::string& filename_, std::vector<std::string> variables_, bool ALP_, std::mt19937* rng_ = nullptr) {
    if (variables_.size() != 2 || variables_.at(0) == variables_.at(1)) throw std::runtime_error("[GetTriggerWeight] Two different trigger variables are required");
    if (ALP_) variables_.push_back("extraInfo__boALP_distance__bc");

    std::vector<std::string> names = { "sample", "trigger_category" };
    names.insert(names.end(), variables_.begin(), variables_.end());
    std::vector<std::string> columns = { "weight", "valid_weight", "r_CDC", "r_ECL", "variance_CDC", "variance_ECL", "covariance_CDC_ECL" };
    int first_range = columns.size();
    for (const auto& name : names) {
        columns.push_back(name + "_min");
        columns.push_back(name + "_max");
    }
    auto values = ReadCSVDoubleColumns(filename_, columns);
    std::vector<WeightBin> bins;
    std::map<std::vector<double>, std::pair<double, double>> ratios;
    std::normal_distribution<double> gaussian(0.0, 1.0);

    for (int i = 0; i < values.at(0).size(); i++) {
        WeightBin bin;
        bin.weight = values.at(0).at(i);
        std::vector<double> key;
        for (int axis = 0; axis < names.size(); axis++) {
            int j = first_range + 2 * axis;
            double low = values.at(j).at(i);
            double high = values.at(j + 1).at(i);
            if (!std::isfinite(low) || !std::isfinite(high) || low >= high) throw std::runtime_error("[GetTriggerWeight] Invalid bin in " + filename_);
            bin.ranges.push_back({ low, high });
            if (names.at(axis) == "trigger_category") continue; // same fluctuation for CDC only, ECL only and both
            key.push_back(low);
            key.push_back(high);
        }

        // Keep the uncorrected OR selection for invalid bins.
        if (rng_ != nullptr && values.at(1).at(i) == 1.0) {
            if (ratios.find(key) == ratios.end()) {
                double variance_CDC = values.at(4).at(i);
                double variance_ECL = values.at(5).at(i);
                double covariance = values.at(6).at(i);
                if (!std::isfinite(variance_CDC) || !std::isfinite(variance_ECL) || !std::isfinite(covariance) ||
                    variance_CDC < 0.0 || variance_ECL < 0.0 || covariance * covariance > variance_CDC * variance_ECL * (1.0 + 1e-12)) {
                    throw std::runtime_error("[GetTriggerWeight] Invalid trigger covariance in " + filename_);
                }

                // Fluctuate the two ratios together, including the common N11 uncertainty.
                double sigma_CDC = std::sqrt(variance_CDC);
                double common = sigma_CDC > 0.0 ? covariance / sigma_CDC : 0.0;
                double z1 = gaussian(*rng_);
                double z2 = gaussian(*rng_);
                double r_CDC = values.at(2).at(i) + sigma_CDC * z1;
                double r_ECL = values.at(3).at(i) + common * z1 + std::sqrt(std::max(0.0, variance_ECL - common * common)) * z2;
                ratios[key] = { r_CDC, r_ECL };
            }
            int category = std::lround((bin.ranges.at(1).min + bin.ranges.at(1).max) / 2.0);
            bin.weight = GetTriggerCategoryWeight(category, ratios.at(key).first, ratios.at(key).second);
        }
        if (!std::isfinite(bin.weight)) throw std::runtime_error("[GetTriggerWeight] Invalid trigger weight in " + filename_);
        bins.push_back(bin);
    }
    if (bins.empty()) throw std::runtime_error("[GetTriggerWeight] Empty trigger table " + filename_);
    return EventWeight(names, bins, true);
}

inline void AddTriggerWeight(Loader& loader_, const std::string& weight_name_ = "trigger_weight") {
    DefineTriggerCategory(loader_);
    const auto& names = EventWeights::GetWeight(weight_name_)->GetVarNames();
    std::vector<std::pair<std::string, std::string>> variables = { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"} };
    for (int i = 2; i < names.size(); i++) variables.push_back({ names.at(i), names.at(i) });
    loader_.AddWeight(weight_name_.c_str(), variables);
}

#endif
