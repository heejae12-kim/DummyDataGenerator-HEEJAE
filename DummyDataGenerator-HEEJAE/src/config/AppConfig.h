#pragma once
#include <string>

struct AppConfig {
    std::string dbPath            = "semiconductor_dummy.db";
    bool        clearBeforeInsert = false;
    bool        dryRun            = false;
    unsigned    seed              = 42;
    // 생성 수량
    int         orders            = 30;
    int         sampleSpecs       = 8;
    int         customers         = 10;
    int         equipment         = 10;
    int         operators         = 20;
};
