#!/bin/bash

submit_Plotter() {
  local Code=$1 # ex. ./bin/Plotter_ABCD
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. plot_ABCD
  local command

  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/${OutputPath}/err"

  printf -v command '%q ' \
    "${Code}" \
    "./${VerName}/${Analysis_VerName}" \
    "final_output_after_application" \
    "./${VerName}/${Analysis_VerName}/${OutputPath}" \
    "${Signal_Type}" \
    "${Background_Types_STR}"

  bsub -q l \
  -J ABCDPLOT \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/log/Plotter_ABCD.log" \
  -e "./${VerName}/${Analysis_VerName}/${OutputPath}/err/Plotter_ABCD.err" \
  "${command}"
}


code="${Belle_tau_DIR}/analysis_code/bin/Plotter_ABCD"
submit_Plotter ${code} ${Analysis_Name} "plot_ABCD"
