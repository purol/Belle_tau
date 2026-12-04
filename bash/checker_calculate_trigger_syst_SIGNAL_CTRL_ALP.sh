#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.eE+-]\+\)_life\([0-9.eE+-]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\)_.*\.root$/\1 \2 \3 \4/p' | \
  sort -u
}


check_log_files(){
  local VerName=$1 # ex. Alice
  local SampleName=$2 # ex. ALP

  InputDirName="./${VerName}/${Analysis_VerName}/Trigger_SIGNAL/${SampleName}/before_trigger_selection"
  LogDirName="./${VerName}/${Analysis_VerName}/Trigger_SIGNAL"
  Parameters=$(get_params "${InputDirName}")
  if [[ -z "$Parameters" ]]; then
    echo "No ALP parameters found in: ${InputDirName}"
    exit 1  # Return non-zero status to indicate failure
  fi

  printf '%s\n' "$Parameters" | while read mass life A B; do
    log_file="${LogDirName}/Trigger_${mass}_${life}_${A}_${B}.log"
    if [[ ! -f "$log_file" ]]; then
      echo "Missing log found in: $log_file"
      exit 1  # Return non-zero status to indicate failure
    fi
    if ! grep -q "Successfully completed" "$log_file"; then
      echo "Unsuccessful log found in: $log_file"
      exit 1  # Return non-zero status to indicate failure
    fi
  done

}

check_log_files "${Analysis_Name}" "${Signal_Type_nominal}" || exit 1

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
