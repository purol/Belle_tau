#!/bin/bash

if [[ $# -gt 1 || ( $# -eq 1 && "$1" != "--check" ) ]]; then
  echo "Usage: submitter_Plotter_paper.sh [--check]"
  exit 1
fi

for variable in Belle_tau_DIR Analysis_Name Analysis_VerName Signal_Type Background_Types_STR Signal_Legends Background_Legends_STR; do
  if [[ -z ${!variable} ]]; then
    echo "Missing variable: ${variable}. Use the settings from one_touch_MC16rd.sh."
    exit 1
  fi
done

code="${Belle_tau_DIR}/analysis_code/bin/Plotter_cut"
InputPath="./${Analysis_Name}/${Analysis_VerName}"
OutputPath="${InputPath}/plot_paper"

# predefined plots for prompt selection
# InputDir | VarName | OutputName | NBins | VarMin | VarMax | AxisTitle | CutValues | LogScale
Plots=(
    "before_theta_miss_cut|missingMomentumOfEventCMS_theta|prompt_theta_miss|50|0|3.141592653589793|#theta_{miss}^{CMS} [rad]|0.3:2.7|0"
    "before_thrust_cut|thrust|prompt_thrust|50|0.5|1.0|Thrust|0.86:0.97|0"
    "before_Eecl_cut|roeEextra__bocleanMask__bc|prompt_Eecl|50|0|12|E_{ecl} [GeV]|5.0|0"
    "before_diffthrust_cut|diff_cosToThrustOfEvent_CM|prompt_diffthrust|50|0|2.0|diff_cosToThrustOfEvent_CM|1.6|0"
    "before_avgthrust_cut|avg_cosToThrustOfEvent_CM|prompt_avgthrust|50|-1.0|1.0|avg_cosToThrustOfEvent_CM|-0.5:0.5|0"
)

check_plot_files() {
  local OutputName=$1
  local log_file="${OutputPath}/log/${OutputName}.log"

  if [[ ! -f "$log_file" ]] || ! grep -qx "Plotter_cut successfully completed\." "$log_file" || ! grep -q "Successfully completed" "$log_file"; then
    echo "Unsuccessful log found in: $log_file"
    return 1
  fi
  for extension in pdf png; do
    if [[ ! -s "${OutputPath}/${OutputName}.${extension}" ]]; then
      echo "Missing or empty plot: ${OutputPath}/${OutputName}.${extension}"
      return 1
    fi
  done
}

if [[ ${1:-} == "--check" ]]; then
  for Plot in "${Plots[@]}"; do
    IFS='|' read -r InputDir VarName OutputName NBins VarMin VarMax AxisTitle CutValues LogScale <<< "$Plot"
    check_plot_files "${OutputName}" || exit 1
  done
  echo "All paper plots successfully completed."
  exit 0
fi

if [[ ! -x "$code" ]]; then
  echo "Missing executable: ${code}. Build analysis_code/bin/Plotter_cut first."
  exit 1
fi

# check all inputs before submitting jobs
IFS=':' read -r -a Types <<< "${Signal_Type}:${Background_Types_STR}"
for Plot in "${Plots[@]}"; do
  IFS='|' read -r InputDir VarName OutputName NBins VarMin VarMax AxisTitle CutValues LogScale <<< "$Plot"
  for Type in "${Types[@]}"; do
    if ! compgen -G "${InputPath}/${Type}/${InputDir}/*.root" > /dev/null; then
      echo "No input ROOT files found in: ${InputPath}/${Type}/${InputDir}"
      exit 1
    fi
  done
done

submit_Plotter() {
  local VarName=$1 # ex. thrust
  local InputDir=$2 # ex. before_thrust_cut
  local OutputName=$3 # ex. prompt_thrust
  local NBins=$4
  local VarMin=$5
  local VarMax=$6
  local AxisTitle=$7
  local CutValues=$8 # separated by colon
  local LogScale=$9
  local command

  mkdir -p "${OutputPath}/log" "${OutputPath}/err" || return 1

  # clear old outputs before submitting the plot
  for extension in pdf png; do
    : > "${OutputPath}/${OutputName}.${extension}" || return 1
  done
  : > "${OutputPath}/log/${OutputName}.log" || return 1
  : > "${OutputPath}/err/${OutputName}.err" || return 1

  printf -v command '%q ' \
    "${code}" \
    "${VarName}" \
    "${InputPath}" \
    "${InputDir}" \
    "${OutputPath}" \
    "${OutputName}" \
    "${Signal_Type}" \
    "${Background_Types_STR}" \
    "${Signal_Legends}" \
    "${Background_Legends_STR}" \
    "${NBins}" \
    "${VarMin}" \
    "${VarMax}" \
    "${AxisTitle}" \
    "${CutValues}" \
    "${LogScale}"

  bsub -q l -J PAPERPLOT -o "${OutputPath}/log/${OutputName}.log" -e "${OutputPath}/err/${OutputName}.err" "${command}"
}

for Plot in "${Plots[@]}"; do
  IFS='|' read -r InputDir VarName OutputName NBins VarMin VarMax AxisTitle CutValues LogScale <<< "$Plot"
  submit_Plotter "${VarName}" "${InputDir}" "${OutputName}" "${NBins}" "${VarMin}" "${VarMax}" "${AxisTitle}" "${CutValues}" "${LogScale}" || exit 1
done
