#!/bin/bash

check_log_files(){
  local VerName=$1 # ex. Alice
  local OutputName=$2 # ex. prompt_thrust
  local OutputPath=$3 # ex. plot_paper

  local LogFile="./${VerName}/${Analysis_VerName}/${OutputPath}/log/${OutputName}.log"
  if [[ ! -f "$LogFile" ]] || ! grep -Fxq "Successfully completed." "$LogFile"; then
    echo "Unsuccessful log found in: $LogFile"
    return 1
  fi

  local extension
  for extension in pdf png; do
    if [[ ! -s "./${VerName}/${Analysis_VerName}/${OutputPath}/${OutputName}.${extension}" ]]; then
      echo "Missing or empty plot: ./${VerName}/${Analysis_VerName}/${OutputPath}/${OutputName}.${extension}"
      return 1
    fi
  done

}

OutputNames=(
    "prompt_theta_miss"
    "prompt_thrust"
    "prompt_Eecl"
    "prompt_diffthrust"
    "prompt_avgthrust"
)

for ((i = 0; i < ${#OutputNames[@]}; i++)); do
  OutputName="${OutputNames[i]}"
  check_log_files "${Analysis_Name}" "${OutputName}" "plot_paper"
  if [[ $? -ne 0 ]]; then
    exit 1
  fi
done

echo "All paper plots successfully completed."
exit 0  # Return zero status to indicate success
