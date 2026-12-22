#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.+-eE]\+\)_life\([0-9.+-eE]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\).*/\1 \2 \3 \4/p' | \
  sort -u
}

submit_code() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice
  local NToys=$3
  local indicator=$4
  local LogName=$5

  local Params
  Params=$(get_params "./${VerName}/${Analysis_VerName}/ALP/final_output")
  if [[ -z "$Params" ]]; then
    echo "No ALP samples found."
    exit 1
  fi

  while read mass life A B; do
    mkdir -p "./${VerName}/${Analysis_VerName}/cal_out_${mass}_${life}_${A}_${B}"
    mkdir -p "./${VerName}/${Analysis_VerName}/cal_log_${mass}_${life}_${A}_${B}"

    local LogFile="./${VerName}/${Analysis_VerName}/cal_log_${mass}_${life}_${A}_${B}/${LogName}_${indicator}.log"
    : > "$LogFile"
    if [[ $? -ne 0 ]]; then
      echo "Cannot initialize log file: $LogFile"
      exit 1
    fi

    bsub -q s \
    -J SYSTCAL \
    -o "$LogFile" \
    ${Code} \
    "./${VerName}/${Analysis_VerName}" \
    "final_output_after_application" \
    "./${VerName}/${Analysis_VerName}/cal_out_${mass}_${life}_${A}_${B}" \
    ${NToys} \
    ${indicator} \
    "${ALP_Type}" \
    "${Background_Types_STR}" \
    "${mass}" \
    "${life}" \
    "${A}" \
    "${B}" \
    "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
    "${Trigger_syst_vars_STR}"
    if [[ $? -ne 0 ]]; then
      echo "Failed to submit calculator job."
      exit 1
    fi

  done <<< "$Params"
}


code="${Belle_tau_DIR}/analysis_code/bin/muonID_calculator_ALP"
NToys=1
for i in {0..99}; do
    submit_code ${code} ${Analysis_Name} ${NToys} ${i} "PID_calculator"
done


code="${Belle_tau_DIR}/analysis_code/bin/luminosity_calculator_ALP"
NToys=1
for i in {0..99}; do
    submit_code ${code} ${Analysis_Name} ${NToys} ${i} "L_calculator"
done

code="${Belle_tau_DIR}/analysis_code/bin/KS0_calculator_ALP"
NToys=1
for i in {0..99}; do
    submit_code ${code} ${Analysis_Name} ${NToys} ${i} "KS0_calculator"
done

code="${Belle_tau_DIR}/analysis_code/bin/trigger_calculator_ALP"
NToys=1
for i in {0..99}; do
    submit_code ${code} ${Analysis_Name} ${NToys} ${i} "trigger_calculator"
done
