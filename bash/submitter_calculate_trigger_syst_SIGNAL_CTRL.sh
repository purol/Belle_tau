#!/bin/bash

submit_code() {
  local Code=$1 # ex. ./bin/Calculate_trigger_syst_SIGNAL_CTRL
  local VerName=$2 # ex. Alice
  local InputDir=$3 # ex. before_trigger_selection
  local OutputPath=$4 # ex. Trigger_SIGNAL
  local SignalType=$5 # ex. SIGNAL
  local ResolutionPath=$6 # M_deltaE directory

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  bsub -q l \
  -J TriggerSignal \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/Trigger.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/Trigger.err" \
  "${Code}" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}/${SignalType}/${InputDir}" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}" \
  "${ResolutionPath}/M_deltaE_result.txt"
}


code="${Belle_tau_DIR}/analysis_code/bin/Calculate_trigger_syst_SIGNAL_CTRL"
submit_code "${code}" "${Analysis_Name}" "before_trigger_selection" "Trigger_SIGNAL" "${Signal_Type_nominal}" "${nominal_analysis_DIR}"
