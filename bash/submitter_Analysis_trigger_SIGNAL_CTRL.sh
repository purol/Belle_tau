#!/bin/bash

submit_analysis() {
  local Code=$1 # ex. ./bin/Analysis_main_before_trigger
  local InputPath=$2 # signal Ntuple path
  local OutputPath=$3 # output path under CTRL or CTRL_ALP

  if ! compgen -G "${InputPath}/*.root" > /dev/null; then
    echo "No signal Ntuple found: ${InputPath}"
    return 1
  fi

  mkdir -p "${OutputPath}/before_trigger_selection"
  mkdir -p "${OutputPath}/log_before_trigger"
  mkdir -p "${OutputPath}/err_before_trigger"

  for file in "${InputPath}"/*.root; do
    filename=$(basename "$file" .root) # without path, without extension
    bsub -q s \
    -J TriggerInput \
    -o "${OutputPath}/log_before_trigger/${filename}.log" \
    -e "${OutputPath}/err_before_trigger/${filename}.err" \
    "${Code}" \
    "${InputPath}" \
    "${filename}.root" \
    "${OutputPath}" || return 1
  done
}

code="${Belle_tau_DIR}/analysis_code/bin/Analysis_main_before_trigger"
submit_analysis "${code}" "${Trigger_signal_Ntuple_DIR}" "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/${Signal_Type_nominal}"
