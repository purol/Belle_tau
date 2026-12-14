#!/bin/bash

get_params() {
  local dir="$1"

  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.+-eE]\+\)_life\([0-9.+-eE]\+\)_A\([0-9+-]\+\)_B\([0-9+-]\+\).*/\1 \2 \3 \4/p' | \
  sort -u
}

submit_Plotter() {
  local Code=$1 # ex. ./bin/Plotter_ABCD_ALP
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. plot_ABCD
  local command

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err"

  get_params "./${VerName}/${Analysis_VerName}/ALP/final_output" | while read mass life A B; do
    printf -v command '%q ' \
      "${Code}" \
      "./${VerName}/${Analysis_VerName}" \
      "final_output_after_application" \
      "./${VerName}/${Analysis_VerName}/${OutputPath}" \
      "${ALP_Type}" \
      "${Background_Types_STR}" \
      "${mass}" \
      "${life}" \
      "${A}" \
      "${B}"

    bsub -q l \
    -J ABCDPLOT \
    -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/Plotter_ABCD_${mass}_${life}_${A}_${B}.log" \
    -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/Plotter_ABCD_${mass}_${life}_${A}_${B}.err" \
    "${command}"
  done
}


code="${Belle_tau_DIR}/analysis_code/bin/Plotter_ABCD_ALP"
submit_Plotter ${code} ${Analysis_Name} "plot_ABCD"
