#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.+-eE]\+\)_life\([0-9.+-eE]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\).*/\1 \2 \3 \4/p' | \
  sort -u
}

check_log_files(){
  local VerName=$1 # ex. Alice
  local OutputPath=$2 # ex. ToyMC

  get_params "./${VerName}/${Analysis_VerName}/ALP/final_output" | while read mass life A B; do

    local LogFile="./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}/ToyMC.log"
    if ! awk '/^Sender: LSF System/ { ok=0 } /^Successfully completed\.$/ { ok=1 } END { exit !ok }' "$LogFile"; then
      echo "Unsuccessful log found in: $LogFile"
      exit 1  # Return non-zero status to indicate failure
    fi

  done

}

check_log_files "${Analysis_Name}" ToyMC || exit 1
check_log_files "${Analysis_Name}" ToyMC_ABCD || exit 1

echo "All logs successfully completed."
exit 0  # Return zero status to indicate success
