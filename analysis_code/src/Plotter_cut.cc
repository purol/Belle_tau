#include <stdio.h>
#include <cmath>
#include <fstream>
#include <stdexcept>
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
    int nbins;
    double x_low;
    double x_high;
    std::vector<std::pair<double, int>> cut_lines;
    try {
        std::size_t pos;
        nbins = std::stoi(argv[10], &pos);
        if (pos != std::string(argv[10]).size() || nbins <= 0) throw std::invalid_argument("invalid number of bins");
        x_low = std::stod(argv[11], &pos);
        if (pos != std::string(argv[11]).size() || !std::isfinite(x_low)) throw std::invalid_argument("invalid min value");
        x_high = std::stod(argv[12], &pos);
        if (pos != std::string(argv[12]).size() || !std::isfinite(x_high) || x_low >= x_high) throw std::invalid_argument("invalid max value");
        std::vector<std::string> cut_values = split(argv[14], ':');
        if (std::string(argv[14]).empty() || cut_values.empty() || std::string(argv[14]).back() == ':') throw std::invalid_argument("missing cut value");
        for (const std::string& cut_value : cut_values) {
            double value = std::stod(cut_value, &pos);
            if (pos != cut_value.size() || !std::isfinite(value) || value <= x_low || value >= x_high) throw std::invalid_argument("cut value must be inside the plot range");
            cut_lines.push_back({ value, 0 }); // draw lines without arrows
        }
    }
    catch (const std::exception& error) {
        printf("Invalid plot setting: %s\n", error.what());
        return 1;
    }
    if (std::string(argv[15]) != "0" && std::string(argv[15]) != "1") {
        printf("Log scale must be 0 or 1.\n");
        return 1;
    }
    bool LogScale = std::string(argv[15]) == "1";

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

    std::vector<std::string> extensions = { "pdf", "png" };
    for (const std::string& extension : extensions) {
        loader.DrawStack(variable_name.c_str(), (";" + std::string(argv[13]) + ";arbitrary unit").c_str(), nbins, x_low, x_high, (argv[4] + std::string("/") + argv[5] + "." + extension).c_str(), true, LogScale, "", cut_lines);
    }

    loader.end();

    for (const std::string& extension : extensions) {
        std::string filename = argv[4] + std::string("/") + argv[5] + "." + extension;
        std::ifstream output(filename, std::ios::binary | std::ios::ate);
        if (!output || output.tellg() <= 0) {
            printf("Missing or empty plot: %s\n", filename.c_str());
            return 1;
        }
    }
    printf("Plotter_cut successfully completed.\n");

    return 0;
}
