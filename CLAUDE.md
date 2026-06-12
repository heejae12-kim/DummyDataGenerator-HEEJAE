# DummyDataGenerator-HEEJAE

## 프로젝트 개요

반도체 시료 생산 주문 관리 시스템(Semiconductor Sample Production Order Management System)의 POC를 위한 **Dummy Data 생성 도구**.
생성된 데이터는 연결된 DB에 직접 삽입하여 시스템 테스트에 활용한다.

---

## 기술 스택

| 항목 | 내용 |
|------|------|
| 언어 | C++20 |
| 빌드 환경 | Visual Studio 2022, MSBuild (v145 toolset) |
| 플랫폼 | Windows 10/11, x64 (Debug/Release) |
| 앱 타입 | Console Application (Unicode) |
| DB 연결 | ODBC 또는 직접 드라이버 라이브러리 (미정 — DB 결정 후 업데이트) |

---

## 구현 대상 기능 (POC 범위)

| 기능 | 관련 테이블 | 설명 |
|------|------------|------|
| 시료관리 | `sample_specs`, `lots` | 시료 사양 등록, 로트 현황 |
| 주문 (접수/승인/거절) | `orders`, `order_items`, `customers` | 상태: RECEIVED → APPROVED/REJECTED → IN_PRODUCTION → COMPLETED → SHIPPED |
| 모니터링 | `equipment`, `operators`, `quality_inspections` | 설비 가동 현황, 작업자, 품질 검사 결과 |
| 출고처리 | `shipments` | COMPLETED/SHIPPED 주문에 대한 출고 정보 |
| 생산라인 | `lots`, `process_steps` | IN_PROCESS 로트(현재 생산 중) + PLANNED 로트(대기 큐) |

---

## 도메인: 반도체 시료 생산 주문 관리

### 핵심 엔티티

```
고객사(Customer)
  └─ 주문(Order)
       └─ 주문 항목(OrderItem) ── 시료 사양(SampleSpec)
            └─ 생산 로트(Lot)
                 ├─ 웨이퍼(Wafer)
                 ├─ 공정 단계(ProcessStep)  ── 설비(Equipment)
                 │                          └─ 작업자(Operator)
                 └─ 품질 검사(QualityInspection)
```

### 주요 엔티티 설명

| 엔티티 | 설명 |
|--------|------|
| Customer | 발주 고객사. 사명, 담당자, 연락처 |
| Order | 고객사 발주 주문. 주문번호, 납기일, 우선순위 |
| OrderItem | 주문 내 시료 항목. 수량, 시료 종류, 규격 |
| SampleSpec | 시료 사양. 두께, 도핑 농도, 결정 방향, 크기 |
| Lot | 생산 단위 묶음. 로트번호, 수량, 상태 |
| Wafer | 개별 웨이퍼. 웨이퍼 ID, 크기(inch), 소재(Si/GaAs 등) |
| ProcessStep | 공정 단계(세정→산화→포토→식각→증착 등). 순서, 소요시간 |
| Equipment | 설비/장비. 설비명, 타입, 가동 상태 |
| Operator | 작업자. 이름, 공정 자격, 교대 |
| QualityInspection | 품질 검사 결과. 검사 항목, 측정값, 합격/불합격 |

---

## 생성 대상 Dummy Data

각 테이블에 대해 현실감 있는 반도체 도메인 데이터를 생성한다.

### 수량 가이드라인 (기본값)

| 테이블 | 생성 건수 |
|--------|----------|
| Customer | 20 |
| Order | 100 |
| OrderItem | 300 |
| SampleSpec | 50 (OrderItem과 연결) |
| Lot | 200 |
| Wafer | 2,000 |
| ProcessStep | 10 (공정 마스터) × Lot 수 |
| Equipment | 30 |
| Operator | 50 |
| QualityInspection | Wafer 수 × 검사항목 수 |

---

## 프로젝트 구조

```
DummyDataGenerator-HEEJAE/
├── CLAUDE.md
├── DummyDataGenerator-HEEJAE.slnx
└── DummyDataGenerator-HEEJAE/
    ├── DummyDataGenerator-HEEJAE.vcxproj
    ├── src/
    │   ├── main.cpp                          ← CLI 진입점
    │   ├── config/
    │   │   └── AppConfig.h                   ← 설정 구조체
    │   ├── db/
    │   │   ├── Database.h/.cpp               ← SQLite3 래퍼
    │   ├── generator/
    │   │   └── DummyDataGenerator.h/.cpp     ← 전체 데이터 생성 로직
    │   └── util/
    │       └── RandomUtil.h/.cpp             ← 난수·날짜 헬퍼
    └── third_party/
        ├── sqlite3.h                         ← 직접 다운로드 필요
        ├── sqlite3.c                         ← 직접 다운로드 필요
        └── README.md                         ← 다운로드 안내
```

---

## DB 연결 설정

POC에서는 **SQLite3 (파일 DB)** 사용.  
실 시스템 전환 시 `Database.h/.cpp`만 ODBC 또는 다른 드라이버로 교체하면 된다.

- DB 파일: 실행 디렉토리의 `semiconductor_dummy.db` (기본값, `--db`로 변경 가능)
- 트랜잭션: 전체 생성을 단일 트랜잭션으로 감싸서 속도 확보
- 오류 처리: INSERT 실패 시 stderr 출력 후 계속 진행 (롤백 없음, POC 수준)

---

## 빌드 및 실행

```powershell
# Visual Studio 개발자 명령 프롬프트에서
msbuild DummyDataGenerator-HEEJAE.slnx /p:Configuration=Release /p:Platform=x64

# 실행 (Release 빌드 결과)
.\x64\Release\DummyDataGeneratorHEEJAE.exe
```

### CLI 사용 예시 (목표)

```
DummyDataGenerator [옵션]
  --config <path>      설정 파일 경로 (기본: ./config.json)
  --customers <n>      고객사 생성 수 (기본: 20)
  --orders <n>         주문 생성 수 (기본: 100)
  --lots <n>           로트 생성 수 (기본: 200)
  --wafers <n>         웨이퍼 생성 수 (기본: 2000)
  --dry-run            DB에 넣지 않고 콘솔에 SQL만 출력
  --clear              생성 전 기존 Dummy 데이터 삭제
```

---

## 코딩 규칙

- C++20 표준 사용 (`std::format`, `std::ranges`, `std::chrono` 적극 활용)
- 헤더/구현 분리 (`.h` / `.cpp`)
- 클래스명: PascalCase / 함수명: camelCase / 상수: UPPER_SNAKE_CASE
- 랜덤 생성: `std::mt19937` (Mersenne Twister) 사용, 시드는 고정 가능하게 설정
- DB NULL 처리: `std::optional<T>` 사용
- 에러 로그: stderr 출력, 정상 로그: stdout 출력
- 주석은 WHY가 불명확한 경우에만 작성

---

## 반도체 도메인 데이터 예시

### 웨이퍼 소재
`Si`, `GaAs`, `InP`, `SiC`, `GaN`, `Ge`

### 웨이퍼 크기
`2"`, `3"`, `4"`, `6"`, `8"`, `12"`

### 결정 방향(Crystal Orientation)
`<100>`, `<110>`, `<111>`, `<211>`

### 공정 단계 예시
`세정(Clean)` → `산화(Oxidation)` → `포토리소그래피(Photolithography)` → `식각(Etching)` → `이온주입(Ion Implantation)` → `증착(Deposition)` → `CMP` → `검사(Inspection)`

### 주문 상태
`RECEIVED`, `IN_PRODUCTION`, `QC_PENDING`, `COMPLETED`, `SHIPPED`, `CANCELLED`

### 로트 상태
`PLANNED`, `IN_PROCESS`, `ON_HOLD`, `COMPLETED`, `REJECTED`

---

## 빌드 전 필수 작업

1. [SQLite3 amalgamation 다운로드](https://www.sqlite.org/download.html)
2. `sqlite3.h`, `sqlite3.c` 를 `third_party/` 폴더에 복사
3. Visual Studio에서 빌드 (x64 Debug/Release)

## TODO

- [ ] sqlite3 amalgamation 다운로드 및 third_party/ 배치
- [ ] 빌드 확인 (x64 Debug)
- [ ] 실행 결과 DB를 DB Browser for SQLite 등으로 검증
- [ ] 실 시스템 DB(MSSQL 등) 전환 시 Database.h/.cpp 교체
