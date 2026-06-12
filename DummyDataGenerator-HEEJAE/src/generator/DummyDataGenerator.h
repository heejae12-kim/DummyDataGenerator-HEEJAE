#pragma once
#include "../config/AppConfig.h"
#include "../db/Database.h"
#include "../util/RandomUtil.h"
#include <vector>

class DummyDataGenerator {
public:
    DummyDataGenerator(Database& db, const AppConfig& cfg);
    void run();

private:
    Database&  db_;
    AppConfig  cfg_;
    RandomUtil rnd_;

    std::vector<long long> genEquipment();
    std::vector<long long> genOperators();
    std::vector<long long> genSampleSpecs();
    std::vector<long long> genCustomers();

    void genOrdersAndDown(
        const std::vector<long long>& customerIds,
        const std::vector<long long>& specIds,
        const std::vector<long long>& equipIds,
        const std::vector<long long>& opIds);

    // lot 하위 데이터
    void genProcessSteps(long long lotId, const std::string& lotStatus,
                         const Date& lotDate,
                         const std::vector<long long>& equipIds,
                         const std::vector<long long>& opIds);
    void genQualityInspections(long long lotId, const Date& completedDate);
    void genShipment(long long orderId, const Date& baseDate);
};
