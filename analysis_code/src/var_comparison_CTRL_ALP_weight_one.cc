#include <stdio.h>
#include <string>
#include <vector>
#include <map>
#include <format>
#include <algorithm>
#include <stdlib.h>
#include <sstream>
#include <iomanip>

#include <TH1.h>
#include <TLatex.h>

#include "Loader.h"
#include "TriggerCorrection.h"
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
    * argv[5]: input1 path
    * argv[6]: input2 path
    * argv[7]: output path
    * argv[8]: output name
    * argv[9]: sample1 list (separated by colon)
    * argv[10]: sample2 list (separated by colon)
    * argv[11]: sample1 lable
    * argv[12]: sample2 lable
    * argv[13]: {none|ratio}
    * argv[14]: M_deltaE path for tau -> a mu decay
    * argv[15]: M weight path
    * argv[16]: trigger weight path (CSV)
    * argv[17]: trigger variables (separated by colon)
    * argv[18]: mass
    * argv[19]: lifetime
    * argv[20]: A constant
    * argv[21]: B constant
    */

    if (argc != 22) {
        printf("21 arguments are required.\n");
        return 1;
    }

    bool ThereIsRatio = false;
    if(std::string(argv[13]) == "") ThereIsRatio = false;
    else if(std::string(argv[13]) == "none") ThereIsRatio = false;
    if(std::string(argv[13]) == "ratio") ThereIsRatio = true;

    double mass = std::stod(argv[18]);
    double life = std::stod(argv[19]);
    int A = std::stoi(argv[20]);
    int B = std::stoi(argv[21]);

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

    double deltaE_peak;
    double deltaE_left_sigma;
    double deltaE_right_sigma;
    double M_peak;
    double M_left_sigma;
    double M_right_sigma;
    double theta;

    ReadResolution((std::string(argv[14]) + "/alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_M_deltaE_result.txt").c_str(), &deltaE_peak, &deltaE_left_sigma, &deltaE_right_sigma, &M_peak, &M_left_sigma, &M_right_sigma, &theta);

    FILE* fp = fopen((std::string(argv[15]) + "/weight_one_2D_CTRL_" + std::string(argv[18]) + "_" + std::string(argv[19]) + "_" + std::string(argv[20]) + "_" + std::string(argv[21]) + "_info.txt").c_str(), "r");
    std::vector<std::string> compare_variables;
    double temp_double;
    char temp_char[100];
    fscanf(fp, "%lf", &temp_double);
    fscanf(fp, "%lf", &temp_double);
    fscanf(fp, "%s", temp_char); compare_variables.push_back(temp_char);
    fscanf(fp, "%s", temp_char); compare_variables.push_back(temp_char);
    fclose(fp);

    // get trigger correction
    std::vector<std::string> trigger_variables = split(argv[17], ':');
    if (trigger_variables.size() != 2 || trigger_variables.at(0).empty() || trigger_variables.at(1).empty() || trigger_variables.at(0) == trigger_variables.at(1)) {
        printf("Two different trigger variables are required.\n");
        return 1;
    }
    trigger_variables.push_back("extraInfo__boALP_distance__bc");
    EventWeight trigger_weight(
        argv[16],
        { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"}, {trigger_variables.at(2), trigger_variables.at(2) + "_min", trigger_variables.at(2) + "_max"} },
        "weight",
        true
    );
    EventWeights::Register("trigger_weight", trigger_weight);

    EventWeight CTRL_weight(
        std::string(argv[15]) + "/weight_one_2D_CTRL_" + std::string(argv[18]) + "_" + std::string(argv[19]) + "_" + std::string(argv[20]) + "_" + std::string(argv[21]) + ".csv",
        { {compare_variables.at(0), compare_variables.at(0) + "_min", compare_variables.at(0) + "_max"}, {compare_variables.at(1), compare_variables.at(1) + "_min", compare_variables.at(1) + "_max"} },
        "weight",
        true
    );
    EventWeights::Register("CTRL_weight", CTRL_weight);
    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("muonID_01_ALP", muonID_01_ALP);
    EventWeights::Register("muonID_01_ALP_fromPion", muonID_01_ALP_fromPion);
    EventWeights::Register("muonID_05_ALP", muonID_05_ALP);
    EventWeights::Register("muonID_05_ALP_fromPion", muonID_05_ALP_fromPion);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);
    EventWeights::Register("pionID_09_ALP", pionID_09_ALP);
    EventWeights::Register("pionID_09_ALP_fromKaon", pionID_09_ALP_fromKaon);

    std::string variable_name(argv[1]);

    std::string BDT_suffix = std::string("_") + argv[18] + "_" + argv[19] + "_" + argv[20] + "_" + argv[21];
    std::replace(BDT_suffix.begin(), BDT_suffix.end(), '-', 'm');

    const std::map<std::string, std::string> axis_titles = {
        {"BDT_output_1", "#it{O}_{BDT1}"},
        {"BDT_output_2", "#it{O}_{BDT2}"},
        {"BDT_output_1" + BDT_suffix, "#it{O}_{BDT1}"},
        {"BDT_output_2" + BDT_suffix, "#it{O}_{BDT2}"}
    };

    std::string axis_title = variable_name;

    auto it = axis_titles.find(variable_name);

    if (it != axis_titles.end()) axis_title = it->second;

    std::vector<std::string> sample1_list = split(argv[9], ':');
    std::vector<std::string> sample2_list = split(argv[10], ':');

    // define TH1D
    TH1D* sample1_test_th = new TH1D("sample1_test_th", ("sample1 test;" + axis_title + ";Probability density").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));
    TH1D* sample2_test_th = new TH1D("sample2_test_th", ("sample2 test;" + axis_title + ";Probability density").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));

    // define another TH1D for the KS distance. We use a fine bin width here to approximate the KS distance for unbinned data
    TH1D* sample1_test_th_KS = new TH1D("sample1_test_th_KS", ("sample1 test;" + axis_title + ";Probability density").c_str(), 10000, atof(argv[3]), atof(argv[4]));
    TH1D* sample2_test_th_KS = new TH1D("sample2_test_th_KS", ("sample2 test;" + axis_title + ";Probability density").c_str(), 10000, atof(argv[3]), atof(argv[4]));

    // sample1 test
    Loader loader_sample1_test("tau_lfv");
    for (int i = 0; i < sample1_list.size(); i++) loader_sample1_test.Load(argv[5], "root", sample1_list.at(i).c_str());
    loader_sample1_test.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_sample1_test);
    loader_sample1_test.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
    loader_sample1_test.AddWeight("CTRL_weight", { {compare_variables.at(0), compare_variables.at(0)}, {compare_variables.at(1), compare_variables.at(1)} });
    loader_sample1_test.DefineNewVariable("2", "bachelor_pion_index");
    loader_sample1_test.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_sample1_test.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_sample1_test.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_sample1_test.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_sample1_test.FillTH1D(sample1_test_th, variable_name);
    loader_sample1_test.FillTH1D(sample1_test_th_KS, variable_name);
    loader_sample1_test.end();

    // sample2 test (Here, we assume it is tau -> a mu)
    Loader loader_sample2_test("tau_lfv");
    for (int i = 0; i < sample2_list.size(); i++) loader_sample2_test.Load(argv[6], ("alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_").c_str(), sample2_list.at(i).c_str());
    loader_sample2_test.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_sample2_test);
    loader_sample2_test.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
    loader_sample2_test.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "first_muon_index"},  {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_sample2_test.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "first_muon_index"},  {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_sample2_test.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "second_muon_index"},  {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_sample2_test.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "second_muon_index"},  {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_sample2_test.AddWeight("muonID_01_ALP", { {"sample", "MySampleType"}, {"index", "third_muon_index"},  {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_sample2_test.AddWeight("muonID_01_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "third_muon_index"},  {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_sample2_test.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_sample2_test.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_sample2_test.Cut(GetBCSCut(deltaE_peak, deltaE_left_sigma, deltaE_right_sigma, M_peak, M_left_sigma, M_right_sigma).c_str());
    loader_sample2_test.Cut(("(" + std::to_string(mass - M_left_cut_value) + "< extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc <" + std::to_string(mass + M_right_cut_value) + ")").c_str());
    loader_sample2_test.RandomBCS();
    loader_sample2_test.IsBCSValid();
    loader_sample2_test.Cut(("(" + std::to_string(M_peak - 20 * M_left_sigma) + "< M) && (M < " + std::to_string(M_peak + 20 * M_right_sigma) + ")").c_str());
    loader_sample2_test.Cut(("(" + std::to_string(deltaE_peak - 5 * deltaE_left_sigma) + "< deltaE) && (deltaE < " + std::to_string(deltaE_peak + 5 * deltaE_right_sigma) + ")").c_str());
    loader_sample2_test.FillTH1D(sample2_test_th, variable_name);
    loader_sample2_test.FillTH1D(sample2_test_th_KS, variable_name);
    loader_sample2_test.end();


    // draw and calculate the KS distance
    double factor = 1.0;

    sample1_test_th->Scale(factor / sample1_test_th->Integral(), "width");
    sample2_test_th->Scale(factor / sample2_test_th->Integral(), "width");

    // set color (sample1: kBlue, sample2: kRed)
    sample1_test_th->SetFillStyle(3004);
    sample1_test_th->SetLineColor(kBlue);
    sample1_test_th->SetFillColor(kBlue);

    sample2_test_th->SetFillStyle(3005);
    sample2_test_th->SetLineColor(kRed);
    sample2_test_th->SetFillColor(kRed);

    double distance = sample2_test_th_KS->KolmogorovTest(sample1_test_th_KS, "M");

    std::string plot_name = std::string(argv[8]);
    const std::size_t extension_pos = plot_name.find_last_of('.');
    if (extension_pos != std::string::npos) plot_name = plot_name.substr(0, extension_pos);

    gStyle->SetOptStat(0);

    // draw plot
    if(ThereIsRatio){
        TCanvas* c_temp = new TCanvas("c", "", 800, 800); c_temp->cd();

        TPad* pad1 = new TPad("pad1", "pad1", 0.0, 0.3, 1.0, 1.0);
        pad1->SetBottomMargin(0.05); pad1->SetLeftMargin(0.15); pad1->SetGridx(); pad1->Draw(); pad1->cd();

        sample2_test_th->GetXaxis()->SetLabelSize(0.0); sample2_test_th->GetXaxis()->SetTitleSize(0.0);
        sample2_test_th->GetYaxis()->SetTitleSize(0.065); sample2_test_th->GetYaxis()->SetLabelSize(0.06); sample2_test_th->GetYaxis()->SetTitleOffset(0.9);

        double sample1_th_max = sample1_test_th->GetMaximum();
        double sample2_th_max = sample2_test_th->GetMaximum();

        if (sample1_th_max > sample2_th_max) sample2_test_th->SetMaximum(1.40 * sample1_th_max);
        else sample2_test_th->SetMaximum(1.40 * sample2_th_max);

        sample2_test_th->SetTitle(""); sample1_test_th->SetTitle("");

        sample2_test_th->Draw("Hist"); sample1_test_th->Draw("HistSAME");

        TLegend* legend = new TLegend(0.20, 0.60, 0.58, 0.82);
        legend->AddEntry(sample1_test_th, argv[11], "f");
        legend->AddEntry(sample2_test_th, argv[12], "f");
        legend->SetFillStyle(0); legend->SetLineWidth(0); legend->SetTextSize(0.065);
        legend->Draw();

        TLatex latex_distance;
        latex_distance.SetNDC();
        latex_distance.SetTextFont(42);
        latex_distance.SetTextSize(0.06);
        latex_distance.DrawLatex(0.20, 0.83, ("KS distance = " + toStringWithPrecision(distance, 6)).c_str());

        c_temp->cd();
        TPad* pad2 = new TPad("pad2", "pad2", 0.0, 0.0, 1, 0.3);
        pad2->SetTopMargin(0.05); pad2->SetBottomMargin(0.3); pad2->SetLeftMargin(0.15); pad2->SetGridx(); pad2->Draw(); pad2->cd();

        TH1D* ratio_th = new TH1D("ratio", (";" + axis_title + ";ratio").c_str(), atoi(argv[2]), atof(argv[3]), atof(argv[4]));
        ratio_th->Divide(sample1_test_th, sample2_test_th);
        ratio_th->GetXaxis()->SetTitleSize(0.16); ratio_th->GetXaxis()->SetLabelSize(0.12); ratio_th->GetXaxis()->SetTitleOffset(0.8);
        ratio_th->GetYaxis()->SetTitleSize(0.14); ratio_th->GetYaxis()->SetLabelSize(0.12); ratio_th->GetYaxis()->SetTitleOffset(0.4);
        ratio_th->GetYaxis()->SetNdivisions(505);
        ratio_th->Draw();

        c_temp->SetBottomMargin(0.0);
        c_temp->SaveAs((std::string(argv[7]) + "/" + std::string(argv[8])).c_str());
        c_temp->Print((std::string(argv[7]) + "/" + plot_name + ".pdf").c_str(), "pdf Portrait");
    }
    else{
        TCanvas* c_temp = new TCanvas("c", "", 800, 800); c_temp->cd();
        c_temp->SetLeftMargin(0.15); c_temp->SetRightMargin(0.05);
        c_temp->SetBottomMargin(0.15); c_temp->SetTopMargin(0.05);

        sample2_test_th->GetXaxis()->SetTitleSize(0.065); sample2_test_th->GetXaxis()->SetLabelSize(0.045); sample2_test_th->GetXaxis()->SetTitleOffset(1.0);
        sample2_test_th->GetYaxis()->SetTitleSize(0.05); sample2_test_th->GetYaxis()->SetLabelSize(0.045); sample2_test_th->GetYaxis()->SetTitleOffset(1.2);
        sample2_test_th->GetXaxis()->SetNdivisions(505); sample2_test_th->GetXaxis()->SetLabelOffset(0.012);

        double sample1_th_max = sample1_test_th->GetMaximum();
        double sample2_th_max = sample2_test_th->GetMaximum();

        if (sample1_th_max > sample2_th_max) sample2_test_th->SetMaximum(1.40 * sample1_th_max);
        else sample2_test_th->SetMaximum(1.40 * sample2_th_max);

        sample2_test_th->SetTitle(""); sample1_test_th->SetTitle("");

        sample2_test_th->Draw("Hist"); sample1_test_th->Draw("HistSAME");

        TLegend* legend = new TLegend(0.20, 0.60, 0.58, 0.82);
        legend->AddEntry(sample1_test_th, argv[11], "f");
        legend->AddEntry(sample2_test_th, argv[12], "f");
        legend->SetFillStyle(0); legend->SetLineWidth(0); legend->SetTextSize(0.065);
        legend->Draw();

        TLatex latex_distance;
        latex_distance.SetNDC();
        latex_distance.SetTextFont(42);
        latex_distance.SetTextSize(0.045);
        latex_distance.DrawLatex(0.20, 0.86, ("KS distance = " + toStringWithPrecision(distance, 6)).c_str());

        c_temp->SaveAs((std::string(argv[7]) + "/" + std::string(argv[8])).c_str());
        c_temp->Print((std::string(argv[7]) + "/" + plot_name + ".pdf").c_str(), "pdf Portrait");
    }

    return 0;
}
