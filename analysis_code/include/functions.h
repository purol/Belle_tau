#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stdio.h>
#include <string>
#include <cmath>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <limits>
#include <stdexcept>

#include "TSystemDirectory.h"
#include "TList.h"
#include "TSystemFile.h"
#include "TString.h"
#include "TCollection.h"
#include "TH1.h"
#include "TMath.h"
#include "RooDataSet.h"
#include "RooArgSet.h"

#include "base.h"
#include "constants.h"

inline std::string GetBCSCut(double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_) {
    // Use the same candidate range for nominal and varied selections. Apply the final region after BCS.
    std::string cut_M = "((" + std::to_string(M_peak_ - sizeM_BCS * M_left_sigma_) + " < M) && (M < " + std::to_string(M_peak_ + sizeM_BCS * M_right_sigma_) + "))";
    std::string cut_deltaE = "((" + std::to_string(deltaE_peak_ - sizeDeltaE_left_BCS * deltaE_left_sigma_) + " <= deltaE) && (deltaE < " + std::to_string(deltaE_peak_ + sizeDeltaE_right_BCS * deltaE_right_sigma_) + "))";
    return "(" + cut_M + "&&" + cut_deltaE + ")";
}

void ReadResolution(const char* filename_, double* deltaE_peak_, double* deltaE_left_sigma_, double* deltaE_right_sigma_, double* M_peak_, double* M_left_sigma_, double* M_right_sigma_, double* theta_) {
    FILE* fp = fopen(filename_, "r");

    double mean_M;
    double sigma_left_M;
    double sigma_right_M;
    int result_M;

    double mean_deltaE;
    double sigma_left_deltaE;
    double sigma_right_deltaE;
    int result_deltaE;

    double theta;

    fscanf(fp, "%lf %lf %lf %d\n", &mean_M, &sigma_left_M, &sigma_right_M, &result_M);
    fscanf(fp, "%lf %lf %lf %d\n", &mean_deltaE, &sigma_left_deltaE, &sigma_right_deltaE, &result_deltaE);
    fscanf(fp, "%lf\n", &theta);

    fclose(fp);

    *deltaE_peak_ = mean_deltaE;
    *deltaE_left_sigma_ = sigma_left_deltaE;
    *deltaE_right_sigma_ = sigma_right_deltaE;

    *M_peak_ = mean_M;
    *M_left_sigma_ = sigma_left_M;
    *M_right_sigma_ = sigma_right_M;

    *theta_ = theta;
}

void ReadFOM(const char* filename, double* cut_value_) {
    std::ifstream logFile(filename);
    if (!logFile.is_open()) {
        std::cerr << "Error: Could not open FOM.log file!" << std::endl;
        return;
    }

    std::string line;
    double cutValue = 0.0;

    while (std::getline(logFile, line)) {
        // Check if the line contains "Cut value:"
        if (line.find("Cut value:") != std::string::npos) {
            std::istringstream iss(line);
            std::string temp;
            iss >> temp >> temp; // Skip "Cut" and "value:"
            iss >> cutValue;     // Read the actual cut value
            break;               // Stop searching after finding the cut value
        }
    }

    logFile.close();

    if (cutValue != 0.0) {
        std::cout << "[ReadFOM] Cut value extracted: " << cutValue << std::endl;
    }
    else {
        std::cerr << "[ReadFOM] Error: Cut value not found in the log file!" << std::endl;
    }

    *cut_value_ = cutValue;

}

void ReadABCDBoundary(const char* filename_, const std::vector<double>& BDT_cuts_, double* sideband_BDT_cut_1_, double* sideband_BDT_cut_2_, double* validation_BDT_cut_1_ = nullptr, double* validation_BDT_cut_2_ = nullptr) {
    std::ifstream input(filename_);
    if (!input.is_open()) throw std::runtime_error("[ReadABCDBoundary] cannot open " + std::string(filename_) + "; run GetABCDBoundary first");

    // One row per deltaE region: O_cut, C/D lower boundary, validation internal boundary.
    std::vector<double> sideband_BDT_cuts;
    std::vector<double> validation_BDT_cuts;
    for (int i = 0; i < 2; i++) {
        double BDT_cut;
        double sideband_BDT_cut;
        double validation_BDT_cut;
        if (!(input >> BDT_cut >> sideband_BDT_cut >> validation_BDT_cut)) throw std::runtime_error("[ReadABCDBoundary] invalid boundary file: " + std::string(filename_));
        if (!std::isfinite(BDT_cut) || !std::isfinite(sideband_BDT_cut) || !std::isfinite(validation_BDT_cut) || BDT_cut <= 0.0 || BDT_cut > 1.0 || validation_BDT_cut < 0.0 || validation_BDT_cut > sideband_BDT_cut || sideband_BDT_cut > BDT_cut) {
            throw std::runtime_error("[ReadABCDBoundary] invalid BDT boundaries: " + std::string(filename_));
        }
        if (!std::isfinite(BDT_cuts_.at(i)) || std::fabs(BDT_cut - BDT_cuts_.at(i)) > 1e-12) throw std::runtime_error("[ReadABCDBoundary] O_cut differs from FOM; regenerate " + std::string(filename_));
        sideband_BDT_cuts.push_back(sideband_BDT_cut);
        validation_BDT_cuts.push_back(validation_BDT_cut);
    }
    std::string extra;
    if (input >> extra) throw std::runtime_error("[ReadABCDBoundary] unexpected content in " + std::string(filename_));

    *sideband_BDT_cut_1_ = sideband_BDT_cuts.at(0);
    *sideband_BDT_cut_2_ = sideband_BDT_cuts.at(1);
    if (validation_BDT_cut_1_ != nullptr) *validation_BDT_cut_1_ = validation_BDT_cuts.at(0);
    if (validation_BDT_cut_2_ != nullptr) *validation_BDT_cut_2_ = validation_BDT_cuts.at(1);
    for (int i = 0; i < 2; i++) printf("[ReadABCDBoundary] region %d: C/D lower boundary=%.17g, validation internal boundary=%.17g\n", i + 1, sideband_BDT_cuts.at(i), validation_BDT_cuts.at(i));
}

void WriteABCDBoundary(const char* filename_, const std::vector<double>& BDT_cuts_, const std::vector<double>& sideband_BDT_cuts_, const std::vector<double>& validation_BDT_cuts_) {
    FILE* fp = fopen(filename_, "w");
    if (fp == nullptr) throw std::runtime_error("[WriteABCDBoundary] cannot open " + std::string(filename_));

    // Keep enough digits to recover the same double values in every program.
    for (int i = 0; i < 2; i++) {
        if (fprintf(fp, "%.17g %.17g %.17g\n", BDT_cuts_.at(i), sideband_BDT_cuts_.at(i), validation_BDT_cuts_.at(i)) < 0) {
            fclose(fp);
            throw std::runtime_error("[WriteABCDBoundary] cannot write " + std::string(filename_));
        }
    }
    if (fclose(fp) != 0) throw std::runtime_error("[WriteABCDBoundary] cannot close " + std::string(filename_));
    printf("[WriteABCDBoundary] boundaries saved: %s\n", filename_);
}

std::string get_ellipse_region_one(const char* deltaE_name_, const char* M_name_, double sigma_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double theta_) {

    // ellipse variable
    std::string x_var = "((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::cos(theta_)) + ")+(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")*(" + std::to_string(std::sin(theta_)) + "))";
    std::string y_var = "(-(" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::sin(theta_)) + ")+(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")*(" + std::to_string(std::cos(theta_)) + "))";

    // case 1
    std::string condition_one = "(((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_)) + ")<=(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")) && ((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_ - M_PI / 2.0)) + ")>(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")))";
    std::string ellipse_one = "(((" + x_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(M_right_sigma_) + ")^2) + (" + y_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(deltaE_right_sigma_) + ")^2))<=1)";

    // case 2
    std::string condition_two = "(((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_)) + ")<=(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")) && ((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_ - M_PI / 2.0)) + ")<=(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")))";
    std::string ellipse_two = "(((" + x_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(M_left_sigma_) + ")^2) + (" + y_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(deltaE_right_sigma_) + ")^2))<=1)";

    // case 3
    std::string condition_three = "(((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_)) + ")>(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")) && ((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_ - M_PI / 2.0)) + ")>(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")))";
    std::string ellipse_three = "(((" + x_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(M_right_sigma_) + ")^2) + (" + y_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(deltaE_left_sigma_) + ")^2))<=1)";

    // case 4
    std::string condition_four = "(((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_)) + ")>(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")) && ((" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")*(" + std::to_string(std::tan(theta_ - M_PI / 2.0)) + ")<=(" + std::string(deltaE_name_) + "-" + std::to_string(deltaE_peak_) + ")))";
    std::string ellipse_four = "(((" + x_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(M_left_sigma_) + ")^2) + (" + y_var + "^2)/((" + std::to_string(sigma_) + "*" + std::to_string(deltaE_left_sigma_) + ")^2))<=1)";

    std::string total = "(" + condition_one + "&&" + ellipse_one + ")||(" + condition_two + "&&" + ellipse_two + ")||(" + condition_three + "&&" + ellipse_three + ")||(" + condition_four + "&&" + ellipse_four + ")";
    
    return total;
}

std::string get_ellipse_region_two(const char* deltaE_name_, const char* M_name_, double sigma_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double theta_) {

    std::string region_one = get_ellipse_region_one(deltaE_name_, M_name_, sigma_, deltaE_peak_, deltaE_left_sigma_, deltaE_right_sigma_, M_peak_, M_left_sigma_, M_right_sigma_, theta_);

    // M direction criteria
    std::string condition_M = "((" + std::to_string(M_peak_ + std::sin(theta_) * sigma_ * deltaE_left_sigma_) + "<" + std::string(M_name_) + ") && (" + std::string(M_name_) + "<" + std::to_string(M_peak_ - std::sin(theta_) * sigma_ * deltaE_right_sigma_) + "))";

    // deltaE direction criteria
    std::string condition_deltaE = "(" + std::string(deltaE_name_) + "<((" + std::to_string(-1.0 / std::tan(theta_)) + ")*(" + std::string(M_name_) + "-" + std::to_string(M_peak_) + ")+" + std::to_string(deltaE_peak_) + "))";

    std::string total = "((" + region_one + ")<0.5) &&" + condition_M + "&&" + condition_deltaE;

    return total;
}

std::string get_square_region_one(const char* deltaE_name_, const char* M_name_, double sigma_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double theta_) {

    // M direction criteria
    std::string condition_M = "((" + std::to_string(M_peak_ - sigma_ * M_left_sigma_) + "<" + std::string(M_name_) + ") && (" + std::string(M_name_) + "< " + std::to_string(M_peak_ + sigma_ * M_right_sigma_) + "))";

    // deltaE direction criteria
    std::string condition_deltaE = "((" + std::to_string(deltaE_peak_ - sigma_ * deltaE_left_sigma_) + "< " + std::string(deltaE_name_) + ") && (" + std::string(deltaE_name_) + " < " + std::to_string(deltaE_peak_ + sigma_ * deltaE_right_sigma_) + "))";

    std::string total = condition_M + "&&" + condition_deltaE;

    return total;

}

std::string get_square_region_two(const char* deltaE_name_, const char* M_name_, double sigma_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double theta_) {

    // M direction criteria
    std::string condition_M = "((" + std::to_string(M_peak_ - sigma_ * M_left_sigma_) + "<" + std::string(M_name_) + ") && (" + std::string(M_name_) + "< " + std::to_string(M_peak_ + sigma_ * M_right_sigma_) + "))";

    // deltaE direction criteria
    std::string condition_deltaE = "(" + std::string(deltaE_name_) + "< " + std::to_string(deltaE_peak_ - sigma_ * deltaE_left_sigma_) + ")";

    std::string total = condition_M + "&&" + condition_deltaE;

    return total;

}

void My_load_files(const char* dirname, std::vector<std::string>* names) {
    TSystemDirectory dir(dirname, dirname);
    TList* files = dir.GetListOfFiles();
    if (files) {
        TSystemFile* file;
        TString fname;
        TIter next(files);
        while ((file = (TSystemFile*)next())) {
            fname = file->GetName();
            if (!file->IsDirectory() && fname.EndsWith(".root")) {
                names->push_back(fname.Data());
            }
        }
    }
}

void My_load_files(const char* dirname, std::vector<std::string>* names, const char* included_string) {
    TSystemDirectory dir(dirname, dirname);
    TList* files = dir.GetListOfFiles();
    if (files) {
        TSystemFile* file;
        TString fname;
        TIter next(files);
        while ((file = (TSystemFile*)next())) {
            fname = file->GetName();
            if (!file->IsDirectory() && fname.EndsWith(".root") && fname.Contains(included_string)) {
                names->push_back(fname.Data());
            }
        }
    }
}

std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> result;
    std::stringstream ss(s);
    std::string item;

    while (std::getline(ss, item, delimiter)) {
        if (!item.empty()) {
            result.push_back(item);
        }
    }

    return result;
}

void ReadPCA(const char* filename, TH1D* signal_MC_th1d_nominal, TH1D* bkg_MC_th1d_nominal, const char* syst_name, std::vector<TH1D*>* signal_MC_th1d_syst, std::vector<TH1D*>* bkg_MC_th1d_syst) {
    FILE* fp = fopen(filename, "r");

    int Nbin = -1;
    int NComponent = -1;
    std::vector<double> eigen_values;
    std::vector<std::vector<double>> eigen_vectors;

    fscanf(fp, "%d,%d\n", &Nbin, &NComponent);
    for (int i = 0; i < NComponent; i++) {
        double eigen_value = -1;
        fscanf(fp, "%lf\n", &eigen_value);
        eigen_values.push_back(eigen_value);

        std::vector<double> eigen_vector;
        for (int j = 0; j < Nbin; j++) {
            double element = -1;
            fscanf(fp, "%lf\n", &element);
            eigen_vector.push_back(element);
        }
        eigen_vectors.push_back(eigen_vector);
    }
    fclose(fp);

    if (Nbin != (signal_MC_th1d_nominal->GetNbinsX() + bkg_MC_th1d_nominal->GetNbinsX())) {
        throw std::runtime_error("[ReadToys] Unexpected Nbin value");
    }

    for (int i = 0; i < NComponent; i++) {

        std::string hist_name_signal = std::string("signal_hist_") + syst_name;
        std::string hist_name_bkg = std::string("bkg_hist_") + syst_name;

        TH1D* temp_signal_p = new TH1D((hist_name_signal + "_p_" + std::to_string(i)).c_str(), ";;", signal_MC_th1d_nominal->GetNbinsX(), signal_MC_th1d_nominal->GetXaxis()->GetXmin(), signal_MC_th1d_nominal->GetXaxis()->GetXmax());
        for (int j = 0; j < signal_MC_th1d_nominal->GetNbinsX(); j++) {
            temp_signal_p->SetBinContent(j + 1, (1.0 + eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinContent(j + 1));
            temp_signal_p->SetBinError(j + 1, (1.0 + eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinError(j + 1));
        }
        signal_MC_th1d_syst->push_back(temp_signal_p);

        TH1D* temp_signal_n = new TH1D((hist_name_signal + "_n_" + std::to_string(i)).c_str(), ";;", signal_MC_th1d_nominal->GetNbinsX(), signal_MC_th1d_nominal->GetXaxis()->GetXmin(), signal_MC_th1d_nominal->GetXaxis()->GetXmax());
        for (int j = 0; j < signal_MC_th1d_nominal->GetNbinsX(); j++) {
            temp_signal_n->SetBinContent(j + 1, (1.0 - eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinContent(j + 1));
            temp_signal_n->SetBinError(j + 1, (1.0 - eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinError(j + 1));
        }
        signal_MC_th1d_syst->push_back(temp_signal_n);

        TH1D* temp_bkg_p = new TH1D((hist_name_bkg + "_p_" + std::to_string(i)).c_str(), ";;", bkg_MC_th1d_nominal->GetNbinsX(), bkg_MC_th1d_nominal->GetXaxis()->GetXmin(), bkg_MC_th1d_nominal->GetXaxis()->GetXmax());
        for (int j = 0; j < bkg_MC_th1d_nominal->GetNbinsX(); j++) {
            temp_bkg_p->SetBinContent(j + 1, (1.0 + eigen_values.at(i) * eigen_vectors.at(i).at(j + signal_MC_th1d_nominal->GetNbinsX())) * bkg_MC_th1d_nominal->GetBinContent(j + 1));
            temp_bkg_p->SetBinError(j + 1, (1.0 + eigen_values.at(i) * eigen_vectors.at(i).at(j + signal_MC_th1d_nominal->GetNbinsX())) * bkg_MC_th1d_nominal->GetBinError(j + 1));
        }
        bkg_MC_th1d_syst->push_back(temp_bkg_p);

        TH1D* temp_bkg_n = new TH1D((hist_name_bkg + "_n_" + std::to_string(i)).c_str(), ";;", bkg_MC_th1d_nominal->GetNbinsX(), bkg_MC_th1d_nominal->GetXaxis()->GetXmin(), bkg_MC_th1d_nominal->GetXaxis()->GetXmax());
        for (int j = 0; j < bkg_MC_th1d_nominal->GetNbinsX(); j++) {
            temp_bkg_n->SetBinContent(j + 1, (1.0 - eigen_values.at(i) * eigen_vectors.at(i).at(j + signal_MC_th1d_nominal->GetNbinsX())) * bkg_MC_th1d_nominal->GetBinContent(j + 1));
            temp_bkg_n->SetBinError(j + 1, (1.0 - eigen_values.at(i) * eigen_vectors.at(i).at(j + signal_MC_th1d_nominal->GetNbinsX())) * bkg_MC_th1d_nominal->GetBinError(j + 1));
        }
        bkg_MC_th1d_syst->push_back(temp_bkg_n);

    }

}

void ReadPCA(const char* filename, TH1D* signal_MC_th1d_nominal, const char* syst_name, std::vector<TH1D*>* signal_MC_th1d_syst) {
    FILE* fp = fopen(filename, "r");
    if (fp == nullptr) throw std::runtime_error(std::string("Cannot read ") + filename);

    int Nbin = -1;
    int NComponent = -1;
    std::vector<double> eigen_values;
    std::vector<std::vector<double>> eigen_vectors;

    fscanf(fp, "%d,%d\n", &Nbin, &NComponent);
    for (int i = 0; i < NComponent; i++) {
        double eigen_value = -1;
        fscanf(fp, "%lf\n", &eigen_value);
        eigen_values.push_back(eigen_value);

        std::vector<double> eigen_vector;
        for (int j = 0; j < Nbin; j++) {
            double element = -1;
            fscanf(fp, "%lf\n", &element);
            eigen_vector.push_back(element);
        }
        eigen_vectors.push_back(eigen_vector);
    }
    fclose(fp);

    if (Nbin != signal_MC_th1d_nominal->GetNbinsX()) {
        throw std::runtime_error("[ReadToys] Unexpected Nbin value");
    }

    for (int i = 0; i < NComponent; i++) {

        std::string hist_name_signal = std::string("signal_hist_") + syst_name;

        TH1D* temp_signal_p = new TH1D((hist_name_signal + "_p_" + std::to_string(i)).c_str(), ";;", signal_MC_th1d_nominal->GetNbinsX(), signal_MC_th1d_nominal->GetXaxis()->GetXmin(), signal_MC_th1d_nominal->GetXaxis()->GetXmax());
        for (int j = 0; j < signal_MC_th1d_nominal->GetNbinsX(); j++) {
            temp_signal_p->SetBinContent(j + 1, (1.0 + eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinContent(j + 1));
            temp_signal_p->SetBinError(j + 1, (1.0 + eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinError(j + 1));
        }
        signal_MC_th1d_syst->push_back(temp_signal_p);

        TH1D* temp_signal_n = new TH1D((hist_name_signal + "_n_" + std::to_string(i)).c_str(), ";;", signal_MC_th1d_nominal->GetNbinsX(), signal_MC_th1d_nominal->GetXaxis()->GetXmin(), signal_MC_th1d_nominal->GetXaxis()->GetXmax());
        for (int j = 0; j < signal_MC_th1d_nominal->GetNbinsX(); j++) {
            temp_signal_n->SetBinContent(j + 1, (1.0 - eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinContent(j + 1));
            temp_signal_n->SetBinError(j + 1, (1.0 - eigen_values.at(i) * eigen_vectors.at(i).at(j)) * signal_MC_th1d_nominal->GetBinError(j + 1));
        }
        signal_MC_th1d_syst->push_back(temp_signal_n);

    }

}

void ReadPCA_remain(const char* filename, TH1D* signal_MC_th1d_nominal, TH1D* signal_MC_th1d_relative_syst) {
    FILE* fp = fopen(filename, "r");
    if (fp == nullptr) throw std::runtime_error(std::string("Cannot read ") + filename);

    int Nbin = -1;

    std::vector<double> relative_uncertainties;

    fscanf(fp, "%d\n", &Nbin);
    for(int i = 0; i < Nbin; i++) {
        double element = -1;
        fscanf(fp, "%lf\n", &element);
        relative_uncertainties.push_back(element);
    }
    fclose(fp);

    if (Nbin != signal_MC_th1d_nominal->GetNbinsX()) {
        throw std::runtime_error("[ReadPCA_remain] Unexpected Nbin value");
    }

    for(int i = 0; i < Nbin; i++) {
        double previous_relative_error = signal_MC_th1d_relative_syst->GetBinContent(i + 1);
        signal_MC_th1d_relative_syst->SetBinContent(i + 1, std::sqrt(previous_relative_error * previous_relative_error + relative_uncertainties.at(i) * relative_uncertainties.at(i)));
    }

}

inline void ReadFBDTSyst(const std::string& filename_, const std::vector<double>& low_cut_, const std::vector<double>& high_cut_, TH1D* nominal_, std::vector<TH1D*>* signal_FBDT_) {
    auto columns = ReadCSVColumns(filename_, { "region", "bdt_range", "nominal_low_cut", "nominal_high_cut", "abs_syst", "valid" });
    std::vector<double> syst(4, -1.0);
    if (columns.at(0).size() != 4 || nominal_->GetNbinsX() != 8) throw std::runtime_error("[ReadFBDTSyst] Unexpected bin count in " + filename_);

    for (int i = 0; i < 4; i++) {
        int region = std::stoi(columns.at(0).at(i));
        std::string range = columns.at(1).at(i);
        double low = std::stod(columns.at(2).at(i));
        double high = std::stod(columns.at(3).at(i));
        double error = std::stod(columns.at(4).at(i));
        if ((region != 1 && region != 2) || (range != "high" && range != "low") || std::stoi(columns.at(5).at(i)) != 1 ||
            !std::isfinite(error) || error < 0.0 || error > 1.0 || low != low_cut_.at(region - 1) || high != high_cut_.at(region - 1)) {
            throw std::runtime_error("[ReadFBDTSyst] Invalid efficiency or inconsistent cuts in " + filename_);
        }
        int index = 2 * (region - 1) + (range == "low");
        if (syst.at(index) >= 0.0) throw std::runtime_error("[ReadFBDTSyst] Duplicate efficiency in " + filename_);
        syst.at(index) = error;
    }

    // A and B use the high BDT uncertainty, C and D use the low BDT uncertainty.
    // Vary only one of the eight bins at a time.
    for (int i = 0; i < 8; i++) {
        for (int sign : { 1, -1 }) {
            std::string name = std::string("signal_hist_FBDT_") + (sign == 1 ? "p_" : "n_") + std::to_string(i);
            TH1D* hist = static_cast<TH1D*>(nominal_->Clone(name.c_str()));
            double scale = 1.0 + sign * syst.at(i / 2);
            hist->SetBinContent(i + 1, scale * nominal_->GetBinContent(i + 1));
            hist->SetBinError(i + 1, scale * nominal_->GetBinError(i + 1));
            signal_FBDT_->push_back(hist);
        }
    }
}

inline void Validate_ABCD(TH1* validation_, const char* filename_, const std::vector<double>& sideband_BDT_cuts_, const std::vector<double>& validation_BDT_cuts_, std::vector<double>* validation_kappa_, std::vector<double>* validation_discrepancy_) {
    if (validation_->GetNbinsX() != 8) throw std::runtime_error("[Validate_ABCD] eight validation bins are required");

    validation_kappa_->clear();
    validation_discrepancy_->clear();
    for (int region = 1; region <= 2; region++) {
        const double Nevt_A = validation_->GetBinContent(4 * (region - 1) + 1);
        const double Nevt_B = validation_->GetBinContent(4 * (region - 1) + 2);
        const double Nevt_C = validation_->GetBinContent(4 * (region - 1) + 3);
        const double Nevt_D = validation_->GetBinContent(4 * (region - 1) + 4);

        double validation_kappa;
        double validation_discrepancy;

        // The signal-free Poisson model gives kappa_hat = N_A * N_D / (N_B * N_C).
        if (Nevt_B != 0.0 && Nevt_C != 0.0) {
            validation_kappa = (Nevt_A / Nevt_B) * (Nevt_D / Nevt_C);
            validation_discrepancy = std::fabs(validation_kappa - 1.0);
        }
        else {
            if (Nevt_A == 0.0 || Nevt_D == 0.0) validation_kappa = NAN;
            else validation_kappa = std::numeric_limits<double>::infinity();

            validation_discrepancy = std::numeric_limits<double>::infinity();
        }

        validation_kappa_->push_back(validation_kappa);
        validation_discrepancy_->push_back(validation_discrepancy);
    }

    FILE* fp = fopen(filename_, "w");
    if (fp == nullptr) throw std::runtime_error("[Validate_ABCD] cannot write the validation report");

    fprintf(fp, "Independent signal-free eight-bin Poisson validation; the two deltaE regions factorize.\n");
    fprintf(fp, "discrepancy = abs(kappa_hat - 1); no nominal correction.\n");
    fprintf(fp, "Down/up A templates: max(0, 1-discrepancy), 1+discrepancy; B/C/D unchanged.\n");
    fprintf(fp, "A non-finite or undefined kappa_hat cannot supply a finite systematic; no fallback or pseudocounts.\n");

    for (int region = 1; region <= 2; region++) {
        double validation_kappa = validation_kappa_->at(region - 1);
        double validation_discrepancy = validation_discrepancy_->at(region - 1);
        fprintf(fp, "region %d\n", region);
        fprintf(fp, "  validation BDT: 0 < O_BDT < %.17g; C/D <= %.17g < A/B\n", sideband_BDT_cuts_.at(region - 1), validation_BDT_cuts_.at(region - 1));
        fprintf(fp, "  A+B=%.17g C+D=%.17g\n", validation_->GetBinContent(4 * (region - 1) + 1) + validation_->GetBinContent(4 * (region - 1) + 2), validation_->GetBinContent(4 * (region - 1) + 3) + validation_->GetBinContent(4 * (region - 1) + 4));

        for (int j = 1; j <= 4; j++) fprintf(fp, "  bin %d: observed=%.17g\n", 4 * (region - 1) + j, validation_->GetBinContent(4 * (region - 1) + j));
        fprintf(fp, "  kappa_hat=%.17g discrepancy=%.17g\n", validation_kappa, validation_discrepancy);
        
        printf("[ABCD validation] region %d: kappa=%g, non-closure uncertainty=%g\n", region, validation_kappa, validation_discrepancy);
        if (!std::isfinite(validation_discrepancy)) printf("[ABCD validation] region %d: a finite systematic cannot be determined from these observations\n", region);
        else if (validation_discrepancy > 1.0) printf("[ABCD validation] region %d: the down variation is limited to zero yield\n", region);
    }

    fclose(fp);
}

inline double mapping_function_ABCD(std::vector<double> variables_, double BDT_cut_1_, double BDT_cut_2_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double M_size_, double validation_BDT_cut_1_, double validation_BDT_cut_2_, double sideband_BDT_cut_1_, double sideband_BDT_cut_2_, bool validation_, int fluc_mode = -1) {
    /*
     * fluc_mode
     * -1: no fluctuation
     *  0: M positive
     *  1: M negative
     *  2: deltaE positive
     *  3: deltaE negative
    */
    double M = variables_.at(0);
    double deltaE = variables_.at(1);
    double BDT_1 = variables_.at(2);
    double BDT_2 = variables_.at(3);
    double M_shift = 0.0;
    double deltaE_shift = 0.0;
    if (fluc_mode == 0) M_shift = 1.0;
    else if (fluc_mode == 1) M_shift = -1.0;
    else if (fluc_mode == 2) deltaE_shift = 1.0;
    else if (fluc_mode == 3) deltaE_shift = -1.0;

    int region = 0;
    if (((deltaE_peak_ - (5.0 - deltaE_shift) * deltaE_left_sigma_) < deltaE) && (deltaE <= (deltaE_peak_ + (5.0 + deltaE_shift) * deltaE_right_sigma_))) region = 1;
    else if (((deltaE_peak_ - (15.0 - deltaE_shift) * deltaE_left_sigma_) < deltaE) && (deltaE <= (deltaE_peak_ - (5.0 - deltaE_shift) * deltaE_left_sigma_))) region = 2;
    else return NAN;

    // Shift the common and outer boundaries together for resolution variations.
    double central_lower = M_peak_ - (M_size_ - M_shift) * M_left_sigma_;
    double central_upper = M_peak_ + (M_size_ + M_shift) * M_right_sigma_;
    double sideband_left_lower = M_peak_ - (20.0 - M_shift) * M_left_sigma_;
    double sideband_left_upper = M_peak_ - (5.0 - M_shift) * M_left_sigma_;
    double sideband_right_lower = M_peak_ + (5.0 + M_shift) * M_right_sigma_;
    double sideband_right_upper = M_peak_ + (20.0 + M_shift) * M_right_sigma_;

    double BDT;
    double BDT_cut;
    double validation_BDT_cut;
    double sideband_BDT_cut;
    if (region == 1) {
        BDT = BDT_1;
        BDT_cut = BDT_cut_1_;
        validation_BDT_cut = validation_BDT_cut_1_;
        sideband_BDT_cut = sideband_BDT_cut_1_;
    }
    else {
        BDT = BDT_2;
        BDT_cut = BDT_cut_2_;
        validation_BDT_cut = validation_BDT_cut_2_;
        sideband_BDT_cut = sideband_BDT_cut_2_;
    }

    bool central;
    bool sideband;
    bool high_BDT;
    bool low_BDT;
    if (validation_) {
        central = (central_lower < M) && (M < central_upper);
        sideband = ((sideband_left_lower < M) && (M < sideband_left_upper)) ||
                   ((sideband_right_lower < M) && (M < sideband_right_upper));
        high_BDT = (0.0 < BDT) && (validation_BDT_cut < BDT) && (BDT < sideband_BDT_cut);
        low_BDT = (0.0 < BDT) && (BDT <= validation_BDT_cut) && (BDT < sideband_BDT_cut);
    }
    else {
        central = (central_lower < M) && (M <= central_upper);
        sideband = ((sideband_left_lower < M) && (M <= sideband_left_upper)) ||
                   ((sideband_right_lower < M) && (M <= sideband_right_upper));
        high_BDT = BDT_cut < BDT;
        low_BDT = (sideband_BDT_cut < BDT) && (BDT < BDT_cut);
    }

    // A1, B1, C1, D1, A2, B2, C2, D2, with the same ordering for validation.
    if (central && high_BDT) return 4.0 * (region - 1) + 1.0;
    else if (sideband && high_BDT) return 4.0 * (region - 1) + 2.0;
    else if (central && low_BDT) return 4.0 * (region - 1) + 3.0;
    else if (sideband && low_BDT) return 4.0 * (region - 1) + 4.0;
    else return NAN;
}

inline double Find_BDT_boundary(std::vector<double>& BDT_values_, std::vector<double>& event_weights_, double upper_, double upper_fraction_) {
    // sort BDT values and keep the corresponding event weights
    std::vector<int> BDT_order(BDT_values_.size());
    TMath::Sort((int)BDT_values_.size(), BDT_values_.data(), BDT_order.data(), false);
    std::vector<double> sorted_BDT_values;
    std::vector<double> sorted_event_weights;
    double total = 0.0;
    for (int i = 0; i < BDT_order.size(); i++) {
        sorted_BDT_values.push_back(BDT_values_.at(BDT_order.at(i)));
        sorted_event_weights.push_back(event_weights_.at(BDT_order.at(i)));
        total += sorted_event_weights.back();
    }
    BDT_values_ = sorted_BDT_values;
    event_weights_ = sorted_event_weights;
    if (!std::isfinite(total)) throw std::runtime_error("[Find_BDT_boundary] invalid total weight");
    if (total == 0.0) {
        printf("[BDT boundary] no positive yield; use the range fraction and leave the observations empty\n");
        return upper_ * (1.0 - upper_fraction_);
    }

    // equal BDT values stay in the same region
    double target = total * upper_fraction_;
    double boundary = BDT_values_.back() + (upper_ - BDT_values_.back()) / 2.0;
    if (boundary <= BDT_values_.back()) boundary = upper_;
    double difference = target;
    double low = 0.0;
    for (int i = 0; i < BDT_values_.size(); i++) {
        low += event_weights_.at(i);
        if (i + 1 < BDT_values_.size() && BDT_values_.at(i) == BDT_values_.at(i + 1)) continue;
        double candidate_difference = std::fabs(total - low - target);
        if (candidate_difference < difference) {
            difference = candidate_difference;
            boundary = BDT_values_.at(i);
            if (i + 1 < BDT_values_.size()) {
                double midpoint = boundary + (BDT_values_.at(i + 1) - boundary) / 2.0;
                if (midpoint < BDT_values_.at(i + 1)) boundary = midpoint;
            }
        }
    }
    return boundary;
}

inline std::vector<double> GetABCDBoundary(RooDataSet& data_, double BDT_cut_1_, double BDT_cut_2_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double M_size_) {
    if (!std::isfinite(BDT_cut_1_) || !std::isfinite(BDT_cut_2_) || BDT_cut_1_ <= 0.0 || BDT_cut_1_ > 1.0 || BDT_cut_2_ <= 0.0 || BDT_cut_2_ > 1.0) {
        throw std::runtime_error("[GetABCDBoundary] invalid O_cut; check the FOM files");
    }
    // Select all events below O_cut with the nominal mass and deltaE cuts, including O_BDT = 0.
    double validation_BDT_cut_1_ = 0.0;
    double validation_BDT_cut_2_ = 0.0;
    double sideband_BDT_cut_1_ = -std::numeric_limits<double>::infinity();
    double sideband_BDT_cut_2_ = -std::numeric_limits<double>::infinity();
    std::vector<double> BDT_values[2];
    std::vector<double> event_weights[2];

    for (int i = 0; i < data_.numEntries(); i++) {
        const RooArgSet* row = data_.get(i);
        std::vector<double> variables = { row->getRealValue("M"), row->getRealValue("deltaE"), row->getRealValue("BDT_1"), row->getRealValue("BDT_2") };
        double bin = mapping_function_ABCD(variables, BDT_cut_1_, BDT_cut_2_, deltaE_peak_, deltaE_left_sigma_, deltaE_right_sigma_, M_peak_, M_left_sigma_, M_right_sigma_, M_size_, validation_BDT_cut_1_, validation_BDT_cut_2_, sideband_BDT_cut_1_, sideband_BDT_cut_2_, false);
        if (!std::isfinite(bin)) continue;
        int local_bin = ((int)bin - 1) % 4;
        if (local_bin < 2) continue;

        int region = ((int)bin - 1) / 4;
        double weight = data_.weight();
        if (!std::isfinite(weight) || weight < 0.0) throw std::runtime_error("[GetABCDBoundary] data weights must be finite and non-negative");
        if (weight == 0.0) continue;

        if (region == 0) {
            BDT_values[region].push_back(variables.at(2));
            event_weights[region].push_back(weight);
        }
        else if (region == 1) {
            BDT_values[region].push_back(variables.at(3));
            event_weights[region].push_back(weight);
        }
    }

    std::vector<double> BDT_cuts = { BDT_cut_1_, BDT_cut_2_ };
    std::vector<double> boundaries;
    for (int region = 0; region < 2; region++) {
        // Use nominal background MC yields, including after box open.
        double boundary = Find_BDT_boundary(BDT_values[region], event_weights[region], BDT_cuts.at(region), 1.0 / 3.0);
        boundaries.push_back(boundary);

        double total = 0.0;
        double selected = 0.0;
        for (int i = 0; i < BDT_values[region].size(); i++) {
            total += event_weights[region].at(i);
            if (boundary < BDT_values[region].at(i)) selected += event_weights[region].at(i);
        }
        printf("[ABCD boundary] region %d: BDT boundary=%.17g, below O_cut=%g, C+D=%g, target=%g\n", region + 1, boundary, total, selected, total / 3.0);
    }
    return boundaries;
}

inline std::vector<double> GetValidationBoundary(RooDataSet& data_, double BDT_cut_1_, double BDT_cut_2_, double deltaE_peak_, double deltaE_left_sigma_, double deltaE_right_sigma_, double M_peak_, double M_left_sigma_, double M_right_sigma_, double M_size_, double sideband_BDT_cut_1_, double sideband_BDT_cut_2_) {
    // Validation ends at the C/D lower boundary. A zero split temporarily selects its full range into A/B.
    double validation_BDT_cut_1_ = 0.0;
    double validation_BDT_cut_2_ = 0.0;
    std::vector<double> BDT_values[2];
    std::vector<double> event_weights[2];

    for (int i = 0; i < data_.numEntries(); i++) {
        const RooArgSet* row = data_.get(i);
        std::vector<double> variables = { row->getRealValue("M"), row->getRealValue("deltaE"), row->getRealValue("BDT_1"), row->getRealValue("BDT_2") };

        double bin = mapping_function_ABCD(variables, BDT_cut_1_, BDT_cut_2_, deltaE_peak_, deltaE_left_sigma_, deltaE_right_sigma_, M_peak_, M_left_sigma_, M_right_sigma_, M_size_, validation_BDT_cut_1_, validation_BDT_cut_2_, sideband_BDT_cut_1_, sideband_BDT_cut_2_, true);
        if (!std::isfinite(bin)) continue;

        int region = ((int)bin - 1) / 4;
        double weight = data_.weight();

        if (!std::isfinite(weight) || weight < 0.0) throw std::runtime_error("[GetValidationBoundary] validation weights must be finite and non-negative");
        if (weight == 0.0) continue;

        if (region == 0) {
            BDT_values[region].push_back(variables.at(2));
            event_weights[region].push_back(weight);
        }
        else if (region == 1) {
            BDT_values[region].push_back(variables.at(3));
            event_weights[region].push_back(weight);
        }
    }

    std::vector<double> BDT_cuts = { sideband_BDT_cut_1_, sideband_BDT_cut_2_ };
    std::vector<double> boundaries;

    for (int region = 0; region < 2; region++) {
        // Balance nominal background MC yields, including after box open.
        double boundary = Find_BDT_boundary(BDT_values[region], event_weights[region], BDT_cuts.at(region), 0.5);
        boundaries.push_back(boundary);

        double high = 0.0;
        double low = 0.0;
        for (int i = 0; i < BDT_values[region].size(); i++) {
            if (BDT_values[region].at(i) <= boundary) low += event_weights[region].at(i);
            else high += event_weights[region].at(i);
        }
        printf("[ABCD validation] region %d: BDT boundary=%.17g, A+B=%g, C+D=%g\n", region + 1, boundary, high, low);
    }

    return boundaries;
}

inline void CalculateFBDTEfficiency(const TH1* MC_, const TH1* data_, double before_BDT_, double selected_yield_, int* upper_bin_, double* control_BDT_cut_, double* target_efficiency_, double* control_efficiency_MC_, double* control_efficiency_data_, double* efficiency_ratio_, double* efficiency_ratio_error_) {
    *control_BDT_cut_ = NAN;
    *target_efficiency_ = NAN;
    *control_efficiency_MC_ = NAN;
    *control_efficiency_data_ = NAN;
    *efficiency_ratio_ = NAN;
    *efficiency_ratio_error_ = NAN;
    if (before_BDT_ <= 0.0) return;

    // match the nominal signal efficiency
    *target_efficiency_ = selected_yield_ / before_BDT_;
    double total_MC = MC_->Integral();
    if (total_MC <= 0.0) return;
    double total_data = data_->Integral();
    double target = total_MC * *target_efficiency_;
    double sum = 0.0;
    double best_sum = 0.0;
    int cut_bin = *upper_bin_;
    for (int bin = *upper_bin_ - 1; bin >= 1; bin--) {
        sum += MC_->GetBinContent(bin);
        if (std::fabs(sum - target) < std::fabs(best_sum - target)) {
            best_sum = sum;
            cut_bin = bin;
        }
    }
    *control_BDT_cut_ = MC_->GetBinLowEdge(cut_bin);
    double pass_MC = 0.0;
    double pass_data = 0.0;
    if (cut_bin < *upper_bin_) {
        pass_MC = MC_->Integral(cut_bin, *upper_bin_ - 1);
        pass_data = data_->Integral(cut_bin, *upper_bin_ - 1);
    }
    *control_efficiency_MC_ = pass_MC / total_MC;
    if (total_data > 0.0) *control_efficiency_data_ = pass_data / total_data;

    // propagate the weighted bin errors
    if (*control_efficiency_MC_ > 0.0 && std::isfinite(*control_efficiency_data_)) {
        double ratio = *control_efficiency_data_ / *control_efficiency_MC_;
        double variance = 0.0;
        for (int bin = 1; bin <= MC_->GetNbinsX(); bin++) {
            double pass = 0.0;
            if (cut_bin <= bin && bin < *upper_bin_) pass = 1.0;
            double err_data = (pass - *control_efficiency_data_) * data_->GetBinError(bin) / total_data;
            double err_MC = (pass - *control_efficiency_MC_) * MC_->GetBinError(bin) / total_MC;
            variance += std::pow(err_data, 2) + std::pow(ratio * err_MC, 2);
        }
        *efficiency_ratio_ = ratio;
        *efficiency_ratio_error_ = std::sqrt(variance) / *control_efficiency_MC_;
    }
    *upper_bin_ = cut_bin;
}


#endif
