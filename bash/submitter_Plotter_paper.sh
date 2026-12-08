#!/bin/bash

submit_Plotter() {
  local Code=$1 # ex. ./bin/Plotter_cut
  local VerName=$2 # ex. Alice
  local VarName=$3 # ex. thrust
  local VarMin=$4
  local VarMax=$5
  local InputDir=$6 # ex. before_thrust_cut
  local OutputName=$7 # ex. prompt_thrust
  local OutputPath=$8 # ex. plot_paper
  local SignalTypes=$9
  local BackgroundTypes=${10}
  local SignalLegends=${11}
  local BackgroundLegends=${12}
  local NBins=${13}
  local AxisTitle=${14}
  local CutValues=${15} # separated by colon
  local LogScale=${16}
  local command

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err"

  printf -v command '%q ' \
    "${Code}" \
    "${VarName}" \
    "./${VerName}/${Analysis_VerName}/" \
    "/${InputDir}/" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}" \
    "${OutputName}" \
    "${SignalTypes}" \
    "${BackgroundTypes}" \
    "${SignalLegends}" \
    "${BackgroundLegends}" \
    "${NBins}" \
    "${VarMin}" \
    "${VarMax}" \
    "${AxisTitle}" \
    "${CutValues}" \
    "${LogScale}"

  bsub -q l -J PAPERPLOT -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${OutputName}.log" -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${OutputName}.err" "${command}"
}

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="first_muon_muonID"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 1.0 "before_PrimarymuonID_selection" "prompt_muonID1" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "muonID (#mu_{1})" "0.5" 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="second_muon_muonID"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 1.0 "before_SecondarymuonID_selection" "prompt_muonID2" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "muonID (#mu_{2})" "0.5" 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="third_muon_muonID"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 1.0 "before_ThirdmuonID_selection" "prompt_muonID3" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "muonID (#mu_{3})" "0.1" 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="missingMomentumOfEventCMS_theta"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 3.141592653589793 "before_theta_miss_cut" "prompt_theta_miss" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "#theta_{miss}^{CMS} [rad]" "0.3:2.7" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="thrust"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0.5 1.0 "before_thrust_cut" "prompt_thrust" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "Thrust" "0.86:0.97" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="roeEextra__bocleanMask__bc"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 12 "before_Eecl_cut" "prompt_Eecl" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "E_{ecl} [GeV]" "5.0" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="diff_cosToThrustOfEvent_CM"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 2.0 "before_diffthrust_cut" "prompt_diffthrust" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "diff_cosToThrustOfEvent_CM" "1.6" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="avg_cosToThrustOfEvent_CM"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" -1.0 1.0 "before_avgthrust_cut" "prompt_avgthrust" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "avg_cosToThrustOfEvent_CM" "-0.5:0.5" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="missingEnergyOfEventCMS"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" -5.0 10.0 "before_missingEnergy_cut" "prompt_missingEnergy" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "E_{miss}^{CMS} [GeV]" "0.0" 0
