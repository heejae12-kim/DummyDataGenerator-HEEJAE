#include <iostream>
#include <string>
#include <format>
#include <windows.h>
#include "config/AppConfig.h"
#include "db/Database.h"
#include "generator/DummyDataGenerator.h"

static void printUsage() {
    std::cout <<
        "사용법: DummyDataGenerator [옵션]\n"
        "  --db <path>     DB 파일 경로  (기본: semiconductor_dummy.db)\n"
        "  --seed <n>      랜덤 시드     (기본: 42)\n"
        "  --orders <n>    주문 수       (기본: 30)\n"
        "  --clear         삽입 전 기존 데이터 삭제\n"
        "  --dry-run       DB에 쓰지 않고 흐름만 확인\n"
        "  --help          이 도움말 출력\n";
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    AppConfig cfg;

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if      (a == "--db"      && i + 1 < argc) cfg.dbPath            = argv[++i];
        else if (a == "--seed"    && i + 1 < argc) cfg.seed              = std::stoul(argv[++i]);
        else if (a == "--orders"  && i + 1 < argc) cfg.orders            = std::stoi(argv[++i]);
        else if (a == "--clear")                    cfg.clearBeforeInsert = true;
        else if (a == "--dry-run")                  cfg.dryRun            = true;
        else if (a == "--help")  { printUsage(); return 0; }
    }

    std::cout << "====================================================\n";
    std::cout << " 반도체 시료 생산 주문 관리 - Dummy Data Generator\n";
    std::cout << "====================================================\n";
    std::cout << std::format(" DB     : {}\n", cfg.dbPath);
    std::cout << std::format(" seed   : {}\n", cfg.seed);
    std::cout << std::format(" orders : {}\n\n", cfg.orders);

    Database db(cfg.dbPath);
    if (!cfg.dryRun && !db.open()) return 1;

    DummyDataGenerator gen(db, cfg);
    gen.run();
    return 0;
}
