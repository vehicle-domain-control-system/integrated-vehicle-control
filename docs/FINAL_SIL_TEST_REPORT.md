# 전체 차량 관제 시스템 최종 구현 및 SIL 통합 시험 보고서

- 시험 기준일: 2026-11-30
- 적용 범위: 저전압 시연 시스템의 확보된 제품 소프트웨어 및 기존 PC 기반 SIL/Host 시험
- 작성 목적: 개발 기능, 실제 시험 경로, 설계에 부합한 범위와 미충족·보완 사항을 함께 확정한다.
- 이번 개편은 기존 시험 결과의 문서화이며 제품 코드 변경·신규 시험·반복 시험·빌드를 수행하지 않았다.

## 목차

1. [프로젝트 개요 및 핵심 결과](#section-1)
2. [ECU 간 통합 시험 경로 및 결과](#section-2)
3. [전체 시험 항목 및 결과](#section-3)
4. [정상 및 예외 상황 시험](#section-4)
5. [SR/SysRS 대비 최종 구현 현황](#section-5)
6. [설계 미충족 및 수정·보완 필요 사항](#section-6)
7. [미구현·부분 구현·연계 미완료·보류 기능](#section-7)
8. [실제 하드웨어 및 기타 미검증 범위](#section-8)
9. [소프트웨어 통합 시험 방법](#section-9)
10. [최종 개발 및 검증 판정](#section-10)

- [부록 A. 상세 시험 시나리오 및 통신 데이터](#appendix-a)
- [부록 B. 시험 재현 방법 및 의존성](#appendix-b)
- [부록 C. 공통 설계 문서 및 시험 근거](#appendix-c)

<a id="section-1"></a>
## 1. 프로젝트 개요 및 핵심 결과

### 1.1 한눈에 보는 개발·시험·설계 판정

Domain → ESP32 → 앱의 결과는 데이터 종류와 운용 조건에 따라 다르다. 환경·거리·탑승자 정보는 초기 연결 정보가 유효한 독립 시나리오에서 전달에 성공했다. CIS/VSS 자체 상태·오류 정보의 모바일 전달과 장시간 연속 운용은 미완료다.

| 기능군 | 구현 수준 | 실제 시험 결과 | 설계 대비 핵심 판정 |
|---|---|---|---|
| 센싱·후방 위험·음향 선택 | 관측·판단·통신·중재 제품 로직 구현 | CIS → Domain → VSS 단계별 통과 | 시험 범위 부합. 실제 센서·CAN·스피커·실시간성 미검증 |
| 센싱 정보의 앱 전달 | Gateway·Android 표시용 상태 처리 구현 | 초기 유효 연결의 11개 독립 시나리오에서 실제 BLE 데이터 72개 소비 | 해당 전달 시험 범위 부합. 전체 앱 상태 제공·연속 운용은 부분 부합 |
| CIS/VSS 상태·오류 모바일 전달 | 생성·Domain 처리 기반 존재, 전체 전달 연계 미완료 | 원본 정보 유효 시간 미설정으로 모바일 전달 차단 | 해당 모바일 상태·오류 전달 요구 미충족, 수정·보완 필요 |
| 장시간 전달·동일 세션 재연결 | 동작 상태 공급 연결 미구현, 연속 Context 유지 미완료 | 연속 전달 차단. 동일 세션 전체 재연결 미검증 | 연속 전달 요구 미충족. 재연결은 실행 근거 없어 미검증 |
| 차량 제어·자동 기능 | 요청·결과·등록·차단 기반은 부분 구현. BCM 제품 구현 확인 불가 | 실제 구동·완료 연계 미실행/차단 | 차량 실행 요구 미충족 또는 미검증. 보류·제외 기능과 구분 |
| 실제 하드웨어 전체 통합 | 실물 연계 환경 미완성 | 실제 통신·센서·MCU/RTOS·출력·Android 화면 미검증 | 실물 통합 성공을 선언하지 않음 |

구현 상태는 제품 로직의 완성 범위, 시험 결과는 실제 실행 경계의 관찰, 설계 대비 판정은 해당 요구 동작과의 비교다. 안전 차단이 정상 작동했다는 사실은 차단된 모바일 상태 전달이나 차량 제어 기능 자체의 성공을 뜻하지 않는다.

이 보고서에서 연결 정보(Context)는 등록·연결·세션·앱 활성 등 판단에 필요한 정보와 유효성을 뜻한다. 실제 하드웨어를 대신하는 시험용 구성(Mock)을 사용한 범위와 실기 시험을 구분한다. 전체 ECU 단일 연속 E2E나 모든 요구사항 충족률은 산출하지 않는다.

### 1.2 초기 목표와 최종 검증 범위

본 시스템은 사용자 요청과 차량 상태를 바탕으로 도어 잠금, 실내 공조, 조명, 창문 및 차량 경고를 관리하고, 센서·상태·처리 결과를 모바일 화면과 음향으로 제공하는 저전압 시연 시스템이다. 초기 SR/SysRS는 중앙 판단, 실행 ECU의 자체 보호, 관측값의 품질·최신성, 요청과 실제 완료 결과의 구분을 공통 원칙으로 정의한다.

적용 기준은 공통 저장소의 SR v0.46, SysRS v0.47, Network Interface v2 r1, Network SW Architecture 및 Domain·ESP32·MOBILE 관련 설계다. 실제 문서명·상태·경로는 부록 C에 정리했다. 설계 문서의 후보값·미확정 계약은 그대로 구분하며, 설계에 기능이 있다는 사실만으로 구현 또는 검증 완료를 인정하지 않는다.

팀 인원 감소로 센서, 각 ECU, CAN FD, UART, BLE, 스피커 및 액추에이터를 연결하는 실물 통합 환경을 완성하지 못했다. 이에 확보된 실제 제품 소프트웨어를 PC에서 실행하고, 물리 드라이버·센서 입력·시간 경계에 Mock/Fixture를 적용하는 SIL/Host 검증으로 전환했다.

최종 범위는 센싱 데이터 처리와 전달, 후방 위험 판단 및 음향 선택, 상태 표시용 데이터 생성, 원본 품질·AGE 관리와 안전 차단이다. BCM 실제 구동, 자동 공조·자동 잠금 해제 등 차량 실행 경로와 일부 상태 전달 계약은 완성하지 못했다. 이번 보고서는 기존 개별 시험, 후속 단계별 연계 시험, 최종 문서 검토의 순서를 유지하며 새로운 성공 결과를 추가하지 않는다.

### 1.3 시스템 구성과 역할

| 영역 | 초기 설계의 역할 | 실제 확인한 구현 및 경계 |
|---|---|---|
| Domain Controller | 차량 수준의 허용·중재, 상태·설정·요청·결과 관리, 자동 기능과 후방 위험 판단 | 상태 저장, 요청/명령/결과 관리, 관측 처리, 후방 위험·이벤트 및 게시 경로 구현. 일부 자동 정책·실행 노드 연계는 미완료 |
| Network | CAN FD/UART 프레이밍, 인코딩·디코딩, 수신 수용, 순서·품질·수명 관리, 포트 연결 | 실제 codec·admission·전달 경로를 Host에서 실행. 물리 CAN/UART와 모든 ECU 동시 동작은 미검증 |
| CIS | 실내 환경·탑승자 관측, 후방 거리 측정 및 유효성 제공 | 관측값 환산·품질·상태 처리와 CAN 생성 실행. 센서 드라이버와 Vision 원입력은 대체 입력 사용 |
| VSS | 중앙이 확정한 이벤트·위험 상태에 따른 음향 중재·선택 및 상태 제공 | 실제 입력·중재·Playback·Audio 요청·Health 실행. 음향 출력 경계는 Mock이며 실제 스피커 미검증 |
| ESP32 | MOBILE과 Domain 사이의 무선 게이트웨이, 단말 등록·현재 연결·Session·근접 정보 제공 | UART 해석·Context·게이트웨이·BLE Payload 생성 및 Session 차단 경로 구현. 실제 무선·자동 해제는 미검증/미완료 |
| MOBILE | 사용자 요청 생성, 상태·결과·경고 표시, 연결 관리 | Android Decoder·StateStore·DisplayProjector 및 요청/연결 기반 로직 존재. 실제 화면·단말 전체 연계는 미검증 |
| BCM | 도어·Fan·냉각/가열·실내 조명 실행, 완료 확인과 로컬 보호 | 확정된 BCM 제품 코드·실행 환경 미확보. Domain/Network의 DTO·상태·Result 소비와 Fixture 경계만 확인 |
| WINDOW | 창문 동작·위치 확인·Anti-Pinch | 설계 유지, 현재 구현·연결·통합 시험 보류 |
| EXTERIOR_LIGHT | 외부 조명 명령 실행·상태·보호 | 초기 요구에는 존재하나 현재 개발 범위에서 제외 |

다음 그림의 실선은 확보한 소프트웨어의 데이터 경로이며 물리 송수신 성공을 뜻하지 않는다. 점선은 실제 입력·출력 미검증 또는 실행 연계 미완료 구간이다. Network의 CAN/UART 표기는 codec과 전달 경계를 나타낸다.

```mermaid
flowchart LR
    SENSOR["실제 센서 / Raspberry Pi Vision"] -. "원입력 미검증" .-> CIS["CIS: 관측·품질 처리"]
    CIS -->|"관측 CAN Frame"| CAN["Network: CAN FD"]
    CAN -->|"수용된 관측·상태"| DOMAIN["Domain: 상태·위험·허용 판단"]
    DOMAIN -->|"VSS Warning"| CAN
    CAN -->|"확정된 위험 의미"| VSS["VSS: 중재·음향 선택"]
    VSS -->|"Status / Fault"| CAN
    DOMAIN <-->|"환경·후방·탑승자 / 초기 Context"| UART["Network: UART-M"]
    UART <-->|"실제 Frame 해석·생성"| ESP["ESP32: Gateway / Session"]
    ESP -->|"BLE semantic Payload: 파일 전달"| APP["MOBILE: Decoder / Store / Projector"]
    DOMAIN -. "One-shot 전체 연계 보류" .-> VSS
    DOMAIN -. "CIS/VSS Status 모바일 전달 차단" .-> ESP
    APP -. "실제 무선·단말 실행 미검증" .-> UI["Android 실기 UI"]
    VSS -. "Mock Audio 경계" .-> SPEAKER["실제 스피커"]
    DOMAIN -. "차량 실행·완료 연계 미완료" .-> BCM["BCM: 도어 / 공조 / 실내 조명"]
    DOMAIN -. "구현 보류" .-> WINDOW["WINDOW / Anti-Pinch"]
    DOMAIN -. "현 개발 범위 제외" .-> LIGHT["EXTERIOR_LIGHT"]
```

후방 위험의 소유자는 Domain이다. CIS는 거리와 품질을 제공하고, VSS는 확정된 위험 의미를 소비한다. MOBILE은 요청 생성과 표시를 담당하며 차량 동작 완료를 자체 추정하지 않는다. Network의 로컬 인계 성공인 `DOMAIN_IF_OK`도 ECU 수락·물리 전송·차량 완료를 뜻하지 않는다.

<a id="section-2"></a>
## 2. ECU 간 통합 시험 경로 및 결과

### 2.1 경로별 설계 동작과 실제 관찰

각 행의 시험 판정과 설계 판정은 명시된 구간에만 적용한다. 단계별 통과는 앞 단계가 실제 생성한 통신 데이터를 다음 제품이 소비했다는 뜻이며, 물리 링크나 모든 ECU의 단일 연속 실행을 입증하지 않는다.

| 시험 경로 | 설계에서 요구한 동작 | 실제 시험 입력 및 방법 | 실제 관찰 결과 | 시험 판정 | 설계 대비 판정 | 남은 수정·검증 |
|---|---|---|---|---|---|---|
| CIS → Domain → VSS, 후방 경고(E2E-01) | CIS가 거리·품질 제공, Domain이 위험 판단, VSS가 음향 선택·중단 | 실제 제품 로직에 100 → 60 → 30 → 60 → 100cm, 정상 미감지, 오류·무응답·가상 CAN 단절·새 관측 복구 입력 | CLEAR → CAUTION → EMERGENCY → CAUTION → CLEAR, 오류·단절 후 제한 종료 및 복구. Warning CAN 178개, 관찰 mask 1023/1023 | 단계별 통합 시험 통과(`STAGED_E2E_PASS`) | 시험 범위 부합 | 실제 센서·CAN FD·스피커·실시간 성능 미검증 |
| CIS → Domain → ESP32 → MOBILE, 환경·거리·탑승자(E2E-02) | 관측 수신·유효 상태 관리, Gateway 전달, 앱의 해석·표시 | 23.5°C·55%·300 lux, 거리 100/60/30cm, 탑승자 2/0명. 초기 유효 Context의 11개 독립 시나리오 | ESP32 생성 BLE Payload 72개(환경 12·탑승자 12·후방 48)를 Android Decoder·StateStore·DisplayProjector에서 표시용 상태로 처리 | 초기 Context 조건의 단계별 통과(`STAGED_E2E_PASS`) | 해당 센싱 전달 시험 범위 부합. 전체 연속 상태 제공은 부분 부합 | 실제 BLE·화면 미검증, 연속 운용 및 동일 세션 전체 재연결 미완료 |
| CIS Status/Fault → Domain → ESP32 → MOBILE | CIS 자체 상태·고장을 중앙과 앱에 제공 | E2E-02 입력에서 Status CAN `0x320` 19개 생성·전달, Domain 상태 처리 경로 확인 | `cisStatusTtlMs=0`에서 모바일 상태·오류 전달 차단. 센싱 Payload 72개와 구분 | 생성·전달 관찰 유지, 모바일 연계 차단(`BLOCKED`) | 해당 모바일 상태·오류 전달 요구 미충족 | 승인된 원본 정보 유효 시간(SOURCE_AGE TTL), 게시·만료·복구 정책과 앱까지의 전체 연계 확인 |
| VSS → Domain → ESP32 → MOBILE, Status/Fault(E2E-03) | 음향 서비스 상태·가용성·오류를 수신·저장 후 앱에 전달 | VSS 실제 생성 CAN `0x340` 50개: READY/FULL 31, PLAYING/FULL 13, FAULT/UNAVAILABLE 6 | Domain 수신·저장 성공. `vssStatusTtlMs=0`으로 조회 50회 차단, 해당 경로 UART/BLE 출력 0개 | VSS → Domain 부분 통합 통과(`HOST_INTEGRATION_PASS`). 이후 모바일 `BLOCKED` | 중앙 저장은 시험 범위 부합. 모바일 상태·오류 전달 요구 미충족 | 승인된 수명·상태 게시 정책, ESP32 중계, Android 처리 및 만료·복구 검증 |
| MOBILE 활성 정보 → ESP32 → Domain, 연결 정보(SIL-04) | 실제 앱 활성·등록·연결·Session 정보를 생성·수용하고 무효화 | 기존 Host Fixture의 APP_STATE 입력 경계, Context 생성·M_CONTEXT 처리, 불일치·변경·만료 및 근거 부족 주입 | 시험한 생성·전달·Domain 수용과 안전 차단 경계 통과 | Host 부분 통합 시험 통과(`HOST_INTEGRATION_PASS`) | 연결 정보 처리·안전 차단 로직 부분 부합 | 실제 Android 단말부터 BLE 전체 경로, 실제 등록·연결 확인, 연속 Context 유지 미검증 |
| Domain → ESP32 → MOBILE, 장시간 연속 Monitoring | 유효한 동작 상태와 Context를 유지하며 연속 전달·재연결 | 전체 CIS trace를 단일 Domain/ESP32 인스턴스에 연속 입력 | UART 17개·BLE 7개 이후 전달 정지. 초기 Domain Alive 750ms 만료. `alive_state` 공급 미연결과 Adapter의 주기 Alive 실행 범위 제한 | 연속 전달 `BLOCKED`. 동일 세션 전체 재연결은 차단 조건 하에서 미실행(`NOT_RUN`) | 연속 전달 요구 미충족. 동일 세션 전체 재연결은 미검증 | 주기적 동작 상태 공급 로직(Alive Provider) 연결, 유효 Context 유지·연속 운용·동일 세션 복구 검증 |

상태·오류 정보의 전달 제한은 기존 fail-closed 정책에 따른 정상 차단이다. 그러나 설계가 요구한 모바일 상태·오류 제공은 미완료이므로 미충족으로 판정한다. TTL 값을 임의로 넣으면 해결된다고 단정하지 않으며 수명·게시·중계·앱 처리 전체 계약과 검증이 필요하다. CIS의 19개는 생성·전달된 CAN 수이며, VSS의 50개와 같은 별도 저장 검증 수치로 확대하지 않는다.

### 2.2 모바일 센싱 정보의 독립 시나리오 11개

각 시나리오는 초기 연결 정보가 유효한 별도 Domain/ESP32 인스턴스를 사용했다. 하나의 CIS 실행에서 생성된 해당 구간의 실제 Payload를 Android 제품 코드로 소비했으며, 동일 Android 세션의 연속 운용·재연결 시험은 아니다. DisplayProjector는 앱 화면에 표시할 상태를 생성하는 모듈이며 실제 화면 렌더링과 구분한다.

| 번호 | 독립 시나리오 | 기존 입력·관찰 | BLE Payload 수 |
|---|---|---|---:|
| 1 | 정상 상태(`normal`) | 23.5°C, 55%, 300 lux, 후방 100cm, 탑승자 2명 | 6 |
| 2 | 주의 위험(`caution`) | 후방 60cm, 원본 AGE 보존·STALE 처리 | 7 |
| 3 | 긴급 위험(`emergency`) | 후방 30cm | 7 |
| 4 | 긴급에서 주의로 전환(`downgrade`) | 새 관측으로 후방 60cm | 7 |
| 5 | 위험 해제(`clear`) | 후방 100cm | 7 |
| 6 | 정상 미감지(`no_object`) | 후방 NO_OBJECT·거리 없음, 탑승자 존재=false·인원수=0 | 7 |
| 7 | 범위 밖 오류(`invalid`) | 잘못된 후방 값이 INVALID·값 없음으로 전달 | 7 |
| 8 | 센서 무응답(`no_echo`) | unusable/FAULT를 정상 값으로 바꾸지 않음 | 3 |
| 9 | 센서 복구(`recover`) | RECOVERING 후 새 유효 후방 60cm | 10 |
| 10 | CAN 복구 이후 새로운 관측(`restored`) | 가상 단절 이후 생성된 새 유효 관측 소비 | 11 |
| 11 | 최초 미수신(`initial_no_data`) | 초기 값 없음 유지. 0개 수신을 정상 값 전달 성공으로 취급하지 않음 | 0 |
| 합계 | 환경·탑승자·후방 표시용 상태 | 환경 12 + 탑승자 12 + 후방 48 | 72 |

<a id="section-3"></a>
## 3. 전체 시험 항목 및 결과

다음은 기존 실행 기록 전체의 시험군 단위 목록이다. 개별 시험을 합산해 전체 E2E 성공이나 요구사항 충족률을 계산하지 않는다.

| 시험 항목 | 실제 확인한 기능 | 시험 수치 | 시험 결과 | 설계 대비 검증 범위 |
|---|---|---|---|---|
| Domain 기본 기능 | 애플리케이션·인터페이스·보드 경계 회귀 | 10/10 | 단위 시험 통과(`UNIT_TEST_PASS`) | 시험한 로컬 상태·정책 경계. 공통 소프트웨어 전체의 새 실행 아님 |
| 상태 전달 | 상태 게시·유효성·만료·연결/Session 변경·도어/상태 조회 경계 | 16/16 | 부분 통합 통과(`HOST_INTEGRATION_PASS`) | 기본 7 + 추가 9개 시나리오의 전달·차단 범위 |
| 실제 Domain Context | 복사·불일치·변경·만료·중복·수용 제한 | 8/8 | `HOST_INTEGRATION_PASS` | 실제 제품 bridge 연결 구간 |
| 후방 위험 판단 | 100/400·401/700·701/1000mm 경계와 품질 처리 | 5/5 | `HOST_INTEGRATION_PASS` | 시험한 위험 정책 범위 부합, 실제 거리 측정 미검증 |
| VSS 단발성 이벤트 | 도어 결과 대체 입력, 발생 식별·재시도·만료·중복 | 5/5 | `HOST_INTEGRATION_PASS` | Event 생성/전달 기반. 실제 차량 이벤트 전체 연계와 구분 |
| Network C2 상태 슬롯 | 상태 저장 슬롯과 전달 경로 | 1/1 | `HOST_INTEGRATION_PASS` | 시험한 C2 경계. 공통 구성의 슬롯 5개와 구형 initializer 차이는 4.2절에 구분 |
| CIS RTD Mock | 시험용 센서/드라이버 환경의 Network·상태·오류 | 36/36 | 가상 하드웨어 경계 검증(`MOCK_VERIFIED`) | 실제 센서·RTD 하드웨어 실행 아님 |
| ESP32 Gateway | 통신 Frame·Gateway 기본 경계 | 2/2 | `HOST_INTEGRATION_PASS` | 시험한 Gateway 처리 부분 |
| ESP32 Adapter | 등록·Context·만료·안전 제한 | 6/6 | `HOST_INTEGRATION_PASS` | 시험한 Adapter·Fixture 부분 |
| ESP32 State Interop | 상태 데이터 상호운용 | 1/1 | `HOST_INTEGRATION_PASS` | 소프트웨어 상태 처리 구간 |
| Monitoring Core Interop | ESP32 Context → 실제 Domain 상태 게시 → ESP32 BLE Payload | 1/1 | `HOST_INTEGRATION_PASS` | 단일 Host 부분 경로. 장시간·실제 단말 전체 경로 아님 |
| VSS 제품 시험 | 입력·우선순위·Playback 요청·오류·설정 | 45개 그룹 / 132,998개 검사 조건 통과(45 groups / 132,998 checks), 0 failed | `MOCK_VERIFIED` | 실제 VSS 제품 로직과 Mock 출력 경계 |
| Android 단위 시험 | Decoder·저장·표시·연결 관리 등, 앱 내부 DEMO 포함 | 404/404 | `UNIT_TEST_PASS` | XML 32개, failure/error/skip 0. 전체 ECU 연결 시험 수 아님 |
| Android 추가 Payload 소비 | 실제 ESP32 생성 BLE 데이터 72개를 제품 표시용 상태로 처리 | 1/1 | `UNIT_TEST_PASS` | 초기 연결 조건의 센싱 정보 소비 |
| 기존 관리자 보조 회귀 | 환경·탑승자·Warning·Event manager | 4/4 | 기존 단위/Host 보조 결과 통과 | 해당 관리자 부분. 새로운 전체 통합 결과 아님 |
| 이전 연결 구성 보조 회귀 | 이전 bridge/dispatch/query 구성 | 7/7 | 기존 Host 보조 결과 통과 | 실제 Domain Context 8/8과 구분하며 최종 구성 검증으로 승격하지 않음 |

후방·Event·슬롯의 기존 묶음 11/11은 위 5/5 + 5/5 + 1/1과 같다. VSS checks는 assertion/build/config/tool 검사 조건 수이며 독립 시나리오 132,998개가 아니다. Android 404개와 추가 1개는 전체 405개 회귀 시험을 다시 실행한 결과가 아니다. 단계별 통합 경로의 판정은 2절, 상세 관찰과 데이터는 부록 A를 적용한다.

<a id="section-4"></a>
## 4. 정상 및 예외 상황 시험

### 4.1 제품 동작의 정상·오류·복구 경계

| 시험 상황 | 설계 기대 동작 | 실제 관찰 결과 | 판정 | 검증 한계 |
|---|---|---|---|---|
| 정상 환경 데이터 | 값·단위·품질을 보존해 상태 제공 | 23.5°C·55%·300 lux가 초기 유효 연결에서 앱 표시용 상태에 반영 | 해당 전달 시험 범위 부합 | 실제 측정 정확도·무선·화면 미검증 |
| 후방 위험 단계 변화 | 유효 거리로 주의·긴급 판단, VSS 우선순위 전환 | 100→60→30→60→100cm에 CLEAR·CAUTION·EMERGENCY·CAUTION·CLEAR | 단계별 통과, 시험 범위 부합 | 후보 정책 승인·물리 출력·실시간 성능 미검증 |
| 위험 해제 | 새 유효 CLEAR에서 위험 후보 제거·중단 | VSS stop 요청 후 `playback_present=0` | 시험 범위 부합 | 스피커 전기·음향 출력 종료 측정 아님 |
| 정상 미감지 | 유효한 미감지를 오류·무응답과 구분 | `NO_OBJECT`, 거리 없음, VSS idle. echo 38000us의 유효 응답 사용 | 시험 범위 부합 | 실제 센서의 미감지 정확도 미검증 |
| 탑승자 존재·인원 | 존재·인원·독립 품질 전달 | 탑승자 2명 및 존재=false/0명 표시용 상태 확인 | 전달 부분 부합 | 실제 영상 인식 구현·정확도 미확인 |
| 센서 범위 밖 오류 | 무효 값을 정상 위험으로 승격하지 않음 | OUT_OF_RANGE/INVALID 및 값 없음, non-OK warning 관찰 | 시험한 차단 동작 부합 | 실제 전기적 센서 고장 시험 아님 |
| 센서 무응답 | 미감지로 오인하지 않고 품질 저하 | no echo에서 NO_DATA/FAULT·unusable 처리 | 시험 범위 부합 | 물리 echo 수신·배선 미검증 |
| 최초 데이터 미수신 | 값이 없는 상태를 정상값으로 생성하지 않음 | 초기 store 값 없음·Payload 0개 유지 | 시험한 차단 동작 부합 | 정상 센싱 전달 성공으로 합산하지 않음 |
| 유효 시간 만료 | 과거 상태를 현재 정상으로 계속 표시하지 않음 | 기존 TTL/표시 freshness에 따른 상태 저하·게시 차단 | 시험한 관측 범위 부합 | Status/Fault TTL 계약과는 별개 |
| INVALID/STALE/NO_DATA | 원인·품질을 구분 | 환경·탑승자·후방의 상태 해석과 표시용 품질 처리 | 해당 Host/단위 시험 범위 부합 | 모든 ECU·값 조합의 전체 연계 아님 |
| 원본 AGE | 재전송·새 BLE 수신으로 과거 관측을 새로 만들지 않음 | 원본 AGE 609ms 보존, STALE 처리 및 시간 진행 후 정상 유지 차단 | 해당 시험 범위 부합 | 실제 ECU 시간 동기화·지연 실측 아님 |
| 통신 단절 | 입력 상실 시 제한 정책으로 안전 종료 | 가상 CAN 4000..4800 tick 단절, VSS 제한 종료 | 해당 경계 통과 | 물리 CAN bus-off·UART/BLE 단절 미검증 |
| 새로운 유효 관측·복구 | 새 관측으로만 유효 상태 복구 | FAULT→RECOVERING→새 측정 및 CAN 복구 후 CAUTION 재선택 | 시험 범위 부합 | 동일 앱 세션 전체 재연결 성공 아님 |
| 중복·역순 데이터 | 중복 실행·과거 데이터 정상 승격 금지 | 기존 Host에서 sequence·generation·중복/역순 수용·차단 검사 통과 | Host 시험 대상 부분 부합 | 모든 노드 동시 운용의 순서 보장 아님 |
| Sequence·시간 rollover | u32 경계에서도 수명·순서를 보존 | 기존 duplicate/expiry/rollover 경계 검사 통과 | Host 시험 대상 부분 부합 | MCU 시간·스케줄링 실기 미검증 |
| Queue 처리·만료 | 미제출 취소·만료, 제출 직전 AGE 반영 | 기존 UART queue/AGE/codec 및 `queued_revoke` 등 경계 확인 | Host 시험 대상 부분 부합 | 이미 Driver에 제출된 Frame의 취소를 보장한 결과 아님 |
| Context·Session 변경 | 다른 연결·세션·만료 근거의 재사용 금지 | `missing_session`·`session_change`·불일치·만료에서 제한 | 안전 차단 부분 부합 | 실제 단말 등록·장시간 Context 유지 미검증 |
| 인증 근거 부족 | 신뢰·실행 근거 부족 시 보호된 경로 제한 | unknown/stale/누락에서 admission 차단 | 차단 로직 시험 범위 부합 | 신뢰된 실기 인증·등록 성공 근거 아님 |
| 차량 제어 차단 | gate·권한 미충족에서 실제 제어 금지 | SessionReady=false와 제어 비활성 유지 | 차단 동작 부합, 차량 제어 기능은 미충족/미검증 | 실제 잠금·공조·조명·완료 피드백 없음 |
| VSS Warning | 중앙이 정한 현재 위험만 선택·중단 | 실제 Warning 소비·중재·전이·idle 확인 | E2E-01 시험 범위 부합 | 실제 스피커 미검증 |
| VSS One-shot | 발생 식별·중복·기한·중단 정책 적용 | 기존 Event 5/5와 VSS 제품 부분 시험 유지 | 처리 기반 부분 부합 | 추가 `0x160` 전체 소비·실제 차량 이벤트 연계 보류 |
| 상태·오류 전달 제한 | 유효한 Status/Fault를 앱까지 제공 | CIS/VSS의 TTL 미설정으로 모바일 전달 제한 | 차단은 정상, 해당 전달 요구는 미충족 | 승인된 수명·게시·중계·표시·복구 검증 필요 |

### 4.2 시험 환경 문제와 제품 기능 오류의 구분

다음은 기존 시험 당시의 환경·구성 오류와 처리 기록이다. 제품 기능 실패, 미구현 계약, 시험 인프라 문제를 구분하며 이번 개편에서 오류 수정이나 재실행을 하지 않았다.

| 항목 | 기존 관찰·처리 | 분류와 판정 |
|---|---|---|
| Windows 경로 | 긴 object/dependency 경로로 구형 전체 Host build 제한 | 필요한 최소 target·짧은 build 경로 사용. 전체 구형 환경의 성공으로 확대하지 않음 |
| 구형 initializer | VSS 상태 슬롯 추가 전 4개 초기화와 5개 계약이 불일치해 `-Werror` | 보존된 시험 구성의 호환성 문제. 공통 시험 구성의 슬롯·source 연결 수정과 구분 |
| 등록된 CTest 실행 파일 미생성 | `EXCLUDE_FROM_ALL`로 6개 Fixture가 등록만 되고 기본 build에는 없음 | 해당 Adapter 6/6과 core 1/1의 실제 실행을 구분; 미실행을 PASS로 변경하지 않음 |
| 실제 bridge 선택 | 이전 시험 스크립트가 다른 bridge/owner를 선택 | 실제 Domain 제품 bridge로 Context 8/8, owner와 core 1/1 확인. 이전 7/7은 보조 결과 |
| VSS Clock 연결 | 초기 Adapter가 부팅 전 Frame을 같은 수신 시각에 몰아 관찰 mask 1021/1023 | 시험용 Clock 매핑만 수정해 간격 보존 후 기존 실행에서 1023/1023 확인 |
| Host 링크·도구 | `net_load_traffic.c` 의존성, MinGW `timespec_get` 부재, ESP_LOG variadic macro 모드 | 시험 CMake/Adapter만 연결. benchmark는 `clock()`로 대체하고 제품 시간은 기존 HAL Mock 유지 |
| 시험 선택 오류 | 최초 `cis_node_` 선택이 0개 | 해당 결과 제외 후 실제 `^cis_node\.`로 36/36 확인 |
| 권한·환경 설정 | 첫 ESP32 빌드의 환경 권한 문제 | 당시 같은 명령의 유효 실행 결과와 구분. 제품 기능 오류로 판정하지 않음 |

실행한 제품 기능 시험에서 FAIL은 발견되지 않았다. 그러나 차단·미실행·보류·실기 미검증 구간을 포함하여 전체 제품에 오류가 없다고 선언하지 않는다.

<a id="section-5"></a>
## 5. SR/SysRS 대비 최종 구현 현황

### 5.1 구현 상태·실제 시험 결과·설계 대비 판정

구현 상태는 제품 로직의 존재와 완성 범위를, 검증 상태는 실제 실행한 경계와 관찰 결과를 나타낸다. 아래 요구사항 범위는 추적할 기능군이며, 나열한 요구사항 전체의 충족이나 검증 완료를 뜻하지 않는다. 해당 시험의 입력·종료점과 미검증 조건을 함께 적용한다.

| 구현 상태 | 의미 |
|---|---|
| 구현 완료 | 명시한 모듈·기능 경계의 제품 로직 확인. 시스템 전체 실행·실기 검증과 별개 |
| 부분 구현 | 기반 로직 또는 일부 처리만 존재 |
| 구현 후 수정·보완 필요 | 제품 로직은 있으나 운용 계약·구성·연속 동작 보완 필요 |
| 미구현 | 검토한 제품 범위에서 해당 기능 또는 연결이 구현되지 않음 |
| 연계 미완료 | 양단의 일부 로직이 있어도 전체 흐름을 완성하지 못함 |
| 구현 확인 불가 | 제품 코드·구성·실행 근거를 확보하지 못해 구현 유무를 확정할 수 없음 |
| 개발 보류 | 초기 설계는 유지하되 현재 구현·연계를 진행하지 않음 |
| 개발 범위 제외 | 초기 요구를 삭제하지 않고 현재 개발 대상에서 제외 |

| 검증 상태 | 한글 의미와 적용 범위 |
|---|---|
| `STAGED_E2E_PASS` | 단계별 SIL 통합 시험 통과. 명시된 시간·Context·가상 경계에서 실제 생성 데이터를 다음 제품이 소비 |
| `HOST_INTEGRATION_PASS` | 부분 통합 시험 통과. Host에서 연결한 제품 모듈 구간에 한정 |
| `UNIT_TEST_PASS` | 단위 시험 통과. 개별 로직·상태 처리 범위 |
| `MOCK_VERIFIED` | 가상 하드웨어 경계 검증. 실제 센서·통신·출력 성공을 뜻하지 않음 |
| `BLOCKED` | 필요한 계약·구현·의존성 부족으로 시험 또는 연계 차단 |
| `DEFERRED` | 현재 지원 범위에서 시험 또는 기능 연계 보류 |
| `FAIL` | 실제 실행한 시험에서 실패 확인 |
| `NOT_RUN` | 해당 시험 미수행 |
| `BOARD_NOT_TESTED` | 실제 하드웨어 미검증 |
| `BUILD_NOT_RUN` | 최종 소프트웨어 기준의 신규 Target 빌드 미수행 |
| `REPRODUCTION_NOT_RUN` | 경로를 정리한 재현 환경·스크립트를 실행하지 않음 |


| 설계 대비 판정 | 의미 |
|---|---|
| 시험 범위 부합 | 실제 시험한 동작이 기존 설계 의도와 일치. 개별 요구사항 전체 충족을 뜻하지 않음 |
| 부분 부합 | 일부 기능 또는 명시된 조건에서만 설계 동작을 확인 |
| 미충족 | 설계가 요구한 기능·실행·전달 연계가 미완료 |
| 미검증 | 실제 시험을 하지 않아 충족 여부 판단 불가 |

예를 들어 VSS 상태의 Domain 저장은 시험 범위 부합이지만 모바일 전달은 미충족이다. 그 경로가 fail-closed로 안전하게 차단됐다는 시험 결과는 모바일 전달 요구의 충족 판정과 다르다.

### 5.2 기능별 구현·시험·설계 판정

첫 열은 구현 상태, 시험 결과 열은 실제 실행 결과, 설계 판정 열은 요구 동작과의 비교다. 요구사항 범위를 나열한 것은 추적 대상 기능군을 표시한 것이며 모든 개별 요구의 검증 완료를 뜻하지 않는다. 관련 SIL/E2E ID는 2·3절과 부록 A를 적용한다.

| 구분(구현 상태) | 기능 | 관련 설계 문서·요구사항·초기 목표 | 실제 구현 범위 | 시험 결과 | 설계 대비 판정 | 필요한 조치 |
|---|---|---|---|---|---|---|
| 구현 완료: 상태 저장·조회 경계 | 중앙 상태 관리 | SR 제11절 / SysRS 제2·3절; COM-SYS-QLT-001, COM-SYS-CTR-002. 목표: 관측·차량 상태와 품질을 중앙에서 관리 | VehicleStateManager와 상태/관측 binding, snapshot 관리 | SIL-01/03/05, E2E-03의 Host 시험 대상 부분 검증 | 시험 범위 부합: 상태 저장·품질 처리 | 실제 ECU 상태 입력, 모든 기능·값 조합 |
| 부분 구현 / 차량 완료 연계 미완료 | 요청·명령·결과 | SR 제11절 / SysRS 제2·3절; COM-SYS-REQ-001~003. 목표: 동일 요청 식별, command와 결과 연결, 기한 관리 | RequestManager·CommandManager·ResultManager·Coordinator와 local admission | SIL-07 및 관련 Host 회귀 부분 통과 | 부분 부합: 처리 기반. 실제 차량 완료 연계 미충족 | BCM 실제 수락·구동·완료, 전체 기한 적합성 |
| 구현 완료: 시험한 현재 위험 정책 | 후방 위험 판단 | SR 제11절 / SysRS 제2·3절; COM-SYS-REAR-001~007. 목표: 유효 거리로 주의·긴급·해제 판단 | VssWarningManager, 품질·순번·age 기반 판단과 Warning 게시 | SIL-02, E2E-01/02 단계별 시험 대상 부분 검증 | 시험 범위 부합: 해당 위험 정책·전이 | 후보 정책의 적용 승인, 실제 센서·CAN·음향 |
| 구현 완료: 시험한 codec·수용·전달 경계 | Network 통신 | SR 제11절 / SysRS 제2·3절, Network Interface v2 r1; COM-SYS-REQ-001~003, COM-SYS-QLT-001, COM-SYS-MON-001. 목표: 의미·원본 정보를 보존하는 CAN FD/UART 전달 | CAN/UART encoder·decoder, CRC, 수신 수용, 큐·순서·수명 관리 | SIL-01~06, CIS RTD Mock 및 E2E-01~03 | 시험 범위 부합: 시험한 생성·해석·수용 경계 | 후보 ABI/시간 계약 정합, 물리 링크·전체 동시 운용 |
| 구현 완료: 관측 처리·전달 경계 | CIS 환경 | SR 제6절 / SysRS 제5절; CIS-SYS-FUN-008~013/020~026. 목표: 온도·습도·조도 및 독립 품질·최신성 제공 | 실제 env/lux 처리, 오류·만료·복구, CAN 생성 | SIL-01/05, E2E-02의 해당 관측 부분 검증 | 시험 범위 부합: 값 환산·품질·전달 | 실제 측정 정확도·물리 드라이버·전 값 조합 |
| 구현 완료: 환산·품질·상태 경계 | CIS 후방 거리 | SR 제6절 / SysRS 제5절; CIS-SYS-FUN-014~015/020~026. 목표: 거리 측정값과 유효성 제공 | echo/no echo 입력 처리, OUT_OF_RANGE·NO_OBJECT·복구 구분 | SIL-02, E2E-01/02 | 시험 범위 부합: 거리·품질·상태 처리 | 실제 HC-SR04 타이밍·정확도 |
| 부분 구현 / 실제 인식 구현 확인 불가 | CIS 탑승자 | SR 제6절 / SysRS 제5절; CIS-SYS-FUN-003~007/027. 목표: 존재·인원수·신뢰성 제공 | Vision 결과의 UART-C 해석·관측 처리·CAN 전달 | SIL-03, E2E-02의 상태 전달 부분 검증 | 부분 부합: 상태 전달. 실제 인식 미검증/구현 확인 불가 | 실제 Raspberry Pi 영상 인식·카메라·전체 정확도 |
| 구현 완료: 의미 수용·중재·음향 선택 경계 | VSS Warning | SR 제8절 / SysRS 제7절; VSS-SYS-FUN-001~020/042~044, VSS-SYS-INT-004~006. 목표: 확정 위험의 우선순위·후방 전이·중복 처리 | 실제 Input/Store/Policy/Playback/Audio 요청 | SIL-02/06, E2E-01 및 기존 VSS Host 시험 대상 부분 검증 | 시험 범위 부합: 후방 음향 선택·중단 | 실제 스피커, 모든 음원·성능·실기 중재 |
| 부분 구현 / 이벤트 연계 미완료 | VSS One-shot | SR 제8절 / SysRS 제7절; VSS-SYS-FUN-011/028~032/039~041. 목표: 이벤트에 따른 단발성 음향, 기한·중복 관리 | Domain Event, VSS 단발성 소비 및 BCM Result Fixture | SIL-06 부분 통과, 추가 `0x160` 연결 `DEFERRED` | 부분 부합: 단발성 기반. 실제 입력·전체 소비 연계 미충족 | 실제 BCM·차량 사용 시작/종료 이벤트 공급 |
| 구현 후 수정·보완 필요 | VSS 상태·Fault | SR 제8절 / SysRS 제7절; VSS-SYS-FUN-021. 목표: 동작·서비스 수준·오류 제공 | 실제 Status 생성과 Domain 저장 | E2E-03 저장까지 `HOST_INTEGRATION_PASS` | Domain 저장 시험 범위 부합. 모바일 상태·오류 전달 미충족 | SOURCE_AGE TTL·모바일 전달 `BLOCKED` |
| 구현 완료: 시험한 Gateway 기반 / 연속 운용 보완 필요 | ESP32 Gateway | SR 제7절 / SysRS 제3.2.8절, Network Interface v2 r1; COM-SYS-AUT-001~002, COM-SYS-DK-001. 목표: 단말·Session 확인, BLE↔UART 의미 중계 | Parser·Gateway·Context metadata·queue·BLE Payload 생성 | Gateway/Adapter/Interop 및 E2E-02의 부분 검증 | 부분 부합: 시험한 게이트웨이 경계 | 실제 BLE/UART·등록 저장소 실기·연속 Context |
| 부분 구현 / Auto Unlock 연계 미완료 | Digital Key | SR 제7·11절 / SysRS 제3.2.6·6절; COM-SYS-DK-001~004, MB-SYS-DK-001~006. 목표: 등록·연결·새 접근 근거에 따른 자동 해제 | 등록·Session·요청 차단 기반, UNKNOWN/NO_DATA 근접 처리 | SIL-07 안전 차단 부분 검증, 실제 성공 `BLOCKED` | 부분 부합: 등록·차단 기반. Auto Unlock 전체 요구 미충족 | 신뢰된 근접 이력·차량 조건·BCM 완료 |
| 구현 완료: Decoder·저장·표시용 상태 경계 | MOBILE 표시 | SR 제7절 / SysRS 제6절; MB-SYS-DSP-001~005, MB-SYS-SEM-001~002/007~008. 목표: 수신 상태·품질·원본 age 표시 | MessageCodec·StateStore·DisplayProjector·FreshnessEvaluator | Android 단위 시험 및 E2E-02 Payload 소비 | 부분 부합: 표시용 상태 처리. 실제 화면 미검증 | 실제 UI·BLE 수신·단말 lifecycle |
| 부분 구현 / 보호된 차량 경로 연계 미완료 | MOBILE 요청·조회 | SR 제7절 / SysRS 제6절; MB-SYS-REQ-001~012, MB-SYS-CON-001~006. 목표: 인증된 요청, 결과 구분, 복구 후 최신 상태 확인 | 요청·결과·연결 관리, 안전 조건에 따른 제어 차단 | SIL-04/07 및 단위 시험 대상 부분 검증 | 부분 부합: 요청·연결 기반. 보호된 Query/Result·제어 연계 미충족 | 실제 보호된 Query/Result·장시간 재연결·차량 완료 |
| 구현 확인 불가: BCM 제품 미확보 | BCM 도어 | SR 제5절 / SysRS 제4절; BCM-SYS-CMD-001~006, BCM-SYS-DL-001~009. 목표: 잠금/해제 실행 및 목표 상태 확인 | Domain/Network의 명령·상태·결과 기반만 확인 | SIL-06/07의 Fixture 경계만 검증, 실제 실행 `BLOCKED` | BCM 자체 구현·실기 미검증. 전체 차량 실행 연계 미충족 | BCM 제품·물리 잠금/개폐·완료 결과 |
| BCM 구현 확인 불가 / 중앙 자동 정책 연계 미완료 | BCM 공조·자동 제어 | SR 제5절 / SysRS 제4절; BCM-SYS-CL-001~008, COM-SYS-CTR-001. 목표: Fan·냉각/가열·목표 온도·자동 중재 | 요청·DTO·상태 전달 기반, 완성된 자동 공조 흐름 미확인 | 실제 실행 `NOT_RUN`/`BLOCKED` | 실행 제품 미검증. 자동 제어·피드백 전체 연계 미충족 | 정책·피드백·Fan/온도 장치·로컬 보호 |
| 구현 확인 불가 / 실행 연계 미완료 | BCM 실내 조명 | SR 제5절 / SysRS 제4절; BCM-SYS-AL-001~007. 목표: 알림·밝기·색상 적용과 확인 | Domain/Network 조명 인터페이스와 상태 소비 기반 | 실제 적용·점등 `NOT_RUN` | 실행 제품 미검증. 실제 적용·완료 연계 미충족 | BCM 제품·적용/실제 점등 구분 |
| 개발 보류 | WINDOW | SR 제9절 / SysRS 제8절; WIN-SYS-CMD-001~008, WIN-SYS-MOT-001~007, WIN-SYS-AP-001~007. 목표: 이동·위치·끼임 보호 | 메시지·인터페이스 설계 유지 | `DEFERRED`, 실기 `BOARD_NOT_TESTED` | 현재 요구 기능 미충족(개발 보류), 실기 미검증 | 실행 ECU·모터·위치·Anti-Pinch 전체 연계 |
| 개발 범위 제외 | EXTERIOR_LIGHT | SR 제10절 / SysRS 제9절; ELS-SYS-CMD-001~007, ELS-SYS-OUT-001~007. 목표: 외부 조명 명령·상태·보호 | 초기 설계는 보존, 현재 적용 조명은 BCM INTERIOR_LIGHT | `DEFERRED`/`NOT_RUN` | 현재 요구 기능 미충족(개발 범위 제외) | 해당 기능 완료 또는 요구 충족으로 취급하지 않음 |
| 구현 완료: 시험한 관측 경계 / Status 보완 필요 | 공통 품질·최신성 | SR 제11절 / SysRS 제2·3절; COM-SYS-QLT-001, COM-SYS-MON-001, MB-SYS-SEM-007~008. 목표: 원본 품질·시점·순서 및 표시 만료 | generation·sequence·AGE 보존, 수신 반복으로 원본 갱신 금지 | SIL-05, E2E-01~03 해당 경계 부분 검증 | 시험 범위 부합: 관측 품질·AGE. Status 계약은 별도 미완료 | Status TTL 및 모든 source 정책 |
| 구현 완료: 확인한 차단 경계 | 공통 안전·오류 | SR 제11절 / SysRS 제2·3절; COM-SYS-AUT-001~002, COM-SYS-CTR-003. 목표: 인증·품질·실행 보호 분리, 실패 시 안전 제한 | 누락·만료·불일치에서 차단, 기능 gate 기본 비활성 | SIL-07 및 오류 경계 부분 검증 | 시험 범위 부합: 시험한 안전 차단. 차단된 기능 성공 아님 | 실제 BCM 자체 보호·전기적 차단·MCU 실시간성 |
| 구현 후 수정·보완 필요 / 모바일 연계 미완료 | CIS Status/Fault 모바일 전달 | SR 제6·7.4절 / SysRS 제5·6절; CIS-SYS-FUN-020~026, MB-SYS-SEM-006. 목표: 자체 상태·오류 제공 | Status 0x320 생성·Domain 처리 입력. cisStatusTtlMs=0 | 19개 생성·전달 관찰 유지; 모바일 BLOCKED | 해당 모바일 상태·오류 전달 요구 미충족 | 승인된 원본 유효 시간·게시·중계·앱 상태·만료·복구 전체 확인 |
| 미구현: 운영 구성의 Alive 공급 연결 / 연속 운용 보완 필요 | 장시간 연속 Monitoring | SR 제7.7절 / SysRS 제3.2.8·6절; COM-SYS-MON-001, MB-SYS-CON-004. 목표: 지속 상태·연결 유지 | 초기 Context 기반 전달은 구현, 주기적 실제 상태 공급 연결 없음 | 연속 입력에서 UART 17/BLE 7 이후 BLOCKED | 연속 전달 요구 미충족. 동일 세션 재연결 미검증 | Alive Provider·Context 유지 연결과 연속 운용·재연결 검증 |
| 미구현: 확보된 범위의 자동 환기 실행 연결 | 자동 환기 | SR 제11.4절 / SysRS 제3.2.5절. 목표: 사용·이탈·환경·실행 피드백에 따른 환기 | 관측·인터페이스 기반은 있으나 완성된 자동 실행 경로 없음 | 실제 실행 NOT_RUN/DEFERRED | 해당 실행 연계 요구 미충족 | 정책·필수 관측·실행 ECU·피드백 연결 확인 |
| 부분 구현 / 실제 입력 연계 미완료 | 차량 사용 시작·종료 안내음, 잔류·이탈 경고 | SR 제8·11.3절 / SysRS 제3.2.4·7절; VSS-SYS-FUN-028~029/034. 목표: 실제 차량 상황의 음향·경고 제공 | 단발성·경고 소비 기반과 일부 이벤트 처리만 확보 | SIL-06은 확보된 Fixture에 한정, 실제 발생 경로 NOT_RUN/DEFERRED | 기반 부분 부합, 실제 발생·전체 연계 미충족 | 승인된 사용/이탈·위험 생성원과 중재·이벤트 소비 연결 |


구현을 확인하지 못한 BCM·영상 인식 등은 다른 담당 영역 전체의 미구현으로 단정하지 않는다. WINDOW·끼임 방지와 EXTERIOR_LIGHT의 보류·제외는 초기 설계 요구 자체를 삭제한 것이 아니다. 소스 식별과 공통 제품 코드 사이의 상세 차이는 기존 Manifest 및 기술 근거에서 유지한다.

<a id="section-6"></a>
## 6. 설계 미충족 및 수정·보완 필요 사항

연속 상태 전달과 CIS/VSS 상태·오류 모바일 제공의 미완료는 해당 설계 요구 미충족이다. 통신 후보 계약·펌웨어 구성·미실행 검증도 구분하여 다음에 필요한 보완으로 기록한다. 이번 작업에서 제품 소스·설정·계약을 수정하거나 해당 검증을 실행하지 않았다.

### 6.1 주기적 동작 상태 공급 로직과 장시간 Monitoring

| 항목 | 현재 구현 상태 | 발견된 문제 | 시스템 영향 | 필요한 수정 또는 검증 | 관련 영역 |
|---|---|---|---|---|---|
| Alive provider | Context·Gateway·Publisher 경로 존재 | `NetDomainBoard_C2Config()`가 `alive_state`를 설치하지 않음. `alive_value()`는 INIT/NO_DATA로 대체 | 초기 유효 Context 이후 정상 연속 상태 전달을 보장하지 못함 | 주기적 동작 상태 공급 로직(Alive Provider)의 계약·연결 및 연속 운용 검증 | Domain / Network / ESP32 |
| 초기 구간과 연속 구간 | 초기 유효 Context의 독립 시나리오 전달 통과 | 전체 입력을 단일 Domain/ESP32 인스턴스에 공급하면 초기 Alive 750ms 만료 후 보호 Payload 전달 제한 | 연속 Monitoring `BLOCKED`, 동일 세션 전체 재연결은 차단 조건 하에서 미실행·미검증 | 실제 Alive·Context 갱신, 단절/복구 시 동일 세션 동작 확인 | Domain / ESP32 / MOBILE |

시험 Adapter가 주기 Alive 서비스 전체를 구동하지 않는 제한도 있다. 그러나 서비스만 연결해도 provider 부재 시 INIT/NO_DATA가 생성되므로, READY를 반복 주입해 해결된 것으로 처리하지 않았다.

### 6.2 CIS/VSS 상태·오류 모바일 전달과 원본 정보 유효 시간(SOURCE_AGE TTL)

| 항목 | 현재 구현 상태 | 발견된 문제 | 시스템 영향 | 필요한 수정 또는 검증 | 관련 영역 |
|---|---|---|---|---|---|
| VSS Status/Fault | 실제 CAN 50개 생성·Domain 저장 | `vssStatusTtlMs=0`에서 `DomainIf_QueryGetVssStatus()`가 NOT_AVAILABLE | 50회 조회 모두 차단, UART/BLE 출력 0개 | 승인된 Status SOURCE_AGE TTL 및 상태 게시·만료·복구 정책 확정 | VSS / Domain / ESP32 / MOBILE |
| CIS Status | 실제 `0x320` CAN 19개 생성·전달 | `cisStatusTtlMs` 미설정 | 환경·탑승자·후방 Payload 외 Status/Fault 모바일 경로 미완료 | CIS Status의 원본 수명·품질·전달 정책 확정 | CIS / Domain / MOBILE |

이는 기존 fail-closed 정책의 결과다. 안전 차단 자체는 정상이나 요구된 모바일 전달은 미충족이다. 수신·저장 성공을 모바일 전달 성공으로 승격하지 않았고, wire/display의 메시지 timeout을 Domain 원본 TTL로 대신 적용하지 않았다. 승인된 수명뿐 아니라 게시·원본 품질·만료/복구·ESP32 중계·Android 해석 및 표시용 상태 처리까지 확인해야 한다. TTL을 임의로 양수로 바꾸면 해결된다고 단정하지 않는다.

### 6.3 Network 설계와 실제 구현의 정합성

| 항목 | 현재 구현 상태 | 발견된 문제 | 시스템 영향 | 필요한 수정 또는 검증 | 관련 영역 |
|---|---|---|---|---|---|
| M_CONTEXT | read-only 구성 200ms 갱신, Domain Context lease 750ms | 공통 UART-M 후보는 100ms/300ms | 같은 이름의 시간값을 혼용할 수 없음 | 양단 적용 프로필·전송 주기·수용 기한 정합 확정 | Network / Domain / ESP32 |
| M_DOMAIN_ALIVE | 공통 후보 250ms/750ms, 실제 상태 공급 미연결 | 유효 Alive 근거 부재 | 연속 Context/Monitoring 제한 | 실제 상태 생성·품질·송신/수신 연결 확인 | Domain / Network |
| Status 수명 | 상태 생성·저장 구현 | 공통 메시지 1000ms/3000ms와 SOURCE_AGE TTL은 서로 다른 계약 | 임의 TTL 적용 시 과거 상태를 정상으로 오인 가능 | Status 원본 수명과 게시·표시 timeout 분리 확정 | Domain / Network / MOBILE |
| 명령 수용·만료 | 요청/결과와 기한 처리 기반 존재 | 기존 매핑 검토의 CAN 200ms와 SysRS 1초 기준 차이 | 전체 명령 적합성 미확정 | 수용 마감·최초 응답·최종 결과·목표 유지 기한을 구분 | Domain / Network / BCM |
| Digital Key 근접 | Proximity UNKNOWN/NO_DATA와 안전 차단 | 현 M_CONTEXT만으로 제안된 `far_run_ms` 새 접근 근거를 충족하지 못함 | Auto Unlock 비활성 | 신뢰된 등록·Session·FAR→NEAR 관측 계약 및 BCM 확인 | ESP32 / Domain |
| 공통 C2/Adapter | 실제 시험은 Vehicle Types v0.2 / Domain Interface v0.5 사용 | 공통 문서의 v0.3/v0.6은 후보이며 일부 binding·ABI가 미확정 | 후보 선언만으로 실제 적용 완료 판단 불가 | 실제 헤더·함수 원형·양단 metadata 변환 대조 | Domain / Network / ESP32 |
| 공유 Permission·Source | 품질·age를 유지하는 안전 제한 기반 | Power/Operation/Alive의 공동 생성원·순번·수명 합성과 일부 조도 정책 미확정 | 미확정 근거로 정상 허용 불가 | 원 소유자·Quality·AGE·generation의 합성 계약 확정 | Domain / CIS / Network |

Network Interface의 `PROPOSED_DESIGN`, `WIRE_PROPOSED`, `BINDING_OPEN`, `POLICY_OR_CONTRACT_OPEN` 등은 후보·연결·정책 제한이다. 과거 Network 설계 초안 v0.1은 이력 문서이며 현재 wire 규범으로 사용하지 않는다. 실제 시험의 `M_CONTEXT` 38B Payload/48B Frame과 `M_CIS_OCCUPANT` 45B 계약은 유지하되, 이 시험으로 모든 후보 필드·미확정 BLE 프로파일을 승인한 것은 아니다.

### 6.4 실제 펌웨어 실행 환경

| 항목 | 현재 구현 상태 | 발견된 문제 | 시스템 영향 | 필요한 수정 또는 검증 | 관련 영역 |
|---|---|---|---|---|---|
| 시험 소스와 공통 제품 구성 | Domain/Network/ESP32/MOBILE의 확보된 대상 코드가 공통 저장소에 반영됨 | 시험에 사용한 Network 구성에는 RTD mock·entry/전송·owner·diagnostic·시험/CMake 차이가 있고 Domain Host 입력에도 result/state/coordinator/interface 차이가 있음 | 기존 결과를 공통 소프트웨어 전체의 신규 시험으로 확대할 수 없음 | 보존된 정확한 소스 구성·Fixture를 적용하고 파일 수준 차이를 확인 | 전체 소프트웨어 |
| Domain 진입점·초기화 | 실제 Domain Runtime·Application Entry 및 외부 제품 프로젝트의 통합 진입점 존재 | 외부 제품 프로젝트의 `src/main.c`가 공통 제품 소스의 해당 위치에 없음 | 완전한 펌웨어 진입·초기화 및 Target 포함을 공통 소스만으로 입증하지 못함 | 실제 운용 진입점·소스 포함·provider·초기화 구성을 확인 | Domain |
| 운용 기본값과 Fixture | Fixture에서 시험 대상 기능을 제한적으로 활성화 | 기본 구성은 `cisOccupantEnabled=false`, `permissionCoordinatorEnabled=false`, 하드웨어 gate/진단 승인 비활성 | 관측 처리의 SIL 성공이 기본 펌웨어에서 해당 기능의 활성 운용을 뜻하지 않음 | 실제 적용 범위·허용 근거·설정 확인 | Domain / ESP32 |
| Target·보드 실행 | 과거 ARM/ESP-IDF 빌드 이력만 존재 | 최종 공통 소프트웨어의 새 Target 빌드·보드 초기화·통신 활성화 미검증 | `BUILD_NOT_RUN` 및 `BOARD_NOT_TESTED` 유지 | 실제 포함 소스·빌드·보드 실행 근거가 별도로 필요 | Domain / ESP32 / 보드 |

시험 소스와 공통 제품 코드의 상세 차이는 기존 상태 Manifest에서 관리한다. 이 차이를 숨기거나 새 제품 기능 FAIL로 임의 판정하지 않는다. 이전 코드의 보조 시험과 실제 사용한 제품 소스를 연결한 시험도 구분한다.

<a id="section-7"></a>
## 7. 미구현·부분 구현·연계 미완료·보류 기능

| 기능 | 구현 상태 | 확보한 기반 또는 미확보 내용 | 검증 상태 |
|---|---|---|---|
| BCM 자체 실행·차량 제어 | 구현 확인 불가 / 연계 미완료 | 확정 BCM 제품 코드·실행 환경 미확보. 인터페이스·상태·Result Fixture만 확보 | 실제 ECU 실행 `BLOCKED`, 구동 `BOARD_NOT_TESTED` |
| 도어 잠금·해제 전체 경로 | 부분 구현 / 연계 미완료 | 요청 식별·명령·결과·차단 기반 존재. 실제 BCM 수락·잠금/개폐·완료 근거 없음 | 실제 성공 `BLOCKED` |
| Digital Key Auto Unlock | 부분 구현 / 연계 미완료 | 등록·Session 기반 존재. 신뢰된 FAR→NEAR 이력·차량 상태·BCM 확인 미충족 | 안전 차단 부분 검증, 성공 `BLOCKED` |
| 자동 공조·Fan·온도 제어 | 연계 미완료 / 실행 코드 구현 확인 불가 | 확보한 중앙 제품 범위에서 자동 공조의 완성된 정책→실행 연결 미확인. BCM 제품 미확보 | `NOT_RUN`/`BLOCKED` |
| 실내 조명 제어 | 부분 구현 / BCM 구현 확인 불가 | DTO·상태 소비와 적용 의미 존재. 실제 출력 및 피드백 연결 미확인 | `NOT_RUN`, 실기 `BOARD_NOT_TESTED` |
| WINDOW·끼임 방지(Anti-Pinch) | 개발 보류 | 이동·위치·끼임 설계 유지. 실제 ECU 연결·구동·즉시 보호 미실행 | `DEFERRED` |
| 자동 환기 | 미구현: 확보된 범위의 실행 연결 | 초기 조건은 설계에 있으나 사용/이탈·환경·창문/공조 피드백을 연결한 전체 운용 미완성 | `DEFERRED`/`NOT_RUN` |
| EXTERIOR_LIGHT | 개발 범위 제외 | 초기 요구를 삭제하지 않고 현재 구현 대상에서 제외. 실내 조명과 구분 | `DEFERRED`/`NOT_RUN` |
| 차량 사용 시작·종료 안내음(Welcome/Goodbye) | 부분 구현 / 이벤트 연계 미완료 | VSS 단발성 소비 기반은 있으나 실제 사용 시작/종료 provider·정책 미확정 | 실제 이벤트 연계 `DEFERRED` |
| 잔류 탑승자 위험 경고 | 부분 구현 / 위험 공급 연계 미완료 | 탑승자 정보 전달과 VSS 경고 소비 기반을 차량 잔류 위험 판단 완료로 취급하지 않음 | `DEFERRED` |
| 사용자 이탈 관련 경고 | 연계 미완료 | 이탈·도어/차량 조건·경고 생성원의 승인된 연결 미확인 | `DEFERRED`/`NOT_RUN` |
| 보호된 Query/Result 경로 | 부분 구현 / 연계 미완료 | 로컬 snapshot 조회·결과 저장 기반과 Host 검사 존재. 보호된 원격 요청/조회·실제 완료의 전체 경로는 비활성/미완료 | 전체 연계 `BLOCKED` |
| Domain Alive 상태 공급 | 미구현: 운영 구성의 provider 연결 | 기본 Alive 서비스만으로 유효한 운용 상태를 공급할 수 없음 | 연속 Monitoring `BLOCKED` |

`QueryGet` API는 로컬 snapshot을 반환한다. 호출만으로 원격 ECU 조회가 전송되거나 오래된 상태가 최신 상태가 되지 않는다. 미구현·미확인·보류 기능을 시험용 정상값이나 임의 계약으로 우회하지 않았다.

<a id="section-8"></a>
## 8. 실제 하드웨어 및 기타 미검증 범위

### 8.1 남은 소프트웨어 시험

| 범위 | 미검증 사유·판정 |
|---|---|
| 장시간 연속 Monitoring | Alive 상태 공급·유효 Context 유지 미완료, `BLOCKED` |
| 동일 세션 전체 재연결 | 독립 시나리오의 복구 관찰만 존재. 차단 조건 하에서 전체 재연결 미실행·미검증(`NOT_RUN`) |
| CIS/VSS Status·Fault 모바일 전달 | 승인된 SOURCE_AGE TTL·게시 정책 미설정, `BLOCKED` |
| 전체 ECU 단일 연속 E2E | 단계별 파일 전달과 부분 Host 경로만 확인, `BLOCKED` |
| BCM 자체 실행·차량 제어 | 제품·실행 환경·실제 완료 근거 미확보, `BLOCKED`/`NOT_RUN` |
| Welcome/Goodbye·잔류·이탈 경고·추가 One-shot | 실제 provider 및 전체 이벤트 연계 미완료, `DEFERRED` |
| WINDOW·EXTERIOR_LIGHT | 현재 개발 범위의 보류·제외, `DEFERRED`/`NOT_RUN` |
| 최종 소프트웨어 ARM/ESP-IDF Target 빌드 | 기존 산출 이력과 별개로 신규 빌드 미수행, `BUILD_NOT_RUN` |
| 경로를 정리한 재현 환경 | 소스 복구·cold build·재현 스크립트 실행 미수행, `REPRODUCTION_NOT_RUN` |

### 8.2 실제 하드웨어 통합 미수행

다음 항목은 모두 실제 하드웨어 미검증(`BOARD_NOT_TESTED`)이다.

- 실제 CAN FD bus·transceiver·arbitration·bus-off/오류 복구와 CAN0 STB 핀 전기 상태
- 실제 UART 송수신·baud/timing·framing 오류·장시간 물리 링크
- 실제 BLE advertising·connection·GATT·fragmentation·RF 조건
- 레벨 시프터, 5V/3.3V 전압 정합성, 접지·배선·전기적 타이밍
- 실제 CIS DHT22/VEML7700/거리 센서 측정 및 정확도
- Raspberry Pi 카메라·Vision 인식·추론 성능
- MCU 실시간 동작, 실제 RTOS 스케줄링, 메모리·watchdog
- VSS 실제 스피커의 음량·파형·중재 결과와 음향 출력
- 도어·Fan·온도 장치·조명·창문 등 실제 액추에이터 및 ECU 수락·완료
- Android 단말 BLE transport·lifecycle 및 실제 UI 표시
- 실제 Flash/Debug와 전체 ECU 동시 운용

Mock audio request는 실제 재생 성공이 아니며 BLE Payload 생성은 무선 송신 성공이 아니다. 과거 ELF/BIN 빌드 산출도 이번 최종 소프트웨어의 보드 실행 증거가 아니다.

<a id="section-9"></a>
## 9. 소프트웨어 통합 시험 방법

SIL(Software-in-the-Loop)은 실제 제품 로직을 Host에서 실행하면서 센서·시간·드라이버 경계를 제어하여 입력부터 상태·출력 요청까지 확인하는 시험이다. 본 시험은 다음 순서로 수행됐다.

1. 기존 Domain·Network·VSS·ESP32·Android 개별 및 부분 통합 시험으로 로직·계약·안전 차단을 확인했다.
2. 후속 단계별 시험에서는 실제 CIS 실행이 생성한 CAN Frame을 Domain이 소비하고, Domain이 생성한 Warning을 VSS가 소비했다.
3. 같은 CIS 실행의 구간을 독립 시나리오로 선택하여 Domain UART Frame → ESP32 BLE Payload → Android 표시용 상태로 연결했다.
4. VSS가 실제 생성한 Status/Fault CAN을 Domain에 전달해 저장과 기존 TTL 차단을 확인했다.
5. 이후에는 기존 기록·설계·소스 정합성을 문서로 검토했다. 이번 개편에서 시험을 반복하지 않았다.

| 경계 | 실제 실행한 소프트웨어 | 대체한 외부 경계 |
|---|---|---|
| CIS 입력·출력 | app, 측정값 환산·품질·Vision relay, Network 송신 | 물리 센서 드라이버, Vision 원입력 |
| Domain | Runtime·State/Request/Result·Warning/Event·snapshot·Publisher 및 실제 Network | 시간·CAN/UART 드라이버, 일부 Context/연결 Fixture |
| VSS | Network/Main/Flow/Input/Policy/Playback/Audio/Health | HAL·RTD·Audio Driver·출력 오류 입력 |
| ESP32 | 실제 UART Parser/Queue/AGE/codec·Context·Gateway·BLE Payload 생성 | UART/BLE 드라이버, 초기 연결·등록 근거 |
| Android | 실제 Decoder/Mapper/StateStore/DisplayProjector | BLE 수신 transport와 실기 UI |

전달 파일은 앞 단계의 실제 Frame/Payload bytes를 다음 단계에 그대로 공급한다. 센서값만 복제해 별도 앱 DEMO에 넣거나 Kotlin에서 CAN/UART/BLE bytes를 다시 생성하지 않았다. 기존 Android 단위 시험에는 DEMO·표시 규칙도 포함되지만, 추가 Payload 소비 시험은 실제 ESP32 생성 데이터를 사용했다.

Clock·Scheduler·HAL은 가상 경계다. ECU 사이의 시작 시각만 매핑하고 wire AGE·sequence·값은 유지했다. VSS는 Mock Audio Driver에 도달한 실제 음향 선택·세션 전환을 관찰했으며 실제 스피커의 소리나 전기 출력을 측정하지 않았다.

`STAGED_E2E_PASS`는 앞 단계의 산출물을 다음 제품이 직접 소비한 구간의 성공이다. 모든 ECU를 하나의 연속 실시간 환경에 연결했다는 의미가 아니다. 특히 모바일 독립 시나리오는 각각 새 Domain/ESP32 인스턴스와 초기 유효 Context를 사용했다. 단일 장시간 세션의 운용·재연결 성공으로 합산하지 않는다. 상세 Clock·Identity·통신 데이터는 부록 A에 있다.

<a id="section-10"></a>
## 10. 최종 개발 및 검증 판정

초기 설계 중 관측값 처리·품질 관리, 중앙 상태 관리와 후방 위험 판단, 통신 codec·상태 전달, VSS 음향 선택, ESP32 게이트웨이, MOBILE 표시용 상태 생성의 제품 로직을 확보했다. 개별/부분 Host 시험과 명시된 단계별 SIL 경로에서 실제 생성 데이터의 소비를 확인했다.

차량 제어·자동 기능의 전체 성공은 완성하지 못했다. BCM 제품 실행과 완료 근거는 확보하지 못했고, Digital Key Auto Unlock·자동 공조·조명·환기 및 일부 경고의 실제 provider/실행 연결이 남아 있다. WINDOW와 EXTERIOR_LIGHT는 현재 개발 범위에서 보류·제외한다. 구현된 Monitoring·Status 전달도 Alive·TTL·운용 구성 보완이 필요하다.

명시된 시험 범위에 부합한 기능, 조건부·부분 부합 기능, 설계 미충족 기능 및 미검증 범위를 위와 같이 구분하여 확정한다. 소프트웨어 개발과 실행 가능한 기존 시험의 결과 정리를 완료하고 프로젝트 개발을 종료한다. 이 판정은 모든 SR/SysRS 충족, 최종 공통 소프트웨어 전체의 신규 통합 검증, 전체 ECU 연속 E2E, 양산·차량 적합성 승인을 의미하지 않는다. 제품 코드가 공통 저장소에 존재한다는 사실도 시험·실기 검증을 대신하지 않는다.

`Hardware Gate=false`, CAN0 STB HIGH 안전 구성, `SessionReady=false`, 차량 제어·Auto Unlock 비활성을 유지한다. 실제 STB 핀 전압은 미검증이다. 남은 기능·계약·재현·실기는 6·7·8절의 `BLOCKED`, `DEFERRED`, `NOT_RUN`, `BOARD_NOT_TESTED`, `BUILD_NOT_RUN`, `REPRODUCTION_NOT_RUN` 상태로 명시하고 이번 문서 작업에서 변경하지 않는다.

<a id="appendix-a"></a>
## 부록 A. 상세 시험 시나리오 및 통신 데이터

이 부록은 기존 실행의 관찰과 통신 데이터를 보존한다. Frame/Payload는 제품 코드가 생성한 원본이며, 표의 횟수·시각·가상 경계는 실제 하드웨어 측정값이 아니다.

### A.1 기능별 부분 시험의 경계

| ID | 기능·실행 경계 | 확인한 조건 및 제한 |
|---|---|---|
| SIL-01 | 환경 CAN → Domain environment manager/Runtime/Publisher → UART → ESP32 codec/mapper | 유효 snapshot 게시, timeout·원본 freshness. 실제 CIS부터 Android 상태까지의 후속 연결은 E2E-02 |
| SIL-02 | CAN `0x0A0` → Domain 위험 판단 → Warning `0x0C0` | 100/400mm EMERGENCY, 401/700mm CAUTION, 701/1000mm CLEAR 및 invalid/stale 차단 |
| SIL-03 | 탑승자 관측 → Domain occupant → Network UART `0x35` → BLE Payload | enable/valid/timeout/disabled 조건. 실제 Vision 인식과 모든 값 조합의 전체 연계는 미검증 |
| SIL-04 | APP_STATE/Context → ESP32 Adapter/Runtime → UART → 실제 Domain admission/provider/publisher | source/session/TTL, Context 변경·만료 시 차단. 장시간 연속 운용과 구분 |
| SIL-05 | 입력·시간·link/session 변화 → 상태 게시 또는 차단 | `no_commit`, `queued_revoke`, `environment_timeout`, `missing_session`, `session_change`, `uart_link_down`, `uart_epoch` 및 expiry/rollover |
| SIL-06 | BCM Result Fixture → Domain Event → `0x160`; 별도 VSS 제품 소비 → Mock Audio request | door/event one-shot·retry·expiry·rollover. 추가 Warning E2E와 별도이며 전체 실제 이벤트 연계 미완료 |
| SIL-07 | 요청/Context → Domain Coordinator·ESP32 admission → local 결과 | SessionReady=false·근거 부족에서 물리 제어 차단. 실제 차량 제어 성공 아님 |

센서 대체 입력은 HC-SR04 echo/no echo를 실제 `rear_logic`에 전달했다. DHT22 입력 `235`(0.1°C 단위)·`550`(0.1%RH 단위)는 실제 `env_logic`에, VEML7700 raw `650`은 실제 `lux_logic`에 공급했다. Vision은 Network encoder가 만든 UART-C bytes를 실제 CIS decoder/callback이 소비했다. GPIO 타이밍·DHT22 물리 checksum 수신·카메라 inference는 이 경계 밖이다.

Publisher 정상 Fixture는 23.50°C/55.00%/300 lux, 탑승자 presence=1/count=1이다. 추가 연계 시험의 탑승자 2명·0명 사례와 구분한다. 상태 전달의 `environment`, `occupant`, `occupant_timeout`, `occupant_disabled` 등은 정상 Frame type/length와 품질·차단 조건을 검사하며 모든 물리 값 조합을 다루지 않는다.

Android `VehicleRepositoryImplTest`의 `CIS QUALITY_REASON은 STALE NO_DATA INVALID를 구분한다`는 환경·탑승자 품질의 store 반영을 검사한다. 기존 404개에는 DEMO/표시 규칙도 포함되므로 실제 ECU 연결 시나리오 수로 취급하지 않는다.

### A.2 E2E-01 상세 관찰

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

거리 정책은 CIS `rear_logic.h`의 현 구현 범위 100..1000mm와 Domain의 현 위험 경계를 사용했다. CIS header는 이 유효 범위를 후보값으로 설명한다. 해당 시험으로 후보 정책을 새 승인 계약으로 바꾸지 않았다. 앞 시험의 400/401/700/701mm 경계 결과는 유지하고 추가 연계 시험에서는 1000/600/300mm의 실제 다중 ECU 연계를 실행했다.

VSS 결과 요약은 `adoptions=5`, `cautions=63`, `emergencies=11`, `invalid=26`, `stale=0`, 마지막 `idle=1`이다. `stale=0`은 실제 수신한 warning의 품질 코드가 STALE인 수가 0이라는 뜻이며, STALE Frame 수를 만들어내지 않았다. 원 관측이 더 갱신되지 않는 상황에서 VSS 자체 기한/제한 Hold로 안전 종료되는 것을 별도로 확인했다.

HAL audio ring은 boot에서 한 번 시작해 계속 구동되므로 `HalMock_AudioStartCalls=1`, `HalMock_AudioStops=0`이다. 위험별 start/stop은 실제 Playback/AudioStream의 session 전환·중단 요청으로 관찰했다. 이 수치를 스피커 전원 차단 횟수나 실제 음향 재생 성공으로 해석하지 않는다.

기존 One-shot `0x160`의 Domain→VSS 소비 연결은 해당 추가 시험에 포함하지 않았다(`DEFERRED`). 기존 개별·부분 통합 시험의 VSS Event/제품 suite 결과를 유지하며 해당 warning 연결 성공에 합산하지 않는다.

### A.3 E2E-02 상세 관찰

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
| 합계 | 72 | 환경 12, 탑승자 12, 후방 48; Android JUnit 1/1, failures/errors=0 |

각 store에서 마지막 실제 payload를 유지한 채 clock만 1001ms 진행시켜 후방/환경이 OK에 남지 않음을 추가 검사했다. 1001ms는 관찰 간격이며 새 TTL이 아니다. 제품 `VdcsConfig`의 fast 600ms/slow 3000ms 및 DisplayProjector의 후방 age 조건을 그대로 사용했다. Android UI 렌더링, BLE GATT fragmentation/무선 전달, Android Repository 전체 lifecycle/재연결은 실행하지 않았다.

전체 CIS trace를 하나의 Domain/ESP32 인스턴스로 실행한 관찰 결과는 UART 17개, BLE 7개에서 정지한다. 기존 Host fixture의 초기 Domain Alive가 750ms에 만료되고 이를 갱신하는 Domain 제품 provider가 연결되어 있지 않기 때문이다. 따라서 case별 STAGED 결과를 장시간 연속 E2E 성공으로 확대하지 않는다. 복구 case의 Android store는 독립 인스턴스이므로 같은 Android 세션의 단절→재연결 복구 완료를 증명하지 않는다.

해당 adapter는 기존 fixture가 설정한 초기 Domain 연결을 전제로 시작하며, Domain 제품 node의 주기 Alive 서비스까지 구동하는 adapter는 아니다. 이는 연속 실행 시험 구성의 제한이기도 하다. 소스 추적으로는 Domain 제품 board의 `alive_state` callback 자체가 비어 있어, 기존 node의 Alive 서비스만 연결해도 기본 INIT/NO_DATA가 생성된다. 그러므로 단순한 fake READY 주입/반복으로 이 의존성을 해소하지 않았다. E2E-02의 단계별 판정은 이 초기 Context 전제와 수신 가능한 실제 payload 구간에 한정한다.

CIS `0x320` 19개도 실제 생성·전달했으나, 기본 `cisStatusTtlMs=0` 경로의 모바일 Status/Fault 전달은 해당 72개에 포함되지 않았다. 이 부분은 기존 계약 제한으로 `BLOCKED`이며 새 TTL이나 Query 활성화를 추가하지 않았다.

### A.4 E2E-03 상세 관찰

실제 VSS 수신·음향 처리 실행 뒤 `HalMock_SaiError()`로 출력 오류를 Mock 경계에서 주입했다. VSS의 실제 AudioTx/Health가 오류를 판정하고 Network API로 Status를 제출했다. Frame을 시험 코드가 재작성하지 않고 Mock CAN driver의 송신 bytes를 캡처했다.

- 생성 CAN `0x340`: 50개. READY/FULL 31개, PLAYING/FULL 13개, FAULT/UNAVAILABLE 6개.
- 출력 오류 관찰: AudioTx 내부 fault mask `5`; 실제 VSS Status wire fault mask `4`, last fault code `3`, fault active=true.
- 동일 50개를 Domain에 전달하여 VSS 슬롯의 `hasObservation/hasValue` 및 source generation `0x56535331`을 확인했다.
- update sequence 1..50과 source AGE 0..2ms, 실제 저장 시각을 `domain_vss.log`에 기록했다.
- `DomainIf_QueryGetVssStatus()`는 50회 모두 `DOMAIN_IF_NOT_AVAILABLE`이며 UART/BLE는 0개다.
- VSS Status의 모바일 단절/만료/복구 및 Android VSS 표시용 상태는 `BLOCKED`다. 저장 슬롯이 존재한다는 이유만으로 승인되지 않은 TTL을 넣거나 fresh mobile 상태를 합성하지 않았다.

### A.5 Clock·Identity와 실제 통신 데이터

Artifact는 `label time id fd brs dlc HEX`의 단순 Host 전달 형식이다. 이것은 신규 CAN/UART/BLE wire 규격이 아니다. `wire_io.h`는 bytes를 저장/복원할 뿐 제품 의미를 재인코딩하지 않는다. UART CRC/parse, CAN admission, 품질 변환, 상태 판단 및 BLE payload 생성은 각 제품 코드가 수행한다.

| 구간 | 시간/Identity 근거 |
|---|---|
| CIS | 기존 Mock RTD clock과 실제 CIS app scheduler 입력. CAN BOOT `0x43495331`, Pi BOOT `0x50490001`. 원 관측 sequence/AGE와 CAN TX sequence는 실제 제품이 생성 |
| 연속 Domain 실행 | Domain capture clock = CIS artifact timestamp + 210ms. 물리 전달 지연은 가상 0이며 두 ECU clock의 offset만 매핑 |
| VSS | 실제 audio bring-up 완료는 VSS 1175ms. 첫 Domain TX 463ms를 이 수신 원점으로 매핑하고 이후 Frame 간 간격을 보존. 부팅 전 입력을 한 시각에 몰아서 전달하지 않음 |
| 분리된 mobile case | 선택 case의 첫 CIS 송신시각을 빼고 Domain 시작 210ms에 맞춤. wire AGE/sequence/값은 유지. 각 case에 독립 Context/clock 사용 |
| ESP32 Context | 기존 등록·Session/bonding/초기 Domain 연결 fixture, 실제 APP_STATE event 소비, 200ms Source 재관측/M_CONTEXT, 500ms APP_STATE, 실제 UART queue/AGE/encoder. case별 `*_context.txt`에 실제 생성 bytes 저장 |
| 제어 안전 | mock identity는 기존 Host fixture 전용. 실제 제품 flags `SessionReady=0`, P6_PRODUCTION_BINDING_ENABLED=0, GATEWAY_CORE_PRODUCTION_ROUTING_ENABLED=0, Domain request/permission/occupant-warning enable=false를 계속 검사 |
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

### A.6 과거 Target 빌드 이력과 현재 판정

| 기존 기록 | 확인된 과거 결과 | 적용 한계 |
|---|---|---|
| Domain ARM, 2026-11-06 | `Finished building target: S32K344_Domain.elf` 및 size: text=184304/data=4/bss=69848 | 과거 산출 이력. 최종 Runtime/구성의 새 ARM 빌드·실기 실행 아님 |
| ESP32 일반 구성, 2026-11-18 | ELF/BIN 생성·size 검사, BIN `0x86eb0`, partition `0x100000` | 과거 구성. 최종 Monitoring 소스 전체 포함을 해당 기록만으로 입증하지 못함 |
| ESP32 진단 구성, 2026-11-19 | ELF/BIN 생성·size 검사, BIN `0x86170`, partition `0x100000` | 진단 구성 이력이며 운용·Monitoring 동작 PASS 아님 |
| ESP32 Monitoring 기존 보고 기록 | ESP-IDF v5.5.5, Build PASS·앱 `0x89400`/partition `0x100000` | 기존 보고된 이력. 해당 Monitoring 원본 빌드를 이번 문서 작업에서 새로 실행·확인한 결과 아님 |

더 오래된 Domain managed-build manifest 오류 기록은 PASS 근거에서 제외했다. 기존 Host 빌드는 실제 소스 포함·Fixture 선택을 기준으로 구분했으며, VSS 결과에는 기존 Base와 UBSAN trap 설정이 포함된다. 신규 Target 판정은 `BUILD_NOT_RUN`, 보드는 `BOARD_NOT_TESTED`다.

### A.7 시험 산출물과 로그 위치

보존 자료의 기준 경로는 `docs/test-results/final-sil/`다. 같은 이름의 재현 출력은 `_build/additional_e2e/`에 생성되도록 되어 있으나 이번 문서 작업에서는 생성하지 않았다.

| 보존 위치·파일 | 기존 내용 |
|---|---|
| `artifacts/cis_can.txt`, `logs/cis.log` | CIS 송신 185개 중 가상 CAN 단절에서 27개 drop, 전달 158개: `0x0A0` 93, `0x300` 24, `0x310` 22, `0x320` 19 |
| `artifacts/domain_warning_can.txt`, `logs/domain_cis.log` | Domain Warning `0x0C0` 178개 및 연속 전달 제한 |
| `logs/vss.log`, `artifacts/vss_status_can.txt` | 실제 VSS 소비·중재·최종 idle·출력 Fault 및 Status 50개 |
| `artifacts/{case}_uart.txt`, `{case}_ble.txt`, `{case}_context.txt` | 독립 시나리오의 실제 UART/BLE/Context bytes |
| `logs/domain_vss.log`, `artifacts/vss_uart.txt`, `vss_ble.txt` | VSS 50개 저장·TTL 차단. UART/BLE 파일은 의도된 empty 결과 |
| `logs/android_projection.log` | 실제 Payload 소비 후 값·품질·표시용 상태 |
| `android/prior_404/TEST-*.xml` | 기존 Android 404개 시험·XML 32개 |
| `android/additional/android_junit.xml` | 추가 Payload 시험 1개 결과 |
| `logs/android_gradle.log`, `configure_*.log`, `build_*.log` 및 기존 CTest/runner 로그 | 실행·빌드 환경·오류·선택 target 근거. Android 기존 실행은 BUILD SUCCESSFUL, 22 tasks executed |
| `artifacts/artifact_manifest.json` | 전달 artifact 54개의 길이·SHA256·시간 매핑. 기존 무결성 대조 54개 일치/0개 불일치 |
| `sanitization_index.json` | 경로·hostname만 정리한 로그/XML과 원본의 식별 관계 |
| `result_summary.json` | 기존 시험 수치·판정 요약 |
| `REPOSITORY_STATE.json` | 시험 소프트웨어와 공통 제품 소스의 파일 수준 차이 및 식별 정보 |

관찰 시작에 데이터가 없는 시나리오나 TTL로 차단된 경로의 empty 산출물도 시험 결과이며 삭제하거나 정상 데이터로 채우지 않았다. Android 운영 설정을 `VdcsConfig()` 직접 참조로 정리한 뒤 추가 Kotlin 시험 1개를 마지막으로 확인한 기존 결과는 위 추가 XML에 남아 있다. 그 처리로 Frame artifact를 변경하지 않았다.


### A.8 실제 실행한 제품 모듈과 함수

다음은 기존 시험에서 사용한 실제 제품 로직의 경계다. 구현 범위는 5절, 실제 시험 결과는 2·3절, 실기 한계는 8절과 구분한다.

| 기능 | 확인한 제품 로직·실행 모듈 | 구현한 경계와 실기 한계 |
|---|---|---|
| CIS 환경 | `env_on_reading/check_stale`, `lux_on_raw/check_stale`, `cis_app_init/run` | 입력 환산, 온·습도·조도별 품질과 만료, 새 관측 복구. 센서 정확도·물리 수신 미검증 |
| CIS 후방 | `rear_on_echo/no_echo`, `rear_logic`, `cis_net_adapter_init/run` | 유효 거리·범위 밖·NO_OBJECT·no echo 구분 및 CAN 생성. 실물 거리 측정 미검증 |
| CIS 탑승자 전달 | `CisApp_OnPiVisionResult`, `vision_on_result/check`, Network UART-C decoder | 제공받은 Vision 결과의 존재·인원·품질 처리 및 전달. 실제 인식 알고리즘 성능 미검증 |
| Domain 상태 관리 | `vehicle_state_manager`, `domain_interface_state_binding`, `DomainRuntime_Init/Poll` | 외부 관측·상태 저장과 조회, source metadata 관리. 실제 모든 ECU 입력 미검증 |
| Domain 위험·게시 | `VssWarningManager`, `domain_network_transition_binding`, `NetDomainSnapshot_Confirm`, `DomainSnapshotCommit_Notify` | 후방 위험 판단과 유효 snapshot 게시. Publish 성공을 차량 동작 성공으로 해석하지 않음 |
| Network CAN/UART | `CisNet_Publish*`, `Net_MainFunction`, `net_upper_publish_*`, `net_upper_dispatch` | 실제 Frame 생성·해석·수용·전달 및 원본 정보 보존. 물리 버스·전압·링크 미검증 |
| VSS 음향 처리 | `VssMain_Boot/LoopOnce`, `VssApp_OnDomainWarningState`, `VssInputNet_*`, Playback/AudioStream/AudioTx | 의미 입력에서 후보·우선순위·세션 전환·Audio 요청. 실제 스피커 출력 미검증 |
| ESP32 상태 처리 | `gateway_adapter`, Context source metadata, `uart_m_transport_engine_feed`, mapper | 실제 UART Parser·Queue·AGE·BLE semantic Payload 생성. BLE 무선 송신 성공과 별개 |
| Android 수신 상태 | `MessageCodec.decode` → `VehicleMessageMapper.apply` → `VehicleStateStore.apply/publish` → `DisplayProjector.project` | 실제 Payload에서 표시용 상태 생성과 품질 갱신. 실기 UI 렌더링 미검증 |
| 안전 차단·수명 | Request/Command/Result 관리, Session/Context 검사, `FreshnessEvaluator` | invalid/stale/누락·세션 변경·만료·중복·rollover 처리. 차량 제어 성공 경로 미완료 |

위 로직의 존재와 운용 기본 구성에서의 활성화는 다르다. 기존 Host Fixture는 시험 대상을 제한적으로 활성화했으며 물리 제어·허용 기능의 운용 활성화 증거가 아니다.

<a id="appendix-b"></a>
## 부록 B. 시험 재현 방법 및 의존성

### B.1 재현 전제와 환경변수

이 부록은 기존 시험의 소스·Fixture·target·case·검사 옵션을 유지한 재현 안내다. 경로와 build 출력 이름은 환경변수와 일반화된 시험 이름으로 표현한다. 시험 기준 소스의 세부 식별·원본 명령은 기존 Manifest와 기술 재현 자료를 적용한다.

변경된 경로·복구된 소스·cold build 환경과 매개변수화된 스크립트는 실행하지 않았다(`REPRODUCTION_NOT_RUN`). 아래 명령을 제시한 사실은 재현 성공 근거가 아니다. 서로 다른 CMake cache를 재사용하거나 미검증 소스로 바꾸지 않는다.

| 변수 | 지정할 위치 |
|---|---|
| `TEAM_REPO_ROOT` | 공통 소스 기준에 접근할 수 있는 위치. 기존 CIS 최소 추출 fallback에 사용 |
| `DOMAIN_PROJECT_ROOT` | 시험에 사용한 실제 Domain 제품 프로젝트. `src/application`·`src/interface`·`network` 포함 |
| `NETWORK_ROOT` | 추가 연계 시험에 사용한 Network 구성 |
| `NETWORK_LEGACY_ROOT` | 기존 후방/Event/슬롯 시험에 사용한 별도 Network 구성 |
| `CIS_PROJECT_ROOT` | CIS 제품 소스 루트. `src/cis_app.c` 등 포함 |
| `VSS_PROJECT_ROOT` | VSS 제품 소스 루트 |
| `ESP32_PROJECT_ROOT` | ESP32 제품 소스 및 기존 Host 시험·Mock 루트 |
| `ANDROID_PROJECT_ROOT` | Android Gradle 프로젝트 루트 |
| `SIL_FIXTURE_ROOT` | 배포된 `tests/sil_e2e/fixtures` |
| `SIL_BUILD_ROOT` | 사용자가 준비한 짧고 쓰기 가능한 build 경로 |
| `CMAKE_PATH`, `GCC_PATH`, `MAKE_PATH` | CMake, MinGW gcc, mingw32-make 실행 파일 |

기존 build cache에 기록된 도구는 CMake 3.31.6-msvc6, GNU C compiler 14.2.0, MinGW Makefiles다. 변경한 portable C 경계는 C99와 `-Wall -Wextra -Wpedantic -Werror`를 사용했다. ESP32 Fixture는 기존 GNU/C11 설정, VSS bus benchmark wrapper는 GNU C11, VSS library는 기존 C99 설정을 유지했다.

Android에는 호환 JDK/SDK, Gradle wrapper 의존성 및 기존 offline cache가 필요하다. SDK·바이너리·cache를 포함한 완전한 재현 이미지가 아니며, 이전 전체 CTest 구성과 build cache도 재구축하지 않았다.

### B.2 필요한 제품 소스와 Fixture

| 영역 | 필요한 구성·소스 |
|---|---|
| Domain | `src/application`, `src/interface`, `src/board`, bundled `network`와 실제 Runtime/Publisher/bridge. Host stage entry와 실제 펌웨어 entry를 구분 |
| Network/CIS | `nodes/cis/tests/cis_node/test_cis_node_e2e.c`, `tests/node_load/net_load_traffic.c/h` 및 RTD mock |
| Network/VSS | `nodes/vss/tests/vss_integ/test_vss_integ.c`, `vss_integ_bus.c/h`, `vss_integ_layout.h` 및 SDK mock |
| Domain Fixture | `fixtures/DOMAIN/tests/host/test_domain_network_admission_bridge.c` |
| ESP32 | `tests/gateway_adapter/` 및 mocks, `tests/uart_transport/` 및 mocks, `tests/monitoring_interop/domain_peer.c`, 실제 components |
| VSS | 실제 `src/`, `tests/host/hal_mock.c/h` 및 Host 도구 |
| Android | 실제 제품 Decoder/Store/Projector 및 기존 unit sources |
| 기존 부분 시험 | `fixtures/legacy/system_integration/`, `mobile_owner_integration/`, `monitoring_finish/`의 시험 소스·작은 overlay |

`fixtures/dependency_index.json`과 `fixtures/snapshots/*/snapshot.json`은 정확한 파일 구성·차이 파일·해시를 식별한다. 공통 제품 소스와 다른 시험 구성의 필요한 최소 차이 파일은 실제 파일로 보존되어 있다. 독립적으로 복구 가능한 소스와 별도 Fixture가 필요한 소스를 구분하며, 최신 공통 소스로 임의 대체하지 않는다. 상세 복구 순서는 `tests/sil_e2e/README.md`를 따른다.

기존 부분 시험 중 다른 bridge/owner를 우선 선택하는 스크립트가 있으므로, 그 결과를 실제 제품 기준으로 사용하려면 아래의 명시된 소스 연결과 구분해야 한다. 콘솔에만 존재했고 독립 raw log가 없었던 일부 Publisher/Context/Dispatch 출력은 새 로그로 만들어내지 않았다.

추가 연계 시험 및 Adapter는 다음 10개다.

- `CMakeLists.txt`, `run_e2e.ps1`: 기존 제품·Fixture 연결과 세 데이터 흐름 실행
- `wire_io.h`: 단계 간 실제 bytes 파일 입출력
- `cis_stage.c`: 센서 드라이버 대체와 실제 CIS 실행
- `domain_stage.c`, `esp_stage.c`: 실제 Domain/ESP32 연결과 드라이버 경계 캡처
- `vss_stage.c`, `vss_bus.c`: 기존 VSS/RTD/HAL Fixture에 실제 Domain bytes 공급
- `android.init.gradle`, `android/AdditionalSilPayloadTest.kt`: 제품 빌드 파일 변경 없이 추가 소비 시험 등록

### B.3 기존 개별·부분 통합 시험 명령

다음은 해당 소스와 설정으로 CMake 구성을 완료한 build tree를 전제로 한다. 신규 구성 성공이나 cold build를 확인한 명령으로 해석하지 않는다. `--no-tests=error`는 0개 시험 선택을 PASS로 오인하지 않도록 유지한 옵션이다.

```powershell
# 팀원이 준비한 실제 경로를 각 변수에 지정한다. 자동 재구축/시험 실행은 하지 않는다.
# TEAM_REPO_ROOT, DOMAIN_PROJECT_ROOT, NETWORK_ROOT, NETWORK_LEGACY_ROOT,
# CIS_PROJECT_ROOT, VSS_PROJECT_ROOT, ESP32_PROJECT_ROOT, ANDROID_PROJECT_ROOT,
# SIL_BUILD_ROOT, CMAKE_PATH, GCC_PATH, MAKE_PATH
$env:SIL_FIXTURE_ROOT = Join-Path (Get-Location) 'tests/sil_e2e/fixtures'
$cmake = $env:CMAKE_PATH
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
$prod = $env:DOMAIN_PROJECT_ROOT
```

Domain 및 기존 부분 통합:

```powershell
& $cmake --build ${env:SIL_BUILD_ROOT}/domain-regression --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}/domain-regression --output-on-failure --no-tests=error

& $cmake --build ${env:SIL_BUILD_ROOT}\domain_managers --target test_cis_environment_manager test_cis_occupant_manager test_vss_warning_manager test_vss_event_manager --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}\domain_managers -R '^(cis_(environment|occupant)|vss_(warning|event))_manager$' --output-on-failure --no-tests=error

powershell -ExecutionPolicy Bypass -File ${env:SIL_FIXTURE_ROOT}\legacy\system_integration\test_publishers.ps1
powershell -ExecutionPolicy Bypass -File ${env:SIL_FIXTURE_ROOT}\legacy\mobile_owner_integration\test_host.ps1
powershell -ExecutionPolicy Bypass -File ${env:SIL_FIXTURE_ROOT}\legacy\monitoring_finish\test_host.ps1
```

상태 전달 추가 9개 시나리오(기본 7개와 구분):

```powershell
foreach ($case in @('environment_timeout','missing_session','session_change',
    'uart_link_down','uart_epoch','door','status','cis_status','vss_status')) {
    & ${env:SIL_FIXTURE_ROOT}\legacy\system_integration\test_mobile_state_commit.exe $case
    if ($LASTEXITCODE -ne 0) { throw "publisher failed: $case" }
}
```

실제 Domain 제품 bridge에 대한 8개 Context 검사에 사용한 소스 연결:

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
    -DNETWORK_UPPER_NODE_PROFILE=5 @includes @sources -o ${env:SIL_BUILD_ROOT}\domain_context.exe
if ($LASTEXITCODE -ne 0) { throw 'current bridge build failed' }
foreach ($case in @('copy','p6_absent','valid_copy','context_mismatch','context_change',
    'lifecycle_invalidation','timestamp_expiry','capacity_replay_rollover')) {
    & ${env:SIL_BUILD_ROOT}\domain_context.exe $case
    if ($LASTEXITCODE -ne 0) { throw "current bridge failed: $case" }
}
```

Network 후방·Event·슬롯 및 CIS RTD Mock:

```powershell
& $cmake --build ${env:SIL_BUILD_ROOT}\network_integration --target test_domain_rear_warning_e2e test_domain_vss_event_e2e test_domain_c2 --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}\network_integration -R 'domain_c2_actual_rear_warning_|domain_c2_actual_vss_event_|domain_c2_route_slots' --output-on-failure --no-tests=error

& $cmake --build ${env:SIL_BUILD_ROOT}\cis_network --target test_cis_node_e2e test_cis_node_entry --parallel 4
& $ctest --test-dir ${env:SIL_BUILD_ROOT}\cis_network -R '^cis_node\.' --output-on-failure --no-tests=error
```

VSS:

```powershell
Push-Location ${env:VSS_PROJECT_ROOT}
python tools\host_test.py --cc ${env:GCC_PATH} --build-dir ${env:SIL_BUILD_ROOT}\vss_host --report ${env:SIL_BUILD_ROOT}\vss_host_results.txt
Pop-Location
```

ESP32:

```powershell
foreach ($name in @('gateway','adapter','state','monitor')) {
    $build = "${env:SIL_BUILD_ROOT}\esp_${name}"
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

Monitoring core의 기존 구성에서 `DOMAIN_PROJECT`는 `DOMAIN_PROJECT_ROOT`, `DOMAIN_FIXTURE_DIR`는 `SIL_FIXTURE_ROOT/DOMAIN/tests/host`다. Adapter Fixture 6개는 별도 Adapter build로 검증했다.

Android:

```powershell
Push-Location ${env:ANDROID_PROJECT_ROOT}
.\gradlew.bat testDebugUnitTest --offline --no-daemon --console=plain --rerun-tasks
Pop-Location
```

### B.4 추가 단계별 연계 시험 명령

배포 자료의 루트에서 필요한 환경변수를 설정한 뒤 사용하는 기존 명령이다. 이번 문서 개편에서 실행하지 않았다.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/sil_e2e/run_e2e.ps1
# 동일한 소스·Adapter의 실행 파일이 이미 준비된 경우:
powershell -NoProfile -ExecutionPolicy Bypass -File tests/sil_e2e/run_e2e.ps1 -SkipBuild
```

이 명령은 기존 전체 Host suite를 재실행하는 명령이 아니다. CIS·Domain/ESP32·VSS stage target과 `AdditionalSilPayloadTest`를 실행하는 구성이다. stage build 위치는 `SIL_BUILD_ROOT/additional_e2e_cis`, `additional_e2e_domain`, `additional_e2e_vss`이며 생성 산출물은 `_build/additional_e2e/`다. 기존 보존 근거 디렉터리와 구분한다.

### B.5 운용값과 안전 구성

| 항목 | 기존 코드·Fixture에서 사용한 값과 근거 |
|---|---|
| APP_STATE / Android tick | 500ms / 100ms — `data/VdcsConfig.kt`, `SessionOrchestrator.kt`, `VehicleRepositoryImplTest.kt` |
| Source 재관측 / M_CONTEXT | 200ms — `ble_gatt_server.h`, `gateway_adapter.h`, `main/app_main.c` |
| Connection/Registration / App State / Domain Context | 600ms / 1000ms / 750ms — `gateway_adapter.h`, `domain_network_admission_bridge_private.h` |
| Android 표시 freshness | fast 600ms / slow 3000ms 및 후방 age 조건 — `VdcsConfig`·`DisplayProjector` |
| Proximity / Session | UNKNOWN/NO_DATA 허용, `SessionReady=false`. 연결 사실만으로 근접·등록·App 활성 상태를 합성하지 않음 |
| ESP32 안전 | `P6_PRODUCTION_BINDING_ENABLED=0`, `GATEWAY_CORE_PRODUCTION_ROUTING_ENABLED=0`, `test_monitoring_runtime.c`의 UNKNOWN sentinel 및 `s_status[3]==0` 검사 |
| Domain 하드웨어·진단 | `g_domainLocalNetworkHardwareReady=false`, `g_domainLocalUartDiagnosticApproved=false`, CAN0 control availability=false |
| Domain 기능 기본값 | `permissionCoordinatorEnabled=false`, `cisOccupantEnabled=false`, request/occupant-warning 관련 제어 비활성 |
| 물리 제어 | Hardware Gate=false, CAN0 STB HIGH 안전 구성, 차량 제어/Auto Unlock 비활성. 실제 핀 전압·동작 미검증 |

### B.6 결과 확인과 재현의 한계

CMake/CTest 결과는 해당 build의 `Testing/Temporary/LastTest.log`와 선택 target을 함께 확인한다. 이전 `LastTestsFailed.log`만으로 최종 실패를 단정하거나 미생성 target을 PASS로 바꾸지 않는다. Android 결과는 `app/build/test-results/testDebugUnitTest/TEST-*.xml`, HTML은 `app/build/reports/tests/testDebugUnitTest/index.html`에서 생성되며, 보존 사본은 부록 A.7의 배포 경로를 사용한다.

실제 소스 접근권한, 정확한 Fixture, Toolchain, JDK/SDK, offline cache, Windows 경로 제약과 구형 전체 CTest 구성 의존성이 남는다. Host clock 매핑은 실제 ECU 시간 동기화나 처리 지연 측정이 아니다. 재현 환경의 실행과 신규 Target 빌드·실기 검증은 각각 `REPRODUCTION_NOT_RUN`, `BUILD_NOT_RUN`, `BOARD_NOT_TESTED`다.

<a id="appendix-c"></a>
## 부록 C. 공통 설계 문서 및 시험 근거

### C.1 공통 설계 문서

아래 경로는 공통 저장소의 루트를 기준으로 한다. 문서 제목·파일·상태의 실제 존재를 확인했으며, 설계 후보와 제품 구현의 완성도를 구분해 사용했다. 독립적인 숫자 버전이 표제에 없는 문서는 표기된 Draft 상태를 그대로 기재한다.

| 문서 | 확인한 버전·상태 | 공통 기준 상대경로 |
|---|---|---|
| 통합 차량 제어 시스템 요구사항(SR) | v0.46, 공유용 초안, 2026-09-18 | `docs/requirements/SR.md` |
| 통합 차량 제어 시스템 요구사항 명세(SysRS) | v0.47, 공유용 초안, 2026-09-22 | `docs/requirements/sysRS.md` |
| 네트워크 인터페이스 읽기 안내 | Interface v2 · r1. 현재 설계 대조의 진입점 | `docs/network/interface/00_START_HERE.md` |
| 노드 간 인터페이스 규칙 | Interface v2 · r1. 후보·조건부·정책 미확정 구분 | `docs/network/interface/07_CROSS_NODE_INTERFACE_RULES.md` |
| 단일 공유 CAN FD — 22 메시지 후보 | Interface v2 · r1. MESSAGE_LOCKED / WIRE_PROPOSED | `docs/network/interface/03_COMMUNICATION/10_CAN_FD.md` |
| UART-M v2 — ESP32↔DOMAIN 23 메시지 후보 | Interface v2 · r1. VERSION 2/초기 115200bps 적용 기준, 상세 Wire·시간 후보 | `docs/network/interface/03_COMMUNICATION/20_UART_M.md` |
| BLE — MOBILE ↔ ESP32 담당 경계 | Interface v2 · r1. 연결 경로 정의, 프로파일·Wire·성능 OPEN | `docs/network/interface/03_COMMUNICATION/40_BLE.md` |
| DOMAIN — 기존 공개/소비 경계 API | Interface v2 · r1. C2 v0.3/v0.6 후보, 실제 제품 v0.2/v0.5와 구분 | `docs/network/interface/02_NODES/DOMAIN/20_API.md` |
| ESP32 — 기존 공개/소비 경계 API | Interface v2 · r1. DECLARED_SOURCE / BINDING_OPEN, H01 적용 확인 대기 | `docs/network/interface/02_NODES/ESP32/20_API.md` |
| DOMAIN↔ESP32 — MOBILE Codec 내부 자료형 | Interface v2 · r1. PROPOSED_DESIGN / WIRE_PROPOSED / NETWORK_PRIVATE | `docs/network/interface/02_NODES/DOMAIN/14_MOBILE_CODEC_DATA.md` |
| Network SW Architecture | Draft, 문서 설계 범위 | `docs/network/network_sw_architecture.md` |
| 통합 차량 제어 시스템 네트워크 설계서 | v0.1, 2026-10-06. 비규범 이력 문서이며 현재 Wire 규범으로 사용하지 않음 | `docs/network/network_design_draft_v0.1.md` |
| S32K344 Domain Controller 전체 Software / Interface Architecture | v1.3, 2026-09-30. 설계·구현 보고·TBD 구분 | `docs/Domain/architecture/Domain_Software_Architecture/Domain_Software_Architecture_v1.3.md` |
| ESP32 Wireless Gateway 전체 Software / Interface Architecture | v0.3, 2026-09-30. CONFIRMED/PROVISIONAL/DESIGN 구분 | `docs/esp32/ESP32_Software_Architecture/ESP32_Wireless_Gateway_Software_Architecture_v0.3.md` |
| MOBILE SW Architecture | Draft / Team-shareable, Document design only | `docs/architecture/MOBILE_sw_architecture.md` |
| MOBILE — Interface 정보(Domain 전달용) | DRAFT, SR 제7절·SysRS 제6절 기반 | `docs/requirements/MOBILE/06_MOBILE_INTERFACE_INFO_DRAFT.md` |
| BCM ECU — Interface 정보(Domain 전달용) | DRAFT, SR 제5절·SysRS 제4절 기반. 수치는 후보 | `docs/requirements/BCM/06_BCM_ECU_INTERFACE_INFO_DRAFT.md` |

설계 문서의 구현 상태 기술과 모듈 명칭만으로 실제 제품·보드 연결 완료를 판정하지 않았다. 공개 제품 헤더 `firmware/DOMAIN/src/interface/Domain_Interface_v0.5_C2_target.h` 및 `Vehicle_Types_v0.2.h`는 실제 시험 API의 확인 기준이며 후보 API로 교체하지 않았다.

### C.2 시험 근거와 기술 재현 자료

| 자료 | 상대경로·용도 |
|---|---|
| 전체 시험 자료 Manifest | `docs/FINAL_SIL_ARCHIVE_MANIFEST.json` — 소스·Fixture·실제 산출물과 기존 식별 정보 |
| 시험 결과 요약 | `docs/test-results/final-sil/result_summary.json` |
| 실제 CAN/UART/BLE artifact | `docs/test-results/final-sil/artifacts/` 및 `artifact_manifest.json` |
| 주요 실행·빌드 이력 로그 | `docs/test-results/final-sil/logs/` |
| Android 시험 결과 XML | `docs/test-results/final-sil/android/prior_404/`, `android/additional/` |
| 소스 구성과 파일 수준 차이 | `docs/test-results/final-sil/REPOSITORY_STATE.json`의 `final_product_source_comparison` |
| 재현 환경·외부 의존성 안내 | `tests/sil_e2e/README.md` |
| 최소 Fixture·소스 구성 | `tests/sil_e2e/fixtures/`, `dependency_index.json`, `snapshots/*/snapshot.json` |
| 시험용 경로 정리 식별 자료 | `tests/sil_e2e/fixtures/path_adaptations.json` |
| 로그/XML의 원본과 배포본 식별 | `docs/test-results/final-sil/sanitization_index.json` |

Manifest와 기술 재현 자료는 기존 시험 소프트웨어 및 원본 근거를 식별하는 자료로 유지한다. Manifest의 보고서 크기·해시 항목만 개편 문서와 정합화하며 기존 소스·시험 결과·근거 정보는 변경하지 않는다. 상세 원본·Fixture·로그는 삭제하지 않았고 기존 결과를 새 실행 결과로 바꾸지 않았다.

### C.3 최종 요약 자료와 상세 시험 근거의 적용

별도로 제공된 3쪽 자료 `SR_SysRS_최종_구현_및_전체시험_요약.pdf`는 핵심 경로·전체 시험군·설계 대비 판정의 구성 기준으로 사용했다. 실제 입력·수치·Frame/Payload·가상 시간·함수 및 재현 제한은 기존 상세 보고서와 보존된 시험 근거를 우선한다. 이 자료를 공통 설계 원본이나 새 시험 실행 기록으로 취급하지 않는다.

요약 자료와 이 보고서는 초기 유효 연결에서의 센싱 정보 전달 성공, CIS/VSS 상태·오류 모바일 전달 미충족, 장시간 연속 전달 차단 및 동일 세션 재연결 미검증을 구분한다. CIS 19개는 상태 CAN 생성·전달 수이며 VSS 50개 저장 검사와 같은 수치로 확대하지 않았다. 안전 차단 성공을 요구된 모바일 전달 기능의 성공으로 해석하지 않는다.
