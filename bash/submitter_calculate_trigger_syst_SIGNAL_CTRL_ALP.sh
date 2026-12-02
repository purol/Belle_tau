#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.eE+-]\+\)_life\([0-9.eE+-]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\)_.*\.root$/\1 \2 \3 \4/p' | \
  sort -u
}

submit_code() {
  local Code=$1 # ex. ./bin/Calculate_trigger_syst_SIGNAL_CTRL_ALP
  local VerName=$2 # ex. Alice
  local InputDir=$3 # ex. before_trigger_selection
  local OutputPath=$4 # ex. Trigger_SIGNAL
  local SignalType=$5 # ex. ALP
  local WeightPath=$6 # trigger weight path (CSV)
  local TargetVar=$7 # trigger variables (separated by colon)
  local ResolutionPath=$8 # M_deltaE directory

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  get_params "./${VerName}/${Analysis_VerName}/${OutputPath}/${SignalType}/${InputDir}" | while read mass life A B; do
    bsub -q l \
    -J TriggerSignal \
    -o "./${VerName}/${Analysis_VerName}/${OutputPath}/Trigger_${mass}_${life}_${A}_${B}.log" \
    -e "./${VerName}/${Analysis_VerName}/${OutputPath}/Trigger_${mass}_${life}_${A}_${B}.err" \
    "${Code}" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}/${SignalType}/${InputDir}" \
    "${WeightPath}" \
    "${TargetVar}" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}" \
    "${ResolutionPath}/alpha_mass${mass}_life${life}_A${A}_B${B}_M_deltaE_result.txt" \
    "${mass}" \
    "${life}" \
    "${A}" \
    "${B}"
  done
}


code="${Belle_tau_DIR}/analysis_code/bin/Calculate_trigger_syst_SIGNAL_CTRL_ALP"
submit_code "${code}" "${Analysis_Name}" "before_trigger_selection" "Trigger_SIGNAL" "${Signal_Type_nominal}" "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" "${Trigger_syst_vars_STR}" "${nominal_analysis_DIR}"
