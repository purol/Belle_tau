#!/bin/bash

submit_analysis() {
  local Code=$1 # ex. ./bin/Analysis_main
  local VerName=$2 # ex. Alice
  local SampleName=$3 # ex. MUMUTAUTAU

  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}"
  #mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_M_deltaE_selection"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_PrimarypionID_selection"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_SecondarypionID_selection"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_ThirdpionID_selection"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_SecondarymuonP_selection"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_theta_miss_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_thrust_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_Eecl_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_diffthrust_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_avgthrust_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_missingEnergy_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_strict_M_deltaE_selection"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_flighttime_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_significance_distance_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/before_KS0_M_cut"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/final_output"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/log"
  mkdir -p "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/err"

  if compgen -G "${Ntuple_DIR}/${VerName}/${SampleName}/${MC_version}/*.root" > /dev/null; then
    for file in "${Ntuple_DIR}/${VerName}/${SampleName}/${MC_version}"/*.root; do
      filename=$(basename "$file" .root) # without path, without extension
      bsub -q s \
      -J BackgroundAnalyze \
      -o "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/log/${filename}_${SampleName}_${VerName}_${Analysis_VerName}.log" \
      -e "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}/err/${filename}_${SampleName}_${VerName}_${Analysis_VerName}.err" \
      ${Code} \
      "${Ntuple_DIR}/${VerName}/${SampleName}/${MC_version}" \
      "${filename}.root" \
      "./${VerName}/${Analysis_VerName}/BackgroundCorrection/${SampleName}" \
      "sideband"
    done
  fi

}

IFS=':' read -r -a Types <<< "$Types_STR_WITH_SIGNAL"

code="${Belle_tau_DIR}/analysis_code/bin/Analysis_main_CTRL_ALP"
for Type in "${Types[@]}"; do
    submit_analysis ${code} ${Analysis_Name} ${Type}
    sleep 1.0s
done

IFS=':' read -r -a Types <<< "$data_Type"

for Type in "${Types[@]}"; do
    submit_analysis ${code} ${Analysis_Name} ${Type}
    sleep 1.0s
done
