#include <stdio.h>
#include <string>
#include <vector>
#include <stdlib.h>
#include <sstream>
#include <iomanip>
#include <format>
#include <algorithm>

#include <TH1.h>
#include <TLatex.h>

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

std::string toStringWithPrecision(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: variable name
    * argv[2]: bin number
    * argv[3]: min value
    * argv[4]: max value
    * argv[5]: input path
    * argv[6]: output path
    * argv[7]: output name
    * argv[8]: signal list (separated by colon)
    * argv[9]: background list (separated by colon)
    * argv[10]: mass
    * argv[11]: lifetime
    * argv[12]: A constant
    * argv[13]: B constant
    */

    double mass = std::stod(argv[10]);
    double life = std::stod(argv[11]);
    int A = std::stoi(argv[12]);
    int B = std::stoi(argv[13]);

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

    std::string variable_name(argv[1] + std::string("_") + std::format("{:g}", mass) + "_" + std::format("{:g}", life) + "_" + std::to_string(A) + "_" + std::to_string(B));
    std::replace(variable_name.begin(), variable_name.end(), '-', 'm');

    std::vector<std::string> signal_list = split(argv[8], ':');
    std::vector<std::string> background_list = split(argv[9], ':');

    double deltaE_peak;
    double deltaE_left_sigma;
    double deltaE_right_sigma;
    double M_peak;
    double M_left_sigma;
    double M_right_sigma;
    double theta;

    ReadResolution((std::string(argv[5]) + "/alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_M_deltaE_result.txt").c_str(), &deltaE_peak, &deltaE_left_sigma, &deltaE_right_sigma, &M_peak, &M_left_sigma, &M_right_sigma, &theta);

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("train_weight", train_weight);
    EventWeights::Register("test_weight", test_weight);

    // define TH1D
    TH1D* signal_train_th = new TH1D("signal_train_th", ("signal train;" + variable_name + ";arbitrary unit").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* signal_test_th = new TH1D("signal_test_th", ("signal test;" + variable_name + ";arbitrary unit").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* background_train_th = new TH1D("background_train_th", ("bkg train;" + variable_name + ";arbitrary unit").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* background_test_th = new TH1D("background_test_th", ("bkg test;" + variable_name + ";arbitrary unit").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));

    // define another TH1D, which is used for KS test. In principle, KS test cannot be used for binned data. To be close to the exact result, we use fine bin width here
    TH1D* signal_train_th_KS = new TH1D("signal_train_th_KS", ("signal train;" + variable_name + ";arbitrary unit").c_str(), 100 * atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* signal_test_th_KS = new TH1D("signal_test_th_KS", ("signal test;" + variable_name + ";arbitrary unit").c_str(), 100 * atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* background_train_th_KS = new TH1D("background_train_th_KS", ("bkg train;" + variable_name + ";arbitrary unit").c_str(), 100 * atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* background_test_th_KS = new TH1D("background_test_th_KS", ("bkg test;" + variable_name + ";arbitrary unit").c_str(), 100 * atoi(argv[2]), atof(argv[3]), atof(argv[4]));

    // signal train
    Loader loader_signal_train("tau_lfv");
    for (int i = 0; i < signal_list.size(); i++) loader_signal_train.Load((argv[5] + std::string("/") + signal_list.at(i) + std::string("/final_output_train_after_application/")).c_str(), ("alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_").c_str(), signal_list.at(i).c_str());
    loader_signal_train.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_signal_train.AddWeight("train_weight");
    loader_signal_train.Cut(("(" + std::to_string(deltaE_peak - 5 * deltaE_left_sigma) + "< deltaE) && (deltaE < " + std::to_string(deltaE_peak + 5 * deltaE_right_sigma) + ")").c_str());
    loader_signal_train.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    loader_signal_train.Cut(("(" + std::to_string(mass - M_left_cut_value) + "< extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc <" + std::to_string(mass + M_right_cut_value) + ")").c_str());
    loader_signal_train.FillTH1D(signal_train_th, variable_name);
    loader_signal_train.FillTH1D(signal_train_th_KS, variable_name);
    loader_signal_train.end();

    // signal test
    Loader loader_signal_test("tau_lfv");
    for (int i = 0; i < signal_list.size(); i++) loader_signal_test.Load((argv[5] + std::string("/") + signal_list.at(i) + std::string("/final_output_test_after_application/")).c_str(), ("alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_").c_str(), signal_list.at(i).c_str());
    loader_signal_test.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_signal_test.AddWeight("test_weight");
    loader_signal_test.Cut(("(" + std::to_string(deltaE_peak - 5 * deltaE_left_sigma) + "< deltaE) && (deltaE < " + std::to_string(deltaE_peak + 5 * deltaE_right_sigma) + ")").c_str());
    loader_signal_test.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    loader_signal_test.Cut(("(" + std::to_string(mass - M_left_cut_value) + "< extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc <" + std::to_string(mass + M_right_cut_value) + ")").c_str());
    loader_signal_test.FillTH1D(signal_test_th, variable_name);
    loader_signal_test.FillTH1D(signal_test_th_KS, variable_name);
    loader_signal_test.end();

    // background train
    Loader loader_background_train("tau_lfv");
    for (int i = 0; i < background_list.size(); i++) loader_background_train.Load((argv[5] + std::string("/") + background_list.at(i) + std::string("/final_output_train_after_application/")).c_str(), "root", background_list.at(i).c_str());
    loader_background_train.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_background_train.AddWeight("train_weight");
    loader_background_train.Cut(("(" + std::to_string(deltaE_peak - 5 * deltaE_left_sigma) + "< deltaE) && (deltaE < " + std::to_string(deltaE_peak + 5 * deltaE_right_sigma) + ")").c_str());
    loader_background_train.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    loader_background_train.Cut(("(" + std::to_string(mass - M_left_cut_value) + "< extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc <" + std::to_string(mass + M_right_cut_value) + ")").c_str());
    loader_background_train.FillTH1D(background_train_th, variable_name);
    loader_background_train.FillTH1D(background_train_th_KS, variable_name);
    loader_background_train.end();

    // background test
    Loader loader_background_test("tau_lfv");
    for (int i = 0; i < background_list.size(); i++) loader_background_test.Load((argv[5] + std::string("/") + background_list.at(i) + std::string("/final_output_test_after_application/")).c_str(), "root", background_list.at(i).c_str());
    loader_background_test.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_background_test.AddWeight("test_weight");
    loader_background_test.Cut(("(" + std::to_string(deltaE_peak - 5 * deltaE_left_sigma) + "< deltaE) && (deltaE < " + std::to_string(deltaE_peak + 5 * deltaE_right_sigma) + ")").c_str());
    loader_background_test.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    loader_background_test.Cut(("(" + std::to_string(mass - M_left_cut_value) + "< extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc <" + std::to_string(mass + M_right_cut_value) + ")").c_str());
    loader_background_test.FillTH1D(background_test_th, variable_name);
    loader_background_test.FillTH1D(background_test_th_KS, variable_name);
    loader_background_test.end();


    // draw and KS test
    double factor = 1.0;

    signal_train_th->Scale(factor / signal_train_th->Integral(), "width");
    signal_test_th->Scale(factor / signal_test_th->Integral(), "width");
    background_train_th->Scale(factor / background_train_th->Integral(), "width");
    background_test_th->Scale(factor / background_test_th->Integral(), "width");

    // set color (BKG: kRed, SIGNAL: kBlue)
    // solid line: test, histogram: traing
    signal_train_th->SetFillStyle(3004);
    signal_train_th->SetLineColor(kBlue);
    signal_train_th->SetFillColor(kBlue);

    signal_test_th->SetMarkerStyle(kFullCircle);
    signal_test_th->SetLineColor(kBlue);
    signal_test_th->SetMarkerColor(kBlue);
    signal_test_th->SetLineWidth(1);

    background_train_th->SetFillStyle(3005);
    background_train_th->SetLineColor(kRed);
    background_train_th->SetFillColor(kRed);

    background_test_th->SetMarkerStyle(kFullCircle);
    background_test_th->SetLineColor(kRed);
    background_test_th->SetMarkerColor(kRed);
    background_test_th->SetLineWidth(1);

    double p_value_signal = signal_test_th_KS->KolmogorovTest(signal_train_th_KS);
    double p_value_background = background_test_th_KS->KolmogorovTest(background_train_th_KS);

    gStyle->SetOptStat(0);

    TCanvas* c_temp = new TCanvas("c", "", 600, 600); c_temp->cd();
    c_temp->SetLeftMargin(0.14); c_temp->SetBottomMargin(0.14); c_temp->SetRightMargin(0.05);

    double background_train_th_max = background_train_th->GetMaximum();
    double signal_train_th_max = signal_train_th->GetMaximum();

    if (background_train_th_max > signal_train_th_max) background_train_th->SetMaximum(1.40 * background_train_th_max);
    else background_train_th->SetMaximum(1.40 * signal_train_th_max);

    background_train_th->SetTitle(""); signal_train_th->SetTitle("");
    background_test_th->SetTitle(""); signal_test_th->SetTitle("");

    background_train_th->GetXaxis()->SetTitle("BDT1 output"); background_train_th->GetYaxis()->SetTitle("Density");
    background_train_th->GetXaxis()->SetLabelSize(0.045); background_train_th->GetXaxis()->SetTitleSize(0.05); background_train_th->GetXaxis()->SetTitleOffset(1.1);
    background_train_th->GetYaxis()->SetLabelSize(0.045); background_train_th->GetYaxis()->SetTitleSize(0.05); background_train_th->GetYaxis()->SetTitleOffset(1.2);

    background_train_th->Draw("Hist"); signal_train_th->Draw("HistSAME");
    background_test_th->Draw("AP SAME"); signal_test_th->Draw("AP SAME");

    TLegend* legend = new TLegend(0.94, 0.9, 0.6, 0.6);
    legend->AddEntry(signal_train_th, "signal train", "f");
    legend->AddEntry(signal_test_th, "signal test", "lpe");
    legend->AddEntry(background_train_th, "background train", "f");
    legend->AddEntry(background_test_th, "background test", "lpe");
    legend->SetFillStyle(0); legend->SetLineWidth(0); legend->SetTextSize(0.04);
    legend->Draw();

    c_temp->SaveAs((std::string(argv[6]) + "/no_pvalue_" + std::string(argv[7])).c_str());
    c_temp->Print((std::string(argv[6]) + "/no_pvalue_" + std::string(argv[7]).substr(0, std::string(argv[7]).find_last_of('.')) + ".pdf").c_str(), "pdf Portrait");

    TLatex latex_pvalue;
    latex_pvalue.SetNDC();
    latex_pvalue.SetTextSize(0.04);
    latex_pvalue.DrawLatex(0.15, 0.85, ("p-value = " + toStringWithPrecision(p_value_signal, 3) + " (signal)").c_str());
    latex_pvalue.DrawLatex(0.15, 0.8, ("p-value = " + toStringWithPrecision(p_value_background, 3) + " (bkg)").c_str());

    c_temp->SaveAs((std::string(argv[6]) + "/" + std::string(argv[7])).c_str());
    c_temp->Print((std::string(argv[6]) + "/" + std::string(argv[7]).substr(0, std::string(argv[7]).find_last_of('.')) + ".pdf").c_str(), "pdf Portrait");

    return 0;
}