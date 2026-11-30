#!/bin/bash

submit_Plotter() {
  local command

  if [ "$#" -eq 10 ]; then
    local Code=$1 # ex. ./bin/Plotter
    local VerName=$2 # ex. Alice
    local VarName=$3 # ex. deltaE
    local InputDir=$4 # ex. before_M_deltaE_selection
    local OutputName=$5 # ex. deltaE
    local OutputPath=$6 # ex. plot
    local MCTypes=$7
    local MCLegends=$8
    local DataTypes=${9}
    local DataLegends=${10}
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
      "${MCTypes}" \
      "${MCLegends}" \
      "${DataTypes}" \
      "${DataLegends}"

    bsub -q l \
    -J Plotter \
    -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${InputDir}_${OutputName}.log" \
    -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${InputDir}_${OutputName}.err" \
    "${command}"
  elif [ "$#" -eq 12 ]; then
    local Code=$1 # ex. ./bin/Plotter
    local VerName=$2 # ex. Alice
    local VarName=$3 # ex. deltaE
    local VarMin=$4
    local VarMax=$5
    local InputDir=$6 # ex. before_M_deltaE_selection
    local OutputName=$7 # ex. deltaE
    local OutputPath=$8 # ex. plot
    local MCTypes=$9
    local MCLegends=${10}
    local DataTypes=${11}
    local DataLegends=${12}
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
      "${MCTypes}" \
      "${MCLegends}" \
      "${DataTypes}" \
      "${DataLegends}" \
      "${VarMin}" \
      "${VarMax}" \
      "CTRL" \
      "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
      "${Trigger_syst_vars_STR}"

    bsub -q l \
    -J Plotter \
    -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${InputDir}_${OutputName}.log" \
    -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${InputDir}_${OutputName}.err" \
    "${command}"
  fi

}

submit_Plotter_weight() {
  local command

  local Code=$1 # ex. ./bin/Plotter
  local VerName=$2 # ex. Alice
  local VarName=$3 # ex. deltaE
  local VarMin=$4
  local VarMax=$5
  local InputDir=$6 # ex. before_M_deltaE_selection
  local OutputName=$7 # ex. deltaE
  local OutputPath=$8 # ex. plot
  local MCTypes=$9
  local MCLegends=${10}
  local WeightPath=${11}
  local WeightName=${12}
  local DataTypes=${13}
  local DataLegends=${14}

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
    "${MCTypes}" \
    "${MCLegends}" \
    "${DataTypes}" \
    "${DataLegends}" \
    "./${VerName}/${Analysis_VerName}/${WeightPath}" \
    "${WeightName}" \
    "${VarMin}" \
    "${VarMax}" \
    "CTRL" \
    "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
    "${Trigger_syst_vars_STR}"

  bsub -q l \
  -J Plotter \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${InputDir}_${OutputName}.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${InputDir}_${OutputName}.err" \
  "${command}"

}

submit_Plotter_weight_scaleqq() {
  local command

  local Code=$1 # ex. ./bin/Plotter
  local VerName=$2 # ex. Alice
  local VarName=$3 # ex. deltaE
  local VarMin=$4
  local VarMax=$5
  local InputDir=$6 # ex. before_M_deltaE_selection
  local OutputName=$7 # ex. deltaE
  local OutputPath=$8 # ex. plot
  local MCTypes=$9
  local MCLegends=${10}
  local WeightPath=${11}
  local WeightName=${12}
  local DataTypes=${13}
  local DataLegends=${14}
  local QQbarScalePath=${15} # ex. FBDTSyst/QQbarScale.csv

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
    "${MCTypes}" \
    "${MCLegends}" \
    "${DataTypes}" \
    "${DataLegends}" \
    "./${VerName}/${Analysis_VerName}/${WeightPath}" \
    "${WeightName}" \
    "${VarMin}" \
    "${VarMax}" \
    "CTRL" \
    "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
    "${Trigger_syst_vars_STR}" \
    "./${VerName}/${Analysis_VerName}/${QQbarScalePath}"

  bsub -q l \
  -J Plotter \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${InputDir}_${OutputName}.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${InputDir}_${OutputName}.err" \
  "${command}"

}

submit_Plotter_2D(){
  local command

  local Code=$1
  local VerName=$2 # ex. Alice
  local VarName_1=$3
  local VarName_2=$4
  local InputDir=$5 # ex. before_M_deltaE_selection
  local OutputName=$6 # ex. deltaE
  local OutputPath=$7 # ex. plot
  local Types=$8
  local Legends=$9

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err"

  printf -v command '%q ' \
    "${Code}" \
    "${VarName_1}" \
    "${VarName_2}" \
    "./${VerName}/${Analysis_VerName}/" \
    "/${InputDir}/" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}" \
    "${OutputName}" \
    "${Types}" \
    "${Legends}"

  bsub -q l \
  -J Plotter \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${InputDir}_${OutputName}.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${InputDir}_${OutputName}.err" \
  "${command}"

}
 
code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC"
VarName="BDT_output_1"
submit_Plotter ${code} ${Analysis_Name} ${VarName} 0.0 1.0 "final_output_after_application" "final_output_after_application_BDT_output_1" "plot" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "${data_Type}" "${data_Legends}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC"
VarName="BDT_output_2"
submit_Plotter ${code} ${Analysis_Name} ${VarName} 0.0 1.0 "final_output_after_application" "final_output_after_application_BDT_output_2" "plot" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "${data_Type}" "${data_Legends}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC_weight"
VarName="BDT_output_1"
submit_Plotter_weight "${code}" "${Analysis_Name}" "${VarName}" 0.0 1.0 "final_output_after_application" "final_output_after_application_BDT_output_1_weight" "plot" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "Weight" "weight_one_2D_CTRL" "${data_Type}" "${data_Legends}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC_weight"
VarName="BDT_output_2"
submit_Plotter_weight "${code}" "${Analysis_Name}" "${VarName}" 0.0 1.0 "final_output_after_application" "final_output_after_application_BDT_output_2_weight" "plot" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "Weight" "weight_two_2D_CTRL" "${data_Type}" "${data_Legends}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC_weight_scaleqq"
VarName="BDT_output_1"
submit_Plotter_weight_scaleqq "${code}" "${Analysis_Name}" "${VarName}" 0.0 1.0 "final_output_after_application" "final_output_after_application_BDT_output_1_weight_scaleqq" "plot" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "Weight" "weight_one_2D_CTRL" "${data_Type}" "${data_Legends}" "FBDTSyst/QQbarScale.csv"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC_weight_scaleqq"
VarName="BDT_output_2"
submit_Plotter_weight_scaleqq "${code}" "${Analysis_Name}" "${VarName}" 0.0 1.0 "final_output_after_application" "final_output_after_application_BDT_output_2_weight_scaleqq" "plot" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "Weight" "weight_two_2D_CTRL" "${data_Type}" "${data_Legends}" "FBDTSyst/QQbarScale.csv"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_2D_MC"
VarName_1="M"
VarName_2="deltaE"
submit_Plotter_2D ${code} ${Analysis_Name} ${VarName_1} ${VarName_2} "final_output_after_application" "final_output_after_application_M_deltaE_signal" "plot" "${Signal_Type}" "${Signal_Legends}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_2D_MC"
VarName_1="M"
VarName_2="deltaE"
submit_Plotter_2D ${code} ${Analysis_Name} ${VarName_1} ${VarName_2} "final_output_after_application" "final_output_after_application_M_deltaE_bkg" "plot" "${Background_Types_STR}" "${Background_Legends_STR}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_2D_MC"
VarName_1="M"
VarName_2="deltaE"
submit_Plotter_2D ${code} ${Analysis_Name} ${VarName_1} ${VarName_2} "before_strict_M_deltaE_selection" "before_strict_M_deltaE_selection_M_deltaE_signal" "plot" "${Signal_Type}" "${Signal_Legends}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_2D_MC"
VarName_1="M"
VarName_2="deltaE"
submit_Plotter_2D ${code} ${Analysis_Name} ${VarName_1} ${VarName_2} "before_strict_M_deltaE_selection" "before_strict_M_deltaE_selection_M_deltaE_bkg" "plot" "${Background_Types_STR}" "${Background_Legends_STR}"