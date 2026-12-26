#include <stdio.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>
#include <format>

#include "RooDataSet.h"
#include "RooRealVar.h"
#include "RooArgSet.h"
#include "TH1D.h"
#include "THStack.h"
#include "TCanvas.h"
#include "TLegend.h"
#include "TPaveText.h"
#include "TLine.h"
#include "TStyle.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

bool GetRange(const std::string& variable_name_, const std::string& dirname_, const std::string& including_string_, const std::string& label_, double& x_low_, double& x_high_, const std::string& cut_ = "") {
    Loader loader("tau_lfv");
    loader.Load(dirname_.c_str(), including_string_.c_str(), label_.c_str());
    std::vector<std::string>* variable_names = loader.Getvariable_names_address();
    if (variable_names->empty()) {
        printf("Cannot find ROOT files including %s in %s.\n", including_string_.c_str(), dirname_.c_str());
        return false;
    }
    if (std::find(variable_names->begin(), variable_names->end(), variable_name_) == variable_names->end()) {
        printf("Cannot find %s in %s.\n", variable_name_.c_str(), dirname_.c_str());
        return false;
    }
    if (!cut_.empty()) loader.Cut(cut_.c_str());

    RooRealVar variable(variable_name_.c_str(), variable_name_.c_str(), 0.0);
    RooDataSet dataset("dataset", "dataset", RooArgSet(variable));
    loader.FillDataSet(&dataset, { &variable }, { variable_name_ });
    loader.end();

    if (dataset.numEntries() == 0) return true;
    double minimum, maximum;
    if (dataset.getRange(variable, minimum, maximum)) {
        printf("Cannot get the range of %s in %s.\n", variable_name_.c_str(), dirname_.c_str());
        return false;
    }
    x_low_ = std::min(x_low_, minimum);
    x_high_ = std::max(x_high_, maximum);

    return true;
}

bool FillHistogram(TH1D* hist_, const std::string& variable_name_, const std::string& dirname_, const std::string& including_string_, const std::string& label_, const std::string& cut_ = "") {
    Loader loader("tau_lfv");
    loader.Load(dirname_.c_str(), including_string_.c_str(), label_.c_str());
    if (loader.Getvariable_names_address()->empty()) {
        printf("Cannot find ROOT files including %s in %s.\n", including_string_.c_str(), dirname_.c_str());
        return false;
    }
    loader.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    if (!cut_.empty()) loader.Cut(cut_.c_str());
    loader.FillTH1D(hist_, variable_name_);
    loader.end();

    return true;
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: variable name
    * argv[2]: input path 1
    * argv[3]: input path 2
    * argv[4]: output path
    * argv[5]: output name
    * argv[6]: signal list (separated by colon)
    * argv[7]: background list (separated by colon, empty if there is no background)
    * argv[8]: signal label list for Loader (separated by colon)
    * argv[9]: background legend list (separated by colon, empty if there is no background)
    * argv[10]: number of bins
    * argv[11]: min value (auto for BDT input variables)
    * argv[12]: max value (auto for BDT input variables)
    * argv[13]: x-axis title
    * argv[14]: cut values (separated by colon, empty if there is no cut line)
    * argv[15]: log scale (0 or 1)
    * argv[16]: mass
    * argv[17]: A constant
    * argv[18]: B constant
    * (argv[19]): additional cut for signal
    */

    if (argc != 19 && argc != 20) {
        printf("18 or 19 arguments are required.\n");
        return 1;
    }

    std::string variable_name(argv[1]);
    int nbins = std::stoi(argv[10]);
    bool AutoRange = std::string(argv[11]) == "auto";
    if (AutoRange != (std::string(argv[12]) == "auto")) {
        printf("Set both limits of the x-axis to auto.\n");
        return 1;
    }
    double x_low = (AutoRange) ? std::numeric_limits<double>::max() : std::stod(argv[11]);
    double x_high = (AutoRange) ? std::numeric_limits<double>::lowest() : std::stod(argv[12]);
    bool LogScale = std::string(argv[15]) == "1";
    double mass = std::stod(argv[16]);
    int A = std::stoi(argv[17]);
    int B = std::stoi(argv[18]);
    std::string signal_cut;
    if (argc == 20) signal_cut = argv[19];
    std::vector<double> life_list = { 0.1, 1, 10, 100, 250, 500, 1000 };
    std::vector<int> signal_colors = { kRed, kBlue, kGreen + 2, kMagenta + 1, kOrange + 7, kCyan + 2, kBlack };

    // get cut values
    std::vector<std::string> cut_values = split(argv[14], ':');
    std::vector<double> cut_lines;
    for (int i = 0; i < cut_values.size(); i++) cut_lines.push_back(std::stod(cut_values.at(i)));

    std::vector<std::string> signal_list = split(argv[6], ':');
    std::vector<std::string> background_list = split(argv[7], ':');
    std::vector<std::string> signal_label_list = split(argv[8], ':');
    std::vector<std::string> background_legend_list = split(argv[9], ':');

    if (signal_list.empty() || signal_list.size() != signal_label_list.size() || background_list.size() != background_legend_list.size()) {
        printf("Check the sample, label and legend lists.\n");
        return 1;
    }

    std::vector<std::string> signal_tags;
    for (int i = 0; i < life_list.size(); i++) {
        signal_tags.push_back("alpha_mass" + std::format("{:g}", mass) + "_life" + std::format("{:g}", life_list.at(i)) + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_");
    }

    // set the common range for all lifetimes and background samples
    if (AutoRange) {
        for (int i = 0; i < signal_tags.size(); i++) {
            for (int j = 0; j < signal_list.size(); j++) {
                std::string dirname = argv[2] + std::string("/") + signal_list.at(j) + "/" + argv[3];
                if (!GetRange(variable_name, dirname, signal_tags.at(i), signal_label_list.at(j), x_low, x_high, signal_cut)) return 1;
            }
        }
        for (int i = 0; i < background_list.size(); i++) {
            std::string dirname = argv[2] + std::string("/") + background_list.at(i) + "/" + argv[3];
            if (!GetRange(variable_name, dirname, "root", background_legend_list.at(i), x_low, x_high)) return 1;
        }

        // include the maximum value in the last bin
        if (x_low < x_high) x_high = std::nextafter(x_high, std::numeric_limits<double>::infinity());
    }
    if (nbins <= 0 || !std::isfinite(x_low) || !std::isfinite(x_high) || x_low >= x_high) {
        printf("Check the number of bins and the range of the x-axis.\n");
        return 1;
    }

    EventWeights::Register("MC_weight", MC_weight);

    std::string stack_title = ";" + std::string(argv[13]) + ";arbitrary unit";
    std::string output_name = argv[4] + std::string("/") + argv[5];

    std::vector<TH1D*> signal_hist;
    std::vector<TH1D*> stack_hist;

    // fill signal histograms for each lifetime
    for (int i = 0; i < life_list.size(); i++) {
        std::string signal_tag = signal_tags.at(i);
        signal_hist.push_back(new TH1D(signal_tag.c_str(), stack_title.c_str(), nbins, x_low, x_high));
        signal_hist.at(i)->SetDirectory(nullptr);
        signal_hist.at(i)->Sumw2();

        for (int j = 0; j < signal_list.size(); j++) {
            std::string dirname = argv[2] + std::string("/") + signal_list.at(j) + "/" + argv[3];
            if (!FillHistogram(signal_hist.at(i), variable_name, dirname, signal_tag, signal_label_list.at(j), signal_cut)) {
                for (int k = 0; k < signal_hist.size(); k++) delete signal_hist.at(k);
                return 1;
            }
        }

        double sum_int = signal_hist.at(i)->Integral();
        if (sum_int <= 0 || !std::isfinite(sum_int)) {
            printf("Cannot normalize %s for %s.\n", variable_name.c_str(), signal_tag.c_str());
            for (int j = 0; j < signal_hist.size(); j++) delete signal_hist.at(j);
            return 1;
        }
        signal_hist.at(i)->Scale(1.0 / sum_int, "width");
        signal_hist.at(i)->SetLineWidth(3);
        signal_hist.at(i)->SetLineColor(signal_colors.at(i));
        signal_hist.at(i)->SetFillStyle(0);
    }

    // combine background samples with the same legend
    std::vector<std::string> stack_label_list = background_legend_list;
    removeDuplicates(stack_label_list);
    for (int i = 0; i < stack_label_list.size(); i++) {
        stack_hist.push_back(new TH1D(("bkg_" + std::to_string(i)).c_str(), stack_title.c_str(), nbins, x_low, x_high));
        stack_hist.at(i)->SetDirectory(nullptr);
        stack_hist.at(i)->Sumw2();
    }
    for (int i = 0; i < background_list.size(); i++) {
        int label_index = std::find(stack_label_list.begin(), stack_label_list.end(), background_legend_list.at(i)) - stack_label_list.begin();
        std::string dirname = argv[2] + std::string("/") + background_list.at(i) + "/" + argv[3];
        if (!FillHistogram(stack_hist.at(label_index), variable_name, dirname, "root", background_legend_list.at(i))) {
            for (int j = 0; j < signal_hist.size(); j++) delete signal_hist.at(j);
            for (int j = 0; j < stack_hist.size(); j++) delete stack_hist.at(j);
            return 1;
        }
    }

    // stack histogram
    THStack* stack = new THStack("stack", stack_title.c_str());
    TH1D* stack_error = nullptr;
    if (!stack_hist.empty()) {
        // normalize the sum of background histograms
        stack_error = new TH1D("stack_error", stack_title.c_str(), nbins, x_low, x_high);
        stack_error->SetDirectory(nullptr);
        stack_error->Sumw2();
        for (int i = 0; i < stack_hist.size(); i++) stack_error->Add(stack_hist.at(i));
        double sum_int = stack_error->Integral();
        if (sum_int <= 0 || !std::isfinite(sum_int)) {
            printf("Cannot normalize the background distribution of %s.\n", variable_name.c_str());
            delete stack;
            delete stack_error;
            for (int i = 0; i < signal_hist.size(); i++) delete signal_hist.at(i);
            for (int i = 0; i < stack_hist.size(); i++) delete stack_hist.at(i);
            return 1;
        }
        stack_error->Scale(1.0 / sum_int, "width");

        for (int i = 0; i < stack_hist.size(); i++) {
            stack_hist.at(i)->Scale(1.0 / sum_int, "width");
            stack->Add(stack_hist.at(i));
        }
    }
    else {
        for (int i = 0; i < signal_hist.size(); i++) stack->Add(signal_hist.at(i));
    }

    // set palette
    gStyle->SetPalette(kPastel);

    // set maximum value of y-axis
    double real_max = (stack_hist.empty()) ? 0.0 : stack->GetMaximum();
    for (int i = 0; i < signal_hist.size(); i++) {
        if (signal_hist.at(i)->GetMaximum() > real_max) real_max = signal_hist.at(i)->GetMaximum();
    }

    // leave the upper third of the pad for the legend
    double plot_max = real_max;
    if (stack_error != nullptr) {
        for (int i = 1; i <= nbins; i++) {
            double upper = stack_error->GetBinContent(i) + stack_error->GetBinError(i);
            if (upper > plot_max) plot_max = upper;
        }
    }
    if (LogScale) {
        double plot_min = (stack_error != nullptr) ? stack_error->GetMinimum(0.0) : signal_hist.at(0)->GetMinimum(0.0);
        for (int i = 0; i < signal_hist.size(); i++) {
            if (signal_hist.at(i)->GetMinimum(0.0) < plot_min) plot_min = signal_hist.at(i)->GetMinimum(0.0);
        }
        plot_min = plot_min * 0.5;
        stack->SetMinimum(plot_min);
        stack->SetMaximum(plot_max * std::sqrt(plot_max / plot_min));
    }
    else stack->SetMaximum(plot_max * 1.5);

    // define Canvas and pad
    TCanvas* c_temp = new TCanvas("c", "", 800, 800); c_temp->cd();
    if (LogScale) gPad->SetLogy(1);
    else gPad->SetLogy(0);

    c_temp->SetLeftMargin(0.17); c_temp->SetBottomMargin(0.15);
    c_temp->SetTopMargin(0.10); c_temp->SetRightMargin(0.05);
    c_temp->SetGridx();
    if (stack_hist.empty()) stack->Draw("nostack Hist");
    else stack->Draw("pfc Hist");
    stack->GetXaxis()->SetTitleSize(0.05); stack->GetXaxis()->SetLabelSize(0.042); stack->GetXaxis()->SetTitleOffset(1.0);
    stack->GetYaxis()->SetTitleSize(0.046); stack->GetYaxis()->SetLabelSize(0.042); stack->GetYaxis()->SetTitleOffset(1.2);
    stack->GetXaxis()->SetNdivisions(505); stack->GetXaxis()->SetLabelOffset(0.01);
    stack->GetYaxis()->SetNdivisions(505);

    if (stack_error != nullptr) {
        stack_error->SetFillColor(12);
        stack_error->SetLineWidth(0);
        stack_error->SetFillStyle(3004);
        stack_error->Draw("e2 SAME");

        for (int i = 0; i < signal_hist.size(); i++) signal_hist.at(i)->Draw("Hist SAME");
    }

    // set legend
    TLegend* legend = new TLegend(0.19, 0.665, 0.94, 0.895);
    for (int i = 0; i < stack_label_list.size(); i++) {
        legend->AddEntry(stack_hist.at(i), stack_label_list.at(i).c_str(), "f");
    }
    if (stack_error != nullptr) legend->AddEntry(stack_error, "MC stat. unc.", "f");
    for (int i = 0; i < life_list.size(); i++) {
        legend->AddEntry(signal_hist.at(i), ("c#tau_{a} = " + std::format("{:g}", life_list.at(i)) + " mm").c_str(), "l");
    }
    legend->SetNColumns(3);

    legend->SetFillStyle(0); legend->SetLineWidth(0); legend->SetTextSize(0.031);
    legend->Draw();

    // write Belle text
    TPaveText* pt_belle = new TPaveText(0.345, 0.905, 0.60, 0.955, "NDC NB");
    pt_belle->SetTextSize(0.05); pt_belle->SetFillStyle(0); pt_belle->SetLineWidth(0); pt_belle->SetTextAlign(11); pt_belle->AddText("Belle II"); pt_belle->Draw();
    TPaveText* pt_mass = new TPaveText(0.53, 0.90, 0.95, 0.955, "NDC NB");
    pt_mass->SetTextFont(42); pt_mass->SetTextSize(0.038); pt_mass->SetFillStyle(0); pt_mass->SetLineWidth(0); pt_mass->SetTextAlign(11); pt_mass->AddText(("m_{a} = " + std::format("{:g}", mass) + " GeV/c^{2}").c_str()); pt_mass->Draw();

    // draw lines without arrows
    gPad->Update();
    double line_min = 0;
    if (gPad->GetLogy()) line_min = std::pow(10.0, gPad->GetUymin());

    for (double value : cut_lines) {
        TLine* line = new TLine(value, line_min, value, real_max);
        line->SetLineColor(kRed);
        line->SetLineStyle(5);
        line->SetLineWidth(4);
        line->SetBit(TObject::kCanDelete);
        line->Draw();
    }

    c_temp->Print((output_name + ".pdf").c_str(), "pdf Portrait");
    c_temp->SaveAs((output_name + ".png").c_str());

    // free memory
    delete c_temp;
    delete legend;
    delete pt_belle;
    delete pt_mass;
    delete stack;
    delete stack_error;
    for (int i = 0; i < signal_hist.size(); i++) delete signal_hist.at(i);
    for (int i = 0; i < stack_hist.size(); i++) delete stack_hist.at(i);

    return 0;
}
