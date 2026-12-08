#include <stdio.h>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "TROOT.h"

#include "Loader.h"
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
    * argv[10]: number of bins
    * argv[11]: min value
    * argv[12]: max value
    * argv[13]: x-axis title
    * argv[14]: cut values (separated by colon)
    * argv[15]: log scale (0 or 1)
    */

    if (argc != 16) {
        printf("Usage: Plotter_cut variable input_path input_dir output_path output_name signal background signal_legends background_legends nbins min max axis_title cut_values log_scale\n");
        return 1;
    }

    std::string variable_name(argv[1]);
    int nbins = std::stoi(argv[10]);
    double x_low = std::stod(argv[11]);
    double x_high = std::stod(argv[12]);
    bool LogScale = std::string(argv[15]) == "1";
    if (nbins <= 0 || !std::isfinite(x_low) || !std::isfinite(x_high) || x_low >= x_high || (std::string(argv[15]) != "0" && std::string(argv[15]) != "1")) {
        printf("Invalid plot setting.\n");
        return 1;
    }

    // get cut values
    std::vector<std::string> cut_values = split(argv[14], ':');
    std::vector<std::pair<double, int>> cut_lines;
    if (cut_values.empty()) {
        printf("Missing cut values.\n");
        return 1;
    }
    for (int i = 0; i < cut_values.size(); i++) {
        double value = std::stod(cut_values.at(i));
        if (!std::isfinite(value) || value <= x_low || value >= x_high) {
            printf("Cut value must be inside the plot range.\n");
            return 1;
        }
        cut_lines.push_back({ value, 0 }); // draw lines without arrows
    }

    std::vector<std::string> signal_list = split(argv[6], ':');
    std::vector<std::string> background_list = split(argv[7], ':');
    std::vector<std::string> signal_legend_list = split(argv[8], ':');
    std::vector<std::string> background_legend_list = split(argv[9], ':');
    if (signal_list.empty() || background_list.empty() || signal_list.size() != signal_legend_list.size() || background_list.size() != background_legend_list.size()) {
        printf("Signal and background lists must be nonempty and match their legend lists.\n");
        return 1;
    }

    gROOT->SetBatch(kTRUE);
    EventWeights::Register("MC_weight", MC_weight);

    Loader loader("tau_lfv");

    for (int i = 0; i < signal_list.size(); i++) loader.Load((argv[2] + std::string("/") + signal_list.at(i) + std::string("/") + std::string(argv[3])).c_str(), "root", signal_legend_list.at(i).c_str());
    for (int i = 0; i < background_list.size(); i++) loader.Load((argv[2] + std::string("/") + background_list.at(i) + std::string("/") + std::string(argv[3])).c_str(), "root", background_legend_list.at(i).c_str());
    loader.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });

    // Create a new vector to hold the combined elements
    std::vector<std::string> all_label;
    all_label.reserve(signal_legend_list.size() + background_legend_list.size());
    all_label.insert(all_label.end(), signal_legend_list.begin(), signal_legend_list.end());
    all_label.insert(all_label.end(), background_legend_list.begin(), background_legend_list.end());

    loader.SetMC(all_label);
    loader.SetSignal(signal_legend_list);
    loader.SetBackground(background_legend_list);

    loader.DrawStack(variable_name.c_str(), (";" + std::string(argv[13]) + ";arbitrary unit").c_str(), nbins, x_low, x_high, (argv[4] + std::string("/") + argv[5] + ".pdf").c_str(), true, LogScale, "", cut_lines);
    loader.DrawStack(variable_name.c_str(), (";" + std::string(argv[13]) + ";arbitrary unit").c_str(), nbins, x_low, x_high, (argv[4] + std::string("/") + argv[5] + ".png").c_str(), true, LogScale, "", cut_lines);

    loader.end();

    return 0;
}
