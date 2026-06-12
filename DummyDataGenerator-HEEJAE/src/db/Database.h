#pragma once
#include <string>
#include <vector>

struct sqlite3;

class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    bool open();
    void close();
    bool createSchema();
    void clearAll();

    // SQL 실행 (SELECT 미지원 — INSERT/CREATE/DELETE 전용)
    bool      exec(const std::string& sql);

    // prepared statement INSERT → 마지막 rowid 반환 (-1: 오류)
    long long insert(const std::string& sql, const std::vector<std::string>& params);

    void beginTx();
    void commitTx();
    void rollbackTx();

private:
    std::string path_;
    sqlite3*    db_ = nullptr;
};
