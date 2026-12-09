#!/bin/bash

submit_Variable_Check() {
  local Code=$1 # ex. ./analysis_code/src/Variable_Check_MC16rd.py
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. Variable_check

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}" || return 1
  : > "./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.log" || return 1
  : > "./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.err" || return 1

  bsub -q l \
  -J VARCHECK \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.err" \
  python3 -u "${Code}" \
  --input_path "./${VerName}/${Analysis_VerName}" \
  --one_touch "${shell_DIR}/one_touch_MC16rd.sh" \
  --output_path "./${VerName}/${Analysis_VerName}/${OutputPath}"

}

code="${Belle_tau_DIR}/analysis_code/src/Variable_Check_MC16rd.py"
submit_Variable_Check "${code}" "${Analysis_Name}" "Variable_check"
