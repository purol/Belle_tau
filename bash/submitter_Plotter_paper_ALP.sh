#!/bin/bash

get_params() {
  local dir="$1"

  # Plotter_cut_ALP draws all lifetimes for each mass, A and B
  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.eE+-]\+\)_life[0-9.eE+-]\+_A\([0-9+-]\+\)_B\([0-9+-]\+\)_.*\.root$/\1 \2 \3/p' | \
  sort -u
}

merge_unique_arrays() {
  local -A seen
  local out=()
  for v in "$@"; do
    [[ -z ${seen[$v]} ]] && seen[$v]=1 && out+=("$v")
  done
  printf '%s\n' "${out[@]}"
}

# predefined input variables
input_variables=()
if [[ -z "$input_variables_one_STR" && -z "$input_variables_two_STR" ]]; then
  echo "No input variables found. Skipping the BDT input plots."
elif [[ -z "$input_variables_one_STR" || -z "$input_variables_two_STR" ]]; then
  echo "Check input_variables_one_STR and input_variables_two_STR."
  exit 1
else
  IFS=':' read -r -a input_variables_one <<< "$input_variables_one_STR"
  IFS=':' read -r -a input_variables_two <<< "$input_variables_two_STR"
  mapfile -t input_variables < <(
    merge_unique_arrays \
      "${input_variables_one[@]}" \
      "${input_variables_two[@]}"
  )
fi

submit_Plotter() {
  local Code=$1 # ex. ./bin/Plotter_cut_ALP
  local VerName=$2 # ex. Alice
  local VarName=$3 # ex. thrust
  local VarMin=$4
  local VarMax=$5
  local InputDir=$6 # ex. before_thrust_cut
  local OutputName=$7 # ex. alp_thrust
  local OutputPath=$8 # ex. plot_paper
  local SignalTypes=$9
  local BackgroundTypes=${10}
  local SignalLegends=${11}
  local BackgroundLegends=${12}
  local NBins=${13}
  local AxisTitle=${14}
  local CutValues=${15} # separated by colon
  local LogScale=${16}
  local SignalCut=()
  local mass A B OutputNameLocal VarMinLocal VarMaxLocal command

  if [ "$#" -eq 17 ] && [ -n "${17}" ]; then
    SignalCut=("${17}") # additional cut for signal
  fi

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err"

  while read mass A B; do
    OutputNameLocal="${OutputName}_${mass}_${A}_${B}"
    VarMinLocal="${VarMin}"
    VarMaxLocal="${VarMax}"

    # set the range of M_ALP around the nominal mass
    if [[ "${VarName}" = "extraInfo__boALP_M__bc" ]]; then
      VarMinLocal=$(awk -v mass="${mass}" -v min="${VarMin}" 'BEGIN { print mass + min }')
      VarMaxLocal=$(awk -v mass="${mass}" -v max="${VarMax}" 'BEGIN { print mass + max }')
    fi

    printf -v command '%q ' \
      "${Code}" \
      "${VarName}" \
      "./${VerName}/${Analysis_VerName}/" \
      "/${InputDir}/" \
      "./${VerName}/${Analysis_VerName}/${OutputPath}" \
      "${OutputNameLocal}" \
      "${SignalTypes}" \
      "${BackgroundTypes}" \
      "${SignalLegends}" \
      "${BackgroundLegends}" \
      "${NBins}" \
      "${VarMinLocal}" \
      "${VarMaxLocal}" \
      "${AxisTitle}" \
      "${CutValues}" \
      "${LogScale}" \
      "${mass}" \
      "${A}" \
      "${B}" \
      "${SignalCut[@]}"

    bsub -q l -J PAPERPLOT -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${OutputNameLocal}.log" -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${OutputNameLocal}.err" "${command}" || exit 1
  done <<< "$Parameters"
}

Parameters=$(get_params "./${Analysis_Name}/${Analysis_VerName}/${ALP_Type}/before_theta_miss_cut")
if [[ -z "$Parameters" ]]; then
  echo "No ALP signal files found in: ./${Analysis_Name}/${Analysis_VerName}/${ALP_Type}/before_theta_miss_cut"
  exit 1
fi

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="missingMomentumOfEventCMS_theta"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 3.141592653589793 "before_theta_miss_cut" "alp_theta_miss" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "#theta_{miss}^{CMS} [rad]" "0.3:2.7" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="thrust"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0.5 1.0 "before_thrust_cut" "alp_thrust" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "Thrust" "0.86:0.97" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="roeEextra__bocleanMask__bc"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 12 "before_Eecl_cut" "alp_Eecl" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "E_{ecl} [GeV]" "5.0" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="diff_cosToThrustOfEvent_CM"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" 0 2.0 "before_diffthrust_cut" "alp_diffthrust" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "diff_cosToThrustOfEvent_CM" "1.6" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="avg_cosToThrustOfEvent_CM"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" -1.0 1.0 "before_avgthrust_cut" "alp_avgthrust" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "avg_cosToThrustOfEvent_CM" "-0.5:0.5" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="missingEnergyOfEventCMS"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" -5.0 10.0 "before_missingEnergy_cut" "alp_missingEnergy" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "E_{miss}^{CMS} [GeV]" "0.0" 0

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
VarName="extraInfo__boALP_M__bc"
submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" -0.1 0.1 "before_strict_M_deltaE_selection" "alp_M_ALP" "plot_paper" "${ALP_Type}" "" "${ALP_Legends}" "" 200 "M_{#mu#mu} [GeV/c^{2}]" "" 0 "0.5 < isSignal"

for ((i = 0; i < ${#input_variables[@]}; i++)); do
  code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut_ALP"
  VarName="${input_variables[i]}"

  # set the x-axis title for variables with cleanMask
  AxisTitle="${VarName}"
  if [[ "${VarName}" = "CleoConeCS__bo1__cm__spcleanMask__bc" ]]; then
    AxisTitle="CleoConeCS(1)"
  elif [[ "${VarName}" = "KSFWVariables__bohso20__cm__spcleanMask__bc" ]]; then
    AxisTitle="KSFWVariables(hso20)"
  elif [[ "${VarName}" = "KSFWVariables__bohso24__cm__spcleanMask__bc" ]]; then
    AxisTitle="KSFWVariables(hso24)"
  elif [[ "${VarName}" = "KSFWVariables__bohso00__cm__spcleanMask__bc" ]]; then
    AxisTitle="KSFWVariables(hso00)"
  elif [[ "${VarName}" = "KSFWVariables__bohso22__cm__spcleanMask__bc" ]]; then
    AxisTitle="KSFWVariables(hso22)"
  elif [[ "${VarName}" = "KSFWVariables__bomm2__cm__spcleanMask__bc" ]]; then
    AxisTitle="KSFWVariables(mm2)"
  elif [[ "${VarName}" = "roeE__bocleanMask__bc" ]]; then
    AxisTitle="roeE"
  elif [[ "${VarName}" = "roeM__bocleanMask__bc" ]]; then
    AxisTitle="roeM"
  elif [[ "${VarName}" = "roeEextra__bocleanMask__bc" ]]; then
    AxisTitle="roeEextra"
  elif [[ "${VarName}" = "cosTBTO__bocleanMask__bc" ]]; then
    AxisTitle="cosTBTO"
  fi

  submit_Plotter "${code}" "${Analysis_Name}" "${VarName}" auto auto "before_strict_M_deltaE_selection" "alp_input_${VarName}" "plot_paper" "${ALP_Type}" "${Background_Types_STR}" "${ALP_Legends}" "${Background_Legends_STR}" 50 "${AxisTitle}" "" 0
done
