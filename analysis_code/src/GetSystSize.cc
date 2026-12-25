#include <string>
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>

#include <RooStats/ModelConfig.h>
#include <RooStats/RooStatsUtils.h>

#include <TFile.h>
#include <RooWorkspace.h>
#include <RooDataSet.h>
#include <RooRealVar.h>
#include <RooAbsArg.h>
#include <RooAbsCollection.h>

#include <Math/MinimizerOptions.h>

#include "ABCD_fit.h"

struct Systematic {
	std::string syst_name;
	std::vector<std::string> nuisance_parameter_prefixes;
	double upper_mu_error_when_syst_fixed;
};

int main(int argc, char* argv[]) {
	/*
	* argv[1]: input path
	* argv[2]: workspace root file name
	* argv[3]: output path
	*/

	ROOT::Math::MinimizerOptions::SetDefaultMinimizer("Minuit2", "Minimize"); // default: Minuit Migrad
	ROOT::Math::MinimizerOptions::SetDefaultStrategy(1); // default 1
	RooStats::UseNLLOffset(true); // default off
	double eps = 0.001;
	ROOT::Math::MinimizerOptions::SetDefaultTolerance(eps); // default 0.01. but it is better to use 0.001

	std::string fname = std::string(argv[1]) + "/" + std::string(argv[2]);

	TFile* f = TFile::Open(fname.c_str());

	RooWorkspace* w = (RooWorkspace*)f->Get("combined");

	// get model
	RooStats::ModelConfig* model = (RooStats::ModelConfig*)w->obj("ModelConfig");

	// get asimov data
	RooDataSet* data = (RooDataSet*)w->data("asimovData");

	/* ======================== start ======================== */

	std::vector<Systematic> systematics = {
		{ "Tracking Efficiency",{ "alpha_tracking_efficiency" }, -1 },
		{ "Muon Identification",{ "alpha_muonID_*" }, -1 },
		{ "Luminosity",{ "alpha_luminosity_*" }, -1 },
		{ "Cross Section",{ "alpha_cross_section" }, -1 },
		{ "Trigger Efficiency",{ "alpha_trigger_*" }, -1 },
		{ "BDT Efficiency",{ "alpha_FBDT_*" }, -1 },
		{ "Momentum Scale and Energy Loss",{ "alpha_Momentum_scale" }, -1 },
		{ "Mass Boundary",{ "alpha_M_resolution" }, -1 },
		{ "Energy Boundary",{ "alpha_DeltaE_resolution" }, -1 },
		{ "MC Statistics",{ "gamma_stat_Belle_II_bin_*" }, -1 },
		{ "Residual Variance",{ "gamma_uncorrelated_error_bin_*" }, -1 }
	};

	if (w->var("alpha_KS0_0")) systematics.push_back({ "KS0 Tracking Efficiency",{ "alpha_KS0_*" }, -1 });

	// fix syst and fit
	int fit_status, covQual;
	double mu_fitted, mu_error, edm, mu_upper_error;

	for (int i = 0; i < systematics.size(); i++) {
		w->loadSnapshot("NominalParamValues");

		Systematic systematic = systematics.at(i);

		std::string syst_name = systematic.syst_name;
		std::vector<std::string> nuisance_parameter_prefixes = systematic.nuisance_parameter_prefixes;

		// fix nuisance parameters
		for (const std::string& nuisance_parameter_prefix : nuisance_parameter_prefixes) {
			RooAbsCollection* vars = w->allVars().selectByName(nuisance_parameter_prefix.c_str());

			for (RooAbsArg* arg : *vars) {
				RooRealVar* var = dynamic_cast<RooRealVar*>(arg);
				var->setConstant(true);
			}
		}

		// fit and save result
		Fit_ABCD(w, model, *data, &fit_status, &covQual, &mu_fitted, &mu_error, &edm, &mu_upper_error);

		// save
		systematics.at(i).upper_mu_error_when_syst_fixed = mu_upper_error;
	}

	// fit without fix syst
	double mu_fitted_free, mu_error_free, mu_upper_error_free;
	w->loadSnapshot("NominalParamValues");
	Fit_ABCD(w, model, *data, &fit_status, &covQual, &mu_fitted_free, &mu_error_free, &edm, &mu_upper_error_free);

	// fix all syst and fit
	double mu_fitted_fix_all, mu_error_fix_all, mu_upper_error_fix_all;
	w->loadSnapshot("NominalParamValues");
	for (int i = 0; i < systematics.size(); i++) {
		// fix nuisance parameters
		for (const std::string& nuisance_parameter_prefix : systematics.at(i).nuisance_parameter_prefixes) {
			RooAbsCollection* vars = w->allVars().selectByName(nuisance_parameter_prefix.c_str());

			for (RooAbsArg* arg : *vars) {
				RooRealVar* var = dynamic_cast<RooRealVar*>(arg);
				var->setConstant(true);
			}
		}
	}
	Fit_ABCD(w, model, *data, &fit_status, &covQual, &mu_fitted_fix_all, &mu_error_fix_all, &edm, &mu_upper_error_fix_all);

	FILE* fp = fopen((std::string(argv[3]) + "/syst_size.txt").c_str(), "w");
	fprintf(fp, "total error: %lf\n", mu_upper_error_free);
	fprintf(fp, "stat error: %lf\n", mu_upper_error_fix_all);
	fprintf(fp, "total syst error: %lf\n", std::sqrt(std::max(0.0, mu_upper_error_free * mu_upper_error_free - mu_upper_error_fix_all * mu_upper_error_fix_all)));
	for (int i = 0; i < systematics.size(); i++) {
		double error_with_fixing = systematics.at(i).upper_mu_error_when_syst_fixed;
		fprintf(fp, "%s error size: %lf\n", systematics.at(i).syst_name.c_str(), std::sqrt(std::max(0.0, mu_upper_error_free * mu_upper_error_free - error_with_fixing * error_with_fixing)));
	}
	fclose(fp);

	return 0;
}
