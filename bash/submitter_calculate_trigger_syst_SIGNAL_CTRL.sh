#!/bin/bash

mkdir -p "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL"

bsub -q l \
-J TriggerSignal \
-o "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/Trigger.log" \
-e "./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/Trigger.err" \
"${Belle_tau_DIR}/analysis_code/bin/Calculate_trigger_syst_SIGNAL_CTRL" \
"./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL/${Signal_Type_nominal}/before_trigger_selection" \
"${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
"${Trigger_syst_vars_STR}" \
"./${Analysis_Name}/${Analysis_VerName}/Trigger_SIGNAL" \
"${nominal_analysis_DIR}/M_deltaE_result.txt"
