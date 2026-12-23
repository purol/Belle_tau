#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice

  local LogFile="./${VerName}/${Analysis_VerName}/ToyMC/ToyMC.log"
  if ! grep -Fxq "Successfully completed." "$LogFile"; then
    echo "Unsuccessful log found in: $LogFile"
    return 1
  fi

}

check_log_files "${Analysis_Name}" || exit 1

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
