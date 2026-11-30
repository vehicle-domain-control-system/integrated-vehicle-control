# 전체 차량 관제 시스템 최종 SIL 통합 시험 보고서

- 시험일: 2026-11-30 (KST)
- 최종 원격 확정: 사용자 제품 PR 병합/Close 후 develop `0a9be66d02c3b05468a5df417c8b574e56b02ad6` 확인. 이번 갱신은 보고서·Manifest만 변경하며 신규 시험/빌드 0건이다.
- 재검증: GPT-6.1-sol 환경에서 기존 실행 결과를 대조하고 아래 Host/Unit 시험을 실제 재실행했다. 최초 보고서의 PR 상태, 소스 기준 및 재현 명령을 정정했다.
- 시험 성격: 프로젝트 종료 전 PC 기반 SIL/Host 통합 검증
- 현재 결론: CIS→Domain→VSS는 `STAGED_E2E_PASS`, CIS→Domain→ESP32→Android는 초기 Context가 유효한 독립 case에 한해 `STAGED_E2E_PASS`다. 실제 BLE payload 72개를 Android 표시용 상태까지 검증했고 VSS Status/Fault CAN 50개는 Domain 저장까지 확인했다. VSS Status 모바일 전달·장시간 Monitoring·전체 ECU 단일 연속 E2E는 `BLOCKED`이며 실제 하드웨어는 `BOARD_NOT_TESTED`다.
- 변경 범위: 제품 코드, 공개 DTO/Wire, 생성 코드 및 Production 설정 변경 0건. 최초 보고서 작성 후 추가 연계 시험/adapter 10개를 `tests/sil_e2e/`에 추가했다. 이번 최종 정리에서는 신규 시험·빌드·제품 코드 변경 없이 문서·근거 파일을 보존하고, 재현 스크립트의 경로만 매개변수화했다(`REPRODUCTION_NOT_RUN`).

> 1~8절의 시험 수치와 실행 기록은 추가 E2E 이전 기준으로 보존한다. 9절은 이후 실제 실행한 추가 연계 시험이고, 10절은 신규 시험 없이 수행한 최종 문서/요구사항/원격 PR/보존 상태 검토다. 현재 판정은 위 요약과 9.7·10절을 적용한다. 과거 `NOT_RUN`/`BLOCKED` 기록을 현재 단계별 연계 미실행으로 읽지 않는다.


목차

1. [시험 목적 및 범위](#1-시험-목적-및-범위)
2. [최종 코드 기준](#2-최종-코드-기준)
3. [통합 시험 구조](#3-통합-시험-구조)
4. [기능별 시험 결과](#4-기능별-시험-결과)
5. [오류 및 미완료 기능](#5-오류-및-미완료-기능)
6. [시험 재현 방법](#6-시험-재현-방법)
7. [검증의 한계](#7-검증의-한계)
8. [기존 통합 시험 판정](#8-기존-통합-시험-판정)
9. [추가 E2E 통합 시험 결과](#9-추가-e2e-통합-시험-결과)
10. [최종 검토 및 프로젝트 종료](#10-최종-검토-및-프로젝트-종료)

## 1. 시험 목적 및 범위

팀원 이탈로 실제 ECU와 센서, CAN FD, UART, BLE, 스피커 및 액추에이터를 연결한 통합 시험을 수행하기 어려워, 확보된 CIS, Network, Domain, VSS, ESP32 및 Android 제품 코드를 기존 Host 시험과 Fixture로 실행했다. 목적은 새 기능이나 시뮬레이터를 개발하는 것이 아니라 다음을 확정하는 것이다.

- 현재 확보된 코드가 Host 경계에서 서로 호환되는지 확인한다.
- 환경, 후방 경고, 탑승자, Monitoring, One-shot 및 안전 차단 경로를 검증한다.
- 제품 코드가 없는 구간이나 실제 하드웨어 경계를 명시적으로 구분한다.
- 부분 시험을 전체 SIL E2E로 합산하지 않고, 실패와 미검증 범위를 남긴 상태로 개발을 종료한다.

시험은 제품 정책 변경, 기능 추가, 실제 Flash/Debug, 물리 송수신, Commit/Push/PR/Merge 없이 수행했다. 물리 드라이버 경계만 기존 Mock/Fixture를 사용했으며 인증 Evidence, ECU 완료 Result 또는 정상 Metadata를 새로 만들어 내지 않았다.

## 2. 최종 코드 기준

### 코드 기준선

| ECU/영역 | 실제 소스 기준 | 확인 기준 | 상태 |
|---|---|---|---|
| Domain Git | 현재 저장소 `src/`, `tests/host/` | `feature/c2-rx-result-binding`, `fcef617360e13e12248ffee613c232550ad97bcc` | Dirty worktree 보존 |
| Domain Production | `${env:DOMAIN_PROJECT_ROOT}` | 통합 `main.c`, Runtime, Application Entry, VSS Manager | 팀 추적 `src/` C/H 67개 일치. 외부 Production `main.c`는 별도이며 10.7절에 한계 기록 |
| Domain 보존본 | 로컬 Git object/branch | `d9c6704ce955da92ed8be39c5c0141de2f4c11d9`, `feature/domain-monitoring-integration` | 실제 최종 판정은 Production 및 원격 develop 파일 대조 기준 |
| Network Production bundle | Domain Production의 `network/` | Manifest에는 과거 `336fd91cef0610ba291e948bebf332def388b613` 기록 | 실제 105개 파일은 최신 팀 develop의 `firmware/DOMAIN/network/`와 일치 |
| Network 통합 시험본 | `${NETWORK_LEGACY_ROOT}` | `388269eee3683373701fec8578863ab1a8f3e8ff` 기반, 기존 Dirty 변경 포함 | Rear/Event 시험 및 실제 Production Domain을 연결 |
| CIS | 로컬 `team/feat/cis-rtd-network`의 `firmware/CIS`; 실행한 Network는 `${NETWORK_ROOT}` | 센서 코드 `74e2abdda3c0dcf8ac2fe6f7d1dfd4a693ccaf55` | 1~8절 당시 Network RTD Mock만 실행. 이후 9절에서 센서 driver 경계 이후의 실제 CIS 제품 로직 실행 |
| VSS | `${env:VSS_PROJECT_ROOT}` | `team/feat/vss-firmware`, `8fcf25cc6d1ac62020a316fbb84bba61e9ca52ad`에서 추출된 기존 시험본 | 실제 VSS 제품 Host suite 재실행 |
| ESP32 | `${env:ESP32_PROJECT_ROOT}` | `main`, `da982d6cc512302f74fc3bfae1a7724b284c7c53` | Host codec/gateway/adapter/runtime 시험 |
| Android | `${env:ANDROID_PROJECT_ROOT}` | `feat/mobile-monitoring-integration`, `5978ca704e4ef0b8a07eee5d80ab0587bae8eb28` | Debug unit test 재실행 |
| BCM | 별도 확정 제품 저장소 없음 | Domain/Network의 BCM 상태·Result 소비 경로만 확보 | BCM 자체 실행 `BLOCKED` |

### PR 및 병합 상태

시험 당시 팀 기준 `5359ed06a6ef5439b7f4110a3f28bd205a40e75d`(2026-11-26)을 보존한다. 이후 사용자가 제품 PR을 직접 처리했으며, 최종 원격 develop은 `0a9be66d02c3b05468a5df417c8b574e56b02ad6`(2026-11-30)이다. 병합 상태와 파일/Git blob만 확인했으며 최종 develop 전체에서 시험을 다시 실행하지 않았다.

| 항목 | 2026-11-30 확인 상태 | 근거 |
|---|---|---|
| [Domain PR #115](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/115) | develop 병합 완료, 2026-11-26 | merge `87be53c728ae7af216b4d966c37ccace2ce57a83` |
| [Android PR #118](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/118) | 사용자 병합 완료 → function-mobile, 2026-11-30 | merge `bafe15826238caad0ce2a0a512443e22b4e35b94`; #66을 통해 develop 반영 |
| [ESP32 PR #119](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/119) | 사용자 병합 완료 → develop, 2026-11-30 | merge `27aad582edf0159fced5981ec760cc009914f0bb` |
| [Network PR #121](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/121) | develop 병합 완료, 2026-11-26 | merge `a246fc08697b163fa74171ed7d00dd120f1b4055` |
| [Network 슬롯 시험 수정 PR #123](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/123) | develop 병합 완료, 2026-11-26 | merge `5359ed06a6ef5439b7f4110a3f28bd205a40e75d` |
| [Network 설계 문서 PR #68](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/68) | develop 병합 완료, 2026-11-26 | merge `94cdc5ce98c75f9157623240081f8a9d4fd0315f`; 문서 병합은 실행 시험 PASS 근거가 아님 |
| [Android 최종 PR #66](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/66) | 사용자 병합 완료 → develop, 2026-11-30 | merge `0a9be66d02c3b05468a5df417c8b574e56b02ad6` |
| [ESP32 기존 PR #83](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/83) / [#89](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/89) | 사용자 Close 완료, 미병합 | #119 대체 처리; 고유 하드웨어 시험 15개씩 보존 |

Network 슬롯 수정은 원격 `test_domain_pinned_owner.c`의 slot/storage 4→5, `vss` storage 및 map 5번째 필드 추가로 확인했다. PR #123에는 관련 CMake source 연결 수정도 포함된다. 로컬 보존 시험본의 `domain_c2_route_slots`도 1/1 통과했다. 구형 보존본의 initializer 오류를 최신 develop의 미수정 오류로 해석해서는 안 된다.

아래는 최초 시험 정리 당시의 원격 tree 대조 기록이다. 최종 병합 후 재확인 및 남은 소스 차이는 10.7절에 구분한다. Git blob SHA를 실제 파일 바이트 및 CRLF→LF 정규화 바이트와 대조했다.

- Production Domain `src/` C/H 67개, Production `network/` 105개가 최신 develop과 일치했다.
- ESP32 PR #119의 C/H/TXT 104개는 로컬 `da982d6` checkout과 일치했다.
- Android PR #118의 KT/KTS/XML 147개는 로컬 `5978ca7` checkout과 일치했다. 시험 당시 미병합 코드의 결과다. 현재 해당 소스는 병합됐지만 최종 develop 전체의 신규 통합 시험 결과를 뜻하지 않는다.
- 보존 Network 시험본은 최신 develop의 C/H 중 228개가 일치하고 5개가 달랐다. 4개는 시험 파일이며, 제품 파일 `net_domain_tx.c`의 차이는 주석/줄바꿈·함수 배치이고 `age16`의 포화 처리 로직은 동일했다. 이 보존본을 최신 develop 전체 checkout 시험으로 보고하지 않는다.
- Production bundle manifest의 `source_state: clean`은 과거 생성 당시 기록이다. 기록된 101개 중 87개는 LF 정규화 후 일치하고 14개는 후속 통합으로 달랐다. 현재 bundle을 과거 commit의 무변경 101개로 취급하지 않는다. 대신 위의 최신 develop 105개 대조 결과를 기준으로 삼았다.

### 빌드 및 기존 결과 재사용 근거

- 현재 Domain Git Host 10개와 기존 Publisher/Context/Dispatch harness는 C99 및 `-Wall -Wextra -Wpedantic -Werror`로 빌드했다. Network Rear/Event와 ESP32 interop은 기존 C11 빌드 설정을 유지했다. VSS는 기존 C99 runner 설정을 유지했다.
- Production Domain 소스를 직접 포함한 Publisher, Rear Warning, VSS Event 및 Monitoring Host E2E를 다시 실행했다.
- ESP32 `da982d6`와 Android `5978ca7`의 Host/Unit 시험을 현재 checkout에서 다시 실행했다.
- VSS `8fcf25c`의 제품 Host suite를 다시 실행했다.
- `${env:SIL_FIXTURE_ROOT}/legacy/system_integration/src/`의 선택되는 C/H 4개는 Production과 byte 단위로 같았다. 반면 `mobile_owner_integration`의 bridge와 `monitoring_finish`의 owner binding은 구버전이므로, 이들 PASS를 현재 구현의 PASS로 직접 승격하지 않았다.
- Context 8개는 같은 기존 fixture에 **Production bridge C/H를 직접 연결**하여 `${env:SIL_BUILD_ROOT}/final_sil_context_current.exe`로 추가 재빌드·재실행했고 8/8 통과했다. Monitoring core interop 1/1도 Production bridge와 Production Network owner binding을 직접 사용한다. 구버전 dispatch 7/7은 보조 회귀 결과로만 남긴다.
- Production S32DS 로그 `s32ds_debug_flash_5M1_clean_build.log`에는 2026-11-06 `Finished building target: S32K344_Domain.elf`와 size 결과가 존재한다. 그러나 이번 문서 작업 시 새 ARM 빌드는 수행하지 않았으므로 현재 변경분의 ARM 판정은 `BUILD_NOT_RUN`이다. 더 오래된 `s32ds_debug_flash_clean_build.log`는 S32DS managed-build manifest 오류가 있어 PASS 근거로 사용하지 않았다.

### 과거 Target 빌드 이력과 현재 판정

| 근거 | 확인된 과거 결과 | 현재 코드/추가 E2E에 적용하는 한계 |
|---|---|---|
| Domain Production `s32ds_debug_flash_5M1_clean_build.log`, 2026-11-06 | ELF/size 생성 완료, text=184304/data=4/bss=69848 | 과거 빌드 산출 근거. 11월 말 Runtime/추가 시험 adapter를 같은 ARM 이미지로 다시 빌드한 결과는 아님 |
| ESP32 `build-p6b8d-idf/log/idf_py_stdout_output_34484`, 2026-11-18 | ESP32 ELF/BIN 생성 및 size 검사, BIN `0x86eb0`, partition `0x100000` | 과거 P6-B8D 구성. 현재 `da982d6` Monitoring 소스 전체 포함을 이 로그만으로 입증하지 않음 |
| ESP32 `build_p6b10_diag/log/idf_py_stdout_output_12476`, 2026-11-19 | ESP32 ELF/BIN 생성 및 size 검사, BIN `0x86170`, partition `0x100000` | 과거 diagnostic 구성. Production/Monitoring 동작 PASS로 확대하지 않음 |
| [ESP32 PR #119의 재사용 검증 기록](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/119) | ESP-IDF v5.5.5 Monitoring Build PASS 재사용, 앱 크기 `0x89400`, 원본 대비 108파일 일치가 본문에 보고됨 | PR 작성 시점의 보고된 이력. 이번 문서 검토에서 해당 Monitoring 빌드 원본 로그/전체 source 포함을 새로 검증한 것은 아님 |

최종 Host 시험·추가 E2E 및 이번 문서 검토에서 신규 ARM/ESP-IDF build는 실행하지 않았다(`BUILD_NOT_RUN`). 위 과거 산출 이력은 실제 Flash/보드 실행 근거가 아니다.

## 3. 통합 시험 구조

1~8절의 최초 검증은 기존 C Host 통합과 Kotlin 단위 시험이다. 이 시점에는 C 생성 BLE bytes→Android, Domain 생성 VSS frame→VSS 실제 소비를 연결하지 않았다. 이 두 공백은 이후 9절에서 실제 artifact 전달로 부분 해소했으며, 전체 ECU 단일 연속 실행 공백은 남아 있다. 후속 제품의 독립 시험 결과를 연결 E2E로 합산하지 않는다.

| 경로 | 실제 실행한 제품 코드 | Mock/Fixture 경계 | 구분 |
|---|---|---|---|
| 환경/탑승자/상태 | 가상 CAN 입력 → Production Network admission/C2 → Production Domain Runtime/Publisher → Network UART encoder → ESP32 UART codec/gateway/BLE mapper | CIS 센서·Vision 입력, 가상 CAN/UART, BLE 무선 | `HOST_INTEGRATION_PASS` |
| Android 소비 | Android decoder → repository/store → display projection 관련 unit 경로 | BLE 수신 transport와 실제 UI | `UNIT_TEST_PASS` |
| 후방 경고 | CAN `0x0A0` bytes → Network decoder → Production Domain VSS 판단 → Network VSS Warning `0x0C0` encoder | 후방 센서와 CAN 물리 계층 | `HOST_INTEGRATION_PASS` |
| VSS 소비 | 실제 VSS receive/policy/arbitration/audio-request 제품 코드 → Mock HAL/audio | 물리 CAN과 스피커 | `MOCK_VERIFIED` |
| Monitoring | ESP32 gateway adapter/runtime → UART transport → Production Network/Domain admission/provider/publisher | Android APP_STATE 입력, UART 물리 계층 | `HOST_INTEGRATION_PASS` |
| One-shot | BCM Result fixture → Production Domain event logic → Network VSS_EVENT `0x160`; VSS 제품 one-shot/policy suite | BCM ECU, CAN, 물리 음향 | `HOST_INTEGRATION_PASS`/`MOCK_VERIFIED` |

1~8절 당시에는 Mock 센서 → 실제 CIS 센서/vision 제품 처리 → Network → Domain → ESP32 → Android의 전 구간을 연결하지 않았다. 이후 9절에서 명시된 독립 case의 artifact 연결을 실행했지만, 전체 ECU 단일 연속 실행은 여전히 완료하지 않았으므로 이를 `SIL_E2E_PASS`로 승격하지 않는다.

## 4. 기능별 시험 결과

아래 표는 최초 Host/회귀 시험의 시작·종료점에 대한 판정이다. 당시의 전체 연결 `BLOCKED`를 후속 독립 case의 실패로 해석하지 않으며, 추가 artifact 연계 후의 현재 판정은 9절과 10.1을 함께 적용한다.

| 시험 ID | 기능 | 실제 실행 코드 | Mock 범위 | 검증 시작/종료점 | 기대 결과 | 실제 결과 | 판정 |
|---|---|---|---|---|---|---|---|
| SIL-01 | 온도/습도/조도 전달 | Production Domain environment manager/runtime/publisher, Production Network UART, ESP32 codec/BLE mapper | CIS 센서와 CAN/UART/BLE transport | 논리 CAN message → BLE payload candidate | commit된 유효 snapshot만 게시, timeout 시 stale 승격 금지 | `environment`, `environment_timeout`, environment manager 통과; Android 전체 unit 404/404 통과 | `HOST_INTEGRATION_PASS`; 전체 CIS→UI `BLOCKED` |
| SIL-02 | 후방 정상/CAUTION/EMERGENCY/해제 | Network CAN admission, Production Domain VSS warning manager, Network `0x0C0` encoder | 거리 센서, CAN, audio HAL | 실제 CAN `0x0A0` bytes → VSS warning frame | 100/400 mm EMERGENCY, 401/700 CAUTION, 701/1000 CLEAR 및 invalid/stale fail-closed | Rear E2E 5/5, warning manager 1/1, VSS 전체 132,998 checks 통과 | `HOST_INTEGRATION_PASS`, audio `MOCK_VERIFIED` |
| SIL-03 | 탑승자 유무/인원/`0x35` | Domain occupant runtime/publisher, Network UART, ESP32 mapper; Android decoder/store/projector 관련 코드 | CIS vision과 transport | 논리 CAN → ESP32 BLE payload; 별도 Android fixture → state/display model | enable/valid 조건에서만 게시, timeout/disabled 차단 | `occupant`, `occupant_timeout`, `occupant_disabled`, occupant manager 통과; Android 404/404 통과 | `HOST_INTEGRATION_PASS`; CIS vision·전 값 조합의 전체 연계 `BLOCKED` |
| SIL-04 | APP_STATE/M_CONTEXT Monitoring | ESP32 context owner/adapter/runtime, UART codec, Production Network/Domain admission/provider/publisher | APP_STATE/P6 fixture와 UART/BLE driver | ESP32 context → Domain publisher → ESP32 parser/BLE Notify mock | source/session/TTL을 보존하고 만료·변경 시 차단 | Production Monitoring interop 1/1, 현재 Production owner/admission 8/8 통과; 구버전 dispatch/query 7/7은 보조 결과 | `HOST_INTEGRATION_PASS` |
| SIL-05 | 공급 중단, TTL, invalid/stale, link/session 변경 | Domain managers/runtime, Network/UART codec, ESP32 context owner | 시간·link/session fixture | 각 입력 경계 → 게시/차단 결과 | 과거 data 정상 승격 금지, fail-closed | `no_commit`, `queued_revoke`, `environment_timeout`, `missing_session`, `session_change`, `uart_link_down`, `uart_epoch` 및 rollover/expiry 시험 통과 | `HOST_INTEGRATION_PASS` |
| SIL-06 | VSS One-shot/Event | Production Domain event manager, Network `0x160` encoder, VSS 제품 policy/playback/audio request | BCM result와 audio HAL | BCM result fixture → event frame; VSS input → mock audio request | door/event one-shot, retry/expiry/rollover 처리 | VSS Event E2E 5/5; VSS suite 45 groups, 132,998 checks 통과 | `HOST_INTEGRATION_PASS`/`MOCK_VERIFIED` |
| SIL-07 | Read-only 차량 제어 안전 | Domain request coordinator/interface, ESP32 request admission/context | 모바일 요청 fixture | 요청/context → local admission result | SessionReady=false와 불충분 evidence에서 물리 제어 금지 | Domain coordinator/interface와 ESP32 admission 시험 통과; Production gate false 확인 | 차단 경로 `HOST_INTEGRATION_PASS`; 실제 제어 `BLOCKED` |
| 추가 | Domain portable regression | 현재 Git Domain application/interface/board 및 Production과 같은 manager 소스 | Network/board fake | API 입력 → local state/result | 회귀 없음 | 현재 Git CTest 10/10; 기존 suite의 environment/occupant/warning/event manager 4/4 통과 | `UNIT_TEST_PASS` |
| 추가 | 상태 전달 regression | 기존 Publisher harness의 Production Domain/Network/ESP32 codec | CAN/UART/BLE 물리 경계 | 논리 CAN → BLE payload candidate 및 부정/단절 case | 기존 commit·freshness·차단 계약 유지 | 기본 7개 + 추가 9개 = **16/16 통과** | `HOST_INTEGRATION_PASS` |
| 추가 | Network CIS RTD Mock | CIS node Network/RTD integration | 센서·RTD mock | RTD fixture → CIS node frame/status | 정상/오류 경로 계약 유지 | 합계 36/36 통과 | `MOCK_VERIFIED` |
| 추가 | ESP32 gateway/interop | `da982d6` gateway, adapter, codec, mapper/runtime | UART/BLE driver | frame/context → mapper/runtime 결과 | wire 및 source metadata 유지 | gateway 2/2, adapter 6/6, state interop 1/1, monitoring core 1/1 통과 | `HOST_INTEGRATION_PASS` |
| 추가 | Android 앱 로직 | `5978ca7` Debug unit suite | Android runtime/UI와 BLE transport | payload/repository 입력 → model/store/projector | decoding/state projection 회귀 없음 | 32 XML files, 404 tests, 0 failure/error/skip | `UNIT_TEST_PASS` |

후방 거리 경계는 시험에 실제 포함된 제품 정책을 사용했다. `DOMAIN_IF_OK`는 local handoff 성공일 뿐 물리 송신, ECU 수락 또는 차량 동작 완료로 해석하지 않았다. Publisher fixture의 환경 입력은 23.50°C/55.00%/300 lux, 탑승자 정상 입력은 presence=1/count=1이다. 이 fixture는 정상 Frame type/length와 stale·차단 조건을 확인하며, 모든 물리 값 조합의 전 구간 검증은 아니다. Android의 `VehicleRepositoryImplTest`는 `CIS QUALITY_REASON은 STALE NO_DATA INVALID를 구분한다`에서 환경 및 occupant 품질의 store 반영을 검사한다. 404개 전체에는 DEMO/표시 규칙 시험도 포함되므로 404개를 실제 ECU 통합 case 수로 취급하지 않는다.

기존 Monitoring 운영값은 소스와 fixture에서 확인했으며 변경하지 않았다.

| 운영값 | 코드 근거 |
|---|---|
| APP_STATE 500ms / Android tick 100ms | Android `data/VdcsConfig.kt`, `SessionOrchestrator.kt`, `VehicleRepositoryImplTest.kt` |
| ESP32 Source 재관측 / M_CONTEXT 200ms | `ble_gatt_server.h`, `gateway_adapter.h`, `main/app_main.c` |
| Connection/Registration 600ms / App State 1000ms / Domain Context 750ms | `gateway_adapter.h`, Production `domain_network_admission_bridge_private.h` |
| Proximity UNKNOWN/NO_DATA 허용 / SessionReady=false / 제어 비활성 | `test_monitoring_runtime.c`의 UNKNOWN sentinel, `s_status[3]==0`, production binding/routing flag 0 assertions 및 Domain coordinator disabled 검사 |

## 5. 오류 및 미완료 기능

실행 범위에서 확인된 제품 기능 실패(`FAIL`)는 없다. 아래 항목은 시험 인프라 문제 또는 확보하지 못한 의존성 때문에 전체 E2E 판정을 제한한다.

| 기능 | 오류 또는 미완료 원인 | 영향 | 수정 여부 | 최종 상태 |
|---|---|---|---|---|
| 팀 통합 상태 | 시험 당시 #118/#119는 OPEN이었음 | 당시 Android/ESP32는 develop 미반영 | 이후 사용자 #118/#119/#66 병합 및 #83/#89 Close 확인 | 대상 PR 제품 코드 반영 완료. 기존 시험 근거/차이는 10.7절; 새 통합 시험 PASS로 승격하지 않음 |
| 최초 CIS→Android 연계 공백 | 1~8절 당시 시작점이 logical CAN/fixture이고 실제 생성 bytes의 Android 소비가 없었음 | 최초 시험은 전체 연결 증거가 아님 | 이후 9절의 최소 adapter로 실제 CIS 로직/bytes 전달 실행 | 독립 case는 `STAGED_E2E_PASS`로 갱신; 단일 연속 경로는 `BLOCKED` |
| BCM 자체 제품 실행 | 별도 확정 BCM 제품 소스/Host 환경 없음 | BCM 내부 판단과 실제 Result 생성 미검증 | 가짜 Result 생성 안 함 | `BLOCKED` |
| 실제 제어 성공 | SessionReady 및 hardware/control gate가 의도적으로 false이고 인증/완료 evidence 없음 | 액추에이터 성공 경로 미실행 | 정책 완화 안 함 | `BLOCKED`(의도된 안전 상태) |
| Welcome/Goodbye 등 Provider 미확정 One-shot | 실제 provider와 승인 계약이 없음 | 해당 이벤트의 실제 생성 E2E 미검증 | 기능 추가 안 함 | `DEFERRED` |
| Domain 구형 전체 Host build | 일부 긴 target 경로가 Windows path limit에 걸림 | 전체 구형 suite 일괄 실행 불가 | 관련 최소 target과 현재 Domain 10개를 별도 실행 | 인프라 제한, 핵심 target PASS |
| Network 구형 전체 suite | 보존본 `test_domain_pinned_owner.c`의 `main()`이 slot/map 4개라 신규 `vssStatus` initializer가 누락되어 `-Werror` | 보존본의 전체 빌드 중단; 최신 develop은 PR #123으로 slot/map 5개 및 source 연결 수정됨 | 보존본 미수정, Rear/Event/C2 최소 target 실행 | 보존 시험본 호환성 문제; 최신 원격 수정 반영 확인 |
| 구버전 보존 bridge/dispatch | 기존 script가 Production과 다른 bridge/owner-binding을 우선 선택함 | 구버전 PASS만으로 현재 source의 안전성을 입증할 수 없음 | Production bridge로 Context 8개 재실행, Production interop 1개 직접 실행; 구버전 7개는 보조로 한정 | 검증 근거 정정 완료 |
| Production Network manifest | 과거 생성 manifest의 101개와 후속 통합 파일이 다름 | 과거 commit의 clean bundle이라고 재현하면 실제 소스와 불일치 | 재생성·덮어쓰기 없이 최신 develop 105개 blob 일치를 검증 | 메타데이터 한계 기록, 실제 시험 source 기준 확정 |
| C→Android 및 Domain→VSS artifact 연계 | 1~8절 당시에는 독립 suite 사이에 bytes를 전달하지 않음 | 최초 결과만으로 연결 E2E라고 할 수 없음 | 9절에서 실제 생성 artifact를 소비하는 최소 adapter 추가 | 당시 `NOT_RUN`; 현재 명시된 구간은 `STAGED_E2E_PASS` |
| ESP32 monitoring CTest 집합 | `add_subdirectory(... EXCLUDE_FROM_ALL)`로 fixture 실행 파일 6개가 등록만 되고 기본 build에는 미생성 | 전체 CTest에서 6개 `NOT_RUN` 표시 | 동일 6개는 adapter suite에서 6/6, core target은 별도 1/1 실행 | 인프라 구성 문제, 관련 실행 PASS |
| S32DS/ESP-IDF build | 이번 시험에서 제품 소스를 변경하지 않았고 실제 toolchain build를 새로 수행하지 않음 | 현재 checkout의 target 포함 여부를 새로 입증하지 않음 | 2절의 과거 Target build 이력과 현재 미실행을 구분 | `BUILD_NOT_RUN` |

## 6. 시험 재현 방법

재현 경로는 환경변수로 지정한다. 자세한 소스 복구·snapshot 적용 순서는 `tests/sil_e2e/README.md`와 `fixtures/dependency_index.json`을 따른다. 원래 실행한 개인 경로/명령과 시험 스크립트 10개는 로컬 `_build/final_sil_local_originals_20261130/`에 그대로 남겼고 Git 업로드에서 제외했다.

**REPRODUCTION_NOT_RUN:** 아래는 기존 실행 명령을 경로 변수로 치환한 기록이다. 매개변수화된 스크립트·신규 팀 경로·복구된 cold build 환경은 이번에 실행하지 않았다. 기존 CMake cache를 복사해서 다른 경로의 PASS 근거로 사용하지 않는다. SDK/Gradle offline cache, toolchain 및 미복구 의존성은 README에 명시한다.

```powershell
# 팀원이 준비한 실제 경로를 각 변수에 지정한다. 자동 재구축/시험 실행은 하지 않는다.
# TEAM_REPO_ROOT, DOMAIN_PROJECT_ROOT, NETWORK_ROOT, NETWORK_LEGACY_ROOT,
# CIS_PROJECT_ROOT, VSS_PROJECT_ROOT, ESP32_PROJECT_ROOT, ANDROID_PROJECT_ROOT,
# SIL_BUILD_ROOT, CMAKE_PATH, GCC_PATH, MAKE_PATH
$env:SIL_FIXTURE_ROOT = Join-Path (Get-Location) 'tests/sil_e2e/fixtures'
```


기준 시작 경로는 본 Git 저장소 루트다. 이번 환경의 CMake는 PATH에 없으므로 실제 실행 파일 경로를 사용한다. 아래는 실제 사용한 기존 script/target과 동등한 재실행 명령이다. `--no-tests=error`는 이름 오타로 0개가 선택된 경우를 PASS로 해석하지 않도록 한다. 서로 다른 CMake build tree를 재사용하거나 source branch를 바꾸지 않는다.

```powershell
$cmake = $env:CMAKE_PATH
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
$prod = $env:DOMAIN_PROJECT_ROOT
```

### Domain regression 및 단계별 통합

```powershell
& $cmake --build ${env:SIL_BUILD_ROOT}/domain-regression --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}/domain-regression --output-on-failure --no-tests=error

& $cmake --build ${env:SIL_BUILD_ROOT}\final_sil_domain29a --target test_cis_environment_manager test_cis_occupant_manager test_vss_warning_manager test_vss_event_manager --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}\final_sil_domain29a -R '^(cis_(environment|occupant)|vss_(warning|event))_manager$' --output-on-failure --no-tests=error

powershell -ExecutionPolicy Bypass -File ${env:SIL_FIXTURE_ROOT}\legacy\system_integration\test_publishers.ps1
powershell -ExecutionPolicy Bypass -File ${env:SIL_FIXTURE_ROOT}\legacy\mobile_owner_integration\test_host.ps1
powershell -ExecutionPolicy Bypass -File ${env:SIL_FIXTURE_ROOT}\legacy\monitoring_finish\test_host.ps1
```

Publisher harness의 기본 7개 case 외에 다음 9개를 실행했다(총 16개).

```powershell
foreach ($case in @('environment_timeout','missing_session','session_change',
    'uart_link_down','uart_epoch','door','status','cis_status','vss_status')) {
    & ${env:SIL_FIXTURE_ROOT}\legacy\system_integration\test_mobile_state_commit.exe $case
    if ($LASTEXITCODE -ne 0) { throw "publisher failed: $case" }
}
```

`mobile_owner_integration/test_host.ps1`은 구버전 bridge를 사용한다. 현재 Production bridge에 대한 8개 결과는 아래와 같이 같은 기존 test source/fixture에 Production C/H만 연결하여 얻었다. 새 제품 로직이나 새 test case를 작성하지 않았다.

```powershell
$stage = Join-Path $env:SIL_FIXTURE_ROOT 'legacy/mobile_owner_integration'
$fixture = Join-Path $env:SIL_FIXTURE_ROOT 'DOMAIN/tests/host'
$esp = $env:ESP32_PROJECT_ROOT
$sources = @("$stage\test_mobile_context_owner.c",
    "$prod\src\application\domain_network_admission_bridge_private.c",
    "$prod\src\application\domain_request_coordinator.c",
    "$prod\src\application\request_manager.c",
    "$prod\src\application\command_manager.c",
    "$prod\src\application\result_manager.c",
    "$prod\src\interface\domain_interface_core.c")
$sources += @(Get-ChildItem "$prod\network\src\l0*" -Recurse -Filter *.c |
    Where-Object Name -NE 'net_domain_owner_binding.c' | ForEach-Object FullName)
$sources += @("$esp\components\uart\uart_m_codec.c",
    "$esp\components\uart\uart_m_frame.c", "$esp\components\uart\uart_m_crc16.c")
$includes = @("-I$prod\src\application", "-I$prod\src\interface",
    "-I$prod\network\include", "-I$fixture", "-I$esp\components\uart\include")
foreach ($dir in @(Get-ChildItem "$prod\network\src\l0*" -Recurse -Filter *.h |
    ForEach-Object DirectoryName | Sort-Object -Unique)) { $includes += "-I$dir" }
& $env:GCC_PATH -std=c99 -Wall -Wextra -Wpedantic -Werror `
    -DNETWORK_UPPER_NODE_PROFILE=5 @includes @sources -o ${env:SIL_BUILD_ROOT}\final_sil_context_current.exe
if ($LASTEXITCODE -ne 0) { throw 'current bridge build failed' }
foreach ($case in @('copy','p6_absent','valid_copy','context_mismatch','context_change',
    'lifecycle_invalidation','timestamp_expiry','capacity_replay_rollover')) {
    & ${env:SIL_BUILD_ROOT}\final_sil_context_current.exe $case
    if ($LASTEXITCODE -ne 0) { throw "current bridge failed: $case" }
}
```

Network 보존 build tree에서는 Rear 5개, Event 5개, C2 slot 1개를 실행했다. CIS는 `_`가 아닌 `cis_node.` prefix다.

```powershell
& $cmake --build ${env:SIL_BUILD_ROOT}\final_sil_n29_1130 --target test_domain_rear_warning_e2e test_domain_vss_event_e2e test_domain_c2 --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}\final_sil_n29_1130 -R 'domain_c2_actual_rear_warning_|domain_c2_actual_vss_event_|domain_c2_route_slots' --output-on-failure --no-tests=error

& $cmake --build ${env:SIL_BUILD_ROOT}\final_sil_cis_net_1130 --target test_cis_node_e2e test_cis_node_entry --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}\final_sil_cis_net_1130 -R '^cis_node\.' --output-on-failure --no-tests=error
```

### VSS

기존에 최소 추출된 VSS 제품 소스에서 기존 runner를 실행했다. 별도 worktree나 프로젝트 복사를 새로 만들지 않았다.

```powershell
Push-Location ${env:VSS_PROJECT_ROOT}
python tools\host_test.py --cc ${env:GCC_PATH} --build-dir ${env:SIL_BUILD_ROOT}\final_sil_vss_build_1130 --report ${env:SIL_BUILD_ROOT}\final_sil_vss_host_report_sol61_1130.txt
Pop-Location
```

재검증 로그: `${env:SIL_BUILD_ROOT}\final_sil_vss_host_report_sol61_1130.txt`. 이전 로그는 `${env:SIL_BUILD_ROOT}\final_sil_vss_host_report_1130.txt`이다.

결과: 45 groups, 132,998 checks passed, 0 failed. Base와 UBSAN trap 설정을 포함하며, checks는 runner가 집계한 assertion/build/config/tool 검사 수다.

### ESP32

`${env:ESP32_PROJECT_ROOT}`의 기존 CMake Host test를 사용했다.

```powershell
foreach ($name in @('gateway','adapter','state','monitor')) {
    $build = "${env:SIL_BUILD_ROOT}\final_sil_esp_${name}_1130"
    & $cmake --build $build --parallel 4
    if ($LASTEXITCODE -ne 0) { throw "ESP32 build failed: $name" }
    if ($name -eq 'monitor') {
        & $ctest --test-dir $build -R '^monitoring_runtime_interop$' --output-on-failure --no-tests=error
    } else {
        & $ctest --test-dir $build --output-on-failure --no-tests=error
    }
    if ($LASTEXITCODE -ne 0) { throw "ESP32 test failed: $name" }
}
```

결과는 gateway 2/2, adapter 6/6, state 1/1, monitor core 1/1이다. Monitoring의 adapter fixture 6개는 standalone adapter build에서 확인했다. `final_sil_esp_monitor_1130`의 `DOMAIN_PROJECT`는 위 Production, `DOMAIN_FIXTURE_DIR`는 `${env:SIL_FIXTURE_ROOT}/DOMAIN/tests/host`이다.

Core의 실제 출력은 다음과 같다.

```text
PASS: single-process P6 fixture -> real UART Queue/AGE/Codec -> Domain Provider/CIS Environment+Rear Publisher -> Network -> ESP32 Parser/Gateway -> BLE Notify mock; no vehicle TX
```

### Android

```powershell
Push-Location ${env:ANDROID_PROJECT_ROOT}
.\gradlew.bat testDebugUnitTest --offline --no-daemon --console=plain --rerun-tasks
Pop-Location
```

결과: `BUILD SUCCESSFUL`, 22 tasks executed, JUnit XML 합계 404 tests/0 failures/0 errors/0 skipped.

### S32DS 로그와 안전 게이트 확인

```powershell
Select-String -Path "$prod\s32ds_debug_flash_5M1_clean_build.log" -Pattern 'Finished building target:'
rg -n 'false|FALSE|DISABLED' "$prod\src\main.c" "$prod\src\application" "$prod\src\board"
```

Production `main.c`에서 확인한 기본값은 `g_domainLocalNetworkHardwareReady=false`, `g_domainLocalUartDiagnosticApproved=false`, `permissionCoordinatorEnabled=false`, `cisOccupantEnabled=false`이다. CAN0 control availability도 false로 시작하며, 물리 STB 전환을 검증하지 않았다.

### 원격 상태와 로그

```powershell
foreach ($number in @(115,118,119,121,123)) {
    gh api "repos/vehicle-domain-control-system/integrated-vehicle-control/pulls/$number" --jq '{number,state,merged,merged_at,merge_commit_sha,base:.base.ref,head:.head.sha}'
}
gh api repos/vehicle-domain-control-system/integrated-vehicle-control/commits/develop --jq '{sha,date:.commit.committer.date}'
gh api repos/vehicle-domain-control-system/integrated-vehicle-control/pulls/123/files --jq '.[] | {filename,patch}'
```

각 CMake build 경로의 `Testing/Temporary/LastTest.log`가 마지막 CTest 출력이다. `LastTestsFailed.log`가 남아 있더라도 이전 미생성 target 기록일 수 있으므로 현재 `LastTest.log` 및 이번 선택 target 결과와 함께 판단한다. Android XML은 `mobile/app/build/test-results/testDebugUnitTest/TEST-*.xml`(로컬 앱 루트에서는 `app/build/...`)이고 HTML은 `app/build/reports/tests/testDebugUnitTest/index.html`이다. Publisher/Context/Dispatch의 case별 stdout은 이 작업 실행 기록에 남아 있다.

일부 `${env:SIL_BUILD_ROOT}` 빌드 tree와 Android build/cache는 sandbox 밖 쓰기가 필요해 승인된 재실행으로 수행했다. ESP32의 첫 빌드가 권한 오류로 중단된 뒤 같은 명령을 승인 범위에서 실행하여 통과했다. CIS 최초 선택식 `cis_node_`는 0개를 선택했으므로 결과에서 제외하고, 실제 등록 이름 `^cis_node\.`로 다시 실행하여 36/36을 확인했다.


Host fixture는 검증 대상 provider/Publisher를 시험용 설정으로 활성화하고 가상 시간·driver 경계를 사용한다. 이는 Production 기본값 `cisOccupantEnabled=false`, `permissionCoordinatorEnabled=false`, Hardware Gate=false, UART diagnostic approval=false, ESP32 production binding/routing=0, SessionReady=false를 활성화한 결과가 아니다. 실제 CAN0 STB HIGH 안전 구성·차량 제어/Auto Unlock 비활성은 유지한다.

## 7. 검증의 한계

다음은 모두 `BOARD_NOT_TESTED`이다.

- 실제 CAN FD bus, transceiver, arbitration, error recovery 및 CAN0 STB 전기 상태
- 실제 UART 전압, baud/timing, framing 오류 및 장시간 물리 링크
- 실제 BLE advertising/connection/GATT 전송과 RF 환경
- 레벨 시프터, 5V/3.3V 등 전압 정합성, 접지·배선·전기적 타이밍
- S32K344, CIS, VSS, BCM 및 ESP32 보드의 MCU 실시간 성능, 실제 RTOS 스케줄링, 메모리 및 watchdog
- 실제 CIS DHT22/VEML7700/거리 센서 측정 및 정확도
- 실제 Raspberry Pi 카메라/Vision 인식·추론 성능
- 실제 스피커 음량/파형/중재 결과 및 음향 출력
- 도어, 조명, 잠금 등 실제 액추에이터 구동과 ECU 수락/완료
- Android 단말의 BLE transport, lifecycle 실기 동작 및 실제 UI 표시
- 실제 Flash/Debug 및 다중 ECU 동시 운전

Host의 mock audio request는 실제 재생 성공이 아니며, codec/mapper 결과는 물리 BLE 송신 성공이 아니다. 기존 S32DS ELF 로그도 이번 시험의 보드 실행 증거가 아니다.

## 8. 기존 통합 시험 판정

| 구분 | 최종 판정 |
|---|---|
| 구현 완료 | Domain Runtime/State/Request/Result, Network CAN/UART 계약, ESP32 gateway/context, Android decoder/store/projector, VSS receive/policy/audio-request 등 확보된 코드 범위 |
| SIL/Host 통합 검증 완료 | 1~8절의 부분 통합 및 회귀 수치는 유지. 이후 9절에서 CIS→Domain→VSS, 초기 Context 전제의 CIS→Android 독립 case를 `STAGED_E2E_PASS`로 확인 |
| 부분 검증 | Android 404개 unit과 추가 payload 72개 소비, CIS RTD Mock 36개와 실제 로직 실행. VSS는 mock audio 경계, BCM은 Domain/Network 소비 경로만 검증 |
| 시험 실패 | 실행한 제품 코드 범위에서 기능 `FAIL` 없음 |
| 보류/미지원 | 전체 ECU 단일 연속 E2E, Alive Provider/Status SOURCE_AGE TTL 미설정, VSS Status 모바일 전달, BCM 자체 로직, Provider 미확정 Welcome/Goodbye류, 실제 차량 제어 성공 |
| 실제 하드웨어 | 전 항목 `BOARD_NOT_TESTED`; ARM/ESP-IDF 신규 build `BUILD_NOT_RUN` |

최종 소프트웨어 개발 판정은 **현재 확보된 제품 코드 범위의 PC SIL/Host 통합 검증 완료 및 개발 종료**이다. 단, 이것은 모든 SR/SysRS 충족, 전체 차량 E2E PASS 또는 양산/차량 적합성 승인을 의미하지 않는다. 남은 항목은 본 보고서의 `BLOCKED`, `DEFERRED`, `BUILD_NOT_RUN`, `BOARD_NOT_TESTED` 상태로 동결하며, 이 종료 작업에서 추가 기능이나 반복 Phase를 생성하지 않는다.

## 9. 추가 E2E 통합 시험 결과

추가 실행일: 2026-11-30 (KST). 기존 404개 Android unit 및 기존 Domain/Network/VSS suite를 반복 실행하지 않고, 세 데이터 흐름의 연결에 필요한 Host adapter와 Android payload 소비 시험만 추가했다. 최초 Android 404개/32개 XML은 `_build/additional_e2e/prior_android_results/`에 별도 보존했다.

### 9.1 판정과 실제 연결 범위

| 시험 ID | 입력 | 실제 실행한 ECU | 실제 Frame/Payload | Mock 경계 | 기대 결과 | 실제 결과 | 판정 |
|---|---|---|---|---|---|---|---|
| E2E-01 | HC-SR04 echo 폭, no echo, 센서/통신 중단과 복구 | CIS App/측정·품질 처리/Network → Production Domain → Network → VSS Network/Main/Flow/Input/Playback/Audio/Health | CIS CAN `0x0A0`를 포함한 실제 송신 Frame → Domain `0x0C0` 178개 → 동일 bytes를 VSS가 수신 | 센서 driver, RTD/CAN 전기 계층, clock/scheduler, VSS HAL/audio | 위험 판단과 전이, CLEAR/NO_OBJECT, invalid 차단, 유효 입력 복구, 입력 상실 후 제한된 출력 종료 | 실제 VSS 소비 및 시나리오 관찰 mask `1023/1023`, CAUTION 재생 관찰 63회, EMERGENCY 11회, adoption 5회, 마지막 idle 확인 | **`STAGED_E2E_PASS`** — 아래 명시된 가상 경계/시간 매핑 기준 |
| E2E-02 | 같은 CIS 실행이 생성한 환경/후방/탑승자 CAN을 case별로 선택 | CIS App/Network → Production Domain Runtime/Commit/Publisher/Network UART → ESP32 실제 Parser/Adapter/Gateway/BLE Payload → Android Decoder/Mapper/StateStore/DisplayProjector | ESP32 생성 BLE **72개**를 파일 그대로 Android가 소비: 환경 `0x34` 12개, 탑승자 `0x35` 12개, 후방 `0x36` 48개 | 센서/Vision 원입력, RTD/CAN/UART/BLE driver, clock/RTOS, 기존 P6/초기 연결 fixture | 정상 값·품질·단위와 인원, NO_OBJECT/INVALID, 원본 AGE 기반 STALE, 최초 no data 및 복구 데이터 확인 | 독립된 11개 case와 추가 Android JUnit 1/1 통과. 각 case는 기존 초기 Context의 유효 구간에서 실행 | **`STAGED_E2E_PASS`(case별 제한된 Context 구간)**. 장시간 연속 Monitoring 및 동일 세션 재연결 전체 경로는 **`BLOCKED`** |
| E2E-03 | VSS Main/Flow/Health가 실제 생성한 정상·재생·음향 출력 Fault 상태 | 실제 VSS → Network `0x340` → Production Domain Decoder/StateBinding/VehicleStateManager | 실제 CAN 50개 전부 수신·저장. UART `0x3A`/BLE는 0개 | VSS HAL/audio 출력 오류, RTD/CAN/clock | 원 상태·가용성·Fault·sequence/AGE 저장, 계약 미설정 시 fail-closed | READY/FULL 31개, PLAYING/FULL 13개, FAULT/UNAVAILABLE 6개 저장. QueryGet 50/50 차단 | Domain 저장까지 **`HOST_INTEGRATION_PASS`**, 이후 Android까지는 **`BLOCKED`** |

여기서 `STAGED_E2E_PASS`는 독립 suite의 같은 값 비교가 아니다. 앞 실행이 생성한 Frame/Payload 파일을 다음 실행이 직접 읽는다. Frame bytes, BOOT/TX/원 관측 sequence, AGE는 전달 과정에서 재작성하지 않는다. C CAN/UART/BLE를 Kotlin에서 재생성하거나 Android DemoTransport를 사용하지 않았다.

E2E-02의 11개 case는 각각 Domain/ESP32 Host 인스턴스를 새로 시작한다. 동일 세션이 수 초 동안 유지되거나 통신 단절 후 같은 세션으로 재인가되는 시험으로 해석해서는 안 된다. source CIS 실행은 하나이며 그 결과의 각 구간을 분리 소비한 것이다.

### 9.2 실제 제품 소스와 함수

| 단계 | 소스 경로/기준 | 실행 함수 및 주요 모듈 |
|---|---|---|
| CIS 제품 | 로컬 Git `origin/feat/cis-rtd-network` = `74e2abdda3c0dcf8ac2fe6f7d1dfd4a693ccaf55`; `firmware/CIS/src`만 `_build/additional_e2e/cis/` 아래 최소 추출 | `cis_app_init/run`, `rear_on_echo/no_echo`, `env_on_reading/check_stale`, `lux_on_raw/check_stale`, `vision_on_result/check`, `cis_net_adapter_init/run`, `CisApp_OnPiVisionResult` |
| CIS/VSS Network | 기존 `${NETWORK_ROOT}` 보존 snapshot, 이번 작업에서 수정하지 않음. 이 폴더는 독립 Git commit으로 식별하지 않으며 부모 Domain HEAD를 Network commit이라고 표기하지 않음 | CIS `CisNet_Publish*`, `Net_MainFunction`, 실제 M04 publish/codec/RTD backend; VSS 실제 Network 수신 facade와 `VssNet_PublishStatus` |
| Domain | 기존 Production `${env:DOMAIN_PROJECT_ROOT}`; 2절의 최신 팀 develop 대조 기준 유지 | `DomainRuntime_Init/Poll`, state/environment/occupant binding, `domain_network_transition_binding`, `VssWarningManager`, `NetDomainSnapshot_Confirm`, `DomainSnapshotCommit_Notify`, 기존 mobile publisher, `net_upper_publish_*`, `net_upper_dispatch` |
| ESP32 | `${env:ESP32_PROJECT_ROOT}`, `da982d6cc512302f74fc3bfae1a7724b284c7c53` | 실제 `gateway_adapter`, P6 lifecycle, context source metadata, UART transport queue/AGE/codec, `uart_m_transport_engine_feed`, gateway mapper, BLE payload 생성; driver 호출 지점에서 bytes를 관찰 |
| VSS 제품 | 기존 `${env:VSS_PROJECT_ROOT}`, `8fcf25cc6d1ac62020a316fbb84bba61e9ca52ad` | `VssMain_Boot/LoopOnce`, `VssApp_OnDomainWarningState`, `VssInputNet_*`, INPUT/STORE/selection, `Playback_*`, AudioStream/AudioTx, `Health_*`, `VssNet_PublishStatus` |
| Android | 기존 `5978ca704e4ef0b8a07eee5d80ab0587bae8eb28` 앱 checkout | `MessageCodec.decode` → `VehicleMessageMapper.apply` → `VehicleStateStore.apply/publish` → `DisplayProjector.project` 및 `FreshnessEvaluator`; 운영값은 `VdcsConfig()`를 직접 사용 |

Network 보존 snapshot과 실제 제품 위치는 CMake 설정 파일 및 각 build의 `CMakeFiles/*/DependInfo.cmake`/dependency 파일에서 확인할 수 있다. 별도 최신 remote fetch, branch 전환, merge, worktree 생성은 하지 않았다. 기존 제품 파일은 추출·읽기·컴파일만 했으며 고치지 않았다.

물리 HC-SR04 driver stub는 echo 폭/no echo를 실제 `rear_logic`에 전달한다. DHT22 driver stub는 `235`(0.1°C), `550`(0.1%RH)를 실제 `env_logic`에, VEML7700 stub는 raw `650`을 실제 `lux_logic`에 전달한다. Pi Vision은 기존 Network encoder가 만든 UART-C 입력을 실제 CIS decoder/callback/vision 로직이 소비한다. 센서 GPIO 타이밍·DHT22 물리 checksum 수신·실제 카메라 inference는 이 경계 밖이다.

### 9.3 시나리오별 관찰

#### E2E-01: CIS 위험 판단부터 VSS 실제 음향 선택까지

| 입력/전이 | 제품 코드 처리 및 실제 관찰 |
|---|---|
| 초기 NO_DATA | 센서 값이 없는 상태에서 CIS가 만든 CAN 6개를 전달. Domain은 정상 warning을 만들어내지 않았으며 VSS 시작 상태는 idle |
| 정상 거리 | echo `5800us` → 실제 CIS 환산 `1000mm` → Domain CLEAR → VSS 출력 후보 없음 |
| CAUTION | echo `3480us` → `600mm` → CAUTION → VSS `VSS_SIGNAL_REAR_RISK / VSS_VALUE_CAUTION` 실제 start 관찰 |
| CAUTION→EMERGENCY | echo `1740us` → `300mm` → EMERGENCY → 기존 CAUTION stop 요청 및 EMERGENCY start 관찰 |
| EMERGENCY→CAUTION | 새 `600mm` 관측 → 실제 playback 교체/stop 및 CAUTION start 관찰 |
| 정상 해제 | 새 `1000mm` → CLEAR → stop 요청 후 `playback_present=0` |
| 검증된 NO_OBJECT | echo `38000us`라는 센서 응답 → CIS NO_OBJECT. no echo와 구분하며 Domain CLEAR/정상 품질, VSS idle |
| INVALID / NO_DATA | 측정 범위 미만 echo 및 no echo/연속 실패 → CIS의 OUT_OF_RANGE/NO_DATA/FAULT 처리. VSS non-OK warning 26회 관찰, 정상 위험으로 승격되지 않음 |
| CAN hop 단절/TTL | CIS 시나리오 tick 4000..4800 동안 CAN 전달만 끊음. Domain의 마지막 warning은 반복될 수 있지만 VSS가 원 관측 sequence/AGE 및 자체 제한 정책으로 출력을 끝냄 |
| 새 데이터 복구 | 실제 CIS FAULT→RECOVERING→새 유효 측정과 단절 후 새 Frame을 전달. 동일 연속 Domain/VSS 실행에서 CAUTION 재선택 관찰 |
| 마지막 완전 중단 | 더 이상 CIS Frame을 공급하지 않고 Domain을 추가 Poll. VSS는 마지막에 idle. 별도 tail 3000ms는 관찰 종료 제한이며 제품 TTL/Hold를 바꾼 값이 아님 |

거리 정책은 CIS `rear_logic.h`의 현 구현 범위 100..1000mm와 Domain의 현 위험 경계를 사용했다. CIS header는 이 유효 범위를 후보값으로 설명한다. 이번 시험으로 후보 정책을 새 승인 계약으로 바꾸지 않았다. 앞 시험의 400/401/700/701mm 경계 결과는 유지하고 이번에는 1000/600/300mm의 실제 다중 ECU 연계를 실행했다.

VSS 결과 요약은 `adoptions=5`, `cautions=63`, `emergencies=11`, `invalid=26`, `stale=0`, 마지막 `idle=1`이다. `stale=0`은 실제 수신한 warning의 품질 코드가 STALE인 수가 0이라는 뜻이며, STALE Frame 수를 만들어내지 않았다. 원 관측이 더 갱신되지 않는 상황에서 VSS 자체 기한/제한 Hold로 안전 종료되는 것을 별도로 확인했다.

HAL audio ring은 boot에서 한 번 시작해 계속 구동되므로 `HalMock_AudioStartCalls=1`, `HalMock_AudioStops=0`이다. 위험별 start/stop은 **실제 Playback/AudioStream의 session 전환·중단 요청**으로 관찰했다. 이 수치를 스피커 전원 차단 횟수나 실제 음향 재생 성공으로 해석하지 않는다.

기존 One-shot `0x160`의 Domain→VSS 소비 연결은 이번 추가 시험에 포함하지 않았다(`DEFERRED`). 기존 1~8절의 VSS Event/제품 suite 결과를 유지하며 이번 warning 연결 성공에 합산하지 않는다.

#### E2E-02: 실제 BLE bytes를 Android 표시용 상태로 소비

| case | Android가 소비한 실제 BLE payload 수 | 최종 확인 |
|---|---:|---|
| normal | 6 | 온도 23.5°C, 습도 55.0%, 조도 300 lux, 후방 100.0cm, 탑승 2명 |
| caution | 7 | 후방 60.0cm. 환경 원본 AGE 609ms가 새 BLE 수신으로 0이 되지 않고 Android에서 STALE |
| emergency | 7 | 후방 30.0cm |
| downgrade | 7 | 후방 60.0cm |
| clear | 7 | 후방 100.0cm |
| no_object | 7 | 후방 NO_OBJECT/거리 없음, 탑승자 presence=false/count=0 |
| invalid | 7 | 범위 밖 후방 값이 Android INVALID/값 없음으로 전달 |
| no_echo | 3 | 후방 unusable/FAULT가 정상 값으로 승격되지 않음 |
| recover | 10 | CIS의 RECOVERING 입력 이후 새 정상 후방 60.0cm 소비 |
| restored | 11 | 실제 CAN 단절 구간 이후 생성된 새 유효 관측의 payload 소비 |
| initial_no_data | 0 | store 초기 값 없음 유지. 0 payload를 정상 센서 값 전달 PASS로 간주하지 않음 |
| 합계 | **72** | 환경 12, 탑승자 12, 후방 48; Android JUnit 1/1, failures/errors=0 |

각 store에서 마지막 실제 payload를 유지한 채 clock만 1001ms 진행시켜 후방/환경이 OK에 남지 않음을 추가 검사했다. 1001ms는 관찰 간격이며 새 TTL이 아니다. 제품 `VdcsConfig`의 fast 600ms/slow 3000ms 및 DisplayProjector의 후방 age 조건을 그대로 사용했다. Android UI 렌더링, BLE GATT fragmentation/무선 전달, Android Repository 전체 lifecycle/재연결은 실행하지 않았다.

전체 CIS trace를 하나의 Domain/ESP32 인스턴스로 실행한 관찰 결과는 UART 17개, BLE 7개에서 정지한다. 기존 Host fixture의 초기 Domain Alive가 750ms에 만료되고 이를 갱신하는 실제 Production provider가 연결되어 있지 않기 때문이다. 따라서 **case별 STAGED 결과를 장시간 연속 E2E 성공으로 확대하지 않는다**. 복구 case의 Android store는 독립 인스턴스이므로 같은 Android 세션의 단절→재연결 복구 완료를 증명하지 않는다.

이번 adapter는 기존 fixture가 설정한 초기 Domain 연결을 전제로 시작하며, Production node의 주기 Alive 서비스까지 구동하는 adapter는 아니다. 이는 연속 실행 시험 구성의 제한이기도 하다. 소스 추적으로는 Production board의 `alive_state` callback 자체가 비어 있어, 기존 node의 Alive 서비스만 연결해도 기본 INIT/NO_DATA가 생성된다. 그러므로 단순한 fake READY 주입/반복으로 이 의존성을 해소하지 않았다. E2E-02의 단계별 판정은 이 초기 Context 전제와 수신 가능한 실제 payload 구간에 한정한다.

CIS `0x320` 19개도 실제 생성·전달했으나, 기본 `cisStatusTtlMs=0` 경로의 모바일 Status/Fault 전달은 이번 72개에 포함되지 않았다. 이 부분은 기존 계약 제한으로 `BLOCKED`이며 새 TTL이나 Query 활성화를 추가하지 않았다.

#### E2E-03: VSS 실제 상태/Fault 생성과 Domain 저장

실제 VSS 수신·음향 처리 실행 뒤 `HalMock_SaiError()`를 물리 출력 오류 경계로 주입했다. VSS의 실제 AudioTx/Health가 오류를 판정하고 Network API로 Status를 제출했다. Frame을 시험 코드가 재작성하지 않고 Mock CAN driver의 송신 bytes를 캡처했다.

- 생성 CAN `0x340`: 50개. READY/FULL 31개, PLAYING/FULL 13개, FAULT/UNAVAILABLE 6개.
- 출력 오류 관찰: AudioTx 내부 fault mask `5`; 실제 VSS Status wire fault mask `4`, last fault code `3`, fault active=true.
- 동일 50개를 Domain에 전달하여 VSS 슬롯의 `hasObservation/hasValue` 및 source generation `0x56535331`을 확인했다.
- update sequence 1..50과 source AGE 0..2ms, 실제 저장 시각을 `domain_vss.log`에 기록했다.
- `DomainIf_QueryGetVssStatus()`는 50회 모두 `DOMAIN_IF_NOT_AVAILABLE`이며 UART/BLE는 0개다.
- VSS Status의 모바일 단절/만료/복구 및 Android VSS 표시용 상태는 `BLOCKED`다. 저장 슬롯이 존재한다는 이유만으로 승인되지 않은 TTL을 넣거나 fresh mobile 상태를 합성하지 않았다.

### 9.4 시간, Context 및 실제 bytes의 추적

Artifact는 `label time id fd brs dlc HEX`의 단순 Host 전달 형식이다. 이것은 신규 CAN/UART/BLE wire 규격이 아니다. `wire_io.h`는 bytes를 저장/복원할 뿐 제품 의미를 재인코딩하지 않는다. UART CRC/parse, CAN admission, 품질 변환, 상태 판단 및 BLE payload 생성은 각 제품 코드가 수행한다.

| 구간 | 시간/Identity 근거 |
|---|---|
| CIS | 기존 Mock RTD clock과 실제 CIS app scheduler 입력. CAN BOOT `0x43495331`, Pi BOOT `0x50490001`. 원 관측 sequence/AGE와 CAN TX sequence는 실제 제품이 생성 |
| 연속 Domain 실행 | Domain capture clock = CIS artifact timestamp + 210ms. 물리 전달 지연은 가상 0이며 두 ECU clock의 offset만 매핑 |
| VSS | 실제 audio bring-up 완료는 VSS 1175ms. 첫 Domain TX 463ms를 이 수신 원점으로 매핑하고 이후 Frame 간 간격을 보존. 부팅 전 입력을 한 시각에 몰아서 전달하지 않음 |
| 분리된 mobile case | 선택 case의 첫 CIS 송신시각을 빼고 Domain 시작 210ms에 맞춤. **wire AGE/sequence/값은 유지**. 각 case에 독립 Context/clock 사용 |
| ESP32 Context | 기존 P6/bonding/초기 Domain 연결 fixture, 실제 APP_STATE event 소비, 200ms Source 재관측/M_CONTEXT, 500ms APP_STATE, 실제 UART queue/AGE/encoder. case별 `*_context.txt`에 실제 생성 bytes 저장 |
| 제어 안전 | mock identity는 기존 Host fixture 전용. 실제 제품 flags `SessionReady=0`, P6 production binding=0, production routing=0, Domain request/permission/occupant-warning enable=false를 계속 검사 |
| Android | artifact의 Domain 수신시각으로 store 적용·publish. Context Device/Session/Domain Boot 및 queryId=0을 검사. `VdcsConfig()` 운영값 사용 |

실제 trace 예시는 다음과 같다. 모든 전체 Frame과 case별 결과는 아래 artifact 파일에 남아 있다.

```text
# E2E-01: CIS가 생성한 300mm 측정(0x0A0)
emergency 1366 A0 1 1 11 315349431C0000000F00000006002C0101000000
# 같은 관측(source sequence 0x0F)을 Domain이 처리한 warning(0x0C0)
emergency 1576 C0 1 1 15 78563412250000000000000000000000FFFF000306020000000000000000FFFF00030602315349430F000000060002000000010100000F000000060000000000

# E2E-02: 실제 CIS occupant CAN(count=0, vision sequence 12)
no_object 2531 310 1 1 13 315349430C000000010049500C00000065000001000001000200000000000000
# 해당 분리 case: 실제 Domain UART-M(0x35, CRC 포함)
no_object 513 35 0 0 0 A55A02352D00060044332211010000000000A5A57856341200000000315349430C000000010049500C000000650000010000010002CA92
# 실제 ESP32 생성 BLE semantic payload; Android가 이 bytes를 소비
no_object 513 35 0 0 0 44332211010000000000A5A57856341200000000315349430C000000010049500C000000650000010000010002

# E2E-03: 실제 VSS Health/Network가 생성한 Fault Status
vss_service 11843 340 1 1 13 31535356320000000302000104030001000000E3040032000000010000000000
```

분리 case `no_object`의 producer 원점은 2228ms이므로 해당 CAN 2531ms는 `2531-2228+210=513ms`로 전달됐다. 따라서 UART와 BLE의 위 timestamp는 같은 입력을 처리한 결과다. source metadata 자체는 원본대로 유지됐다.

### 9.5 오류·BLOCKED 및 시험 adapter 수정

| 항목 | 재현/기대 결과 | 실제 원인 및 결과 | 이번 처리 |
|---|---|---|---|
| 장시간 Monitoring | `domain_esp_stage ... ALL`에서 유효 Context를 계속 형성할 실제 Alive 근거 필요 | `NetDomainBoard_C2Config()`가 `alive_state` provider를 설치하지 않음. `net_node_domain.c:alive_value()`는 provider 없이 INIT/NO_DATA fallback. ESP32 `gateway_core` 기본 Alive timeout 750ms 뒤 새로운 보호 payload 전달/Context 갱신이 멈춤 | 기존 bootstrap fixture를 반복 갱신하거나 READY를 합성하지 않음. case별 제한 구간만 검증, 연속 운영 `BLOCKED` |
| VSS Status 모바일 | 실제 VSS `0x340`을 저장한 뒤 기존 publisher/Query를 통해 전송 | `domain_interface_query_binding.c:DomainIf_QueryGetVssStatus()`에서 `vssStatusTtlMs==0`이면 `NOT_AVAILABLE`. 실제 50/50 차단, UART/BLE 0개 | Production default 유지. 저장까지 PASS, 이후 `BLOCKED` |
| CIS Status 모바일 | 실제 CIS `0x320` 이후 지원되는 Status 전달 | Production `cisStatusTtlMs`도 미설정. 이번 소비 BLE는 환경/탑승자/후방만 존재 | 지원 범위 한정, 새 TTL/기능 추가 안 함 |
| 초기 VSS 시나리오 관찰 실패 | 초기 CAUTION도 실제 재생 시작이 관찰되어야 함 | 최초 adapter가 Domain 송신시각을 VSS boot-complete보다 이르게 그대로 사용해 여러 Frame을 같은 수신시각에 몰아 넣음. coverage=1021/1023 | Host clock 매핑만 수정하여 원래 간격 유지. 최종 coverage=1023/1023. 제품 오류나 정책 변경 아님 |
| Host 빌드 연결 | 기존 fixture 의존성을 포함해 빌드 | CIS fixture의 `net_load_traffic.c` 링크 의존성, MinGW에 없는 fixture `timespec_get`, ESP_LOG variadic macro의 GNU 모드 의존성 | Host CMake/adapter에만 연결. 벽시계 benchmark는 `clock()` adapter로 대체, 제품 monotonic clock은 기존 HAL mock 유지 |
| One-shot/실기/UI | 추가 필수 세 경로 밖의 선택 항목 | 새 `0x160` 소비 연결, 실제 UI/무선/스피커/보드 미실행 | One-shot 추가 연결 `DEFERRED`; 하드웨어 `BOARD_NOT_TESTED` |

최종 추가 시험에서 확인된 **제품 기능 FAIL은 없다**. 연속 Monitoring과 Status 전달은 위 계약/구성 부족으로 차단된 결과이며 PASS로 변경하지 않았다. 최초 Host adapter의 빌드·시간 매핑 문제는 시험 코드만 수정한 뒤 영향받는 추가 시험을 다시 실행했다.

### 9.6 추가 파일, 명령 및 로그

추가 소스는 `tests/sil_e2e/`의 다음 10개다.

- `CMakeLists.txt`, `run_e2e.ps1`: 기존 제품/fixture source 연결과 세 경로 실행.
- `wire_io.h`: 실제 bytes의 stage 간 전달 파일 입출력.
- `cis_stage.c`: 센서 driver stand-in 및 실제 CIS app/Network 실행.
- `domain_stage.c`, `esp_stage.c`: Production Domain/ESP32 실제 연결 및 driver 경계 캡처.
- `vss_stage.c`, `vss_bus.c`: 기존 VSS Main/HAL/RTD fixture를 실제 Domain bytes와 연결.
- `android.init.gradle`, `android/AdditionalSilPayloadTest.kt`: Android 제품 빌드 파일을 수정하지 않고 추가 소비 시험 1개만 임시 등록.

다음은 Git 저장소 루트에서 사용할 재현 명령이며 이번에는 실행하지 않았다(`REPRODUCTION_NOT_RUN`). Windows 긴 object 경로를 피하기 위해 새 adapter build만 `${env:SIL_BUILD_ROOT}/additional_e2e_cis`, `..._domain`, `..._vss`에 둔다. 필요한 원본 프로젝트는 9.2절 경로에 있어야 한다.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/sil_e2e/run_e2e.ps1
# 이미 같은 adapter/source로 빌드된 경우:
powershell -NoProfile -ExecutionPolicy Bypass -File tests/sil_e2e/run_e2e.ps1 -SkipBuild
```

이는 기존 전체 Host suite를 실행하는 명령이 아니다. 새 stage target 3개와 `AdditionalSilPayloadTest` 1개만 실행한다. 새 C99 adapter와 CIS source target에는 `-Wall -Wextra -Wpedantic -Werror`를 적용했고, ESP32는 기존 Host fixture의 GNU/C11 설정을 유지한다. VSS bus의 benchmark wrapper는 GNU C11, 실제 VSS library는 기존 C99 flags를 따른다. 새 ARM/ESP-IDF build와 Flash/Debug는 실행하지 않았다(`BUILD_NOT_RUN`, `BOARD_NOT_TESTED`).

주요 재현 파일은 모두 `_build/additional_e2e/` 아래 있다.

| 파일 | 내용 |
|---|---|
| `cis_can.txt`, `cis.log` | 실제 CIS 송신 185개 중 가상 CAN 단절에서 27개 drop, 전달 Frame 158개; `0x0A0` 93, `0x300` 24, `0x310` 22, `0x320` 19 |
| `domain_warning_can.txt`, `domain_cis.log` | 연속 Domain 실행의 실제 warning `0x0C0` 178개 및 장시간 전달 제한 로그 |
| `vss.log`, `vss_status_can.txt` | 실제 VSS 수신·재생 관찰, coverage, 제한 종료, 출력 Fault 및 실제 Status 50개 |
| `{case}_uart.txt`, `{case}_ble.txt`, `{case}_context.txt` | 분리 case의 실제 UART/BLE/M_CONTEXT bytes |
| `domain_vss.log`, `vss_uart.txt`, `vss_ble.txt` | VSS 50개 실제 저장 및 기본 TTL 차단. 마지막 두 파일은 의도대로 empty |
| `android_projection.log`, `android_junit.xml` | 실제 payload 소비 후 표시용 상태, Android 추가 시험 1/1 결과 |
| `android_gradle.log`, `configure_*.log`, `build_*.log` | 추가 시험 전용 실행/빌드 기록 |
| `artifact_manifest.json` | 전달 artifact 파일별 SHA256/길이 및 clock 매핑 설명 |
| `prior_android_results/TEST-*.xml` | 변경 전 Android 404개 결과/32개 XML 보존 |

Android 운영값을 `VdcsConfig()` 직접 참조로 정리한 후, Kotlin 추가 시험 1개만 마지막으로 재실행해 1/1을 다시 확인했다. Frame artifact에는 영향이 없으며 최종 XML을 `android_junit.xml`에 보관한다.

### 9.7 기존 최종 판정의 변경과 종료

1~8절의 과거 시험 결과는 유지한다. 이번 추가 작업으로 달라진 것은 다음 범위다.

- **CIS 내부 미실행 공백 일부 해소:** 실제 측정값 환산·품질·Vision relay·CIS CAN 생성까지 실행했다. 물리 센서/카메라 성능은 계속 미검증이다.
- **Domain warning→VSS 소비 공백 해소:** 실제 생성된 CAN bytes를 VSS Network/Runtime/음향 선택이 소비했다. E2E-01은 `STAGED_E2E_PASS`다.
- **ESP32 payload→Android 소비 공백 해소:** 실제 생성 BLE bytes 72개를 Android 제품 코드가 표시용 상태까지 처리했다. E2E-02의 명시된 독립 case는 `STAGED_E2E_PASS`다. 장시간 연속 Context 및 동일 세션 재연결은 `BLOCKED`를 유지한다.
- **VSS 자체 상태 생산→Domain 저장 입증:** E2E-03은 이 구간까지 `HOST_INTEGRATION_PASS`. VSS Status→모바일은 TTL 미설정으로 `BLOCKED`다.
- 제품 소스/공개 DTO/Wire/Production 설정 변경 0건. 새 차량 기능, 임의 TTL, M_QUERY 활성화, 가짜 ECU 완료 Result, Commit/Push/PR/Merge, 보드 작업 0건.

최종 판정은 **현재 지원 코드와 계약으로 실행 가능한 추가 세 경로 검증을 완료하고 소프트웨어 개발을 종료**하는 것이다. 현재 지원하는 구간의 단계별 E2E 증거는 확보했으며, 미구현/미승인 provider·TTL과 물리 하드웨어 검증을 완료했다고 선언하지 않는다. 남은 항목은 위 `BLOCKED`/`DEFERRED`/`BOARD_NOT_TESTED`로 기록하고 이번 작업에서 종료한다.

## 10. 최종 검토 및 프로젝트 종료

### 10.1 검토 범위와 근거 재확인

2026-11-30에 본 보고서 전체를 직접 읽고 기존 로그·산출물·요구사항·최신 원격 PR을 대조했다. **이 절의 작업은 문서/보존 목록 정리이며 신규 시험, 재빌드, Harness 개발 및 제품 코드/시험 로직 수정은 0건; 경로 매개변수화만 수행**이다. 1~8절은 최초 재실행, 9절은 추가 E2E 실행, 10절은 그 결과의 문서 검토라는 시간 순서를 유지한다.

| 기존/추가 근거 | 최종 반영 및 이번 확인 |
|---|---|
| Domain 10/10, 상태 전달 16/16, Production Context 8/8 | 2·4·6에 유지. 구버전 dispatch 7/7과 현재 Production 8/8을 구분 |
| 후방·Event·슬롯 11/11, CIS RTD Mock 36/36 | 후방 5 + Event 5 + 슬롯 1. 기존 Network 결과로 보존하며 실제 센서/물리 CAN 성공으로 확대하지 않음 |
| VSS 132,998 checks | 기존 runner 로그의 45 groups/0 failed 확인. assertion/build/config/tool 집계이며 독립 시험 시나리오 132,998개가 아님 |
| Android 404/404 | 보존 XML 32개 합계 404, failure/error/skip 0 확인. 추가 JUnit 1/1은 별도이며 전체 regression을 405개로 다시 실행한 결과가 아님 |
| 기존 Network·ESP32 Host, ARM·ESP-IDF 이력 | 1~8절의 실행 범위와 과거 Target build 표 유지. 신규 Target build는 `BUILD_NOT_RUN` |
| CIS→Domain→VSS, CIS→Domain→ESP32→Android | 9절의 `STAGED_E2E_PASS` 유지. Android는 유효 초기 Context의 11개 독립 case/실제 BLE payload 72개(환경 12/탑승자 12/후방 48) 소비 |
| VSS→Domain | 실제 Status/Fault CAN 50개 수신·저장. 이후 Query 50개 모두 TTL 미설정으로 차단, UART/BLE 0개. 모바일 전달 PASS로 해석하지 않음 |
| artifact 무결성 | 기존 `artifact_manifest.json`의 54개 파일을 SHA256 대조: 54개 일치/0개 불일치. 동작 시험 재실행은 하지 않음 |

1~8절의 “CIS 제품 로직/실제 bytes 연결 미실행” 표현을 당시 범위로 한정하고 9절의 후속 결과를 연결했다. 최초 요약·8 최종 판정도 9.7과 맞췄다. 레벨 시프터/전압 정합성, 과거 ESP-IDF 빌드와 현재 미빌드의 구분, 다음 요구사항/PR/보존 범위를 보완했다. 확인되지 않은 성공 결과는 추가하지 않았다.

### 10.2 SR/SysRS 및 Network 설계 대비 검증 범위

검토 기준은 `docs/references/SR.md` v0.46(공유용 초안, 2026-09-18), `sysRS.md` v0.47(공유용 초안, 2026-09-22)이다. 두 파일은 최신 develop의 `docs/requirements/` 파일과 Git blob이 각각 `03a8232786900dd9e368748cba6bba5a28d52458`, `aec60553e95fdf8af63bd82845c22e5ecea547ce`로 일치한다. 아래는 시험과 관련된 요구사항 군의 범위 대조이며, 모든 SR/SysRS의 개별 승인·충족 추적표나 전체 충족률이 아니다.

| 요구사항/기능 범위 | 검증 상태 | 관련 시험 ID·실제 검증 경계 | 남은 조건 |
|---|---|---|---|
| `COM-SYS-REQ-001~003` 요청/상관관계/중복/만료 | 해당 요구사항의 Host 시험 대상 부분 검증 완료 | SIL-07, Domain 10/10, Context 8/8, ESP32 Adapter 6/6: local admission/결과/rollover | ECU 수락·실제 완료, 전체 deadline 적합성 미검증 |
| `COM-SYS-AUT-001~002` 인증/입력 품질 분리 | 제품 코드 구현 및 부분 검증; 성공 경로 `BLOCKED` | SIL-05/07: unknown/stale/invalid fail-closed | trusted registration/session·BCM 완료, Digital Key FAR evidence |
| `COM-SYS-REAR-001~007`, `CIS-SYS-FUN-014~015/020~026` | 해당 요구사항의 단계별 SIL 시험 대상 부분 검증 완료 | SIL-02/05, E2E-01/02: CIS 로직→CAN bytes→Domain 판단→VSS 소비/Android 상태 | 실제 거리 측정·CAN·스피커·성능은 `BOARD_NOT_TESTED` |
| `CIS-SYS-FUN-003~013/027` 환경/탑승자 | 제품 코드 구현 및 부분 검증 | SIL-01/03, E2E-02: 실제 CIS 처리/품질/source age→환경 12·탑승자 12 payload 소비 | 실제 Vision 인식·센서 정확도·전 값 조합 미검증 |
| `MB-SYS-DSP-001~005`, `MB-SYS-SEM-001~002/007~008` 표시/품질 | 해당 요구사항의 Host 시험 대상 부분 검증 완료 | SIL-01/03/05, E2E-02, Android 404/404 및 추가 1/1: decoder/store/projector | 실제 UI·BLE transport·단말 lifecycle은 `BOARD_NOT_TESTED` |
| Monitoring/Context 지속성·재연결 | 계약 또는 의존성 부족으로 `BLOCKED` | SIL-04, E2E-02: 초기 유효 Context 독립 case만 검증 | Alive Provider, 장시간 연속 Monitoring, 동일 세션 전체 재연결 |
| `VSS-SYS-FUN-001~020/042~044`, `VSS-SYS-INT-004~006` | 제품 코드 구현 및 부분 검증 | SIL-02/06, VSS 45 groups/132,998 checks, E2E-01: 위험 선택/중복/Mock audio request | 전체 요구사항 검증 아님. 추가 One-shot bytes 연결 `DEFERRED`, 실제 음향 `BOARD_NOT_TESTED` |
| `VSS-SYS-FUN-021` 서비스/Fault | 단계별 SIL 시험 대상 중 Domain 저장 부분 검증 완료; 이후 `BLOCKED` | E2E-03: Status CAN 50개 생성→Domain 저장 | Status SOURCE_AGE TTL 미설정, 모바일 전달 미완료 |
| `MB-SYS-REQ-001~010`, SR BCM 실행/완료 | 제품 코드 구현 및 차단 경로 부분 검증; 실제 성공 `BLOCKED` | SIL-07, Domain 요청/결과 fixture: local safety admission | BCM 자체 소스/실행·실제 완료 evidence·차량 제어·인증 의존성 |
| `VSS-SYS-FUN-028~029`, Welcome/Goodbye, Occupant warning | 현재 지원 범위 제외로 `DEFERRED` | SIL-06은 확보된 이벤트/fixture 범위만 검증 | provider·승인 정책 미확정. 탑승자 정보 표시와 경고 기능 구분 |
| WINDOW / EXTERIOR_LIGHT | `DEFERRED` / 현 지원 범위 제외 | 기존 Domain mapping 유지 | BCM 조명 적용 범위는 INTERIOR_LIGHT |
| 신규 ARM/ESP-IDF 및 매개변수화 재현 | 시험 미수행으로 `NOT_RUN` | 과거 빌드는 2절의 이력만 존재 | `BUILD_NOT_RUN`, `REPRODUCTION_NOT_RUN` |
| 실행한 제품 기능 실패 | 실제 `FAIL` 발견 없음(실행 범위 한정) | 4절 및 9절의 보존된 결과 | 인프라 오류·계약 차단·미실행은 PASS가 아님 |
| 물리 ECU·성능·전기·UI | 실제 하드웨어 미검증으로 `BOARD_NOT_TESTED` | 7절의 전체 실기 목록 | 센서/Vision/CAN FD/UART/BLE/전압·레벨 시프터/MCU·RTOS/스피커/액추에이터/UI |

최신 develop에 병합된 [Network 문서 #68](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/68)(head `cb6f134d58d2d4dbf7e5248168d1d3e40bc34966`)의 실제 문서를 대조했다. 문서 안의 `PROPOSED_DESIGN`/`WIRE_PROPOSED`/`BINDING_OPEN`/`POLICY_OR_CONTRACT_OPEN` 표시는 병합만으로 승인된 실행 계약이 되지 않는다. C2 후보 types v0.3/interface v0.6과 Production types v0.2/interface v0.5를 혼용하지 않았다.

Network UART 설계의 M_CONTEXT 100ms/300ms와 실제 read-only profile 200ms/750ms는 차이가 있어 계약 정합성의 미결 항목으로 남긴다. M_DOMAIN_ALIVE 250ms/750ms 및 Status wire/display의 1000ms/3000ms도 **Domain Status SOURCE_AGE TTL 승인값으로 전용하지 않는다**. Domain mapping의 Permission 공동 source, CAN 200ms 대 SysRS 1초 deadline, Digital Key `far_run_ms` evidence 부재도 기존 계약 제한으로 남긴다. 임의 TTL·wire/API 변경이나 안전 완화는 수행하지 않았다.

### 10.3 최종 PR 확인 및 실제 Merge/Close 결과

사용자가 GitHub에서 직접 수행한 처리 결과를 원격 API와 Git 객체로 확인했다. 최종 develop은 `0a9be66d02c3b05468a5df417c8b574e56b02ad6`다. **Codex의 제품/자료 PR Merge·Close는 0건**이며, 자료 PR #125도 사용자가 직접 병합할 대상으로 OPEN을 유지한다.

| PR | 최종 상태/대상 | 실제 Merge Commit 또는 Close 시각(KST) |
|---|---|---|
| #68 / #115 / #121 / #123 | 기존 MERGED → develop 유지 | 2절의 실제 merge SHA 보존 |
| [#118](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/118) | MERGED → function-mobile | `bafe15826238caad0ce2a0a512443e22b4e35b94`, 2026-11-30 20:59:37 |
| [#119](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/119) | MERGED → develop | `27aad582edf0159fced5981ec760cc009914f0bb`, 2026-11-30 21:04:17 |
| [#66](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/66) | MERGED → develop | `0a9be66d02c3b05468a5df417c8b574e56b02ad6`, 2026-11-30 21:05:44. #118 반영 후 function-mobile HEAD `bafe1582`의 앱 포함 |
| [#83](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/83) | CLOSED, 미병합 | 2026-11-30 21:04:52; Merge Commit 없음 |
| [#89](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/89) | CLOSED, 미병합 | 2026-11-30 21:05:08; Merge Commit 없음 |
| [#125](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/125) | OPEN → develop | 기존 자료 보존 PR만 갱신. Codex가 병합하지 않음 |

#118→function-mobile과 #66→develop은 별도 단계이며 둘 다 완료됐다. #119도 최종 develop에 포함되어 **Domain·Network·ESP32·Android의 대상 PR 제품 코드 통합은 완료**다. 이는 외부 S32DS 프로젝트 전체나 CIS/VSS 제품 저장소 전체를 develop에 복제했다는 뜻이 아니며, 파일 수준의 정합성과 실제 실행 범위는 10.7절을 적용한다.

#119는 #83과 **39개**, #89와 **61개** 파일이 겹쳤다. Git blob 비교에서 #83의 25개는 동일/14개는 차이, #89의 35개는 동일/26개는 차이였다. #119에 없는 두 과거 PR의 고유 파일은 각각 15개이며 모두 `hardware_tests/gpio26_27_input_test/`, `gpio27_output_test/`, `uart2_loopback_test/`에 속한다. 기존 Runtime 제품 파일 경로 누락과는 구분한다. 실제 C/빌드/default-config 파일과 경로를 정리한 README는 `fixtures/esp32_hardware/pr83/`, `pr89/`에 각 버전으로 유지한다.

사용자의 #119 Merge 및 #83/#89 Close로 **중복 PR의 대체 처리는 완료**됐다. P6 session/context metadata·read-only Monitoring·admission을 포함한 #119의 120개 파일은 최종 develop과 동일하다. 이전 단계의 병렬 병합/add-add/구형 구현 재반영 위험은 기록으로 남기되, 닫힌 #83/#89를 다시 병합하지 않았다. 파일 포함 관계나 PR 병합을 모든 함수의 의미 동등성·실제 차량 동작 검증으로 해석하지 않는다.

최초 보존 시점에는 #118/#119 리뷰와 CI가 0건이라 Codex가 병합을 보류했다. 이 문장은 당시의 처리 기록이며 현재 제품 PR 미병합 사유가 아니다. 현재 자료 PR #125는 팀 최소 1명 리뷰 규칙을 적용하고, 등록된 check-run/commit status 0건을 CI PASS로 표시하지 않는다. develop ruleset의 승인 수 0/필수 status-check 없음이 문서상의 리뷰 규칙을 없애지 않는다. 기본 Squash 방식과 사용자 직접 병합 원칙을 유지한다.

### 10.4 실제 시험 자료 보존 및 재현 의존성

직전 검토에서는 보고서/시험 10개/로그가 untracked였고 개인 경로 때문에 팀 업로드를 보류했다. 이번 요청에 따라 해당 로컬 원본을 먼저 별도 보존한 뒤, 경로만 매개변수화한 시험 코드와 실제 근거 파일을 개인 Git 및 팀 보존 브랜치의 대상으로 선별했다. 제품 원본·Production·기존 Dirty Worktree는 변경하지 않았다.

| 실제 보존 경로 | 내용 및 한계 |
|---|---|
| `tests/sil_e2e/` 기존 10개 | C/Kotlin 시험 로직·case·Frame 처리 불변. CMake/runner의 경로 설정만 변경. 원래 10개 파일 SHA256와 변경본 SHA256를 Manifest에 구분; 재현 `REPRODUCTION_NOT_RUN` |
| `tests/sil_e2e/fixtures/snapshots/` | Network E2E/기존 시험본의 Git 기준선·전체 대상 파일 해시·실제 차이 파일, Domain Git 시험 입력의 최소 차이 파일. ESP32/VSS는 commit으로 복구되는 파일 목록 보존. 독립 commit이 없는 Network snapshot을 부모 HEAD로 표기하지 않음 |
| `fixtures/DOMAIN/tests/host/` 및 `fixtures/legacy/` | 실제 Domain fixture, Publisher/Context/Dispatch 시험·작은 overlay. 배포용 integrate script·백업 경로 파일은 제외. legacy 스크립트의 경로 치환도 `REPRODUCTION_NOT_RUN` |
| `fixtures/esp32_hardware/pr83/`, `pr89/` | 각 PR에만 있는 하드웨어 시험 15개씩을 실제 파일로 보존. README 경로 치환 전후 해시와 원본 Git blob을 연결 |
| `docs/test-results/final-sil/artifacts/` | 기존 artifact 54개와 원본 `artifact_manifest.json`을 byte 그대로 보존. SHA256 54/54 일치 |
| `docs/test-results/final-sil/android/` | 기존 404개/32 XML 및 추가 Payload 1개 XML 실제 파일. hostname/개인 경로만 제거했고 시험 결과·수치 불변; 원본/보존본 해시 구분 |
| `docs/test-results/final-sil/logs/` | CIS/Domain/VSS/Android/ESP32·Network CTest, VSS runner, 과거 ARM/IDF 로그 선별. 경로/hostname 제거, 실행 시점·경고·실패 기록 유지 |
| `FINAL_SIL_ARCHIVE_MANIFEST.json`, `fixtures/dependency_index.json` | 실제 보존 파일·Git 복구 파일·경로만 수정된 파일을 구분하고 SHA256 연결. Manifest만 보존하지 않음 |

Network snapshot의 내용 식별자는 `snapshot.json`에 기록한 **정렬된 상대경로 + LF 정규화 SHA256 목록의 SHA256**이다. 원본 byte SHA256와 CRLF 수는 별도로 남긴다. 복구는 새 경로에서 해당 Git 기준선의 파일을 골라 꺼낸 뒤 보존된 차이 파일로 대체하며, `snapshot.json`에 없는 최신 파일을 무조건 섞지 않는다. 실제 복구/build 실행은 이번에 하지 않았다.

추가 adapter의 직접 의존성은 Network의 `nodes/cis/tests/cis_node/test_cis_node_e2e.c`, `tests/node_load/net_load_traffic.c/h`, `nodes/vss/tests/vss_integ/` fixture/bus/layout 및 SDK mock, ESP32 `tests/gateway_adapter/`·UART mock·`tests/monitoring_interop/domain_peer.c`, Domain `test_domain_network_admission_bridge.c`다. Git blob으로 복구 가능한 ESP32 fixture는 #119 기준과 106개 대상 파일의 LF 내용이 일치하고 VSS Host 입력 79개도 원본 commit과 일치한다. 실제 필요한 로컬 차이는 파일로 보존했다.

남은 의존성은 Windows PowerShell/MinGW/CMake, Android JDK/SDK·Gradle offline cache, 원본 Git 저장소의 접근권한·commit object, 구형 전체 CTest의 구성/절대경로 cache 문제다. 기존 Host 통과가 새 경로에서의 cold build 성공을 보장하지 않는다. 제품 전체 복제, RTD/generated/SDK binary·build/cache, 전체 Worktree, 백업, 개인 경로, 비밀정보 및 불필요한 대용량 로그는 업로드하지 않는다. 원래 `_build`/Worktree/외부 시험 자료는 삭제하지 않았다.

### 10.5 종료 판정

**기존 소프트웨어 개발 및 실행 가능한 SIL/Host 시험의 결과 정리를 완료하고, 추가 소프트웨어 개발 없이 종료한다.** 최종 보고서 검토와 대상 제품 PR의 팀 Repository 통합은 완료했다. 기존 시험 결과와 미검증 판정은 그대로 유지한다. 실제 자료는 기존 보존 브랜치/PR #125에 있으며, #125 최종 병합은 사용자가 직접 수행한다. 자료 PR 제출/원격 보존 완료와 해당 PR의 develop 병합 완료를 구분한다.

미완료 상태는 Alive Provider, Status SOURCE_AGE TTL, 장시간 Monitoring, VSS Status 모바일 전달, 전체 ECU 단일 연속 E2E, BCM/기존 보류 기능, 신규 ARM/ESP-IDF build 및 7절의 모든 실기로 명시한다. 모든 SR/SysRS 충족이나 차량/양산 통합 성공을 선언하지 않는다. **Hardware Gate=false, CAN0 STB HIGH의 안전 구성, SessionReady=false, 차량 제어/Auto Unlock 비활성**을 유지했고 Flash/Debug는 하지 않았다. CAN0 STB의 실제 핀 전압은 보드 미검증이다.

### 10.6 Git 보존 및 최종 원격 상태

- 개인 Repository: `kyu-choi/S32K344-Domain-controller`, 기존 브랜치 `archive/final-sil-20261130` 유지.
- 팀 Repository: `vehicle-domain-control-system/integrated-vehicle-control`, 기존 자료 브랜치 `docs/final-sil-archive-20261130` 및 [PR #125](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/pull/125) 유지. 새 브랜치/PR 없음.
- 자료 PR의 분기 기준은 `5359ed06a6ef5439b7f4110a3f28bd205a40e75d`, 현재 제품 develop은 `0a9be66d02c3b05468a5df417c8b574e56b02ad6`다. 제품 코드를 자료 브랜치로 다시 병합하거나 rebase하지 않았다. 최신 develop과의 PR 변경 범위는 merge-base 기준의 보고서/시험 자료 253개이며 제품 삭제/덮어쓰기 diff가 아니다.
- 최종 갱신은 `docs/FINAL_SIL_TEST_REPORT.md`, `docs/FINAL_SIL_ARCHIVE_MANIFEST.json`, `docs/test-results/final-sil/REPOSITORY_STATE.json` 3개에 한정한다. 기존 250개 시험 코드·Fixture·Frame/Payload·로그·하드웨어 자료는 byte 그대로 유지한다.
- 실제 자료 253개는 개인/팀 전용 브랜치에 보존되어 있다. [개인 보존 브랜치](https://github.com/kyu-choi/S32K344-Domain-controller/tree/archive/final-sil-20261130), [자료 추적 Issue #124](https://github.com/vehicle-domain-control-system/integrated-vehicle-control/issues/124). 각 최신 커밋은 원격 ref/PR head로 확인한다. 커밋 자신의 SHA를 같은 파일에 순환 기록하지 않는다.
- #125는 최종 develop 기준 텍스트 충돌 없음으로 확인했으며 OPEN·리뷰 대기다. 등록된 CI 결과는 없고 팀 최소 1명 리뷰가 필요하다. Codex는 Merge하지 않는다.
- 재현 README와 source baseline의 `5359ed06a6ef5439b7f4110a3f28bd205a40e75d`/당시 미병합 기술은 시험·보존 시점의 기록으로 유지한다. 현재 제품 병합 상태는 10.3절 및 원격 상태 Manifest를 적용하며, 시험 재현 경로나 Fixture를 최종 develop으로 임의 교체하지 않는다.
- 사용자 기존 index·제품 브랜치·Dirty Worktree·외부 Production을 유지했다. develop 직접 Push, Force Push, 제품 코드 수정, 신규/반복 시험, ARM/ESP-IDF 빌드 및 Flash/Debug는 0건이다.

### 10.7 기존 검증 소스와 최종 develop의 파일/Git blob 정합성

비교 대상 최종 SHA는 `0a9be66d02c3b05468a5df417c8b574e56b02ad6`다. Git tree/blob의 동일성과 로컬 CRLF→LF 정규화 내용의 동일성을 구분했다. 실제 파일별 차이·당시 내용 해시·최종 Git blob은 `REPOSITORY_STATE.json`의 `final_product_source_comparison`에 기록했다. 이 작업은 읽기 전용 소스 대조이며 시험을 실행한 것이 아니다.

| 범위 | 실제 대조 결과 | 적용 한계 |
|---|---|---|
| Domain `firmware/DOMAIN` | 기존 팀 기준 `5359ed06a6ef5439b7f4110a3f28bd205a40e75d`와 248/248 Git blob 및 전체 tree 동일 | 기존 팀 코드가 제품 병합 중 바뀌지 않았다는 근거 |
| Portable Network `firmware/network` | 기존 팀 기준과 283/283 Git blob 및 전체 tree 동일 | Dirty 시험 snapshot과의 차이는 아래 별도 적용 |
| ESP32 `firmware/ESP32` | #119 head `4b59965f...`와 120/120 Git blob 및 tree 동일. 보존한 시험 입력 106/106 LF 내용 일치 | 기존 로컬 `da982d6` 및 #119 정합 근거 유지. 신규 ESP-IDF/보드/통합 실행 없음 |
| Android `mobile` | #118 head `8b75fcce...`와 159/159 Git blob 및 tree 동일. 실제 시험 checkout `5978ca7`의 KT/KTS/XML 147/147 LF Git blob 일치 | #66을 통한 실제 develop 반영 확인. 실제 UI·BLE 및 신규 전체 앱 시험 아님 |
| Production Domain `src/` | 스캔 C/H 68개 중 팀 추적 67개 LF Git blob 일치 | **외부 Production `src/main.c`는 최종 develop 해당 경로에 없음**. 원본 byte SHA256 `0e3f03f6d44487ae394366077e3fb5e24b5154562a86120b960c31bb97f6e6e8`. Host SIL은 별도 stage entry를 사용하므로 Production bootstrap/Target 포함을 입증하지 않음 |
| Production bundled Network | C/H 103개 + `README.md`/`NETWORK_BUNDLE.txt` 2개 = 기존 105/105 파일 LF Git blob 일치 | 과거 bundle manifest의 source-state/commit 한계와 신규 Target 미빌드 유지 |
| 추가 E2E Network snapshot | 284개 중 254개 LF 내용 일치, 30개 차이 | 실제 보존한 SDK mock·진입/전송·owner·diagnostic·시험/CMake/문서 차이 포함. snapshot을 최종 develop 전체로 등치하지 않음 |
| 기존 Network snapshot | 283개 중 271개 LF 내용 일치, 12개 차이 | 기존 `net_domain_tx.c`, rear/event/slot 시험 및 구성/문서 차이 유지. 앞의 C/H 228 일치/5 차이 기록과 집계 대상이 다름 |
| Domain Git Host 입력 snapshot | 36개 중 21개 LF 내용 일치, 15개 차이 | result/state/coordinator/interface·board header·Host 구성/시험 차이. 해당 10/10을 최종 develop 전체 재실행 결과로 승격하지 않음 |

따라서 **대상 제품 PR의 팀 통합 완료**와 **기존 SIL/Host 증거의 제한된 검증 범위**를 함께 확정한다. Dirty snapshot과 외부 Production entry의 차이는 신규 제품 실패로 판정하지 않으며 숨기지 않는다. CIS/VSS 제품은 기존 별도 저장소/commit 기준을 유지하고 이 develop에 전체 포함됐다고 선언하지 않는다. `STAGED_E2E_PASS`, `HOST_INTEGRATION_PASS`, `BLOCKED`, `DEFERRED`, `BOARD_NOT_TESTED`, `BUILD_NOT_RUN`, `REPRODUCTION_NOT_RUN` 및 기존 수치/실제 Frame/Payload/재현 명령은 모두 유지한다.
