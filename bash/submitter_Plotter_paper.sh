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

  if [[ ! -x "$Code" ]]; then
    echo "Missing executable: $Code"
    return 1
  fi

  local Types
  local Type
  IFS=':' read -r -a Types <<< "${SignalTypes}:${BackgroundTypes}"
  for Type in "${Types[@]}"; do
    if ! compgen -G "./${VerName}/${Analysis_VerName}/${Type}/${InputDir}/*.root" > /dev/null; then
      echo "No input ROOT files found in: ./${VerName}/${Analysis_VerName}/${Type}/${InputDir}"
      return 1
    fi
  done

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}" || return 1
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log" || return 1
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err" || return 1

  : > "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${OutputName}.log" || return 1
  : > "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${OutputName}.err" || return 1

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
VarName="missingMomentumOfEventCMS_theta"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 3.141592653589793 "before_theta_miss_cut" "prompt_theta_miss" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "#theta_{miss}^{CMS} [rad]" "0.3:2.7" 0 || exit 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="thrust"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0.5 1.0 "before_thrust_cut" "prompt_thrust" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "Thrust" "0.86:0.97" 0 || exit 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="roeEextra__bocleanMask__bc"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 12 "before_Eecl_cut" "prompt_Eecl" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "E_{ecl} [GeV]" "5.0" 0 || exit 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="diff_cosToThrustOfEvent_CM"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 2.0 "before_diffthrust_cut" "prompt_diffthrust" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "diff_cosToThrustOfEvent_CM" "1.6" 0 || exit 1

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
VarName="avg_cosToThrustOfEvent_CM"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" -1.0 1.0 "before_avgthrust_cut" "prompt_avgthrust" "plot_paper" "${Signal_Type}" "${Background_Types_STR}" "${Signal_Legends}" "${Background_Legends_STR}" 50 "avg_cosToThrustOfEvent_CM" "-0.5:0.5" 0 || exit 1
