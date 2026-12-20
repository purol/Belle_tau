#include <stdio.h>
#include <string>
#include <vector>
#include <filesystem>

#include "TH1D.h"
#include "TH2D.h"
#include "TFile.h"
#include "TCanvas.h"
#include "TROOT.h"
#include "TLatex.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"
#include "TriggerCorrection.h"

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path (signal MC before trigger selection)
    * argv[2]: used variables (separated by colon)
    * argv[3]: binnings (separated by colon. min1:max1:numbin1:min2:max2:numbin2)
    * argv[4]: output path
    * argv[5]: M_deltaE path
    */

    if (argc != 6) {
        printf("5 arguments are required.\n");
        return 1;
    }
    gROOT->SetBatch(true);

    if (!std::filesystem::is_directory(argv[1]) || !std::filesystem::is_regular_file(argv[5])) {
        printf("Signal before trigger selection and resolution file are required.\n");
        return 1;
    }

    std::vector<std::string> used_variables = split(argv[2], ':');
    std::vector<std::string> binnings = split(argv[3], ':');
    if (used_variables.size() != 2) {
        printf("There should be two variables.\n");
        return 1;
    }
    if (used_variables.size() * 3 != binnings.size()) {
        printf("The number of variables and binnings should match.\n");
        return 1;
    }

    std::vector<double> binning_values;
    try {
        for (int i = 0; i < binnings.size(); i++) {
            double value = std::stod(binnings.at(i));
            binning_values.push_back(value);
        }
    }
    catch (const std::exception& error) {
        printf("invalid binning: %s\n", error.what());
        return 1;
    }

    const double min1 = binning_values.at(0);
    const double max1 = binning_values.at(1);
    const int nbins1 = static_cast<int>(binning_values.at(2));

    const double min2 = binning_values.at(3);
    const double max2 = binning_values.at(4);
    const int nbins2 = static_cast<int>(binning_values.at(5));

    std::string histogram_title = ";" + used_variables.at(0) + ";" + used_variables.at(1);

    // signal yields before and after the trigger selection
    TH2D* hist_total_MC = new TH2D("hist_total_MC", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    hist_total_MC->Sumw2();
    TH2D* hist_passed_MC = new TH2D("hist_passed_MC", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    hist_passed_MC->Sumw2();
    TH2D* eff_trigger_MC = new TH2D("eff_trigger_MC", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    eff_trigger_MC->Sumw2();

    TH1D signal_categories("signal_categories", ";trigger category;weighted events", 4, -0.5, 3.5);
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
    loader_signal.Cut(("(" + std::to_string(deltaE_peak - 15 * deltaE_left_sigma) + "< deltaE) && (deltaE <= " + std::to_string(deltaE_peak + 5 * deltaE_right_sigma) + ")").c_str());
    DefineTriggerCategory(loader_signal);
    loader_signal.FillTH1D(&signal_categories, "trigger_category");
    loader_signal.FillTH2D(hist_total_MC, used_variables.at(0).c_str(), used_variables.at(1).c_str());
    loader_signal.Cut("trigger_category > 0.5");
    loader_signal.FillTH2D(hist_passed_MC, used_variables.at(0).c_str(), used_variables.at(1).c_str());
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

    // get absolute trigger efficiency in each bin
    FILE* fp_bins = fopen((std::string(argv[4]) + "/" + output_name + "_bins.csv").c_str(), "w");
    if (fp_bins == nullptr) {
        printf("Cannot open signal bin output file.\n");
        return 1;
    }
    fprintf(fp_bins, "%s_min,%s_max,%s_min,%s_max,N_offline,N_passed,eff_MC_absolute,eff_MC_stat_err", used_variables.at(0).c_str(), used_variables.at(0).c_str(), used_variables.at(1).c_str(), used_variables.at(1).c_str());
    for (int ix = 1; ix <= nbins1; ix++) {
        for (int iy = 1; iy <= nbins2; iy++) {
            int bin = eff_trigger_MC->GetBin(ix, iy);
            double bin_total = hist_total_MC->GetBinContent(bin);
            double bin_passed = hist_passed_MC->GetBinContent(bin);
            double bin_efficiency = -1.0;
            double bin_variance = 0.0;
            // empty bins have no efficiency measurement
            if (bin_total > 0.0) {
                bin_efficiency = bin_passed / bin_total;
                double variance_passed = std::pow(hist_passed_MC->GetBinError(bin), 2);
                double variance_failed = std::pow(hist_total_MC->GetBinError(bin), 2) - variance_passed;
                if (variance_failed < 0.0) variance_failed = 0.0;
                bin_variance = (std::pow(1.0 - bin_efficiency, 2) * variance_passed + std::pow(bin_efficiency, 2) * variance_failed) / (bin_total * bin_total);
            }
            eff_trigger_MC->SetBinContent(bin, bin_efficiency);
            eff_trigger_MC->SetBinError(bin, std::sqrt(bin_variance));
            fprintf(fp_bins, "\n%.17g,%.17g,%.17g,%.17g", eff_trigger_MC->GetXaxis()->GetBinLowEdge(ix), eff_trigger_MC->GetXaxis()->GetBinUpEdge(ix), eff_trigger_MC->GetYaxis()->GetBinLowEdge(iy), eff_trigger_MC->GetYaxis()->GetBinUpEdge(iy));
            fprintf(fp_bins, ",%.17g,%.17g,%.17g,%.17g", bin_total, bin_passed, bin_efficiency, std::sqrt(bin_variance));
        }
    }
    fclose(fp_bins);

    FILE* fp = fopen((std::string(argv[4]) + "/" + output_name + ".csv").c_str(), "w");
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
    TFile file((std::string(argv[4]) + "/" + output_name + ".root").c_str(), "RECREATE");
    if (file.IsZombie()) return 1;
    hist_total_MC->Write();
    hist_passed_MC->Write();
    eff_trigger_MC->Write();
    signal_categories.Write();
    efficiencies.Write();
    file.Close();
    // plot absolute trigger efficiency
    TCanvas* c_eff_trigger_MC = new TCanvas("c_eff_trigger_MC", "", 1400, 880);
    c_eff_trigger_MC->cd();
    c_eff_trigger_MC->SetRightMargin(0.15);
    c_eff_trigger_MC->SetLeftMargin(0.078);
    c_eff_trigger_MC->SetBottomMargin(0.14);
    c_eff_trigger_MC->SetTopMargin(0.05);
    c_eff_trigger_MC->SetFillColor(0);
    c_eff_trigger_MC->SetFrameFillColor(0);
    eff_trigger_MC->SetStats(false);
    eff_trigger_MC->GetZaxis()->SetTitle("Trigger efficiency");
    eff_trigger_MC->SetMinimum(0.0);
    eff_trigger_MC->SetMaximum(1.0);
    eff_trigger_MC->GetXaxis()->SetTitle("Highest #it{p}_{T} (GeV/#it{c})");
    eff_trigger_MC->GetYaxis()->SetTitle("Lowest #it{p}_{T} (GeV/#it{c})");
    eff_trigger_MC->GetXaxis()->SetTitleSize(0.047); eff_trigger_MC->GetXaxis()->SetLabelSize(0.034); eff_trigger_MC->GetXaxis()->SetTitleOffset(0.95);
    eff_trigger_MC->GetYaxis()->SetTitleSize(0.047); eff_trigger_MC->GetYaxis()->SetLabelSize(0.034); eff_trigger_MC->GetYaxis()->SetTitleOffset(0.62);
    eff_trigger_MC->GetZaxis()->SetTitleSize(0.047); eff_trigger_MC->GetZaxis()->SetLabelSize(0.034); eff_trigger_MC->GetZaxis()->SetTitleOffset(0.87);
    eff_trigger_MC->GetXaxis()->SetTickLength(0.01);
    eff_trigger_MC->GetYaxis()->SetTickLength(0.01);
    eff_trigger_MC->Draw("COLZ");

    // print bin values and statistical errors
    TLatex text;
    text.SetTextFont(132);
    text.SetTextSize(0.030);
    text.SetTextAlign(22);
    for (int ix = 1; ix <= eff_trigger_MC->GetNbinsX(); ix++) {
        for (int iy = 1; iy <= eff_trigger_MC->GetNbinsY(); iy++) {
            int bin = eff_trigger_MC->GetBin(ix, iy);
            double value = eff_trigger_MC->GetBinContent(bin);
            if (!(std::isfinite(value) && value >= 0.0)) continue;
            char label[100];
            snprintf(label, sizeof(label), "%.2f#pm%.2f", value, eff_trigger_MC->GetBinError(bin));
            text.SetTextColor(kBlack);
            if (value < 0.4) text.SetTextColor(kWhite);
            text.DrawLatex(eff_trigger_MC->GetXaxis()->GetBinCenter(ix), eff_trigger_MC->GetYaxis()->GetBinCenter(iy), label);
        }
    }
    c_eff_trigger_MC->SaveAs((std::string(argv[4]) + "/" + output_name + "_eff_trigger_MC.png").c_str());
    c_eff_trigger_MC->Print((std::string(argv[4]) + "/" + output_name + "_eff_trigger_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_trigger_MC;

    printf("Trigger efficiency: absolute = %.8g\n", efficiency_absolute);

    delete hist_total_MC;
    delete hist_passed_MC;
    delete eff_trigger_MC;

    return 0;
}
