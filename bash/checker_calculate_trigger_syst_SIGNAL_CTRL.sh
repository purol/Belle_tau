#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice

  LogDirName="./${VerName}/${Analysis_VerName}/Trigger_SIGNAL"
  log_file="${LogDirName}/Trigger.log"
  if [[ ! -f "$log_file" ]]; then
    echo "Missing log found in: $log_file"
    exit 1  # Return non-zero status to indicate failure
  fi
  if ! grep -q "Successfully completed" "$log_file"; then
    echo "Unsuccessful log found in: $log_file"
    exit 1  # Return non-zero status to indicate failure
  fi

}

check_log_files ${Analysis_Name}

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
