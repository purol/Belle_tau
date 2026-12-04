#!/bin/bash

submit_code() {
  local Code=$1 # ex. ./bin/Calculate_trigger_syst_SIGNAL_CTRL
  local VerName=$2 # ex. Alice
  local InputDir=$3 # ex. before_trigger_selection
  local OutputPath=$4 # ex. Trigger_SIGNAL
  local SignalType=$5 # ex. SIGNAL
  local TargetVar=$6 # trigger variables (separated by colon)
  local TargetBinning=$7 # min1:max1:numbin1:min2:max2:numbin2
  local ResolutionPath=$8 # M_deltaE directory

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  bsub -q l \
  -J TriggerSignal \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/Trigger.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/Trigger.err" \
  "${Code}" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}/${SignalType}/${InputDir}" \
  "${TargetVar}" \
  "${TargetBinning}" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}" \
  "${ResolutionPath}/M_deltaE_result.txt"

  sleep 1.0s
}


code="${Belle_tau_DIR}/analysis_code/bin/Calculate_trigger_syst_SIGNAL_CTRL"
submit_code "${code}" "${Analysis_Name}" "before_trigger_selection" "Trigger_SIGNAL" "${Signal_Type_nominal}" "${Trigger_syst_vars_STR}" "${Trigger_syst_binnings_STR}" "${nominal_analysis_DIR}"
