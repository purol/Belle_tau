#!/bin/bash

submit_code() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice
  local OutputPath=$3 # ex. ToyMC

  local NToys=${ToyMC_NToys:-10000} # number of toys per injected mu
  local InjectionStep=0.5 # injected mu step; 11 points from zero

  bsub -q s \
  -J READTOY \
  -o "./${VerName}/${Analysis_VerName}/${OutputPath}/ToyMC.log" \
  ${Code} \
  "./${VerName}/${Analysis_VerName}/${OutputPath}/out" \
  "./${VerName}/${Analysis_VerName}/${OutputPath}" \
  ${NToys} \
  ${InjectionStep}

}


code="${Belle_tau_DIR}/analysis_code/bin/ReadToyMC"
submit_code ${code} ${Analysis_Name} ToyMC
submit_code ${code} ${Analysis_Name} ToyMC_ABCD
