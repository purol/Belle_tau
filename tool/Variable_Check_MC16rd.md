# 현재 prompt 입력 변수 검사

`analysis_code/src/Variable_Check_MC16rd.py`는 현재 입력 목록을 고정한 채, 현재 MC16rd ntuple에서
separation power (S), Spearman correlation, distance correlation을 계산합니다.
기존 `Variable_Importance_MC16rd.py`와 과거 결과 파일은 변경하지 않습니다.
변수를 다시 선택하거나, 조건을 위반하는 변수를 자동으로 제거하지 않습니다.

## 실행

`bash/one_touch_MC16rd.sh` 마지막에 자동으로 실행됩니다.
`submitter_Variable_Check.sh`가 long queue에 `VARCHECK` 작업 하나를 제출하며,
`wait_job "VARCHECK"` 후 `checker_Variable_Check.sh`가 성공 로그와 두 region의 보고서 작성 완료를 확인합니다.
로그는 현재 결과 경로의 `Variable_check/Variable_Check.log` 및 `.err`에 저장됩니다.
계산 오류 또는 누락·불완전한 보고서는 실행 오류로 처리합니다.
계산이 완료되었으면 FAIL/UNDEFINED도 정상 종료하며, 조건 미충족 내용은 로그와 보고서에 남깁니다.
검사 결과에 따라 입력 변수를 자동 변경하지는 않습니다.

아래는 이 단계만 별도로 실행할 때의 명령입니다.

Python 파일은 `analysis_code/src/`에 있습니다. 해당 디렉터리에서 실행합니다.

```bash
python3 Variable_Check_MC16rd.py \
  --input_path /home/belle2/junewoo/storage_ghi/tau_Analysis/Yuugi/MC16rd/v000 \
  --one_touch /home/belle2/junewoo/storage_b2/tau_workspace/Belle_tau/bash/one_touch_MC16rd.sh
```

필요한 Python 패키지는 기존 스크립트와 같은 `uproot`, `numpy`, `pandas`, `scipy`,
`matplotlib`, `seaborn`, `tqdm`입니다.
스크립트 하나와 지정한 one-touch 파일만 있으면 되며, 과거 Python 스크립트를 import하지 않습니다.
`--one_touch`를 생략하면 이 저장소의 `bash/one_touch_MC16rd.sh`를 사용합니다.
one-touch 파일은 설정을 읽기만 하며 실행하지 않습니다.

결과는 기본적으로 다음 경로에 저장됩니다.

```text
<input_path>/Variable_check/
```

다른 경로는 `--output_path`로 지정합니다.
같은 출력 경로로 재실행하면 해당 검사 결과를 갱신합니다.
실제 MC 계산이나 batch 제출은 코드 작성·검증 과정에서 실행하지 않았습니다.

## 입력과 계산

- 입력 변수는 `input_variables_one`, `input_variables_two`, background 디렉터리는
  `Background_Types`를 읽습니다. 현재 각 region의 입력은 25개입니다.
- `SIGNAL/final_output/*.root`와 각 background의 `final_output/*.root`를 재귀적으로 읽습니다.
  필요한 입력 변수와 sample identifier, `M`, `deltaE`만 읽습니다.
  MC16ri, ALP 또는 data에는 사용하지 않습니다.
- `M_deltaE_result.txt`의 해당 MC16rd peak와 asymmetric width를 사용합니다.
  두 region 모두 `-20 < z_M < 20`이며, region 1은 `-5 < z_deltaE < 5`,
  region 2는 `-15 < z_deltaE < -5`입니다.
  BDT cut과 random BCS 이전의 모든 후보를 사용합니다.
  원본 스크립트와 같이 존재하는 세 충돌 에너지 범주를 모두 포함하므로,
  MC16ri 4S training sample 자체에 대한 검사는 아닙니다.
- MC16rd normalization은 기존 스크립트의 계산을 유지했습니다.
  작성 시 현재 `constants.h`와 `MyObtainWeight.h`의 MC16rd 값에 대조했습니다.
  이후 normalization이 바뀌면 이 파일 상단의 상수도 함께 갱신해야 합니다.
- (S)는 기존과 동일하게 signal 범위의 weighted histogram 1000 bins로 계산합니다.
  signal과 background를 각각 정규화하고 분모에 `1e-10`을 더합니다.
  이 범위 밖 background는 (S) 계산에서 제외되므로 그 weight fraction도 CSV에 기록합니다.
  범위 안 background가 하나도 없으면 (S)를 임의로 1로 놓지 않고 undefined로 기록합니다.
- Spearman은 기존과 동일하게 **unweighted**입니다.
  동일한 변수 쌍에서 signal과 background 모두 `|rho| > 0.9`이면 `FAIL`입니다.
  두 클래스 중 하나만 임계값을 넘으면 이 조건은 통과합니다.
- dCorr는 가중 평균·분산으로 표준화하고, MC weight에 비례해 복원추출합니다.
  기존과 같은 U-statistic distance-covariance 성분을 반복별로 구해 합친 뒤 비율을 계산합니다.
  signal과 background 모두 pooled estimate가 `0.1`보다 작아야 통과합니다.
  개별 변수, 전체 입력 집합, 현재 (S) 내림차순의 누적 입력 집합을 각각 검사합니다.
  누적 검사에서 실패한 변수도 다음 집합에 남습니다.
  전체 집합 검사와 누적 검사 결과를 별도로 표시합니다.

dCorr 기본값은 draw당 6000개, 10회, seed 42입니다.
`--distance_max_events`, `--distance_repeats`, `--distance_seed`로 변경할 수 있습니다.
메모리를 제한하기 위해 `--distance_workers` 기본값은 1입니다.
동시 draw 수를 늘리면 메모리는 대략 worker 수에 비례하고 draw 크기의 제곱에 비례합니다.
기본 draw 하나의 두 거리 행렬만 약 0.54 GiB이며, 추가 작업 배열과 ntuple 메모리도 필요합니다.
작은 draw로 시험 실행한 결과를 기본 설정의 최종 검증 결과로 취급하지 않아야 합니다.

## 결과

각 region에 대해 다음 파일이 생성됩니다.

| 파일 | 내용 |
|---|---|
| `Input_check_one.csv`, `Input_check_two.csv` | 변수별 (S), 범위 밖 background 비율, 개별·누적 dCorr와 판정 |
| `Spearman_pairs_one.csv`, `Spearman_pairs_two.csv` | 모든 변수 쌍의 두 클래스별 Spearman 값과 판정 |
| `spearman_correlation_region_<region>_<class>.csv` | 전체 Spearman 행렬 |
| `input_check_report_one.txt`, `input_check_report_two.txt` | 전체 집합 dCorr, 실패·정의 불가 변수 쌍, 최종 요약 |
| `separation_power_region_<region>.png/.pdf` | 현재 입력 변수의 (S) 그림 |
| `spearman_correlation_region_<region>_<class>.png/.pdf` | Spearman heatmap |
| `input_check.json` | 설정, 실제 변수 목록, 입력 파일 경로·크기·mtime·후보 수, 소스와 resolution checksum, 패키지 버전, 전체 판정 |

`PASS`는 계산된 진단값이 설정한 조건을 만족한다는 뜻입니다.
통계적으로 독립성을 입증했다는 뜻은 아닙니다.
`batch_std`는 draw 사이의 산포이며 pooled dCorr의 표준오차가 아닙니다.
임계값 부근에서는 반복 수·draw 크기·seed 의존성을 별도로 확인해야 합니다.
상수 변수 등으로 상관계수가 정의되지 않으면 `UNDEFINED`이며 통과로 취급하지 않습니다.
파일이나 필수 branch 누락, 선택된 후보의 nonfinite 입력, 잘못된 sample identifier가 있으면 중단합니다.

종료 코드는 계산 완료 `0`, 입력·계산 오류 `1`입니다.
조건 검사 결과가 FAIL/UNDEFINED여도 계산과 결과 저장이 완료되면 `0`입니다.
새 결과를 노트에 자동으로 덮어쓰지는 않습니다.

## 코드 검증

```bash
python -m unittest discover -s tool/tests -v
```

테스트는 작은 가상 데이터와 임시 ROOT 파일만 사용합니다.
가중 separation의 정규화, 양 클래스의 Spearman 조건, dCorr의 joint dependence,
거리 공분산의 U-centering 대조, 병렬·직렬 재현성, region 경계, ROOT 입력과 보고서를 검사합니다.

검증 결과: 위 테스트 9개가 통과했으며, 임시 ROOT 파일을 사용한 두 region의 전체 실행과 CSV·JSON·PDF·PNG 출력도 확인했습니다. 실제 MC의 조건 충족 여부는 아직 계산하지 않았습니다.

One-touch 연결 후에도 테스트 9개가 통과했습니다. 세 shell 파일은 `bash -n` 검사를 통과했고, 가짜 `bsub`로 제출 인수·제출 실패·이전 로그 초기화·결과 누락·PASS/FAIL/UNDEFINED 처리를 확인했습니다. 실제 batch 작업은 제출하지 않았습니다.

2026-12-09 수정: Python 코드를 analysis_code/src/로 이동했습니다. 조건 판정은 실행 성공 여부와 분리하며, FAIL/UNDEFINED 보고서를 정상 실행 결과로 받아들이도록 변경했습니다.
