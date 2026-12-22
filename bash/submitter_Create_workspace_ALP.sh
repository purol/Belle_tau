#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.+-eE]\+\)_life\([0-9.+-eE]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\).*/\1 \2 \3 \4/p' | \
  sort -u
}

submit_workspace() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice

  local Params
  Params=$(get_params "./${VerName}/${Analysis_VerName}/ALP/final_output")
  if [[ -z "$Params" ]]; then
    echo "No ALP samples found."
    exit 1
  fi

  while read mass life A B; do
    if [[ ! -s "${CTRL_analysis_DIR}/FBDTSyst/FBDTSyst_${mass}_${life}_${A}_${B}.csv" ]]; then
      echo "Missing FBDT systematic: ${CTRL_analysis_DIR}/FBDTSyst/FBDTSyst_${mass}_${life}_${A}_${B}.csv"
      exit 1
    fi

    local LogFile="./${VerName}/${Analysis_VerName}/CreateWorkSpace_${mass}_${life}_${A}_${B}.log"
    : > "$LogFile"
    if [[ $? -ne 0 ]]; then
      echo "Cannot initialize log file: $LogFile"
      exit 1
    fi

    bsub -q s \
    -J CRTWS \
    -o "$LogFile" \
    ${Code} \
    "./${VerName}/${Analysis_VerName}" \
    "final_output_after_application" \
    "final_output_after_application" \
    "./${VerName}/${Analysis_VerName}/GridSearch_one/FOM_${mass}_${life}_${A}_${B}.log" \
    "./${VerName}/${Analysis_VerName}/GridSearch_two/FOM_${mass}_${life}_${A}_${B}.log" \
    "./${VerName}/${Analysis_VerName}/" \
    ${ALP_Type} \
    ${Background_Types_STR} \
    ${syst_Types_STR} \
    "${mass}" \
    "${life}" \
    "${A}" \
    "${B}" \
    "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
    "${Trigger_syst_vars_STR}" \
    "${CTRL_analysis_DIR}/FBDTSyst/FBDTSyst_${mass}_${life}_${A}_${B}.csv"
    if [[ $? -ne 0 ]]; then
      echo "Failed to submit workspace job."
      exit 1
    fi
  done <<< "$Params"
}


code="${Belle_tau_DIR}/analysis_code/bin/CreateWorkSpace_ALP"
submit_workspace ${code} ${Analysis_Name}

