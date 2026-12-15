#include <stdio.h>
#include <string>
#include <vector>
#include <cmath>
#include <format>

#include "TCanvas.h"
#include "TH2D.h"
#include "TLatex.h"
#include "TLine.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "functions.h"

double deltaE_peak_g;
double deltaE_left_sigma_g;
double deltaE_right_sigma_g;
double M_peak_g;
double M_left_sigma_g;
double M_right_sigma_g;

double GetM_ABCD(std::vector<double> variables_) {
    double M = variables_.at(0);
    if ((M_peak_g - 20 * M_left_sigma_g < M) && (M <= M_peak_g + 20 * M_right_sigma_g)) return M;
    else return NAN;
}

double GetBDT_ABCD_one(std::vector<double> variables_) {
    double deltaE = variables_.at(1);
    if ((deltaE_peak_g - 5 * deltaE_left_sigma_g < deltaE) && (deltaE <= deltaE_peak_g + 5 * deltaE_right_sigma_g)) return variables_.at(2);
    else return NAN;
}

double GetBDT_ABCD_two(std::vector<double> variables_) {
    double deltaE = variables_.at(1);
    if ((deltaE_peak_g - 15 * deltaE_left_sigma_g < deltaE) && (deltaE <= deltaE_peak_g - 5 * deltaE_left_sigma_g)) return variables_.at(2);
    else return NAN;
}

void DrawABCDLabel(double M_, double BDT_, double M_range_, const char* text_) {
    TLatex label;
    label.SetTextFont(62);
    label.SetTextSize(0.045);
    label.SetTextAlign(22);

    // white outline
    label.SetTextColor(kWhite);
    for (int i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            if (i == 0 && j == 0) continue;
            label.DrawLatex(M_ + i * 0.006 * M_range_, BDT_ + j * 0.005, text_);
        }
    }
    label.SetTextColor(kBlack);
    label.DrawLatex(M_, BDT_, text_);
}

void DrawABCD(TH2D* hist_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double BDT_cut_, double sideband_BDT_cut_, const char* filename_) {
    double M_min = M_peak_ - 20 * M_left_sigma_;
    double M_max = M_peak_ + 20 * M_right_sigma_;
    double M_left = M_peak_ - sizeM * M_left_sigma_;
    double M_right = M_peak_ + sizeM * M_right_sigma_;

    TCanvas* canvas = new TCanvas("canvas", "", 800, 800);
    canvas->cd();
    canvas->SetLeftMargin(0.14); canvas->SetBottomMargin(0.15); canvas->SetRightMargin(0.22);
    hist_->SetStats(false);
    hist_->GetXaxis()->SetTitleSize(0.05); hist_->GetXaxis()->SetLabelSize(0.045); hist_->GetXaxis()->SetTitleOffset(1.1);
    hist_->GetYaxis()->SetTitleSize(0.05); hist_->GetYaxis()->SetLabelSize(0.045); hist_->GetYaxis()->SetTitleOffset(1.2);
    hist_->GetZaxis()->SetTitleSize(0.05); hist_->GetZaxis()->SetLabelSize(0.045); hist_->GetZaxis()->SetTitleOffset(1.6);
    hist_->GetXaxis()->SetNdivisions(505);
    hist_->GetZaxis()->SetNdivisions(505);
    hist_->GetZaxis()->SetMaxDigits(3);
    hist_->Draw("COLZ");

    // ABCD boundaries
    TLine line;
    line.SetLineWidth(3);
    line.DrawLine(M_min, BDT_cut_, M_max, BDT_cut_);
    line.DrawLine(M_min, sideband_BDT_cut_, M_max, sideband_BDT_cut_);
    line.DrawLine(M_left, sideband_BDT_cut_, M_left, 1.0);
    line.DrawLine(M_right, sideband_BDT_cut_, M_right, 1.0);

    // ABCD labels
    double high = 1.05;
    double low = (sideband_BDT_cut_ + BDT_cut_) / 2.0;
    double M_range = M_max - M_min;
    DrawABCDLabel((M_left + M_right) / 2.0, high, M_range, "A");
    DrawABCDLabel((M_min + M_left) / 2.0, high, M_range, "B");
    DrawABCDLabel((M_right + M_max) / 2.0, high, M_range, "B");
    DrawABCDLabel((M_left + M_right) / 2.0, low, M_range, "C");
    DrawABCDLabel((M_min + M_left) / 2.0, low, M_range, "D");
    DrawABCDLabel((M_right + M_max) / 2.0, low, M_range, "D");

    canvas->Print(filename_, "pdf Portrait");
    delete canvas;
}

int main(int argc, char* argv[]) {
    /*
    * argv[1]: input path 1
    * argv[2]: input path 2
    * argv[3]: output path
    * argv[4]: signal list (separated by colon)
    * argv[5]: background list (separated by colon)
    * argv[6]: mass
    * argv[7]: lifetime
    * argv[8]: A constant
    * argv[9]: B constant
    */

    double mass = std::stod(argv[6]);
    double life = std::stod(argv[7]);
    int A = std::stoi(argv[8]);
    int B = std::stoi(argv[9]);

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

    std::string strMass = std::format("{:g}", mass);
    std::string strLife = std::format("{:g}", life);
    std::string strA;
    std::string strB;
    if (A >= 0) strA = std::to_string(A);
    else strA = "m" + std::to_string(std::abs(A));
    if (B >= 0) strB = std::to_string(B);
    else strB = "m" + std::to_string(std::abs(B));

    std::string BDT_output_1_name = "BDT_output_1_" + strMass + "_" + strLife + "_" + strA + "_" + strB;
    std::string BDT_output_2_name = "BDT_output_2_" + strMass + "_" + strLife + "_" + strA + "_" + strB;

    std::string ALP_name = "alpha_mass" + strMass + "_life" + strLife + "_A" + std::to_string(A) + "_B" + std::to_string(B) + "_";
    std::string parameters = strMass + "_" + strLife + "_" + std::to_string(A) + "_" + std::to_string(B);

    std::vector<std::string> signal_list = split(argv[4], ':');
    std::vector<std::string> background_list = split(argv[5], ':');

    double theta;
    double BDT_cut_1 = 0.0;
    double BDT_cut_2 = 0.0;
    double sideband_BDT_cut_1;
    double sideband_BDT_cut_2;

    ReadResolution((std::string(argv[1]) + "/" + ALP_name + "M_deltaE_result.txt").c_str(), &deltaE_peak_g, &deltaE_left_sigma_g, &deltaE_right_sigma_g, &M_peak_g, &M_left_sigma_g, &M_right_sigma_g, &theta);
    ReadFOM((std::string(argv[1]) + "/GridSearch_one/FOM_" + parameters + ".log").c_str(), &BDT_cut_1);
    ReadFOM((std::string(argv[1]) + "/GridSearch_two/FOM_" + parameters + ".log").c_str(), &BDT_cut_2);
    ReadABCDBoundary((std::string(argv[1]) + "/ABCD_boundary_" + parameters + ".txt").c_str(), { BDT_cut_1, BDT_cut_2 }, &sideband_BDT_cut_1, &sideband_BDT_cut_2);

    EventWeights::Register("MC_weight", MC_weight);
    EventWeights::Register("muonID_01_ALP", muonID_01_ALP);
    EventWeights::Register("muonID_01_ALP_fromPion", muonID_01_ALP_fromPion);
    EventWeights::Register("muonID_05_ALP", muonID_05_ALP);
    EventWeights::Register("muonID_05_ALP_fromPion", muonID_05_ALP_fromPion);
    EventWeights::Register("KS0_tracking_run1", KS0_tracking_MC16rd_run1);
    EventWeights::Register("KS0_tracking_run2", KS0_tracking_MC16rd_run2);

    std::string cut_region = GetBCSCut(deltaE_peak_g, deltaE_left_sigma_g, deltaE_right_sigma_g, M_peak_g, M_left_sigma_g, M_right_sigma_g);
    std::string cut_m_alpha = "(" + std::to_string(mass - M_left_cut_value) + "< extraInfo__boALP_M__bc) && (extraInfo__boALP_M__bc <" + std::to_string(mass + M_right_cut_value) + ")";

    // histogram range
    double M_min = M_peak_g - 20 * M_left_sigma_g;
    double M_max = std::nextafter(M_peak_g + 20 * M_right_sigma_g, INFINITY);
    double BDT_max = std::nextafter(1.0, INFINITY);

    // signal MC
    TH2D hist_signal_one("hist_signal_one", ";M [GeV/c^{2}];BDT1 output;Events", 50, M_min, M_max, 100, 0.0, BDT_max);
    TH2D hist_signal_two("hist_signal_two", ";M [GeV/c^{2}];BDT2 output;Events", 50, M_min, M_max, 100, 0.0, BDT_max);
    hist_signal_one.SetDirectory(nullptr);
    hist_signal_two.SetDirectory(nullptr);

    Loader loader_signal("tau_lfv");
    for (int i = 0; i < signal_list.size(); i++) loader_signal.Load((argv[1] + std::string("/") + signal_list.at(i) + std::string("/") + std::string(argv[2])).c_str(), ALP_name.c_str(), signal_list.at(i).c_str());
    loader_signal.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_signal.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "first_muon_index"},  {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_signal.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "first_muon_index"},  {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_signal.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "second_muon_index"},  {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_signal.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "second_muon_index"},  {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_signal.AddWeight("muonID_01_ALP", { {"sample", "MySampleType"}, {"index", "third_muon_index"},  {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_signal.AddWeight("muonID_01_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "third_muon_index"},  {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_signal.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_signal.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_signal.Cut(cut_region.c_str());
    loader_signal.Cut(cut_m_alpha.c_str());
    loader_signal.RandomBCS();
    loader_signal.IsBCSValid();
    loader_signal.FillCustomizedTH2D(&hist_signal_one, { "M", "deltaE", BDT_output_1_name }, GetM_ABCD, GetBDT_ABCD_one);
    loader_signal.FillCustomizedTH2D(&hist_signal_two, { "M", "deltaE", BDT_output_2_name }, GetM_ABCD, GetBDT_ABCD_two);
    loader_signal.end();

    // background MC
    TH2D hist_bkg_one("hist_bkg_one", ";M [GeV/c^{2}];BDT1 output;Events", 50, M_min, M_max, 100, 0.0, BDT_max);
    TH2D hist_bkg_two("hist_bkg_two", ";M [GeV/c^{2}];BDT2 output;Events", 50, M_min, M_max, 100, 0.0, BDT_max);
    hist_bkg_one.SetDirectory(nullptr);
    hist_bkg_two.SetDirectory(nullptr);

    Loader loader_bkg("tau_lfv");
    for (int i = 0; i < background_list.size(); i++) loader_bkg.Load((argv[1] + std::string("/") + background_list.at(i) + std::string("/") + std::string(argv[2])).c_str(), "root", background_list.at(i).c_str());
    loader_bkg.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });
    loader_bkg.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "first_muon_index"},  {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_bkg.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "first_muon_index"},  {"PID", "first_muon_mcPDG"}, {"momentum", "first_muon_p"}, {"Theta", "first_muon_theta"} });
    loader_bkg.AddWeight("muonID_05_ALP", { {"sample", "MySampleType"}, {"index", "second_muon_index"},  {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_bkg.AddWeight("muonID_05_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "second_muon_index"},  {"PID", "second_muon_mcPDG"}, {"momentum", "second_muon_p"}, {"Theta", "second_muon_theta"} });
    loader_bkg.AddWeight("muonID_01_ALP", { {"sample", "MySampleType"}, {"index", "third_muon_index"},  {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_bkg.AddWeight("muonID_01_ALP_fromPion", { {"sample", "MySampleType"}, {"index", "third_muon_index"},  {"PID", "third_muon_mcPDG"}, {"momentum", "third_muon_p"}, {"Theta", "third_muon_theta"} });
    loader_bkg.AddWeight("KS0_tracking_run1", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_bkg.AddWeight("KS0_tracking_run2", { {"sample", "MySampleType"}, {"experiment", "__experiment__"}, {"costheta", "extraInfo__boALP_cosTheta__bc"}, {"momentum", "extraInfo__boALP_p__bc"}, {"distance", "extraInfo__boALP_distance__bc"} });
    loader_bkg.Cut(cut_region.c_str());
    loader_bkg.Cut(cut_m_alpha.c_str());
    loader_bkg.RandomBCS();
    loader_bkg.IsBCSValid();
    loader_bkg.FillCustomizedTH2D(&hist_bkg_one, { "M", "deltaE", BDT_output_1_name }, GetM_ABCD, GetBDT_ABCD_one);
    loader_bkg.FillCustomizedTH2D(&hist_bkg_two, { "M", "deltaE", BDT_output_2_name }, GetM_ABCD, GetBDT_ABCD_two);
    loader_bkg.end();

    DrawABCD(&hist_signal_one, M_peak_g, M_left_sigma_g, M_right_sigma_g, BDT_cut_1, sideband_BDT_cut_1, (std::string(argv[3]) + "/" + ALP_name + "ABCD_signal_1.pdf").c_str());
    DrawABCD(&hist_signal_two, M_peak_g, M_left_sigma_g, M_right_sigma_g, BDT_cut_2, sideband_BDT_cut_2, (std::string(argv[3]) + "/" + ALP_name + "ABCD_signal_2.pdf").c_str());
    DrawABCD(&hist_bkg_one, M_peak_g, M_left_sigma_g, M_right_sigma_g, BDT_cut_1, sideband_BDT_cut_1, (std::string(argv[3]) + "/" + ALP_name + "ABCD_bkg_1.pdf").c_str());
    DrawABCD(&hist_bkg_two, M_peak_g, M_left_sigma_g, M_right_sigma_g, BDT_cut_2, sideband_BDT_cut_2, (std::string(argv[3]) + "/" + ALP_name + "ABCD_bkg_2.pdf").c_str());

    return 0;
}
