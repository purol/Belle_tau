#include <stdio.h>
#include <string>
#include <vector>
#include <map>

#include "TFile.h"
#include "TGaxis.h"

#include "Loader.h"
#include "TriggerCorrection.h"
#include "QQbarCorrection.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

int main(int argc, char* argv[]) {
    /*
    * argv[1]: variable name
    * argv[2]: input path 1
    * argv[3]: input path 2
    * argv[4]: output path
    * argv[5]: output name
    * argv[6]: MC list (separated by colon)
    * argv[7]: MC legend list (separated by colon)
    * argv[8]: data list (separated by colon, empty if there is no data)
    * argv[9]: data legend list (separated by colon, empty if there is no data)
    * (argv[10]): min value
    * (argv[11]): max value
    * (argv[12]): control sample (CTRL or CTRL_ALP, requires min and max values)
    * (argv[13]): trigger weight path (CSV, required for control samples)
    * (argv[14]): trigger variables (separated by colon, required for control samples)
    * (argv[15]): qqbar weight path (CSV, optional for control samples)
    */

    if (argc != 10 && argc != 12 && argc != 15 && argc != 16) {
        printf("9, 11, 14 or 15 arguments are required.\n");
        return 1;
    }

    std::string control_sample;
    if (argc > 12) {
        control_sample = argv[12];
        if (control_sample != "CTRL" && control_sample != "CTRL_ALP") {
            printf("Control sample should be CTRL or CTRL_ALP.\n");
            return 1;
        }
    }

    std::string variable_name(argv[1]);

    const std::map<std::string, std::string> axis_titles = {
        {"M", "M [GeV/c^{2}]"},
        {"BDT_output_1", "#it{O}_{BDT1}"},
        {"BDT_output_2", "#it{O}_{BDT2}"}
    };

    std::string axis_name = variable_name;
    if (control_sample == "CTRL_ALP") {
        if (variable_name.find("BDT_output_1_") == 0) axis_name = "BDT_output_1";
        else if (variable_name.find("BDT_output_2_") == 0) axis_name = "BDT_output_2";
    }

    std::string axis_title(argv[5]);

    auto it = axis_titles.find(axis_name);

    if (it != axis_titles.end()) axis_title = it->second;

    std::vector<std::string> MC_list = split(argv[6], ':');
    std::vector<std::string> MC_legend_list = split(argv[7], ':');

    std::vector<std::string> data_list = split(argv[8], ':');
    std::vector<std::string> data_legend_list = split(argv[9], ':');

    // get trigger correction
    std::vector<std::string> trigger_variables;
    if (!control_sample.empty()) {
        trigger_variables = split(argv[14], ':');
        if (trigger_variables.size() != 2 || trigger_variables.at(0).empty() || trigger_variables.at(1).empty() || trigger_variables.at(0) == trigger_variables.at(1)) {
            printf("Two different trigger variables are required.\n");
            return 1;
        }

        if (control_sample == "CTRL") {
            EventWeight trigger_weight(
                argv[13],
                { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"} },
                "weight",
                true
            );
            EventWeights::Register("trigger_weight", trigger_weight);
        }
        else if (control_sample == "CTRL_ALP") {
            trigger_variables.push_back("extraInfo__boALP_distance__bc");
            EventWeight trigger_weight(
                argv[13],
                { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"}, {trigger_variables.at(2), trigger_variables.at(2) + "_min", trigger_variables.at(2) + "_max"} },
                "weight",
                true
            );
            EventWeights::Register("trigger_weight", trigger_weight);
        }
    }

    // get qqbar correction
    if (argc == 16 && std::string(argv[15]) != "") {
        EventWeight qqbar_weight(argv[15], { {"qqbar_category", "qqbar_category_min", "qqbar_category_max"} }, "weight", true);
        EventWeights::Register("qqbar_weight", qqbar_weight);
    }

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("pionID_09_prompt", pionID_09_prompt);
    EventWeights::Register("pionID_09_prompt_fromKaon", pionID_09_prompt_fromKaon);
    EventWeights::Register("pionID_09_ALP", pionID_09_ALP);
    EventWeights::Register("pionID_09_ALP_fromKaon", pionID_09_ALP_fromKaon);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);

    Loader loader("tau_lfv");

    for (int i = 0; i < MC_list.size(); i++) loader.Load((argv[2] + std::string("/") + MC_list.at(i) + std::string("/") + std::string(argv[3])).c_str(), "root", MC_legend_list.at(i).c_str());
    for (int i = 0; i < data_list.size(); i++) loader.Load((argv[2] + std::string("/") + data_list.at(i) + std::string("/") + std::string(argv[3])).c_str(), "root", data_legend_list.at(i).c_str());
    loader.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });

    if (control_sample == "CTRL") {
        DefineTriggerCategory(loader);
        loader.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)} });
        loader.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
        loader.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
        loader.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
        loader.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
        loader.AddWeight("pionID_09_prompt", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
        loader.AddWeight("pionID_09_prompt_fromKaon", { {"sample", "MySampleType"}, {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    }
    else if (control_sample == "CTRL_ALP") {
        DefineTriggerCategory(loader);
        loader.AddWeight("trigger_weight", { {"sample", "MySampleType"}, {"trigger_category", "trigger_category"}, {trigger_variables.at(0), trigger_variables.at(0)}, {trigger_variables.at(1), trigger_variables.at(1)}, {trigger_variables.at(2), trigger_variables.at(2)} });
        loader.DefineNewVariable("2", "bachelor_pion_index");
        loader.AddWeight("pionID_09_ALP", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
        loader.AddWeight("pionID_09_ALP_fromKaon", { {"sample", "MySampleType"}, {"index", "bachelor_pion_index"},  {"PID", "extraInfo__boThreeMuon_mcPDG__bc"}, {"momentum", "extraInfo__boThreeMuon_p__bc"}, {"Theta", "extraInfo__boThreeMuon_theta__bc"} });
        loader.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
        loader.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    }

    loader.SetMC(MC_legend_list);
    loader.SetData(data_legend_list);

    if (axis_name == "BDT_output_1" || axis_name == "BDT_output_2") TGaxis::SetMaxDigits(4);

    // compare the distribution before and after qqbar correction
    if (argc == 16 && std::string(argv[15]) != "") {
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), 50, std::stod(argv[10]), std::stod(argv[11]), (argv[4] + std::string("/") + argv[5] + "_before_qqbar_correction.png").c_str(), false, false, "579 fb^{-1}");
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), 50, std::stod(argv[10]), std::stod(argv[11]), (argv[4] + std::string("/") + argv[5] + "_before_qqbar_correction.pdf").c_str(), false, false, "579 fb^{-1}");
        DefineQQbarCategory(loader);
        loader.AddWeight("qqbar_weight", { {"qqbar_category", "qqbar_category"} });
    }

    if (argc == 10) {
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), (argv[4] + std::string("/") + argv[5] + ".png").c_str(), false, false, "579 fb^{-1}");
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), (argv[4] + std::string("/") + argv[5] + ".pdf").c_str(), false, false, "579 fb^{-1}");
    }
    else {
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), 50, std::stod(argv[10]), std::stod(argv[11]), (argv[4] + std::string("/") + argv[5] + ".png").c_str(), false, false, "579 fb^{-1}");
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), 50, std::stod(argv[10]), std::stod(argv[11]), (argv[4] + std::string("/") + argv[5] + ".pdf").c_str(), false, false, "579 fb^{-1}");
    }

    loader.end();

    return 0;
}
