#include <stdio.h>
#include <string>
#include <vector>
#include <map>
#include <format>
#include <filesystem>

#include "TH1D.h"
#include "TH2D.h"
#include "TFile.h"
#include "TCanvas.h"
#include "TROOT.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"
#include "TriggerCorrection.h"

std::vector<std::vector<double>> trigger_bin_min;
std::vector<std::vector<double>> trigger_bin_max;

double FindTriggerBin(std::vector<double> variables_) {
    for (int bin = 0; bin < trigger_bin_min.size(); bin++) {
        bool inside = true;
        for (int axis = 0; axis < trigger_bin_min.at(bin).size(); axis++) {
            if (!std::isfinite(variables_.at(axis)) || variables_.at(axis) < trigger_bin_min.at(bin).at(axis) || variables_.at(axis) >= trigger_bin_max.at(bin).at(axis)) {
                inside = false;
                break;
            }
        }
        if (inside) return bin + 1;
    }
    return 0;
}

double GetTriggerCategory(std::vector<double> variables_) {
    return variables_.back();
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path (signal MC before trigger selection)
    * argv[2]: trigger weight path (CSV)
    * argv[3]: trigger variables (separated by colon)
    * argv[4]: output path
    * argv[5]: M_deltaE path
    * argv[6]: mass
    * argv[7]: lifetime
    * argv[8]: A constant
    * argv[9]: B constant
    */

    if (argc != 10) {
        printf("9 arguments are required.\n");
        return 1;
    }
    gROOT->SetBatch(true);

    if (!std::filesystem::is_directory(argv[1]) || !std::filesystem::is_regular_file(argv[2]) || !std::filesystem::is_regular_file(argv[5])) {
        printf("Signal before trigger selection, trigger CSV and resolution file are required.\n");
        return 1;
    }

    std::vector<std::string> trigger_variables = split(argv[3], ':');
    if (trigger_variables.size() != 2 || trigger_variables.at(0).empty() || trigger_variables.at(1).empty() || trigger_variables.at(0) == trigger_variables.at(1)) {
        printf("Two different trigger variables are required.\n");
        return 1;
    }
    trigger_variables.push_back("extraInfo__boALP_distance__bc");

    // read one row per kinematic bin, using the CDC-only category
    std::vector<std::string> columns = { "r_CDC", "r_ECL", "variance_CDC", "variance_ECL", "covariance_CDC_ECL", "valid_weight", "weight_1ineff", "trigger_category_min", "sample_min", "sample_max" };
    for (int i = 0; i < trigger_variables.size(); i++) {
        columns.push_back(trigger_variables.at(i) + "_min");
        columns.push_back(trigger_variables.at(i) + "_max");
    }
    std::vector<std::vector<double>> table = ReadCSVDoubleColumns(argv[2], columns);
    std::map<std::string, std::vector<double>> trigger_columns;
    for (int i = 0; i < columns.size(); i++) {
        trigger_columns[columns.at(i)] = table.at(i);
    }

    std::vector<double> trigger_ratio_CDC;
    std::vector<double> trigger_ratio_ECL;
    std::vector<double> trigger_variance_CDC;
    std::vector<double> trigger_variance_ECL;
    std::vector<double> trigger_covariance_CDC_ECL;
    std::vector<double> trigger_valid_weight;
    std::vector<double> trigger_ratio_1ineff;
    for (int row = 0; row < trigger_columns.at("r_CDC").size(); row++) {
        if (trigger_columns.at("trigger_category_min").at(row) != 0.5) continue;
        if (!(trigger_columns.at("sample_min").at(row) <= 4.0 && 4.0 < trigger_columns.at("sample_max").at(row))) continue;
        trigger_ratio_CDC.push_back(trigger_columns.at("r_CDC").at(row));
        trigger_ratio_ECL.push_back(trigger_columns.at("r_ECL").at(row));
        trigger_variance_CDC.push_back(trigger_columns.at("variance_CDC").at(row));
        trigger_variance_ECL.push_back(trigger_columns.at("variance_ECL").at(row));
        trigger_covariance_CDC_ECL.push_back(trigger_columns.at("covariance_CDC_ECL").at(row));
        trigger_valid_weight.push_back(trigger_columns.at("valid_weight").at(row));
        trigger_ratio_1ineff.push_back(trigger_columns.at("weight_1ineff").at(row));
        std::vector<double> bin_min;
        std::vector<double> bin_max;
        for (int i = 0; i < trigger_variables.size(); i++) {
            bin_min.push_back(trigger_columns.at(trigger_variables.at(i) + "_min").at(row));
            bin_max.push_back(trigger_columns.at(trigger_variables.at(i) + "_max").at(row));
        }
        trigger_bin_min.push_back(bin_min);
        trigger_bin_max.push_back(bin_max);
    }
    int number_bins = static_cast<int>(trigger_bin_min.size());
    if (number_bins == 0) {
        printf("No MC16rd trigger correction bins.\n");
        return 1;
    }
    TH2D signal_categories("signal_categories", ";trigger bin (0: unmeasured);trigger category", number_bins + 1, -0.5, number_bins + 0.5, 4, -0.5, 3.5);
    signal_categories.Sumw2();

    double deltaE_peak;
    double deltaE_left_sigma;
    double deltaE_right_sigma;
    double M_peak;
    double M_left_sigma;
    double M_right_sigma;
    double theta;
    ReadResolution(argv[5], &deltaE_peak, &deltaE_left_sigma, &deltaE_right_sigma, &M_peak, &M_left_sigma, &M_right_sigma, &theta);
    std::string cut_region = GetBCSCut(deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma);

    double mass = std::stod(argv[6]);
    double life = std::stod(argv[7]);
    int A = std::stoi(argv[8]);
    int B = std::stoi(argv[9]);

    double M_left_cut_value = 0;
    double M_right_cut_value = 0;
    if ((0 < life) && (life < 0.7)) {
        M_left_cut_value = 0.025;
        M_right_cut_value = 0.025;
    }
    else if ((0.7 <= life) && (life < 7)) {
        M_left_cut_value = 0.03;
        M_right_cut_value = 0.03;
    }
    else if ((7 <= life) && (life < 70)) {
        M_left_cut_value = 0.035;
        M_right_cut_value = 0.035;

    }
    else if (70 <= life) {
        M_left_cut_value = 0.075;
        M_right_cut_value = 0.075;

    }
    std::string cut_m_alpha = "(" + std::to_string(mass - M_left_cut_value) + " < extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc < " + std::to_string(mass + M_right_cut_value) + ")";

    std::string sample_name = "alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_";
    std::string output_name = "TriggerSyst_SIGNAL_" + std::format("{:g}", mass) + "_" + std::format("{:g}", life) + "_" + std::to_string(A) + "_" + std::to_string(B);

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("muonID_01_ALP", muonID_01_ALP);
    EventWeights::Register("muonID_01_ALP_fromPion", muonID_01_ALP_fromPion);
    EventWeights::Register("muonID_05_ALP", muonID_05_ALP);
    EventWeights::Register("muonID_05_ALP_fromPion", muonID_05_ALP_fromPion);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);
    EventWeights::Register("pionID_09_ALP", pionID_09_ALP);
    EventWeights::Register("pionID_09_ALP_fromKaon", pionID_09_ALP_fromKaon);

    Loader loader_signal("tau_lfv");
    loader_signal.Load(argv[1], sample_name.c_str(), "signal");
    loader_signal.Cut("(3.5 < MySampleType) && (MySampleType < 4.5)");
    loader_signal.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_signal.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "first_muon_index"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_signal.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "first_muon_index"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_signal.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "second_muon_index"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_signal.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "second_muon_index"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_signal.AddWeight("muonID_01_ALP", { {"sample", "MySampleType"}, {"index", "third_muon_index"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_signal.AddWeight("muonID_01_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "third_muon_index"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_signal.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_signal.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_signal.Cut(cut_region.c_str());
    loader_signal.Cut(cut_m_alpha.c_str());
    loader_signal.RandomBCS();
    loader_signal.IsBCSValid();
    loader_signal.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    DefineTriggerCategory(loader_signal);
    std::vector<std::string> variables = trigger_variables;
    variables.push_back("trigger_category");
    loader_signal.FillCustomizedTH2D(&signal_categories, variables, FindTriggerBin, GetTriggerCategory);
    loader_signal.end();

    // get efficiencies with the signal category fractions
    double total = signal_categories.Integral(1, number_bins + 1, 1, 4);
    double passed = 0.0;
    double corrected = 0.0;
    double corrected_1ineff = 0.0;
    double invalid_yield = 0.0;
    int invalid_entries = 0;
    for (int bin = 0; bin <= number_bins; bin++) {
        double ratio_CDC = 1.0;
        double ratio_ECL = 1.0;
        double ratio_1ineff = 1.0;
        bool valid = false;
        if (bin > 0) {
            ratio_CDC = trigger_ratio_CDC.at(bin - 1);
            ratio_ECL = trigger_ratio_ECL.at(bin - 1);
            ratio_1ineff = trigger_ratio_1ineff.at(bin - 1);
            valid = trigger_valid_weight.at(bin - 1) > 0.5;
        }
        for (int category = 0; category < 4; category++) {
            double yield = signal_categories.GetBinContent(bin + 1, category + 1);
            if (!valid) {
                invalid_yield += yield;
                if (signal_categories.GetBinError(bin + 1, category + 1) > 0.0) invalid_entries++;
            }
            double weight = GetTriggerCategoryWeight(category, ratio_CDC, ratio_ECL);
            corrected += yield * weight;
            if (category > 0) {
                passed += yield;
                corrected_1ineff += yield * ratio_1ineff;
            }
        }
    }

    if (!(total > 0.0) || !std::isfinite(total)) {
        printf("No finite positive offline signal yield.\n");
        return 1;
    }
    double efficiency_absolute = passed / total;
    double efficiency_corrected = corrected / total;
    double efficiency_corrected_1ineff = corrected_1ineff / total;
    double variance_absolute = 0.0;
    double variance_signal = 0.0;
    double variance_correction = 0.0;

    FILE* fp_bins = fopen((std::string(argv[4]) + "/" + output_name + "_bins.csv").c_str(), "w");
    if (fp_bins == nullptr) {
        printf("Cannot open signal bin output file.\n");
        return 1;
    }
    fprintf(fp_bins, "bin,N00,N01,N10,N11,eff_MC_absolute,eff_corrected,eff_corrected_1ineff,eff_syst_err,valid_weight");
    for (int bin = 0; bin <= number_bins; bin++) {
        double ratio_CDC = 1.0;
        double ratio_ECL = 1.0;
        double ratio_1ineff = 1.0;
        double variance_CDC = 0.0;
        double variance_ECL = 0.0;
        double covariance = 0.0;
        int valid_weight = 0;
        if (bin > 0) {
            ratio_CDC = trigger_ratio_CDC.at(bin - 1);
            ratio_ECL = trigger_ratio_ECL.at(bin - 1);
            variance_CDC = trigger_variance_CDC.at(bin - 1);
            variance_ECL = trigger_variance_ECL.at(bin - 1);
            covariance = trigger_covariance_CDC_ECL.at(bin - 1);
            if (trigger_valid_weight.at(bin - 1) > 0.5) valid_weight = 1;
            ratio_1ineff = trigger_ratio_1ineff.at(bin - 1);
        }
        double n00 = signal_categories.GetBinContent(bin + 1, 1);
        double n01 = signal_categories.GetBinContent(bin + 1, 2);
        double n10 = signal_categories.GetBinContent(bin + 1, 3);
        double n11 = signal_categories.GetBinContent(bin + 1, 4);
        double derivative_CDC = (n01 + n11 * (1.0 - ratio_ECL)) / total;
        double derivative_ECL = (n10 + n11 * (1.0 - ratio_CDC)) / total;
        // all signal events in a bin share the same measured ratios
        variance_correction += derivative_CDC * derivative_CDC * variance_CDC + derivative_ECL * derivative_ECL * variance_ECL + 2.0 * derivative_CDC * derivative_ECL * covariance;
        for (int category = 0; category < 4; category++) {
            double variance = std::pow(signal_categories.GetBinError(bin + 1, category + 1), 2);
            double pass = 0.0;
            if (category > 0) pass = 1.0;
            double weight = GetTriggerCategoryWeight(category, ratio_CDC, ratio_ECL);
            variance_absolute += std::pow((pass - efficiency_absolute) / total, 2) * variance;
            variance_signal += std::pow((weight - efficiency_corrected) / total, 2) * variance;
        }
        double bin_total = n00 + n01 + n10 + n11;
        double bin_absolute = -1.0;
        double bin_corrected = -1.0;
        double bin_old = -1.0;
        double bin_syst = 0.0;
        if (bin_total > 0.0) {
            bin_absolute = (n01 + n10 + n11) / bin_total;
            bin_corrected = (n01 * ratio_CDC + n10 * ratio_ECL + n11 * GetTriggerCategoryWeight(3, ratio_CDC, ratio_ECL)) / bin_total;
            bin_old = bin_absolute * ratio_1ineff;
            bin_syst = std::fabs(bin_corrected - bin_absolute);
        }
        fprintf(fp_bins, "\n%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%d", bin, n00, n01, n10, n11, bin_absolute, bin_corrected, bin_old, bin_syst, valid_weight);
    }
    fclose(fp_bins);
    if (variance_correction < 0.0) variance_correction = 0.0;

    // systematic is the absolute change from the signal MC efficiency
    double efficiency_syst_err = std::fabs(efficiency_corrected - efficiency_absolute);
    double relative_syst_err = 0.0;
    int valid_weight = 0;
    int valid_method = 0;
    if (invalid_entries == 0) valid_weight = 1;
    if (efficiency_corrected != 0.0) {
        relative_syst_err = efficiency_syst_err / std::fabs(efficiency_corrected);
        valid_method = valid_weight;
    }
    FILE* fp = fopen((std::string(argv[4]) + "/" + output_name + ".csv").c_str(), "w");
    if (fp == nullptr) {
        printf("Cannot open signal efficiency output file.\n");
        return 1;
    }
    fprintf(fp, "N_offline,N_passed,N_corrected,eff_MC_absolute,eff_MC_stat_err,eff_corrected,eff_signal_stat_err,eff_correction_stat_err,eff_stat_err,eff_syst_err,relative_syst_err,eff_corrected_1ineff,invalid_yield,valid_weight,valid_method");
    fprintf(fp, "\n%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%d,%d\n", total, passed, corrected, efficiency_absolute, std::sqrt(variance_absolute), efficiency_corrected, std::sqrt(variance_signal), std::sqrt(variance_correction), std::sqrt(variance_signal + variance_correction), efficiency_syst_err, relative_syst_err, efficiency_corrected_1ineff, invalid_yield, valid_weight, valid_method);
    fclose(fp);

    TH1D efficiencies("efficiencies", ";method;trigger efficiency", 3, 0.5, 3.5);
    efficiencies.GetXaxis()->SetBinLabel(1, "MC absolute");
    efficiencies.GetXaxis()->SetBinLabel(2, "Category corrected");
    efficiencies.GetXaxis()->SetBinLabel(3, "1-ineff corrected");
    efficiencies.SetBinContent(1, efficiency_absolute);
    efficiencies.SetBinError(1, std::sqrt(variance_absolute));
    efficiencies.SetBinContent(2, efficiency_corrected);
    efficiencies.SetBinError(2, std::sqrt(variance_signal + variance_correction));
    efficiencies.SetBinContent(3, efficiency_corrected_1ineff);
    TFile file((std::string(argv[4]) + "/" + output_name + ".root").c_str(), "RECREATE");
    if (file.IsZombie()) return 1;
    signal_categories.Write();
    efficiencies.Write();
    file.Close();
    TCanvas canvas("canvas", "", 900, 700);
    efficiencies.SetStats(false);
    efficiencies.Draw("HIST");
    canvas.SaveAs((std::string(argv[4]) + "/" + output_name + ".png").c_str());
    printf("Trigger efficiency: absolute = %.8g, corrected = %.8g, systematic = %.8g, 1-ineff corrected = %.8g\n", efficiency_absolute, efficiency_corrected, efficiency_syst_err, efficiency_corrected_1ineff);
    if (invalid_entries > 0) {
        printf("Signal events occupy unmeasured trigger bins. See invalid_yield and validity flags.\n");
        return 1;
    }

    return 0;
}
