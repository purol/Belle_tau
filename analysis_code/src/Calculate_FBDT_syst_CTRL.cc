#include <stdio.h>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

#include "TH1D.h"
#include "TFile.h"
#include "TCanvas.h"
#include "TPad.h"
#include "THStack.h"
#include "TLegend.h"
#include "TGraphErrors.h"
#include "TLine.h"
#include "TLatex.h"
#include "TROOT.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"
#include "QQbarScale.h"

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


std::string toStringWithPrecision(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

void DrawQQbarScale(const TH1D& data_, const TH1D& nonqq_, const TH1D& qq_, double scale_, double constant_, double fitted_scale_, double fitted_constant_, const std::string& filename_) {
    TH1D data(data_); data.SetDirectory(nullptr);
    TH1D nonqq(nonqq_); nonqq.SetDirectory(nullptr);
    TH1D qq(qq_); qq.SetDirectory(nullptr);
    TH1D total(nonqq_); total.SetDirectory(nullptr);
    qq.Scale(scale_);
    total.Add(&qq);
    data.SetStats(false); total.SetStats(false);
    nonqq.SetFillColor(kAzure - 9); nonqq.SetLineColor(kAzure + 2);
    qq.SetFillColor(kOrange - 2); qq.SetLineColor(kOrange + 7);
    data.SetMarkerStyle(20); data.SetMarkerSize(0.7); data.SetLineColor(kBlack);
    total.SetFillColor(kGray + 2); total.SetFillStyle(3004); total.SetMarkerSize(0);

    TCanvas* canvas = new TCanvas("qqbar_canvas", "", 900, 850);
    TPad* upper = new TPad("qqbar_upper", "", 0.0, 0.30, 1.0, 1.0);
    TPad* lower = new TPad("qqbar_lower", "", 0.0, 0.0, 1.0, 0.30);
    upper->SetBottomMargin(0.02); upper->SetLeftMargin(0.15);
    lower->SetTopMargin(0.03); lower->SetBottomMargin(0.30); lower->SetLeftMargin(0.15);
    upper->Draw(); lower->Draw(); upper->cd(); upper->SetLogy(false);
    THStack stack("qqbar_stack", ";cosTBTO;Weighted events / bin");
    stack.Add(&nonqq); stack.Add(&qq);
    stack.Draw("HIST");
    double maximum = 0.0;
    // Use the same axes for the before and after plots.
    for (int bin = 1; bin <= data.GetNbinsX(); bin++) {
        const double upper_scale = std::max(1.0, fitted_scale_);
        const double MC = nonqq_.GetBinContent(bin) + upper_scale * qq_.GetBinContent(bin);
        const double error = std::hypot(nonqq_.GetBinError(bin), upper_scale * qq_.GetBinError(bin));
        maximum = std::max(maximum, std::max(data.GetBinContent(bin) + data.GetBinError(bin), MC + error));
    }
    stack.SetMinimum(0.0); stack.SetMaximum(1.35 * maximum);
    stack.GetXaxis()->SetLabelSize(0.0);
    total.Draw("E2 SAME"); data.Draw("E1 SAME");
    TLegend* legend = new TLegend(0.15, 0.69, 0.49, 0.89);
    legend->SetBorderSize(0); legend->SetFillStyle(0);
    legend->AddEntry(&data, "Data", "lep"); legend->AddEntry(&qq, "q#bar{q}", "f");
    legend->AddEntry(&nonqq, "Other MC (including control)", "f"); legend->AddEntry(&total, "MC statistics (scale fixed)", "f");
    legend->Draw();
    TLatex text;
    text.SetNDC(); text.SetTextSize(0.032);
    text.DrawLatex(0.54, 0.86, ("s_{q#bar{q}} = " + toStringWithPrecision(scale_, 4)).c_str());
    std::string constant_title;
    if (filename_.find("_before_scaleqq") != std::string::npos) {
        constant_title = "Integral data/MC = ";
    }
    else {
        constant_title = "Fitted data/MC = ";
    }
    text.DrawLatex(0.54, 0.81, (constant_title + toStringWithPrecision(constant_, 4)).c_str());

    lower->cd(); lower->SetLogy(false);
    TH1D frame(total);
    frame.SetDirectory(nullptr); frame.Reset(); frame.SetStats(false);
    frame.SetTitle(";cosTBTO;Data / MC");
    frame.GetXaxis()->SetTitleSize(0.11); frame.GetXaxis()->SetLabelSize(0.09);
    frame.GetYaxis()->SetTitleSize(0.09); frame.GetYaxis()->SetLabelSize(0.08); frame.GetYaxis()->SetTitleOffset(0.5); frame.GetYaxis()->SetNdivisions(505);
    TGraphErrors ratio;
    ratio.SetMarkerStyle(20); ratio.SetMarkerSize(0.7);
    const double before_constant = data_.Integral() / (nonqq_.Integral() + qq_.Integral());
    double ratio_max = std::max(2.0, 1.3 * std::max(before_constant, fitted_constant_));
    for (double display_scale : { 1.0, fitted_scale_ }) {
        for (int bin = 1; bin <= data.GetNbinsX(); bin++) {
            const double MC = nonqq_.GetBinContent(bin) + display_scale * qq_.GetBinContent(bin);
            if (MC <= 0.0) continue;
            const double value = data.GetBinContent(bin) / MC;
            const double MC_error = std::hypot(nonqq_.GetBinError(bin), display_scale * qq_.GetBinError(bin));
            const double error = std::hypot(data.GetBinError(bin) / MC, value * MC_error / MC);
            ratio_max = std::max(ratio_max, 1.15 * (value + error));
        }
    }
    for (int bin = 1; bin <= data.GetNbinsX(); bin++) {
        const double MC = total.GetBinContent(bin);
        if (MC <= 0.0) continue;
        const double value = data.GetBinContent(bin) / MC;
        const double error = std::hypot(data.GetBinError(bin) / MC, value * total.GetBinError(bin) / MC);
        const int point = ratio.GetN();
        ratio.SetPoint(point, data.GetBinCenter(bin), value);
        ratio.SetPointError(point, 0.0, error);
    }
    frame.SetMinimum(0.0); frame.SetMaximum(ratio_max); frame.Draw("AXIS");
    TLine constant(frame.GetXaxis()->GetXmin(), constant_, frame.GetXaxis()->GetXmax(), constant_);
    constant.SetLineColor(kRed + 1); constant.SetLineStyle(2); constant.Draw(); ratio.Draw("P SAME");
    canvas->SaveAs(filename_.c_str());
    delete legend;
    delete canvas;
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
    */

    if (argc != 12) {
        printf("11 arguments are required.\n");
        return 1;
    }

    gROOT->SetBatch(true);
    // Invalidate the previous scale file before starting a new fit.
    const std::string scale_filename = std::string(argv[5]) + "/QQbarScale.csv";
    FILE* scale_fp = fopen(scale_filename.c_str(), "w");
    if (scale_fp == nullptr) {
        printf("Cannot open %s\n", scale_filename.c_str());
        return 1;
    }
    fprintf(scale_fp, "%s\n", QQbarScaleHeader());
    fclose(scale_fp);

    std::string nominal_path = argv[1];
    std::string control_path = argv[3];
    std::vector<std::string> MC_list = split(argv[7], ':');
    std::vector<std::string> data_list = split(argv[8], ':');

    // get nominal BDT cuts and signal region
    ReadFOM((nominal_path + "/GridSearch_one/FOM.log").c_str(), &BDT_cut_1);
    ReadFOM((nominal_path + "/GridSearch_two/FOM.log").c_str(), &BDT_cut_2);
    ReadABCDBoundary((nominal_path + "/ABCD_boundary.txt").c_str(), { BDT_cut_1, BDT_cut_2 }, &sideband_BDT_cut_1, &sideband_BDT_cut_2);
    double theta;

    ReadResolution((nominal_path + "/M_deltaE_result.txt").c_str(), &deltaE_peak, &deltaE_left_sigma, &deltaE_right_sigma, &M_peak, &M_left_sigma, &M_right_sigma, &theta);
    M_size = sizeM;
    std::string cut_region = GetBCSCut(deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma);
    std::vector<std::string> BDT_names = { "BDT_output_1", "BDT_output_2" };

    // get trigger correction
    std::vector<std::string> trigger_variables = split(argv[11], ':');
    if (trigger_variables.size() != 2 || trigger_variables.at(0).empty() || trigger_variables.at(1).empty() || trigger_variables.at(0) == trigger_variables.at(1)) {
        printf("Two different trigger variables are required.\n");
        return 1;
    }
    EventWeight trigger_weight(
        argv[10],
        { {"sample", "sample_min", "sample_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"} },
        "weight",
        true
    );
    EventWeights::Register("trigger_weight", trigger_weight);

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("muonID_01_prompt", muonID_01_prompt);
    EventWeights::Register("muonID_01_prompt_fromPion", muonID_01_prompt_fromPion);
    EventWeights::Register("muonID_05_prompt", muonID_05_prompt);
    EventWeights::Register("muonID_05_prompt_fromPion", muonID_05_prompt_fromPion);
    EventWeights::Register("pionID_09_prompt", pionID_09_prompt);
    EventWeights::Register("pionID_09_prompt_fromKaon", pionID_09_prompt_fromKaon);

    // signal MC
    TH1D before_BDT("before_BDT", ";bin index;", 8, 0.5, 8.5);
    TH1D after_BDT("after_BDT", ";bin index;", 8, 0.5, 8.5);
    Loader loader_signal("tau_lfv");
    loader_signal.Load((nominal_path + "/" + argv[6] + "/" + argv[2]).c_str(), "root", argv[6]);
    loader_signal.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_signal.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)} });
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
    double qqbar_scale[2], data_MC_constant[2], fit_chi2[2];
    int fit_ndf[2], fit_bins[2], fit_status[2];
    std::string scale_var1[2], scale_var2[2];
    const int cosTBTO_nbins = 100;
    const double cosTBTO_min = 0.0, cosTBTO_max = 0.98;
    const std::string cosTBTO_name = "cosTBTO__bocleanMask__bc";
    TFile scale_output((std::string(argv[5]) + "/QQbarScale.root").c_str(), "RECREATE");
    if (scale_output.IsZombie()) {
        printf("Cannot create QQbarScale.root\n");
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        std::string weight_name = "weight_" + regions.at(i) + "_2D_CTRL";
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

        TH1D FBDT_qq("FBDT_qq", ";BDT output;arbitrary unit", 100, BDT_bins);
        TH1D FBDT_nonqq("FBDT_nonqq", ";BDT output;arbitrary unit", 100, BDT_bins);
        TH1D cosTBTO_data("cosTBTO_data", ";cosTBTO;Weighted events / bin", cosTBTO_nbins, cosTBTO_min, cosTBTO_max);
        TH1D cosTBTO_qq("cosTBTO_qq", ";cosTBTO;Weighted events / bin", cosTBTO_nbins, cosTBTO_min, cosTBTO_max);
        TH1D cosTBTO_nonqq("cosTBTO_nonqq", ";cosTBTO;Weighted events / bin", cosTBTO_nbins, cosTBTO_min, cosTBTO_max);
        for (TH1D* hist : { &FBDT_MC, &FBDT_data, &FBDT_qq, &FBDT_nonqq, &cosTBTO_data, &cosTBTO_qq, &cosTBTO_nonqq }) {
            hist->SetDirectory(nullptr);
            hist->Sumw2();
        }

        // control MC: split the fully corrected sample before fitting qqbar
        for (int group = 0; group < 2; group++) {
            Loader loader_MC("tau_lfv");
            for (int j = 0; j < MC_list.size(); j++) loader_MC.Load((control_path + "/" + MC_list.at(j) + "/" + argv[4]).c_str(), "root", MC_list.at(j).c_str());
            if (group == 1) {
                loader_MC.Cut(GetQQbarSelection().c_str());
            }
            else {
                loader_MC.Cut(("(" + GetQQbarSelection() + ") == 0").c_str());
            }
            loader_MC.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
            loader_MC.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)} });
            loader_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
            loader_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
            loader_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
            loader_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
            loader_MC.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
            loader_MC.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
            loader_MC.AddWeight(weight_name.c_str(), { {var1, var1}, {var2, var2} });
            if (group == 1) {
                loader_MC.FillTH1D(&FBDT_qq, BDT_names.at(i));
                loader_MC.FillTH1D(&cosTBTO_qq, cosTBTO_name);
            }
            else {
                loader_MC.FillTH1D(&FBDT_nonqq, BDT_names.at(i));
                loader_MC.FillTH1D(&cosTBTO_nonqq, cosTBTO_name);
            }
            loader_MC.end();
        }

        // control data
        Loader loader_data("tau_lfv");
        for (int j = 0; j < data_list.size(); j++) loader_data.Load((control_path + "/" + data_list.at(j) + "/" + argv[4]).c_str(), "root", data_list.at(j).c_str());
        loader_data.AddWeight(weight_name.c_str(), { {var1, var1}, {var2, var2} });
        loader_data.FillTH1D(&FBDT_data, BDT_names.at(i));
        loader_data.FillTH1D(&cosTBTO_data, cosTBTO_name);
        loader_data.end();

        // fit data = constant * (nonqq + scale * qq), before the BDT cut
        bool fit_valid = FitQQbarScale(&cosTBTO_data, &cosTBTO_nonqq, &cosTBTO_qq, &qqbar_scale[i], &data_MC_constant[i], &fit_chi2[i], &fit_ndf[i], &fit_bins[i], &fit_status[i]);
        scale_var1[i] = var1;
        scale_var2[i] = var2;
        printf("[qqbar scale] %s: scale=%.17g, constant=%.17g, chi2=%.17g, ndf=%d, status=%d\n", regions.at(i).c_str(), qqbar_scale[i], data_MC_constant[i], fit_chi2[i], fit_ndf[i], fit_status[i]);
        if (!fit_valid) {
            printf("Cannot determine a valid qqbar scale for %s\n", regions.at(i).c_str());
            return 1;
        }

        FBDT_MC.Add(&FBDT_nonqq);
        FBDT_MC.Add(&FBDT_qq);
        scale_output.cd();
        FBDT_MC.Write(("FBDT_" + regions.at(i) + "_before_scaleqq").c_str());
        FBDT_qq.Write(("FBDT_" + regions.at(i) + "_qq").c_str());
        FBDT_nonqq.Write(("FBDT_" + regions.at(i) + "_nonqq").c_str());
        FBDT_data.Write(("FBDT_" + regions.at(i) + "_data").c_str());
        cosTBTO_data.Write(("cosTBTO_" + regions.at(i) + "_data").c_str());
        cosTBTO_qq.Write(("cosTBTO_" + regions.at(i) + "_qq").c_str());
        cosTBTO_nonqq.Write(("cosTBTO_" + regions.at(i) + "_nonqq").c_str());
        TH1D cosTBTO_MC(cosTBTO_nonqq);
        cosTBTO_MC.SetDirectory(nullptr); cosTBTO_MC.Add(&cosTBTO_qq);
        cosTBTO_MC.Write(("cosTBTO_" + regions.at(i) + "_before_scaleqq").c_str());
        DrawQQbarScale(cosTBTO_data, cosTBTO_nonqq, cosTBTO_qq, 1.0, cosTBTO_data.Integral() / cosTBTO_MC.Integral(), qqbar_scale[i], data_MC_constant[i], std::string(argv[5]) + "/cosTBTO_" + regions.at(i) + "_before_scaleqq.png");

        // Keep the fitted scale fixed; propagate histogram statistics only.
        FBDT_MC.Reset();
        FBDT_MC.Add(&FBDT_nonqq);
        FBDT_MC.Add(&FBDT_qq, qqbar_scale[i]);
        cosTBTO_MC.Reset(); cosTBTO_MC.Add(&cosTBTO_nonqq); cosTBTO_MC.Add(&cosTBTO_qq, qqbar_scale[i]);
        scale_output.cd();
        FBDT_MC.Write(("FBDT_" + regions.at(i) + "_after_scaleqq").c_str());
        cosTBTO_MC.Write(("cosTBTO_" + regions.at(i) + "_after_scaleqq").c_str());
        DrawQQbarScale(cosTBTO_data, cosTBTO_nonqq, cosTBTO_qq, qqbar_scale[i], data_MC_constant[i], qqbar_scale[i], data_MC_constant[i], std::string(argv[5]) + "/cosTBTO_" + regions.at(i) + "_after_scaleqq.png");

        // high and low BDT efficiencies use the same pre-BDT denominator
        const int bin_A = 4 * i + 1;
        int upper_bin = FBDT_MC.GetNbinsX() + 1;
        CalculateFBDTEfficiency(&FBDT_MC, &FBDT_data, before_BDT.Integral(bin_A, bin_A + 1), after_BDT.Integral(bin_A, bin_A + 1), &upper_bin, &control_BDT_cut_high[i], &target_efficiency_high[i], &control_efficiency_MC_high[i], &control_efficiency_data_high[i], &efficiency_ratio_high[i], &efficiency_ratio_error_high[i]);
        CalculateFBDTEfficiency(&FBDT_MC, &FBDT_data, before_BDT.Integral(bin_A, bin_A + 1), after_BDT.Integral(bin_A + 2, bin_A + 3), &upper_bin, &control_BDT_cut_low[i], &target_efficiency_low[i], &control_efficiency_MC_low[i], &control_efficiency_data_low[i], &efficiency_ratio_low[i], &efficiency_ratio_error_low[i]);
    }

    scale_output.Close();
    scale_fp = fopen(scale_filename.c_str(), "w");
    if (scale_fp == nullptr) {
        printf("Cannot open %s\n", scale_filename.c_str());
        return 1;
    }
    fprintf(scale_fp, "%s\n", QQbarScaleHeader());
    for (int i = 0; i < 2; i++) {
        fprintf(scale_fp, "%d,weight_%s_2D_CTRL,%s,%s,%.17g,%.17g,%d,%d,%.17g,%.17g,%.17g,%d,%d,1\n", i + 1, regions.at(i).c_str(), scale_var1[i].c_str(), scale_var2[i].c_str(), cosTBTO_min, cosTBTO_max, cosTBTO_nbins, fit_bins[i], qqbar_scale[i], data_MC_constant[i], fit_chi2[i], fit_ndf[i], fit_status[i]);
    }
    fclose(scale_fp);

    // stat_err is conditional on the fitted qqbar scale; no fit uncertainty is added.
    // print result
    std::string output_filename = std::string(argv[5]) + "/FBDTSyst.csv";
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
