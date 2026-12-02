#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.eE+-]\+\)_life\([0-9.eE+-]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\)_.*\.root$/\1 \2 \3 \4/p' | \
  sort -u
}

mkdir -p "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL"

get_params "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/${Signal_Type_nominal}/before_trigger_selection" | while read mass life A B; do
  bsub -q l \
  -J TriggerSignal \
  -o "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/Trigger_${mass}_${life}_${A}_${B}.log" \
  -e "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/Trigger_${mass}_${life}_${A}_${B}.err" \
  "${Belle_tau_DIR}/analysis_code/bin/Calculate_trigger_syst_SIGNAL_CTRL_ALP" \
  "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/${Signal_Type_nominal}/before_trigger_selection" \
  "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
  "${Trigger_syst_vars_STR}" \
  "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL" \
  "${nominal_analysis_DIR}/alpha_mass${mass}_life${life}_A${A}_B${B}_M_deltaE_result.txt" \
  "${mass}" \
  "${life}" \
  "${A}" \
  "${B}"
done
