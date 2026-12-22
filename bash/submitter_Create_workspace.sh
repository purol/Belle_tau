#!/bin/bash

submit_workspace() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice

  bsub -q s \
  -J CRTWS \
  -o "./${VerName}/${Analysis_VerName}/CreateWorkSpace.log" \
  ${Code} \
  "./${VerName}/${Analysis_VerName}" \
  "final_output_after_application" \
  "final_output_after_application" \
  "./${VerName}/${Analysis_VerName}/GridSearch_one/FOM.log" \
  "./${VerName}/${Analysis_VerName}/GridSearch_two/FOM.log" \
  "./${VerName}/${Analysis_VerName}/" \
  ${Signal_Type} \
  ${Background_Types_STR} \
  ${syst_Types_STR} \
  "${CTRL_trigger_analysis_DIR}/Trigger/TriggerSyst.csv" \
  "${Trigger_syst_vars_STR}" \
  "${CTRL_analysis_DIR}/FBDTSyst/FBDTSyst.csv"
}


code="${Belle_tau_DIR}/analysis_code/bin/CreateWorkSpace"
submit_workspace ${code} ${Analysis_Name}

