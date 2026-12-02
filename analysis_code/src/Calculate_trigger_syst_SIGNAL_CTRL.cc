#include <stdio.h>
#include <string>
#include <filesystem>

#include "TH1D.h"
#include "TFile.h"
#include "TCanvas.h"
#include "TROOT.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"
#include "TriggerCorrection.h"

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path (signal MC before trigger selection)
    * argv[2]: output path
    * argv[3]: M_deltaE path
    */

    if (argc != 4) {
        printf("3 arguments are required.\n");
        return 1;
    }
    gROOT->SetBatch(true);

    if (!std::filesystem::is_directory(argv[1]) || !std::filesystem::is_regular_file(argv[3])) {
        printf("Signal before trigger selection and resolution file are required.\n");
        return 1;
    }

    TH1D signal_categories("signal_categories", ";trigger category;weighted events", 4, -0.5, 3.5);
    signal_categories.Sumw2();

    double deltaE_peak;
    double deltaE_left_sigma;
    double deltaE_right_sigma;
    double M_peak;
    double M_left_sigma;
    double M_right_sigma;
    double theta;
    ReadResolution(argv[3], &deltaE_peak, &deltaE_left_sigma, &deltaE_right_sigma, &M_peak, &M_left_sigma, &M_right_sigma, &theta);
    std::string cut_region = GetBCSCut(deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma);
    std::string sample_name = "root";
    std::string output_name = "TriggerSyst_SIGNAL";

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("muonID_01_prompt", muonID_01_prompt);
    EventWeights::Register("muonID_01_prompt_fromPion", muonID_01_prompt_fromPion);
    EventWeights::Register("muonID_05_prompt", muonID_05_prompt);
    EventWeights::Register("muonID_05_prompt_fromPion", muonID_05_prompt_fromPion);

    Loader loader_signal("tau_lfv");
    loader_signal.Load(argv[1], sample_name.c_str(), "signal");
    loader_signal.Cut("(3.5 < MySampleType) && (MySampleType < 4.5)");
    loader_signal.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_signal.AddWeight("muonID_05_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_signal.AddWeight("muonID_05_prompt_fromPion", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_signal.AddWeight("muonID_05_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_signal.AddWeight("muonID_05_prompt_fromPion", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_signal.AddWeight("muonID_01_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_signal.AddWeight("muonID_01_prompt_fromPion", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_signal.Cut(cut_region.c_str());
    loader_signal.RandomBCS();
    loader_signal.IsBCSValid();
    loader_signal.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    DefineTriggerCategory(loader_signal);
    loader_signal.FillTH1D(&signal_categories, "trigger_category");
    loader_signal.end();

    // get absolute trigger efficiency
    double total = signal_categories.Integral(1, 4);
    double passed = signal_categories.Integral(2, 4);
    if (!(total > 0.0) || !std::isfinite(total)) {
        printf("No finite positive offline signal yield.\n");
        return 1;
    }
    double efficiency_absolute = passed / total;
    double variance_absolute = 0.0;
    for (int category = 0; category < 4; category++) {
        double variance = std::pow(signal_categories.GetBinError(category + 1), 2);
        double pass = 0.0;
        if (category > 0) pass = 1.0;
        variance_absolute += std::pow((pass - efficiency_absolute) / total, 2) * variance;
    }

    FILE* fp = fopen((std::string(argv[2]) + "/" + output_name + ".csv").c_str(), "w");
    if (fp == nullptr) {
        printf("Cannot open signal efficiency output file.\n");
        return 1;
    }
    fprintf(fp, "N_offline,N_passed,eff_MC_absolute,eff_MC_stat_err");
    fprintf(fp, "\n%.17g,%.17g,%.17g,%.17g\n", total, passed, efficiency_absolute, std::sqrt(variance_absolute));
    fclose(fp);

    TH1D efficiencies("efficiencies", ";method;trigger efficiency", 1, 0.5, 1.5);
    efficiencies.GetXaxis()->SetBinLabel(1, "MC absolute");
    efficiencies.SetBinContent(1, efficiency_absolute);
    efficiencies.SetBinError(1, std::sqrt(variance_absolute));
    TFile file((std::string(argv[2]) + "/" + output_name + ".root").c_str(), "RECREATE");
    if (file.IsZombie()) return 1;
    signal_categories.Write();
    efficiencies.Write();
    file.Close();
    TCanvas canvas("canvas", "", 900, 700);
    efficiencies.SetStats(false);
    efficiencies.Draw("HIST");
    canvas.SaveAs((std::string(argv[2]) + "/" + output_name + ".png").c_str());
    printf("Trigger efficiency: absolute = %.8g\n", efficiency_absolute);

    return 0;
}
