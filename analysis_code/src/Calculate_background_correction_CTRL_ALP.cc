#include <stdio.h>
#include <cmath>
#include <string>
#include <vector>

#include "TFile.h"
#include "TChain.h"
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
    * argv[5]: background MC list (separated by colon)
    * argv[6]: data list (separated by colon)
    * argv[7]: trigger weight path (CSV)
    * argv[8]: trigger variables (separated by colon)
    */

    if (argc != 9) {
        printf("8 arguments are required.\n");
        return 1;
    }

    std::vector<std::string> background_list = split(argv[5], ':');
    std::vector<std::string> data_list = split(argv[6], ':');
    std::vector<std::string> sample_list = { argv[4] };
    sample_list.insert(sample_list.end(), background_list.begin(), background_list.end());
    sample_list.insert(sample_list.end(), data_list.begin(), data_list.end());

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

    // get BDT variables from the sideband output
    TChain chain("tau_lfv");
    for (int i = 0; i < sample_list.size(); i++) chain.Add((std::string(argv[1]) + "/" + sample_list.at(i) + "/" + argv[2] + "/*.root").c_str());
    if (chain.GetEntries() == 0) {
        printf("No sideband events.\n");
        return 1;
    }
    chain.LoadTree(0);
    std::vector<std::string> variables = { "M" };
    TObjArray* branches = chain.GetListOfBranches();
    for (int i = 0; i < branches->GetEntries(); i++) {
        std::string variable = branches->At(i)->GetName();
        if (variable.find("BDT_output_") == 0) variables.push_back(variable);
    }

    std::vector<TH1D*> control_histograms;
    std::vector<TH1D*> background_histograms;
    std::vector<TH1D*> data_histograms;
    for (int i = 0; i < variables.size(); i++) {
        double min = 0.0;
        double max = 1.0;
        if (variables.at(i) == "M") {
            min = 1.7;
            max = 1.9;
        }
        control_histograms.push_back(new TH1D(("control_" + variables.at(i)).c_str(), (";" + variables.at(i) + ";Number of events").c_str(), 50, min, max));
        background_histograms.push_back(new TH1D(("background_" + variables.at(i)).c_str(), "", 50, min, max));
        data_histograms.push_back(new TH1D(("data_" + variables.at(i)).c_str(), "", 50, min, max));
        control_histograms.at(i)->SetDirectory(nullptr);
        background_histograms.at(i)->SetDirectory(nullptr);
        data_histograms.at(i)->SetDirectory(nullptr);
        control_histograms.at(i)->Sumw2();
        background_histograms.at(i)->Sumw2();
        data_histograms.at(i)->Sumw2();
    }

    // count yields after PID and trigger corrections, before the 2D weight
    for (int i = 0; i < sample_list.size(); i++) {
        Loader loader("tau_lfv");
        loader.Load((std::string(argv[1]) + "/" + sample_list.at(i) + "/" + argv[2]).c_str(), "root", sample_list.at(i).c_str());
        loader.Cut("(1.7 < M) && (M < 1.9)");
        loader.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
        DefineTriggerCategory(loader);
        loader.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
        loader.DefineNewVariable("2", "bachelor_pion_index");
        loader.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
        loader.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
        loader.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
        loader.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
        for (int j = 0; j < variables.size(); j++) {
            if (i == 0) loader.FillTH1D(control_histograms.at(j), variables.at(j));
            else if (i <= background_list.size()) loader.FillTH1D(background_histograms.at(j), variables.at(j));
            else loader.FillTH1D(data_histograms.at(j), variables.at(j));
        }
        loader.end();
    }

    double control_error = 0.0;
    double background_error = 0.0;
    double data_error = 0.0;
    double N_control = control_histograms.at(0)->IntegralAndError(0, 51, control_error);
    double N_background = background_histograms.at(0)->IntegralAndError(0, 51, background_error);
    double N_data = data_histograms.at(0)->IntegralAndError(0, 51, data_error);
    if (!std::isfinite(N_control) || !std::isfinite(N_background) || !std::isfinite(N_data) || N_background <= 0.0 || N_data < N_control) {
        printf("Cannot determine background correction: data = %lf, control = %lf, background = %lf\n", N_data, N_control, N_background);
        return 1;
    }
    double background_correction = (N_data - N_control) / N_background;
    double background_correction_error = std::sqrt(data_error * data_error + control_error * control_error + background_correction * background_correction * background_error * background_error) / N_background;

    FILE* fp = fopen((std::string(argv[3]) + "/BackgroundCorrection.csv").c_str(), "w");
    if (fp == NULL) {
        printf("Cannot open background correction output.\n");
        return 1;
    }
    fprintf(fp, "background_category_min,background_category_max,weight,stat_error,N_data,N_control,N_background,data_error,control_error,background_error\n");
    fprintf(fp, "0.5,1.5,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n", background_correction, background_correction_error, N_data, N_control, N_background, data_error, control_error, background_error);
    fclose(fp);
    printf("Background correction = %lf +/- %lf (stat.)\n", background_correction, background_correction_error);

    // compare the sideband distributions before and after background correction
    TFile output((std::string(argv[3]) + "/BackgroundCorrection.root").c_str(), "RECREATE");
    for (int i = 0; i < variables.size(); i++) {
        TH1D before(*control_histograms.at(i));
        before.SetName(("before_" + variables.at(i)).c_str());
        before.Add(background_histograms.at(i));
        TH1D after(*control_histograms.at(i));
        after.SetName(("after_" + variables.at(i)).c_str());
        after.Add(background_histograms.at(i), background_correction);
        before.SetStats(false);
        before.SetLineColor(kBlue);
        after.SetLineColor(kRed);
        data_histograms.at(i)->SetMarkerStyle(20);
        double maximum = std::max(before.GetMaximum(), after.GetMaximum());
        maximum = std::max(maximum, data_histograms.at(i)->GetMaximum());
        before.SetMinimum(0.0);
        before.SetMaximum(1.3 * maximum);
        TCanvas canvas("canvas", "", 800, 800);
        before.Draw("HIST");
        after.Draw("HIST SAME");
        data_histograms.at(i)->Draw("E SAME");
        TLegend legend(0.55, 0.70, 0.88, 0.88);
        legend.AddEntry(data_histograms.at(i), "data", "lep");
        legend.AddEntry(&before, "MC before correction", "l");
        legend.AddEntry(&after, "MC after correction", "l");
        legend.Draw();
        canvas.SaveAs((std::string(argv[3]) + "/" + variables.at(i) + "_background_correction.png").c_str());
        control_histograms.at(i)->Write();
        background_histograms.at(i)->Write();
        data_histograms.at(i)->Write();
        before.Write();
        after.Write();
    }
    output.Close();
    for (int i = 0; i < variables.size(); i++) {
        delete control_histograms.at(i);
        delete background_histograms.at(i);
        delete data_histograms.at(i);
    }

    return 0;
}
