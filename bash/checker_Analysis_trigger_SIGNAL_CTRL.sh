#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice
  local SampleName=$2 # ex. SIGNAL

  LogDirName="./${VerName}/${Analysis_VerName}/Trigger_SIGNAL/${SampleName}/log_before_trigger"
  if compgen -G "${Trigger_signal_Ntuple_DIR}/*.root" > /dev/null; then
    for file in "${Trigger_signal_Ntuple_DIR}"/*.root; do
      filename=$(basename "$file" .root) # without path, without extension
      log_file="${LogDirName}/${filename}.log"
      if [[ ! -f "$log_file" ]]; then
        echo "Missing log found in: $log_file"
        exit 1  # Return non-zero status to indicate failure
      fi
      if ! grep -q "Successfully completed" "$log_file"; then
        echo "Unsuccessful log found in: $log_file"
        exit 1  # Return non-zero status to indicate failure
      fi
    done
  else
    echo "No input ROOT files found in: ${Trigger_signal_Ntuple_DIR}"
    exit 1  # Return non-zero status to indicate failure
  fi

}

check_log_files ${Analysis_Name} ${Signal_Type_nominal}

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
