#include <stdio.h>
#include <cmath>
#include <string>
#include <vector>
#include <map>

#include "TFile.h"
#include "TH1D.h"
#include "TCanvas.h"
#include "TLegend.h"

#include "Loader.h"
#include "TriggerCorrection.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path 1 (sideband)
    * argv[2]: input path 2 (sideband)
    * argv[3]: output path
    * argv[4]: control MC sample
    * argv[5]: background MC list including qqbar (separated by colon)
    * argv[6]: data list (separated by colon)
    * argv[7]: trigger weight path (CSV)
    * argv[8]: trigger variables (separated by colon)
    */

    if (argc != 9) {
        printf("8 arguments are required.\n");
        return 1;
    }

    std::vector<std::string> nonqq_background_list = split(argv[5], ':');
    std::vector<std::string> qq_background_list;
    for (const std::string& type : { "UUBAR", "DDBAR", "SSBAR", "CCBAR", "UDSC" }) {
        std::vector<std::string>::iterator it = std::find(nonqq_background_list.begin(), nonqq_background_list.end(), type);
        if (it != nonqq_background_list.end()) {
            qq_background_list.push_back(std::move(*it));
            nonqq_background_list.erase(it);
        }
    }

    std::vector<std::string> data_list = split(argv[6], ':');
    std::vector<std::string> sample_list = { argv[4] };

    std::vector<std::string> trigger_variables = split(argv[8], ':');
    if (trigger_variables.size() != 2 || trigger_variables.at(0).empty() || trigger_variables.at(1).empty() || trigger_variables.at(0) == trigger_variables.at(1)) {
        printf("Two different trigger variables are required.\n");
        return 1;
    }
    trigger_variables.push_back("extraInfo__boALP_distance__bc");
    EventWeight trigger_weight(
        argv[7],
        { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"}, {trigger_variables.at(2), trigger_variables.at(2) + "_min", trigger_variables.at(2) + "_max"} },
        "weight",
        true
    );
    EventWeights::Register("trigger_weight", trigger_weight);

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("pionID_09_prompt", pionID_09_prompt);
    EventWeights::Register("pionID_09_prompt_fromKaon", pionID_09_prompt_fromKaon);
    EventWeights::Register("pionID_09_ALP", pionID_09_ALP);
    EventWeights::Register("pionID_09_ALP_fromKaon", pionID_09_ALP_fromKaon);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);

    std::vector<std::string> variables = { "M" };

    const std::map<std::string, std::string> axis_titles = {
        {"M", "M [GeV/c^{2}]"}
    };

    std::vector<TH1D*> control_histograms;
    std::vector<TH1D*> qqbar_histograms;
    std::vector<TH1D*> other_background_histograms;
    std::vector<TH1D*> data_histograms;
    for (int i = 0; i < variables.size(); i++) {
        std::string axis_title = variables.at(i);

        auto it = axis_titles.find(variables.at(i));

        if (it != axis_titles.end()) axis_title = it->second;

        double min = 1.75;
        double max = 1.85;
        control_histograms.push_back(new TH1D(("control_" + variables.at(i)).c_str(), (";" + axis_title + ";Number of events").c_str(), 50, min, max));
        qqbar_histograms.push_back(new TH1D(("qqbar_" + variables.at(i)).c_str(), "", 50, min, max));
        other_background_histograms.push_back(new TH1D(("other_background_" + variables.at(i)).c_str(), "", 50, min, max));
        data_histograms.push_back(new TH1D(("data_" + variables.at(i)).c_str(), "", 50, min, max));
        control_histograms.at(i)->SetDirectory(nullptr);
        qqbar_histograms.at(i)->SetDirectory(nullptr);
        other_background_histograms.at(i)->SetDirectory(nullptr);
        data_histograms.at(i)->SetDirectory(nullptr);
        control_histograms.at(i)->Sumw2();
        qqbar_histograms.at(i)->Sumw2();
        other_background_histograms.at(i)->Sumw2();
        data_histograms.at(i)->Sumw2();
    }

    // count yields after PID and trigger corrections, before the 2D weight
    Loader loader_control("tau_lfv");
    for (int i = 0; i < sample_list.size(); i++) loader_control.Load((std::string(argv[1]) + "/" + sample_list.at(i) + "/" + argv[2]).c_str(), "root", sample_list.at(i).c_str());
    loader_control.Cut("(1.75 < M) && (M < 1.85)");
    loader_control.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_control);
    loader_control.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
    loader_control.DefineNewVariable("2", "bachelor_pion_index");
    loader_control.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_control.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_control.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_control.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    for (int j = 0; j < variables.size(); j++) loader_control.FillTH1D(control_histograms.at(j), variables.at(j));
    loader_control.end();

    Loader loader_qqbar("tau_lfv");
    for (int i = 0; i < qq_background_list.size(); i++) loader_qqbar.Load((std::string(argv[1]) + "/" + qq_background_list.at(i) + "/" + argv[2]).c_str(), "root", qq_background_list.at(i).c_str());
    loader_qqbar.Cut("(1.75 < M) && (M < 1.85)");
    loader_qqbar.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_qqbar);
    loader_qqbar.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
    loader_qqbar.DefineNewVariable("2", "bachelor_pion_index");
    loader_qqbar.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_qqbar.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_qqbar.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_qqbar.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    for (int j = 0; j < variables.size(); j++) loader_qqbar.FillTH1D(qqbar_histograms.at(j), variables.at(j));
    loader_qqbar.end();

    Loader loader_nonqq_background("tau_lfv");
    for (int i = 0; i < nonqq_background_list.size(); i++) loader_nonqq_background.Load((std::string(argv[1]) + "/" + nonqq_background_list.at(i) + "/" + argv[2]).c_str(), "root", nonqq_background_list.at(i).c_str());
    loader_nonqq_background.Cut("(1.75 < M) && (M < 1.85)");
    loader_nonqq_background.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_nonqq_background);
    loader_nonqq_background.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
    loader_nonqq_background.DefineNewVariable("2", "bachelor_pion_index");
    loader_nonqq_background.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_nonqq_background.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_nonqq_background.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_nonqq_background.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    for (int j = 0; j < variables.size(); j++) loader_nonqq_background.FillTH1D(other_background_histograms.at(j), variables.at(j));
    loader_nonqq_background.end();

    Loader loader_data("tau_lfv");
    for (int i = 0; i < data_list.size(); i++) loader_data.Load((std::string(argv[1]) + "/" + data_list.at(i) + "/" + argv[2]).c_str(), "root", data_list.at(i).c_str());
    loader_data.Cut("(1.75 < M) && (M < 1.85)");
    loader_data.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    DefineTriggerCategory(loader_data);
    loader_data.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
    loader_data.DefineNewVariable("2", "bachelor_pion_index");
    loader_data.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_data.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
    loader_data.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_data.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    for (int j = 0; j < variables.size(); j++) loader_data.FillTH1D(data_histograms.at(j), variables.at(j));
    loader_data.end();

    double control_error = 0.0;
    double qqbar_error = 0.0;
    double other_background_error = 0.0;
    double data_error = 0.0;
    double N_control = control_histograms.at(0)->IntegralAndError(0, 51, control_error);
    double N_qqbar = qqbar_histograms.at(0)->IntegralAndError(0, 51, qqbar_error);
    double N_other_background = other_background_histograms.at(0)->IntegralAndError(0, 51, other_background_error);
    double N_data = data_histograms.at(0)->IntegralAndError(0, 51, data_error);
    if (!std::isfinite(N_control) || !std::isfinite(N_qqbar) || !std::isfinite(N_other_background) || !std::isfinite(N_data) || N_qqbar <= 0.0 || N_data < N_control + N_other_background) {
        printf("Cannot determine qqbar correction: data = %lf, control = %lf, qqbar = %lf, other background = %lf\n", N_data, N_control, N_qqbar, N_other_background);
        return 1;
    }
    double qqbar_correction = (N_data - N_control - N_other_background) / N_qqbar;
    double qqbar_correction_error = std::sqrt(data_error * data_error + control_error * control_error + other_background_error * other_background_error + qqbar_correction * qqbar_correction * qqbar_error * qqbar_error) / N_qqbar;

    FILE* fp = fopen((std::string(argv[3]) + "/QQbarCorrection.csv").c_str(), "w");
    if (fp == NULL) {
        printf("Cannot open qqbar correction output.\n");
        return 1;
    }
    fprintf(fp, "qqbar_category_min,qqbar_category_max,weight,stat_error,N_data,N_control,N_qqbar,N_other_background,data_error,control_error,qqbar_error,other_background_error\n");
    fprintf(fp, "0.5,1.5,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n", qqbar_correction, qqbar_correction_error, N_data, N_control, N_qqbar, N_other_background, data_error, control_error, qqbar_error, other_background_error);
    fclose(fp);
    printf("qqbar correction = %lf +/- %lf (stat.)\n", qqbar_correction, qqbar_correction_error);

    // compare the sideband M distribution before and after qqbar correction
    TFile output((std::string(argv[3]) + "/QQbarCorrection.root").c_str(), "RECREATE");
    for (int i = 0; i < variables.size(); i++) {
        TH1D before(*control_histograms.at(i));
        before.SetName(("before_" + variables.at(i)).c_str());
        before.Add(qqbar_histograms.at(i));
        before.Add(other_background_histograms.at(i));
        TH1D after(*control_histograms.at(i));
        after.SetName(("after_" + variables.at(i)).c_str());
        after.Add(qqbar_histograms.at(i), qqbar_correction);
        after.Add(other_background_histograms.at(i));
        before.SetStats(false);
        before.SetLineColor(kBlue); before.SetLineWidth(2);
        after.SetLineColor(kRed); after.SetLineWidth(2);
        data_histograms.at(i)->SetMarkerStyle(20);
        double maximum = std::max(before.GetMaximum(), after.GetMaximum());
        maximum = std::max(maximum, data_histograms.at(i)->GetMaximum());
        before.SetMinimum(0.0);
        before.SetMaximum(1.3 * maximum);
        TCanvas canvas("canvas", "", 800, 800);
        canvas.SetLeftMargin(0.17); canvas.SetBottomMargin(0.15);
        before.GetXaxis()->SetNdivisions(505);
        before.GetXaxis()->SetTitleSize(0.06); before.GetXaxis()->SetLabelSize(0.042); before.GetXaxis()->SetTitleOffset(1.1);
        before.GetYaxis()->SetTitleSize(0.045); before.GetYaxis()->SetLabelSize(0.042); before.GetYaxis()->SetTitleOffset(1.3);
        before.Draw("HIST");
        after.Draw("HIST SAME");
        data_histograms.at(i)->Draw("E SAME");
        TLegend legend(0.36, 0.70, 0.90, 0.89);
        legend.SetTextFont(42); legend.SetTextSize(0.042);
        legend.AddEntry(data_histograms.at(i), "data", "lep");
        legend.AddEntry(&before, "MC before correction", "l");
        legend.AddEntry(&after, "MC after correction", "l");
        legend.Draw();
        canvas.SaveAs((std::string(argv[3]) + "/" + variables.at(i) + "_qqbar_correction.png").c_str());
        canvas.Print((std::string(argv[3]) + "/" + variables.at(i) + "_qqbar_correction.pdf").c_str(), "pdf Portrait");
        control_histograms.at(i)->Write();
        qqbar_histograms.at(i)->Write();
        other_background_histograms.at(i)->Write();
        data_histograms.at(i)->Write();
        before.Write();
        after.Write();
    }
    output.Close();
    for (int i = 0; i < variables.size(); i++) {
        delete control_histograms.at(i);
        delete qqbar_histograms.at(i);
        delete other_background_histograms.at(i);
        delete data_histograms.at(i);
    }

    return 0;
}
