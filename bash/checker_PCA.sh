#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice

  for syst in muonID luminosity trigger; do
    local LogFile="./${VerName}/${Analysis_VerName}/${syst}_toys_cal.log"
    if [[ ! -f "$LogFile" ]] || ! grep -Fxq "Successfully completed." "$LogFile"; then
      echo "Unsuccessful log found in: $LogFile"
      return 1
    fi
    local PCAFile="./${VerName}/${Analysis_VerName}/${syst}_PCA"
    if [[ ! -s "$PCAFile" || ! -s "${PCAFile}_remain" ]]; then
      echo "Missing PCA output: $PCAFile or ${PCAFile}_remain"
      return 1
    fi
  done

}

check_log_files ${Analysis_Name}
if [[ $? -ne 0 ]]; then
  exit 1
fi

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
