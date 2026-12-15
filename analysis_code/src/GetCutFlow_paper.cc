#include <stdio.h>
#include <string>
#include <vector>
#include <cmath>

#include "TH1D.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

double BDT_cut_1;
double BDT_cut_2;
double sideband_BDT_cut_1;
double sideband_BDT_cut_2;

double deltaE_peak_g;
double deltaE_left_sigma_g;
double deltaE_right_sigma_g;
double M_peak_g;
double M_left_sigma_g;
double M_right_sigma_g;

double GetM_deltaE(std::vector<double> variables_) {
    double M = variables_.at(0);
    double deltaE = variables_.at(1);

    if ((M_peak_g - 20 * M_left_sigma_g < M) && (M < M_peak_g + 20 * M_right_sigma_g) &&
        (deltaE_peak_g - 15 * deltaE_left_sigma_g < deltaE) && (deltaE < deltaE_peak_g + 5 * deltaE_right_sigma_g)) return 1.0;
    else return NAN;
}

double mapping_function(std::vector<double> variables_) {
    return mapping_function_ABCD(variables_, BDT_cut_1, BDT_cut_2, deltaE_peak_g, deltaE_left_sigma_g, deltaE_right_sigma_g, M_peak_g, M_left_sigma_g, M_right_sigma_g, sizeM, 0.0, 0.0, sideband_BDT_cut_1, sideband_BDT_cut_2, false);
}

void GetCutFlow(const char* input_path_1_, const char* input_path_2_, std::vector<std::string> sample_list_, TH1D* hist_M_deltaE_, TH1D* hist_ABCD_) {
    std::string cut_region = GetBCSCut(deltaE_peak_g, deltaE_left_sigma_g, deltaE_right_sigma_g, M_peak_g, M_left_sigma_g, M_right_sigma_g);

    Loader loader("tau_lfv");
    for (int i = 0; i < sample_list_.size(); i++) loader.Load((input_path_1_ + std::string("/") + sample_list_.at(i) + std::string("/") + std::string(input_path_2_)).c_str(), "root", sample_list_.at(i).c_str());
    loader.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader.Cut(cut_region.c_str());
    loader.RandomBCS();
    loader.IsBCSValid();

    // Use the same candidate for the M and deltaE selection and the ABCD regions.
    loader.FillCustomizedTH1D(hist_M_deltaE_, { "M", "deltaE" }, GetM_deltaE);
    loader.FillCustomizedTH1D(hist_ABCD_, { "M", "deltaE", "BDT_output_1", "BDT_output_2" }, mapping_function);
    loader.end();
}

void PrintCutFlow(const char* selection_, double signal_, double bkg_) {
    printf("========== %s ==========\n", selection_);
    printf("Signal yield: %.12g\n", signal_);
    printf("Signal efficiency (%%): %.12g\n", 100.0 * signal_ / Nevt_SIGNAL);
    printf("Expected background: %.12g\n", bkg_);
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path 1
    * argv[2]: input path 2
    * argv[3]: signal list (separated by colon)
    * argv[4]: background list (separated by colon)
    */

    if (argc != 5) {
        printf("Usage: %s input_path_1 input_path_2 signal_list background_list\n", argv[0]);
        return 1;
    }

    std::vector<std::string> signal_list = split(argv[3], ':');
    std::vector<std::string> background_list = split(argv[4], ':');

    double theta;
    ReadResolution((std::string(argv[1]) + "/M_deltaE_result.txt").c_str(), &deltaE_peak_g, &deltaE_left_sigma_g, &deltaE_right_sigma_g, &M_peak_g, &M_left_sigma_g, &M_right_sigma_g, &theta);
    ReadFOM((std::string(argv[1]) + "/GridSearch_one/FOM.log").c_str(), &BDT_cut_1);
    ReadFOM((std::string(argv[1]) + "/GridSearch_two/FOM.log").c_str(), &BDT_cut_2);
    ReadABCDBoundary((std::string(argv[1]) + "/ABCD_boundary.txt").c_str(), { BDT_cut_1, BDT_cut_2 }, &sideband_BDT_cut_1, &sideband_BDT_cut_2);

    EventWeights::Register("MC_weight", MC_weight);

    // signal MC
    TH1D hist_signal_M_deltaE("hist_signal_M_deltaE", "", 1, 0.5, 1.5);
    TH1D hist_signal_ABCD("hist_signal_ABCD", "", 8, 0.5, 8.5);
    hist_signal_M_deltaE.SetDirectory(nullptr);
    hist_signal_ABCD.SetDirectory(nullptr);
    GetCutFlow(argv[1], argv[2], signal_list, &hist_signal_M_deltaE, &hist_signal_ABCD);

    // background MC
    TH1D hist_bkg_M_deltaE("hist_bkg_M_deltaE", "", 1, 0.5, 1.5);
    TH1D hist_bkg_ABCD("hist_bkg_ABCD", "", 8, 0.5, 8.5);
    hist_bkg_M_deltaE.SetDirectory(nullptr);
    hist_bkg_ABCD.SetDirectory(nullptr);
    GetCutFlow(argv[1], argv[2], background_list, &hist_bkg_M_deltaE, &hist_bkg_ABCD);

    PrintCutFlow("M_deltaE", hist_signal_M_deltaE.GetBinContent(1), hist_bkg_M_deltaE.GetBinContent(1));
    PrintCutFlow("A1", hist_signal_ABCD.GetBinContent(1), hist_bkg_ABCD.GetBinContent(1));
    PrintCutFlow("A2", hist_signal_ABCD.GetBinContent(5), hist_bkg_ABCD.GetBinContent(5));

    return 0;
}
