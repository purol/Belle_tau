#include <stdio.h>
#include <string>
#include <vector>
#include <map>

#include "TFile.h"

#include "Loader.h"
#include "TriggerCorrection.h"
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
    * argv[6]: signal list (separated by colon)
    * argv[7]: background list (separated by colon)
    * argv[8]: signal legend list (separated by colon)
    * argv[9]: background legend list (separated by colon)
    * argv[10]: data list (separated by colon, empty if there is no data)
    * argv[11]: data legend list (separated by colon, empty if there is no data)
    * (argv[12]): min value
    * (argv[13]): max value
    * (argv[12] or argv[14]): control sample (CTRL or CTRL_ALP, without or with min and max values)
    * (argv[13] or argv[15]): trigger weight path (CSV, required for control samples)
    * (argv[14] or argv[16]): trigger variables (separated by colon, required for control samples)
    */

    std::string control_sample;
    std::string trigger_weight_path;
    std::vector<std::string> trigger_variables;
    if (argc == 15) {
        control_sample = argv[12];
        trigger_weight_path = argv[13];
        trigger_variables = split(argv[14], ':');
    }
    else if (argc == 17) {
        control_sample = argv[14];
        trigger_weight_path = argv[15];
        trigger_variables = split(argv[16], ':');
    }

    std::string variable_name(argv[1]);

    std::vector<std::string> signal_list = split(argv[6], ':');

    std::string particle = "#mu";
    if (!signal_list.empty() && (signal_list.at(0) == "pipipinu" || signal_list.at(0) == "KS0pinu")) particle = "#pi";

    const std::map<std::string, std::string> axis_titles = {
        {"missingEnergyOfEventCMS", "missingEnergyOfEventCMS [GeV]"},
        {"visibleEnergyOfEventCMS", "visibleEnergyOfEventCMS [GeV]"},
        {"missingMomentumOfEvent", "missingMomentumOfEvent [GeV/c]"},
        {"missingMomentumOfEventCMS_Px", "missingMomentumOfEventCMS_Px [GeV/c]"},
        {"missingMomentumOfEventCMS_Py", "missingMomentumOfEventCMS_Py [GeV/c]"},
        {"missingMomentumOfEvent_Px", "missingMomentumOfEvent_Px [GeV/c]"},
        {"missingMass2OfEvent", "missingMass2OfEvent [GeV^{2}/c^{4}]"},
        {"totalPhotonsEnergyOfEvent", "totalPhotonsEnergyOfEvent [GeV]"},
        {"CleoConeCS__bo1__cm__spcleanMask__bc", "CleoConeCS(1) [GeV/c]"},
        {"KSFWVariables__bohso00__cm__spcleanMask__bc", "KSFWVariables(hso00)"},
        {"KSFWVariables__bohso20__cm__spcleanMask__bc", "KSFWVariables(hso20)"},
        {"KSFWVariables__bohso22__cm__spcleanMask__bc", "KSFWVariables(hso22)"},
        {"KSFWVariables__bohso24__cm__spcleanMask__bc", "KSFWVariables(hso24)"},
        {"KSFWVariables__bomm2__cm__spcleanMask__bc", "KSFWVariables(mm2) [GeV^{2}/c^{4}]"},
        {"cleoConeThrust0", "cleoConeThrust0 [GeV/c]"},
        {"roeE__bocleanMask__bc", "roeE [GeV]"},
        {"roeM__bocleanMask__bc", "roeM [GeV/c^{2}]"},
        {"roeEextra__bocleanMask__bc", "roeEextra [GeV]"},
        {"cosTBTO__bocleanMask__bc", "cosTBTO"},
        {"first_muon_p", "p_{" + particle + "_{1}} [GeV/c]"},
        {"second_muon_p", "p_{" + particle + "_{2}} [GeV/c]"},
        {"third_muon_p", "p_{" + particle + "_{3}} [GeV/c]"}
    };

    std::string axis_title = variable_name;

    auto it = axis_titles.find(variable_name);

    if (it != axis_titles.end()) axis_title = it->second;

    std::vector<std::string> background_list = split(argv[7], ':');
    std::vector<std::string> signal_legend_list = split(argv[8], ':');
    std::vector<std::string> background_legend_list = split(argv[9], ':');

    std::vector<std::string> data_list = split(argv[10], ':');
    std::vector<std::string> data_legend_list = split(argv[11], ':');

    // get trigger correction
    if (!control_sample.empty()) {
        if (control_sample == "CTRL") {
            EventWeight trigger_weight(
                trigger_weight_path.c_str(),
                { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"} },
                "weight",
                true
            );
            EventWeights::Register("trigger_weight", trigger_weight);
        }
        else if (control_sample == "CTRL_ALP") {
            trigger_variables.push_back("extraInfo__boALP_distance__bc");
            EventWeight trigger_weight(
                trigger_weight_path.c_str(),
                { {"sample", "sample_min", "sample_max"}, {"trigger_category", "trigger_category_min", "trigger_category_max"}, {trigger_variables.at(0), trigger_variables.at(0) + "_min", trigger_variables.at(0) + "_max"}, {trigger_variables.at(1), trigger_variables.at(1) + "_min", trigger_variables.at(1) + "_max"}, {trigger_variables.at(2), trigger_variables.at(2) + "_min", trigger_variables.at(2) + "_max"} },
                "weight",
                true
            );
            EventWeights::Register("trigger_weight", trigger_weight);
        }
    }

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("pionID_09_prompt", pionID_09_prompt);
    EventWeights::Register("pionID_09_prompt_fromKaon", pionID_09_prompt_fromKaon);
    EventWeights::Register("pionID_09_ALP", pionID_09_ALP);
    EventWeights::Register("pionID_09_ALP_fromKaon", pionID_09_ALP_fromKaon);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);

    Loader loader("tau_lfv");

    for (int i = 0; i < signal_list.size(); i++) loader.Load((argv[2] + std::string("/") + signal_list.at(i) + std::string("/") + std::string(argv[3])).c_str(), "root", signal_legend_list.at(i).c_str());
    for (int i = 0; i < background_list.size(); i++) loader.Load((argv[2] + std::string("/") + background_list.at(i) + std::string("/") + std::string(argv[3])).c_str(), "root", background_legend_list.at(i).c_str());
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

    // Create a new vector to hold the combined elements
    std::vector<std::string> all_label;
    all_label.reserve(signal_legend_list.size() + background_legend_list.size());
    all_label.insert(all_label.end(), signal_legend_list.begin(), signal_legend_list.end());
    all_label.insert(all_label.end(), background_legend_list.begin(), background_legend_list.end());

    loader.SetMC(all_label);
    loader.SetData(data_legend_list);
    loader.SetSignal(signal_legend_list);
    loader.SetBackground(background_legend_list);

    if (argc == 12 || argc == 15) {
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), (argv[4] + std::string("/") + argv[5] + ".png").c_str(), true, false, "579 fb^{-1}");
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), (argv[4] + std::string("/") + argv[5] + ".pdf").c_str(), true, false, "579 fb^{-1}");
    }
    else if (argc == 14 || argc == 17) {
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), 50, std::stod(argv[12]), std::stod(argv[13]), (argv[4] + std::string("/") + argv[5] + ".png").c_str(), true, false, "579 fb^{-1}");
        loader.DrawStack(variable_name.c_str(), (";" + axis_title + ";arbitrary unit").c_str(), 50, std::stod(argv[12]), std::stod(argv[13]), (argv[4] + std::string("/") + argv[5] + ".pdf").c_str(), true, false, "579 fb^{-1}");
    }

    loader.end();

    return 0;
}
