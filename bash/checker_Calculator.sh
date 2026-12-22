#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice
  local LogNames=(PID_calculator L_calculator trigger_calculator)
  local ToyNames=(muonID luminosity trigger)

  for (( j=0; j<${#LogNames[@]}; j++ )); do
    for i in {0..99}; do
      local LogFile="./${VerName}/${Analysis_VerName}/cal_log/${LogNames[j]}_${i}.log"
      if [[ ! -f "$LogFile" ]] || ! grep -Fxq "Successfully completed." "$LogFile"; then
        echo "Unsuccessful log found in: $LogFile"
        return 1
      fi
      local ToyFile="./${VerName}/${Analysis_VerName}/cal_out/${ToyNames[j]}_toys_${i}.csv"
      if [[ ! -s "$ToyFile" ]]; then
        echo "Missing calculator output: $ToyFile"
        return 1
      fi
    done
  done

}

check_log_files ${Analysis_Name}
if [[ $? -ne 0 ]]; then
  exit 1
fi

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
