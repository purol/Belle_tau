#include <stdio.h>
#include <string>
#include <vector>
#include <stdlib.h>
#include <sstream>
#include <iomanip>
#include <cmath>

#include <TH1.h>
#include <TH2.h>
#include <TCanvas.h>
#include <TFile.h>
#include <TROOT.h>
#include <TLatex.h>

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"
#include "TriggerCorrection.h"

std::string toStringWithPrecision(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

void DrawValidTH2D(TH2D* histogram_, TH2D* valid_ = nullptr, bool fixed_range_ = false) {
    TH2D* plot = static_cast<TH2D*>(histogram_->Clone((std::string(histogram_->GetName()) + "_plot").c_str()));
    plot->SetDirectory(nullptr);

    // get range from valid bins
    double min_value = 0.0;
    double max_value = 0.0;
    bool found_valid = false;
    std::vector<int> invalid_bins;
    for (int ix = 1; ix <= histogram_->GetNbinsX(); ix++) {
        for (int iy = 1; iy <= histogram_->GetNbinsY(); iy++) {
            const int bin = histogram_->GetBin(ix, iy);
            const double value = histogram_->GetBinContent(bin);
            const bool valid = std::isfinite(value) && ((valid_ == nullptr && value >= 0.0) || (valid_ != nullptr && valid_->GetBinContent(bin) > 0.5));
            if (!valid) {
                invalid_bins.push_back(bin);
                continue;
            }

            if (!found_valid) {
                min_value = value;
                max_value = value;
                found_valid = true;
            }
            else {
                if (value < min_value) min_value = value;
                if (value > max_value) max_value = value;
            }
        }
    }

    // include valid zero bins and allow a constant value
    if (found_valid) {
        double margin = 0.05 * (max_value - min_value);
        if (margin == 0.0) margin = 0.01 * (std::fabs(max_value) + 1.0);
        min_value -= margin;
        max_value += margin;
    }
    else {
        min_value = 0.0;
        max_value = 1.0;
    }

    // use the same efficiency range for control and signal
    if (fixed_range_) {
        min_value = 0.0;
        max_value = 1.0;
    }

    // COLZ leaves bins below the minimum blank
    for (int i = 0; i < invalid_bins.size(); i++) {
        plot->SetBinContent(invalid_bins.at(i), min_value - (max_value - min_value));
        plot->SetBinError(invalid_bins.at(i), 0.0);
    }
    plot->SetMinimum(min_value);
    plot->SetMaximum(max_value);

    gPad->SetLeftMargin(0.078);
    gPad->SetBottomMargin(0.14);
    gPad->SetTopMargin(0.05);
    plot->GetXaxis()->SetTitle("Highest #it{p}_{T} (GeV/#it{c})");
    plot->GetYaxis()->SetTitle("Lowest #it{p}_{T} (GeV/#it{c})");
    plot->GetXaxis()->SetTitleSize(0.047); plot->GetXaxis()->SetLabelSize(0.034); plot->GetXaxis()->SetTitleOffset(0.95);
    plot->GetYaxis()->SetTitleSize(0.047); plot->GetYaxis()->SetLabelSize(0.034); plot->GetYaxis()->SetTitleOffset(0.62);
    plot->GetZaxis()->SetTitleSize(0.047); plot->GetZaxis()->SetLabelSize(0.034); plot->GetZaxis()->SetTitleOffset(0.87);
    plot->GetXaxis()->SetTickLength(0.01);
    plot->GetYaxis()->SetTickLength(0.01);
    plot->DrawCopy("COLZ");

    // print bin values and statistical errors
    TLatex text;
    text.SetTextFont(132);
    text.SetTextSize(0.030);
    text.SetTextAlign(22);
    for (int ix = 1; ix <= histogram_->GetNbinsX(); ix++) {
        for (int iy = 1; iy <= histogram_->GetNbinsY(); iy++) {
            int bin = histogram_->GetBin(ix, iy);
            double value = histogram_->GetBinContent(bin);
            if (!(std::isfinite(value) && ((valid_ == nullptr && value >= 0.0) || (valid_ != nullptr && valid_->GetBinContent(bin) > 0.5)))) continue;
            char label[100];
            snprintf(label, sizeof(label), "%.2f#pm%.2f", value, histogram_->GetBinError(bin));
            text.SetTextColor(kBlack);
            if (value < min_value + 0.4 * (max_value - min_value)) text.SetTextColor(kWhite);
            text.DrawLatex(histogram_->GetXaxis()->GetBinCenter(ix), histogram_->GetYaxis()->GetBinCenter(iy), label);
        }
    }
    delete plot;
}

int main(int argc, char* argv[]) {
    gROOT->SetBatch(true);
    /*
    * argv[1]: input1 path1 (MC)
    * argv[2]: input1 path2 (MC)
    * argv[3]: input2 path1 (data)
    * argv[4]: input2 path2 (data)
    * argv[5]: output path
    * argv[6]: output name
    * argv[7]: MC list (separated by colon)
    * argv[8]: data list (separated by colon)
    * argv[9]: MC lable
    * argv[10]: data lable
    * argv[11]: used variables (separated by colon)
    * argv[12]: binnings (separated by colon. min1:max1:numbin1:min2:max2:numbin2)
    */

    if (argc != 13) {
        printf("12 arguments are required.\n");
        return 1;
    }

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("pionID_09_prompt", pionID_09_prompt);
    EventWeights::Register("pionID_09_prompt_fromKaon", pionID_09_prompt_fromKaon);

    std::vector<std::string> MC_list = split(argv[7], ':');
    std::vector<std::string> data_list = split(argv[8], ':');

    std::vector<std::string> used_variables = split(argv[11], ':');
    std::vector<std::string> binnings = split(argv[12], ':');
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

    // ECL|CDC
    TH2D* hist_00_MC = new TH2D("hist_00_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* hist_01_MC = new TH2D("hist_01_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* hist_10_MC = new TH2D("hist_10_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* hist_11_MC = new TH2D("hist_11_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);

    TH2D* hist_01_data = new TH2D("hist_01_data", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* hist_10_data = new TH2D("hist_10_data", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* hist_11_data = new TH2D("hist_11_data", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);

    // efficiency matrix
    TH2D* eff_CDC_given_ECL_MC = new TH2D("eff_CDC_given_ECL_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_CDC_given_ECL_data = new TH2D("eff_CDC_given_ECL_data", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_ECL_given_CDC_MC = new TH2D("eff_ECL_given_CDC_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_ECL_given_CDC_data = new TH2D("eff_ECL_given_CDC_data", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_CDC_MC = new TH2D("eff_CDC_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_ECL_MC = new TH2D("eff_ECL_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_trigger_MC = new TH2D("eff_trigger_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_trigger_1ineff_MC = new TH2D("eff_trigger_1ineff_MC", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);
    TH2D* eff_trigger_1ineff_data = new TH2D("eff_trigger_1ineff_data", (histogram_title + ";arbitrary unit").c_str(), nbins1, min1, max1, nbins2, min2, max2);

    // category yields and sum of squared weights
    std::vector<TH2D*> category_histograms = { hist_00_MC, hist_01_MC, hist_10_MC, hist_11_MC, hist_01_data, hist_10_data, hist_11_data };
    for (int i = 0; i < category_histograms.size(); i++) category_histograms.at(i)->Sumw2();

    // trigger category correction
    TH2D* r_CDC = new TH2D("r_CDC", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    r_CDC->Sumw2();
    TH2D* r_ECL = new TH2D("r_ECL", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    r_ECL->Sumw2();
    TH2D* covariance_CDC_ECL = new TH2D("covariance_CDC_ECL", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    covariance_CDC_ECL->Sumw2();
    TH2D* weight_CDC_only = new TH2D("weight_CDC_only", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    weight_CDC_only->Sumw2();
    TH2D* weight_ECL_only = new TH2D("weight_ECL_only", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    weight_ECL_only->Sumw2();
    TH2D* weight_both = new TH2D("weight_both", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    weight_both->Sumw2();
    TH2D* valid_category_weight = new TH2D("valid_category_weight", histogram_title.c_str(), nbins1, min1, max1, nbins2, min2, max2);
    valid_category_weight->Sumw2();

    // define conditions
    std::string ECL_pass = "(0.5 < ifNANgiveX__boL1PSNM__bohie__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml6__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml7__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml8__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml9__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml10__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml12__bc__cm__mi1__bc)";
    std::string ECL_fail = "(0.5 > ifNANgiveX__boL1PSNM__bohie__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bolml6__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bolml7__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bolml8__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bolml9__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bolml10__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bolml12__bc__cm__mi1__bc)";
    std::string CDC_pass = "(0.5 < ifNANgiveX__boL1PSNM__boffy__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bofyo__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bostt__bc__cm__mi1__bc)";
    std::string CDC_fail = "(0.5 > ifNANgiveX__boL1PSNM__boffy__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bofyo__bc__cm__mi1__bc) && (0.5 > ifNANgiveX__boL1PSNM__bostt__bc__cm__mi1__bc)";

    // MC
    Loader loader_00_MC("tau_lfv");
    for (int i = 0; i < MC_list.size(); i++) loader_00_MC.Load((std::string(argv[1]) + "/" + MC_list.at(i) + "/" + std::string(argv[2])).c_str(), "root", MC_list.at(i).c_str());
    loader_00_MC.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_00_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_00_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_00_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_00_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_00_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_00_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_00_MC.Cut(ECL_fail.c_str());
    loader_00_MC.Cut(CDC_fail.c_str());
    loader_00_MC.FillTH2D(hist_00_MC, used_variables.at(0).c_str(), used_variables.at(1).c_str());
    loader_00_MC.end();

    Loader loader_01_MC("tau_lfv");
    for (int i = 0; i < MC_list.size(); i++) loader_01_MC.Load((std::string(argv[1]) + "/" + MC_list.at(i) + "/" + std::string(argv[2])).c_str(), "root", MC_list.at(i).c_str());
    loader_01_MC.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_01_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_01_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_01_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_01_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_01_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_01_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_01_MC.Cut(ECL_fail.c_str());
    loader_01_MC.Cut(CDC_pass.c_str());
    loader_01_MC.FillTH2D(hist_01_MC, used_variables.at(0).c_str(), used_variables.at(1).c_str());
    loader_01_MC.end();

    Loader loader_10_MC("tau_lfv");
    for (int i = 0; i < MC_list.size(); i++) loader_10_MC.Load((std::string(argv[1]) + "/" + MC_list.at(i) + "/" + std::string(argv[2])).c_str(), "root", MC_list.at(i).c_str());
    loader_10_MC.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_10_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_10_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_10_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_10_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_10_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_10_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_10_MC.Cut(ECL_pass.c_str());
    loader_10_MC.Cut(CDC_fail.c_str());
    loader_10_MC.FillTH2D(hist_10_MC, used_variables.at(0).c_str(), used_variables.at(1).c_str());
    loader_10_MC.end();

    Loader loader_11_MC("tau_lfv");
    for (int i = 0; i < MC_list.size(); i++) loader_11_MC.Load((std::string(argv[1]) + "/" + MC_list.at(i) + "/" + std::string(argv[2])).c_str(), "root", MC_list.at(i).c_str());
    loader_11_MC.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_11_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_11_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_11_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_11_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_11_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_11_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_11_MC.Cut(ECL_pass.c_str());
    loader_11_MC.Cut(CDC_pass.c_str());
    loader_11_MC.FillTH2D(hist_11_MC, used_variables.at(0).c_str(), used_variables.at(1).c_str());
    loader_11_MC.end();

    // data
    if (!data_list.empty()) {
        Loader loader_01_data("tau_lfv");
        for (int i = 0; i < data_list.size(); i++) loader_01_data.Load((std::string(argv[3]) + "/" + data_list.at(i) + "/" + std::string(argv[4])).c_str(), "root", data_list.at(i).c_str());
        loader_01_data.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
        loader_01_data.Cut(ECL_fail.c_str());
        loader_01_data.Cut(CDC_pass.c_str());
        loader_01_data.FillTH2D(hist_01_data, used_variables.at(0).c_str(), used_variables.at(1).c_str());
        loader_01_data.end();

        Loader loader_10_data("tau_lfv");
        for (int i = 0; i < data_list.size(); i++) loader_10_data.Load((std::string(argv[3]) + "/" + data_list.at(i) + "/" + std::string(argv[4])).c_str(), "root", data_list.at(i).c_str());
        loader_10_data.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
        loader_10_data.Cut(ECL_pass.c_str());
        loader_10_data.Cut(CDC_fail.c_str());
        loader_10_data.FillTH2D(hist_10_data, used_variables.at(0).c_str(), used_variables.at(1).c_str());
        loader_10_data.end();

        Loader loader_11_data("tau_lfv");
        for (int i = 0; i < data_list.size(); i++) loader_11_data.Load((std::string(argv[3]) + "/" + data_list.at(i) + "/" + std::string(argv[4])).c_str(), "root", data_list.at(i).c_str());
        loader_11_data.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
        loader_11_data.Cut(ECL_pass.c_str());
        loader_11_data.Cut(CDC_pass.c_str());
        loader_11_data.FillTH2D(hist_11_data, used_variables.at(0).c_str(), used_variables.at(1).c_str());
        loader_11_data.end();
    }

    // get conditional trigger eff for MC and data
    std::vector<TH2D*> conditional_efficiencies = { eff_CDC_given_ECL_MC, eff_CDC_given_ECL_data, eff_ECL_given_CDC_MC, eff_ECL_given_CDC_data };
    std::vector<TH2D*> histograms_pass = { hist_11_MC, hist_11_data, hist_11_MC, hist_11_data };
    std::vector<TH2D*> histograms_fail = { hist_10_MC, hist_10_data, hist_01_MC, hist_01_data };

    for (int ix = 1; ix <= nbins1; ++ix) {
        for (int iy = 1; iy <= nbins2; ++iy) {
            const int bin = eff_trigger_MC->GetBin(ix, iy);

            for (int i = 0; i < conditional_efficiencies.size(); i++) {
                conditional_efficiencies.at(i)->SetBinContent(bin, -1.0);
                conditional_efficiencies.at(i)->SetBinError(bin, 0.0);

                const double pass = histograms_pass.at(i)->GetBinContent(bin);
                const double fail = histograms_fail.at(i)->GetBinContent(bin);
                const double total = pass + fail;
                if (!(pass >= 0.0 && fail >= 0.0 && total > 0.0) || !std::isfinite(total)) continue;

                const double var_pass = std::pow(histograms_pass.at(i)->GetBinError(bin), 2);
                const double var_fail = std::pow(histograms_fail.at(i)->GetBinError(bin), 2);
                const double eff = pass / total;
                const double var_eff = ((1.0 - eff) * (1.0 - eff) * var_pass + eff * eff * var_fail) / (total * total);
                if (!std::isfinite(var_eff)) continue;

                conditional_efficiencies.at(i)->SetBinContent(bin, eff);
                conditional_efficiencies.at(i)->SetBinError(bin, std::sqrt(var_eff));
            }
        }
    }

    // get CDC trigger eff for MC
    for (int ix = 1; ix <= nbins1; ++ix) {
        for (int iy = 1; iy <= nbins2; ++iy) {
            const int bin = eff_CDC_MC->GetBin(ix, iy);

            const double pass = hist_01_MC->GetBinContent(bin) + hist_11_MC->GetBinContent(bin);

            const double fail = hist_00_MC->GetBinContent(bin) + hist_10_MC->GetBinContent(bin);
            const double total = pass + fail;

            if (!(pass >= 0.0 && fail >= 0.0 && total > 0.0) || !std::isfinite(total)) {
                // just set eff = -1

                eff_CDC_MC->SetBinContent(bin, -1.0);
                eff_CDC_MC->SetBinError(bin, 0.0);
                continue;
            }

            const double var_pass = std::pow(hist_01_MC->GetBinError(bin), 2) + std::pow(hist_11_MC->GetBinError(bin), 2);

            const double var_fail = std::pow(hist_00_MC->GetBinError(bin), 2) + std::pow(hist_10_MC->GetBinError(bin), 2);

            const double eff = pass / total;
            const double var_eff = ((1.0 - eff) * (1.0 - eff) * var_pass + eff * eff * var_fail) / (total * total);
            if (!std::isfinite(var_eff)) {
                eff_CDC_MC->SetBinContent(bin, -1.0);
                eff_CDC_MC->SetBinError(bin, 0.0);
                continue;
            }

            eff_CDC_MC->SetBinContent(bin, eff);
            eff_CDC_MC->SetBinError(bin, std::sqrt(var_eff));
        }
    }

    // get ECL trigger eff for MC
    for (int ix = 1; ix <= nbins1; ++ix) {
        for (int iy = 1; iy <= nbins2; ++iy) {
            const int bin = eff_ECL_MC->GetBin(ix, iy);

            const double pass = hist_10_MC->GetBinContent(bin) + hist_11_MC->GetBinContent(bin);

            const double fail = hist_00_MC->GetBinContent(bin) + hist_01_MC->GetBinContent(bin);
            const double total = pass + fail;

            if (!(pass >= 0.0 && fail >= 0.0 && total > 0.0) || !std::isfinite(total)) {
                // just set eff = -1

                eff_ECL_MC->SetBinContent(bin, -1.0);
                eff_ECL_MC->SetBinError(bin, 0.0);
                continue;
            }

            const double var_pass = std::pow(hist_10_MC->GetBinError(bin), 2) + std::pow(hist_11_MC->GetBinError(bin), 2);

            const double var_fail = std::pow(hist_00_MC->GetBinError(bin), 2) + std::pow(hist_01_MC->GetBinError(bin), 2);

            const double eff = pass / total;
            const double var_eff = ((1.0 - eff) * (1.0 - eff) * var_pass + eff * eff * var_fail) / (total * total);
            if (!std::isfinite(var_eff)) {
                eff_ECL_MC->SetBinContent(bin, -1.0);
                eff_ECL_MC->SetBinError(bin, 0.0);
                continue;
            }

            eff_ECL_MC->SetBinContent(bin, eff);
            eff_ECL_MC->SetBinError(bin, std::sqrt(var_eff));
        }
    }

    // get trigger eff for MC
    for (int ix = 1; ix <= nbins1; ++ix) {
        for (int iy = 1; iy <= nbins2; ++iy) {
            const int bin = eff_trigger_MC->GetBin(ix, iy);

            const double pass = hist_01_MC->GetBinContent(bin) + hist_10_MC->GetBinContent(bin) + hist_11_MC->GetBinContent(bin);

            const double fail = hist_00_MC->GetBinContent(bin);
            const double total = pass + fail;

            if (!(pass >= 0.0 && fail >= 0.0 && total > 0.0) || !std::isfinite(total)) {
                // just set eff = -1

                eff_trigger_MC->SetBinContent(bin, -1.0);
                eff_trigger_MC->SetBinError(bin, 0.0);
                continue;
            }

            const double var_pass = std::pow(hist_01_MC->GetBinError(bin), 2) + std::pow(hist_10_MC->GetBinError(bin), 2) + std::pow(hist_11_MC->GetBinError(bin), 2);

            const double var_fail = std::pow(hist_00_MC->GetBinError(bin), 2);

            const double eff = pass / total;
            const double var_eff = ((1.0 - eff) * (1.0 - eff) * var_pass + eff * eff * var_fail) / (total * total);
            if (!std::isfinite(var_eff)) {
                eff_trigger_MC->SetBinContent(bin, -1.0);
                eff_trigger_MC->SetBinError(bin, 0.0);
                continue;
            }

            eff_trigger_MC->SetBinContent(bin, eff);
            eff_trigger_MC->SetBinError(bin, std::sqrt(var_eff));
        }
    }

    // get trigger correction and MC closure
    std::vector<TH2D*> histograms_01 = { hist_01_MC, hist_01_data };
    std::vector<TH2D*> histograms_10 = { hist_10_MC, hist_10_data };
    std::vector<TH2D*> histograms_11 = { hist_11_MC, hist_11_data };
    std::vector<TH2D*> efficiencies = { eff_trigger_1ineff_MC, eff_trigger_1ineff_data };

    for (int ix = 1; ix <= nbins1; ++ix) {
        for (int iy = 1; iy <= nbins2; ++iy) {
            const int bin = eff_trigger_MC->GetBin(ix, iy);

            // get 1-inefficiency estimates
            for (int i = 0; i < efficiencies.size(); i++) {
                efficiencies.at(i)->SetBinContent(bin, -1.0);
                efficiencies.at(i)->SetBinError(bin, 0.0);

                const double n_01 = histograms_01.at(i)->GetBinContent(bin);
                const double n_10 = histograms_10.at(i)->GetBinContent(bin);
                const double n_11 = histograms_11.at(i)->GetBinContent(bin);
                const double total_E = n_10 + n_11;
                const double total_C = n_01 + n_11;

                // just set eff = -1 for invalid bins
                if (!(n_01 >= 0.0 && n_10 >= 0.0 && n_11 >= 0.0 && total_E > 0.0 && total_C > 0.0)) continue;
                if (!std::isfinite(total_E) || !std::isfinite(total_C)) continue;

                const double var_01 = std::pow(histograms_01.at(i)->GetBinError(bin), 2);
                const double var_10 = std::pow(histograms_10.at(i)->GetBinError(bin), 2);
                const double var_11 = std::pow(histograms_11.at(i)->GetBinError(bin), 2);
                const double eff_E = n_11 / total_C;
                const double eff_C = n_11 / total_E;
                const double eff = 1.0 - (1.0 - eff_E) * (1.0 - eff_C);

                // use category yields to include the common N11 uncertainty
                const double derivative_01 = -(1.0 - eff_C) * eff_E / total_C;
                const double derivative_10 = -(1.0 - eff_E) * eff_C / total_E;
                const double derivative_11 = (1.0 - eff_E) * (1.0 - eff_C) * (1.0 / total_C + 1.0 / total_E);
                const double var_eff = derivative_01 * derivative_01 * var_01 + derivative_10 * derivative_10 * var_10 + derivative_11 * derivative_11 * var_11;
                if (!std::isfinite(eff) || !std::isfinite(var_eff)) continue;

                efficiencies.at(i)->SetBinContent(bin, eff);
                efficiencies.at(i)->SetBinError(bin, std::sqrt(var_eff));
            }

        }
    }

    // use CDC only, ECL only and both separately
    for (int ix = 1; ix <= nbins1; ix++) {
        for (int iy = 1; iy <= nbins2; iy++) {
            int bin = eff_trigger_MC->GetBin(ix, iy);
            std::vector<double> yields = { hist_00_MC->GetBinContent(bin), hist_01_MC->GetBinContent(bin), hist_10_MC->GetBinContent(bin), hist_11_MC->GetBinContent(bin), hist_01_data->GetBinContent(bin), hist_10_data->GetBinContent(bin), hist_11_data->GetBinContent(bin) };
            std::vector<double> variances = { std::pow(hist_00_MC->GetBinError(bin), 2), std::pow(hist_01_MC->GetBinError(bin), 2), std::pow(hist_10_MC->GetBinError(bin), 2), std::pow(hist_11_MC->GetBinError(bin), 2), std::pow(hist_01_data->GetBinError(bin), 2), std::pow(hist_10_data->GetBinError(bin), 2), std::pow(hist_11_data->GetBinError(bin), 2) };
            double ratio_CDC;
            double ratio_ECL;
            double variance_CDC;
            double variance_ECL;
            double covariance;
            bool valid = CalculateTriggerRatios(yields, variances, &ratio_CDC, &ratio_ECL, &variance_CDC, &variance_ECL, &covariance);

            // use an uncorrected OR selection when the measurement is invalid
            r_CDC->SetBinContent(bin, 1.0);
            r_ECL->SetBinContent(bin, 1.0);
            weight_CDC_only->SetBinContent(bin, 1.0);
            weight_ECL_only->SetBinContent(bin, 1.0);
            weight_both->SetBinContent(bin, 1.0);
            if (!valid) continue;

            r_CDC->SetBinContent(bin, ratio_CDC);
            r_CDC->SetBinError(bin, std::sqrt(variance_CDC));
            r_ECL->SetBinContent(bin, ratio_ECL);
            r_ECL->SetBinError(bin, std::sqrt(variance_ECL));
            covariance_CDC_ECL->SetBinContent(bin, covariance);
            weight_CDC_only->SetBinContent(bin, ratio_CDC);
            weight_CDC_only->SetBinError(bin, std::sqrt(variance_CDC));
            weight_ECL_only->SetBinContent(bin, ratio_ECL);
            weight_ECL_only->SetBinError(bin, std::sqrt(variance_ECL));
            double both_weight = GetTriggerCategoryWeight(3, ratio_CDC, ratio_ECL);
            weight_both->SetBinContent(bin, both_weight);
            weight_both->SetBinError(bin, std::sqrt(GetTriggerCategoryVariance(3, ratio_CDC, ratio_ECL, variance_CDC, variance_ECL, covariance)));

            valid_category_weight->SetBinContent(bin, 1.0);

        }
    }

    // MC16rd: MySampleType = 4
    const double sample_min = 3.5;
    const double sample_max = 4.5;

    // print result
    FILE* fp = fopen((std::string(argv[5]) + "/" + std::string(argv[6]) + ".csv").c_str(), "w");
    if (fp == nullptr) {
        printf("Cannot open output file.\n");
        return 1;
    }
    fprintf(fp, "sample_min,sample_max,trigger_category_min,trigger_category_max,weight,weight_stat_err,valid_weight,r_CDC,r_ECL,variance_CDC,variance_ECL,covariance_CDC_ECL,eff_MC_absolute,eff_1ineff_MC,eff_1ineff_data,%s_min,%s_max,%s_min,%s_max", used_variables.at(0).c_str(), used_variables.at(0).c_str(), used_variables.at(1).c_str(), used_variables.at(1).c_str());
    for (int ix = 1; ix <= nbins1; ix++) {
        for (int iy = 1; iy <= nbins2; iy++) {
            int bin = eff_trigger_MC->GetBin(ix, iy);
            for (int category = 0; category < 4; category++) {
                double weight = GetTriggerCategoryWeight(category, r_CDC->GetBinContent(bin), r_ECL->GetBinContent(bin));
                double variance = GetTriggerCategoryVariance(category, r_CDC->GetBinContent(bin), r_ECL->GetBinContent(bin), std::pow(r_CDC->GetBinError(bin), 2), std::pow(r_ECL->GetBinError(bin), 2), covariance_CDC_ECL->GetBinContent(bin));
                fprintf(fp, "\n%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.0f", sample_min, sample_max, category - 0.5, category + 0.5, weight, std::sqrt(variance), valid_category_weight->GetBinContent(bin));
                fprintf(fp, ",%.17g,%.17g,%.17g,%.17g,%.17g", r_CDC->GetBinContent(bin), r_ECL->GetBinContent(bin), std::pow(r_CDC->GetBinError(bin), 2), std::pow(r_ECL->GetBinError(bin), 2), covariance_CDC_ECL->GetBinContent(bin));
                fprintf(fp, ",%.17g,%.17g,%.17g", eff_trigger_MC->GetBinContent(bin), eff_trigger_1ineff_MC->GetBinContent(bin), eff_trigger_1ineff_data->GetBinContent(bin));
                fprintf(fp, ",%.17g,%.17g", eff_trigger_MC->GetXaxis()->GetBinLowEdge(ix), eff_trigger_MC->GetXaxis()->GetBinUpEdge(ix));
                fprintf(fp, ",%.17g,%.17g", eff_trigger_MC->GetYaxis()->GetBinLowEdge(iy), eff_trigger_MC->GetYaxis()->GetBinUpEdge(iy));
            }
        }
    }
    // neither trigger fired, also outside the measured kinematic range
    fprintf(fp, "\n3.5,4.5,-0.5,0.5,0,0,0,1,1,0,0,0,-1,-1,-1,-1e300,1e300,-1e300,1e300");
    fclose(fp);

    // save histograms
    TFile* file = new TFile((std::string(argv[5]) + "/" + std::string(argv[6]) + ".root").c_str(), "RECREATE");
    if (file->IsZombie()) {
        printf("Cannot open histogram output file.\n");
        delete file;
        return 1;
    }
    for (int i = 0; i < category_histograms.size(); i++) category_histograms.at(i)->Write();
    eff_CDC_given_ECL_MC->Write();
    eff_CDC_given_ECL_data->Write();
    eff_ECL_given_CDC_MC->Write();
    eff_ECL_given_CDC_data->Write();
    eff_CDC_MC->Write();
    eff_ECL_MC->Write();
    eff_trigger_MC->Write();
    eff_trigger_1ineff_MC->Write();
    eff_trigger_1ineff_data->Write();
    r_CDC->Write();
    r_ECL->Write();
    covariance_CDC_ECL->Write();
    weight_CDC_only->Write();
    weight_ECL_only->Write();
    weight_both->Write();
    valid_category_weight->Write();
    file->Close();
    delete file;

    // plot result
    std::string plot_name = std::string(argv[6]);
    const std::size_t extension_pos = plot_name.find_last_of('.');
    if (extension_pos != std::string::npos) plot_name = plot_name.substr(0, extension_pos);

    // CDC trigger eff given ECL for MC
    TCanvas* c_eff_CDC_given_ECL_MC = new TCanvas("c_eff_CDC_given_ECL_MC", "", 1400, 880);
    c_eff_CDC_given_ECL_MC->cd();
    c_eff_CDC_given_ECL_MC->SetRightMargin(0.15);
    c_eff_CDC_given_ECL_MC->SetFillColor(0);
    c_eff_CDC_given_ECL_MC->SetFrameFillColor(0);
    eff_CDC_given_ECL_MC->SetStats(false);
    eff_CDC_given_ECL_MC->GetZaxis()->SetTitle("#epsilon_{C|E} (MC)");
    DrawValidTH2D(eff_CDC_given_ECL_MC, nullptr, true);
    c_eff_CDC_given_ECL_MC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_CDC_given_ECL_MC.png").c_str());
    c_eff_CDC_given_ECL_MC->Print((std::string(argv[5]) + "/" + plot_name + "_eff_CDC_given_ECL_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_CDC_given_ECL_MC;

    // CDC trigger eff given ECL for data
    TCanvas* c_eff_CDC_given_ECL_data = new TCanvas("c_eff_CDC_given_ECL_data", "", 1400, 880);
    c_eff_CDC_given_ECL_data->cd();
    c_eff_CDC_given_ECL_data->SetRightMargin(0.15);
    c_eff_CDC_given_ECL_data->SetFillColor(0);
    c_eff_CDC_given_ECL_data->SetFrameFillColor(0);
    eff_CDC_given_ECL_data->SetStats(false);
    eff_CDC_given_ECL_data->GetZaxis()->SetTitle("#epsilon_{C|E} (data)");
    DrawValidTH2D(eff_CDC_given_ECL_data, nullptr, true);
    c_eff_CDC_given_ECL_data->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_CDC_given_ECL_data.png").c_str());
    c_eff_CDC_given_ECL_data->Print((std::string(argv[5]) + "/" + plot_name + "_eff_CDC_given_ECL_data.pdf").c_str(), "pdf Portrait");
    delete c_eff_CDC_given_ECL_data;

    // ECL trigger eff given CDC for MC
    TCanvas* c_eff_ECL_given_CDC_MC = new TCanvas("c_eff_ECL_given_CDC_MC", "", 1400, 880);
    c_eff_ECL_given_CDC_MC->cd();
    c_eff_ECL_given_CDC_MC->SetRightMargin(0.15);
    c_eff_ECL_given_CDC_MC->SetFillColor(0);
    c_eff_ECL_given_CDC_MC->SetFrameFillColor(0);
    eff_ECL_given_CDC_MC->SetStats(false);
    eff_ECL_given_CDC_MC->GetZaxis()->SetTitle("#epsilon_{E|C} (MC)");
    DrawValidTH2D(eff_ECL_given_CDC_MC, nullptr, true);
    c_eff_ECL_given_CDC_MC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_ECL_given_CDC_MC.png").c_str());
    c_eff_ECL_given_CDC_MC->Print((std::string(argv[5]) + "/" + plot_name + "_eff_ECL_given_CDC_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_ECL_given_CDC_MC;

    // ECL trigger eff given CDC for data
    TCanvas* c_eff_ECL_given_CDC_data = new TCanvas("c_eff_ECL_given_CDC_data", "", 1400, 880);
    c_eff_ECL_given_CDC_data->cd();
    c_eff_ECL_given_CDC_data->SetRightMargin(0.15);
    c_eff_ECL_given_CDC_data->SetFillColor(0);
    c_eff_ECL_given_CDC_data->SetFrameFillColor(0);
    eff_ECL_given_CDC_data->SetStats(false);
    eff_ECL_given_CDC_data->GetZaxis()->SetTitle("#epsilon_{E|C} (data)");
    DrawValidTH2D(eff_ECL_given_CDC_data, nullptr, true);
    c_eff_ECL_given_CDC_data->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_ECL_given_CDC_data.png").c_str());
    c_eff_ECL_given_CDC_data->Print((std::string(argv[5]) + "/" + plot_name + "_eff_ECL_given_CDC_data.pdf").c_str(), "pdf Portrait");
    delete c_eff_ECL_given_CDC_data;

    // CDC trigger eff for MC
    TCanvas* c_eff_CDC_MC = new TCanvas("c_eff_CDC_MC", "", 1400, 880);
    c_eff_CDC_MC->cd();
    c_eff_CDC_MC->SetRightMargin(0.15);
    c_eff_CDC_MC->SetFillColor(0);
    c_eff_CDC_MC->SetFrameFillColor(0);
    eff_CDC_MC->SetStats(false);
    eff_CDC_MC->GetZaxis()->SetTitle("#epsilon_{C} (MC)");
    DrawValidTH2D(eff_CDC_MC, nullptr, true);
    c_eff_CDC_MC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_CDC_MC.png").c_str());
    c_eff_CDC_MC->Print((std::string(argv[5]) + "/" + plot_name + "_eff_CDC_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_CDC_MC;

    // ECL trigger eff for MC
    TCanvas* c_eff_ECL_MC = new TCanvas("c_eff_ECL_MC", "", 1400, 880);
    c_eff_ECL_MC->cd();
    c_eff_ECL_MC->SetRightMargin(0.15);
    c_eff_ECL_MC->SetFillColor(0);
    c_eff_ECL_MC->SetFrameFillColor(0);
    eff_ECL_MC->SetStats(false);
    eff_ECL_MC->GetZaxis()->SetTitle("#epsilon_{E} (MC)");
    DrawValidTH2D(eff_ECL_MC, nullptr, true);
    c_eff_ECL_MC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_ECL_MC.png").c_str());
    c_eff_ECL_MC->Print((std::string(argv[5]) + "/" + plot_name + "_eff_ECL_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_ECL_MC;

    // trigger eff for MC
    TCanvas* c_eff_trigger_MC = new TCanvas("c_eff_trigger_MC", "", 1400, 880);
    c_eff_trigger_MC->cd();
    c_eff_trigger_MC->SetRightMargin(0.15);
    c_eff_trigger_MC->SetFillColor(0);
    c_eff_trigger_MC->SetFrameFillColor(0);
    eff_trigger_MC->SetStats(false);
    eff_trigger_MC->GetZaxis()->SetTitle("Trigger efficiency");
    DrawValidTH2D(eff_trigger_MC, nullptr, true);
    c_eff_trigger_MC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_trigger_MC.png").c_str());
    c_eff_trigger_MC->Print((std::string(argv[5]) + "/" + plot_name + "_eff_trigger_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_trigger_MC;

    // 1-inefficiency estimate for MC
    TCanvas* c_eff_trigger_1ineff_MC = new TCanvas("c_eff_trigger_1ineff_MC", "", 1400, 880);
    c_eff_trigger_1ineff_MC->cd();
    c_eff_trigger_1ineff_MC->SetRightMargin(0.15);
    c_eff_trigger_1ineff_MC->SetFillColor(0);
    c_eff_trigger_1ineff_MC->SetFrameFillColor(0);
    eff_trigger_1ineff_MC->SetStats(false);
    eff_trigger_1ineff_MC->GetZaxis()->SetTitle("Trigger efficiency (1-inefficiency, MC)");
    DrawValidTH2D(eff_trigger_1ineff_MC, nullptr, true);
    c_eff_trigger_1ineff_MC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_trigger_1ineff_MC.png").c_str());
    c_eff_trigger_1ineff_MC->Print((std::string(argv[5]) + "/" + plot_name + "_eff_trigger_1ineff_MC.pdf").c_str(), "pdf Portrait");
    delete c_eff_trigger_1ineff_MC;

    // 1-inefficiency estimate for data
    TCanvas* c_eff_trigger_1ineff_data = new TCanvas("c_eff_trigger_1ineff_data", "", 1400, 880);
    c_eff_trigger_1ineff_data->cd();
    c_eff_trigger_1ineff_data->SetRightMargin(0.15);
    c_eff_trigger_1ineff_data->SetFillColor(0);
    c_eff_trigger_1ineff_data->SetFrameFillColor(0);
    eff_trigger_1ineff_data->SetStats(false);
    eff_trigger_1ineff_data->GetZaxis()->SetTitle("Trigger efficiency (1-inefficiency, data)");
    DrawValidTH2D(eff_trigger_1ineff_data, nullptr, true);
    c_eff_trigger_1ineff_data->SaveAs((std::string(argv[5]) + "/" + plot_name + "_eff_trigger_1ineff_data.png").c_str());
    c_eff_trigger_1ineff_data->Print((std::string(argv[5]) + "/" + plot_name + "_eff_trigger_1ineff_data.pdf").c_str(), "pdf Portrait");
    delete c_eff_trigger_1ineff_data;

    // r CDC
    TCanvas* c_r_CDC = new TCanvas("c_r_CDC", "", 1400, 880);
    c_r_CDC->cd();
    c_r_CDC->SetRightMargin(0.15);
    r_CDC->SetStats(false);
    r_CDC->GetZaxis()->SetTitle("r_{C}");
    DrawValidTH2D(r_CDC, valid_category_weight);
    c_r_CDC->SaveAs((std::string(argv[5]) + "/" + plot_name + "_r_CDC" + ".png").c_str());
    c_r_CDC->Print((std::string(argv[5]) + "/" + plot_name + "_r_CDC" + ".pdf").c_str(), "pdf Portrait");
    delete c_r_CDC;

    // r ECL
    TCanvas* c_r_ECL = new TCanvas("c_r_ECL", "", 1400, 880);
    c_r_ECL->cd();
    c_r_ECL->SetRightMargin(0.15);
    r_ECL->SetStats(false);
    r_ECL->GetZaxis()->SetTitle("r_{E}");
    DrawValidTH2D(r_ECL, valid_category_weight);
    c_r_ECL->SaveAs((std::string(argv[5]) + "/" + plot_name + "_r_ECL" + ".png").c_str());
    c_r_ECL->Print((std::string(argv[5]) + "/" + plot_name + "_r_ECL" + ".pdf").c_str(), "pdf Portrait");
    delete c_r_ECL;

    // weight both
    TCanvas* c_weight_both = new TCanvas("c_weight_both", "", 1400, 880);
    c_weight_both->cd();
    c_weight_both->SetRightMargin(0.15);
    weight_both->SetStats(false);
    DrawValidTH2D(weight_both, valid_category_weight);
    c_weight_both->SaveAs((std::string(argv[5]) + "/" + plot_name + "_weight_both" + ".png").c_str());
    c_weight_both->Print((std::string(argv[5]) + "/" + plot_name + "_weight_both" + ".pdf").c_str(), "pdf Portrait");
    delete c_weight_both;

    return 0;
}
