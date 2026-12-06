#!/bin/bash

submit_code() {
  local Code=$1 # ex. ./bin/Calculate_qqbar_correction_CTRL_ALP
  local VerName=$2 # ex. Alice
  local InputDir=$3 # ex. final_output
  local OutputPath=$4 # ex. QQbarCorrection
  local SignalType=$5 # ex. KS0pinu
  local MCList=$6
  local dataList=$7

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  bsub -q l \
  -J QQbarCorrection \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/QQbarCorrection.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/QQbarCorrection.err" \
  "${Code}" \
  "./${VerName}/${Analysis_VerName}/QQbarCorrection" \
  "${InputDir}" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}" \
  "${SignalType}" \
  "${MCList}" \
  "${dataList}" \
  "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
  "${Trigger_syst_vars_STR}"
}


submit_Plotter() {
  local command

  local Code=$1 # ex. ./bin/Plotter_MC
  local VerName=$2 # ex. Alice
  local InputDir=$3 # ex. final_output
  local OutputPath=$4 # ex. QQbarCorrection
  local OutputName=$5 # ex. M_stack_before_qqbar_correction
  local VarMin=$6
  local VarMax=$7
  local ControlSample=$8 # CTRL or CTRL_ALP
  local MCTypes=$9
  local MCLegends=${10}
  local DataTypes=${11}
  local DataLegends=${12}

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err"

  printf -v command '%q ' \
    "${Code}" \
    "M" \
    "./${VerName}/${Analysis_VerName}/QQbarCorrection" \
    "${InputDir}" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}" \
    "${OutputName}" \
    "${MCTypes}" \
    "${MCLegends}" \
    "${DataTypes}" \
    "${DataLegends}" \
    "${VarMin}" \
    "${VarMax}" \
    "${ControlSample}" \
    "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
    "${Trigger_syst_vars_STR}"

  bsub -q l \
  -J Plotter \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/${OutputName}.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/${OutputName}.err" \
  "${command}"
}


code="${Belle_tau_DIR}/analysis_code/bin/Calculate_qqbar_correction_CTRL_ALP"
submit_code "${code}" "${Analysis_Name}" "final_output" "QQbarCorrection" "${Signal_Type}" "${Background_Types_STR}" "${data_Type}"

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_MC"
submit_Plotter "${code}" "${Analysis_Name}" "final_output" "QQbarCorrection" "M_stack_before_qqbar_correction" "1.75" "1.85" "CTRL_ALP" "${Types_STR_WITH_SIGNAL}" "${Legends_STR_WITH_SIGNAL}" "${data_Type}" "${data_Legends}"
