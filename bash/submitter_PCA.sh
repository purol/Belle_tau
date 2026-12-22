#!/bin/bash

submit_code() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice
  local toys_name=$3
  local output_name=$4

  cat "./${VerName}/${Analysis_VerName}/cal_out/${toys_name}_"{0..99}.csv > "./${VerName}/${Analysis_VerName}/${toys_name}.csv"
  if [[ $? -ne 0 ]]; then
    echo "Failed to merge ${toys_name}."
    exit 1
  fi

  local LogFile="./${VerName}/${Analysis_VerName}/${toys_name}_cal.log"
  : > "$LogFile"
  if [[ $? -ne 0 ]]; then
    echo "Cannot initialize log file: $LogFile"
    exit 1
  fi

  bsub -q s \
  -J PCA \
  -o "$LogFile" \
  ${Code} \
  --half_only \
  --input_file "./${VerName}/${Analysis_VerName}/${toys_name}.csv" \
  --output_file "./${VerName}/${Analysis_VerName}/${output_name}"
  if [[ $? -ne 0 ]]; then
    echo "Failed to submit PCA job."
    exit 1
  fi
}


code="${Belle_tau_DIR}/analysis_code/src/PCA_toys.py"
toys="muonID_toys"
output_name="muonID_PCA"
submit_code ${code} ${Analysis_Name} ${toys} ${output_name}


code="${Belle_tau_DIR}/analysis_code/src/PCA_toys.py"
toys="luminosity_toys"
output_name="luminosity_PCA"
submit_code ${code} ${Analysis_Name} ${toys} ${output_name}

code="${Belle_tau_DIR}/analysis_code/src/PCA_toys.py"
toys="trigger_toys"
output_name="trigger_PCA"
submit_code ${code} ${Analysis_Name} ${toys} ${output_name}
