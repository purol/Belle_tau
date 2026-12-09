#!/bin/bash

submit_Variable_Check() {
  local Code=$1 # ex. ./analysis_code/src/Variable_Check_MC16rd.py
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. Variable_check

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"

  bsub -q l \
  -J VARCHECK \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.err" \
  python3 -u "${Code}" \
  --input_path "./${VerName}/${Analysis_VerName}" \
  --input_variables_one "${input_variables_one_STR}" \
  --input_variables_two "${input_variables_two_STR}" \
  --signal_type "${Signal_Type}" \
  --background_types "${Background_Types_STR}" \
  --output_path "./${VerName}/${Analysis_VerName}/${OutputPath}"

}

code="${Belle_tau_DIR}/analysis_code/src/Variable_Check_MC16rd.py"
submit_Variable_Check "${code}" "${Analysis_Name}" "Variable_check"
