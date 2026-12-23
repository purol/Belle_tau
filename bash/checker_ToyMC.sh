#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice

  local LogFile="./${VerName}/${Analysis_VerName}/ToyMC/ToyMC.log"
  if ! awk '/^Sender: LSF System/ { ok=0 } /^Successfully completed\.$/ { ok=1 } END { exit !ok }' "$LogFile"; then
    echo "Unsuccessful log found in: $LogFile"
    exit 1  # Return non-zero status to indicate failure
  fi

}

check_log_files ${Analysis_Name}

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
