#include "DummyDataGenerator.h"
#include <iostream>
#include <format>
#include <cmath>

// ── 도메인 마스터 데이터 ──────────────────────────────────────────────────

static const std::vector<std::string> COMPANY_NAMES = {
    "에이스반도체㈜", "한국나노텍㈜", "서울마이크로㈜", "대한웨이퍼㈜",
    "광주정밀소자㈜", "부산집적회로㈜", "인천마이크로㈜", "대전나노소자㈜",
    "수원반도체㈜",   "성남마이크로㈜"
};

static const std::vector<std::string> PERSON_NAMES = {
    "김철수", "이영희", "박민준", "최수진", "정대호",
    "강미영", "윤성민", "임지현", "오태원", "신혜원",
    "한진호", "백승기", "송미란", "조현우", "서지연",
    "문동훈", "권나영", "홍재민", "노현숙", "전성준"
};

static const std::vector<std::string> MATERIALS    = {"Si", "GaAs", "SiC", "InP", "GaN"};
static const std::vector<std::string> WAFER_SIZES  = {"4\"", "6\"", "8\""};
static const std::vector<std::string> ORIENTATIONS = {"<100>", "<110>", "<111>"};
static const std::vector<std::string> DOPING_TYPES = {"N-type", "P-type", "Undoped"};
static const std::vector<std::string> SHIFTS       = {"DAY", "NIGHT", "SWING"};
static const std::vector<std::string> QUALIFS      = {
    "세정/산화", "포토리소그래피", "식각/증착", "이온주입", "CMP/검사"
};
static const std::vector<std::string> CARRIERS     = {
    "CJ대한통운", "한진택배", "FedEx", "DHL"
};

// 설비 목록 (name, type)
static const std::vector<std::pair<std::string, std::string>> EQ_DEFS = {
    {"CVD-01",    "CVD"},           {"CVD-02",    "CVD"},
    {"PVD-01",    "PVD"},           {"PVD-02",    "PVD"},
    {"RIE-01",    "RIE"},           {"RIE-02",    "RIE"},
    {"IMP-01",    "Ion Implanter"},
    {"CMP-01",    "CMP"},
    {"LITHO-01",  "Lithography"},   {"LITHO-02",  "Lithography"}
};

// 공정 단계 (순서대로 8단계)
static const std::vector<std::string> PROC_STEPS = {
    "세정", "산화", "포토리소그래피", "식각", "이온주입", "증착", "CMP", "검사"
};

// 품질 검사 항목
static const std::vector<std::string> INSP_TYPES = {
    "두께측정", "저항측정", "표면검사", "결함분석"
};

// 주문 상태 분포 (30건 기준)
// 시료관리·주문 기능: RECEIVED/APPROVED/REJECTED
// 생산라인 기능:       IN_PRODUCTION (일부 IN_PROCESS + 일부 PLANNED 큐)
// 출고처리 기능:       COMPLETED / SHIPPED
static const std::vector<std::string> ORDER_STATUS_POOL = {
    "RECEIVED",     "RECEIVED",     "RECEIVED",
    "REJECTED",     "REJECTED",
    "APPROVED",     "APPROVED",     "APPROVED",
    "IN_PRODUCTION","IN_PRODUCTION","IN_PRODUCTION","IN_PRODUCTION",
    "IN_PRODUCTION","IN_PRODUCTION","IN_PRODUCTION","IN_PRODUCTION",
    "IN_PRODUCTION","IN_PRODUCTION","IN_PRODUCTION",
    "COMPLETED",    "COMPLETED",    "COMPLETED",
    "SHIPPED",      "SHIPPED",
    // 30건 초과 시 반복
    "RECEIVED","APPROVED","IN_PRODUCTION","COMPLETED","REJECTED","SHIPPED"
};

// ── ctor ──────────────────────────────────────────────────────────────────

DummyDataGenerator::DummyDataGenerator(Database& db, const AppConfig& cfg)
    : db_(db), cfg_(cfg), rnd_(cfg.seed) {}

// ── run ───────────────────────────────────────────────────────────────────

void DummyDataGenerator::run() {
    if (cfg_.dryRun) {
        std::cout << "[dry-run] DB에 쓰지 않습니다.\n";
        return;
    }
    if (!db_.createSchema()) return;
    if (cfg_.clearBeforeInsert) db_.clearAll();

    std::cout << "\n[생성 시작]\n";
    db_.beginTx();
    auto equipIds    = genEquipment();
    auto opIds       = genOperators();
    auto specIds     = genSampleSpecs();
    auto customerIds = genCustomers();
    genOrdersAndDown(customerIds, specIds, equipIds, opIds);
    db_.commitTx();
    std::cout << "\n[완료] Dummy 데이터 생성 완료\n";
}

// ── equipment ─────────────────────────────────────────────────────────────

std::vector<long long> DummyDataGenerator::genEquipment() {
    std::vector<long long> ids;
    for (auto& [name, type] : EQ_DEFS) {
        std::string status = rnd_.chance(0.6) ? "RUNNING"
                           : rnd_.chance(0.5) ? "IDLE" : "MAINTENANCE";
        ids.push_back(db_.insert(
            "INSERT INTO equipment(name,type,status) VALUES(?,?,?)",
            {name, type, status}));
    }
    std::cout << std::format("  equipment          {:3d} 건\n", (int)ids.size());
    return ids;
}

// ── operators ─────────────────────────────────────────────────────────────

std::vector<long long> DummyDataGenerator::genOperators() {
    std::vector<long long> ids;
    for (auto& name : PERSON_NAMES) {
        ids.push_back(db_.insert(
            "INSERT INTO operators(name,shift,qualification) VALUES(?,?,?)",
            {name, rnd_.randElem(SHIFTS), rnd_.randElem(QUALIFS)}));
    }
    std::cout << std::format("  operators          {:3d} 건\n", (int)ids.size());
    return ids;
}

// ── sample_specs ──────────────────────────────────────────────────────────

std::vector<long long> DummyDataGenerator::genSampleSpecs() {
    std::vector<long long> ids;
    for (int i = 0; i < cfg_.sampleSpecs; i++) {
        std::string mat   = rnd_.randElem(MATERIALS);
        std::string size  = rnd_.randElem(WAFER_SIZES);
        std::string ori   = rnd_.randElem(ORIENTATIONS);
        std::string dop   = rnd_.randElem(DOPING_TYPES);
        double      thick = 100.0 + rnd_.randInt(0, 30) * 10.0;
        double      conc  = (dop == "Undoped") ? 0.0
                            : std::pow(10.0, rnd_.randInt(14, 18));
        std::string name  = std::format("{}-{}-{}um-{}", mat, size, (int)thick, ori);
        ids.push_back(db_.insert(
            "INSERT INTO sample_specs"
            "(spec_name,material,wafer_size,thickness_um,orientation,doping_type,doping_conc)"
            " VALUES(?,?,?,?,?,?,?)",
            {name, mat, size, std::to_string(thick), ori, dop, std::to_string(conc)}));
    }
    std::cout << std::format("  sample_specs       {:3d} 건\n", (int)ids.size());
    return ids;
}

// ── customers ─────────────────────────────────────────────────────────────

std::vector<long long> DummyDataGenerator::genCustomers() {
    std::vector<long long> ids;
    for (auto& name : COMPANY_NAMES) {
        std::string phone = std::format("02-{:04d}-{:04d}",
                                rnd_.randInt(1000, 9999), rnd_.randInt(1000, 9999));
        std::string email = std::format("contact{}@example.com", ids.size() + 1);
        ids.push_back(db_.insert(
            "INSERT INTO customers(name,contact_name,phone,email) VALUES(?,?,?,?)",
            {name, rnd_.randElem(PERSON_NAMES), phone, email}));
    }
    std::cout << std::format("  customers          {:3d} 건\n", (int)ids.size());
    return ids;
}

// ── orders + 하위 데이터 ──────────────────────────────────────────────────

void DummyDataGenerator::genOrdersAndDown(
    const std::vector<long long>& customerIds,
    const std::vector<long long>& specIds,
    const std::vector<long long>& equipIds,
    const std::vector<long long>& opIds)
{
    int cntOrder = 0, cntItem = 0, cntLot = 0,
        cntStep  = 0, cntInsp = 0, cntShip = 0;

    for (int i = 0; i < cfg_.orders; i++) {
        std::string status  = ORDER_STATUS_POOL[i % ORDER_STATUS_POOL.size()];
        std::string orderNo = std::format("ORD-2025-{:04d}", i + 1);
        Date recvDate       = rnd_.randDate(0, 365);   // 2025년 중 임의
        Date dueDate        = recvDate.addDays(rnd_.randInt(30, 90));
        int  priority       = rnd_.randInt(1, 5);

        long long ordId = db_.insert(
            "INSERT INTO orders(customer_id,order_no,received_at,due_date,status,priority)"
            " VALUES(?,?,?,?,?,?)",
            {std::to_string(rnd_.randElem(customerIds)), orderNo,
             recvDate.str(), dueDate.str(), status, std::to_string(priority)});
        cntOrder++;

        int itemCnt = rnd_.randInt(1, 3);
        bool shipGenerated = false;

        for (int j = 0; j < itemCnt; j++) {
            int qty = rnd_.randInt(10, 100);
            long long itemId = db_.insert(
                "INSERT INTO order_items(order_id,sample_spec_id,quantity) VALUES(?,?,?)",
                {std::to_string(ordId),
                 std::to_string(rnd_.randElem(specIds)),
                 std::to_string(qty)});
            cntItem++;

            // RECEIVED / REJECTED 는 lot 없음
            if (status == "RECEIVED" || status == "REJECTED") continue;

            // lot 상태 결정
            // APPROVED        → PLANNED (대기 큐)
            // IN_PRODUCTION   → IN_PROCESS(생산 중) + 일부 PLANNED(큐)
            // COMPLETED/SHIPPED → COMPLETED
            std::string lotStatus;
            if      (status == "APPROVED")      lotStatus = "PLANNED";
            else if (status == "IN_PRODUCTION") lotStatus = rnd_.chance(0.6) ? "IN_PROCESS" : "PLANNED";
            else                                lotStatus = "COMPLETED";

            int lotCnt = rnd_.randInt(1, 2);
            for (int k = 0; k < lotCnt; k++) {
                std::string lotNo  = std::format("LOT-2025-{:04d}", ++cntLot);
                Date        lotDate = recvDate.addDays(rnd_.randInt(1, 10));

                long long lotId = db_.insert(
                    "INSERT INTO lots(order_item_id,lot_no,quantity,status,created_at)"
                    " VALUES(?,?,?,?,?)",
                    {std::to_string(itemId), lotNo,
                     std::to_string(qty / lotCnt), lotStatus, lotDate.str()});

                genProcessSteps(lotId, lotStatus, lotDate, equipIds, opIds);
                cntStep += static_cast<int>(PROC_STEPS.size());

                if (lotStatus == "COMPLETED") {
                    genQualityInspections(lotId, lotDate.addDays(rnd_.randInt(8, 14)));
                    cntInsp += static_cast<int>(INSP_TYPES.size());
                }
            }

            // 출고처리: COMPLETED/SHIPPED 주문은 shipment 1건
            if (!shipGenerated && (status == "COMPLETED" || status == "SHIPPED")) {
                genShipment(ordId, dueDate);
                cntShip++;
                shipGenerated = true;
            }
        }
    }

    std::cout << std::format("  orders             {:3d} 건\n", cntOrder);
    std::cout << std::format("  order_items        {:3d} 건\n", cntItem);
    std::cout << std::format("  lots               {:3d} 건\n", cntLot);
    std::cout << std::format("  process_steps      {:3d} 건\n", cntStep);
    std::cout << std::format("  quality_inspections{:3d} 건\n", cntInsp);
    std::cout << std::format("  shipments          {:3d} 건\n", cntShip);
}

// ── process_steps ─────────────────────────────────────────────────────────
// 생산라인 기능: 현재 IN_PROGRESS 단계 + 나머지 PENDING → 큐 시각화용

void DummyDataGenerator::genProcessSteps(
    long long lotId, const std::string& lotStatus,
    const Date& lotDate,
    const std::vector<long long>& equipIds,
    const std::vector<long long>& opIds)
{
    int total       = static_cast<int>(PROC_STEPS.size());
    int doneUpTo    = -1;  // -1: 없음

    if      (lotStatus == "COMPLETED")  doneUpTo = total - 1;
    else if (lotStatus == "IN_PROCESS") doneUpTo = rnd_.randInt(0, total - 2);
    // PLANNED: doneUpTo = -1 (전부 PENDING)

    Date stepDate = lotDate;
    for (int i = 0; i < total; i++) {
        std::string stepStatus, startedAt, completedAt;

        if (i <= doneUpTo) {
            // 완료된 단계
            stepStatus  = "COMPLETED";
            startedAt   = stepDate.str();
            stepDate    = stepDate.addDays(rnd_.randInt(1, 3));
            completedAt = stepDate.str();
        } else if (i == doneUpTo + 1 && lotStatus == "IN_PROCESS") {
            // 현재 진행 중인 단계
            stepStatus = "IN_PROGRESS";
            startedAt  = stepDate.str();
        } else {
            stepStatus = "PENDING";
        }

        db_.insert(
            "INSERT INTO process_steps"
            "(lot_id,step_name,step_order,equipment_id,operator_id,status,started_at,completed_at)"
            " VALUES(?,?,?,?,?,?,?,?)",
            {std::to_string(lotId),
             PROC_STEPS[i],
             std::to_string(i + 1),
             std::to_string(rnd_.randElem(equipIds)),
             std::to_string(rnd_.randElem(opIds)),
             stepStatus,
             startedAt,
             completedAt});
    }
}

// ── quality_inspections ───────────────────────────────────────────────────

void DummyDataGenerator::genQualityInspections(long long lotId, const Date& date) {
    for (auto& inspType : INSP_TYPES) {
        bool   pass   = rnd_.chance(0.9);
        double result = pass ? rnd_.randInt(95, 100) * 1.0
                             : rnd_.randInt(70, 89)  * 1.0;
        db_.insert(
            "INSERT INTO quality_inspections"
            "(lot_id,inspection_type,result,pass_fail,inspected_at)"
            " VALUES(?,?,?,?,?)",
            {std::to_string(lotId), inspType,
             std::format("{:.1f}", result),
             pass ? "PASS" : "FAIL",
             date.str()});
    }
}

// ── shipments ─────────────────────────────────────────────────────────────

void DummyDataGenerator::genShipment(long long orderId, const Date& baseDate) {
    std::string trackingNo = std::format("TRK{:010d}",
                                orderId * 1000 + rnd_.randInt(1, 999));
    std::string status     = rnd_.chance(0.7) ? "DELIVERED" : "SHIPPED";
    Date        shippedAt  = baseDate.addDays(-rnd_.randInt(0, 5));
    db_.insert(
        "INSERT INTO shipments(order_id,shipped_at,tracking_no,carrier,status)"
        " VALUES(?,?,?,?,?)",
        {std::to_string(orderId), shippedAt.str(),
         trackingNo, rnd_.randElem(CARRIERS), status});
}
