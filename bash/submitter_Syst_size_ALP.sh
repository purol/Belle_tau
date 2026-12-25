#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.+-eE]\+\)_life\([0-9.+-eE]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\).*/\1 \2 \3 \4/p' | \
  sort -u
}

submit_Syst_size() {
  local Code=$1 # ex. ./analysis_code/bin/GetSystSize
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. Syst_size

  get_params "./${VerName}/${Analysis_VerName}/ALP/final_output" | while read mass life A B; do

    mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}"

    bsub -q s \
    -J SYSTSIZE \
    -o "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}/Syst_size.log" \
    -e "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}/Syst_size.err" \
    "${Code}" \
    "./${VerName}/${Analysis_VerName}" \
    "workspace_${mass}_${life}_${A}_${B}.root" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}_${mass}_${life}_${A}_${B}"

  done

}

code="${Belle_tau_DIR}/analysis_code/bin/GetSystSize"
submit_Syst_size "${code}" "${Analysis_Name}" "Syst_size"
