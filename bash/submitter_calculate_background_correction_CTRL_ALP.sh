#!/bin/bash

submit_code() {
  local Code=$1 # ex. ./bin/Calculate_background_correction_CTRL_ALP
  local VerName=$2 # ex. Alice
  local InputDir=$3 # ex. final_output_after_application
  local OutputPath=$4 # ex. BackgroundCorrection
  local SignalType=$5 # ex. KS0pinu
  local MCList=$6
  local dataList=$7

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  bsub -q l \
  -J BackgroundCorrection \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/BackgroundCorrection.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/BackgroundCorrection.err" \
  "${Code}" \
  "./${VerName}/${Analysis_VerName}/BackgroundCorrection" \
  "${InputDir}" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}" \
  "${SignalType}" \
  "${MCList}" \
  "${dataList}" \
  "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
  "${Trigger_syst_vars_STR}"
}


code="${Belle_tau_DIR}/analysis_code/bin/Calculate_background_correction_CTRL_ALP"
submit_code "${code}" "${Analysis_Name}" "final_output_after_application" "BackgroundCorrection" "${Signal_Type}" "${Background_Types_STR}" "${data_Type}"
