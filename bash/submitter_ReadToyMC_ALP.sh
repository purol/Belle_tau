#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.+-eE]\+\)_life\([0-9.+-eE]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\).*/\1 \2 \3 \4/p' | \
  sort -u
}

submit_code() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. ToyMC

  local NToys=${ToyMC_NToys:-10000} # number of toys per injected mu

  get_params "./${VerName}/${Analysis_VerName}/ALP/final_output" | while read mass life A B; do

    local InjectionStep=0.3 # injected mu step; 11 points from zero
    if awk -v life="$life" 'BEGIN { exit !(life >= 700) }'; then
      InjectionStep=4
    elif awk -v life="$life" 'BEGIN { exit !(life >= 500 && life < 700) }'; then
      InjectionStep=2
    elif awk -v life="$life" 'BEGIN { exit !(life >= 200 && life < 500) }'; then
      InjectionStep=1
    elif awk -v life="$life" 'BEGIN { exit !(life >= 50 && life < 200) }'; then
      InjectionStep=0.6
    elif awk -v life="$life" 'BEGIN { exit !(life >= 10 && life < 50) }'; then
      InjectionStep=0.4
    fi

    bsub -q s \
    -J READTOY \
    -o "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}/ToyMC.log" \
    ${Code} \
    "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}/out" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}" \
    ${NToys} \
    ${InjectionStep}

  done
}


code="${Belle_tau_DIR}/analysis_code/bin/ReadToyMC"
submit_code ${code} ${Analysis_Name} ToyMC
submit_code ${code} ${Analysis_Name} ToyMC_ABCD
