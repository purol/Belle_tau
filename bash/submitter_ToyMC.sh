#!/bin/bash

submit_ToyMC() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice

  local NToys=${ToyMC_NToys:-10000} # number of toys per injected mu
  local ToysPerJob=${ToyMC_ToysPerJob:-10} # number of toys in one batch job
  local InjectionStep=0.5 # injected mu step; 11 points from zero
  local MuMax
  MuMax=$(awk -v step="$InjectionStep" 'BEGIN { print 10 * step }')
  local CLsToys=${ToyMC_CLsToys:-10000} # number of CLs toys per hypothesis
  local Seed=${ToyMC_Seed:-12345} # base random seed

  local ScanStep=0.1 # initial upper limit scan step

  mkdir -p "./${VerName}/${Analysis_VerName}/ToyMC/out"
  mkdir -p "./${VerName}/${Analysis_VerName}/ToyMC/log"

  for mu in $(seq 0 ${InjectionStep} ${MuMax})
  do
    for index in $(seq 0 ${ToysPerJob} $((NToys - 1))); do
      local Count=$ToysPerJob
      if (( index + Count > NToys )); then
        Count=$((NToys - index))
      fi
      bsub -q s \
      -J TAUTOY \
      -o "./${VerName}/${Analysis_VerName}/ToyMC/log/${mu}_${index}.log" \
      ${Code} \
      "./${VerName}/${Analysis_VerName}" \
      "workspace.root" \
      "./${VerName}/${Analysis_VerName}/ToyMC/out" \
      ${mu} \
      ${index} \
      ${Count} \
      ${CLsToys} \
      ${ScanStep} \
      ${Seed} \
      ${InjectionStep}
    done
  done

}


code="${Belle_tau_DIR}/analysis_code/bin/Run_ToyMC"
submit_ToyMC ${code} ${Analysis_Name}
