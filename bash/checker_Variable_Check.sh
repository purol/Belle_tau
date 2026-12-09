#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice
  local OutputPath=$2 # ex. Variable_check

  local LogFile="./${VerName}/${Analysis_VerName}/${OutputPath}/Variable_Check.log"
  if [[ ! -f "$LogFile" ]] || ! grep -Fxq "Successfully completed." "$LogFile"; then
    echo "Variable-check job failed. See: ./${VerName}/${Analysis_VerName}/${OutputPath}"
    return 1
  fi

  for Region in one two; do
    local ReportFile="./${VerName}/${Analysis_VerName}/${OutputPath}/input_check_report_${Region}.txt"
    if [[ ! -f "$ReportFile" ]] || ! grep -Exq "Overall: (PASS|FAIL|UNDEFINED)" "$ReportFile"; then
      echo "Missing or incomplete variable-check report: $ReportFile"
      return 1
    fi
  done

}

check_log_files "${Analysis_Name}" "Variable_check"
if [[ $? -ne 0 ]]; then
  exit 1
fi

echo "Variable checks completed successfully."
exit 0  # Return zero status to indicate success
