#include "Database.h"
#include <sqlite3.h>
#include <iostream>
#include <format>

// ── 스키마 (5개 기능 커버) ────────────────────────────────────────────────
static const char* SCHEMA = R"SQL(
-- [시료관리]
CREATE TABLE IF NOT EXISTS sample_specs (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    spec_name    TEXT NOT NULL,
    material     TEXT,
    wafer_size   TEXT,
    thickness_um REAL,
    orientation  TEXT,
    doping_type  TEXT,
    doping_conc  REAL
);

-- [시료관리] [주문]
CREATE TABLE IF NOT EXISTS customers (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    name         TEXT NOT NULL,
    contact_name TEXT,
    phone        TEXT,
    email        TEXT
);

-- [주문: 접수/승인/거절]
CREATE TABLE IF NOT EXISTS orders (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    customer_id INTEGER NOT NULL,
    order_no    TEXT UNIQUE NOT NULL,
    received_at TEXT,
    due_date    TEXT,
    status      TEXT,   -- RECEIVED / APPROVED / REJECTED / IN_PRODUCTION / COMPLETED / SHIPPED
    priority    INTEGER DEFAULT 3,
    FOREIGN KEY(customer_id) REFERENCES customers(id)
);

CREATE TABLE IF NOT EXISTS order_items (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    order_id       INTEGER NOT NULL,
    sample_spec_id INTEGER NOT NULL,
    quantity       INTEGER NOT NULL,
    FOREIGN KEY(order_id)       REFERENCES orders(id),
    FOREIGN KEY(sample_spec_id) REFERENCES sample_specs(id)
);

-- [모니터링] [생산라인]
CREATE TABLE IF NOT EXISTS equipment (
    id     INTEGER PRIMARY KEY AUTOINCREMENT,
    name   TEXT NOT NULL,
    type   TEXT,
    status TEXT    -- RUNNING / IDLE / MAINTENANCE
);

CREATE TABLE IF NOT EXISTS operators (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    name          TEXT NOT NULL,
    shift         TEXT,   -- DAY / NIGHT / SWING
    qualification TEXT
);

-- [생산라인: 현재 생산중 + 대기 큐]
CREATE TABLE IF NOT EXISTS lots (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    order_item_id INTEGER NOT NULL,
    lot_no        TEXT UNIQUE NOT NULL,
    quantity      INTEGER NOT NULL,
    status        TEXT,   -- PLANNED / IN_PROCESS / ON_HOLD / COMPLETED / REJECTED
    created_at    TEXT,
    FOREIGN KEY(order_item_id) REFERENCES order_items(id)
);

CREATE TABLE IF NOT EXISTS process_steps (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    lot_id       INTEGER NOT NULL,
    step_name    TEXT,
    step_order   INTEGER,
    equipment_id INTEGER,
    operator_id  INTEGER,
    status       TEXT,   -- PENDING / IN_PROGRESS / COMPLETED
    started_at   TEXT,
    completed_at TEXT,
    FOREIGN KEY(lot_id)       REFERENCES lots(id),
    FOREIGN KEY(equipment_id) REFERENCES equipment(id),
    FOREIGN KEY(operator_id)  REFERENCES operators(id)
);

-- [모니터링]
CREATE TABLE IF NOT EXISTS quality_inspections (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    lot_id          INTEGER NOT NULL,
    inspection_type TEXT,
    result          TEXT,
    pass_fail       TEXT,   -- PASS / FAIL
    inspected_at    TEXT,
    FOREIGN KEY(lot_id) REFERENCES lots(id)
);

-- [출고처리]
CREATE TABLE IF NOT EXISTS shipments (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    order_id    INTEGER NOT NULL,
    shipped_at  TEXT,
    tracking_no TEXT,
    carrier     TEXT,
    status      TEXT,   -- PENDING / SHIPPED / DELIVERED
    FOREIGN KEY(order_id) REFERENCES orders(id)
);
)SQL";

// ── ctor/dtor ─────────────────────────────────────────────────────────────

Database::Database(const std::string& path) : path_(path) {}
Database::~Database() { close(); }

// ── open/close ────────────────────────────────────────────────────────────

bool Database::open() {
    if (sqlite3_open(path_.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "[DB] 열기 실패: " << sqlite3_errmsg(db_) << "\n";
        return false;
    }
    exec("PRAGMA foreign_keys = ON;");
    exec("PRAGMA journal_mode = WAL;");
    std::cout << std::format("[DB] 연결됨: {}\n", path_);
    return true;
}

void Database::close() {
    if (db_) { sqlite3_close(db_); db_ = nullptr; }
}

// ── exec ──────────────────────────────────────────────────────────────────

bool Database::exec(const std::string& sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[DB] exec 오류: " << err << "\n";
        sqlite3_free(err);
        return false;
    }
    return true;
}

bool Database::createSchema() { return exec(SCHEMA); }

void Database::clearAll() {
    const char* tables[] = {
        "shipments", "quality_inspections", "process_steps", "lots",
        "order_items", "orders", "customers", "sample_specs",
        "equipment", "operators"
    };
    for (auto t : tables) exec(std::format("DELETE FROM {};", t));
    std::cout << "[DB] 기존 데이터 삭제 완료\n";
}

// ── insert ────────────────────────────────────────────────────────────────

long long Database::insert(const std::string& sql, const std::vector<std::string>& params) {
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] prepare 오류: " << sqlite3_errmsg(db_) << "\n";
        return -1;
    }
    for (int i = 0; i < static_cast<int>(params.size()); i++)
        sqlite3_bind_text(stmt, i + 1, params[i].c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        std::cerr << "[DB] step 오류: " << sqlite3_errmsg(db_) << "\n";
        return -1;
    }
    return sqlite3_last_insert_rowid(db_);
}

// ── transaction ───────────────────────────────────────────────────────────

void Database::beginTx()    { exec("BEGIN TRANSACTION;"); }
void Database::commitTx()   { exec("COMMIT;"); }
void Database::rollbackTx() { exec("ROLLBACK;"); }
