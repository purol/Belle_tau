#!/bin/bash

get_params() {
  local dir="$1"

  # Plotter_cut_ALP draws all lifetimes for each mass, A and B
  ls "$dir" | \
  sed -n 's/.*alpha_mass\([0-9.eE+-]\+\)_life[0-9.eE+-]\+_A\([0-9+-]\+\)_B\([0-9+-]\+\)_.*\.root$/\1 \2 \3/p' | \
  sort -u
}

merge_unique_arrays() {
  local -A seen
  local out=()
  for v in "$@"; do
    [[ -z ${seen[$v]} ]] && seen[$v]=1 && out+=("$v")
  done
  printf '%s\n' "${out[@]}"
}

# predefined input variables
input_variables=()
if [[ -z "$input_variables_one_STR" && -z "$input_variables_two_STR" ]]; then
  echo "No input variables found. Skipping the BDT input plots."
elif [[ -z "$input_variables_one_STR" || -z "$input_variables_two_STR" ]]; then
  echo "Check input_variables_one_STR and input_variables_two_STR."
  exit 1
else
  IFS=':' read -r -a input_variables_one <<< "$input_variables_one_STR"
  IFS=':' read -r -a input_variables_two <<< "$input_variables_two_STR"
  mapfile -t input_variables < <(
    merge_unique_arrays \
      "${input_variables_one[@]}" \
      "${input_variables_two[@]}"
  )
fi

check_log_files(){
  local VerName=$1 # ex. Alice
  local OutputName=$2 # ex. alp_thrust_0.9_1_-1
  local OutputPath=$3 # ex. plot_paper

  local LogFile="./${VerName}/${Analysis_VerName}/${OutputPath}/log/${OutputName}.log"
  if [[ ! -f "$LogFile" ]] || ! awk '/^Sender: LSF System/ { ok=0 } /^Successfully completed\.$/ { ok=1 } END { exit !ok }' "$LogFile"; then
    echo "Unsuccessful log found in: $LogFile"
    return 1
  fi

  for Extension in pdf png; do
    local PlotFile="./${VerName}/${Analysis_VerName}/${OutputPath}/${OutputName}.${Extension}"
    if [[ ! -s "$PlotFile" ]]; then
      echo "Missing or empty paper plot: $PlotFile"
      return 1
    fi
  done
}

OutputNames=(
    "alp_theta_miss"
    "alp_thrust"
    "alp_Eecl"
    "alp_diffthrust"
    "alp_avgthrust"
    "alp_missingEnergy"
    "alp_M_ALP"
)
for ((i = 0; i < ${#input_variables[@]}; i++)); do
  OutputNames+=("alp_input_${input_variables[i]}")
done

Parameters=$(get_params "./${Analysis_Name}/${Analysis_VerName}/${ALP_Type}/before_theta_miss_cut")
if [[ -z "$Parameters" ]]; then
  echo "No ALP signal files found in: ./${Analysis_Name}/${Analysis_VerName}/${ALP_Type}/before_theta_miss_cut"
  exit 1
fi

while read mass A B; do
  for ((i = 0; i < ${#OutputNames[@]}; i++)); do
    OutputName="${OutputNames[i]}_${mass}_${A}_${B}"
    check_log_files "${Analysis_Name}" "${OutputName}" "plot_paper"
    if [[ $? -ne 0 ]]; then
      exit 1
    fi
  done
done <<< "$Parameters"

echo "All paper plots successfully completed."
exit 0  # Return zero status to indicate success
