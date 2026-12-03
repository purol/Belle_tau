#include <stdio.h>
#include <string>
#include <vector>
#include <format>

#include "TH1D.h"

#include "Loader.h"
#include "TriggerCorrection.h"
#include "BackgroundCorrection.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

double BDT_cut_1 = 0.0;
double BDT_cut_2 = 0.0;
double deltaE_peak = 0.0;
double deltaE_left_sigma = 0.0;
double deltaE_right_sigma = 0.0;
double M_peak = 0.0;
double M_left_sigma = 0.0;
double M_right_sigma = 0.0;
double M_size = 0.0;
double validation_BDT_cut_1 = 0.0;
double validation_BDT_cut_2 = 0.0;
double sideband_BDT_cut_1 = 0.0;
double sideband_BDT_cut_2 = 0.0;

double mapping_nominal(std::vector<double> variables_) {
    return mapping_function_ABCD(variables_, BDT_cut_1, BDT_cut_2, deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma, M_size, validation_BDT_cut_1, validation_BDT_cut_2, sideband_BDT_cut_1, sideband_BDT_cut_2, false);
}

double mapping_before_BDT(std::vector<double> variables_) {
    // count events before the BDT cut in A and B
    variables_.at(2) = 2.0;
    variables_.at(3) = 2.0;
    return mapping_function_ABCD(variables_, BDT_cut_1, BDT_cut_2, deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma, M_size, validation_BDT_cut_1, validation_BDT_cut_2, sideband_BDT_cut_1, sideband_BDT_cut_2, false);
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input1 path1 (nominal signal MC)
    * argv[2]: input1 path2 (nominal signal MC)
    * argv[3]: input2 path1 (control sample)
    * argv[4]: input2 path2 (control sample)
    * argv[5]: output path
    * argv[6]: nominal signal sample
    * argv[7]: control MC list (separated by colon)
    * argv[8]: control data list (separated by colon)
    * argv[9]: weight path
    * argv[10]: trigger weight path (CSV)
    * argv[11]: trigger variables (separated by colon)
    * argv[12]: mass
    * argv[13]: lifetime
    * argv[14]: A constant
    * argv[15]: B constant
    * argv[16]: background weight path (CSV)
    */

    if (argc != 17) {
        printf("16 arguments are required.\n");
        return 1;
    }

    std::string nominal_path = argv[1];
    std::string control_path = argv[3];
    std::vector<std::string> MC_list = split(argv[7], ':');
    std::vector<std::string> data_list = split(argv[8], ':');

    double mass = std::stod(argv[12]);
    double life = std::stod(argv[13]);
    int A = std::stoi(argv[14]);
    int B = std::stoi(argv[15]);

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

    // get nominal BDT cuts and signal region
    ReadFOM((nominal_path + "/GridSearch_one/FOM_" + std::format("{:g}", mass) + "_" + std::format("{:g}", life) + "_" + std::to_string(A) + "_" + std::to_string(B) + ".log").c_str(), &BDT_cut_1);
    ReadFOM((nominal_path + "/GridSearch_two/FOM_" + std::format("{:g}", mass) + "_" + std::format("{:g}", life) + "_" + std::to_string(A) + "_" + std::to_string(B) + ".log").c_str(), &BDT_cut_2);
    ReadABCDBoundary((nominal_path + "/ABCD_boundary_" + std::format("{:g}", mass) + "_" + std::format("{:g}", life) + "_" + std::to_string(A) + "_" + std::to_string(B) + ".txt").c_str(), { BDT_cut_1, BDT_cut_2 }, &sideband_BDT_cut_1, &sideband_BDT_cut_2);
    double theta;

    ReadResolution((nominal_path + "/alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_M_deltaE_result.txt").c_str(), &deltaE_peak, &deltaE_left_sigma, &deltaE_right_sigma, &M_peak, &M_left_sigma, &M_right_sigma, &theta);
    M_size = sizeM;
    std::string cut_region = GetBCSCut(deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma);

    std::string strMass = std::format("{:g}", mass);
    std::string strLife = std::format("{:g}", life);
    std::string strA;
    std::string strB;
    if (A >= 0) strA = std::to_string(A);
    else strA = "m" + std::to_string(std::abs(A));
    if (B >= 0) strB = std::to_string(B);
    else strB = "m" + std::to_string(std::abs(B));

    std::vector<std::string> BDT_names;
    BDT_names.push_back("BDT_output_1_" + strMass + "_" + strLife + "_" + strA + "_" + strB);
    BDT_names.push_back("BDT_output_2_" + strMass + "_" + strLife + "_" + strA + "_" + strB);

    // get trigger correction
    std::vector<std::string> trigger_variables = split(argv[11], ':');
    if (trigger_variables.size() != 2 || trigger_variables.at(0).empty() || trigger_variables.at(1).empty() || trigger_variables.at(0) == trigger_variables.at(1)) {
        printf("Two different trigger variables are required.\n");
        return 1;
    }
    trigger_variables.push_back("extraInfo__boALP_distance__bc");
    EventWeight trigger_weight(
        argv[10],
        { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"}, {trigger_variables.at(2), trigger_variables.at(2) + "_min", trigger_variables.at(2) + "_max"} },
        "weight",
        true
    );
    EventWeights::Register("trigger_weight", trigger_weight);

    // get background correction
    EventWeight background_weight(argv[16], { {"background_category", "background_category_min", "background_category_max"} }, "weight", true);
    EventWeights::Register("background_weight", background_weight);

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("muonID_01_ALP", muonID_01_ALP);
    EventWeights::Register("muonID_01_ALP_fromPion", muonID_01_ALP_fromPion);
    EventWeights::Register("muonID_05_ALP", muonID_05_ALP);
    EventWeights::Register("muonID_05_ALP_fromPion", muonID_05_ALP_fromPion);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);
    EventWeights::Register("pionID_09_ALP", pionID_09_ALP);
    EventWeights::Register("pionID_09_ALP_fromKaon", pionID_09_ALP_fromKaon);

    // signal MC
    TH1D before_BDT("before_BDT", ";bin index;", 8, 0.5, 8.5);
    TH1D after_BDT("after_BDT", ";bin index;", 8, 0.5, 8.5);
    Loader loader_signal("tau_lfv");
    loader_signal.Load((nominal_path + "/" + argv[6] + "/" + argv[2]).c_str(), ("alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_").c_str(), argv[6]);
    loader_signal.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_signal);
    loader_signal.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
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
    loader_signal.FillCustomizedTH1D(&before_BDT, { "M", "deltaE", BDT_names.at(0), BDT_names.at(1) }, mapping_before_BDT);
    loader_signal.FillCustomizedTH1D(&after_BDT, { "M", "deltaE", BDT_names.at(0), BDT_names.at(1) }, mapping_nominal);
    loader_signal.end();

    // include BDT = 1 in the last bin
    double BDT_bins[101];
    for (int i = 0; i < 100; i++) BDT_bins[i] = i / 100.0;
    BDT_bins[100] = std::nextafter(1.0, 2.0);

    // get control efficiencies
    std::vector<std::string> regions = { "one", "two" };
    std::vector<double> nominal_high = { BDT_cut_1, BDT_cut_2 };
    std::vector<double> nominal_low = { sideband_BDT_cut_1, sideband_BDT_cut_2 };
    double control_BDT_cut_high[2], control_BDT_cut_low[2];
    double target_efficiency_high[2], target_efficiency_low[2];
    double control_efficiency_MC_high[2], control_efficiency_MC_low[2];
    double control_efficiency_data_high[2], control_efficiency_data_low[2];
    double efficiency_ratio_high[2], efficiency_ratio_low[2];
    double efficiency_ratio_error_high[2], efficiency_ratio_error_low[2];
    for (int i = 0; i < 2; i++) {
        std::string weight_name = "weight_" + regions.at(i) + "_2D_CTRL_" + std::string(argv[12]) + "_" + std::string(argv[13]) + "_" + std::string(argv[14]) + "_" + std::string(argv[15]);
        std::string weight_path = std::string(argv[9]) + "/" + weight_name;
        FILE* fp = fopen((weight_path + "_info.txt").c_str(), "r");
        if (fp == nullptr) {
            printf("Cannot open %s_info.txt\n", weight_path.c_str());
            return 1;
        }
        double original_D, minimum_D;
        char first[1024], second[1024];
        if (fscanf(fp, "%lf %lf %1023s %1023s", &original_D, &minimum_D, first, second) != 4) {
            printf("Cannot read %s_info.txt\n", weight_path.c_str());
            fclose(fp);
            return 1;
        }
        fclose(fp);
        std::string var1(first), var2(second);

        EventWeight CTRL_weight(weight_path + ".csv", { {var1, var1 + "_min", var1 + "_max"}, {var2, var2 + "_min", var2 + "_max"} }, "weight", true);
        EventWeights::Register(weight_name, CTRL_weight);

        TH1D FBDT_MC("FBDT_MC", ";BDT output;arbitrary unit", 100, BDT_bins);
        TH1D FBDT_data("FBDT_data", ";BDT output;arbitrary unit", 100, BDT_bins);

        // control MC
        Loader loader_MC("tau_lfv");
        for (int j = 0; j < MC_list.size(); j++) loader_MC.Load((control_path + "/" + MC_list.at(j) + "/" + argv[4]).c_str(), "root", MC_list.at(j).c_str());
        loader_MC.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
        DefineTriggerCategory(loader_MC);
        loader_MC.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
        loader_MC.DefineNewVariable("2", "bachelor_pion_index");
        loader_MC.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
        loader_MC.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
        loader_MC.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
        loader_MC.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
        DefineBackgroundCategory(loader_MC, "CTRL_ALP");
        loader_MC.AddWeight("background_weight", { {"background_category", "background_category"} });
        loader_MC.AddWeight(weight_name.c_str(), { {var1, var1}, {var2, var2} });
        loader_MC.FillTH1D(&FBDT_MC, BDT_names.at(i));
        loader_MC.end();

        // control data
        Loader loader_data("tau_lfv");
        for (int j = 0; j < data_list.size(); j++) loader_data.Load((control_path + "/" + data_list.at(j) + "/" + argv[4]).c_str(), "root", data_list.at(j).c_str());
        loader_data.AddWeight(weight_name.c_str(), { {var1, var1}, {var2, var2} });
        loader_data.FillTH1D(&FBDT_data, BDT_names.at(i));
        loader_data.end();

        // high and low BDT efficiencies use the same pre-BDT denominator
        const int bin_A = 4 * i + 1;
        int upper_bin = FBDT_MC.GetNbinsX() + 1;
        CalculateFBDTEfficiency(&FBDT_MC, &FBDT_data, before_BDT.Integral(bin_A, bin_A + 1), after_BDT.Integral(bin_A, bin_A + 1), &upper_bin, &control_BDT_cut_high[i], &target_efficiency_high[i], &control_efficiency_MC_high[i], &control_efficiency_data_high[i], &efficiency_ratio_high[i], &efficiency_ratio_error_high[i]);
        CalculateFBDTEfficiency(&FBDT_MC, &FBDT_data, before_BDT.Integral(bin_A, bin_A + 1), after_BDT.Integral(bin_A + 2, bin_A + 3), &upper_bin, &control_BDT_cut_low[i], &target_efficiency_low[i], &control_efficiency_MC_low[i], &control_efficiency_data_low[i], &efficiency_ratio_low[i], &efficiency_ratio_error_low[i]);
    }

    // print result
    std::string output_filename = std::string(argv[5]) + "/FBDTSyst_" + std::format("{:g}", mass) + "_" + std::format("{:g}", life) + "_" + std::to_string(A) + "_" + std::to_string(B) + ".csv";
    FILE* fp = fopen(output_filename.c_str(), "w");
    if (fp == nullptr) {
        printf("Cannot open %s\n", output_filename.c_str());
        return 1;
    }
    fprintf(fp, "region,bdt_range,nominal_low_cut,nominal_high_cut,control_low_cut,control_high_cut,target_eff,control_eff_MC,control_eff_data,data_over_MC,stat_err,abs_syst,valid\n");
    for (int i = 0; i < 2; i++) {
        bool valid_high = std::isfinite(efficiency_ratio_high[i]) && std::isfinite(efficiency_ratio_error_high[i]);
        fprintf(fp, "%d,high,%.17g,%.17g,%.17g,%.17g", i + 1, nominal_low.at(i), nominal_high.at(i), control_BDT_cut_low[i], control_BDT_cut_high[i]);
        fprintf(fp, ",%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%d\n", target_efficiency_high[i], control_efficiency_MC_high[i], control_efficiency_data_high[i], efficiency_ratio_high[i], efficiency_ratio_error_high[i], std::fabs(efficiency_ratio_high[i] - 1.0), valid_high);
        bool valid_low = std::isfinite(efficiency_ratio_low[i]) && std::isfinite(efficiency_ratio_error_low[i]);
        fprintf(fp, "%d,low,%.17g,%.17g,%.17g,%.17g", i + 1, nominal_low.at(i), nominal_high.at(i), control_BDT_cut_low[i], control_BDT_cut_high[i]);
        fprintf(fp, ",%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%d\n", target_efficiency_low[i], control_efficiency_MC_low[i], control_efficiency_data_low[i], efficiency_ratio_low[i], efficiency_ratio_error_low[i], std::fabs(efficiency_ratio_low[i] - 1.0), valid_low);
    }

    fclose(fp);

    return 0;
}
