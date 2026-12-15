#!/bin/bash

submit_cutflow() {
  local Code=$1 # ex. ./bin/GetCutFlow_paper
  local VerName=$2 # ex. Alice

  bsub -q s \
  -J CUTFLOW \
  -o "./${VerName}/${Analysis_VerName}/GetCutFlow_paper.log" \
  ${Code} \
  "./${VerName}/${Analysis_VerName}" \
  "final_output_after_application" \
  "${Signal_Type}" \
  "${Background_Types_STR}"
}


code="${Belle_tau_DIR}/analysis_code/bin/GetCutFlow_paper"
submit_cutflow ${code} ${Analysis_Name}
