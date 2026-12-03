#include <stdio.h>
#include <string>
#include <vector>
#include <map>

#include "TFile.h"

#include "Loader.h"
#include "constants.h"
#include "MyObtainWeight.h"
#include "MyModule.h"

std::map<std::string, std::string> momentum_muonID = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_muonID__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_muonID__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_muonID__bc"}
};

std::map<std::string, std::string> momentum_electronID = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_electronID__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_electronID__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_electronID__bc"}
};

std::map<std::string, std::string> momentum_pionID = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_pionID__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_pionID__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_pionID__bc"}
};

std::map<std::string, std::string> momentum_muonmomentum = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_p__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_p__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_p__bc"}
};

std::map<std::string, std::string> momentum_isolation = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_minET2ETIsoScoreAsWeightedAvg_mu_taulfv_0_ECL_KLM__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_minET2ETIsoScoreAsWeightedAvg_mu_taulfv_0_ECL_KLM__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_minET2ETIsoScoreAsWeightedAvg_mu_taulfv_0_ECL_KLM__bc"}
};

std::map<std::string, std::string> momentum_theta = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_theta__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_theta__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_theta__bc"}
};

std::map<std::string, std::string> momentum_charge = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_charge__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_charge__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_charge__bc"}
};

std::map<std::string, std::string> pt_pt = {
    {"extraInfo__boOneMuon_pt__bc", "extraInfo__boOneMuon_pt__bc"},
    {"extraInfo__boTwoMuon_pt__bc", "extraInfo__boTwoMuon_pt__bc"},
    {"extraInfo__boThreeMuon_pt__bc", "extraInfo__boThreeMuon_pt__bc"}
};

std::map<std::string, std::string> momentum_mcPDG = {
    {"extraInfo__boOneMuon_p__bc", "extraInfo__boOneMuon_mcPDG__bc"},
    {"extraInfo__boTwoMuon_p__bc", "extraInfo__boTwoMuon_mcPDG__bc"},
    {"extraInfo__boThreeMuon_p__bc", "extraInfo__boThreeMuon_mcPDG__bc"}
};

std::map<std::string, std::string> momentum_index = {
    {"extraInfo__boOneMuon_p__bc", "0"},
    {"extraInfo__boTwoMuon_p__bc", "1"},
    {"extraInfo__boThreeMuon_p__bc", "2"}
};

std::vector<std::string> cosToThrustOfEvent_CM = {
    "extraInfo__boOneMuon_cosToThrustOfEvent__bc",
    "extraInfo__boTwoMuon_cosToThrustOfEvent__bc",
    "extraInfo__boThreeMuon_cosToThrustOfEvent__bc"
};

int main(int argc, char* argv[]) {
    /*
    * argv[1]: dirname
    * argv[2]: including string
    * argv[3]: output path
    * (argv[4]): mass region (control or sideband, default: control)
    */

    bool sideband = false;
    if (argc == 5) {
        if (std::string(argv[4]) == "sideband") sideband = true;
        else if (std::string(argv[4]) != "control") {
            printf("Mass region should be control or sideband.\n");
            return 1;
        }
    }

    EventWeights::Register("MC_weight", MC_weight);

    Loader loader("tau_lfv");

    // It is prompt decay analysis
    loader.LoadWithCut(argv[1], argv[2], "label", "(29.5 < extraInfo__bodecayModeID__bc) && (extraInfo__bodecayModeID__bc < 30.5)");
    loader.AddWeight("MC_weight", { {"MySampleType", "MySampleType"}, {"MyEventType", "MyEventType"}, {"MyEnergyType", "MyEnergyType"}, {"MyALPLife", "MyALPLife"} });

    loader.RemoveVariable({ "nParticlesInList__botau__pl__clpipipi__bc" });
    loader.RemoveVariable({ "nParticlesInList__botau__pl__cldirect__bc" });

    loader.ConditionalPairDefineNewVariable(momentum_muonmomentum, 0, "first_muon_p");
    loader.ConditionalPairDefineNewVariable(momentum_muonmomentum, 1, "second_muon_p");
    loader.ConditionalPairDefineNewVariable(momentum_muonmomentum, 2, "third_muon_p");
    loader.ConditionalPairDefineNewVariable(momentum_muonID, 0, "first_muon_muonID");
    loader.ConditionalPairDefineNewVariable(momentum_muonID, 1, "second_muon_muonID");
    loader.ConditionalPairDefineNewVariable(momentum_muonID, 2, "third_muon_muonID");
    loader.ConditionalPairDefineNewVariable(momentum_electronID, 0, "first_muon_electronID");
    loader.ConditionalPairDefineNewVariable(momentum_electronID, 1, "second_muon_electronID");
    loader.ConditionalPairDefineNewVariable(momentum_electronID, 2, "third_muon_electronID");
    loader.ConditionalPairDefineNewVariable(momentum_pionID, 0, "first_muon_pionID");
    loader.ConditionalPairDefineNewVariable(momentum_pionID, 1, "second_muon_pionID");
    loader.ConditionalPairDefineNewVariable(momentum_pionID, 2, "third_muon_pionID");
    loader.ConditionalPairDefineNewVariable(momentum_isolation, 0, "first_muon_isolation");
    loader.ConditionalPairDefineNewVariable(momentum_isolation, 1, "second_muon_isolation");
    loader.ConditionalPairDefineNewVariable(momentum_isolation, 2, "third_muon_isolation");
    loader.ConditionalPairDefineNewVariable(momentum_theta, 0, "first_muon_theta");
    loader.ConditionalPairDefineNewVariable(momentum_theta, 1, "second_muon_theta");
    loader.ConditionalPairDefineNewVariable(momentum_theta, 2, "third_muon_theta");
    loader.ConditionalPairDefineNewVariable(momentum_charge, 0, "first_muon_charge");
    loader.ConditionalPairDefineNewVariable(momentum_charge, 1, "second_muon_charge");
    loader.ConditionalPairDefineNewVariable(momentum_charge, 2, "third_muon_charge");
    loader.ConditionalPairDefineNewVariable(pt_pt, 0, "highest_pt");
    loader.ConditionalPairDefineNewVariable(pt_pt, 1, "second_pt");
    loader.ConditionalPairDefineNewVariable(pt_pt, 2, "lowest_pt");
    loader.ConditionalPairDefineNewVariable(momentum_mcPDG, 0, "first_muon_mcPDG");
    loader.ConditionalPairDefineNewVariable(momentum_mcPDG, 1, "second_muon_mcPDG");
    loader.ConditionalPairDefineNewVariable(momentum_mcPDG, 2, "third_muon_mcPDG");
    loader.ConditionalPairDefineNewVariable(momentum_index, 0, "first_muon_index");
    loader.ConditionalPairDefineNewVariable(momentum_index, 1, "second_muon_index");
    loader.ConditionalPairDefineNewVariable(momentum_index, 2, "third_muon_index");
    loader.DefineNewVariable("charge*roeCharge__bocleanMask__bc", "charge_times_ROEcharge");
    loader.DefineNewVariable("(flightTime/flightTimeErr)", "flightTime_dividedby_flightTimeErr");
    loader.GetAverage(cosToThrustOfEvent_CM, "avg_cosToThrustOfEvent_CM");
    loader.GetStdDev(cosToThrustOfEvent_CM, "stddev_cosToThrustOfEvent_CM");
    loader.GetDiff(cosToThrustOfEvent_CM, 0, "diff_cosToThrustOfEvent_CM");

    loader.PrintInformation("========== initial ==========");

    //loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_M_deltaE_selection").c_str(), "", "");
    loader.Cut("(-0.4 < deltaE) && (deltaE < 0)");
    loader.PrintInformation("========== -0.4 < deltaE < 0 ==========");
    if (sideband) {
        loader.Cut("(1.7 < M) && (M < 1.9)");
        loader.PrintInformation("========== 1.7 < M < 1.9 ==========");
    }
    else {
        loader.Cut("(0.5 < M) && (M < 1.7)");
        loader.PrintInformation("========== 0.5 < M < 1.7 ==========");
    }
    //loader.DrawTH2D("(E*E-px*px-py*py-pz*pz)^0.5", "deltaE", ";M [GeV];deltaE [GeV];", 50, 1.3, 1.9, 50, -0.9, 0.4, "M_deltaE_before_cut.png");

    loader.Cut("(0.5 < ifNANgiveX__boL1PSNM__boffy__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bofyo__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bostt__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bohie__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml6__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml7__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml8__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml9__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml10__bc__cm__mi1__bc) || (0.5 < ifNANgiveX__boL1PSNM__bolml12__bc__cm__mi1__bc)");
    loader.PrintInformation("========== trigger ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_ThirdpionID_selection").c_str(), "", "");
    loader.Cut("0.9 < extraInfo__boThreeMuon_pionID__bc");
    loader.PrintInformation("========== 0.9 < pionID for bachelor muon ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_SecondarymuonP_selection").c_str(), "", "");
    loader.Cut("0.3 < second_muon_p");
    loader.PrintInformation("========== 0.3 < muon momentum for secondary muon ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_theta_miss_cut").c_str(), "", "");
    //loader.DrawTH1D("missingMomentumOfEventCMS_theta", "theta_miss", "theta_miss.png");
    loader.Cut("(0.3 < missingMomentumOfEventCMS_theta) && (missingMomentumOfEventCMS_theta < 2.7)");
    loader.PrintInformation("========== 0.3 < theta_miss < 2.7 ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_thrust_cut").c_str(), "", "");
    //loader.DrawTH1D("thrust", "thrust", "thrust.png");
    loader.Cut("0.86 < thrust");
    loader.PrintInformation("========== 0.86 < thrust ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_Eecl_cut").c_str(), "", "");
    loader.Cut("roeEextra__bocleanMask__bc < 5.0");
    loader.PrintInformation("========== Eecl < 5.0 GeV ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_diffthrust_cut").c_str(), "", "");
    loader.Cut("diff_cosToThrustOfEvent_CM < 1.6");
    loader.PrintInformation("========== Maxdiff(cosToThrustOfEvent from daughter) < 1.6 rad ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_avgthrust_cut").c_str(), "", "");
    loader.Cut("(avg_cosToThrustOfEvent_CM < -0.5) || (avg_cosToThrustOfEvent_CM > 0.5)");
    loader.PrintInformation("========== |avg(cosToThrustOfEvent from daughter)| > 0.5 rad ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_missingEnergy_cut").c_str(), "", "");
    loader.Cut("missingEnergyOfEventCMS > 0.0");
    loader.PrintInformation("========== missing Energy CMS > 0.0 GeV ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_strict_M_deltaE_selection").c_str(), "", "");
    if (sideband) {
        loader.Cut("(deltaE > -0.3) && (deltaE < -0.1)");
        loader.PrintInformation("========== -0.3 < deltaE < -0.1 ==========");
    }
    else {
        loader.Cut("(0.85 < M) && (M < 0.95) && (deltaE > -0.3) && (deltaE < -0.1)");
        loader.PrintInformation("========== (0.85 < M < 0.95) and (-0.3 < deltaE < -0.1) ==========");
    }

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_flighttime_cut").c_str(), "", "");
    loader.Cut("extraInfo__boALP_flightTime__bc > 0.0");
    loader.PrintInformation("========== flighttime of KS0 > 0 ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_significance_distance_cut").c_str(), "", "");
    loader.Cut("extraInfo__boALP_significanceOfDistance__bc > 20.0");
    loader.PrintInformation("========== significance of distance of KS0 > 20 ==========");

    if (!sideband) loader.PrintSeparateRootFile((std::string(argv[3]) + "/before_KS0_M_cut").c_str(), "", "");
    loader.Cut("(extraInfo__boALP_M__bc > 0.487611) && (extraInfo__boALP_M__bc < 0.507611)");
    loader.PrintInformation("========== deltaM of KS0 < 0.01 GeV ==========");

    loader.Cut("cosTBTO__bocleanMask__bc < 0.98");
    loader.PrintInformation("========== cosTBTO < 0.98 ==========");

    loader.Cut("missingEnergyOfEventCMS > 0.5");
    loader.PrintInformation("========== missing Energy CMS > 0.5 GeV ==========");

    loader.Cut("thrustOm__bocleanMask__bc > 0.95");
    loader.PrintInformation("========== thrustOm > 0.95 ==========");

    loader.Cut("charge_times_ROEcharge < -0.5");
    loader.PrintInformation("========== charge x roe charge < -0.5 ==========");

    loader.Cut("extraInfo__bonROE_RemainingTracks_cleanMask__bc < 1.5");
    loader.PrintInformation("========== nROE track < 1.5 ==========");

    loader.RandomBCS();
    loader.IsBCSValid();
    loader.PrintInformation("========== Random BCS ==========");

    loader.PrintSeparateRootFile((std::string(argv[3]) + "/final_output").c_str(), "", "");

    loader.end();

    return 0;
}
