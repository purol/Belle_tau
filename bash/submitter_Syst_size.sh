#!/bin/bash

submit_Syst_size() {
  local Code=$1 # ex. ./analysis_code/bin/GetSystSize
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. Syst_size

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  bsub -q s \
  -J SYSTSIZE \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/Syst_size.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/Syst_size.err" \
  "${Code}" \
  "./${VerName}/${Analysis_VerName}" \
  "workspace.root" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}"

}

code="${Belle_tau_DIR}/analysis_code/bin/GetSystSize"
submit_Syst_size "${code}" "${Analysis_Name}" "Syst_size"
